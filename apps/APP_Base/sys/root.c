#include "app_base.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "usrmqtt.h"
#include "usrtime.h"
#include "usrdos.h"
#include "app_log.h"
#include "SdataCenter.h"
#include "Smeter.h"
#include "Smessage.h"
#include "Smapmanager.h"
#include "Sappmanager.h"
#include "Suplink.h"
#include "ctrl.h"
#include "appm.h"
#include "hal.h"

extern void MakeSystemDir(void);
extern void _installMasterTasks(void);
extern void _installSlaveTasks(void);
extern void Init_vars(void);
extern void Init_appLog(void);
extern char *get_app_patch(BOOL binstall);
extern void initJC(void);
extern void TK_LCD(HPARA hArg);
extern void TK_KEY(HPARA hArg);
extern void TK_Dbase(HPARA hArg);
extern void TK_MODSTA(HPARA hArg);
extern void TK_Ctrl(HPARA hArg);
extern void TK_SysDaemon(void);
extern void InitFlat_Lcd(void);
extern void TK_softCtrl(void);
extern void TK_YX(HPARA hArg);
extern void InitSystem(void);
extern void _BroadcastUrgentEvent(uint32 dwUrgent);
extern void distributor_ManagerInit(char *szAppName);
extern void dataCenter_ManagerInit(char *szName);
extern void cllMeter_ManagerInit(char *szName);
extern void mapmanager_ManagerInit(char *szAppName);
extern void appmanager_ManagerInit(char *szName);
extern void sysmsgex_ManagerInit(char *szName);
extern void security_ManagerInit(char *szName);
extern void cllDnlink_ManagerInit(char *szName);
extern void security_register_proxyfun(FV_HBY fRec);
extern void security_deal_proxy(HPARA hData,uint8 fid);
extern void Init_mdeviceTask(void);
extern void fresh_terCfg(void);

#if defined(FUNC_DATASHARE) || defined(FUNC_LVTS)
extern void Init_baseTopic(void);
#endif

#ifdef FUNC_DATASHARE
extern uint32 request_devStatus(HPARA hDev,HPARA hName);
#endif
#if(MOS_LINUX)
int main( void )
{
#if(ECU)
	hal_init();
#endif
	os_Init();
	return 0;
}
#endif

static void MakeAppDir(void)
{
	char szTmp[120];
	char *patch = get_app_patch(FALSE);

	if(NULL == patch)
		return;
	snprintf(szTmp, 120, "%s%s", patch, FOLDER_CFG_NAME);
	CreatAppDir(szTmp);
	snprintf(szTmp, 120, "%s%s", patch, FOLDER_LOG_NAME);
	CreatAppDir(szTmp);
	snprintf(szTmp, 120, "%s%s", patch, FOLDER_DATA_NAME);
	CreatAppDir(szTmp);
	CreatAppDir(FOLDER_CFG_PATH_MAIN);
	CreatAppDir(FOLDER_CFG_PATH_BAK);
}

void appSubInit(void)
{
    //1、初始化数据库服务
	dataCenter_ManagerInit(APP_NAME);
    //2、初始化报文分发服务
	distributor_ManagerInit(APP_NAME);
	//3、初始化抄表调度服务
	cllMeter_ManagerInit(APP_NAME);
	//4、初始化模组管理服务
	mapmanager_ManagerInit(APP_NAME);
	//5、初始化应用管理服务
	appmanager_ManagerInit(APP_NAME);
	//6、初始化系统消息接收（厂家扩展）
	sysmsgex_ManagerInit(APP_NAME);
	//7、初始化安全代理服务
	security_ManagerInit(APP_NAME);
	//8、初始化本地通信服务
	cllDnlink_ManagerInit(APP_NAME);
	//9、初始化上行通信服务
	cllUplink_ManagerInit(APP_NAME);
	//
#if defined(FUNC_DATASHARE) || defined(FUNC_LVTS)
	Init_baseTopic();
#endif
	//回调初始化
	appman_register_proxyfun((FB_HHDD)appm_deal_proxy);
	security_register_proxyfun((FV_HBY)security_deal_proxy);

#ifdef	FUNC_DATASHARE
	//数据中心接口
	dataCenter_register(DBC_REG_DEVSTATUS,request_devStatus);
#endif
}

static void _initAppMQtt(uint32 dwIP,uint16 wPortNo,uint32 dwKeepLive)
{//初始化MQTT连接(发布和订阅各一个)
TMqttLink Link;
TTime tTime;
	//1、连接ID
	memset(&Link,0,sizeof(TMqttLink));
	GetTime(&tTime);
	sprintf(Link.clientPubID,"%s_%x",CLIENTIDPUB,(unsigned int)Time2Sec(&tTime));
	sprintf(Link.clientSubID,"%s_%x",CLIENTIDSUB,(unsigned int)Time2Sec(&tTime));
	//2、连接的IP、端口
	Link.dwIP	= dwIP;
	Link.wPortNo= wPortNo;
	Link.dwKeepAlive	= dwKeepLive;
	//3、初始化订阅信息接口
	Link.fSubInit	= appSubInit;
	initMQtt(&Link);
}

static void _reserve_Data(void)
{//CTRL+C退出时应执行的保存操作
/*	//保存数据
	check_log_timeout(TRUE);
#if(MOS_LINUX)
	sync();
#endif*/
	SaveSysNvRam();
	app_Trace("CTRL+C out!!!");
#if EN_ZLOG
	Log_Lib_fini();
#endif
	exit(0);
}

static BOOL _SetTime(TTime *pTime)
{//对时
	sysmsgex_NotifyInfo(SYS_MSGEX_FID_SETTIME);
	return TRUE;
}

static list_object s_exit_reserve_Data = {_reserve_Data, 0};

static uint32 _get_mqtt_host(void)
{
	#if(MOS_MSVC)
//	return MDW(193,168,18,101);
	return MDW(188,66,88,21);
	#endif
	return MDW(127,0,0,1);
}

static void _waitingOtherAppStart(void)
{
	uint32 i=0;
	uint8 szVer[128]={0};

	//1、查询数据中心App是否已启动
	for(i=0;i<60;i++)
	{
		os_Sleep(2000);
		if(dataCenter_GetVersion(szVer,sizeof(szVer)))
			break;
	}
	//2、查询抄表调度App是否启动
	for(i=0;i<3;i++)
	{
		if(cllMeter_GetVersion(szVer,sizeof(szVer)))
			break;
		os_Sleep(1000);
	}
	//3、查询
// 	app_Trace("wait sys.dbc...");
//     for(i=0;i<3;i++)
// 	{
// 		if(cllMeter_GetVersion(szVer,sizeof(szVer)))
// 			break;
// 		os_Sleep(1000);
// 	}
// 	for(i=0;i<3;i++)
// 	{
// 		if(mapmanager_GetVersion(szVer,sizeof(szVer)))
// 			break;
// 		os_Sleep(1000);
// 	}
	os_Sleep(3000);
}

static void _installUserTasks(void)
{
	TTKI tki = {0};

	//2、液晶任务
// 	tki.bNoDetached	= YES;
// 	tki.idwStackSize= 0x20000;
// 	tki.ifTaskEntry = (FV_H)TK_LCD;
// 	tki.iPri		= MTPRI_USER;
// 	tki.iszName		= "lcd";
// 	InitFlat_Lcd();
// 	os_tkInstall(&tki);

// 	//3、按键任务
// 	tki.bNoDetached	= NO;
// 	tki.idwStackSize= 0x20000;
// 	tki.ifTaskEntry = (FV_H)TK_KEY;
// 	tki.iPri		= MTPRI_USER;
// 	tki.iszName		= "key";
// 	os_tkInstall(&tki);

	//4、数据管理
	tki.bNoDetached	= NO;
	tki.ifTaskEntry	= (FV_H)TK_Dbase;
	tki.iPri		= TP_NORMAL;
	tki.idwStackSize= 0x20000;
	tki.iszName		= "sys_Dbase";
	os_tkInstall(&tki);

	//5、模组状态监测
	tki.bNoDetached	= NO;
	tki.ifTaskEntry	= (FV_H)TK_MODSTA;
	tki.iPri		= TP_NORMAL;
	tki.idwStackSize= 0x20000;
	tki.iszName		= "mod_status";
	os_tkInstall(&tki);

	//6、控制任务
	tki.bNoDetached	= NO;
	tki.ifTaskEntry	= (FV_H)TK_Ctrl;
	tki.iPri		= TP_NORMAL;
	tki.idwStackSize= 0x20000;
	tki.iszName		= NAME_TASK_CTRL;
	os_tkInstall(&tki);

	//7、系统监控
    tki.bNoDetached	= NO;
	tki.ifTaskEntry	= (FV_H)TK_SysDaemon;
	tki.iPri		= TP_NORMAL;
	tki.idwStackSize= 0x20000;
	tki.iszName		= "sys_Daemon";
	os_tkInstall(&tki);

#if defined(FUNC_FLEXIBLE_CTRL) || defined(FUNC_VPP)|| defined(PEE_DEEP_APP)
	//8、控制
    tki.bNoDetached	= NO;
	tki.ifTaskEntry	= (FV_H)TK_softCtrl;
	tki.iPri		= TP_NORMAL;
	tki.idwStackSize= 0x20000;
	tki.iszName		= "sys_Ctrl";
	os_tkInstall(&tki);
#endif // FUNC_FLEXIBLE_CTRL

	//遥信
	tki.bNoDetached	= NO;
	tki.ifTaskEntry	= (FV_H)TK_YX;
	tki.iPri		= TP_NORMAL;
	tki.idwStackSize= 0x2000;
	tki.iszName		= "sys_YX";
	os_tkInstall(&tki);
}

static void _installLcd(void)
{
	TTKI tki = {0};

	//2、液晶任务
	tki.bNoDetached	= YES;
	tki.idwStackSize= 0x20000;
	tki.ifTaskEntry = (FV_H)TK_LCD;
	tki.iPri		= MTPRI_USER;
	tki.iszName		= "lcd";
	InitFlat_Lcd();
	os_tkInstall(&tki);
	
	//3、按键任务
	tki.bNoDetached	= NO;
	tki.idwStackSize= 0x20000;
	tki.ifTaskEntry = (FV_H)TK_KEY;
	tki.iPri		= MTPRI_USER;
	tki.iszName		= "key";
	os_tkInstall(&tki);
}


void appRoot(void)
{
	Init_vars();
	//初始化文件夹
	MakeAppDir();
	fresh_terCfg();
	//初始化缓冲区
	cache_init();
	//初始化日志
	Init_appLog();
#if EN_ZLOG
	Log_Lib_Init();
#endif
	//先加载系统数据
	InitSysData();
	//安装任务
	_installLcd();
	//初始化MQTT
	_initAppMQtt(_get_mqtt_host(),1883,300);
	_waitingOtherAppStart();
	//重置对时函数
	reSetfSetTime((FB_H)_SetTime);
	//初始化交采
	initJC();
	//初始化系统
	InitSystem();	
	gVars.appWait  = 1;
	_installUserTasks();
	_installSlaveTasks();
	_installMasterTasks();
	Init_mdeviceTask();
	//退出时需要保留的数据
	AddExitHookList(&s_exit_reserve_Data);
}


#if (0)//to do 
1.遥信状态分合如何标识，需要完善，遥信模块插入时会不会产生变位
2.记录型数据召读，使用step
3.部分事件发生之后，每日主动上报一次
#endif