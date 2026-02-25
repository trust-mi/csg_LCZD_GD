/*
	JcPowStat.h
	交采功率极值统计
*/

#ifndef JcPowStat_H
#define JcPowStat_H

typedef struct
{
	int32			minVal[PH_NUM+1];					//最小值
	uint32			minValTime[PH_NUM+1];				//最小值发生时间
	int32			maxVal[PH_NUM+1];					//最大值
	uint32			maxValTime[PH_NUM+1];				//最大值发生时间
}tPOWSTATINFO;

typedef struct
{
	tPOWSTATINFO	tActivePowDayMM;					//有功功率日极值
	tPOWSTATINFO	tActivePowMonMM;					//有功功率月极值
	tPOWSTATINFO	tReActivePowDayMM;					//无功功率日极值
	tPOWSTATINFO	tReActivePowMonMM;					//无功功率月极值
	uint32			dwLastSaveTime;						//最近一次存储时间
}tALLPOWSTAT;

void Task_PowStat(uint32 sec_now);
void ResetPowStat(void);
void Hook_Save_Pow_Stat_Dat(void);
void PowerUp_Pow_Stat_Dat(void);
#endif


