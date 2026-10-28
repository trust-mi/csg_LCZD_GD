///////////////////////////////////////////////////////////////
//	文 件 名 :JcDiffStat.c
//	文件功能 :交采偏差统计
//	作    者 :张顺
//	创建时间 :2025年02月21日
//	项目名称 :Apps
//	操作系统 : 
//	备    注 :
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_jc.h"
static const char *DiffStatFile = FOLDER_DATA_PATH"MyDiffStatDat.dat";
static tALLDIFFSTAT MyDiffStatDat;

static void SaveDiffStat(uint32 dwSaveTime,uint32 dwOAD)
{
	uint8 byI;
	uint8 *pBuf;
	uint16 wLen;
	uint32 dwMin;
	uint32 dwNum;
	TTime tTime;
	tDIFFSTA *pMaxSta;
	tDIFFSTA *pMinSta;

	pBuf = MemAlloc(128);
	if (pBuf)
	{
		Trace("SaveDiffStat:%08X",dwOAD);
		Sec2Time(dwSaveTime,&tTime);
		dwMin = Time2Min(&tTime);

		pMaxSta = &MyDiffStatDat.tDiffDaySta.tMaxSta;
		pMinSta = &MyDiffStatDat.tDiffDaySta.tMinSta;

		for (byI=0;byI<SEQUENCE_MAX;byI++)
		{
			wLen = 0;
			pBuf[wLen ++] = dt_structure;
			
			dwNum = 4;
			wLen += gdw698Buf_Num(&pBuf[wLen],&dwNum,TD21);

			pBuf[wLen ++] = dt_double_long;
			wLen += gdw698Buf_double_long(&pBuf[wLen],&pMaxSta->I_Seq[byI],TD21);
			
			pBuf[wLen ++] = dt_double_long_unsigned;
			wLen += gdw698Buf_double_long_unsigned(&pBuf[wLen],&pMaxSta->I_SeqTime[byI],TD21);

			pBuf[wLen ++] = dt_double_long;
			wLen += gdw698Buf_double_long(&pBuf[wLen],&pMinSta->I_Seq[byI],TD21);
			
			pBuf[wLen ++] = dt_double_long_unsigned;
			wLen += gdw698Buf_double_long_unsigned(&pBuf[wLen],&pMinSta->I_SeqTime[byI],TD21);

			if (wLen)
			{
				if (HIWORD(dwOAD) == 0x5004)
					WriteRecordData(0,(uint32)(0xE100801B+byI),dwMin,pBuf,wLen);
				else if (HIWORD(dwOAD) == 0x5006)
					WriteRecordData(0,(uint32)(0xE100C01B+byI),dwMin,pBuf,wLen);
			}
		}
		MemFree(pBuf);
	}
}

static void _Task_DiffStat(uint32 sec_now,BOOL bRecMM)
{
TMeterPara *pPara=pGetPara();
tDIFFSTA *pMaxSta;														//最大值统计
tDIFFSTA *pMinSta;														//最小值统计
tDIFFSTA *pAvgSta;														//平均值统计
tDIFFSUM *pDiffSum;
tDIFFSTATINFO *pStatInfo;
TTime tNowTime;
TTime tSaveTime;
uint8 i;
uint8 byChange;
uint8 nCnt;
uint32 dwTmp;
int16 U_Diff[PH_NUM];
uint16 U_Aberration[PH_NUM];
uint16 I_Aberration[PH_NUM];
uint32 L_Flicker[PH_NUM];
uint32 S_Flicker[PH_NUM];
int32 I_Seq[SEQUENCE_MAX];
uint16 U_Seq[SEQUENCE_MAX];
uint16 F_Diff;
uint16 U_Unbalance;
uint16 I_Unbalance;
uint32 Avg_Long;
uint32 Avg_Short;
BOOL bSta;
#if(MOS_MSVC)
char *pPhase[3] = {"A相","B相","C相"};
char *pSeq[3] = {"正序","负序","零序"};
#endif
	
	if (MyDiffStatDat.dwLastSaveTime == 0)
		MyDiffStatDat.dwLastSaveTime = (uint32)(sec_now/86400*86400);
	else if (MyDiffStatDat.dwLastSaveTime > sec_now)
	{
		ResetDiffStat();
		MyDiffStatDat.dwLastSaveTime = (uint32)(sec_now/86400*86400);
	}

	dwTmp = (uint32)(sec_now-MyDiffStatDat.dwLastSaveTime);
	if(dwTmp >= 86400)
	{
		SaveDiffStat(sec_now,0x50040200);

		Sec2Time(sec_now,&tNowTime);
		Sec2Time(MyDiffStatDat.dwLastSaveTime,&tSaveTime);
		if ((tNowTime.wYear!=tSaveTime.wYear) || (tNowTime.Mon!=tSaveTime.Mon))
		{
			if (tNowTime.Day == 1)
				SaveDiffStat(sec_now,0x50060200);
		}
		ResetDiffStat();		
		MyDiffStatDat.dwLastSaveTime = (uint32)(sec_now/86400*86400);
	}

	if (MyDiffStatDat.dwLastStatTime == 0)
		MyDiffStatDat.dwLastStatTime = (uint32)(sec_now/60*60);
	else if (MyDiffStatDat.dwLastStatTime > sec_now)
		MyDiffStatDat.dwLastStatTime = (uint32)(sec_now/60*60);

	if ((uint32)(sec_now-MyDiffStatDat.dwLastStatTime) >= 60)
	{
		MyDiffStatDat.dwLastStatTime = (uint32)(sec_now/60*60);
		bSta = TRUE;
	}
	else
		bSta = FALSE;

	if (bSta)
		MyDiffStatDat.tDiffSum.dwCnt += 1;

	if(bRecMM)
	{
 		byChange = 0;
		Get_Data_From_JC_Dbase(JC_DBASE_MMXU_U_DIFF_SHORTx3, (void *)U_Diff, NULL);
		Get_Data_From_JC_Dbase(JC_DBASE_HARM_U_ABERRATION_WORDx3, (void *)U_Aberration, NULL);
		Get_Data_From_JC_Dbase(JC_DBASE_HARM_I_ABERRATION_WORDx3, (void *)I_Aberration, NULL);
		Get_Data_From_JC_Dbase(JC_DBASE_FILCKER_LONG, (void *)L_Flicker, NULL);
		Get_Data_From_JC_Dbase(JC_DBASE_FILCKER_SHORT, (void *)S_Flicker, NULL);

		nCnt = 0;
		Avg_Long = 0;
		Avg_Short = 0;
		pStatInfo = &MyDiffStatDat.tDiffDaySta;
		pMaxSta = &MyDiffStatDat.tDiffDaySta.tMaxSta;
		pMinSta = &MyDiffStatDat.tDiffDaySta.tMinSta;
		pAvgSta = &MyDiffStatDat.tDiffDaySta.tAvgSta;
		pDiffSum = &MyDiffStatDat.tDiffSum;
 		for(i=0;i<PH_NUM;i++)
 		{
 			if(i == PH_B)
 			{
 				if(pPara->stdVolt == 1000)
 					continue;											//三相三线不统计B相
 			}

			if((abs(U_Diff[i])>abs(pMaxSta->Vol_Diff[i])) || (pStatInfo->Init==FALSE))
			{
				pMaxSta->Vol_Diff[i] = U_Diff[i];
				byChange |= BIT0;
#if(MOS_MSVC)
				Trace("%s Vol_Diff Max:%d",pPhase[i],U_Diff[i]);
#endif
			}
			if((abs(U_Diff[i])<abs(pMinSta->Vol_Diff[i])) || (pStatInfo->Init==FALSE))
			{
				pMinSta->Vol_Diff[i] = U_Diff[i];
				byChange |= BIT1;
#if(MOS_MSVC)
				Trace("%s Vol_Diff Min:%d",pPhase[i],U_Diff[i]);
#endif
			}
			if (bSta)
			{
				pDiffSum->Vol_Diff[i] += U_Diff[i];
				pAvgSta->Vol_Diff[i] = (int16)(pDiffSum->Vol_Diff[i]/(int32)pDiffSum->dwCnt);
#if(MOS_MSVC)
				Trace("%s Vol_Diff Sum:%d,Avg:%d Diff:%d Cnt:%u",pPhase[i],pDiffSum->Vol_Diff[i],pAvgSta->Vol_Diff[i],U_Diff[i],pDiffSum->dwCnt);
#endif
			}

			if ((U_Aberration[i]>pMaxSta->Vol_Aber[i]) || (pStatInfo->Init==FALSE))
			{
				pMaxSta->Vol_Aber[i] = U_Aberration[i];
				byChange |= BIT0;
#if(MOS_MSVC)
				Trace("%s Vol_Aber Max:%u",pPhase[i],U_Aberration[i]);
#endif
			}
			if ((U_Aberration[i]<pMinSta->Vol_Aber[i]) || (pStatInfo->Init==FALSE))
			{
				pMinSta->Vol_Aber[i] = U_Aberration[i];
				byChange |= BIT1;
#if(MOS_MSVC)
				Trace("%s Vol_Aber Min:%d",pPhase[i],U_Aberration[i]);
#endif
			}
			if (bSta)
			{
				pDiffSum->Vol_Aber[i] += U_Aberration[i];
				pAvgSta->Vol_Aber[i] = (uint16)(pDiffSum->Vol_Aber[i]/pDiffSum->dwCnt);
#if(MOS_MSVC)
				Trace("%s Vol_Aber Avg:%u",pPhase[i],pAvgSta->Vol_Aber[i]);
#endif
			}

			if ((I_Aberration[i]>pMaxSta->Cur_Aber[i]) || (pStatInfo->Init==FALSE))
			{
				pMaxSta->Cur_Aber[i] = I_Aberration[i];
				byChange |= BIT0;
#if(MOS_MSVC)
				Trace("%s Cur_Aber Max:%u",pPhase[i],I_Aberration[i]);
#endif
			}

			if ((I_Aberration[i]<pMinSta->Cur_Aber[i]) || (pStatInfo->Init==FALSE))
			{
				pMinSta->Cur_Aber[i] = I_Aberration[i];
				byChange |= BIT1;
#if(MOS_MSVC)
				Trace("%s Cur_Aber Min:%u",pPhase[i],I_Aberration[i]);
#endif
			}

			if (bSta)
			{
				pDiffSum->Cur_Aber[i] += I_Aberration[i];
				pAvgSta->Cur_Aber[i] = (uint16)(pDiffSum->Cur_Aber[i]/pDiffSum->dwCnt);
#if(MOS_MSVC)
				Trace("%s Cur_Aber Avg:%u",pPhase[i],pAvgSta->Cur_Aber[i]);
#endif
			}

			if ((L_Flicker[i]>pMaxSta->Flicker_Long) || (pStatInfo->Init==FALSE))
			{
				pMaxSta->Flicker_Long = L_Flicker[i];
				byChange |= BIT0;
#if(MOS_MSVC)
				Trace("%s Flicker_Long Max:%u",pPhase[i],L_Flicker[i]);
#endif
			}

			if ((L_Flicker[i]<pMinSta->Flicker_Long) || (pStatInfo->Init==FALSE))
			{
				pMinSta->Flicker_Long = L_Flicker[i];
				byChange |= BIT1;
#if(MOS_MSVC)
				Trace("%s Flicker_Long Min:%u",pPhase[i],L_Flicker[i]);
#endif
			}

			if ((S_Flicker[i]>pMaxSta->Flicker_Short) || (pStatInfo->Init==FALSE))
			{
				pMaxSta->Flicker_Short = S_Flicker[i];
				byChange |= BIT0;
#if(MOS_MSVC)
				Trace("%s Flicker_Short Max:%u",pPhase[i],S_Flicker[i]);
#endif
			}

			if ((S_Flicker[i]<pMinSta->Flicker_Short) || (pStatInfo->Init==FALSE))
			{
				pMinSta->Flicker_Short = S_Flicker[i];
				byChange |= BIT1;
#if(MOS_MSVC)
				Trace("%s Flicker_Short Min:%u",pPhase[i],S_Flicker[i]);
#endif
			}

			if (bSta)
			{
				Avg_Long += L_Flicker[i];
				Avg_Short += S_Flicker[i];
				nCnt += 1;
			}
		}		

		Get_Data_From_JC_Dbase(JC_DBASE_MMXU_F_DIFF_WORDx1, (void *)&F_Diff, NULL);
		if ((F_Diff>pMaxSta->Freq_Diff) || (pStatInfo->Init==FALSE))
		{
			pMaxSta->Freq_Diff = F_Diff;
			byChange |= BIT0;
#if(MOS_MSVC)
			Trace("Freq_Diff Max:%d",F_Diff);
#endif
		}
		if ((F_Diff<pMinSta->Freq_Diff) || (pStatInfo->Init==FALSE))
		{
			pMinSta->Freq_Diff = F_Diff;
			byChange |= BIT1;
#if(MOS_MSVC)
			Trace("Freq_Diff Min:%d",F_Diff);
#endif
		}
		if (bSta)
		{
			pDiffSum->Freq_Diff += F_Diff;
			pAvgSta->Freq_Diff = (uint16)(pDiffSum->Freq_Diff/pDiffSum->dwCnt);
#if(MOS_MSVC)
			Trace("Freq_Diff Avg:%d",MyDiffStatDat.tDiffDaySta.tAvgSta.Freq_Diff);
#endif
		}

		Get_Data_From_JC_Dbase(JC_DBASE_MMXU_U_UNBALANCE_WORDx1, (void *)&U_Unbalance, NULL);
		if ((U_Unbalance>pMaxSta->U_Unbalance) || (pStatInfo->Init==FALSE))
		{
			pMaxSta->U_Unbalance = U_Unbalance;
			byChange |= BIT0;
#if(MOS_MSVC)
			Trace("U_Unbalance Max:%u",U_Unbalance);
#endif
		}
		if ((U_Unbalance<pMinSta->U_Unbalance) || (pStatInfo->Init==FALSE))
		{
			pMinSta->U_Unbalance = U_Unbalance;
			byChange |= BIT1;
#if(MOS_MSVC)
			Trace("U_Unbalance Min:%u",U_Unbalance);
#endif
		}
		if (bSta)
		{
			pDiffSum->U_Unbalance += U_Unbalance;
			pAvgSta->U_Unbalance = (uint16)(pDiffSum->U_Unbalance/pDiffSum->dwCnt);
#if(MOS_MSVC)
			Trace("U_Unbalance Avg:%u",pAvgSta->U_Unbalance);
#endif
		}

		Get_Data_From_JC_Dbase(JC_DBASE_MMXU_I_UNBALANCE_WORDx1, (void *)&I_Unbalance, NULL);
		if ((I_Unbalance >pMaxSta->I_Unbalance) || (pStatInfo->Init==FALSE))
		{
			pMaxSta->I_Unbalance = I_Unbalance;
			byChange |= BIT0;
#if(MOS_MSVC)
			Trace("I_Unbalance Max:%u",I_Unbalance);
#endif
		}
		if ((I_Unbalance<pMinSta->I_Unbalance) || (pStatInfo->Init==FALSE))
		{
			pMinSta->I_Unbalance = I_Unbalance;
			byChange |= BIT1;
#if(MOS_MSVC)
			Trace("I_Unbalance Min:%u",I_Unbalance);
#endif
		}
		if (bSta)
		{
			pDiffSum->I_Unbalance += I_Unbalance;
			pAvgSta->I_Unbalance = (uint16)(pDiffSum->I_Unbalance/pDiffSum->dwCnt);
#if(MOS_MSVC)
			Trace("I_Unbalance Avg:%u",pAvgSta->I_Unbalance);
#endif
		}
		
		if (bSta)
		{
			if (nCnt)
			{
				Avg_Long /= nCnt;
				Avg_Short /= nCnt;
			}
			
			pDiffSum->Flicker_Long += Avg_Long;
			pAvgSta->Flicker_Long = (uint32)(pDiffSum->Flicker_Long/pDiffSum->dwCnt);
#if(MOS_MSVC)
			Trace("Flicker_Long Avg:%d",pAvgSta->Flicker_Long);
#endif
			
			pDiffSum->Flicker_Short += Avg_Short;
			pAvgSta->Flicker_Short = (uint32)(pDiffSum->Flicker_Short/pDiffSum->dwCnt);
#if(MOS_MSVC)
			Trace("Flicker_Short Avg:%d",pAvgSta->Flicker_Short);
#endif
		}

		Get_Data_From_JC_Dbase(JC_DBASE_MMXU_VOL_SEQ_WORDx3, (void *)U_Seq, NULL);
		Get_Data_From_JC_Dbase(JC_DBASE_MMXU_CUR_SEQ_INTx3, (void *)I_Seq, NULL);
		for(i=0;i<SEQUENCE_MAX;i++)
		{
			if((U_Seq[i]>pMaxSta->U_Seq[i]) || (pStatInfo->Init==FALSE))
			{
				pMaxSta->U_Seq[i] = U_Seq[i];
				pMaxSta->U_SeqTime[i] = sec_now;
				byChange |= BIT0;
#if(MOS_MSVC)
				Trace("%s U_Seq Max:%u",pSeq[i],U_Seq[i]);
#endif
			}
			
			if ((U_Seq[i]<pMinSta->U_Seq[i]) || (pStatInfo->Init==FALSE))
			{
				pMinSta->U_Seq[i] = U_Seq[i];
				pMinSta->U_SeqTime[i] = sec_now;
				byChange |= BIT1;
#if(MOS_MSVC)
				Trace("%s U_Seq Min:%u",pSeq[i],U_Seq[i]);
#endif
			}

			if((abs(I_Seq[i])>abs(pMaxSta->I_Seq[i])) || (pStatInfo->Init==FALSE))
			{
				pMaxSta->I_Seq[i] = I_Seq[i];
				pMaxSta->I_SeqTime[i] = sec_now;
				byChange |= BIT0;
#if(MOS_MSVC)
				Trace("%s I_Seq Max:%u",pSeq[i],I_Seq[i]);
#endif
			}
			
			if ((abs(I_Seq[i])<abs(pMinSta->I_Seq[i])) || (pStatInfo->Init==FALSE))
			{
				pMinSta->I_Seq[i] = I_Seq[i];
				pMinSta->I_SeqTime[i] = sec_now;
				byChange |= BIT1;
#if(MOS_MSVC)
				Trace("%s I_Seq Min:%u",pSeq[i],I_Seq[i]);
#endif
			}
			
			if (bSta)
			{
				pDiffSum->U_Seq[i] += U_Seq[i];
				pAvgSta->U_Seq[i] = (uint16)(pDiffSum->U_Seq[i]/pDiffSum->dwCnt);
#if(MOS_MSVC)
				Trace("%s U_Seq Avg:%u",pSeq[i],pAvgSta->U_Seq[i]);
#endif

				pDiffSum->I_Seq[i] += I_Seq[i];
				pAvgSta->I_Seq[i] = (int32)(pDiffSum->I_Seq[i]/pDiffSum->dwCnt);
#if(MOS_MSVC)
				Trace("%s I_Seq Avg:%u",pSeq[i],pAvgSta->I_Seq[i]);
#endif
			}
		}

		if (pStatInfo->Init == FALSE)
			pStatInfo->Init = TRUE;
	}

 	if(byChange & BIT0)
 		Set_Data_To_JC_Dbase(JC_DBASE_DIFF_STAT_DAY_MAX, (void *)&MyDiffStatDat.tDiffDaySta.tMaxSta,sizeof(tDIFFSTA));
 	
 	if(byChange & BIT1)
 		Set_Data_To_JC_Dbase(JC_DBASE_DIFF_STAT_DAY_MIN, (void *)&MyDiffStatDat.tDiffDaySta.tMinSta, sizeof(tDIFFSTA));

	if (bSta)
		Set_Data_To_JC_Dbase(JC_DBASE_DIFF_STAT_DAY_AVG, (void *)&MyDiffStatDat.tDiffDaySta.tAvgSta, sizeof(tDIFFSTA));
}
 
// 	偏差统计任务(秒任务)
void Task_DiffStat(uint32 sec_now)
{
 	_Task_DiffStat(sec_now,TRUE);
}

void ResetDiffStat(void)
{	
	memset(&MyDiffStatDat.tDiffDaySta,0,sizeof(tDIFFSTATINFO));
	Set_Data_To_JC_Dbase(JC_DBASE_DIFF_STAT_DAY_MAX, (void *)&MyDiffStatDat.tDiffDaySta.tMaxSta,sizeof(tDIFFSTA));	
	Set_Data_To_JC_Dbase(JC_DBASE_DIFF_STAT_DAY_MIN, (void *)&MyDiffStatDat.tDiffDaySta.tMinSta, sizeof(tDIFFSTA));	
	Set_Data_To_JC_Dbase(JC_DBASE_DIFF_STAT_DAY_AVG, (void *)&MyDiffStatDat.tDiffDaySta.tAvgSta, sizeof(tDIFFSTA));

	memset(&MyDiffStatDat.tDiffSum,0,sizeof(tDIFFSUM));
}

void Hook_Save_Diff_Stat_Dat(void)
{
	Safe_Write_Stat_Dat_To_FS(DiffStatFile, (uint8 *)&MyDiffStatDat, sizeof(tALLDIFFSTAT));
}

void PowerUp_Diff_Stat_Dat(void)
{
	if(Safe_Read_Stat_Dat_From_FS(DiffStatFile, (uint8 *)&MyDiffStatDat, sizeof(tALLDIFFSTAT)) == FALSE)
	{
		memset(&MyDiffStatDat, 0x00, sizeof(tALLDIFFSTAT));
		Trace("Read File %s Fail",DiffStatFile);
	}
}