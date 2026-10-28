///////////////////////////////////////////////////////////////
//	文 件 名 : config.c
//	文件功能 : 运检用以JOSON配置文件的方式初始化参数
//	作    者 : 张东
//	创建时间 : 2023年7月23日
//	项目名称 : Apps
//	操作系统 :
//	备    注 :
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "cJSON.h"
#include "usrdos.h"
#include "app_log.h"
#include "csgFunc.h"
#include "stdio.h"
#include <stdlib.h>
#include <math.h>

static HPARA _pv_monitor = NULL;

char *get_app_patch(BOOL binstall)
{
	if(binstall)
		return FOLDER_INSTALL_PATH;
	else
		return FOLDER_DATA_PATH;
}

/*************************************************************
*	函 数 名 : pGet_json_file
*	函数功能 : 读取并解析json
*	处理过程 : 此函数返回在使用完毕后需要释放
*	备    注 :
*	作    者 : 张东
*	时    间 : 2023年8月4日
*	返 回 值 : HPARA
*	参数说明 : char *patch
*************************************************************/
HPARA pGet_json_file(char *patch)
{
TGetFileLen fileLen;
TFileRead ReadFile;
cJSON *pRoot=NULL;
char *pFile = NULL;
char *pOffset=NULL;

	//获取文件大小
	fileLen.iszName = patch;
	if(!GetFileLen(&fileLen))
	{
		app_Trace("get %s file len failed",patch);
		return NULL;
	}
	pFile = MemAlloc(fileLen.odwLen+1);
	if(NULL == pFile)
		return NULL;
	ReadFile.idwOffset=0;
	ReadFile.idwBufLen = fileLen.odwLen;
	ReadFile.ipvBuf = pFile;
	ReadFile.iszName = patch;
	if(FileRead(&ReadFile) == 0)
	{
		pOffset = strstr(pFile, "{");	//查找到JSON的开始位置
		if (NULL != pOffset)
		{
			pRoot = cJSON_Parse(pOffset);
			if(NULL == pRoot)
				app_Trace("get json file %s error",patch);
		}
		else
			app_Trace("file %s json fail",patch);
	}
	else
		app_Trace("read file %s fail",patch);
	MemFree(pFile);
	return (HPARA)pRoot;
}

#if(APP_SEL == APP_STTU)
//加载端口监控
BOOL load_pd_portCfg(void)
{
	cJSON *pRoot = NULL;
	cJSON *pItem,*pPortList;
	uint16 port;
	uint8 data;

	pRoot = (cJSON *)pGet_json_file(PORT_CONFIG);
	if(NULL == pRoot)
		return FALSE;
	pItem = cJSON_GetObjectItem(pRoot,"SshServer");
	if(cJSON_IsString(pItem))
	{
		data = (uint8)atoi(pItem->valuestring);
		add_safeMonitor(SER_MONITOR_SSH,0,data,GetSec(),FALSE);
	}
	pItem = cJSON_GetObjectItem(pRoot,"MqttPort");
	if(cJSON_IsString(pItem))
	{
		data = (uint8)atoi(pItem->valuestring);
		add_safeMonitor(SER_MONITOR_MQTT,0,data,GetSec(),FALSE);
	}
	pItem = cJSON_GetObjectItem(pRoot,"MqttPort");
	if(cJSON_IsObject(pItem))
	{
		cJSON_ArrayForEach(pPortList,pItem)
		{
			port = (uint16)atoi(pPortList->string);
			data = (uint8)atoi(pPortList->valuestring);

			add_safeMonitor(SER_MONITOR_MAX,port,data,GetSec(),FALSE);
		}
	}
	if (pRoot)
		cJSON_Delete(pRoot);
	return TRUE;
}

BOOL del_portCfg(char *port)
{
	cJSON *pRoot,*pItem,*pPort;
	char *p = NULL;
	TFileWrite FW = { 0 };
	BOOL bRc = FALSE;

	pRoot = (cJSON *)pGet_json_file(PORT_CONFIG);
	if (NULL == pRoot)
		return FALSE;
	pPort = cJSON_GetObjectItem(pRoot,"Port");
	if (cJSON_IsObject(pPort))
	{
		updata_safeMonitor(SER_MONITOR_MAX,(uint16)atoi(port),0,0,FALSE,TRUE,FALSE);
		pItem = cJSON_GetObjectItem(pPort,port);
		if (pItem)
		{
			cJSON_DeleteItemFromObject(pPort,port);
			bRc = TRUE;
		}
	}
	if(bRc)
	{
		p = cJSON_Print(pRoot);
		if (p)
		{
			FW.idwBufLen = strlen(p);
			FW.ipvBuf = p;
			FW.idwOffset = 0;
			FW.iszName = PORT_CONFIG;
			FileCWrite(&FW);
			cJSON_free(p);
		}
	}
	cJSON_Delete(pRoot);
	return bRc;
}

//设置端口服务
BOOL set_serCfg(char *ssh,char *mqtt)
{
	cJSON *pRoot;
	char *p = NULL;
	TFileWrite FW = { 0 };
//	BOOL bRc = FALSE;

	pRoot = (cJSON *)pGet_json_file(PORT_CONFIG);
	if (cJSON_IsObject(pRoot))
	{
		cJSON_DeleteItemFromObject(pRoot, "SshServer");
		cJSON_DeleteItemFromObject(pRoot, "MqttPort");
		cJSON_AddStringToObject(pRoot, "SshServer", ssh);
		cJSON_AddStringToObject(pRoot, "MqttPort", mqtt);
	}
	else
	{
		pRoot = cJSON_CreateObject();
		if (pRoot)
		{
			cJSON_AddStringToObject(pRoot, "SshServer", ssh);
			cJSON_AddStringToObject(pRoot, "MqttPort", mqtt);
		}
	}
	if(pRoot)
	{
		p = cJSON_Print(pRoot);
		if (p)
		{
			FW.idwBufLen = strlen(p);
			FW.ipvBuf = p;
			FW.idwOffset = 0;
			FW.iszName = PORT_CONFIG;
			FileCWrite(&FW);
			cJSON_free(p);
		}
		cJSON_Delete(pRoot);
	}
	else
		return FALSE;
	return TRUE;
}

//获取服务配置信息
BOOL get_serCfg(uint8 *ssh,uint8 *mqtt)
{
	cJSON *pRoot,*pItem;

	pRoot = (cJSON *)pGet_json_file(PORT_CONFIG);
	if(NULL == pRoot)
		return FALSE;
	if(ssh)
	{
		pItem = cJSON_GetObjectItem(pRoot,"SshServer");
		if(cJSON_IsString(pItem))
			*ssh = (uint8)atoi(pItem->valuestring);
	}
	if(mqtt)
	{
		pItem = cJSON_GetObjectItem(pRoot,"MqttPort");
		if(cJSON_IsString(pItem))
			*mqtt = (uint8)atoi(pItem->valuestring);
	}
	cJSON_Delete(pRoot);
	return TRUE;
}

//获取端口数据
BOOL check_portCfg(char *port,uint8 *data)
{
	cJSON *pRoot,*pItem,*pPort;
	BOOL bRc = FALSE;

	pRoot = (cJSON *)pGet_json_file(PORT_CONFIG);
	if(NULL == pRoot)
		return FALSE;
	pPort = cJSON_GetObjectItem(pRoot,"Port");
	if (cJSON_IsObject(pPort))
	{
		pItem = cJSON_GetObjectItem(pPort,port);
		if(cJSON_IsString(pItem))
		{
			if(data)
				*data = (uint8)atoi(pItem->valuestring);
			bRc = TRUE;
		}
	}
	cJSON_Delete(pRoot);
	return bRc;
}

//设置端口服务
BOOL set_portCfg(char *port,char *data)
{
	cJSON *pRoot,*pItem,*pPort;
	char *p = NULL;
	TFileWrite FW = { 0 };
	BOOL bRc = FALSE;

	pRoot = (cJSON *)pGet_json_file(PORT_CONFIG);
	if (cJSON_IsObject(pRoot))
	{
		pPort = cJSON_GetObjectItem(pRoot,"Port");
		if (pPort)
		{
			pItem = cJSON_GetObjectItem(pPort,port);
			if (pItem)
				cJSON_DeleteItemFromObject(pPort, port);
			cJSON_AddStringToObject(pPort, port,data);
			bRc = TRUE;
		}
		else
		{
			pPort = cJSON_CreateObject();
			if(pPort)
			{
				bRc = TRUE;
				cJSON_AddItemToObject(pRoot,"Port",pPort);
				cJSON_AddStringToObject(pPort, port,data);
			}
		}
	}
	else
	{
		pRoot = cJSON_CreateObject();
		if (pRoot)
		{
			pPort = cJSON_CreateObject();
			if(pPort)
			{
				bRc = TRUE;
				cJSON_AddItemToObject(pRoot,"Port",pPort);
				cJSON_AddStringToObject(pPort, port,data);
			}
		}
	}
	if(bRc)
	{
		if(pRoot)
		{
			p = cJSON_Print(pRoot);
			if (p)
			{
				FW.idwBufLen = strlen(p);
				FW.ipvBuf = p;
				FW.idwOffset = 0;
				FW.iszName = PORT_CONFIG;
				FileCWrite(&FW);
				cJSON_free(p);
			}
		}
	}
	else
		return FALSE;
	if(pRoot)
		cJSON_Delete(pRoot);
	return bRc;
}

//加载视频参数
BOOL load_videoCfg(char *status,char *dev,char *ipType,char *ip,char *mask,char *gateway)
{
	cJSON *pRoot,*pItem;
//	BOOL bRc = FALSE;

	pRoot = (cJSON *)pGet_json_file(VIDEO_CONFIG);
	if(NULL == pRoot)
		return FALSE;
	if(status)
	{
		pItem = cJSON_GetObjectItem(pRoot,"forward_status");
		if(cJSON_IsString(pItem))
			DF_sprintf(status,"%s",pItem->valuestring);
	}
	if(dev)
	{
		pItem = cJSON_GetObjectItem(pRoot,"forward_dev");
		if(cJSON_IsString(pItem))
			DF_sprintf(dev,"%s",pItem->valuestring);
	}
	if(ipType)
	{
		pItem = cJSON_GetObjectItem(pRoot,"ip_type");
		if(cJSON_IsString(pItem))
			DF_sprintf(ipType,"%s",pItem->valuestring);
	}
	if(ip)
	{
		pItem = cJSON_GetObjectItem(pRoot,"video_platform_ip");
		if(cJSON_IsString(pItem))
			memcpy(ip,pItem->valuestring,strlen(pItem->valuestring));
	}

	if(mask)
	{
		pItem = cJSON_GetObjectItem(pRoot,"video_platform_masklen");
		if (cJSON_IsString(pItem))
			DF_sprintf(mask,"%s",pItem->valuestring);
	}
	if(gateway)
	{
		pItem = cJSON_GetObjectItem(pRoot,"video_gateway");
		if (cJSON_IsString(pItem))
			memcpy(gateway,pItem->valuestring,strlen(pItem->valuestring));
	}
// 	if(master)
// 	{
// 		pItem = cJSON_GetObjectItem(pRoot,"masterPort");
// 		if (cJSON_IsString(pItem))
// 			DF_sprintf(master,"%s",pItem->valuestring);
// 	}
	cJSON_Delete(pRoot);
	return TRUE;
}

//配置视频路由
BOOL set_videoCfg(char *status,char *dev,char *ipType,char *ip,char *mask,char *gateway)
{
	cJSON *pRoot;
	char *p = NULL;
	BOOL bRc = FALSE;
	TFileWrite FW = { 0 };

	pRoot = cJSON_CreateObject();
	if (NULL == pRoot)
		return FALSE;
	cJSON_AddStringToObject(pRoot,"forward_status",status);
	cJSON_AddStringToObject(pRoot,"forward_dev",dev);
	cJSON_AddStringToObject(pRoot,"ip_type",ipType);
	cJSON_AddStringToObject(pRoot,"video_platform_ip",ip);
	cJSON_AddStringToObject(pRoot,"video_platform_masklen",mask);
	cJSON_AddStringToObject(pRoot,"video_gateway",gateway);

	p = cJSON_Print(pRoot);
	if (p)
	{
		FW.idwBufLen = strlen(p);
		FW.ipvBuf = p;
		FW.idwOffset = 0;
		FW.iszName = VIDEO_CONFIG;
		FileCWrite(&FW);
		cJSON_free(p);
		bRc = TRUE;
	}
	cJSON_Delete(pRoot);
	return bRc;
}

//配置业务/运维主站参数
BOOL set_romateRoute(uint8 type,char *ip,char *maskLen,char *ipType,char *gateway,char *mastPort,char *port)
{
	cJSON *pRoot = NULL;
	TFileWrite FW = { 0 };
	char *p;

	pRoot = cJSON_CreateObject();
	if (NULL == pRoot)
		return FALSE;

	if(type == 0)
	{
		cJSON_AddStringToObject(pRoot,"ipAddress",ip);
		cJSON_AddStringToObject(pRoot,"port",port);
	}
	else
	{
		cJSON_AddStringToObject(pRoot,"masterIp",ip);
		cJSON_AddStringToObject(pRoot,"channelPort",port);
	}
	cJSON_AddStringToObject(pRoot,"gateway",gateway);
    cJSON_AddStringToObject(pRoot,"ipType",ipType);
	cJSON_AddStringToObject(pRoot,"masterPort",mastPort);
	cJSON_AddStringToObject(pRoot,"prefixLen",maskLen);
	p = cJSON_Print(pRoot);
	if (p)
	{
		FW.idwBufLen = strlen(p);
		FW.ipvBuf = p;
		FW.idwOffset = 0;
		if(type == 0)
			FW.iszName = ROUTE_CONFIG;
		else
			FW.iszName = MASTER_CONFIG;
		FileCWrite(&FW);
		cJSON_free(p);
	}
	cJSON_Delete(pRoot);
	return TRUE;
}

BOOL get_romateRoute(uint8 type,char *ip,char *maskLen,char *ipType,char *gateway,char *mastPort,char *port)
{
	cJSON *pRoot,*pItem;

	if(type == 0)
		pRoot = (cJSON *)pGet_json_file(ROUTE_CONFIG);
	else
		pRoot = (cJSON *)pGet_json_file(MASTER_CONFIG);
	if(NULL == pRoot)
		return FALSE;
	if(type == 0)
	{
		pItem = cJSON_GetObjectItem(pRoot,"port");
		if (cJSON_IsString(pItem))
			memcpy(port,pItem->valuestring,strlen(pItem->valuestring));
		pItem = cJSON_GetObjectItem(pRoot,"ipAddress");
		if (cJSON_IsString(pItem))
			memcpy(ip,pItem->valuestring,strlen(pItem->valuestring));
	}
	else
	{
		pItem = cJSON_GetObjectItem(pRoot,"channelPort");
		if (cJSON_IsString(pItem))
			memcpy(port,pItem->valuestring,strlen(pItem->valuestring));
		pItem = cJSON_GetObjectItem(pRoot,"masterIp");
		if (cJSON_IsString(pItem))
			memcpy(ip,pItem->valuestring,strlen(pItem->valuestring));
	}
	pItem = cJSON_GetObjectItem(pRoot,"ipType");
	if (cJSON_IsString(pItem))
		memcpy(ipType,pItem->valuestring,strlen(pItem->valuestring));

	pItem = cJSON_GetObjectItem(pRoot,"masterPort");
	if (cJSON_IsString(pItem))
		memcpy(mastPort,pItem->valuestring,strlen(pItem->valuestring));
	pItem = cJSON_GetObjectItem(pRoot,"prefixLen");
	if (cJSON_IsString(pItem))
		memcpy(maskLen,pItem->valuestring,strlen(pItem->valuestring));
	pItem = cJSON_GetObjectItem(pRoot,"gateway");
	if (cJSON_IsString(pItem))
		memcpy(gateway,pItem->valuestring,strlen(pItem->valuestring));
	cJSON_Delete(pRoot);
	return TRUE;
}
#endif

//获取终端基本配置
void init_terCfg(uint16 *stdVol,uint16 *stdCur,uint16 *pulse)
{
	cJSON *pRoot,*pItem;
	char path[128];

	memset(path,0,sizeof(path));
	snprintf(path,sizeof(path),"%s%s",FOLDER_CFG_PATH_MAIN,TERMINAL_BASE_NAME);
	pRoot = (cJSON *)pGet_json_file(path);
	if(NULL == pRoot)
	{//主不存，则使用备
		app_Trace("tercfg path %s error",path);
		memset(path,0,sizeof(path));
		snprintf(path,sizeof(path),"%s%s",FOLDER_CFG_PATH_BAK,TERMINAL_BASE_NAME);
		pRoot = (cJSON *)pGet_json_file(path);
	}
	if(NULL != pRoot)
	{
		if(stdVol)
		{
			pItem = cJSON_GetObjectItem(pRoot,"ratedVoltage");
			if(cJSON_IsString(pItem))
				*stdVol = (uint16)(atof(pItem->valuestring)*10);
			else
				app_Trace("tercfg cfg ratedVoltage error");
		}
		if(stdCur)
		{
			pItem = cJSON_GetObjectItem(pRoot,"ratedCurrent");
			if(cJSON_IsString(pItem))
				*stdCur = (uint16)atoi(pItem->valuestring);
			else
				app_Trace("tercfg cfg ratedCurrent error");
		}
		if(pulse)
		{
			pItem = cJSON_GetObjectItem(pRoot,"pulse");
			if(cJSON_IsString(pItem))
				*pulse = (uint16)atoi(pItem->valuestring);
			else
				app_Trace("tercfg cfg pulse error");
		}
		cJSON_Delete(pRoot);
	}
	else
		app_Trace("tercfg bak path %s error",path);
}

char *get_terCfg_patch(BOOL bMain)
{
	if(bMain)
		return FOLDER_CFG_PATH_MAIN;
	else
		return FOLDER_CFG_PATH_BAK;
}

BOOL check_file_back(BOOL IsSet,char *name)
{
#if(!MOS_MSVC)
	char main_path[64];
	char bak_path[64];
	char szTmp[132];

	snprintf(main_path,sizeof(main_path),"%s%s",get_terCfg_patch(TRUE),name);
	snprintf(bak_path,sizeof(bak_path),"%s%s",get_terCfg_patch(FALSE),name);
	if(!FileIsExist(main_path))
	{//主文件不存在
		if(!FileIsExist(main_path))
			return FALSE;
		snprintf(szTmp, sizeof(szTmp), "cp %s %s", bak_path, main_path);
		system(szTmp);
		return TRUE;
	}
	else if((!FileIsExist(main_path))||(IsSet))
	{//备份文件不存在
		snprintf(szTmp, sizeof(szTmp), "cp %s %s", main_path,bak_path);
		system(szTmp);
	}
#endif
	return TRUE;
}

static BOOL _monitor_switchName(uint8 *type,char *name,uint8 len,BOOL b12)
{
	if(b12)
	{
		switch(*type)
		{
		case SER_MONITOR_RS485:	snprintf(name,len,"rs485");	break;
		case SER_MONITOR_BT:	snprintf(name,len,"bt");	break;
		case SER_MONITOR_SSH:	snprintf(name,len,"ssh");	break;
		case SER_MONITOR_MQTT:	snprintf(name,len,"mqtt");	break;
		case SER_MONITOR_MAX:	snprintf(name,len,"port");	break;
		default:	return FALSE;
		}
	}
	else
	{
		if(strcmp(name,"rs485") == 0)
			*type = SER_MONITOR_RS485;
		else if(strcmp(name,"bt") == 0)
			*type = SER_MONITOR_BT;
		else if(strcmp(name,"ssh") == 0)
			*type = SER_MONITOR_SSH;
		else if(strcmp(name,"mqtt") == 0)
			*type = SER_MONITOR_MQTT;
		else if(strcmp(name,"port") == 0)
			*type = SER_MONITOR_MAX;
		else
			return FALSE;
	}
	return TRUE;
}

static void _monitor_parse(cJSON *pRoot)
{
	cJSON *pMon,*pItem;
	cJSON *pName,*pPort,*pSta,*pData,*pTime,*pRes;
	uint32 i,num;
	uint8 type;

	pMon = cJSON_GetObjectItem(pRoot,"monitor");
	if(!cJSON_IsArray(pMon))
		return;
	num = cJSON_GetArraySize(pMon);
	for (i=0;i<num;i++)
	{
		pItem = cJSON_GetArrayItem(pMon,i);
		if(!cJSON_IsObject(pItem))
			continue;
		pName = cJSON_GetObjectItem(pItem,"name");
		pPort = cJSON_GetObjectItem(pItem,"port");
		pSta = cJSON_GetObjectItem(pItem,"status");
		pData = cJSON_GetObjectItem(pItem,"data");
		pTime = cJSON_GetObjectItem(pItem,"dealTime");
		pRes = cJSON_GetObjectItem(pItem,"result");
		if(cJSON_IsString(pName)&&cJSON_IsNumber(pPort)&&cJSON_IsBool(pSta)
			&&cJSON_IsNumber(pData)&&cJSON_IsNumber(pTime)&&cJSON_IsBool(pRes))
		{
			if(!_monitor_switchName(&type,pName->valuestring,(uint8)strlen(pName->valuestring),FALSE))
				continue;
			if((cJSON_IsFalse(pRes))&&(pData->valueint != 0)&&(pData->valueint != 255))
			{//需要监视
				add_safeMonitor(type,(uint16)pPort->valueint,(uint8)pData->valueint,(uint32)pTime->valueint,TRUE);
			}
			else
			{
				if(cJSON_IsTrue(pSta))
					sysCtrl_port(type,(uint8)pPort->valueint,TRUE);
				else
					sysCtrl_port(type,(uint8)pPort->valueint,FALSE);
			}
		}
	}
}

//初始化端口
void init_safeMonitor(void)
{
	cJSON *pRoot;
	char path[128];

	_pv_monitor = os_SEMInit();
	check_file_back(FALSE,TERMINAL_MONITOR_NAME);
	snprintf(path,sizeof(path),"%s%s",get_terCfg_patch(TRUE),TERMINAL_MONITOR_NAME);
	pRoot = (cJSON *)pGet_json_file(path);
	if(NULL != pRoot)
	{
		_monitor_parse(pRoot);
		cJSON_Delete(pRoot);
	}
	else
	{
//		app_Trace("file %s no exist !",TERMINAL_MONITOR_NAME);
	}
}

static BOOL _monitor_del(cJSON *pRoot,uint8 type,uint16 port)
{
	cJSON *pMon,*pItem;
	cJSON *pName,*pPort;
	uint32 i,num;
	uint8 monType;
	BOOL bRc = FALSE,bSave=FALSE;

	pMon = cJSON_GetObjectItem(pRoot,"monitor");
	if(!cJSON_IsArray(pMon))
		return FALSE;
	num = cJSON_GetArraySize(pMon);
	for (i=0;i<num;i++)
	{
		pItem = cJSON_GetArrayItem(pMon,i);
		if(!cJSON_IsObject(pItem))
			continue;
		bRc = FALSE;
		pName = cJSON_GetObjectItem(pItem,"name");
		pPort = cJSON_GetObjectItem(pItem,"port");
		if(cJSON_IsString(pName)&&cJSON_IsNumber(pPort))
		{
			if(!_monitor_switchName(&monType,pName->valuestring,(uint8)strlen(pName->valuestring),FALSE))
				continue;
			if((type == monType)&&(port == (uint16)pPort->valueint))
				bRc = TRUE;
		}
		if(bRc)
		{
			cJSON_DeleteItemFromArray(pMon, i);
			bSave = TRUE;
		}
	}
	return bSave;
}

static BOOL _monitor_update(cJSON *pRoot,uint8 type,uint16 port,uint8 data,uint32 dealTime,BOOL bRes)
{
	cJSON *pMon,*pItem;
	cJSON *pName,*pPort;
	uint32 i,num;
	uint8 monType;
	BOOL bRc = FALSE,bSave=FALSE;

	pMon = cJSON_GetObjectItem(pRoot,"monitor");
	if(!cJSON_IsArray(pMon))
		return FALSE;
	num = cJSON_GetArraySize(pMon);
	for (i=0;i<num;i++)
	{
		pItem = cJSON_GetArrayItem(pMon,i);
		if(!cJSON_IsObject(pItem))
			continue;
		bRc = FALSE;
		pName = cJSON_GetObjectItem(pItem,"name");
		pPort = cJSON_GetObjectItem(pItem,"port");
		if(cJSON_IsString(pName)&&cJSON_IsNumber(pPort))
		{
			if(!_monitor_switchName(&monType,pName->valuestring,(uint8)strlen(pName->valuestring),FALSE))
				continue;
			if((type == monType)&&(port == (uint16)pPort->valueint))
			{
				bRc = TRUE;
				break;
			}
		}
	}
	if((bRc)||(i>=num))
	{
		char name[12];

		if(i<num)
			cJSON_DeleteItemFromArray(pMon, i);
		pItem = cJSON_CreateObject();
		if(pItem)
		{
			if(_monitor_switchName(&type,name,sizeof(name),TRUE))
			{
				cJSON_AddStringToObject(pItem,"name",name);
				cJSON_AddNumberToObject(pItem,"port",port);
				if((bRes)||(data==0)||(data == 255))
				{
					cJSON_AddTrueToObject(pItem,"result");
					dealTime = 0;
				}
				else
					cJSON_AddFalseToObject(pItem,"result");
				if(data != 0)
					cJSON_AddTrueToObject(pItem,"status");
				else
					cJSON_AddFalseToObject(pItem,"status");
				cJSON_AddNumberToObject(pItem,"data",data);
				cJSON_AddNumberToObject(pItem,"dealTime",dealTime);
				cJSON_AddItemToArray(pMon,pItem);
				bSave = TRUE;
			}
		}
	}
	return bSave;
}

//更新配置
void updata_safeMonitor(uint8 type,uint16 port,uint8 data,uint32 dealTime,BOOL bRes,BOOL bDel,BOOL bInit)
{
	cJSON *pRoot,*pMon;
	char path[128];
	BOOL bSave=FALSE;

	os_SEM_P(_pv_monitor);
	snprintf(path,sizeof(path),"%s%s",get_terCfg_patch(TRUE),TERMINAL_MONITOR_NAME);
	pRoot = (cJSON *)pGet_json_file(path);
	if(pRoot == NULL)
	{
		if(bDel)
		{
			os_SEM_V(_pv_monitor);
			return;
		}
		pRoot = cJSON_CreateObject();
		if(NULL == pRoot)
		{
			os_SEM_V(_pv_monitor);
			return;
		}
		pMon = cJSON_CreateArray();
		if(NULL == pMon)
		{
			os_SEM_V(_pv_monitor);
			return;
		}
		cJSON_AddItemToObject(pRoot,"monitor",pMon);
	}
	if(bDel)
	{//删除
		bSave = _monitor_del(pRoot,type,port);
	}
	else
	{//添加
		if((data != 0)&&(data <= 255))
		{//开启
			sysCtrl_port(type,port,TRUE);
		}
		else
		{
			sysCtrl_port(type,port,FALSE);
		}
		if(!bInit)
		{
//			app_Trace("type %d port %d data %d bres %d",type,port,data,bRes);
			bSave = _monitor_update(pRoot,type,port,data,dealTime,bRes);
		}
	}
	if(bSave)
	{
		char *p = cJSON_Print(pRoot);

		if (p)
		{
			TFileWrite FW = { 0 };

			snprintf(path,sizeof(path),"%s%s",FOLDER_CFG_PATH_MAIN,TERMINAL_MONITOR_NAME);
			FW.idwBufLen = strlen(p);
			FW.ipvBuf = p;
			FW.idwOffset = 0;
			FW.iszName = path;
			FileCWrite(&FW);
			cJSON_free(p);
			check_file_back(TRUE,TERMINAL_MONITOR_NAME);
		}
	}
	cJSON_Delete(pRoot);
	os_SEM_V(_pv_monitor);
}

//获取终端软件版本
void get_terminalVer(uint32 *ver,TTime *dateTime)
{
	cJSON *pRoot,*pItem;
	char path[128];
	uint8 flag = 0;
	
	memset(path,0,sizeof(path));
	snprintf(path,sizeof(path),"%s%s",FOLDER_CFG_PATH_MAIN,TERMINAL_VERSION_NAME);
	pRoot = (cJSON *)pGet_json_file(path);
	if(NULL == pRoot)
	{//
		memset(path,0,sizeof(path));
		snprintf(path,sizeof(path),"%s%s",FOLDER_CFG_PATH_BAK,TERMINAL_VERSION_NAME);
		pRoot = (cJSON *)pGet_json_file(path);
	}
	if(NULL != pRoot)
	{
		uint32 value[6];

		if(ver)
		{
			pItem = cJSON_GetObjectItem(pRoot,"softver");
			if(cJSON_IsString(pItem))
			{
				if(sscanf(pItem->valuestring,"V%d.%d.%d",&value[0],&value[1],&value[2]) == 3)
				{
					*ver = MDW((uint8)value[0],(uint8)value[1],(uint8)value[2],0);
					flag |= BIT0;
				}
			}
		}
		if(dateTime)
		{
			pItem = cJSON_GetObjectItem(pRoot,"softdate");
			if(cJSON_IsString(pItem))
			{
				if(sscanf(pItem->valuestring,"%d-%d-%d %d:%d:%d",&value[0],&value[1],&value[2],&value[3],&value[4],&value[5]) == 6)
				{
					dateTime->wYear = (uint16)value[0];
					dateTime->Mon = (uint8)value[1];
					dateTime->Day = (uint8)value[2];
					dateTime->Hour = (uint8)value[3];
					dateTime->Min = (uint8)value[4];
					dateTime->Sec = (uint8)value[5];
					flag |= BIT1;
				}
			}
		}
		cJSON_Delete(pRoot);
	}
	if((flag&0x03)!=0x03)
	{
		if((flag&BIT0) == 0)
		{
			if(ver)
				*ver = (uint32)ASCII2INTEX(APP_VERSION,strlen(APP_VERSION));
		}
		if((flag&BIT1) == 0)
		{
			if(dateTime)
				GetSoftBuildTime(dateTime);
		}
	}
}

