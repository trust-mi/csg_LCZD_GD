///////////////////////////////////////////////////////////////
//	文 件 名 :JcVolHarmStat.c
//	文件功能 :电压谐波含有率统计
//	作    者 :张顺
//	创建时间 :2025年10月24日
//	项目名称 :Apps
//	操作系统 : 
//	备    注 :
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_jc.h"
#include "SdataCenter.h"
#include <math.h>
static const char *VolHarmStatFile = FOLDER_DATA_PATH"MyVolHarmStat.dat";
static tHARMSTAT MyVolHarmStat;

static void SaveVolHarmStat(uint32 dwSaveTime,uint32 dwOAD)
{
	uint8 byI;
	uint8 byJ;
	uint16 wLen;
	uint32 dwMin;
	uint32 dwMask;
	uint32 dwNum;
	TTime tTime;
	uint8 *pBuf;
	tHARMSTATINFO *pStat;

	pBuf = MemAlloc(128);
	if (pBuf)
	{
		Sec2Time(dwSaveTime,&tTime);
		dwMin = Time2Min(&tTime);
		for (byI=PH_A;byI<PH_NUM;byI++)
		{
			dwMask = (uint32)(byI<<8);

			if (HIWORD(dwOAD) == 0x5004)
				pStat = &MyVolHarmStat.DayStat[byI];
			else if (HIWORD(dwOAD) == 0x5006)
				pStat = &MyVolHarmStat.MonStat[byI];
			else
				pStat = NULL;

			if (pStat)
			{
				wLen = 0;
				pBuf[wLen ++] = dt_array;
				dwNum = HAMONIC_ANYSIS_NUM;
				wLen += gdw698Buf_Num(&pBuf[wLen],&dwNum,TD21);
				for (byJ=0;byJ<HAMONIC_ANYSIS_NUM;byJ++)
				{
					pBuf[wLen ++] = dt_long;
					wLen += gdw698Buf_long(&pBuf[wLen],&pStat->Max[byJ],TD21);				
				}
				if (wLen)
				{
					if (HIWORD(dwOAD) == 0x5004)
						WriteRecordData(0,(uint32)(0xE10081FF+dwMask),dwMin,pBuf,wLen);
					else if (HIWORD(dwOAD) == 0x5006)
						WriteRecordData(0,(uint32)(0xE100C1FF+dwMask),dwMin,pBuf,wLen);
				}
				
				wLen = 0;
				pBuf[wLen ++] = dt_array;
				dwNum = HAMONIC_ANYSIS_NUM;
				wLen += gdw698Buf_Num(&pBuf[wLen],&dwNum,TD21);
				for (byJ=0;byJ<HAMONIC_ANYSIS_NUM;byJ++)
				{
					pBuf[wLen ++] = dt_long;
					wLen += gdw698Buf_long(&pBuf[wLen],&pStat->Min[byJ],TD21);				
				}
				if (wLen)
				{
					if (HIWORD(dwOAD) == 0x5004)
						WriteRecordData(0,(uint32)(0xE10087FF+dwMask),dwMin,pBuf,wLen);
					else if (HIWORD(dwOAD) == 0x5006)
						WriteRecordData(0,(uint32)(0xE100C7FF+dwMask),dwMin,pBuf,wLen);
				}
				
				wLen = 0;
				pBuf[wLen ++] = dt_array;
				dwNum = HAMONIC_ANYSIS_NUM;
				wLen += gdw698Buf_Num(&pBuf[wLen],&dwNum,TD21);
				for (byJ=0;byJ<HAMONIC_ANYSIS_NUM;byJ++)
				{
					pBuf[wLen ++] = dt_long;
					wLen += gdw698Buf_long(&pBuf[wLen],&pStat->Avg[byJ],TD21);				
				}
				if (wLen)
				{
					if (HIWORD(dwOAD) == 0x5004)
						WriteRecordData(0,(uint32)(0xE10090FF+dwMask),dwMin,pBuf,wLen);
					else if (HIWORD(dwOAD) == 0x5006)
						WriteRecordData(0,(uint32)(0xE100D0FF+dwMask),dwMin,pBuf,wLen);
				}
				
				wLen = 0;
				pBuf[wLen ++] = dt_array;
				dwNum = HAMONIC_ANYSIS_NUM;
				wLen += gdw698Buf_Num(&pBuf[wLen],&dwNum,TD21);
				for (byJ=0;byJ<HAMONIC_ANYSIS_NUM;byJ++)
				{
					pBuf[wLen ++] = dt_long;
					wLen += gdw698Buf_long(&pBuf[wLen],&pStat->Rate[byJ],TD21);				
				}
				if (wLen)
				{
					if (HIWORD(dwOAD) == 0x5004)
						WriteRecordData(0,(uint32)(0xE10096FF+dwMask),dwMin,pBuf,wLen);
					else if (HIWORD(dwOAD) == 0x5006)
						WriteRecordData(0,(uint32)(0xE100D6FF+dwMask),dwMin,pBuf,wLen);
				}
			}
		}
		MemFree(pBuf);
	}
}

static void _Task_VolHarmStat(uint32 sec_now,BOOL bRecMM)
{
	uint8 byI;
	uint8 byJ;
	int16 Harm[HAMONIC_ANYSIS_NUM];
	int32 nSum;
	double nTmp;
	BOOL bStat;
	TTime tNowTime;
	TTime tSaveTime;	
	uint32 *pDayCnt;
	uint32 *pMonCnt;
	tHARMSTATINFO *pDatStat;
	tHARMSTATINFO *pMonStat;

	if (MyVolHarmStat.dwLastSaveTime == 0)
		MyVolHarmStat.dwLastSaveTime = (uint32)(sec_now/86400*86400);
	else if (MyVolHarmStat.dwLastSaveTime > sec_now)
	{
		for (byI=PH_A;byI<PH_NUM;byI++)
		{
			memset(&MyVolHarmStat.DayCnt[byI],0,sizeof(MyVolHarmStat.DayCnt[byI]));
			memset(&MyVolHarmStat.DayStat[byI],0,sizeof(MyVolHarmStat.DayStat[byI]));
		}
		
		Sec2Time(sec_now,&tNowTime);
		Sec2Time(MyVolHarmStat.dwLastSaveTime,&tSaveTime);
		if ((tSaveTime.wYear!=tNowTime.wYear) || (tSaveTime.Mon!=tNowTime.Mon))
		{
			for (byI=PH_A;byI<PH_NUM;byI++)
			{
				memset(&MyVolHarmStat.MonCnt[byI],0,sizeof(MyVolHarmStat.MonCnt[byI]));
				memset(&MyVolHarmStat.MonStat[byI],0,sizeof(MyVolHarmStat.MonStat[byI]));
			}
		}		

		MyVolHarmStat.dwLastSaveTime = (uint32)(sec_now/86400*86400);
	}

	if ((uint32)(sec_now-MyVolHarmStat.dwLastSaveTime) > 86400)
	{
		SaveVolHarmStat(sec_now,0x50040200);
		for (byI=PH_A;byI<PH_NUM;byI++)
		{
			memset(&MyVolHarmStat.DayCnt[byI],0,sizeof(MyVolHarmStat.DayCnt[byI]));
			memset(&MyVolHarmStat.DayStat[byI],0,sizeof(MyVolHarmStat.DayStat[byI]));
		}

		Sec2Time(sec_now,&tNowTime);
		Sec2Time(MyVolHarmStat.dwLastSaveTime,&tSaveTime);
		if ((tNowTime.wYear!=tSaveTime.wYear) || (tNowTime.Mon!=tSaveTime.Mon))
		{
			if (tNowTime.Day == 1)
			{
				SaveVolHarmStat(sec_now,0x50060200);
				for (byI=PH_A;byI<PH_NUM;byI++)
				{
					memset(&MyVolHarmStat.MonCnt[byI],0,sizeof(MyVolHarmStat.MonCnt[byI]));
					memset(&MyVolHarmStat.MonStat[byI],0,sizeof(MyVolHarmStat.MonStat[byI]));
				}
			}
		}

		MyVolHarmStat.dwLastSaveTime = (uint32)(sec_now/86400*86400);
	}
	
	if (bRecMM)
	{
		if (MyVolHarmStat.dwLastStatTime == 0)
			MyVolHarmStat.dwLastStatTime = (uint32)(sec_now/60*60);
		else if (MyVolHarmStat.dwLastStatTime > sec_now)
			MyVolHarmStat.dwLastStatTime = (uint32)(sec_now/60*60);

		if ((uint32)(sec_now-MyVolHarmStat.dwLastStatTime) >= 60)
		{
			MyVolHarmStat.dwLastStatTime = (uint32)(sec_now/60*60);
			bStat = TRUE;
		}
		else
			bStat = FALSE;

		for (byI=PH_A;byI<PH_NUM;byI++)
		{
			if(byI == PH_B)
			{
				if(pGetPara()->stdVolt == 1000)
					continue;											//三相三线不统计B相
			}
			Get_Data_From_JC_Dbase((uint8)(JC_DBASE_HARM_UA_PERCENT_WORDx41 + byI), (void *)Harm, NULL);
			
			nTmp = 0;
			for (byJ=1;byJ<HAMONIC_ANYSIS_NUM;byJ++)
			{
				nTmp += (double)(Harm[byJ]*Harm[byJ]);
			}
			Harm[0] = (int16)sqrt(nTmp);								//计算谐波总含有率

			pDatStat = &MyVolHarmStat.DayStat[byI];
			pMonStat = &MyVolHarmStat.MonStat[byI];
			pDayCnt = MyVolHarmStat.DayCnt[byI];
			pMonCnt = MyVolHarmStat.MonCnt[byI];
			for (byJ=0;byJ<HAMONIC_ANYSIS_NUM;byJ++)
			{
				if ((abs(Harm[byJ])>abs(pDatStat->Max[byJ])) || (pDatStat->MaxTime[byJ]==0))
				{
					pDatStat->Max[byJ] = Harm[byJ];
					pDatStat->MaxTime[byJ] = sec_now;
				}

				if ((abs(Harm[byJ])<abs(pDatStat->Min[byJ])) || (pDatStat->MinTime[byJ]==0))
				{
					pDatStat->Min[byJ] = Harm[byJ];
					pDatStat->MinTime[byJ] = sec_now;
				}	

				if (bStat)
				{
					nSum = (int32)(pDatStat->Avg[byJ]*pDayCnt[byJ]);
					pDayCnt[byJ] += 1;
					nSum += Harm[byJ];
					pDatStat->Avg[byJ] = (uint16)(nSum/(int32)pDayCnt[byJ]);
#if(MOS_MSVC)
					if (byJ == 0)
						Trace("Day Harm:%d Avg:%d Cnt:%u",Harm[byJ],pDatStat->Avg[byJ],pDayCnt[byJ]);
#endif
				}

				pDatStat->Rate[byJ] = (int16)(Harm[byJ]*95/100);

				if ((abs(Harm[byJ])>abs(pMonStat->Max[byJ])) || (pMonStat->MaxTime[byJ]==0))
				{
					pMonStat->Max[byJ] = Harm[byJ];
					pMonStat->MaxTime[byJ] = sec_now;
				}

				if ((abs(Harm[byJ])<abs(pMonStat->Min[byJ])) || (pMonStat->MinTime[byJ]==0))
				{
					pMonStat->Min[byJ] = Harm[byJ];
					pMonStat->MinTime[byJ] = sec_now;
				}

				if (bStat)
				{
					nSum = (int32)(pMonStat->Avg[byJ]*pMonCnt[byJ]);
					pMonCnt[byJ] += 1;
					nSum += Harm[byJ];
					pMonStat->Avg[byJ] = (uint16)(nSum/(int32)pMonCnt[byJ]);
				}

				pMonStat->Rate[byJ] = (int16)(Harm[byJ]*95/100);
			}
		}
	}
}

/*
	电压谐波含有率统计任务(秒任务)
*/
void Task_VolHarmStat(uint32 sec_now)
{
	_Task_VolHarmStat(sec_now,TRUE);
}

void ResetVolHarmStat(void)
{
	uint8 byI;

	for (byI=PH_A;byI<PH_NUM;byI++)
	{
		memset(&MyVolHarmStat.DayCnt[byI],0,sizeof(MyVolHarmStat.DayCnt[byI]));
		memset(&MyVolHarmStat.DayStat[byI],0,sizeof(MyVolHarmStat.DayStat[byI]));
		
		memset(&MyVolHarmStat.MonCnt[byI],0,sizeof(MyVolHarmStat.MonCnt[byI]));
		memset(&MyVolHarmStat.MonStat[byI],0,sizeof(MyVolHarmStat.MonStat[byI]));
	}
}

void Hook_Save_Vol_Harm_Stat_Dat(void)
{
	Safe_Write_Stat_Dat_To_FS(VolHarmStatFile, (uint8 *)&MyVolHarmStat, sizeof(tHARMSTAT));
}

void PowerUp_Vol_Harm_Stat_Dat(void)
{
	if(Safe_Read_Stat_Dat_From_FS(VolHarmStatFile, (uint8 *)&MyVolHarmStat, sizeof(tHARMSTAT)) == FALSE)
	{
		memset(&MyVolHarmStat, 0x00, sizeof(tHARMSTAT));
		Trace("Read File %s Fail",VolHarmStatFile);
	}
}
