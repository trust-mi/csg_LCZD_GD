///////////////////////////////////////////////////////////////
//	文 件 名 : Smapmanager.c
//	文件功能 : 模组管理器S-mapmanager服务接口实现
//	作    者 : WANG.KC
//	创建时间 : 2024年8月1日
//	项目名称 : Apps
//	操作系统 :
//	备    注 : 使用功能前先调用mapmanager_ManagerInit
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
#include "Smapmanager.h"

typedef struct _TMAPJsnResult{
	uint8	byRxValid;
	uint8   byFid;
	uint16  wDatalen;
	uint8	byData[MAX_LEN_PAYLOAD];
}TMAPMsgResult;

static HPARA _PV_mapmanager_pub=NULL;
static char *szAppName=NULL;
static TMAPMsgResult *mapMsg_Rx=NULL;
static FV_WH _fun_mapmanager_callball = NULL;
typedef struct _TMAPJsnHead{
	uint8   nfid;
	TToken  jsn_token;
	char    jsn_slot[3];
	char    jsn_func[3];
	char    jsn_timeout[6];
	char    jsn_fileid[4];
	char    jsn_destAddr[13];
	char    jsn_path[128];
}TMAPJsnHead;

static uint16 _mapmanager_token_value = 0;

static TFIDRefer _mapmFidRefer[] =
{
    {MAPM_FID_ONLINE,        "F-Online"},
	{MAPM_FID_GET_VER,       "F-GetVersion"},
	{MAPM_FID_GET_SLOTINFO,  "F-GetSlotInfo"},
	{MAPM_FID_GET_MODULE,    "F-GetModFind"},
	{MAPM_FID_GET_MODULESTA, "F-GetModStatus"},
	{MAPM_FID_RPT_LINKCHG,   "F-RepLinkChanged"},
	{MAPM_FID_RST_MODULE,    "F-ActModRestart"},
	{MAPM_FID_RST_SLOT,      "F-ActSlotReset"},
	{MAPM_FID_ACT_FILETRANS, "F-ActFileTrans"},
	{MAPM_FID_ACT_DATATRANS, "F-ActDataTrans"},
	{MAPM_FID_GET_BATINFO,   "F-GetBatInfo"},
};

static void _mapm_make_token(char *pData)
{
	sprintf(pData,"%d",_mapmanager_token_value++);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _mapm_GetfidValue
//	函数功能 : 根据模组管理服务名称返回服务id
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月1日
//	返 回 值 : 服务id
//	参数说明 : szfid-服务功能名称
///////////////////////////////////////////////////////////////
static uint8 _mapm_GetfidValue(char *szfid)
{
	uint8 i;

	for(i = 0; i < ArraySize(_mapmFidRefer); i++)
	{
		if(strcmp(szfid, _mapmFidRefer[i].name) == 0)
			return _mapmFidRefer[i].id;
	}
	return 0;
}

static BOOL _mapm_GetfidName(uint8 fid,char *pName)
{
	uint8 i;

	for(i = 0; i < ArraySize(_mapmFidRefer); i++)
	{
		if(_mapmFidRefer[i].id == fid)
		{
			strncpy(pName,_mapmFidRefer[i].name,strlen(_mapmFidRefer[i].name));
			return TRUE;
		}
	}
	return FALSE;
}

static void _mapm_rx_Online(HPARA hPayLoad)
{

}

static void _mapm_rx_GetVersion(uint8 fid,HPARA hPayLoad)
{
	cJSON *pData=NULL;
	cJSON *pItem=NULL;
	uint16 len = 0;

	pData = cJSON_GetObjectItem((cJSON *)hPayLoad,"data");
	if(!cJSON_IsObject(pData))
		return;
    pItem  = cJSON_GetObjectItem(pData,"version");
	if(!cJSON_IsString(pItem))
		return;
	if(mapMsg_Rx)
	{
		if((mapMsg_Rx->byRxValid==0) && (mapMsg_Rx->byFid == fid))
		{
			mapMsg_Rx->byData[len++] = dt_octet_str;
			len += set_data_buffer(&mapMsg_Rx->byData[len],(uint8*)pItem->valuestring,strlen(pItem->valuestring));

			mapMsg_Rx->wDatalen  = len;
			mapMsg_Rx->byRxValid = 1;
		}
	}
}

static void _mapm_parse_ModuleInfo(HPARA hData,MAP_USB_MODINFO_T *pMI)
{
	cJSON *pData=NULL;
	cJSON *pArry=NULL;
	cJSON *pItem=NULL;
	cJSON *pSubItem=NULL;
	int i,j,num;

	pData = (cJSON *)hData;
	if(!cJSON_IsArray(pData))
		return;
	num = cJSON_GetArraySize(pData);
	for (i=0;i<1;i++)
	{//按1个模组处理
		pItem = cJSON_GetArrayItem(pData,i);
		if(!cJSON_IsObject(pItem))
			continue;
		pSubItem = cJSON_GetObjectItem(pItem,"index");
		if(cJSON_IsString(pSubItem))
			pMI->index = (uint8)atoi(pSubItem->valuestring);
		pSubItem = cJSON_GetObjectItem(pItem,"status");
		if(cJSON_IsString(pSubItem))
			pMI->status = (uint8)atoi(pSubItem->valuestring);
		pSubItem = cJSON_GetObjectItem(pItem,"pid");
		if(cJSON_IsString(pSubItem))
			memcpy(pMI->pid,pSubItem->valuestring,min(strlen(pSubItem->valuestring),sizeof(pMI->pid)-1));
		pSubItem = cJSON_GetObjectItem(pItem,"vid");
		if(cJSON_IsString(pSubItem))
			memcpy(pMI->vid,pSubItem->valuestring,min(strlen(pSubItem->valuestring),sizeof(pMI->vid)-1));
		pSubItem = cJSON_GetObjectItem(pItem,"verDate");
		if(cJSON_IsString(pSubItem))
			memcpy(pMI->verDate,pSubItem->valuestring,min(strlen(pSubItem->valuestring),sizeof(pMI->verDate)-1));
		pSubItem = cJSON_GetObjectItem(pItem,"ver");
		if(cJSON_IsString(pSubItem))
			memcpy(pMI->ver,pSubItem->valuestring,min(strlen(pSubItem->valuestring),sizeof(pMI->ver)-1));
		pSubItem = cJSON_GetObjectItem(pItem,"verdorid");
		if(cJSON_IsString(pSubItem))
			memcpy(pMI->verdorid,pSubItem->valuestring,min(strlen(pSubItem->valuestring),sizeof(pMI->verdorid)-1));
		pSubItem = cJSON_GetObjectItem(pItem,"chipid");
		if(cJSON_IsString(pSubItem))
			memcpy(pMI->chipid,pSubItem->valuestring,min(strlen(pSubItem->valuestring),sizeof(pMI->chipid)-1));

		pSubItem = cJSON_GetObjectItem(pItem,"typd");
		if(cJSON_IsString(pSubItem))
			memcpy(pMI->typd,pSubItem->valuestring,min(strlen(pSubItem->valuestring),sizeof(pMI->typd)-1));

		pSubItem = cJSON_GetObjectItem(pItem,"id");
		if(cJSON_IsString(pSubItem))
			memcpy(pMI->id,pSubItem->valuestring,min(strlen(pSubItem->valuestring),sizeof(pMI->id)-1));

		pArry = cJSON_GetObjectItem(pItem,"modinfo");
		if(cJSON_IsArray(pArry))
		{
			cJSON *pModItem=NULL;
			cJSON *pModSubItem=NULL;

			num = cJSON_GetArraySize(pArry);
			num = min(num,MAX_SLOT_MOD_NUM);
			pMI->modnum = (uint8)num;
			for(j=0;j<num;j++)
			{
				pModItem = cJSON_GetArrayItem(pArry,j);
				if(!cJSON_IsObject(pModItem))
					continue;
				pModSubItem = cJSON_GetObjectItem(pModItem,"idx");
				if(cJSON_IsString(pModSubItem))
					pMI->modinf[j].idx = (uint8)atoi(pModSubItem->valuestring);
				pModSubItem = cJSON_GetObjectItem(pModItem,"port");
				if(cJSON_IsString(pModSubItem))
					pMI->modinf[j].port = (uint8)atoi(pModSubItem->valuestring);
				pModSubItem = cJSON_GetObjectItem(pModItem,"func");
				if(cJSON_IsString(pModSubItem))
					pMI->modinf[j].func = (uint8)atoi(pModSubItem->valuestring);
				pModSubItem = cJSON_GetObjectItem(pModItem,"type");
				if(cJSON_IsString(pModSubItem))
					memcpy(pMI->modinf[j].type,pModSubItem->valuestring,min(strlen(pModSubItem->valuestring),sizeof(pMI->modinf[j].type)-1));
				pModSubItem = cJSON_GetObjectItem(pModItem,"attr");
				if(cJSON_IsString(pModSubItem))
					memcpy(pMI->modinf[j].attr,pModSubItem->valuestring,min(strlen(pModSubItem->valuestring),sizeof(pMI->modinf[j].attr)-1));
				pModSubItem = cJSON_GetObjectItem(pModItem,"devname");
				if(cJSON_IsString(pModSubItem))
					memcpy(pMI->modinf[j].devname,pModSubItem->valuestring,min(strlen(pModSubItem->valuestring),sizeof(pMI->modinf[j].devname)-1));
				pModSubItem = cJSON_GetObjectItem(pModItem,"halname");
				if(cJSON_IsString(pModSubItem))
					memcpy(pMI->modinf[j].halname,pModSubItem->valuestring,min(strlen(pModSubItem->valuestring),sizeof(pMI->modinf[j].halname)-1));
			}
		}
	}
}

static void _mapm_rx_GetSlotInfo(uint8 fid,HPARA hPayLoad)
{
	cJSON *pData=NULL;
	cJSON *pItem=NULL;

	CHECKPTR0(mapMsg_Rx);

	if((mapMsg_Rx->byRxValid==0) && (mapMsg_Rx->byFid == fid))
	{
		MAP_SLOTINFO_RESP_T *presp = (MAP_SLOTINFO_RESP_T *)mapMsg_Rx->byData;

		pItem = cJSON_GetObjectItem((cJSON *)hPayLoad,"status");
		if(!cJSON_IsString(pItem))
			return;
		presp->identstatus = (uint8)atoi(pItem->valuestring);
        pItem = cJSON_GetObjectItem((cJSON *)hPayLoad,"slotstatus");
		if(!cJSON_IsString(pItem))
			return;
		presp->slotstatus = (uint8)atoi(pItem->valuestring);
		if((presp->identstatus==0) && (presp->slotstatus==0))
		{//已识别槽位插入模组
			pData = cJSON_GetObjectItem((cJSON *)hPayLoad,"data");
			if(!cJSON_IsArray(pData))
				return;
			_mapm_parse_ModuleInfo((HPARA)pData,&presp->usbmod);
			mapMsg_Rx->byRxValid = 1;
			mapMsg_Rx->wDatalen  = sizeof(MAP_SLOTINFO_RESP_T);
		}
		else
		{
			memset(&presp->usbmod,0,sizeof(presp->usbmod));
			mapMsg_Rx->byRxValid = 1;
			mapMsg_Rx->wDatalen  = sizeof(MAP_SLOTINFO_RESP_T);
		}
	}
}

static void _mapm_rx_GetModule(uint8 fid,HPARA hPayLoad)
{
	cJSON *pBody=NULL;
	cJSON *pData=NULL;
	cJSON *pItem=NULL;
	int i,num;

	CHECKPTR0(mapMsg_Rx);

	if((mapMsg_Rx->byRxValid==0) && (mapMsg_Rx->byFid == fid))
	{
		MAP_MODFIND_RESP_T *presp = (MAP_MODFIND_RESP_T *)mapMsg_Rx->byData;
		pItem = cJSON_GetObjectItem((cJSON *)hPayLoad,"status");
		if(!cJSON_IsString(pItem))
			return;
		if(strcmp(pItem->valuestring,"0") == 0)
		{
			pBody = cJSON_GetObjectItem((cJSON *)hPayLoad,"body");
			if(!cJSON_IsArray(pBody))
				return;
			num = cJSON_GetArraySize(pBody);
			for(i=0;i<num;i++)
			{
				pData = cJSON_GetArrayItem(pBody,i);
				if(!cJSON_IsObject(pData))
					continue;
				pItem = cJSON_GetObjectItem(pData,"modindex");
				if(cJSON_IsString(pItem))
				{
					if(i < ArraySize(presp->modindex))
					{
						presp->modindex[i] = (uint8)atoi(pItem->valuestring);
						presp->modnum++;
					}
				}
			}
			mapMsg_Rx->wDatalen  = sizeof(MAP_MODFIND_RESP_T);
			mapMsg_Rx->byRxValid = 1;
		}
	}
}

static void _mapm_rx_GetModuleSta(uint8 fid,HPARA hPayLoad)
{
	cJSON *pItem=NULL;

	CHECKPTR0(mapMsg_Rx);

	if((mapMsg_Rx->byRxValid==0) && (mapMsg_Rx->byFid == fid))
	{
		MAP_MODSTA_RESP_T *presp = (MAP_MODSTA_RESP_T *)mapMsg_Rx->byData;
		pItem = cJSON_GetObjectItem((cJSON *)hPayLoad,"status");
		if(!cJSON_IsString(pItem))
			return;
		presp->status = (uint8)atoi(pItem->valuestring);
		pItem = cJSON_GetObjectItem((cJSON *)hPayLoad,"plug");
		if(!cJSON_IsString(pItem))
			return;
		presp->plug = (uint8)atoi(pItem->valuestring);
		pItem = cJSON_GetObjectItem((cJSON *)hPayLoad,"change");
		if(!cJSON_IsString(pItem))
			return;
		presp->change = (uint8)atoi(pItem->valuestring);
		mapMsg_Rx->byRxValid = 1;
		mapMsg_Rx->wDatalen = sizeof(MAP_MODSTA_RESP_T);
	}
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _mapm_rx_LinkChg
//	函数功能 : 模组插拔状态变化通知
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月1日
//	返 回 值 : 服务id
//	参数说明 : szfid-服务功能名称
///////////////////////////////////////////////////////////////
static void _mapm_rx_LinkChg(uint8 fid,HPARA hPayLoad)
{
	cJSON *pData=NULL;
	cJSON *pItem=NULL;
    MAP_LINKCHG_RESP_T linkchg;
    MAP_LINKCHG_RESP_T *presp = &linkchg;

	memset((uint8*)&linkchg,0,sizeof(MAP_LINKCHG_RESP_T));

	pItem = cJSON_GetObjectItem((cJSON *)hPayLoad,"modindex");
	if(!cJSON_IsString(pItem))
		return;
	presp->modindex = (uint8)atoi(pItem->valuestring);
	pItem = cJSON_GetObjectItem((cJSON *)hPayLoad,"linkstat");
	if(!cJSON_IsString(pItem))
		return;
	presp->linkstat = (uint8)atoi(pItem->valuestring);
	if(presp->linkstat==0)
	{//已识别槽位插入模组
		pData = cJSON_GetObjectItem((cJSON *)hPayLoad,"data");
		if(!cJSON_IsArray(pData))
			return;
		_mapm_parse_ModuleInfo((HPARA)pData,&presp->usbmod);
	}
	if(_fun_mapmanager_callball)
		_fun_mapmanager_callball(fid,(HPARA*)presp);
}

static void _mapm_rx_ResetModule(uint8 fid,HPARA hPayLoad)
{
	cJSON *pItem=NULL;

	CHECKPTR0(mapMsg_Rx);

	if((mapMsg_Rx->byRxValid==0) && (mapMsg_Rx->byFid == fid))
	{
		pItem = cJSON_GetObjectItem((cJSON *)hPayLoad,"status");
		if(!cJSON_IsString(pItem))
			return;
		mapMsg_Rx->byData[0] = (uint8)atoi(pItem->valuestring);
		mapMsg_Rx->wDatalen  = 1;
		mapMsg_Rx->byRxValid = 1;
	}
}

static void _mapm_rx_ResetSlot(uint8 fid,HPARA hPayLoad)
{
	_mapm_rx_ResetModule(fid,hPayLoad);
}

static void _mapm_rx_FileTrans(uint8 fid,HPARA hPayLoad)
{

}
static void _mapm_rx_DataTrans(uint8 fid,HPARA hPayLoad)
{

}
static void _mapm_rx_GetBatInfo(uint8 fid,HPARA hPayLoad)
{

}
///////////////////////////////////////////////////////////////
//	函 数 名 : _mapm_rx_monitor
//	函数功能 : 模组管理S-mapmanager服务接收处理函数
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月1日
//	返 回 值 : void
//	参数说明 : szfid 接口功能字段 hPayLoad 数据区
///////////////////////////////////////////////////////////////
static void _mapm_rx_monitor(char *szfid,HPARA hPayLoad)
{
    uint8 fid = _mapm_GetfidValue(szfid);

	switch(fid)
	{
	case MAPM_FID_ONLINE:        _mapm_rx_Online(hPayLoad);           break;
	case MAPM_FID_GET_VER:       _mapm_rx_GetVersion(fid,hPayLoad);   break;
	case MAPM_FID_GET_SLOTINFO:  _mapm_rx_GetSlotInfo(fid,hPayLoad);  break;
	case MAPM_FID_GET_MODULE:    _mapm_rx_GetModule(fid,hPayLoad);    break;
	case MAPM_FID_GET_MODULESTA: _mapm_rx_GetModuleSta(fid,hPayLoad); break;
	case MAPM_FID_RPT_LINKCHG:   _mapm_rx_LinkChg(fid,hPayLoad);      break;
	case MAPM_FID_RST_MODULE:    _mapm_rx_ResetModule(fid,hPayLoad);  break;
	case MAPM_FID_RST_SLOT:      _mapm_rx_ResetSlot(fid,hPayLoad);    break;
	case MAPM_FID_ACT_FILETRANS: _mapm_rx_FileTrans(fid,hPayLoad);    break;
	case MAPM_FID_ACT_DATATRANS: _mapm_rx_DataTrans(fid,hPayLoad);    break;
	case MAPM_FID_GET_BATINFO:   _mapm_rx_GetBatInfo(fid,hPayLoad);   break;
	}
}

//{消息接收方名称}/{消息发送方名称}/{操作类型}/{命令类型}/{扩展}
void mapmanagerMsg_CallBack(char *topic, void *payload, uint32 payloadlen)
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
	_mapm_rx_monitor(parse[4],pRoot);
_exit:
	if(parse)
	{
		if (mosquitto_sub_topic_tokens_free(&parse, funcNum) != (int)MOSQ_ERR_SUCCESS)
			Trace("Reversal free err");
	}
	if(pRoot)
		cJSON_Delete(pRoot);
}

static HPARA _mapm_create_PayLoadHead(TMAPJsnHead *pHead)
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

static BOOL _mapm_make_PushTopic(uint8 fid,char *srcname,char *topic,uint8 topiclen)
{
	char fidName[50] = {0};

    if( _mapm_GetfidName(fid,fidName) )
	{
		snprintf(topic,topiclen,"/sys.mapmanager/%s/S-mapmanager/%s",srcname,fidName);
		return TRUE;
	}
	return FALSE;
}

static void _mapm_mqtt_PushMessage(TMAPJsnHead *pHead,cJSON *pRoot)
{
	char *p = NULL;
	char topic[128];

	p = cJSON_PrintUnformatted(pRoot);
	if(p)
	{
		if(_mapm_make_PushTopic(pHead->nfid,szAppName,topic,128))
		{
			mqtt_Publish(topic,(uint8 *)p,strlen(p));
			//			json_Trace(topic,p);
		}
		cJSON_free(p);
	}
}

static BOOL _mapm_req_information(TMAPJsnHead *pHead,cJSON *pRoot,uint32 dwMaxDelay,uint8 *pReponseData,uint16 *pwLen)
{
#define TIMER_LOOP	10

	BOOL bRc=FALSE;
	os_SEM_P(_PV_mapmanager_pub);
	mapMsg_Rx->byRxValid	= 0;
	mapMsg_Rx->byFid = pHead->nfid;
	mapMsg_Rx->wDatalen = 0;
	memset(mapMsg_Rx->byData,0,sizeof(mapMsg_Rx->byData));
    _mapm_mqtt_PushMessage(pHead,pRoot);

	while (dwMaxDelay>TIMER_LOOP)
	{
		if(mapMsg_Rx->byRxValid == 1)
		{
			if((*pwLen) < (uint16)mapMsg_Rx->wDatalen)
			{
				//Trace("Rx serialManager Tag%x Buf Need Adjust[%d]_[%d]!!!",dwMsgID,(*pwLen),serialMsg_Rx->dwLength);
			}
			else
				(*pwLen) = (uint16)mapMsg_Rx->wDatalen;
			if(pReponseData)
				memcpy(pReponseData,mapMsg_Rx->byData,(*pwLen));
			mapMsg_Rx->byRxValid	= 1;
			bRc	= TRUE;
			break;
		}
		os_Sleep(TIMER_LOOP);
		dwMaxDelay -= TIMER_LOOP;
	}
	if(!bRc)
		*pwLen	= 0;
	os_SEM_V(_PV_mapmanager_pub);
	return bRc;
}


BOOL mapmanager_GetVersion(uint8 *pData,uint16 wMaxLen)
{
	TMAPJsnHead jsnHead={0};
	cJSON *pRoot = NULL;
	uint16 len = wMaxLen;
	BOOL bRc = FALSE;

	jsnHead.nfid = MAPM_FID_GET_VER;
	jsnHead.jsn_token.byType = 2;
	_mapm_make_token(&jsnHead.jsn_token.szToken[0]);
	pRoot = _mapm_create_PayLoadHead(&jsnHead);
	CHECKPTR(pRoot,FALSE);
    bRc = _mapm_req_information(&jsnHead,pRoot,1000,pData,&len);
	cJSON_Delete(pRoot);
	return bRc;
}

static BOOL _mapm_rst_ResetSlot(TMAPJsnHead *pHead,uint8 *pOutData,uint16 wMaxLen)
{
	cJSON *pRoot = NULL;
	uint16 len = wMaxLen;
	BOOL bRc = FALSE;

	pRoot = _mapm_create_PayLoadHead(pHead);
	CHECKPTR(pRoot,FALSE);
	cJSON_AddStringToObject(pRoot,"slot",pHead->jsn_slot);
	cJSON_AddStringToObject(pRoot,"pwrofftime",pHead->jsn_timeout);
    bRc = _mapm_req_information(pHead,pRoot,1000,pOutData,&len);
	cJSON_Delete(pRoot);
	return bRc;
}

BOOL mapmanager_ResetSlot(uint8 slotno,uint16 pwrofftime,uint8 *pOutData,uint16 wMaxLen)
{
	TMAPJsnHead jsnHead={0};
	BOOL bRc = FALSE;

	jsnHead.nfid = MAPM_FID_RST_SLOT;
	jsnHead.jsn_token.byType = 2;
	_mapm_make_token(&jsnHead.jsn_token.szToken[0]);
	sprintf(jsnHead.jsn_slot,"%d",slotno);
	sprintf(jsnHead.jsn_timeout,"%d",pwrofftime);
	bRc = _mapm_rst_ResetSlot(&jsnHead,pOutData,wMaxLen);
	return bRc;
}

static BOOL _mapm_rst_ResetModule(TMAPJsnHead *pHead,uint8 *pOutData,uint16 wMaxLen)
{
	cJSON *pRoot = NULL;
	uint16 len = wMaxLen;
	BOOL bRc = FALSE;

	pRoot = _mapm_create_PayLoadHead(pHead);
	CHECKPTR(pRoot,FALSE);
	cJSON_AddStringToObject(pRoot,"modindex",pHead->jsn_slot);
    bRc = _mapm_req_information(pHead,pRoot,1000,pOutData,&len);
	cJSON_Delete(pRoot);
	return bRc;
}

BOOL mapmanager_ResetModule(uint8 midno,uint8 *pOutData,uint16 wMaxLen)
{
	TMAPJsnHead jsnHead={0};
	BOOL bRc = FALSE;

	jsnHead.nfid = MAPM_FID_RST_MODULE;
	jsnHead.jsn_token.byType = 2;
	_mapm_make_token(&jsnHead.jsn_token.szToken[0]);
	sprintf(jsnHead.jsn_slot,"%d",midno);
	bRc = _mapm_rst_ResetModule(&jsnHead,pOutData,wMaxLen);
	return bRc;
}

static BOOL _mapm_get_GetModStatus(TMAPJsnHead *pHead,uint8 *pOutData,uint16 wMaxLen)
{
	cJSON *pRoot = NULL;
	uint16 len = wMaxLen;
	BOOL bRc = FALSE;

	pRoot = _mapm_create_PayLoadHead(pHead);
	CHECKPTR(pRoot,FALSE);
	cJSON_AddStringToObject(pRoot,"modindex",pHead->jsn_slot);
    bRc = _mapm_req_information(pHead,pRoot,1000,pOutData,&len);
	cJSON_Delete(pRoot);
	return bRc;
}

BOOL mapmanager_GetModStatus(uint8 midno,uint8 *pOutData,uint16 wMaxLen)
{
	TMAPJsnHead jsnHead={0};
	BOOL bRc = FALSE;

	jsnHead.nfid = MAPM_FID_GET_MODULESTA;
	jsnHead.jsn_token.byType = 2;
	_mapm_make_token(&jsnHead.jsn_token.szToken[0]);
	sprintf(jsnHead.jsn_slot,"%d",midno);
	bRc = _mapm_get_GetModStatus(&jsnHead,pOutData,wMaxLen);
	return bRc;
}

static BOOL _mapm_get_GetModFind(TMAPJsnHead *pHead,uint8 *pOutData,uint16 wMaxLen)
{
	cJSON *pRoot = NULL;
	uint16 len = wMaxLen;
	BOOL bRc = FALSE;

	pRoot = _mapm_create_PayLoadHead(pHead);
	CHECKPTR(pRoot,FALSE);
	cJSON_AddStringToObject(pRoot,"funcPat",pHead->jsn_func);
    bRc = _mapm_req_information(pHead,pRoot,1000,pOutData,&len);
	cJSON_Delete(pRoot);
	return bRc;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _mapm_get_GetModFind
//	函数功能 : 根据功能查找模组
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月1日
//	返 回 值 : BOOL
//	参数说明 : funno-功能码
///////////////////////////////////////////////////////////////
BOOL mapmanager_GetModFind(uint8 funno,uint8 *pOutData,uint16 wMaxLen)
{
	TMAPJsnHead jsnHead={0};
	BOOL bRc = FALSE;

	jsnHead.nfid = MAPM_FID_GET_MODULE;
	jsnHead.jsn_token.byType = 2;
	_mapm_make_token(&jsnHead.jsn_token.szToken[0]);
	sprintf(jsnHead.jsn_func,"%d",funno);
	bRc = _mapm_get_GetModFind(&jsnHead,pOutData,wMaxLen);
	return bRc;
}

static BOOL _mapm_get_GetSlotInfo(TMAPJsnHead *pHead,uint8 *pOutData,uint16 wMaxLen)
{
	cJSON *pRoot = NULL;
	uint16 len = wMaxLen;
	BOOL bRc = FALSE;

	pRoot = _mapm_create_PayLoadHead(pHead);
	CHECKPTR(pRoot,FALSE);
	cJSON_AddStringToObject(pRoot,"slot",pHead->jsn_slot);
    bRc = _mapm_req_information(pHead,pRoot,1000,pOutData,&len);
	cJSON_Delete(pRoot);
	return bRc;
}

BOOL mapmanager_GetSlotInfo(uint8 slotno,uint8 *pOutData,uint16 wMaxLen)
{
	TMAPJsnHead jsnHead={0};
	BOOL bRc = FALSE;

	jsnHead.nfid = MAPM_FID_GET_SLOTINFO;
	jsnHead.jsn_token.byType = 2;
	_mapm_make_token(&jsnHead.jsn_token.szToken[0]);
	sprintf(jsnHead.jsn_slot,"%d",slotno);
	bRc = _mapm_get_GetSlotInfo(&jsnHead,pOutData,wMaxLen);
	return bRc;
}

static BOOL _mapm_act_ActFileTrans(TMAPJsnHead *pHead,uint8 *pOutData,uint16 wMaxLen)
{
	cJSON *pRoot = NULL;
	uint16 len = wMaxLen;
	BOOL bRc = FALSE;

	pRoot = _mapm_create_PayLoadHead(pHead);
	CHECKPTR(pRoot,FALSE);
	cJSON_AddStringToObject(pRoot,"index",pHead->jsn_slot);
	cJSON_AddStringToObject(pRoot,"fileId",pHead->jsn_fileid);
	cJSON_AddStringToObject(pRoot,"desAddr",pHead->jsn_destAddr);
	cJSON_AddStringToObject(pRoot,"timeOut",pHead->jsn_timeout);
	cJSON_AddStringToObject(pRoot,"path",pHead->jsn_path);
    bRc = _mapm_req_information(pHead,pRoot,1000,pOutData,&len);
	cJSON_Delete(pRoot);
	return bRc;
}

BOOL mapmanager_ActFileTrans(MAP_ACTFILE_T *pPara,uint8 *pOutData,uint16 wMaxLen)
{
	TMAPJsnHead jsnHead={0};
	BOOL bRc = FALSE;

	jsnHead.nfid = MAPM_FID_ACT_FILETRANS;
	jsnHead.jsn_token.byType = 2;
	_mapm_make_token(&jsnHead.jsn_token.szToken[0]);
	snprintf(jsnHead.jsn_slot,sizeof(jsnHead.jsn_slot),"%d",pPara->index);
	snprintf(jsnHead.jsn_fileid,sizeof(jsnHead.jsn_fileid),"%d",pPara->fileId);
	snprintf(jsnHead.jsn_timeout,sizeof(jsnHead.jsn_timeout),"%d",pPara->timeout);
	memcpy(jsnHead.jsn_destAddr,pPara->desAddr,strlen(pPara->desAddr));
	memcpy(jsnHead.jsn_path,pPara->szpath,strlen(pPara->szpath));
	bRc = _mapm_act_ActFileTrans(&jsnHead,pOutData,wMaxLen); 
	return bRc;
}

void mapmanager_Register_callbackfun(FV_WH fRec)
{
	_fun_mapmanager_callball = fRec;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : mapmanager_ManagerInit
//	函数功能 : 模组管理
///////////////////////////////////////////////////////////////
void mapmanager_ManagerInit(char *szName)
{
	char topic[130];
	size_t len=strlen(szName)+1;

	if(len > MAX_LEN_APP_NAME)
		len = MAX_LEN_APP_NAME;
	memset(topic,0,sizeof(topic));
	_PV_mapmanager_pub= os_SEMInit();
	szAppName	= MemAlloc(len);
	memcpy(szAppName,szName,len-1);
	mapMsg_Rx	= MemAlloc(sizeof(TMAPMsgResult));
	sprintf(topic, "/%s/sys.mapmanager/S-mapmanager/#",szAppName);
	mqttSubscribe(topic, (FV_HHD)mapmanagerMsg_CallBack,0xFFFFFFFF);
	sprintf(topic, "/sys.brd/sys.mapmanager/S-mapmanager/+");
	mqttSubscribe(topic, (FV_HHD)mapmanagerMsg_CallBack,0xFFFFFFFF);
}
