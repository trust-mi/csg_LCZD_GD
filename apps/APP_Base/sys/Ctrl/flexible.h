#ifndef _FLEXIBLE_H_
#define _FLEXIBLE_H_

//设备属性
#define FLEXIBLE_ATTR_PV	(0x21)	//光伏
#define FLEXIBLE_ATTR_CP	(0x22)	//充电桩
#define	FLEXIBLE_ATTR_ARI	(0x23)	//空调
#define	FLEXIBLE_ATTR_BS	(0x25)	//基站

//设备起始测量点号
#define FLEXIBLE_START_XYZH	(30)	//协议转换网关
#define FLEXIBLE_START_FZZZ	(60)	//分支装置
#define FLEXIBLE_START_TKTM	(90)	//柔性调控终端

#define FLEXIBLE_DEVTYPE_MONI	(1)	//监控设备
#define FLEXIBLE_DEVTYPE_CTRL	(2)	//调控设备

#define FLEXIBLE_DELAY_TIME		(6) //延时5秒


enum _flexibleType	
{
	FLEXIBLE_TYPE_CP,	//充电桩
	FLEXIBLE_TYPE_ARI,	//空调
	FLEXIBLE_TYPE_BS,	//基站
	FLEXIBLE_TYPE_MAX
};

typedef struct
{
	uint8	valid;	//有效BIT0-有效，BIT1-正在执行
	uint16	msds;	//开始时间
	uint16	mede;	//结束时间
	uint8	info[5];//信息
	uint16	hhmm;	//执行起始时间
	uint16	aTime;	//执行持续时间
}TFBTask;

//
#define FLEXIBLE_MP_NUM		(64)	//
#define FLEXIBLE_DATA_NUM	(7)		//设备数据

typedef struct
{
	uint8	valid;		//有效BIT0-监控设备,BIT1-调控设备 BIT7-进行中
	uint16	ctrlMp;		//控制测量点
	uint16	moniMp;		//监控测量点
						//数据状态
	uint8	dataValid[(FLEXIBLE_DATA_NUM+7)/8];
						//0-运行状态，1-工作模式，2-最高设置值，3-最低设置值，4-当前温度,5-初始溫度，6-当前功率
	uint32	data[FLEXIBLE_DATA_NUM];
}TFBDev;

typedef struct
{
	uint8	flexibleFlag;//调控状态1-正在进行中
	uint8	step_a;		//大流程
	uint32	operTime;	//操作时间

	uint16	step_b;		//中间流程
	uint16	step_c;

	uint16	mpStep;
	uint16	moniNum;	//监测设备数量
	uint8	mpFlag;		//监测设备变更 bit0-初始化 bit1-变更
	uint16	ctrlNum;	//控制设备数量
	TFBDev	devInfo[FLEXIBLE_MP_NUM];
	uint32	mpHash;

	uint32	hash;
	uint8	powerValid;	//功率有效值
	uint32	initPower;	//初始功率
	uint32	lastTime;	//最后一次执行时间
}TFBInfo;

typedef struct
{
	TFBInfo	proInfo;//过程信息
}TFBData;


void flexible_setData(uint16 index,uint8 id,uint32 value);
BOOL flexible_getData(uint16 index,uint8 id,uint32 *value);
uint32 flexible_getPower(void);
void flexible_getReanPower(void);
#endif
