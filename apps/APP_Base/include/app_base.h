#ifndef _APP_BASE_H_
#define _APP_BASE_H_
#include "__def.h"
#include "usrtime.h"
#include "usrfunc.h"
#include "usros.h"
#include "usrdos.h"
#include "userdb.h"
#include "gy.h"
#include "app_config.h"
#include "mp.h"
#include "DbFlat.h"
#include "sysData.h"
#include "sysPara.h"
#include "sysEvent.h"
#include "app_log.h"
#include "zlog.h"

#if(!MOS_MSVC)
#include <asm/types.h>
#endif
#define SOCKET_PATH		"/tmp/dev/"

typedef struct _TTACSCfg{
	uint8	byJCType;			//0x33-三相三线,0x55-无交采,0x34-三相四线   对应宏 MTP_JC
	uint16	wStdVolt;			//标准电压									对应宏 STD_VOL
	uint32	dwNEW_CAL_I;		//大电流校表点      
	uint32	dwCAL_I_L;			//小电流校表点	   	
	uint16	wStartPower;		//启动功率									对应宏START_POWER
	uint8	byHarmSel;			//选择谐波处理     
	uint16	wConst;				//缺省脉冲常数								对应宏PULSE_CONST
	uint16	wRate_I;			//额定电流         
	uint8	EnEvent;			//允许交采生成事件记录 
	uint16	wDefaultJCMPNo;		//缺省交采测量点号            
	uint32	dwCheck;
}PACK TACSCfg;

typedef struct _TOldRunTime {
	uint32 dwTime;						//最后一次运行时间	
	uint16 wDayRunMin;					//日运行计数
	uint16 wMonRunMin;					//月运行
	uint16 wCrc;
}PACK TOldRunTime;

typedef struct  
{
	char ver[61];
	char softver[61];
	char hardVer[61];
}TMeterVer;   //计量版本



typedef struct{
	uint8  search_sta;      //---搜表状态---
	uint32 search_stime;    //搜表开始时间
	uint32 search_freshtime;
	uint16 search_duration; //执行时长
	uint8  search_finish;   //结束标志

	uint8  ida_sta;         //---台区识别---
	uint32 ida_lasttime;    //上次执行时间（规整）
	uint32 ida_stime;       //实际开始执行时间
	uint32 ida_freshtime;   //刷新时间
	uint16 ida_duration;    //执行时长
	uint8  ida_paraset;     //参数设置标志，为了控制单次执行
	uint8  ida_step;        //

    uint8  phase_sta;       //---相位识别---
	uint32 phase_lasttime;  //上次执行时间（规整）
	uint32 phase_stime;
	uint8  phase_paraset;   //参数设置标志，为了控制单次执行

	uint8  asset_sta;       //---资产管理---
	uint32 asset_lasttime;  //上次执行时间（规整）
	uint32 asset_stime;     //实际开始执行时间
	uint16 asset_index;   
	uint8  asset_paraset;   //参数设置标志，为了控制单次执行
	uint8  asset_bucai;     //补采
	
	uint8  curve_sta;       //---负荷曲线---

	uint8  minute_CCO;      //---分钟采集---
	uint8  minute_STA[(CSG_MAX_MP_NUM+7)/8];//STA是否支持分钟采集
	uint8  minute_askcount; //查询次数（查询CCO是否支持分钟采集）
	uint32 minute_lasttime;
}TCCODeepenApp;

//----------------------------------------------
//-补采补上报数据定义
//----------------------------------------------
#define MAX_REUP_POINT   (4096+1024)
typedef struct _TCurveDataReup{
	uint16	mpno;			//测量点号
	uint32	dataId;			//待补报数据标识
	uint32	frzTime;		//待补报数据时间
}TCurveDataReup;

typedef struct _TVars{
	uint32	logLevel;				//日志级别
	uint8	saveFlag;				//参数存储标志bit0-文件存储 1-服务更新
	uint32	lastSaveTime;			//参数变更时间 

	uint8	status;					//BIT0-上线
	uint8	autoBD;			    	//非0 自动保电状态BIT0:自保电,BIT1:无通信保电,BIT2:时段保电 BIT67-上电自保电期间保电解除
	uint8   byUserType;
	uint8	byMLinkStatus;			//以太网连接状态  （BIT0-主IP建立连接，BIT1-备用IP建立连接,BIT2-主IP已登录，BIT3-备用IP已登录）
	uint8	bySLinkStatus;			//无线公网连接状态（BIT0-主IP建立连接，BIT1-备用IP建立连接,BIT2-主IP已登录，BIT3-备用IP已登录）
	uint8	byAlarmStatus;			//BIT7-告警，BIT6~BIT0-告警号
	uint32  dwLastOnTime;			//最近一次上电时间
	uint32  dwLastStopTime;			//上次停电时间
	uint8	byInitOK;				//是否初始化结束
	uint8	byIsInitData;			//BIT0 = 1 数据区初始化，不存数据
	TTime	RunTime;
	uint8   bySysStatus;
	uint8   byInitStatus;           //
	uint8   byParaInitIng;          //参数初始化中
	
	uint32	dwStartUpTime;			//系统启动时间

	TACSCfg	ACSCfg;
	TMeterVer MeterVer;
	TOldRunTime OldRunTime;				//上次运行时间
	uint8 bySysInit;						//系统初始化标识，BIT0-脉冲参数初始化
	uint8 bySysCtrl;						//系统控制标识BIT0-系统复位
	uint32 dwRunTime;

	TCCODeepenApp deepenapp; //深化应用
	TCurveDataReup cuvdata_reup[2][MAX_REUP_POINT];//0:0610XXXX 1:0612XXXX

	uint8  csg_ctrl_valid;
	uint16 csg_ctrl_mpno;
	uint32 csg_ctrl_pwd;
	uint32 csg_ctrl_code;
	uint8  csg_ctrl_validmin;
	uint8  csg_ctrl_type;
	uint8  csg_ctrl_step;
	uint8  csg_ctrl_stop;   //停止控制任务

	uint8 appWait;

	TMeterEvtInfo EvtInfo[CSG_MAX_MP_NUM];

	uint8 gzTaskType;		//广州任务默认使用，0x10-加密，0x01-非加密，其他无效
	uint8 EBikeStatus[(CSG_MAX_MP_NUM+7)/8];		//电动车充电桩状态，0-未充电，1-充电
}TVars;

extern TVars gVars;

//交采数据
#define MAX_DD_TYPE     9

//最大需量、最大需量发生时间存储结构
typedef struct _TMPTime{
	uint8	Buf[6];				//测量点时间
}TMPTime;

typedef struct _TXLDBase{
	uint32 dwVal;
	TMPTime hTime;
}TXLDBase;

typedef struct{
	uint8	byPhyNo;				//实际物理端口
	uint8	byCharSize;				//字符个数
	uint32	dwFlags;				//奇、偶校验标识
	uint32	dwComBaud;				//串口的波特率
	uint32	dwMaxRxTimeOut;			//最大接收超时时间
	uint32  dwMaxCharTimeOut;		//最大字节超时
}TCommCfg;

typedef enum{
    CYCLE_TYPE_1MIN,		//1分钟周期
	CYCLE_TYPE_15MIN,		//15分钟周期
	CYCLE_TYPE_60MIN		//60分钟周期
}CycleType_t;

typedef struct{
    uint32 timestamp;           //周期起始时间戳（秒）
    uint16 cycle_duration;      //本轮用时（秒）
    uint16 avg_point_time;      //单点平均用时（秒）x10
    uint16 total_points;        //测量点总数
    uint16 valid_points;		//有效测量点个数
}CycleData_t;//单个周期统计数据

BOOL GetFileFullName(char *szfileName,char *szFullName);

#endif

//未测试功能项
/*
1、负荷控制状态字--未测试
2、双路控使能联动--未测试
3、双路控未使能联动--未测试
*/

