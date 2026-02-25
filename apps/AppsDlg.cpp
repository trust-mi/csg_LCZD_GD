// AppsDlg.cpp : implementation file
//

#include "stdafx.h"
#include "Apps.h"
#include "AppsDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif
extern "C" {
	void LcdBsp_Init(void);
	void VC_Entry(void);	
	BOOL VLinux_Init(char *lib);
	BYTE bspReadStatus(BYTE byType);
	void Lcd_RedrawAll(void);
};

extern CDC *pLcdDC;		//记录LCD所处的CWnd
extern RECT LcdRect;	//记录LCD所处的位置

BYTE byKeyStat=0;
static BOOL bDebug=0;
#define KEY_ESC				1
#define KEY_ENT				28
#define KEY_UP				103
#define KEY_LEFT			105
#define KEY_RIGHT			106
#define KEY_DOWN			108

BYTE bspReadStatus(BYTE byType)
{
BYTE byTmp=byKeyStat;
static DWORD byCount=0;

	if(byType == 2)
	{
		byKeyStat	= 0;
	}	
	else if(byType == 0)
	{
		byCount++;
		if(bDebug)
		{
			if((byCount/100)%2)
			return 0xFF;
		else
			return 0x00;
		}
		return 0;
	}
	return byTmp;
}

// CAboutDlg dialog used for App About

class CAboutDlg : public CDialog
{
public:
	CAboutDlg();

// Dialog Data
	//{{AFX_DATA(CAboutDlg)
	enum { IDD = IDD_ABOUTBOX };
	//}}AFX_DATA

	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CAboutDlg)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:
	//{{AFX_MSG(CAboutDlg)
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

CAboutDlg::CAboutDlg() : CDialog(CAboutDlg::IDD)
{
	//{{AFX_DATA_INIT(CAboutDlg)
	//}}AFX_DATA_INIT
}

void CAboutDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CAboutDlg)
	//}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(CAboutDlg, CDialog)
	//{{AFX_MSG_MAP(CAboutDlg)
		// No message handlers
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CAppsDlg dialog

CAppsDlg::CAppsDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CAppsDlg::IDD, pParent)
{
	//{{AFX_DATA_INIT(CAppsDlg)
		// NOTE: the ClassWizard will add member initialization here
	//}}AFX_DATA_INIT
	// Note that LoadIcon does not require a subsequent DestroyIcon in Win32
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

void CAppsDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CAppsDlg)
	DDX_Control(pDX, IDC_LCD, m_LCD);
	//}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(CAppsDlg, CDialog)
	//{{AFX_MSG_MAP(CAppsDlg)
	ON_WM_SYSCOMMAND()
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	ON_BN_CLICKED(IDC_DOWN, OnDown)
	ON_BN_CLICKED(IDC_ENT, OnEnt)
	ON_BN_CLICKED(IDC_ESC, OnEsc)
	ON_BN_CLICKED(IDC_LEFT, OnLeft)
	ON_BN_CLICKED(IDC_RIGHT, OnRight)
	ON_BN_CLICKED(IDC_UP, OnUp)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CAppsDlg message handlers

BOOL CAppsDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	// Add "About..." menu item to system menu.

	// IDM_ABOUTBOX must be in the system command range.
	ASSERT((IDM_ABOUTBOX & 0xFFF0) == IDM_ABOUTBOX);
	ASSERT(IDM_ABOUTBOX < 0xF000);

	CMenu* pSysMenu = GetSystemMenu(FALSE);
	if (pSysMenu != NULL)
	{
		CString strAboutMenu;
		strAboutMenu.LoadString(IDS_ABOUTBOX);
		if (!strAboutMenu.IsEmpty())
		{
			pSysMenu->AppendMenu(MF_SEPARATOR);
			pSysMenu->AppendMenu(MF_STRING, IDM_ABOUTBOX, strAboutMenu);
		}
	}

	// Set the icon for this dialog.  The framework does this automatically
	//  when the application's main window is not a dialog
	SetIcon(m_hIcon, TRUE);			// Set big icon
	SetIcon(m_hIcon, FALSE);		// Set small icon
	pLcdDC	= m_LCD.GetDC(); 
	m_LCD.GetClientRect(&LcdRect);
	LcdBsp_Init();
	// TODO: Add extra initialization here	
	if( !VLinux_Init("../vcLib/cygwin1.dll") )
	{
		MessageBox( "VLinux_Init 初始化失败!" );
	}
	VC_Entry();	
	return TRUE;  // return TRUE  unless you set the focus to a control
}

void CAppsDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
	if ((nID & 0xFFF0) == IDM_ABOUTBOX)
	{
		CAboutDlg dlgAbout;
		dlgAbout.DoModal();
	}
	else
	{
		CDialog::OnSysCommand(nID, lParam);
	}
}

// If you add a minimize button to your dialog, you will need the code below
//  to draw the icon.  For MFC applications using the document/view model,
//  this is automatically done for you by the framework.

void CAppsDlg::OnPaint() 
{
	if (IsIconic())
	{
		CPaintDC dc(this); // device context for painting

		SendMessage(WM_ICONERASEBKGND, (WPARAM) dc.GetSafeHdc(), 0);

		// Center icon in client rectangle
		int cxIcon = GetSystemMetrics(SM_CXICON);
		int cyIcon = GetSystemMetrics(SM_CYICON);
		CRect rect;
		GetClientRect(&rect);
		int x = (rect.Width() - cxIcon + 1) / 2;
		int y = (rect.Height() - cyIcon + 1) / 2;

		// Draw the icon
		dc.DrawIcon(x, y, m_hIcon);
	}
	else
	{
		CDialog::OnPaint();
	}	
}

// The system calls this to obtain the cursor to display while the user drags
//  the minimized window.
HCURSOR CAppsDlg::OnQueryDragIcon()
{
	return (HCURSOR) m_hIcon;
}

void CAppsDlg::OnDown() 
{
	// TODO: Add your control notification handler code here
	byKeyStat	= KEY_DOWN;	
}

void CAppsDlg::OnEnt() 
{
	// TODO: Add your control notification handler code here
	byKeyStat	= KEY_ENT;
}

void CAppsDlg::OnEsc() 
{
	// TODO: Add your control notification handler code here
	byKeyStat	= KEY_ESC;	
}

void CAppsDlg::OnLeft() 
{
	// TODO: Add your control notification handler code here
	byKeyStat	= KEY_LEFT;
}

void CAppsDlg::OnRight() 
{
	// TODO: Add your control notification handler code here
	byKeyStat	= KEY_RIGHT;	
}

void CAppsDlg::OnUp() 
{
	// TODO: Add your control notification handler code here
	byKeyStat	= KEY_UP;
}
