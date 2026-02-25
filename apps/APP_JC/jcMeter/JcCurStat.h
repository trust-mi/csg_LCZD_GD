/*
	JcCurStat.h
	交采电流极值统计
*/

#ifndef JcCurStat_H
#define JcCurStat_H

typedef struct
{
	int32			minVal[PH_NUM+1];				//最小值
	uint32			minValTime[PH_NUM+1];			//最小值发生时间
	int32			maxVal[PH_NUM+1];				//最大值
	uint32			maxValTime[PH_NUM+1];			//最大值发生时间
	uint32			avgVal[PH_NUM+1];				//平均值
}tCURSTATINFO;

typedef struct
{
	tCURSTATINFO	tCurDayMM;						//电流日极值统计
	tCURSTATINFO	tCurMonMM;						//电流月极值统计
	uint16			wDayStaCnt[PH_NUM+1];			//日统计总次数
	uint16			wMonStaCnt[PH_NUM+1];			//月统计总次数
	uint32			dwLastStatTime;					//最近一次统计时间
	uint32			dwLastSaveTime;					//最近一次存储时间
}tALLCURSTAT;

void Task_CurStat(uint32 sec_now);
void ResetCurStat(void);
void Hook_Save_Cur_Stat_Dat(void);
void PowerUp_Cur_Stat_Dat(void);
#endif


