//////////////////////////////////////////////////////////////////////////
//	文 件 名 :JcFreqStat.h
//	文件功能 :频率越限统计
//	作    者 :张顺
//	创建时间 :2025年10月23日
//	项目名称 :Apps
//	操作系统 : 
//	备    注 :
//	历史记录 : 
//////////////////////////////////////////////////////////////////////////
#ifndef JcFreqStat_H
#define JcFreqStat_H

typedef struct
{
	uint16			minVal;												//最小值
	uint32			minValTime;											//最小值发生时间
	uint16			maxVal;												//最大值
	uint32			maxValTime;											//最大值发生时间
	uint16			runMins;											//监测时间
	uint16			upMins;												//超上限时间
	uint16			loMins;												//超下限时间
	uint16			passMins;											//合格时间
}tFREQSTATINFO;

typedef struct
{
	tFREQSTATINFO	tFreqDaySta;										//日频率合格率统计
	tFREQSTATINFO	tFreqMonSta;										//月流不平衡度统计
	uint32			dwLastStatTime;										//最近一次统计时间
	uint32			dwLastSaveTime;										//最近一次存储时间
}tFREQSTAT;

void Task_FreqStat(uint32 sec_now);
void Load_Default_Freq_Para(TMeterPara *pPara);
void ResetFreqStat(void);
void Hook_Save_Freq_Stat_Dat(void);
void PowerUp_Freq_Stat_Dat(void);
#endif


