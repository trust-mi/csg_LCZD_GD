#ifndef _DUALCHANNEL_H_
#define _DUALCHANNEL_H_

#define	MAX_DUALCHAN_NUM	(12)	//12路遥控节点

//双路控测点起始序号
#define DUALCHAN_START_MCCB	(11)	//智能断路器起始测量号
#define DUALCHAN_START_FZ11	(110)	//1v1分支装置
#define DUALCHAN_START_FZ14	(111)	//1v4分支装置

//双路控设备类型
#define DUALCHAN_ATTR_FZZZ	(4)		//分支装置
#define DUALCHAN_ATTR_MCCB	(5)		//智能断路器

#define DUALCHAN_DELAY_TIME	(5)		//延时

//获取双控设备类型
enum _dualType
{
	DUALCHAN_TYPE_MCCB,
	DUALCHAN_TYPE_FZ11,
	DUALCHAN_TYPE_FZ14,
	DUALCHAN_TYPE_MAX,
};

//双路控数据
typedef struct
{
	uint8	mode;		//0-正式，1-测试模式
	uint8	valid;		//有效性
	uint8	flag;		//控制状态
	uint16	with;		//脉冲宽度
	uint32	hash;		//透传hash
	uint8	step;		//步骤
	uint32	operTime;	//操作时间
	uint8	retry;		//重发次数
	uint8   result;     //结果
}TDCNode;

enum _dealType
{
	DUALCHAN_DEAL_CTRL,	//控制
	DUALCHAN_DEAL_DX,	//断线检测
	DUALCHAN_DEAL_MAX,
};

//单个控制节点
typedef struct  
{
	uint8	dealType;	//1-控制，2-检查
	TDCNode	ctrl;		//控制
	TDCNode	check;		//断线检测
}TDCCtrl;

#define MAX_DCDATA_NUM	(7)

//告警类别
#define DUALCHAN_ALM_FHCTRL		(1<<0)	//负荷控制事件
#define DUALCHAN_ALM_LHFAIL		(1<<1)	//电表拉合闸失败
#define DUALCHAN_ALM_HLDX		(1<<2)	//回路断线
#define DUALCHAN_ALM_TOLHFAIL	(1<<3)	//电表拉合闸失败--超时
#define DUALCHAN_ALM_TOHLDX		(1<<4)	//回路断线--超时

typedef struct  
{
	uint8	valid;		//以下数据的有效性
	uint32	data[MAX_DCDATA_NUM]; //0-检测结果1-断线状态,2-继电器状态,3~6有关功率
	uint32	lastTime;	//最近一次检查时间

	uint8	cjStep;		
	uint32	cjTime;
	uint32	lastCjTime; //周期采集时间
	uint32	hash;

	uint8	almFlag;	//告警状态
}TDCData;

enum _dcType
{
	DUALCHAN_DC_CTRL,	//控制
	DUALCHAN_DC_DATA,	//数据
	DUALCHAN_DC_MAX,
};
//遥控节点信息
typedef struct
{
	uint8	index;		//最近一次检查测点
	TDCCtrl	dcCtrl[MAX_DUALCHAN_NUM];
	TDCData	dcData[MAX_DUALCHAN_NUM];
}TDCInfo;

void ctrl_setData(uint8 index,uint8 flag,BOOL bYk,BOOL bInit);
uint16 dualchan_getMpno(uint8 index);
void dualchan_setData(uint8 index,uint8 id,uint32 data);
uint8 dualchan_result(uint8 index);
uint32 dualchan_yxStatus(void);

void dualchan_setOther(uint8 index ,uint8 id,uint32 data);

uint8 dualchan_lcdTest(uint8 index,uint8 type);
BOOL dualchan_getStep(uint8 index,uint8 type,char *info,uint8 len);
#endif
