/*
	JcPfSecStat.h
	功率因数区段统计
*/

#ifndef JcPfSecStat_H
#define JcPfSecStat_H

typedef struct
{
	uint16			runMins;											//监测时间
	uint16			Mins[10];											//越限时间
}tSECSTATINFO;

typedef struct
{
	tSECSTATINFO	tDaySecSta[PH_NUM+1];								//越限日统计
	tSECSTATINFO	tMonSecSta[PH_NUM+1];								//越限月统计
	uint32			dwLastStatTime;										//最近一次统计时间
	uint32			dwLastSaveTime;										//最近一次存储时间
}tPFSECSTAT;

void Task_PfSecStat(uint32 sec_now);
void Load_Default_Pf_Sec_Para(TMeterPara *pPara);
void Sync_dbCenter_Pf_Sec_Para_To_RAM(uint32 dwOad);
void ResetPfSecStat(void);
void Hook_Save_PfSec_Stat_Dat(void);
void PowerUp_PfSec_Stat_Dat(void);
#endif


