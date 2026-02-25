///////////////////////////////////////////////////////////////
//	文 件 名 :JcFlickStat.c
//	文件功能 :交采闪变越限统计
//	作    者 :张顺
//	创建时间 :2025年10月23日
//	项目名称 :Apps
//	操作系统 : 
//	备    注 :
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_jc.h"
#include "SdataCenter.h"
static const char *FlickStatFile = FOLDER_DATA_PATH"MyFlickStat.dat";
static tFLICKSTAT MyFlickStat;

/* 加载默认闪变越限参数 */
void Load_Default_Flick_Para(TMeterPara *pPara)
{
	pPara->FlickOverPara.UpLong = (uint32)(1.0f * 10000);
	pPara->FlickOverPara.UpShort = (uint32)(0.8f * 10000);
}

void Sync_dbCenter_Flick_Para_To_RAM(uint32 dwOad)
{
	uint8 Buf[512];
	TMeterPara *pPara = pGetPara();
	DBC_READDATA_RESP_T *pNormal;
	DBC_READDATA_T dbRd;
	uint16 wTmp;

	pNormal = (DBC_READDATA_RESP_T *)Buf;
	if ((dwOad == 0xE080020B) || (dwOad == 0))
	{
		SET_DBC_ReadData_T(&dbRd,0,0x04,0xE080020B);
		if (dataCenter_ReadNormalData(&dbRd,Buf,sizeof(Buf)))
		{		
			if (pNormal->dataitem.datalen)
			{
				wTmp = (uint16)((Bcd2Bin(pNormal->dataitem.databuf[0])+Bcd2Bin(pNormal->dataitem.databuf[1])*100));
				pPara->FlickOverPara.UpLong = (uint32)(wTmp*100);
			}
		}
	}

	if ((dwOad == 0xE080020C) || (dwOad == 0))
	{
		SET_DBC_ReadData_T(&dbRd,0,0x04,0xE080020C);
		if (dataCenter_ReadNormalData(&dbRd,Buf,sizeof(Buf)))
		{		
			if (pNormal->dataitem.datalen)
			{
				wTmp = (uint16)((Bcd2Bin(pNormal->dataitem.databuf[0])+Bcd2Bin(pNormal->dataitem.databuf[1])*100));
				pPara->FlickOverPara.UpShort = (uint32)(wTmp*100);
			}
		}
	}
}

static void SaveFlickStat(uint32 dwSaveTime,uint32 dwOAD)
{
	uint8 byI;
	uint16 wLen;
	uint16 wTmp;
	uint16 wPassRate;
	uint16 wOverRate;
	uint32 dwMin;
	uint32 dwNum;
	TTime tTime;
	uint8 *pBuf;
	tFLICKSTATINFO *pStat;

	pBuf = MemAlloc(128);
	if (pBuf)
	{
		Sec2Time(dwSaveTime,&tTime);
		dwMin = Time2Min(&tTime);

		for (byI=PH_A;byI<PH_NUM;byI++)
		{			
			if (HIWORD(dwOAD) == 0x5004)
				pStat = &MyFlickStat.tFlickDayStat[byI];
			else if (HIWORD(dwOAD) == 0x5006)
				pStat = &MyFlickStat.tFlickMonStat[byI];
			else
				pStat = NULL;
			
			if (pStat)
			{
				wLen = 0;
				pBuf[wLen ++] = dt_structure;
				
				dwNum = 10;
				wLen += gdw698Buf_Num(&pBuf[wLen],&dwNum,TD21);
				
				pBuf[wLen ++] = dt_long_unsigned;
				wLen += gdw698Buf_long_unsigned(&pBuf[wLen],&pStat->runMins,TD21);				//监测时间
				if (pStat->runMins)
				{
					wTmp = (uint16)(pStat->runMins-pStat->upMins);								//合格时间
					wPassRate = (uint16)((wTmp*10000)/pStat->runMins);
				}
				else
				{
					pStat->upMins = 0;
					wPassRate = 10000;
				}
				pBuf[wLen ++] = dt_long_unsigned;
				wLen += gdw698Buf_long_unsigned(&pBuf[wLen],&wPassRate,TD21);					//合格率
				
				wOverRate = (uint16)(10000-wPassRate);
				pBuf[wLen ++] = dt_long_unsigned;
				wLen += gdw698Buf_long_unsigned(&pBuf[wLen],&wOverRate,TD21);					//超上限率
				
				pBuf[wLen ++] = dt_long_unsigned;
				wLen += gdw698Buf_long_unsigned(&pBuf[wLen],&pStat->upMins,TD21);				//超上限时间
				
				pBuf[wLen ++] = dt_double_long_unsigned;
				wLen += gdw698Buf_double_long_unsigned(&pBuf[wLen],&pStat->maxVal,TD21);		//最高闪变
				
				pBuf[wLen ++] = dt_double_long_unsigned;
				wLen += gdw698Buf_double_long_unsigned(&pBuf[wLen],&pStat->maxValTime,TD21);	//最高闪变出现时间
				
				pBuf[wLen ++] = dt_double_long_unsigned;
				wLen += gdw698Buf_double_long_unsigned(&pBuf[wLen],&pStat->minVal,TD21);		//最低闪变
				
				pBuf[wLen ++] = dt_double_long_unsigned;
				wLen += gdw698Buf_double_long_unsigned(&pBuf[wLen],&pStat->minValTime,TD21);	//最低闪变出现时间

				pBuf[wLen ++] = dt_double_long_unsigned;
				wLen += gdw698Buf_double_long_unsigned(&pBuf[wLen],&pStat->avgVal,TD21);		//平均值

				pBuf[wLen ++] = dt_double_long_unsigned;
				wLen += gdw698Buf_double_long_unsigned(&pBuf[wLen],&pStat->avgVal,TD21);		//95%值
				
				if (wLen)
				{
					if (HIWORD(dwOAD) == 0x5004)
						WriteRecordData(0,(uint32)(0xE1008022+byI),dwMin,pBuf,wLen);
					else if (HIWORD(dwOAD) == 0x5006)
						WriteRecordData(0,(uint32)(0xE100C022+byI),dwMin,pBuf,wLen);
				}
			}
		}
		MemFree(pBuf);
	}
}

static void _Task_FlickStat(uint32 sec_now,BOOL bRecMM)
{
uint8 Ph;
uint32 Flick[PH_NUM];
uint32 dwTmp;
uint32 dwDiff;
uint32 dwMaxTime;
DLONG nTmp;
TTime tNowTime;
TTime tTime;
BOOL bRc;
tFLICKSTATINFO *pDayStat;
tFLICKSTATINFO *pMonStat;
uint16 *pDayCnt;
uint16 *pMonCnt;
	
	if (MyFlickStat.dwLastSaveTime == 0)
		MyFlickStat.dwLastSaveTime = (uint32)(sec_now/86400*86400);
	else if (MyFlickStat.dwLastSaveTime > sec_now)
	{
		for (Ph=PH_A;Ph<PH_NUM;Ph++)
		{
			MyFlickStat.wDayStaCnt[Ph] = 0;
			memset(&MyFlickStat.tFlickDayStat[Ph],0,sizeof(tFLICKSTATINFO));
		}
		
		Sec2Time(sec_now,&tNowTime);
		Sec2Time(MyFlickStat.dwLastSaveTime,&tTime);
		if ((tNowTime.wYear!=tTime.wYear) || (tNowTime.Mon!=tTime.Mon))
		{			
			for (Ph=PH_A;Ph<PH_NUM;Ph++)
			{				
				MyFlickStat.wMonStaCnt[Ph] = 0;
				memset(&MyFlickStat.tFlickMonStat[Ph],0,sizeof(tFLICKSTATINFO));
			}	
		}
		
		MyFlickStat.dwLastSaveTime = (uint32)(sec_now/86400*86400);
	}

	dwTmp = (uint32)(sec_now-MyFlickStat.dwLastSaveTime);
	if(dwTmp >= 86400)
	{
		SaveFlickStat(sec_now,0x50040200);

		for (Ph=PH_A;Ph<PH_NUM;Ph++)
		{
			MyFlickStat.wDayStaCnt[Ph] = 0;
			memset(&MyFlickStat.tFlickDayStat[Ph],0,sizeof(tFLICKSTATINFO));
		}

		Sec2Time(sec_now,&tNowTime);
		Sec2Time(MyFlickStat.dwLastSaveTime,&tTime);
		if ((tNowTime.wYear!=tTime.wYear) || (tNowTime.Mon!=tTime.Mon))
		{
			if (tNowTime.Day == 1)
				SaveFlickStat(sec_now,0x50060200);

			for (Ph=PH_A;Ph<PH_NUM;Ph++)
			{				
				MyFlickStat.wMonStaCnt[Ph] = 0;
				memset(&MyFlickStat.tFlickMonStat[Ph],0,sizeof(tFLICKSTATINFO));
			}	
		}
		MyFlickStat.dwLastSaveTime = (uint32)(sec_now/86400*86400);
	}

	if(bRecMM)
	{
		if (MyFlickStat.dwLastStatTime == 0)
			MyFlickStat.dwLastStatTime = (uint32)(sec_now/60*60);
		else if (MyFlickStat.dwLastStatTime > sec_now)
			MyFlickStat.dwLastStatTime = (uint32)(sec_now/60*60);

		dwDiff = (uint32)(sec_now-MyFlickStat.dwLastStatTime);
		if (dwDiff >= 60)
		{
			bRc = TRUE;
			MyFlickStat.dwLastStatTime = (uint32)(sec_now/60*60);			
			dwDiff /= 60;
		}
		else
			bRc = FALSE;

		Get_Data_From_JC_Dbase(JC_DBASE_FILCKER_SHORT,(void *)Flick,NULL);

		pDayCnt = MyFlickStat.wDayStaCnt;
		pMonCnt = MyFlickStat.wMonStaCnt;
		for (Ph=PH_A;Ph<PH_NUM;Ph++)
		{
			pDayStat = &MyFlickStat.tFlickDayStat[Ph];			
			if ((Flick[Ph]>pDayStat->maxVal) || (pDayStat->maxValTime==0))
			{
				pDayStat->maxVal = Flick[Ph];
				pDayStat->maxValTime = sec_now;
			}
			if ((Flick[Ph]<pDayStat->minVal) || (pDayStat->minValTime==0))
			{
				pDayStat->minVal = Flick[Ph];
				pDayStat->minValTime = sec_now;
			}
			pDayStat->rateVal = (uint32)(Flick[Ph]*95/100);
			if (bRc)
			{
				nTmp = (DLONG)(pDayStat->avgVal*pDayCnt[Ph]);
				nTmp += Flick[Ph];
				pDayCnt[Ph] += 1;
				pDayStat->avgVal = (uint32)(nTmp/pDayCnt[Ph]);

				pDayStat->runMins += dwDiff;
				if (pDayStat->runMins > 1440)
					pDayStat->runMins = 1440;

				if (Flick[Ph] > pGetPara()->FlickOverPara.UpShort)
					pDayStat->upMins += dwDiff;
				if (pDayStat->upMins > pDayStat->runMins)
					pDayStat->upMins = pDayStat->runMins;
#if(MOS_MSVC)				
				Trace("闪变[Day] Flick:%u Min:%u Max:%u Avg:%u Cnt:%u Limt:%u RunMin:%u UpMin:%u",Flick[Ph],
					pDayStat->minVal,
					pDayStat->maxVal,
					pDayStat->avgVal,
					pDayCnt[Ph],
					pGetPara()->FlickOverPara.UpShort,
					pDayStat->runMins,
					pDayStat->upMins);
#endif
			}

			pMonStat = &MyFlickStat.tFlickMonStat[Ph];			
			if ((Flick[Ph]>pMonStat->maxVal) || (pMonStat->maxValTime==0))
			{
				pMonStat->maxVal = Flick[Ph];
				pMonStat->maxValTime = sec_now;
			}
			if ((Flick[Ph]<pMonStat->minVal) || (pMonStat->minValTime==0))
			{
				pMonStat->minVal = Flick[Ph];
				pMonStat->minValTime = sec_now;
			}
			pMonStat->rateVal = (uint32)(Flick[Ph]*95/100);
			if (bRc)
			{
				nTmp = (DLONG)(pMonStat->avgVal*pMonCnt[Ph]);
				nTmp += Flick[Ph];
				pMonCnt[Ph] += 1;
				pMonStat->avgVal = (uint32)(nTmp/pMonCnt[Ph]);
				
				Sec2Time(sec_now,&tTime);
				dwMaxTime = GetMonMins(&tTime);
				
				pMonStat->runMins += dwDiff;
				if (pMonStat->runMins > dwMaxTime)
					pMonStat->runMins = dwMaxTime;
				
				if (Flick[Ph] > pGetPara()->FlickOverPara.UpShort)
					pMonStat->upMins += dwDiff;
				if (pMonStat->upMins > pMonStat->runMins)
					pMonStat->upMins = pMonStat->runMins;
#if(MOS_MSVC)				
				Trace("闪变[Mon] Flick:%u Min:%u Max:%u Avg:%u Cnt:%u Limt:%u RunMin:%u UpMin:%u",Flick[Ph],
					pMonStat->minVal,
					pMonStat->maxVal,
					pMonStat->avgVal,
					pMonCnt[Ph],
					pGetPara()->FlickOverPara.UpShort,
					pMonStat->runMins,
					pMonStat->upMins);
#endif
			}
		}
	}
}

/*
	闪变越限统计任务(秒任务)
*/
void Task_FlickStat(uint32 sec_now)
{
	_Task_FlickStat(sec_now,TRUE);
}

void ResetFlickStat(void)
{
	uint8 Ph;

	for (Ph=PH_A;Ph<PH_NUM;Ph++)
	{
		MyFlickStat.wDayStaCnt[Ph] = 0;
		memset(&MyFlickStat.tFlickDayStat[Ph],0,sizeof(tFLICKSTATINFO));

		MyFlickStat.wMonStaCnt[Ph] = 0;
		memset(&MyFlickStat.tFlickMonStat[Ph],0,sizeof(tFLICKSTATINFO));
	}
}

void Hook_Save_Flick_Stat_Dat(void)
{
	Safe_Write_Stat_Dat_To_FS(FlickStatFile, (uint8 *)&MyFlickStat, sizeof(tFLICKSTAT));
}

void PowerUp_Flick_Stat_Dat(void)
{
	if(Safe_Read_Stat_Dat_From_FS(FlickStatFile, (uint8 *)&MyFlickStat, sizeof(tFLICKSTAT)) == FALSE)
	{
		memset(&MyFlickStat, 0x00, sizeof(tFLICKSTAT));
		Trace("Read File %s Fail",FlickStatFile);
	}
}