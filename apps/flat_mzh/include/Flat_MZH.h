#ifndef __FLAT_MZH__
#define __FLAT_MZH__
#include <stdio.h>
#include "__def.h"
#include "usrtime.h"
#include "usrfunc.h"
#include "usros.h"
#include "gdw698base.h"
#include "usrdos.h"
#include "Serial/misi.h"
//数据类型
//======================================== /
#define REQ_REAL				0					//实时
#define REQ_PARA				1					//电表参数
#define REQ_CURV				2					//曲线
#define REQ_DFRZ				3					//日冻结
#define REQ_MFRZ				4					//月冻结
#define REQ_CURVEX				5					//曲线补抄
#define REQ_EVENT_0				6					//定期采集
#define REQ_EVENT_1				7					//1级事件采集
#define REQ_EVENT_2				8					//2级事件采集
#define REQ_EVENT_3				9					//3级事件采集
#define REQ_TDREC				10					//停电事件采集
#define REQ_PAYINFO				11					//停电事件采集
#define REQ_EVENT_485			12					//485周期采集事件
#define REQ_DFRZ_Ex				13					//结算日冻结

#define	MAX_MZ_NUM				5					//最多可插入的模组个数

enum {
	MT_NONE = 0,			/* 无模块 */
	MT_PLC,					/* 载波 */
	MT_GPRS,				/* 4G/GPRS */
	MT_485,					/* 485 */
#if HAL_DRV_2022
	MT_YX,					/* 485 */
	MT_CAN,					/* CAN  5*/
	MT_BUS,					/* BUS  6*/
	MT_YK,					/* BUS  7*/
	MT_PTAC,               /* 模拟状态量 */
	MT_PT100,               /* PT100 */
	MT_232,					 /* RS232 */
	MT_XJ=0xB,
	MT_FH,
	MT_BT= 0xC0,			//自定义蓝牙
#else
	MT_YK,					/* 遥控 */
	MT_YX,					/* 遥信 */
	MT_PT100,               /* 模拟状态量 */
	MT_XJ=0xB,
	MT_BT= 0xC0,			//自定义蓝牙
	MT_EXTMT=0xF0,			/* 扩展模组 */
#endif
	MT_UART_MANG,
	MT_MAX
};

//重要任务类型
enum {
	TT_CURV_1MIN=1,									//1分钟冻结
	TT_CURV_5MIN,									//5分钟冻结
	TT_CURV_15MIN,									//15分钟冻结
	TT_CURV_HOUR,									//小时冻结
	TT_FRZ_DAY,										//日冻结
	TT_FRZ_MON,										//月冻结
	TT_FRZ_JSR,                                      //结算日
	TT_FRZ_DAY_BC,  //补抄任务
	TT_FRZ_CURV_BC
};

#define TP_MISI					100					//驱动程序的次高优先级
#define TP_MQTT					110				
#define TP_ETHERNETDRV			140
#define TP_HIGH					150					
#define TP_NORMAL				160					
#define TP_LOW					170					

#define TDF_SYSTEM_STACK		0x20000				//系统缺省使用的任务堆栈

#define NAME_DRV_SERIAL			"SerialDrv"			//串口驱动名
#define NAME_DRV_NET			"EtherNetDrv"		//网络驱动名

#define	MAX_NET_LINK_NUM		32					//最大网络连接
#define	MAX_SERIAL_NUM			(8+2+1+2+2+1+6+3)	//最多2个模块+2个485+1蓝牙+2can 2+bus+6个模组 3路分支
#define	MAX_CAN_NUM				2					//最多2个CAN端口
#define	MAX_BUS_NUM				2					//最多2个BUS端口
#define	MMSG_CJ_START			102					//采集启动
#define	MMSG_CJ_END				103					//采集终止
#define MMSG_CJ_SUCCESS			104   				//采集成功
#define MMSG_MP_CHANGE			105   				//测量点数目发生变更
#define	MMSG_DATA_UP			106					//数据上报
#define	MMSG_EVENT_UP			107					//事件上报
#define MMSG_SINGE_SETTIME		108					//单点对时
#define MMSG_SEACHER_METER		109					//搜表	

#define MMSG_FK_ALM				200					//告警(液晶任务接收)
#define MMSG_YK_OPEN			201					//遥控跳闸	
#define MMSG_YK_CLOSE			202					//遥控合闸	
#define MMSG_YK_STATUS			203					//遥控状态
#define MMSG_PARA_FRESH			204					//参数发生变化
#define MMSG_INIT				205					//初始化
#define MMSG_URGENTEVENT		206					//紧急事件

#define MMSG_MODULE_CHG			300					//模组插拔	


typedef struct _TDeviceCfg{
	uint32 dwName;									/*设备名称*///模块ID号
	uint32 dwType;									//设备类型
	uint32 dwAddress;								//自已的地址
	uint32 dwMAddress;								//对方的地址	
	TSA	  saAddr;		
}TDeviceCfg;

#define MCC_INITCOMM			(1<<8)				//端口重新初始化
#define MCC_CFGCOMM				(1<<9)				//端口重新初始化参数
#define MCC_GETCOMMCFG			(1<<10)				//获得当前通信口配置
//所需要的通讯事件类型
#define MCC_ReadComm			(1<<0)				//需要MEV_READCOMM事件
#define MCC_WriteComm			(1<<1)				//需要MEV_WRITECOMM事件
#define MCC_CommIdle			(1<<2)				//需要MEV_COMMIDLE事件
#define MCC_CommTxdIdle			(1<<3)				//MEV_COMMTXDIDLE事件
#define MCC_ChangeAddr			(1<<4)				//Socket修改对端地址和端口

//所需要的数据库事件类型			
#define MCC_DBASE				0xfff0	
#define MCC_CJ_START			(1<<4)				//采集任务启动事件
#define MCC_CJ_END				(1<<5)				//采集任务停止事件
#define MCC_MP_CHANGE			(1<<6)				//测量点变更事件
#define MCC_DATA_UP				(1<<7)				//数据上报事件
#define MCC_EVENT_UP			(1<<8)				//事件上报事件
#define	MCC_FRESHMETER			(1<<9)				//电能表数量变更
#define MCC_SINGE_SETTIME		(1<<10)				//单点校时
	
//所发送的事件类型
#define MEV_READCOMM			(1<<0)				//读事件
#define MEV_WRITECOMM			(1<<2)				//写事件
#define MEV_WRITECONT			(1<<3)				//继续写事件
#define MEV_COMMIDLE			(1<<4)				//通道空闲事件
#define MEV_COMMTXDIDLE			(1<<5)				//发送空闲事件
#define MEV_LINKBREAK			(1<<6)				//以太网连接断开
#define MEV_READCOMMCONT		(1<<7)				//继续读事件
#define MEV_UPDATENET			(1<<8)				//修改网络信息
/**
* @brief    订阅主题---数据中心消息接口
*/
#define MAX_TOPIC_LEN			(128)				//最大主题长度
#define MAX_LEN_APP_NAME		(32)
#define NAME_APP_SMIOS			"smiOS"				//系统管理器
#define NAME_APP_DIAL			"wirelessDCM"		//无线拨号
#define NAME_APP_CB				"ccoRouter"			//本地抄表
#define NAME_APP_MODULE_MANAGER	"mapManager"		//模组管理器
#if(SCU)
#define NAME_APP_CENTER			"dataCenter"		//数据中心
#else
#define NAME_APP_CENTER			"dbCenter"			//数据中心
#endif
#define NAME_APP_DESKTOP		"desktopGui"		//桌面显示
#define NAME_APP_RSPSAMPLE		"rspSample"			//遥信脉冲
#define NAME_APP_JC				"acMeter"			//交流采样
#define NAME_APP_FK				"stAmr"				//大用户用能管理(负控)
#define NAME_APP_JZQ			"puAmr"				//家庭智慧用能管理(集中器)
#define NAME_APP_TASKMANAGER	"taskManager"		//采集任务调度管理
#define NAME_APP_IOTMANAGER		"iotManager"		//物联管理

//SCU用到的
#define NAME_APP_UARTMANAGER	"uartManager"		//串口代理
#define NAME_APP_BTMANAGER		"btManager"			//蓝牙代理
#if ECU
#define NAME_APP_SCSMONITOR		"scsMonitor"		//安全管理
#else
#define NAME_APP_SCSMONITOR		"secManager"		//安全管理
#endif
#define MQTT_WAIT_TIME(t)		(t)

/** @brief 消息结构定义	*/
typedef struct tag_MSG_HRAD{

	union
	{
		uint8 pp;
		struct
		{
			uint8 prm : 1;		/**< 启动标志位（PRM=1，表示启动）			*/
			uint8 pri : 7;		/**< 优先级（数值越小优先级越高，0为最高优先级）			*/
		};
	};
	uint16	index;				/**< 消息序号（从0循环递增，响应消息同请求消息保持一致）			*/
	uint16	label;				/**< 消息标签（发送方附加标签，响应时带回）			*/
	char	source[MAX_LEN_APP_NAME];	/**< 消息发送方名称，字符串，以0结尾			*/
	char	dest[MAX_LEN_APP_NAME];		/**< 消息接收方名称，字符串，以0结尾			*/
} MSG_HEAD_T;

#define SET_HEAD_PRM(x)			head.prm = (x)
#define SET_HEAD_PRI(x)			head.pri = (x)
#define SET_HEAD_INDEX(x)		head.index = (x)
#define SET_HEAD_LABEL(x)		head.label = (x)
#define SET_HEAD_SOURCE(x)		strncpy(head.source, APP_NAME_SOURCE, APP_NAME_LEN_SOURCE)
#define SET_HEAD_DEST(x)		strncpy(head.dest, APP_NAME_DEST, APP_NAME_LEN_DEST)

#define MSG_HEAD_INIT(a,b,c,d)			\
	SET_HEAD_PRM(a);					\
	SET_HEAD_PRI(b);					\
	SET_HEAD_INDEX(c);					\
	SET_HEAD_LABEL(d);					\
	SET_HEAD_SOURCE(APP_NAME_SOURCE);	\
	SET_HEAD_DEST(APP_NAME_DEST)

//初始化系统管理器
void sysManagerInit(char *szAppName,FD_HDH fSysMsgIID0Deal,FV_HDH fSysMsgIID1Deal);
BOOL sysMsg_ReadVersion(char* szAppName, uint8* pBuf, uint16* len);
BOOL sysMsg_LogIn(char *szAppName,TTime *pAppTime,uint32 dwVer,uint32 *eventList,uint8 listNum);
BOOL sysMsg_LogOut(char *szAppName);
BOOL sysMsg_appIsRegister(char *szAppName,char *szReqAppName, uint8* pBuf, int* len);
BOOL sysMsg_SetTime(char *szAppName,TTime *ptime);
BOOL sysMsg_Reboot(char *szAppName);
BOOL sysMsg_GetRegApps(char *szAppName,uint8 *buf, uint16 wBufLen);
BOOL sysMsg_Subs(char *szAppName, uint32 *pSubsList, uint16 *pwMaxListNum);
BOOL sysMsg_ConfigNet(char *szAppName,char *NetName, uint32 dwIP,uint32 Mask,uint32 dwGate);
BOOL sysMsg_GetNetStatus(char *szAppName,char *NetName,uint32 *pdwNetStatus);
BOOL sysMsg_AddRoutes(char *szAppName,char *NetName, uint32 *pdwIPLst,uint8 listNum);
BOOL sysMsg_DelRoutes(char *szAppName,char *NetName, uint32 *pdwIPLst,uint8 listNum);
void sysMsg_startUrgentMsg(void);
BOOL sysMsg_GetContainerInfo(char *szAppName, char *szReqAppName, uint8* pBuf, int* len);
BOOL sysMsg_devInfo_Sn(char *pSen,uint8 byLen);
BOOL sysMsg_DevParaInfo(char* szAppName, uint8* pBuf, int* len);
BOOL sysMsg_ExecCommand(char* szAppName, char* szCommand);
BOOL sysMsg_DevRunInfo(char* szAppName, uint8* pBuf, int* len);
BOOL sysMsg_ChgSrvStatus(char* szAppName, int type, BOOL bRun, uint32 runTime);
uint8 sysMsg_GetPowerStatus(char *szAppName);

//新增维护
void weihuMQTT_Init(char *szAppName,FV_HDHD fMsgDeal);
BOOL weihuOperateLog(char* szAppName, uint8 byType, BOOL bSave);
BOOL weihuReadTrace(char* szAppName, uint32 dwTraceIndex, uint8* pTrace, uint16* pwLen);
BOOL weihuOpenWatch(char* szAppName, uint32* pPort, uint8 count, uint8 byFlag);
BOOL weihuCloseWatch(char* szAppName);
BOOL weihuReadWatch(char* szAppName, uint8* pWatch, uint16* pwLen);

//模组管理器
void mt_ManagerInit(char *szAppName);
void initMTManagerDaemon(void);
uint8 mt_getDevInfo(uint8 devNo);
BOOL mt_upDateSubModule(uint32 dwModleNo,char *fileName);
void mt_startMsg(uint8 MsgType);
BOOL getMtInfo(uint8 byDevNo,uint8 *pMtInfo,uint16 *pwBufLen);
BOOL getMtPosition(char* type, uint32* position, uint32* num);
BOOL queryMtInfo(uint8 byDevNo,uint8 *pMtType);
BOOL mt_ReStartPower(uint8 byDevNo,uint32 dwSecs);

uint32 set_length_buffer(uint8* dataBuf, uint32 dataLen);
uint32 get_length_buffer(uint8* dataBuf, uint32* dataLen);
uint32 set_data_buffer(uint8* dataIn, uint8* dataOut, uint32 dataLen);
uint32 get_data_buffer(uint8* dataIn, uint8* dataOut);
uint32 set_long_unsigned_buffer(uint8* dataBuf, uint16 wData);
uint32 get_long_unsigned_buffer(uint8* dataBuf, uint16* pwData);
uint32 get_double_long_unsigned_Bin(uint8* dataBuf, uint32 *dwData);
uint32 set_double_long_unsigned_Bin(uint8* dataBuf, uint32 dwData);
uint32 set_double_long_unsigned_buffer(uint8* dataBuf, uint32 dwData);
uint32 get_double_long_unsigned_buffer(uint8* dataBuf, uint32* pdwData);
uint16 gdw698buf_ComDCB_Ex(uint8 *pBuf,ComDCB *pcomdcb,TRANS_DIR td);
void swapTopic(char *topic,char *newTopic);
void getAppNameByTopic(char *topic,char *srcApp,char *desApp);
BOOL desktopGui_AppRegister(char *szAppName,char *ename,char *content,uint16 wContentDataLen,uint32 *pAppID);
BOOL desktopGui_AppExit(char *szAppName,uint32 dwAppID);
BOOL desktopGui_freshStatusBar(char *szAppName,char *pdisInfo,uint32 dwDisPlayTime);
BOOL desktopGui_freshToolBar(char *szAppName,uint8 *poslist,uint16 *data,uint16 freshPosNum);
BOOL desktopGui_msgBox(char *szAppName,char *pdisInfo,uint32 dwDisPlayTime);
BOOL desktopGui_CancelmsgBox(char *szAppName);
BOOL desktopGui_CancelPatrolDisplay(char *szAppName);
BOOL desktopGui_getAcriveAppID(char *szAppName,uint32 *pdwActiveAPPID);
BOOL desktopGui_Lightlcd(char *szAppName,uint32 dwOnTime);
BOOL desktopGui_ScreenStatus(char *szAppName,uint8 sType);
struct hal_device_lcd* desktopGui_GetLcd();

void desktopGuiInit(char *szAppName,FD_DH fGuiUp);

typedef struct _TTransProxy	{
		uint32	dwPortOAD;	
	#if(VER_2022)		
		ComDCB	commdcb;
	#else
		uint16	wCtrl;
	#endif
		uint32	dwFrameTimeout;		//帧超时
		uint16	wCharTimeout;		//字符超时
		uint8	*pRxBuf;
		uint16	wMaxRxBufSize;
		uint16	wRxDataLen;
	}TTransProxy;
BOOL TransProxyData(TTransProxy *pPara,uint8 *dataBuf,uint16 wDataLen);
void cjTask_ManagerInit(char *szApp);
void cjM_ManagerInit(FV_HDH fMsgDeal);
BOOL startSearchMeter(uint16 wSearchTime);

BOOL updateFileTrans(char* szDestFile, uint32 dwFileSize, uint16 dwPackSize,uint8 byFileFlag, uint8* pDestAddr, uint16 wLen,uint8 bySafe);
typedef struct _TCjTranInfo{
	uint32 dwPortOAD;		//端口号		double-long-unsigned，
	ComDCB  comm_DCB;
	uint16  wTimeOut;			//帧超时时间	long-unsigned，
	uint16  wCharTimeOut;		//字符超时时间	long-unsigned，
	uint32 dwDataLen;
	uint32 dwMsgFlag; 		
	uint16  wOffset;			//数据的偏移	
	uint8  Buf[512+128];			//发送数据内容	octet-string
}TCjTranInfo;

typedef struct _TSearchSet{
	uint32 dwPortOAD;		//端口号		double-long-unsigned，0xFFFFF代表所有端口
	uint16  wMins;			//搜表时长时间(分钟)	long-unsigned，			
	uint32 dwRxCmdTime;		//接收命令时间	
}TSearchSet;

typedef struct _TBroadCastInfo{
	ComDCB  comm_DCB;
	uint16  wTimeOut;			//帧超时时间	long-unsigned，
	uint16  wDataLen;	
	uint8  Buf[256];			//发送数据内容	octet-string
	uint8  byPro;				//协议号	
	uint8  byPrefixLen;			//前缀长度	
}TBroadCastInfo;

//载波报告数据信息
typedef struct _TCcoReportData{
	uint32	dwLength;
	uint32	dwMsgFlag;
	uint32	dwTag;
	uint8	Data[2048];
}TCcoReportData;

//串口代理报告数据信息
typedef struct _TSerialReportData{
	uint32	dwLength;
	uint32	dwMsgFlag;
	uint32	dwTag;
	uint8	Data[2048];
}TSerialReportData;

typedef struct _TDistributorData{
	uint32	dwLength;
	uint8   byChlType;
	uint8   byChlNumer;
	uint8	Data[2100];
}TDistributorData;

typedef struct _TSmeterData{
	uint8   portid;
	uint16  taskid;
	uint32  datalen;
	uint8   data[2048];
}TSmeterReportData;

//用于表升级
#define MAX_UPDATE_ERROR_TIMES			3	//允许的错误次数
#define MAX_UPDATE_MODULE_WAIT_TIME		300	//升级模块的最大等待时间
#define	UPDATE_MODULE_REQUEST_INTERVAL	10	//升级模块的通信报文请求间隔
typedef struct _TUpdateAddr {
	TSA		tsa;			//表地址
	uint8	blockStatus[512]; //bit位为1表示已发
	BOOL	bFinished;	//下装完成标志位
	uint8	byUpdateStatus;
}TUpdateAddr;

typedef enum {
	METER_STARTDOWNLOAD = 0,
	METER_SENDFILEBLOCK,
	METER_READBLOCKSTATUS,
	METER_STARTUPDATE,
	METER_CHECKUPDATESTATUS
}MeterUpdateStep;
typedef struct _TMeterUpdate {
	uint32  dwPort;
	BOOL	bUpdate;
	BOOL	bReset;		//复位标志
	char	szUpdateFile[256];
	FILE*   pFile;
	uint32	dwFileSize;		//文件大小
	uint32	dwPackSize;		//每帧传输大小
	uint32	dwCurSize;
	uint32	dwBlock;		//块序号
	TSA		groupAddr;		//组地址
	TUpdateAddr* pAddr;		//升级地址
	uint16  wAddrCount;		//表数量
	uint16	wStatusIndex;
	BOOL	bResponse;		//是否回复
	uint8	pSending[8096];	//正在发送报文
	uint16	wSendingLen;	//正在发送报文的长度	
	uint8	byError;		//失败次数
	uint8   bySafeFlag;
	MeterUpdateStep	stepStatus;	//升级步骤
	uint32	dwUpdateWaitTime;
	TSerialCfg	serialCfg;
}TMeterUpdate;

TMeterUpdate* pGet_ReqUpdateData(uint32 dwPort);
TUpdateAddr* pGet_ReqUpdateMeter(uint32 dwPortOAD);

typedef struct _TCcoUpdate {
	BOOL bUpdate;
	BOOL bCcoModule;
	uint8 byStatus;	//0:未开始升级, 1:请求升级，但未完成， 2:完成升级
	uint8 byError;
	uint32 dwLastReqTime;	
	uint32 dwUpdateWaitTime;
	char szUpdateFile[256];
}TCcoUpdate;
TCcoUpdate* pGet_ReqCcoUpdate();

BOOL Set_MeterUpdateStatus(TMeterUpdate* pMeterUpdate, BOOL bUpdate);
BOOL Set_CcoUpdateStatus(TCcoUpdate* pCcoUpdate, BOOL bUpdate);

//采集任务调度管理
void initTaskManger(void);
BOOL cjM_setMNodeAddr(uint32 dwPortID,uint8 *pAddr);
BOOL cjM_getNodeNum(uint32 dwPortOAD,uint32 *pdwNum);
BOOL cjM_getPLCMeterInfo(uint32 dwPortOAD,uint16 wStartNo,uint16 wNum,uint8 *pBuf,uint16 *pwMaxLen);
BOOL cjM_getHPLCRunInfo(uint8 byType);
BOOL cjM_getHPLCInfo(uint32 dwPortID,uint8 *pMNodeAdde);
BOOL cjM_getHPLCModuleInfo(uint32 dwPortID,uint8 *pModuleInfo);
BOOL cjM_getHPLCFreSpotInfo(uint32 dwPortID,uint8 *pFreSpotInfo);
BOOL cjM_addMeters(uint32 dwPortID,uint16 *MPS,uint16 wNum);
BOOL cjM_delMeters(uint32 dwPortID,uint8 *AddrList,uint16 wNum);
BOOL cjM_RouteInit(uint32 dwPortOAD);
BOOL cjM_getReportData(TCcoReportData *pData);
BOOL cjM_getMeterData(TSA *pSa,uint8 *pBuf,uint16 wTxLen);
BOOL cjM_getBroadCastTimeDelay(uint32 dwPortOAD,uint8 pro,uint8 *pData,uint16 wDataLen,uint16 *pwDelay);
BOOL cjM_BroadCastSetTime(uint32 dwPortOAD,uint8 pro,uint8 byBaud,uint8 *pData,uint16 wDataLen);
BOOL cjM_BroadCastMessage(uint32 dwPortOAD, uint8 byProType, ComDCB* pCom, uint8* pData, uint16 wDataLen);
BOOL cjM_setChannleCfg(uint8 byChannle);
BOOL cjM_setAreaCfg(uint8 byArea);
TSearchSet *pGetSearchSet(uint32 dwPortOAD);
TCjTranInfo *pGet_ReqTransData(int32 userNo,uint32 dwPortOAD);
BOOL cjM_HPLCTransData(TCjTranInfo *pTraninfo,uint8 *pRevData,uint16 *pwRevcBufLen);
BOOL cjM_startPLCSearch(uint32 dwPortOAD,uint32 dwSeachTime,uint8 byNodeRety,uint8 randomSliceNum);
BOOL cjM_CtrlRoute(uint32 dwPortOAD,uint32 dwCtrl);
BOOL cjM_getRouteStatus(uint32 dwPortOAD,uint8 byType,uint8 *pbyStatus);
BOOL cjM_stopPLCSearch(uint32 dwPortOAD);
BOOL cjM_updateHPLC(uint32 dwPortID,char  *filePath,uint8 fileType);
BOOL cjM_GetupdateHPLCResult(uint32 dwPortOAD,uint8 *pResult);
BOOL cjM_getMeterDataByCLL(uint16 wMPNo,uint8 *pBuf,uint16 wTxLen);
//本地通信管理（22规范），目前只用于上行程序
void ccoRouterInit(char *szApp);
BOOL ccoRouter_BeginUpdate(uint32 nPort, char* szPath, uint8 byType);

//物联代理通讯接口
typedef enum LOG_INFO_CHOICE 
{
	LOG_INFO_FILENAME = 0,
	LOG_INFO_FILETYPE
}LOG_INFO_CHOICE;

void iotManagerInit(char *szApp);
BOOL iotManager_InstallContainer(OOP_INSTALL_CONTAINER_CLIENT_T* pContainer);
BOOL iotManager_OperateContainer(char* szName, uint8 byType);
BOOL iotManager_ConfigContainer(char* szName, OOP_CONTAINER_CONFIG_CLIENT_T* pConfig);
BOOL iotManager_GetContainer(char* szContainer, OOP_CONTAINER_LIST_T* pList);
BOOL iotManager_InstallApp(char* szContainer, char* szApp, OOP_APP_INFO_CLIENT_T* pInfo);
BOOL iotManager_OperateApp(char* szContainer, char* szApp, uint8 byType);
BOOL iotManager_ConfigApp(char* szContainer, char* szApp, OOP_APP_CONFIG_CLIENT_T* pConfig);
BOOL iotManager_GetAppInfo(char* szContainer, char* szApp, OOP_APP_LIST_CLIENT_T* pList);
BOOL iotManager_ConfigAppLicense(OOPM_APP_LICENSE_CLIENT_T* pApp);
BOOL iotManager_GetAppLicense(char* szApp, OOPM_APP_LICENSE_CLIENT_T* pApp);
BOOL iotManager_UpdateSystem(char* szVersion, uint8 byType, OOP_FILE_INFO_CLIENT_T* pInfo);
BOOL iotManager_GetSystemInfo(char* szInfo, uint16* pLen);
BOOL iotManager_GetLogInfo(char* szFile, uint8 byType, LOG_INFO_CHOICE nChoice, OOP_LOG_INFO_LIST_CLIENT_T* pList);
BOOL iotManager_PackLogInfo(char* szSource, uint8 byType, LOG_INFO_CHOICE nChoice, char* szDest, char* szPackage, uint16 wMaxLen);
BOOL iotManager_DelLogInfo(char* szFile, uint8 byType, LOG_INFO_CHOICE nChoice);
BOOL iotManager_SetMonitorCfg(OOP_EVTCFG_3600_T* pCfg);

//蓝牙接口
int bt_QueryPara(OOP_BLUETOOTHINFO_T *pInfo,OOP_BTWORKPARAM_T *pPara);
BOOL bt_WorkParaSet(OOP_BLUETOOTHINFO_T *pInfo,OOP_BTWORKPARAM_T *pBlueToothPara);

void ackTrans(TCjTranInfo *pTranInfo,uint8 *pBuf,uint16 wLen);
void IncTransDataPtr(int32 userNo);
BOOL StartDbaseEvent(uint32 EventID,uint32 dwPara);
void freshTaskRunInfo(uint8 taskNo,uint32 dwExeTime,BOOL bAddSucc,uint32 dwSuccNum,uint32 dwSenFrameNum,uint32 dwRecvFrameNum);
uint32 GetDockerIP(int nNo);
//获取APP存放配置文件、数据文件等的上级目录
BOOL GetAppFullPath(char* appName, char* path, uint32 pathLen);
//获取APP存放Log的路径
BOOL GetAppLogPath(char* appName, char* path, uint32 pathLen);
//获取当前APP的运行路径
BOOL GetAppRunPath(char* path, uint32 pathLen);
//获取当前APP的可执行文件名
BOOL GetAppExecFileName(char* szAppName, uint32 maxLen);

//根据表档案获取设备类型
BOOL GetMeterDeviceType(OOP_METER_T* pMeter, uint32* pDevType);
//查看APP是否运行，并杀死
BOOL FindAppAndKill(char* szAppName);
//保证同名程序只有一个进程
BOOL KeepCurOneInstance(void);

///////////////////////////////////////////////////////////////
//	函 数 名 : GetUserType
//	函数功能 : 获取用户类型
//	处理过程 : 
//	备    注 : 该函数必须等连接上MQTT以后方可执行
//	作    者 : 吴阳
//	时    间 : 2023年8月30日
//	返 回 值 : uint8
//	参数说明 : 
///////////////////////////////////////////////////////////////
uint8 GetUserType();
#endif
