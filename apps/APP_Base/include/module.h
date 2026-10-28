#ifndef _SYSBASE_H_
#define _SYSBASE_H_
#include "app_config.h"

#ifdef FUNC_LVTS
#define MAX_MODULE_NUM	9	//模组个数
#else
#define MAX_MODULE_NUM	6	//模组个数
#endif
#define MAX_CHANNEL_NUM	6	//最大channel号

enum _module_type{
	MODULE_TYPE_NULL = 0,
	MODULE_TYPE_FUNCTRL,	//功能模块管理通道
	MODULE_TYPE_LOCAL,		//本地通信
	MODULE_TYPE_RS485,		//RS-485通信
	MODULE_TYPE_YX,			//遥信脉冲
	MODULE_TYPE_CAN,		//CAN通信（预留）
	MODULE_TYPE_MBUS,		//M-Bus通信
	MODULE_TYPE_CTRL,		//控制
	MODULE_TYPE_MNL,		//模拟量采集
	MODULE_TYPE_RS232,		//RS-232通信
	MODULE_TYPE_RMCTRL=11,	//远程通信管理通道
	MODULE_TYPE_RMDATA,		//远程通信数据通道
	MODULE_TYPE_FZ,			//分支监测数据通道
	MODULE_TYPE_BAT,		//电池管理数据通道
};

enum ModuleSta{
	MODULE_STA_INSERT,		//插入
	MODULE_STA_REMOVE,		//拔出
};

typedef struct{
	uint8	func;			//端口功能类型
	char	halName[32];	//hal节点名称
}TCsgMChan;

//功能模组
typedef struct {
	char	id[24];		//设备ID号
	char	factory[2];	//厂商代码
	char	chip[2];	//芯片代码
	uint8	ver[2];		//版本号
	uint8	verDate[3];	//版本时间
	char	type[12];	//模块型号
}TCsgMInfo;

typedef struct  
{
	uint8	valid;		//有效状态
	uint32	changeCount;//变位总次数
	uint8	status;		//最近一次状态
	uint8	change;		//最近1次变位状态
	TTime	chTime;		//最近1次遥信变位时间
}TCsgYxSta;

//脉冲数据
typedef struct  
{
	uint32	mcCount;	//累计脉冲数
	uint64	mcSec;		//累计脉冲时间
	uint32	mcInterCount;//周期脉冲个数
	uint32	mcInterMsec;//周期脉冲时间
}TCsgMcData;

typedef struct {
	uint8	valid;		//有效状态
	uint8	status;		//最近一次状态
	uint32	changeCount;//变位总次数
	uint8	change;		//最近1次变位状态
	TTime	chTime[6];	//最近1次遥信变位时间
	
	TCsgMcData mcData[6];//脉冲数据
}TCsgYxNow;

typedef struct{
	uint8	valid;
	uint8	change;		//变位状态
	uint8	shakeSta;	//防抖变位状态
	uint32	lastTime[6];//上次变位时间
	TTime	tTime[6];
}TCsgYxBw;

//遥信模组
typedef struct {
	uint8		valid;
	TCsgYxNow	now;	//当前状态
	TCsgYxBw	bw;		//变位状态
#ifdef FUNC_DATASHARE
	TCsgYxBw	pd;		//变位状态
#endif
}TCsgYxData;

//遥控模组
typedef struct
{
	uint16	yk;			//遥控状态
	uint16	led;		//led灯
}TMYkSta;

typedef struct {
	uint8	valid;
	TMYkSta	set;		//设置
	TMYkSta get;		//读取
	uint16	hlStatus;	//控制回路状态
}TCsgYkData;

#define MAX_MNL_NUM		(5)	//模拟量

typedef struct
{
	uint32	value;		//模拟量值
	uint8	rate;		//模拟量换算倍率
	uint8	unit;		//模拟量单位
}TCsgMnlInfo;

typedef struct
{
	uint8		valid;
	TCsgMnlInfo	info[MAX_MNL_NUM];
}TCsgMnlData;

typedef union
{
	TCsgYxData	yxData;
	TCsgYkData	ykData;
	TCsgMnlData	mnlData;
}TCsgMData;

typedef struct _TCsgMFun{
	uint8		flag;		//bit0-初始化，bit1-状态变更
	uint8		status;		//当前状态
	uint8		check;		//上次状态
	uint32		lastTime;	//最后一次变更时间
	uint8		chanNum;	//通道状态
	TCsgMInfo	info;
	TCsgMChan	channel[MAX_CHANNEL_NUM];
}TCsgModule;

//控制类型
#define MODULE_CTRL_CTRL	(BIT0)	//控制
#define MODULE_CTRL_WITH	(BIT1)	//模式变更
#define MODULE_CTRL_VALID	(BIT7)	//模式有效

typedef struct
{
	uint8		valid;		//控制类型
	uint8		flag;		//1-投入，0-取消

	uint8		model;		//输出模式
	uint16		with;		//脉宽
}TMCtrlInfo;

typedef struct{
	TMCtrlInfo	ctrlInfo[MAX_YK_NUM];
}TMCtrlData;

//电池信息
typedef struct{
	char	chip[13];	//电芯厂家
	char	type[13];	//电芯型号
	uint16	rateCap;	//额定容量mh
	uint16	cycles;		//额定充放次数
	uint8	voltage;	//额定电压
}TCapInfo;

typedef struct
{
	uint16  capacity;	//当前电池容量
	uint8	power;		//当前电池电量
	uint8	status;		//当前充放状态
	uint8	voltage;	//当前电池电压
	uint16	current;	//当前电池电流
	uint8	temper;		//当前电池温度
	TTime	chargTime;	//上次充电时间
	uint16	chargCount;	//当前充电次数
	TTime	dischTime;	//上次放电时间
	int16	dischCount;	//当前放电次数
}TCapNow;

typedef struct
{
	uint16	errCount;	//电池异常发生总次数
	uint16	word;		//电池状态字
	uint16	flag;		//电池状态变位标志
}TCapSta;

typedef struct
{
	uint8	remaintime;	//电池放电剩余时间
}TCapRem;

typedef struct
{
	uint8	valid;		//有效
	uint8	type;		//0控制,1-维护
	uint8	flag;		//0停止,1-开启  
}TCapCtrl;

enum _batctrl{
	MODULE_BAT_CTRL,	//电池控制
	MODULE_BAT_WH,		//电池维护
	MODULE_BAT_MAX		
};

typedef struct
{
	uint8		valid;
	TCapInfo	info;
	TCapNow		now;
	TCapSta		status;
	TCapRem     remain;
	TCapCtrl	ctrl[MODULE_BAT_MAX];
	uint8		ctrlStep;
}TCapData;

typedef	struct _TCsgModuleInfo{
	TCsgModule	module[MAX_MODULE_NUM];
	TCsgMData	data[MAX_MODULE_NUM-1];
	TMCtrlData	ctrlData;
	TCapData	batData;
}TCsgModuleInfo;


#define MAX_LINK_NUM	(3)

typedef struct  
{
	uint8	ispInfo;	//运营商
	uint8	intensity;	//信号强度
	uint8	generation;	//网络制式
	uint8	simCard;	//SIM卡插入状态
	uint32	ip;
	char	imsi[16];
	char	iccid[32];
	char	imei[16];
	char	phone[24];
	char	ver[24];
}TLinkInfo;

typedef struct {
	uint32		nowDay;
	uint32		lastDay;
	uint32		nowMon;
	uint32		lastMon;
}TTraffic;

typedef struct {
	uint32		lastTime;
	uint32		count;
}TComLastInfo;

typedef struct _TCsgLink{
	uint8		flag;			//状态 bit0-初始化，bit1-
 
	uint32		channel;		//通道编号
	uint8		status;			//当前状态
	uint32		lastCommTime;	//最后一次通讯时间
	uint32		lastDetailTime;	//最后一次操作时间
	uint8		type;			//通道类型
	uint8		encrypt;		//加密状态
	uint8		mode;			//通道模式；server，client
	TLinkInfo	info;
	TTraffic	traffic;
	TComLastInfo lastInfo; 
}TCsgLink;

typedef struct _TCsgChannel{
	uint8		flag;
	TCsgLink	link[MAX_LINK_NUM];
	uint32		lastFlowlTime;
}TCsgUpLink;

//接口函数

uint8 module_getType(uint8 id);
uint8 module_getStatus(uint8 index);
uint8 module_getFunIndex(uint8 func,uint8 th);
BOOL module_getIndexInfo(uint8 index,uint8 id,HPARA hData,uint32 len);
BOOL module_getHalName(uint8 index,uint8 *name);
BOOL module_baseUseType(uint8 type);
void module_freshData(uint8 index,uint8 id,uint8 no,HPARA hData);
BOOL module_getData(uint8 index,uint8 id,HPARA hData);
uint8 module_getFunTh(uint8 type,uint8 index);

uint32 module_yxData(BOOL bNow,uint32 *data);
uint32 module_yxChange(void);
#ifdef FUNC_DATASHARE
BOOL module_yxPdData(uint8 index,TCsgYxBw *pInfo);
BOOL module_yxMcData(uint8 index,uint8 no,uint32 *mcCount);
uint8 module_yxPdChange(void);
void module_ycClearChange(uint8 index);
#endif


void module_setCtrlData(uint8 index,uint8 flag,uint8 model,uint16 with);
void module_setCtrlWith(uint8 index,uint8 model,uint16 with);
BOOL module_getCtrlWith(uint8 index,uint8 *model,uint16 *with);
BOOL module_getCtrlOut(uint8 index,uint8 *flag);
BOOL module_checkCtrlWith(uint8 index,uint8 num);

void module_setBatCtrl(uint8 index,uint8 type,uint8 flag);
BOOL module_getBatCtrl(uint8 index,uint8 *type,uint8 *flag);

BOOL link_getData(uint32 channel,uint8 id,HPARA hData,uint32 len);
void link_setData(uint32 channel,uint8 id,HPARA hData,uint32 len);
BOOL link_getTraffic(uint32 channel,uint8 id,HPARA hData,uint32 len);
void localModule_getAsset(uint8 id,HPARA hData,uint8 len);
#endif
