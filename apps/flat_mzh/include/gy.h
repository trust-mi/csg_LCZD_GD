#ifndef _GY_H_
#define _GY_H_
#include "__def.h"
#include "Flat_MZH.h"
#include "oopType.h"
//单个端口最多支持的规约个数
#define	MAX_GY_OF_PORT		16		
#define MAX_FLAGNO    		(256 + 256)		

#define PM_BYTE   			(uint32)0x80000000 //时间为字节发送时间

//WriteComm flag 定义
#define	WCF_URGENT			(uint32)(1<<31)	//紧急报文标志
#define	WCF_BROADCAST 		(uint32)(1<<30)	//广播报文标志
#define	WCF_SST	  			(uint32)(1<<27)	//对钟报文

#define PORT_PPP1			0xd000  /*拨号网络1*/
#define PORT_SERIAL			0xd001  /*串口*/
#define PORT_ETNERNETA		0xd002	/*以太网A*/
#define PORT_ETNERNETB		0xd003	/*以太网B*/
#define PORT_UNIX_DOMAIN	0xd004	/*UNIX_DOMAIN*/
#define PORT_PPP2			0xd005  /*拨号网络2*/
#define PORT_CAN			0xd006  /*CAN接口*/
#define PORT_BUS			0xd007  /*BUS接口*/

//规约类型
//======================================== /
#define MGYM_MASTER			1		//问答式(电表规约)
#define MGYM_SLAVE			2		//被动式(主站通信规约)

//**********************************************************//
//    通讯状态定义
//**********************************************************//
#define COMM_OK        		1
#define COMM_ERR      		0

//======================================== /
#include "Serial/misi.h"
#include "can/canmisi.h"
#include "EtherNet/netentry.h"

#define MAX_MASTER_NUM		4		//最多备用主站个数
typedef struct _TSlavePara{
	uint16	wMaxDevNum;				//最大设备个数
	uint32	dwMaxTxBufSize;
	uint32	dwMaxRxBufSize;			//最大接收缓冲区大小
	
	uint32	dwTickPeriod;			//心体跳周期	
	uint16	wDrvTimeout;			//驱动连接超时时间
	uint8	byRetryNum;				//驱动连接重发次数
	uint8	byMasterNum;			//主站个数(主备模式时，主备主站的个数)
	uint32	MainIPList[MAX_MASTER_NUM];			
	uint32	MainPortList[MAX_MASTER_NUM];			

	uint8	EnUp;					//是否允许主动上报
    uint8   byLinkState;
	uint8	gyNum;					//挂载规约个数
	uint8	gyTab[MAX_GY_OF_PORT];	//序号0中为主规约号

	FB_DH	fGetGyInfo;				//获得规约信息	(必带)
	FB_DH	fGetDeviceCfg;			//根据ID获得设备(可选)
	FD_D	fGetLogicDevNum;		//				(可选)
	FB_DDH	fGetLogicDev;			//获得指定端口下设备ID列表(可选)	
	FV_DD	fAddSta;				//统计(sys_AddSta)
	FV_DD	fFreshStatus;			//刷新登陆状态
}TSlavePara;

//主动抄表规约参数
typedef struct _TMasterPara{
	uint16	wMaxDevNum;				//最大设备个数
	uint16	wMaxTxBufSize;
	uint16	wMaxRxBufSize;			//最大接收缓冲区大小
	uint16	wUsrType;				//用户类型

	FB_DH	fGetGyInfo;				//获得规约信息		
	FV_DD	fSetComErr;				//通信错误处理函数
	FD_D	fGetRealDevNum;			//获得指定端口下挂载设备个数
	FB_DDH	fGetRealDev;			//获得指定端口下第i个设备
	FB_DH	fGetDeviceCfg;			//根据ID获得设备	
}TMasterPara;

typedef struct _TMeterEsamPara{
	uint8 bySessionStatus;
	uint8 esamNo[8]; 
	uint8 meterNo[8];	
	uint8 rand1[32];
	uint8 rand2[32];
	uint16 meterType;
	uint32 dwBroadNum;
	uint32 dwSessionNum;
	//.OOP_OCTETVAR256_T secStationKey;
	OOP_OCTETVAR512_T secMeterKey;
	OOP_OCTETVAR512_T secMeterData;
}TMeterEsamPara;

//曲线检查范围，各采样点均需具有完整数据
typedef struct _TCurveCheckRange{
	uint32	startTimeMin;	//起始时间，单位：分钟
	uint32	intervalMin;	//采样间隔，单位：分钟，多点检查时不能为0
	uint16	pointCount;		//采样点数
}TCurveCheckRange;

//发生帧参数
typedef struct _TMasterFramePara{
	OOP_RECORD_ROW_T	recdRow;	/**< 采集方式 */
	uint32	dwDataReqTime;			//数据请求时间
	uint32	dwDataSaveTime;			//数据存贮时间
	uint32	dwTimeSuc;				//数据成功时标
	uint32	dwMainOad;				//主OAD
	uint32	txOads[64];				//必须大于载波一帧中最大数MAX_HPLC_FRAME_NUM	
	uint8	oadNum;		
	uint8	realTxOadNum;			//实际发送出去oad个数()
	uint8	byMaxFrame;
	uint16  wMaxFrameLen;
	uint8	byReal_Frz;				//是否采用实时转冻结
	uint32	dwTMOffset;				//时间点偏移
	uint16	wTMNum;					//本次召唤时间点个数	
	uint8	rxValid;				//接收数据是否有效
	uint8	rxValidCount;			//接收数据是否有效
	uint8	byStep;
	uint8	byUsrType;				//特殊用户类型
	uint8	byPlainText;			//是否是明文
	BOOL	bAddPrefix;
	OOP_ROAD_T	eventRoad;			//事件采集(dwMainOad == 0xDF620301)

	uint8 planID;
	uint8 bySecType;				//转加密类型
	OOP_OCTETVAR256_T secKey;
	OOP_ENCRYPT_DATA_T encryptData;	//转加密内容
	uint8	App[1832+1024+2048];	//APP私有空间	
	uint16	wReqType;				//dwMainOad == 0xDF620302时的类型
	uint8   byDataSource;           //月冻结数据来源
	//特殊用法 BIT0: 日冻结时标不对,不采集;BIT1:上电交采补冻日冻结;BIT2: 645电能曲线不允许实时转存; BIT3: 初次抄读事件,个数不为0即上报;
    //         BIT4: 698表MAC验证失败对表号特殊处理;BIT5:698事件抄读用方法9
	uint8   byExtFunc;
	
	uint8	by698EvtNum;
	uint8	byIncEventNum;
	uint8	byIncEventCount;
	uint32	incOadds[10];
	uint8   byBCJCDays;//交采补冻天数
	uint8	byReDoCount; //任务补抄次数

	uint16  wTaskNo;         //采集任务号
	uint16  wTaskType;       //采集任务类型
//	uint8   isBroadcastFrame;
	uint8   cj_Flags[(MAX_FLAGNO+7)/8];	
	uint8   patternword;

	uint8	byMpPointNum;			// 多点模式下本次应采点数（1=单点）
	uint32	dwMpCjInterval;			// 多点模式下采样间隔（秒）
	uint32	dwTaskTime;				// 任务实际基准时间
}TMasterFramePara;

typedef union _UCommInfo{
	TSerialCfg     Serial;	
	TEthernetCfg   Ethernet;
}UCommInfo; /*该端口的配置参数*/

typedef struct TPort{
	HPARA	 hPara;					//扩充参数
    uint32    dwAppID;				//该端口的任务ID
	
    uint16     wPortType;			//端口类型
    uint16     wPortNo;				//端口同一类型中的序号 0。。。。
	
	
    UCommInfo Info;					//该端口的配置参数    
    uint32  dwRunCount;
	uint32 (*ReadComm) (uint16 wPortType,uint16 wPortNo,uint8 *pBuf,uint32 dwLen);
	uint32 (*WriteComm)(uint16 wPortType,uint16 wPortNo,uint8 *pBuf,uint32 dwLen,uint32 Mode);
}TPort;

/*------------------------------------------------------------------------------*/
/*        注册通讯发送/接收事件 DevCommRegiste函数中Flag的定义                  */
/*------------------------------------------------------------------------------*/
#define DCR_Txd				1		//发送一报文
#define DCR_Rxd				2		//接收一正确报文
typedef struct _TGyCfg{
	uint16  wTxdIdleTime;				//发送空闲时间
	uint16  wCommIdleTime;			//字符间最大间隔
	uint32  dwRxDelayMax;			//接收到第一个字符的最长等待时间
	uint32  dwAPPSize;					//APP空间大小(主规约时用于判断最大共享APP空间大小设置)	
}TGyCfg;

typedef struct _TDevInfo{//每一设备信息表	
	uint32  dwDevID;					//设备ID
	uint32  dwAddress;				//模块本身地址	
	TSA	   saAddr;					//698地址
	uint32  dwMAddress;				//对方地址
	uint32  dwErrCnt;				//通讯错误计数
	uint32  dwProcTime;				//最近一次处理的时间
	uint8   byFlag;				
}TDevInfo;

typedef struct  _TCommIO{
    uint32 BufSize;					//缓冲区大小
    uint32 ReadPtr;					//读指针
    uint32 OldReadPtr;				//读指针
    uint32 WritePtr;					//写指针
    uint16	Address;				//地址码(主要用于发送)
    uint32	Flag;					//控制码(主要用于发送)
    uint8  *Buf;						//缓冲区
}TCommIO;

typedef struct _TPMI{
	//通讯控制
	uint32  dwTxdRetryCount;			//重发数次
	uint32  dwMaxErrCount;			//连续出错dwMaxErrCount次后通知数据库
    uint32  dwTxdBufSize;			//发送缓冲区大小
	uint32  dwRxdBufSize;			//接收缓冲区大小
	
	uint32  dwMaxDevNum;				//最大设备个数	
	//数据库个数控制
	uint32  dwMinLogicDevNum;		//最小逻辑库设备数
	uint32  dwMinRealDevNum;			//最小实际库设备数	
	uint32  dwGBAddress;		
}TPMI;

//主动式通信规约
typedef struct _TMGyInfo{	
	FB_H	fGetCfg;				//获得规约配置信息
	FB_HHHHH fTxMonitor;			//发送处理
	FD_DBHDH fSearchOneFrame;
	FV_HHH	fRxMonitor;				//接收处理	
	uint8	byType_698;
	FV_BHHB fInitCJFlag;            //初始化采集标识
}TMGyInfo;

typedef struct _TSGyInfo{
	uint32	dwGyNo;
	FB_H	fGetCfg;				//获得规约配置信息
	FB_H	fInit;					//初始化规约分配专用空间
	FB_V	fTxMonitor;				//发送处理
	FD_HDB	fSearchOneFrame;
	FV_V	fTimeOut;				//1秒超时中断(从规约用)
	FV_V	fRxMonitor;				//接收处理	
	FV_HHH	fFreshCfg;
}TSGyInfo;

typedef struct _TGyRunInfo{
	uint32	dwGyNo;
	HPARA	hApp;					//规约私有空间
}TGyRunInfo;

//*******************************  规约类定义区  *******************************//
typedef struct	_TProtocol{
	uint32 gyMode;					//是Master,还是Slave 	
	uint32 m_dwRealDevNum;			//所接实际库设备个数
	uint32 m_dwLogicDevNum;			//所接逻辑库设备个数
	HPARA hPara;					//协议相关参数
	TDevInfo *m_pDevInfo;			//实际库+逻辑库信息存放处

	uint32 dwPortID;					//端口ID号
	uint16 wPortType;					//端口类型
	uint16 wPortNo;						//端口号

	TPMI 	m_PMI;					//PROTOCOL类所需填写的信息
    TCommIO m_Txd;					//发送缓冲区的处理结构
    TCommIO m_Rxd;					//接收缓冲区的处理结构
    TCommIO m_RxdFrame;				//接收帧的缓冲区
    TCommIO m_TxdFrame;				//发送帧的缓冲区

	TSGyInfo gyInfo;	
	uint32	m_gyNo;					//当前规约序号
	TGyRunInfo GyRunInfo[MAX_GY_OF_PORT];
	uint32	dwGyNum;				//当前支持的规约个数

	uint32 m_dwSendCount;

	uint8 m_Flags[(MAX_FLAGNO+7)/8];
    
	uint32 m_dwDevNum;				//所接设备个数，系统不支持逻辑库与实际库同时存在且数量不相等的情况//sst?
	uint32 m_dwDevNo;
	uint32 m_dwDevID;

	uint32 m_dwResetPortCnt;			//自动复位端口记数器	
	uint32 m_dwResetPortWatch;
	uint32 m_dwMaxResetTime;

	uint8	byMasterNo;
	uint32 m_dwProtClass;			//规约类：主站or 从站
	uint32  m_dwProtocolType;		//规约类型（用于内部判断）
	uint32  m_dwHaveRxdFm;			//是否还有未处理完的帧
	uint32  m_dwGBAddressFlag;		//是否是广播地址
	
	uint16 m_dwRetryCount;			//重发次数统计
	uint32	m_dwNoDataDelay;		//无数据延时		
	uint32  m_dwOKFrameDelay;		//正常数据帧延时		
	
	FV_HD	fEventMonitor;			//事件监控	
	FV_V	fRxMonitor;				//接收处理	
	FV_V	fLinkBreak;				//连接中断该处理的函数
	FV_D	fUpdateNet;				//连接主站参数修改	
}TProtocol;

void TK_Slave(HPARA hArg);			//从规约管理任务
BOOL SetPMI(TProtocol *pProtocol,TPMI *pPMI);
BOOL SwitchToDevNo(TProtocol *pProtocol,uint32 dwDevNo);
BOOL InstallGy(TProtocol *pProtocol,TSGyInfo *pGyInfo);
void DisableRetry(TProtocol *pProtocol);
BOOL SwitchToNext(TProtocol *pProtocol);
BOOL proInit(TProtocol *pProtocol);
BOOL StartCommEvent(TProtocol *pProtocol,uint32 EventID,size_t EventValue);
void ResetRxdPtr(TProtocol *pProtocol);
void ResetTxdPtr(TProtocol *pProtocol);
TDevInfo *pGetDevInfo(void);
void NeatenIoBuf(TCommIO *pCommIO);
HPARA GethProtocol(void);
HPARA GethGy(void);
BOOL GetTSA(TSA *sa);
TDevInfo *pGetDevInfo(void);
TCommIO *GetTx(void);
TCommIO *GetRx(void);
HPARA GetRxFm(void);
BOOL gyIsEnUp(TProtocol *pPro);
void AddLinkBreakHook(FV_V fFun);
void AddUpdateNetHook(FV_D fFun);
void SwitchToNextLink(void);
uint16 GetRetryCount(TProtocol *pProtocol);
void IncRetryCount(TProtocol *pProtocol);
BOOL TxdRetry(TProtocol *pProtocol);
void ResetRetryCount(TProtocol *pProtocol);
uint32 GetPortID(void);
uint16 GetPortNo(void);
uint32 GetFlag(uint32 dwFlagNo);
void  SetFlag(uint32 dwFlagNo);
void  ClearFlag(uint32 dwFlagNo);
void  ClearAllFlag(void);
BOOL  CheckClearFlag(uint32 dwFlagNo);
uint32 GetFlagEx(uint32 dwFlagNo,uint8 *pFlag);
void  SetFlagEx(uint32 dwFlagNo,uint8 *pFlag);
void  ClearFlagEx(uint32 dwFlagNo,uint8 *pFlag);
BOOL  CheckClearFlagEx(uint32 dwFlagNo,uint8 *pFlag);

uint16 WriteToComm(uint32 Flag);
void DevCommRegister(uint32 Flag);

TPort *pGetPort(uint8 PortID);
uint32 ReadComm(uint32 dwPortID,uint8 *pBuf,uint32 dwLen,uint32 dwFlag);
uint32 OpenComm(uint32 dwPortID,UCommInfo *pCommInfo);
uint32 WriteComm(uint32 dwPortID,uint8 *pBuf,uint32 dwLen,uint32 dwMode);
uint32 CtrlComm(uint32 dwPortID,uint32 EventID,size_t EventValue);
//需要外部实现的函数
extern TPort *pGetPort(uint8 byPortNo);
extern void SetCommErr(uint32 dwDevID,uint32 dwCommStatus);

BOOL GetMGyInfo(uint16 wGyID,TMGyInfo *pGyInfo);
uint8 GetMGyNum(void);
char *pGetMGyName(uint8 no);
BOOL GetSGyInfo(uint16 wGyID,TSGyInfo *pGyInfo);

void PowerUp_VRunTime(void);
void Save_UStat_Dat(void);
void freshVoltStaPara(uint32 dwOAD);
void Task_mpVolStat(uint32 sec_now);
void MP_writeVolt(uint16 wMPNo,OOP_LONG3V_T *pVolt);
void ClearUStat(void);
#endif
