#ifndef _APPM_H_
#define _APPM_H_

#define	APP_ALM_TIME	(60)		//app告警持续时间
#define	APP_ALM_MEM_TIME	(60)	//app告警持续时间

#define MAX_MONITOR_APP_NUM	(20)	//监控APP个数

typedef struct{
	uint8	valid;			//标志位
	char	name[32];		//名称
	char	version[16];	//版本
	char	fatCode[2];		//厂商代号
	char	date[11];		//版本日期
	char	appId[33];		//appId
	uint8	status;			//运行状态
	uint8	flag;			//告警状态
	uint16	cpuUsage;		//cpu使用率
	uint32	lastCpuAlmTm;
	uint32	memUse;			//内存使用
	uint32	lastMemAlmTm;
}TAppRunInfo;

void appDaemon(void);
void appInfo_dataInit(void);

uint8 appInfo_getNum(void);

BOOL appm_deal_proxy(HPARA hData,HPARA hCache,uint32 attr,uint32 fid);
BOOL appInfo_getInfo(uint8 index,uint8 id,HPARA hData,uint8 size);
#endif
