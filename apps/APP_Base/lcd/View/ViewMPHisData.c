///////////////////////////////////////////////////////////////
//	文 件 名 : ViewMPHisData.c 
//	文件功能 : 查看计量点历史日数据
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
extern BOOL mp_CSGGetMPPara(uint16 wMPNo,uint32 dwFlag,uint32 *pPara);
static void OnHisDataPaint3(HPARA hPara,int nPage);//多功能表
static void OnDestroy(HPARA hPara);
extern const WIN_STRUCT g_wsTxt[WS_TXT_SIZE];
extern uint8 byLineShow;
extern uint32 g_dwLcdMins;
typedef struct TLcdHisData{
	char Buf[WS_TXT_SIZE][31];
}TLcdHisData;
///////////////////////////////////////////////////////////////
void MeterHisData(void)
{
TWin *pWin=WinOpenOnDesk();
TLcdHisData *pCfgPara;
PARA_WIN_STRUCT *pWinPara;
TDCCfg *p;
uint8 byI;

	CHECKPTR0(pWin);
	p = &(pWin->iCfg);
//	mp_CSGGetMPPara(g_LCDMPNo,BIT5,&dwMPType);
//	if (dwMPType == 2)
	{
		p->fOnPaint  = OnHisDataPaint3;
	}
//	else 
//	{
//		p->fOnPaint  = OnHisDataPaint1;
//	}
//	p->hObj = (HPARA)g_LCDMPNo;
	p->fOnDestroy = OnDestroy;
//	p->fOnKey = OnCycleKey;
	pWin->hWinVar = MemAlloc(sizeof(TLcdHisData) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	pCfgPara	= (TLcdHisData *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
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

static void readHisDData(DATA_SET_UNION *uDataSet,uint32 di,uint8 type)
{
TTime time;
uint16 wMPNo = g_LCDMPNo;

	Min2Time(g_dwLcdMins,&time);
	if(!cache_checkIn(wMPNo,0x0D,di,g_dwLcdMins*60))
	{
		readRecord(wMPNo,g_dwLcdMins*60,(g_dwLcdMins+1440)*60,0x0D,di,2,0);
	}
    mpReadDData(wMPNo,type,&time,di,(HPARA)uDataSet);
}

void OnHisDataPaint3(HPARA hPara,int nPage)
{
TWin *pWin=GetActiveWin();
TLcdHisData *pCfg=(TLcdHisData *)(((size_t)pWin->hWinVar)+ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nInd = 0;
uint32 dwValue=0;
TTime time,time1;
uint16 w;
const char *FVDec[] = {"总","尖","峰","平","谷",};
int32 lData;
DATA_SET_UNION uDataSet;
char szTmp[10];
BOOL bRc = FALSE;
	
	if((!csg_mp_IsValid(g_LCDMPNo))&&(g_LCDMPNo != 0))
	{
		SetPageMax(1);
		DF_sprintf( pCfg->Buf[nInd++], "" );
		DF_sprintf( pCfg->Buf[nInd++], "" );
		DF_sprintf( pCfg->Buf[nInd++], "   日数据 " );
		DF_sprintf( pCfg->Buf[nInd++], "" );
		DF_sprintf( pCfg->Buf[nInd++], "该计量点无效!" );
		DF_sprintf( pCfg->Buf[nInd++], "" );
		DF_sprintf( pCfg->Buf[nInd++], "" );
		return;
	}
	SetPageMax(12);
	dwValue = 0;
	byLineShow = 0;
	Min2Time(g_dwLcdMins,&time);
	if (0 == nPage)
	{
		SetLineInfo(FONT16,1);
		SetTxtStyle( 0, PS_WIN_LEFT );
        DF_sprintf( pCfg->Buf[nInd++], "正向有功电能示值 KWh" );
		memset((uint8*)&uDataSet,0,sizeof(uDataSet));
        //mpReadDData(wMPNo,MTP_DCI,&time,0x050601FF,(HPARA)&uDataSet);
		readHisDData(&uDataSet,0x050601FF,MTP_DCI);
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
		//mpReadDData(wMPNo,MTP_DCI,&time,0x050603FF,(HPARA)&uDataSet);
		readHisDData(&uDataSet,0x050603FF,MTP_DCI);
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
		//mpReadDData(wMPNo,MTP_DCI,&time,0x050602FF,(HPARA)&uDataSet);
		readHisDData(&uDataSet,0x050602FF,MTP_DCI);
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
		//mpReadDData(wMPNo,MTP_DCI,&time,0x050604FF,(HPARA)&uDataSet);
		readHisDData(&uDataSet,0x050604FF,MTP_DCI);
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
		//mpReadDData(wMPNo,MTP_DCI,&time,0x050605FF,(HPARA)&uDataSet);
		readHisDData(&uDataSet,0x050605FF,MTP_DCI);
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
		//mpReadDData(wMPNo,MTP_DCI,&time,0x050606FF,(HPARA)&uDataSet);
		readHisDData(&uDataSet,0x050606FF,MTP_DCI);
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
		//mpReadDData(wMPNo,MTP_DCI,&time,0x050607FF,(HPARA)&uDataSet);
		readHisDData(&uDataSet,0x050607FF,MTP_DCI);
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
		//mpReadDData(wMPNo,MTP_DCI,&time,0x050608FF,(HPARA)&uDataSet);
		readHisDData(&uDataSet,0x050608FF,MTP_DCI);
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
        //mpReadDData(wMPNo,MTP_XL,&time,0x050609FF,(HPARA)&uDataSet);
		readHisDData(&uDataSet,0x050609FF,MTP_XL);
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
        //mpReadDData(wMPNo,MTP_XL,&time,0x050609FF,(HPARA)&uDataSet);
		readHisDData(&uDataSet,0x05060AFF,MTP_XL);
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
        //mpReadDData(wMPNo,MTP_XL,&time,0x05060BFF,(HPARA)&uDataSet);
		readHisDData(&uDataSet,0x05060BFF,MTP_XL);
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
        //mpReadDData(wMPNo,MTP_XL,&time,0x05060BFF,(HPARA)&uDataSet);
		readHisDData(&uDataSet,0x05060CFF,MTP_XL);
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
