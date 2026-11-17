#ifndef __BASE_MASTER_H__
#define __BASE_MASTER_H__
#include "__def.h"
#include "usrfunc.h"
#include "usros.h"
#include "Flat_MZH.h"
#include "gy.h"
#include "app_config.h"
#include "./CSG2019/CSG2019.h"

typedef struct _TDncProxy{
	TProtocol	protocol;		//协议基类(必须放到第一位)
	uint8		port;			//端口号
	uint32		dwCommIdleTime;	//空闲时间
	uint32		dwRxDelayMax;	//最大超时
	uint32		dwTxTime;		//发送时间
	uint32		dwRxDelay;		//接收延时
//	uint8		byFlag;			//数据发送标志
	uint32		proStep;		//状态位
	uint8		insert;			//模块插入状态
	uint32		dwRuntime;		//运行时，用于判断进程异常
	uint8		resetFlag;		//复位
	
	uint32	m_mgyNo;			//主规约号
	uint32	m_LinkDelay;		//2分钟没有连接上切换到备用IP
	uint8	byLinkStatus;
}TDncProxy;

#define TIME_COMM_IDLE		10  //20 //通道空闲时间
#define MAXCOUNT_NOACK		3	//最大无应答次数（用于判断通讯故障）	

//帧类型
#define FRAME_T_TRANSMISSION 1	//透明传输
#define FRAME_T_BROADCAST	2	//广播
#define FRAME_T_METER_READ	3	//正常抄表
#define FRAME_T_ACK			4	//确认应答
#define FRAME_T_METER_UPDATE	5	//物联表升级
#define FRAME_T_METER_SEARCH	6	//搜表

//帧状态
#define FRAME_STS_IDLE		1	//空闲
#define FRAME_STS_TXING		2	//发送中
#define FRAME_STS_RXING		3	//接收中

//并发抄表数量
#define  MAX_Paralle_NUM   (24)

typedef struct _TMasterCommInfo{
	UCommInfo cfg;
	uint8	Valid;				//是否有效
	
	uint32	dwOldRxDelayMax;
	uint32	dwOldCommIdleTime;
}TMasterCommInfo;

typedef struct _TFrameCtrl{
	uint32	dwType;				//帧类型（透传、广播、正常抄读、确认）
	uint32	dwOldType;			//上次帧类型
	uint32	dwStatus;			//帧状态
	uint32	dwCommIdleTime;		//空闲时间
	uint32	dwRxDelayMax;		//最大超时

//	TMasterCommInfo transCommInfo;	
//	TMasterCommInfo broadCommInfo;		
//	TMasterCommInfo singleSetTimeCommInfo;	
//	TMasterCommInfo seacherCommInfo;
}TFrameCtrl;


//采集标识
typedef struct _TSKMeter{
	uint8 AA[6]; 
	uint8 byAutoCheck;			//BIT0-07规约识别，BIT1--698规约识别，BIT2--97规约识别
	uint8 byOtherBaud;			//BIT0 -1200 BIT1-2400 BIT2-4800 BIT3-9600
	uint8 byAutoLevel;
	uint8 byAutoAck;
	uint32 dwBaud;
	uint8 byGyType;
	uint8 byFirst;				//开始或切换波特率或切换规约抄表的第一帧
	uint8 byLastNo;				//上一个被验证的Flash中存在的表序号
	uint8 byComplete;			//验证完成
	BOOL bChange;				//搜表结果是否发生变化
}TSKMeter;

//HPLC信道
typedef struct _TZBChannel{	
	uint16  mpno;
	TSA 	sa;					//当前处理电表地址
	TMGyInfo gyInfo;			//规约接口
	FB_HHHHH fNext;		    	//下一帧	
	
	uint32	dwRxDelay;
	uint32	dwRxDelayMax;			
	uint16	noAckCout;			//未应答计数
	uint32	dwCJSts;			//采集状态	
	uint32	dwOldTxTime;		//上次发送时间	
	uint32	dwTransTaskDelay;
	TMasterFramePara framePara;	
	uint32	sendTime;			//数据发送时间
	uint8	byDualPhase;		//规约切换: 0=单规约, 1=645阶段, 2=698阶段
}TZBChannel;

typedef struct _T_IMPORTANT_DI{
	uint8	byte_idx;   /**< 变化字节	*/
	uint32  data_oid;   /**< 输出ID		*/
	uint8   data_bit;   /**< 数据位     */ 
}T_IMPORTANT_DI;
//-----------------------------------------------------------------
//采集任务运行信息
//-----------------------------------------------------------------
#if ((MUSER == MAR_GUI_ZHOU) && (APP_SEL == APP_FK))
#define TASK_MAX_RETRY_NUM         (672)    //任务最大
#else
#define TASK_MAX_RETRY_NUM         (192)    //任务最大补采点数 
#endif

#define TASK_MAX_FIXED_STORAGE_NO  (100)    

enum _TASK_EXEC_STA
{
	TASK_EXEC_NULL,
	TASK_EXEC_FAIL,
	TASK_EXEC_SUCCESS,
};

typedef struct _TBaseTaskRunInfo{
	uint8  byStatus;			  //(0xA5)
	uint16 wTaskInterv;           //任务间隔
	uint32 dwTaskTime;			  //任务时间
	uint16 di_chk_value;          //关联数据项校验
	uint16 da_chk_value;          //关联测量点校验
	uint8 collect_mp_flags[(CSG_MAX_MP_NUM+7)/8]; //采集测量点标识
	uint8 failure_mp_flags[(CSG_MAX_MP_NUM+7)/8]; //失败测量点标识，全零代表任务采集成功
    uint16 data_item_succ_mask;                   //数据项全部采集成功掩码
	uint16 data_item_mask[CSG_MAX_MP_NUM];        //每个测量点数据采集情况
}TBaseTaskRunInfo;

typedef struct _TTaskStamp{
	uint8  status[PORT_DWN_MAX_NUM]; //任务状态
	uint8  roundx[PORT_DWN_MAX_NUM]; //采集轮次
    uint32 cjtime[PORT_DWN_MAX_NUM]; //采集时间
	uint32 frztime;  //任务存储时间
}TTaskStamp;

typedef struct _TTaskRunInfoQueue{
	uint16 task_id;     //任务ID
	uint16 task_interv; //任务周期 
	TTaskStamp task_cycle[TASK_MAX_RETRY_NUM];     //任务采集印记
	TBaseTaskRunInfo RunInfos[2];                  //任务信息（2个就够，1个存储当前周期任务，1个历史周期）
}TTaskRunInfoQueue;

//-----------------------------------------------------------------
//采集标识（主流程）
//-----------------------------------------------------------------
#define MSTS_SCHEDLING      100 //任务调度
#define MSTS_INIT           101 //采集初始化
#define MSTS_TASK_SEL       102 //选择采集任务
#define MSTS_TASK_EXCE      103 //执行采集任务

//-----------------------------------------------------------------
//- 任务调度相关信息
//-----------------------------------------------------------------
#define MAX_SCHED_NORM_TASK  (200) //队列最大调度任务数量
#define MAX_SCHED_SING_TASK  (12)  //单一任务最大数量
//
#define TKCTRL_GETSTATE       1   //获取状态
#define TKCTRL_INIT           2   //任务初始化
#define TKCTRL_START          3   //任务开始
#define TKCTRL_FINISH         4   //任务结束
#define TKCTRL_SUSPEND        5   //任务暂停
#define TKCTRL_SUSPEND_JUDGE  6   //任务暂停判断

typedef enum PROCESS_STATE{     
	PS_WAIT_CJ, 
		PS_WAIT_RECJ,
		PS_RUNNING,
		PS_SUSPEND,
		PS_FINISH,
		PS_INVALID
} PROCESS_STATE;

typedef struct _TTKDATABAK{    
	
	uint16  seqno; 
//	TCurvCjCfg curv_cfg;
//	TReCjCfg  recj_cfg;
	
} TTKDATABAK;

typedef struct _TTKBODY{    
	
	PROCESS_STATE state; 
	uint16  tk_id;          //任务ID
	uint8   tk_type;        //任务类型
	uint8   tk_prio;        //优先级
	uint16  tk_interv;      //任务间隔
	uint32  tk_xpriority;   //综合优先级
	uint32  tk_base_time;   //任务规整时间（分）
	uint32  tk_arrive_time; //任务到达时间（分）
    uint32  tk_start_time;  //任务执行开始时间（秒）
    uint32  tk_end_time;    //任务执行结束时间（秒）
	uint16  tk_exec_round;  //一个任务周期内执行轮次（所有表检查/采集一次为1轮）
	uint16  tk_recj_round;  //补抄轮次
	uint16  tk_recj_total_round;//补抄总轮次
	uint8   tk_recj_flag;   //补抄标识
	uint8   tk_allow_preemp; //0-不允许抢占 1-允许抢占
	uint8   tk_vip_flag;     //VIP任务标志
    uint8 tk_curve_window; //普通多点任务转补采时仍按任务配置采完整窗口
	uint32  tk_vip_ack_time; //VIP任务自调整时间（分）
	uint8   tk_cj_type;      //采集类型（与6015、6017定义一致）
	uint8   tk_dt_type;      //数据类型
	TTKDATABAK tk_bak;       //任务挂起备份 
} TTKBODY;

typedef struct _TTASKSCHED{
	
	int  is_task_updating;        //是否在更新队列，用于PV         
    int  recent_sched_time;       //最近的调度时间
	
	uint16 task_normal_num;
	TTKBODY task_normal_body[MAX_SCHED_NORM_TASK];	//按照优先级排序后的任务列表
	
	int  task_min_timeslice;      //任务执行最小时间片（秒）

	uint8 is_exist_vip_task;    // 包含正有、反有的日冻结任务
	
}TTASKSCHED; 

typedef struct {
	BOOL	bMulti;			// TRUE=多点模式
	uint16	wPointNum;		// N = upPeriod / sampleInterval
	uint32	dwWinStart;		// 窗口起点（分钟）
	uint32	dwWinEnd;		// 窗口终点（分钟）
	uint32	dwCjInterval;	// 采样间隔（分钟）
}TCjMpCfg;

//1、端口主动采集规约
typedef struct _TMaster{
	TProtocol protocol;			//协议基类(必须放到第一位)
	//数据采集
	uint32	dwRxDelay;			//接收延时
	uint32	dwRunCount;
	uint32	dwPortOAD;
	TFrameCtrl	frameCtrl;		//帧控制
	TMGyInfo gyInfo;			//规约接口
	TSA 	sa;					//当前处理电表地址(用于恢复时，小心地址变动)
	
	FB_HHHHH fNext;
	uint16	errCout;			//错误计数	
	uint32	dwOldTxTime;		//上次发送时间	
	uint32	dwTransTaskDelay;
	TMasterFramePara framePara;	
	
	int32	transfd;		
	int32	broadfd;
	TCjTranInfo tranInfo;
	
	uint16	wTaskNo;			//任务号
	uint8   wTaskType;          //任务类型
	uint16	taskValid;			//当前任务是否有效(0x5AA5)
	TCSGXTaskCfg tskCfg;        //任务配置
	BOOL    bReal2Frz;          //当前任务是否实时转冻结

	uint8  m_collect_status;    //采集状态
	uint8 byParalleIndex;       //当前并发通道索引
	uint8	byParalleNum ;      //当前并发通道数量
	uint8 ParalleUse[MAX_Paralle_NUM]; //并发通道使用标识
	TZBChannel ParalleRunInfo[MAX_Paralle_NUM];
	uint32 dwBaseTkTime;        //当前任务基准时间
	uint32 dwCheckTime;         //检查时间
	uint16 wSeqMetNo;           //正在采集测量点
	uint8    byTaskQueue;       //0-执行队列 1-补采队列
	TTASKSCHED taskRecjQueue;
	TTASKSCHED taskExecQueue;
	uint16 tx_task_id;

	TCjMpCfg cjMpCfg;			// 多点配置（MSTS_TASK_SEL 阶段计算）
}TMaster;

#endif
