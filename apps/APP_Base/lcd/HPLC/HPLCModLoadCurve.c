///////////////////////////////////////////////////////////////
//	文 件 名 : ModLoadCurve.c 
//	文件功能 : 模块负荷曲线
//	作    者 : 终端软件
//	创建时间 : 2025年10月24日
//	项目名称 : 南网基础应用
//	操作系统 : 
//	备    注 :
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
extern BOOL mpReadCurvData(uint16 wMPNo,uint8 byType,TTime *pTime,uint32 dwID,HPARA hData);
extern void MeterSelectMp(HPARA hPara);
extern BOOL Task_Check(uint16 wTaskNo);
extern void SetCurvInfo(HPARA hUser);
extern WIN_STRUCT g_hplc_wsTxt[WS_TXT_SIZE];
extern uint16 g_LCDMPNo;
static void SetModuleSta(HPARA hPara);
static uint32 dataDI;
static uint8 curvNum;
static TTime gtTime;
static void OnPaint(HPARA hPara,int nPage);
static void OnCreate(HPARA hPara);
 
typedef struct HPLC_CURVE_TYPE{
	uint32	oad;
	uint8	startno;
	uint8	byDotNum; //小数点位数
	char	*pDesc;
	char	*pUnit;
}HPLC_CURVE_TYPE;

const WIN_STRUCT g_wsCURVE[]=
{
	{CT_FIXED_MENU, 0 ,0,0, "数据查询",			NULL, SetCurvInfo,		NULL, 0},
	{CT_FIXED_MENU, 0 ,0,0, "模块采集开关设置",	NULL, SetModuleSta,	    NULL, 0},
};

void ModLoadCurve(void)
{
TWin *pWin = WinOpenOnDesk();
TDCCfg *p;
	
	CHECKPTR0( pWin );
	p=&pWin->iCfg;
	SetLineInfoEx(FONT16, 1, p );
	SetWinStruct( p, g_wsCURVE, ArraySize(g_wsCURVE), 1 );
	WinOnActive(pWin);
}

/************************分界线*******************************/
static void OnBtnOk(HPARA hObj);
static void OnSwitchSet(HPARA hObj);

typedef struct _TLcdCjSwitch{
	TListCtrl cjSwitch;
}TLcdCjSwitch;

const WIN_STRUCT g_wsMODSTA[] = 
{
	{CT_STATIC, 6|PS_ROW_CENT,0,0, "采集开关:", NULL, NULL, NULL, 0},
	{CT_LISTCTRL,6,9,10, NULL,	NULL, OnSwitchSet, NULL, 0},

	{CT_BTN_OK,		12,PS_WIN_LEFT|6,6, "启动",	NULL, OnBtnOk, NULL, 0},
	{CT_BTN_CANCEL,	12,PS_WIN_CENT|6,6, "取消",NULL, NULL, NULL, 0},
};

static void OnSwitchSet(HPARA hObj)
{
	TListInfo *p=(TListInfo *)hObj;
	
	switch(p->nSelectID)
	{
	case 0: p->pszMsg = "  关 闭  ";	break;
	case 1: p->pszMsg = "  打 开  ";	break;
	}
}

static void OnBtnOk(HPARA hObj)
{
	TWin *pWin=GetActiveWin();
	TLcdCjSwitch *pLcdCfg=(TLcdCjSwitch *)(((size_t)pWin->hWinVar)+ArraySize(g_wsMODSTA)*sizeof(PARA_WIN_STRUCT));
	uint8 buf;
	
	if(pLcdCfg->cjSwitch.nSelectID)
		buf = 1;
	else
		buf = 0;
	if(sys_CSGxxParaWrite(0,0xE0001207,&buf,1))
	{
		MsgBox( "提示","修改失败!" );	
		os_Sleep(2000);
		WinClose();
	}
}

void SetModuleSta(HPARA hPara)
{
	TWin *pWin;
	TDCCfg *p;
	TLcdCjSwitch *pLcdCfg;
	PARA_WIN_STRUCT *pWinPara;
	uint8 buf;
	
	pWin=WinOpenOnDesk();
	if(NULL==pWin)
		return ;
	pWin->hWinVar = MemAlloc(sizeof(TLcdCjSwitch) + ArraySize(g_wsMODSTA)*sizeof(PARA_WIN_STRUCT));
	pLcdCfg	= (TLcdCjSwitch *)(((size_t)pWin->hWinVar) + ArraySize(g_wsMODSTA)*sizeof(PARA_WIN_STRUCT));
	pWinPara	= (PARA_WIN_STRUCT *)pWin->hWinVar;
	
	pWinPara[1].adwPara[1] = (size_t)&(pLcdCfg->cjSwitch);
	
	if(sys_CSGxxParaRead(0,0xE0001207,&buf,1)==CSG_PARAM_SUCCESS)
		pLcdCfg->cjSwitch.nSelectID = buf&BIT0;
	else
		pLcdCfg->cjSwitch.nSelectID = 0;
	pLcdCfg->cjSwitch.nMaxNum = 2;
	
	p=&pWin->iCfg;
	SetLineInfoEx(FONT16, 0, p );
	SetWinStruct( p, g_wsMODSTA, ArraySize(g_wsMODSTA), 1 );
	WinOnActive(pWin);
}

/************************分界线*******************************/

void ViewHAPPCurve(uint16 mpno,uint32 di,TTime tTime,uint8 num)
{
TWin *pWin=WinOpenOnDesk();
TDCCfg *p;
	
	CHECKPTR0(pWin);
	p = &(pWin->iCfg);
	p->fOnPaint  = OnPaint;
	p->fOnCreate = OnCreate;
	g_LCDMPNo = mpno;
	dataDI = di;
	memcpy(&gtTime,&tTime,sizeof(TTime));
	curvNum = num;
	SetWinStruct(p, g_hplc_wsTxt, WS_TXT_SIZE, 1);
	WinOnActive(pWin);
}

void OnCreate(HPARA hPara)
{
// 	uint8 byI;
// 	uint32 dwMin = Time2Min(&gtTime);
// 
// 	dwMin = (dwMin / 15) * 15;
// 	for (byI = 0;byI < dwNO;byI++)
// 	{
// 		dwMin = dwMin + byI*15;
// 		if(!cache_checkIn(MpNo,0x0D,DI,dwMin*60))
// 		{
// 			readRecord(MpNo,dwMin*60,(dwMin+12*15)*60,0x0D,DI,2,0);
// 		}
// 	}
	SetPageMax(curvNum);
}

void OnPaint(HPARA hPara,int nPage)
{
	TTime pTime;
	int nIndx = 0;
	DATA_SET_UNION uDataSet;
	char *szIsp[] = {"电压","电流","有功功率","无功功率","功率因数","有功无功电量","象限无功电量","有无功需量"};
	uint8 type[] = {MTP_AI_VOL,MTP_AI_CUR,MTP_AI_PWR,MTP_AI_PWR,MTP_AI_PF,MTP_AI_EN4,MTP_AI_EN4,MTP_AI_PWR};
	char *sztmp1[] = {"正有","反有","正无","反无"};
	char *sztmp2[] = {"一","二","三","四"};
	uint32 dwMin = Time2Min(&gtTime),dwData;
	uint8 byID,num;
	BOOL  bNegative=FALSE;

	dwMin += nPage*15;
	Min2Time(dwMin,&pTime);
	SetTxtStyle(0,PS_WIN_LEFT);
	SetLineInfo(FONT16,1);

	if(!cache_checkIn(g_LCDMPNo,0x0D,dataDI,dwMin*60))
	{//一次读12个
		readRecord(g_LCDMPNo,dwMin*60,(dwMin+12*15)*60,0x0D,dataDI,2,0);
	}

	DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"      %s %d/%d",szIsp[LHBYTE(dataDI)-1],(nPage+1),curvNum);
	DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"数据时间:%04d-%02d-%02d %02d:%02d", pTime.wYear, pTime.Mon, pTime.Day, pTime.Hour ,pTime.Min);
	memset(&uDataSet,0,sizeof(DATA_SET_UNION));
	if (mpReadCurvData((uint16)g_LCDMPNo,type[LHBYTE(dataDI)-1],&pTime,dataDI,(HPARA)&uDataSet))
	{
		switch(type[LHBYTE(dataDI)-1])
		{
		case MTP_AI_EN4:
			for (byID = 0;byID < 4;byID++)
			{
				bNegative = FALSE;
				if (uDataSet.den4t.validflag & (1<<byID))
				{
					if ((int32)uDataSet.den4t.data[byID] < 0)
					{
						dwData = (uint32)(0-uDataSet.den4t.data[byID]);
						bNegative = TRUE;
					}
					else
					{
						dwData = (int32)uDataSet.den4t.data[byID];
					}
					if(LHBYTE(dataDI) == 6)
						DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"%s:%c%d.%02d",sztmp1[byID],bNegative?'-':' ',dwData/100, dwData%100);
					else
						DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"%s象限:%c%d.%02d",sztmp2[byID],bNegative?'-':' ',dwData/100, dwData%100);
				}
			}
			break;
		case MTP_AI_VOL:
			for (byID = 0;byID < 3;byID++)
			{
//				app_Trace("vol %u %u %u %X",(uint16)uDataSet.dvt.vol_val[0],(uint16)uDataSet.dvt.vol_val[1],(uint16)uDataSet.dvt.vol_val[2],uDataSet.dvt.validflag);
				if (uDataSet.dvt.validflag & (1<<byID))
				{
					dwData = (uint16)uDataSet.dvt.vol_val[byID];
					DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"%c: %3d.%d",'A'+byID,dwData/10, dwData%10);
				}
			}
			break;
		case MTP_AI_CUR:
			for (byID = 0;byID < 3;byID++)
			{
				bNegative = FALSE;
				if (uDataSet.dct.validflag & (1<<byID))
				{
					if ((int32)uDataSet.dct.curr_val[byID] < 0)
					{
						dwData = (uint32)(0-uDataSet.dct.curr_val[byID]);
						bNegative = TRUE;
					}
					else
					{
						dwData = (int32)uDataSet.dct.curr_val[byID];
					}
					DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"%c:%c%d.%03d",'A'+byID,bNegative?'-':' ',dwData/1000, dwData%1000);
				}
			}
			break;
		case MTP_AI_PWR:
			if(LHBYTE(dataDI) == 8)
				num = 2;
			else
				num = 4;
			for (byID = 0;byID < num;byID++)
			{
				bNegative = FALSE;
				if (uDataSet.dpt.validflag & (1<<byID))
				{
					if(uDataSet.dpt.pwr_val[byID] < 0)
					{
						bNegative = TRUE;
						dwData = (uint32)(0-uDataSet.dpt.pwr_val[byID]);
					}
					else
						dwData = (uint32)uDataSet.dpt.pwr_val[byID];
					if(LHBYTE(dataDI) == 8)
					{
						if(byID == 0)
							DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"有功:%c%d.%04d ",bNegative?'-':' ',dwData/10000, dwData%10000);
						else
							DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"无功:%c%d.%04d ",bNegative?'-':' ',dwData/10000, dwData%10000);
					}
					else
					{
						if(byID == 0)
							DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"总:%c%d.%04d ",bNegative?'-':' ',dwData/10000, dwData%10000);
						else
							DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"%c :%c%d.%04d ",'A'+byID-1,bNegative?'-':' ',dwData/10000, dwData%10000);
					}
				}
			}
			break;
		case MTP_AI_PF:
			for (byID = 0;byID < 4;byID++)
			{
				bNegative = FALSE;
				if (uDataSet.dft.validflag & (1<<byID))
				{
					if(uDataSet.dft.factor_val[byID] < 0)
					{
						bNegative = TRUE;
						dwData = (uint32)(0-uDataSet.dft.factor_val[byID]);
					}
					else
						dwData = (uint32)uDataSet.dft.factor_val[byID];
					if(byID == 0)
						DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"总:%c%d.%03d ",bNegative?'-':' ',dwData/1000, dwData%1000);
					else
						DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"%c :%c%d.%03d ",'A'+byID-1,bNegative?'-':' ',dwData/1000, dwData%1000);
				}
			}
			break;
		default:
			break;
		}
	}
	else
	{
		DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"");
		DF_sprintf(g_hplc_wsTxt[nIndx++].szBuf,"  无数据");
	}
}