#ifndef S_SYSMESSAGE_H
#define S_SYSMESSAGE_H

#include "__def.h"

/* 系统消息S-broadcast服务FID接口功能码定义 */
enum SYS_MSGEX_FID {
	
		SYS_MSGEX_FID_PWROFF=2,
		SYS_MSGEX_FID_RESET=3,
		SYS_MSGEX_FID_PWRON=4,
		SYS_MSGEX_FID_SETTIME=5,
};

/*********************************************************************
* 对外接口函数定义
*********************************************************************/
// 通知消息
BOOL sysmsgex_NotifyInfo(uint8 msgno);
// 启动消息订阅
void sysmsgex_startUrgentMsg(void);
#endif