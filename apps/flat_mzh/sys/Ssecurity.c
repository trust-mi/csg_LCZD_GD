///////////////////////////////////////////////////////////////
//	文 件 名 : Ssecurity.c
//	文件功能 : 安全代理相关接口
//	作    者 : WANG.KC
//	创建时间 : 2024年12月5日
//	项目名称 : Apps
//	操作系统 : Linux
//	备    注 : ESAM交互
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
#include "Ssecurity.h"

static FV_HBY _fun_sec_callball = NULL;
static HPARA _PV_security_sub=NULL;
static char *szAppName=NULL;
typedef struct _TSECMsgResult{
	uint8	byRxValid;
	uint8   byFid;
	uint16  wDatalen;
	uint8	byData[MAX_LEN_PAYLOAD];
}TSECMsgResult;

typedef struct _TSECJsnHead{
	uint8   nfid;
	TToken  jsn_token;

}TSECJsnHead;

static TSECMsgResult *secMsg_Rx=NULL;

static uint16 _sec_token_value = 0;

static TFIDRefer _secFidRefer[] =
{
    {SEC_FID_ONLINE,        "F-Online"},
	{SEC_FID_GET_VER,       "F-GetVersion"},
	{SEC_FID_GET_INFO,      "F-GetInformation"},
	{SEC_FID_AUTHERR,		"F-AuthError"},
};

static void _sec_make_token(char *pData)
{
	sprintf(pData,"%d",_sec_token_value++);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _sec_GetfidValue
//	函数功能 : 根据安全代理服务名称返回服务id
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月1日
//	返 回 值 : 服务id
//	参数说明 : szfid-服务功能名称
///////////////////////////////////////////////////////////////
static uint8 _sec_GetfidValue(char *szfid)
{
	uint8 i;

	for(i = 0; i < ArraySize(_secFidRefer); i++)
	{
		if(strcmp(szfid, _secFidRefer[i].name) == 0)
			return _secFidRefer[i].id;
	}
	return 0;
}

static BOOL _sec_GetfidName(uint8 fid,char *pName)
{
	uint8 i;

	for(i = 0; i < ArraySize(_secFidRefer); i++)
	{
		if(_secFidRefer[i].id == fid)
		{
			strncpy(pName,_secFidRefer[i].name,strlen(_secFidRefer[i].name));
			return TRUE;
		}
	}
	return FALSE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _sec_rx_GetInformation
//	函数功能 : 查询设备安全芯片信息-接收处理
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月1日
//	返 回 值 : void
//	参数说明 : fid 接口功能id hPayLoad 数据区
///////////////////////////////////////////////////////////////
static void _sec_rx_GetInfomation(uint8 fid,HPARA hPayLoad)
{
	cJSON *pData=NULL;
	cJSON *pItem=NULL;

	CHECKPTR0(secMsg_Rx);

	if((secMsg_Rx->byRxValid==0) && (secMsg_Rx->byFid == fid))
	{
		SEC_GETINFO_RESP_T *presp = (SEC_GETINFO_RESP_T *)secMsg_Rx->byData;

		memset(presp,0,sizeof(SEC_GETINFO_RESP_T));
		pData = cJSON_GetObjectItem((cJSON *)hPayLoad,"data");
		if(!cJSON_IsObject(pData))
			return;
//		pItem = cJSON_GetObjectItem(pData,"result");
//		if(!cJSON_IsString(pItem))
//			return;
//		presp->result = (uint16)atoi(pItem->valuestring);
		pItem = cJSON_GetObjectItem(pData,"esamSn");
		if(!cJSON_IsString(pItem))
			return;
		StrToArray(pItem->valuestring,presp->esam_sn,sizeof(presp->esam_sn),NULL);
		pItem = cJSON_GetObjectItem(pData,"esamVer");
		if(!cJSON_IsString(pItem))
			return;
		StrToArray(pItem->valuestring,presp->esam_ver,sizeof(presp->esam_ver),NULL);
		pItem = cJSON_GetObjectItem(pData,"keyVer");
		if(!cJSON_IsString(pItem))
			return;
		StrToArray(pItem->valuestring,presp->key_ver,sizeof(presp->key_ver),NULL);
		pItem = cJSON_GetObjectItem(pData,"terCertSn");
		if(!cJSON_IsString(pItem))
			return;
		StrToArray(pItem->valuestring,presp->ter_sn,sizeof(presp->ter_sn),NULL);
		pItem = cJSON_GetObjectItem(pData,"mastCertSn");
		if(!cJSON_IsString(pItem))
			return;
		StrToArray(pItem->valuestring,presp->mas_sn,sizeof(presp->mas_sn),NULL);
		secMsg_Rx->wDatalen = sizeof(SEC_GETINFO_RESP_T);
		secMsg_Rx->byRxValid = 1;
	}
}

static void _sec_rx_authErr(uint8 fid,HPARA hPayLoad)
{
	SEC_AUTHERR secErr;
	cJSON *pData = NULL;
	cJSON *pPw,*pMsa;

	pData = cJSON_GetObjectItem((cJSON *)hPayLoad,"data");
	if(!cJSON_IsObject(pData))
		return;
	pPw = cJSON_GetObjectItem(pData,"pw");
	pMsa = cJSON_GetObjectItem(pData,"msa");
	if(cJSON_IsString(pPw)&&cJSON_IsString(pMsa))
	{
		memset(&secErr,0,sizeof(SEC_AUTHERR));
		StrToArray(pPw->valuestring,secErr.pw,sizeof(secErr.pw),NULL);
		secErr.msa = atoi(pMsa->valuestring);
		Trace("pw %s msa %s\n",pPw->valuestring,pMsa->valuestring);
		if(_fun_sec_callball)
			_fun_sec_callball((HPARA)&secErr,fid);
	}
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _sec_rx_monitor
//	函数功能 : 安全代理S-security服务接收处理函数
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月1日
//	返 回 值 : void
//	参数说明 : szfid 接口功能字段 hPayLoad 数据区
///////////////////////////////////////////////////////////////
static void _sec_rx_monitor(char *szfid,HPARA hPayLoad)
{
    uint8 fid = _sec_GetfidValue(szfid);

	switch(fid)
	{
	case SEC_FID_ONLINE:		break;
	case SEC_FID_GET_VER:		break;
	case SEC_FID_GET_INFO:      _sec_rx_GetInfomation(fid,hPayLoad);    break;
	case SEC_FID_AUTHERR:		_sec_rx_authErr(fid,hPayLoad);			break;
	}
}

//{消息接收方名称}/{消息发送方名称}/{操作类型}/{命令类型}/{扩展}
void secMsg_CallBack(char *topic, void *payload, uint32 payloadlen)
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
	_sec_rx_monitor(parse[4],pRoot);
_exit:
	if(parse)
	{
		if (mosquitto_sub_topic_tokens_free(&parse, funcNum) != (int)MOSQ_ERR_SUCCESS)
			Trace("Reversal free err");
	}
	if(pRoot)
		cJSON_Delete(pRoot);
}

static HPARA _sec_create_PayLoadHead(TSECJsnHead *pHead)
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

static BOOL _sec_make_PushTopic(uint8 fid,char *srcname,char *topic,uint8 topiclen)
{
	char fidName[50] = {0};

	if( _sec_GetfidName(fid,fidName) )
	{
		snprintf(topic,topiclen,"/sys.security/%s/S-security/%s",srcname,fidName);
		return TRUE;
	}
	return FALSE;
}

static void _sec_mqtt_PushMessage(TSECJsnHead *pHead,cJSON *pRoot)
{
	char *p = NULL;
	char topic[128];

	p = cJSON_PrintUnformatted(pRoot);
	if(p)
	{
		if(_sec_make_PushTopic(pHead->nfid,szAppName,topic,128))
		{
			mqtt_Publish(topic,(uint8 *)p,strlen(p));
			//			json_Trace(topic,p);
		}
		cJSON_free(p);
	}
}

static BOOL _sec_req_Information(TSECJsnHead *pHead,cJSON *pRoot,uint32 dwMaxDelay,uint8 *pReponseData,uint16 *pwLen)
{
	BOOL bRc=FALSE;

#define TIMER_LOOP	10

	CHECKPTR(secMsg_Rx,FALSE);

	os_SEM_P(_PV_security_sub);
	secMsg_Rx->byRxValid	= 0;
	secMsg_Rx->byFid = pHead->nfid;
	secMsg_Rx->wDatalen = 0;
	memset(secMsg_Rx->byData,0,sizeof(secMsg_Rx->byData));
    _sec_mqtt_PushMessage(pHead,pRoot);

	while (dwMaxDelay>TIMER_LOOP)
	{
		if(secMsg_Rx->byRxValid == 1)
		{
			if(pReponseData)
			{
				if((*pwLen) < (uint16)secMsg_Rx->wDatalen)
				{
					Trace("security rx %d buffer not enough %d / %d !",pHead->nfid,(*pwLen),secMsg_Rx->wDatalen);
				}
				else
					(*pwLen) = (uint16)secMsg_Rx->wDatalen;
				memcpy(pReponseData,secMsg_Rx->byData,(*pwLen));
			}
			bRc	= TRUE;
			break;
		}
		os_Sleep(TIMER_LOOP);
		dwMaxDelay -= TIMER_LOOP;
	}
	if(!bRc)
		*pwLen	= 0;
	os_SEM_V(_PV_security_sub);
	return bRc;
}

BOOL sec_GetInformation(uint8 *pOutData,uint16 wMaxLen)
{
	TSECJsnHead jsnHead={0};
	cJSON *pRoot = NULL;
	BOOL bRc = FALSE;
	uint16 len=wMaxLen;

	jsnHead.nfid = SEC_FID_GET_INFO;
	jsnHead.jsn_token.byType = 2;
	_sec_make_token(jsnHead.jsn_token.szToken);
	pRoot = _sec_create_PayLoadHead(&jsnHead);
	CHECKPTR(pRoot,FALSE);
    bRc = _sec_req_Information(&jsnHead,pRoot,3000,pOutData,&len);
	cJSON_Delete(pRoot);
	return bRc;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : security_ManagerInit
//	函数功能 : 安全代理初始化
///////////////////////////////////////////////////////////////
void security_ManagerInit(char *szName)
{
	char topic[MAX_TOPIC_LEN]={0};

	size_t len=strlen(szName)+1;

	if(len > MAX_LEN_APP_NAME)
		len = MAX_LEN_APP_NAME;
	memset(topic,0,sizeof(topic));
	_PV_security_sub		= os_SEMInit();
	szAppName	= MemAlloc(len);
	memcpy(szAppName,szName,len-1);
	secMsg_Rx	= MemAlloc(sizeof(TSECMsgResult));
	//消息订阅初始化
	sprintf(topic, "/%s/sys.security/S-security/#",szAppName);
	mqttSubscribe(topic, (FV_HHD)secMsg_CallBack,0xFFFFFFFF);
	sprintf(topic, "/sys.brd/sys.security/S-security/+");
	mqttSubscribe(topic, (FV_HHD)secMsg_CallBack,0xFFFFFFFF);
}

void security_register_proxyfun(FV_HBY fRec)
{//需要用到的回调函数
	_fun_sec_callball = fRec;
}

///////////////////////////////////////////////////////////////
//	函数功能 : T7 ESAM 交互
///////////////////////////////////////////////////////////////
#if MOS_LINUX
#include <stdio.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#endif

#define SERVER_PATH "/data1/sys.devops/devops.server"
#define JSON_ESAM_INFO "{\"token\":\"100000001\",\"time\":\"2022-07-12T09:06:00.000+0800\",\"func\":\"06\",\"data\":{\"fns\":\"E0010181\"}}"

int send_once(char *pJson) {
#if (MOS_LINUX)
    int sockfd = -1;
    int ret = -1;
    struct sockaddr_un server_addr;
    int json_len;
    char resp[1024] = {0};
    int resp_len;

    sockfd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (sockfd < 0) {
        return -1;
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sun_family = AF_UNIX;
    strncpy(server_addr.sun_path, SERVER_PATH, sizeof(server_addr.sun_path) - 1);

    if (connect(sockfd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        close(sockfd);
        return -1;
    }

    json_len = strlen(JSON_ESAM_INFO);
    if (write(sockfd, JSON_ESAM_INFO, json_len) != json_len) {
        close(sockfd);
        return -1;
    }

    resp_len = read(sockfd, resp, sizeof(resp) - 1);
    if (resp_len > 0) {
        if (pJson == NULL) {
            Trace("kong1 %X",pJson);
        } else {
			//Trace("%s",resp);
            memcpy(pJson, resp, resp_len);
            //*Jsonlen = resp_len;
            ret = 0;
        }
    }
    close(sockfd);
    return ret;
#else
    return -1;
#endif
}

BOOL T7_GetEsamInformation(uint8 *pOutData)
{
    int rep;
    char json[1024] = {0};
    uint8 data[256] = {0};
    uint16 datalen;
    cJSON *pRoot = NULL, *pData = NULL, *pAck = NULL, *pFrame = NULL;

    rep = send_once(json);
    if (rep != 0)
        return FALSE;

    pRoot = cJSON_Parse(json);
    if (pRoot == NULL)
        return FALSE;

    pData = cJSON_GetObjectItem(pRoot, "data");
    if (pData == NULL)
    {
        cJSON_Delete(pRoot);
        return FALSE;
    }

    pAck = cJSON_GetObjectItem(pData, "ack");
    if (!cJSON_IsString(pAck) || pAck->valuestring == NULL)
    {
        cJSON_Delete(pRoot);
        return FALSE;
    }

    if (strcmp(pAck->valuestring, "true") != 0)
    {
        cJSON_Delete(pRoot);
        return FALSE;
    }

    pFrame = cJSON_GetObjectItem(pData, "frame");
    if (!cJSON_IsString(pFrame) || pFrame->valuestring == NULL)
    {
        cJSON_Delete(pRoot);
        return FALSE;
    }

    datalen = Str2Oct(pFrame->valuestring, data, 256);
    if (datalen <= 111 || data[0] != 0x68 || data[1] != 0x6f)
    {
        cJSON_Delete(pRoot);
        return FALSE;
    }
    memcpy(pOutData, &data[22], 74);
    cJSON_Delete(pRoot);
    return TRUE;
}