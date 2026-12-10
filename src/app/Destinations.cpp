/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */

#include "Destinations.h"

#include <Bitmap.h>
#include <BitmapStream.h>
#include <Clipboard.h>
#include <DataIO.h>
#include <Directory.h>
#include <Entry.h>
#include <File.h>
#include <FindDirectory.h>
#include <NodeInfo.h>
#include <PrintJob.h>
#include <Roster.h>
#include <TranslationUtils.h>
#include <TranslatorFormats.h>
#include <TranslatorRoster.h>
#include <View.h>
#include <Window.h>

#include <algorithm>
#include <pwd.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "FileNamePattern.h"
#include "Protocol.h"
#include "Settings.h"

using namespace psnip;


static uint32
TranslatorType(int32 format)
{
	switch (format) {
		case kFormatJPEG: return B_JPEG_FORMAT;
		case kFormatWebP: return 'WebP';	// B_WEBP_FORMAT, not in every
											// release's headers
		case kFormatBMP: return B_BMP_FORMAT;
		default: return B_PNG_FORMAT;
	}
}


// Translates the bitmap into any BPositionIO. BBitmapStream wants a bitmap
// it may own, so it gets a copy.
static status_t
TranslateBitmap(const BBitmap* bitmap, BPositionIO* target, int32 format,
	int32 jpegQuality)
{
	if (bitmap == NULL || !bitmap->IsValid())
		return B_BAD_VALUE;
	BBitmap* copy = new BBitmap(bitmap);
	BBitmapStream stream(copy);
	BMessage extension;
	if (format == kFormatJPEG)
		extension.AddInt32("quality", jpegQuality);
	status_t status = BTranslatorRoster::Default()->Translate(&stream, NULL,
		&extension, target, TranslatorType(format), B_TRANSLATOR_BITMAP);
	BBitmap* detached = NULL;
	stream.DetachBitmap(&detached);
	delete detached;
	return status;
}


status_t
SaveBitmap(const BBitmap* bitmap, const char* path, int32 format,
	int32 jpegQuality)
{
	BFile file(path, B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
	status_t status = file.InitCheck();
	if (status != B_OK)
		return status;
	status = TranslateBitmap(bitmap, &file, format, jpegQuality);
	if (status != B_OK) {
		file.Unset();
		BEntry(path).Remove();
		return status;
	}
	BNodeInfo info(&file);
	if (info.InitCheck() == B_OK)
		info.SetType(FormatMimeType(format));
	return B_OK;
}


BPath
OutputFolder(const Settings& settings)
{
	BPath path;
	if (!settings.outputFolder.empty()) {
		BEntry entry(settings.outputFolder.c_str(), true);
		if (entry.IsDirectory()) {
			path.SetTo(settings.outputFolder.c_str());
			return path;
		}
	}
	if (find_directory(B_DESKTOP_DIRECTORY, &path) != B_OK)
		find_directory(B_USER_DIRECTORY, &path);
	return path;
}


static PatternContext
ContextFor(const BMessage& info, const Settings& settings)
{
	PatternContext context;
	int64 when;
	time_t t = info.FindInt64(kInfoWhen, &when) == B_OK
		? (time_t)when : time(NULL);
	localtime_r(&t, &context.time);
	const char* text;
	if (info.FindString(kInfoTitle, &text) == B_OK)
		context.title = text;
	if (info.FindString(kInfoSource, &text) == B_OK)
		context.source = text;
	struct passwd* pw = getpwuid(geteuid());
	if (pw != NULL)
		context.user = pw->pw_name;
	char host[256];
	if (gethostname(host, sizeof(host)) == 0) {
		host[sizeof(host) - 1] = '\0';
		context.hostname = host;
	}
	context.counter = settings.counter;
	return context;
}


BString
SuggestedFileName(const BMessage& info, const Settings& settings)
{
	std::string name = MakeFileName(settings.fileNamePattern,
		ContextFor(info, settings));
	BString result(name.c_str());
	result << "." << FormatExtension(settings.format);
	return result;
}


status_t
SaveDirectly(const BBitmap* bitmap, const BMessage& info, Settings& settings,
	BPath* saved)
{
	BPath folder = OutputFolder(settings);
	if (folder.InitCheck() != B_OK)
		return B_ERROR;
	create_directory(folder.Path(), 0755);
	std::string base = MakeFileName(settings.fileNamePattern,
		ContextFor(info, settings));
	std::string leaf = UniqueFileName(base, FormatExtension(settings.format),
		[&](const std::string& name) {
			BPath candidate(folder.Path(), name.c_str());
			return BEntry(candidate.Path()).Exists();
		});
	BPath path(folder.Path(), leaf.c_str());
	status_t status = SaveBitmap(bitmap, path.Path(), settings.format,
		settings.jpegQuality);
	if (status != B_OK)
		return status;
	if (settings.fileNamePattern.find("${NUM}") != std::string::npos)
		settings.counter++;
	if (saved != NULL)
		*saved = path;
	return B_OK;
}


bool
ClipboardFits(size_t bytes)
{
#ifdef APP_VOS
	return bytes <= 38 * 1024;
		// below BMessage's 40 KB pass-by-area limit (10 pages), with room
		// for the upload message's own fields; 39000 bytes measured safe
#else
	(void)bytes;
	return true;
#endif
}


status_t
CopyBitmapToClipboard(const BBitmap* bitmap)
{
	if (bitmap == NULL || !bitmap->IsValid())
		return B_BAD_VALUE;
#ifdef APP_VOS
	// PNG only: the archived bitmap alone is width * height * 4 bytes
	BMallocIO png;
	status_t status = TranslateBitmap(bitmap, &png, kFormatPNG, 0);
	if (status != B_OK)
		return status;
	if (!ClipboardFits(png.BufferLength()))
		return B_BUFFER_OVERFLOW;
	if (!be_clipboard->Lock())
		return B_ERROR;
	be_clipboard->Clear();
	be_clipboard->Data()->AddData("image/png", B_MIME_TYPE, png.Buffer(),
		png.BufferLength());
	status = be_clipboard->Commit();
	be_clipboard->Unlock();
	return status;
#else
	BMessage archive;
	status_t status = bitmap->Archive(&archive);
	if (status != B_OK)
		return status;
	BMallocIO png;
	bool havePNG = TranslateBitmap(bitmap, &png, kFormatPNG, 0) == B_OK;

	if (!be_clipboard->Lock())
		return B_ERROR;
	be_clipboard->Clear();
	BMessage* clip = be_clipboard->Data();
	clip->AddMessage("image/bitmap", &archive);
	if (havePNG)
		clip->AddData("image/png", B_MIME_TYPE, png.Buffer(), png.BufferLength());
	status = be_clipboard->Commit();
	be_clipboard->Unlock();
	return status;
#endif
}


BBitmap*
BitmapFromClipboard()
{
	if (!be_clipboard->Lock())
		return NULL;
	BBitmap* bitmap = NULL;
	BMessage* clip = be_clipboard->Data();
	BMessage archive;
	if (clip != NULL && clip->FindMessage("image/bitmap", &archive) == B_OK) {
		BArchivable* object = BBitmap::Instantiate(&archive);
		bitmap = dynamic_cast<BBitmap*>(object);
		if (bitmap == NULL)
			delete object;
	}
	if (bitmap == NULL && clip != NULL) {
		static const char* const kTypes[] = {"image/png", "image/jpeg",
			"image/bmp", "image/gif", "image/webp", "image/x-bmp"};
		for (const char* type : kTypes) {
			const void* data;
			ssize_t size;
			if (clip->FindData(type, B_MIME_TYPE, &data, &size) != B_OK)
				continue;
			BMemoryIO io(data, size);
			bitmap = BTranslationUtils::GetBitmap(&io);
			if (bitmap != NULL)
				break;
		}
	}
	be_clipboard->Unlock();
	if (bitmap != NULL && !bitmap->IsValid()) {
		delete bitmap;
		bitmap = NULL;
	}
	return bitmap;
}


namespace {

class PrintView : public BView {
public:
	PrintView(BRect frame, const BBitmap* bitmap)
		:
		BView(frame, "print", B_FOLLOW_NONE, B_WILL_DRAW),
		fBitmap(bitmap)
	{
	}

	void Draw(BRect) override
	{
		// Scale to fit, keep the aspect ratio, never enlarge.
		BRect page = Bounds();
		BRect source = fBitmap->Bounds();
		float scale = std::min(page.Width() / source.Width(),
			page.Height() / source.Height());
		if (scale > 1)
			scale = 1;
		BRect target(0, 0, source.Width() * scale, source.Height() * scale);
		SetDrawingMode(B_OP_ALPHA);
		DrawBitmap(fBitmap, source, target, B_FILTER_BITMAP_BILINEAR);
	}

private:
	const BBitmap* fBitmap;
};

}


status_t
PrintBitmap(const BBitmap* bitmap, const char* jobName)
{
	if (bitmap == NULL)
		return B_BAD_VALUE;
	BPrintJob job(jobName);
	status_t status = job.ConfigPage();
	if (status == B_OK)
		status = job.ConfigJob();
	if (status != B_OK)
		return status;

	BRect printable = job.PrintableRect();
	BRect frame(0, 0, printable.Width(), printable.Height());
	BWindow* window = new BWindow(frame, "print", B_NO_BORDER_WINDOW_LOOK,
		B_NORMAL_WINDOW_FEEL, 0);
	PrintView* view = new PrintView(frame, bitmap);
	window->AddChild(view);
	window->Hide();
	window->Show();
		// a hidden window: DrawView needs the view attached and locked

	job.BeginJob();
	if (window->Lock()) {
		job.DrawView(view, view->Bounds(), BPoint(0, 0));
		window->Unlock();
	}
	job.SpoolPage();
	if (job.CanContinue())
		job.CommitJob();
	else
		status = B_ERROR;

	window->Lock();
	window->Quit();
	return status;
}


status_t
OpenBitmapWith(const BBitmap* bitmap, const BMessage& info,
	const char* signature)
{
	BPath folder;
	status_t status = find_directory(B_SYSTEM_TEMP_DIRECTORY, &folder);
	if (status != B_OK)
		return status;
	folder.Append(kSettingsFolder);
	create_directory(folder.Path(), 0755);

	Settings pngSettings;
	pngSettings.format = kFormatPNG;
	std::string base = MakeFileName(pngSettings.fileNamePattern,
		ContextFor(info, pngSettings));
	std::string leaf = UniqueFileName(base, "png",
		[&](const std::string& name) {
			BPath candidate(folder.Path(), name.c_str());
			return BEntry(candidate.Path()).Exists();
		});
	BPath path(folder.Path(), leaf.c_str());
	status = SaveBitmap(bitmap, path.Path(), kFormatPNG, 0);
	if (status != B_OK)
		return status;

	entry_ref ref;
	status = get_ref_for_path(path.Path(), &ref);
	if (status != B_OK)
		return status;
	BMessage refs(B_REFS_RECEIVED);
	refs.AddRef("refs", &ref);
	status = be_roster->Launch(signature, &refs);
	return status == B_ALREADY_RUNNING ? B_OK : status;
}
