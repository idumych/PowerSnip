/*
 * Copyright 2026, Ian Dumych, idumych@gmail.com.
 * SPDX-License-Identifier: MIT
 */
#ifndef POWERSNIP_APP_H
#define POWERSNIP_APP_H

#include <Application.h>

#include "Settings.h"

class BBitmap;


class PowerSnipApp : public BApplication {
public:
								PowerSnipApp();
	virtual						~PowerSnipApp();

	virtual	void				ReadyToRun();
	virtual	void				ArgvReceived(int32 argc, char** argv);
	virtual	void				MessageReceived(BMessage* message);
	virtual	void				AboutRequested();

			psnip::Settings&	Settings() { return fSettings; }

private:
			void				_CaptureScreen();

			psnip::Settings		fSettings;
};

#endif	// POWERSNIP_APP_H
