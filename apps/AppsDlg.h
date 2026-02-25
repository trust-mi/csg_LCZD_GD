// AppsDlg.h : header file
//

#if !defined(AFX_APPSDLG_H__4F532C54_67E2_4402_ADD4_79450E42498F__INCLUDED_)
#define AFX_APPSDLG_H__4F532C54_67E2_4402_ADD4_79450E42498F__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

/////////////////////////////////////////////////////////////////////////////
// CAppsDlg dialog

class CAppsDlg : public CDialog
{
// Construction
public:
	CAppsDlg(CWnd* pParent = NULL);	// standard constructor

// Dialog Data
	//{{AFX_DATA(CAppsDlg)
	enum { IDD = IDD_APPS_DIALOG };
	CEdit	m_LCD;
	//}}AFX_DATA

	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CAppsDlg)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);	// DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:
	HICON m_hIcon;

	// Generated message map functions
	//{{AFX_MSG(CAppsDlg)
	virtual BOOL OnInitDialog();
	afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	afx_msg void OnDown();
	afx_msg void OnEnt();
	afx_msg void OnEsc();
	afx_msg void OnLeft();
	afx_msg void OnRight();
	afx_msg void OnUp();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_APPSDLG_H__4F532C54_67E2_4402_ADD4_79450E42498F__INCLUDED_)
