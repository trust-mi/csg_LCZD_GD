///////////////////////////////////////////////////////////////
//	文 件 名 :JcPowFacStat.c
//	文件功能 :交采功率因数极值统计
//	作    者 :张顺
//	创建时间 :2024年4月18日
//	项目名称 :Apps
//	操作系统 : 
//	备    注 :
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_jc.h"
static const char *PfStatFile = FOLDER_DATA_PATH"MyPfStat.dat";
static tALLPFSTAT MyPfStatDat;

static void _Task_PowFacStat(uint32 sec_now,BOOL bRecMM)
{
TMeterPara *pPara=pGetPara();
int16 Pf[PH_NUM+1];
uint8 i,byChange;
uint32 dwTmp;
TTime tNowTime;
TTime tTime;
	
	if (MyPfStatDat.dwLastSaveTime == 0)
		MyPfStatDat.dwLastSaveTime = (uint32)(sec_now/86400*86400);
	else if (MyPfStatDat.dwLastSaveTime > sec_now)
	{
		memset(&MyPfStatDat.tPowFacDayMM,0,sizeof(tPFSTATINFO));
		Set_Data_To_JC_Dbase(JC_DBASE_PF_STAT_DAY_MMx4, (void *)&MyPfStatDat.tPowFacDayMM,sizeof(tPFSTATINFO));
		
		Sec2Time(sec_now,&tNowTime);
		Sec2Time(MyPfStatDat.dwLastSaveTime,&tTime);
		if ((tNowTime.wYear!=tTime.wYear) || (tNowTime.Mon!=tTime.Mon))
		{
			memset(&MyPfStatDat.tPowFacMonMM,0,sizeof(tPFSTATINFO));
			Set_Data_To_JC_Dbase(JC_DBASE_PF_STAT_MON_MMx4, (void *)&MyPfStatDat.tPowFacMonMM, sizeof(tPFSTATINFO));
		}
		
		MyPfStatDat.dwLastSaveTime = (uint32)(sec_now/86400*86400);
	}

	dwTmp = (uint32)(sec_now-MyPfStatDat.dwLastSaveTime);
	if(dwTmp >= 86400)
	{
		SavePowFacStatic(sec_now,0x50040200);

		memset(&MyPfStatDat.tPowFacDayMM,0,sizeof(tPFSTATINFO));
		Set_Data_To_JC_Dbase(JC_DBASE_PF_STAT_DAY_MMx4, (void *)&MyPfStatDat.tPowFacDayMM,sizeof(tPFSTATINFO));
		
		Sec2Time(sec_now,&tNowTime);
		Sec2Time(MyPfStatDat.dwLastSaveTime,&tTime);
		if ((tNowTime.wYear!=tTime.wYear) || (tNowTime.Mon!=tTime.Mon))
		{
			if (tNowTime.Day == 1)
				SavePowFacStatic(sec_now,0x50060200);

			memset(&MyPfStatDat.tPowFacMonMM,0,sizeof(tPFSTATINFO));
			Set_Data_To_JC_Dbase(JC_DBASE_PF_STAT_MON_MMx4, (void *)&MyPfStatDat.tPowFacMonMM, sizeof(tPFSTATINFO));
		}
		MyPfStatDat.dwLastSaveTime = (uint32)(sec_now/86400*86400);
	}
	if(bRecMM)
	{
		byChange = 0;
		Get_Data_From_JC_Dbase(JC_DBASE_MMXU_PF_SHORTx4, (void *)Pf, NULL);
		for(i=0;i<(uint8)(PH_NUM+1);i++)
		{
			if(i == 1)
			{
				if(pPara->stdVolt == 1000)
					continue;											//三相三线不统计B相
			}
			
#if(MOS_MSVC)
			Trace("Day Pf[%u]:%u Min[%u] %u:%u Max[%u] %u:%u ",i,Pf[i],i,MyPfStatDat.tPowFacDayMM.minVal[i],MyPfStatDat.tPowFacDayMM.minValTime[i],i,MyPfStatDat.tPowFacDayMM.maxVal[i],MyPfStatDat.tPowFacDayMM.maxValTime[i]);
#endif
			if((abs(Pf[i])<abs(MyPfStatDat.tPowFacDayMM.minVal[i])) || (MyPfStatDat.tPowFacDayMM.minValTime[i]==0))
			{//日最小
				MyPfStatDat.tPowFacDayMM.minVal[i]		= Pf[i];
				MyPfStatDat.tPowFacDayMM.minValTime[i]	= sec_now;
				byChange	|= BIT0;
			}
			if((abs(Pf[i])>abs(MyPfStatDat.tPowFacDayMM.maxVal[i])) || (MyPfStatDat.tPowFacDayMM.maxValTime[i]==0))
			{//日最大
				MyPfStatDat.tPowFacDayMM.maxVal[i]		= Pf[i];
				MyPfStatDat.tPowFacDayMM.maxValTime[i]	= sec_now;
				byChange	|= BIT0;
			}
			
#if(MOS_MSVC)
			Trace("Mon PowFac[%u]:%u Min[%u]:%u Max[%u]:%u",i,Pf[i],i,MyPfStatDat.tPowFacMonMM.minVal[i],i,MyPfStatDat.tPowFacMonMM.maxVal[i]);
#endif
			if((abs(Pf[i])<abs(MyPfStatDat.tPowFacMonMM.minVal[i])) || (MyPfStatDat.tPowFacMonMM.minValTime[i]==0))
			{//月最小
				MyPfStatDat.tPowFacMonMM.minVal[i]		= Pf[i];
				MyPfStatDat.tPowFacMonMM.minValTime[i]	= sec_now;
				byChange	|= BIT1;
			}
			if((abs(Pf[i])>abs(MyPfStatDat.tPowFacMonMM.maxVal[i])) || (MyPfStatDat.tPowFacMonMM.maxValTime[i]==0))
			{//月最大
				MyPfStatDat.tPowFacMonMM.maxVal[i]		= Pf[i];
				MyPfStatDat.tPowFacMonMM.maxValTime[i]	= sec_now;
				byChange	|= BIT1;
			}
		}	
	}

	if(byChange & BIT0)
		Set_Data_To_JC_Dbase(JC_DBASE_PF_STAT_DAY_MMx4, (void *)&MyPfStatDat.tPowFacDayMM,sizeof(tPFSTATINFO));
	
	if(byChange & BIT1)
		Set_Data_To_JC_Dbase(JC_DBASE_PF_STAT_MON_MMx4, (void *)&MyPfStatDat.tPowFacMonMM, sizeof(tPFSTATINFO));
}

/*
	功率因素极值统计任务(秒任务)
*/
void Task_PowFacStat(uint32 sec_now)
{
	_Task_PowFacStat(sec_now,TRUE);
}

void ResetPowFacStat(void)
{
	memset(&MyPfStatDat.tPowFacDayMM,0,sizeof(tPFSTATINFO));
	Set_Data_To_JC_Dbase(JC_DBASE_PF_STAT_DAY_MMx4, (void *)&MyPfStatDat.tPowFacDayMM,sizeof(tPFSTATINFO));
	memset(&MyPfStatDat.tPowFacMonMM,0,sizeof(tPFSTATINFO));
	Set_Data_To_JC_Dbase(JC_DBASE_PF_STAT_MON_MMx4, (void *)&MyPfStatDat.tPowFacMonMM, sizeof(tPFSTATINFO));
}

void Hook_Save_PowFac_Stat_Dat(void)
{
	Safe_Write_Stat_Dat_To_FS(PfStatFile, (uint8 *)&MyPfStatDat, sizeof(tALLPFSTAT));
}

void PowerUp_PowFac_Stat_Dat(void)
{
	if(Safe_Read_Stat_Dat_From_FS(PfStatFile, (uint8 *)&MyPfStatDat, sizeof(tALLPFSTAT)) == FALSE)
	{
		memset(&MyPfStatDat, 0x00, sizeof(tALLPFSTAT));
		Trace("Read File %s Fail",PfStatFile);
	}
}