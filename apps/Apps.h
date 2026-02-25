// Apps.h : main header file for the APPS application
//

#if !defined(AFX_APPS_H__937E6ADA_46DE_4F0F_9C3C_D09D000FFFD3__INCLUDED_)
#define AFX_APPS_H__937E6ADA_46DE_4F0F_9C3C_D09D000FFFD3__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#ifndef __AFXWIN_H__
	#error include 'stdafx.h' before including this file for PCH
#endif

#include "resource.h"		// main symbols

/////////////////////////////////////////////////////////////////////////////
// CAppsApp:
// See Apps.cpp for the implementation of this class
//

class CAppsApp : public CWinApp
{
public:
	CAppsApp();

// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CAppsApp)
	public:
	virtual BOOL InitInstance();
	//}}AFX_VIRTUAL

// Implementation

	//{{AFX_MSG(CAppsApp)
		// NOTE - the ClassWizard will add and remove member functions here.
		//    DO NOT EDIT what you see in these blocks of generated code !
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};


/////////////////////////////////////////////////////////////////////////////

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_APPS_H__937E6ADA_46DE_4F0F_9C3C_D09D000FFFD3__INCLUDED_)
