///////////////////////////////////////////////////////////////
//	文 件 名 : ViewMPDayData.c 
//	文件功能 : 查看计量点日数据
//	作    者 : 终端软件
//	创建时间 : 2025年10月05日
//	项目名称 : 南网基础应用
//	操作系统 : 
//	备    注 : 
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
#include "csgFunc.h"

extern uint16 g_LCDMPNo;
extern void OnCycleKey(HPARA hPara,uint32 dwkey);
void OnDayDataPaint(HPARA hPara,int nPage);
static void OnDestroy(HPARA hPara);

extern const WIN_STRUCT g_wsTxt[WS_TXT_SIZE];
extern uint8 byLineShow;
extern uint32 g_dwLcdMins;
extern BOOL mpReadStepDCI(uint16 wMPNo,TTime *pTime,uint32 dwNo,uint32 *pCI);
typedef struct TLcdDayData{
	char Buf[WS_TXT_SIZE][31];
}TLcdDayData;
///////////////////////////////////////////////////////////////
void MeterDayData(void)
{
TWin *pWin=WinOpenOnDesk();
TLcdDayData *pCfgPara;
PARA_WIN_STRUCT *pWinPara;
TDCCfg *p;
uint8 byI;

	CHECKPTR0(pWin);
	p = &(pWin->iCfg);
	p->fOnPaint  = OnDayDataPaint;
//	p->hObj = (HPARA)g_LCDMPNo;
	p->fOnDestroy = OnDestroy;
//	p->fOnKey = OnCycleKey;
	pWin->hWinVar = MemAlloc(sizeof(TLcdDayData) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	pCfgPara	= (TLcdDayData *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	pWinPara	= (PARA_WIN_STRUCT *)pWin->hWinVar;
	for(byI=0;byI<WS_TXT_SIZE;byI++)
		pWinPara[byI].adwPara[2] = (size_t)pCfgPara->Buf[byI];
	SetWinStruct(p, g_wsTxt, WS_TXT_SIZE, 1);
	WinOnActive(pWin);
}

void OnDestroy(HPARA hPara)
{
	byLineShow = 0;
}

void OnDayDataPaint(HPARA hPara,int nPage)
{
TWin *pWin=GetActiveWin();
TLcdDayData *pCfg=(TLcdDayData *)(((size_t)pWin->hWinVar)+ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nInd = 0;
uint32 dwValue=0;
uint8 byI;
TTime time;
uint16 wMPNo = g_LCDMPNo;
const char *FVDec[] = {"总","尖","峰","平","谷"};
const char *PQDec[] = {"Ⅰ","Ⅱ"};
char szTmp[12];
BOOL bRc = FALSE;

	SetPageMax(3);
	if(csg_mp_IsValid(g_LCDMPNo))
		dwValue = 1;
    if(dwValue == 0)
	{
		DF_sprintf( pCfg->Buf[nInd++], "" );
		DF_sprintf( pCfg->Buf[nInd++], "" );
        DF_sprintf( pCfg->Buf[nInd++], "   日数据 " );
		DF_sprintf( pCfg->Buf[nInd++], "" );
        DF_sprintf( pCfg->Buf[nInd++], "该计量点无效!" );
		DF_sprintf( pCfg->Buf[nInd++], "" );
		DF_sprintf( pCfg->Buf[nInd++], "" );
		return; 
	}

	dwValue = 0;
	byLineShow = 0;
	Min2Time(g_dwLcdMins,&time);
	SetLineInfo(FONT16,1);	
	if(nPage == 0)
	{
		DF_sprintf( pCfg->Buf[nInd++], "正向有功总电量 KWh" );
		for(byI=0;byI<=4;byI++)
		{
			snprintf(szTmp,sizeof(szTmp),"    %s: ",FVDec[byI]);
			bRc = mpReadStepDCI(wMPNo,&time,byI,&dwValue);
			show_ddPoint(pCfg->Buf[nInd++],31,szTmp,(uint64)dwValue,2,LCD_DD_POINT,bRc);	
		}
		DF_sprintf( pCfg->Buf[nInd++], "时间%02d/%02d/%02d %02d:%02d", time.wYear%100,time.Mon, time.Day, time.Hour, time.Min );
	}
	if(nPage == 1)
	{
		DF_sprintf( pCfg->Buf[nInd++], "反向有功总电量 KWh" );
		for(byI=0;byI<=4;byI++)
		{
			snprintf(szTmp,sizeof(szTmp),"    %s: ",FVDec[byI]);
			bRc = mpReadStepDCI(wMPNo,&time,byI+5,&dwValue);
			show_ddPoint(pCfg->Buf[nInd++],31,szTmp,(uint64)dwValue,2,LCD_DD_POINT,bRc);
		}
		DF_sprintf( pCfg->Buf[nInd++], "时间%02d/%02d/%02d %02d:%02d", time.wYear%100,time.Mon, time.Day, time.Hour, time.Min );
	}
	if(nPage == 2)
	{
		for(byI=0;byI<=1;byI++)
		{
			DF_sprintf( pCfg->Buf[nInd++], "组合无功%s电量 KWh",PQDec[byI]);

			snprintf(szTmp,sizeof(szTmp),"总:");
			bRc = mpReadStepDCI(wMPNo,&time,10+byI*5,&dwValue);
			show_ddPoint(pCfg->Buf[nInd++],31,szTmp,(uint64)dwValue,2,LCD_DD_POINT,bRc);
			nInd++;
		}
		DF_sprintf( pCfg->Buf[nInd++], "时间%02d/%02d/%02d %02d:%02d", time.wYear%100,time.Mon, time.Day, time.Hour, time.Min );
	}
}
