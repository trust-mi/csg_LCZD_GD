#ifndef _PLUGPLAY_H_
#define _PLUGPLAY_H_

#ifdef PEE_DEEP_APP
#define MAX_PLUG_NUM		200		//即插即用设备个数

//接入电能表信息
typedef struct{
	uint8	valid;			//有效标志
	uint8	status;			//台区识别情况
	uint16	phase;			//相位
	uint32	topoTime;		//拓扑时间
	uint8	addr[6];		//地址
	uint8	father[6];		//地址
}TPlInfo;

typedef struct{
	TPlInfo plugInfo[MAX_PLUG_NUM];
	uint32	lastTopoTime;	//上次拓扑时间
	uint16	inter;			//拓扑特征电流间隔
	uint16	dealId;			//处理ID
	uint8	step;			//步骤
	uint32	hash;
}TPlugData;
#endif

#endif
