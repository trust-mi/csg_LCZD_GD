/*
	jcMeterRate.h
	交采费率相关
*/

#ifndef jcMeterRate_h
#define jcMeterRate_h


enum{
	SWITCH_FREEZE_BY_TWO_TIM_ZONE			=	0,
	SWITCH_FREEZE_BY_TWO_DAY_PERIOD			=	1,
	SWITCH_FREEZE_MAX,
};
extern uint8 CurrSegTable;

//-----------------------------------------------
//函数功能: 检测时段表，每分钟调用一次
//
//参数: 
//                    
//返回值:  	无
//备注: 搜索当前节假日表，周休日字，时区表，时段表，找到当前时段  
//-----------------------------------------------
void api_CheckTimeTable(void);

//-----------------------------------------------
//函数功能: 每分钟判断切换时间
//
//参数: 	无
//			
//返回值:  	无
//备注: 每分钟调用一次，只置冻结标志，并不冻结数据，冻结数据后面再做，冻结时再把标志清掉
//
//-----------------------------------------------
void ProcTableSwitchTask(void);

/*	费率任务(秒任务)  */
void Task_Rate_Pro(void);

/*	获取当前费率  */
uint8 Get_rate_now(void);
#endif


