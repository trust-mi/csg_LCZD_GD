/*
	JcPowStat.c
	交采功率极值统计
*/
#include "app_jc.h"
static const char *PowStatFile = FOLDER_DATA_PATH"MyPowStat.dat";
static tALLPOWSTAT MyPowStatDat;

/*
	功率统计任务(秒任务)
*/
static void _Task_PowStat(uint32 sec_now,BOOL bRecMM)
{
TMeterPara *pPara=pGetPara();
int32 Pow[PH_NUM+1];
int32 nPower;
uint8 i,byChange;
uint32 dwTmp;
TTime tNowTime;
TTime tTime;
	
	if (MyPowStatDat.dwLastSaveTime == 0)
		MyPowStatDat.dwLastSaveTime = (uint32)(sec_now/86400*86400);
	else if (MyPowStatDat.dwLastSaveTime > sec_now)
	{	
		memset(&MyPowStatDat.tActivePowDayMM,0,sizeof(tPOWSTATINFO));
		Set_Data_To_JC_Dbase(JC_DBASE_AC_POW_STAT_DAY_MMx4, (void *)&MyPowStatDat.tActivePowDayMM,sizeof(tPOWSTATINFO));
		memset(&MyPowStatDat.tReActivePowDayMM,0,sizeof(tPOWSTATINFO));
		Set_Data_To_JC_Dbase(JC_DBASE_RE_POW_STAT_DAY_MMx4, (void *)&MyPowStatDat.tReActivePowDayMM,sizeof(tPOWSTATINFO));
		
		Sec2Time(sec_now,&tNowTime);
		Sec2Time(MyPowStatDat.dwLastSaveTime,&tTime);
		if ((tNowTime.wYear!=tTime.wYear) || (tNowTime.Mon!=tTime.Mon))
		{
			memset(&MyPowStatDat.tActivePowMonMM,0,sizeof(tPOWSTATINFO));
			Set_Data_To_JC_Dbase(JC_DBASE_AC_POW_STAT_MON_MMx4, (void *)&MyPowStatDat.tActivePowMonMM, sizeof(tPOWSTATINFO));			
			memset(&MyPowStatDat.tReActivePowMonMM,0,sizeof(tPOWSTATINFO));
			Set_Data_To_JC_Dbase(JC_DBASE_RE_POW_STAT_MON_MMx4, (void *)&MyPowStatDat.tReActivePowMonMM, sizeof(tPOWSTATINFO));
		}
		
		MyPowStatDat.dwLastSaveTime = (uint32)(sec_now/86400*86400);
	}

	dwTmp = (uint32)(sec_now-MyPowStatDat.dwLastSaveTime);
	if(dwTmp >= 86400)
	{
		SavePowStatic(sec_now,0x50040200);

		memset(&MyPowStatDat.tActivePowDayMM,0,sizeof(tPOWSTATINFO));
		Set_Data_To_JC_Dbase(JC_DBASE_AC_POW_STAT_DAY_MMx4, (void *)&MyPowStatDat.tActivePowDayMM,sizeof(tPOWSTATINFO));
		memset(&MyPowStatDat.tReActivePowDayMM,0,sizeof(tPOWSTATINFO));
		Set_Data_To_JC_Dbase(JC_DBASE_RE_POW_STAT_DAY_MMx4, (void *)&MyPowStatDat.tReActivePowDayMM,sizeof(tPOWSTATINFO));
		
		Sec2Time(sec_now,&tNowTime);
		Sec2Time(MyPowStatDat.dwLastSaveTime,&tTime);
		if ((tNowTime.wYear!=tTime.wYear) || (tNowTime.Mon!=tTime.Mon))
		{
			if (tNowTime.Day == 1)
				SavePowStatic(sec_now,0x50060200);

			memset(&MyPowStatDat.tActivePowMonMM,0,sizeof(tPOWSTATINFO));
			Set_Data_To_JC_Dbase(JC_DBASE_AC_POW_STAT_MON_MMx4, (void *)&MyPowStatDat.tActivePowMonMM, sizeof(tPOWSTATINFO));			
			memset(&MyPowStatDat.tReActivePowMonMM,0,sizeof(tPOWSTATINFO));
			Set_Data_To_JC_Dbase(JC_DBASE_RE_POW_STAT_MON_MMx4, (void *)&MyPowStatDat.tReActivePowMonMM, sizeof(tPOWSTATINFO));
		}
		MyPowStatDat.dwLastSaveTime	= (uint32)(sec_now/86400*86400);
	}

	if(bRecMM)
	{
		byChange = 0;
		Get_Data_From_JC_Dbase(JC_DBASE_MMXU_P_INTx4, (void *)Pow, NULL);
		for(i=0;i<(uint8)(PH_NUM+1);i++)
		{			
			if(i == 1)
			{
				if(pPara->stdVolt == 1000)
					continue;											//三相三线不统计B相
			}
			
			if (pPara->stdVolt == 2200)									//按照额定电压*启动电流(15mA)计算
			{				
				if (i == 3)
					nPower = 99;
				else
					nPower = 33;
			}
			else if (pPara->stdVolt == 1000)								//按照额定电压*启动电流(15mA)计算(A、C)
			{				
				if (i == 3)
					nPower = 30;
				else
					nPower = 15;
			}
			else														//按照额定电压*启动电流(15mA)计算
			{				
				if (i == 3)
					nPower = 25;
				else
					nPower = 8;
			}
			if (abs(Pow[i]) < nPower)
				continue;			
			
#if(MOS_MSVC)
			Trace("Day AcPow[%u]:%u Min[%u]:%u Max[%u]:%u ",i,Pow[i],i,MyPowStatDat.tActivePowDayMM.minVal[i],i,MyPowStatDat.tActivePowDayMM.maxVal[i]);
#endif
			if((abs(Pow[i])<abs(MyPowStatDat.tActivePowDayMM.minVal[i])) || (MyPowStatDat.tActivePowDayMM.minValTime[i]==0))
			{//日最小
				MyPowStatDat.tActivePowDayMM.minVal[i] = Pow[i];
				MyPowStatDat.tActivePowDayMM.minValTime[i] = sec_now;	
				byChange	|= BIT0;
			}
			if((abs(Pow[i])>abs(MyPowStatDat.tActivePowDayMM.maxVal[i])) || (MyPowStatDat.tActivePowDayMM.maxValTime[i]==0))
			{//日最大
				MyPowStatDat.tActivePowDayMM.maxVal[i] = Pow[i];
				MyPowStatDat.tActivePowDayMM.maxValTime[i] = sec_now;
				byChange	|= BIT0;
			}			
			
#if(MOS_MSVC)
			Trace("Mon AcPow[%u]:%u Min[%u]:%u Max[%u]:%u",i,Pow[i],i,MyPowStatDat.tActivePowMonMM.minVal[i],i,MyPowStatDat.tActivePowMonMM.maxVal[i]);
#endif
			if((abs(Pow[i])<abs(MyPowStatDat.tActivePowMonMM.minVal[i])) || (MyPowStatDat.tActivePowMonMM.minValTime[i]==0))
			{//月最小
				MyPowStatDat.tActivePowMonMM.minVal[i]		= Pow[i];
				MyPowStatDat.tActivePowMonMM.minValTime[i]	= sec_now;
				byChange	|= BIT1;
			}
			if((abs(Pow[i])>abs(MyPowStatDat.tActivePowMonMM.maxVal[i])) || (MyPowStatDat.tActivePowMonMM.maxValTime[i]==0))
			{//月最大
				MyPowStatDat.tActivePowMonMM.maxVal[i]		= Pow[i];
				MyPowStatDat.tActivePowMonMM.maxValTime[i]	= sec_now;
				byChange	|= BIT1;
			}			
		}
		
		Get_Data_From_JC_Dbase(JC_DBASE_MMXU_Q_INTx4, (void *)Pow, NULL);
		for(i=0;i<(uint8)(PH_NUM+1);i++)
		{			
			if(i == 1)
			{
				if(pPara->stdVolt == 1000)
					continue;											//三相三线不统计B相
			}			
			
#if(MOS_MSVC)
			Trace("Day RePow[%u]:%u Min[%u]:%u Max[%u]:%u ",i,Pow[i],i,MyPowStatDat.tReActivePowDayMM.minVal[i],i,MyPowStatDat.tActivePowDayMM.maxVal[i]);
#endif
			if((abs(Pow[i])<abs(MyPowStatDat.tReActivePowDayMM.minVal[i])) || (MyPowStatDat.tReActivePowDayMM.minValTime[i]==0))
			{//日最小
				MyPowStatDat.tReActivePowDayMM.minVal[i]		= Pow[i];
				MyPowStatDat.tReActivePowDayMM.minValTime[i] = sec_now;	
				byChange	|= BIT2;
			}
			if((abs(Pow[i])>abs(MyPowStatDat.tReActivePowDayMM.maxVal[i])) || (MyPowStatDat.tReActivePowDayMM.maxValTime[i]==0))
			{//日最大
				MyPowStatDat.tReActivePowDayMM.maxVal[i]		= Pow[i];
				MyPowStatDat.tReActivePowDayMM.maxValTime[i] = sec_now;
				byChange	|= BIT2;
			}			
			
#if(MOS_MSVC)
			Trace("Mon RePow[%u]:%u Min[%u]:%u Max[%u]:%u",i,Pow[i],i,MyPowStatDat.tReActivePowMonMM.minVal[i],i,MyPowStatDat.tReActivePowMonMM.maxVal[i]);
#endif
			if((abs(Pow[i])<abs(MyPowStatDat.tReActivePowMonMM.minVal[i])) || (MyPowStatDat.tReActivePowMonMM.minValTime[i]==0))
			{//月最小
				MyPowStatDat.tReActivePowMonMM.minVal[i]		= Pow[i];
				MyPowStatDat.tReActivePowMonMM.minValTime[i] = sec_now;
				byChange	|= BIT3;
			}
			if((abs(Pow[i])>abs(MyPowStatDat.tReActivePowMonMM.maxVal[i])) || (MyPowStatDat.tReActivePowMonMM.maxValTime[i]==0))
			{//月最大						
				MyPowStatDat.tReActivePowMonMM.maxVal[i]		= Pow[i];
				MyPowStatDat.tReActivePowMonMM.maxValTime[i] = sec_now;
				byChange	|= BIT3;
			}		
		}
	}

	if(byChange & BIT0)
		Set_Data_To_JC_Dbase(JC_DBASE_AC_POW_STAT_DAY_MMx4, (void *)&MyPowStatDat.tActivePowDayMM,sizeof(tPOWSTATINFO));
	
	if(byChange & BIT1)
		Set_Data_To_JC_Dbase(JC_DBASE_AC_POW_STAT_MON_MMx4, (void *)&MyPowStatDat.tActivePowMonMM, sizeof(tPOWSTATINFO));
	
	if(byChange & BIT2)
		Set_Data_To_JC_Dbase(JC_DBASE_RE_POW_STAT_DAY_MMx4, (void *)&MyPowStatDat.tReActivePowDayMM,sizeof(tPOWSTATINFO));
	
	if(byChange & BIT3)
		Set_Data_To_JC_Dbase(JC_DBASE_RE_POW_STAT_MON_MMx4, (void *)&MyPowStatDat.tReActivePowMonMM, sizeof(tPOWSTATINFO));
}

/*
	功率极值统计任务(秒任务)
*/
void Task_PowStat(uint32 sec_now)
{
	_Task_PowStat(sec_now,TRUE);
}

void ResetPowStat(void)
{
	memset(&MyPowStatDat.tActivePowDayMM,0,sizeof(tPOWSTATINFO));
	Set_Data_To_JC_Dbase(JC_DBASE_AC_POW_STAT_DAY_MMx4, (void *)&MyPowStatDat.tActivePowDayMM,sizeof(tPOWSTATINFO));
	memset(&MyPowStatDat.tActivePowMonMM,0,sizeof(tPOWSTATINFO));
	Set_Data_To_JC_Dbase(JC_DBASE_AC_POW_STAT_MON_MMx4, (void *)&MyPowStatDat.tActivePowMonMM, sizeof(tPOWSTATINFO));
	memset(&MyPowStatDat.tReActivePowDayMM,0,sizeof(tPOWSTATINFO));
	Set_Data_To_JC_Dbase(JC_DBASE_RE_POW_STAT_DAY_MMx4, (void *)&MyPowStatDat.tReActivePowDayMM,sizeof(tPOWSTATINFO));
	memset(&MyPowStatDat.tReActivePowMonMM,0,sizeof(tPOWSTATINFO));
	Set_Data_To_JC_Dbase(JC_DBASE_RE_POW_STAT_MON_MMx4, (void *)&MyPowStatDat.tReActivePowMonMM, sizeof(tPOWSTATINFO));
}

void Hook_Save_Pow_Stat_Dat(void)
{
	Safe_Write_Stat_Dat_To_FS(PowStatFile, (uint8 *)&MyPowStatDat, sizeof(tALLPOWSTAT));
}

void PowerUp_Pow_Stat_Dat(void)
{
	if(Safe_Read_Stat_Dat_From_FS(PowStatFile, (uint8 *)&MyPowStatDat, sizeof(tALLPOWSTAT)) == FALSE)
	{
		memset(&MyPowStatDat, 0x00, sizeof(tALLPOWSTAT));
		Trace("Read File %s Fail",PowStatFile);
	}
}