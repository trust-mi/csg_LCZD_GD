///////////////////////////////////////////////////////////////
//	文 件 名 :JcVolFluctuat.c
//	文件功能 :电压波动计算与统计
//	作    者 :张顺
//	创建时间 :2025年10月12日
//	项目名称 :Apps
//	操作系统 : 
//	备    注 :
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_jc.h"
static const char *VolFlucStatFile = FOLDER_DATA_PATH"MyVolFlucStat.dat";
static tVOLFLUCTSTAT MyVolFlucStat;
static uint16 wStatVal[PH_NUM][MAX_ARRAY_NUM];

static void InitStatVal(void)
{
	uint8 byI;
	uint8 byJ;
	for (byI=0;byI<PH_NUM;byI++)
	{
		for (byJ=0;byJ<MAX_ARRAY_NUM;byJ++)
		{
			wStatVal[byI][byJ] = 0;
		}
	}
}

static void UpDateStatVal(uint8 byPh,uint16 wVal)
{
	uint8 byI;
	uint16 *pVal;

	pVal = wStatVal[byPh];
	for (byI=0;byI<MAX_ARRAY_NUM;byI++)
	{
		if (pVal[byI] == 0)
			break;
	}
	if (byI < MAX_ARRAY_NUM)
		pVal[byI] = wVal;
	else
	{
		for (byI=0;byI<(uint8)(MAX_ARRAY_NUM-1);byI++)
		{
			pVal[byI] = pVal[byI+1];
		}
		pVal[byI] = wVal;
	}	
}

static void GetMxxStatVal(uint8 byPh,uint16 *pMax,uint16 *pMin)
{
	uint8 byI;
	uint16 wMin;
	uint16 wMax;
	uint16 *pVal;

	pVal = wStatVal[byPh];
	for (byI=0;byI<MAX_ARRAY_NUM;byI++)
	{
		if (pVal[byI] == 0)
			break;
	}
	if (byI < MAX_ARRAY_NUM)
	{
		wMax = 0;
		wMin = 0;
	}
	else
	{
		for (byI=0;byI<MAX_ARRAY_NUM;byI++)
		{
			if (byI)
			{
				if (pVal[byI] > wMax)
					wMax = pVal[byI];
				
				if (pVal[byI] < wMin)
					wMin = pVal[byI];
			}
			else
			{
				wMax = pVal[byI];
				wMin = pVal[byI];
			}
		}		
	}
	*pMax = wMax;
	*pMin = wMin;
}

static void _Task_VolFluctuat(uint32 sec_now,BOOL bRecMM)
{
TMeterPara *pPara=pGetPara();
tVOLFLUCTUAT *pVolFluctat;
tVOLFLUCTUATMM *pVolFluctuatDay;
tVOLFLUCTUATMM *pVolFluctuatMon;
uint16 Vol[PH_NUM];
uint16 wTmp;
uint8 byChange;
uint8 byPh;
uint32 dwTmp;
DLONG nTmp;
BOOL bRc;
BOOL bStat;
TTime tNowTime;
TTime tTime;
	
	if (MyVolFlucStat.dwLastSaveTime == 0)
		MyVolFlucStat.dwLastSaveTime = (uint32)(sec_now/86400*86400);
	else if (MyVolFlucStat.dwLastSaveTime > sec_now)
	{		
		MyVolFlucStat.byInit = 0;
		
		for (byPh=0;byPh<PH_NUM;byPh++)
		{
			memset(&MyVolFlucStat.tVolFluctuat[byPh],0,sizeof(tVOLFLUCTUAT));
			Set_Data_To_JC_Dbase((uint8)(JC_DBASE_VOL_A_FLUC_tVOLFLUCTUATx1+byPh), (void *)&MyVolFlucStat.tVolFluctuat[byPh], sizeof(tVOLFLUCTUAT));
		}
		
		for (byPh=0;byPh<PH_NUM;byPh++)
		{
			MyVolFlucStat.wDayStatCnt[byPh] = 0;
			memset(&MyVolFlucStat.tVolFluctuatDay[byPh],0,sizeof(tVOLFLUCTUATMM));
			Set_Data_To_JC_Dbase((uint8)(JC_DBASE_VOL_A_FLUC_DAY_tVOLFLUCTUATMMx1+byPh), (void *)&MyVolFlucStat.tVolFluctuatDay[byPh], sizeof(tVOLFLUCTUATMM));
		}
		
		Sec2Time(sec_now,&tNowTime);
		Sec2Time(MyVolFlucStat.dwLastSaveTime,&tTime);
		if ((tNowTime.wYear!=tTime.wYear) || (tNowTime.Mon!=tTime.Mon))
		{
			for (byPh=0;byPh<PH_NUM;byPh++)
			{
				MyVolFlucStat.wMonStatCnt[byPh] = 0;
				memset(&MyVolFlucStat.tVolFluctuatMon[byPh],0,sizeof(tVOLFLUCTUATMM));
				Set_Data_To_JC_Dbase((uint8)(JC_DBASE_VOL_A_FLUC_MON_tVOLFLUCTUATMMx1+byPh), (void *)&MyVolFlucStat.tVolFluctuatMon[byPh], sizeof(tVOLFLUCTUATMM));
			}
		}
		
		MyVolFlucStat.dwLastSaveTime = (uint32)(sec_now/86400*86400);
	}

	dwTmp = (uint32)(sec_now-MyVolFlucStat.dwLastSaveTime);
	if(dwTmp >= 86400)
	{
		SaveVolFluctuat(sec_now,0x50040200);
		
		MyVolFlucStat.byInit = 0;
		
		for (byPh=0;byPh<PH_NUM;byPh++)
		{
			memset(&MyVolFlucStat.tVolFluctuat[byPh],0,sizeof(tVOLFLUCTUAT));
			Set_Data_To_JC_Dbase((uint8)(JC_DBASE_VOL_A_FLUC_tVOLFLUCTUATx1+byPh), (void *)&MyVolFlucStat.tVolFluctuat[byPh], sizeof(tVOLFLUCTUAT));
		}

		for (byPh=0;byPh<PH_NUM;byPh++)
		{
			MyVolFlucStat.wDayStatCnt[byPh] = 0;
			memset(&MyVolFlucStat.tVolFluctuatDay[byPh],0,sizeof(tVOLFLUCTUATMM));
			Set_Data_To_JC_Dbase((uint8)(JC_DBASE_VOL_A_FLUC_DAY_tVOLFLUCTUATMMx1+byPh), (void *)&MyVolFlucStat.tVolFluctuatDay[byPh], sizeof(tVOLFLUCTUATMM));
		}
		
		Sec2Time(sec_now,&tNowTime);
		Sec2Time(MyVolFlucStat.dwLastSaveTime,&tTime);
		if ((tNowTime.wYear!=tTime.wYear) || (tNowTime.Mon!=tTime.Mon))
		{
			if (tNowTime.Day == 1)
				SaveVolFluctuat(sec_now,0x50060200);

			for (byPh=0;byPh<PH_NUM;byPh++)
			{
				MyVolFlucStat.wMonStatCnt[byPh] = 0;
				memset(&MyVolFlucStat.tVolFluctuatMon[byPh],0,sizeof(tVOLFLUCTUATMM));
				Set_Data_To_JC_Dbase((uint8)(JC_DBASE_VOL_A_FLUC_MON_tVOLFLUCTUATMMx1+byPh), (void *)&MyVolFlucStat.tVolFluctuatMon[byPh], sizeof(tVOLFLUCTUATMM));
			}
		}
		MyVolFlucStat.dwLastSaveTime = (uint32)(sec_now/86400*86400);
	}

	if(bRecMM)
	{
		if (MyVolFlucStat.byInit == 0x5A)
			bRc = FALSE;
		else
			bRc = TRUE;
		if (bRc)
		{
			InitStatVal();
			MyVolFlucStat.byInit = 0x5A;			
		}

		if (MyVolFlucStat.dwLastStatTime == 0)
			MyVolFlucStat.dwLastStatTime = (uint32)(sec_now/60*60);
		else if (MyVolFlucStat.dwLastStatTime > sec_now)
			MyVolFlucStat.dwLastStatTime = (uint32)(sec_now/60*60);

		if ((uint32)(sec_now-MyVolFlucStat.dwLastStatTime) >= 60)
		{
			MyVolFlucStat.dwLastStatTime = (uint32)(sec_now/60*60);
			bStat = TRUE;
		}
		else
			bStat = FALSE;
		
		Get_Data_From_JC_Dbase(JC_DBASE_MMXU_VOL_WORDx3, (void *)Vol, NULL);
		for(byPh=0;byPh<PH_NUM;byPh++)
		{
			if (Vol[byPh])
			{
				if (pPara->AcsPara.Un)
				{
					byChange = 0;
					if(byPh == 1)
					{
						if(pPara->stdVolt == 1000)
							continue;											//三相三线不统计B相
					}
					
					UpDateStatVal(byPh,Vol[byPh]);
					
					pVolFluctat = &MyVolFlucStat.tVolFluctuat[byPh];
					pVolFluctuatDay = &MyVolFlucStat.tVolFluctuatDay[byPh];
					pVolFluctuatMon = &MyVolFlucStat.tVolFluctuatMon[byPh];				
					
					GetMxxStatVal(byPh,&pVolFluctat->maxVal,&pVolFluctat->minVal);				
					if (pVolFluctat->minVal && pVolFluctat->maxVal)
					{
						wTmp = (uint16)(pVolFluctat->maxVal-pVolFluctat->minVal);				
						dwTmp = (uint32)(wTmp*1000000);
						pVolFluctat->Fluctuat = (uint32)(dwTmp/pPara->AcsPara.Un);
#if(MOS_MSVC)
						Trace("Ph[%u] Max:%u Min:%u Diff:%u Un:%u Fluctuat:%u",byPh,pVolFluctat->maxVal,pVolFluctat->minVal,wTmp,pGetPara()->AcsPara.Un,pVolFluctat->Fluctuat);
#endif
						if ((pVolFluctat->Fluctuat<pVolFluctuatDay->minVal) || (pVolFluctuatDay->minValTime==0))
						{
							pVolFluctuatDay->minVal = pVolFluctat->Fluctuat;
							pVolFluctuatDay->minValTime = sec_now;
							byChange |= BIT0;
						}
						
						if ((pVolFluctat->Fluctuat>pVolFluctuatDay->maxVal) || (pVolFluctuatDay->maxValTime==0))
						{
							pVolFluctuatDay->maxVal = pVolFluctat->Fluctuat;
							pVolFluctuatDay->maxValTime = sec_now;
							byChange |= BIT0;
						}
						
						pVolFluctuatDay->rateVal = (uint32)(pVolFluctat->Fluctuat*95/100);
#if(MOS_MSVC)
						Trace("Ph[%u] Day Max:%u Min:%u",byPh,pVolFluctuatDay->maxVal,pVolFluctuatDay->minVal);
#endif
						if ((pVolFluctat->Fluctuat<pVolFluctuatMon->minVal) || (pVolFluctuatMon->minValTime==0))
						{
							pVolFluctuatMon->minVal = pVolFluctat->Fluctuat;
							pVolFluctuatMon->minValTime = sec_now;
							byChange |= BIT1;
						}
						
						if ((pVolFluctat->Fluctuat>pVolFluctuatMon->maxVal) || (pVolFluctuatMon->maxValTime==0))
						{
							pVolFluctuatMon->maxVal = pVolFluctat->Fluctuat;
							pVolFluctuatMon->maxValTime = sec_now;
							byChange |= BIT1;
						}
						
						pVolFluctuatMon->rateVal = (uint32)(pVolFluctat->Fluctuat*95/100);
#if(MOS_MSVC)
						Trace("Ph[%u] Mon Max:%u Min:%u",byPh,pVolFluctuatMon->maxVal,pVolFluctuatMon->minVal);
#endif
						if (bStat)
						{
							nTmp = (DLONG)(pVolFluctuatDay->avgVal*MyVolFlucStat.wDayStatCnt[byPh]);
							nTmp += pVolFluctat->Fluctuat;
							MyVolFlucStat.wDayStatCnt[byPh] += 1;
							pVolFluctuatDay->avgVal = (uint32)(nTmp/MyVolFlucStat.wDayStatCnt[byPh]);
#if(MOS_MSVC)
							Trace("Ph[%u] Day:%u-%u-%u",byPh,pVolFluctat->Fluctuat,MyVolFlucStat.wDayStatCnt[byPh],pVolFluctuatDay->avgVal);
#endif						
							Set_Data_To_JC_Dbase((uint8)(JC_DBASE_VOL_A_FLUC_DAY_tVOLFLUCTUATMMx1+byPh), (void *)pVolFluctuatDay, sizeof(tVOLFLUCTUATMM));
							
							nTmp = (DLONG)(pVolFluctuatMon->avgVal*MyVolFlucStat.wMonStatCnt[byPh]);
							nTmp += pVolFluctat->Fluctuat;
							MyVolFlucStat.wMonStatCnt[byPh] += 1;
							pVolFluctuatMon->avgVal = (uint32)(nTmp/MyVolFlucStat.wMonStatCnt[byPh]);
#if(MOS_MSVC)
							Trace("Ph[%u] Mon:%u-%u-%u",byPh,pVolFluctat->Fluctuat,MyVolFlucStat.wMonStatCnt[byPh],pVolFluctuatMon->avgVal);
#endif
							Set_Data_To_JC_Dbase((uint8)(JC_DBASE_VOL_A_FLUC_MON_tVOLFLUCTUATMMx1+byPh), (void *)pVolFluctuatMon, sizeof(tVOLFLUCTUATMM));
						}
						Set_Data_To_JC_Dbase((uint8)(JC_DBASE_VOL_A_FLUC_tVOLFLUCTUATx1+byPh), (void *)pVolFluctat, sizeof(tVOLFLUCTUAT));
						
						if (byChange & BIT0)
							Set_Data_To_JC_Dbase((uint8)(JC_DBASE_VOL_A_FLUC_DAY_tVOLFLUCTUATMMx1+byPh), (void *)pVolFluctuatDay, sizeof(tVOLFLUCTUATMM));
						if (byChange & BIT1)
							Set_Data_To_JC_Dbase((uint8)(JC_DBASE_VOL_A_FLUC_MON_tVOLFLUCTUATMMx1+byPh), (void *)pVolFluctuatMon, sizeof(tVOLFLUCTUATMM));
					}					
				}		
			}
		}	
	}
}

/*
	电压波动计算与统计任务(秒任务)
*/
void Task_VolFluctuat(uint32 sec_now)
{
	_Task_VolFluctuat(sec_now,TRUE);
}

void ResetVolFluctuat(void)
{
	uint8 byPh;
	
	MyVolFlucStat.byInit = 0;

	InitStatVal();

	for (byPh=0;byPh<PH_NUM;byPh++)
	{
		memset(&MyVolFlucStat.tVolFluctuat[byPh],0,sizeof(tVOLFLUCTUAT));
		Set_Data_To_JC_Dbase((uint8)(JC_DBASE_VOL_A_FLUC_tVOLFLUCTUATx1+byPh), (void *)&MyVolFlucStat.tVolFluctuat[byPh], sizeof(tVOLFLUCTUAT));
	}
	
	for (byPh=0;byPh<PH_NUM;byPh++)
	{
		MyVolFlucStat.wDayStatCnt[byPh] = 0;
		memset(&MyVolFlucStat.tVolFluctuatDay[byPh],0,sizeof(tVOLFLUCTUATMM));
		Set_Data_To_JC_Dbase((uint8)(JC_DBASE_VOL_A_FLUC_DAY_tVOLFLUCTUATMMx1+byPh), (void *)&MyVolFlucStat.tVolFluctuatDay[byPh], sizeof(tVOLFLUCTUATMM));
	}

	for (byPh=0;byPh<PH_NUM;byPh++)
	{
		MyVolFlucStat.wMonStatCnt[byPh] = 0;
		memset(&MyVolFlucStat.tVolFluctuatMon[byPh],0,sizeof(tVOLFLUCTUATMM));
		Set_Data_To_JC_Dbase((uint8)(JC_DBASE_VOL_A_FLUC_MON_tVOLFLUCTUATMMx1+byPh), (void *)&MyVolFlucStat.tVolFluctuatMon[byPh], sizeof(tVOLFLUCTUATMM));
	}
}

void Hook_Save_Vol_Fluc_Stat_Dat(void)
{
	Safe_Write_Stat_Dat_To_FS(VolFlucStatFile, (uint8 *)&MyVolFlucStat, sizeof(tVOLFLUCTSTAT));
}

void PowerUp_Vol_Fluc_Stat_Dat(void)
{
	if(Safe_Read_Stat_Dat_From_FS(VolFlucStatFile, (uint8 *)&MyVolFlucStat, sizeof(tVOLFLUCTSTAT)) == FALSE)
	{
		memset(&MyVolFlucStat, 0x00, sizeof(tVOLFLUCTSTAT));
		Trace("Read File %s Fail",VolFlucStatFile);
	}
}