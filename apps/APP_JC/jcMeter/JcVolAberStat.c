///////////////////////////////////////////////////////////////
//	文 件 名 :JcAberStat.c
//	文件功能 :交采电压畸变率越限统计
//	作    者 :张顺
//	创建时间 :2025年10月24日
//	项目名称 :Apps
//	操作系统 : 
//	备    注 :
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_jc.h"
#include "SdataCenter.h"
static const char *VolAberStatFile = FOLDER_DATA_PATH"MyVolAberStat.dat";
static tABERSTAT MyVolAberStat;

/* 加载默认电压畸变越限参数 */
void Load_Default_Vol_Aber_Para(TMeterPara *pPara)
{
	pPara->VolAberPara.UpAber = (uint16)(0.05f * 10000);
}

void Sync_dbCenter_Vol_Aber_Para_To_RAM(uint32 dwOad)
{
	uint8 Buf[512];
	TMeterPara *pPara = pGetPara();
	DBC_READDATA_RESP_T *pNormal;
	DBC_READDATA_T dbRd;
	uint16 wTmp;

	pNormal = (DBC_READDATA_RESP_T *)Buf;
	if ((dwOad == 0xE0800200) || (dwOad == 0))
	{
		SET_DBC_ReadData_T(&dbRd,0,0x04,0xE0800200);
		if (dataCenter_ReadNormalData(&dbRd,Buf,sizeof(Buf)))
		{		
			if (pNormal->dataitem.datalen)
			{
				wTmp = (uint16)((Bcd2Bin(pNormal->dataitem.databuf[0])+Bcd2Bin(pNormal->dataitem.databuf[1])*100));
				if (wTmp < 10000)
					pPara->VolAberPara.UpAber = wTmp;
			}
		}
	}
}

static void SaveVolAberStat(uint32 dwSaveTime,uint32 dwOAD)
{
	uint8 byI;
	uint16 wLen;
	uint16 wPassRate;
	uint16 wOverRate;
	uint32 dwMin;
	uint32 dwNum;
	TTime tTime;
	uint8 *pBuf;
	tABERSTATINFO *pStat;

	pBuf = MemAlloc(128);
	if (pBuf)
	{
		Sec2Time(dwSaveTime,&tTime);
		dwMin = Time2Min(&tTime);

		for (byI=PH_A;byI<(uint8)(PH_NUM+1);byI++)
		{			
			if (HIWORD(dwOAD) == 0x5004)
				pStat = &MyVolAberStat.tAberDayStat[byI];
			else if (HIWORD(dwOAD) == 0x5006)
				pStat = &MyVolAberStat.tAberMonStat[byI];
			else
				pStat = NULL;
			
			if (pStat)
			{
				if (pStat->runMins)
					wOverRate = (uint16)((pStat->upMins*10000)/pStat->runMins);				
				else
					wOverRate = 0;
				wPassRate = (uint16)(10000-wOverRate);

				wLen = 0;
				pBuf[wLen ++] = dt_structure;
				
				dwNum = 8;
				wLen += gdw698Buf_Num(&pBuf[wLen],&dwNum,TD21);

				pBuf[wLen ++] = dt_long_unsigned;
				wLen += gdw698Buf_long_unsigned(&pBuf[wLen],&pStat->runMins,TD21);				//监测时间

				pBuf[wLen ++] = dt_long_unsigned;
				wLen += gdw698Buf_long_unsigned(&pBuf[wLen],&wPassRate,TD21);					//合格率
				
				pBuf[wLen ++] = dt_long_unsigned;
				wLen += gdw698Buf_long_unsigned(&pBuf[wLen],&wOverRate,TD21);					//超上限率

				pBuf[wLen ++] = dt_long_unsigned;
				wLen += gdw698Buf_long_unsigned(&pBuf[wLen],&pStat->upMins,TD21);				//超上限时间

				pBuf[wLen ++] = dt_long_unsigned;
				wLen += gdw698Buf_long_unsigned(&pBuf[wLen],&pStat->maxVal,TD21);				//最高畸变
				
				pBuf[wLen ++] = dt_double_long_unsigned;
				wLen += gdw698Buf_double_long_unsigned(&pBuf[wLen],&pStat->maxValTime,TD21);	//最高畸变出现时间
				
				pBuf[wLen ++] = dt_long_unsigned;
				wLen += gdw698Buf_long_unsigned(&pBuf[wLen],&pStat->minVal,TD21);				//最低畸变
				
				pBuf[wLen ++] = dt_double_long_unsigned;
				wLen += gdw698Buf_double_long_unsigned(&pBuf[wLen],&pStat->minValTime,TD21);	//最低畸变出现时间
				if (wLen)
				{		
					if (byI < PH_T)
					{
						if (HIWORD(dwOAD) == 0x5004)
							WriteRecordData(0,(uint32)(0xE1008025+byI),dwMin,pBuf,wLen);
						else if (HIWORD(dwOAD) == 0x5006)
							WriteRecordData(0,(uint32)(0xE100C025+byI),dwMin,pBuf,wLen);							
					}					
				}

				wLen = 0;
				pBuf[wLen ++] = dt_structure;
				
				dwNum = 2;
				wLen += gdw698Buf_Num(&pBuf[wLen],&dwNum,TD21);
				
				pBuf[wLen ++] = dt_long_unsigned;
				wLen += gdw698Buf_long_unsigned(&pBuf[wLen],&pStat->maxVal,TD21);				//最大值

				pBuf[wLen ++] = dt_long_unsigned;
				wLen += gdw698Buf_long_unsigned(&pBuf[wLen],&wOverRate,TD21);					//越限率				
		
				if (wLen)
				{
					if (HIWORD(dwOAD) == 0x5004)
					{
						if (byI == PH_T)
							WriteRecordData(0,0xE1008064,dwMin,pBuf,wLen);
						else
							WriteRecordData(0,(uint32)(0xE1008065+byI),dwMin,pBuf,wLen);
					}
				}
			}
		}
		MemFree(pBuf);
	}
}

static void _Task_VolAberStat(uint32 sec_now,BOOL bRecMM)
{
uint8 Ph;
uint16 Aber[PH_NUM];
uint32 dwTmp;
uint32 dwDiff;
TTime tTime;
TTime tNowTime;
TTime tSaveTime;
uint32 dwMaxMonMins;
BOOL bRc;
tABERSTATINFO *pDayStat;
tABERSTATINFO *pMonStat;
	
	if (MyVolAberStat.dwLastSaveTime == 0)
		MyVolAberStat.dwLastSaveTime = (uint32)(sec_now/86400*86400);
	else if (MyVolAberStat.dwLastSaveTime > sec_now)
	{		
		for (Ph=PH_A;Ph<(uint8)(PH_NUM+1);Ph++)
		{
			memset(&MyVolAberStat.tAberDayStat[Ph],0,sizeof(tABERSTATINFO));
		}
		
		Sec2Time(sec_now,&tNowTime);
		Sec2Time(MyVolAberStat.dwLastSaveTime,&tSaveTime);
		if ((tNowTime.wYear!=tSaveTime.wYear) || (tNowTime.Mon!=tSaveTime.Mon))
		{				
			for (Ph=PH_A;Ph<(uint8)(PH_NUM+1);Ph++)
			{
				memset(&MyVolAberStat.tAberMonStat[Ph],0,sizeof(tABERSTATINFO));
			}
		}

		MyVolAberStat.dwLastSaveTime = (uint32)(sec_now/86400*86400);
	}

	dwTmp = (uint32)(sec_now-MyVolAberStat.dwLastSaveTime);
	if(dwTmp >= 86400)
	{
		SaveVolAberStat(sec_now,0x50040200);

		for (Ph=PH_A;Ph<(uint8)(PH_NUM+1);Ph++)
		{
			memset(&MyVolAberStat.tAberDayStat[Ph],0,sizeof(tABERSTATINFO));
		}

		Sec2Time(sec_now,&tNowTime);
		Sec2Time(MyVolAberStat.dwLastSaveTime,&tSaveTime);
		if ((tNowTime.wYear!=tSaveTime.wYear) || (tNowTime.Mon!=tSaveTime.Mon))
		{
			if (tNowTime.Day == 1)
				SaveVolAberStat(sec_now,0x50060200);
			
			for (Ph=PH_A;Ph<(uint8)(PH_NUM+1);Ph++)
			{
				memset(&MyVolAberStat.tAberMonStat[Ph],0,sizeof(tABERSTATINFO));
			}
		}
		MyVolAberStat.dwLastSaveTime = (uint32)(sec_now/86400*86400);
	}

	if(bRecMM)
	{
		if (MyVolAberStat.dwLastStatTime == 0)
			MyVolAberStat.dwLastStatTime = (uint32)(sec_now/60*60);
		else if (MyVolAberStat.dwLastStatTime > sec_now)
			MyVolAberStat.dwLastStatTime = (uint32)(sec_now/60*60);

		dwDiff = (uint32)(sec_now-MyVolAberStat.dwLastStatTime);
		if (dwDiff >= 60)
		{
			bRc = TRUE;
			MyVolAberStat.dwLastStatTime = (uint32)(sec_now/60*60);			
			dwDiff /= 60;
		}
		else
			bRc = FALSE;

		if (bRc)
		{
			MyVolAberStat.up[PH_T] = 0;
			Get_Data_From_JC_Dbase(JC_DBASE_HARM_U_ABERRATION_WORDx3,(void *)Aber,NULL);
			
			Sec2Time(sec_now,&tTime);
			dwMaxMonMins = GetMonMins(&tTime);
			for (Ph=PH_A;Ph<PH_NUM;Ph++)
			{
				if(Ph == PH_B)
				{
					if(pGetPara()->stdVolt == 1000)
						continue;											//三相三线不统计B相
				}

				pDayStat = &MyVolAberStat.tAberDayStat[Ph];				
				if ((Aber[Ph]>pDayStat->maxVal) || (pDayStat->maxValTime==0))
				{
					pDayStat->maxVal = Aber[Ph];
					pDayStat->maxValTime = sec_now;
				}

				if ((Aber[Ph]<pDayStat->minVal) || (pDayStat->minValTime==0))
				{
					pDayStat->minVal = Aber[Ph];
					pDayStat->minValTime = sec_now;
				}

				if ((Aber[Ph]>MyVolAberStat.tAberDayStat[PH_T].maxVal) || (MyVolAberStat.tAberDayStat[PH_T].maxValTime==0))
				{
					MyVolAberStat.tAberDayStat[PH_T].maxVal = Aber[Ph];
					MyVolAberStat.tAberDayStat[PH_T].maxValTime = sec_now;
				}

				if ((Aber[Ph]<MyVolAberStat.tAberDayStat[PH_T].minVal) || (MyVolAberStat.tAberDayStat[PH_T].minValTime==0))
				{
					MyVolAberStat.tAberDayStat[PH_T].minVal = Aber[Ph];
					MyVolAberStat.tAberDayStat[PH_T].minValTime = sec_now;
				}
				
				pDayStat->runMins += dwDiff;
				if (pDayStat->runMins > 1440)
					pDayStat->runMins = 1440;
#if(MOS_MSVC)
				Trace("Ph:%02u Day Abert:%u Max:%u Min:%u Run:%u",Ph,Aber[Ph],pDayStat->maxVal,pDayStat->minVal,pDayStat->runMins);
#endif
				pMonStat = &MyVolAberStat.tAberMonStat[Ph];
				if ((Aber[Ph]>pMonStat->maxVal) || (pMonStat->maxValTime==0))
				{
					pMonStat->maxVal = Aber[Ph];
					pMonStat->maxValTime = sec_now;
				}

				if ((Aber[Ph]<pMonStat->minVal) || (pMonStat->minValTime==0))
				{
					pMonStat->minVal = Aber[Ph];
					pMonStat->minValTime = sec_now;
				}

				if ((Aber[Ph]>MyVolAberStat.tAberMonStat[PH_T].maxVal) || (MyVolAberStat.tAberMonStat[PH_T].maxValTime==0))
				{
					MyVolAberStat.tAberMonStat[PH_T].maxVal = Aber[Ph];
					MyVolAberStat.tAberMonStat[PH_T].maxValTime = sec_now;
				}

				if ((Aber[Ph]<MyVolAberStat.tAberMonStat[PH_T].minVal) || (MyVolAberStat.tAberMonStat[PH_T].minValTime==0))
				{
					MyVolAberStat.tAberMonStat[PH_T].minVal = Aber[Ph];
					MyVolAberStat.tAberMonStat[PH_T].minValTime = sec_now;
				}
				
				pMonStat->runMins += dwDiff;
				if (pMonStat->runMins > dwMaxMonMins)
					pMonStat->runMins = dwMaxMonMins;
#if(MOS_MSVC)
				Trace("Ph:%02u Mon Abert:%u Max:%u Min:%u Run:%u",Ph,Aber[Ph],pMonStat->maxVal,pMonStat->minVal,pMonStat->runMins);
#endif				
				if (Aber[Ph] > pGetPara()->VolAberPara.UpAber)
				{					
					pDayStat->upMins += dwDiff;
					if (pDayStat->upMins > pDayStat->runMins)
						pDayStat->upMins = pDayStat->runMins;
					
					pMonStat->upMins += dwDiff;
					if (pMonStat->upMins > pMonStat->runMins)
						pMonStat->upMins = pMonStat->runMins;
					
					MyVolAberStat.up[PH_T] = 1;
				}
#if(MOS_MSVC)
				Trace("Ph:%02u Lim Abert:%u Lim:%u Day:%u Mon:%u",Ph,Aber[Ph],pGetPara()->VolAberPara.UpAber,pDayStat->upMins,pMonStat->upMins);
#endif	
			}

			pDayStat = &MyVolAberStat.tAberDayStat[PH_T];
			pMonStat = &MyVolAberStat.tAberMonStat[PH_T];

			pDayStat->runMins += dwDiff;
			if (pDayStat->runMins > 1440)
				pDayStat->runMins = 1440;

			pMonStat->runMins += dwDiff;
			if (pMonStat->runMins > dwMaxMonMins)
				pMonStat->runMins = dwMaxMonMins;

			if (MyVolAberStat.up[PH_T])
			{
				pDayStat->upMins += dwDiff;
				if (pDayStat->upMins > pDayStat->runMins)
					pDayStat->upMins = pDayStat->runMins;
				
				pMonStat->upMins += dwDiff;
				if (pMonStat->upMins > pMonStat->runMins)
					pMonStat->upMins = pMonStat->runMins;
			}
#if(MOS_MSVC)
			Trace("PH_T Day Max:%u Min:%u Up:%u Run:%u",pDayStat->maxVal,pDayStat->minVal,pDayStat->upMins,pDayStat->runMins);
#endif
#if(MOS_MSVC)
			Trace("PH_T Mon Max:%u Min:%u Up:%u Run:%u",pMonStat->maxVal,pMonStat->minVal,pMonStat->upMins,pMonStat->runMins);
#endif
		}
	}
}

/*
	电压畸变率越限统计任务(秒任务)
*/
void Task_VolAberStat(uint32 sec_now)
{
	_Task_VolAberStat(sec_now,TRUE);
}

void ResetVolAberStat(void)
{
	uint8 Ph;

	for (Ph=PH_A;Ph<(uint8)(PH_NUM+1);Ph++)
	{
		memset(&MyVolAberStat.tAberDayStat[Ph],0,sizeof(tABERSTATINFO));
		memset(&MyVolAberStat.tAberMonStat[Ph],0,sizeof(tABERSTATINFO));
	}
}

void Hook_Save_Vol_Aber_Stat_Dat(void)
{
	Safe_Write_Stat_Dat_To_FS(VolAberStatFile, (uint8 *)&MyVolAberStat, sizeof(tABERSTAT));
}

void PowerUp_Vol_Aber_Stat_Dat(void)
{
	if(Safe_Read_Stat_Dat_From_FS(VolAberStatFile, (uint8 *)&MyVolAberStat, sizeof(tABERSTAT)) == FALSE)
	{
		memset(&MyVolAberStat, 0x00, sizeof(tABERSTAT));
		Trace("Read File %s Fail",VolAberStatFile);
	}
}