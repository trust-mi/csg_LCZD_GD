#include "lcd.h"
#include "lcdflat.h"
#include "usrfunc.h"
#if(MTP_LCD)
#include "win.h"
#include <string.h>

void AddMenuEx(TMenu *pMenu,BOOL bActive)
{
TMenu Menu;
	memcpy( &Menu, pMenu, sizeof(TMenu) );
	Menu.Top = GetRowEx(Menu.Top, CCHAR_H(GetFont()), 0);
	Menu.Left = GetColEx(Menu.Left,GetStrPixelLen(Menu.pszMenu));
	AddMenu( &Menu, bActive);
}

void ShowMenu( const WIN_STRUCT *pWS, uint16 wInd, char* pDesc, int nMPNo )
{//根据WIN_STRUCT结构显示可定制菜单
	CHECKPTR0(pWS);
	
	if ((pWS->ct&CT_MASK)!=CT_MENU)
	{//只针对可定制菜单
		return;
	}
	if(pAW->hWinVar)
	{
		PARA_WIN_STRUCT *pPara=(PARA_WIN_STRUCT *)pAW->hWinVar;
		char *szDesc=(char *)pPara[wInd].adwPara[0];

		*(long*)pPara[wInd].adwPara[3]	= nMPNo;
		*(uint8 *)pPara[wInd].adwPara[1]	= 1;
		DF_sprintf(szDesc, pDesc, nMPNo );	
	}
	else
	{
		*(uint16 *)pWS->nSize = (uint16)nMPNo;
		*(uint8 *)pWS->Ctrl = 1; 
		DF_sprintf( pWS->szDesc, pDesc, nMPNo );
	}	
}

void AddMenu(TMenu *pMenu,BOOL bActive)
{
int Top;
int Bottom;
int Right;
int Left;
uint8 BOffset;
uint8 ROffset;
TDCCfg *pc=&pAW->iCfg;

	if(pAW->iCfg.bBarEnable)	
	{
		if(pAD->Rc.Width <pAD->VRc.Width )
			ROffset=2;
		else
			ROffset=0;
		
		if(pAD->Rc.Height<pAD->VRc.Height)
			BOffset=16;
		else
			BOffset=0;
	}
	else
	{
		BOffset=ROffset=0;
	}

	if(!bActive)
	{
		TxtOut(pMenu->Top,pMenu->Left,pMenu->pszMenu, pc->curFont);
		return;
	}

	//保存当前菜单信息
	memcpy(&ActiveMenu,pMenu,sizeof(TMenu));
	if (bActive == 2)
	{
		XorTxtOut(pMenu->Top,pMenu->Left,pMenu->pszMenu,1);
	}
	else
	{
		XorTxtOut(pMenu->Top,pMenu->Left,pMenu->pszMenu,0);
	}
	Top=pMenu->Top;
	Left=pMenu->Left;
	Right=Left+GetStrPixelLen(pMenu->pszMenu);
	Bottom=Top+CCHAR_H(pc->curFont);

	bAutoRedraw=FALSE;
	if(Top<pAD->VRc.Top)
	{
		bAutoRedraw=TRUE;
		pAD->VRc.Top=Top;
	}
	if(Left<pAD->VRc.Left)
	{
		bAutoRedraw=TRUE;
		pAD->VRc.Left=Left;
	}

	if(Bottom>pAD->VRc.Top+pAD->Rc.Height && Top>pAD->VRc.Top)
	{
		bAutoRedraw=TRUE;
		pAD->VRc.Top = Top + CCHAR_H(pc->curFont) - pAD->Rc.Height + BOffset;
	}

	if(Right > pAD->VRc.Left+pAD->Rc.Width && Left>pAD->VRc.Left)
	{
		bAutoRedraw=TRUE;
		pAD->VRc.Left=Left + (Right-Left) - pAD->Rc.Width + ROffset;
	}

	if(bAutoRedraw)	
		return;
	//.if(pMenu->pszStatus)
	//.	SetStatus(0,PS_WIN_CENT,pMenu->pszStatus);//2016.12.6
}

void MenuOnActive(void)
{
	if(ActiveMenu.fOnMenu)
		ActiveMenu.fOnMenu(ActiveMenu.hUser);
}

void PopMenu_OnCreate(TPopMenu *p)
{
	memset(p,0,sizeof(TPopMenu ));
}

void PopMenu_OnActive(TPopMenu *p)
{
TDCCfg *pc=&p->iCfg;
TWin *pWin=NULL;
TWin *pFather=pAW; //弹出式菜单特殊，按桌面窗口大小分布

	SelectDC(MDC_DESK);
	pWin = DC_WinCreate(pc);
	if(NULL == pWin)
		return;
	pWin->hFather = pFather;
	pWin->ibKeepBackGround = TRUE;
	pWin->IsDCWin = FALSE;
	pWin->ibTitle = FALSE;
	pc=&pWin->iCfg; 
	pc->hObj = p;
	pc->bBarEnable = FALSE;
	DC_WinOnActive(pWin);
}
#endif

