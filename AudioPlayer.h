#pragma once

#ifndef __AFXWIN_H__
	#error "在包含此文件之前包含 'stdafx.h'"
#endif

#include "resource.h"

class CAudioPlayerApp : public CWinApp
{
public:
	CAudioPlayerApp();

public:
	virtual BOOL InitInstance();

	DECLARE_MESSAGE_MAP()
};

extern CAudioPlayerApp theApp;
