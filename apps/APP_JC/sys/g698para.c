///////////////////////////////////////////////////////////////
//	文 件 名 :g698para.c
//	文件功能 :营销用APP参数初始化
//	作    者 : jjy
//	创建时间 : 2020年4月30日
//	项目名称 ：Apps
//	操作系统 :
//	备    注 :
//	历史记录： :
///////////////////////////////////////////////////////////////
#include "app_jc.h"
#include "alarm.h"
#include "SdataCenter.h"
#include "cJSON.h"

/* 加载默认冻结参数 */
extern void Load_Default_Freeze_Para(TMeterPara *pPara);
static TMeterPara MeterPara={0};
BOOL Flag_Measure=FALSE,Flag_Measure2026=FALSE;
uint16 sync_oadArray[19]={0x4008,0x4009,0x400C,0x4015,0x4112,0x4113,0x4114,0x4100,0x4101,0x4012,0x3049,0x304A,0x304B,0xDF80,0xDF55,0xDF56,0xDF57,0xDF58,0xDF59};

/*	获取参数结构体指针 */
TMeterPara *pGetPara(void)
{
	return &MeterPara;
}

static void _sync_Measure_para2_mcu(uint32 dwOAD,TMeterPara *pPara)
{
uint8 byI;

	for(byI=0;byI<ArraySize(sync_oadArray);byI++)
	{
		if(HIWORD(dwOAD)==sync_oadArray[byI])
		{
			Flag_Measure = TRUE;
			pPara->dwSyncFlag |= (1<<byI);
			return;
		}
	}
	//设置8个时段
	if(HIWORD(dwOAD) == 0x4017)
	{
		pPara->dwSyncFlag2 = 0xFF;
	}
}
/* 加载默认交流采样参数 */
static void _Load_Default_ACS_Para(TMeterPara *pPara)
{
	if (pGetPara()->stdVolt == 1000)
		pPara->AcsPara.line_cfg = 3;
	else
		pPara->AcsPara.line_cfg = 4;
	pPara->AcsPara.Un		= (uint16)((pGetPara()->stdVolt * U_Point)/10);
	pPara->AcsPara.Ib 		= (uint32)(pGetPara()->stdCur * I_Point);
	pPara->AcsPara.Imax 	= (uint32)(pGetPara()->maxCur * I_Point);
	pPara->AcsPara.Freq		= (uint16)(50.0f * Hz_Point);
	if (pGetPara()->stdVolt == 1000)
		pPara->AcsPara.RatedCap	= (uint32)(PQS_Point*(float)pPara->AcsPara.Un/U_Point * (float)pPara->AcsPara.Imax/I_Point * PH_C);
	else
		pPara->AcsPara.RatedCap	= (uint32)(PQS_Point*(float)pPara->AcsPara.Un/U_Point * (float)pPara->AcsPara.Imax/I_Point * PH_NUM);
#if(ECU)
	pPara->AcsPara.Istart_D3 = (uint8)(0.003f * DOT3);
#else
	pPara->AcsPara.Istart_D3 = (uint8)(0.001f * DOT3);
#endif
	pPara->AcsPara.Pstart_D3 = (uint8)(0.001f * DOT3);
	pPara->AcsPara.CT = 1;
	pPara->AcsPara.PT = 1;
}

/* 加载默认费率类参数 */
static void _Load_Default_Ratio_Para(TMeterPara *pPara)
{
	uint8 byI;
	uint8 byJ;

	/* 两套时区表切换时间 */
	memset(&pPara->TwoTimeAreaSwTime, 0x00, sizeof(OOP_DATETIME_S_T));

	/* 两套日时段切换时间 */
	memset(&pPara->TwoDayTimSegSwTime, 0x00, sizeof(OOP_DATETIME_S_T));

	/* 时区时段数 */
	pPara->periodPara.yPeriod = 1;
	pPara->periodPara.dPeriodMet = 1;
	pPara->periodPara.dPeriod = 48;
	pPara->periodPara.rate = 4;
	pPara->periodPara.pubHoliday = 0;

	/* 公共假日表 */
	memset(&pPara->holiDayCfg, 0x00, sizeof(OOP_PUBHOLIDAY_T));

	/* 周休日特征字 */
	pPara->sunny = 0x7F;

	/* 周休日釆用的日时段表号 */
	pPara->WeekHolidaySegNo = RATE_1_JIAN;

	/* 当前套时区表 */
	pPara->zoneCfg.nNum = 1;
	pPara->zoneCfg.period[0].mon = 1;
	pPara->zoneCfg.period[0].day = 1;
	pPara->zoneCfg.period[0].meterNum = 1;

	/* 备用套时区表 */
	memset(&pPara->zoneCfg_back, 0x00, sizeof(OOP_TIMEZONE_T));

	/* 当前套日时段表 */
	pPara->dayPeriodCfg.nNum = 1;
	for (byI=0;byI<pPara->dayPeriodCfg.nNum;byI++)
	{
		pPara->dayPeriodCfg.dPeriod[byI].nNum = 48;
		for (byJ=0;byJ<pPara->dayPeriodCfg.dPeriod[byI].nNum;byJ++)
		{
			pPara->dayPeriodCfg.dPeriod[byI].period[byJ].hour = (uint8)(byJ/2);
			pPara->dayPeriodCfg.dPeriod[byI].period[byJ].min = (uint8)((byJ%2)*30);
			if (byI == 0)
			{
				if (gUsrCfg.byUsrType == MAR_HAI_NAN)
				{
					if (byJ < 14)
						pPara->dayPeriodCfg.dPeriod[byI].period[byJ].rateNO = RATE_4_GU;	//00:00~07:00
					else if (byJ < 20)
						pPara->dayPeriodCfg.dPeriod[byI].period[byJ].rateNO = RATE_3_PING;	//07:00~10:00
					else if (byJ < 24)
						pPara->dayPeriodCfg.dPeriod[byI].period[byJ].rateNO = RATE_2_FENG;	//10:00~12:00
					else if (byJ < 32)
						pPara->dayPeriodCfg.dPeriod[byI].period[byJ].rateNO = RATE_3_PING;	//12:00~16:00
					else if (byJ < 44)
						pPara->dayPeriodCfg.dPeriod[byI].period[byJ].rateNO = RATE_2_FENG;	//16:00~22:00
					else if (byJ < 46)
						pPara->dayPeriodCfg.dPeriod[byI].period[byJ].rateNO = RATE_3_PING;	//22:00~23:00
					else if (byJ < 48)
						pPara->dayPeriodCfg.dPeriod[byI].period[byJ].rateNO = RATE_4_GU;	//23:00~24:00
				}
				else
				{
					if (byJ < 16)
						pPara->dayPeriodCfg.dPeriod[byI].period[byJ].rateNO = RATE_4_GU;	//00:00~08:00
					else if (byJ < 20)
						pPara->dayPeriodCfg.dPeriod[byI].period[byJ].rateNO = RATE_3_PING;	//08:00~10:00
					else if (byJ < 22)
						pPara->dayPeriodCfg.dPeriod[byI].period[byJ].rateNO = RATE_2_FENG;	//10:00~11:00
					else if (byJ < 24)
						pPara->dayPeriodCfg.dPeriod[byI].period[byJ].rateNO = RATE_1_JIAN;	//11:00~12:00
					else if (byJ < 28)
						pPara->dayPeriodCfg.dPeriod[byI].period[byJ].rateNO = RATE_3_PING;	//12:00~14:00
					else if (byJ < 30)
						pPara->dayPeriodCfg.dPeriod[byI].period[byJ].rateNO = RATE_2_FENG;	//14:00~15:00
					else if (byJ < 34)
						pPara->dayPeriodCfg.dPeriod[byI].period[byJ].rateNO = RATE_1_JIAN;	//15:00~17:00
					else if (byJ < 38)
						pPara->dayPeriodCfg.dPeriod[byI].period[byJ].rateNO = RATE_2_FENG;	//17:00~19:00
					else if (byJ < 48)
						pPara->dayPeriodCfg.dPeriod[byI].period[byJ].rateNO = RATE_3_PING;	//19:00~24:00
				}
			}
		}
	}

	/* 备用套日时段表 */
	memset(&pPara->dayPeriodCfg_back, 0x00, sizeof(OOP_DAYPERIOD_T));

	pPara->dwSyncFlag3	= 0xFF;
	Flag_Measure2026	= TRUE;
}

/* 加载默认计量相关参数 */
static void _Load_Default_Meter_Para(TMeterPara *pPara)
{
	//-----------------------
	//需量周期，单位分钟，BCD码
	pPara->DemandPeriod	= 15;
	pPara->IntervalDemandFreezePeriod.Unit			= TI_MIN;
	pPara->IntervalDemandFreezePeriod.FreezePeriod	= 15;
	//滑差，单位分钟，BCD码
	pPara->DemandControl	= 01;
	//自动自动抄表日
	pPara->MeterSwitchHour	= 0;
	pPara->MeterSwitchDay	= 1;
	//组合有功统计标志		正有+反有
	pPara->PControl	= 0x05;
	//组合无功I统计标志		I+IV
	pPara->QControl[0] = 0x41;
	//组合无功II统计标志	II+III
	pPara->QControl[1] = 0x14;
}

/* 加载默认计量相关参数 */
static void _Load_Default_VolStat_Para(TMeterPara *pPara)
{
	/* 电压考核上限 */
	pPara->VolStatPara.uupVolt	= (uint16)(1.30f * pPara->AcsPara.Un);
	/* 电压考核下限 */
	pPara->VolStatPara.lldVolt	= (uint16)(0.78f * pPara->AcsPara.Un);
	/* 电压合格上限 */
	pPara->VolStatPara.upVolt	= (uint16)(1.07f * pPara->AcsPara.Un);
	/* 电压合格下限 */
	pPara->VolStatPara.ldVolt	= (uint16)(0.93f * pPara->AcsPara.Un);
}

/* 加载默认功率控制相关参数 */
static void _Load_Default_PowCtrl_Para(TMeterPara *pPara)
{
	pPara->PowCtrlPara.byRate = 0;
	pPara->PowCtrlPara.bySeg = 0;
	memset(pPara->PowCtrlPara.tSegPara,0,sizeof(pPara->PowCtrlPara.tSegPara));
}

void defautParaInit(void)
{
TMeterPara *pPara=pGetPara();

	memset(pPara, 0, sizeof(TMeterPara));

	gVars.batv = 368;

	pPara->addr[5] = 1;

	pPara->stdVolt	= 2200;

	/* 加载默认费率参数 */
	_Load_Default_Ratio_Para(pPara);

	/* 加载默认计量参数 */
	_Load_Default_Meter_Para(pPara);

	/* 加载默认告警参数 */
	Load_Default_Alarm_Para(pPara);

	/* 加载默认的冻结参数 */
	Load_Default_Freeze_Para(pPara);

	/* 加载功率因数区段统计参数 */
	Load_Default_Pf_Sec_Para(pPara);

	/* 加载功率控制相关参数 */
	_Load_Default_PowCtrl_Para(pPara);

	/* 加载频率统计相关参数 */
	Load_Default_Freq_Para(pPara);

	/* 加载闪变统计相关参数 */
	Load_Default_Flick_Para(pPara);

	/* 加载电压畸变率越限统计相关参数 */
	Load_Default_Vol_Aber_Para(pPara);

	/* 电能质量统计相关参数 */
	Load_Default_Quality_Para(pPara);
}

static void _Sync_dbCenter_Defaut_Para_To_RAM(uint32 dwOad)
{
TMeterPara *pPara=pGetPara();
uint8 Buf[128]={0};
DBC_READDATA_RESP_T *pNormal;
DBC_READDATA_T dbRd;

	if ((dwOad==0xE000012F) || (dwOad==0))
	{
		memset(Buf,0,sizeof(Buf));
		pNormal = (DBC_READDATA_RESP_T *)Buf;
		SET_DBC_ReadData_T(&dbRd,0,0x04,0xE000012F);
		if (dataCenter_ReadNormalData(&dbRd,Buf,sizeof(Buf)))
		{
			if (pNormal->dataitem.datalen)
			{
				pPara->addr[2] = pNormal->dataitem.databuf[0];
				pPara->addr[1] = pNormal->dataitem.databuf[1];
				pPara->addr[0] = pNormal->dataitem.databuf[2];
				pPara->addr[5] = pNormal->dataitem.databuf[3];
				pPara->addr[4] = pNormal->dataitem.databuf[4];
				pPara->addr[3] = pNormal->dataitem.databuf[5];
			}
		}
	}
}
/*	同步数据库交流采用参数到内存上 */
static void _Sync_dbCenter_ACS_Para_To_RAM(uint32 dwOad)
{
TMeterPara *pPara=pGetPara();
uint8 Buf[512];
DBC_READDATA_RESP_T *pNormal;
DBC_READDATA_T dbRd;

	memset(Buf,0,sizeof(Buf));
	pNormal = (DBC_READDATA_RESP_T *)Buf;
	if((dwOad==0xE080001F) || (dwOad==0))
	{
		SET_DBC_ReadData_T(&dbRd,0,0x04,0xE080001F);
		if (dataCenter_ReadNormalData(&dbRd,Buf,sizeof(Buf)))
		{
			if (pNormal->dataitem.datalen)
			{				
				{
					pPara->AcsPara.line_cfg = Bcd2Bin(pNormal->dataitem.databuf[0]);
					if (pPara->AcsPara.line_cfg == 0)
					{
						if (pPara->stdVolt == 1000)
							pPara->AcsPara.line_cfg = 3;
						else
							pPara->AcsPara.line_cfg = 4;
					}
					
					pPara->AcsPara.Un = (int16)((Bcd2Bin(pNormal->dataitem.databuf[1])+Bcd2Bin(pNormal->dataitem.databuf[2])*100));
					if (pPara->AcsPara.Un == 0)
					{
						if (pPara->stdVolt == 577)
							pPara->AcsPara.Un = (uint16)(57.7f*U_Point);
						else if (pPara->stdVolt == 1000)
							pPara->AcsPara.Un = (uint16)(100.0f*U_Point);
						else
							pPara->AcsPara.Un = (uint16)(220.0f*U_Point);
					}
					
					pPara->AcsPara.Ib = (int32)((Bcd2Bin(pNormal->dataitem.databuf[3])+Bcd2Bin(pNormal->dataitem.databuf[4])*100+Bcd2Bin(pNormal->dataitem.databuf[5])*10000));
					if (pPara->AcsPara.Ib == 0)
					{
						if (pPara->stdCur == 5)
							pPara->AcsPara.Ib = (uint32)(5.0f*I_Point);
						else
							pPara->AcsPara.Ib = (uint32)(1.0f*I_Point);
					}
				}
				pPara->AcsPara.DeclareCap = (uint32)((Bcd2Bin(pNormal->dataitem.databuf[6])+Bcd2Bin(pNormal->dataitem.databuf[7])*100));
				pPara->AcsPara.DeclareCap *= 100;

				pPara->AcsPara.RatedCap = (uint32)((Bcd2Bin(pNormal->dataitem.databuf[8])+Bcd2Bin(pNormal->dataitem.databuf[9])*100));
				pPara->AcsPara.RatedCap *= 100;
			}
		}
	}

	if((dwOad == 0xE080000F) || (dwOad == 0))
	{
		SET_DBC_ReadData_T(&dbRd,0,0x04,0xE080000F);
		if (dataCenter_ReadNormalData(&dbRd,Buf,sizeof(Buf)))
		{
			if (pNormal->dataitem.datalen)
			{
				pPara->AcsPara.CT = (uint16)((Bcd2Bin(pNormal->dataitem.databuf[25])+Bcd2Bin(pNormal->dataitem.databuf[26])*100));
				pPara->AcsPara.PT = (uint16)((Bcd2Bin(pNormal->dataitem.databuf[27])+Bcd2Bin(pNormal->dataitem.databuf[28])*100));
			}
		}
	}
}
/*	同步数据库费率相关参数到内存上 */
static void _Sync_dbCenter_Ratio_Para_To_RAM(uint32 dwOad)
{
TMeterPara *pPara=pGetPara();
uint8 Buf[512];
DBC_READDATA_RESP_T *pNormal;
DBC_READDATA_T dbRd;
uint16 wLen;
uint8 byI;
uint8 byJ;

	pNormal = (DBC_READDATA_RESP_T *)Buf;
	/* 两套阶梯时区切换时间 */
	if((dwOad == 0x0400010A) || (dwOad == 0))
	{
		SET_DBC_ReadData_T(&dbRd,0,0x04,0x0400010A);
		if (dataCenter_ReadNormalData(&dbRd,Buf,sizeof(Buf)))
		{
			TTime tTime;
			if (pNormal->dataitem.datalen)
			{
				wLen = 0;
				memset(&tTime,0,sizeof(TTime));
				tTime.Min = pNormal->dataitem.databuf[wLen ++];
				tTime.Hour = pNormal->dataitem.databuf[wLen ++];
				tTime.Day = pNormal->dataitem.databuf[wLen ++];
				tTime.Mon = pNormal->dataitem.databuf[wLen ++];
				tTime.wYear = pNormal->dataitem.databuf[wLen ++];
				tTime.wYear += 2000;
				DATETIME_S_Time(&pPara->TwoTimeAreaSwTime,&tTime,TD21);
				pPara->TwoTimeAreaSwTime.second	= 0;
			}
		}
	}

	/* 两套日时段切换时间 */
// 	if((dwOad == OAD_G_TWO_DAYTI_SW_TIM) || (dwOad == 0))
// 	{
// 		Dbase_ReadNormal(LOGICNO_JC,MPNO_JC, OAD_G_TWO_DAYTI_SW_TIM, &pPara->TwoDayTimSegSwTime,sizeof(OOP_DATETIME_S_T));
// 		pPara->TwoDayTimSegSwTime.second	= 0;
// 	}

	/* 时区时段数 */
// 	if((dwOad == OAD_G_TIMEZONE_NUM) || (dwOad == 0))
// 		Dbase_ReadNormal(LOGICNO_JC,MPNO_JC, OAD_G_TIMEZONE_NUM, &pPara->periodPara,sizeof(OOP_PERIOD_T));

	/* 公共假日表 */
// 	if((dwOad == OAD_G_COMMON_HOLIDAY_LIST) || (dwOad == 0))
// 		Dbase_ReadNormal(LOGICNO_JC,MPNO_JC, OAD_G_COMMON_HOLIDAY_LIST, &pPara->holiDayCfg,sizeof(OOP_PUBHOLIDAY_T));

	/* 周休日特征字 */
// 	if((dwOad == OAD_G_WEEKHOLIDAY_SPWORD) || (dwOad == 0))
// 		Dbase_ReadNormal(LOGICNO_JC,MPNO_JC, OAD_G_WEEKHOLIDAY_SPWORD, &pPara->sunny,sizeof(uint8));

	/* 周休日釆用的日时段表号 */
// 	if((dwOad == OAD_G_WEEKHOLIDAY_DAYTI) || (dwOad == 0))
// 		Dbase_ReadNormal(LOGICNO_JC,MPNO_JC, OAD_G_WEEKHOLIDAY_DAYTI, &pPara->WeekHolidaySegNo,sizeof(uint8));

	/* 当前套时区表 */
// 	if((dwOad == OAD_G_TIMEZONE_LIST_NOW) || (dwOad == 0))
// 		Dbase_ReadNormal(LOGICNO_JC,MPNO_JC, OAD_G_TIMEZONE_LIST_NOW, &pPara->zoneCfg,sizeof(OOP_TIMEZONE_T));

	/* 备用套时区表 */
// 	if((dwOad == OAD_G_TIMEZONE_LIST_RES) || (dwOad == 0))
// 		Dbase_ReadNormal(LOGICNO_JC,MPNO_JC, OAD_G_TIMEZONE_LIST_RES, &pPara->zoneCfg_back,sizeof(OOP_TIMEZONE_T));

	/* 终端电能量费率时段和费率数 */
	if ((dwOad == 0xE0000E04) || (dwOad == 0))
	{
		SET_DBC_ReadData_T(&dbRd,0,0x04,0xE0000E04);
		if (dataCenter_ReadNormalData(&dbRd,Buf,sizeof(Buf)))
		{
			if (pNormal->dataitem.datalen)
			{
				wLen = 0;
				memset(&pPara->dayPeriodCfg,0,sizeof(OOP_DAYPERIOD_T));
				pPara->dayPeriodCfg.nNum = 1;
				for (byI=0;byI<pPara->dayPeriodCfg.nNum;byI++)
				{
					pPara->dayPeriodCfg.dPeriod[byI].nNum = 48;
					for (byJ=0;byJ<pPara->dayPeriodCfg.dPeriod[byI].nNum;byJ++)
					{
						pPara->dayPeriodCfg.dPeriod[byI].period[byJ].hour = (uint8)(byJ/2);
						pPara->dayPeriodCfg.dPeriod[byI].period[byJ].min = (uint8)((byJ%2)*30);
						pPara->dayPeriodCfg.dPeriod[byI].period[byJ].rateNO = (uint8)(Bcd2Bin(pNormal->dataitem.databuf[wLen ++])+1);
					}
				}
				pPara->periodPara.rate = Bcd2Bin(pNormal->dataitem.databuf[wLen ++]);

				pPara->dwSyncFlag3	= 0xFF;
				Flag_Measure2026	= TRUE;
			}
		}
	}
	/* 备用套日时段表 */
// 	if((dwOad == OAD_G_DAYTI_LIST_RES) || (dwOad == 0))
// 	{
// 		Dbase_ReadNormal(LOGICNO_JC,MPNO_JC, OAD_G_DAYTI_LIST_RES, &pPara->dayPeriodCfg_back,sizeof(OOP_DAYPERIOD_T));
// 		if(!_judgeDayPeriodValid(&pPara->dayPeriodCfg_back))
// 		{
// 			memset(&pPara->dayPeriodCfg_back,0,sizeof(OOP_DAYPERIOD_T));
// 			memcpy(&pPara->dayPeriodCfg_back,&pPara->dayPeriodCfg,sizeof(OOP_DAYPERIOD_T));
// 		}
// 	}
// 	if((dwOad==OAD_G_TIMEZONE_NUM)||(dwOad==OAD_G_TIMEZONE_LIST_RES)||(dwOad==OAD_G_DAYTI_LIST_RES)||(dwOad==OAD_G_WEEKHOLIDAY_SPWORD))
// 		_sync_Measure_para2_mcu(dwOad,pPara);
// 	else if((dwOad==OAD_G_TWO_TIMEZONE_SW_TIM)||(dwOad==OAD_G_TWO_DAYTI_SW_TIM))
// 	{
// 		TTime tTime1;
// 		if(dwOad==OAD_G_TWO_TIMEZONE_SW_TIM)
// 		{
// 			DATETIME_S_Time(&pPara->TwoTimeAreaSwTime,&tTime1,TD12);
// 			if(TimeIsValid(&tTime1))//防止acMeter切换完成后将置0的时间写数据中心后,又被同步
// 			{
// 				memcpy(&pPara->TwoTimeAreaSwTimeBak,&pPara->TwoTimeAreaSwTime,sizeof(OOP_DATETIME_S_T));
// 				_sync_Measure_para2_mcu(dwOad,pPara);
// 			}
// 		}
// 		else if(dwOad==OAD_G_TWO_DAYTI_SW_TIM)
// 		{
// 			DATETIME_S_Time(&pPara->TwoDayTimSegSwTime,&tTime1,TD12);
// 			if(TimeIsValid(&tTime1))
// 			{
// 				memcpy(&pPara->TwoDayTimSegSwTimeBak,&pPara->TwoDayTimSegSwTime,sizeof(OOP_DATETIME_S_T));
// 				_sync_Measure_para2_mcu(dwOad,pPara);
// 			}
// 		}
//	}
}

/* 同步数据库计量相关参数到内存上 */
static void _Sync_dbCenter_Meter_Para_To_RAM(uint32 dwOad)
{
TMeterPara *pPara=pGetPara();
uint8 Buf[512];
DBC_READDATA_RESP_T *pNormal;
DBC_READDATA_T dbRd;
uint16 wLen;

	pNormal = (DBC_READDATA_RESP_T *)Buf;
	if ((dwOad==0xE1800040) || (dwOad==0))
	{
		SET_DBC_ReadData_T(&dbRd,0,0x04,0xE1800040);
		if (dataCenter_ReadNormalData(&dbRd,Buf,sizeof(Buf)))
		{
			if (pNormal->dataitem.datalen)
			{
				/* 需量周期 */
				pPara->DemandPeriod = Bcd2Bin(pNormal->dataitem.databuf[0]);
				_sync_Measure_para2_mcu(OAD_G_DEMAND_PERIOD,pPara);

				/* 滑差时间 */
				pPara->DemandControl = Bcd2Bin(pNormal->dataitem.databuf[1]);
				_sync_Measure_para2_mcu(OAD_G_DEMAND_SLIP_MINUTEs,pPara);
			}
		}
	}

	/* 终端组合有/无功统计标志 */
	if ((dwOad == 0xE0000900) || (dwOad == 0))
	{
		SET_DBC_ReadData_T(&dbRd,0,0x04,0xE0000900);
		if (dataCenter_ReadNormalData(&dbRd,Buf,sizeof(Buf)))
		{
			if (pNormal->dataitem.datalen)
			{
				wLen = 0;
				pPara->PControl = pNormal->dataitem.databuf[wLen ++];
				_sync_Measure_para2_mcu(OAD_G_P_CTRL_WORD,pPara);

				pPara->QControl[0] = pNormal->dataitem.databuf[wLen ++];
				_sync_Measure_para2_mcu(OAD_G_Q_CTRL_WORD_1,pPara);

				pPara->QControl[1] = pNormal->dataitem.databuf[wLen ++];
				_sync_Measure_para2_mcu(OAD_G_Q_CTRL_WORD_2,pPara);

				if (dwOad == 0xE0000900)
					ReCalcCombDemand();
			}
		}
	}
}

/* 同步数据库电压合格率参数到内存上 */
static void _Sync_dbCenter_VolStat_Para_To_RAM(uint32 dwOad)
{
TMeterPara *pPara=pGetPara();
uint8 Buf[512];
DBC_READDATA_RESP_T *pNormal;
DBC_READDATA_T dbRd;
uint16 wRate;

	pNormal = (DBC_READDATA_RESP_T *)Buf;

	/* 电压合格率参数 */
	if ((dwOad == 0xE080010F) || (dwOad == 0))
	{
		SET_DBC_ReadData_T(&dbRd,0,0x04,0xE080010F);
		if (dataCenter_ReadNormalData(&dbRd,Buf,sizeof(Buf)))
		{
			if (pNormal->dataitem.datalen)
			{
				wRate = (uint16)((Bcd2Bin(pNormal->dataitem.databuf[4])+Bcd2Bin(pNormal->dataitem.databuf[5])*100));
				if (wRate < 100)
					pPara->VolStatPara.upVolt = (uint16)(wRate*pPara->AcsPara.Un/100);

				wRate = (uint16)((Bcd2Bin(pNormal->dataitem.databuf[6])+Bcd2Bin(pNormal->dataitem.databuf[7])*100));
				if (wRate < 100)
					pPara->VolStatPara.ldVolt = (uint16)(wRate*pPara->AcsPara.Un/100);
			}
		}
	}
}
/* 同步电能质量统计参数到内存上 */
static void Sync_dbCenter_Quality_Para_To_RAM(uint32 dwOad)
{
	uint8 Buf[512];
	TMeterPara *pPara = pGetPara();
	DBC_READDATA_RESP_T *pNormal;
	DBC_READDATA_T dbRd;
	uint16 wTmp;
	uint8 byTmp;

	pNormal = (DBC_READDATA_RESP_T *)Buf;
	if ((dwOad == 0xE0800210) || (dwOad == 0))
	{
		SET_DBC_ReadData_T(&dbRd,0,0x04,0xE0800210);
		if (dataCenter_ReadNormalData(&dbRd,Buf,sizeof(Buf)))
		{
			if (pNormal->dataitem.datalen)
			{
				wTmp = MW(pNormal->dataitem.databuf[1],pNormal->dataitem.databuf[0]);
				if (wTmp == 0)
					pPara->VolDownPara.Value = (uint16)(0.9f * 10000);
				else if (wTmp == 0xFFFF)
					pPara->VolDownPara.Value = (uint16)(0.9f * 10000);
				else
					pPara->VolDownPara.Value = (uint16)((Bcd2Bin(pNormal->dataitem.databuf[0])*10 + Bcd2Bin(pNormal->dataitem.databuf[1])*1000));
				_sync_Measure_para2_mcu(MDW2(OI_G_EVT_U_DOWN,MW(5,0)),pPara);
			}
		}
	}

	if ((dwOad == 0xE0800211) || (dwOad == 0))
	{
		SET_DBC_ReadData_T(&dbRd,0,0x04,0xE0800211);
		if (dataCenter_ReadNormalData(&dbRd,Buf,sizeof(Buf)))
		{
			if (pNormal->dataitem.datalen)
			{
				wTmp = MW(pNormal->dataitem.databuf[1],pNormal->dataitem.databuf[0]);
				if (wTmp == 0)
					pPara->VolUpPara.Value = (uint16)(1.4f * 10000);
				else if (wTmp == 0xFFFF)
					pPara->VolUpPara.Value = (uint16)(1.4f * 10000);
				else
					pPara->VolUpPara.Value = (uint16)((Bcd2Bin(pNormal->dataitem.databuf[0])*10 + Bcd2Bin(pNormal->dataitem.databuf[1])*1000));
				_sync_Measure_para2_mcu(MDW2(OI_G_EVT_U_UP,MW(5,0)),pPara);
			}
		}
	}

	if ((dwOad == 0xE0800212) || (dwOad == 0))
	{
		SET_DBC_ReadData_T(&dbRd,0,0x04,0xE0800212);
		if (dataCenter_ReadNormalData(&dbRd,Buf,sizeof(Buf)))
		{
			if (pNormal->dataitem.datalen)
			{
				wTmp = MW(pNormal->dataitem.databuf[1],pNormal->dataitem.databuf[0]);
				if (wTmp == 0)
					pPara->VolBreakPara.Value = (uint16)(0.1f * 10000);
				else if (wTmp == 0xFFFF)
					pPara->VolBreakPara.Value = (uint16)(0.1f * 10000);
				else
					pPara->VolBreakPara.Value = (uint16)((Bcd2Bin(pNormal->dataitem.databuf[0])*10+Bcd2Bin(pNormal->dataitem.databuf[1])*1000));
				_sync_Measure_para2_mcu(MDW2(OI_G_EVT_U_BREAK,MW(5,0)),pPara);
			}
		}
	}

	if ((dwOad == 0xE0800213) || (dwOad == 0))
	{
		SET_DBC_ReadData_T(&dbRd,0,0x04,0xE0800213);
		if (dataCenter_ReadNormalData(&dbRd,Buf,sizeof(Buf)))
		{
			if (pNormal->dataitem.datalen)
			{
				wTmp = MW(pNormal->dataitem.databuf[1],pNormal->dataitem.databuf[0]);
				if (wTmp == 0)
					pPara->VolLagPara.Value = (uint16)(0.02f * 10000);
				else if (wTmp == 0xFFFF)
					pPara->VolLagPara.Value = (uint16)(0.02f * 10000);
				else
					pPara->VolLagPara.Value = (uint16)((Bcd2Bin(pNormal->dataitem.databuf[0])*10 + Bcd2Bin(pNormal->dataitem.databuf[1])*1000));
				_sync_Measure_para2_mcu(OAD_USR_U_LAG,pPara);
			}
		}
	}

	if ((dwOad == 0xE0800214) || (dwOad == 0))
	{
		SET_DBC_ReadData_T(&dbRd,0,0x04,0xE0800214);
		if (dataCenter_ReadNormalData(&dbRd,Buf,sizeof(Buf)))
		{
			if (pNormal->dataitem.datalen)
			{
				byTmp = pNormal->dataitem.databuf[0];
				if (byTmp == 0)
					pPara->FaultRecPara.DealyTime = 10;
				else if (byTmp == 0xFF)
					pPara->FaultRecPara.DealyTime = 10;
				else
					pPara->FaultRecPara.DealyTime = Bcd2Bin(pNormal->dataitem.databuf[0]);
				_sync_Measure_para2_mcu(OAD_USR_FAULT_DT,pPara);
			}
		}
	}

	if ((dwOad == 0xE0800215) || (dwOad == 0))
	{
		SET_DBC_ReadData_T(&dbRd,0,0x04,0xE0800215);
		if (dataCenter_ReadNormalData(&dbRd,Buf,sizeof(Buf)))
		{
			if (pNormal->dataitem.datalen)
			{
				byTmp = Bcd2Bin(pNormal->dataitem.databuf[0]);
				if (byTmp == 0)
					byTmp = 5;
				else if (byTmp > 60)
					byTmp = 5;
				pPara->FaultRecPara.OccWaveTime = byTmp;
				_sync_Measure_para2_mcu(OAD_USR_FAULT_OWT,pPara);
			}
		}
	}

	if ((dwOad == 0xE0800216) || (dwOad == 0))
	{
		SET_DBC_ReadData_T(&dbRd,0,0x04,0xE0800216);
		if (dataCenter_ReadNormalData(&dbRd,Buf,sizeof(Buf)))
		{
			if (pNormal->dataitem.datalen)
			{
				byTmp = Bcd2Bin(pNormal->dataitem.databuf[0]);
				if (byTmp == 0)
					byTmp = 5;
				else if (byTmp > 60)
					byTmp = 5;
				pPara->FaultRecPara.RecWaveTime = byTmp;
				_sync_Measure_para2_mcu(OAD_USR_FAULT_RWT,pPara);
			}
		}
	}

	if ((dwOad == 0xE0800217) || (dwOad == 0))
	{
		SET_DBC_ReadData_T(&dbRd,0,0x04,0xE0800217);
		if (dataCenter_ReadNormalData(&dbRd,Buf,sizeof(Buf)))
		{
			if (pNormal->dataitem.datalen)
			{
				byTmp = Bcd2Bin(pNormal->dataitem.databuf[0]);
				if (byTmp == 0)
					byTmp = 5;
				else if (byTmp > 60)
					byTmp = 5;
				pPara->FaultRecPara.OccValidTime = byTmp;
				_sync_Measure_para2_mcu(OAD_USR_FAULT_OVT,pPara);
			}
		}
	}

	if ((dwOad == 0xE0800218) || (dwOad == 0))
	{
		SET_DBC_ReadData_T(&dbRd,0,0x04,0xE0800218);
		if (dataCenter_ReadNormalData(&dbRd,Buf,sizeof(Buf)))
		{
			if (pNormal->dataitem.datalen)
			{
				byTmp = Bcd2Bin(pNormal->dataitem.databuf[0]);
				if (byTmp == 0)
					byTmp = 5;
				else if (byTmp > 60)
					byTmp = 5;
				pPara->FaultRecPara.RecValidTime = byTmp;
				_sync_Measure_para2_mcu(OAD_USR_FAULT_RVT,pPara);
			}
		}
	}
}
///////////////////////////////////////////////////////////////
//	函 数 名 : paraFresh
//	函数功能 : 将指定OAD数据内容从数据库更新到内存
//	处理过程 :
//	备    注 : 0-代表更新交采所用到的所有的,XXX-代表具体OAD
//	作    者 : 蒋剑跃
//	时    间 : 2021年7月27日
//	返 回 值 : void
//	参数说明 : uint32 dwOAD
///////////////////////////////////////////////////////////////
void paraFresh(uint32 dwOAD)
{
	TMeterPara *pPara = pGetPara();

	/* 加载交采默认参数 */
	_Sync_dbCenter_Defaut_Para_To_RAM(dwOAD);

	/* 加载默认交流采样参数 */
	if (dwOAD == 0)
		_Load_Default_ACS_Para(pPara);

	/* 同步数据库-交流采样参数到内存上 */
	_Sync_dbCenter_ACS_Para_To_RAM(dwOAD);

	/* 同步数据库-费率相关参数到内存上 */
	_Sync_dbCenter_Ratio_Para_To_RAM(dwOAD);

	/* 同步数据库-计量相关参数到内存上 */
	_Sync_dbCenter_Meter_Para_To_RAM(dwOAD);

	/* 加载默认电压合格率参数 */
	if (dwOAD == 0)
		_Load_Default_VolStat_Para(pPara);

	/* 同步数据库-电压合格率参数到内存上 */
	_Sync_dbCenter_VolStat_Para_To_RAM(dwOAD);

	/* 同步数据库-告警参数到内存上 */
	Sync_dbCenter_Alarm_Para_To_RAM(dwOAD);

	/* 加载默认事件参数 */
	if (dwOAD == 0)
		Load_Default_Event_Para(pPara);

	/* 同步数据库-事件参数到内存上 */
	Sync_dbCenter_Event_Para_To_RAM(dwOAD);

	/* 同步数据库-数据冻结时间参数到内存上 */
	Sync_dbCenter_Freeze_Para_To_RAM(dwOAD);

	/* 加载不平衡度越限统计参数 */
	if (dwOAD == 0)
		Load_Default_Imb_Para(pPara);

	/* 同步数据库-不平衡度越限统计参数到内存上 */
	Sync_dbCenter_Imb_Para_To_RAM(dwOAD);

	/* 同步数据库-功率因数区段参数到内存上 */
	Sync_dbCenter_Pf_Sec_Para_To_RAM(dwOAD);

	/* 同步数据库-闪变统计参数到内存上 */
	Sync_dbCenter_Flick_Para_To_RAM(dwOAD);

	/* 同步数据库-电源畸变越限统计参数到内存上 */
	Sync_dbCenter_Vol_Aber_Para_To_RAM(dwOAD);

	/* 同步数据库-电能质量统计参数到内存上 */
	Sync_dbCenter_Quality_Para_To_RAM(dwOAD);

	/* 同步数据库特征电流信号发送参数到内存上 */
//	_Sync_dbCenter_Topo_Para_To_RAM(dwOAD);
}

/*	能源控制器GDW698参数初始化 */
void paraInit(void)
{
	//从数据库中更新参数(0代表更新所有)
	paraFresh(0);
}


HPARA *pGet_json_file(char *patch)
{
	TGetFileLen fileLen;
	TFileRead ReadFile;
	cJSON *pRoot=NULL;
	char *pFile = NULL;
	char *pOffset=NULL;

	//获取文件大小
	fileLen.iszName = patch;
	if(!GetFileLen(&fileLen))
	{
		Trace("get %s file len failed",patch);
		return NULL;
	}
	pFile = MemAlloc(fileLen.odwLen+1);
	if(NULL == pFile)
		return NULL;
	ReadFile.idwOffset=0;
	ReadFile.idwBufLen = fileLen.odwLen;
	ReadFile.ipvBuf = pFile;
	ReadFile.iszName = patch;
	if(FileRead(&ReadFile) == 0)
	{
		pOffset = strstr(pFile, "{");	//查找到JSON的开始位置
		if (NULL != pOffset)
		{
			pRoot = cJSON_Parse(pOffset);
			if(NULL == pRoot)
				Trace("get json file %s error",patch);
		}
	}
	MemFree(pFile);
	return (HPARA)pRoot;
}

char *get_terCfg_patch(BOOL bMain)
{
	if(bMain)
		return FOLDER_CFG_PATH_MAIN;
	else
		return FOLDER_CFG_PATH_BAK;
}

/*************************************************************
*	函 数 名 : _check_file_back
*	函数功能 : 检查设置配置文件
*	处理过程 : 初始化检查主和备份文件是否存在，设置时，直接更新备份文件
*	备    注 :
*	作    者 : 张东
*	时    间 : 2022年1月6日
*	返 回 值 : void
*	参数说明 : char *pPath,		配置文件路径
				BOOL IsSet		是否为设置操作
*************************************************************/
static BOOL _check_file_back(BOOL IsSet)
{
#if(!MOS_MSVC)
	char main_path[64];
	char bak_path[64];
	char szTmp[132];

	snprintf(main_path,sizeof(main_path),"%s%s",get_terCfg_patch(TRUE),TERMINAL_BASE_NAME);
	snprintf(bak_path,sizeof(bak_path),"%s%s",get_terCfg_patch(FALSE),TERMINAL_BASE_NAME);
	if(!FileIsExist(main_path))
	{//主文件不存在
		if(!FileIsExist(main_path))
			return FALSE;
		snprintf(szTmp, sizeof(szTmp), "cp %s %s", bak_path, main_path);
		system(szTmp);
		return TRUE;
	}
	else if((!FileIsExist(main_path))||(IsSet))
	{//备份文件不存在
		snprintf(szTmp, sizeof(szTmp), "cp %s %s", main_path,bak_path);
		system(szTmp);
	}
#endif
	return TRUE;
}

BOOL updata_terCfg()
{
	TMeterPara *pPara=pGetPara();
	cJSON *pRoot;
	char *p = NULL;
	BOOL bRc = FALSE;
	TFileWrite FW = { 0 };
	char szTmp[13];
	char main_path[64];

	pRoot = cJSON_CreateObject();
	if (NULL == pRoot)
		return FALSE;
	snprintf(szTmp,sizeof(szTmp),"%d.%d",pPara->stdVolt/10,pPara->stdVolt%10);
	cJSON_AddStringToObject(pRoot,"ratedVoltage",szTmp);
	snprintf(szTmp,sizeof(szTmp),"%d",pPara->stdCur);
	cJSON_AddStringToObject(pRoot,"ratedCurrent",szTmp);
	snprintf(szTmp,sizeof(szTmp),"%d",pPara->maxCur);
	cJSON_AddStringToObject(pRoot,"maxCurrent",szTmp);
	snprintf(szTmp,sizeof(szTmp),"%d",pPara->pulse);
	cJSON_AddStringToObject(pRoot,"pulse",szTmp);

	p = cJSON_Print(pRoot);
	if (p)
	{
		snprintf(main_path,sizeof(main_path),"%s%s",get_terCfg_patch(TRUE),TERMINAL_BASE_NAME);
		FW.idwBufLen = strlen(p);
		FW.ipvBuf = p;
		FW.idwOffset = 0;
		FW.iszName = main_path;
		FileCWrite(&FW);
		cJSON_free(p);
		bRc = TRUE;
	}
	cJSON_Delete(pRoot);
	return bRc;
}


void fresh_terCfg(void)
{
	TMeterPara *pPara=pGetPara();
	cJSON *pRoot,*pVolt,*pCur,*pMaxCur,*pPulse;
	char path[128];
	BOOL bUpdata = FALSE;

	if((pPara->stdVolt == 0)||(pPara->pulse == 0))
		return;
	_check_file_back(FALSE); //先检查配置文件
	snprintf(path,sizeof(path),"%s%s",FOLDER_CFG_PATH_MAIN,TERMINAL_BASE_NAME);
	pRoot = (cJSON *)pGet_json_file(path);
	if(NULL == pRoot)
		bUpdata = TRUE;
	else
	{
		pVolt = cJSON_GetObjectItem(pRoot,"ratedVoltage");
		pCur = cJSON_GetObjectItem(pRoot,"ratedCurrent");
		pMaxCur = cJSON_GetObjectItem(pRoot,"maxCurrent");
		pPulse = cJSON_GetObjectItem(pRoot,"pulse");
		if(cJSON_IsString(pVolt)&&cJSON_IsString(pCur)&&cJSON_IsString(pPulse)&&cJSON_IsString(pMaxCur))
		{
			if((pPara->stdVolt != (int)(atof(pVolt->valuestring)*10))
				||(pPara->stdCur != (int)atoi(pCur->valuestring))
				||(pPara->pulse != (uint32)atoi(pPulse->valuestring))
				||(pPara->maxCur != (int)atoi(pMaxCur->valuestring)))
				bUpdata = TRUE;
		}
		else
			bUpdata = TRUE;
	}
	if(bUpdata)
	{
		if(updata_terCfg())
		{//更新配置文件
			_check_file_back(TRUE);
		}
	}
}