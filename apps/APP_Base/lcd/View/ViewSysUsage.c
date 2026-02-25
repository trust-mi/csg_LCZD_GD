///////////////////////////////////////////////////////////////
//	文 件 名 : ViewSysUsage.c
//	文件功能 : 显示系统使用信息
//	作    者 : 终端软件
//	创建时间 : 2025年10月05日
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
#include "csgFunc.h"
extern const WIN_STRUCT g_wsTxt[WS_TXT_SIZE];
void ViewSysUsage(HPARA hUser);
void ViewCPUusage();
void ViewRAMusage();
void ViewROMusage();
static void Onpaint(HPARA hPara,int nPage);
static int nFuncType;

typedef struct _TLcdSysUsage{
	char Buf[WS_TXT_SIZE][31];
}TLcdSysUsage;

void ViewSysUsage(HPARA hUser)
{
TWin *pWin = WinOpenOnDesk();
TLcdSysUsage *pCfgPara;
PARA_WIN_STRUCT *pWinPara;
TDCCfg *p;
uint8 byI;

	CHECKPTR0(pWin);
	p=&pWin->iCfg;
	nFuncType = (int)(size_t)hUser;
	p->fOnPaint = Onpaint;
	p->fOnTimeOut = StdTimeOut;
	pWin->hWinVar = MemAlloc(sizeof(TLcdSysUsage) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	pCfgPara	= (TLcdSysUsage *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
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
	case 0: ViewCPUusage();	
		break;
	case 1: ViewRAMusage();		
		break;
	case 2: ViewROMusage();	
		break;
	default:
		break;
	}
}

void ViewCPUusage()
{
TWin *pWin = GetActiveWin();
TLcdSysUsage *pCfg = (TLcdSysUsage *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nIndx = 0;
uint16 tmp=calculate_cpu_usage();

	SetTxtStyle(0,PS_WIN_CENT);
	DF_sprintf(pCfg->Buf[nIndx++], "" );
	DF_sprintf(pCfg->Buf[nIndx++], "" );
	DF_sprintf(pCfg->Buf[nIndx++], "" );
	sprintf(pCfg->Buf[nIndx++],"CPU占用率:%d.%02d%%",tmp/100,tmp%100);
}

void ViewRAMusage()
{
TWin *pWin = GetActiveWin();
TLcdSysUsage *pCfg = (TLcdSysUsage *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nIndx = 0;
uint16 tmp=calculate_memory_usage(NULL);

	SetTxtStyle(0,PS_WIN_CENT);
	DF_sprintf(pCfg->Buf[nIndx++], "" );
	DF_sprintf(pCfg->Buf[nIndx++], "" );
	DF_sprintf(pCfg->Buf[nIndx++], "" );
	sprintf(pCfg->Buf[nIndx++],"内存占用率:%d.%02d%%",tmp/100,tmp%100);	
}

void ViewROMusage()
{
TWin *pWin = GetActiveWin();
TLcdSysUsage *pCfg = (TLcdSysUsage *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nIndx = 0;
uint16 tmp=calculate_disk_usage(NULL);

	SetTxtStyle(0,PS_WIN_CENT);
	DF_sprintf(pCfg->Buf[nIndx++], "" );
	DF_sprintf(pCfg->Buf[nIndx++], "" );
	DF_sprintf(pCfg->Buf[nIndx++], "" );
	sprintf(pCfg->Buf[nIndx++],"存储空间使用率: %d.%02d%%",tmp/100,tmp%100);
}
