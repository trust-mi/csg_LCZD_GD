///////////////////////////////////////////////////////////////
//	文 件 名 : appdaemon.c
//	文件功能 : 应用app检测
//	作    者 : 张东
//	创建时间 : 2023年7月23日
//	项目名称 : Apps
//	操作系统 :
//	备    注 :
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "Sappmanager.h"
#include "csgFunc.h"
#include "appm.h"

static TAppRunInfo gAppRun[MAX_MONITOR_APP_NUM];
static uint8 sreGetList = 1;

//初始化
void appInfo_init(void)
{
	memset(gAppRun,0,sizeof(gAppRun));
}

void appInfo_dataInit(void)
{
	uint8 i;
	
	for (i=0;i<MAX_MONITOR_APP_NUM;i++)
	{
		if(gAppRun[i].valid)
		{
			gAppRun[i].flag = 0;
			gAppRun[i].lastMemAlmTm = 0;
			gAppRun[i].lastCpuAlmTm = 0;
		}
	}
}

//根据APP名称获取app消息存储位置
TAppRunInfo *pGetAppInfo(char *name)
{
	uint8 i;
	
	if(NULL == name)
		return NULL;
	for (i=0;i<MAX_MONITOR_APP_NUM;i++)
	{
		if((gAppRun[i].valid)&&(strcmp(gAppRun[i].name,name) == 0))
			return &gAppRun[i];
	}
	return NULL;
}


uint8 appInfo_getNum(void)
{
	uint8 i,num=0;
	
	for (i=0;i<MAX_MONITOR_APP_NUM;i++)
	{
		if(gAppRun[i].valid)
			num++;
	}
	return num;
}

static HPARA _appInfo_getInfo(uint8 index)
{
	uint8 i,num=0;
	
	for (i=0;i<MAX_MONITOR_APP_NUM;i++)
	{
		if(gAppRun[i].valid)
		{
			num++;
			if(index == num)
				return (HPARA)&gAppRun[i];
		}
	}
	return NULL;
}

static void _appmInfo_reFresh(BOOL bFinish)
{
	uint8 i,num=appInfo_getNum();
	TAppRunInfo *pInfo=NULL;
	
	for (i=0;i<num;i++)
	{
		pInfo = (TAppRunInfo *)_appInfo_getInfo((uint8)(i+1));
		if(!bFinish)
			pInfo->valid|=BIT7;
		else
		{
			if(pInfo->valid&BIT7)
			{//本app不存在app列表中
				memset(pInfo,0,sizeof(TAppRunInfo));
			}
		}
	}
}

//通过列表添加app信息
static void appInfo_add(char *name,char *version,char *date,char *appid)
{
	TAppRunInfo *pInfo = pGetAppInfo(name);
	uint8 i;
	
	if(pInfo)
	{
		if((strcmp(pInfo->date,date))||(strcmp(pInfo->version,version)))
		{
			memset(pInfo,0,sizeof(TAppRunInfo));
			snprintf(pInfo->name,sizeof(pInfo->name),"%s",name);
			snprintf(pInfo->version,sizeof(pInfo->version),"%s",version);
			snprintf(pInfo->date,sizeof(pInfo->date),"%s",date);
			snprintf(pInfo->appId,sizeof(pInfo->appId),"%s",appid);
		}
		pInfo->valid = BIT0;
		return;
	}
	for (i=0;i<MAX_MONITOR_APP_NUM;i++)
	{
		if(gAppRun[i].valid == 0)
		{
			memset(&gAppRun[i],0,sizeof(TAppRunInfo));
			snprintf(gAppRun[i].name,sizeof(gAppRun[i].name),"%s",name);
			snprintf(gAppRun[i].version,sizeof(gAppRun[i].version),"%s",version);
			snprintf(gAppRun[i].date,sizeof(gAppRun[i].date),"%s",date);
			snprintf(gAppRun[i].appId,sizeof(gAppRun[i].appId),"%s",appid);
			gAppRun[i].valid = BIT0;
			return;
		}
	}
}

//删除
static void appInfo_del(char *name)
{
	TAppRunInfo *pApp = pGetAppInfo(name);

	if(NULL == pApp)
		return;
	memset(pApp,0,sizeof(TAppRunInfo));
}

//刷新app运行信息
static void _appInfo_runSta(char *name,uint8 status,uint16 cpu,uint32 mem)
{
	TAppRunInfo *pApp = pGetAppInfo(name);

	if(NULL == pApp)
		return;
	pApp->status=status;
	pApp->cpuUsage = cpu;
	pApp->memUse = mem;
}

BOOL appInfo_getInfo(uint8 index,uint8 id,HPARA hData,uint8 size)
{
	TAppRunInfo *pApp = _appInfo_getInfo((uint8)(index+1));

	if(NULL == pApp)
		return FALSE;
	switch(id)
	{
	case 0:	//名称
		memcpy(hData,pApp->name,min(size,sizeof(pApp->name)));
		break;
	case 1: //appID
		memcpy(hData,pApp->appId,min(size,sizeof(pApp->appId)));
		break;
	case 2:	//版本
		memcpy(hData,pApp->version,min(size,sizeof(pApp->version)));
		break;
	case 3:	//日期
		memcpy(hData,pApp->date,min(size,sizeof(pApp->date)));
		break;
	case 4:	//状态
		*(uint8 *)hData = pApp->status;
		break;
	case 5:	//cpu
		*(uint16 *)hData = pApp->cpuUsage;
		break;
	case 6:	//内存
		*(uint32 *)hData = pApp->memUse;
		break;
	default:
		return FALSE;
	}
	return TRUE;
}

//app告警检查
static void _appInfo_checkAlm(char *name,uint16 cpu,uint32 mem)
{
	TAppRunInfo *pApp = pGetAppInfo(name);
	uint8 buf[3];
	uint32 threshold;
	uint8 flag=0;
	uint32 nowTime = GetMSecs();

	if(NULL == pApp)
		return;
	if(CSGAlmIsCheck(0x71))
	{
		if(sys_CSGGetSysAlmPara(4,buf,sizeof(buf)))
		{//cpu
			threshold = (uint32)WBcd2Bin(MW(buf[1],buf[0]));
			if(pApp->lastCpuAlmTm == 0)
				pApp->lastCpuAlmTm = nowTime;
//			printf("threhold %d cpu %d\n",threshold,cpu);
			if(threshold != 0)
			{
				if((threshold < cpu)&&(cpu))
				{
					if((pApp->flag&BIT0) == 0)
					{
						if(((uint32)(nowTime-pApp->lastCpuAlmTm) > APP_ALM_TIME*1000))
						{
	//						printf("appm alm %s cpu on\n",name);
							pApp->flag|=BIT0;
							flag |= BIT0;
							pApp->lastCpuAlmTm = nowTime;
						}
					}
					else
						pApp->lastCpuAlmTm = nowTime;
				}
				else if(threshold != 0)
				{
					if(pApp->flag&BIT0)
					{
						if(((uint32)(nowTime-pApp->lastCpuAlmTm) > APP_ALM_TIME*1000))
						{
//							printf("appm alm %s cpu off\n",name);
							pApp->flag&=~BIT0;
							flag |= (BIT4);
							pApp->lastCpuAlmTm = nowTime;
						}
					}
					else
						pApp->lastCpuAlmTm = nowTime;
				}
			}
			
		}
		if(sys_CSGGetSysAlmPara(5,buf,sizeof(buf)))
		{//内存
			uint32 memSize = get_memory_size();
			uint32 rate = 0;
			threshold = DWBcd2Bin(MDW(0,0,buf[1],buf[0]));
			if(pApp->lastMemAlmTm == 0)
				pApp->lastMemAlmTm = nowTime;
			if((memSize)&&(threshold))
			{
				rate = (mem*10000)/memSize;
//				printf("threhold %d mem %d\n",threshold,rate);
				if((threshold < (rate))&&(rate))
				{
					if((pApp->flag&BIT1) == 0)
					{
						if(((uint32)(nowTime-pApp->lastMemAlmTm) > APP_ALM_TIME*1000))
						{
//							printf("appm alm %s mem on\n",name);
							pApp->flag|=BIT1;
							flag |= BIT1;
							pApp->lastMemAlmTm = nowTime;
						}
					}
					else
						pApp->lastMemAlmTm = nowTime;
				}
				else
				{
					if(pApp->flag&BIT1)
					{
						if(((uint32)(nowTime-pApp->lastMemAlmTm) > APP_ALM_TIME*1000))
						{
//							printf("appm alm %s mem off\n",name);
							pApp->flag&=~BIT1;
							flag |= (BIT5);
							pApp->lastMemAlmTm = nowTime;
						}
					}
					else
						pApp->lastMemAlmTm = nowTime;
				}
			}
		}
		if(flag)
		{
//			printf("appm alm %s cpu flag %x\n",name,flag);
			if(flag&0x0F)
			{
				mpCSGWriteAlmARD40(0x71,TRUE,name,pApp->version,pApp->fatCode,pApp->status,cpu,mem);
			}
			else if(flag&0xF0)
			{
				mpCSGWriteAlmARD40(0x71,FALSE,name,pApp->version,pApp->fatCode,pApp->status,cpu,mem);
			}
		}
//		printf("-----------%s------%d----%d----\n",name,pApp->cpuUsage,pApp->memUse);
		pApp->cpuUsage = cpu;
		pApp->memUse = mem;
	}
}

//查询app列表
static void _appInfo_list(void)
{
	uint8 *pCache = MemAlloc(4096);
	uint16 len;
	uint8 i,total;
	
	if(NULL == pCache)
		return;
	len = 4096;
	if(appman_appList(pCache,&len))
	{
		TMAN_AppList *pList=NULL;
		
		sreGetList = 0;
		total = len/sizeof(TMAN_AppList);
		pList = (TMAN_AppList *)pCache;
		_appmInfo_reFresh(FALSE);
		for(i=0;i<total;i++)
		{
			if(strlen(pList->name) == 0)
				continue;
			appInfo_add(pList->name,pList->version,pList->date,pList->appid);
//			printf("app list name %s version %s date %s \n",pList->name,pList->version,pList->date);
			pList++;
		}
		_appmInfo_reFresh(TRUE);
	}
	MemFree(pCache);
}

static void _appInfo_check(void)
{
	TAppRunInfo *pInfo = NULL;
	uint32 mem=0;
	uint16 cpu=0;
	uint8 i,num,status;

	num = appInfo_getNum();
	for (i=0;i<num;i++)
	{
		pInfo = _appInfo_getInfo((uint8)(i+1));
		if(NULL == pInfo)
			continue;
		status = 2;
		if(get_app_sysInfo(pInfo->name,&cpu,&mem))
			status = 1;
		_appInfo_runSta(pInfo->name,status,cpu,mem);
		_appInfo_checkAlm(pInfo->name,cpu,mem);
//		printf("app name %s cpu %d mem %d\n",pInfo->name,cpu,mem);
	}
}

#if 0	//应用管理器不支持
//app周期检查
static void _appInfo_check(void)
{
	uint8 *pCache = MemAlloc(4096);
	uint32 mem=0;
	uint16 len,cpu=0;
	uint8 i,total,status=0;
	
	if(NULL == pCache)
		return;
	len = 4096;
	if(appman_appStatus(pCache,&len))
	{
		TMAN_AppStatus *pList = (TMAN_AppStatus *)pCache;

		total = len/sizeof(TMAN_AppStatus);
		pList = (TMAN_AppStatus *)pCache;
		Trace("app status num %d",total);
		for(i=0;i<total;i++)
		{
			if(strlen(pList->name) == 0)
				continue;
			printf("app list name %s status %d cpu %d mem %d\n",pList->name,pList->status,pList->cpuRate,pList->memuse);
			_appInfo_runSta(pList->name,pList->status);
			_appInfo_checkAlm(pList->name,pList->cpuRate,pList->memuse);
			pList++;
		}
	}
	MemFree(pCache);
}
#endif

void appDaemon(void)
{
	static uint8 flag = 0;
	static uint32 lastTime = 0;
	uint32 nowTime = GetMSecs();

	if(flag == 0)
	{//初始化
		flag = 1;
		appInfo_init();
	}

	if((lastTime == 0)||((uint32)(nowTime-lastTime) >= 60*1000))
	{
		lastTime = nowTime;
		if(sreGetList)
			_appInfo_list();
	}
	_appInfo_check();
}

static BOOL _appm_deal_update(HPARA hData,uint32 attr)
{
	if(attr == 2)
	{//卸载
		appInfo_del((char *)hData);
	}
	else//安装重新刷新app列表
		sreGetList = 1;
	return TRUE;
}

static BOOL _appm_deal_cmd(HPARA hData,HPARA hCache,uint32 attr)
{
	TMAN_AppCMD *pCmd = (TMAN_AppCMD *)hData;
	int iRc;
	
	iRc = shell_command(pCmd->cmd,NULL,hCache,attr);
	return iRc == 0;
}

BOOL appm_deal_proxy(HPARA hData,HPARA hCache,uint32 attr,uint32 fid)
{
	switch(fid)
	{
	case APPM_FID_PROXYSYSEXEC:	return _appm_deal_cmd(hData,hCache,attr);
	case APPM_FID_UPDATE:		return _appm_deal_update(hData,attr);
	}
	return FALSE;
}

//应用管理
BOOL ondeal_appCtrl(uint16 mNo,uint32 dataid,uint8 *pData,uint32 len)
{
	uint8 *pBuf = pData;
	uint8 num,i;
	char name[33];
	char ctrl[16];

	if(mNo != 0)
		return FALSE;
	num = pBuf[0];
	pBuf++;
	memset(name,0,33);
	for (i=0;i<num;i++)
	{
		memcpy(name,pBuf,32);
		pBuf+=32;
		if(strlen(name)&&(!check_dataSame((uint8*)name,32,0xFF)))
		{
			if(pBuf[0] == 0)
				snprintf(ctrl,sizeof(ctrl),"enable");
			else if(pBuf[0] == 1)
				snprintf(ctrl,sizeof(ctrl),"disable");
			else if(pBuf[0] == 2)
				snprintf(ctrl,sizeof(ctrl),"uninstall");
			else
				return FALSE;
			if(!appman_ctrl(name,NULL,ctrl))
				return FALSE;
			app_Trace("app ctrl %s %s ...",name,ctrl);
		}
		pBuf++;
	}
	return TRUE;
}