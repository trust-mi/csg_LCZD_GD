///////////////////////////////////////////////////////////////
//	文 件 名 :JcCurStat.c
//	文件功能 :电流极值统计
//	作    者 :张顺
//	创建时间 :2024年4月18日
//	项目名称 :Apps
//	操作系统 : 
//	备    注 :
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_jc.h"
static const char *CurStatFile = FOLDER_DATA_PATH"MyCurStatDat.dat";
static tALLCURSTAT MyCurStatDat;

/*	电流极值统计任务(秒任务) */
static void _Task_CurStat(uint32 sec_now,BOOL bRecMM)
{
TMeterPara *pPara=pGetPara();
int32 Cur[PH_NUM+1];
uint32 dwTmp;
uint8 i,byChange;
TTime tNowTime;
TTime tTime;
BOOL bRc;
	
	if (MyCurStatDat.dwLastSaveTime == 0)
		MyCurStatDat.dwLastSaveTime = (uint32)(sec_now/86400*86400);
	else if (MyCurStatDat.dwLastSaveTime > sec_now)
	{
		memset(&MyCurStatDat.tCurDayMM,0,sizeof(tCURSTATINFO));
		memset(MyCurStatDat.wDayStaCnt,0,sizeof(MyCurStatDat.wDayStaCnt));
		Set_Data_To_JC_Dbase(JC_DBASE_CUR_STAT_DAY_MMx3, (void *)&MyCurStatDat.tCurDayMM, sizeof(tCURSTATINFO));
		
		Sec2Time(sec_now,&tNowTime);
		Sec2Time(MyCurStatDat.dwLastSaveTime,&tTime);
		if ((tNowTime.wYear!=tTime.wYear) || (tNowTime.Mon!=tTime.Mon))
		{			
			memset(&MyCurStatDat.tCurMonMM,0,sizeof(tCURSTATINFO));
			memset(MyCurStatDat.wMonStaCnt,0,sizeof(MyCurStatDat.wMonStaCnt));
			Set_Data_To_JC_Dbase(JC_DBASE_CUR_STAT_MON_MMx3, (void *)&MyCurStatDat.tCurMonMM, sizeof(tCURSTATINFO));
		}

		MyCurStatDat.dwLastSaveTime = (uint32)(sec_now/86400*86400);
	}

	dwTmp = (uint32)(sec_now-MyCurStatDat.dwLastSaveTime);
	if(dwTmp >= 86400)
	{
		SaveCurStatic(sec_now,0x50040200);

		memset(&MyCurStatDat.tCurDayMM,0,sizeof(tCURSTATINFO));
		memset(MyCurStatDat.wDayStaCnt,0,sizeof(MyCurStatDat.wDayStaCnt));
		Set_Data_To_JC_Dbase(JC_DBASE_CUR_STAT_DAY_MMx3, (void *)&MyCurStatDat.tCurDayMM, sizeof(tCURSTATINFO));
		
		Sec2Time(sec_now,&tNowTime);
		Sec2Time(MyCurStatDat.dwLastSaveTime,&tTime);
		if ((tNowTime.wYear!=tTime.wYear) || (tNowTime.Mon!=tTime.Mon))
		{
			if (tNowTime.Day == 1)
				SaveCurStatic(sec_now,0x50060200);
			
			memset(&MyCurStatDat.tCurMonMM,0,sizeof(tCURSTATINFO));
			memset(MyCurStatDat.wMonStaCnt,0,sizeof(MyCurStatDat.wMonStaCnt));
			Set_Data_To_JC_Dbase(JC_DBASE_CUR_STAT_MON_MMx3, (void *)&MyCurStatDat.tCurMonMM, sizeof(tCURSTATINFO));
		}
		MyCurStatDat.dwLastSaveTime = (uint32)(sec_now/86400*86400);
	}
	
	Get_Data_From_JC_Dbase(JC_DBASE_MMXU_CUR_INTx3, (void *)Cur, NULL);
	Get_Data_From_JC_Dbase(JC_DBASE_MMXU_CUR_ZERO_INTx1, (void *)&Cur[PH_N], NULL);	//零序电流
	if(bRecMM)
	{
		if (MyCurStatDat.dwLastStatTime == 0)
			MyCurStatDat.dwLastStatTime = (uint32)(sec_now/60*60);
		else if (MyCurStatDat.dwLastStatTime > sec_now)
			MyCurStatDat.dwLastStatTime = (uint32)(sec_now/60*60);

		if ((uint32)(sec_now-MyCurStatDat.dwLastStatTime) >= 60)
		{
			MyCurStatDat.dwLastStatTime = (uint32)(sec_now/60*60);
			bRc = TRUE;
		}
		else
			bRc = FALSE;

		byChange = 0;
		for(i=0;i<(uint8)(PH_NUM+1);i++)
		{			
			if(i == 1)
			{
				if(pPara->stdVolt == 1000)
					continue;											//三相三线不统计B相
			}
			if (abs(Cur[i]) < 15)
				continue;												//小于启动电流不统计(15mA)		
			
#if(MOS_MSVC)
			Trace("Day I[%u]:%u Min[%u] %u:%u Max[%u] %u:%u ",i,Cur[i],i,MyCurStatDat.tCurDayMM.minVal[i],MyCurStatDat.tCurDayMM.minValTime[i],i,MyCurStatDat.tCurMonMM.maxVal[i],MyCurStatDat.tCurMonMM.maxValTime[i]);
#endif			

			if((abs(Cur[i])<abs(MyCurStatDat.tCurDayMM.minVal[i])) || (MyCurStatDat.tCurDayMM.minValTime[i]==0))
			{//日最小
				MyCurStatDat.tCurDayMM.minVal[i]		= Cur[i];
				MyCurStatDat.tCurDayMM.minValTime[i]	= sec_now;	
				byChange	|= BIT0;
			}

			if((abs(Cur[i])>abs(MyCurStatDat.tCurDayMM.maxVal[i])) || (MyCurStatDat.tCurDayMM.maxValTime[i]==0))
			{//日最大
				MyCurStatDat.tCurDayMM.maxVal[i]		= Cur[i];
				MyCurStatDat.tCurDayMM.maxValTime[i]	= sec_now;
				byChange	|= BIT0;
			}		
			
#if(MOS_MSVC)
			Trace("Mon I[%u]:%u Min[%u]:%u Max[%u]:%u",i,Cur[i],i,MyCurStatDat.tCurMonMM.minVal[i],i,MyCurStatDat.tCurMonMM.maxVal[i]);
#endif
			if((abs(Cur[i])<abs(MyCurStatDat.tCurMonMM.minVal[i])) || (MyCurStatDat.tCurMonMM.minValTime[i]==0))
			{//月最小
				MyCurStatDat.tCurMonMM.minVal[i]		= Cur[i];
				MyCurStatDat.tCurMonMM.minValTime[i]	= sec_now;
				byChange	|= BIT1;
			}
			if((abs(Cur[i])>abs(MyCurStatDat.tCurMonMM.maxVal[i])) || (MyCurStatDat.tCurMonMM.maxValTime[i]==0))
			{//月最大
				
				MyCurStatDat.tCurMonMM.maxVal[i]		= Cur[i];
				MyCurStatDat.tCurMonMM.maxValTime[i]	= sec_now;
				byChange	|= BIT1;				
			}
			
			if (bRc)
			{
				dwTmp = (uint32)(MyCurStatDat.tCurDayMM.avgVal[i]*MyCurStatDat.wDayStaCnt[i]);
				dwTmp += abs(Cur[i]);
				MyCurStatDat.wDayStaCnt[i] += 1;
				MyCurStatDat.tCurDayMM.avgVal[i] = (uint32)(dwTmp/MyCurStatDat.wDayStaCnt[i]);
				byChange	|= BIT0;
				
				dwTmp = (uint32)(MyCurStatDat.tCurMonMM.avgVal[i]*MyCurStatDat.wMonStaCnt[i]);
				dwTmp += abs(Cur[i]);
				MyCurStatDat.wMonStaCnt[i] += 1;
				MyCurStatDat.tCurMonMM.avgVal[i] = (uint32)(dwTmp/MyCurStatDat.wMonStaCnt[i]);
				byChange	|= BIT1;
			}
		}

		if(byChange & BIT0)
			Set_Data_To_JC_Dbase(JC_DBASE_CUR_STAT_DAY_MMx3, (void *)&MyCurStatDat.tCurDayMM, sizeof(tCURSTATINFO));
		
		if(byChange & BIT1)
			Set_Data_To_JC_Dbase(JC_DBASE_CUR_STAT_MON_MMx3, (void *)&MyCurStatDat.tCurMonMM, sizeof(tCURSTATINFO));
	}
}

/*	电流极值统计任务(秒任务) */
void Task_CurStat(uint32 sec_now)
{
	_Task_CurStat(sec_now,TRUE);
}

void ResetCurStat(void)
{
	memset(&MyCurStatDat.tCurDayMM,0,sizeof(tCURSTATINFO));
	memset(MyCurStatDat.wDayStaCnt,0,sizeof(MyCurStatDat.wDayStaCnt));
	Set_Data_To_JC_Dbase(JC_DBASE_CUR_STAT_DAY_MMx3, (void *)&MyCurStatDat.tCurDayMM, sizeof(tCURSTATINFO));

	memset(&MyCurStatDat.tCurMonMM,0,sizeof(tCURSTATINFO));
	memset(MyCurStatDat.wMonStaCnt,0,sizeof(MyCurStatDat.wMonStaCnt));
	Set_Data_To_JC_Dbase(JC_DBASE_CUR_STAT_MON_MMx3, (void *)&MyCurStatDat.tCurMonMM, sizeof(tCURSTATINFO));
}

void Hook_Save_Cur_Stat_Dat(void)
{
	Safe_Write_Stat_Dat_To_FS(CurStatFile, (uint8 *)&MyCurStatDat, sizeof(tALLCURSTAT));
}

void PowerUp_Cur_Stat_Dat(void)
{
	if(Safe_Read_Stat_Dat_From_FS(CurStatFile, (uint8 *)&MyCurStatDat, sizeof(tALLCURSTAT)) == FALSE)
	{
		memset(&MyCurStatDat, 0x00, sizeof(tALLCURSTAT));
		Trace("Read File %s Fail",CurStatFile);
	}
}