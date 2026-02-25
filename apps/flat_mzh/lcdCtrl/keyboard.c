#include "lcd.h"
#include "lcdflat.h"
#if(MLCD_KEYBOARD && MTP_LCD)
#include "win.h"
#include <string.h>
extern void MoveToLeft(TEdit *p);
extern void MoveToRight(TEdit *p);
extern void InsertChar(TEdit *p,char ch);
extern void DeleteChar(TEdit *p);
static void OnPaint(HPARA hPara,BOOL bActive);
static void OnKey(HPARA hObj,uint32 dwKey);
static void FixKeyBoardPos( TWin *pWin, TRc *pRcParent );

#define MC				16
#define MR				6
#define MAXKEY			96
//纯数字在Edit中处理，不再考虑纯数字状态 -王福广 2008-11-22
//功能键ID
#define FK_EDIT_FOCUS	MAXKEY
static int nSelect=FK_EDIT_FOCUS;
const char START_CHAR=' ';

const char KeyMap[MAXKEY] = {
    // 第一行：数字
    '0','1','2','3','4','5','6','7','8','9',':',';','<','=','>','?',
	// 第二行：原第一行的符号
	' ','!','"','#','$','%','&','\'','(',')','*','+',',','-','.',
	// 第三行：大写字母 A-O
	'@','A','B','C','D','E','F','G','H','I','J','K','L','M','N','O',
	// 第四行：大写字母 P-Z 及符号
	'P','Q','R','S','T','U','V','W','X','Y','Z','[','\\',']','^','_',
	// 第五行：小写字母 a-o
	'`','a','b','c','d','e','f','g','h','i','j','k','l','m','n','o',
	// 第六行：小写字母 p-z 及符号
	'p','q','r','s','t','u','v','w','x','y','z','{','|','}','~','\x7F'
};

void KeyBoard_OnActive( TEdit *pParent )
{
TWin *pWin;
TDCCfg *p;

	pWin=WinOpen();
	if(NULL==pWin)
		return;

	p=&pWin->iCfg;

	FixKeyBoardPos( pWin, &pParent->Cfg.Rc );

	pWin->iCfg.nTopLH	= 1;
	pWin->iCfg.nBottomLH= 1;
	pWin->iCfg.byLeftLM = 0xc0;//0xE4;
	pWin->iCfg.byRightLM= 0xc0;//0x27;

	p->fOnActive	= NULL;
	p->fOnKey		= OnKey;
	p->fOnPaint		= OnPaint;
	p->fOnTimeOut	= NULL;
	pWin->IsDCWin = TRUE;
	pWin->ibKeepBackGround = TRUE;
	nSelect = FK_EDIT_FOCUS;
	p->hObj = pParent;
	WinOnActive(pWin);
}

void FixKeyBoardPos( TWin *pWin, TRc *pRcParent )
{//根据父窗口确定键盘位置
TDCCfg *p = &pWin->iCfg;

	p->Rc.Left	= ECHAR_W(GetFont());//起始列
	p->Rc.Width = MLCD_WIDTH-CCHAR_W(GetFont());//宽度
	p->Rc.Height= 3*CCHAR_H(GetFont())+6;//高度
	SelectDC(MDC_DESK);
	if ( MLCD_HEIGHT-GetTop(0)-(pRcParent->Top+pRcParent->Height) >= (p->Rc.Height+10) ) 
	{//下方空间足够
		p->Rc.Top = GetTop(0)+pRcParent->Top+pRcParent->Height+1;//起始行
		pWin->ibStatus = TRUE;
		pWin->ibTitle = FALSE;
	}
	else
	{
		p->Rc.Top = GetTop(0)+pRcParent->Top - p->Rc.Height - 1;//起始行
		pWin->ibStatus = FALSE;
		pWin->ibTitle = TRUE;
	}
	SelectDC(MDC_USER);
}

void OnKey(HPARA hObj,uint32 dwKey)
{
TEdit *pEdit=(TEdit *)hObj;

	switch(dwKey)
	{
	case KEY_LEFT:
		if (nSelect == FK_EDIT_FOCUS) 
		{//当光标在Edit时，左右键用于左右移动Edit光标
			MoveToLeft(pEdit);
			RedrawAll();
			return;
		}
	case KEY_RIGHT:
		if (nSelect == FK_EDIT_FOCUS) 
		{//当光标在Edit时，左右键用于左右移动Edit光标
			MoveToRight(pEdit);
			RedrawAll();
			return;
		}
		StandarSelectKey(dwKey,&nSelect,FK_EDIT_FOCUS,MC);
		break;
	case KEY_DOWN:
		if (nSelect == FK_EDIT_FOCUS )
		{
			//nSelect = MC/2;
			nSelect = 1;
			pEdit->bFocus = FALSE;
			RedrawAll();
			return;
		}
		StandarSelectKey(dwKey,&nSelect,FK_EDIT_FOCUS,MC);
		break;
	case KEY_UP:
		if (nSelect == FK_EDIT_FOCUS )
		{
			nSelect = FK_EDIT_FOCUS-MC/2;
			pEdit->bFocus = FALSE;
			RedrawAll();
			return;
		}
		StandarSelectKey(dwKey,&nSelect,FK_EDIT_FOCUS,MC);
		break;
	case KEY_ENT:
		switch( nSelect )
		{
		case FK_EDIT_FOCUS://退出
			WinClose();
			WinOnKey( KEY_ENT );//自动关闭Edit的编辑状态
			return;
		default:
			InsertChar(pEdit, KeyMap[nSelect]);
			break;
		}
		RedrawAll();
		return;
	case KEY_ESC:
		if ( nSelect != FK_EDIT_FOCUS )
		{
			nSelect = FK_EDIT_FOCUS;
			pEdit->bFocus = TRUE;
			RedrawAll();
			return;
		}
		else
		{//光标在OK处，ESC删除一个字母
			DeleteChar(pEdit);
			RedrawAll();
			return;
		}
		break;
	default:
		return;
	}
	WinOnPaint();
}

void OnPaint(HPARA hObj,BOOL bActive)
{
int i,j,idx;
char Buf[2];
TMenu Menu;

	Buf[1]=0;
	Menu.Top=0;
	memset( &Menu, 0, sizeof(Menu) );

	Menu.pszMenu=Buf;
	Menu.pszStatus =NULL;
	//显示键盘
	for(i=0;i<MR;i++)
	{
		Menu.Left=0;
		for(j=0;j<MC;j++)
		{
			idx = i * MC + j;
			if (idx>=MAXKEY)
			{//无需显示的菜单
				i = MR;
				break;
			}
			else
			{
				Buf[0] = KeyMap[idx];
			}
			AddMenu(&Menu,nSelect==idx);
			Menu.Left+= ECHAR_W(GetFont());
		}
		Menu.Top+= CCHAR_H(GetFont());
	}
	if (nSelect==FK_EDIT_FOCUS)
	{
		SetTitle(0, PS_WIN_CENT,"\1f确认\1e删除");
		SetStatus(0, PS_WIN_CENT,"\1f确认\1e删除");
	}
	else
	{
		SetTitle(0, PS_WIN_CENT,"\1f插入\1e返回");
		SetStatus(0, PS_WIN_CENT,"\1f插入\1e返回");
	}
}
#endif
