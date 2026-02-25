#ifndef _S_UPLINK_H_
#define _S_UPLINK_H_
#include "__def.h"



/* 上行通信S-uplink服务FID功能码定义 */
enum UPL_FID {
	UPL_FID_GET_TRAFFIC=1
};

typedef struct _UPL_TRAFFIC{
	uint16	channel;		//通道编号
	uint32	nowDayFlow;		//当前流量
	uint32	LastDayFlow;	//上日
	uint32	nowMonFlow;		//当前流量
	uint32	LastMonFlow;	//上日
}UPL_TRAFFIC_T;

BOOL clluplink_getTraffic(uint8 chanNum,uint16 *chanList,uint8 *pOutData,uint16 wMaxLen);

void cllUplink_ManagerInit(char *szName);
#endif