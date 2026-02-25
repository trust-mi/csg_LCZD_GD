//////////////////////////////////////////////////////////////////////////
//	文 件 名 :JcFlickStat.h
//	文件功能 :闪变越限统计
//	作    者 :张顺
//	创建时间 :2025年10月23日
//	项目名称 :Apps
//	操作系统 : 
//	备    注 :
//	历史记录 : 
//////////////////////////////////////////////////////////////////////////
#ifndef JcFlickStat_H
#define JcFlickStat_H

typedef struct
{
	uint32			minVal;												//最小值
	uint32			minValTime;											//最小值发生时间
	uint32			maxVal;												//最大值
	uint32			maxValTime;											//最大值发生时间
	uint32			avgVal;												//平均值
	uint32			rateVal;											//95%值
	uint16			runMins;											//监测时间
	uint16			upMins;												//超上限时间
}tFLICKSTATINFO;

typedef struct
{
	tFLICKSTATINFO	tFlickDayStat[PH_NUM];								//闪变越限日统计
	tFLICKSTATINFO	tFlickMonStat[PH_NUM];								//闪变越限日统计
	uint16			wDayStaCnt[PH_NUM];									//日总次数
	uint16			wMonStaCnt[PH_NUM];									//月总次数
	uint32			dwLastStatTime;										//最近一次统计时间
	uint32			dwLastSaveTime;										//最近一次存储时间
}tFLICKSTAT;

void Task_FlickStat(uint32 sec_now);
void Load_Default_Flick_Para(TMeterPara *pPara);
void Sync_dbCenter_Flick_Para_To_RAM(uint32 dwOad);
void ResetFlickStat(void);
void Hook_Save_Flick_Stat_Dat(void);
void PowerUp_Flick_Stat_Dat(void);
#endif


