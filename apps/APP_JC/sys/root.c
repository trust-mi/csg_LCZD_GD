#include "app_jc.h"
#include "alarm.h"
#include "gy.h"
#include "Flat_MZH.h"
#include "SdataCenter.h"
#include "Sappmanager.h"
#include "cJSON.h"
extern int hal_init(void);
extern void appSubInit(void);
extern void init_698UDPUP(void);
extern void initJC_Sta(void);
extern void Init_appLog(void);
extern TPort *gpPorts;
extern void dataCenter_ManagerInit(char *szName);
extern void appmanager_ManagerInit(char *szName);
extern void sysmsgex_ManagerInit(char *szName);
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

void gy_CSG2019(HPARA hPara)
{

}
void gy_MDLT645(HPARA hPara)
{
	
}
void gy_MGDW698(HPARA hPara)
{
	
}

BOOL Is_fullduplex_with_mesurechip(void)
{
#ifdef MAIN_BOARD_T7
	return FALSE;
#else
	return TRUE;
#endif
}

static BOOL _appm_deal_proxyEmergncy(HPARA hData,uint32 attr)
{
	if ((attr==EVENT_TYPE_SHUTDOWN) || (attr==EVENT_TYPE_REBOOTUP))
	{
		Hook_Save_XL_File();											//转存需量文件
		Hook_Save_Evt_File();											//转存事件文件
		Hook_Save_Stat_Dat();											//转存统计文件
		Hook_Save_FreezeVar_Dat();										//转存冻结相关变量文件
		Hook_Save_Alarm_File();											//转存告警文件
#if(MOS_LINUX)
		sync();
#endif
		return TRUE;
	}
	else if ((attr==EVENT_TYPE_DATAINIT) || (attr==EVENT_TYPE_PARAMINI))
	{
		ResetWorkCondition();		
		ResetStatData();
		return TRUE;
	}
	else
		return FALSE;
}

static BOOL appm_deal_proxyEmergncy(HPARA hData,HPARA hCache,uint32 attr,uint32 fid)
{
	switch(fid)
	{
	case APPM_FID_PROXYEMERGENCY:
		return _appm_deal_proxyEmergncy(hData,attr);
	default:
		return FALSE;
	}
}

static void _appSubInit(void)
{
    //1、初始化数据库服务
	dataCenter_ManagerInit(NAME_APP);
	//2、初始化应用管理服务
	appmanager_ManagerInit(NAME_APP);
	//3、初始化系统消息接收（厂家扩展）
	sysmsgex_ManagerInit(NAME_APP);
	//4、注册应用管理回调函数
	appman_register_proxyfun((FB_HHDD)appm_deal_proxyEmergncy);
}

static void _initAppMQtt(uint32 dwIP,uint16 wPortNo,uint32 dwKeepLive)
{//初始化MQTT连接(发布和订阅各一个)
TMqttLink Link={0};
TTime tTime;
	//1、连接ID
	GetTime(&tTime);
	sprintf(Link.clientPubID,"%s_%x",CLIENTIDPUB,(unsigned int)Time2Sec(&tTime));
	sprintf(Link.clientSubID,"%s_%x",CLIENTIDSUB,(unsigned int)Time2Sec(&tTime));
	//2、连接的IP、端口
	Link.dwIP	= dwIP;
	Link.wPortNo= wPortNo;
	Link.dwKeepAlive	= dwKeepLive;
	//3、初始化订阅信息接口
	Link.fSubInit	= _appSubInit;
	initMQtt(&Link);
}

static void _InitVars(void)
{
	memset(&gVars,0,sizeof(TVars));
	gpPorts	= MemAlloc(sizeof(TPort)*MAX_VPORT_NUM);
#if(MOS_LINUX)
	gVars.jcCOMMErrStatus	= 1;	//开机认为通信异常
#else
	gVars.jcCOMMErrStatus	= 0;	//开机认为通信正常
#endif
}

static void _reserve_Data(void)
{//CTRL+C退出时应执行的保存操作
	Hook_Save_XL_File();		//转存需量文件
	Hook_Save_Evt_File();		//转存事件文件	
	Hook_Save_Stat_Dat();		//转存统计数据文件
	Hook_Save_FreezeVar_Dat();	//转存冻结相关变量文件
	Hook_Save_Alarm_File();		//转存告警文件
	Trace("CTRL+C out!!!");
}

static void initUserCfg(uint8 *pUserType,char *pTermType,char *pFactory)
{
	char szPath[128];
	char *pBuf;
	char *pFile;
	TGetFileLen tFL;
	TFileRead tFR;	
	cJSON *pRoot;
	cJSON *pItem;
	BOOL bRc;

	*pUserType = MAR_STANDARD;
	strcpy(szPath,FOLDER_CFG_PATH_MAIN);
	strcat(szPath,"userConfig");

	if (!FileIsExist(szPath))
	{
		strcpy(szPath,FOLDER_CFG_PATH_BAK);
		strcat(szPath,"userConfig");
		if (!FileIsExist(szPath))
			bRc = FALSE;
		else
			bRc = TRUE;
	}
	else
		bRc = TRUE;
	
	if (bRc)
	{
		tFL.iszName = szPath;
		if (GetFileLen(&tFL))
		{
			if (tFL.odwLen)
			{
				pFile = MemAlloc(tFL.odwLen);
				if (pFile)
				{
					tFR.idwBufLen = tFL.odwLen;
					tFR.idwOffset = 0;
					tFR.ipvBuf = pFile;
					tFR.iszName = szPath;
					if (FileRead(&tFR) == 0)
					{
						pBuf = strstr(pFile, "{");
						pRoot = cJSON_Parse(pBuf);
						if (pRoot)
						{
							pItem = cJSON_GetObjectItem(pRoot,"province");
							if(cJSON_IsString(pItem))
							{
								if (strstr(pItem->valuestring,"HAINAN"))
									*pUserType = MAR_HAI_NAN;
								else if (strstr(pItem->valuestring,"SHENZHEN"))
									*pUserType = MAR_SHEN_ZHEN;
								else if (strstr(pItem->valuestring,"GUANGDONG"))
									*pUserType = MAR_GUANG_DONG;
								else if (strstr(pItem->valuestring,"GUANGZHOU"))
									*pUserType = MAR_GUANG_ZHOU;
								else if (strstr(pItem->valuestring,"GUANGXI"))
									*pUserType = MAR_GUANG_XI;
								else if (strstr(pItem->valuestring,"YUNNAN"))
									*pUserType = MAR_YUN_NAN;
								else if (strstr(pItem->valuestring,"GUIZHOU"))
									*pUserType = MAR_GUI_ZHOU;
								else if (strstr(pItem->valuestring,"STANDARD"))
									*pUserType = MAR_STANDARD;
								else
									*pUserType = MAR_STANDARD;
							}
							pItem = cJSON_GetObjectItem(pRoot,"termType");
							if(cJSON_IsString(pItem))
								strcpy(pTermType,pItem->valuestring);

							pItem = cJSON_GetObjectItem(pRoot,"factory");
							if(cJSON_IsString(pItem))
								strcpy(pFactory,pItem->valuestring);

							cJSON_Delete(pRoot);
						}						
					}
				}
				MemFree(pFile);
			}
		}
	}		
}

static list_object s_exit_reserve_Data = {_reserve_Data, 0};

void appRoot(void)
{
uint32 dwDelay=0,dwMQttIP=MDW(127,0,0,1);
TTime tTime;

#if(MOS_MSVC)
	dwMQttIP=MDW(172,21,25,224);
#endif
	_InitVars();
	Init_appLog();
	//1、启动MQTT端
	_initAppMQtt(dwMQttIP,1883,60);
	GetSoftBuildTime(&tTime);
	//3、查询数据中心App是否已启动
	dwDelay	= 0;
	while(dwDelay < 60000)
	{
		os_Sleep(3000);
		if(dataCenter_GetVersion(NULL,0))
		{
			os_Sleep(2000);	//等待数据中心完全启动[能读到注册app通过日志看并不能说明数据库已完全启动],否则可能出现读数据不成功的情形			
			break;
		}
		dwDelay	+= 3000;
	}
	if(dwDelay >= 60000)
		Trace("DataBase not start!!!");

	//初始化用户配置	
	initUserCfg(&gUsrCfg.byUsrType,gUsrCfg.szTermType,gUsrCfg.szFactory);
	gVars.byUser = gUsrCfg.byUsrType;

	//3、启动底层采集线程(必须放到最先，当数据库中没有参数时从6025、或者2026读取)
	initCJ_Meter();
	//4、交采业务逻辑
	initJC_Sta();
	//5、启动进程间通信(其他APP访问交采数据)
#if(MOS_LINUX)
	init_698UDPUP();
#endif
	//6、故障录波文件处理
	init_WaveRec();
	//7、退出时需要保留的数据
	AddExitHookList(&s_exit_reserve_Data);
	Trace("JC application start OK!!!");
}
