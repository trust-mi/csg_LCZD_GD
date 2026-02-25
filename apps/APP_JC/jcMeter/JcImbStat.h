/*
	JcImbStat.h
	不平衡度越限统计
*/

#ifndef JcImbStat_H
#define JcImbStat_H

typedef struct
{
	uint16			minVal;												//最小值
	uint32			minValTime;											//最小值发生时间
	uint16			maxVal;												//最大值
	uint32			maxValTime;											//最大值发生时间
	uint16			avgVal;												//平均值
	uint16			runMins;											//监测时间
	uint16			upMins;												//超上限时间
}tIMBSTATINFO;

typedef struct
{
	tIMBSTATINFO	tVolImbDaySta;										//电压不平衡度统计
	tIMBSTATINFO	tCurImbDaySta;										//电流不平衡度统计
	tIMBSTATINFO	tVolImbMonSta;										//电压不平衡度统计
	tIMBSTATINFO	tCurImbMonSta;										//电流不平衡度统计
	uint16			wVolDayStaCnt;										//日电压统计总次数
	uint16			wCurDayStaCnt;										//日电流统计总次数
	uint16			wVolMonStaCnt;										//月电压统计总次数
	uint16			wCurMonStaCnt;										//月电流统计总次数
	uint32			dwLastStatTime;										//最近一次统计时间
	uint32			dwLastSaveTime;										//最近一次存储时间
}tIMBSTAT;

void Task_ImbStat(uint32 sec_now);
void Load_Default_Imb_Para(TMeterPara *pPara);
void Sync_dbCenter_Imb_Para_To_RAM(uint32 dwOad);
void ResetImbStat(void);
void Hook_Save_Imb_Stat_Dat(void);
void PowerUp_Imb_Stat_Dat(void);
#endif


