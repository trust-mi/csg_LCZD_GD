/*
	JcVolStat.h
	交采电压合格率统计
*/

#ifndef JcVolStat_H
#define JcVolStat_H

enum
{
	VOL_STAT_CLEAR_TYPE_DAY						=	0,
	VOL_STAT_CLEAR_TYPE_MON,
	VOL_STAT_CLEAR_TYPE_MAX,
};

typedef struct
{
	uint16 run_mins;								//电压监测时间
	uint16 overup_mins;								//电压超上限时间
	uint16 overdown_mins;							//电压超下限时间
	uint16 pass_mins;								//合格时间	
	uint16 maxVal;									//最高电压
	uint32 maxValTime;								//最高电压出现时刻
	uint16 minVal;									//最低电压
	uint32 minValTime;								//最低电压出现时刻
	uint16 avgVal;									//平均电压
}tVOLSTATINFO;

typedef struct
{
	/* 电压日合格率 */
	tVOLSTATINFO Udaystat[PH_NUM+1];
	/* 电压月合格率 */
	tVOLSTATINFO Umonstat[PH_NUM+1];
	uint32 sec_tim;
	uint8 up[PH_NUM+1];	
	uint8 down[PH_NUM+1];
	uint16 wDayStaCnt[PH_NUM+1];					//日统计总次数
	uint16 wMonStaCnt[PH_NUM+1];					//月统计总次数
}tALLVOLSTAT;

/*
	清除电压合格率数据
*/
BOOL api_ClearVRunTimeNow( uint8 enum_type );

/*
	电压合格率数据转存到文件系统中(掉电时调用)
*/
void Hook_Save_Vol_Stat_Dat(void);

/*
	电压合格率任务
*/
void Task_VolStat(uint32 sec_now);

/*
	上电恢复电压合格率统计
*/
void PowerUp_Vol_Stat_Dat(void);

/*
	初始化电压合格率统计数据
*/
void ResetVolStat(void);
#endif


