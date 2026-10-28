#ifndef _METERUPSTATUS_H_
#define _METERUPSTATUS_H_
#include "__def.h"

#define MAX_METER_UPEVENT_NUM	(96+1)
#define MAX_EVENTMP_NUM		128	//同时发生事件的测量点的最多个数
#pragma pack(1)
typedef struct _meter_up_status
{
	uint8	byFramLen;									//帧长
	uint8	UpStatus[12];								//主动上报状态字	
	uint8	EventIncNum[MAX_METER_UPEVENT_NUM];			//事件增加的个数(顺序见主动上报状态字和事件对应表,序号0代表是否需主动上报状态字)
	uint32	EventNum[MAX_METER_UPEVENT_NUM];			//事件的个数(顺序见主动上报状态字和事件对应表,序号0代表是否需主动上报状态字)
	uint8	ValidFlag[(MAX_METER_UPEVENT_NUM/8)+1];		//有效事件标志
	uint8	FmData[MAX_METER_UPEVENT_NUM +12+2];		//原始数据
}PACK meter_up_status;

typedef struct _meter_upEvent_ctrl {
	uint32	dwImagicB;
	uint8	byOldRPtr;
	uint8	byRPtr;
	uint8	byOldWPtr;
	uint8	byWPtr;
	uint8	byNoOffset;
	uint8	byOldNoOffset;
	uint8	InitFlag[(CSG_MAX_MP_NUM + 7) / 8];
	uint16	MPLst[MAX_EVENTMP_NUM];
	uint8	byRPtr2;
	uint8	byWPtr2;
	uint16	ReReadMPLst[MAX_EVENTMP_NUM];
	meter_up_status mpSatus[CSG_MAX_MP_NUM];
	uint32	dwImagicE;
}PACK meter_upEvent_ctrl;
#pragma pack()

#endif