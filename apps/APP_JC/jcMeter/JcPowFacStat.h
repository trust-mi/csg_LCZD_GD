/*
	JcPowStat.h
	交采功率极值统计
*/

#ifndef JcPowFacStat_H
#define JcPowFacStat_H

typedef struct
{
	int16			minVal[PH_NUM+1];					//最小值
	uint32			minValTime[PH_NUM+1];				//最小值发生时间
	int16			maxVal[PH_NUM+1];					//最大值
	uint32			maxValTime[PH_NUM+1];				//最大值发生时间
}tPFSTATINFO;

typedef struct
{
	tPFSTATINFO		tPowFacDayMM;						//功率因数日极值
	tPFSTATINFO		tPowFacMonMM;						//功率因数月极值
	uint32			dwLastSaveTime;						//最近一次存储时间
}tALLPFSTAT;

void Task_PowFacStat(uint32 sec_now);
void ResetPowFacStat(void);
void Hook_Save_PowFac_Stat_Dat(void);
void PowerUp_PowFac_Stat_Dat(void);
#endif


