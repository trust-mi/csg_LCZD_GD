///////////////////////////////////////////////////////////////
//	文 件 名 :JcQualityStat.c
//	文件功能 :电能质量统计
//	作    者 :张顺
//	创建时间 :2025年12月10日
//	项目名称 :Apps
//	操作系统 : 
//	备    注 :
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_jc.h"
#include "alarm.h"
#include "SdataCenter.h"
static const char *QualityStatFile = FOLDER_DATA_PATH"MyQualityStat.dat";
static tQUALITYSTAT MyQualityStat;

/* 加载默认电能质量统计参数 */
void Load_Default_Quality_Para(TMeterPara *pPara)
{
	pPara->VolDownPara.Value = (uint16)(0.9f * 10000);
	pPara->VolDownPara.Dealy = 10;

	pPara->VolUpPara.Value = (uint16)(1.4f * 10000);
	pPara->VolUpPara.Dealy = 10;

	pPara->VolBreakPara.Value = (uint16)(0.1f * 10000);
	pPara->VolBreakPara.Dealy = 10;

	pPara->VolLagPara.Value = (uint16)(0.02f * 10000);
	pPara->VolLagPara.Dealy = 10;

	pPara->FaultRecPara.DealyTime = 10;
	pPara->FaultRecPara.OccWaveTime = 5;
	pPara->FaultRecPara.RecWaveTime = 5;
	pPara->FaultRecPara.OccValidTime = 5;
	pPara->FaultRecPara.RecValidTime = 5;
}

static void SaveQualityStat(uint32 dwSaveTime,uint32 dwOAD)
{
	uint8 byI;
	uint16 wLen;
	uint32 dwMin;
	uint32 dwNum;
	TTime tTime;
	uint8 *pBuf;
	tQUALITYSTATINFO *pStat;

	pBuf = MemAlloc(128);
	if (pBuf)
	{
		Sec2Time(dwSaveTime,&tTime);
		dwMin = Time2Min(&tTime);

		for (byI=PH_A;byI<PH_NUM;byI++)															//电压暂升
		{			
			if (HIWORD(dwOAD) == 0x5004)
				pStat = &MyQualityStat.tVolUpDayStat[byI];
			else if (HIWORD(dwOAD) == 0x5006)
				pStat = &MyQualityStat.tVolUpMonStat[byI];
			else
				pStat = NULL;
			
			if (pStat)
			{
				wLen = 0;
				pBuf[wLen ++] = dt_structure;
				
				dwNum = 4;
				wLen += gdw698Buf_Num(&pBuf[wLen],&dwNum,TD21);
				
				pBuf[wLen ++] = dt_double_long_unsigned;
				wLen += gdw698Buf_double_long_unsigned(&pBuf[wLen],&pStat->Freq,TD21);			//频次

				pBuf[wLen ++] = dt_long_unsigned;
				wLen += gdw698Buf_long_unsigned(&pBuf[wLen],&pStat->maxDuration,TD21);			//持续时间最大值

				pBuf[wLen ++] = dt_long_unsigned;
				wLen += gdw698Buf_long_unsigned(&pBuf[wLen],&pStat->minDuration,TD21);			//持续时间最小值

				pBuf[wLen ++] = dt_long_unsigned;
				wLen += gdw698Buf_long_unsigned(&pBuf[wLen],&pStat->maxValue,TD21);				//电压最大值	
				
				if (wLen)
				{
					if (HIWORD(dwOAD) == 0x5004)
						WriteRecordData(0,(uint32)(0xE1008072+byI),dwMin,pBuf,wLen);
					else if (HIWORD(dwOAD) == 0x5006)
						WriteRecordData(0,(uint32)(0xE100C072+byI),dwMin,pBuf,wLen);
				}
			}
		}

		for (byI=PH_A;byI<PH_NUM;byI++)															//电压暂降
		{			
			if (HIWORD(dwOAD) == 0x5004)
				pStat = &MyQualityStat.tVolDownDayStat[byI];
			else if (HIWORD(dwOAD) == 0x5006)
				pStat = &MyQualityStat.tVolDownMonStat[byI];
			else
				pStat = NULL;
			
			if (pStat)
			{
				wLen = 0;
				pBuf[wLen ++] = dt_structure;
				
				dwNum = 4;
				wLen += gdw698Buf_Num(&pBuf[wLen],&dwNum,TD21);
				
				pBuf[wLen ++] = dt_double_long_unsigned;
				wLen += gdw698Buf_double_long_unsigned(&pBuf[wLen],&pStat->Freq,TD21);			//频次

				pBuf[wLen ++] = dt_long_unsigned;
				wLen += gdw698Buf_long_unsigned(&pBuf[wLen],&pStat->maxDuration,TD21);			//持续时间最大值

				pBuf[wLen ++] = dt_long_unsigned;
				wLen += gdw698Buf_long_unsigned(&pBuf[wLen],&pStat->minDuration,TD21);			//持续时间最小值

				pBuf[wLen ++] = dt_long_unsigned;
				wLen += gdw698Buf_long_unsigned(&pBuf[wLen],&pStat->maxValue,TD21);				//电压最大值	
				
				if (wLen)
				{
					if (HIWORD(dwOAD) == 0x5004)
						WriteRecordData(0,(uint32)(0xE1008075+byI),dwMin,pBuf,wLen);
					else if (HIWORD(dwOAD) == 0x5006)
						WriteRecordData(0,(uint32)(0xE100C075+byI),dwMin,pBuf,wLen);
				}
			}
		}

		for (byI=PH_A;byI<PH_NUM;byI++)															//电压中断
		{			
			if (HIWORD(dwOAD) == 0x5004)
				pStat = &MyQualityStat.tVolBreakDayStat[byI];
			else if (HIWORD(dwOAD) == 0x5006)
				pStat = &MyQualityStat.tVolBreakMonStat[byI];
			else
				pStat = NULL;
			
			if (pStat)
			{
				wLen = 0;
				pBuf[wLen ++] = dt_structure;
				
				dwNum = 4;
				wLen += gdw698Buf_Num(&pBuf[wLen],&dwNum,TD21);
				
				pBuf[wLen ++] = dt_double_long_unsigned;
				wLen += gdw698Buf_double_long_unsigned(&pBuf[wLen],&pStat->Freq,TD21);			//频次

				pBuf[wLen ++] = dt_long_unsigned;
				wLen += gdw698Buf_long_unsigned(&pBuf[wLen],&pStat->maxDuration,TD21);			//持续时间最大值

				pBuf[wLen ++] = dt_long_unsigned;
				wLen += gdw698Buf_long_unsigned(&pBuf[wLen],&pStat->minDuration,TD21);			//持续时间最小值

				pBuf[wLen ++] = dt_long_unsigned;
				wLen += gdw698Buf_long_unsigned(&pBuf[wLen],&pStat->maxValue,TD21);				//电压最大值	
				
				if (wLen)
				{
					if (HIWORD(dwOAD) == 0x5004)
						WriteRecordData(0,(uint32)(0xE1008078+byI),dwMin,pBuf,wLen);
					else if (HIWORD(dwOAD) == 0x5006)
						WriteRecordData(0,(uint32)(0xE100C078+byI),dwMin,pBuf,wLen);
				}
			}
		}
		MemFree(pBuf);
	}
}

static void _Task_QualityStat(uint32 sec_now,BOOL bRecMM)
{
uint8 Ph;
uint8 Num;
uint32 dwTmp;
TTime tNowTime;
TTime tTime;
tQUALITYSTATINFO *pDayStat;
tQUALITYSTATINFO *pMonStat;
TQualityEve *pQualityEve;
TQuality *pQuality;
	
	if (MyQualityStat.dwLastSaveTime == 0)
		MyQualityStat.dwLastSaveTime = (uint32)(sec_now/86400*86400);
	else if (MyQualityStat.dwLastSaveTime > sec_now)
	{
		for (Ph=PH_A;Ph<PH_NUM;Ph++)
		{
			memset(&MyQualityStat.tVolUpDayStat[Ph],0,sizeof(tQUALITYSTATINFO));
			memset(&MyQualityStat.tVolDownDayStat[Ph],0,sizeof(tQUALITYSTATINFO));
			memset(&MyQualityStat.tVolBreakDayStat[Ph],0,sizeof(tQUALITYSTATINFO));
		}
		
		Sec2Time(sec_now,&tNowTime);
		Sec2Time(MyQualityStat.dwLastSaveTime,&tTime);
		if ((tNowTime.wYear!=tTime.wYear) || (tNowTime.Mon!=tTime.Mon))
		{			
			for (Ph=PH_A;Ph<PH_NUM;Ph++)
			{				
				memset(&MyQualityStat.tVolUpMonStat[Ph],0,sizeof(tQUALITYSTATINFO));
				memset(&MyQualityStat.tVolDownMonStat[Ph],0,sizeof(tQUALITYSTATINFO));
				memset(&MyQualityStat.tVolBreakMonStat[Ph],0,sizeof(tQUALITYSTATINFO));
			}	
		}
		
		MyQualityStat.dwLastSaveTime = (uint32)(sec_now/86400*86400);
	}

	dwTmp = (uint32)(sec_now-MyQualityStat.dwLastSaveTime);
	if(dwTmp >= 86400)
	{
		SaveQualityStat(sec_now,0x50040200);
		
		for (Ph=PH_A;Ph<PH_NUM;Ph++)
		{
			memset(&MyQualityStat.tVolUpDayStat[Ph],0,sizeof(tQUALITYSTATINFO));
			memset(&MyQualityStat.tVolDownDayStat[Ph],0,sizeof(tQUALITYSTATINFO));
			memset(&MyQualityStat.tVolBreakDayStat[Ph],0,sizeof(tQUALITYSTATINFO));
		}
		
		Sec2Time(sec_now,&tNowTime);
		Sec2Time(MyQualityStat.dwLastSaveTime,&tTime);
		if ((tNowTime.wYear!=tTime.wYear) || (tNowTime.Mon!=tTime.Mon))
		{
			if (tNowTime.Day == 1)
				SaveQualityStat(sec_now,0x50060200);
			
			for (Ph=PH_A;Ph<PH_NUM;Ph++)
			{				
				memset(&MyQualityStat.tVolUpMonStat[Ph],0,sizeof(tQUALITYSTATINFO));
				memset(&MyQualityStat.tVolDownMonStat[Ph],0,sizeof(tQUALITYSTATINFO));
				memset(&MyQualityStat.tVolBreakMonStat[Ph],0,sizeof(tQUALITYSTATINFO));
			}	
		}
		MyQualityStat.dwLastSaveTime = (uint32)(sec_now/86400*86400);
	}

	if(bRecMM)
	{
		pQuality = &gVars.Quality;
		if (pQuality->byWptr < pQuality->byRptr)
			Num = 0;
		else
			Num = (uint8)(pQuality->byWptr - pQuality->byRptr);

		if (Num == 0)
			memset(pQuality,0,sizeof(TQuality));
		else if (Num > ArraySize(pQuality->QualityEve))
			memset(pQuality,0,sizeof(TQuality));
		else
		{
			pQualityEve = &pQuality->QualityEve[pQuality->byRptr%ArraySize(pQuality->QualityEve)];
			if (HIWORD(pQualityEve->dwOAD) == OI_G_EVT_U_DOWN)
			{
				tCsgArd_43 tArd;

				tArd.Durationpe = pQualityEve->wDuration;
				tArd.Vol = pQualityEve->wValue;
				tArd.Back = pQualityEve->wBack;
				tArd.Type = 0x01;
				memcpy(&tArd.OccData,&pQualityEve->OccData,sizeof(tArd.OccData));
				memcpy(&tArd.RecData,&pQualityEve->RecData,sizeof(tArd.RecData));
				memcpy(tArd.OccWave,pQualityEve->OccWave,sizeof(tArd.OccWave));
				memcpy(tArd.RecWave,pQualityEve->RecWave,sizeof(tArd.RecWave));
				
				WriteQualityAlarm(pQualityEve->nTimeMs,(uint32)(0xE2000085+pQualityEve->byPh),0x5A,&tArd);
				
				if (pQualityEve->wDuration >= 0xEE60)
				{
					pDayStat = NULL;
					pMonStat = NULL;					
				}
				else
				{
					pDayStat = &MyQualityStat.tVolDownDayStat[pQualityEve->byPh];
					pMonStat = &MyQualityStat.tVolDownMonStat[pQualityEve->byPh];					
				}
			}
			else if (HIWORD(pQualityEve->dwOAD) == OI_G_EVT_U_UP)
			{
				tCsgArd_20 tArd;

				tArd.Durationpe = pQualityEve->wDuration;
				tArd.Type = 0x02;
				tArd.Vol = pQualityEve->wValue;

				WriteQualityAlarm(pQualityEve->nTimeMs,(uint32)(0xE2000081+pQualityEve->byPh),0x5A,&tArd);

				if (pQualityEve->wDuration >= 0xEE60)
				{
					pDayStat = NULL;
					pMonStat = NULL;					
				}
				else
				{
					pDayStat = &MyQualityStat.tVolUpDayStat[pQualityEve->byPh];
					pMonStat = &MyQualityStat.tVolUpMonStat[pQualityEve->byPh];
				}
			}
			else if (HIWORD(pQualityEve->dwOAD) == OI_G_EVT_U_BREAK)
			{
				tCsgArd_20 tArd;

				tArd.Durationpe = pQualityEve->wDuration;
				tArd.Type = 0x03;
				tArd.Vol = pQualityEve->wValue;
				WriteQualityAlarm(pQualityEve->nTimeMs,(uint32)(0xE2000081+pQualityEve->byPh),0x5A,&tArd);

				if (pQualityEve->wDuration >= 0xEE60)
				{
					pDayStat = NULL;
					pMonStat = NULL;					
				}
				else
				{
					pDayStat = &MyQualityStat.tVolBreakDayStat[pQualityEve->byPh];
					pMonStat = &MyQualityStat.tVolBreakMonStat[pQualityEve->byPh];
				}
			}
			else
			{
				pDayStat = NULL;
				pMonStat = NULL;
			}

			if (pDayStat)
			{
				pDayStat->Freq += 1;
				if ((pQualityEve->wDuration>pDayStat->maxDuration) || (pDayStat->maxDurationTime==0))
				{
					pDayStat->maxDuration = pQualityEve->wDuration;
					pDayStat->maxDurationTime = sec_now;
				}

				if ((pQualityEve->wDuration<pDayStat->minDuration) || (pDayStat->minDurationTime==0))
				{
					pDayStat->minDuration = pQualityEve->wDuration;
					pDayStat->minDurationTime = sec_now;
				}

				if ((pQualityEve->wValue>pDayStat->maxValue) || (pDayStat->maxValueTime==0))
				{
					pDayStat->maxValue = pQualityEve->wValue;
					pDayStat->maxValueTime = sec_now;
				}
			}

			if (pMonStat)
			{
				pMonStat->Freq += 1;
				if ((pQualityEve->wDuration>pMonStat->maxDuration) || (pMonStat->maxDurationTime==0))
				{
					pMonStat->maxDuration = pQualityEve->wDuration;
					pMonStat->maxDurationTime = sec_now;
				}

				if ((pQualityEve->wDuration<pMonStat->minDuration) || (pMonStat->minDurationTime==0))
				{
					pMonStat->minDuration = pQualityEve->wDuration;
					pMonStat->minDurationTime = sec_now;
				}

				if ((pQualityEve->wValue>pMonStat->maxValue) || (pMonStat->maxValueTime==0))
				{
					pMonStat->maxValue = pQualityEve->wValue;
					pMonStat->maxValueTime = sec_now;
				}
			}
			pQuality->byRptr ++;
		}			
	}
}

/*
	电能质量统计任务(秒任务)
*/
void Task_QualityStat(uint32 sec_now)
{
	_Task_QualityStat(sec_now,TRUE);
}

void ResetQualityStat(void)
{
	uint8 Ph;

	for (Ph=PH_A;Ph<PH_NUM;Ph++)
	{
		memset(&MyQualityStat.tVolUpDayStat[Ph],0,sizeof(tQUALITYSTATINFO));
		memset(&MyQualityStat.tVolDownDayStat[Ph],0,sizeof(tQUALITYSTATINFO));
		memset(&MyQualityStat.tVolBreakDayStat[Ph],0,sizeof(tQUALITYSTATINFO));

		memset(&MyQualityStat.tVolUpMonStat[Ph],0,sizeof(tQUALITYSTATINFO));
		memset(&MyQualityStat.tVolDownMonStat[Ph],0,sizeof(tQUALITYSTATINFO));
		memset(&MyQualityStat.tVolBreakMonStat[Ph],0,sizeof(tQUALITYSTATINFO));
	}
}

void Hook_Save_Quality_Stat_Dat(void)
{
	Safe_Write_Stat_Dat_To_FS(QualityStatFile, (uint8 *)&MyQualityStat, sizeof(tQUALITYSTAT));
}

void PowerUp_Quality_Stat_Dat(void)
{
	if(Safe_Read_Stat_Dat_From_FS(QualityStatFile, (uint8 *)&MyQualityStat, sizeof(tQUALITYSTAT)) == FALSE)
	{
		memset(&MyQualityStat, 0x00, sizeof(tQUALITYSTAT));
		Trace("Read File %s Fail",QualityStatFile);
	}
}