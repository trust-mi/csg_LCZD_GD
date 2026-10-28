#ifndef _CSG2019_H
#define _CSG2019_H
#include "app_base.h"
#include "app_config.h"
//#include "Flat_MZH.h"
#include "sysEvent.h"
#include "CSG2019TDef.h"
#include "CSG2019DDef.h"
#include "CSG2019AFN00.h"
#include "CSG2019AFN04.h"
#include "CSG2019AFN02.h"
#include "CSG2019AFN06.h"
#include "CSG2019AFN0A.h"
#include "CSG2019AFN0D.h"
#include "CSG2019AFN0C.h"
#include "CSG2019AFN0E.h"
#include "CSG2019AFN0F.h"
#include "CSG2019AFN10.h"
#include "CSG2019AFN12.h"
#include "CSG2019AFN13.h"
//#include "CSG2019AFN14.h"
#include "CSG2019AFN17.h"
#include "CSG2019DSDef.h"
#include "CSG2019Report.h"


#ifndef MAX_ALM_NUM
#define MAX_ALM_NUM			512
#endif

#ifndef MAX_EVENT_NUM
#define MAX_EVENT_NUM		512
#endif

//规约支持的最大任务数量
#define CSG_COMM_TASK_NUM_1   (254)   //普通任务数量
#define CSG_METR_TASK_NUM_2   (254)   //表端任务数量
#define CSG_PORT__CFG_NUM_3   (33)    //抄表参数配置数量
#define CSG_RELY_TASK_NUM_5   (254)   //中继任务数量
#define CSG_EVNT_TASK_NUM_6   (32)    //全事件采集分级数量
#define MASTER_CJ_TASK_NUM    (CSG_COMM_TASK_NUM_1 + CSG_METR_TASK_NUM_2 + CSG_PORT__CFG_NUM_3 + CSG_EVNT_TASK_NUM_6)

typedef struct _TAckFMInfo{
	uint32	dwTime;			//最近一次应答时间
	TCSGTxCtrl	*pTxCtrl;	//发送缓冲区控制
}TAckFMInfo;

//上报帧信息
typedef struct _TUpFMInfo{
	uint32	dwTime;			//最近一次应答时间
	uint8	byRetryNum;		//当前已重发的次数
	uint8	byCtrl;			//控制码
	uint8	byAfn;			//上报帧应用层功能码
	uint8	bySEQ;			//上报帧应用层SEQ
	uint32	dwDISend;		//上次发送的DI
	TCSGTxCtrl	*pTxCtrl;	//发送缓冲区控制
	short	shCurRIndex;	//当前发送的发送缓冲区读指针
}TUpFMInfo;


typedef enum TX_RESULT{TR_ERR, TR_SENDING, TR_CAN_SEND, TR_LESS_INTVL, TR_SEND_NEW, TR_PREV } TX_RESULT;

#define S_LINK		BIT0		//连接
#define S_LOG		BIT1		//登录
#define S_REGIST_OK BIT2        //注册成功

typedef struct _TCSG2019{
	uint8 byLinkStep;		//连接
 	uint8 byXinTiaoCount;	
	uint32 dwLastLoginTime;
	uint8 byLinkState;
	uint8	channelSta;

	uint8 byJLFramType;		//0-问答式，1-主动上报式	
	uint32 dwLastJLSlaveTx;	//上次级联从发送时间
	uint32 dwLastJLReqTime;	//最近一次请求上报时间	 
	uint32 dwSAreaCode;		//转发的行政区码
	uint32 dwSAddr;			//转发的终端地址
	uint8  byJLSDisTxNext;
	
	uint32	dwLastLinkDI;	//上次发送链路DI类型
	//接受帧属性
	uint8 byRxAddrType;		//地址类型，D0=1广播地址；D1=1组地址
	uint8 byRxSeq;			//接收帧的SEQ
	TCSG_Ctrl RxCtrl;		//接收帧的控制域
	TCSG_DATA_Tp RxTp;		//收到的Tp
	TCSG_AddrField RxAddr;	//接收帧的地址域

	TAckFMInfo	AckInfo;	//应答信息	
	TUpFMInfo	UpInfo;		//主动上报信息

	//上报信息
	int32	taskUserNo;		//任务用户号
#ifdef FUNC_NEW_REPORT
	TCsgUpTaskCtrl	upTask;
#endif // FUNC_NEW_REPORT
	uint32	lastUpTime;		//上次应答时间

    uint32  rev_data_check; 
	//发送帧属性
	uint8	byNeedFmDelay;	//是否需要帧延时
	uint32  FmWaitMs;       //下帧发送等待时长
	uint32  FmTxTimeMs;     //发送时间
    uint32  lastParaTime;   //最近一次上报相关参数更新时间
	//其他属性
	uint32 dwLastUpTime;		//最后上传帧的时间
	uint32 dwLastAckTime;	//最后回复报文时间
	uint8 byLoginNum;		//登录次数(不包含重发次数)
	uint8 byLinkAct;			//是否处于链接激活状态
	uint32 dwReLinkTm;		//上次发送GPRS重连消息的时间
	uint8 bResetSystem;		//复位系统
	uint8 bAutoOff;			//是否自动断线
	uint8 byFlowFlag;		//流量限制标志
	uint32 dwLastOnTime;		//最近通讯时间(除心跳、自动任务)
	uint8 byAutoOffLmt;		//自动断线时间限制
	uint32 dwAutoOffTime;	//发送自动断线的时间

	uint8 byNeedXTLogIn;		//BIT0 是否需要发登录 BIT1是否需要发心跳 0－不需要 1－需要
	uint16 pnArray[CSG_MAX_MP_NUM]; 
				
	uint8 byRxAFn;
	uint8 byTransCnt;		//连续透传次数（用于控制1类数据点抄时的最大吞吐量） zhj 2015.1.19
	uint32 dwAttachLen;		//对于变长的参数，需要解析下行和上行组帧时计算其变长部分的长度
	//当前的升级文件信息
	TUpDataFileInfo	UpDateFileInfo;	
	uint32 lastUpdateTime;  //最近一次升级包时间
	//上次已经询问过的任务号。
	uint8 byLastAskedTaskNo[4];
	//实时数据直抄要求数据
	TTime Time;
	FatchMPandDI pMPandDI;	//AFN0C解析主站采集信息
	uint8 byESAMRecv[16];
#ifdef FUNC_VPP
	TVPPInfo	vppInfo;	//虚拟电厂信息
#endif
}TCSG2019;

typedef struct JLCtrlInfo
{	uint8 byJLMStep;			//主终端轮询流程控制0-空闲，1-发送轮询，2-发送控制，3-召唤电度数据
#define CSG_JL_IDLE					0
#define CSG_JL_NEED_SEND_POLL		1
#define CSG_JL_NEED_SEND_CTRL		2
#define CSG_JL_DDCALL				3
#define CSG_JL_AREADY_SEND_POLL		BIT7			//已经发送轮询
#define CSG_JL_AREADY_UP			BIT6			//已经上报
uint8 byJLMTxNext;									//是否可以发送下一帧  
uint8 byReqNo;										//请求的地址序号
BOOL bEnSlaveUp;									//允许从终端上报
uint8 byTxFmSeq;										//召唤从站序号
uint32 dwJLLastCPSendTime;							//级联上次轮询和控制帧发送时间
uint32 dwCurScode;
uint32 dwCurAddr;
}TJLCtrlInfo;

TX_RESULT csgCheckTxAckFM(void);
TX_RESULT csgCheckTxUpFM(void);
void csgMsg2Link( TCSG2019 *p, uint32 dwCtrl );
BOOL CheckAlmAndTask(TCSG2019 *p);
BOOL HaveAutoUp(TCSG2019 *p);
BOOL IsUpComm(TCSG_FULL_FRAME_AFN_BASE *pAfnBase);
BOOL IsDwnComm(TCSG_FULL_FRAME_AFN_BASE *pAfnBase);

#include "CSG2019Func.h"

#define TK_PRIO_1   (1)   //首要
#define TK_PRIO_2   (2)   //必要
#define TK_PRIO_3   (3)   //需要
#define TK_PRIO_4   (4)   //可能
#define TK_PRIO_5   (5)   //可能
#define TK_PRIO_6   (6)   //可能
#define TK_PRIO_7   (7)   //可能
#define TK_PRIO_8   (8)   //可能
//普通任务参数格式与抄表参数配置表的融合，在采集流程中使用
typedef struct _CSGXTask{
	uint8  byIsValid;
	uint16 wTaskId; 
	BOOL bMulti;
	TCSG_DateTimeYMDHm upBaseTime;
	uint8 byUpPeriodUnit;
	uint8 byUpPeriod;
	uint32 dwUpIntervalMin;
	TCSG_DateTimeYMDHm cjBaseTime;
	uint8 byPeriodUnit;
	uint8 byPeriod;
	uint32 dwCjIntervalMin;
	uint8 bySampleRatio;
	uint16 wExeCnt;
    uint8 byMeterType;
	uint8 byVipFlag;
	uint8 szMet[(CSG_MAX_MP_NUM+7)/8 + 1]; 
	uint8 isAllMet;
	uint8 byEventLevel; /* 对应事件分级类号 */
	uint8 byDiNum;
	uint32 DiArray[64];
}TCSGXTaskCfg;

BOOL csgtask_is_0612_task(uint16 wTaskNo);
#endif /*_CSG2019_H*/
