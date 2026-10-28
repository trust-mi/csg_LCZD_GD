#include "app_jc.h"
#include "alarm.h"
#include "SdataCenter.h"
#include "almStat.h"

static const char *almStatFile = FOLDER_DATA_PATH"almStatistical.dat";
static TAlmSta g_almSta;

static TAlmSta *pGetAlmSta(void)
{
	return &g_almSta;
}

static HPARA hGetAlmInfo(uint8 type)
{
	if(type>=ALMSTAT_MAX)
		return NULL;
	switch(type)
	{
	case ALMSTAT_LOSSPH:	return (HPARA)&g_almSta.lossPh;
	case ALMSTAT_LOSSVAL:	return (HPARA)&g_almSta.lossVal;
	case ALMSTAT_LOSSCUR:	return (HPARA)&g_almSta.lossCur;
	}
	return NULL;
}

void PowerUp_alm_Stat_Dat(void)
{
    if (Safe_Read_Stat_Dat_From_FS(almStatFile, (uint8 *)&g_almSta, sizeof(TAlmSta)) == FALSE)
    {
        memset(&g_almSta, 0x00, sizeof(TAlmSta));
		g_almSta.imagicB = IMAGIC_B;
		g_almSta.imagicE = IMAGIC_E;
        Trace("read file %s fail", almStatFile);
    }
}

void Hook_Save_alm_Stat_Dat(void)
{
    Safe_Write_Stat_Dat_To_FS(almStatFile, (uint8 *)&g_almSta, sizeof(TAlmSta));
}

void ResetAlmStat(void)
{
	memset(&g_almSta, 0x00, sizeof(TAlmSta));
	g_almSta.imagicB = IMAGIC_B;
	g_almSta.imagicE = IMAGIC_E;
}

BOOL almsta_get(uint8 type,BOOL bDay,HPARA hInfo)
{
	HPARA hData = hGetAlmInfo(type);
	
	if(NULL == hData)
		return FALSE;
	switch(type)
	{
	case ALMSTAT_LOSSVAL:
		{
			TLossVal *pVal = (TLossVal *)hData;

			if(bDay)
				memcpy(hInfo,&pVal->day,sizeof(TLossValInfo));
			else
				memcpy(hInfo,&pVal->mon,sizeof(TLossValInfo));
		}
		break;
	case ALMSTAT_LOSSPH:
		{
			TLossPh *pPh = (TLossPh *)hData;
			
			if(bDay)
				memcpy(hInfo,&pPh->day,sizeof(TLossPhInfo));
			else
				memcpy(hInfo,&pPh->mon,sizeof(TLossPhInfo));
		}
		break;
	case ALMSTAT_LOSSCUR:
		{
			TLossCur *pCur = (TLossCur *)hData;
			
			if(bDay)
				memcpy(hInfo,&pCur->day,sizeof(TLossCurInfo));
			else
				memcpy(hInfo,&pCur->mon,sizeof(TLossCurInfo));
		}
		break;
	default:
		return FALSE;
	}
	return TRUE;
}

//刷新电能
void almsta_energy(uint8 type)
{
	HPARA hData = hGetAlmInfo(type);
	
	if(NULL == hData)
		return;
	switch(type)
	{
	case ALMSTAT_LOSSVAL:
		{
			TLossVal *pVal = (TLossVal *)hData;
			DLONG dlVal[OOP_FULL_RATES];
			uint32 value;

			Get_Data_From_JC_Dbase(JC_DBASE_ENERGY_ACTIVE_POS_T_DLONGx5, (void*)dlVal, NULL);
			value=(uint32)(dlVal[0] / (Eng_HFloat_Point / Eng_Normal_Point));
			if(pVal->day.flag == 0)
				pVal->day.sEnergy[0] = value;
			if(pVal->mon.flag == 0)
				pVal->mon.sEnergy[0] = value;
			
			Get_Data_From_JC_Dbase(JC_DBASE_ENERGY_ACTIVE_NEG_T_DLONGx5, (void*)dlVal, NULL);
			value=(uint32)(dlVal[0] / (Eng_HFloat_Point / Eng_Normal_Point));
			if(pVal->day.flag == 0)
				pVal->day.sEnergy[1] = value;
			if(pVal->mon.flag == 0)
				pVal->mon.sEnergy[1] = value;
			
			Get_Data_From_JC_Dbase(JC_DBASE_ENERGY_REACTIVE_COMB1_T_DLONGx5, (void*)dlVal, NULL);
			value=(uint32)(dlVal[0] / (Eng_HFloat_Point / Eng_Normal_Point));
			if(pVal->day.flag == 0)
				pVal->day.sEnergy[2] = value;
			if(pVal->mon.flag == 0)
				pVal->mon.sEnergy[2] = value;
			
			Get_Data_From_JC_Dbase(JC_DBASE_ENERGY_REACTIVE_COMB2_T_DLONGx5, (void*)dlVal, NULL);
			value=(uint32)(dlVal[0] / (Eng_HFloat_Point / Eng_Normal_Point));
			if(pVal->day.flag == 0)
				pVal->day.sEnergy[3] = value;
			if(pVal->mon.flag == 0)
				pVal->mon.sEnergy[3] = value;
			Trace("fresh sy energy...");
		}
		break;
	case ALMSTAT_LOSSCUR:
		{
			TLossCur *pCur = (TLossCur *)hData;
			DLONG dlVal[OOP_FULL_RATES];
			uint32 value;

			Get_Data_From_JC_Dbase(JC_DBASE_ENERGY_ACTIVE_POS_T_DLONGx5, (void*)dlVal, NULL);
			value=(uint32)(dlVal[0] / (Eng_HFloat_Point / Eng_Normal_Point));
			if(pCur->day.flag == 0)
				pCur->day.sEnergy[0] = value;
			if(pCur->mon.flag == 0)
				pCur->mon.sEnergy[0] = value;
			
			Get_Data_From_JC_Dbase(JC_DBASE_ENERGY_ACTIVE_NEG_T_DLONGx5, (void*)dlVal, NULL);
			value=(uint32)(dlVal[0] / (Eng_HFloat_Point / Eng_Normal_Point));
			if(pCur->day.flag == 0)
				pCur->day.sEnergy[1] = value;
			if(pCur->mon.flag == 0)
				pCur->mon.sEnergy[1] = value;
			
			Get_Data_From_JC_Dbase(JC_DBASE_ENERGY_REACTIVE_COMB1_T_DLONGx5, (void*)dlVal, NULL);
			value=(uint32)(dlVal[0] / (Eng_HFloat_Point / Eng_Normal_Point));
			if(pCur->day.flag == 0)
				pCur->day.sEnergy[2] = value;
			if(pCur->mon.flag == 0)
				pCur->mon.sEnergy[2] = value;
			
			Get_Data_From_JC_Dbase(JC_DBASE_ENERGY_REACTIVE_COMB2_T_DLONGx5, (void*)dlVal, NULL);
			value=(uint32)(dlVal[0] / (Eng_HFloat_Point / Eng_Normal_Point));
			if(pCur->day.flag == 0)
				pCur->day.sEnergy[3] = value;
			if(pCur->mon.flag == 0)
				pCur->mon.sEnergy[3] = value;
			Trace("fresh sl energy...");
		}
		break;
	}
}

//告警开始
void almsta_start(uint8 type,uint8 ph,uint32 sTime)
{
	HPARA hData = hGetAlmInfo(type);

	if(NULL == hData)
		return;
	if(ph > PH_T)
		return;
	if(PH_T == ph)
		ph = 0;
	else
		ph++;
	switch(type)
	{
	case ALMSTAT_LOSSPH:
		{
			TLossPh *pLoss = (TLossPh *)hData;
			
			pLoss->day.flag |= (1<<ph);
			pLoss->day.count[ph]++;
			pLoss->day.sTime[ph] = sTime;

			pLoss->mon.flag |= (1<<ph);
			pLoss->mon.count[ph]++;
			pLoss->mon.sTime[ph] = sTime;

			pLoss->day.count[0]++;
			if((pLoss->day.flag & BIT0) == 0)
			{
				pLoss->day.flag |= BIT0;
				pLoss->day.sTime[0] = sTime;
			}
			pLoss->mon.count[0]++;
			if ((pLoss->mon.flag & BIT0) == 0)
			{
				pLoss->mon.flag |= BIT0;
				pLoss->mon.sTime[0] = sTime;
			}
			Trace("alm dx day ph %c add ,count %d flag %x total %d ...",ph+'A'-1,pLoss->day.count[ph],pLoss->day.flag,pLoss->day.count[0]);
			Trace("alm dx mon ph %c add ,count %d flag %x total %d ...",ph+'A'-1,pLoss->mon.count[ph],pLoss->mon.flag,pLoss->mon.count[0]);
		}
		break;
	case ALMSTAT_LOSSVAL:
		{
			TLossVal *pVal = (TLossVal *)hData;

			pVal->day.flag |= (1<<ph);
			pVal->day.count[ph]++;
			pVal->day.sTime[ph] = sTime;

			pVal->mon.flag |= (1<<ph);
			pVal->mon.count[ph]++;
			pVal->mon.sTime[ph] = sTime;

			pVal->day.count[0]++;
			if ((pVal->day.flag & BIT0) == 0)
			{
				pVal->day.flag |= BIT0;
				pVal->day.sTime[0] = sTime;
			}
			pVal->mon.count[0]++;
			if((pVal->mon.flag&BIT0) == 0)
			{
				pVal->mon.flag |= BIT0;
				pVal->mon.sTime[0] = sTime;
			}
			Trace("alm sy day ph %c add ,count %d flag %x total %d ...",ph+'A'-1,pVal->day.count[ph],pVal->day.flag,pVal->day.count[0]);
			Trace("alm sy mon ph %c add ,count %d flag %x total %d ...",ph+'A'-1,pVal->mon.count[ph],pVal->mon.flag,pVal->mon.count[0]);
		}
		break;
	case ALMSTAT_LOSSCUR:
		{
			TLossCur *pCur = (TLossCur *)hData;

			pCur->day.flag |= (1<<ph);
			pCur->day.count[ph]++;
			pCur->day.sTime[ph] = sTime;

			pCur->mon.flag |= (1<<ph);
			pCur->mon.count[ph]++;
			pCur->mon.sTime[ph] = sTime;

			pCur->day.count[0]++;
			if((pCur->day.flag&BIT0) == 0)
			{
				pCur->day.flag |= BIT0;
				pCur->day.sTime[0] = sTime;
			}
			pCur->mon.count[0]++;
			if((pCur->mon.flag&BIT0) == 0)
			{
				pCur->mon.flag |= BIT0;
				pCur->mon.sTime[0] = sTime;
			}
			Trace("alm sl day ph %c add ,count %d flag %x total %d ...",ph+'A'-1,pCur->day.count[ph],pCur->day.flag,pCur->day.count[0]);
			Trace("alm sl mon ph %c add ,count %d flag %x total %d ...",ph+'A'-1,pCur->mon.count[ph],pCur->mon.flag,pCur->mon.count[0]);
		}
		break;
	}
}

void almsta_dealData(uint8 type,uint32 nowTime,HPARA hData)
{	
	uint8 i;

	if(NULL == hData)
		return;
	switch(type)
	{
	case ALMSTAT_LOSSPH:
		{
			TLossPhInfo *pLoss = (TLossPhInfo *)hData;
			
			for (i=0;i<4;i++)
			{
				if(pLoss->flag & (1<<i))
					pLoss->accTime[i] += (uint32)(nowTime-pLoss->sTime[i]);			
			}
			printf("1 now stime %d %d %d %d flag %X \n",nowTime,pLoss->sTime[0],pLoss->sTime[1],pLoss->sTime[2],pLoss->sTime[3],
					pLoss->flag);
		}
		break;
	case ALMSTAT_LOSSVAL:
		{
			TLossValInfo *pVal = (TLossValInfo *)hData;
			DLONG dlVal[OOP_FULL_RATES];
			uint32 value;
			
			for (i=0;i<4;i++)
			{
				if(pVal->flag & (1<<i))
					pVal->accTime[i] += (uint32)(nowTime - pVal->sTime[i]);
			}
			Get_Data_From_JC_Dbase(JC_DBASE_ENERGY_ACTIVE_POS_T_DLONGx5, (void*)dlVal, NULL);
			value = (uint32)(dlVal[0] / (Eng_HFloat_Point / Eng_Normal_Point));
			if(pVal->flag)
				pVal->accEnergy[0] += (uint32)(value - pVal->sEnergy[0]);
			
			Get_Data_From_JC_Dbase(JC_DBASE_ENERGY_ACTIVE_NEG_T_DLONGx5, (void*)dlVal, NULL);
			value = (uint32)(dlVal[0] / (Eng_HFloat_Point / Eng_Normal_Point));
			if(pVal->flag)
				pVal->accEnergy[1] += (uint32)(value - pVal->sEnergy[1]);
			
			Get_Data_From_JC_Dbase(JC_DBASE_ENERGY_REACTIVE_COMB1_T_DLONGx5, (void*)dlVal, NULL);
			value = (uint32)(dlVal[0] / (Eng_HFloat_Point / Eng_Normal_Point));
			if(pVal->flag)
				pVal->accEnergy[2] += (uint32)(value - pVal->sEnergy[2]);
			
			Get_Data_From_JC_Dbase(JC_DBASE_ENERGY_REACTIVE_COMB2_T_DLONGx5, (void*)dlVal, NULL);
			value = (uint32)(dlVal[0] / (Eng_HFloat_Point / Eng_Normal_Point));
			if(pVal->flag)
				pVal->accEnergy[3] += (uint32)(value - pVal->sEnergy[3]);
		}
		break;
	case ALMSTAT_LOSSCUR:
		{
			TLossCurInfo *pCur = (TLossCurInfo *)hData;
			DLONG dlVal[OOP_FULL_RATES];
			uint32 value;
			
			for (i=0;i<4;i++)
			{
				if(pCur->flag & (1<<i))
					pCur->accTime[i] += (uint32)(nowTime - pCur->sTime[i]);
			}
			Get_Data_From_JC_Dbase(JC_DBASE_ENERGY_ACTIVE_POS_T_DLONGx5, (void*)dlVal, NULL);
			value = (uint32)(dlVal[0] / (Eng_HFloat_Point / Eng_Normal_Point));
			if(pCur->flag)
				pCur->accEnergy[0] += (uint32)(value - pCur->sEnergy[0]);
			
			Get_Data_From_JC_Dbase(JC_DBASE_ENERGY_ACTIVE_NEG_T_DLONGx5, (void*)dlVal, NULL);
			value = (uint32)(dlVal[0] / (Eng_HFloat_Point / Eng_Normal_Point));
			if(pCur->flag)
				pCur->accEnergy[1] += (uint32)(value - pCur->sEnergy[1]);
			
			Get_Data_From_JC_Dbase(JC_DBASE_ENERGY_REACTIVE_COMB1_T_DLONGx5, (void*)dlVal, NULL);
			value = (uint32)(dlVal[0] / (Eng_HFloat_Point / Eng_Normal_Point));
			if(pCur->flag)
				pCur->accEnergy[2] += (uint32)(value - pCur->sEnergy[2]);
			
			Get_Data_From_JC_Dbase(JC_DBASE_ENERGY_REACTIVE_COMB2_T_DLONGx5, (void*)dlVal, NULL);
			value = (uint32)(dlVal[0] / (Eng_HFloat_Point / Eng_Normal_Point));
			if(pCur->flag)
				pCur->accEnergy[3] += (uint32)(value - pCur->sEnergy[3]);
		}
		break;
	}
}

//告警结束
void almsta_end(uint8 type,uint8 ph,uint32 eTime,uint8 saveType)
{//saveType 0-事件，1-日，2-月
	HPARA hData = hGetAlmInfo(type);
	uint8 phFlag = 0x0e;
	
	if(NULL == hData)
		return;
	if(ph > PH_T)
		return;
	if(PH_T == ph)
		ph = 0;
	else
		ph++;
	if (pGetPara()->stdVolt == 1000)
		phFlag = 0x0a;
	switch(type)
	{
	case ALMSTAT_LOSSPH:
		{
			TLossPh *pLoss = (TLossPh *)hData;

			TTime tTime1,tTime2,tTime3;

			Sec2Time(eTime,&tTime1);
			Sec2Time(pLoss->day.sTime[ph],&tTime2);
			Sec2Time(pLoss->mon.sTime[ph],&tTime3);

			printf("now %d-%d-%d %d:%d:%d\n",tTime1.wYear,tTime1.Mon,tTime1.Day,tTime1.Hour,tTime1.Min,tTime1.Sec);
			printf("ph %d %d-%d-%d %d:%d:%d\n",ph,tTime2.wYear,tTime2.Mon,tTime2.Day,tTime2.Hour,tTime2.Min,tTime2.Sec);
			printf("ph %d %d-%d-%d %d:%d:%d\n",ph,tTime3.wYear,tTime3.Mon,tTime3.Day,tTime3.Hour,tTime3.Min,tTime3.Sec);
			
			//累计时间
			if((saveType == 0)||(saveType == 1))
			{
				if(pLoss->day.flag & (1<<ph))
					pLoss->day.accTime[ph]+=(uint32)(eTime-pLoss->day.sTime[ph]);
			}
			if(saveType == 0)
			{
				pLoss->day.flag &= ~(1<<ph);
				pLoss->day.eTime[ph] = eTime;

				//处理三相恢复
				if ((pLoss->day.flag & phFlag) == 0)//1110
				{
					pLoss->day.flag &= ~BIT0;
					pLoss->day.accTime[0] += (uint32)(eTime - pLoss->day.sTime[0]);
					pLoss->day.eTime[0] = eTime;
				}
			}

			printf("ph %d %d\n",ph,pLoss->mon.accTime[ph]);

			//累计时间
			if((saveType == 0)||(saveType == 2))
			{
				if(pLoss->mon.flag & (1<<ph))
					pLoss->mon.accTime[ph]+=(uint32)(eTime-pLoss->mon.sTime[ph]);	
			}
		
			if(saveType == 0)
			{
				pLoss->mon.flag &= ~(1<<ph);
				pLoss->mon.eTime[ph] = eTime;

				//处理三相恢复
				if ((pLoss->mon.flag & phFlag) == 0)
				{
					pLoss->mon.flag &= ~BIT0;
					pLoss->mon.accTime[0] += (uint32)(eTime - pLoss->mon.sTime[0]);
					pLoss->mon.eTime[0] = eTime;
				}
			}
			printf("ph %d day %d mon %d\n",ph,pLoss->day.accTime[ph],pLoss->mon.accTime[ph]);
			Trace("alm dx end ph %c ...",ph-1+'A');
		}
		break;
	case ALMSTAT_LOSSVAL:
		{
			TLossVal *pVal = (TLossVal *)hData;
			DLONG dlVal[OOP_FULL_RATES];
			uint32 value;
			uint8 flag=0;
			
			if((saveType == 0)||(saveType == 1))
			{
				if(pVal->day.flag & (1<<ph))
					pVal->day.accTime[ph] += (uint32)(eTime - pVal->day.sTime[ph]);
			}
			if(saveType == 0)
			{
				pVal->day.flag &= ~(1<<ph);
				pVal->day.eTime[ph] = eTime;

				//处理三相恢复
				if ((pVal->day.flag & phFlag) == 0)
				{
					pVal->day.flag &= ~BIT0;
					pVal->day.accTime[0] += (uint32)(eTime - pVal->day.sTime[0]);
					pVal->day.eTime[0] = eTime;
				}
			}

			if((saveType == 0)||(saveType == 2))
			{
				if(pVal->mon.flag & (1<<ph))
					pVal->mon.accTime[ph] += (uint32)(eTime - pVal->mon.sTime[ph]);
			}
			if(saveType == 0)
			{
				pVal->mon.flag &= ~(1<<ph);
				pVal->mon.eTime[ph] = eTime;

				//处理三相恢复
				if ((pVal->mon.flag & phFlag) == 0)
				{
					pVal->mon.flag &= ~BIT0;
					pVal->mon.accTime[0] += (uint32)(eTime - pVal->mon.sTime[0]);
					pVal->mon.eTime[0] = eTime;
				}
			}
			if(((pVal->day.flag == 0)&&(saveType == 0))
				||((saveType == 1)&&(pVal->day.flag)))
				flag|=BIT0;
			if(((pVal->mon.flag == 0)&&(saveType == 0))
				||((saveType == 2)&&(pVal->mon.flag)))
				flag|=BIT1;

			Get_Data_From_JC_Dbase(JC_DBASE_ENERGY_ACTIVE_POS_T_DLONGx5, (void*)dlVal, NULL);
			value = (uint32)(dlVal[0] / (Eng_HFloat_Point / Eng_Normal_Point));
			if(flag&BIT0)
				pVal->day.accEnergy[0] += (uint32)(value - pVal->day.sEnergy[0]);
			if(flag&BIT1)
				pVal->mon.accEnergy[0] += (uint32)(value - pVal->mon.sEnergy[0]);
			
			Get_Data_From_JC_Dbase(JC_DBASE_ENERGY_ACTIVE_NEG_T_DLONGx5, (void*)dlVal, NULL);
			value = (uint32)(dlVal[0] / (Eng_HFloat_Point / Eng_Normal_Point));
			if(flag&BIT0)
				pVal->day.accEnergy[1] += (uint32)(value - pVal->day.sEnergy[1]);
			if(flag&BIT1)
				pVal->mon.accEnergy[1] += (uint32)(value - pVal->mon.sEnergy[1]);
			
			Get_Data_From_JC_Dbase(JC_DBASE_ENERGY_REACTIVE_COMB1_T_DLONGx5, (void*)dlVal, NULL);
			value = (uint32)(dlVal[0] / (Eng_HFloat_Point / Eng_Normal_Point));
			if(flag&BIT0)
				pVal->day.accEnergy[2] += (uint32)(value - pVal->day.sEnergy[2]);
			if(flag&BIT1)
				pVal->mon.accEnergy[2] += (uint32)(value - pVal->mon.sEnergy[2]);
			
			Get_Data_From_JC_Dbase(JC_DBASE_ENERGY_REACTIVE_COMB2_T_DLONGx5, (void*)dlVal, NULL);
			value = (uint32)(dlVal[0] / (Eng_HFloat_Point / Eng_Normal_Point));
			if(flag&BIT0)
				pVal->day.accEnergy[3] += (uint32)(value - pVal->day.sEnergy[3]);
			if(flag&BIT1)
				pVal->mon.accEnergy[3] += (uint32)(value - pVal->mon.sEnergy[3]);
			Trace("alm sy end ph %c ...",ph-1+'A');
		}
		break;
	case ALMSTAT_LOSSCUR:
		{
			TLossCur *pCur = (TLossCur *)hData;
			DLONG dlVal[OOP_FULL_RATES];
			uint32 value;
			uint8 flag=0;
			
			if((saveType == 0)||(saveType == 1))
			{
				if(pCur->day.flag & (1<<ph))
					pCur->day.accTime[ph] += (uint32)(eTime - pCur->day.sTime[ph]);
			}
			if(saveType == 0)
			{
				pCur->day.flag &= ~(1<<ph);
				pCur->day.eTime[ph] = eTime;

				//处理三相恢复
				if ((pCur->day.flag & phFlag) == 0)//1010
				{
					pCur->day.flag &= ~BIT0;
					pCur->day.accTime[0] += (uint32)(eTime - pCur->day.sTime[0]);
					pCur->day.eTime[0] = eTime;
				}
			}

			if((saveType == 0)||(saveType == 2))
			{
				if(pCur->mon.flag & (1<<ph))
					pCur->mon.accTime[ph] += (uint32)(eTime - pCur->mon.sTime[ph]);
			}
			if(saveType == 0)
			{
				pCur->mon.flag &= ~(1<<ph);
				pCur->mon.eTime[ph] = eTime;

				//处理三相恢复
				if ((pCur->mon.flag & phFlag) == 0)
				{
					pCur->mon.flag &= ~BIT0;
					pCur->mon.accTime[0] += (uint32)(eTime - pCur->mon.sTime[0]);
					pCur->mon.eTime[0] = eTime;
				}
			}
			if(((pCur->day.flag == 0)&&(saveType == 0))
				||((saveType == 1)&&(pCur->day.flag)))
				flag|=BIT0;
			if(((pCur->mon.flag == 0)&&(saveType == 0))
				||((saveType == 2)&&(pCur->mon.flag)))
				flag|=BIT1;
			Get_Data_From_JC_Dbase(JC_DBASE_ENERGY_ACTIVE_POS_T_DLONGx5, (void*)dlVal, NULL);
			value = (uint32)(dlVal[0] / (Eng_HFloat_Point / Eng_Normal_Point));
			if(flag&BIT0)
				pCur->day.accEnergy[0] += (uint32)(value - pCur->day.sEnergy[0]);
			if(flag&BIT1)
				pCur->mon.accEnergy[0] += (uint32)(value - pCur->mon.sEnergy[0]);
			
			Get_Data_From_JC_Dbase(JC_DBASE_ENERGY_ACTIVE_NEG_T_DLONGx5, (void*)dlVal, NULL);
			value = (uint32)(dlVal[0] / (Eng_HFloat_Point / Eng_Normal_Point));
			if(flag&BIT0)
				pCur->day.accEnergy[1] += (uint32)(value - pCur->day.sEnergy[1]);
			if(flag&BIT1)
				pCur->mon.accEnergy[1] += (uint32)(value - pCur->mon.sEnergy[1]);
			
			Get_Data_From_JC_Dbase(JC_DBASE_ENERGY_REACTIVE_COMB1_T_DLONGx5, (void*)dlVal, NULL);
			value = (uint32)(dlVal[0] / (Eng_HFloat_Point / Eng_Normal_Point));
			if(flag&BIT0)
				pCur->day.accEnergy[2] += (uint32)(value - pCur->day.sEnergy[2]);
			if(flag&BIT1)
				pCur->mon.accEnergy[2] += (uint32)(value - pCur->mon.sEnergy[2]);
			
			Get_Data_From_JC_Dbase(JC_DBASE_ENERGY_REACTIVE_COMB2_T_DLONGx5, (void*)dlVal, NULL);
			value = (uint32)(dlVal[0] / (Eng_HFloat_Point / Eng_Normal_Point));
			if(flag&BIT0)
				pCur->day.accEnergy[3] += (uint32)(value - pCur->day.sEnergy[3]);
			if(flag&BIT1)
				pCur->mon.accEnergy[3] += (uint32)(value - pCur->mon.sEnergy[3]);
			Trace("alm sl end ph %c ...",ph-1+'A');
		}
		break;
	}
}

static uint32 _get_maxTime(BOOL bDay,uint32 lastTime)
{
	uint32 value;
	if(bDay)
		return 1440;
	else
	{
		TTime tTime;
		
		Min2Time(lastTime,&tTime);
		if(tTime.Mon==12)
		{
			tTime.Mon = 1;
			tTime.wYear++;
		}
		else
			tTime.Mon++;
		tTime.Day = 1;
		tTime.Hour= 0;
		tTime.Min = 0;
		value = Time2Min(&tTime);
		value--;
		Min2Time(value,&tTime);
		return tTime.Day*1440;
	}
}

static void _almsta_fresh(uint8 type,uint32 saveTime,uint8 saveType)
{
	uint8 i;

	switch(type)
	{
	case ALMSTAT_LOSSPH:
		{
			for(i=0;i<4;i++)
				almsta_end(type,i,saveTime,saveType);
		}
		break;
	case ALMSTAT_LOSSVAL:
		{
			for(i=0;i<4;i++)
				almsta_end(type,i,saveTime,saveType);
		}
		break;
	case ALMSTAT_LOSSCUR:
		{	
			for(i=0;i<4;i++)
				almsta_end(type,i,saveTime,saveType);
		}
		break;
	}
}


static void _almsta_save_ph(BOOL bDay,uint32 saveTime)
{
	TLossPh *pPh = (TLossPh *)hGetAlmInfo(ALMSTAT_LOSSPH);
	TLossPhInfo *pInfo;
	uint32 value;
	uint8 buf[128]={0};
	uint8 len=0,i;
	uint8 saveType = 1;
	
	if(NULL == pPh)
		return;
	if(bDay)
		pInfo = &pPh->day;
	else
		pInfo = &pPh->mon;
	if(!bDay)
		saveType = 2;
	_almsta_fresh(ALMSTAT_LOSSPH,saveTime*60,saveType);

	buf[len++] = dt_structure;
	buf[len++] = 16;

	//次数
	for(i=0;i<4;i++)
	{
		buf[len++] = dt_double_long_unsigned;
		len += gdw698Buf_double_long_unsigned(&buf[len], &pInfo->count[i], TD21);
	}

	//时间
	for(i=0;i<4;i++)
	{
		buf[len++] = dt_double_long_unsigned;
		value = min(pInfo->accTime[i],_get_maxTime(bDay,saveTime)*60);
		len += gdw698Buf_double_long_unsigned(&buf[len], &value, TD21);
	}
	//最近一次断相起始时刻
	for(i=0;i<4;i++)
	{
		buf[len++] = dt_double_long_unsigned;
		len += gdw698Buf_double_long_unsigned(&buf[len], &pInfo->sTime[i], TD21);
	}

	//最近一次断相结束时刻
	for(i=0;i<4;i++)
	{
		buf[len++] = dt_double_long_unsigned;
		len += gdw698Buf_double_long_unsigned(&buf[len], &pInfo->eTime[i], TD21);
	}
	if(bDay)
		WriteRecordData(0, 0xE1008040, saveTime, buf, len);
	else
		WriteRecordData(0, 0xE100C040, saveTime, buf, len);
}

static void _almsta_reset_ph(BOOL bDay)
{
	TLossPh *pPh = (TLossPh *)hGetAlmInfo(ALMSTAT_LOSSPH);
	TLossPhInfo *pInfo;
	uint32 nowTime = GetSec();
	uint8 i;

	if(NULL == pPh)
		return;
	if(bDay)
		pInfo = &pPh->day;
	else
		pInfo = &pPh->mon;
	if(pInfo->flag)
	{
		memset(pInfo->accTime,0,sizeof(pInfo->accTime));
		for(i=0;i<4;i++)
		{
			if(pInfo->flag & (1<<i))
			{
				pInfo->sTime[i] = nowTime;
				pInfo->count[i] = 1;
			}
			else
			{
				pInfo->sTime[i] = 0;
				pInfo->count[i] = 0;
			}
		}
		memset(pInfo->eTime,0,sizeof(pInfo->eTime));
	}
	else
		memset(pInfo,0,sizeof(TLossPhInfo));
}

static void _almsta_save_vol(BOOL bDay,uint32 saveTime)
{
	TLossVal *pVol = (TLossVal *)hGetAlmInfo(ALMSTAT_LOSSVAL);
	TLossValInfo *pInfo;
	uint32 value;
	uint8 buf[128]={0};
	uint8 len=0,i,saveType=1;

	if(NULL == pVol)
		return;
	if(bDay)
		pInfo = &pVol->day;
	else
		pInfo = &pVol->mon;
	if(!bDay)
		saveType = 2;
	_almsta_fresh(ALMSTAT_LOSSVAL,saveTime*60,saveType);
	buf[len++] = dt_structure;
	buf[len++] = 12;

	for(i=0;i<4;i++)
	{
		buf[len++] = dt_double_long_unsigned;
		len += gdw698Buf_double_long_unsigned(&buf[len], &pInfo->count[i], TD21);
	}
	
	//时间
	for(i=0;i<4;i++)
	{
		buf[len++] = dt_double_long_unsigned;
		value = min(pInfo->accTime[i],_get_maxTime(bDay,saveTime)*60);
		len += gdw698Buf_double_long_unsigned(&buf[len], &value, TD21);
	}

	for(i=0;i<4;i++)
	{
		buf[len++] = dt_double_long_unsigned;
		len += gdw698Buf_double_long_unsigned(&buf[len], &pInfo->accEnergy[i], TD21);
	}
	if(bDay)
		WriteRecordData(0, 0xE1008041, saveTime, buf, len);
	else
		WriteRecordData(0, 0xE100C041, saveTime, buf, len);
}

static void _almsta_reset_vol(BOOL bDay)
{
	TLossVal *pVal = (TLossVal *)hGetAlmInfo(ALMSTAT_LOSSVAL);
	TLossValInfo *pInfo;
	uint32 nowTime = GetSec();
	uint8 i;
	
	if(NULL == pVal)
		return;
	if(bDay)
		pInfo = &pVal->day;
	else
		pInfo = &pVal->mon;
	if(pInfo->flag)
	{
		DLONG dlVal[OOP_FULL_RATES];

		memset(pInfo->accTime,0,sizeof(pInfo->accTime));
		memset(pInfo->accEnergy,0,sizeof(pInfo->accEnergy));
		for(i=0;i<4;i++)
		{
			if(pInfo->flag & (1<<i))
				pInfo->count[i] = 1;
			else
				pInfo->count[i] = 0;
		}
		memset(pInfo->eTime,0,sizeof(pInfo->eTime));
		for(i=0;i<4;i++)
			pInfo->sTime[i] = nowTime;
		Get_Data_From_JC_Dbase(JC_DBASE_ENERGY_ACTIVE_POS_T_DLONGx5, (void*)dlVal, NULL);
		pInfo->sEnergy[0] = (uint32)(dlVal[0] / (Eng_HFloat_Point / Eng_Normal_Point));
		Get_Data_From_JC_Dbase(JC_DBASE_ENERGY_ACTIVE_NEG_T_DLONGx5, (void*)dlVal, NULL);
		pInfo->sEnergy[1] = (uint32)(dlVal[0] / (Eng_HFloat_Point / Eng_Normal_Point));
		Get_Data_From_JC_Dbase(JC_DBASE_ENERGY_REACTIVE_COMB1_T_DLONGx5, (void*)dlVal, NULL);
		pInfo->sEnergy[2] = (uint32)(dlVal[0] / (Eng_HFloat_Point / Eng_Normal_Point));
		Get_Data_From_JC_Dbase(JC_DBASE_ENERGY_REACTIVE_COMB2_T_DLONGx5, (void*)dlVal, NULL);
		pInfo->sEnergy[3] = (uint32)(dlVal[0] / (Eng_HFloat_Point / Eng_Normal_Point));
	}
	else
		memset(pInfo,0,sizeof(TLossValInfo));
}

static void _almsta_save_cur(BOOL bDay,uint32 saveTime)
{
	TLossCur *pCur = (TLossCur *)hGetAlmInfo(ALMSTAT_LOSSCUR);
	TLossCurInfo *pInfo;
	uint32 value;
	uint8 buf[128]={0};
	uint8 len=0,i,saveType=1;
	
	if(NULL == pCur)
		return;
	if(bDay)
		pInfo = &pCur->day;
	else
		pInfo = &pCur->mon;
	if(!bDay)
		saveType = 2;
	_almsta_fresh(ALMSTAT_LOSSCUR,saveTime*60,saveType);
	buf[len++] = dt_structure;
	buf[len++] = 12;
	
	for(i=0;i<4;i++)
	{
		buf[len++] = dt_double_long_unsigned;
		len += gdw698Buf_double_long_unsigned(&buf[len], &pInfo->count[i], TD21);
	}
	
	//时间
	for(i=0;i<4;i++)
	{
		buf[len++] = dt_double_long_unsigned;
		value = min(pInfo->accTime[i],_get_maxTime(bDay,saveTime)*60);
		len += gdw698Buf_double_long_unsigned(&buf[len], &value, TD21);
	}
	
	for(i=0;i<4;i++)
	{
		buf[len++] = dt_double_long_unsigned;
		len += gdw698Buf_double_long_unsigned(&buf[len], &pInfo->accEnergy[i], TD21);
	}
	if(bDay)
		WriteRecordData(0, 0xE1008042, saveTime, buf, len);
	else
		WriteRecordData(0, 0xE100C042, saveTime, buf, len);
}

static void _almsta_reset_cur(BOOL bDay)
{
	TLossCur *pVal = (TLossCur *)hGetAlmInfo(ALMSTAT_LOSSCUR);
	TLossCurInfo *pInfo;
	uint32 nowTime = GetSec();
	uint8 i;
	
	if(NULL == pVal)
		return;
	if(bDay)
		pInfo = &pVal->day;
	else
		pInfo = &pVal->mon;
	if(pInfo->flag)
	{
		DLONG dlVal[OOP_FULL_RATES];
		
		memset(pInfo->accTime,0,sizeof(pInfo->accTime));
		memset(pInfo->accEnergy,0,sizeof(pInfo->accEnergy));
		for(i=0;i<4;i++)
		{
			if(pInfo->flag & (1<<i))
				pInfo->count[i] = 1;
			else
				pInfo->count[i] = 0;
		}
		memset(pInfo->eTime,0,sizeof(pInfo->eTime));
		for(i=0;i<4;i++)
			pInfo->sTime[i] = nowTime;
		Get_Data_From_JC_Dbase(JC_DBASE_ENERGY_ACTIVE_POS_T_DLONGx5, (void*)dlVal, NULL);
		pInfo->sEnergy[0] = (uint32)(dlVal[0] / (Eng_HFloat_Point / Eng_Normal_Point));
		Get_Data_From_JC_Dbase(JC_DBASE_ENERGY_ACTIVE_NEG_T_DLONGx5, (void*)dlVal, NULL);
		pInfo->sEnergy[1] = (uint32)(dlVal[0] / (Eng_HFloat_Point / Eng_Normal_Point));
		Get_Data_From_JC_Dbase(JC_DBASE_ENERGY_REACTIVE_COMB1_T_DLONGx5, (void*)dlVal, NULL);
		pInfo->sEnergy[2] = (uint32)(dlVal[0] / (Eng_HFloat_Point / Eng_Normal_Point));
		Get_Data_From_JC_Dbase(JC_DBASE_ENERGY_REACTIVE_COMB2_T_DLONGx5, (void*)dlVal, NULL);
		pInfo->sEnergy[3] = (uint32)(dlVal[0] / (Eng_HFloat_Point / Eng_Normal_Point));
	}
	else
		memset(pInfo,0,sizeof(TLossValInfo));
}


//日数据
static void _almsta_day(uint32 saveTime)
{
	_almsta_save_ph(TRUE,saveTime);
	_almsta_save_vol(TRUE,saveTime);
	_almsta_save_cur(TRUE,saveTime);

	_almsta_reset_ph(TRUE);
	_almsta_reset_vol(TRUE);
	_almsta_reset_cur(TRUE);
	Trace("_almsta_day......");
}

//月数据
static void _almsta_mon(uint32 saveTime)
{
	_almsta_save_ph(FALSE,saveTime);
	_almsta_save_vol(FALSE,saveTime);
	_almsta_save_cur(FALSE,saveTime);

	_almsta_reset_ph(FALSE);
	_almsta_reset_vol(FALSE);
	_almsta_reset_cur(FALSE);
	Trace("_almsta_mon......");
}

//周期调度任务
void Task_almStat(uint32 sec_now)
{
    TAlmSta *pAlm = pGetAlmSta();
	TTime tTime;
	uint32 nowTime;

	GetTime(&tTime);
	nowTime = Time2Min(&tTime)/1440*1440;
	if(pAlm->lastDayTime == 0)
		pAlm->lastDayTime = nowTime;
	if(nowTime != pAlm->lastDayTime)
	{
		_almsta_day((uint32)(pAlm->lastDayTime+1440));
		pAlm->lastDayTime = nowTime;
	}

	nowTime = (uint32)(tTime.wYear*12+tTime.Mon-1);
	if(pAlm->lastMonTime == 0)
		pAlm->lastMonTime = nowTime;
	if(pAlm->lastMonTime != nowTime)
	{
		tTime.wYear = pAlm->lastMonTime/12;
		tTime.Mon=pAlm->lastMonTime%12+1;
		tTime.Day = 1;
		tTime.Hour = 0;
		tTime.Min = 0;
		tTime.Sec = 0;
		tTime.Mon++;

		if(tTime.Mon>12)
		{
			tTime.wYear++;
			tTime.Mon = 1;
		}
		_almsta_mon(Time2Min(&tTime));
		pAlm->lastMonTime = nowTime;
	}
}


