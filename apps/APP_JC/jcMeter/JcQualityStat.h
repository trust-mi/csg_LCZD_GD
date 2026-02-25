//////////////////////////////////////////////////////////////////////////
//	文 件 名 :JcQualityStat.h
//	文件功能 :电能质量统计
//	作    者 :张顺
//	创建时间 :2025年12月10日
//	项目名称 :Apps
//	操作系统 : 
//	备    注 :
//	历史记录 : 
//////////////////////////////////////////////////////////////////////////
#ifndef JcQualityStat_H
#define JcQualityStat_H

typedef struct
{
	uint16	minDuration;												//持续时间最小值
	uint32	minDurationTime;											//持续时间最小值发生时间
	uint16	maxDuration;												//持续时间最大值
	uint32	maxDurationTime;											//持续时间最大值发生时间
	uint16	maxValue;													//电压最大值
	uint32	maxValueTime;												//电压最大值发生时间
	uint32	Freq;														//频次
}tQUALITYSTATINFO;

typedef struct
{
	tQUALITYSTATINFO	tVolUpDayStat[PH_NUM];							//电压暂升日统计
	tQUALITYSTATINFO	tVolUpMonStat[PH_NUM];							//电压暂升月统计
	tQUALITYSTATINFO	tVolDownDayStat[PH_NUM];						//电压暂降日统计
	tQUALITYSTATINFO	tVolDownMonStat[PH_NUM];						//电压暂降月统计
	tQUALITYSTATINFO	tVolBreakDayStat[PH_NUM];						//电压中断日统计
	tQUALITYSTATINFO	tVolBreakMonStat[PH_NUM];						//电压中断日统计
	uint32				dwLastSaveTime;									//最近一次存储时间
}tQUALITYSTAT;

void Task_QualityStat(uint32 sec_now);
void ResetQualityStat(void);
void Hook_Save_Quality_Stat_Dat(void);
void PowerUp_Quality_Stat_Dat(void);
void Load_Default_Quality_Para(TMeterPara *pPara);
#endif