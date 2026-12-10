/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */
#ifndef POWERSNIP_DESKBAR_ITEM_H
#define POWERSNIP_DESKBAR_ITEM_H

// PowerSnip's icon in the Deskbar tray. It runs inside Deskbar: a primary
// click captures a region, a secondary click opens the menu. Everything it
// does is a message to the app (Protocol.h), delivered with
// be_roster->Launch(), which starts PowerSnip if needed.

#include <View.h>

class BBitmap;
class BPopUpMenu;


class PowerSnipReplicant : public BView {
public:
								PowerSnipReplicant(BRect frame);
								PowerSnipReplicant(BMessage* archive);
	virtual						~PowerSnipReplicant();

	static	BArchivable*		Instantiate(BMessage* archive);
	virtual	status_t			Archive(BMessage* archive,
									bool deep = true) const;

	virtual	void				AttachedToWindow();
	virtual	void				Draw(BRect updateRect);
	virtual	void				MouseDown(BPoint where);
	virtual	void				MessageReceived(BMessage* message);

private:
			void				_Init();
			BPopUpMenu*			_BuildMenu();
			void				_Send(BMessage* message);

			BBitmap*			fIcon;
};


// Adds the item to the Deskbar unless it is there already.
status_t InstallDeskbarItem();
// Removes it.
void RemoveDeskbarItem();

extern "C" _EXPORT BView* instantiate_deskbar_item(float maxWidth,
	float maxHeight);

#endif	// POWERSNIP_DESKBAR_ITEM_H
