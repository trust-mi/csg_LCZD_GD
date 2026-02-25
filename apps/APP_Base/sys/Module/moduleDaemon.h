#ifndef _MODULE_DAEMON_H_
#define _MODULE_DAEMON_H_
#include "gy.h"

typedef struct{
	TProtocol	protocol;		//协议基类(必须放到第一位)
	uint8		slotPort;		//端口号
	uint32		proStep;		//状态位
	uint8		resetFlag;		//复位

	uint8		type;			//功能模块类型
	BOOL		bRev;
}TModProxy;

#endif
