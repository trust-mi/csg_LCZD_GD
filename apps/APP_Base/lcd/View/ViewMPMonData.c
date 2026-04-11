///////////////////////////////////////////////////////////////
//	文 件 名 : ViewMPMonData.c
//	文件功能 : 查看计量点月数据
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
extern BOOL mpReadStepMCI(uint16 wMPNo,TTime *pTime,uint32 dwNo,uint32 *pCI);
static void OnMonDataPaint(HPARA hPara,int nPage);
static void OnDestroy(HPARA hPara);
extern const WIN_STRUCT g_wsTxt[WS_TXT_SIZE];
extern uint8 byLineShow;
extern uint32 g_dwLcdMins;
typedef struct TLcdMonData{
	char Buf[WS_TXT_SIZE][31];
}TLcdMonData;
///////////////////////////////////////////////////////////////
void MeterMonData(void)
{
TWin *pWin=WinOpenOnDesk();
TLcdMonData *pCfgPara;
PARA_WIN_STRUCT *pWinPara;
TDCCfg *p;
uint8 byI;

	CHECKPTR0(pWin);
	p = &(pWin->iCfg);
	p->fOnPaint  = OnMonDataPaint;
//	p->hObj = (HPARA)g_LCDMPNo;
	p->fOnDestroy = OnDestroy;
	pWin->hWinVar = MemAlloc(sizeof(TLcdMonData) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	pCfgPara	= (TLcdMonData *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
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

static void readHisMMata(uint32 di,uint8 type,DATA_SET_UNION *uDataSet)
{
	TTime time,etime;
	uint16 wMPNo = g_LCDMPNo;
	uint32 dwmin;
	Min2Time(g_dwLcdMins,&time);
	Min2Time(g_dwLcdMins,&etime);
	etime.Mon++;
	if (etime.Mon > 12)
	{
		etime.wYear++;
		etime.Mon = 1;
	}
	dwmin = Time2Min(&etime);
	if(!cache_checkIn(wMPNo,0x0D,di,g_dwLcdMins*60))
	{
		readRecord(wMPNo,g_dwLcdMins*60,dwmin*60,0x0D,di,2,0);
	}
    mpReadMData(wMPNo,type,&time,di,(HPARA)uDataSet);
}

void OnMonDataPaint(HPARA hPara,int nPage)
{
TWin *pWin=GetActiveWin();
TLcdMonData *pCfg=(TLcdMonData *)(((size_t)pWin->hWinVar)+ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nInd = 0;
uint32 dwValue=0;
TTime time,time1;
uint16 wMPNo = g_LCDMPNo,w;
const char *FVDec[] = {"总","尖","峰","平","谷"};
DATA_SET_UNION uDataSet;
int32 lData;
char szTmp[10];
BOOL bRc=FALSE;

	SetPageMax(12);
	if(csg_mp_IsValid(wMPNo))
		dwValue = 1;
	else if(g_LCDMPNo == 0)
		dwValue = 1;
	if(dwValue == 0)
	{
		DF_sprintf( pCfg->Buf[nInd++], "" );
		DF_sprintf( pCfg->Buf[nInd++], "" );
		DF_sprintf( pCfg->Buf[nInd++], "   月数据 " );
		DF_sprintf( pCfg->Buf[nInd++], "" );
		DF_sprintf( pCfg->Buf[nInd++], "该计量点无效!" );
		DF_sprintf( pCfg->Buf[nInd++], "" );
		DF_sprintf( pCfg->Buf[nInd++], "" );
		return;
	}
	dwValue = 0;
	byLineShow = 0;
	Min2Time(g_dwLcdMins,&time);

	if (0 == nPage)
	{
		SetLineInfo(FONT16,1);
		SetTxtStyle( 0, PS_WIN_LEFT );
        DF_sprintf( pCfg->Buf[nInd++], "正向有功电能示值 KWh" );
		memset((uint8*)&uDataSet,0,sizeof(uDataSet));
        //mpReadMData(wMPNo,MTP_MCI,&time,0x0001FF01,(HPARA)&uDataSet);
		readHisMMata(0x0001FF01,MTP_MCI,&uDataSet);
		{
			for(w=0; w<OOP_FULL_RATES; w++)
			{
				snprintf(szTmp,sizeof(szTmp),"    %s: ",FVDec[w]);
				if(uDataSet.ent.validflag & (1<<w))
				{
					dwValue = uDataSet.ent.dd[w];
					bRc = TRUE;
				}
				show_ddPoint(pCfg->Buf[nInd++],31,szTmp,(uint64)dwValue,2,LCD_DD_POINT,bRc);
			}
		}
		DF_sprintf( pCfg->Buf[nInd++], "时间%02d/%02d/%02d %02d:%02d", time.wYear%100,time.Mon, time.Day, time.Hour, time.Min );
	}
	else if (1 == nPage)
	{
		SetLineInfo(FONT16,1);
		SetTxtStyle( 0, PS_WIN_LEFT );
        DF_sprintf( pCfg->Buf[nInd++], "组合无功1电能示值Kvarh" );
		memset((uint8*)&uDataSet,0,sizeof(uDataSet));
		//mpReadMData(wMPNo,MTP_MCI,&time,0x0003FF01,(HPARA)&uDataSet);
		readHisMMata(0x0003FF01,MTP_MCI,&uDataSet);
		{
			for(w=0; w<OOP_FULL_RATES; w++)
			{
				snprintf(szTmp,sizeof(szTmp),"    %s: ",FVDec[w]);
				if(uDataSet.ent.validflag & (1<<w))
				{
					bRc = TRUE;
					lData = (int32)uDataSet.ent.dd[w];
					if (lData < 0)
					{
						lData = (int32)(0-lData);
						snprintf(szTmp,sizeof(szTmp),"    %s: -",FVDec[w]);
					}
					else
						snprintf(szTmp,sizeof(szTmp),"    %s: ",FVDec[w]);
				}
				show_ddPoint(pCfg->Buf[nInd++],31,szTmp,(uint64)lData,2,LCD_DD_POINT,bRc);
			}
		}
		DF_sprintf( pCfg->Buf[nInd++], "时间%02d/%02d/%02d %02d:%02d", time.wYear%100,time.Mon, time.Day, time.Hour, time.Min );

	}
	else if (2 == nPage)
	{
		SetLineInfo(FONT16,1);
		SetTxtStyle( 0, PS_WIN_LEFT );
        DF_sprintf( pCfg->Buf[nInd++], "反向有功电能示值 KWh" );
		memset((uint8*)&uDataSet,0,sizeof(uDataSet));
		//mpReadMData(wMPNo,MTP_MCI,&time,0x0002FF01,(HPARA)&uDataSet);
		readHisMMata(0x0002FF01,MTP_MCI,&uDataSet);
		{
			for(w=0; w<OOP_FULL_RATES; w++)
			{
				snprintf(szTmp,sizeof(szTmp),"    %s: ",FVDec[w]);
				if(uDataSet.ent.validflag & (1<<w))
				{
					dwValue = uDataSet.ent.dd[w];
					bRc = TRUE;
				}
				show_ddPoint(pCfg->Buf[nInd++],31,szTmp,(uint64)dwValue,2,LCD_DD_POINT,bRc);
			}
		}
		DF_sprintf( pCfg->Buf[nInd++], "时间%02d/%02d/%02d %02d:%02d", time.wYear%100,time.Mon, time.Day, time.Hour, time.Min );

	}
	else if (3 == nPage)
	{
		SetLineInfo(FONT16,1);
		SetTxtStyle( 0, PS_WIN_LEFT );
        DF_sprintf( pCfg->Buf[nInd++], "组合无功2电能示值Kvarh" );
		memset((uint8*)&uDataSet,0,sizeof(uDataSet));
		//mpReadMData(wMPNo,MTP_MCI,&time,0x0004FF01,(HPARA)&uDataSet);
		readHisMMata(0x0004FF01,MTP_MCI,&uDataSet);
		{
			for(w=0; w<OOP_FULL_RATES; w++)
			{
				snprintf(szTmp,sizeof(szTmp),"    %s: ",FVDec[w]);
				if(uDataSet.ent.validflag & (1<<w))
				{
					bRc = TRUE;
					lData = (int32)uDataSet.ent.dd[w];
					if (lData < 0)
					{
						lData = (int32)(0-lData);
						snprintf(szTmp,sizeof(szTmp),"    %s: -",FVDec[w]);
					}
					else
						snprintf(szTmp,sizeof(szTmp),"    %s: ",FVDec[w]);
				}
				show_ddPoint(pCfg->Buf[nInd++],31,szTmp,(uint64)lData,2,LCD_DD_POINT,bRc);
			}
		}
		DF_sprintf( pCfg->Buf[nInd++], "时间%02d/%02d/%02d %02d:%02d", time.wYear%100,time.Mon, time.Day, time.Hour, time.Min );
	}
	else if (4 == nPage)
	{
		SetLineInfo(FONT16,1);
		SetTxtStyle( 0, PS_WIN_LEFT );
        DF_sprintf( pCfg->Buf[nInd++], "  一象限无功 Kvarh" );
		memset((uint8*)&uDataSet,0,sizeof(uDataSet));
		//mpReadMData(wMPNo,MTP_MCI,&time,0x0005FF01,(HPARA)&uDataSet);
		readHisMMata(0x0005FF01,MTP_MCI,&uDataSet);
		{
			for(w=0; w<OOP_FULL_RATES; w++)
			{
				snprintf(szTmp,sizeof(szTmp),"    %s: ",FVDec[w]);
				if(uDataSet.ent.validflag & (1<<w))
				{
					dwValue = uDataSet.ent.dd[w];
					bRc = TRUE;
				}
				show_ddPoint(pCfg->Buf[nInd++],31,szTmp,(uint64)dwValue,2,LCD_DD_POINT,bRc);
			}
		}
		DF_sprintf( pCfg->Buf[nInd++], "时间%02d/%02d/%02d %02d:%02d", time.wYear%100,time.Mon, time.Day, time.Hour, time.Min );
	}
	else if (5 == nPage)
	{
		SetLineInfo(FONT16,1);
		SetTxtStyle( 0, PS_WIN_LEFT );
        DF_sprintf( pCfg->Buf[nInd++], "  二象限无功 Kvarh" );
		memset((uint8*)&uDataSet,0,sizeof(uDataSet));
		//mpReadMData(wMPNo,MTP_MCI,&time,0x0006FF01,(HPARA)&uDataSet);
		readHisMMata(0x0006FF01,MTP_MCI,&uDataSet);
		{
			for(w=0; w<OOP_FULL_RATES; w++)
			{
				snprintf(szTmp,sizeof(szTmp),"    %s: ",FVDec[w]);
				if(uDataSet.ent.validflag & (1<<w))
				{
					dwValue = uDataSet.ent.dd[w];
					bRc = TRUE;
				}
				show_ddPoint(pCfg->Buf[nInd++],31,szTmp,(uint64)dwValue,2,LCD_DD_POINT,bRc);
			}
		}
		DF_sprintf( pCfg->Buf[nInd++], "时间%02d/%02d/%02d %02d:%02d", time.wYear%100,time.Mon, time.Day, time.Hour, time.Min );
	}
	else if (6 == nPage)
	{
		SetLineInfo(FONT16,1);
		SetTxtStyle( 0, PS_WIN_LEFT );
        DF_sprintf( pCfg->Buf[nInd++], "  三象限无功 Kvarh" );
		memset((uint8*)&uDataSet,0,sizeof(uDataSet));
		//mpReadMData(wMPNo,MTP_MCI,&time,0x0007FF01,(HPARA)&uDataSet);
		readHisMMata(0x0007FF01,MTP_MCI,&uDataSet);
		{
			for(w=0; w<OOP_FULL_RATES; w++)
			{
				snprintf(szTmp,sizeof(szTmp),"    %s: ",FVDec[w]);
				if(uDataSet.ent.validflag & (1<<w))
				{
					dwValue = uDataSet.ent.dd[w];
					bRc = TRUE;
				}
				show_ddPoint(pCfg->Buf[nInd++],31,szTmp,(uint64)dwValue,2,LCD_DD_POINT,bRc);
			}
		}
		DF_sprintf( pCfg->Buf[nInd++], "时间%02d/%02d/%02d %02d:%02d", time.wYear%100,time.Mon, time.Day, time.Hour, time.Min );
	}
	else if (7 == nPage)
	{
		SetLineInfo(FONT16,1);
		SetTxtStyle( 0, PS_WIN_LEFT );
        DF_sprintf( pCfg->Buf[nInd++], "  四象限无功 Kvarh" );
		memset((uint8*)&uDataSet,0,sizeof(uDataSet));
		//mpReadMData(wMPNo,MTP_MCI,&time,0x0008FF01,(HPARA)&uDataSet);
		readHisMMata(0x0008FF01,MTP_MCI,&uDataSet);
		{
			for(w=0; w<OOP_FULL_RATES; w++)
			{
				snprintf(szTmp,sizeof(szTmp),"    %s: ",FVDec[w]);
				if(uDataSet.ent.validflag & (1<<w))
				{
					dwValue = uDataSet.ent.dd[w];
					bRc = TRUE;
				}
				show_ddPoint(pCfg->Buf[nInd++],31,szTmp,(uint64)dwValue,2,LCD_DD_POINT,bRc);
			}
		}
		DF_sprintf( pCfg->Buf[nInd++], "时间%02d/%02d/%02d %02d:%02d", time.wYear%100,time.Mon, time.Day, time.Hour, time.Min );
	}
	else if (8 == nPage)
	{
		SetLineInfo(FONT16,1);
		SetTxtStyle( 0, PS_WIN_LEFT );
        DF_sprintf( pCfg->Buf[nInd++], "正向有功最大需量" );
		memset((uint8*)&uDataSet,0,sizeof(uDataSet));
        //mpReadDData(wMPNo,MTP_MXL,&time,0x0101FF01,(HPARA)&uDataSet);
		readHisMMata(0x0101FF01,MTP_MXL,&uDataSet);
		{
			for(w=0; w<OOP_FULL_RATES; w++)
			{
				snprintf(szTmp,sizeof(szTmp),"%s:",FVDec[w]);
				if(uDataSet.dxt.validflag & (1<<w))
					bRc = TRUE;
				Sec2Time(uDataSet.dxt.xl_val[w].dwTime,&time1);
				show_xlInfo(pCfg->Buf[nInd++],31,szTmp,uDataSet.dxt.xl_val[w].dwValue,time1,bRc);
			}
		}		
		DF_sprintf( pCfg->Buf[nInd++], "时间%02d/%02d/%02d %02d:%02d", time.wYear%100,time.Mon, time.Day, time.Hour, time.Min );
	}
	else if (9 == nPage)
	{
		SetLineInfo(FONT16,1);
		SetTxtStyle( 0, PS_WIN_LEFT );
        DF_sprintf( pCfg->Buf[nInd++], "反向有功最大需量" );
		memset((uint8*)&uDataSet,0,sizeof(uDataSet));
        //mpReadDData(wMPNo,MTP_MXL,&time,0x0101FF01,(HPARA)&uDataSet);
		readHisMMata(0x0102FF01,MTP_MXL,&uDataSet);
		{
			for(w=0; w<OOP_FULL_RATES; w++)
			{
				snprintf(szTmp,sizeof(szTmp),"%s:",FVDec[w]);
				if(uDataSet.dxt.validflag & (1<<w))
					bRc = TRUE;
				Sec2Time(uDataSet.dxt.xl_val[w].dwTime,&time1);
				show_xlInfo(pCfg->Buf[nInd++],31,szTmp,uDataSet.dxt.xl_val[w].dwValue,time1,bRc);
			}
		}		
		DF_sprintf( pCfg->Buf[nInd++], "时间%02d/%02d/%02d %02d:%02d", time.wYear%100,time.Mon, time.Day, time.Hour, time.Min );				
	}
	else if (10 == nPage)
	{
		SetLineInfo(FONT16,1);
		SetTxtStyle( 0, PS_WIN_LEFT );
        DF_sprintf( pCfg->Buf[nInd++], "无功1最大需量" );
		memset((uint8*)&uDataSet,0,sizeof(uDataSet));
        //mpReadDData(wMPNo,MTP_DCI,&time,0x0103FF01,(HPARA)&uDataSet);
		readHisMMata(0x0103FF01,MTP_MXL,&uDataSet);
		{
			for(w=0; w<1; w++)
			{
				snprintf(szTmp,sizeof(szTmp),"%s:",FVDec[w]);
				if(uDataSet.dxt.validflag & (1<<w))
					bRc = TRUE;
				Sec2Time(uDataSet.dxt.xl_val[w].dwTime,&time1);
				show_xlInfo(pCfg->Buf[nInd++],31,szTmp,uDataSet.dxt.xl_val[w].dwValue,time1,bRc);
			}
			DF_sprintf( pCfg->Buf[nInd++], "时间%02d/%02d/%02d %02d:%02d", time.wYear%100,time.Mon, time.Day, time.Hour, time.Min );
		}
	}
	else if (11 == nPage)
	{
		SetLineInfo(FONT16,1);
		SetTxtStyle( 0, PS_WIN_LEFT );
        DF_sprintf( pCfg->Buf[nInd++], "无功2最大需量" );
		memset((uint8*)&uDataSet,0,sizeof(uDataSet));
        //mpReadDData(wMPNo,MTP_DCI,&time,0x0103FF01,(HPARA)&uDataSet);
		readHisMMata(0x0104FF01,MTP_MXL,&uDataSet);
		{
			for(w=0; w<1; w++)
			{
				snprintf(szTmp,sizeof(szTmp),"%s:",FVDec[w]);
				if(uDataSet.dxt.validflag & (1<<w))
					bRc = TRUE;
				Sec2Time(uDataSet.dxt.xl_val[w].dwTime,&time1);
				show_xlInfo(pCfg->Buf[nInd++],31,szTmp,uDataSet.dxt.xl_val[w].dwValue,time1,bRc);
			}
			DF_sprintf( pCfg->Buf[nInd++], "时间%02d/%02d/%02d %02d:%02d", time.wYear%100,time.Mon, time.Day, time.Hour, time.Min );
		}
	}
}
