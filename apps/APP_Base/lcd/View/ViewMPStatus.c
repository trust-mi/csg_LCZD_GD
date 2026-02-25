///////////////////////////////////////////////////////////////
//	文 件 名 : ViewMPStatus.c
//	文件功能 : 查看测点状态
//	作    者 : 终端软件
//	创建时间 : 2025年10月29日
//	项目名称 : 南网基础应用
//	操作系统 : 
//	备    注 : 
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
#include "sysData.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
extern const WIN_STRUCT g_wsTxt[WS_TXT_SIZE];
extern uint16 g_LCDMPNo;
void ViewMPPhaseLoss();
void ViewMPRevPoarity();
void ViewMPPhaseErr();
static void Onpaint(HPARA hPara,int nPage);
static int nFuncType;

typedef struct _TLcdMPStatus{
	char Buf[WS_TXT_SIZE][31];
}TLcdMPStatus;

void ViewMPStatus(uint8 hUser)
{
	TWin *pWin = WinOpenOnDesk();
	TLcdMPStatus *pCfgPara;
	PARA_WIN_STRUCT *pWinPara;
	TDCCfg *p;
	uint8 byI;
	
	CHECKPTR0(pWin);
	p=&pWin->iCfg;
	nFuncType = (int)hUser;
	p->fOnPaint = Onpaint;
	p->fOnTimeOut = StdTimeOut;
	pWin->hWinVar = MemAlloc(sizeof(TLcdMPStatus) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	pCfgPara	= (TLcdMPStatus *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	pWinPara	= (PARA_WIN_STRUCT *)pWin->hWinVar;
	for(byI=0;byI<WS_TXT_SIZE;byI++)
		pWinPara[byI].adwPara[2] = (size_t)pCfgPara->Buf[byI];
	SetWinStruct( p,g_wsTxt, ArraySize(g_wsTxt), 1 );
	WinOnActive(pWin);
}

static void Onpaint(HPARA hPara,int nPage)
{
	switch (nFuncType)
	{
	case 0: ViewMPPhaseLoss();	
		break;
	case 1: ViewMPRevPoarity();		
		break;
	case 2: ViewMPPhaseErr();	
		break;
	default:
		break;
	}
}

void ViewMPPhaseLoss()
{
	TWin *pWin = GetActiveWin();
	TLcdMPStatus *pCfg = (TLcdMPStatus *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	int nIndx = 0;
	uint8 status = mp_get_mpstatus(g_LCDMPNo,0);
	
	SetTxtStyle(0,PS_WIN_CENT);
	
	DF_sprintf(pCfg->Buf[nIndx++], "测量点:%d",g_LCDMPNo);
	DF_sprintf(pCfg->Buf[nIndx++], "" );
	DF_sprintf(pCfg->Buf[nIndx++], "A相断相:%s" ,(status & BIT0) ? "发生":"正常");
	DF_sprintf(pCfg->Buf[nIndx++], "B相断相:%s" ,(status & BIT1) ? "发生":"正常");
	DF_sprintf(pCfg->Buf[nIndx++], "C相断相:%s" ,(status & BIT2) ? "发生":"正常");
}

void ViewMPRevPoarity()
{
	TWin *pWin = GetActiveWin();
	TLcdMPStatus *pCfg = (TLcdMPStatus *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	int nIndx = 0;
	uint8 status = mp_get_mpstatus(g_LCDMPNo,1);
	
	SetTxtStyle(0,PS_WIN_CENT);
	
	DF_sprintf(pCfg->Buf[nIndx++], "测量点:%d",g_LCDMPNo);
	DF_sprintf(pCfg->Buf[nIndx++], "" );
	DF_sprintf(pCfg->Buf[nIndx++], "A相极性:%s" ,(status & BIT0) ? "发生":"正常");
	DF_sprintf(pCfg->Buf[nIndx++], "B相极性:%s" ,(status & BIT1) ? "发生":"正常");
	DF_sprintf(pCfg->Buf[nIndx++], "C相极性:%s" ,(status & BIT2) ? "发生":"正常");
}

void ViewMPPhaseErr()
{
	TWin *pWin = GetActiveWin();
	TLcdMPStatus *pCfg = (TLcdMPStatus *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	int nIndx = 0;
	uint8 status = mp_get_mpstatus(g_LCDMPNo,2);
	
	SetTxtStyle(0,PS_WIN_CENT);
	
	DF_sprintf(pCfg->Buf[nIndx++], "测量点:%d",g_LCDMPNo);
	DF_sprintf(pCfg->Buf[nIndx++], "" );
	DF_sprintf(pCfg->Buf[nIndx++], "电压逆相序:%s" ,status ? "发生":"正常");
}


