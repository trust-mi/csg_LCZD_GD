#ifndef _GDW698BASE_H_
#define _GDW698BASE_H_
#include "usrtime.h"
#include "oopType.h"
#define HVER_VERDISP	"1.0"

#define OBJ_START_FLAG	0x68	//起始字符
#define CTRL_DIR		0x80	//传输方向位 0-下行;1-上行
#define CTRL_SC			0x08	//扰码标识位
#define PRM				0x40	//启动标志位 0-来自服务器;1-来自客户端
#define PRM_BIT			14

#define	MAX_HEAD_TAIL_LEN	37	//帧头帧尾的最大长度（含10字节APDU头信息）
#define MAX_SAPDU_SIZE	4096	//服务器端最大APDU长度
//任务类型
#define TT_DATA_CJ		1
#define TT_EVENT_CJ		2
#define TT_TRANS_CJ		3
#define TT_REPORT		4

#define TT_TRANS_METER	6
//控制类型
#define	FK_YK			1
#define	FK_MEK			2
#define	FK_BEK			3

#define	MT_PDPK			4
#define	MT_BTPK			5
#define	MT_FRPK			6
#define	MT_TMPK			7

//698容量配置
typedef struct tag_GDW698_Cfg{
	uint8	byMaxRatioNum;		//最大采集费率个数
	uint16	wMaxMPNum;
	uint8	byMaxGrpNum;
	uint8	byMaxYXNum;
	uint8	byPulseNum;
	uint8	byMax_sch_gen;		//普通方案个数
	uint8	byMax_sch_event;	//事件采集方案个数
	uint8	byMax_sch_trans;	//透传方案个数
	uint8	byMax_sch_report;	//上报方案个数

	uint16	wMaxTaskNum;		//最大任务个数
	uint8   byMaxYKNum;
}TGdw698Cfg;

extern TGdw698Cfg Gdw698Cfg;

#ifndef MAX_RATIO
#define MAX_RATIO		(Gdw698Cfg.byMaxRatioNum)
#endif
#define MAX_MP_NUM		(Gdw698Cfg.wMaxMPNum)
#define MAX_GRP_NUM		(Gdw698Cfg.byMaxGrpNum)
#define MAX_YX_NUM		(Gdw698Cfg.byMaxYXNum)
#define MAX_PULSE_INPUT	(Gdw698Cfg.byPulseNum)
#define YK_NUM          (Gdw698Cfg.byMaxYKNum)

#define MAX_SCH_GENERAL	(Gdw698Cfg.byMax_sch_gen)	//普通方案
#define MAX_SCH_EVENT	(Gdw698Cfg.byMax_sch_event)
#define MAX_SCH_TRANS	(Gdw698Cfg.byMax_sch_trans)
#define MAX_SCH_REPORT	(Gdw698Cfg.byMax_sch_report)
#define	MAX_698TASK_NUM	(Gdw698Cfg.wMaxTaskNum)

/** @brief oopType	*/
#define OAD				OOP_OAD_U
#define OMD				OOP_OMD_U
#define ROAD			OOP_ROAD_T
#define CSD				OOP_CSD_T
#define RSD				OOP_RSD_T
#define PRSD			OOP_PRSD_T
#define RCSD			OOP_RCSD_T
#define Date			OOP_DATE_T
#define Time			OOP_TIME_T
#define TI				OOP_TI_T
#define DAR				OOP_DAR_E
#define DATETIME		OOP_DATETIME_T
#define DATETIME_S		OOP_DATETIME_S_T
#define TimeTag			OOP_TIMEFLAG_T
#define Selector0		OOP_SELECTOR0_T
#define Selector1		OOP_SELECTOR1_T
#define Selector2		OOP_SELECTOR2_T
#define Selector3		OOP_SELECTOR3_T
#define Selector4		OOP_SELECTOR4_T
#define Selector5		OOP_SELECTOR5_T
#define Selector6		OOP_SELECTOR6_T
#define Selector7		OOP_SELECTOR7_T
#define Selector8		OOP_SELECTOR8_T
#define Selector9		OOP_SELECTOR9_T
#define Selector10		OOP_SELECTOR10_T
#define MSP				OOP_MSP_T
#define MSC				OOP_MSC_T
#define ComDCB			OOP_COMDCB_T
#define Variant			OOP_VARIANT_T

#define OOP_MAX_EVT_OADS	40
/** @brief 事件关联对象属性表	*/
typedef struct tag_OOP_EVT_OADS
{
	uint32		nNum;					/**< 关联对象属性个数			*/
	uint32		rsv;
	OOP_OAD_U	oad[OOP_MAX_EVT_OADS];	/**< 关联对象属性列表			*/
}OOP_EVT_OADS_T;

typedef struct tag_TVer{
	char	Factory[4];			//厂商信息
	char	proVer[4];			//应用协议版本
	TTime	proTime;			//协议生成时间

	char	hwVer[4];			//硬件版本
	TTime	hwTime;				//硬件时间
	char	Name[8];			//终端名称
}TVer;

typedef struct tag_OOP_YK_OPEN
{//遥控分闸
	uint32	YKSwNo;
	uint32	Mins_Alm;			//告警时间
	uint32	Mins_XD;			//限电时间
	bool	autoResume;			//自动合闸    bool（True：自动合闸；False：非自动合闸）
}OOP_YK_OPEN;

#define MAX_NUM_NEST	10		//嵌套次数
#define INVALID_LEN		0xFFFF	//表示需要特殊计算

//转换方向: TD12:1形参->2形参; TD21:2->1
typedef enum TRANS_DIR{ TD12, TD21 } TRANS_DIR;

//APDU定义
typedef enum APDU_TYPE{
	ATE_NULL = 0,
	LINK_Request = 0x01,		//预连接响应
	CONNECT_Request,			//建立应用连接请求
	RELEASE_Request,			//断开应用连接请求

	GET_Request=0x5,			//读取请求
	SET_Request,				//设置请求
	ACTION_Request,				//操作请求
	REPORT_Response,			//上报应答
	PROXY_Request,				//代理请求
	Security_Request=0x10,		//安全认证请求

	LINK_Response = 0x81,		//预连接请求
	CONNECT_Response,			//建立应用连接响应
	RELEASE_Response,			//断开应用连接响应
	RELEASE_Notification,		//断开应用连接通知

	GET_Response=133,			//读取响应
	SET_Response,				//设置响应
	ACTION_Response,			//操作响应
	REPORT_Notification,		//上报通知
	PROXY_Response,				//代理响应
	Security_Response=144,		//安全认证响应

	ATE_DATA_FN = 200,
	ATE_UNIT_DATA, ATE_ADDR, ATE_REP,ATE_TP, ATE_TAIL,ATE_TAIL_DOWN//方便程序编程增加，但不是真正的AFN TYPE
} APDU_TYPE;

//APDU GET的类型
typedef enum GET_TYPE{
	TP_GET_NORMAL = 1,
	TP_GET_NORMALList,
	TP_GET_RECORD,
	TP_GET_RECORDList,
	TP_GET_NEXT,
	TP_GET_MD5
}GET_TYPE;

typedef struct _TDATATYPE_LEN{
	OBJ_DATA_TYPE objType;
	uint16 wLen;
}TDATATYPE_LEN;


typedef enum FRAME_RESULT{
	FR_ERR,
	FR_NOT_START_FLAG,
	FR_LEN_NOT_EQUAL,
	FR_NOT_END_FLAG,
	FR_LESS,
	FR_OK,
	FR_FIX_OK
} FRAME_RESULT;

#pragma pack(1)
typedef struct OBJ_TAIL{
	uint16 wCheckCS;				//校验和
	uint8 byEnd;					//结束符
}PACK OBJ_TAIL;

//不带帧尾的帧定义
typedef struct OBJ_EXCEPT_TAIL{
	uint8  byStart;				//启动字符0X68
	uint16 wFmLen;				//帧长
	uint8  byCtrl;				//功能码C
	uint8  byAddrF;
	uint8  _byAddrStart;
}PACK OBJ_EXCEPT_TAIL;
#pragma pack()

typedef struct _TFrame698_FULL_BASE{
	OBJ_EXCEPT_TAIL *pFrame;
	uint8 *pDataAPDU;
	TSA  *pObjTsa;
	OBJ_TAIL *pTail;
}TFrame698_FULL_BASE;

typedef struct _TRxAPDU{
	HPARA	hMem;				//内存指针
	uint32	wMemSize;			//内存大小
	uint32	wRPtr;				//当前处理指针
	uint32	wOffset;			//读数据的数据个数偏移
	uint16	wOldReq;
	uint8	byRxCtrl;			//接收控制字
	uint32	dwApduWptr;
	uint32	dwRxTime;			//接收时间
	uint8	byPIID;
	uint8	byRxAddrType;		//地址类型
	uint8    byCtrl;			//BIT4-有无时间标签，BIT0-时间标签是否有效，BIT1-是否为分帧传输,BIT2--本帧有效,BIT3-1有后续帧
	TimeTag time_tag;
	uint8	byPrivate;			//安全类型
	uint8	abyRound[32];
	uint16	tx_seq_no;

	//用于读记录数据的临时变量
	uint32	dwLastCjTime;		//上次采集的时间，相对于2000年的秒数
	uint32	dwEndTime;			//采集结束的时间，相对于2000年的秒数	
	uint16	wMPOffset;			//上次采集到时间点的第几个量
	uint16	byFirst;
}TRxAPDU;

typedef struct _TsysCfgOther{	//总共300个字节
	OOP_SCURITYMODE_T	safeCfg;
	uint32 dwMins_BD;
	uint32 dwSecs_BDStart;
	uint32 dwLcdPass;
	uint8  link_authentication;	//连接认证模式(公共连接   (0)，  普通密码   (1)，  对称加密   (2)，  数字签名   (3))

	uint32 dwDisplayCtrl;		//巡显配置
	uint8  byDisplayInterval;	//巡显间隔
	uint8 byNetType;				//0x55 有线宽带，其他-以太网

	uint8  CFHourFlag[3];		//催费小时标识
	char  Info[139];			//催费信息
	uint8	szSIMCard[17];
	uint8	szPassWord[32];		//连接密码
	uint8	byUpPortNum;		//上报通道个数
	uint32	UpPortOAD[3];		//上报通道
	uint16 max_no_data_mins;		//允许与主站最大无通信时长（分钟），0表示不自动保电。
	uint16 max_power_delay_mins;	//上电自动保电时长（分钟），0表示上电不自动保电。
	
	uint32 threshold_Relay;
	uint16 mins_OverI;
	uint8 byGNetMode; //G网选择(BIT1~0, 0:自由选择 1:2G 2:3G 3:4G )BIT2: 1 保活机制打开,0 关闭, BIT3:鉴权类型

	uint32 dwSaveFlag;
}TsysCfgOther;

typedef struct _TRatePrice{
	uint8 priceNum; //费率个数
	uint32 priceArray[OOP_MAX_RATES];
}TRatePrice;//当前套费率电价

typedef struct _TBDSepPara{
	uint8  	BDCtrl;				//BIT0-保电投入,BIT1-自动保电投入
	uint16	wAutoBD;
	uint16	wOffLineBD;
	OOP_PRTTIME_T goopBDTime;
}TBDSepPara;

typedef struct _TJsonUpCmd{
	uint8 byCmdType;
	TI   intelTI;
	uint32 dwTimeStart;
}TJsonUpCmd;

//698上行参数
typedef struct _TSUp698Para{
	uint8 EnUp;					//允许主动上报	
	uint8 EnFollowUp;			//允许跟随上报	
	uint8 EnCall;				//允许主动通话	
	OOP_OADS_T upPortOADs;		//上报端口	
	//0、ssh 1、蓝牙 2、485, 3:232,      4: usb (0关闭, 255永久, 1-254分钟)
	uint32 RightLeftTime[5];      
	uint32 dwRightStartTime[5]; 
	uint8 safeMode_ctrl;			//BIT0-是否启用安全模式,BIT1-是否启用SAL安全应用数据链路层参数
	OOP_SWITCHIN_FLAG_T yxCfg;
	//安全配置
	OOP_SCURITYMODE_T safeCfg;
	//保电参数
	TBDSepPara	BDSepPara;
	//催费控制投入、解除
	uint8	cfCtrl;
	OOP_CALLFEE_T	cfPara;
	//校时模式(精确)
	OOP_SYNCCLOCK_T	sysClockMode;
	OOP_SYNCCYCLE_T  syncCycyle;
	uint8	setTimeMode;		//校时模式(0-主站授时，1-精确校时，2-GPS/北斗，255-其他)
	
	//剔除投入、解除(1投入，2解除)
	uint8 reJectCtrl;
	//组地址
	OOP_GRPADDR_T	grpAddr;

	int64 nPower_Safe;

	//功控告警时段	
	OOP_POWCON_TIME_T	pkPeriodCfg;
	//功控告警时间
	OOP_POWCON_WARNING_T pkAlmCfg;
	
	uint8	UpOffset[8];		//上报任务偏移周期	BIT1为1-代表1分钟任务上报采用当前周期	BIT5为1-代表5分钟任务上报采用当前周期
	TJsonUpCmd jsonCmd;
	uint8 sendTrick; //BIT7:1表示停电,0表示未停电,BIT6~0:停电后是否发心跳
	OOP_VISIBLEVAR32_T softBAVer; //备案号 可关闭复位功能
	uint8   byUpOADFlag;		//字段表示不论事件是否在采集方案中,发生都要上报. Bit0:表示30110200事件
	uint8	byResetCtrl;		//为1时,复位总是允许(不判断安全模式是否启用,适应山东现场)
	uint8   byReBootDlyTime;           //ECU复位延迟
	uint32  dwFlowLimit;//月流量限值
	uint32  dwEventFlag;//终端事件发生/恢复标识
	uint32  dwMaskFunc;//多功能位,如有特殊要求可在该变量实现。BIT0: 浙江停上电用,无效上电不上报
	uint32  byEvtFlag;//光伏终端事件发生/恢复标识
}TSUp698Para;

typedef struct _TDBTask698RunInfo{
	 uint8				id;
     uint8				taskState;  /**< 任务状态(enum)		*/
     DATETIME_S			startTime;  /**< 任务执行开始时间	*/
     DATETIME_S			endTime;    /**< 任务执行结束时间	*/
     uint16				sum;        /**< 采集总数量			*/
     uint16				successNum; /**< 采集成功数量		*/
     uint16				send;       /**< 已发送报文条数		*/
     uint16				receive;    /**< 已接收报文条数		*/
     BOOL				bValid;		/**< 有效标记			*/
}TDBTask698RunInfo;

#define MeterTimeIsOK(x,y)	((x->StsTimeErr[(y-1)>>3] & (1<<((y-1)&0x07))) == 0)
#define SetMeterTimeErr(x,y)	((x->StsTimeErr[(y-1)>>3] |= (1<<((y-1)&0x07))))
#define ClrMeterTimeErr(x,y)	((x->StsTimeErr[(y-1)>>3] &= ~(1<<((y-1)&0x07))))

#define MeterIsDwn(x,y)		(x->MeterDwn[(y-1)>>3] & (1<<((y-1)&0x07)))
#define SetMeterDwn(x,y)	(x->MeterDwn[(y-1)>>3] |= (1<<((y-1)&0x07)))	
#define ClrMeterDwn(x,y)	(x->MeterDwn[(y-1)>>3] &= ~(1<<((y-1)&0x07)))	

#define MeterIsErr(x,y)		(x->MeterErr[(y-1)>>3] & (1<<((y-1)&0x07)))
#define SetMeterErr(x,y)	(x->MeterErr[(y-1)>>3] |= (1<<((y-1)&0x07)))	
#define ClrMeterErr(x,y)	(x->MeterErr[(y-1)>>3] &= ~(1<<((y-1)&0x07)))		
#define MeterIsFly(x,y)		(x->MeterFly[(y-1)>>3] & (1<<((y-1)&0x07)))
#define SetMeterFly(x,y)	(x->MeterFly[(y-1)>>3] |= (1<<((y-1)&0x07)))	
#define ClrMeterFly(x,y)	(x->MeterFly[(y-1)>>3] &= ~(1<<((y-1)&0x07)))			

#define MeterIsStop(x,y)	(x->MeterStop[(y-1)>>3] & (1<<((y-1)&0x07)))
#define SetMeterStop(x,y)	(x->MeterStop[(y-1)>>3] |= (1<<((y-1)&0x07)))	
#define ClrMeterStop(x,y)	(x->MeterStop[(y-1)>>3] &= ~(1<<((y-1)&0x07)))

#define MeterTimeIsOK2(x,y)	((x->MeterTimeSlip[(y-1)>>3] & (1<<((y-1)&0x07))) == 0)
#define SetMeterTimeSlip(x,y)	((x->MeterTimeSlip[(y-1)>>3] |= (1<<((y-1)&0x07))))
#define ClrMeterTimeSlip(x,y)	((x->MeterTimeSlip[(y-1)>>3] &= ~(1<<((y-1)&0x07))))	

typedef struct _TMeters_status{
	uint8 StsTimeErr[512];	//电能表时间超差
	uint32 dwTimeTimeErr[4096];
	uint8 MeterErr[512];		//电能表超差  注意Q20的测量点个数要防护,对arm9长度有影响
	uint32 dwTimeCIErr[4096];
	uint8 MeterFly[512];	//电能表飞走
	uint32 dwTimeFlyErr[4096];
	uint8 MeterStop[512];	//电能表停走
	uint32 dwTimeStopErr[4096];
	uint8 MeterTimeSlip[512];//时钟偏差
	uint16 MeterStopMins[4096];	//电能表停走累计时间
	uint8 MeterDwn[512];	//电能表示度下降
	uint32 dwTimeCIDwn[4096];
	uint32 dwOldCI[4096];
	uint32 dwOldTime[4096];
}TMeters_status;

//从698规约接口需要外部实现的地方
typedef struct _TSysPara{
	OOP_TSA_T		sysAddr;	//单地址
	OOP_TSA_T		MeterAddr;	//电表通信地址
	uint16			wPort_WEIHU;//维护端口号
	OOP_DAYPERIOD_T  dayCfg;	//终端日时段
	OOP_TSA_T       WEIHUAddr;
	uint8			byUsrType;	
}TSysPara;

//数据采集任务参数
typedef struct _TDataCjPara{	
	uint8	by311CEnable;		//电表数据监控
	uint8    by311CPara;
	uint8	byMacCheck;			//MAC校验使能
	OOP_EVTCFG_310F_T cfg310F;	//抄表失败参数
	OOP_SEARCHPARAM_T SeachMeterPara;
	OOP_TIMINGSEARCH_T SeachMeterPara2;
	OOP_TI_T freshPLCIntel;
	uint8 byHPLCChanle;
	uint8 chanleChang;
	uint8 byHPLCArea;
	uint8 areaDentify_switch;       // 台区识别启停标志 
	uint8 *MPFail;
	uint8 *failTimes;
	uint8 CommErr[512];			//测量点错误标识
	uint8 CommErrSts[512];		//测量点错误标识
	uint32	dwEvNo;
	OOP_VOLTPARAM_T  voltagePara;    //电压合格率参数
}TDataCjPara;

//特殊采集参数!!!4字节对齐 有效参数100字节(数据库更新时同步更新)
typedef struct _TDataSPCjPara{	
	uint32	magic;				//0x12345678 代表有效
	uint32	singleCURVDI;		//单相表曲线抄读控制字(台体测试时使用0x061001FF 和 实际0x06100101的有差异)	
	//0代表采集当前周期（目前只有山东采集当前周期），其他代表采集上一周期
	uint8	byCjOffset_0;		
	uint8	byMaxRealCjNum;		//非冻结任务的最大采集次数（曲线中终端冻结也受此控制）,0代表不限次数
	//1分钟曲线数据源是否来自于终端冻结（BIT0~BIT15代表1~15号抄表规约,位为1代表来自终端冻结）
	uint16	wCurv_MIN1_DataS;		
	//5分钟曲线数据源是否来自于终端冻结（BIT0~BIT15代表1~15号抄表规约,位为1代表来自终端冻结）
	uint16	wCurv_MIN5_DataS;		
	//15分钟曲线数据源是否来自于终端冻结（BIT0~BIT15代表1~15号抄表规约,位为1代表来自终端冻结）
	uint16	wCurv_MIN15_DataS;		
	//60分钟曲线数据源是否来自于终端冻结（BIT0~BIT15代表1~15号抄表规约,位为1代表来自终端冻结）
	uint16	wCurv_HOUR_DataS;		
	//日冻结数据源是否来自于终端冻结（BIT0~BIT15代表1~15号抄表规约,位为1代表来自终端冻结）
	uint16	wFRZ_DAY_DataS;		
	//月冻结数据源是否来自于终端冻结（BIT0~BIT15代表1~15号抄表规约,位为1代表来自终端冻结）
	uint16	wFRZ_MON_DataS;
	uint16  wFrz_JSR_DataS;		//结算日
	//是否采集载波事件
	uint8	byCjZBEvent;
	uint8   byFrz_Day; //BIT0:日冻结时标不对时,用实时转存,BIT1:时标不对时,不存储,BIT2:交采是否需要补存日冻结
	uint8   byMonData;//645月冻结来源 BIT0: 月末日冻结,BIT1:结算日
	uint8   curve_Frz_real;//BIT0:分钟冻结遥测量来自实时转存;BIT1:表内无电能曲线时实时转
	uint8   byBCFrzDays;//交采日冻结补采天数,BIT7:表示存储时标23:59,BIT6:上日00:00
	uint8   byEventFunc;//事件类特殊用法 BIT0: 首次事件个数不为0就上报,BIT1:698表事件用方法9
	uint8   byEvent3011;// 3011停电事件里面的上电时间开关
	uint8   byCjExtFunc;//BIT0: 1,明文抄读电表时间
	uint8	Resv[75];	
	uint32	crc;	
}TDataSPCjPara;

/*
typedef struct _TPkTM{
	uint8	byTmNum;			//时段个数
	uint16	Mins_TMEnd[19];		//时段(相对于0点的结束时间)
	uint8	Type_TM[19];		//0-不控制 1-控制 2-控制2
	TTime	TimeStart;			//时段执行开始时间
	TTime	TimeEnd;			//时段执行结束时间
	uint8	byFreq;				//执行频率
	uint32	dwFlag;				//标志omm
}TPkTM;
*/
typedef struct _TMetCfg_Base{
	uint8	byUserType;		//用户大类号及用户小类号D7~D4：编码表示本电能表所属的用户大类号，数值范围0~15，依次表示16个用户大类号。
 							//D3~D0：编码表示本电能表所属的用户小类号，数值范围0~15，依次表示16套1类和2类数据项的配置
	uint8    byProtocolNo;	//通信协议号
	uint16	wMPNo;			//对698 代表序号
	uint32	dwPortOAD;
	uint8	byBaud;			//波特率300、600、1200、2400、4800、7200、9600、19200
	TSA		meter_addr;
	TSA		cll_addr;
}TMetCfg_Base;

typedef struct _TGRPCtrlPara{
	uint8	byTmPKSchNo;				//时段功控方案号
	uint8	byFlag_TMPK;				//时段功控投入标识
	uint8	byFlag_PK;					//功控投入标志
	uint8	byFlag_EK;					//电控投入标志

	int64	nPower_PDPKFix;				//下浮控定值
	uint8	byMin_PDPKSlide;			//下浮控滑差时间
	uint8	byCoft_PDPK;				//下浮控浮动系数
	uint8	byMin_PDDelay;				//下浮控后延时
	uint8	byCoftDir_PDPK;				//下浮控系数符号
	uint16	wMins_PDXD;					//临时限电时间
	uint8	Min_PDAlm[4];				//下浮控轮次告警时间,华北

	uint32	dwPDOnTime;					//下浮控投入的起始时间
	int64	nPower_PDFrz;				//下浮控控后冻结值
	uint8	byEKType;					//0-电量控，1-电费控
	uint8	byHCTime;					//功率控制的功率计算滑差时间（范围：1~60）BIN min 1
	uint8	byPKLCFlag;					//功控轮次标志位 BS8 1
	uint8	byDKLCFlag;					//电控轮次标志位 BS8 1
	uint8	unit_valid;					//单元有效标识
}TGRPCtrlPara;

typedef struct _GB698_GRP_CFG{
	TGRPCtrlPara  tGRPPara;
	OOP_CFGUNIT_8109_T  para8109;		//时段功控参数
	OOP_CFGUNIT_810A_T  para810A;		//厂休控参数
	OOP_CFGUNIT_810B_T  para810B;		//报停控参数
	OOP_CFGUNIT_810C_T  para810C;		//购电控参数
	OOP_CFGUNIT_810D_T  para810D;		//月电量控参数
}GB698_GRP_CFG;

typedef enum OBJ_PRIVATE_TYPE{
	eSECURITY_RN = 0,
	eEXPRESS_MAC,
	eSECRET_TEXT,
	eSECRET_MAC,
	eEXPRESS_RN_MAC
}OBJ_PRIVATE_TYPE;

/** @brief 事件记录	*/
#define MAX_RAM_EVENT_NUM	512

typedef struct _TMeterEvent{
	uint16 wMPNo;
	uint16 validFlag;
	uint32 dwLastNum;
	OOP_ROAD_T eventRoad;
	uint32	dwFreshTime;
}TMeterEvent;

#define MAX_EVENT_USERS		16
#define MAX_TMP_EVENT_NUM	512
typedef struct _TAlmsCtrl{
	uint16	r_pos[MAX_EVENT_USERS];
	uint16	wPtr;						//事件个数
	uint32	user_critical[MAX_EVENT_USERS];
	uint8	user_flag[MAX_EVENT_USERS];
	
	int		usrNo;						//数据更新用户号	
	TMeterEvent tmpEvent[MAX_TMP_EVENT_NUM];
	TMeterEvent meterEvent[MAX_RAM_EVENT_NUM];

	uint8	eventEnFlag[32];			//事件是否允许标识(位1序号对应 EventNoList 序号)
	uint8	eventEnUpFlag[32];			//事件是否允许上报标识(位1序号对应 EventNoList 序号)

	uint32	dwRec_No;
	uint8	UpCount[MAX_RAM_EVENT_NUM];	//上报次数（上报3次无应答后，断开连接，总计4次后切换到下一事件上报）
	uint8	byTmpNum;
	
	//回路巡检事件临时变量
	OOP_TARUNMODE_T oldRunState;
	OOP_LOOPSTAT_T lastLCStatus;
	uint8 chipChangId[4096][218];
	uint8 byLastLCStatus;
	uint32	LastLcTime[4];
	uint8	byFreshPtr;				//是否需要刷新读写指针
	TMeters_status	Meters_status;
	OOP_NODEVERSIONINFO_T routeInfo;
}TAlmsCtrl;

typedef enum _AlmType{
	occur=1,
	resume
}AlmType;

#define MAX_UPTASK_USERS	8

typedef struct _TUpTaskInfo{
	uint32	dwTime;					//任务的启动时间
	uint8	taskNo;					//任务号	
	uint32	dwPrio;
	uint32	dwInterval;
}TUpTaskInfo;

typedef struct _TUpTasksCtrl{
	uint8	r_pos[MAX_UPTASK_USERS];
	uint32	user_critical[MAX_UPTASK_USERS];
	uint8	user_flag[MAX_UPTASK_USERS];
	uint32	exeTime[256];			//上次执行时间

	TUpTaskInfo	tasklist[256];
	uint8	byWPtr;					//写指针
}TUpTasksCtrl;

//需要应用单独实现的函数
extern BOOL checkRight(uint8 act,uint32 omd,uint8 byPrivte);
extern void WriteEvent(uint16 wMPNo,uint32 oadd,OOP_EVENT_T *pEvent);
extern void WriteEvent1K(uint16 wMPNo,uint32 oadd,OOP_EVENT_1K_T *pEvent);

void gdw698Init(TGdw698Cfg *pCfg);
HPARA gdw698_malloc(uint32 dwSize);
void gdw698_free(HPARA hMem);
BOOL oi2class(uint16 oi,uint8 *pbyclass);
uint16 get_max_OAD_reponse_len(uint32 dwOAD);
uint32 gdw698Buf_Num(uint8 *pBuf,uint32 *pdw,TRANS_DIR td);
uint32 objGetDataLen(OBJ_DATA_TYPE objDataType,uint8 *pInBuf,uint8 byMax);
void DATETIME_Time(DATETIME *pdatatime,TTime *pTime,TRANS_DIR td);
void DATETIME_S_Time(DATETIME_S *pdatatime,TTime *pTime,TRANS_DIR td);
uint16 gdw698buf_TSA(uint8 *pBuf,TSA *psa,TRANS_DIR td,BOOL bAddHead);
uint16 gdw698bufLink_TSA(uint8 *pBuf,TSA *psa,uint8 byLogic,TRANS_DIR td);
uint16 gdw698bufLink_TSA_Oct_Str(uint8 *pBuf,TSA *psa,TRANS_DIR td);
uint16 gdw698OCTETVAR16_TSA(OOP_OCTETVAR16_T *pBuf,TSA *psa,TRANS_DIR td);
uint16 gdw698buf_WORD(uint8 *pBuf,uint16 *pword,TRANS_DIR td);
uint16 gdw698buf_DWORD(uint8 *pBuf,uint32 *pdword,TRANS_DIR td);
uint16 gdw698buf_float32(uint8 *pBuf,float *pfloat,TRANS_DIR td);
uint16 gdw698buf_OAD(uint8 *pBuf,uint32 *pdword,TRANS_DIR td);
uint16 gdw698buf_OMD(uint8 *pBuf,OMD *pomd,TRANS_DIR td);
uint16 gdw698buf_DATE(uint8 *pBuf,Date *pdate,TRANS_DIR td);
BOOL TimeHMSIsValid(Time *pTime);
uint16 gdw698buf_TIME(uint8 *pBuf,Time *ptime,TRANS_DIR td);
uint16 gdw698buf_DATETIME(uint8 *pBuf,DATETIME *pdatatime,TRANS_DIR td);
uint16 gdw698buf_DATETIME_S(uint8 *pBuf,DATETIME_S *pdatatime,TRANS_DIR td);
uint16 gdw698buf_TI(uint8 *pBuf,TI *pti,TRANS_DIR td);
uint16 gdw698Buf_long_unsigned(uint8 *pbuf,uint16 *pvalue,TRANS_DIR td);
uint16 gdw698Buf_Integer(uint8 *pbuf,char *pvalue,TRANS_DIR td);
uint16 gdw698buf_ROAD(uint8 *pBuf,ROAD *proad,TRANS_DIR td);
uint16 gdw698buf_CSD(uint8 *pBuf,CSD *pcsd,TRANS_DIR td);
uint16 gdw698buf_ComDCB(uint8 *pBuf,ComDCB *pcomdcb,TRANS_DIR td);
uint16 gdw698Buf_Variant(uint8 *pBuf,Variant *pvar,TRANS_DIR td);
uint16 gdw698Buf_unsigned(uint8 *pbuf,uint8 *pvalue,TRANS_DIR td);
uint16 gdw698buf_OI(uint8 *pBuf,OI *poi,TRANS_DIR td);
uint16 gdw698buf_TimeTag(uint8 *pBuf,TimeTag *ptimetag,TRANS_DIR td);
BOOL DTBinToShortTime(DATETIME_S *pType, TTime *pTm, TRANS_DIR td);
uint16 gdw698buf_DAR(uint8 *pBuf,DAR *pdar,TRANS_DIR td);
uint16 gdw698buf_BitStr_Max8B(uint8 *pBuf, uint8 *bit_s,TRANS_DIR td);
uint16 gdw698buf_float64(uint8 *pbuf,double *pdouble,TRANS_DIR td);
uint16 gdw698Buf_long64_unsigned(uint8 *pbuf,UDLONG *pvalue,TRANS_DIR td);
uint16 gdw698Buf_long64(uint8 *pbuf,DLONG *pvalue,TRANS_DIR td);
uint16 gdw698Buf_double_long_unsigned(uint8 *pbuf,uint32 *pvalue,TRANS_DIR td);
uint16 gdw698Buf_long(uint8 *pbuf,short *pvalue,TRANS_DIR td);
uint16 gdw698Buf_double_long(uint8 *pbuf,int32 *pvalue,TRANS_DIR td);
uint16 gdw698Buf_boolean(uint8 *pbuf,bool *pbool,TRANS_DIR td);
uint16 gdw698buf_Bit8Str(uint8 *pBuf,uint8 *pbyFlag,TRANS_DIR td);
uint32 gdw698Buf_MSP(uint8 *pBuf,MSP *pms,TRANS_DIR td);
uint16 TI2Mins(TI *pTI);
uint32 TI2Secs(TI *pTI);
uint32 gdw698Buf_MSC(uint8 *pBuf,MSC *pms,TRANS_DIR td);
uint32 gdw698buf_PRSD(uint8 *pBuf,PRSD *prsd,TRANS_DIR td);
uint32 gdw698buf_RSD(uint8 *pBuf,RSD *prsd,TRANS_DIR td);
uint32 get_csd_num_of_RCSD(uint8 *pRCSD);
BOOL get_no_csd_of_RCSD(uint8 *pRCSD,uint16 wNo,CSD *pcsd);
uint32 gdw698buf_PCSD(uint8 *pBuf,OOP_PCSD_T *pcsd,TRANS_DIR td);
uint16 fcs16(uint8 *cp, uint32 len);
FRAME_RESULT objSmockRead( TFrame698_FULL_BASE *pAfnBase, uint8 *Buf );
uint32 objGetAPDUSize(TFrame698_FULL_BASE *pAfnBase);
uint32 objGetFrameLength( TFrame698_FULL_BASE *pAfnBase );
uint32 gdw698_SearchOneFrame(uint8 byCtrl_Dir,BOOL bForce,HPARA hBuf,uint32 dwLen,uint32 *pdwOffset);
uint16 Make698FrameHead(TSA *sa,uint8 *pBuf,uint8 byLogic,uint8 byClientAddr);
uint32 Add698FrameTail(uint8 *pBuf,uint8 byCtrl,uint32 dwFrameLen);
BOOL AddTime(DATETIME_S *pStartTime,uint16 wtiNum,TI *pti,DATETIME_S *pRealTime);
uint16 GetTimePointNum(DATETIME_S *pStartTime,DATETIME_S *pEndTime,TI *pti);
BOOL get_data_content(uint32 oad,uint8 *pSrcData,uint8 *pData,uint16 *wTmp);
int32 acquire_UpTask_user(uint32 user_critical);
uint8 GetUpTaskNum(int32 userNo);
void IncTaskPtr(int32 userNo);
BOOL ReadNewUpTask(int32 userNo,TUpTaskInfo *pInfo);
BOOL get_X_data_of_buf(uint8 *pInbuf,uint8 byoffset,uint8 *poutbuf,uint16 *pwoutlen);

//在Flat_MZH中实现的功能
BOOL Event_Para_Read(uint32 oad_index,HPARA hPARA);
uint8 gdw698_data_type_lenth(uint32 oad,uint8 type);
uint16 MakeFileCrc16(char *szFileName);
BOOL Addr_IsAll_XX(OOP_TSA_T *psa,uint8 byAddLen,uint8 szkey);
uint8 get_addr_type(void);

#endif
