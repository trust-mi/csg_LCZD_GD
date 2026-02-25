//////////////////////////////////////////////////////////////////////////
//	文 件 名 :JcVolAberStat.h
//	文件功能 :电压畸变越限统计
//	作    者 :张顺
//	创建时间 :2025年10月24日
//	项目名称 :Apps
//	操作系统 : 
//	备    注 :
//	历史记录 : 
//////////////////////////////////////////////////////////////////////////
#ifndef JcVolAberStat_H
#define JcVolAberStat_H

typedef struct
{
	uint16			maxVal;												//最大值
	uint32			maxValTime;											//最大值发生时间
	uint16			minVal;												//最小值
	uint32			minValTime;											//最小值发生时间
	uint16			runMins;											//监测时间
	uint16			upMins;												//越上限时间
}tABERSTATINFO;

typedef struct
{
	tABERSTATINFO	tAberDayStat[PH_NUM+1];								//畸变越限日统计
	tABERSTATINFO	tAberMonStat[PH_NUM+1];								//畸变越限月统计
	uint8			up[PH_NUM+1];										//越限标志
	uint32			dwLastStatTime;										//最近一次统计时间
	uint32			dwLastSaveTime;										//最近一次存储时间
}tABERSTAT;

void Task_VolAberStat(uint32 sec_now);
void Load_Default_Vol_Aber_Para(TMeterPara *pPara);
void Sync_dbCenter_Vol_Aber_Para_To_RAM(uint32 dwOad);
void ResetVolAberStat(void);
void Hook_Save_Vol_Aber_Stat_Dat(void);
void PowerUp_Vol_Aber_Stat_Dat(void);
#endif


