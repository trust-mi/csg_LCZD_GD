///////////////////////////////////////////////////////////////
//	文 件 名 :JcFreeze.c
//	文件功能 :交采冻结数据处理
//	作    者 : 孙可
//	创建时间 : 2021年7月19日
//	项目名称 ：Protocol
//	操作系统 : 
//	备    注 : 移植电表软件部代码
//	历史记录： : 
///////////////////////////////////////////////////////////////
#include "app_jc.h"
#include "SdataCenter.h"
#include "almStat.h"
#include <math.h>
extern uint16 S698_Apdu_Get_Oad_Dat(uint32 dwMain,uint32 dwOAD, uint8 *pTx);
extern BOOL gdw698_write_recordEx2(uint16 wMPNo,uint32 dwBeginTime,uint32 dwSuccessTime, uint32 dwSaveTime,uint32 mainOAD,uint32 *psubOAD,uint32 dwOadNum,HPARA hPARA,uint32 dwLen);

/* 冻结变量存储在文件中 */
static const char *FreezeVarFileName = FOLDER_DATA_PATH"MyFreezeVar.dat";

/* 掉电存储的冻结相关变量 */
static tFreezeVarOnFile FreezeFileVar;
static uint32 FreezeFlag;				// 冻结标志
static uint32 FreezeFlagBak;			// 冻结标志 取反，作为效验 上电用
static uint16 wInstantFreezeTimer;		// 瞬时冻结延时时间(秒)
static uint16 wInstantFreezeTimerBak;	// 瞬时冻结延时时间(秒) 取反，作为效验 上电用
static TFrzBack tFrzBack;

const TFreezeInfoTab	FreezeInfoTab[] =
{
	{0x5005,	eFREEZE_CLOSING,			MAX_CLOSING_FREEZE_ATTRIBUTE,		0xFFFFFFFF},	//结算日冻结
	{0x5008,	eFREEZE_TIME_ZONE_CHG,		MAX_TIME_ZONE_FREEZE_ATTRIBUTE,		0xFFFFFFFF},	//时区表切换
	{0x5009,	eFREEZE_DAY_TIMETABLE_CHG,	MAX_DAY_TIMETABLE_FREEZE_ATTRIBUTE,	0xFFFFFFFF},	//日时段表切换
	{0x5000,	eFREEZE_INSTANT,			MAX_INSTANT_FREEZE_ATTRIBUTE,		0xFFFFFFFF},	//瞬时冻结	
	{0x5003,	eFREEZE_HOUR,				MAX_HOUR_FREEZE_ATTRIBUTE,			0xFFFFFFFF},	//小时冻结
	{0x5004,	eFREEZE_DAY,				MAX_DAY_FREEZE_ATTRIBUTE,			0xFFFFFFFF},	//日冻结	
	{0x5006,	eFREEZE_MON,				MAX_MON_FREEZE_ATTRIBUTE,			0xFFFFFFFF},	//月冻结			
	{0x5002,	eFREEZE_MIN,				MAX_MINUTE_FREEZE_ATTRIBUTE,		0xFFFFFFFF},	//分钟冻结
};

typedef struct _TFrzDataType 
{
	uint32 dwOAD;
	uint32 dwDayDI;
	uint32 dwMonDI;
}TFrzDataType;

typedef struct _TCurvDataType 
{
	uint32 dwOAD[4];
	uint32 dwDI;
}TCurvDataType;

BOOL WriteRecordData(uint16 mpno,uint32 dataid,uint32 frztime,uint8 *pBuf,uint16 wlen)
{
	TMeterPara *pPara = pGetPara();
	DBC_INSERTRECORD_T dbIns;

	SET_DBC_InsertRecord_T(&dbIns,mpno,0x0D,dataid,frztime*60,pPara->addr,wlen,pBuf);
	return dataCenter_InsertRecord(&dbIns,NULL,0);	
}

uint8 GetRecordDataByTime(uint16 wMPNo,TTime *pSTime,TTime *pETime,uint32 dataid,uint8 *pBuf,uint16 wLen)
{
	DBC_READRECORDBEGIN_T dbRd;
	uint32 time_from,time_to;
	
	time_from = Time2Sec(pSTime);
	time_to   = Time2Sec(pETime);
	
	SET_DBC_ReadRecord_T(&dbRd,wMPNo,0x0D,2,time_from,time_to,0,dataid);
	
	return dataCenter_ReadRecordBegin(&dbRd,pBuf,&wLen);
}

BOOL GetNormalData(uint16 wNo,uint8 byAFN,uint32 dwDI,uint8 *pData,uint16 wLen)
{
	uint8 Buf[512];
	uint16 wSize;
	DBC_READDATA_RESP_T *pNormal;
	DBC_READDATA_T dbRd;

	pNormal = (DBC_READDATA_RESP_T *)Buf;
	SET_DBC_ReadData_T(&dbRd,0,byAFN,dwDI);
	if (dataCenter_ReadNormalData(&dbRd,Buf,sizeof(Buf)))
	{		
		if (pNormal->dataitem.datalen)
		{
			if (pNormal->dataitem.datalen > wLen)
				wSize = wLen;
			else
				wSize = pNormal->dataitem.datalen;

			memcpy(pData,pNormal->dataitem.databuf,wSize);
			return TRUE;
		}
	}
	return FALSE;
}

/*	电压合格率数据转存到文件系统中(掉电时调用) */
void Hook_Save_FreezeVar_Dat(void)
{
TTime ttim;

	GetTime(&ttim);
	/* 记录掉电时间,用于下次上电补冻使用 */
	FreezeFileVar.poweroff_tim = Time2Sec(&ttim);
	Safe_Write_Stat_Dat_To_FS(FreezeVarFileName, (uint8 *)&FreezeFileVar, sizeof(FreezeFileVar));			
}

/* 	加载默认冻结参数  */
void Load_Default_Freeze_Para(TMeterPara *pPara)
{
	pPara->FrzTimePara.MonEngFrzTime.Day = 1;
	pPara->FrzTimePara.MonEngFrzTime.Hour = 0;

	pPara->FrzTimePara.DayEngFrzTime.Hour = 0;

	pPara->FrzTimePara.MonHGVFrzTime.Day = 1;
	pPara->FrzTimePara.MonHGVFrzTime.Hour= 0;

	pPara->FrzTimePara.DayHGVFrzTime.Hour = 0;
}

/*	同步数据中心事件参数到RAM上  */
void Sync_dbCenter_Freeze_Para_To_RAM(uint32 dwOad)
{
TMeterPara *pPara = pGetPara();
uint8 Buf[512];
DBC_READDATA_RESP_T *pNormal;
DBC_READDATA_T dbRd;

	pNormal = (DBC_READDATA_RESP_T *)Buf;
	if ((dwOad == 0xE0000160) || (dwOad == 0))
	{
		SET_DBC_ReadData_T(&dbRd,0,0x04,0xE0000160);
		if (dataCenter_ReadNormalData(&dbRd,Buf,sizeof(Buf)))
		{		
			if (pNormal->dataitem.datalen)
			{
				pPara->FrzTimePara.MonEngFrzTime.Day = Bcd2Bin(pNormal->dataitem.databuf[1]);
				if (pPara->FrzTimePara.MonEngFrzTime.Day == 0)
					pPara->FrzTimePara.MonEngFrzTime.Day = 1;
				else if (pPara->FrzTimePara.MonEngFrzTime.Day > 28)
					pPara->FrzTimePara.MonEngFrzTime.Day = 1;
				pPara->FrzTimePara.MonEngFrzTime.Hour = Bcd2Bin(pNormal->dataitem.databuf[0]);
			}
		}
	}

	if ((dwOad == 0xE0000161) || (dwOad == 0))
	{
		SET_DBC_ReadData_T(&dbRd,0,0x04,0xE0000161);
		if (dataCenter_ReadNormalData(&dbRd,Buf,sizeof(Buf)))
		{		
			if (pNormal->dataitem.datalen)
				pPara->FrzTimePara.DayEngFrzTime.Hour = Bcd2Bin(pNormal->dataitem.databuf[0]);
		}
	}

	if ((dwOad == 0xE0000162) || (dwOad == 0))
	{
		SET_DBC_ReadData_T(&dbRd,0,0x04,0xE0000162);
		if (dataCenter_ReadNormalData(&dbRd,Buf,sizeof(Buf)))
		{		
			if (pNormal->dataitem.datalen)
			{
				pPara->FrzTimePara.MonHGVFrzTime.Day = Bcd2Bin(pNormal->dataitem.databuf[0]);
				pPara->FrzTimePara.MonHGVFrzTime.Hour = Bcd2Bin(pNormal->dataitem.databuf[1]);
			}
		}
	}

	if ((dwOad == 0xE0000163) || (dwOad == 0))
	{
		SET_DBC_ReadData_T(&dbRd,0,0x04,0xE0000163);
		if (dataCenter_ReadNormalData(&dbRd,Buf,sizeof(Buf)))
		{		
			if (pNormal->dataitem.datalen)
				pPara->FrzTimePara.DayHGVFrzTime.Hour = Bcd2Bin(pNormal->dataitem.databuf[0]);
		}
	}
}

/*	局部函数 设置冻结标志 */
static BOOL _SetFreezeFlag(uint8 FreezeNo )
{
    if( FreezeNo > eFREEZE_MAX_NUM )
    {
        return FALSE;
    }
    FreezeFlag	|= (0x0001<<FreezeNo);
    FreezeFlagBak = (uint32)(~FreezeFlag);
    return TRUE;
}

/*static BOOL _ClrFreezeFlag(uint8 FreezeNo )
{
    if( FreezeNo > eFREEZE_MAX_NUM )
    {
        return FALSE;
    }    
    FreezeFlag		&= ~(0x0001<<FreezeNo);
    FreezeFlagBak	= (uint32)(~FreezeFlag);    
    return TRUE;
}*/

static uint8 GetFreezeIndex(uint16 OI)
{
uint8 i;
	
	for(i=0;i<sizeof(FreezeInfoTab)/sizeof(TFreezeInfoTab);i++)
	{
		if( OI == FreezeInfoTab[i].OI )
		{
			break;
		}
	}	
	if( i >= sizeof(FreezeInfoTab)/sizeof(TFreezeInfoTab) )
	{
		Trace("cannot distinguish OI[%x]!!!", OI);
	}	
	return i;
}

BOOL api_SetFreezeFlag(uint16 OI, uint16 Delay)
{/* 外部调用函数,置冻结标志位 */
uint8 tFreezeIndex;

	tFreezeIndex = GetFreezeIndex(OI);
	if( tFreezeIndex >= eFREEZE_MAX_NUM )
	{
        return FALSE;
	}
	if( tFreezeIndex == eFREEZE_INSTANT )
	{
		if( Delay == 0 )
		{
			_SetFreezeFlag(tFreezeIndex);
		}
		else
		{
			wInstantFreezeTimer		= Delay;
			wInstantFreezeTimerBak	= (uint16)(~wInstantFreezeTimer);
		}
	}
	else if((tFreezeIndex == eFREEZE_TIME_ZONE_CHG)
			||(tFreezeIndex == eFREEZE_DAY_TIMETABLE_CHG)
			||(tFreezeIndex == eFREEZE_CLOSING) )
	{
		_SetFreezeFlag(tFreezeIndex);
		if( tFreezeIndex == eFREEZE_CLOSING )
		{
		    _SetFreezeFlag(eFREEZE_Cross_Mon);//第一结算日标志、清需量
		}
	}
	else
	{
		return FALSE;
	}
	return TRUE;	
}

static void _PowerUpCompleteFreeze(uint32 now_sec)
{//上电冻结处理
TTime ttim_poweroff, ttim_now;

	Sec2Time(now_sec, &ttim_now);
	Sec2Time(FreezeFileVar.poweroff_tim, &ttim_poweroff);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : PowerUp_Freeze
//	函数功能 : 冻结上电处理
//	处理过程 : 
//	备    注 : 移植电表软件部代码
//	作    者 : 孙可
//	时    间 : 2021年7月19日
//	返 回 值 : void
//	参数说明 : void
///////////////////////////////////////////////////////////////
void PowerUp_Freeze(void)
{
TTime ttim;
uint32 now_tim_sec;
	
	GetTime(&ttim);
	now_tim_sec = Time2Sec(&ttim);
	
	if(Safe_Read_Stat_Dat_From_FS(FreezeVarFileName, (uint8 *)&FreezeFileVar, sizeof(FreezeFileVar)) == FALSE)
	{
		memset(&FreezeFileVar, 0x00, sizeof(FreezeFileVar));
		Trace("get Freeze file fail!!!");
	}

	/* 掉电时间不为0,且小于上电时间.并且与上电时间差值在5年以内 */
	if(FreezeFileVar.poweroff_tim != 0)
	{
		if((now_tim_sec > FreezeFileVar.poweroff_tim) && ((now_tim_sec - FreezeFileVar.poweroff_tim) <= (86400*366*5)))
		{
			/* 此处移植我公司电表软件部相关代码 */
			_PowerUpCompleteFreeze(now_tim_sec);
		}		
	}
}

void saveDBDataCI(uint32 dwSaveTime,uint32 dwOAD,uint8 byNum)
{
uint8 byI;
uint8 byJ;
uint8 byMax;
uint8 byNo;
uint8 Buffer[256];
uint16 wLen;
uint32 dwMin;
uint32 dwTime;
uint32 dwDI;
TTime tTime;
TTime tFrzTime;
	
TFrzDataType tFrzDataType[] = 
{
	//OAD						日			月
	{OAD_G_ACTIVE_COMB,		0x050600FF,	0x0000FF01},
	{OAD_G_ACTIVE_POS,		0x050601FF,	0x0001FF01},
	{OAD_G_ACTIVE_NEG,		0x050602FF,	0x0002FF01},
	{OAD_G_REACTIVE_COMB1,	0x050603FF,	0x0003FF01},
	{OAD_G_REACTIVE_COMB2,	0x050604FF,	0x0004FF01},
	{OAD_G_REACTIVE_I,		0x050605FF,	0x0005FF01},
	{OAD_G_REACTIVE_II,		0x050606FF,	0x0006FF01},
	{OAD_G_REACTIVE_III,	0x050607FF,	0x0007FF01},
	{OAD_G_REACTIVE_IV,		0x050608FF,	0x0008FF01},
	{OAD_G_APPARENT_POS,	0,			0x0009FF01},
	{OAD_G_APPARENT_NEG,	0,			0x000AFF01},

	{OAD_G_H_ACTIVE_COMB,	0x056100FF,	0x0068FF01},
	{OAD_G_H_ACTIVE_POS,	0x056101FF,	0x0060FF01},
	{OAD_G_H_ACTIVE_NEG,	0x056102FF,	0x0061FF01},
	{OAD_G_H_REACTIVE_COMB1,0x056103FF,	0x0062FF01},
	{OAD_G_H_REACTIVE_COMB2,0x056104FF,	0x0063FF01},
	{OAD_G_H_REACTIVE_I,	0x056105FF,	0x0064FF01},
	{OAD_G_H_REACTIVE_II,	0x056106FF,	0x0065FF01},
	{OAD_G_H_REACTIVE_III,	0x056107FF,	0x0066FF01},
	{OAD_G_H_REACTIVE_IV,	0x056108FF,	0x0067FF01},

	//云南扩展
	{OAD_G_ACTIVE_POS_A,	0xE4150000,	0},
	{OAD_G_ACTIVE_NEG_A,	0xE4160000,	0},
	{OAD_G_REACTIVE_COMB1_A,0xE4170000,	0},
	{OAD_G_REACTIVE_COMB2_A,0xE4180000,	0},

	{OAD_G_ACTIVE_POS_B,	0xE4290000,	0},
	{OAD_G_ACTIVE_NEG_B,	0xE42A0000,	0},
	{OAD_G_REACTIVE_COMB1_B,0xE42B0000,	0},
	{OAD_G_REACTIVE_COMB2_B,0xE42C0000,	0},

	{OAD_G_ACTIVE_POS_C,	0xE43D0000,	0},
	{OAD_G_ACTIVE_NEG_C,	0xE43E0000,	0},
	{OAD_G_REACTIVE_COMB1_C,0xE43F0000,	0},
	{OAD_G_REACTIVE_COMB2_C,0xE4400000,	0},
};
	
	for(byI=1;byI<=byNum;byI++)
	{
		byNo = (uint8)(byNum-byI);
		if (dwOAD == 0x50040200)
			dwMin = (uint32)(dwSaveTime-1440*byNo);
		else if (dwOAD == 0x50060200)
		{			
			Min2Time(dwSaveTime,&tTime);
			
			if (tTime.Mon <= byNo)
			{
				tTime.wYear --;
				tTime.Mon = (uint8)(12-byNo+tTime.Mon);
			}
			else
				tTime.Mon -= byNo;			
			
			if (tTime.Mon == 2)
			{
				if (tTime.wYear%4)
					byMax = 28;
				else
					byMax = 29;
			}
			else if ((tTime.Mon==4) || (tTime.Mon==6) || (tTime.Mon==8)|| (tTime.Mon==10))
				byMax = 30;
			else
				byMax = 31;

			if (tTime.Day >= byMax)
				tTime.Day = byMax;
			dwMin = Time2Min(&tTime);
		}

		for(byJ=0;byJ<ArraySize(tFrzDataType);byJ++)
		{
			if (dwOAD == 0x50040200)
				dwDI = tFrzDataType[byJ].dwDayDI;
			else if (dwOAD == 0x50060200)					
				dwDI = tFrzDataType[byJ].dwMonDI;
			else
				dwDI = 0;

			if (dwDI)
			{
				wLen = GetFrzBackData(dwOAD,dwDI,dwMin,Buffer,sizeof(Buffer));
				if (wLen == 0)
				{
					GetTime(&tTime);
					if (dwOAD == 0x50040200)
					{
						if(HHBYTE(tFrzDataType[byJ].dwOAD) == 0xE4)
						{//云南存储分相电能
 							if(gUsrCfg.byUsrType != MAR_YUN_NAN)
 								continue;
						}
						dwTime = (uint32)(Time2Min(&tTime)/1440*1440);
						if (dwTime == dwSaveTime)								//当日重新补冻
							wLen = S698_Apdu_Get_Oad_Dat(dwOAD,tFrzDataType[byJ].dwOAD,Buffer);
					}
					else
					{
						Min2Time(dwSaveTime,&tFrzTime);							//仅当月重新补冻
						if ((tTime.wYear==tFrzTime.wYear) && (tTime.Mon==tFrzTime.Mon))
							wLen = S698_Apdu_Get_Oad_Dat(dwOAD,tFrzDataType[byJ].dwOAD,Buffer);
					}
				}
				if (wLen)
				{
					if (Buffer[0] == 0x01)
					{
						WriteRecordData(0,dwDI,dwMin,&Buffer[1],(uint16)(wLen-1));
						UpDateFrzBackData(dwOAD,dwDI,dwMin,wLen,Buffer);
					}
				}
			}	
		}
		UpDateFrzBackFile(dwOAD,dwMin);
	}
}

void saveDBDataXL(uint32 dwSaveTime,uint32 dwOAD,uint8 byNum)
{	
uint8 byI;
uint8 byJ;
uint8 byMax;
uint8 byNo;
uint8 Buffer[256];
uint16 wLen;
uint32 dwMin;
uint32 dwDI;
TTime tTime;
uint32 dwTime;
TTime tFrzTime;

TFrzDataType tFrzDataType[] = 
{
	{OAD_G_ACTIVE_POS_DEMAND,		0x050609FF,	0x0101FF01},
	{OAD_G_ACTIVE_NEG_DEMAND,		0x05060AFF,	0x0102FF01},
	{OAD_G_REACTIVE_COMB1_DEMAND,	0x05060BFF,	0x0103FF01},
	{OAD_G_REACTIVE_COMB2_DEMAND,	0x05060CFF,	0x0104FF01},
	{OAD_G_REACTIVE_I_DEMAND,		0,			0x0105FF01},
	{OAD_G_REACTIVE_II_DEMAND,		0,			0x0106FF01},
	{OAD_G_REACTIVE_III_DEMAND,		0,			0x0107FF01},
	{OAD_G_REACTIVE_IV_DEMAND,		0,			0x0108FF01},
	{OAD_G_APPARENT_POS_DEMAND,		0,			0x0109FF01},
	{OAD_G_APPARENT_NEG_DEMAND,		0,			0x010AFF01},
	{OAD_G_ACTIVE_POS_DEMAND,		0x0181FF01,	0},
	{OAD_G_ACTIVE_NEG_DEMAND,		0x0182FF01,	0},
};

	for(byI=1;byI<=byNum;byI++)
	{
		byNo = (uint8)(byNum-byI);
		if (dwOAD == 0x50040200)
			dwMin = (uint32)(dwSaveTime-1440*byNo);
		else if (dwOAD == 0x50060200)
		{			
			Min2Time(dwSaveTime,&tTime);
			
			if (tTime.Mon <= byNo)
			{
				tTime.wYear --;
				tTime.Mon = (uint8)(12-byNo+tTime.Mon);
			}
			else
				tTime.Mon -= byNo;			
			
			if (tTime.Mon == 2)
			{
				if (tTime.wYear%4)
					byMax = 28;
				else
					byMax = 29;
			}
			else if ((tTime.Mon==4) || (tTime.Mon==6) || (tTime.Mon==8)|| (tTime.Mon==10))
				byMax = 30;
			else
				byMax = 31;

			if (tTime.Day >= byMax)
				tTime.Day = byMax;
			dwMin = Time2Min(&tTime);
		}

		for(byJ=0;byJ<ArraySize(tFrzDataType);byJ++)
		{
			if (dwOAD == 0x50040200)
				dwDI = tFrzDataType[byJ].dwDayDI;
			else if (dwOAD == 0x50060200)					
				dwDI = tFrzDataType[byJ].dwMonDI;
			else
				dwDI = 0;
			
			if (dwDI)
			{
				wLen = GetFrzBackData(dwOAD,dwDI,dwMin,Buffer,sizeof(Buffer));
				if (wLen == 0)
				{
					GetTime(&tTime);
					if (dwOAD == 0x50040200)
					{
						dwTime = (uint32)(Time2Min(&tTime)/1440*1440);
						if (dwTime == dwSaveTime)						//仅当日重新补冻
							wLen = S698_Apdu_Get_Oad_Dat(dwOAD,tFrzDataType[byJ].dwOAD,Buffer);
					}
					else
					{
						Min2Time(dwSaveTime,&tFrzTime);					//仅当月重新补冻
						if ((tTime.wYear==tFrzTime.wYear) && (tTime.Mon==tFrzTime.Mon))
							wLen = S698_Apdu_Get_Oad_Dat(dwOAD,tFrzDataType[byJ].dwOAD,Buffer);
					}
				}
				if (wLen)
				{
					if (Buffer[0] == 0x01)
					{
						WriteRecordData(0,dwDI,dwMin,&Buffer[1],(uint16)(wLen-1));
						UpDateFrzBackData(dwOAD,dwDI,dwMin,wLen,Buffer);
					}
				}
			}
		}
		UpDateFrzBackFile(dwOAD,dwMin);
	}	
}

void saveDBDataHGV(uint32 dwSaveTime,uint32 dwOAD,uint8 byDays)
{
uint8 byTmp[128];
uint16 wTmp;
uint8 byI;
uint32 dwMin;
TTime tTime;
	
TFrzDataType tFrzDataType[] = 
{
	{OAD_G_VOL_STAT_U,		0xE1008010,0xE100C010},
	{OAD_G_VOL_STAT_UA,		0xE1008011,0xE100C011},
	{OAD_G_VOL_STAT_UB,		0xE1008012,0xE100C012},
	{OAD_G_VOL_STAT_UC,		0xE1008013,0xE100C013},
	{OAD_G_VOL_STAT_EX_U,	0xE1008060,			0},
	{OAD_G_VOL_STAT_EX_UA,	0xE1008061,			0},
	{OAD_G_VOL_STAT_EX_UB,	0xE1008062,			0},
	{OAD_G_VOL_STAT_EX_UC,	0xE1008063,			0},
};	
	
	Sec2Time(dwSaveTime,&tTime);
	dwMin = Time2Min(&tTime);
	for(byI=0;byI<ArraySize(tFrzDataType);byI++)
	{
		if (dwOAD == 0x50040200)
		{
			if (tFrzDataType[byI].dwDayDI)
			{				
				wTmp = S698_Apdu_Get_Oad_Dat(dwOAD,tFrzDataType[byI].dwOAD,byTmp);
				if (wTmp)
				{
					if (byTmp[0] == 0x01)
						WriteRecordData(0,tFrzDataType[byI].dwDayDI,dwMin,&byTmp[1],(uint16)(wTmp-1));
				}
			}
		}
		else if (dwOAD == 0x50060200)
		{
			if (tFrzDataType[byI].dwMonDI)
			{
				wTmp = S698_Apdu_Get_Oad_Dat(dwOAD,(uint32)(tFrzDataType[byI].dwOAD+0x0100),byTmp);
				if (wTmp)
				{
					if (byTmp[0] == 0x01)
						WriteRecordData(0,tFrzDataType[byI].dwMonDI,dwMin,&byTmp[1],(uint16)(wTmp-1));
				}
			}
		}
	}

	if (dwOAD == 0x50040200)
		api_ClearVRunTimeNow(VOL_STAT_CLEAR_TYPE_DAY);
	else if (dwOAD == 0x50060200)
		api_ClearVRunTimeNow(VOL_STAT_CLEAR_TYPE_MON);
}

void SaveDayData(uint32 dwMins,uint8 byNum)
{//更新日冻结数据
	//1、更新日冻结电度数据
	saveDBDataCI(dwMins,0x50040200,byNum);
	//2、更新日冻结需量数据
	saveDBDataXL(dwMins,0x50040200,byNum);
}

void jcFreezeDaemon(void)
{
static uint32 dwOldCurSave=0;
static uint32 dwOldDaySave=0;
uint8 byDay;
uint8 byMon;
uint8 byInterval;
uint8 byI;
uint8 byJ;
uint8 byK;
uint8 byMax;
uint8 byTmp[128];
uint8 buffer[512];
uint16 wLen;
uint16 wTmp;
int16 Harm[HAMONIC_ANYSIS_NUM];
uint32 dwMin;
uint32 dwTime;
double nTmp;
TTime tSTime;
TTime tETime;
TTime tTime;
BOOL bRc;

TCurvDataType tCurvDataType[] = 
{
	{{OAD_G_VOL,				0,							0,						0},						0x061001FF},
	{{OAD_G_CUR,				0,							0,						0},						0x061002FF},
	{{OAD_G_P,					0,							0,						0},						0x061003FF},
	{{OAD_G_Q,					0,							0,						0},						0x061004FF},
	{{OAD_G_COS,				0,							0,						0},						0x061005FF},
	{{OAD_G_ACTIVE_POS,			OAD_G_ACTIVE_NEG,			OAD_G_REACTIVE_COMB1,	OAD_G_REACTIVE_COMB2},	0x061006FF},
	{{OAD_G_REACTIVE_I,			OAD_G_REACTIVE_II,			OAD_G_REACTIVE_III,		OAD_G_REACTIVE_IV},		0x061007FF},
	{{OAD_G_P_DEMAND_NOW,		OAD_G_Q_DEMAND_NOW,			0,						0},						0x061008FF},
	{{OAD_G_H_ACTIVE_COMB,		0,							0,						0},						0x06100CFF},
	{{OAD_G_H_ACTIVE_POS,		OAD_G_H_ACTIVE_NEG,			0,						0},						0x061106FF},
	{{OAD_G_H_REACTIVE_I,		OAD_G_H_REACTIVE_II,		OAD_G_H_REACTIVE_III,	OAD_G_H_REACTIVE_IV},	0x061107FF},
	{{OAD_G_H_HARM_ACTIVE_POS,	OAD_G_H_HARM_ACTIVE_NEG,	0,						0},						0x061109FF},
	{{OAD_G_H_BASE_ACTIVE_POS,	OAD_G_H_BASE_ACTIVE_NEG,	0,						0},						0x06110AFF},

	{{OAD_G_ACTIVE_COMB,		0,							0,						0},						0x0000FF00},
	{{OAD_G_ACTIVE_POS,			0,							0,						0},						0x0001FF00},
	{{OAD_G_ACTIVE_NEG,			0,							0,						0},						0x0002FF00},
	{{OAD_G_REACTIVE_COMB1,		0,							0,						0},						0x0003FF00},
	{{OAD_G_REACTIVE_COMB2,		0,							0,						0},						0x0004FF00},
	{{OAD_G_REACTIVE_I,			0,							0,						0},						0x0005FF00},
	{{OAD_G_REACTIVE_II,		0,							0,						0},						0x0006FF00},
	{{OAD_G_REACTIVE_III,		0,							0,						0},						0x0007FF00},
	{{OAD_G_REACTIVE_IV,		0,							0,						0},						0x0008FF00},
	{{OAD_G_ACTIVE_POS_DEMAND,	0,							0,						0},						0x0101FF00},
	{{OAD_G_ACTIVE_NEG_DEMAND,	0,							0,						0},						0x0102FF00},
	{{OAD_G_VOL,				0,							0,						0},						0x0201FF00},
	{{OAD_G_CUR,				0,							0,						0},						0x0202FF00},
	{{OAD_G_P,					0,							0,						0},						0x0203FF00},
	{{OAD_G_Q,					0,							0,						0},						0x0204FF00},
	{{OAD_G_COS,				0,							0,						0},						0x0206FF00},
	{{OAD_G_AngU,				OAD_G_AngI,					0,						0},						0x0207FF00},
	{{OAD_G_HARM_UA,			0,							0,						0},						0x020A01FF},
	{{OAD_G_HARM_UB,			0,							0,						0},						0x020A02FF},
	{{OAD_G_HARM_UC,			0,							0,						0},						0x020A03FF},
	{{OAD_G_HARM_IA,			0,							0,						0},						0x020B01FF},
	{{OAD_G_HARM_IB,			0,							0,						0},						0x020B02FF},
	{{OAD_G_HARM_IC,			0,							0,						0},						0x020B03FF},
	{{OAD_G_CUR_ZERO,			0,							0,						0},						0x02800001},
	{{OAD_G_HZ,					0,							0,						0},						0x02800002},
	{{OAD_G_DATETIME,			0,							0,						0},						0x0400010C},
	{{OAD_G_HARM_PA,			0,							0,						0},						0x020C01FF},
	{{OAD_G_HARM_PB,			0,							0,						0},						0x020C02FF},
	{{OAD_G_HARM_PC,			0,							0,						0},						0x020C03FF},
	{{OAD_G_HARM_PT,			0,							0,						0},						0x020C04FF},
	{{OAD_USR_HARM_ANGA,		0,							0,						0},						0x020D01FF},
	{{OAD_USR_HARM_ANGB,		0,							0,						0},						0x020D02FF},
	{{OAD_USR_HARM_ANGC,		0,							0,						0},						0x020D03FF},
};

	if((gVars.jcFailCount>30) || gVars.jcCOMMErrStatus)//连续通信失败或者SPI卡死
		return;

	byInterval = 15;
    GetTime(&tTime);
	dwMin = Time2Min(&tTime);
	if (dwOldCurSave == 0)
		dwOldCurSave = (uint32)(dwMin/byInterval*byInterval);
    
    if((uint32)(dwMin-dwOldCurSave) >= byInterval)
	{
		dwOldCurSave = (uint32)(dwMin/byInterval*byInterval);
		for (byI=0;byI<ArraySize(tCurvDataType);byI++)
		{
			wLen = 0;
			if (HHBYTE(tCurvDataType[byI].dwDI) == 0x06)
			{
				if (LHBYTE(tCurvDataType[byI].dwDI) == 0x06)
				{
					buffer[wLen ++] = dt_array;
					
					if (HLBYTE(tCurvDataType[byI].dwDI) == 0x11)
						buffer[wLen ++] = 2;							//高精度电能
					else
						buffer[wLen ++] = 4;							//普通精度电能
				}
				else if (LHBYTE(tCurvDataType[byI].dwDI) == 0x07)
				{
					buffer[wLen ++] = dt_array;
					buffer[wLen ++] = 4;
				}
				else if (LHBYTE(tCurvDataType[byI].dwDI) == 0x08)
				{
					buffer[wLen ++] = dt_array;
					buffer[wLen ++] = 2;
				}
				else if (LHBYTE(tCurvDataType[byI].dwDI) == 0x09)
				{
					buffer[wLen ++] = dt_array;
					buffer[wLen ++] = 2;
				}
				else if (LHBYTE(tCurvDataType[byI].dwDI) == 0x0A)
				{
					buffer[wLen ++] = dt_array;
					buffer[wLen ++] = 2;
				}
				else if (LHBYTE(tCurvDataType[byI].dwDI) == 0x0C)
				{
					buffer[wLen ++] = dt_array;
					buffer[wLen ++] = 4;
				}
			}
			else if (HHBYTE(tCurvDataType[byI].dwDI) == 0x02)
			{
				if (HLBYTE(tCurvDataType[byI].dwDI) == 0x07)
				{
					buffer[wLen ++] = dt_array;
					buffer[wLen ++] = 6;
				}
				else if (HLBYTE(tCurvDataType[byI].dwDI) == 0x0A)
					buffer[wLen ++] = dt_array;
				else if (HLBYTE(tCurvDataType[byI].dwDI) == 0x0B)
					buffer[wLen ++] = dt_array;
				else if (HLBYTE(tCurvDataType[byI].dwDI) == 0x0C)
					buffer[wLen ++] = dt_array;
				else if (HLBYTE(tCurvDataType[byI].dwDI) == 0x0D)
					buffer[wLen ++] = dt_array;
				else if (HLBYTE(tCurvDataType[byI].dwDI) == 0x80)
				{
					buffer[wLen ++] = dt_array;
					buffer[wLen ++] = 1;
				}
			}

			for (byJ=0;byJ<ArraySize(tCurvDataType[byI].dwOAD);byJ++)
			{
				if (tCurvDataType[byI].dwOAD[byJ])
				{
					memset(byTmp,0,sizeof(byTmp));
					if (HHBYTE(tCurvDataType[byI].dwDI) == 0x06)
					{
						if ((LHBYTE(tCurvDataType[byI].dwDI)==0x06) || (LHBYTE(tCurvDataType[byI].dwDI)==0x07))
						{
							wTmp = S698_Apdu_Get_Oad_Dat(0,tCurvDataType[byI].dwOAD[byJ],byTmp);
							if (wTmp)
							{
								if (HLBYTE(tCurvDataType[byI].dwDI) == 0x11)
								{
									memcpy(&buffer[wLen],&byTmp[3],9);
									wLen += 9;
								}
								else
								{
									memcpy(&buffer[wLen],&byTmp[3],5);
									wLen += 5;							
								}
							}
							else
								buffer[wLen ++] = 0;
						}
						else if (LHBYTE(tCurvDataType[byI].dwDI) == 0x08)
						{
							wTmp = S698_Apdu_Get_Oad_Dat(0,tCurvDataType[byI].dwOAD[byJ],byTmp);
							if (wTmp)
							{	
								memcpy(&buffer[wLen],&byTmp[1],5);
								wLen += 5;
							}
							else
								buffer[wLen ++] = 0;
						}
						else if (LHBYTE(tCurvDataType[byI].dwDI) == 0x09)
						{
							wTmp = S698_Apdu_Get_Oad_Dat(0,tCurvDataType[byI].dwOAD[byJ],byTmp);
							if (wTmp)
							{							
								memcpy(&buffer[wLen],&byTmp[3],9);
								wLen += 9;
							}
							else
								buffer[wLen ++] = 0;
						}
						else if (LHBYTE(tCurvDataType[byI].dwDI) == 0x0A)
						{
							wTmp = S698_Apdu_Get_Oad_Dat(0,tCurvDataType[byI].dwOAD[byJ],byTmp);
							if (wTmp)
							{							
								memcpy(&buffer[wLen],&byTmp[3],9);
								wLen += 9;
							}
							else
								buffer[wLen ++] = 0;
						}
						else if (LHBYTE(tCurvDataType[byI].dwDI) == 0x0C)
						{
							wTmp = S698_Apdu_Get_Oad_Dat(0,tCurvDataType[byI].dwOAD[byJ],byTmp);
							if (wTmp)
							{	
								for (byK=0;byK<byTmp[2];byK++)
								{
									if (byK)
									{
										memcpy(&buffer[wLen],&byTmp[3+byK*9],9);
										wLen += 9;
									}
								}
							}
							else
								buffer[wLen ++] = 0;
						}
						else
						{
							wTmp = S698_Apdu_Get_Oad_Dat(0,tCurvDataType[byI].dwOAD[byJ],byTmp);
							if (wTmp)
							{
								if (byTmp[0] == 1)
								{
									memcpy(&buffer[wLen],&byTmp[1],wTmp-1);
									wLen += (uint16)(wTmp-1);
								}
								else
									buffer[wLen ++] = 0;
							}
							else
								buffer[wLen ++] = 0;
						}
					}
					else if (HHBYTE(tCurvDataType[byI].dwDI) == 0x02)
					{
						wTmp = S698_Apdu_Get_Oad_Dat(0,tCurvDataType[byI].dwOAD[byJ],byTmp);
						if (wTmp)
						{
							if (HLBYTE(tCurvDataType[byI].dwDI) == 0x07)
							{
								for (byK=0;byK<byTmp[2];byK++)
								{									
									memcpy(&buffer[wLen],&byTmp[3+byK*3],3);
									wLen += 3;								
								}
							}
							else if (HLBYTE(tCurvDataType[byI].dwDI) == 0x0A)
							{//谐波电压
								nTmp = 0;
								for (byK=0;byK<HAMONIC_ANYSIS_NUM;byK++)
								{
									nTmp += gdw698Buf_long(&byTmp[4+byK*3],&Harm[byK],TD12);	//先计算2-21次谐波含有率
								}
								
								nTmp = 0;
								for (byK=1;byK<HAMONIC_ANYSIS_NUM;byK++)
								{
									nTmp += (double)(Harm[byK]*Harm[byK]);
								}
								Harm[0] = (int16)sqrt(nTmp);									//再计算2-21次总谐波含有率
								
								buffer[wLen ++] = HAMONIC_ANYSIS_NUM;
								for (byK=0;byK<HAMONIC_ANYSIS_NUM;byK++)
								{
									buffer[wLen ++] = dt_long;
									wLen += gdw698Buf_long(&buffer[wLen],&Harm[byK],TD21);
								}								
							}
							else if (HLBYTE(tCurvDataType[byI].dwDI) == 0x0B)
							{//谐波电流
								int32 HarmVal[HAMONIC_ANYSIS_NUM] = {0};

								nTmp = 0;
								for (byK=0;byK<HAMONIC_ANYSIS_NUM;byK++)
								{
									nTmp += gdw698Buf_double_long(&byTmp[4+byK*5],&HarmVal[byK],TD12);
								}
								
								nTmp = 0;
								for (byK=1;byK<HAMONIC_ANYSIS_NUM;byK++)
								{
									nTmp += (double)(HarmVal[byK]*HarmVal[byK]);
								}
								HarmVal[0] = (int16)sqrt(nTmp);
								
								buffer[wLen ++] = HAMONIC_ANYSIS_NUM;
								for (byK=0;byK<HAMONIC_ANYSIS_NUM;byK++)
								{
									buffer[wLen ++] = dt_double_long;
									wLen += gdw698Buf_double_long(&buffer[wLen],&HarmVal[byK],TD21);
								}
							}
							else if(HLBYTE(tCurvDataType[byI].dwDI) == 0x0C)
							{//谐波功率总 2~21次
								int32 HarmVal[HAMONIC_ANYSIS_NUM] = {0};
								
								nTmp = 0;
								for (byK=1;byK<HAMONIC_ANYSIS_NUM;byK++)
								{
									nTmp += gdw698Buf_double_long(&byTmp[4+byK*5],&HarmVal[byK],TD12);
									HarmVal[0] += HarmVal[byK];
								}							
								buffer[wLen ++] = HAMONIC_ANYSIS_NUM;
								for (byK=0;byK<HAMONIC_ANYSIS_NUM;byK++)
								{
									buffer[wLen ++] = dt_double_long;
									wLen += gdw698Buf_double_long(&buffer[wLen],&HarmVal[byK],TD21);
								}
							}
							else if (HLBYTE(tCurvDataType[byI].dwDI) == 0x0D)
							{//谐波相角 2~21次
								buffer[wLen ++] = byTmp[2]-1;
								for (byK=1;byK<(byTmp[2]);byK++)
								{		
									memcpy(&buffer[wLen],&byTmp[3+byK*3],3);
									wLen += 3;								
								}
							}
							else if (byTmp[0] == 1)
							{
								memcpy(&buffer[wLen],&byTmp[1],wTmp-1);
								wLen += (uint16)(wTmp-1);
							}
							else
								buffer[wLen ++] = 0;
						}
						else
							buffer[wLen ++] = 0;
					}
					else
					{
						wTmp = S698_Apdu_Get_Oad_Dat(0,tCurvDataType[byI].dwOAD[byJ],byTmp);
						if (wTmp)
						{
							if (byTmp[0] == 1)
							{
								memcpy(&buffer[wLen],&byTmp[1],wTmp-1);
								wLen += (uint16)(wTmp-1);
							}
							else
								buffer[wLen ++] = 0;
						}
						else
							buffer[wLen ++] = 0;
					}
				}
			}
			if (wLen)
				WriteRecordData(0,tCurvDataType[byI].dwDI,dwOldCurSave,buffer,wLen);
		}
    }

	byDay = 0;
	byMon = 0;
	if(dwOldDaySave == 0)
	{
		wLen = sizeof(buffer);		

		Min2Time((uint32)(dwMin/1440*1440+1440),&tETime);
		Min2Time((uint32)(dwMin/1440*1440),&tSTime);
		
		memset(buffer,0,wLen);
		if(DBC_ERR_SUCCESS == GetRecordDataByTime(0,&tSTime,&tETime,0x050601FF,buffer,wLen))
		{
			DBC_READRECORDBEGIN_RESP_T *presp = (DBC_READRECORDBEGIN_RESP_T*)buffer;
			if (presp->arrynum)
			{
				dwOldDaySave = (uint32)(dwMin/1440*1440);
				bRc = FALSE;
			}
			else
				bRc = TRUE;
		}
		else
			bRc = TRUE;

		if (bRc)
		{
			for(byI=1;byI<31;byI++)
			{
				dwTime = (uint32)(dwMin/1440*1440-byI*1440);
				Min2Time(dwTime,&tSTime);
				Min2Time((uint32)(dwTime+1440),&tETime);	

				memset(buffer,0,wLen);
				if(DBC_ERR_SUCCESS == GetRecordDataByTime(0,&tSTime,&tETime,0x050601FF,buffer,wLen))
				{
					DBC_READRECORDBEGIN_RESP_T *presp = (DBC_READRECORDBEGIN_RESP_T*)buffer;
					if (presp->arrynum)
						break;
					else
						byDay ++;
				}
				else
					byDay ++;
			}		
		}

		if (byDay)
		{
			Min2Time((uint32)(dwMin/1440*1440-1440),&tSTime);
			SaveDayData(Time2Min(&tSTime),byDay);
			byDay = 0;
		}

		Min2Time((uint32)(dwMin/1440*1440),&tSTime);
		tSTime.Day = pGetPara()->FrzTimePara.MonEngFrzTime.Day;
		memcpy(&tETime,&tSTime,sizeof(TTime));		
		if (tETime.Mon == 12)
		{
			tETime.Mon = 1;
			tETime.wYear ++;
		}
		else
			tETime.Mon ++;		

		memset(buffer,0,wLen);
		if (DBC_ERR_SUCCESS == GetRecordDataByTime(0,&tSTime,&tETime,0x0001FF01,buffer,wLen))
		{
			DBC_READRECORDBEGIN_RESP_T *presp = (DBC_READRECORDBEGIN_RESP_T*)buffer;
			if (presp->arrynum)
				bRc = FALSE;
			else
				bRc = TRUE;
		}
		else
			bRc = TRUE;
		if (bRc)
		{
			for(byI=1;byI<12;byI++)
			{
				if (tSTime.Mon == 1)
				{
					tSTime.Mon = 12;
					tSTime.wYear --;
				}
				else
					tSTime.Mon --;
				
				if (tSTime.Mon == 2)
				{
					if (tTime.wYear%4)
						byMax = 28;
					else
						byMax = 29;
				}
				else if ((tSTime.Mon==4) || (tSTime.Mon==6) || (tSTime.Mon==8)|| (tSTime.Mon==10))
					byMax = 30;
				else
					byMax = 31;
				
				if (tSTime.Day >= byMax)
					tSTime.Day = byMax;

				memcpy(&tETime,&tSTime,sizeof(TTime));
				tETime.Day = 1;
				dwTime = Time2Min(&tETime);
				dwTime += GetMonMins(&tETime);
				Min2Time(dwTime,&tETime);

				memset(buffer,0,wLen);
				if (DBC_ERR_SUCCESS == GetRecordDataByTime(0,&tSTime,&tETime,0x0001FF01,buffer,wLen))
				{
					DBC_READRECORDBEGIN_RESP_T *presp = (DBC_READRECORDBEGIN_RESP_T*)buffer;
					if (presp->arrynum)
						break;
					else
						byMon += 1;
				}
				else
					byMon += 1;
			}

			if (byMon)
			{
				Min2Time((uint32)(dwMin/1440*1440),&tSTime);
				if (tSTime.Mon == 1)
				{
					tSTime.Mon = 12;
					tSTime.wYear --;
				}
				else
					tSTime.Mon --;				
				tSTime.Day = pGetPara()->FrzTimePara.MonEngFrzTime.Day;

				//1、更新月冻结电度数据
				saveDBDataCI(Time2Min(&tSTime),0x50060200,byMon);
				//2、更新月冻结需量数据
				saveDBDataXL(Time2Min(&tSTime),0x50060200,byMon);
				byMon = 0;
			}
		}
	}
	
	if((uint32)(dwMin-dwOldDaySave) >= 1440)
	{
		FrzFileManager(FOLDER_DAY_FRZ_PATH,31);		
		FrzFileManager(FOLDER_MON_FRZ_PATH,12);

		dwOldDaySave = (uint32)(dwMin/1440*1440);

		byDay += 1;
		SaveDayData(dwOldDaySave,byDay);
		
		if(tTime.Day == pGetPara()->FrzTimePara.MonEngFrzTime.Day)
		{
			byMon += 1;
			Min2Time(dwOldDaySave,&tTime);
			tTime.Day = pGetPara()->FrzTimePara.MonEngFrzTime.Day;
			//1、更新月冻结电度数据
			saveDBDataCI(Time2Min(&tTime),0x50060200,byMon);
			//2、更新月冻结需量数据
			saveDBDataXL(Time2Min(&tTime),0x50060200,byMon);
		}
	}	
}

void SaveCurStatic(uint32 dwSaveTime,uint32 dwOAD)
{
	uint8 byTmp[128];
	uint16 wTmp;
	uint8 byI;
	uint32 dwMin;
	TTime tTime;
	
	TFrzDataType tFrzDataType[] = 
	{
		{0x21340200,0xE1008015,0xE100C015},
		{0x21350200,0xE1008016,0xE100C016},
		{0x21360200,0xE1008017,0xE100C017},
		{0x21340200,0xE1008057,			0},
		{0x21350200,0xE1008058,			0},
		{0x21360200,0xE1008059,			0},
	};	
	
	Sec2Time(dwSaveTime,&tTime);
	dwMin = Time2Min(&tTime);
	for(byI=0;byI<ArraySize(tFrzDataType);byI++)
	{
		if (dwOAD == 0x50040200)
		{
			if (tFrzDataType[byI].dwDayDI)
			{
				if ((uint8)(LLBYTE(tFrzDataType[byI].dwDayDI)&0xF0) == 0x50)
					wTmp = S698_Apdu_Get_Oad_Dat((uint32)(dwOAD|0x0100),tFrzDataType[byI].dwOAD,byTmp);
				else
					wTmp = S698_Apdu_Get_Oad_Dat(dwOAD,tFrzDataType[byI].dwOAD,byTmp);
				
				if (wTmp)
				{
					if (byTmp[0] == 0x01)
						WriteRecordData(0,tFrzDataType[byI].dwDayDI,dwMin,&byTmp[1],(uint16)(wTmp-1));
				}				
			}			
		}
		else if (dwOAD == 0x50060200)
		{
			if (tFrzDataType[byI].dwMonDI)
			{
				wTmp = S698_Apdu_Get_Oad_Dat(dwOAD,(uint32)(tFrzDataType[byI].dwOAD+0x0100),byTmp);
				if (wTmp)
				{
					if (byTmp[0] == 0x01)
						WriteRecordData(0,tFrzDataType[byI].dwMonDI,dwMin,&byTmp[1],(uint16)(wTmp-1));
				}
			}
		}
	}	
}

void SavePowStatic(uint32 dwSaveTime,uint32 dwOAD)
{
	uint8 byTmp[128];
	uint16 wTmp;
	uint8 byI;
	uint32 dwMin;
	TTime tTime;
	
	TFrzDataType tFrzDataType[] = 
	{
		{0x21380200,0xE1008018,0xE100C018},
		{0x21390200,0xE1008019,0xE100C019},
	};	
	
	Sec2Time(dwSaveTime,&tTime);
	dwMin = Time2Min(&tTime);
	for(byI=0;byI<ArraySize(tFrzDataType);byI++)
	{
		if (dwOAD == 0x50040200)
		{
			wTmp = S698_Apdu_Get_Oad_Dat(dwOAD,tFrzDataType[byI].dwOAD,byTmp);
			if (wTmp)
			{
				if (byTmp[0] == 0x01)
					WriteRecordData(0,tFrzDataType[byI].dwDayDI,dwMin,&byTmp[1],(uint16)(wTmp-1));
			}
		}
		else if (dwOAD == 0x50060200)
		{
			wTmp = S698_Apdu_Get_Oad_Dat(dwOAD,(uint32)(tFrzDataType[byI].dwOAD+0x0100),byTmp);
			if (wTmp)
			{
				if (byTmp[0] == 0x01)
					WriteRecordData(0,tFrzDataType[byI].dwMonDI,dwMin,&byTmp[1],(uint16)(wTmp-1));
			}
		}
	}	
}

void SavePowFacStatic(uint32 dwSaveTime,uint32 dwOAD)
{
	uint8 byTmp[128];
	uint16 wTmp;
	uint8 byI;
	uint32 dwMin;
	TTime tTime;
	
	TFrzDataType tFrzDataType[] = 
	{
		{0x213A0200,0xE100801A,0xE100C01A},
	};	
	
	Sec2Time(dwSaveTime,&tTime);
	dwMin = Time2Min(&tTime);
	for(byI=0;byI<ArraySize(tFrzDataType);byI++)
	{
		if (dwOAD == 0x50040200)
		{
			wTmp = S698_Apdu_Get_Oad_Dat(dwOAD,tFrzDataType[byI].dwOAD,byTmp);
			if (wTmp)
			{
				if (byTmp[0] == 0x01)
					WriteRecordData(0,tFrzDataType[byI].dwDayDI,dwMin,&byTmp[1],(uint16)(wTmp-1));
			}
		}
		else if (dwOAD == 0x50060200)
		{
			wTmp = S698_Apdu_Get_Oad_Dat(dwOAD,(uint32)(tFrzDataType[byI].dwOAD+0x0100),byTmp);
			if (wTmp)
			{
				if (byTmp[0] == 0x01)
					WriteRecordData(0,tFrzDataType[byI].dwMonDI,dwMin,&byTmp[1],(uint16)(wTmp-1));
			}
		}
	}	
}

void SaveImbStatic(uint32 dwSaveTime,uint32 dwOAD)
{
	uint8 byTmp[128];
	uint16 wTmp;
	uint8 byI;
	uint32 dwMin;
	TTime tTime;
	
	TFrzDataType tFrzDataType[] = 
	{
		{0x213B0200,0xE1008020,0xE100C020},
		{0x213B0200,0xE1008049,			0},
		{0x213C0200,0xE1008021,0xE100C021},		
	};	
	
	Sec2Time(dwSaveTime,&tTime);
	dwMin = Time2Min(&tTime);
	for(byI=0;byI<ArraySize(tFrzDataType);byI++)
	{
		if (dwOAD == 0x50040200)
		{
			if (tFrzDataType[byI].dwDayDI)
			{
				if (tFrzDataType[byI].dwDayDI == 0xE1008049)
					wTmp = S698_Apdu_Get_Oad_Dat((uint32)(dwOAD|0x0100),tFrzDataType[byI].dwOAD,byTmp);
				else
					wTmp = S698_Apdu_Get_Oad_Dat(dwOAD,tFrzDataType[byI].dwOAD,byTmp);
				if (wTmp)
				{
					if (byTmp[0] == 0x01)
						WriteRecordData(0,tFrzDataType[byI].dwDayDI,dwMin,&byTmp[1],(uint16)(wTmp-1));
				}
			}
		}
		else if (dwOAD == 0x50060200)
		{
			if (tFrzDataType[byI].dwMonDI)
			{
				wTmp = S698_Apdu_Get_Oad_Dat(dwOAD,(uint32)(tFrzDataType[byI].dwOAD+0x0100),byTmp);
				if (wTmp)
				{
					if (byTmp[0] == 0x01)
						WriteRecordData(0,tFrzDataType[byI].dwMonDI,dwMin,&byTmp[1],(uint16)(wTmp-1));
				}
			}
		}
	}	
}

void SavePfSecStatic(uint32 dwSaveTime,uint32 dwOAD)
{
	uint8 byTmp[128];
	uint16 wTmp;
	uint8 byI;
	uint32 dwMin;
	TTime tTime;
	
	TFrzDataType tFrzDataType[] = 
	{
		{0x21500200,0xE1008043,0xE100C043},
		{0x21510200,0xE1008044,0xE100C044},
		{0x21520200,0xE1008045,0xE100C045},
		{0x21530200,0xE1008046,0xE100C046},
	};	
	
	Sec2Time(dwSaveTime,&tTime);
	dwMin = Time2Min(&tTime);
	for(byI=0;byI<ArraySize(tFrzDataType);byI++)
	{
		if (dwOAD == 0x50040200)
		{
			wTmp = S698_Apdu_Get_Oad_Dat(dwOAD,tFrzDataType[byI].dwOAD,byTmp);
			if (wTmp)
			{
				if (byTmp[0] == 0x01)
					WriteRecordData(0,tFrzDataType[byI].dwDayDI,dwMin,&byTmp[1],(uint16)(wTmp-1));
			}				
		}
		else if (dwOAD == 0x50060200)
		{
			wTmp = S698_Apdu_Get_Oad_Dat(dwOAD,(uint32)(tFrzDataType[byI].dwOAD+0x0100),byTmp);
			if (wTmp)
			{
				if (byTmp[0] == 0x01)
					WriteRecordData(0,tFrzDataType[byI].dwMonDI,dwMin,&byTmp[1],(uint16)(wTmp-1));
			}
		}
	}	
}

void SaveVolFluctuat(uint32 dwSaveTime,uint32 dwOAD)
{
	uint8 byTmp[128];
	uint16 wTmp;
	uint8 byI;
	uint32 dwMin;
	TTime tTime;
	
	TFrzDataType tFrzDataType[] = 
	{
		{0x21810201,0xE1008028,0xE100C028},
		{0x21810202,0xE1008029,0xE100C029},
		{0x21810203,0xE100802A,0xE100C02A},
	};
	
	Sec2Time(dwSaveTime,&tTime);
	dwMin = Time2Min(&tTime);
	for(byI=0;byI<ArraySize(tFrzDataType);byI++)
	{
		if (dwOAD == 0x50040200)
		{
			wTmp = S698_Apdu_Get_Oad_Dat(dwOAD,tFrzDataType[byI].dwOAD,byTmp);
			if (wTmp)
			{
				if (byTmp[0] == 0x01)
					WriteRecordData(0,tFrzDataType[byI].dwDayDI,dwMin,&byTmp[1],(uint16)(wTmp-1));
			}
		}
		else if (dwOAD == 0x50060200)
		{
			wTmp = S698_Apdu_Get_Oad_Dat(dwOAD,(uint32)(tFrzDataType[byI].dwOAD+0x0100),byTmp);
			if (wTmp)
			{
				if (byTmp[0] == 0x01)
					WriteRecordData(0,tFrzDataType[byI].dwMonDI,dwMin,&byTmp[1],(uint16)(wTmp-1));
			}
		}
	}	
}

void Hook_Save_Stat_Dat(void)
{
	Hook_Save_Vol_Stat_Dat();

	Hook_Save_Pow_Stat_Dat();

	Hook_Save_PowFac_Stat_Dat();

	Hook_Save_PfSec_Stat_Dat();

	Hook_Save_Imb_Stat_Dat();

	Hook_Save_Diff_Stat_Dat();

	Hook_Save_Cur_Stat_Dat();

	Hook_Save_Vol_Fluc_Stat_Dat();

	Hook_Save_Vol_Harm_Stat_Dat();

	Hook_Save_Cur_Harm_Stat_Dat();

	Hook_Save_Freq_Stat_Dat();

	Hook_Save_Flick_Stat_Dat();

	Hook_Save_Vol_Aber_Stat_Dat();

	Hook_Save_alm_Stat_Dat();

	Hook_Save_MeterDbase_Dat();

	Hook_Save_Quality_Stat_Dat();
}

void PowerUp_Stat_Dat(void)
{
	PowerUp_Vol_Stat_Dat();

	PowerUp_Pow_Stat_Dat();

	PowerUp_PowFac_Stat_Dat();

	PowerUp_PfSec_Stat_Dat();

	PowerUp_Imb_Stat_Dat();

	PowerUp_Diff_Stat_Dat();

	PowerUp_Cur_Stat_Dat();

	PowerUp_Vol_Fluc_Stat_Dat();

	PowerUp_Vol_Harm_Stat_Dat();

	PowerUp_Cur_Harm_Stat_Dat();

	PowerUp_Freq_Stat_Dat();

	PowerUp_Flick_Stat_Dat();

	PowerUp_Vol_Aber_Stat_Dat();

	PowerUp_alm_Stat_Dat();

	PowerUp_MeterDbase_Dat();

	PowerUp_Quality_Stat_Dat();
}

void UpDateFrzBackData(uint32 dwMain,uint32 dwDI,uint32 dwFrzTime,uint16 wLen,uint8 *pBuf)
{
	BOOL bRc;
	uint8 byI;
	uint8 byNo;
	char szPath[128];
	TTime tTime;
	TFileRead tFR;
	TFileInfo tFI;
	TFrzBackData *pFrzData;
	TFrzBackUnit *pFrzUnit;

	pFrzData = &tFrzBack.tFrzBackData;
	if ((pFrzData->dwFrzTime!=dwFrzTime) || (pFrzData->dwMain!=dwMain))
	{		
		memset(&tFrzBack,0,sizeof(TFrzBack));
		Min2Time(dwFrzTime,&tTime);
		memset(szPath,0,sizeof(szPath));
		if (HIWORD(dwMain) == 0x5004)
			sprintf(szPath,"%sFrz_%04u-%02u-%02u.dat",FOLDER_DAY_FRZ_PATH,tTime.wYear,tTime.Mon,tTime.Day);
		else
			sprintf(szPath,"%sFrz_%04u-%02u-%02u.dat",FOLDER_MON_FRZ_PATH,tTime.wYear,tTime.Mon,tTime.Day);

		bRc = TRUE;
		if (FileGetInfo(szPath,&tFI))
		{
			if (tFI.FileLen == sizeof(TFrzBackData))
			{
				tFR.iszName = szPath;
				tFR.idwOffset = 0;
				tFR.idwBufLen = sizeof(TFrzBackData);
				tFR.ipvBuf = pFrzData;
				if (FileRead(&tFR) == 0)												//该数据文件不存在 需生成文件
				{
					if ((pFrzData->dwImagicB==IMAGIC_B) && (pFrzData->dwImagicE==IMAGIC_E))
						bRc = FALSE;
				}
			}
		}
		if (bRc)
		{
			pFrzData->dwImagicB = IMAGIC_B;
			pFrzData->dwImagicE = IMAGIC_E;
			pFrzData->dwFrzTime = dwFrzTime;
			pFrzData->dwMain = dwMain;
		}
	}

	byNo = 0xFF;
	for (byI=0;byI<ArraySize(pFrzData->tFrzUnit);byI++)
	{
		pFrzUnit = &pFrzData->tFrzUnit[byI];
		if (pFrzUnit->dwDI == dwDI)
		{
			bRc = TRUE;
			if (pFrzUnit->wLen == wLen)
			{
				if (pFrzUnit->wCRC == CRC16_1021(0x6203,pBuf,wLen))
					bRc = FALSE;										//数据已存在 无需更新
			}
			if (bRc)													//数据不一致 需更新
			{
				if (wLen <= sizeof(pFrzUnit->Buf))
				{
					pFrzUnit->wLen = wLen;
					memcpy(pFrzUnit->Buf,pBuf,wLen);
					pFrzUnit->wCRC = CRC16_1021(0x6203,pBuf,wLen);
					tFrzBack.byFlag = 0x5A;
				}
				else
					memset(pFrzUnit,0,sizeof(TFrzBackUnit));				
			}
			break;
		}
		else if (pFrzUnit->wLen == 0)									//数据不存在 记录第一个空位置 用于新增
		{
			if (byNo == 0xFF)
				byNo = byI;
		}
	}

	if (byI >= ArraySize(pFrzData->tFrzUnit))
	{
		bRc = TRUE;
		if (byNo == 0xFF)
			bRc = FALSE;		
	}
	else
		bRc = FALSE;

	if (bRc)															//新增一条数据
	{
		pFrzUnit = &pFrzData->tFrzUnit[byNo];		
		if (wLen <= sizeof(pFrzUnit->Buf))
		{
			pFrzUnit->dwDI = dwDI;
			pFrzUnit->wLen = wLen;			
			memcpy(pFrzUnit->Buf,pBuf,wLen);
			pFrzUnit->wCRC = CRC16_1021(0x6203,pBuf,wLen);
			tFrzBack.byFlag = 0x5A;
		}
	}
}

void UpDateFrzBackFile(uint32 dwMain,uint32 dwFrzTime)
{
	char szPath[128];
	TTime tTime;
	TFileWrite tFW;
	TFrzBackData *pFrzData;

	pFrzData = &tFrzBack.tFrzBackData;
	if ((pFrzData->dwFrzTime==dwFrzTime) && (pFrzData->dwMain==dwMain))
	{
		if (tFrzBack.byFlag == 0x5A)
		{
			Min2Time(dwFrzTime,&tTime);
			memset(szPath,0,sizeof(szPath));
			if (HIWORD(dwMain) == 0x5004)
				sprintf(szPath,"%sFrz_%04u-%02u-%02u.dat",FOLDER_DAY_FRZ_PATH,tTime.wYear,tTime.Mon,tTime.Day);
			else
				sprintf(szPath,"%sFrz_%04u-%02u-%02u.dat",FOLDER_MON_FRZ_PATH,tTime.wYear,tTime.Mon,tTime.Day);
			tFW.iszName = szPath;
			tFW.idwOffset = 0;
			tFW.idwBufLen = sizeof(TFrzBackData);
			tFW.ipvBuf = pFrzData;
			if (FileWrite(&tFW))
				app_Trace("File Write:%s Fail",tFW.iszName);
			tFrzBack.byFlag = 0;
		}
	}
}

uint16 GetFrzBackData(uint32 dwMain,uint32 dwDI,uint32 dwFrzTime,uint8 *pBuf,uint16 wMax)
{
	BOOL bRc;
	uint8 byI;
	uint16 wLen;
	char szPath[128];
	TTime tTime;
	TFileRead tFR;
	TFileInfo tFI;
	TFrzBackData *pFrzData;
	TFrzBackUnit *pFrzUnit;

	wLen = 0;
	pFrzData = &tFrzBack.tFrzBackData;
	if ((pFrzData->dwFrzTime!=dwFrzTime) || (pFrzData->dwMain!=dwMain))
	{		
		memset(&tFrzBack,0,sizeof(TFrzBack));
		
		Min2Time(dwFrzTime,&tTime);
		memset(szPath,0,sizeof(szPath));
		if (HIWORD(dwMain) == 0x5004)
			sprintf(szPath,"%sFrz_%04u-%02u-%02u.dat",FOLDER_DAY_FRZ_PATH,tTime.wYear,tTime.Mon,tTime.Day);
		else
			sprintf(szPath,"%sFrz_%04u-%02u-%02u.dat",FOLDER_MON_FRZ_PATH,tTime.wYear,tTime.Mon,tTime.Day);

		bRc = FALSE;
		if (FileGetInfo(szPath,&tFI))
		{
			if (tFI.FileLen == sizeof(TFrzBackData))
			{
				tFR.iszName = szPath;
				tFR.idwOffset = 0;
				tFR.idwBufLen = sizeof(TFrzBackData);
				tFR.ipvBuf = pFrzData;
				if (FileRead(&tFR) == 0)
				{
					if ((pFrzData->dwImagicB==IMAGIC_B) && (pFrzData->dwImagicE==IMAGIC_E))
						bRc = TRUE;
				}
			}
		}
	}
	else
		bRc = TRUE;

	if (bRc)
	{
		for (byI=0;byI<ArraySize(pFrzData->tFrzUnit);byI++)
		{
			pFrzUnit = &pFrzData->tFrzUnit[byI];
			if (pFrzUnit->dwDI == dwDI)
			{			
				if (pFrzUnit->wLen <= wMax)
				{
					if (pFrzUnit->wCRC == CRC16_1021(0x6203,pFrzUnit->Buf,pFrzUnit->wLen))
					{
						wLen = pFrzUnit->wLen;					
						memcpy(pBuf,pFrzUnit->Buf,pFrzUnit->wLen);
					}
				}
				break;
			}
		}
	}
	return wLen;
}

static uint32 GetFileTime(char *pFile)
{
	TTime tTime;
	char *pStr;

	memset(&tTime,0,sizeof(TTime));
	pStr = pFile;

	pStr += 3;															//Frz

	pStr += 1;															//_

	tTime.wYear = (uint16)ASCII2INT(pStr,4);
	pStr += 4;															//Year

	pStr += 1;															//-

	tTime.Mon = (uint8)ASCII2INT(pStr,2);
	pStr += 2;															//Mon

	pStr += 1;															//-

	tTime.Day = (uint8)ASCII2INT(pStr,2);
	pStr += 2;															//Day

	return Time2Sec(&tTime);
}

void FrzFileManager(char *pPath,uint16 wMax)
{
	TFILEINFO *pFileInfo;
	TFILEINFO *pSort;
	struct dirent *pEnt;
	DIR *pDir;
	TTime tTime;
	char szCmd[128];
	char szPath[128];
	int nNum;
	int nI;
	int nTime;
	int nFrzTime;

	GetTime(&tTime);
	nTime = (int)(Time2Sec(&tTime)/86400*86400);
	pFileInfo = (TFILEINFO *)MemAlloc(sizeof(TFILEINFO)*MAX_FRZ_FILE_NUM);
	if (pFileInfo)
	{
		nNum = 0;
		memset(pFileInfo,0,sizeof(TFILEINFO)*MAX_FRZ_FILE_NUM);
		pDir = opendir(pPath);
		if (pDir)
		{
			while (TRUE)
			{
				pEnt = readdir(pDir);
				if (pEnt)
				{
					if (strstr(pEnt->d_name,".dat"))
					{
						if (nNum >= MAX_FRZ_FILE_NUM)					//文件数量过大 清除所有该类型文件
						{
							strcpy(szCmd,"rm ");
							strcat(szCmd,pPath);
							strcat(szCmd,"*.dat");
#if(MOS_LINUX)
							system(szCmd);
#endif
							nNum = 0;
							memset(pFileInfo,0,sizeof(TFILEINFO)*wMax);
							break;
						}
						strcpy(szPath,pPath);
						strcat(szPath,pEnt->d_name);
						nFrzTime = (int)GetFileTime(pEnt->d_name);						
						if (nFrzTime > nTime)
							FileDelete(szPath);							//删除未来时间的文件
						else
						{
							strcpy(pFileInfo[nNum].szPath,szPath);
							pFileInfo[nNum].nTime = nFrzTime;			//记录最近一次修改时间
							nNum += 1;							
						}
					}
				}
				else
					break;
			}
			closedir(pDir);
		}

		if (nNum >= wMax)
		{
			pSort = pFileInfo;											//qsort函数直接修改传入数组 故待排序地址需采用原申请地址的备份 否则无法释放内存
			qsort(pSort,nNum,sizeof(TFILEINFO),CompareTime);			//文件列表按照文件修改时间升序排列
			
			nNum -= wMax;												//待删除文件数量
			for (nI=0;nI<(int)(nNum+1);nI++)
				FileDelete(pSort[nI].szPath);							//删除多余文件			
		}
		MemFree(pFileInfo);
	}
}

static void ClearFrzBackFile(char *pPath)
{
	struct dirent *pEnt;
	DIR *pDir;
	char szPath[128];	
	
	pDir = opendir(pPath);
	if (pDir)
	{
		while (TRUE)
		{
			pEnt = readdir(pDir);
			if (pEnt)
			{
				if (strstr(pEnt->d_name,".dat"))
				{
					strcpy(szPath,pPath);
					strcat(szPath,pEnt->d_name);					
					FileDelete(szPath);					
				}
			}
			else
				break;
		}
		closedir(pDir);
	}	
}

void ClearFrzFile(void)
{
	uint8 byI;
	
	for (byI=0;byI<2;byI++)
	{
		if (byI)
			ClearFrzBackFile(FOLDER_MON_FRZ_PATH);
		else
			ClearFrzBackFile(FOLDER_DAY_FRZ_PATH);
	}
}

BOOL GetLastFrzTime(char *pPath,uint32 *pFrzTime)
{
	struct dirent *pEnt;
	DIR *pDir;
	uint32 dwTime;
	uint32 dwTmp;
	TTime tTime;
	
	dwTime = 0xFFFFFFFF;
	pDir = opendir(pPath);
	if (pDir)
	{
		while (TRUE)
		{
			pEnt = readdir(pDir);
			if (pEnt)
			{
				if (strstr(pEnt->d_name,".dat"))
				{
					dwTmp = GetFileTime(pEnt->d_name);
					Sec2Time(dwTmp,&tTime);
					dwTmp = Time2Min(&tTime);
					if (dwTime == 0xFFFFFFFF)
						dwTime = dwTmp;
					else if (dwTmp > dwTime)
						dwTime = dwTmp;
				}
			}
			else
				break;
		}
		closedir(pDir);
	}
	
	*pFrzTime = dwTime;
	if (dwTime == 0xFFFFFFFF)
		return FALSE;
	else
		return TRUE;
}