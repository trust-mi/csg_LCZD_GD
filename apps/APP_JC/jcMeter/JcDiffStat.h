/*
	JcDiffStat.h
	交采偏差统计
*/

#ifndef JcDiffStat_H
#define JcDiffStat_H

typedef struct
{
	int16			Vol_Diff[PH_NUM];									//A/B/C 相电压偏差
	int16			Freq_Diff;											//频率偏差
	uint16			U_Unbalance;										//电压不平衡度
	uint16			U_Pos;												//正序电压
	uint16			U_Neg;												//负序电压
	uint16			U_Zero;												//零序电压
	uint16			I_Unbalance;										//电流不平衡度
	uint16			I_Pos;												//正序电流
	uint16			I_Neg;												//负序电流
	uint16			I_Zero;												//零序电流	
	uint32			Flicker_Short;										//短时闪变
	uint32			Flicker_Long;										//长时闪变
	uint16			Vol_Aber[PH_NUM];									//A/B/C 相电压总畸变率
	uint16			Cur_Aber[PH_NUM];									//A/B/C 相电流总畸变率
}tDIFFSTA;

typedef struct
{
	tDIFFSTA		tMaxSta;											//最大值统计
	tDIFFSTA		tMinSta;											//最小值统计
	tDIFFSTA		tAvgSta;											//平均值统计
	BOOL			Init;												//初始化标识
}tDIFFSTATINFO;

typedef struct
{
	int32			Vol_Diff[PH_NUM];									//A/B/C 相电压偏差
	int32			Freq_Diff;											//频率偏差
	uint32			U_Unbalance;										//电压不平衡度
	uint32			U_Pos;												//正序电压
	uint32			U_Neg;												//负序电压
	uint32			U_Zero;												//零序电压
	uint32			I_Unbalance;										//电流不平衡度
	uint32			I_Pos;												//正序电流
	uint32			I_Neg;												//负序电流
	uint32			I_Zero;												//零序电流	
	DLONG			Flicker_Short;										//短时闪变
	DLONG			Flicker_Long;										//长时闪变
	uint32			Vol_Aber[PH_NUM];									//A/B/C 相电压总畸变率
	uint32			Cur_Aber[PH_NUM];									//A/B/C 相电流总畸变率
	uint32			dwCnt;
}tDIFFSUM;

typedef struct
{
	tDIFFSTATINFO	tDiffDaySta;										//偏差统计
	tDIFFSUM		tDiffSum;											//偏差累加
	uint32			dwLastSaveTime;										//最近一次存储时间
	uint32			dwLastStatTime;										//最近一次统计时间
}tALLDIFFSTAT;

void Task_DiffStat(uint32 sec_now);
void ResetDiffStat(void);
void Hook_Save_Diff_Stat_Dat(void);
void PowerUp_Diff_Stat_Dat(void);
#endif


