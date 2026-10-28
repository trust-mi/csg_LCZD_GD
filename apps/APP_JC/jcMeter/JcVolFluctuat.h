///////////////////////////////////////////////////////////////
//	文 件 名 :JcVolFluctuat.h
//	文件功能 :电压波动计算与统计
//	作    者 :张顺
//	创建时间 :2025年10月12日
//	项目名称 :Apps
//	操作系统 : 
//	备    注 :
//	历史记录 : 
///////////////////////////////////////////////////////////////
#ifndef JcVolFluctuat_H
#define JcVolFluctuat_H

#define MAX_ARRAY_NUM									96

typedef struct  
{
	uint16			minVal;								//最小值
	uint16			maxVal;								//最大值
	uint32			Fluctuat;							//波动量
}tVOLFLUCTUAT;

typedef struct{

	uint32 maxVal;										//最大值
	uint32 maxValTime;									//最大值发生时间
	uint32 minVal;										//最小值
	uint32 minValTime;									//最小值发生时间
	uint32 avgVal;										//平均值
	uint32 rateVal;										//95%值
}tVOLFLUCTUATMM;

typedef struct
{
	tVOLFLUCTUAT	tVolFluctuat[PH_NUM];				//当前波动数据
	tVOLFLUCTUATMM	tVolFluctuatDay[PH_NUM];			//日波动数据
	tVOLFLUCTUATMM	tVolFluctuatMon[PH_NUM];			//月波动数据
	uint16			wDayStatCnt[PH_NUM];				//日统计次数
	uint16			wMonStatCnt[PH_NUM];				//月统计次数
	uint32			dwLastStatTime;						//最近一次统计时间
	uint32			dwLastSaveTime;						//最近一次存储时间
	uint8			byInit;								//初始化标志
}tVOLFLUCTSTAT;

void Task_VolFluctuat(uint32 sec_now);
void ResetVolFluctuat(void);
void Hook_Save_Vol_Fluc_Stat_Dat(void);
void PowerUp_Vol_Fluc_Stat_Dat(void);
#endif


