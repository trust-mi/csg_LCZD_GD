#ifndef _Demand_h
#define _Demand_h
#include "__def.h"
#include "oopType.h"
#include "mcj698.h"

enum{
	DEMAND_CLASS_ACTIVE_POS		=	0,
	DEMAND_CLASS_ACTIVE_NEG		=	1,
	DEMAND_CLASS_APPARENT_POS	=	2,
	DEMAND_CLASS_APPARENT_NEG	=	3,
	DEMAND_CLASS_REACTIVE_I		=	4,
	DEMAND_CLASS_REACTIVE_II	=	5,
	DEMAND_CLASS_REACTIVE_III	=	6,
	DEMAND_CLASS_REACTIVE_IV	=	7,
	DEMAND_CLASS_MAX			=	8,
};

enum{
	DEMAND_CLASS_COMB_REACTIVE_1 =	0,
	DEMAND_CLASS_COMB_REACTIVE_2,
	DEMAND_CLASS_COMB_MAX,
};

enum{
	DEMAND_RATE_ALL			=	0,		/* 总费率 */
	DEMAND_RATE_SPLIT		=	1,		/* 分费率 */
	DEMAND_RATE_MAX			=	2,
};

enum{
	DEMAND_TYPE_ACTIVE		=	0,		/* 有功类 */
	DEMAND_TYPE_REACTIVE,				/* 无功类 */
	DEMAND_TYPE_APPARENT,				/* 视在类 */
	DEMAND_TYPE_MAX,
};

enum{
	DEMAND_PARA_PERIOD_min_15	=	0,
	DEMAND_PARA_SLIP_CNT_sec_60,
	DEMAND_PARA_MAX,
};

typedef struct{
	int32 XL_max;
	uint32 tim_sec;
}tOneXLDB;

typedef struct{
	uint8 min_cnt;
	uint16 sec_cnt;
	uint16 run_sec;
	uint32 PQS_sum;
	uint32 PQS_slip[60];   //最大支持60分钟需量周期
}tDemandTmp;

typedef struct{
	/* 最大需量数据库 */
	tOneXLDB XL[PH_NUM+1][OOP_FULL_RATES][DEMAND_CLASS_MAX];
	/* 需量记录序号(一直加) */
	uint32 XL_Record_No;
	/* 最近一次需量清零时间 */
	uint32 LastClearTime;
	/* 校验 */
	uint32 crc32;
}tDemandMaxDbase;

typedef struct{
	//RAM上的最大总需量
	tOneXLDB TotalDemand[PH_NUM+1][DEMAND_CLASS_MAX];
	
	//RAM上的最大当前费率需量
	tOneXLDB RatioDemand[PH_NUM+1][DEMAND_CLASS_MAX];
	
	//冻结周期内最大需量
	tOneXLDB FreezePeriodDemand[PH_NUM+1][DEMAND_CLASS_MAX];	
}TDemandRam;

enum{
	DEMAND_CLR_RAM			=		0,
	DEMAND_CLR_ALL			=		1,
	DEMAND_CLR_TYPE_ALL,
};

/*	需量运算任务 */
void Task_Demand_Run(uint32 dwSecs);

/*	期间需量任务 */
void Task_Demand_InterVal_Freeze(void);

/*	掉电转存需量数据库文件 */
void Hook_Save_XL_File(void);

/*	读最大需量实时数据库(暂时未添加分相值) */
BOOL Read_MaxDemand_dbase(uint8 xl_class, uint8 ph, uint8 rate, tOneXLDB *MaxXL);

/*	需量清零.外部调用函数 */
void api_ClrDemand(uint8 enum_type);

/*	需量计算初始化 */
void api_InitDemand(void);

/*	重新计算组合无功需量 */
void ReCalcCombDemand(void);

/*	重新计算需量 */
void ReCalcDemand(void);
#endif



