///////////////////////////////////////////////////////////////
//	文 件 名 : Sdnlink.c
//	文件功能 : 本地通信S-dnlink服务接口实现
//	作    者 : WANG.KC
//	创建时间 : 2025年3月15日
//	项目名称 : Apps
//	操作系统 : Linux
//	备    注 : 使用功能前先调用cllDnlink_ManagerInit
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "usrmqtt.h"
#include "usrfunc.h"
#include "Flat_MZH.h"
#include "usros.h"
#include "gy.h"
#include "ttuBase.h"
#include "mosquitto.h"
#include "Sdnlink.h"

#define MAX_TOPIC_LENGTH	64
static HPARA _PV_clldnlink = NULL;
static char *szAppName = NULL;
static FV_DDH _fun_dnlink_cco_callball = NULL;
typedef struct _TDNCMsgResult{
	uint8	byRxValid;	//0表示等待报文，1表示接收的报文有效
	uint8   byFid;
	uint16  wDatalen;
	char	token[16];
	uint8	byData[MAX_LEN_PAYLOAD];
} TDNCMsgResult;

typedef struct _TDNCJsnHead{
	uint8   nfid;
	TToken  jsn_token;
	char    jsn_NodeAddr[13];
	uint32  flags;
	char    jsn_timeout[6];
	char    jsn_buffer[32];
	char    jsn_attr[3];
	char    jsn_id[5];
	char    jsn_path[120];
}TDNCJsnHead;

static TDNCMsgResult *dncMsg_Rx=NULL;

static uint16 _dnc_token_value = 0;

static TFIDRefer _dncFidRefer[] =
{
    {DNC_FID_ACT_IDA,           "F-ActIda"},
	{DNC_FID_GET_IDA_STA,       "F-GetIdaState"},
	{DNC_FID_GET_IDA_RESULT,    "F-GetIdaResult"},
	{DNC_FID_RPT_IDA_RES,       "F-ReportIdaRes"},
	{DNC_FID_GET_IDA_UNRESULT,  "F-GetIdaUnResult"},
	{DNC_FID_RPT_IDA_UNRES,     "F-ReportIdaUnRes"},
	{DNC_FID_RPT_IDA_UN,        "F-ReportIdaUn"},
	{DNC_FID_GET_NODELINE,      "F-GetNodeLineInfo"},
	{DNC_FID_GET_ASSET,         "F-GetAssetsInfo"},
	{DNC_FID_SEARCH_METER,      "F-SearchMeter"},
	{DNC_FID_REDUNDANT,         "F-RedundantNode"},
	{DNC_FID_RPT_REDUNDANT,     "F-ReportRedundantNode"},
	{DNC_FID_FILEUPDATE,        "F-FileUpgrade"},
	{DNC_FID_GET_ALLNODELINE,   "F-GetNodeLine"},
	{DNC_FID_RPT_ALLNODELINE,   "F-ReportNodeLine"},
	{DNC_FID_GET_CLOCKSYNC,     "F-GetClockSync"},
	{DNC_FID_GET_MINCOLL,       "F-GetMinColl"},
	{DNC_FID_GET_REPINTERV,     "F-GetRepInter"},
	{DNC_FID_SET_REPINTERV,     "F-SetRepInter"},
	{DNC_FID_GET_REPSWITCH,     "F-GetRepSwitch"},
	{DNC_FID_SET_REPSWITCH,     "F-SetRepSwitch"},

};


static void _dnc_rx_ActIda(uint8 fid,HPARA hPayLoad)
{

}

static void _dnc_rx_GetIdaState(uint8 fid,HPARA hPayLoad)
{
	cJSON *pData=NULL;
	DNC_IDASTA_T idaSta;
	
	CHECKPTR0(dncMsg_Rx);

	if((dncMsg_Rx->byRxValid==0) && (dncMsg_Rx->byFid == fid))
	{
		dncMsg_Rx->byRxValid = 1;
	}
	pData = cJSON_GetObjectItem((cJSON *)hPayLoad,"status");
	if(!cJSON_IsString(pData))
		return;
	idaSta.state = (uint8)atoi(pData->valuestring);
	pData = cJSON_GetObjectItem((cJSON *)hPayLoad,"remain");
	if(!cJSON_IsString(pData))
		return;
	idaSta.remain_time = (uint16)atoi(pData->valuestring);
	
	if(_fun_dnlink_cco_callball)
		_fun_dnlink_cco_callball((uint32)fid,0,(HPARA)&idaSta);
}

static void _dnc_rx_GetIdaResult(uint8 fid,HPARA hPayLoad)
{

}

static void _dnc_rx_GetIdaUnResult(uint8 fid,HPARA hPayLoad)
{

}

static void _dnc_rx_ReportIdaRes(uint8 fid,HPARA hPayLoad)
{
	cJSON *pData=NULL;
	cJSON *pItem=NULL;
	cJSON *pSubItem=NULL;
	DNC_GETIDARESULT_RESP_T idaResult;
	int i,num;

	pData = cJSON_GetObjectItem((cJSON *)hPayLoad,"data");
	if(!cJSON_IsArray(pData))
		return;
	idaResult.node_num = 0;
	num = cJSON_GetArraySize(pData);
	for (i=0;i<num;i++)
	{
		pItem = cJSON_GetArrayItem(pData,i);
		if(!cJSON_IsObject(pItem))
			continue;
		pSubItem = cJSON_GetObjectItem(pItem,"nodeAddr");
		if(cJSON_IsString(pSubItem))
			Str2Oct(pSubItem->valuestring,&idaResult.ida_result[idaResult.node_num].addr[0],6);
		pSubItem = cJSON_GetObjectItem(pItem,"result");
		if(cJSON_IsString(pSubItem))
			idaResult.ida_result[idaResult.node_num].result = (uint8)atoi(pSubItem->valuestring);
		InvertBuf(6,idaResult.ida_result[idaResult.node_num].addr);
		idaResult.node_num++;
		if(idaResult.node_num >= DNC_MAX_IDA_RESULT)
		{
			if(_fun_dnlink_cco_callball)
				_fun_dnlink_cco_callball((uint32)fid,0,(HPARA)&idaResult);
			idaResult.node_num = 0;
		}
	}
	if(idaResult.node_num)
	{
		if(_fun_dnlink_cco_callball)
			_fun_dnlink_cco_callball((uint32)fid,0,(HPARA)&idaResult);
	}
}

static void _dnc_rx_ReportIdaUnRes(uint8 fid,HPARA hPayLoad)
{
	cJSON *pData=NULL;
	cJSON *pItem=NULL;
	cJSON *pSubItem=NULL;
	DNC_GETIDARESULT_RESP_T idaResult;
	int i,num;

	pData = cJSON_GetObjectItem((cJSON *)hPayLoad,"data");
	if(!cJSON_IsArray(pData))
		return;
	idaResult.node_num = 0;
	num = cJSON_GetArraySize(pData);
	for (i=0;i<num;i++)
	{
		pItem = cJSON_GetArrayItem(pData,i);
		if(!cJSON_IsObject(pItem))
			continue;
		pSubItem = cJSON_GetObjectItem(pItem,"nodeAddr");
		if(cJSON_IsString(pSubItem))
			Str2Oct(pSubItem->valuestring,&idaResult.ida_result[idaResult.node_num].addr[0],6);
		pSubItem = cJSON_GetObjectItem(pItem,"mainAddr");
		if(cJSON_IsString(pSubItem))
			Str2Oct(pSubItem->valuestring,&idaResult.ida_result[idaResult.node_num].main_addr[0],6);
		pSubItem = cJSON_GetObjectItem(pItem,"describe");
		if(cJSON_IsString(pSubItem))
		{

		}
		InvertBuf(6,idaResult.ida_result[idaResult.node_num].addr);
		InvertBuf(6,idaResult.ida_result[idaResult.node_num].main_addr);
		idaResult.node_num++;
		if(idaResult.node_num >= DNC_MAX_IDA_RESULT)
		{
			if(_fun_dnlink_cco_callball)
				_fun_dnlink_cco_callball((uint32)fid,1,(HPARA)&idaResult);
			idaResult.node_num = 0;
		}
	}
	if(idaResult.node_num)
	{
		if(_fun_dnlink_cco_callball)
			_fun_dnlink_cco_callball((uint32)fid,1,(HPARA)&idaResult);
	}
}

static void _dnc_rx_ReportIdaUn(uint8 fid,HPARA hPayLoad)
{

}

static void _dnc_rx_GetNodeLineInfo(uint8 fid,HPARA hPayLoad)
{

}

static void _dnc_rx_GetNodeLines(uint8 fid,HPARA hPayLoad)
{

}

static void _dnc_rx_ReportNodeLines(uint8 fid,HPARA hPayLoad)
{//相位信息
	cJSON *pData=NULL;
	cJSON *pItem=NULL;
	cJSON *pSubItem=NULL;
	int i,num;
	DNC_LINEINFO_T lineinfo;

	pData = cJSON_GetObjectItem((cJSON *)hPayLoad,"data");
	if(!cJSON_IsArray(pData))
		return;
	num = cJSON_GetArraySize(pData);
	for (i=0;i<num;i++)
	{
		pItem = cJSON_GetArrayItem(pData,i);
		if(!cJSON_IsObject(pItem))
			continue;
		pSubItem = cJSON_GetObjectItem(pItem,"nodeAddr");
		if(cJSON_IsString(pSubItem))
			Str2Oct(pSubItem->valuestring,&lineinfo.addr[0],6);
		pSubItem = cJSON_GetObjectItem(pItem,"nodeLineInfo");
		if(cJSON_IsString(pSubItem))
			lineinfo.line = (uint16)ASCII2INTEX(pSubItem->valuestring,strlen(pSubItem->valuestring));
		else
			lineinfo.line = 0;
        
		if(_fun_dnlink_cco_callball)
			_fun_dnlink_cco_callball((uint32)fid,0,(HPARA)&lineinfo);
	}
}

static void _dnc_rx_GetAssetsInfo(uint8 fid,HPARA hPayLoad)
{//资产管理
	cJSON *pArry=NULL;
	cJSON *pItem=NULL;
	cJSON *pSubItem=NULL;
	uint8 i,num=0;
	uint8 id;
	uint32 flag = 0;
    DNC_GETASSET_RESP_T asset;
	
	CHECKPTR0(dncMsg_Rx);
	
	if((dncMsg_Rx->byRxValid==0) && (dncMsg_Rx->byFid == fid))
	{
		dncMsg_Rx->byRxValid = 1;
	}
	{
		memset((uint8*)&asset,0,sizeof(DNC_GETASSET_RESP_T));
		pItem = cJSON_GetObjectItem((cJSON *)hPayLoad,"nodeAddr");
		if(!cJSON_IsString(pItem))
			return;
		Str2Oct(pItem->valuestring,asset.addr,6);
		InvertBuf(6,asset.addr);
		pArry  = cJSON_GetObjectItem((cJSON *)hPayLoad,"info");
		if(!cJSON_IsArray(pArry))
			return;
		num = cJSON_GetArraySize(pArry);
		for (i=0;i<num;i++)
		{
			pItem = cJSON_GetArrayItem(pArry,i);
			if(!cJSON_IsObject(pItem))
				continue;
			pSubItem = cJSON_GetObjectItem(pItem,"id");
			if(cJSON_IsString(pSubItem))
			{
				id = (uint8)ASCII2INTEX(pSubItem->valuestring,strlen(pSubItem->valuestring));
				pSubItem = cJSON_GetObjectItem(pItem,"data");
				if(!cJSON_IsString(pSubItem))
					continue;
				flag |= (1<<id);
				switch(id)
				{
				case 0:
					asset.factory = (uint16)ASCII2INTEX(pSubItem->valuestring,strlen(pSubItem->valuestring));
					break;
				case 1:
					asset.module_soft_ver = (uint16)ASCII2INTEX(pSubItem->valuestring,strlen(pSubItem->valuestring));
					break;
				case 2:
					asset.bootversion = (uint8)ASCII2INTEX(pSubItem->valuestring,strlen(pSubItem->valuestring));
					break;
				case 5:
					asset.chipfactory = (uint16)ASCII2INTEX(pSubItem->valuestring,strlen(pSubItem->valuestring));
					break;
				case 6:
					asset.module_fireware_time = (uint32)ASCII2INTEX(pSubItem->valuestring,strlen(pSubItem->valuestring));
					break;
				case 8:
					Str2Oct(pSubItem->valuestring,asset.module_init_addr,6);
					break;
				case 9:
					asset.module_hard_ver = (uint16)ASCII2INTEX(pSubItem->valuestring,strlen(pSubItem->valuestring));
					break;
				case 10:
                    asset.module_hard_time = (uint32)ASCII2INTEX(pSubItem->valuestring,strlen(pSubItem->valuestring));
					break;
				case 11:
					asset.chip_soft_ver = (uint16)ASCII2INTEX(pSubItem->valuestring,strlen(pSubItem->valuestring));
					break;
				case 12:
					asset.chip_soft_time = (uint32)ASCII2INTEX(pSubItem->valuestring,strlen(pSubItem->valuestring));
					break;
				case 13:
					asset.chip_hard_ver = (uint16)ASCII2INTEX(pSubItem->valuestring,strlen(pSubItem->valuestring));
					break;
				case 14:
					asset.chip_hard_time = (uint32)ASCII2INTEX(pSubItem->valuestring,strlen(pSubItem->valuestring));
					break;
				case 15:
					asset.app_ver = (uint16)ASCII2INTEX(pSubItem->valuestring,strlen(pSubItem->valuestring));
					break;
				case 16:
					{
						uint32 len = strlen(pSubItem->valuestring)/2;
						if(len && (len <= 32))
						{
							Str2Oct(pSubItem->valuestring,(uint8 *)&asset.asset_no[32-len],len);
						}
					}
					break;
				}
			}
		}
		if(_fun_dnlink_cco_callball)
		{
			if(flag)
				_fun_dnlink_cco_callball((uint32)fid,flag,(HPARA)&asset);
		}
	}
}
///////////////////////////////////////////////////////////////
//	函 数 名 : _dnc_rx_ReportRedundant
//	函数功能 : 接收多余从节点信息
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2025年3月15日
//	返 回 值 : void
//	参数说明 : szfid 接口功能字段 hPayLoad 数据区
///////////////////////////////////////////////////////////////
static void _dnc_rx_ReportRedundant(uint8 fid,HPARA hPayLoad)
{
	cJSON *pData=NULL;
	cJSON *pItem=NULL;
	cJSON *pSubItem=NULL;
	DNC_IDARESULT_T Result;
	int i,num;

	pData = cJSON_GetObjectItem((cJSON *)hPayLoad,"data");
	if(!cJSON_IsArray(pData))
		return;
	num = cJSON_GetArraySize(pData);
	for (i=0;i<num;i++)
	{
		pItem = cJSON_GetArrayItem(pData,i);
		if(!cJSON_IsObject(pItem))
			continue;
		pSubItem = cJSON_GetObjectItem(pItem,"nodeAddr");
		if(cJSON_IsString(pSubItem))
			Str2Oct(pSubItem->valuestring,&Result.addr[0],6);
		pSubItem = cJSON_GetObjectItem(pItem,"mainAddr");
		if(cJSON_IsString(pSubItem))
			Str2Oct(pSubItem->valuestring,&Result.main_addr[0],6);
		pSubItem = cJSON_GetObjectItem(pItem,"result");
		if(cJSON_IsString(pSubItem))
			Result.result = atoi(pSubItem->valuestring);
		pSubItem = cJSON_GetObjectItem(pItem,"describe");
		if(cJSON_IsString(pSubItem))
		{
		}		
		if(_fun_dnlink_cco_callball)
			_fun_dnlink_cco_callball((uint32)fid,BIT1,(HPARA)&Result);
	}
}

static void _dnc_rx_ack(uint8 fid,HPARA hPayload)
{
	cJSON *pAck=NULL;
	
	CHECKPTR0(dncMsg_Rx);
	
	if((dncMsg_Rx->byRxValid==0) && (dncMsg_Rx->byFid == fid))
	{
		pAck = cJSON_GetObjectItem((cJSON *)hPayload,"ack");
		if(!cJSON_IsString(pAck))
			return;
		if(strcmp(pAck->valuestring,"true") == 0)
			dncMsg_Rx->byRxValid = 1;
		else
			dncMsg_Rx->byRxValid = 0;
	}
}

static void _dnc_rx_GetMinColl(uint8 fid,HPARA hPayLoad)
{
	cJSON *pData=NULL;
	
	CHECKPTR0(dncMsg_Rx);
	
	if((dncMsg_Rx->byRxValid==0) && (dncMsg_Rx->byFid == fid))
	{
		pData = cJSON_GetObjectItem((cJSON *)hPayLoad,"status");
		if(!cJSON_IsString(pData))
			return;
		dncMsg_Rx->byData[0] = (uint8)atoi(pData->valuestring);
		dncMsg_Rx->wDatalen  = 1;
		dncMsg_Rx->byRxValid = 1;
	}
}

static void _dnc_rx_GetClockSync(uint8 fid,HPARA hPayLoad)
{
	cJSON *pData=NULL;
	
	CHECKPTR0(dncMsg_Rx);
	
	if((dncMsg_Rx->byRxValid==0) && (dncMsg_Rx->byFid == fid))
	{
		pData = cJSON_GetObjectItem((cJSON *)hPayLoad,"clocksync");
		if(!cJSON_IsString(pData))
			return;
		dncMsg_Rx->byData[0] = (uint8)atoi(pData->valuestring);
		dncMsg_Rx->wDatalen  = 1;
		dncMsg_Rx->byRxValid = 1;
	}
}

static void _dnc_rx_GetRepInterv(uint8 fid,HPARA hPayLoad)
{
	cJSON *pData=NULL;
	
	CHECKPTR0(dncMsg_Rx);
	
	if((dncMsg_Rx->byRxValid==0) && (dncMsg_Rx->byFid == fid))
	{
		pData = cJSON_GetObjectItem((cJSON *)hPayLoad,"interval");
		if(!cJSON_IsString(pData))
			return;
		dncMsg_Rx->byData[0] = (uint8)atoi(pData->valuestring);
		dncMsg_Rx->wDatalen  = 1;
		dncMsg_Rx->byRxValid = 1;
	}
}

static void _dnc_rx_GetRepSwitch(uint8 fid,HPARA hPayLoad)
{
	cJSON *pData=NULL;
	
	CHECKPTR0(dncMsg_Rx);
	
	if((dncMsg_Rx->byRxValid==0) && (dncMsg_Rx->byFid == fid))
	{
		pData = cJSON_GetObjectItem((cJSON *)hPayLoad,"switch");
		if(!cJSON_IsString(pData))
			return;
		dncMsg_Rx->byData[0] = (uint8)atoi(pData->valuestring);
		dncMsg_Rx->wDatalen  = 1;
		dncMsg_Rx->byRxValid = 1;
	}
}

static uint8 _dnc_GetfidValue(char *szfid)
{
	uint8 i;

	for(i = 0; i < ArraySize(_dncFidRefer); i++)
	{
		if(strcmp(szfid, _dncFidRefer[i].name) == 0)
			return _dncFidRefer[i].id;
	}
	return 0;
}

static BOOL _dnc_GetfidName(uint8 fid,char *pName)
{
	uint8 i;

	for(i = 0; i < ArraySize(_dncFidRefer); i++)
	{
		if(_dncFidRefer[i].id == fid)
		{
			strncpy(pName,_dncFidRefer[i].name,strlen(_dncFidRefer[i].name));
			return TRUE;
		}
	}
	return FALSE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _dnc_rx_monitor
//	函数功能 : 本地通信S-dnlink服务接收处理函数
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2025年3月15日
//	返 回 值 : void
//	参数说明 : szfid 接口功能字段 hPayLoad 数据区
///////////////////////////////////////////////////////////////
static void _dnc_rx_monitor(char *szfid,HPARA hPayLoad)
{
    uint8 fid = _dnc_GetfidValue(szfid);

	switch(fid)
	{
	case DNC_FID_ACT_IDA:           _dnc_rx_ActIda(fid,hPayLoad);          break;
	case DNC_FID_GET_IDA_STA:       _dnc_rx_GetIdaState(fid,hPayLoad);     break;
	case DNC_FID_GET_IDA_RESULT:    _dnc_rx_GetIdaResult(fid,hPayLoad);    break;
    case DNC_FID_GET_IDA_UNRESULT:  _dnc_rx_GetIdaUnResult(fid,hPayLoad);  break;
	case DNC_FID_RPT_IDA_RES:       _dnc_rx_ReportIdaRes(fid,hPayLoad);    break;
	case DNC_FID_RPT_IDA_UNRES:     _dnc_rx_ReportIdaUnRes(fid,hPayLoad);  break;
	case DNC_FID_RPT_IDA_UN:        _dnc_rx_ReportIdaUn(fid,hPayLoad);     break;
	case DNC_FID_GET_NODELINE:      _dnc_rx_GetNodeLineInfo(fid,hPayLoad); break;
	case DNC_FID_GET_ALLNODELINE:   _dnc_rx_GetNodeLines(fid,hPayLoad);    break;
	case DNC_FID_GET_ASSET:         _dnc_rx_GetAssetsInfo(fid,hPayLoad);   break;
	case DNC_FID_RPT_REDUNDANT:     _dnc_rx_ReportRedundant(fid,hPayLoad); break;
	case DNC_FID_RPT_ALLNODELINE:   _dnc_rx_ReportNodeLines(fid,hPayLoad); break;
	case DNC_FID_GET_MINCOLL:       _dnc_rx_GetMinColl(fid,hPayLoad);      break;
	case DNC_FID_GET_CLOCKSYNC:     _dnc_rx_GetClockSync(fid,hPayLoad);    break;
	case DNC_FID_GET_REPINTERV:     _dnc_rx_GetRepInterv(fid,hPayLoad);    break;
	case DNC_FID_SET_REPINTERV:     _dnc_rx_ack(fid,hPayLoad);             break;
	case DNC_FID_GET_REPSWITCH:     _dnc_rx_GetRepSwitch(fid,hPayLoad);    break;
	case DNC_FID_SET_REPSWITCH:     _dnc_rx_ack(fid,hPayLoad);             break;
	}
}

static void dncMsg_CallBack(char *topic, void *payload, uint32 payloadlen)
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
	_dnc_rx_monitor(parse[4],pRoot);
_exit:
	if(parse)
	{
		if (mosquitto_sub_topic_tokens_free(&parse, funcNum) != (int)MOSQ_ERR_SUCCESS)
			Trace("Reversal free err");
	}
	if(pRoot)
		cJSON_Delete(pRoot);
}


static void _dnc_make_token(char *pData)
{
	sprintf(pData,"%d",_dnc_token_value++);
}

static HPARA _dnc_create_PayLoadHead(TDNCJsnHead *pHead)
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

static BOOL _dnc_make_PushTopic(uint8 fid,char *srcname,char *topic,uint8 topiclen)
{
	char fidName[50] = {0};

    if( _dnc_GetfidName(fid,fidName) )
	{
		snprintf(topic,topiclen,"/sys.dncomm/%s/S-dnlink/%s",srcname,fidName);
		return TRUE;
	}
	return FALSE;
}

static void _dnc_mqtt_PushMessage(TDNCJsnHead *pHead,cJSON *pRoot)
{
	char *p = NULL;
	char topic[128];

	p = cJSON_PrintUnformatted(pRoot);
	if(p)
	{
		if(_dnc_make_PushTopic(pHead->nfid,szAppName,topic,128))
		{
			mqtt_Publish(topic,(uint8 *)p,strlen(p));
			//			json_Trace(topic,p);
		}
		cJSON_free(p);
	}
}

static BOOL _dnc_req_Information(TDNCJsnHead *pHead,cJSON *pRoot,uint32 dwMaxDelay,uint8 *pReponseData,uint16 *pwLen)
{
	BOOL bRc=FALSE;

#define TIMER_LOOP	10

	CHECKPTR(dncMsg_Rx,FALSE);

	os_SEM_P(_PV_clldnlink);
	dncMsg_Rx->byRxValid	= 0;
	dncMsg_Rx->byFid = pHead->nfid;
	dncMsg_Rx->wDatalen = 0;
	memset(dncMsg_Rx->byData,0,sizeof(dncMsg_Rx->byData));
    _dnc_mqtt_PushMessage(pHead,pRoot);

	while (dwMaxDelay>TIMER_LOOP)
	{
		if(dncMsg_Rx->byRxValid == 1)
		{
			if(pReponseData)
			{
				if((*pwLen) < (uint16)dncMsg_Rx->wDatalen)
				{
					Trace("cll rx %d buffer not enough %d / %d !",pHead->nfid,(*pwLen),dncMsg_Rx->wDatalen);
				}
				else
					(*pwLen) = (uint16)dncMsg_Rx->wDatalen;
				memcpy(pReponseData,dncMsg_Rx->byData,(*pwLen));
			}
			bRc	= TRUE;
			break;
		}
		os_Sleep(TIMER_LOOP);
		dwMaxDelay -= TIMER_LOOP;
	}
	if(!bRc)
		*pwLen	= 0;
	os_SEM_V(_PV_clldnlink);
	return bRc;
}

BOOL clldnlink_ActIda(uint8 onoff,uint16 duration,uint8 *pOutData,uint16 wMaxLen)
{
	TDNCJsnHead jsnHead={0};
	cJSON *pRoot = NULL;
	uint16 len = wMaxLen;
	BOOL bRc = FALSE;

	jsnHead.nfid = DNC_FID_ACT_IDA;
	jsnHead.jsn_token.byType = 2;
	_dnc_make_token(jsnHead.jsn_token.szToken);

	pRoot = _dnc_create_PayLoadHead(&jsnHead);
	CHECKPTR(pRoot,FALSE);
	sprintf(jsnHead.jsn_buffer,"%d",onoff);
	cJSON_AddStringToObject(pRoot,"switch",jsnHead.jsn_buffer);
	sprintf(jsnHead.jsn_buffer,"%d",duration);
	cJSON_AddStringToObject(pRoot,"duration",jsnHead.jsn_buffer);
	cJSON_AddStringToObject(pRoot,"describe","");
    bRc = _dnc_req_Information(&jsnHead,pRoot,1000,pOutData,&len);
	cJSON_Delete(pRoot);
	return bRc;
}

static BOOL _dnc_get_GetAssetsInfo(TDNCJsnHead *pHead,uint8 *pOutData,uint16 wMaxLen)
{
	cJSON *pRoot = NULL;
	cJSON *pArry = NULL;
	uint16 len = wMaxLen;
	BOOL bRc = FALSE;
	uint8 i=0;
	char szid[5] = {0};

	pRoot = _dnc_create_PayLoadHead(pHead);
	CHECKPTR(pRoot,FALSE);
	cJSON_AddStringToObject(pRoot,"nodeAddr",pHead->jsn_NodeAddr);
	pArry = cJSON_CreateArray();
	CHECKGOTO(pArry,NULL,_exit);
	cJSON_AddItemToObject(pRoot,"info",pArry);
	for(i=0; i<sizeof(pHead->flags)*8; i++)
	{
		if(pHead->flags & (1<<i))
		{
			sprintf(szid,"%02x",i);
			cJSON_AddItemToArray(pArry,cJSON_CreateString(&szid[0]));
		}
	}
    bRc = _dnc_req_Information(pHead,pRoot,5000,pOutData,&len);
_exit:
	cJSON_Delete(pRoot);
	return bRc;
}

BOOL clldnlink_GetAsset(uint8 *pNodeAddr,uint32 flags,uint8 *pOutData,uint16 wMaxLen)
{//查询资产管理信息
	TDNCJsnHead jsnHead={0};
	BOOL bRc = FALSE;
	uint8 i;

	jsnHead.nfid = DNC_FID_GET_ASSET;
	jsnHead.jsn_token.byType = 2;
	_dnc_make_token(jsnHead.jsn_token.szToken);
	Oct2Str(pNodeAddr,6,jsnHead.jsn_NodeAddr,sizeof(jsnHead.jsn_NodeAddr));
    jsnHead.flags = flags;
	for(i = 0; i < 1; i++)
	{
		if( _dnc_get_GetAssetsInfo(&jsnHead,pOutData,wMaxLen) )
		{
			bRc = TRUE;
			break;
		}
	}
	return bRc;
}

BOOL clldnlink_SearchMeter(uint8 onoff,uint8 *pOutData,uint16 wMaxLen)
{
	TDNCJsnHead jsnHead={0};
	cJSON *pRoot = NULL;
	uint16 len = wMaxLen;
	BOOL bRc = FALSE;

	jsnHead.nfid = DNC_FID_SEARCH_METER;
	jsnHead.jsn_token.byType = 2;
	_dnc_make_token(jsnHead.jsn_token.szToken);

	pRoot = _dnc_create_PayLoadHead(&jsnHead);
	CHECKPTR(pRoot,FALSE);
	sprintf(jsnHead.jsn_buffer,"%d",onoff);
	cJSON_AddStringToObject(pRoot,"switch",jsnHead.jsn_buffer);
    bRc = _dnc_req_Information(&jsnHead,pRoot,1000,pOutData,&len);
	cJSON_Delete(pRoot);
	return bRc;
}

BOOL clldnlink_GetIdaResult(uint8 *pOutData,uint16 wMaxLen)
{//请求台区识别结果
	TDNCJsnHead jsnHead={0};
	cJSON *pRoot = NULL;
	uint16 len = wMaxLen;
	BOOL bRc = FALSE;

	jsnHead.nfid = DNC_FID_GET_IDA_RESULT;
	jsnHead.jsn_token.byType = 2;
	_dnc_make_token(jsnHead.jsn_token.szToken);

	pRoot = _dnc_create_PayLoadHead(&jsnHead);
	CHECKPTR(pRoot,FALSE);
    bRc = _dnc_req_Information(&jsnHead,pRoot,1000,pOutData,&len);
	cJSON_Delete(pRoot);
	return bRc;
}

BOOL clldnlink_GetIdaUnResult(uint8 *pOutData,uint16 wMaxLen)
{//请求非台区识别结果
	TDNCJsnHead jsnHead={0};
	cJSON *pRoot = NULL;
	uint16 len = wMaxLen;
	BOOL bRc = FALSE;

	jsnHead.nfid = DNC_FID_GET_IDA_UNRESULT;
	jsnHead.jsn_token.byType = 2;
	_dnc_make_token(jsnHead.jsn_token.szToken);

	pRoot = _dnc_create_PayLoadHead(&jsnHead);
	CHECKPTR(pRoot,FALSE);
    bRc = _dnc_req_Information(&jsnHead,pRoot,1000,pOutData,&len);
	cJSON_Delete(pRoot);
	return bRc;
}

BOOL clldnlink_GetIdaState(uint8 *pOutData,uint16 wMaxLen)
{//请求台区识别状态
	TDNCJsnHead jsnHead={0};
	cJSON *pRoot = NULL;
	uint16 len = wMaxLen;
	BOOL bRc = FALSE;
	
	jsnHead.nfid = DNC_FID_GET_IDA_STA;
	jsnHead.jsn_token.byType = 2;
	_dnc_make_token(jsnHead.jsn_token.szToken);
	
	pRoot = _dnc_create_PayLoadHead(&jsnHead);
	CHECKPTR(pRoot,FALSE);
    bRc = _dnc_req_Information(&jsnHead,pRoot,2000,pOutData,&len);
	cJSON_Delete(pRoot);
	return bRc;
}

BOOL clldnlink_RedundantNode(uint8 *pOutData,uint16 wMaxLen)
{
	TDNCJsnHead jsnHead={0};
	cJSON *pRoot = NULL;
	uint16 len = wMaxLen;
	BOOL bRc = FALSE;

	jsnHead.nfid = DNC_FID_REDUNDANT;
	jsnHead.jsn_token.byType = 2;
	_dnc_make_token(jsnHead.jsn_token.szToken);

	pRoot = _dnc_create_PayLoadHead(&jsnHead);
	CHECKPTR(pRoot,FALSE);
    bRc = _dnc_req_Information(&jsnHead,pRoot,1000,pOutData,&len);
	cJSON_Delete(pRoot);
	return bRc;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : _dnc_upd_FileUpdate
//	函数功能 : 文件升级
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2025年3月15日
//	返 回 值 : void
//	参数说明 :
///////////////////////////////////////////////////////////////
static BOOL _dnc_upd_FileUpdate(TDNCJsnHead *pHead,uint8 *pOutData,uint16 wMaxLen)
{
	cJSON *pRoot = NULL;
	uint16 len = wMaxLen;
	BOOL bRc = FALSE;

	pRoot = _dnc_create_PayLoadHead(pHead);
	CHECKPTR(pRoot,FALSE);
	cJSON_AddStringToObject(pRoot,"attr",pHead->jsn_attr);
	cJSON_AddStringToObject(pRoot,"id",pHead->jsn_id);
	cJSON_AddStringToObject(pRoot,"desAddr",pHead->jsn_NodeAddr);
	cJSON_AddStringToObject(pRoot,"filePath",pHead->jsn_path);
	cJSON_AddStringToObject(pRoot,"timeout",pHead->jsn_timeout);
	bRc = _dnc_req_Information(pHead,pRoot,1000,pOutData,&len);
    cJSON_Delete(pRoot);
	return bRc;
}

BOOL clldnlink_FileUpdate(DNC_FILEUPDATE_T *pFile,uint8 *pOutData,uint16 wMaxLen)
{
	TDNCJsnHead jsnHead={0};
	BOOL bRc = FALSE;
	uint8 i;

	jsnHead.nfid = DNC_FID_FILEUPDATE;
	jsnHead.jsn_token.byType = 2;
	_dnc_make_token(jsnHead.jsn_token.szToken);
	sprintf(jsnHead.jsn_attr,"%d",pFile->attr);
	sprintf(jsnHead.jsn_id,"%d",pFile->id);
	sprintf(jsnHead.jsn_timeout,"%d",pFile->timeout);
	Oct2Str(pFile->desAddr,6,jsnHead.jsn_NodeAddr,sizeof(jsnHead.jsn_NodeAddr));
	memcpy(jsnHead.jsn_path,pFile->szpath,strlen(pFile->szpath));
	for(i = 0; i < 1; i++)
	{
		if( _dnc_upd_FileUpdate(&jsnHead,pOutData,wMaxLen) )
		{
			bRc = TRUE;
			break;
		}
	}
	return bRc;
}

BOOL clldnlink_GetNodeLine(uint8 *pOutData,uint16 wMaxLen)
{
	TDNCJsnHead jsnHead={0};
	cJSON *pRoot = NULL;
	uint16 len = wMaxLen;
	BOOL bRc = FALSE;

	jsnHead.nfid = DNC_FID_GET_ALLNODELINE;
	jsnHead.jsn_token.byType = 2;
	_dnc_make_token(jsnHead.jsn_token.szToken);

	pRoot = _dnc_create_PayLoadHead(&jsnHead);
	CHECKPTR(pRoot,FALSE);
    bRc = _dnc_req_Information(&jsnHead,pRoot,1000,pOutData,&len);
	cJSON_Delete(pRoot);
	return bRc;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : clldnlink_GetMinColl
//	函数功能 : 查询是否支持分钟采集功能（广州使用）
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2025年11月25日
//	返 回 值 : void
//	参数说明 :
///////////////////////////////////////////////////////////////
BOOL clldnlink_GetMinColl(uint8 *pOutData,uint16 wMaxLen)
{
	TDNCJsnHead jsnHead={0};
	cJSON *pRoot = NULL;
	uint16 len = wMaxLen;
	BOOL bRc = FALSE;
	
	jsnHead.nfid = DNC_FID_GET_MINCOLL;
	jsnHead.jsn_token.byType = 2;
	_dnc_make_token(jsnHead.jsn_token.szToken);
	
	pRoot = _dnc_create_PayLoadHead(&jsnHead);
	CHECKPTR(pRoot,FALSE);
    bRc = _dnc_req_Information(&jsnHead,pRoot,1000,pOutData,&len);
	cJSON_Delete(pRoot);
	return bRc;
}

BOOL clldnlink_GetRepInterv(uint8 *pOutData,uint16 wMaxLen)
{//查询上报间隔
	TDNCJsnHead jsnHead={0};
	cJSON *pRoot = NULL;
	uint16 len = wMaxLen;
	BOOL bRc = FALSE;
	
	jsnHead.nfid = DNC_FID_GET_REPINTERV;
	jsnHead.jsn_token.byType = 2;
	_dnc_make_token(jsnHead.jsn_token.szToken);
	
	pRoot = _dnc_create_PayLoadHead(&jsnHead);
	CHECKPTR(pRoot,FALSE);
    bRc = _dnc_req_Information(&jsnHead,pRoot,1000,pOutData,&len);
	cJSON_Delete(pRoot);
	return bRc;
}

BOOL clldnlink_SetRepInterv(uint8 interv,uint8 *pOutData,uint16 wMaxLen)
{//设置上报间隔
	TDNCJsnHead jsnHead={0};
	cJSON *pRoot = NULL;
	uint16 len = wMaxLen;
	BOOL bRc = FALSE;
	
	jsnHead.nfid = DNC_FID_SET_REPINTERV;
	jsnHead.jsn_token.byType = 2;
	_dnc_make_token(jsnHead.jsn_token.szToken);
	
	pRoot = _dnc_create_PayLoadHead(&jsnHead);
	CHECKPTR(pRoot,FALSE);
	sprintf(jsnHead.jsn_buffer,"%d",interv);
	cJSON_AddStringToObject(pRoot,"interval",jsnHead.jsn_buffer);
    bRc = _dnc_req_Information(&jsnHead,pRoot,1000,pOutData,&len);
	cJSON_Delete(pRoot);
	return bRc;
}

BOOL clldnlink_GetRepSwitch(uint8 *pOutData,uint16 wMaxLen)
{//查询上报开关
	TDNCJsnHead jsnHead={0};
	cJSON *pRoot = NULL;
	uint16 len = wMaxLen;
	BOOL bRc = FALSE;
	
	jsnHead.nfid = DNC_FID_GET_REPSWITCH;
	jsnHead.jsn_token.byType = 2;
	_dnc_make_token(jsnHead.jsn_token.szToken);
	
	pRoot = _dnc_create_PayLoadHead(&jsnHead);
	CHECKPTR(pRoot,FALSE);
    bRc = _dnc_req_Information(&jsnHead,pRoot,1000,pOutData,&len);
	cJSON_Delete(pRoot);
	return bRc;
}

BOOL clldnlink_SetRepSwitch(uint8 onoff,uint8 *pOutData,uint16 wMaxLen)
{//设置上报开关
	TDNCJsnHead jsnHead={0};
	cJSON *pRoot = NULL;
	uint16 len = wMaxLen;
	BOOL bRc = FALSE;
	
	jsnHead.nfid = DNC_FID_SET_REPSWITCH;
	jsnHead.jsn_token.byType = 2;
	_dnc_make_token(jsnHead.jsn_token.szToken);
	
	pRoot = _dnc_create_PayLoadHead(&jsnHead);
	CHECKPTR(pRoot,FALSE);
	sprintf(jsnHead.jsn_buffer,"%d",onoff);
	cJSON_AddStringToObject(pRoot,"switch",jsnHead.jsn_buffer);
    bRc = _dnc_req_Information(&jsnHead,pRoot,1000,pOutData,&len);
	cJSON_Delete(pRoot);
	return bRc;
}

BOOL clldnlink_GetClockSync(uint8 *pOutData,uint16 wMaxLen)
{//查询万年历时钟同步状态
	TDNCJsnHead jsnHead={0};
	cJSON *pRoot = NULL;
	uint16 len = wMaxLen;
	BOOL bRc = FALSE;
	
	jsnHead.nfid = DNC_FID_GET_CLOCKSYNC;
	jsnHead.jsn_token.byType = 2;
	_dnc_make_token(jsnHead.jsn_token.szToken);
	
	pRoot = _dnc_create_PayLoadHead(&jsnHead);
	CHECKPTR(pRoot,FALSE);
    bRc = _dnc_req_Information(&jsnHead,pRoot,1000,pOutData,&len);
	cJSON_Delete(pRoot);
	return bRc;
}

void clldnlink_register_callbackfun(FV_DDH fRec)
{//注册CCO深化应用接口回调函数
	_fun_dnlink_cco_callball = fRec;
}

void cllDnlink_ManagerInit(char *szName)
{
	uint32 len= strlen(szName)+1;
	char topic[128]={0};

	_PV_clldnlink = os_SEMInit();
	szAppName	= MemAlloc(len);
	memcpy(szAppName,szName,len-1);
	dncMsg_Rx = MemAlloc(sizeof(TDNCMsgResult));
	//2、订阅初始化
	sprintf(topic, "/%s/sys.dncomm/S-dnlink/+",szAppName);
	mqttSubscribe(topic,(FV_HHD)dncMsg_CallBack,0xFFFFFFFF);

}

