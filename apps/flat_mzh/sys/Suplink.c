///////////////////////////////////////////////////////////////
//	文 件 名 : Suplink.c
//	文件功能 : 上行通信S-uplink服务接口实现
//	作    者 : 张东
//	创建时间 : 2025年7月9日
//	项目名称 : Apps
//	操作系统 : Linux
//	备    注 : 先这么实现，后期调整，channel放在业务层，不应放在接口层
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "usrmqtt.h"
#include "usrfunc.h"
#include "Flat_MZH.h"
#include "usros.h"
#include "gy.h"
#include "ttuBase.h"
#include "mosquitto.h"
#include "Suplink.h"

#define MAX_TOPIC_LENGTH	64
#define MAX_CHANNEL_LIST	10
static HPARA _PV_clluplink = NULL;
static char *szAppName = NULL;

typedef struct _TUPCMsgResult{
	uint8	byRxValid;	//0表示等待报文，1表示接收的报文有效
	uint8   byFid;
	uint16  wDatalen;	
	uint8	chanNum;		//通道个数
	uint16	chanList[MAX_CHANNEL_LIST];
	char	token[16];
	uint8	byData[MAX_LEN_PAYLOAD];
}TUPCMsgResult;

typedef struct _TUPCJsnHead{
	uint8   nfid;
	TToken  jsn_token;
	uint8	chanNum;		//通道个数
	uint16	chanList[MAX_CHANNEL_LIST];
}TUPCJsnHead;

static TUPCMsgResult *upcMsg_Rx=NULL;

static uint16 _upc_token_value = 0;

static TFIDRefer _upcFidRefer[] =
{
    {UPL_FID_GET_TRAFFIC,       "F-GetTraffic"},
};

///////////////////////////////////////////////////////////////
//	函 数 名 : _upc_rx_traffic
//	函数功能 : 获取流量
//	处理过程 :
//	备    注 :
//	作    者 : 张东
//	时    间 : 2025年7月9日
//	返 回 值 : void
//	参数说明 : szfid 接口功能字段 hPayLoad 数据区
///////////////////////////////////////////////////////////////
static void _upc_rx_traffic(uint8 fid,HPARA hPayLoad)
{
	UPL_TRAFFIC_T *pRes=(UPL_TRAFFIC_T *)upcMsg_Rx->byData;
	cJSON *pData=NULL;
	cJSON *pList=NULL;
	cJSON *pItem=NULL;
	cJSON *pChan,*pDay,*pLDay,*pMon,*pLMon;
	int i,j,num;
	uint16 channel;

	pData = cJSON_GetObjectItem((cJSON *)hPayLoad,"data");
	if(!cJSON_IsObject(pData))
		return;
	pList = cJSON_GetObjectItem(pData,"list");
	if(!cJSON_IsArray(pList))
		return;
	num = cJSON_GetArraySize(pList);
	for (i=0;i<num;i++)
	{
		pItem = cJSON_GetArrayItem(pList,i);
		if(!cJSON_IsObject(pItem))
			continue;
		pChan = cJSON_GetObjectItem(pItem,"channel");
		if(!cJSON_IsString(pChan))
			continue;
		switch_channel(pChan->valuestring,strlen(pChan->valuestring),&channel,TRUE);
		for(j=0;j<upcMsg_Rx->chanNum;j++)
		{
			if(channel == upcMsg_Rx->chanList[j])
				break;
		}
		if(j < upcMsg_Rx->chanNum)
		{
			pDay = cJSON_GetObjectItem(pItem,"currDayTraffic");
			pLDay = cJSON_GetObjectItem(pItem,"lastDayTraffic");
			pMon = cJSON_GetObjectItem(pItem,"currMonTraffic");
			pLMon = cJSON_GetObjectItem(pItem,"lastMonTraffic");
			if(cJSON_IsString(pDay)&&cJSON_IsString(pLDay)&&cJSON_IsString(pMon)&&cJSON_IsString(pLMon))
			{
				pRes->channel = channel;
				pRes->nowDayFlow = atoi(pDay->valuestring);
				pRes->LastDayFlow = atoi(pLDay->valuestring);
				pRes->nowMonFlow = atoi(pMon->valuestring);
				pRes->LastMonFlow = atoi(pLMon->valuestring);
			}
			pRes++;
		}
	}
	upcMsg_Rx->wDatalen = sizeof(UPL_TRAFFIC_T)*upcMsg_Rx->chanNum;
	upcMsg_Rx->byRxValid = 1;
}

static uint8 _upc_GetfidValue(char *szfid)
{
	uint8 i;

	for(i = 0; i < ArraySize(_upcFidRefer); i++)
	{
		if(strcmp(szfid, _upcFidRefer[i].name) == 0)
			return _upcFidRefer[i].id;
	}
	return 0;
}

static BOOL _upc_GetfidName(uint8 fid,char *pName)
{
	uint8 i;

	for(i = 0; i < ArraySize(_upcFidRefer); i++)
	{
		if(_upcFidRefer[i].id == fid)
		{
			strncpy(pName,_upcFidRefer[i].name,strlen(_upcFidRefer[i].name));
			return TRUE;
		}
	}
	return FALSE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _upc_rx_monitor
//	函数功能 : 处理函数
//	处理过程 :
//	备    注 :
//	作    者 : 张东
//	时    间 : 2025年7月9日
//	返 回 值 : void
//	参数说明 : szfid 接口功能字段 hPayLoad 数据区
///////////////////////////////////////////////////////////////
static void _upc_rx_monitor(char *szfid,HPARA hPayLoad)
{
    uint8 fid = _upc_GetfidValue(szfid);

	switch(fid)
	{
	case UPL_FID_GET_TRAFFIC:   _upc_rx_traffic(fid,hPayLoad); break;
	}
}

static void upcMsg_CallBack(char *topic, void *payload, uint32 payloadlen)
{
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
	_upc_rx_monitor(parse[4],pRoot);
_exit:
	if(parse)
	{
		if (mosquitto_sub_topic_tokens_free(&parse, funcNum) != (int)MOSQ_ERR_SUCCESS)
			Trace("Reversal free err");
	}
	if(pRoot)
		cJSON_Delete(pRoot);
}


static void _upc_make_token(char *pData)
{
	sprintf(pData,"%d",_upc_token_value++);
}

static HPARA _upc_create_PayLoadHead(TUPCJsnHead *pHead)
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

static BOOL _upc_make_PushTopic(uint8 fid,char *srcname,char *topic,uint8 topiclen)
{
	char fidName[50] = {0};

    if( _upc_GetfidName(fid,fidName) )
	{
		snprintf(topic,topiclen,"/sys.upcomm/%s/S-uplink/%s",srcname,fidName);
		return TRUE;
	}
	return FALSE;
}

static void _upc_mqtt_PushMessage(TUPCJsnHead *pHead,cJSON *pRoot)
{
	char *p = NULL;
	char topic[128];

	p = cJSON_PrintUnformatted(pRoot);
	if(p)
	{
		if(_upc_make_PushTopic(pHead->nfid,szAppName,topic,128))
		{
			mqtt_Publish(topic,(uint8 *)p,strlen(p));
		}
		cJSON_free(p);
	}
}

static BOOL _upc_req_Information(TUPCJsnHead *pHead,cJSON *pRoot,uint32 dwMaxDelay,uint8 *pReponseData,uint16 *pwLen)
{
	BOOL bRc=FALSE;

#define TIMER_LOOP	10

	CHECKPTR(upcMsg_Rx,FALSE);

	os_SEM_P(_PV_clluplink);
	upcMsg_Rx->byRxValid	= 0;
	upcMsg_Rx->byFid = pHead->nfid;
	upcMsg_Rx->wDatalen = 0;
	upcMsg_Rx->chanNum = pHead->chanNum;
	memset(upcMsg_Rx->byData,0,sizeof(upcMsg_Rx->byData));
	memcpy(upcMsg_Rx->chanList,pHead->chanList,pHead->chanNum*sizeof(uint16));
    _upc_mqtt_PushMessage(pHead,pRoot);

	while (dwMaxDelay>TIMER_LOOP)
	{
		if(upcMsg_Rx->byRxValid == 1)
		{
			if(pReponseData)
			{
				if((*pwLen) < (uint16)upcMsg_Rx->wDatalen)
				{
					Trace("cll rx %d buffer not enough %d / %d !",pHead->nfid,(*pwLen),upcMsg_Rx->wDatalen);
				}
				else
					(*pwLen) = (uint16)upcMsg_Rx->wDatalen;
				memcpy(pReponseData,upcMsg_Rx->byData,(*pwLen));
			}
			bRc	= TRUE;
			break;
		}
		os_Sleep(TIMER_LOOP);
		dwMaxDelay -= TIMER_LOOP;
	}
	if(!bRc)
		*pwLen	= 0;
	os_SEM_V(_PV_clluplink);
	return bRc;
}

BOOL clluplink_getTraffic(uint8 chanNum,uint16 *chanList,uint8 *pOutData,uint16 wMaxLen)
{
	TUPCJsnHead jsnHead={0};
	cJSON *pRoot = NULL;
	uint16 len = wMaxLen;
	BOOL bRc = FALSE;

	jsnHead.nfid = UPL_FID_GET_TRAFFIC;
	jsnHead.jsn_token.byType = 2;
	jsnHead.chanNum = min(MAX_CHANNEL_LIST,chanNum);
	memcpy(jsnHead.chanList,chanList,jsnHead.chanNum*sizeof(uint16));
	_upc_make_token(jsnHead.jsn_token.szToken);

	pRoot = _upc_create_PayLoadHead(&jsnHead);
	CHECKPTR(pRoot,FALSE);
    bRc = _upc_req_Information(&jsnHead,pRoot,1000,pOutData,&len);
	cJSON_Delete(pRoot);
	return bRc;
}

void cllUplink_ManagerInit(char *szName)
{
	uint32 len= strlen(szName)+1;
	char topic[128]={0};

	_PV_clluplink = os_SEMInit();
	szAppName	= MemAlloc(len);
	memcpy(szAppName,szName,len-1);
	upcMsg_Rx = MemAlloc(sizeof(TUPCMsgResult));
	//2、订阅初始化
	sprintf(topic, "/%s/sys.upcomm/S-uplink/+",szAppName);
	mqttSubscribe(topic,(FV_HHD)upcMsg_CallBack,0xFFFFFFFF);

}

