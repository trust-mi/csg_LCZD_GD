#ifndef _ALMSTAT_H_
#define _ALMSTAT_H_

typedef enum
{
    ALMSTAT_LOSSPH=0,				//断相
	ALMSTAT_LOSSVAL,				//失压
	ALMSTAT_LOSSCUR,				//失流
	ALMSTAT_MAX,					
}TAlmStatType;

//断相
typedef struct{
	uint8			flag;			//告警标志0-总123分相
	uint32			count[4];		//次数
	uint32			accTime[4];		//累计时间
	uint32			sTime[4];		//发生时间
	uint32			eTime[4];		//结束时间
}TLossPhInfo;

typedef struct{
	TLossPhInfo		day;			//日
	TLossPhInfo		mon;			//月
}TLossPh;

//失压
typedef struct{
	uint8			flag;			//告警标志
	uint32			count[4];		//次数

	uint32			accTime[4];		//累计时间
	uint32			sTime[4];		//发生时间
	uint32			eTime[4];		//结束时间

	uint32			accEnergy[4];	//正反有功、组合12无功电能
	uint32			sEnergy[4];		//发生时刻电能
}TLossValInfo;

typedef struct{
	TLossValInfo	day;			//日
	TLossValInfo	mon;			//月
}TLossVal;

//失流
typedef struct{
	uint8			flag;			//告警标志
	uint32			count[4];		//次数
	uint32			accTime[4];		//累计时间
	uint32			sTime[4];		//发生时间
	uint32			eTime[4];		//结束时间
	uint32			accEnergy[4];	//正反有功、组合12无功电能
	uint32			sEnergy[4];		//发生时刻电能
}TLossCurInfo;

typedef struct{
	TLossCurInfo	day;			//日
	TLossCurInfo	mon;			//月
}TLossCur;

typedef struct{
	uint32			imagicB;
	uint32			lastDayTime;	//上次日时间
	uint32			lastMonTime;	//上次月

	TLossPh			lossPh;			//断相
	TLossVal		lossVal;		//失压
	TLossCur		lossCur;		//失流
	uint32			imagicE;
}TAlmSta;

void Task_almStat(uint32 sec_now);
void ResetAlmStat(void);
void PowerUp_alm_Stat_Dat(void);
void Hook_Save_alm_Stat_Dat(void);

void almsta_start(uint8 type,uint8 ph,uint32 sTime);
void almsta_end(uint8 type,uint8 ph,uint32 eTime,uint8 saveType);
void almsta_energy(uint8 type);

BOOL almsta_get(uint8 type,BOOL bDay,HPARA hInfo);
void almsta_dealData(uint8 type,uint32 nowTime,HPARA hData);
#endif
