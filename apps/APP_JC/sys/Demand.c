///////////////////////////////////////////////////////////////
//	文 件 名 :Demand.c
//	文件功能 :能源控制器需量计算
//	作    者 : 终端软件组
//	创建时间 : 2021年7月19日
//	项目名称 ：Protocol
//	操作系统 : 
//	备    注 :
//	历史记录： : 
///////////////////////////////////////////////////////////////
#include "app_jc.h"
#include "alarm.h"
/* 需量存储在下面文件之中 */
const char *XL_dbase = FOLDER_DATA_PATH"MyXLDbase.dat";
/* 需量数据类 */
static tDemandTmp demand_dat[PH_NUM+1][DEMAND_RATE_MAX][DEMAND_TYPE_MAX];
/* 最大需量本地数据库 */
static tDemandMaxDbase MyMaxDemandDbase;
/* 内存上的需量 */
static TDemandRam DemandRam;
/* 上一次状态 */
static uint8 last_rate,clearXL=0;
static uint8 last_P_sign;
static uint8 last_Q_sign;
static BOOL DemandInitFlag = FALSE;
/* 参数备份 */
static uint8 DemandPeriod_bak, DemandSlipSec_bak;
/* 时间备份 */
static uint32 dwTimSec_last = 0xFFFFFFFF;
/* 最大需量刷新标志位 */
static uint8 XLFresh_Flag[PH_NUM+1] = {0};
static uint8 Freeze_XLFresh_Flag[PH_NUM+1] = {0};
static uint8 XLHoldOnDelay = 0;
extern void WriteAlarm(uint32 dwTime,uint32 dwDI,uint8 bySta);

static int _Get_XL_Para(uint8 enum_type)
{/*	获取需量周期/滑差时间等参数  */
TMeterPara *pPara=pGetPara();
int lVal = -1;

	if((pPara->DemandControl == 0) ||(pPara->DemandPeriod == 0))
	{
		if(enum_type == DEMAND_PARA_PERIOD_min_15)
		{
            lVal = 15;
        }
        else if(enum_type == DEMAND_PARA_SLIP_CNT_sec_60)
		{
            lVal =1*60;
        }
    }
    else if((pPara->DemandPeriod > 60) ||(pPara->DemandControl > 5))
    {
        if(enum_type == DEMAND_PARA_PERIOD_min_15)
        {
			lVal = 15;
		}
        else if(enum_type == DEMAND_PARA_SLIP_CNT_sec_60)
		{
            lVal =1*60;
		}
	}
    else if((pPara->DemandPeriod % (5*pPara->DemandControl)) !=0)
    {
        if(enum_type == DEMAND_PARA_PERIOD_min_15)
		{
            lVal = 15;
            Trace("ERR DemandPeriod ");
        }
        else if(enum_type == DEMAND_PARA_SLIP_CNT_sec_60)
		{
			lVal = 1 * 60;
		}
    }
	else
	{
        if(enum_type == DEMAND_PARA_PERIOD_min_15)
		{
			lVal = min(pPara->DemandPeriod, ArraySize(demand_dat[0][0][0].PQS_slip));
		}
		else if(enum_type == DEMAND_PARA_SLIP_CNT_sec_60)
		{
            lVal = min(pPara->DemandControl, 5) * 60;      //滑差时间最大为5分钟
		}
	}
	return lVal;
}

static BOOL _Calc_Comb_Q_XL(uint8 comb_xl_type, tOneXLDB *pDbaseXL, tOneXLDB *pOutXL)
{/*	计算组合无功需量 */
TMeterPara *pPara = pGetPara();
uint8 CombByte;
BOOL sign_flag = FALSE;
tOneXLDB TmpXL;
uint8 i;
BOOL bRc;
	
	if(comb_xl_type >= DEMAND_CLASS_COMB_MAX)
	{		
		return FALSE;
	}	

	CombByte = pPara->QControl[comb_xl_type - DEMAND_CLASS_COMB_REACTIVE_1];
	if (CombByte == 0)
		CombByte = (comb_xl_type==DEMAND_CLASS_COMB_REACTIVE_1)?0x41:0x14;

	memset(&TmpXL, 0x00, sizeof(TmpXL));
	for(i = 0; i < QUADRANT_MAX; i ++)
	{
		if (CombByte & (1<<((2*i)+0)))									//1:加 0:不加
			bRc = TRUE;
		else if (CombByte & (1<<((2*i)+1)))								//1:减 0:不减
			bRc = TRUE;
		else
			bRc = FALSE;
		if(bRc)
		{
			if(abs(pDbaseXL[DEMAND_CLASS_REACTIVE_I + i].XL_max) > abs(TmpXL.XL_max))
			{	
				TmpXL.XL_max = pDbaseXL[DEMAND_CLASS_REACTIVE_I + i].XL_max;
				TmpXL.tim_sec = pDbaseXL[DEMAND_CLASS_REACTIVE_I + i].tim_sec;
				sign_flag = (i <= QUADRANT_II) ? FALSE : TRUE;
			}
		}
	}
	if(TmpXL.XL_max == 0)
	{
		return FALSE;
	}
	if(sign_flag == TRUE)
	{
		TmpXL.XL_max *= (-1);
	}
	memcpy(pOutXL, &TmpXL, sizeof(tOneXLDB));
	return TRUE;
}

/* 需量线程->监视参数修改.要复归 */
static void _Demand_Para_Fix_Daemon(void)
{
uint8 DemandPeriod, DemandSlipSec;
BOOL fix_flag = FALSE;

	DemandPeriod = (uint8)_Get_XL_Para(DEMAND_PARA_PERIOD_min_15);
	DemandSlipSec = (uint8)_Get_XL_Para(DEMAND_PARA_SLIP_CNT_sec_60);
	if(DemandPeriod != DemandPeriod_bak)
	{
		DemandPeriod_bak = DemandPeriod;
		fix_flag = TRUE;
	}
	if(DemandSlipSec != DemandSlipSec_bak)
	{
		DemandSlipSec_bak = DemandSlipSec;
		fix_flag = TRUE;
	}
	if(fix_flag == TRUE)
	{
		memset(&demand_dat[0][0][0], 0x00, sizeof(demand_dat));
	}
}

static void _Demand_RTC_Fix_Daemon(uint32 dwSecs)
{/*	需量线程->监视时间被修改.时间修改要复归(其实应该订阅消息来实现) */
uint32 dwTimSec_Now;
uint32 diff;
BOOL fix_flag = FALSE;
	
	dwTimSec_Now = dwSecs;		
	if(dwTimSec_last == 0xFFFFFFFF)
	{/* 首次时间备份直接赋值 */
		dwTimSec_last = dwTimSec_Now;
	}
	else 
	{/* 时间比对.与上一次RTC差出1分钟以上.认为是发生了对时事件 */	
		if(dwTimSec_Now >= dwTimSec_last)
		{
			diff = dwTimSec_Now - dwTimSec_last;
		}
		else
		{
			diff = dwTimSec_last - dwTimSec_Now;
		}
		if(diff >= 60)
		{
			fix_flag = TRUE;
		}		
		dwTimSec_last = dwTimSec_Now;
	}
	if(fix_flag == TRUE)
	{
		memset(&demand_dat[0][0][0], 0x00, sizeof(demand_dat));
		DemandInitFlag = FALSE;
	}	
}

static void _ClrDemand(uint8 enum_type,uint8 bAuto)
{
uint8 phase;

	if(enum_type >= DEMAND_CLR_TYPE_ALL)
	{		
		return ;
	}
	/* 清掉RAM上的需量 */
	if(enum_type == DEMAND_CLR_RAM)
	{
		memset(&DemandRam, 0x00, sizeof(DemandRam));
	}
	/* 清掉本地数据库的最大需量(该文件掉电后会存入EMMC) */
	else if(enum_type == DEMAND_CLR_ALL)
	{
		if(bAuto)//最大需量结算日自动复零
			WriteEventRecord(GetSec(),0xE2010002,1);
		else//最大需量手动复零
		{
			WriteAlarm(GetSec(),0xE2000031,0x5A);
			WriteEventRecord(GetSec(),0xE2010003,1);
		}
		Trace("clear demand!!!");
		MyMaxDemandDbase.XL_Record_No++;
		memset(&demand_dat[0][0][0], 0x00, sizeof(demand_dat));
		memset(&DemandRam, 0x00, sizeof(DemandRam));
		memset(&MyMaxDemandDbase.XL[0][0][0], 0x00, sizeof(MyMaxDemandDbase.XL));
		Hook_Save_XL_File();
		for(phase = 0; phase <(PH_NUM +1);phase ++)
		{
			Freeze_XLFresh_Flag[phase] = XLFresh_Flag[phase] = 0xFF;
		}
		DemandInitFlag		= FALSE;
		DemandPeriod_bak	= (uint8)_Get_XL_Para(DEMAND_PARA_PERIOD_min_15);
		DemandSlipSec_bak	= (uint8)_Get_XL_Para(DEMAND_PARA_SLIP_CNT_sec_60);
	}
}

static BOOL _Demand_Month_Change_Clr(uint32 dwSecs)
{
TTime tNowTime;
TTime tClearTime;
uint32 dwTime;
BOOL bRc;

	if (MyMaxDemandDbase.LastClearTime == 0)							//终端启动
		bRc = TRUE;
	else if (MyMaxDemandDbase.LastClearTime > dwSecs)					//往回校时
		bRc = TRUE;
	else if ((uint32)(dwSecs-MyMaxDemandDbase.LastClearTime) >= 86400)
	{
		Sec2Time(dwSecs,&tNowTime);
		Sec2Time(MyMaxDemandDbase.LastClearTime,&tClearTime);
		
		if (tNowTime.Mon == tClearTime.Mon)								//当月内校时
			bRc = FALSE;
		else if (tNowTime.Mon > tClearTime.Mon)
		{
			if (tNowTime.wYear == tClearTime.wYear)						//当年内跨月校时
			{
				if ((uint8)(tNowTime.Mon-tClearTime.Mon) == 1)
				{
					if (tNowTime.Day >= pGetPara()->FrzTimePara.MonEngFrzTime.Day)
						bRc = TRUE;										//次月结算日(含)之后
					else
						bRc = FALSE;									//次月结算日之前
				}
				else
					bRc = TRUE;											//跨整月校时
			}
			else
				bRc = TRUE;												//跨整年校时
		}
		else
		{
			if ((uint8)(12-tClearTime.Mon+tNowTime.Mon) <= 1)			//跨月校时至次年
			{
				if (tNowTime.Day >= pGetPara()->FrzTimePara.MonEngFrzTime.Day)
					bRc = TRUE;											//次月结算日(含)之后
				else
					bRc = FALSE;										//次月结算日之前
			}
			else
				bRc = TRUE;												//跨整月校时
		}	
	}
	else
		bRc = FALSE;

	if (bRc)
	{		
		_ClrDemand(DEMAND_CLR_ALL,TRUE);
		XLHoldOnDelay = 4;												//跨月清零要保持4秒

		Sec2Time(dwSecs,&tNowTime);
		if (tNowTime.Day < pGetPara()->FrzTimePara.MonEngFrzTime.Day)
		{
			if (tNowTime.Mon == 1)
			{
				tNowTime.Mon = 12;
				tNowTime.wYear -= 1;
			}
			else
				tNowTime.Mon -= 1;
		}
		tNowTime.Day = pGetPara()->FrzTimePara.MonEngFrzTime.Day;

		dwTime = Time2Sec(&tNowTime);
		MyMaxDemandDbase.LastClearTime = (uint32)(dwTime/86400*86400);	//上一次清零日期置为结算日
	}
	return bRc;
}

void Hook_Save_XL_File(void)
{/*	掉电转存需量数据库文件 */
FILE *fp;
uint16 crc16;
	
	fp = fopen(XL_dbase, "wb");
	if(fp == NULL)
	{
		return ;
	}
	crc16 = CRC16_1021(0x6203, (uint8 *)&MyMaxDemandDbase, sizeof(tDemandMaxDbase) - sizeof(uint32));
	MyMaxDemandDbase.crc32 = MDW2(crc16, crc16);
	fwrite((uint8 *)&MyMaxDemandDbase, sizeof(tDemandMaxDbase), 1, fp);
	fclose(fp);
}

static BOOL _Try_Recover_Demand_From_FILE(void)
{/*	从存储文件中恢复最大需量 */
int len;
uint16 crc16;
FILE *fp;
	
	fp = fopen(XL_dbase, "rb");
	if(fp == NULL)
	{
		Trace("demand file [%s] is not exist!!!",XL_dbase);
		return FALSE;
	}
	fseek(fp, 0, SEEK_END);
	len = ftell(fp);
	fseek(fp, 0, SEEK_SET);
	
	if((uint32)(len) < sizeof(tDemandMaxDbase))
	{
		fclose(fp);
		Trace("demand file[%s] size[%d] error!!!",XL_dbase,len);
		return FALSE;
	}
	
	fread((uint8 *)&MyMaxDemandDbase, sizeof(tDemandMaxDbase), 1, fp);
	
	crc16 = CRC16_1021(0x6203, (uint8 *)&MyMaxDemandDbase, sizeof(tDemandMaxDbase) - sizeof(uint32));
	if((uint32)MDW2(crc16, crc16) != MyMaxDemandDbase.crc32)
	{
		fclose(fp);
		Trace("check file[%s] fail!!!",XL_dbase);
		return FALSE;
	}
	fclose(fp);
	return TRUE;
}

BOOL Read_MaxDemand_dbase(uint8 xl_class, uint8 ph, uint8 rate, tOneXLDB *MaxXL)
{/*	读最大需量实时数据库(暂时未添加分相值) */
	if((xl_class >= DEMAND_CLASS_MAX) 
		|| (ph >= (PH_NUM+1)) 
		|| (rate >= OOP_FULL_RATES) 
		|| (MaxXL == NULL))
	{
		return FALSE;
	}
	memcpy(MaxXL, &MyMaxDemandDbase.XL[ph][rate][xl_class], sizeof(tOneXLDB));
	return TRUE;
}

/*	写最大需量数据库 */
static void _Write_Demand(uint8 phase,uint8 xl_class, uint8 rate, uint32 data,uint32 dwSecs)
{
	if(xl_class >= DEMAND_CLASS_MAX)
	{
		return ;
	}
	if(phase >= (PH_NUM+1))
	{
		return;
	}
	
	if(rate == RATE_0_ALL)
	{
		if((int32)data > DemandRam.TotalDemand[phase][xl_class].XL_max)
		{
			DemandRam.TotalDemand[phase][xl_class].XL_max = (int32)data;
			DemandRam.TotalDemand[phase][xl_class].tim_sec = dwSecs;
			if((int32)data > MyMaxDemandDbase.XL[phase][rate][xl_class].XL_max)
			{
				MyMaxDemandDbase.XL[phase][rate][xl_class].XL_max = (int32)data;
				MyMaxDemandDbase.XL[phase][rate][xl_class].tim_sec = dwSecs;
				XLFresh_Flag[phase] |= (1 << xl_class);
			}
		}
		/* 写期间冻结需量 */
		if((int32)data > DemandRam.FreezePeriodDemand[phase][xl_class].XL_max)
		{
			DemandRam.FreezePeriodDemand[phase][xl_class].XL_max = (int32)data;
			DemandRam.FreezePeriodDemand[phase][xl_class].tim_sec = dwSecs;
			Freeze_XLFresh_Flag[phase] |= (uint8)(1 << xl_class);
		}
	}
	/* 判断是否为当前费率 */
	else if(rate == Get_rate_now())
	{
		/* 当前费率处理：直接更新RAM中的最大费率 */
		if((int32)data > DemandRam.RatioDemand[phase][xl_class].XL_max)
		{
			DemandRam.RatioDemand[phase][xl_class].XL_max = (int32)data;
			DemandRam.RatioDemand[phase][xl_class].tim_sec = dwSecs;
			if((int32)data > MyMaxDemandDbase.XL[phase][rate][xl_class].XL_max)
			{
				MyMaxDemandDbase.XL[phase][rate][xl_class].XL_max = (int32)data;
				MyMaxDemandDbase.XL[phase][rate][xl_class].tim_sec = dwSecs;
				XLFresh_Flag[phase] |= (uint8)(1 << xl_class);
			}
		}
	}	
}

/*	获取需量子类  */
static uint8 _Get_Demand_Sub_Type(uint8 type)
{
uint8 xl_class;
	
	if(type == DEMAND_TYPE_ACTIVE)
	{
		xl_class = last_P_sign ? DEMAND_CLASS_ACTIVE_NEG : DEMAND_CLASS_ACTIVE_POS;
	}
	else if(type == DEMAND_TYPE_APPARENT)
	{
		xl_class = last_P_sign ? DEMAND_CLASS_APPARENT_NEG : DEMAND_CLASS_APPARENT_POS;
	}
	else if(type == DEMAND_TYPE_REACTIVE)
	{
		if(last_P_sign)
		{
			xl_class = (last_Q_sign) ? DEMAND_CLASS_REACTIVE_III : DEMAND_CLASS_REACTIVE_II;
		}
		else
		{
			xl_class = (last_Q_sign) ? DEMAND_CLASS_REACTIVE_IV : DEMAND_CLASS_REACTIVE_I;
		}
	}
	return xl_class;
}

/*	结算需量值 */
static void CountDemand(uint8 phase, uint8 ratio, uint8 type,uint32 dwSecs)
{
uint8 xl_slip_cnt,xl_period_minute;
uint8 xl_class;
uint32 sum = 0, xl_data;
uint8 i;
uint16 xl_slip_secs;
	
	xl_period_minute = (uint8)_Get_XL_Para(DEMAND_PARA_PERIOD_min_15);
    xl_slip_secs	= (uint16)_Get_XL_Para(DEMAND_PARA_SLIP_CNT_sec_60);
	xl_class	= _Get_Demand_Sub_Type(type);
    xl_slip_cnt = xl_period_minute * 60 /xl_slip_secs;
	for(i=0;i<xl_slip_cnt;i++)
	{
		sum += demand_dat[phase][ratio][type].PQS_slip[i];
	}
	xl_data = sum / xl_slip_cnt;
	
	if(ratio != DEMAND_RATE_ALL)
	{
		_Write_Demand(phase,xl_class, last_rate, xl_data, dwSecs);
		/* 把费率需量再向总需量写一次，确保总需量大于费率需量 */
		_Write_Demand(phase,xl_class, RATE_0_ALL, xl_data, dwSecs);
	}
	else
	{
		_Write_Demand(phase,xl_class, RATE_0_ALL, xl_data, dwSecs);
		/* 写入当前实时需量 */
		Set_Data_To_JC_Dbase((uint8)(JC_DBASE_DEMAND_RT_XL_P_INTx1 + type), (void *)&xl_data, sizeof(xl_data));
	}
}

/*	无改变的统计  */
static void NoChangeCount(uint8 phase, uint8 ratio, uint8 type,uint32 dwSecs)
{
uint8 xl_period_minute;
uint16 xl_slip_secs;  //滑差时间最大为5分钟，300s，BYTE格式超内存
tDemandTmp *demandDat = &demand_dat[phase][ratio][type];
	
	xl_period_minute= (uint8)_Get_XL_Para(DEMAND_PARA_PERIOD_min_15);
	xl_slip_secs	= (uint16)_Get_XL_Para(DEMAND_PARA_SLIP_CNT_sec_60);
	
	if(demandDat->run_sec < ((uint16)(xl_period_minute * 60)))
	{
		demandDat->run_sec ++;
	}
	
	demandDat->sec_cnt++;
	if(demandDat->sec_cnt >= xl_slip_secs)
	{/* 到达一个滑差周期 */
		demandDat->PQS_slip[demandDat->min_cnt] = demandDat->PQS_sum / (uint32)demandDat->sec_cnt;
		if(demandDat->run_sec >= (uint16)(xl_period_minute * 60))
		{
			CountDemand(phase,ratio, type,dwSecs);//结算
		}
		if(++demandDat->min_cnt >= ((xl_period_minute*60)/xl_slip_secs))
		{
			demandDat->min_cnt = 0;
		}
		demandDat->PQS_sum	= 0;
		demandDat->sec_cnt	= 0;
	}
}

/*	变化的统计 */
static void ChangeCount(uint8 phase,uint8 ratio, uint8 type,uint32 dwSecs)
{
uint8 xl_period_minute;
uint8 xl_sub_class;
tDemandTmp *demandDat = &demand_dat[phase][ratio][type];
	
	xl_period_minute = (uint8)_Get_XL_Para(DEMAND_PARA_PERIOD_min_15);
	
	demandDat->PQS_slip[demandDat->min_cnt] = demandDat->sec_cnt ? demandDat->PQS_sum / demandDat->sec_cnt : 0;
	if(demandDat->run_sec >= ((uint16)xl_period_minute * 60))
	{
		CountDemand(phase,ratio, type,dwSecs);//结算
	}
	if(ratio == DEMAND_RATE_ALL)
	{
		INT data = 0;
		/* 写入当前实时需量 */
		Set_Data_To_JC_Dbase((uint8)(JC_DBASE_DEMAND_RT_XL_P_INTx1 + type), (void *)&data, sizeof(data));
	}
	else
	{
		xl_sub_class = _Get_Demand_Sub_Type(type);
		DemandRam.RatioDemand[phase][xl_sub_class].XL_max = 0;
		DemandRam.RatioDemand[phase][xl_sub_class].tim_sec = 0;
	}
	
	demandDat->sec_cnt = demandDat->min_cnt = 0;
	demandDat->PQS_sum = 0;
	memset(demandDat->PQS_slip, 0x00, sizeof(demandDat->PQS_slip));
	demandDat->run_sec = 0;
}

/*	需量计算  */
static void _Demand_Calc(uint32 dwSecs)
{
uint8 ratio, type;
uint8 P_sign ,Q_sign;
uint8 now_rate;
BOOL changeflag[DEMAND_RATE_MAX][DEMAND_TYPE_MAX];
INT lVal[PH_NUM + 1];
uint8 quadrant;
INT lPQS[PH_NUM + 1];
uint8 phase;
	
	quadrant = Get_Quadrant(PH_T);
	/* 记录当前有功/无功功率方向、当前费率时段 */
	switch(quadrant)
	{
	default:
	case QUADRANT_I:	P_sign = FALSE;	Q_sign = FALSE;		break;
	case QUADRANT_II:	P_sign = TRUE;	Q_sign = FALSE;		break;
	case QUADRANT_III:	P_sign = TRUE;	Q_sign = TRUE;		break;
	case QUADRANT_IV:	P_sign = FALSE;	Q_sign = TRUE;		break;
	}
	now_rate = Get_rate_now();
	/* 如果是第一次上电,则直接拷贝当前状态字 和 费率 */
	if(DemandInitFlag == FALSE)
	{
		DemandInitFlag = TRUE;
		last_P_sign = P_sign;
		last_Q_sign = Q_sign;
		last_rate = now_rate;
	}
	memset(changeflag, FALSE, sizeof(changeflag));
	/* 费率变了 */
	if(last_rate != now_rate)
	{
		for(type=0;type<DEMAND_TYPE_MAX;type++)
		{
			changeflag[DEMAND_RATE_SPLIT][type] = TRUE;
		}
	}
	/* 有功方向变了 */
	if(last_P_sign != P_sign)
	{
		for(ratio=0;ratio<DEMAND_RATE_MAX;ratio++)
		{
			changeflag[ratio][DEMAND_TYPE_ACTIVE]	= TRUE;
			changeflag[ratio][DEMAND_TYPE_REACTIVE] = TRUE;
			changeflag[ratio][DEMAND_TYPE_APPARENT] = TRUE;
		}
	}
	/* 无功方向变了 */
	if(last_Q_sign != Q_sign)
	{
		for(ratio=0;ratio<DEMAND_RATE_MAX;ratio++)
		{
			changeflag[ratio][DEMAND_TYPE_REACTIVE] = TRUE;
		}
	}
	for(phase=0;phase<PH_NUM+1;phase++)
	{
		for(type = 0;type < DEMAND_TYPE_MAX; type++)
		{
			for(ratio = 0;ratio < DEMAND_RATE_MAX; ratio++)
			{
				if(changeflag[ratio][type])
				{
					ChangeCount(phase,ratio, type, dwSecs);
				}
				else
				{
					switch(type)
					{
					case DEMAND_TYPE_ACTIVE:
						Get_Data_From_JC_Dbase(JC_DBASE_MMXU_P_INTx4, (void *)lPQS, NULL);
						lVal[phase] = abs(lPQS[phase]);
						break;
					case DEMAND_TYPE_REACTIVE:
						Get_Data_From_JC_Dbase(JC_DBASE_MMXU_Q_INTx4, (void *)lPQS, NULL);
						lVal[phase] = abs(lPQS[phase]);
						break;
					case DEMAND_TYPE_APPARENT:
						Get_Data_From_JC_Dbase(JC_DBASE_MMXU_S_INTx4, (void *)lPQS, NULL);
						lVal[phase] = abs(lPQS[phase]);
						break;
					default:
						break;
					}
					demand_dat[phase][ratio][type].PQS_sum += (uint32)(lVal[phase]);
					NoChangeCount(phase,ratio, type, dwSecs);
				}			
			}
		}
	}
	last_P_sign = P_sign;
	last_Q_sign = Q_sign;
	last_rate = now_rate;		
}

static void _Demand_Fresh_Check(uint32 dwSecs)
{/*	最大需量刷新,同步至交采本地数据库 */
uint8 i,phase, rate;
BOOL Q_Xl_Fresh;
tOneXLDB TmpXl[OOP_FULL_RATES];
	
	/* 需量保持若干秒.保证冻结任务能冻结完毕.在此期间不允许同步至数据中心. */
	if(XLHoldOnDelay)
	{
		XLHoldOnDelay--;
		return ;
	}
	for(phase = 0; phase < (uint8)(PH_NUM+1); phase++)
	{
		if(XLFresh_Flag[phase])
		{
			Hook_Save_XL_File();
			Q_Xl_Fresh = FALSE;
			for(i = 0; i < DEMAND_CLASS_MAX; i ++)
			{
				if(XLFresh_Flag[phase] & (1 << i))
				{
					memset(TmpXl, 0x00, sizeof(TmpXl));
					for(rate = 0; rate < OOP_FULL_RATES; rate ++)
					{
						memcpy(&TmpXl[rate], &MyMaxDemandDbase.XL[phase][rate][i], sizeof(tOneXLDB));
					}
					switch(i)
					{
					case DEMAND_CLASS_ACTIVE_POS	:
						Set_Data_To_JC_Dbase((uint8)(JC_DBASE_DEMAND_ACTIVE_POS_A_tOneXLDBx5 + phase), (void *)TmpXl, sizeof(TmpXl));
						break;
					case DEMAND_CLASS_ACTIVE_NEG	:
						Set_Data_To_JC_Dbase((uint8)(JC_DBASE_DEMAND_ACTIVE_NEG_A_tOneXLDBx5+phase), (void *)TmpXl, sizeof(TmpXl));
						break;
					case DEMAND_CLASS_APPARENT_POS	:
						Set_Data_To_JC_Dbase((uint8)(JC_DBASE_DEMAND_APPARENT_POS_A_tOneXLDBx5+phase), (void *)TmpXl, sizeof(TmpXl));
						break;
					case DEMAND_CLASS_APPARENT_NEG	:
						Set_Data_To_JC_Dbase((uint8)(JC_DBASE_DEMAND_APPARENT_NEG_A_tOneXLDBx5+phase), (void *)TmpXl, sizeof(TmpXl));
						break;
					case DEMAND_CLASS_REACTIVE_I	:
					case DEMAND_CLASS_REACTIVE_II	:
					case DEMAND_CLASS_REACTIVE_III	:
					case DEMAND_CLASS_REACTIVE_IV	:
						Q_Xl_Fresh = TRUE;
						Set_Data_To_JC_Dbase((uint8)(JC_DBASE_DEMAND_REACTIVE_I_A_tOneXLDBx5 + (4*(i - DEMAND_CLASS_REACTIVE_I))+phase), (void *)TmpXl, sizeof(TmpXl));
						break;
					default:
						break;
					}
				}
			}		
			/* 象限无功刷新,则组合无功需量需要重新计算 */
			if(Q_Xl_Fresh == TRUE)
			{
				/* 刷新组合无功需量1,(正向无功需量) */
				memset(TmpXl, 0x00, sizeof(TmpXl));
				for(rate = 0; rate < OOP_FULL_RATES; rate ++)
				{
					_Calc_Comb_Q_XL(DEMAND_CLASS_COMB_REACTIVE_1, &MyMaxDemandDbase.XL[phase][rate][0], &TmpXl[rate]);
				}
				
				Set_Data_To_JC_Dbase((uint8)(JC_DBASE_DEMAND_REACTIVE_POS_A_tOneXLDBx5+phase), (void *)TmpXl, sizeof(TmpXl));
				
				/* 刷新组合无功需量2,(反向无功需量) */
				memset(TmpXl, 0x00, sizeof(TmpXl));
				for(rate = 0; rate < OOP_FULL_RATES; rate ++)
				{
					_Calc_Comb_Q_XL(DEMAND_CLASS_COMB_REACTIVE_2, &MyMaxDemandDbase.XL[phase][rate][0], &TmpXl[rate]);
				}
				Set_Data_To_JC_Dbase((uint8)(JC_DBASE_DEMAND_REACTIVE_NEG_A_tOneXLDBx5+phase), (void *)TmpXl, sizeof(TmpXl));
			}
			XLFresh_Flag[phase] = 0;
		}
		if(Freeze_XLFresh_Flag[phase])
		{
			Q_Xl_Fresh = FALSE;
			for(i = 0; i < DEMAND_CLASS_MAX; i ++)
			{
				if(Freeze_XLFresh_Flag[phase] & (1 << i))
				{
					memset(TmpXl, 0x00, sizeof(TmpXl));
					memcpy(&TmpXl[0], &DemandRam.FreezePeriodDemand[phase][i], sizeof(tOneXLDB));
					switch(i)
					{
					case DEMAND_CLASS_ACTIVE_POS	:
						Set_Data_To_JC_Dbase((uint8)(JC_DBASE_DEMAND_FREEZE_ACTIVE_POS_A_tOneXLDBx1+phase), (void *)TmpXl, sizeof(tOneXLDB));
						break;
					case DEMAND_CLASS_ACTIVE_NEG	:
						Set_Data_To_JC_Dbase((uint8)(JC_DBASE_DEMAND_FREEZE_ACTIVE_NEG_A_tOneXLDBx1+phase), (void *)TmpXl, sizeof(tOneXLDB));
						break;
					case DEMAND_CLASS_APPARENT_POS	:
						Set_Data_To_JC_Dbase((uint8)(JC_DBASE_DEMAND_FREEZE_APPARENT_POS_A_tOneXLDBx1+phase), (void *)TmpXl, sizeof(tOneXLDB));
						break;
					case DEMAND_CLASS_APPARENT_NEG	:
						Set_Data_To_JC_Dbase((uint8)(JC_DBASE_DEMAND_FREEZE_APPARENT_NEG_A_tOneXLDBx1+phase), (void *)TmpXl, sizeof(tOneXLDB));
						break;
					case DEMAND_CLASS_REACTIVE_I	:
					case DEMAND_CLASS_REACTIVE_II	:
					case DEMAND_CLASS_REACTIVE_III	:
					case DEMAND_CLASS_REACTIVE_IV	:
						Q_Xl_Fresh = TRUE;
						Set_Data_To_JC_Dbase((uint8)(JC_DBASE_DEMAND_FREEZE_REACTIVE_I_A_tOneXLDBx1 + (4*(i - DEMAND_CLASS_REACTIVE_I))+phase), (void *)TmpXl, sizeof(tOneXLDB));
						break;
					default:
						break;
					}
				}
			}
			
			/* 象限无功刷新,则组合无功需量需要重新计算 */
			if(Q_Xl_Fresh == TRUE)
			{	
				/* 刷新组合无功需量1,(正向无功需量) */
				memset(TmpXl, 0x00, sizeof(TmpXl));
				_Calc_Comb_Q_XL(DEMAND_CLASS_COMB_REACTIVE_1, &DemandRam.FreezePeriodDemand[phase][0], &TmpXl[0]);
				Set_Data_To_JC_Dbase((uint8)(JC_DBASE_DEMAND_FREEZE_REACTIVE_POS_A_tOneXLDBx1+phase), (void *)TmpXl, sizeof(TmpXl[0]));
				
				/* 刷新组合无功需量2,(反向无功需量) */
				memset(TmpXl, 0x00, sizeof(TmpXl));
				_Calc_Comb_Q_XL(DEMAND_CLASS_COMB_REACTIVE_2, &DemandRam.FreezePeriodDemand[phase][0], &TmpXl[0]);
				Set_Data_To_JC_Dbase((uint8)(JC_DBASE_DEMAND_FREEZE_REACTIVE_NEG_A_tOneXLDBx1+phase), (void *)TmpXl, sizeof(TmpXl[0]));
			}
			Freeze_XLFresh_Flag[phase] = 0;
		}
	}	
}

void api_InitDemand(void)
{/*	初始化需量计算 */
uint8 phase;

	if(_Try_Recover_Demand_From_FILE() == FALSE)
	{	
		memset(&MyMaxDemandDbase, 0x00, sizeof(MyMaxDemandDbase));
	}	
	memset(&demand_dat[0][0][0], 0x00, sizeof(demand_dat));
	memset(&DemandRam, 0x00, sizeof(DemandRam));
    for(phase = 0; phase <(PH_NUM +1);phase ++)
    {
		Freeze_XLFresh_Flag[phase] = XLFresh_Flag[phase] = 0xFF;
    }
	DemandInitFlag		= FALSE;
	DemandPeriod_bak	= (uint8)_Get_XL_Para(DEMAND_PARA_PERIOD_min_15);
	DemandSlipSec_bak	= (uint8)_Get_XL_Para(DEMAND_PARA_SLIP_CNT_sec_60);
}

/*	需量运算任务 */
void Task_Demand_Run(uint32 dwSecs)
{
	if(clearXL)
	{//收到来自规约的
		clearXL	= 0;
		_ClrDemand(DEMAND_CLR_ALL,FALSE);
	}
	/* 需量年月份设置,并且跨月清零(跨月自动清零,但不产生需量清零事件) */
	if(_Demand_Month_Change_Clr(dwSecs) != TRUE)
	{
		/* 需量RUN,发生每月第1结算日清掉需量时,00:00:00秒的数据不计入需量计算. */
		_Demand_Calc(dwSecs);
	}
	
	/* 最大需量刷新监测,若刷新则写入数据库 */
	_Demand_Fresh_Check(dwSecs);

	/* 需量参数修改监视 */
	_Demand_Para_Fix_Daemon();

	/* 需量线程-时间被修改监视 */
	_Demand_RTC_Fix_Daemon(dwSecs);
}

/*	期间需量冻结功能 */
void Task_Demand_InterVal_Freeze(void)
{
uint32 last_g_RelativeMin = 0;
uint8 i,phase;
	
	
	if(last_g_RelativeMin != g_RelativeMin)
	{
		last_g_RelativeMin = g_RelativeMin;
	}
	else
	{
		return ;
	}
	
	if((last_g_RelativeMin % pGetPara()->IntervalDemandFreezePeriod.FreezePeriod) == 0)
	{
		for(phase =0;phase <(PH_NUM+1);phase++)
		{
			for(i = 0; i < DEMAND_CLASS_MAX; i ++)
			{
				if(memcmp( (void *)&DemandRam.FreezePeriodDemand[phase][i], (void *)&DemandRam.TotalDemand[phase][i], sizeof(tOneXLDB) ) != 0)
				{
					memcpy( (void *)&DemandRam.FreezePeriodDemand[phase][i], (void *)&DemandRam.TotalDemand[phase][i], sizeof(tOneXLDB) );
					Freeze_XLFresh_Flag[phase] |= 1 << i;
				}
			}
		}
	}
}

/*	需量清零.外部调用函数 */
void api_ClrDemand(uint8 enum_type)
{
	clearXL	= 1;
	Trace("rx cmd [clear demand]!!!");
}

/*	需量计算.重新计算组合无功需量 */
void ReCalcCombDemand(void)
{
	uint8 phase;
	for(phase = 0; phase <(uint8)(PH_NUM +1);phase ++)
	{
		XLFresh_Flag[phase] = 0xFF;
	}
}
/*	需量计算.重新计算需量 */
void ReCalcDemand(void)
{
	uint8 phase;
	uint8 type;
	uint8 ratio;
	for(phase=0;phase<PH_NUM+1;phase++)
	{
		for(type = 0;type < DEMAND_TYPE_MAX; type++)
		{
			for(ratio = 0;ratio < DEMAND_RATE_MAX; ratio++)
				ChangeCount(phase,ratio,type,GetSec());
		}
	}	
}