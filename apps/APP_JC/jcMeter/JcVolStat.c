/*
	JcVolStat.c
	交采电压合格率统计
*/
#include "app_jc.h"
/* 电压合格率存储在文件中 */
static const char *VolStatFile = FOLDER_DATA_PATH"MyVolStat.dat";
/* 电压合格率数据 */
static tALLVOLSTAT MyVolStatDat;
/* 电压合格率清除标志位 */
static BOOL VolStatClrFlag[VOL_STAT_CLEAR_TYPE_MAX];
/* 清日电压合格率定时计数器 */
/*static*/ uint32 s_ClrVRunDayTimer;
/* 清月电压合格率定时计数器 */
/*static*/ uint32 s_ClrVRunMonTimer;

/*
	清电压合格率数据
*/
static void _Clear_VolStatDat( uint8 enum_type )
{
TTime tTime;
uint8 i;
	
    GetTime(&tTime);
	if(enum_type == VOL_STAT_CLEAR_TYPE_DAY)
	{	
		memset(MyVolStatDat.Udaystat, 0x00, sizeof(MyVolStatDat.Udaystat));	
		for(i = 0; i <= PH_NUM; i++)
        {
			Set_Data_To_JC_Dbase((uint8)(JC_DBASE_VOL_A_STAT_DAY_tVOLSTATINFOx1+i), (void *)&MyVolStatDat.Udaystat[i], sizeof(tVOLSTATINFO));
			MyVolStatDat.wDayStaCnt[i] = 0;
        }
	}
	else if(enum_type == VOL_STAT_CLEAR_TYPE_MON)
	{
		memset(MyVolStatDat.Umonstat, 0x00, sizeof(MyVolStatDat.Umonstat));
		for(i = 0; i <= PH_NUM; i++)
        {
			Set_Data_To_JC_Dbase((uint8)(JC_DBASE_VOL_A_STAT_MON_tVOLSTATINFOx1 + i), (void *)&MyVolStatDat.Umonstat[i], sizeof(tVOLSTATINFO));
			MyVolStatDat.wMonStaCnt[i] = 0;
        }
	}
}

/*
	清除电压合格率数据
*/
BOOL api_ClearVRunTimeNow( uint8 enum_type )
{
	if(enum_type >= VOL_STAT_CLEAR_TYPE_MAX)
	{
		return FALSE;
	}
	VolStatClrFlag[enum_type] = TRUE;
	return TRUE;
}

/*
	电压合格率数据转存到文件系统中(掉电时调用)
*/
void Hook_Save_Vol_Stat_Dat(void)
{
	Safe_Write_Stat_Dat_To_FS(VolStatFile, (uint8 *)&MyVolStatDat, sizeof(tALLVOLSTAT));
}

/*
	上电恢复电压合格率统计
*/
void PowerUp_Vol_Stat_Dat(void)
{
	uint8 byI;

	s_ClrVRunDayTimer = 0;
	s_ClrVRunMonTimer = 0;
	
	if(Safe_Read_Stat_Dat_From_FS(VolStatFile, (uint8 *)&MyVolStatDat, sizeof(tALLVOLSTAT)) == FALSE)
	{
		memset(&MyVolStatDat, 0x00, sizeof(tALLVOLSTAT));
		Trace("Read File %s Fail",VolStatFile);
	}
	
	for(byI=0;byI<=PH_NUM;byI++)
	{
		MyVolStatDat.up[byI] = 0;
		MyVolStatDat.down[byI] = 0;
	}
}

/*
	电压合格率任务(秒任务)
*/
static void _Task_VolStat(uint32 sec_now,BOOL bRecMM)
{
TMeterPara *pPara=pGetPara();
uint16 Vol[PH_NUM];
uint16 AvgVol;
uint8 nCnt;
uint8 i;
uint8 Mask;
uint32 dwMaxMonMins;
uint32 dwDiff;
uint32 dwSum;
TTime tTime;
	
	if (pPara->VolStatPara.uupVolt == 0)
		pPara->VolStatPara.uupVolt = (uint16)(pGetPara()->AcsPara.Un*130/100);
	
	if (pPara->VolStatPara.lldVolt == 0)
		pPara->VolStatPara.lldVolt = (uint16)(pGetPara()->AcsPara.Un*78/100);
	
	if (pPara->VolStatPara.upVolt == 0)
		pPara->VolStatPara.upVolt = (uint16)(pGetPara()->AcsPara.Un*107/100);
	
	if (pPara->VolStatPara.ldVolt == 0)
		pPara->VolStatPara.ldVolt = (uint16)(pGetPara()->AcsPara.Un*93/100);
	
	for(i=0;i<VOL_STAT_CLEAR_TYPE_MAX;i++)
	{
		if(VolStatClrFlag[i])
		{
			VolStatClrFlag[i] = FALSE;
			_Clear_VolStatDat(i);
		}
	}

	if (bRecMM)
	{
		if (MyVolStatDat.sec_tim == 0)
			MyVolStatDat.sec_tim = sec_now;
		else if (MyVolStatDat.sec_tim > sec_now)
			MyVolStatDat.sec_tim = (uint32)(sec_now/86400*86400);

		if((sec_now/60) != (MyVolStatDat.sec_tim/60))
		{			
			dwDiff = (uint32)((uint32)(sec_now/60) - (uint32)(MyVolStatDat.sec_tim/60));

			Get_Data_From_JC_Dbase(JC_DBASE_MMXU_VOL_WORDx3, (void *)Vol, NULL);

			MyVolStatDat.up[PH_NUM] = 0;
			MyVolStatDat.down[PH_NUM] = 0;
			AvgVol = 0;
			nCnt = 0;
			Mask = 0;
#if(MOS_MSVC)
			Trace("UpVol:%u-%u LdVol:%u-%u dwDiff:%u",pPara->VolStatPara.uupVolt,pPara->VolStatPara.upVolt,pPara->VolStatPara.lldVolt,pPara->VolStatPara.ldVolt,dwDiff);
#endif			
			for(i=0;i<PH_NUM;i++)
			{	
				if ((Vol[i]>=pPara->VolStatPara.lldVolt) && (Vol[i]<=pPara->VolStatPara.uupVolt))
				{
					if(i == 1)
					{
						if(pPara->stdVolt == 1000)								//三相三线不统计B相
							continue;
					}					
					
					AvgVol += Vol[i];
					nCnt += 1;

					if((Vol[i]<MyVolStatDat.Udaystat[PH_NUM].minVal) || (MyVolStatDat.Udaystat[PH_NUM].minValTime==0))
					{//最小
						MyVolStatDat.Udaystat[PH_NUM].minVal = Vol[i];
						MyVolStatDat.Udaystat[PH_NUM].minValTime = sec_now;
					}
					
					if((Vol[i]>MyVolStatDat.Udaystat[PH_NUM].maxVal) || (MyVolStatDat.Udaystat[PH_NUM].maxValTime==0))
					{//最大
						MyVolStatDat.Udaystat[PH_NUM].maxVal = Vol[i];
						MyVolStatDat.Udaystat[PH_NUM].maxValTime = sec_now;
					}
					
					if((Vol[i]<MyVolStatDat.Umonstat[PH_NUM].minVal) || (MyVolStatDat.Umonstat[PH_NUM].minValTime==0))
					{//月最小
						MyVolStatDat.Umonstat[PH_NUM].minVal	= Vol[i];
						MyVolStatDat.Umonstat[PH_NUM].minValTime = sec_now;
					}
					
					if((Vol[i]>MyVolStatDat.Umonstat[PH_NUM].maxVal) || (MyVolStatDat.Umonstat[PH_NUM].maxValTime==0))
					{//月最大
						MyVolStatDat.Umonstat[PH_NUM].maxVal = Vol[i];
						MyVolStatDat.Umonstat[PH_NUM].maxValTime = sec_now;
					}
									
					if((Vol[i]<MyVolStatDat.Udaystat[i].minVal) || (MyVolStatDat.Udaystat[i].minValTime==0))
					{//最小
						MyVolStatDat.Udaystat[i].minVal = Vol[i];
						MyVolStatDat.Udaystat[i].minValTime = sec_now;
					}
					
					if((Vol[i]>MyVolStatDat.Udaystat[i].maxVal) || (MyVolStatDat.Udaystat[i].maxValTime==0))
					{//最大
						MyVolStatDat.Udaystat[i].maxVal = Vol[i];
						MyVolStatDat.Udaystat[i].maxValTime = sec_now;
					}
					
					if((Vol[i]<MyVolStatDat.Umonstat[i].minVal) || (MyVolStatDat.Umonstat[i].minValTime==0))
					{//月最小
						MyVolStatDat.Umonstat[i].minVal	= Vol[i];
						MyVolStatDat.Umonstat[i].minValTime = sec_now;
					}
					
					if((Vol[i]>MyVolStatDat.Umonstat[i].maxVal) || (MyVolStatDat.Umonstat[i].maxValTime==0))
					{//月最大
						MyVolStatDat.Umonstat[i].maxVal = Vol[i];
						MyVolStatDat.Umonstat[i].maxValTime = sec_now;
					}
#if(MOS_MSVC)				
					Trace("Day[%u] Vol:%u Min:%u Max:%u",i,Vol[i],MyVolStatDat.Udaystat[i].minVal,MyVolStatDat.Udaystat[i].maxVal);
#endif
#if(MOS_MSVC)
					Trace("Mon[%u] Vol:%u Min:%u Max:%u",i,Vol[i],MyVolStatDat.Umonstat[i].minVal,MyVolStatDat.Umonstat[i].maxVal);
#endif
					if (Vol[i] > pPara->VolStatPara.upVolt)
					{
						MyVolStatDat.up[i] = 1;
						MyVolStatDat.up[PH_NUM] = 1;
					}
					else
						MyVolStatDat.up[i] = 0;
					
					if (Vol[i] < pPara->VolStatPara.ldVolt)
					{
						MyVolStatDat.down[i] = 1;
						MyVolStatDat.down[PH_NUM] = 1;
					}
					else
						MyVolStatDat.down[i] = 0;

					MyVolStatDat.Udaystat[i].run_mins += (uint16)dwDiff;
					if(MyVolStatDat.Udaystat[i].run_mins > 1440)
						MyVolStatDat.Udaystat[i].run_mins = 1440;
					
					if(MyVolStatDat.up[i])
						MyVolStatDat.Udaystat[i].overup_mins += dwDiff;
					else if(MyVolStatDat.down[i])
						MyVolStatDat.Udaystat[i].overdown_mins += dwDiff;
					else
						MyVolStatDat.Udaystat[i].pass_mins += (uint16)dwDiff;
					
					if(MyVolStatDat.Udaystat[i].overup_mins > MyVolStatDat.Udaystat[i].run_mins)
						MyVolStatDat.Udaystat[i].overup_mins = MyVolStatDat.Udaystat[i].run_mins;
					
					if(MyVolStatDat.Udaystat[i].overdown_mins > MyVolStatDat.Udaystat[i].run_mins)
						MyVolStatDat.Udaystat[i].overdown_mins = MyVolStatDat.Udaystat[i].run_mins;

					if(MyVolStatDat.Udaystat[i].pass_mins > MyVolStatDat.Udaystat[i].run_mins)
						MyVolStatDat.Udaystat[i].pass_mins = MyVolStatDat.Udaystat[i].run_mins;
#if(MOS_MSVC)				
					Trace("Day[%u] RunTime:%u UpTime:%u DownTime:%u",i,MyVolStatDat.Udaystat[i].run_mins,MyVolStatDat.Udaystat[i].overup_mins,MyVolStatDat.Udaystat[i].overdown_mins);
#endif				
					Sec2Time(sec_now,&tTime);
					dwMaxMonMins = GetMonMins(&tTime);
					MyVolStatDat.Umonstat[i].run_mins += (uint16)dwDiff;					
					if(MyVolStatDat.Umonstat[i].run_mins > dwMaxMonMins)
						MyVolStatDat.Umonstat[i].run_mins = dwMaxMonMins;
					
					if(MyVolStatDat.up[i])
						MyVolStatDat.Umonstat[i].overup_mins += (uint16)dwDiff;
					else if(MyVolStatDat.down[i])
						MyVolStatDat.Umonstat[i].overdown_mins += (uint16)dwDiff;
					else
						MyVolStatDat.Umonstat[i].pass_mins += (uint16)dwDiff;
					
					if(MyVolStatDat.Umonstat[i].overup_mins > MyVolStatDat.Umonstat[i].run_mins)
						MyVolStatDat.Umonstat[i].overup_mins = MyVolStatDat.Umonstat[i].run_mins;
					
					if(MyVolStatDat.Umonstat[i].overdown_mins > MyVolStatDat.Umonstat[i].run_mins)
						MyVolStatDat.Umonstat[i].overdown_mins = MyVolStatDat.Umonstat[i].run_mins;

					if(MyVolStatDat.Umonstat[i].pass_mins > MyVolStatDat.Umonstat[i].run_mins)
						MyVolStatDat.Umonstat[i].pass_mins = MyVolStatDat.Umonstat[i].run_mins;
#if(MOS_MSVC)
					Trace("Mon[%u] RunTime:%u UpTime:%u DownTime:%u",i,MyVolStatDat.Umonstat[i].run_mins,MyVolStatDat.Umonstat[i].overup_mins,MyVolStatDat.Umonstat[i].overdown_mins);
#endif
					dwSum = (uint32)(MyVolStatDat.Udaystat[i].avgVal*MyVolStatDat.wDayStaCnt[i]);
					dwSum += Vol[i];
					MyVolStatDat.wDayStaCnt[i] += 1;
					MyVolStatDat.Udaystat[i].avgVal = (uint16)(dwSum/MyVolStatDat.wDayStaCnt[i]);

					dwSum = (uint32)(MyVolStatDat.Umonstat[i].avgVal*MyVolStatDat.wMonStaCnt[i]);
					dwSum += Vol[i];
					MyVolStatDat.wMonStaCnt[i] += 1;
					MyVolStatDat.Umonstat[i].avgVal = (uint16)(dwSum/MyVolStatDat.wMonStaCnt[i]);

					Set_Data_To_JC_Dbase((uint8)(JC_DBASE_VOL_A_STAT_DAY_tVOLSTATINFOx1+i), (void *)&MyVolStatDat.Udaystat[i], sizeof(tVOLSTATINFO));	
					
					Set_Data_To_JC_Dbase((uint8)(JC_DBASE_VOL_A_STAT_MON_tVOLSTATINFOx1+i), (void *)&MyVolStatDat.Umonstat[i], sizeof(tVOLSTATINFO));
					
					Mask |= (uint8)(1<<i);
				}		
			}

			if (Mask)
			{
				MyVolStatDat.Udaystat[PH_NUM].run_mins += (uint16)dwDiff;
				if(MyVolStatDat.Udaystat[PH_NUM].run_mins > 1440)
					MyVolStatDat.Udaystat[PH_NUM].run_mins = 1440;
				
				MyVolStatDat.Umonstat[PH_NUM].run_mins += (uint16)dwDiff;
				if(MyVolStatDat.Umonstat[PH_NUM].run_mins > dwMaxMonMins)
					MyVolStatDat.Umonstat[PH_NUM].run_mins = dwMaxMonMins;
				
				if(MyVolStatDat.up[PH_NUM] || MyVolStatDat.down[PH_NUM])
				{
					if (MyVolStatDat.up[PH_NUM])
					{
						MyVolStatDat.Udaystat[PH_NUM].overup_mins += dwDiff;
						if(MyVolStatDat.Udaystat[PH_NUM].overup_mins > MyVolStatDat.Udaystat[PH_NUM].run_mins)
							MyVolStatDat.Udaystat[PH_NUM].overup_mins = MyVolStatDat.Udaystat[PH_NUM].run_mins;
						
						MyVolStatDat.Umonstat[PH_NUM].overup_mins += dwDiff;
						if(MyVolStatDat.Umonstat[PH_NUM].overup_mins > MyVolStatDat.Umonstat[PH_NUM].run_mins)
							MyVolStatDat.Umonstat[PH_NUM].overup_mins = MyVolStatDat.Umonstat[PH_NUM].run_mins;
					}
					
					if (MyVolStatDat.down[PH_NUM])
					{
						MyVolStatDat.Udaystat[PH_NUM].overdown_mins += dwDiff;
						if(MyVolStatDat.Udaystat[PH_NUM].overdown_mins > MyVolStatDat.Udaystat[PH_NUM].run_mins)
							MyVolStatDat.Udaystat[PH_NUM].overdown_mins = MyVolStatDat.Udaystat[PH_NUM].run_mins;				
						
						MyVolStatDat.Umonstat[PH_NUM].overdown_mins += dwDiff;
						if(MyVolStatDat.Umonstat[PH_NUM].overdown_mins > MyVolStatDat.Umonstat[PH_NUM].run_mins)
							MyVolStatDat.Umonstat[PH_NUM].overdown_mins = MyVolStatDat.Umonstat[PH_NUM].run_mins;
					}
				}
				else
				{
					MyVolStatDat.Udaystat[PH_NUM].pass_mins += (uint16)dwDiff;				
					if(MyVolStatDat.Udaystat[PH_NUM].pass_mins > MyVolStatDat.Udaystat[PH_NUM].run_mins)
						MyVolStatDat.Udaystat[PH_NUM].pass_mins = MyVolStatDat.Udaystat[PH_NUM].run_mins;
					
					MyVolStatDat.Umonstat[PH_NUM].pass_mins += (uint16)dwDiff;
					if(MyVolStatDat.Umonstat[PH_NUM].pass_mins > MyVolStatDat.Umonstat[PH_NUM].run_mins)
						MyVolStatDat.Umonstat[PH_NUM].pass_mins = MyVolStatDat.Umonstat[PH_NUM].run_mins;
				}
				
#if(MOS_MSVC)
				Trace("Mon RunTime:%u UpTime:%u DownTime:%u",MyVolStatDat.Umonstat[PH_NUM].run_mins,MyVolStatDat.Umonstat[PH_NUM].overup_mins,MyVolStatDat.Umonstat[PH_NUM].overdown_mins);
#endif			
				if (nCnt)
					AvgVol /= nCnt;
				
				dwSum = (uint32)(MyVolStatDat.Udaystat[PH_NUM].avgVal*MyVolStatDat.wDayStaCnt[PH_NUM]);
				dwSum += AvgVol;
				MyVolStatDat.wDayStaCnt[PH_NUM] += 1;
				MyVolStatDat.Udaystat[PH_NUM].avgVal = (uint16)(dwSum/MyVolStatDat.wDayStaCnt[PH_NUM]);
				
				dwSum = (uint32)(MyVolStatDat.Umonstat[PH_NUM].avgVal*MyVolStatDat.wMonStaCnt[PH_NUM]);
				dwSum += AvgVol;
				MyVolStatDat.wMonStaCnt[PH_NUM] += 1;
				MyVolStatDat.Umonstat[PH_NUM].avgVal = (uint16)(dwSum/MyVolStatDat.wMonStaCnt[PH_NUM]);
				
				Set_Data_To_JC_Dbase((uint8)(JC_DBASE_VOL_A_STAT_DAY_tVOLSTATINFOx1+PH_NUM), (void *)&MyVolStatDat.Udaystat[PH_NUM], sizeof(tVOLSTATINFO));
				Set_Data_To_JC_Dbase((uint8)(JC_DBASE_VOL_A_STAT_MON_tVOLSTATINFOx1+PH_NUM), (void *)&MyVolStatDat.Umonstat[PH_NUM], sizeof(tVOLSTATINFO));
				
				MyVolStatDat.sec_tim = sec_now;
			}
		}
	}		
}

/*
	电压合格率任务(秒任务)
*/
void Task_VolStat(uint32 sec_now)
{
static uint32 dwOldDaySave=0;
uint32 dwTmp=sec_now-MyVolStatDat.sec_tim;
TTime tTime;

	if(dwOldDaySave==0)
		dwOldDaySave = MyVolStatDat.sec_tim/86400*1440;

	if((sec_now/60) != (MyVolStatDat.sec_tim/60))
	{
		if(dwTmp >= 120)
		{
			TTime toldTime;
			Sec2Time(MyVolStatDat.sec_tim,&toldTime);

			Sec2Time(sec_now,&tTime);
			
			if(sec_now > MyVolStatDat.sec_tim)
			{//往后对时
				if((tTime.wYear != toldTime.wYear)||(tTime.Mon != toldTime.Mon))
				{//过日且过月
					//保存上日、上月数据				
					if(MyVolStatDat.sec_tim%86400)//上次没有存贮过(过零点1分钟以内复位掉电时MyVolStatDat.sec_tim不会刷新,会导致上电再重写该日数据)
					{
						_Task_VolStat((MyVolStatDat.sec_tim+86399)/86400*86400,FALSE);
						saveDBDataHGV((MyVolStatDat.sec_tim+86399)/86400*86400,0x50040200,1);
					}
					dwOldDaySave	= (MyVolStatDat.sec_tim+86399)/86400*1440;					
					
					toldTime.Day	= 1;
					toldTime.Hour	= 0;
					toldTime.Min	= 0;
					toldTime.Sec	= 0;	
					toldTime.Mon++;
					if(toldTime.Mon > 12)
					{
						toldTime.Mon	= 1;
						toldTime.wYear++;
					}
					_Task_VolStat(Time2Sec(&toldTime),FALSE);
					saveDBDataHGV(Time2Sec(&toldTime),0x50060200,1);
					dwOldDaySave	= Time2Sec(&toldTime)/60;					
					
					if((toldTime.Mon != tTime.Mon) ||(toldTime.wYear != tTime.wYear))
					{
						tTime.Day	= 1;
						tTime.Hour	= 0;
						tTime.Min	= 0;
						tTime.Sec	= 0;					
						_Task_VolStat(Time2Sec(&tTime),FALSE);
						saveDBDataHGV(Time2Sec(&tTime),0x50040200,1);
						saveDBDataHGV(Time2Sec(&tTime),0x50060200,1);
						dwOldDaySave = (uint32)(Time2Sec(&tTime)/60);						
					}
				}
				else if(tTime.Day != toldTime.Day)
				{//过日
					if(MyVolStatDat.sec_tim%86400)
					{
						_Task_VolStat((MyVolStatDat.sec_tim+86399)/86400*86400,FALSE);
						saveDBDataHGV((MyVolStatDat.sec_tim+86399)/86400*86400,0x50040200,1);
					}
					dwOldDaySave	= (MyVolStatDat.sec_tim+86399)/86400*1440;
				}
			}
			else
			{
				if((tTime.wYear != toldTime.wYear)||(tTime.Mon != toldTime.Mon))
				{//跨月
					tTime.Day	= 1;
					tTime.Hour	= 0;
					tTime.Min	= 0;
					tTime.Sec	= 0;
					_Task_VolStat((Time2Sec(&tTime)/86400)*86400,FALSE);
					_Clear_VolStatDat(VOL_STAT_CLEAR_TYPE_MON);
				}
			}
			//跨多日!!!!!!!!!!!
			if(dwOldDaySave != ((sec_now/86400)*1440))
			{
				_Task_VolStat((sec_now/86400)*86400,FALSE);
				saveDBDataHGV((sec_now/86400)*86400,0x50040200,1);				
				dwOldDaySave= (uint32)((sec_now/86400)*1440);				
			}
			MyVolStatDat.sec_tim = sec_now;
		}
	}
	//当前
	_Task_VolStat(sec_now,TRUE);
	if((uint32)(sec_now/60-dwOldDaySave)>=1440)
	{
		saveDBDataHGV((sec_now/86400)*86400,0x50040200,1);
		dwOldDaySave	= (sec_now/86400)*1440;
		Min2Time(dwOldDaySave,&tTime);
		if(tTime.Day == 1)
			saveDBDataHGV((sec_now/86400)*86400,0x50060200,1);
	}
}

void ResetVolStat(void)
{
	uint8 byPh;
	for (byPh=0;byPh<=PH_NUM;byPh++)
	{
		memset(&MyVolStatDat.Udaystat[byPh],0,sizeof(tVOLSTATINFO));
		MyVolStatDat.wDayStaCnt[byPh] = 0;
		MyVolStatDat.wMonStaCnt[byPh] = 0;
		Set_Data_To_JC_Dbase((uint8)(JC_DBASE_VOL_A_STAT_DAY_tVOLSTATINFOx1+byPh), (void *)&MyVolStatDat.Udaystat[byPh], sizeof(tVOLSTATINFO));	
		memset(&MyVolStatDat.Umonstat[byPh],0,sizeof(tVOLSTATINFO));
		Set_Data_To_JC_Dbase((uint8)(JC_DBASE_VOL_A_STAT_MON_tVOLSTATINFOx1+byPh), (void *)&MyVolStatDat.Umonstat[byPh], sizeof(tVOLSTATINFO));	
	}
}