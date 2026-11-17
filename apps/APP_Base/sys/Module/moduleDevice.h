#ifndef _MODULE_DEVICE_H_
#define _MODULE_DEVICE_H_

#define MAX_MODULE_RXDELAY	3000 

#define FRAME_CTRL_DIR		BIT7	//传输方向位DIR
#define FRAME_CTRL_PRM		BIT6	//启动标志位PRM
#define FRAME_CTRL_ADD		BIT5	//地址域标识ADD

enum
{
	MDEVIC_PROC_INIT,		//初始化
	MDEVIC_PROC_PARASYN,	//参数同步
	MDEVIC_PROC_STATUS,		//当前状态	
	MDEVIC_PROC_IDLE,		//空闲
	MDEVIC_PROC_MAX,		//最大
};

#pragma pack(1)
//帧头
typedef struct {
	uint8	head;			//起始符
	uint16	len;			//长度
	uint8	ctrl;			//控制码
}PACK TFrame_Head;

//用户数据区
typedef struct {
	uint8	afn;			//应用功能码
	uint8	seq;			//帧序列域
	uint32	di;				//数据标识编码
}PACK TFrame_Data;

typedef struct {
	uint32	di;				//数据标识编码
}PACK TFrame_DataCtrl;

//帧尾
typedef struct {
	uint8	check;			//校验
	uint8	tail;			//结尾
}PACK TFrame_Tail;

typedef struct 
{
	uint8   validnum;		//有效路数
	uint32  changeCount;	//变位次数
	uint8	status;			//当前状态
	uint8	changeSta;		//最近一次变位状态
	uint8	changeTime[8];	//变位时间
}PACK TMDEC004101_H;

typedef struct
{
	uint32	cumCount;		//累计脉冲数
	uint16	cumMsec;		//累计统计时间（毫秒）
	uint32	cumSec;			//第1路累计统计时间（秒）
	uint32	cycCount;		//周期脉冲数
	uint32	cycMsec;		//周期统计时间（毫秒）
}PACK TMDEC004101_B;

typedef struct
{
	uint8	validnum;
	uint32	changeCount;
}PACK TMDEC004102_H;

typedef struct
{
	uint8	status;			//当前状态
	uint8	changeSta;		//最近一次变位状态
	uint8	changeTime[8];	//变位时间
}PACK TMDEC004102_B;

typedef TMDEC004101_H TMDEC054201;

//遥控相关

typedef struct
{
	uint8	model;		//模式 0-脉冲，1-电平
	uint16	with[8];	//脉冲宽度
}PACK TMDEC024301;

//模拟量
typedef struct
{
	uint8	num;		//模拟量路数
}PACK TMDEC004401_H;

typedef struct
{
	uint32	value;		//模拟量值
	uint8	rate;		//模拟量换算倍率
	uint8	unit;		//模拟量单位
}PACK TMDEC004401_B;

//电池模组
typedef struct
{
	char	chip[12];
	char	type[12];
	uint16	rateCap;	//额定容量mh
	uint16	cycles;		//额定充放次数
	uint8	voltage;	//额定电压
}PACK TMDEC004501;

typedef struct
{
	uint16  capacity;	//当前电池容量
	uint8	power;		//当前电池电量
	uint8	status;		//当前充放状态
	uint8	voltage;	//当前电池电压
	uint16	current;	//当前电池电流
	uint8	temper;		//当前电池温度
	uint8	cTime[6];	//上次充电时间
	uint16	chargCount;	//当前充电次数
	uint8	dTime[6];	//上次放电时间
	int16	dischCount;	//当前放电次数
}PACK TMDEC004502;

typedef struct
{
	uint16	errCount;	//电池异常发生总次数
	uint16	word;		//电池状态字
	uint16	flag;		//电池状态变位标志
}PACK TMDEC004503;

typedef TMDEC004503 TMDEC004601;

typedef struct
{
	uint8	remaintime;	//放电剩余时间
}PACK TMDEC004520;

#pragma pack()

typedef struct 
{
	uint8	reportId;		//主动上报
	uint32	rxDelayMax;		//应答超时时间	
	
	//路由状态信息
	uint8	proc_Step;		//内部次步骤
	uint8	proc;			//内部主步骤
	uint8	step_ignore;	//步骤忽略回复
	uint8	rxCtrl;			//控制域
	uint8	segRxNo;		//发送帧序号
	uint8	segTxNo;		//上次发送序号
	
	//帧数据相关
	uint32	lastTxFn;
	uint8	lastRxAfn;		
	uint32	lastRxFn;
	
	uint8	retry;			//重试次数
	
	//统计信息
	uint32	lastRxTime;		//最后一次成功接收时间
	
	uint8	slot;

	//模组数据
	uint16	shakeTime;		//遥信防抖时间
	uint8	yxFunc;			//遥信类型
	
	uint16	idleInter;		//刷新周期
	uint32	lastOperTime;	//最近操作时间
	uint8	nextFlag;		//下一步操作

	uint8	ctrlFrame;		//控制模组状态0-4字节，1-3字节
	uint8	ctrlFunTh;		//起始控制序号

	uint8	tmpFlag;

}TMDevice;

uint32 module_CheckFrame(HPARA hBuf,uint32 dwLen,uint32 bufSize);
#endif
