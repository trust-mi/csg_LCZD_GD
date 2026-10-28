#ifndef __SYSDATA_H__
#define __SYSDATA_H__
#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif

#define	MAX_APP_NUM			(20)		//20个APP
#define MAX_REALTASK_NUM	(32)		//32个透传缓冲区,

//测量点数据
typedef struct _TMPPWOffRec {
	uint16 wMPNo;
	uint32 dwCnt;					//掉电总次数
	uint16 wFlag;					//标志
	uint32 dwTDTm[10];				//上10次停电时间  秒数,下标0为上1次，下标9为上10次
	uint32 dwSDTm[10];				//上10次上电时间
}TMPPWOffRec;

#define MAX_TD_METER 10
typedef struct{
	uint32 dwTime;					//存贮时间	
	//0供电时间，1复位次数，2月电控跳闸次数
	//3购电控跳闸次数，4--功控跳闸次数，5遥控跳闸次数
	//6停电时间、7停电次数,8日流量统计,9登录次数，10掉线次数
	//11-12电流/电压不平衡越限累计时间 13~14电流/电压不平衡运行时间 15~16电流/电压不平衡度平均值,
	//(17~19 电流零序、正序、负序平均值，20~22 电流零序、正序、负序平均值)
	uint32 Sta[23];
	//0日最小信号强度及发生时间，1日最大信号强度及发生时间 
	//2~3电流/电压不平衡度最大 4~5电流/电压不平衡度最小 6~7电流、电压不平衡度95%概率值 //8~13 电流/电压正序、负序零序最大值、14~19电流/电压 正序、负序零序最小值
	TMM2  MM[20];				
	uint8 byTDMeterNum;
	TMPPWOffRec	PWOffRec[MAX_TD_METER];
	uint32 PowerFactor[4][10];							//总ABC 0~9功率因数区段1-9累计时间
}TSysDData;

typedef struct _TSysMData{
	uint32 dwTime;					//存贮时间
	//0供电时间，1复位次数，2月电控跳闸次数
	//3购电控跳闸次数，4--功控跳闸次数，5遥控跳闸次数
	//6停电时间、7停电次数,8日流量统计,9登录次数，10掉线次数
	//11-12电流/电压不平衡越限累计时间 13~14电流/电压不平衡运行时间15~16电流/电压不平衡度平均值,
	//(17~19 电流零序、正序、负序平均值，20~22 电流零序、正序、负序平均值)
	uint32 Sta[23];
	//0~1电流/电压不平衡度最大 2~3电流/电压不平衡度最小 4~5电流、电压不平衡度95%概率值 //6~11 电流/电压正序、负序、零序最大值、12~17电流/电压 正序、负序、零序最小值
	TMM2  MM[18];
	uint32 PowerFactor[4][10];							//总ABC 0~9功率因数区段1-9累计时间
}TSysMData;

typedef struct 
{
	uint8 byAddress[6];
	BOOL bValid;
	uint8 byPortNo;				//所属端口
	uint8 byRule;				//规约号
	uint32 dwBaud;				//波特率
}New485Meter;

typedef struct  
{
	uint32	dwKeyTime;			//编程键开始时间
	uint8	byAct;				//按键状态
	uint8	byStatus;			//状态:0x5A编程状态 其他:非编程状态
	uint32	dwProgramTime;		//编程状态持续时间
}TProgram;

enum _broadcastType
{
	BROADCAST_TYPE_REAL,		//实时校时
	BROADCAST_TYPE_BROAD,		//广播
	BROADCAST_TYPE_PRECISE,		//精确
	BROADCAST_TYPE_SUBSEC,		//分段
	BROADCAST_TYPE_SETTIME,		//主站设置时间
	BROADCAST_TYPE_MAX,
};

//实时校时
typedef struct{
	uint16	mpno;				//测量点
	int16	error;				//误差
	uint16	dealmp;				//处理的测点
}TBTReal;

//广播
typedef struct{
	uint16	dealmp;				//处理的测点
	int16	error;				//误差
}TBTBroad;

//精确
typedef struct{
	uint16	mpno;				//测量点
	uint16	dealmp;				//处理的测点
	TTime	tTime;
	uint32	setTime;			//设置时时间；
}TBTPrecise;

typedef struct{
	uint8	county;
	uint32	lastBroad;			//广播间隔
	uint16	dealmp;				//处理的测点
}TBTSubData;

#ifdef FUNC_CURDROP
#define MAX_CURDROP_NUM	120	//负荷数据
typedef struct {
	uint32	lastTime;			//最近刷新周期
	int32	Data[MAX_CURDROP_NUM][6];
	uint8	index;				//负荷数据序号
	uint8	allFlag;			//满数据
	uint8	happenFlag[3];		//0x5A
	uint32	happenTime[3];
	int32	happenValue[6];
}TCurInfo;
#endif // FUNC_CURDROP
typedef struct{
	uint8	blockFlag;			//是否开启分段广播对时功能
	uint8	blockCount;			//分段校时次数
	uint8	blockBroadInter;	//两次广播间隔
	uint8	blockInter;			//两次校时间隔
	
	TTime	sTime;				//校时时间或开始时间
	TTime	eTime;				//结束时间
}TBTSubsec;

typedef struct{
	uint8	type;				//当前处理类型
	uint8	step;				//过程
	uint16	dealmp;				//处理的测点
	uint32	dealTime;			//处理时间
}TMSetTime;

typedef struct{
	uint8		type;      		//见_broadcastType
	TBTReal		real;			//实时校时
	TBTBroad	broad;			//广播
	TBTPrecise	precise;		//精确
	TBTSubData	subsec;			//分段
	TMSetTime	mainTime;		//主站对时
}TBroadTime;

enum _portMonitor{
	SER_MONITOR_RS485,			//运维485
	SER_MONITOR_BT,				//蓝牙
	SER_MONITOR_SSH,			//SSH	
	SER_MONITOR_MQTT,			//MQTT
	SER_MONITOR_MAX
};

//只监控活跃端口
#define SAFE_MONIOTOR_NUM		(20)//端口监控数量	
typedef struct{
	uint8	valid;				//有效bit0-有效
	uint8	type;
	uint16	port;				//端口名称
	uint8	status;				//打开
	uint8	data;				//有效时间
	uint32	dealTime;			
}TMoniotorInfo;

typedef struct {
	TMoniotorInfo infoList[SAFE_MONIOTOR_NUM];
}TSafeMoniotor;

typedef struct  
{
	uint8	byStatus;					//告警状态0x5A:发生 0xA5:恢复 其他:未发生
	uint32  dwStime;
	uint32  dwEtime;
}TCommLoss;

typedef struct  
{
	uint8	byStatus;					//告警状态0x5A:发生 0xA5:恢复 其他:未发生
	uint32  dwTime;
	uint32  swdata;
}TSwAbnormol;


#define MAX_SYSAI_NUM			(16)	//系统数据

typedef struct _TSysData{
	uint32	dwImagicB;	
										//系统保留一份最近一次存贮时间（来确定终端是否异常复位）	
	uint32	dwLastDSTM;					//存盘时间
	uint32	dwLastMSTM;					//存盘时间
	uint32	dwStartTime;				//最近一次上电时间(相对于2000年的秒数)
	uint32	dwStopTime;					//最近一次停电时间(相对于2000年的秒数)
	uint8	byBDFlag;					//由于上行通道离线导致的保电																		
	uint32	AI[MAX_SYSAI_NUM];			//0-GPRS信号强度,1-充电电池电压,2-时钟电池电压,3-外界温度
										//4-0级中继路由表数 5-1级中继路由表数 6-2级中继路由表数 …… 13-9级中继路由表数	
	uint32	dwAIValid;	
	uint8	byAlmStatus;				//告警状态 BIT0-流量越限,BIT1-时钟电池电压低BIT2-CPU,BIT3-MEM,BIT4-flash BIT5-备用电池
	TSysDData	DData;
	TSysMData	MData;
	uint32	dwLastFreshTime;			//最近一次刷新时间
	uint32	CSGGyApp[512];				//规约专用	
	uint32  lock_screen_stime;			//锁屏24h
	uint8	byBaltLowFlag;				//终端电池电量低标识
	char	szIMEI[16];					//远程通信模块ID
	uint8	byTimeFlag[192];			//校时标志
	uint8	byFDJSFlag;					//分段校时标志
	TProgram Program;					//编程键信息
	uint8   sys_securityflag;			//系统安全监测 BIT4-22端口 BIT5-35520 BIT6-USB
	TBroadTime	broadTime;				//广播校时
    uint32  lastDataInitTime;           //上一次数据初始化时间
	uint8	bak[40+144];
	uint32	dwLastMinSTM;               //存盘时间
	TCommLoss tCommLoss;				//通信中断
	uint16	wSwValid;					//开关异常检测标识
#if (1) //固定使用老保电结构
	TSwAbnormol tSwAbnormol[12];		//开关状态异常
	uint8	Reserved[15*1024+740];		//25-11-10 深圳程序已发布，增加dwLastMinSTM
#else
	TSwAbnormol tSwAbnormol;			//开关状态异常
	uint8	Reserved[15*1024+872];		//25-11-10 深圳程序已发布，增加dwLastMinSTM
#endif
	uint32	dwImagicE;
}TSysData;

typedef struct _dportInfo{
	uint32	comminDelay;		//通道最小通讯延时
	uint8	valid;
}TDPortDelay;

typedef struct {
	TDPortDelay	delay[32];
}TDPortInfo;

TSysData *pGetSysData(void);

void InitSysData(void);
void sysSaveNvRam(void);
void sysFreshDaemon(void);
void sysEventDaemon(void);
void sys_SaveAI(uint32 dwTimeNow);

uint8 sysYXReadFromModule(void);
void sysYXReadDaemon(void);
uint16 sysYXReadVer(uint8 byFlag);
uint8 sysYxRead(void);

void dport_freshDelay(uint16 mpno,uint32 delay);
BOOL dport_getDelay(uint16 mpno,uint32 *delay);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif

#endif
