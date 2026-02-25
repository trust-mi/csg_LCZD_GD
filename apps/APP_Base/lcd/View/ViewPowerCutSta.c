///////////////////////////////////////////////////////////////
//	文 件 名 : ViewPowerCutSta.c
//	文件功能 : 停电统计
//	作    者 : 终端软件
//	创建时间 : 2025年10月05日
//	项目名称 : 南网基础应用
//	操作系统 : 
//	备    注 : 
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
static void OnPaint(HPARA hPara,int nPage);
static void OnDestroy(HPARA hPara);
static void PowerCutCurrent();
static void PowerCutDay();
static void PowerCutMonth();
static void LCDReadRSta(uint8 byNo,uint32 dwTime,uint32 *pData);
static int nType;
extern uint8 byLineShow;
extern uint32 g_dwLcdMins;
extern const WIN_STRUCT g_wsTxt[WS_TXT_SIZE];

typedef struct _TLcdPowerCut{
	char Buf[WS_TXT_SIZE][31];
}TLcdPowerCut;

void ViewPowerCut(HPARA hUser)
{	
TWin *pWin = WinOpenOnDesk();
TDCCfg *p;
TLcdPowerCut *pCfgPara;
PARA_WIN_STRUCT *pWinPara;
uint8 byI;

	CHECKPTR0( pWin );
	p=&pWin->iCfg;
	SetLineInfoEx(FONT16, 0, p );
	nType = (int)(size_t)hUser;
	p->fOnPaint  = OnPaint;
	p->fOnDestroy = OnDestroy;
	pWin->hWinVar = MemAlloc(sizeof(TLcdPowerCut) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	pCfgPara	= (TLcdPowerCut *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	pWinPara	= (PARA_WIN_STRUCT *)pWin->hWinVar;
	for(byI=0;byI<WS_TXT_SIZE;byI++)
	{
		pWinPara[byI].adwPara[2] = (size_t)pCfgPara->Buf[byI];
	}
	SetWinStruct( p, g_wsTxt, ArraySize(g_wsTxt), 1 );
	WinOnActive(pWin);
}

void OnDestroy(HPARA hPara)
{
	byLineShow = 0;
}

void OnPaint(HPARA hPara,int nPage)
{
	switch(nType)
	{
	default:
	case POWER_CUT_CUR:	PowerCutCurrent();	break;
	case POWER_CUT_DAY: PowerCutDay();		break;
	case POWER_CUT_MON: PowerCutMonth();	break;
	}
}
/************************************************************************/
/* 查看当前停电统计数据                                                 */
/************************************************************************/
void PowerCutCurrent()
{
TWin *pWin = GetActiveWin();
TLcdPowerCut *pCfg = (TLcdPowerCut *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nIndex = 0;
uint32 dwData[2] = {0};

		SetTxtStyle( 0, 0|PS_WIN_LEFT );
		LCDReadRSta(0,0,dwData);
		DF_sprintf(pCfg->Buf[nIndex++],"  当日当月停电统计");
		DF_sprintf(pCfg->Buf[nIndex++],"    ");
		DF_sprintf(pCfg->Buf[nIndex++],"当日停电次数:%05d次",dwData[0]);
		DF_sprintf(pCfg->Buf[nIndex++],"累计时间:    %05d分",dwData[1]);
		DF_sprintf(pCfg->Buf[nIndex++],"    ");
		LCDReadRSta(1,0,dwData);
		DF_sprintf(pCfg->Buf[nIndex++],"当月停电次数:%05d次",dwData[0]);
		DF_sprintf(pCfg->Buf[nIndex++],"累计时间:    %05d分",dwData[1]);
}

void LCDReadRSta(uint8 byNo,uint32 dwTime,uint32 *pData)
{//byNo 0日冻结；1月冻结
TTime tTime;
//uint32 dwData,dwData1,dwData2;
BOOL nRT;

 	if(0 == dwTime)
 	{
 		nRT = sys_ReadRSta(7,byNo,&pData[0]);
 		nRT = sys_ReadRSta(6,byNo,&pData[1]);
 	}
 	else
 	{
 		Min2Time(dwTime,&tTime);
 		if(byNo)
 		{
#if(HIS_ST_SAVETIME == YES)
			if(tTime.Mon == 12) 
			{
				tTime.Mon = 1;
				tTime.wYear ++ ;
			}
			else
				tTime.Mon ++ ;
#endif
 			nRT = sys_ReadMStaMM(MTP_STA,&tTime,7,(uint8 *)&pData[0]);
			nRT = sys_ReadMStaMM(MTP_STA,&tTime,6,(uint8 *)&pData[1]);
 		}
 		else
 		{
#if(HIS_ST_SAVETIME == YES)
			Min2Time((dwTime+1440),&tTime);
#endif
			nRT = sys_ReadDStaMM(MTP_STA,&tTime,7,(uint8 *)&pData[0]);
 			nRT = sys_ReadDStaMM(MTP_STA,&tTime,6,(uint8 *)&pData[1]);
 		}
 	}
 	if(!nRT)
 	{
 		pData[0] = 0x00;
 		pData[1] = 0x00;
 	}
}
/************************************************************************/
/* 查看历史日停电统计数据                                               */
/************************************************************************/
void PowerCutDay()
{
TWin *pWin = GetActiveWin();
TLcdPowerCut *pCfg = (TLcdPowerCut *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nIndex = 0;
uint32 dwData[2]={0};

	SetTxtStyle( 0, 0|PS_WIN_LEFT );
	LCDReadRSta(0,g_dwLcdMins,dwData);
	DF_sprintf(pCfg->Buf[nIndex++]," 历史日停电统计数据");
	DF_sprintf(pCfg->Buf[nIndex++]," ");
	DF_sprintf(pCfg->Buf[nIndex++],"停电次数: %05d",dwData[0]);
	DF_sprintf(pCfg->Buf[nIndex++],"累计时间: %05d 分",dwData[1]);
}
/************************************************************************/
/* 查看历史月停电统计数据                                               */
/************************************************************************/
void PowerCutMonth()
{
TWin *pWin = GetActiveWin();
TLcdPowerCut *pCfg = (TLcdPowerCut *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nIndex = 0;
uint32 dwData[2]={0};

	SetTxtStyle( 0, 0|PS_WIN_LEFT );
	LCDReadRSta(1,g_dwLcdMins,dwData);
	DF_sprintf(pCfg->Buf[nIndex++]," 历史月停电统计数据");
	DF_sprintf(pCfg->Buf[nIndex++]," ");
	DF_sprintf(pCfg->Buf[nIndex++],"停电次数 : %05d",dwData[0]);
	DF_sprintf(pCfg->Buf[nIndex++],"累计时间 : %05d 分",dwData[1]);
}
