#include "lcd.h"
#include "lcdflat.h"
#if(MLCD_LIST && MTP_LCD)
#include "win.h"
#include <string.h>
static int nOldSelect;
static void OnKey(HPARA hObj,uint32 dwKey);

void List_StdCfg(TListCfg *p)
{
	memset(p,0,sizeof(TListCfg));
	p->Rc.Height = CCHAR_H(GetFont()) + 4;
}

void List_OnCreate(TListCfg *pc,TList *po)
{
TDCCfg *p;
	memset(po,0,sizeof(*po));
	memcpy(&po->Cfg,pc,sizeof(*pc));

	p=&po->iCfg;
	memcpy(&p->Rc,&pc->Rc,sizeof(TRc));

	p->byLeftLM = 0xC0;
	p->byRightLM = 0x80;
	p->nTopLH =2;
	p->nBottomLH =1;
	p->hObj = po;
	p->pszStatus = pc->pszStatus; 
}

void List_OnInit(TList *p)
{
	if(!CreateDC(&p->iCfg))
		return ;
	memcpy(&p->DC,pAD,sizeof(TDC));

	p->bInitOk = TRUE;
	DeleteDC();
}

void OnPaint(HPARA hObj,BOOL bActive)
{
TList *p=(TList *)hObj;
TListInfo LI;

	if (p->pCtrl)
	{
		p->nSelectID = p->pCtrl->nSelectID;
		p->Cfg.nMaxNum = p->pCtrl->nMaxNum;
	}
	nOldSelect = p->nSelectID;
	LI.nSelectID = p->nSelectID;
	LI.pszMsg = NULL;
	LI.pszStatus = NULL;
	
	if(p->Cfg.fOnSelect)
		p->Cfg.fOnSelect(&LI);
	ChangeDC(&p->DC);
	ClearWin();

	if(LI.pszMsg)
	{
		XorTxtOut(0,0,LI.pszMsg, p->iCfg.curFont);
	}
	ResetDC();
}

void List_OnPaint(HPARA hObj,BOOL bActive)
{
TList *p=(TList *)hObj;
TListInfo LI;
	if(!p->bInitOk)
		return ;
	
	ChangeDC(&p->DC);
	ClearWin();

	if (p->pCtrl)
	{
		p->nSelectID = p->pCtrl->nSelectID;
		p->Cfg.nMaxNum = p->pCtrl->nMaxNum;
	}
	nOldSelect = p->nSelectID;
	LI.nSelectID = p->nSelectID;
	LI.pszMsg = NULL;
	LI.pszStatus = NULL;
	
	if(p->Cfg.fOnSelect)
		p->Cfg.fOnSelect(&LI);
	
	if(LI.pszMsg)
	{
		TxtOut(0,0,LI.pszMsg, p->iCfg.curFont);
	}
	if(LI.pszStatus)
	{
		SetStatus(0,PS_WIN_CENT,LI.pszStatus);
	}

	if(bActive)
		DX_XorRc(&pAD->Rc,0);

	ResetDC();

	return ;
}

void OnKey(HPARA hObj,uint32 dwKey)
{
TList *p=(TList *)hObj;
	switch(dwKey)
	{
	case KEY_UP:
		if(p->nSelectID)
			p->nSelectID--;
		else
			p->nSelectID = p->Cfg.nMaxNum-1;
		break;
	case KEY_DOWN:
		if(p->nSelectID < p->Cfg.nMaxNum-1)
			p->nSelectID++;
		else
			p->nSelectID =0;
		break;
	case KEY_ESC:
		p->nSelectID=nOldSelect;
	case KEY_ENT:
		WinClose();
		return;
	default:
		return;
	}
	if (p->pCtrl)
	{
		p->pCtrl->nSelectID = p->nSelectID;
	}
	WinOnPaint();
}

void List_OnActive(TList *p)
{
TDCCfg *pc=&p->iCfg;
TWin *pWin;	
	
	pWin= DC_WinCreate(pc);
	if(NULL==pWin)
		return;
	
	pc	= &pWin->iCfg; 
	pc->hObj = p;

	//改变边框风格
	pc->byRightLM= 0xDE;
	pc->fOnKey	= OnKey;
	pc->fOnPaint= OnPaint;
	pc->pszStatus= NULL;
	DC_WinOnActive(pWin);
}
#endif

