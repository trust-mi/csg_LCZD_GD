///////////////////////////////////////////////////////////////
//	文 件 名 : Smessage.c
//	文件功能 : 系统消息处理相关接口
//	作    者 : WANG.KC
//	创建时间 : 2024年10月25日
//	项目名称 : Apps
//	操作系统 : Linux
//	备    注 : 厂家扩展MQTT协议格式
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "__def.h"
#include "hal.h"
#include "usrtime.h"
#include "usrfunc.h"
#include "usrdos.h"
#include "usros.h"
#include "usrmqtt.h"
#include <stdio.h>
#include "mosquitto.h"
#include "Flat_MZH.h"
#include "userdb.h"
#include "ttuBase.h"
#include "Smessage.h"

static HPARA _PV_sysMessage_sub=NULL;
static char *szAppName=NULL;
typedef struct _TSysMsgResult{
	uint8	byRxValid;
	uint8   byFid;
	uint16  wDatalen;
	uint8	byData[MAX_LEN_PAYLOAD];
}TSysMsgResult;

typedef struct _TMSGJsnHead{
	uint8   nfid;
	TToken  jsn_token;

}TMSGJsnHead;

static TSysMsgResult *sysmsgex_Rx=NULL;

#define SYSMSG_MAX_TASK_NUM		8
typedef struct _SYS_URGENT_MSG{
	uint32  dwTasksNum;
	size_t	TasksList[SYSMSG_MAX_TASK_NUM];
}SYS_URGENT_MSG_T;

static SYS_URGENT_MSG_T g_SysUrgentMsgCtrl={0};

static uint16 _sysmsgex_token_value = 0;

static TFIDRefer _sysmsgFidRefer[] =
{
    {SYS_MSGEX_FID_PWRON,        "F-NotifyPwrON"},
	{SYS_MSGEX_FID_PWROFF,       "F-NotifyPwrOFF"},
	{SYS_MSGEX_FID_RESET,        "F-NotifyReset"},
    {SYS_MSGEX_FID_SETTIME,      "F-NotifySetTime"},
};

static void _sysmsgex_make_token(char *pData)
{
	sprintf(pData,"%d",_sysmsgex_token_value++);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _sysmsgex_GetfidValue
//	函数功能 : 根据系统消息服务名称返回服务id
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月1日
//	返 回 值 : 服务id
//	参数说明 : szfid-服务功能名称
///////////////////////////////////////////////////////////////
static uint8 _sysmsgex_GetfidValue(char *szfid)
{
	uint8 i;

	for(i = 0; i < ArraySize(_sysmsgFidRefer); i++)
	{
		if(strcmp(szfid, _sysmsgFidRefer[i].name) == 0)
			return _sysmsgFidRefer[i].id;
	}
	return 0;
}

static BOOL _sysmsgex_GetfidName(uint8 fid,char *pName)
{
	uint8 i;

	for(i = 0; i < ArraySize(_sysmsgFidRefer); i++)
	{
		if(_sysmsgFidRefer[i].id == fid)
		{
			strncpy(pName,_sysmsgFidRefer[i].name,strlen(_sysmsgFidRefer[i].name));
			return TRUE;
		}
	}
	return FALSE;
}

static void sysmsgex_BroadcastUrgentEvent(uint32 dwUrgent)
{
	TMsg msg={0};
	uint32 dwI;

	msg.dwMsgID	= MMSG_URGENTEVENT;
	msg.dwSTKID	= (size_t)os_GethTask();
	msg.adwArgs[0]	= dwUrgent;
	for(dwI=0;dwI<g_SysUrgentMsgCtrl.dwTasksNum;dwI++)
	{
		os_msgPost((HPARA)g_SysUrgentMsgCtrl.TasksList[dwI],&msg);
	}
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _sysmsgex_rx_PwrOff
//	函数功能 : 收到停电消息，通知各订阅任务
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月1日
//	返 回 值 : void
//	参数说明 : fid 接口功能id hPayLoad 数据区
///////////////////////////////////////////////////////////////
static void _sysmsgex_rx_PwrOff(uint8 fid,HPARA hPayLoad)
{
	sysmsgex_BroadcastUrgentEvent(fid);
}

static void _sysmsgex_rx_PwrOn(uint8 fid,HPARA hPayLoad)
{
	sysmsgex_BroadcastUrgentEvent(fid);
}

static void _sysmsgex_rx_Reset(uint8 fid,HPARA hPayLoad)
{
	sysmsgex_BroadcastUrgentEvent(fid);
}

static void _sysmsgex_rx_SetTime(uint8 fid,HPARA hPayLoad)
{
	sysmsgex_BroadcastUrgentEvent(fid);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _sysmsgex_rx_monitor
//	函数功能 : 系统消息S-broadcast服务接收处理函数
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月1日
//	返 回 值 : void
//	参数说明 : szfid 接口功能字段 hPayLoad 数据区
///////////////////////////////////////////////////////////////
static void _sysmsgex_rx_monitor(char *szfid,HPARA hPayLoad)
{
    uint8 fid = _sysmsgex_GetfidValue(szfid);

	switch(fid)
	{
	case SYS_MSGEX_FID_PWRON:        _sysmsgex_rx_PwrOn(fid,hPayLoad);    break;
	case SYS_MSGEX_FID_PWROFF:       _sysmsgex_rx_PwrOff(fid,hPayLoad);   break;
	case SYS_MSGEX_FID_RESET:        _sysmsgex_rx_Reset(fid,hPayLoad);    break;
	case SYS_MSGEX_FID_SETTIME:      _sysmsgex_rx_SetTime(fid,hPayLoad);  break;
	}
}

//{消息接收方名称}/{消息发送方名称}/{操作类型}/{命令类型}/{扩展}
void sysmsgEx_CallBack(char *topic, void *payload, uint32 payloadlen)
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
	if(strcmp(parse[2],szAppName) == 0) /* 过滤掉APP自身发送的消息 */
		goto _exit;
	pItem = cJSON_GetObjectItem(pRoot,"token");
	if(!cJSON_IsString(pItem))
		goto _exit;
	_sysmsgex_rx_monitor(parse[4],pRoot);
_exit:
	if(parse)
		mosquitto_sub_topic_tokens_free(&parse, funcNum);
	if(pRoot)
		cJSON_Delete(pRoot);
}

static HPARA _sysmsgex_create_PayLoadHead(TMSGJsnHead *pHead)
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

static BOOL _sysmsgex_make_PushTopic(uint8 fid,char *srcname,char *topic,uint8 topiclen)
{
	char fidName[50] = {0};

    if( _sysmsgex_GetfidName(fid,fidName) )
	{
		snprintf(topic,topiclen,"/sys.brd/%s/S-broadcast/%s",srcname,fidName);
		return TRUE;
	}
	return FALSE;
}

static void _sysmsgex_mqtt_PushMessage(TMSGJsnHead *pHead,cJSON *pRoot)
{
	char *p = NULL;
	char topic[128];

	p = cJSON_PrintUnformatted(pRoot);
	if(p)
	{
		if(_sysmsgex_make_PushTopic(pHead->nfid,szAppName,topic,128))
		{
			mqtt_Publish(topic,(uint8 *)p,strlen(p));
			//			json_Trace(topic,p);
		}
		cJSON_free(p);
	}
}

static BOOL _sysmsgex_req_Information(TMSGJsnHead *pHead,cJSON *pRoot,uint32 dwMaxDelay,uint8 *pReponseData,uint16 *pwLen)
{
	BOOL bRc=FALSE;

#define TIMER_LOOP	10

	CHECKPTR(sysmsgex_Rx,FALSE);

	os_SEM_P(_PV_sysMessage_sub);
	sysmsgex_Rx->byRxValid	= 0;
	sysmsgex_Rx->byFid = pHead->nfid;
	sysmsgex_Rx->wDatalen = 0;
	memset(sysmsgex_Rx->byData,0,sizeof(sysmsgex_Rx->byData));
    _sysmsgex_mqtt_PushMessage(pHead,pRoot);

	while (dwMaxDelay>TIMER_LOOP)
	{
		if(sysmsgex_Rx->byRxValid == 1)
		{
			if(pReponseData)
			{
				if((*pwLen) < (uint16)sysmsgex_Rx->wDatalen)
				{
					Trace("cll rx %d buffer not enough %d / %d !",pHead->nfid,(*pwLen),sysmsgex_Rx->wDatalen);
				}
				else
					(*pwLen) = (uint16)sysmsgex_Rx->wDatalen;
				memcpy(pReponseData,sysmsgex_Rx->byData,(*pwLen));
			}
			bRc	= TRUE;
			break;
		}
		os_Sleep(TIMER_LOOP);
		dwMaxDelay -= TIMER_LOOP;
	}
	if(!bRc)
		*pwLen	= 0;
	os_SEM_V(_PV_sysMessage_sub);
	return bRc;
}

BOOL sysmsgex_NotifyInfo(uint8 msgno)
{
	TMSGJsnHead jsnHead={0};
	cJSON *pRoot = NULL;
	uint16 len = 0;
	BOOL bRc = FALSE;

	jsnHead.nfid = msgno;
	jsnHead.jsn_token.byType = 2;
	_sysmsgex_make_token(&jsnHead.jsn_token.szToken[0]);
	pRoot = _sysmsgex_create_PayLoadHead(&jsnHead);
	CHECKPTR(pRoot,FALSE);
    bRc = _sysmsgex_req_Information(&jsnHead,pRoot,1000,NULL,&len);
	cJSON_Delete(pRoot);
	return bRc;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : sysmsgex_startUrgentMsg
//	函数功能 : 订阅紧急消息
//	处理过程 :
//	备    注 : 1、紧急停电；2、系统停电、3系统复位、4、系统上电、5、系统校时
//	作    者 : 蒋剑跃
//	时    间 : 2021年9月15日
//	返 回 值 : void
//	参数说明 : void
///////////////////////////////////////////////////////////////
void sysmsgex_startUrgentMsg(void)
{//订阅紧急
HPARA hTask=os_GethTask();

	if(g_SysUrgentMsgCtrl.dwTasksNum >= SYSMSG_MAX_TASK_NUM)
		return;
	os_SEM_P(_PV_sysMessage_sub);
	g_SysUrgentMsgCtrl.TasksList[g_SysUrgentMsgCtrl.dwTasksNum]	= (size_t)hTask;
	g_SysUrgentMsgCtrl.dwTasksNum++;
	os_SEM_V(_PV_sysMessage_sub);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : sysmsgex_ManagerInit
//	函数功能 : 系统消息初始化
///////////////////////////////////////////////////////////////
void sysmsgex_ManagerInit(char *szName)
{
	char topic[MAX_TOPIC_LEN]={0};

	size_t len=strlen(szName)+1;

	if(len > MAX_LEN_APP_NAME)
		len = MAX_LEN_APP_NAME;
	memset(topic,0,sizeof(topic));
	_PV_sysMessage_sub		= os_SEMInit();
	szAppName	= MemAlloc(len);
	memcpy(szAppName,szName,len-1);
	sysmsgex_Rx	= MemAlloc(sizeof(TSysMsgResult));
	//消息订阅初始化
	sprintf(topic, "/sys.brd/+/S-broadcast/+");
	mqttSubscribe(topic,(FV_HHD)sysmsgEx_CallBack,0xFFFFFFFF);
}




