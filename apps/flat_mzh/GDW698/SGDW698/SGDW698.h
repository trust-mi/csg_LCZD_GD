#ifndef SGDW698_H__
#define SGDW698_H__

#include "../gy/Slave.h"
#include "Esam.h"
#include "../GDW698.h"
#include "../APDU/Action.h"
#include "../APDU/Connect.h"
#include "../APDU/Get.h"
#include "../APDU/Link.h"
#include "../APDU/Proxy.h"
#include "../APDU/Release.h"
#include "../APDU/Report.h"
#include "../APDU/Security.h"
#include "../APDU/Set.h"

#define MAX_REVENT_NUM		60
#define MAX_RX_APDU_NUM		64		//2的N次幂
#define MAX_OBJ_DATA_LEN	50		//单个APDU及数据的最大长度

#define CTRL_SP				0x020	//分帧标识位
#define CTRLCODE			0x0F	//功能码
#define UP_TASK				0x55AA	//上报为任务
#define UP_EVENT			0xAA55	//上报为事件
#define UP_NULL				0
#define MAX_UPTASK_NUM		64		//最大上报任务个数(2的n次幂)

typedef struct _TUpOffset{
	uint16	wNo;					//设备序号
	uint16	xReqPtr;			
	uint16	xOldReqPtr;			
	uint16	yReqPtr;			
	uint16	yOldReqPtr;		
	uint16	zReqPtr;			
	uint16	zOldReqPtr;		
	uint8	byRetryCount;			//重发计数	
	uint16	wSendFrameNum;			//发送帧条数
	uint16	wAckFrameNum;			//确认帧条数
}TUpOffset;

typedef struct _TUpTaskInfo2{	
	uint8	byTaskNo;	
	uint8	byCount;				//任务执行计数
	uint32	dwSTime;				//任务启动时间	
	uint32	dwPrio;
	uint32	dwInterval;
	uint32  dwLastUpTime;			//上次上报时间
	uint8	byUpCount;				//任务上报计数
	TUpOffset upOffset;

	//上报的测量点序号列表
	uint8	MPFlags[(MAX_DEVS_NUM+7)/8];			//BIT0代表测量点1
	uint8	OldDataFlags[(MAX_DEVS_NUM+7)/8];		//上次读数无效标识 测量点数据不全标识
}TUpTaskInfo2;

typedef struct _TUpTaskCtrl{
	TUpTaskInfo2	UpTaskList[MAX_UPTASK_NUM];
	uint8	byRPtr;					//读指针
	uint8	byWPtr;					//写指针
}TUpTaskCtrl;

typedef struct _TRecRead{
	RSD		rsdd;
	OOP_PCSD_T	rcsdd;
	uint32	dwStartTime;			//启动时间，相对于2000年的秒数
	uint32	dwEndTime;				//结束时间，相对于2000年的秒数
	uint32	dwInterval;				//移动间隔
	
	uint16	wMPNo;
	uint16	offset;
	uint8	byReqNum;				//请求读的条数
	uint8	byRealNum;
	BOOL	bNext;

	uint8	byFrzType;		
	uint8	byOldDataFlag;			//上次数据不全标识 
	uint8	byDataFlag;				//数据不全标识 
}TRecRead;

typedef struct _TRxAPDUCtrl{
	TRxAPDU	APDUs[MAX_RX_APDU_NUM];
	uint8	byRPtr;
	uint8	byWPtr;
}TRxAPDUCtrl;

typedef struct _TSGDW698 {//接受帧属性	
	TRxAPDUCtrl	RxAPDUCtl;	
	uint8 byUsrType;				//用户类型	
	uint32 EnWeiHu;					//允许维护
	uint32 SDTTuEn;					//0x12345678
	uint8 byRxAddrType;				//地址类型
	uint8 byRxLogicAddr;			//逻辑地址
	uint8 CAddr;					//客户端地址
	BOOL  bSameAddr_WeiHu;          //维护口全11                
	uint8 byTxCount;				//重发次数
	uint8 byLastUpAfn;				//最后命令类型
	uint8 byLinkChoice;				//连接命令类型	
	TTime AppConnectTime;			//应用建立连接时间
	BOOL bAppLink;					//APP连接状态
	uint32 dwLastRxTime;			//最近一次接收时间	
	uint32 secs_appconnect_timeout; //应用连接超时时间
 		
	uint16 wAckWaitTime;
	uint16 wMaxUpTimeout;
	uint8 byReportRand[32];
	uint8 bySPEPPID;
	uint8 byNowPrt;
	
	uint32 dwUpCtrl;				//上报控制字(0x55AA为事件,0xAA55为任务)	
	uint32 dwOldUpTime;
	int  EventUserNo;				//事件用户号
	int32  TaskUserNo;				//用户号
	TUpTaskInfo uptask;
	uint32  uptaskOffset;	
	BOOL  taskNextRead;				//任务继续读	
	
	uint8	byLinkStatus;			//连接状态 (BIT0 -连接,BIT1 登录)	
	uint32	dwLinkTime;
	uint16	wUpNoAckCount;			//上报无应答计数
	
	long lLastTime[4];
	long szlTimeDiff[32];
	uint8 byValidNum;
	uint8 byRxTickNum;

	uint16	wUpOKMPNum;			
	uint16	upOKMps[2048];

	//事件补报
	uint8	UpEventCount;			//用于控制发送没有应答的情形（单单在接收中增加读指针可能会由于部分主站根本不回应导致一直死等）
	uint8	UpEventBuf[2048];		//事件临时缓冲区
	uint16	wUpEventLen;
	uint8	UpEventNum;				//上报事件个数
	uint32	dwEventOAD;
	//任务上报
	TUpTaskCtrl	upTask;
	TUpTaskCtrl	reUpTask;			//补报任务
	uint32	dwLastReUpTime;	
	uint8 byLoginCount;
	uint8 byUpFileType;	
	char upDateFileName[100];		//升级文件名
	uint32 dwUpDateFileLen;			//升级文件长度
	uint32 dwWriteFileLen;			//升级文件已写入长度
	uint32 dwBlockLen;
	uint32 dwUpdateCRC;
	uint16 wLastPackNo;		//前一次发送包的索引
	uint8 aUpdateMark[4096];
	uint32 dwLastRxDealTime;	
	uint8  byDelay;	
}TSGDW698;

enum {
	MSF_LOGON	= 1,
	MSF_LOGOFF,
	MSF_HEART,
};


uint8 get_client_addr(void);
uint8 get_logic_addr(void);
BOOL  Is_Weihu485_logic(void);
void MakeServerFrame(uint8 byCtrl,uint8 byLogic,uint8 *pAPDU,uint32 dwAPDULen);

#endif
