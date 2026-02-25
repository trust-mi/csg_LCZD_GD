#ifndef S_APPMANAGER_H
#define S_APPMANAGER_H

#include "__def.h"

/* 应用管理S-appmanager服务FID接口功能码定义 */
enum APPM_FID {
	APPM_FID_ONLINE=1,
	APPM_FID_KEEPALIVE,
	APPM_FID_VERIFYFILE,
	APPM_FID_APPSTATUS,
	APPM_FID_APPLIST,
	APPM_FID_PROXYSYSEXEC,
	APPM_FID_EMERGENCY,
	APPM_FID_UPDATE,
	APPM_FID_CTRL,
	APPM_FID_PROXYEMERGENCY,
};

enum appmEvent
{
	EVENT_TYPE_NULL,
	EVENT_TYPE_POWEROFF,//系统停电
	EVENT_TYPE_SHUTDOWN,//重启复位
	EVENT_TYPE_POWERON,	//系统上电
	EVENT_TYPE_REBOOTUP,//重启启动
	EVENT_TYPE_DATAINIT,//数据初始化
	EVENT_TYPE_PARAMINI,//参数初始化
	EVENT_TYPE_TIMING,	//校时
	EVENT_TYPE_MMCERR,	//FLASH故障
	EVENT_TYPE_RTCERR,	//时钟故障
	EVENT_TYPE_RAMERR,	//RAM 故障
	EVENT_TYPE_ESAMERR,	//ESAM 故障
};

typedef struct _appList{
	char	name[16];
	char	appid[32];
	char	version[16];
	char	date[12];
}TMAN_AppList;


typedef struct _appStatus{
	char	name[16];
	uint8	status;
	uint16	cpuRate;
	uint32	memuse;
}TMAN_AppStatus;

typedef struct
{
	char	sig[64];
	char	cmd[256];
	uint8	print;
}TMAN_AppCMD;

/*********************************************************************
* 对外接口函数定义
*********************************************************************/

BOOL appman_verifyFile(char *srcAppSign,const char *appPath);
BOOL appman_appStatus(uint8 *pData,uint16 *len);
BOOL appman_appList(uint8 *pData,uint16 *len);
void appman_register_proxyfun(FB_HHDD fRec);
BOOL appman_emergency(char *event,char *relative);
BOOL appman_ctrl(char *name,char *srcAppSign,char *ctrl);
#endif