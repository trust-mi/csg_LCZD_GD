///////////////////////////////////////////////////////////////
//	文 件 名 : Sappmanager.c
//	文件功能 : 应用管理器S-appmanager服务接口实现
//	作    者 : WANG.KC
//	创建时间 : 2024年8月1日
//	项目名称 : Apps
//	操作系统 :
//	备    注 : 使用功能前先调用appmanager_ManagerInit
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "__def.h"
#include "usrtime.h"
#include "usrfunc.h"
#include "usrdos.h"
#include "usros.h"
#include "usrmqtt.h"
#include <stdio.h>
#include "gdw698base.h"
#include "Flat_MZH.h"
#include "userdb.h"
#include "gy.h"
#include "cJSON.h"
#include "ttuBase.h"
#include "mosquitto.h"
#include "Sappmanager.h"

typedef struct _TMAPJsnResult{
	uint8	byRxValid;
	uint8   byFid;
	uint16  wDatalen;
	uint8	byData[MAX_LEN_PAYLOAD];
}TAPPMsgResult;

static HPARA _PV_appmanager_pub=NULL;
static char *szAppName=NULL;
static TAPPMsgResult *appMsg_Rx=NULL;
static FB_HHDD _fun_appm_proxy = NULL;

typedef struct _TAPPJsnHead{
	uint8   nfid;
	TToken  jsn_token;
	uint8   jsn_slot[3];
	uint8   jsn_func[3];
	uint8   jsn_timeout[6];
}TAPPJsnHead;
extern void OS_RunDaemon(uint32 *pdwStatus);
static void _appm_rx_KeepAlive(uint8 fid,HPARA hPayLoad);
static void _appm_proxySysExec(uint8 fid,HPARA hPayload);
static void _appm_emergency(uint8 fid,HPARA hPayload);
static uint16 _appmanager_token_value = 0;

static TFIDRefer _appmFidRefer[] =
{
    {APPM_FID_ONLINE,        "F-Online"},
	{APPM_FID_KEEPALIVE,     "F-KeepAlive"},
	{APPM_FID_VERIFYFILE,	 "F-VerifyFile"},
	{APPM_FID_APPSTATUS,	 "F-GetAppStatus"},
	{APPM_FID_APPLIST,		 "F-GetAppList"},
	{APPM_FID_PROXYSYSEXEC,	 "F-ProxyExecuteSys"},
	{APPM_FID_EMERGENCY,	 "F-Emergency"},
	{APPM_FID_UPDATE,		 "F-AppUpdate"},
	{APPM_FID_CTRL,			 "F-ControlApp"},
	{APPM_FID_PROXYEMERGENCY,"F-ProxyEmergency"},
};

static void _appm_make_token(char *pData)
{
	sprintf(pData,"%d",_appmanager_token_value++);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _appm_GetfidValue
//	函数功能 : 根据应用管理服务名称返回服务id
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月1日
//	返 回 值 : 服务id
//	参数说明 : szfid-服务功能名称
///////////////////////////////////////////////////////////////
static uint8 _appm_GetfidValue(char *szfid)
{
	uint8 i;

	for(i = 0; i < ArraySize(_appmFidRefer); i++)
	{
		if(strcmp(szfid, _appmFidRefer[i].name) == 0)
			return _appmFidRefer[i].id;
	}
	return 0;
}

static BOOL _appm_GetfidName(uint8 fid,char *pName)
{
	uint8 i;

	for(i = 0; i < ArraySize(_appmFidRefer); i++)
	{
		if(_appmFidRefer[i].id == fid)
		{
			strncpy(pName,_appmFidRefer[i].name,strlen(_appmFidRefer[i].name));
			return TRUE;
		}
	}
	return FALSE;
}

static void _appm_rx_Ack(uint8 fid,HPARA hPayLoad)
{
	cJSON *pAck=NULL;

	CHECKPTR0(appMsg_Rx);

	if((appMsg_Rx->byRxValid==0) && (appMsg_Rx->byFid == fid))
	{
		pAck = cJSON_GetObjectItem((cJSON *)hPayLoad,"ack");
		if(!cJSON_IsString(pAck))
			return;
		if(strcmp(pAck->valuestring,"true") == 0)
			appMsg_Rx->byRxValid = 1;
		else
			appMsg_Rx->byRxValid = 2;
	}
}

static void _appm_appList(uint8 fid,HPARA hPayload)
{
	cJSON *pRoot,*pAppList,*pItem;
	cJSON *pName,*pId,*pVer,*pDate;
	TMAN_AppList *pList;
	uint8 maxNum = (MAX_LEN_PAYLOAD/sizeof(TMAN_AppList));
	uint8 i,num,no=0;

	CHECKPTR0(appMsg_Rx);
	pRoot = cJSON_GetObjectItem((cJSON *)hPayload,"data");
	if(!cJSON_IsObject(pRoot))
		return;
	pAppList = cJSON_GetObjectItem(pRoot,"applist");
	if(!cJSON_IsArray(pAppList))
		return;
	num = cJSON_GetArraySize(pAppList);
	pList = (TMAN_AppList *)appMsg_Rx->byData;
	for (i=0;i<min(num,maxNum);i++)
	{
		pItem = cJSON_GetArrayItem(pAppList,i);
		if(!cJSON_IsObject(pItem))
			continue;
		pName = cJSON_GetObjectItem(pItem,"appname");
		pId  = cJSON_GetObjectItem(pItem,"appid");
		pVer = cJSON_GetObjectItem(pItem,"appversion");
		pDate = cJSON_GetObjectItem(pItem,"appverdate");
		if(cJSON_IsString(pName)&&cJSON_IsString(pId)
			&&cJSON_IsString(pVer)&&cJSON_IsString(pDate))
		{
			snprintf(pList->name,sizeof(pList->name),"%s",pName->valuestring);
			memcpy(pList->appid,pId->valuestring,min(sizeof(pList->appid),strlen(pId->valuestring)));
			memcpy(pList->version,pVer->valuestring,min(sizeof(pList->version),strlen(pVer->valuestring)));
			memcpy(pList->date,pDate->valuestring,min(sizeof(pList->date),strlen(pDate->valuestring)));
			no++;
			pList++;
		}
	}
	if(no)
	{
		appMsg_Rx->byRxValid = 1;
		appMsg_Rx->wDatalen = no*sizeof(TMAN_AppList);
	}
}

static void _appm_appStatus(uint8 fid,HPARA hPayload)
{
	cJSON *pRoot,*pAppList,*pItem;
	cJSON *pName,*pSta,*pCpu,*pMem;
	TMAN_AppStatus *pList;
	uint8 maxNum = (uint8)(MAX_LEN_PAYLOAD/sizeof(TMAN_AppStatus));
	uint8 i,num,no=0;

	CHECKPTR0(appMsg_Rx);
	pRoot = cJSON_GetObjectItem((cJSON *)hPayload,"data");
	if(!cJSON_IsObject(pRoot))
		return;
	pAppList = cJSON_GetObjectItem(pRoot,"applist");
	if(!cJSON_IsArray(pAppList))
		return;
	num = cJSON_GetArraySize(pAppList);
	pList = (TMAN_AppStatus *)appMsg_Rx->byData;
	for (i=0;i<min(num,maxNum);i++)
	{
		pItem = cJSON_GetArrayItem(pAppList,i);
		if(!cJSON_IsObject(pItem))
			continue;
		pName = cJSON_GetObjectItem(pItem,"appname");
		pSta  = cJSON_GetObjectItem(pItem,"state");
		pCpu = cJSON_GetObjectItem(pItem,"CPUusage");
		pMem = cJSON_GetObjectItem(pItem,"memoryusage");
		if(cJSON_IsString(pName)&&cJSON_IsString(pSta)
			&&cJSON_IsString(pCpu)&&cJSON_IsString(pMem))
		{
			snprintf(pList->name,sizeof(pList->name),"%s",pName->valuestring);
			if(strcmp(pSta->valuestring,"running")==0)
				pList->status = 1;
			else
				pList->status = 0;
			pList->cpuRate = (uint16)(atof(pCpu->valuestring)*100);
			pList->memuse = (uint32)atoi(pMem->valuestring);
			no++;
			pList++;
		}
	}
	if(no)
	{
		appMsg_Rx->byRxValid = 1;
		appMsg_Rx->wDatalen = no*sizeof(TMAN_AppStatus);
	}
}

void _appm_update(uint8 fid,HPARA hPayload)
{
	cJSON *pRoot,*pName,*pOper;
	uint8 oprtate = 0;

	pRoot = cJSON_GetObjectItem((cJSON *)hPayload,"data");
	if(!cJSON_IsObject(pRoot))
		return;
	pName = cJSON_GetObjectItem(pRoot,"appName");
	pOper = cJSON_GetObjectItem(pRoot,"operate");
	if((cJSON_IsString(pName)&&cJSON_IsString(pOper)))
	{
		if(_fun_appm_proxy)
		{
			if(strcmp(pOper->valuestring,"install") == 0)
				oprtate = 1;
			else if(strcmp(pOper->valuestring,"uninstall") == 0)
				oprtate = 2;
			if(oprtate)
				_fun_appm_proxy(pName->valuestring,NULL,oprtate,fid); //TODO 需张东再确认 _fun_appm_proxy(pName->valuestring,NULL,&oprtate,fid)
		}
	}
}

void _appm_proxyEmergncy(uint8 fid,HPARA hPayload)
{
	cJSON *pRoot,*pName;
	uint8 oprtate = EVENT_TYPE_NULL;
	
	pRoot = cJSON_GetObjectItem((cJSON *)hPayload,"data");
	if(!cJSON_IsObject(pRoot))
		return;
	pName = cJSON_GetObjectItem(pRoot,"eventname");
	if(cJSON_IsString(pName))
	{
		if(_fun_appm_proxy)
		{
			if(strcmp(pName->valuestring,"poweroff") == 0)
				oprtate = EVENT_TYPE_POWEROFF;
			else if(strcmp(pName->valuestring,"shutdown") == 0)
				oprtate = EVENT_TYPE_SHUTDOWN;
			else if(strcmp(pName->valuestring,"poweron") == 0)
				oprtate = EVENT_TYPE_POWERON;
			else if(strcmp(pName->valuestring,"rebootup") == 0)
				oprtate = EVENT_TYPE_REBOOTUP;
			else if(strcmp(pName->valuestring,"datainit") == 0)
				oprtate = EVENT_TYPE_DATAINIT;
			else if(strcmp(pName->valuestring,"paramini") == 0)
				oprtate = EVENT_TYPE_PARAMINI;
			else if(strcmp(pName->valuestring,"timing") == 0)
				oprtate = EVENT_TYPE_TIMING;
			else if(strcmp(pName->valuestring,"mmcerror") == 0)
				oprtate = EVENT_TYPE_MMCERR;
			else if(strcmp(pName->valuestring,"rtcerror") == 0)
				oprtate = EVENT_TYPE_RTCERR;
			else if(strcmp(pName->valuestring,"ramerror") == 0)
				oprtate = EVENT_TYPE_RAMERR;
			else if(strcmp(pName->valuestring,"esamerror") == 0)
				oprtate = EVENT_TYPE_ESAMERR;
			if(oprtate)
				_fun_appm_proxy(pName->valuestring,NULL,oprtate,fid);
		}
	}
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _appm_rx_monitor
//	函数功能 : 应用管理S-appmanager服务接收处理函数
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月1日
//	返 回 值 : void
//	参数说明 : szfid 接口功能字段 hPayLoad 数据区
///////////////////////////////////////////////////////////////
static void _appm_rx_monitor(char *szfid,HPARA hPayLoad)
{
    uint8 fid = _appm_GetfidValue(szfid);

	switch(fid)
	{
	case APPM_FID_KEEPALIVE:		_appm_rx_KeepAlive(fid,hPayLoad); break;
	case APPM_FID_CTRL:
	case APPM_FID_VERIFYFILE:		_appm_rx_Ack(fid,hPayLoad);break;
	case APPM_FID_APPLIST:			_appm_appList(fid,hPayLoad);break;
	case APPM_FID_APPSTATUS:		_appm_appStatus(fid,hPayLoad);break;
	case APPM_FID_PROXYSYSEXEC:		_appm_proxySysExec(fid,hPayLoad);break;
	case APPM_FID_EMERGENCY:		_appm_emergency(fid,hPayLoad);break;
	case APPM_FID_UPDATE:			_appm_update(fid,hPayLoad);break;
	case APPM_FID_PROXYEMERGENCY:	_appm_proxyEmergncy(fid,hPayLoad);break;
	}
}

//{消息接收方名称}/{消息发送方名称}/{操作类型}/{命令类型}/{扩展}
void appmanagerMsg_CallBack(char *topic, void *payload, uint32 payloadlen)
{//报文分发回调
	cJSON *pRoot=NULL;
	cJSON *pItem=NULL;
	char **parse = NULL;
	int funcNum = 0,i;

	if (mosquitto_sub_topic_tokenise(topic, &parse, &funcNum) != (int)MOSQ_ERR_SUCCESS)
		return ;
	if(funcNum < 5)
		goto _exit;
	for (i=1;i<funcNum;i++)
	{//第一个parse为null,后面的不应为null
		if(NULL == parse[i])
			goto _exit;
	}
	pRoot = cJSON_Parse(payload);
	if(NULL == pRoot)
		goto _exit;
	pItem = cJSON_GetObjectItem(pRoot,"token");
	if(!cJSON_IsString(pItem))
		goto _exit;
	_appm_rx_monitor(parse[4],pRoot);
_exit:
	if(parse)
	{
		if (mosquitto_sub_topic_tokens_free(&parse, funcNum) != (int)MOSQ_ERR_SUCCESS)
			Trace("Reversal free err");
	}
	if(pRoot)
		cJSON_Delete(pRoot);
}

static HPARA _appm_create_PayLoadHead(TAPPJsnHead *pHead)
{
	cJSON *pRoot=NULL;

	pRoot = cJSON_CreateObject();
	CHECKPTR(pRoot,NULL);
	CHECKGOTO(cJson_make_head_csg(pRoot,&pHead->jsn_token,FALSE),FALSE,_exit);
	return (HPARA)pRoot;
_exit:
	cJSON_Delete(pRoot);
	return NULL;
}

static BOOL _appm_make_PushTopic(uint8 fid,char *srcname,char *topic,uint8 topiclen)
{
	char fidName[50] = {0};

    if( _appm_GetfidName(fid,fidName) )
	{
		snprintf(topic,topiclen,"/sys.appman/%s/S-appmanager/%s",srcname,fidName);
		return TRUE;
	}
	return FALSE;
}

static void _appm_mqtt_PushMessage(TAPPJsnHead *pHead,cJSON *pRoot)
{
	char *p = NULL;
	char topic[128];

	p = cJSON_PrintUnformatted(pRoot);
	if(p)
	{
		if(_appm_make_PushTopic(pHead->nfid,szAppName,topic,128))
		{
			mqtt_Publish(topic,(uint8 *)p,strlen(p));
			//			json_Trace(topic,p);
		}
		cJSON_free(p);
	}
}

static BOOL _appm_req_information(TAPPJsnHead *pHead,cJSON *pRoot,uint32 dwMaxDelay,uint8 *pReponseData,uint16 *pwLen)
{
#define TIMER_LOOP	10

	BOOL bRc=FALSE;
	os_SEM_P(_PV_appmanager_pub);
	appMsg_Rx->byRxValid	= 0;
	appMsg_Rx->byFid = pHead->nfid;
	appMsg_Rx->wDatalen = 0;
	memset(appMsg_Rx->byData,0,MAX_LEN_PAYLOAD);
    _appm_mqtt_PushMessage(pHead,pRoot);

	while (dwMaxDelay>TIMER_LOOP)
	{
		if(appMsg_Rx->byRxValid == 1)
		{
			if((*pwLen) < (uint16)appMsg_Rx->wDatalen)
			{
				//Trace("Rx serialManager Tag%x Buf Need Adjust[%d]_[%d]!!!",dwMsgID,(*pwLen),serialMsg_Rx->dwLength);
			}
			else
				(*pwLen) = (uint16)appMsg_Rx->wDatalen;
			if(pReponseData)
				memcpy(pReponseData,appMsg_Rx->byData,(*pwLen));
			appMsg_Rx->byRxValid	= 1;
			bRc	= TRUE;
			break;
		}
		os_Sleep(TIMER_LOOP);
		dwMaxDelay -= TIMER_LOOP;
	}
	if(!bRc)
		*pwLen	= 0;
	os_SEM_V(_PV_appmanager_pub);
	return bRc;
}

static void _appm_rx_KeepAlive(uint8 fid,HPARA hPayLoad)
{
	TAPPJsnHead jsnHead={0};
	cJSON *pRoot = NULL;
	cJSON *pItem=NULL;
    uint32 dwErrStatus=0;
	
    OS_RunDaemon(&dwErrStatus);
	if(dwErrStatus)
	{//发生错误时不回心跳,等待应用管理器将其杀死
		return;
	}
    pItem  = cJSON_GetObjectItem((cJSON *)hPayLoad,"token");
	if(!cJSON_IsString(pItem))
		return;
	jsnHead.nfid = APPM_FID_KEEPALIVE;
	jsnHead.jsn_token.byType = 2;
	memcpy(&jsnHead.jsn_token.szToken[0],pItem->valuestring,strlen(pItem->valuestring));
	pRoot = _appm_create_PayLoadHead(&jsnHead);
	CHECKPTR0(pRoot);
	cJSON_AddStringToObject(pRoot,"ack","true");
	cJSON_AddStringToObject(pRoot,"errmsg","success");
	_appm_mqtt_PushMessage(&jsnHead,pRoot);
	cJSON_Delete(pRoot);
}


static void _push_proxySysExec(char *token,HPARA hData,BOOL bOk)
{
	cJSON *pRoot=NULL;
	cJSON *pData=NULL;
	TAPPJsnHead jsnHead={0};

	jsnHead.nfid = APPM_FID_PROXYSYSEXEC;
	jsnHead.jsn_token.byType = 2;
	memcpy(&jsnHead.jsn_token.szToken[0],token,strlen(token));
	pRoot = _appm_create_PayLoadHead(&jsnHead);
	CHECKPTR0(pRoot);
	if(bOk)
	{
		cJSON_AddStringToObject(pRoot,"ack","true");
		cJSON_AddStringToObject(pRoot,"errmsg","success");
	}
	else
	{
		cJSON_AddStringToObject(pRoot,"ack","false");
		cJSON_AddStringToObject(pRoot,"errmsg","executefail");
	}
	pData = cJSON_CreateObject();
	CHECKGOTO(pData,NULL,_tail);
	cJSON_AddItemToObject(pRoot,"data",pData);
	if(hData)
		cJSON_AddStringToObject(pData,"systemret",(char *)hData);
	else
		cJSON_AddStringToObject(pData,"systemret","");
	_appm_mqtt_PushMessage(&jsnHead,pRoot);
_tail:
	cJSON_Delete(pRoot);
}


static void _appm_proxySysExec(uint8 fid,HPARA hPayload)
{
	cJSON *pData,*pSig,*pCmd,*pPrint,*pToken;
	TMAN_AppCMD cmd;

	pToken = cJSON_GetObjectItem((cJSON *)hPayload,"token");
	if(!cJSON_IsString(pToken))
		return ;
	pData = cJSON_GetObjectItem((cJSON *)hPayload,"data");
	if(!cJSON_IsObject(pData))
		return ;
	pSig = cJSON_GetObjectItem(pData,"srcAppSign");
	pCmd = cJSON_GetObjectItem(pData,"systemcmd");
	pPrint = cJSON_GetObjectItem(pData,"needcmdprint");
	if(cJSON_IsString(pSig)&&cJSON_IsString(pCmd)&&cJSON_IsString(pPrint))
	{
		snprintf(cmd.sig,sizeof(cmd.sig),"%s",pSig->valuestring);
		snprintf(cmd.cmd,sizeof(cmd.cmd),"%s",pCmd->valuestring);
		if(strcmp(pPrint->valuestring,"true") == 0)
			cmd.print = 1;
	}
	if(_fun_appm_proxy)
	{
		uint8 *pCache = NULL;
		BOOL bOk = FALSE;

		if(cmd.print)
		{
			pCache = MemAlloc(4096);
			if(pCache == NULL)
				return;
		}
		bOk = _fun_appm_proxy((HPARA)&cmd,pCache,4096,fid);
		_push_proxySysExec(pToken->valuestring,pCache,bOk);
		if(pCache)
			MemFree(pCache);
		return;
	}
}

BOOL appman_ctrl(char *name,char *srcAppSign,char *ctrl)
{
	TAPPJsnHead jsnHead={0};
	cJSON *pRoot = NULL;
	cJSON *pData = NULL;
	BOOL bRc = FALSE;
	uint16 len;
	
	CHECKPTR(name,FALSE);
	CHECKPTR(ctrl,FALSE);
	jsnHead.nfid = APPM_FID_CTRL;
	jsnHead.jsn_token.byType = TOKEN_STRING;
	_appm_make_token(jsnHead.jsn_token.szToken);
	pRoot = _appm_create_PayLoadHead(&jsnHead);
	CHECKPTR(pRoot,FALSE);
	pData  =cJSON_CreateObject();
	if(pData)
	{
		cJSON_AddItemToObject(pRoot,"data",pData);
		if(srcAppSign)
			cJSON_AddStringToObject(pData,"srcAppSign",srcAppSign);
		else
			cJSON_AddStringToObject(pData,"srcAppSign","");

		cJSON_AddStringToObject(pData,"destAppName",name);
		
		cJSON_AddStringToObject(pData,"operate",ctrl);
		bRc = _appm_req_information(&jsnHead,pRoot,0,NULL,&len);
	}
	cJSON_Delete(pRoot);
	return bRc;
}

BOOL appman_verifyFile(char *srcAppSign,const char *appPath)
{
	TAPPJsnHead jsnHead={0};
	cJSON *pRoot = NULL;
	cJSON *pData = NULL;
	BOOL bRc = FALSE;
	uint16 len;

	CHECKPTR(appPath,FALSE);
	jsnHead.nfid = APPM_FID_VERIFYFILE;
	jsnHead.jsn_token.byType = TOKEN_STRING;
	_appm_make_token(jsnHead.jsn_token.szToken);
	pRoot = _appm_create_PayLoadHead(&jsnHead);
	CHECKPTR(pRoot,FALSE);
	pData  =cJSON_CreateObject();
	if(pData)
	{
		cJSON_AddItemToObject(pRoot,"data",pData);
		if(srcAppSign)
			cJSON_AddStringToObject(pData,"srcAppSign",srcAppSign);
		else
			cJSON_AddStringToObject(pData,"srcAppSign","");
		cJSON_AddStringToObject(pData,"appFilePath",appPath);
		bRc = _appm_req_information(&jsnHead,pRoot,0,NULL,&len);
	}
	cJSON_Delete(pRoot);
	return bRc;
}

static void _appm_emergency(uint8 fid,HPARA hPayload)
{
	cJSON *pAck;

	pAck = cJSON_GetObjectItem((cJSON *)hPayload,"ack");
	if(!cJSON_IsObject(pAck))
		return;
}

BOOL appman_emergency(char *event,char *relative)
{
	TAPPJsnHead jsnHead={0};
	cJSON *pRoot = NULL;
	cJSON *pData = NULL;
	BOOL bRc = FALSE;
	TTime tTime;
	char szTmp[32];
	uint16 len;

	jsnHead.nfid = APPM_FID_EMERGENCY;
	jsnHead.jsn_token.byType = TOKEN_STRING;
	_appm_make_token(jsnHead.jsn_token.szToken);
	pRoot = _appm_create_PayLoadHead(&jsnHead);
	CHECKPTR(pRoot,FALSE);
	pData  =cJSON_CreateObject();
	if(pData)
	{
		cJSON_AddItemToObject(pRoot,"data",pData);
		if(event)
			cJSON_AddStringToObject(pData,"eventname",event);
		else
			cJSON_AddStringToObject(pData,"eventname","");
		if(relative)
			cJSON_AddStringToObject(pData,"relativedata",relative);
		else
			cJSON_AddStringToObject(pData,"relativedata","");
		GetTime(&tTime);
		snprintf(szTmp,32,"%04d-%02d-%02dT%02d:%02d:%02d.%03d+0800",tTime.wYear,tTime.Mon,tTime.Day,tTime.Hour,tTime.Min,tTime.Sec,tTime.wMSec);
		cJSON_AddStringToObject(pData,"happentime",szTmp);
		bRc = _appm_req_information(&jsnHead,pRoot,100,NULL,&len);
	}
	cJSON_Delete(pRoot);
	return bRc;
}


BOOL appman_appStatus(uint8 *pData,uint16 *len)
{
	TAPPJsnHead jsnHead={0};
	cJSON *pRoot = NULL;
	BOOL bRc = FALSE;

	jsnHead.nfid = APPM_FID_APPSTATUS;
	jsnHead.jsn_token.byType = TOKEN_STRING;
	_appm_make_token(jsnHead.jsn_token.szToken);
	pRoot = _appm_create_PayLoadHead(&jsnHead);
	CHECKPTR(pRoot,FALSE);
	bRc = _appm_req_information(&jsnHead,pRoot,1000,pData,len);
	cJSON_Delete(pRoot);
	return bRc;
}

BOOL appman_appList(uint8 *pData,uint16 *len)
{
	TAPPJsnHead jsnHead={0};
	cJSON *pRoot = NULL;
	BOOL bRc = FALSE;

	jsnHead.nfid = APPM_FID_APPLIST;
	jsnHead.jsn_token.byType = TOKEN_STRING;
	_appm_make_token(jsnHead.jsn_token.szToken);
	pRoot = _appm_create_PayLoadHead(&jsnHead);
	CHECKPTR(pRoot,FALSE);
	bRc = _appm_req_information(&jsnHead,pRoot,1000,pData,len);
	cJSON_Delete(pRoot);
	return bRc;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : appmanager_ManagerInit
//	函数功能 : 应用管理
///////////////////////////////////////////////////////////////
void appmanager_ManagerInit(char *szName)
{
	char topic[130];
	size_t len=strlen(szName)+1;

	if(len > MAX_LEN_APP_NAME)
		len = MAX_LEN_APP_NAME;
	memset(topic,0,sizeof(topic));
	_PV_appmanager_pub= os_SEMInit();
	szAppName	= MemAlloc(len);
	memcpy(szAppName,szName,len-1);
	appMsg_Rx	= MemAlloc(sizeof(TAPPMsgResult));
	sprintf(topic, "/%s/sys.appman/S-appmanager/#",szAppName);
	mqttSubscribe(topic, (FV_HHD)appmanagerMsg_CallBack,0xFFFFFFFF);
	sprintf(topic, "/sys.brd/sys.appman/S-appmanager/+");
	mqttSubscribe(topic, (FV_HHD)appmanagerMsg_CallBack,0xFFFFFFFF);
}

void appman_register_proxyfun(FB_HHDD fRec)
{//需要用到的回调函数
	_fun_appm_proxy = fRec;
}
