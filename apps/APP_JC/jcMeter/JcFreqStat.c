///////////////////////////////////////////////////////////////
//	文 件 名 :JcFreqStat.c
//	文件功能 :交采频率极值统计
//	作    者 :张顺
//	创建时间 :2025年10月23日
//	项目名称 :Apps
//	操作系统 : 
//	备    注 :
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_jc.h"
#include "SdataCenter.h"
static const char *FreqStatFile = FOLDER_DATA_PATH"MyFreqStat.dat";
static tFREQSTAT MyFreqStat;

/* 加载默认频率统计参数 */
void Load_Default_Freq_Para(TMeterPara *pPara)
{
	pPara->FreqPara.UpFreq = (uint16)(52.5f * Hz_Point);
	pPara->FreqPara.LoFreq = (uint16)(47.5f * Hz_Point);
}

static void SaveFreqStat(uint32 dwSaveTime,uint32 dwOAD)
{
	uint16 wLen;
	uint16 wPassRate;
	uint16 wOverRate;
	uint32 dwMin;
	uint32 dwNum;
	TTime tTime;
	uint8 *pBuf;
	tFREQSTATINFO *pStat;

	pBuf = MemAlloc(128);
	if (pBuf)
	{
		Sec2Time(dwSaveTime,&tTime);
		dwMin = Time2Min(&tTime);
		
		if (HIWORD(dwOAD) == 0x5004)
			pStat = &MyFreqStat.tFreqDaySta;
		else if (HIWORD(dwOAD) == 0x5006)
			pStat = &MyFreqStat.tFreqMonSta;
		else
			pStat = NULL;

		if (pStat)
		{
			wLen = 0;
			pBuf[wLen ++] = dt_structure;

			dwNum = 9;
			wLen += gdw698Buf_Num(&pBuf[wLen],&dwNum,TD21);

			pBuf[wLen ++] = dt_long_unsigned;
			wLen += gdw698Buf_long_unsigned(&pBuf[wLen],&pStat->runMins,TD21);				//监测时间
			if (pStat->runMins)
				wPassRate = (uint16)((pStat->passMins*10000)/pStat->runMins);			
			else
			{
				pStat->upMins = 0;
				pStat->loMins = 0;
				wPassRate = 10000;
			}
			pBuf[wLen ++] = dt_long_unsigned;
			wLen += gdw698Buf_long_unsigned(&pBuf[wLen],&wPassRate,TD21);					//合格率

			wOverRate = (uint16)(10000-wPassRate);
			pBuf[wLen ++] = dt_long_unsigned;
			wLen += gdw698Buf_long_unsigned(&pBuf[wLen],&wOverRate,TD21);					//超限率

			pBuf[wLen ++] = dt_long_unsigned;
			wLen += gdw698Buf_long_unsigned(&pBuf[wLen],&pStat->upMins,TD21);				//超上限时间

			pBuf[wLen ++] = dt_long_unsigned;
			wLen += gdw698Buf_long_unsigned(&pBuf[wLen],&pStat->loMins,TD21);				//超下限时间

			pBuf[wLen ++] = dt_long_unsigned;
			wLen += gdw698Buf_long_unsigned(&pBuf[wLen],&pStat->maxVal,TD21);				//最高频率

			pBuf[wLen ++] = dt_double_long_unsigned;
			wLen += gdw698Buf_double_long_unsigned(&pBuf[wLen],&pStat->maxValTime,TD21);	//最高频率出现时间

			pBuf[wLen ++] = dt_long_unsigned;
			wLen += gdw698Buf_long_unsigned(&pBuf[wLen],&pStat->minVal,TD21);				//最低频频率

			pBuf[wLen ++] = dt_double_long_unsigned;
			wLen += gdw698Buf_double_long_unsigned(&pBuf[wLen],&pStat->minValTime,TD21);	//最低频率出现时间

			if (wLen)
			{
				if (HIWORD(dwOAD) == 0x5004)
					WriteRecordData(0,0xE1008014,dwMin,pBuf,wLen);
				else if (HIWORD(dwOAD) == 0x5006)
					WriteRecordData(0,0xE100C014,dwMin,pBuf,wLen);
			}
		}

		MemFree(pBuf);
	}
}

static void _Task_FreqStat(uint32 sec_now,BOOL bRecMM)
{
uint16 Freq;
uint32 dwTmp;
uint32 dwDiff;
uint32 dwMaxTime;
TTime tNowTime;
TTime tTime;
BOOL bRc;
	
	if (MyFreqStat.dwLastSaveTime == 0)
		MyFreqStat.dwLastSaveTime = (uint32)(sec_now/86400*86400);
	else if (MyFreqStat.dwLastSaveTime > sec_now)
	{		
		memset(&MyFreqStat.tFreqDaySta,0,sizeof(tFREQSTATINFO));
		
		Sec2Time(sec_now,&tNowTime);
		Sec2Time(MyFreqStat.dwLastSaveTime,&tTime);
		if ((tNowTime.wYear!=tTime.wYear) || (tNowTime.Mon!=tTime.Mon))
		{			
			memset(&MyFreqStat.tFreqMonSta,0,sizeof(tFREQSTATINFO));
		}

		MyFreqStat.dwLastSaveTime = (uint32)(sec_now/86400*86400);
	}

	dwTmp = (uint32)(sec_now-MyFreqStat.dwLastSaveTime);
	if(dwTmp >= 86400)
	{
		SaveFreqStat(sec_now,0x50040200);
		memset(&MyFreqStat.tFreqDaySta,0,sizeof(tFREQSTATINFO));

		Sec2Time(sec_now,&tNowTime);
		Sec2Time(MyFreqStat.dwLastSaveTime,&tTime);
		if ((tNowTime.wYear!=tTime.wYear) || (tNowTime.Mon!=tTime.Mon))
		{
			if (tNowTime.Day == 1)
				SaveFreqStat(sec_now,0x50060200);
			memset(&MyFreqStat.tFreqMonSta,0,sizeof(tFREQSTATINFO));
		}
		
		MyFreqStat.dwLastSaveTime = (uint32)(sec_now/86400*86400);
	}

	if(bRecMM)
	{
		if (MyFreqStat.dwLastStatTime == 0)
			MyFreqStat.dwLastStatTime = (uint32)(sec_now/60*60);
		else if (MyFreqStat.dwLastStatTime > sec_now)
			MyFreqStat.dwLastStatTime = (uint32)(sec_now/60*60);

		dwDiff = (uint32)(sec_now-MyFreqStat.dwLastStatTime);
		if (dwDiff >= 60)
		{
			bRc = TRUE;
			MyFreqStat.dwLastStatTime = (uint32)(sec_now/60*60);			
			dwDiff /= 60;
		}
		else
			bRc = FALSE;

 		Get_Data_From_JC_Dbase(JC_DBASE_MMXU_FREQ_WORDx1,(void *)&Freq,NULL);

		if ((Freq<MyFreqStat.tFreqDaySta.minVal) || (MyFreqStat.tFreqDaySta.minValTime==0))
		{
			MyFreqStat.tFreqDaySta.minVal = Freq;
			MyFreqStat.tFreqDaySta.minValTime = sec_now;
		}
		if ((Freq>MyFreqStat.tFreqDaySta.maxVal) || (MyFreqStat.tFreqDaySta.maxValTime==0))
		{
			MyFreqStat.tFreqDaySta.maxVal = Freq;
			MyFreqStat.tFreqDaySta.maxValTime = sec_now;
		}

		if (bRc)
		{	

			if (Freq > pGetPara()->FreqPara.UpFreq)
				MyFreqStat.tFreqDaySta.upMins += (uint16)dwDiff;
			else if (Freq < pGetPara()->FreqPara.LoFreq)
				MyFreqStat.tFreqDaySta.loMins += (uint16)dwDiff;
			else
				MyFreqStat.tFreqDaySta.passMins += (uint16)dwDiff;

			MyFreqStat.tFreqDaySta.runMins += (uint16)dwDiff;
			if(MyFreqStat.tFreqDaySta.runMins > 1440)
				MyFreqStat.tFreqDaySta.runMins = 1440;
			
			if (MyFreqStat.tFreqDaySta.upMins > MyFreqStat.tFreqDaySta.runMins)
				MyFreqStat.tFreqDaySta.upMins = MyFreqStat.tFreqDaySta.runMins;

			if (MyFreqStat.tFreqDaySta.loMins > MyFreqStat.tFreqDaySta.runMins)
				MyFreqStat.tFreqDaySta.loMins = MyFreqStat.tFreqDaySta.runMins;

			if (MyFreqStat.tFreqDaySta.passMins > MyFreqStat.tFreqDaySta.runMins)
				MyFreqStat.tFreqDaySta.passMins = MyFreqStat.tFreqDaySta.runMins;

#if(MOS_MSVC)				
			Trace("频率[Day] Freq:%u Min:%u Max:%u Limt:%u-%u RunMin:%u Up:%u Lo:%u",Freq,
				MyFreqStat.tFreqDaySta.minVal,
				MyFreqStat.tFreqDaySta.maxVal,
				pGetPara()->FreqPara.UpFreq,pGetPara()->FreqPara.LoFreq,
				MyFreqStat.tFreqDaySta.runMins,
				MyFreqStat.tFreqDaySta.upMins,MyFreqStat.tFreqDaySta.loMins);
#endif
		}

		if ((Freq<MyFreqStat.tFreqMonSta.minVal) || (MyFreqStat.tFreqMonSta.minValTime==0))
		{
			MyFreqStat.tFreqMonSta.minVal = Freq;
			MyFreqStat.tFreqMonSta.minValTime = sec_now;
		}
		if ((Freq>MyFreqStat.tFreqMonSta.maxVal) || (MyFreqStat.tFreqMonSta.maxValTime==0))
		{
			MyFreqStat.tFreqMonSta.maxVal = Freq;
			MyFreqStat.tFreqMonSta.maxValTime = sec_now;
		}

		if (bRc)
		{
			Sec2Time(sec_now,&tTime);
			dwMaxTime = GetMonMins(&tTime);

			if (Freq > pGetPara()->FreqPara.UpFreq)
				MyFreqStat.tFreqMonSta.upMins += (uint16)dwDiff;
			else if (Freq < pGetPara()->FreqPara.LoFreq)
				MyFreqStat.tFreqMonSta.loMins += (uint16)dwDiff;
			else 
				MyFreqStat.tFreqMonSta.passMins += (uint16)dwDiff;

			MyFreqStat.tFreqMonSta.runMins += (uint16)dwDiff;
			if(MyFreqStat.tFreqMonSta.runMins > (uint16)dwMaxTime)
				MyFreqStat.tFreqMonSta.runMins = (uint16)dwMaxTime;
			
			if (MyFreqStat.tFreqMonSta.upMins > MyFreqStat.tFreqMonSta.runMins)
				MyFreqStat.tFreqMonSta.upMins = MyFreqStat.tFreqMonSta.runMins;

			if (MyFreqStat.tFreqMonSta.loMins > MyFreqStat.tFreqMonSta.runMins)
				MyFreqStat.tFreqMonSta.loMins = MyFreqStat.tFreqMonSta.runMins;

			if (MyFreqStat.tFreqMonSta.passMins > MyFreqStat.tFreqMonSta.runMins)
				MyFreqStat.tFreqMonSta.passMins = MyFreqStat.tFreqMonSta.runMins;
			
#if(MOS_MSVC)				
			Trace("频率[Mon] Freq:%u Min:%u Max:%u Limt:%u-%u RunMin:%u Up:%u Lo:%u",Freq,
				MyFreqStat.tFreqMonSta.minVal,
				MyFreqStat.tFreqMonSta.maxVal,
				pGetPara()->FreqPara.UpFreq,pGetPara()->FreqPara.LoFreq,
				MyFreqStat.tFreqMonSta.runMins,
				MyFreqStat.tFreqMonSta.upMins,MyFreqStat.tFreqMonSta.loMins);
#endif
		}
	}
}

/*
	频率越限统计任务(秒任务)
*/
void Task_FreqStat(uint32 sec_now)
{
	_Task_FreqStat(sec_now,TRUE);
}

void ResetFreqStat(void)
{
	memset(&MyFreqStat.tFreqDaySta,0,sizeof(tFREQSTATINFO));
	memset(&MyFreqStat.tFreqMonSta,0,sizeof(tFREQSTATINFO));
}

void Hook_Save_Freq_Stat_Dat(void)
{
	Safe_Write_Stat_Dat_To_FS(FreqStatFile, (uint8 *)&MyFreqStat, sizeof(tFREQSTAT));
}

void PowerUp_Freq_Stat_Dat(void)
{
	if(Safe_Read_Stat_Dat_From_FS(FreqStatFile, (uint8 *)&MyFreqStat, sizeof(tFREQSTAT)) == FALSE)
	{
		memset(&MyFreqStat, 0x00, sizeof(tFREQSTAT));
		Trace("Read File %s Fail",FreqStatFile);
	}
}