///////////////////////////////////////////////////////////////
//	文 件 名 :JcCurHarmStat.c
//	文件功能 :电流谐波含有率统计
//	作    者 :张顺
//	创建时间 :2025年10月25日
//	项目名称 :Apps
//	操作系统 : 
//	备    注 :
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_jc.h"
#include "SdataCenter.h"
#include <math.h>
static const char *CurHarmStatFile = FOLDER_DATA_PATH"MyCurHarmStat.dat";
static tHARMSTAT MyCurHarmStat;

static void SaveCurHarmStat(uint32 dwSaveTime,uint32 dwOAD)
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
				pStat = &MyCurHarmStat.DayStat[byI];
			else if (HIWORD(dwOAD) == 0x5006)
				pStat = &MyCurHarmStat.MonStat[byI];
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
						WriteRecordData(0,(uint32)(0xE10084FF+dwMask),dwMin,pBuf,wLen);
					else if (HIWORD(dwOAD) == 0x5006)
						WriteRecordData(0,(uint32)(0xE100C4FF+dwMask),dwMin,pBuf,wLen);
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
						WriteRecordData(0,(uint32)(0xE1008AFF+dwMask),dwMin,pBuf,wLen);
					else if (HIWORD(dwOAD) == 0x5006)
						WriteRecordData(0,(uint32)(0xE100CAFF+dwMask),dwMin,pBuf,wLen);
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
						WriteRecordData(0,(uint32)(0xE10093FF+dwMask),dwMin,pBuf,wLen);
					else if (HIWORD(dwOAD) == 0x5006)
						WriteRecordData(0,(uint32)(0xE100D3FF+dwMask),dwMin,pBuf,wLen);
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
						WriteRecordData(0,(uint32)(0xE10099FF+dwMask),dwMin,pBuf,wLen);
					else if (HIWORD(dwOAD) == 0x5006)
						WriteRecordData(0,(uint32)(0xE100D9FF+dwMask),dwMin,pBuf,wLen);
				}
			}
		}
		MemFree(pBuf);
	}
}

static void _Task_CurHarmStat(uint32 sec_now,BOOL bRecMM)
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

	if (MyCurHarmStat.dwLastSaveTime == 0)
		MyCurHarmStat.dwLastSaveTime = (uint32)(sec_now/86400*86400);
	else if (MyCurHarmStat.dwLastSaveTime > sec_now)
	{
		for (byI=PH_A;byI<PH_NUM;byI++)
		{
			memset(&MyCurHarmStat.DayCnt[byI],0,sizeof(MyCurHarmStat.DayCnt[byI]));
			memset(&MyCurHarmStat.DayStat[byI],0,sizeof(MyCurHarmStat.DayStat[byI]));
		}
		
		Sec2Time(sec_now,&tNowTime);
		Sec2Time(MyCurHarmStat.dwLastSaveTime,&tSaveTime);
		if ((tNowTime.wYear!=tSaveTime.wYear) || (tNowTime.Mon!=tSaveTime.Mon))
		{
			for (byI=PH_A;byI<PH_NUM;byI++)
			{
				memset(&MyCurHarmStat.MonCnt[byI],0,sizeof(MyCurHarmStat.MonCnt[byI]));
				memset(&MyCurHarmStat.MonStat[byI],0,sizeof(MyCurHarmStat.MonStat[byI]));
			}			
		}

		MyCurHarmStat.dwLastSaveTime = (uint32)(sec_now/86400*86400);
	}

	if ((uint32)(sec_now-MyCurHarmStat.dwLastSaveTime) > 86400)
	{
		SaveCurHarmStat(sec_now,0x50040200);
		for (byI=PH_A;byI<PH_NUM;byI++)
		{
			memset(&MyCurHarmStat.DayCnt[byI],0,sizeof(MyCurHarmStat.DayCnt[byI]));
			memset(&MyCurHarmStat.DayStat[byI],0,sizeof(MyCurHarmStat.DayStat[byI]));
		}

		Sec2Time(sec_now,&tNowTime);
		Sec2Time(MyCurHarmStat.dwLastSaveTime,&tSaveTime);
		if ((tNowTime.wYear!=tSaveTime.wYear) || (tNowTime.Mon!=tSaveTime.Mon))
		{
			if (tNowTime.Day == 1)
				SaveCurHarmStat(sec_now,0x50060200);			
			
			for (byI=PH_A;byI<PH_NUM;byI++)
			{
				memset(&MyCurHarmStat.MonCnt[byI],0,sizeof(MyCurHarmStat.MonCnt[byI]));
				memset(&MyCurHarmStat.MonStat[byI],0,sizeof(MyCurHarmStat.MonStat[byI]));
			}
		}

		MyCurHarmStat.dwLastSaveTime = (uint32)(sec_now/86400*86400);
	}

	if (bRecMM)
	{
		if (MyCurHarmStat.dwLastStatTime == 0)
			MyCurHarmStat.dwLastStatTime = (uint32)(sec_now/60*60);
		else if (MyCurHarmStat.dwLastStatTime > sec_now)
			MyCurHarmStat.dwLastStatTime = (uint32)(sec_now/60*60);

		if ((uint32)(sec_now-MyCurHarmStat.dwLastStatTime) >= 60)
		{
			MyCurHarmStat.dwLastStatTime = (uint32)(sec_now/60*60);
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
			Get_Data_From_JC_Dbase((uint8)(JC_DBASE_HARM_IA_PERCENT_WORDx41 + byI), (void *)Harm, NULL);
			
			nTmp = 0;
			for (byJ=1;byJ<HAMONIC_ANYSIS_NUM;byJ++)
			{
				nTmp += (double)(Harm[byJ]*Harm[byJ]);
			}
			Harm[0] = (int16)sqrt(nTmp);								//计算谐波总含有率

			pDatStat = &MyCurHarmStat.DayStat[byI];
			pMonStat = &MyCurHarmStat.MonStat[byI];
			pDayCnt = MyCurHarmStat.DayCnt[byI];
			pMonCnt = MyCurHarmStat.MonCnt[byI];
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
	电流谐波含有率统计任务(秒任务)
*/
void Task_CurHarmStat(uint32 sec_now)
{
	_Task_CurHarmStat(sec_now,TRUE);
}

void ResetCurHarmStat(void)
{
	uint8 byI;

	for (byI=PH_A;byI<PH_NUM;byI++)
	{
		memset(&MyCurHarmStat.DayCnt[byI],0,sizeof(MyCurHarmStat.DayCnt[byI]));
		memset(&MyCurHarmStat.DayStat[byI],0,sizeof(MyCurHarmStat.DayStat[byI]));
		
		memset(&MyCurHarmStat.MonCnt[byI],0,sizeof(MyCurHarmStat.MonCnt[byI]));
		memset(&MyCurHarmStat.MonStat[byI],0,sizeof(MyCurHarmStat.MonStat[byI]));
	}
}

void Hook_Save_Cur_Harm_Stat_Dat(void)
{
	Safe_Write_Stat_Dat_To_FS(CurHarmStatFile, (uint8 *)&MyCurHarmStat, sizeof(tHARMSTAT));
}

void PowerUp_Cur_Harm_Stat_Dat(void)
{
	if(Safe_Read_Stat_Dat_From_FS(CurHarmStatFile, (uint8 *)&MyCurHarmStat, sizeof(tHARMSTAT)) == FALSE)
	{
		memset(&MyCurHarmStat, 0x00, sizeof(tHARMSTAT));
		Trace("Read File %s Fail",CurHarmStatFile);
	}
}