//////////////////////////////////////////////////////////////////////////
//	文 件 名 :JcHarmStat.h
//	文件功能 :谐波统计
//	作    者 :张顺
//	创建时间 :2025年10月17日
//	项目名称 :Apps
//	操作系统 : 
//	备    注 :
//	历史记录 : 
//////////////////////////////////////////////////////////////////////////
#ifndef JcHarmStat_H
#define JcHarmStat_H

typedef struct
{
	int16 Max[HAMONIC_ANYSIS_NUM];										//最大值
	uint32 MaxTime[HAMONIC_ANYSIS_NUM];									//最大值发生时间
	int16 Min[HAMONIC_ANYSIS_NUM];										//最小值
	uint32 MinTime[HAMONIC_ANYSIS_NUM];									//最小值发生时间
	int16 Avg[HAMONIC_ANYSIS_NUM];										//平均值
	int16 Rate[HAMONIC_ANYSIS_NUM];										//95%值
}tHARMSTATINFO;

typedef struct  
{
	tHARMSTATINFO DayStat[PH_NUM];										//日统计值
	uint32 DayCnt[PH_NUM][HAMONIC_ANYSIS_NUM];							//日统计次数
	tHARMSTATINFO MonStat[PH_NUM];										//月统计值
	uint32 MonCnt[PH_NUM][HAMONIC_ANYSIS_NUM];							//月统计次数
	uint32 dwLastSaveTime;												//最近一次存储时间
	uint32 dwLastStatTime;												//最近一次统计时间
}tHARMSTAT;
void Task_VolHarmStat(uint32 sec_now);
void Task_CurHarmStat(uint32 sec_now);
void ResetVolHarmStat(void);
void ResetCurHarmStat(void);
void Hook_Save_Vol_Harm_Stat_Dat(void);
void PowerUp_Vol_Harm_Stat_Dat(void);
void Hook_Save_Cur_Harm_Stat_Dat(void);
void PowerUp_Cur_Harm_Stat_Dat(void);
#endif