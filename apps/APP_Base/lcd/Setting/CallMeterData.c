///////////////////////////////////////////////////////////////
//	文 件 名 : CallMeterData.c
//	文件功能 : 召测测点数据
//	作    者 : 终端软件
//	创建时间 : 2025年10月05日
//	项目名称 : 南网基础应用
//	操作系统 : 
//	备    注 : 
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
typedef enum CallMeterType{
	CALLTYPE_CURR,		//当前
	CALLTYPE_CURVE,
	CALLTYPE_DAY,
	CALLTYPE_MON,
	CALLTYPE_WARN		//告警事件
}CallMeterType;

typedef enum CallDataType{
	CALLDATA_ACTIVEPOWER,		//正向有功
	CALLDATA_REVACTPOWER,		//反向有功
	CALLDATA_REACTIVEPOWER,		//正向无功
	CALLDATEA_REVREACTPOWER,	//反向无功
#ifdef FUNC_LVTS
	CALLDATEA_VOLTAGE,			//三相电压
	CALLDATEA_VOLTAGE_A,		//A相电压
	CALLDATEA_VOLTAGE_B,		//B相电压
	CALLDATEA_VOLTAGE_C,		//C相电压
	CALLDATEA_CURRENT,			//三相电流
	CALLDATEA_CURRENT_A,		//A相电流
	CALLDATEA_CURRENT_B,		//B相电流
	CALLDATEA_CURRENT_C		    //C相电流
#endif
}CallDataType;

typedef enum CallWarnType{
	CALLWARN_POWER,			//停上电事件
	CALLWARN_LOSSPRESSURE,	//失压事件
	CALLWARN_LOSSFLOW,		//失流事件
	CALLWARN_LOSSPHASE,		//断相事件	
	CALLWARN_PROGRAM,		//编程事件
	CALLWARN_SCHOOLTIME		//校时事件	
}CallWarnType;

typedef struct _TCallDataInfo{
	uint16	wMPNo;
	uint32	dwTime;
	CallMeterType callType;
	CallDataType  dataType;
	CallWarnType  warnType;
}TCallDataInfo;

typedef struct _TCallDataShow{
	TCallDataInfo	dataInfo;
	char Buf[WS_TXT_SIZE][31];

	char szValue[31];
	char szTime[31];
}TCallDataShow;

typedef struct _TCallMeterData{
	uint16 wMPNo;
	TListCtrl lsCallType;	//召读类型
	TListCtrl lsDataType;	//数据类型
	char szDate[11];
	char szTime[9];
	BOOL bWarnEvent;
}TCallMeterData;

#ifdef FUNC_LVTS
static const char *UDesc[] = {"Ua", "Ub", "Uc"};
static const char *IDesc[] = {"Ia", "Ib", "Ic"};
#endif

static void _OnCallType(HPARA hPara);
static void _OnDataType(HPARA hPara);
static void _OnBtnCallData(HPARA hPara);
extern BOOL bDirectGetData(uint16 wMPNo,uint32 *pDIList,uint8 byDINum,uint8 *pOutBuf,uint8 *status);
extern BOOL bDirectGetCurvData(uint16 wMPNo,uint32 *pDIList,uint8 diNum,uint8 *pOutBuf,TTime *tTime);


extern const WIN_STRUCT g_wsTxt[WS_TXT_SIZE];

//TODO 在这里根据类型获取DataID和系数
static BOOL _GetDataIdAndRate(CallMeterType meterType, int nData, uint32* pDataID, uint32* pRate, uint8 byid)
{
	switch(meterType)
	{
	case CALLTYPE_CURR:		//当前
		if (nData >= CALLDATA_ACTIVEPOWER && nData <= CALLDATEA_REVREACTPOWER)
		{//电能
			*pDataID = 0x00010000 + (nData*0x00010000);
			*pRate = 100;
			return TRUE;
		}
#ifdef FUNC_LVTS
		else if (nData == CALLDATEA_VOLTAGE)
		{//电压块
			*pDataID = 0x0201FF00;
			*pRate = 10;
			return TRUE;
		}
		else if (nData >= CALLDATEA_VOLTAGE_A && nData <= CALLDATEA_VOLTAGE_C)
		{//电压
			*pDataID = 0x02010100 + ((nData - CALLDATEA_VOLTAGE_A)*0x00000100);
			*pRate = 10;
			return TRUE;
		}
		else if (nData == CALLDATEA_CURRENT)
		{//电流块
			*pDataID = 0x0202FF00;
			*pRate = 1000;
			return TRUE;		
		}
		else if (nData >= CALLDATEA_CURRENT_A && nData <= CALLDATEA_CURRENT_C)
		{//电流
			*pDataID = 0x02020100 + ((nData - CALLDATEA_CURRENT_A)*0x00000100);
			*pRate = 1000;
			return TRUE;		
		}
#endif
		break;
	case CALLTYPE_CURVE:
		if (nData >= CALLDATA_ACTIVEPOWER && nData <= CALLDATEA_REVREACTPOWER)
		{//06040000
			*pDataID = 0x06100601 + (nData*0x00000001);
			*pRate = 100;
			return TRUE;
		}
		break;
	case CALLTYPE_DAY:
		if (nData >= CALLDATA_ACTIVEPOWER && nData <= CALLDATEA_REVREACTPOWER)
		{
			*pDataID = 0x05060100 + (nData*0x00000100) + byid;
			*pRate = 100;
			return TRUE;
		}
		break;
	case CALLTYPE_MON:
		if (nData >= CALLDATA_ACTIVEPOWER && nData <= CALLDATEA_REVREACTPOWER)
		{
			*pDataID = 0x0001FF00 + (nData*0x00010000) + byid;
			*pRate = 100;
			return TRUE;
		}
		break;
	case CALLTYPE_WARN:		//告警事件
		if (nData >= CALLWARN_POWER && nData <= CALLWARN_SCHOOLTIME)
		{
			*pDataID = 0x00010000 + (nData*0x00010000);
			*pRate = 100;
			return TRUE;
		}
		break;
	default:
		return FALSE;
	}

	return FALSE;
}

static const char* _typeToText(int type)
{
    switch (type)
    {
        case CALLDATA_ACTIVEPOWER:    return "正向有功";
        case CALLDATA_REVACTPOWER:    return "反向有功";
        case CALLDATA_REACTIVEPOWER:  return "正向无功";
		case CALLDATEA_REVREACTPOWER: return "反向无功";
#ifdef FUNC_LVTS
		case CALLDATEA_VOLTAGE:		  return "电压";
		case CALLDATEA_VOLTAGE_A:	  return "A相电压";
		case CALLDATEA_VOLTAGE_B:	  return "B相电压";
		case CALLDATEA_VOLTAGE_C:	  return "C相电压";
		case CALLDATEA_CURRENT:		  return "电流";
		case CALLDATEA_CURRENT_A:	  return "A相电流";
		case CALLDATEA_CURRENT_B:	  return "B相电流";
		case CALLDATEA_CURRENT_C:	  return "C相电流";
#endif
		default: return "****";
    }
}

static void OnPaint(HPARA hPara,int nPage)
{
TWin *pWin = GetActiveWin();
TCallDataShow *pCfgPara = (TCallDataShow *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
uint8 byI = 0;
	
	SetLineInfo(FONT16,4);
	SetTxtStyle( 0, PS_WIN_LEFT );

	DF_sprintf(pCfgPara->Buf[byI++], "数据/告警:" );
	DF_sprintf(pCfgPara->Buf[byI++], "%s", pCfgPara->szValue);
	DF_sprintf(pCfgPara->Buf[byI++], "时间:");
	DF_sprintf(pCfgPara->Buf[byI++], "%s", pCfgPara->szTime);
}

static uint32 _switchDDTypeToId(uint8 type)
{//根据当前电能数据类型计算偏移
	switch (type)
    {
	case CALLDATA_ACTIVEPOWER:    return 5 * 0;
	case CALLDATA_REVACTPOWER:    return 5 * 1;
	case CALLDATA_REACTIVEPOWER:  return 5 * 2;
	case CALLDATEA_REVREACTPOWER: return 5 * 3;
	default:                      return 0;
    }
}

static void OnCreate(HPARA hPara)
{
TTime time;
uint32 dwDataID = 0; 
uint32 dwRate = 1;
uint32 dwValue;
uint8 Data[64] = { 0 };
TTime tTime;
TWin *pWin = GetActiveWin();
TCallDataShow *pCfgPara = (TCallDataShow *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
uint32 nowTime,selectTime;
uint8 dataType,diffTime;

	GetTime(&time);
	Sec2Time(pCfgPara->dataInfo.dwTime,&tTime);
	dataType = (CALLTYPE_WARN == pCfgPara->dataInfo.callType) ? pCfgPara->dataInfo.warnType : pCfgPara->dataInfo.dataType;
	if(CALLTYPE_DAY ==  pCfgPara->dataInfo.callType)
	{
		nowTime = time.wYear*12*31+time.Mon*31+time.Day;
		selectTime = tTime.wYear*12*31+tTime.Mon*31+tTime.Day;
		if(selectTime>nowTime)
		{
			DF_sprintf(pCfgPara->szValue, "----------");
			DF_sprintf(pCfgPara->szTime, "****-**-** **:**:**");
			return;
		}
		diffTime = (uint32)(Time2Min(&time)/1440-Time2Min(&tTime)/1440 + 1);
		if(diffTime > 62)
		{
			DF_sprintf(pCfgPara->szValue, "----------");
			DF_sprintf(pCfgPara->szTime, "****-**-** **:**:**");
			return;
		}
	}
	else if(CALLTYPE_MON ==  pCfgPara->dataInfo.callType)
	{
		nowTime = time.wYear*12+time.Mon;
		selectTime = tTime.wYear*12+tTime.Mon;
		if(selectTime > nowTime)
		{
			DF_sprintf(pCfgPara->szValue, "----------");
			DF_sprintf(pCfgPara->szTime, "****-**-** **:**:**");
			return;
		}
		diffTime = (uint32)((time.wYear*12+time.Mon)-(tTime.wYear*12+tTime.Mon)+1);
		if(diffTime > 12)
		{
			DF_sprintf(pCfgPara->szValue, "----------");
			DF_sprintf(pCfgPara->szTime, "****-**-** **:**:**");
			return;
		}
	}
	if(!_GetDataIdAndRate(pCfgPara->dataInfo.callType,dataType , &dwDataID, &dwRate , diffTime))
	{//获取DATAID，和系数，准备读取表记录
		DF_sprintf(pCfgPara->szValue, "不支持");
		DF_sprintf(pCfgPara->szTime, "****-**-** **:**:**");
		//	DF_sprintf(pCfgPara->Buf[byI++], "%04d-%02d-%02d", time.wYear, time.Mon, time.Day );
		return;
	}
	if (pCfgPara->dataInfo.callType == CALLTYPE_WARN)
	{
		
	}
	else if (pCfgPara->dataInfo.callType == CALLTYPE_CURVE)
	{
		if (pCfgPara->dataInfo.wMPNo == 0)
		{
			DF_sprintf( pCfgPara->szValue, "不支持");
			DF_sprintf( pCfgPara->szTime, "****-**-** **:**:**");
		}
		else if (bDirectGetCurvData(pCfgPara->dataInfo.wMPNo,&dwDataID,1,Data,&tTime))
		{
			if(csg_mp_IsGy97(pCfgPara->dataInfo.wMPNo))
			{
				dwValue = DWBcd2Bin(MDW(Data[3],Data[2],Data[1],Data[0]));
				DF_sprintf(pCfgPara->szValue, "%s:%u.%02u",_typeToText(pCfgPara->dataInfo.dataType),dwValue/dwRate,dwValue%dwRate);
				DF_sprintf( pCfgPara->szTime, "%04d-%02d-%02d %02d:%02d:%02d", tTime.wYear, tTime.Mon, tTime.Day, tTime.Hour, tTime.Min, tTime.Sec);				
			}
			else
			{
				dwValue = DWBcd2Bin(MDW(Data[3],Data[2],Data[1],Data[0]));
				DF_sprintf(pCfgPara->szValue, "%s:%u.%02u",_typeToText(pCfgPara->dataInfo.dataType),dwValue/dwRate,dwValue%dwRate);
				DF_sprintf( pCfgPara->szTime, "%04d-%02d-%02d %02d:%02d:%02d", tTime.wYear, tTime.Mon, tTime.Day, tTime.Hour, tTime.Min, tTime.Sec);
			}
		}
		else
		{
			DF_sprintf( pCfgPara->szValue, "读取失败");
			DF_sprintf( pCfgPara->szTime, "****-**-** **:**:**");
		}
	}
	else
	{//当前
	//	GetTime(&tTime);
		if (pCfgPara->dataInfo.wMPNo == 0)
		{
			uint32 id=_switchDDTypeToId((uint8)pCfgPara->dataInfo.dataType);
#ifdef FUNC_LVTS
			if(dataType >= CALLDATEA_VOLTAGE && dataType <= CALLDATEA_CURRENT_C)
			{//交采不读电压电流
				DF_sprintf( pCfgPara->szValue, "不支持");
				DF_sprintf( pCfgPara->szTime, "****-**-** **:**:**");
				return;
			}
#endif
			if (mpReadCI(0,id,&dwValue))
			{
				DF_sprintf(pCfgPara->szValue, "%s:%u.%02u",_typeToText(pCfgPara->dataInfo.dataType),dwValue/dwRate,dwValue%dwRate);
				DF_sprintf( pCfgPara->szTime, "%04d-%02d-%02d", tTime.wYear, tTime.Mon, tTime.Day );
			}
			else
			{
				DF_sprintf( pCfgPara->szValue, "读取失败");
				DF_sprintf( pCfgPara->szTime, "****-**-** **:**:**");
			}
		}
		else if(bDirectGetData(pCfgPara->dataInfo.wMPNo,&dwDataID,1,Data,NULL))
		{
			if(csg_mp_IsGy97(pCfgPara->dataInfo.wMPNo))
			{
#ifdef FUNC_LVTS
				if(dataType >= CALLDATEA_VOLTAGE && dataType <= CALLDATEA_CURRENT_C)
				{
					DF_sprintf( pCfgPara->szValue, "不支持");
					DF_sprintf( pCfgPara->szTime, "****-**-** **:**:**");
					return;
				}
#endif
				dwValue = DWBcd2Bin(MDW(Data[3],Data[2],Data[1],Data[0]));
				DF_sprintf(pCfgPara->szValue, "%s:%u.%02u",_typeToText(pCfgPara->dataInfo.dataType),dwValue/dwRate,dwValue%dwRate);
				if (CALLTYPE_MON ==  pCfgPara->dataInfo.callType)
					DF_sprintf( pCfgPara->szTime, "%04d-%02d", tTime.wYear, tTime.Mon);	
				else
					DF_sprintf( pCfgPara->szTime, "%04d-%02d-%02d", tTime.wYear, tTime.Mon, tTime.Day );				
			}
			else
			{
#ifdef FUNC_LVTS
				uint8 i;
				if(dataType == CALLDATEA_VOLTAGE)
				{//电压块
					char oneResult[31] ={0};
					char tempBuf[256] ={0};
					uint8 *pData = Data;
					
					for(i=0; i<3; i++)
					{
						dwValue = MDW(0,0,pData[1],pData[0]);
						memset(oneResult,0,sizeof(oneResult));
						if(IsBCD(dwValue))
						{
							dwValue = DWBcd2Bin(dwValue);
							DF_sprintf(oneResult, "%s:%u.%01u",UDesc[i],dwValue/dwRate,dwValue%dwRate);
						}
						else
							DF_sprintf(oneResult, "%s:xxx",UDesc[i]);

						pData += 2;//下一数据块
						if (i > 0) 
						{
							strcat(tempBuf, " ");
						}
						strcat(tempBuf, oneResult);
					}
					strncpy(pCfgPara->szValue, tempBuf, sizeof(pCfgPara->szValue)-1);
					pCfgPara->szValue[sizeof(pCfgPara->szValue)-1] = '\0';
				}
				else if(dataType == CALLDATEA_CURRENT)
				{//电流块
					char oneResult[31] ={0};
					char tempBuf[256] ={0};
					uint8 *pData = Data;
					for(i=0; i<3; i++)
					{
						dwValue = MDW(0,(uint8)(pData[2]&0x7f),pData[1],pData[0]);
						if(IsBCD(dwValue))
						{
							dwValue = DWBcd2Bin(dwValue);
							if(pData[2]&0x80)
							{//取符号
								dwValue = (0-dwValue);//负数
								DF_sprintf(oneResult, "%s:-%u.%03u",IDesc[i],dwValue/dwRate,dwValue%dwRate);
							}
							else
							{
								DF_sprintf(oneResult, "%s:%u.%03u",IDesc[i],dwValue/dwRate,dwValue%dwRate);
							}
						}
						else
							DF_sprintf(oneResult, "%s:xxx",UDesc[i]);

						pData += 3;//下一数据块
						if (i > 0) 
						{
							strcat(tempBuf, " ");
						}
						strcat(tempBuf, oneResult);
					}
					strncpy(pCfgPara->szValue, tempBuf, sizeof(pCfgPara->szValue)-1);
					pCfgPara->szValue[sizeof(pCfgPara->szValue)-1] = '\0';
				}
				else
				{
					if(dataType >= CALLDATEA_VOLTAGE_A && dataType <= CALLDATEA_VOLTAGE_C)
					{//单相电压
						dwValue = DWBcd2Bin(MDW(0,0,Data[1],Data[0]));
						DF_sprintf(pCfgPara->szValue, "%s:%u.%01u",_typeToText(pCfgPara->dataInfo.dataType),dwValue/dwRate,dwValue%dwRate);				
					}
					else if(dataType >= CALLDATEA_CURRENT_A && dataType <= CALLDATEA_CURRENT_C)
					{//单相电流
						dwValue = MDW(0,(uint8)(Data[2]&0x7f),Data[1],Data[0]);
						if(Data[2]&0x80)
						{//取符号
							dwValue = (0-dwValue);//负数
							DF_sprintf(pCfgPara->szValue, "%s:-%u.%03u",_typeToText(pCfgPara->dataInfo.dataType),dwValue/dwRate,dwValue%dwRate);
						}
						else
						{
							DF_sprintf(pCfgPara->szValue, "%s:%u.%03u",_typeToText(pCfgPara->dataInfo.dataType),dwValue/dwRate,dwValue%dwRate);
						}
					}
					else
					{//电能
						dwValue = DWBcd2Bin(MDW(Data[3],Data[2],Data[1],Data[0]));
						DF_sprintf(pCfgPara->szValue, "%s:%u.%02u",_typeToText(pCfgPara->dataInfo.dataType),dwValue/dwRate,dwValue%dwRate);
					}
				}
#else
				dwValue = DWBcd2Bin(MDW(Data[3],Data[2],Data[1],Data[0]));
				DF_sprintf(pCfgPara->szValue, "%s:%u.%02u",_typeToText(pCfgPara->dataInfo.dataType),dwValue/dwRate,dwValue%dwRate);
#endif
				if (CALLTYPE_MON ==  pCfgPara->dataInfo.callType)
					DF_sprintf( pCfgPara->szTime, "%04d-%02d", tTime.wYear, tTime.Mon);	
				else if (CALLTYPE_DAY ==  pCfgPara->dataInfo.callType)
					DF_sprintf( pCfgPara->szTime, "%04d-%02d-%02d", tTime.wYear, tTime.Mon, tTime.Day );
				else 
					DF_sprintf( pCfgPara->szTime, "%04d-%02d-%02d %02d:%02d:%02d", tTime.wYear, tTime.Mon, tTime.Day, tTime.Hour, tTime.Min, tTime.Sec);
			}
		}
		else
		{
			DF_sprintf( pCfgPara->szValue, "读取失败");
			DF_sprintf( pCfgPara->szTime, "****-**-** **:**:**");
		}
	}	
}

void ViewCallDataInfo(HPARA hPara)
{
TWin *pWin = WinOpenOnDesk();
TDCCfg *p;
TCallDataShow *pCfgPara;
TCallDataInfo* pDataInfo = (TCallDataInfo*)(size_t)hPara;
PARA_WIN_STRUCT *pWinPara;
uint8 byI;

	if(NULL==pWin)
		return ;

	p=&pWin->iCfg;
	p->fOnPaint = OnPaint;
	p->fOnCreate = OnCreate;
	pWin->hWinVar = MemAlloc(sizeof(TCallDataShow) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	pCfgPara	= (TCallDataShow *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	pWinPara	= (PARA_WIN_STRUCT *)pWin->hWinVar;
	for(byI=0;byI<WS_TXT_SIZE;byI++)
		pWinPara[byI].adwPara[2] = (size_t)pCfgPara->Buf[byI];

	memcpy(&pCfgPara->dataInfo, pDataInfo, sizeof(TCallDataInfo));

	SetWinStruct( p,g_wsTxt, ArraySize(g_wsTxt), 1 );
	WinOnActive(pWin);
}

static const WIN_STRUCT g_wsCallData[] = 
{
	{CT_STATIC, 0|PS_ROW_CENT,0,0, "召读类型", NULL, NULL, NULL, 0},
	{CT_LISTCTRL,0,9,10, NULL,	NULL, _OnCallType, NULL, 0},
	
	{CT_STATIC, 3|PS_ROW_CENT,0,0, "召读时间", NULL, NULL, NULL, 0},
	{CT_EDIT|CT_E_DATE,	3,	9, 11, NULL,			 NULL, NULL,	 NULL,10},
	{CT_EDIT|CT_E_TIME,	5,	9, 11,	 NULL,			 NULL, NULL,	 NULL,8},
	
	{CT_STATIC, 8|PS_ROW_CENT,0,0, "召读数据", NULL, NULL, NULL, 0},
	{CT_LISTCTRL,8,9,10, NULL,	NULL, _OnDataType, NULL, 0},

	{CT_BTN,	12,PS_WIN_LEFT|6,6, "确定", NULL, _OnBtnCallData, NULL, 0},
	{CT_BTN_CANCEL, 12,PS_WIN_CENT|6,6, "取消",NULL, NULL, NULL, 0},
};

static void _OnCallType(HPARA hPara)
{
TListInfo *p=(TListInfo *)hPara;
TWin *pWin=GetActiveWin();
TCallMeterData *pLcdCfg=(TCallMeterData *)(((size_t)pWin->hWinVar) + ArraySize(g_wsCallData)*sizeof(PARA_WIN_STRUCT));
BOOL bOldWarnEvent = pLcdCfg->bWarnEvent;

	switch(p->nSelectID)
	{
	case CALLTYPE_CURR:		p->pszMsg = "当前";		pLcdCfg->bWarnEvent = FALSE;	break;
	case CALLTYPE_CURVE:	p->pszMsg = "曲线";		pLcdCfg->bWarnEvent = FALSE;	break;
	case CALLTYPE_DAY:		p->pszMsg = "日冻结";	pLcdCfg->bWarnEvent = FALSE;	break;
	case CALLTYPE_MON:		p->pszMsg = "月冻结";	pLcdCfg->bWarnEvent = FALSE;	break;
	default:				p->pszMsg = "告警事件";	pLcdCfg->bWarnEvent = TRUE;		break;
	}

	if (bOldWarnEvent != pLcdCfg->bWarnEvent)
	{
		if(!pLcdCfg->bWarnEvent)
		{
			pLcdCfg->lsDataType.nSelectID = 0;
			pLcdCfg->lsDataType.nMaxNum = 4;
		}
		else
		{
			pLcdCfg->lsDataType.nSelectID = 0;
			pLcdCfg->lsDataType.nMaxNum = 6;
		}
	}
}

static void _OnDataType(HPARA hPara)
{
TListInfo *p=(TListInfo *)hPara;
TWin *pWin=GetActiveWin();
TCallMeterData *pLcdCfg=(TCallMeterData *)(((size_t)pWin->hWinVar) + ArraySize(g_wsCallData)*sizeof(PARA_WIN_STRUCT));

	if(!pLcdCfg->bWarnEvent)
	{
		switch(p->nSelectID)
		{
		case CALLDATA_ACTIVEPOWER:		p->pszMsg = "正向有功";	break;
		case CALLDATA_REVACTPOWER:		p->pszMsg = "反向有功";	break;
		case CALLDATA_REACTIVEPOWER:	p->pszMsg = "正向无功";	break;
		case CALLDATEA_REVREACTPOWER:	p->pszMsg = "反向无功";	break;
#ifdef FUNC_LVTS
		case CALLDATEA_VOLTAGE:			p->pszMsg = "电压";		break;
		case CALLDATEA_VOLTAGE_A:		p->pszMsg = "A相电压";	break;
		case CALLDATEA_VOLTAGE_B:		p->pszMsg = "B相电压";	break;
		case CALLDATEA_VOLTAGE_C:		p->pszMsg = "C相电压";	break;
		case CALLDATEA_CURRENT:			p->pszMsg = "电流";		break;
		case CALLDATEA_CURRENT_A:		p->pszMsg = "A相电流";	break;
		case CALLDATEA_CURRENT_B:		p->pszMsg = "B相电流";	break;
		case CALLDATEA_CURRENT_C:		p->pszMsg = "C相电流";	break;
#endif
		default: break;
		}
	}
	else
	{
		switch(p->nSelectID)
		{
		case CALLWARN_POWER:		p->pszMsg = "停上电事件";	break;
		case CALLWARN_LOSSPRESSURE:	p->pszMsg = "失压事件";		break;
		case CALLWARN_LOSSFLOW:		p->pszMsg = "失流事件";		break;
		case CALLWARN_LOSSPHASE:	p->pszMsg = "断相事件";		break;
		case CALLWARN_PROGRAM:		p->pszMsg = "编程事件";		break;
		default:					p->pszMsg = "校时事件";		break;
		}
	}
}

static void _OnBtnCallData(HPARA hPara)
{
TWin *pWin=GetActiveWin();
TCallMeterData *pLcdCfg=(TCallMeterData *)(((size_t)pWin->hWinVar) + ArraySize(g_wsCallData)*sizeof(PARA_WIN_STRUCT));
TCallDataInfo dataInfo = { 0 }; 
TTime tTime = { 0 };

	//TODO 读取数据并显示
	dataInfo.wMPNo = pLcdCfg->wMPNo;
	dataInfo.callType = (CallMeterType)pLcdCfg->lsCallType.nSelectID;
	if(CALLTYPE_WARN == dataInfo.callType)
		dataInfo.warnType = (CallWarnType)pLcdCfg->lsDataType.nSelectID;
	else
		dataInfo.dataType = (CallDataType)pLcdCfg->lsDataType.nSelectID;

	tTime.wYear = ASCII2INT(&pLcdCfg->szDate[0],4);
	tTime.Mon   = ASCII2INT(&pLcdCfg->szDate[5],2);
	tTime.Day   = ASCII2INT(&pLcdCfg->szDate[8],2);
	tTime.Hour  = ASCII2INT(&pLcdCfg->szTime[0],2);
	tTime.Min   = ASCII2INT(&pLcdCfg->szTime[3],2); 
	//	tTime.Sec   = ASCII2INT(&pLcdCfg->szTime[6],2);

	if(!TimeIsValid(&tTime))
	{
		MsgBoxAutoClose("提示","Time format error!", 2);	//2秒后自动关闭窗口
		return;
	}
	dataInfo.dwTime = Time2Sec(&tTime);
	ViewCallDataInfo((HPARA)(size_t)&dataInfo);
}

void CallMeterData(HPARA hPara)
{
TWin *pWin = WinOpenOnDesk();
TDCCfg *p;
TCallMeterData *pLcdCfg;
PARA_WIN_STRUCT *pWinPara;
TTime tTime = { 0 };


	CHECKPTR0(pWin);
	p=&pWin->iCfg;
	pWin->hWinVar = MemAlloc(sizeof(TCallMeterData) + ArraySize(g_wsCallData)*sizeof(PARA_WIN_STRUCT));
	pLcdCfg	= (TCallMeterData *)(((size_t)pWin->hWinVar) + ArraySize(g_wsCallData)*sizeof(PARA_WIN_STRUCT));
	pWinPara	= (PARA_WIN_STRUCT *)pWin->hWinVar;
	//初始化参数
	pWinPara[1].adwPara[1] = (size_t)&(pLcdCfg->lsCallType);
	pWinPara[3].adwPara[2] = (size_t)(pLcdCfg->szDate);
	pWinPara[4].adwPara[2] = (size_t)(pLcdCfg->szTime);
	pWinPara[6].adwPara[1] = (size_t)&(pLcdCfg->lsDataType);

	pLcdCfg->lsCallType.nSelectID = 0;
	pLcdCfg->lsCallType.nMaxNum = 5;
	pLcdCfg->lsDataType.nSelectID = 0;
#ifdef FUNC_LVTS
	pLcdCfg->lsDataType.nMaxNum = 12;
#else
	pLcdCfg->lsDataType.nMaxNum = 4;
#endif
	memset(pLcdCfg->szDate,0,sizeof(pLcdCfg->szDate));
	memset(pLcdCfg->szTime,0,sizeof(pLcdCfg->szTime));
	GetTime(&tTime);
	DF_sprintf(pLcdCfg->szDate, "%04d-%02d-%02d", tTime.wYear, tTime.Mon, tTime.Day);
	DF_sprintf(pLcdCfg->szTime, "%02d:%02d:00", tTime.Hour,  tTime.Min);


	pLcdCfg->wMPNo = (uint16)(size_t)hPara;
	
	SetWinStruct(p, g_wsCallData, ArraySize(g_wsCallData),1);
	WinOnActive(pWin);
}
