///////////////////////////////////////////////////////////////
//	文 件 名 : Sdistributor.c
//	文件功能 : 报文分发S-distributor服务接口实现
//	作    者 : WANG.KC
//	创建时间 : 2024年8月1日
//	项目名称 : Apps
//	操作系统 :
//	备    注 : 使用功能前先调用distributor_ManagerInit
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
#include "Sdistributor.h"

typedef struct _TJsnResult{
	uint8	byRxValid;
	uint8   byFid;
	uint16  wDatalen;
	uint8	byData[MAX_LEN_PAYLOAD];
}TJsnResult;
static FB_DH _fun_dist_callball = NULL;
static HPARA _PV_Distributor_pub=NULL;
static HPARA _PV_Distributor_Ptr=NULL;
static TJsnResult *serialMsg_Rx=NULL;

//数据上报控制
#define MAX_DISTRX_NUM         32

typedef struct _TDistJsnHead{
	uint8   nfid;
	uint32  jsn_crc;
	TToken  jsn_token;
    char    jsn_channel[6];
	char 	jsn_ack[10];
	char    jsn_encrypt[10];
	char    jsn_timeout[6];
	char    jsn_errmsg[20];
	uint8   jsn_used;
	uint8   *jsn_frame;
}TDistJsnHead;

typedef struct _TDistJsnHeadList{
	uint8  w_ptr;
	TDistJsnHead Heads[MAX_DISTRX_NUM];
}TDistJsnHeadList;

typedef struct _TDistJsnHeadCtrl{
    char szUserApp[100];
	TDistJsnHeadList  jsnList[MAX_SERIAL_NUM+1];
}TDistJsnHeadCtrl;

typedef struct _TDistRxDataCtrl {
	TDistributorData dataArry[MAX_DISTRX_NUM];
	uint8 r_pos[MAX_SERIAL_NUM+1];
	uint8 w_pos;
}TDistRxDataCtrl;

static TDistRxDataCtrl *gpDistRxDataCtrl = NULL;
static TDistJsnHeadCtrl *gpDistJsnHeadCtrl = NULL;
static uint16 _distributor_token_value = 0;

static TFIDRefer _distFidRefer[] =
{
    {DIST_FID_ONLINE,      "F-Online"},
	{DIST_FID_REGIST,      "F-Regist"},
	{DIST_FID_CALLDATA,    "F-CallData/csg13"},
	{DIST_FID_REPORT,      "F-Report/csg13"},
	{DIST_FID_GET_STA,     "F-GetState"},
	{DIST_FID_RPT_STACHG,  "F-ReportStateChg"},
	{DIST_FID_ASK_SETSTA,  "F-AskSetState"},
	{DIST_FID_GET_DETAILS, "F-GetStateDetails"},
	{DIST_FID_GET_VER,     "F-GetVersion"},
};

// 程序使用的端口与报文分发使用的端口对应表
typedef struct _PORT2PORT {
	uint32  distport;
	uint32  sysport;
}PORT2PORT_T;

PORT2PORT_T _PortMAP[MAX_SERIAL_NUM] =
{
	{MDW2(PORT_SERIAL,MW('U',1)), MDW2(PORT_SERIAL,MW(0,3))},   //PORT_RS3_NO
	{MDW2(PORT_SERIAL,MW('U',2)), MDW2(PORT_SERIAL,MW(0,9))},   //PORT_BT1_NO
	{MDW2(PORT_SERIAL,MW('U',3)), MDW2(PORT_SERIAL,MW(0,10))},  //PORT_BT2_NO
	{MDW2(PORT_SERIAL,MW('N',1)), MDW2(PORT_SERIAL,MW(0,11))},  //PORT_N01_NO
    {MDW2(PORT_SERIAL,MW('N',2)), MDW2(PORT_SERIAL,MW(0,12))},  //PORT_N02_NO
//	{MDW2(PORT_SERIAL,MW('S',1)), MDW2(PORT_SERIAL,MW(0,0))},
};

///////////////////////////////////////////////////////////////
//	函 数 名 : _channel2PortID
//	函数功能 : 根据channel信息转成报文分发使用的端口标识
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月1日
//	返 回 值 : 端口标识
//	参数说明 : pChannel-通道
///////////////////////////////////////////////////////////////
static uint32 _channel2PortID(char* pChannel)
{
	uint8 chlType,chlNumer;

	if(strlen(pChannel) < 3)
		return 0;
    chlType = pChannel[0];
	chlNumer= ASCII2INT(&pChannel[1],2);
	return ( MDW2(PORT_SERIAL, MW(chlType, chlNumer)) );
}

static uint8 _PortID2Idx(uint32 dwID)
{
	uint32 i;

	for(i=0; i<MAX_SERIAL_NUM; i++)
	{
		if(_PortMAP[i].distport == dwID)
			return i;
	}
	Trace("PortOAD0x[%x] to idx Error!!!",dwID);
	return 0;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _sysPort2DistPort
//	函数功能 : 报文分发使用的端口与系统端口转换
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月1日
//	返 回 值 : 端口标识
//	参数说明 :
///////////////////////////////////////////////////////////////
static uint32 _sysPort2DistPort(uint32 dwID,TRANS_DIR td)
{
	uint32 i;

	if(td == TD12)
	{
		for(i=0; i<MAX_SERIAL_NUM; i++)
		{
			if(_PortMAP[i].sysport == dwID)
			{
				return _PortMAP[i].distport;
			}
		}
	}
	else
	{
		for(i=0; i<MAX_SERIAL_NUM; i++)
		{
			if(_PortMAP[i].distport == dwID)
			{
				return _PortMAP[i].sysport;
			}
		}
	}
	return 0;
}

uint32 channel2SysPortID(char* pChannel)
{//根据channel信息获取系统端口标识
	uint32 id = _channel2PortID(pChannel);
    return _sysPort2DistPort(id,TD21);
}

static void _dist_make_token(char *pData)
{
	sprintf(pData,"%d",_distributor_token_value++);
}

static void _dist_add_JsonHead(TDistJsnHead *pHead)
{
	uint8 idx = _PortID2Idx( _channel2PortID(pHead->jsn_channel) );
    uint8 wptr;

    if(NULL != gpDistJsnHeadCtrl)
	{
		os_SEM_P(_PV_Distributor_Ptr);
		wptr = gpDistJsnHeadCtrl->jsnList[idx].w_ptr%MAX_DISTRX_NUM;
		memcpy(&gpDistJsnHeadCtrl->jsnList[idx].Heads[wptr],pHead,sizeof(TDistJsnHead));
		gpDistJsnHeadCtrl->jsnList[idx].w_ptr++;
		os_SEM_V(_PV_Distributor_Ptr);
	}
}

static BOOL _dist_get_JsonHead(uint32 dwPortID, uint8 fid,uint8 framing, uint32 dataCrc,uint8 encrypt,TDistJsnHead *pHead)
{
    uint8 idx = _PortID2Idx( _sysPort2DistPort(dwPortID,TD12) );
	uint8 j,k;
	uint8 start,latest=0xFF;

	if(NULL != gpDistJsnHeadCtrl)
	{
		os_SEM_P(_PV_Distributor_Ptr);
		start = (uint8)(gpDistJsnHeadCtrl->jsnList[idx].w_ptr-1);
		for(j = 0; j < MAX_DISTRX_NUM; j++)
		{
			k = (uint8)(start+j)%MAX_DISTRX_NUM;
			if((gpDistJsnHeadCtrl->jsnList[idx].Heads[k].nfid == fid)
				&& (gpDistJsnHeadCtrl->jsnList[idx].Heads[k].jsn_crc == dataCrc))
			{
                if(gpDistJsnHeadCtrl->jsnList[idx].Heads[k].jsn_used == 0)
				{
					memcpy(pHead,&gpDistJsnHeadCtrl->jsnList[idx].Heads[k],sizeof(TDistJsnHead));
					if(framing==0)
						gpDistJsnHeadCtrl->jsnList[idx].Heads[k].jsn_used = 1;
					if (encrypt==0)
						memcpy(pHead->jsn_encrypt,"false",sizeof(pHead->jsn_encrypt));
					os_SEM_V(_PV_Distributor_Ptr);
					return TRUE;
				}
				latest = k;
			}
		}
		if(latest < MAX_DISTRX_NUM)
		{
			memcpy(pHead,&gpDistJsnHeadCtrl->jsnList[idx].Heads[latest],sizeof(TDistJsnHead));
			os_SEM_V(_PV_Distributor_Ptr);
			return TRUE;
		}
		os_SEM_V(_PV_Distributor_Ptr);
	}
    return FALSE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _dist_GetfidValue
//	函数功能 : 根据报文分发服务名称返回服务id
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月1日
//	返 回 值 : 服务id
//	参数说明 : szfid-服务功能名称
///////////////////////////////////////////////////////////////
static uint8 _dist_GetfidValue(char *szfid)
{
	uint8 i;

	for(i = 0; i < ArraySize(_distFidRefer); i++)
	{
		if(strcmp(szfid, _distFidRefer[i].name) == 0)
			return _distFidRefer[i].id;
		if(strstr(_distFidRefer[i].name,szfid))
			return _distFidRefer[i].id;
	}
	return 0;
}

static BOOL _dist_GetfidName(uint8 fid,char *pName)
{
	uint8 i;

	for(i = 0; i < ArraySize(_distFidRefer); i++)
	{
		if(_distFidRefer[i].id == fid)
		{
			strncpy(pName,_distFidRefer[i].name,strlen(_distFidRefer[i].name));
			return TRUE;
		}
	}
	return FALSE;
}

static void _dist_rx_Online(HPARA hPayLoad)
{

}

static void _dist_rx_Regist(uint8 fid,HPARA hPayLoad)
{

}

static void _dist_rx_GetVersion(uint8 fid,HPARA hPayLoad)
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
	if(serialMsg_Rx)
	{
		if((serialMsg_Rx->byRxValid==0) && (serialMsg_Rx->byFid == fid))
		{
			serialMsg_Rx->byData[len++] = dt_octet_str;
			len += set_data_buffer(&serialMsg_Rx->byData[len],(uint8*)pItem->valuestring,strlen(pItem->valuestring));

			serialMsg_Rx->wDatalen  = len;
			serialMsg_Rx->byRxValid = 1;
		}
	}
}

static uint32 _rx_calldata_csg13_frame(char* pChannel, char* pData)
{
	TDistRxDataCtrl *pRxDataCtrl = gpDistRxDataCtrl;
	TDistributorData *pDist;
	uint32 dwPortID,fmLen=0;
	uint32 fmCRC = 0;
	uint32 i=0,offset=0;

	if(NULL != pRxDataCtrl)
	{
		dwPortID = _channel2PortID((char*)pChannel);
		pDist = &pRxDataCtrl->dataArry[pRxDataCtrl->w_pos%MAX_DISTRX_NUM];
		pDist->byChlType = LHBYTE(dwPortID);
		pDist->byChlNumer= LLBYTE(dwPortID);
		fmLen = Str2Oct(pData,pDist->Data,sizeof(pDist->Data));
		if(fmLen)
		{
			pDist->dwLength	= fmLen;
			pRxDataCtrl->w_pos++;
			if(fmLen > 12)
			{
				for(i=0;i<12;i++)
				{
					if((pDist->Data[i]==0x68) && (pDist->Data[i+1]==pDist->Data[i+3]))
					{
						offset = i;
						break;
					}
				}
			}
			fmCRC = CRC32(&pDist->Data[i],(uint32)(fmLen-offset));
		}
	}
	return fmCRC;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : _dist_rx_CallData
//	函数功能 : 解析主站召测数据，并暂存关联信息
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月1日
//	返 回 值 : void
//	参数说明 : fid 接口功能id hPayLoad 数据区
///////////////////////////////////////////////////////////////
static void _dist_rx_CallData(uint8 fid,HPARA hPayLoad)
{
cJSON *pBody=NULL;
cJSON *pItem=NULL;
cJSON *pChannel=NULL;
TDistJsnHead jsnHead={0};

    pItem = cJSON_GetObjectItem((cJSON *)hPayLoad,"token");
	cJson_get_token(pItem,&jsnHead.jsn_token);
	pBody = cJSON_GetObjectItem((cJSON *)hPayLoad,"data");
	if(!cJSON_IsObject(pBody))
		return;
    pChannel  = cJSON_GetObjectItem(pBody,"channel");
	if(!cJSON_IsString(pChannel))
		return;
	pItem = cJSON_GetObjectItem(pBody,"encrypt");
	if(!cJSON_IsString(pItem))
		return;
    memcpy(jsnHead.jsn_channel,pChannel->valuestring,min(strlen(pChannel->valuestring),sizeof(jsnHead.jsn_channel)));
	memcpy(jsnHead.jsn_encrypt,pItem->valuestring,min(strlen(pItem->valuestring),sizeof(jsnHead.jsn_encrypt)));
	pItem = cJSON_GetObjectItem(pBody,"frame");
	if(cJSON_IsString(pItem))
	{
		jsnHead.nfid    = fid;
		jsnHead.jsn_used= 0;
		jsnHead.jsn_crc = _rx_calldata_csg13_frame(pChannel->valuestring,pItem->valuestring);
		_dist_add_JsonHead(&jsnHead);
	}
}

static void _dist_rx_Report(uint8 fid,HPARA hPayLoad)
{
	cJSON *pBody=NULL;
	cJSON *pItem=NULL;
	cJSON *pChannel=NULL;
	TDistJsnHead jsnHead={0};

	pBody = cJSON_GetObjectItem((cJSON *)hPayLoad,"data");
	if(!cJSON_IsObject(pBody))
		return;
    pChannel  = cJSON_GetObjectItem(pBody,"channel");
	if(!cJSON_IsString(pChannel))
		return;
    memcpy(jsnHead.jsn_channel,pChannel->valuestring,min(strlen(pChannel->valuestring),sizeof(jsnHead.jsn_channel)));
	pItem = cJSON_GetObjectItem(pBody,"frame");
	if(cJSON_IsString(pItem))
	{
		jsnHead.nfid    = fid;
		jsnHead.jsn_used= 0;
		jsnHead.jsn_crc = _rx_calldata_csg13_frame(pChannel->valuestring,pItem->valuestring);
		_dist_add_JsonHead(&jsnHead);
	}
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _dist_rx_GetState
//	函数功能 : 连接状态返回数据解析
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月1日
//	返 回 值 : void
//	参数说明 : fid 接口功能id hPayLoad 数据区
///////////////////////////////////////////////////////////////
static void _dist_rx_GetState(uint8 fid,HPARA hPayLoad)
{
	cJSON *pData=NULL;
	cJSON *pArry=NULL;
	cJSON *pItem=NULL;
	cJSON *pSubItem=NULL;
	int i,num;

	CHECKPTR0(serialMsg_Rx);

	if((serialMsg_Rx->byRxValid==0) && (serialMsg_Rx->byFid == fid))
	{
		DIST_GETSTATE_RESP_T *presp = (DIST_GETSTATE_RESP_T *)serialMsg_Rx->byData;

		pData = cJSON_GetObjectItem((cJSON *)hPayLoad,"data");
		if(!cJSON_IsObject(pData))
			return;
		pArry  = cJSON_GetObjectItem(pData,"list");
		if(!cJSON_IsArray(pArry))
			return;
		presp->portnum = 0;
		num = cJSON_GetArraySize(pArry);
		for (i=0;(i<num)&&(i<MAX_SERIAL_NUM);i++)
		{
			pItem = cJSON_GetArrayItem(pArry,i);
			if(!cJSON_IsObject(pItem))
				continue;
			pSubItem = cJSON_GetObjectItem(pItem,"channel");
			if(!cJSON_IsString(pSubItem))
				continue;
			presp->infolist[presp->portnum].portid = channel2SysPortID(pSubItem->valuestring);
			//pSubItem = cJSON_GetObjectItem(pItem,"protocol");
			pSubItem = cJSON_GetObjectItem(pItem,"state");
			if(cJSON_IsString(pSubItem))
			{
				if(strcmp(pSubItem->valuestring,"ready") == 0)
					presp->infolist[presp->portnum].state = e_dist_chl_ready;
				else if(strcmp(pSubItem->valuestring,"online") == 0)
					presp->infolist[presp->portnum].state = e_dist_chl_online;
				else
					presp->infolist[presp->portnum].state = e_dist_chl_offline;
			}
			pSubItem = cJSON_GetObjectItem(pItem,"encrypt");
			if(cJSON_IsString(pSubItem))
				presp->infolist[presp->portnum].encrypt = (strcmp(pSubItem->valuestring,"true")==0)?1:0;
			else//量测无此字段
				presp->infolist[presp->portnum].encrypt = 0xFF;
			pSubItem  = cJSON_GetObjectItem(pItem,"mode");
			if(cJSON_IsString(pSubItem))
			{
				if(strcmp(pSubItem->valuestring,"client") == 0)
					presp->infolist[presp->portnum].mode = e_dist_mode_client;
				else if(strcmp(pSubItem->valuestring,"server") == 0)
					presp->infolist[presp->portnum].mode = e_dist_mode_server;
				else
					presp->infolist[presp->portnum].mode = e_dist_mode_serial;
			}
			presp->portnum++;
		}
		serialMsg_Rx->wDatalen  = sizeof(DIST_GETSTATE_RESP_T);
		serialMsg_Rx->byRxValid = 1;
	}
}

static void _dist_rx_ReportStateChg(uint8 fid,HPARA hPayLoad)
{
	cJSON *pData=NULL;
	cJSON *pArry=NULL;
	cJSON *pItem=NULL;
	cJSON *pChan,*pSta,*pEn,*pMode;
	int i,num;
	DIST_GETSTATE_RESP_T resp;

	pData = cJSON_GetObjectItem((cJSON *)hPayLoad,"data");
	if(!cJSON_IsObject(pData))
		return;
    pArry  = cJSON_GetObjectItem(pData,"list");
	if(!cJSON_IsArray(pArry))
		return;
	resp.portnum = 0;
	num = cJSON_GetArraySize(pArry);
	for (i=0;i<num;i++)
	{
		pItem = cJSON_GetArrayItem(pArry,i);
		if(!cJSON_IsObject(pItem))
			continue;
		pChan = cJSON_GetObjectItem(pItem,"channel");
		pSta = cJSON_GetObjectItem(pItem,"state");
		pEn = cJSON_GetObjectItem(pItem,"encrypt");
		pMode = cJSON_GetObjectItem(pItem,"mode");

		if(cJSON_IsString(pChan)
			&& cJSON_IsString(pSta)
			&& cJSON_IsString(pMode))
		{
			resp.infolist[resp.portnum].portid = channel2SysPortID(pChan->valuestring);

			if(strcmp(pSta->valuestring,"ready") == 0)
				resp.infolist[resp.portnum].state = e_dist_chl_ready;
			else if(strcmp(pSta->valuestring,"online") == 0)
				resp.infolist[resp.portnum].state = e_dist_chl_online;
			else
				resp.infolist[resp.portnum].state = e_dist_chl_offline;
			
			if(cJSON_IsString(pEn))
				resp.infolist[resp.portnum].encrypt = (strcmp(pEn->valuestring,"true")==0)?1:0;
			else
				resp.infolist[resp.portnum].encrypt = 0xFF;

			if(strcmp(pMode->valuestring,"client") == 0)
				resp.infolist[resp.portnum].mode = e_dist_mode_client;
			else if(strcmp(pMode->valuestring,"server") == 0)
				resp.infolist[resp.portnum].mode = e_dist_mode_server;
			else
				resp.infolist[resp.portnum].mode = e_dist_mode_serial;

			resp.portnum++;
		}
	}
	if(resp.portnum)
	{
		if(_fun_dist_callball)
			_fun_dist_callball((uint32)fid,(HPARA)&resp);
	}
}

static void _dist_rx_AskSetState(uint8 fid,HPARA hPayLoad)
{
	cJSON *pItem=NULL;

	CHECKPTR0(serialMsg_Rx);

	if((serialMsg_Rx->byRxValid==0) && (serialMsg_Rx->byFid == fid))
	{
		pItem  = cJSON_GetObjectItem((cJSON *)hPayLoad,"ack");
		if(!cJSON_IsString(pItem))
			return;
		if(strcmp(pItem->valuestring,"true") != 0)
		{
			serialMsg_Rx->byRxValid = 2;
			return;
		}
		serialMsg_Rx->byRxValid = 1;
	}
}
///////////////////////////////////////////////////////////////
//	函 数 名 : _dist_rx_GetStaDetails
//	函数功能 : 详细信息返回数据解析
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月1日
//	返 回 值 : void
//	参数说明 : fid 接口功能id hPayLoad 数据区
///////////////////////////////////////////////////////////////
static void _dist_rx_GetStaDetails(uint8 fid,HPARA hPayLoad)
{
	cJSON *pData=NULL;
	cJSON *pItem=NULL;
	cJSON *pSubItem=NULL;
	TTime ttime;

	CHECKPTR0(serialMsg_Rx);

	if((serialMsg_Rx->byRxValid==0) && (serialMsg_Rx->byFid == fid))
	{
		DIST_STATEDETAILS_RESP_T *presp = (DIST_STATEDETAILS_RESP_T *)serialMsg_Rx->byData;

		pItem = cJSON_GetObjectItem((cJSON *)hPayLoad,"errmsg");
		if(!cJSON_IsString(pItem))
			return;
		if(strcmp(pItem->valuestring,"ok") != 0)
		{
			serialMsg_Rx->byRxValid = 2;
			return;
		}
		pData = cJSON_GetObjectItem((cJSON *)hPayLoad,"data");
		if(!cJSON_IsObject(pData))
			return;
		pItem  = cJSON_GetObjectItem(pData,"channel");
		if(!cJSON_IsString(pItem))
			return;
		presp->portid = channel2SysPortID(pItem->valuestring);
		pItem  = cJSON_GetObjectItem(pData,"state");
		if(cJSON_IsString(pItem))
		{
			if(strcmp(pItem->valuestring,"ready") == 0)
				presp->state = e_dist_chl_ready;
			else if(strcmp(pItem->valuestring,"online") == 0)
				presp->state = e_dist_chl_online;
			else
				presp->state = e_dist_chl_offline;
		}
        pItem  = cJSON_GetObjectItem(pData,"encrypt");
		if(cJSON_IsString(pItem))
			presp->encrypt = (strcmp(pItem->valuestring,"true")==0)?1:0;
		pItem  = cJSON_GetObjectItem(pData,"mode");
		if(cJSON_IsString(pItem))
		{
			if(strcmp(pItem->valuestring,"client") == 0)
				presp->workmode = e_dist_mode_client;
			else if(strcmp(pItem->valuestring,"server") == 0)
				presp->workmode = e_dist_mode_server;
			else
				presp->workmode = e_dist_mode_serial;
		}
		pItem  = cJSON_GetObjectItem(pData,"lastCommTime");
		if(cJSON_IsString(pItem))
		{
			cJson_get_time(pItem->valuestring,&ttime);
			presp->lastcommtime = Time2Sec(&ttime);
		}

		pItem  = cJSON_GetObjectItem(pData,"sockInfo");
		if(!cJSON_IsObject(pItem))
			return;
		pSubItem = cJSON_GetObjectItem(pItem,"name");
		if(cJSON_IsString(pSubItem))
			memcpy(presp->sock_name,pSubItem->valuestring,min(strlen(pSubItem->valuestring),sizeof(presp->sock_name)-1));
        pSubItem = cJSON_GetObjectItem(pItem,"type");
		if(cJSON_IsString(pSubItem))
		{
			if(strcmp(pSubItem->valuestring,"wired") == 0)
				presp->sock_type = e_dist_type_wired;
			else if(strcmp(pSubItem->valuestring,"wireless") == 0)
				presp->sock_type = e_dist_type_wireless;
			else
				presp->sock_type = e_dist_type_null;
		}
		pSubItem = cJSON_GetObjectItem(pItem,"ip");
		if(cJSON_IsString(pSubItem))
			cJson_get_ip(pSubItem->valuestring,&presp->sock_ip);
		pSubItem = cJSON_GetObjectItem(pItem,"port");
		if(cJSON_IsString(pSubItem))
			presp->sock_port = (uint16)atoi(pSubItem->valuestring);
		pSubItem = cJSON_GetObjectItem(pItem,"netmask");
		if(cJSON_IsString(pSubItem))
			cJson_get_ip(pSubItem->valuestring,&presp->sock_netmask);
		pSubItem = cJSON_GetObjectItem(pItem,"gateway");
		if(cJSON_IsString(pSubItem))
			cJson_get_ip(pSubItem->valuestring,&presp->sock_gateway);

		pItem  = cJSON_GetObjectItem(pData,"peerInfo");
		if(!cJSON_IsObject(pItem))
			return;
        pSubItem = cJSON_GetObjectItem(pItem,"ip");
		if(cJSON_IsString(pSubItem))
			cJson_get_ip(pSubItem->valuestring,&presp->peer_ip);
		pSubItem = cJSON_GetObjectItem(pItem,"port");
		if(cJSON_IsString(pSubItem))
			presp->peer_port = (uint16)atoi(pSubItem->valuestring);

        pItem = cJSON_GetObjectItem(pData,"serialInfo");
		if(cJSON_IsString(pItem))
			memcpy(presp->serialInfo,pItem->valuestring,min(strlen(pItem->valuestring),sizeof(presp->serialInfo)-1));

		pItem  = cJSON_GetObjectItem(pData,"wiredHardWare");
		if(!cJSON_IsObject(pItem))
			return;
		pSubItem = cJSON_GetObjectItem(pItem,"cableState");
		if(cJSON_IsString(pSubItem))
			presp->wired_cable = (strcmp(pSubItem->valuestring,"inserted")==0)?e_dist_cable_inserted:e_dist_cable_removed;
        pSubItem = cJSON_GetObjectItem(pItem,"dhcpState");
		if(cJSON_IsString(pSubItem))
			presp->wired_dhcp = (strcmp(pSubItem->valuestring,"static")==0)?e_dist_ip_static:e_dist_ip_dhcp;
        pSubItem = cJSON_GetObjectItem(pItem,"macAddr");
		if(cJSON_IsString(pSubItem))
			memcpy(presp->wired_macAddr,pSubItem->valuestring,min(strlen(pSubItem->valuestring),sizeof(presp->wired_macAddr)-1));

		pItem  = cJSON_GetObjectItem(pData,"wirelessHardWare");
		if(!cJSON_IsObject(pItem))
			return;
		pSubItem = cJSON_GetObjectItem(pItem,"simCard");
		if(cJSON_IsString(pSubItem))
			presp->wireless_simcard = (strcmp(pSubItem->valuestring,"inserted")==0)?e_dist_cable_inserted:e_dist_cable_removed;
        pSubItem = cJSON_GetObjectItem(pItem,"iccid");
		if(cJSON_IsString(pSubItem))
			memcpy(presp->wireless_iccid,pSubItem->valuestring,min(strlen(pSubItem->valuestring),sizeof(presp->wireless_iccid)-1));
		pSubItem = cJSON_GetObjectItem(pItem,"imei");
		if(cJSON_IsString(pSubItem))
			memcpy(presp->wireless_imei,pSubItem->valuestring,min(strlen(pSubItem->valuestring),sizeof(presp->wireless_imei)-1));
		pSubItem = cJSON_GetObjectItem(pItem,"imsi");
		if(cJSON_IsString(pSubItem))
			memcpy(presp->wireless_imsi,pSubItem->valuestring,min(strlen(pSubItem->valuestring),sizeof(presp->wireless_imsi)-1));
		pSubItem = cJSON_GetObjectItem(pItem,"phoneNum");
		if(cJSON_IsString(pSubItem))
			memcpy(presp->wireless_phone,pSubItem->valuestring,min(strlen(pSubItem->valuestring),sizeof(presp->wireless_phone)-1));
		pSubItem = cJSON_GetObjectItem(pItem,"moduleVer");
		if(cJSON_IsString(pSubItem))
			memcpy(presp->wireless_moduleVer,pSubItem->valuestring,min(strlen(pSubItem->valuestring),sizeof(presp->wireless_moduleVer)-1));

		pItem  = cJSON_GetObjectItem(pData,"apnInfo");
		if(!cJSON_IsObject(pItem))
			return;
        pSubItem = cJSON_GetObjectItem(pItem,"apn");
		if(cJSON_IsString(pSubItem))
			memcpy(presp->szapn,pSubItem->valuestring,min(strlen(pSubItem->valuestring),sizeof(presp->szapn)-1));
		pSubItem = cJSON_GetObjectItem(pItem,"userName");
		if(cJSON_IsString(pSubItem))
			memcpy(presp->username,pSubItem->valuestring,min(strlen(pSubItem->valuestring),sizeof(presp->username)-1));
		pSubItem = cJSON_GetObjectItem(pItem,"userPswd");
		if(cJSON_IsString(pSubItem))
			memcpy(presp->userpwd,pSubItem->valuestring,min(strlen(pSubItem->valuestring),sizeof(presp->userpwd)-1));

		pItem  = cJSON_GetObjectItem(pData,"wirelessInfo");
		if(!cJSON_IsObject(pItem))
			return;
		pSubItem = cJSON_GetObjectItem(pItem,"ispInfo");
		if(cJSON_IsString(pSubItem))
		{
			if(strcmp(pSubItem->valuestring,"ChinaMobile") == 0)
				presp->wireless_isp = e_dist_isp_chinaMobile;
			else if(strcmp(pSubItem->valuestring,"ChinaUnicom") == 0)
				presp->wireless_isp = e_dist_isp_chinaUnicom;
            else if(strcmp(pSubItem->valuestring,"ChinaTelecom") == 0)
				presp->wireless_isp = e_dist_isp_chinaTelecom;
			else
				presp->wireless_isp = e_dist_isp_other;
		}
		pSubItem = cJSON_GetObjectItem(pItem,"generation");
		if(cJSON_IsString(pSubItem))
		{
			if(strcmp(pSubItem->valuestring,"5G") == 0)
				presp->wireless_generation = e_dist_net_5g;
			else if(strcmp(pSubItem->valuestring,"4G") == 0)
				presp->wireless_generation = e_dist_net_4g;
            else if(strcmp(pSubItem->valuestring,"3G") == 0)
				presp->wireless_generation = e_dist_net_3g;
			else if(strcmp(pSubItem->valuestring,"2G") == 0)
				presp->wireless_generation = e_dist_net_2g;
			else
				presp->wireless_generation = e_dist_net_nul;
		}
		pSubItem = cJSON_GetObjectItem(pItem,"intensity");
		if(cJSON_IsString(pSubItem))
			presp->wireless_signal = (uint8)atoi(pSubItem->valuestring);

		serialMsg_Rx->byRxValid = 1;
		serialMsg_Rx->wDatalen  = sizeof(DIST_STATEDETAILS_RESP_T);
	}
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _dist_rx_monitor
//	函数功能 : 报文分发S-distributor服务接收处理函数
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月1日
//	返 回 值 : void
//	参数说明 : szfid 接口功能字段 hPayLoad 数据区
///////////////////////////////////////////////////////////////
static void _dist_rx_monitor(char *szfid,HPARA hPayLoad)
{
    uint8 fid = _dist_GetfidValue(szfid);

	switch(fid)
	{
	case DIST_FID_ONLINE:      _dist_rx_Online(hPayLoad);            break;
	case DIST_FID_REGIST:      _dist_rx_Regist(fid,hPayLoad);        break;
	case DIST_FID_GET_VER:     _dist_rx_GetVersion(fid,hPayLoad);    break;
	case DIST_FID_CALLDATA:    _dist_rx_CallData(fid,hPayLoad);      break;
	case DIST_FID_REPORT:      _dist_rx_Report(fid,hPayLoad);        break;
	case DIST_FID_GET_STA:     _dist_rx_GetState(fid,hPayLoad);      break;
	case DIST_FID_RPT_STACHG:  _dist_rx_ReportStateChg(fid,hPayLoad);break;
	case DIST_FID_ASK_SETSTA:  _dist_rx_AskSetState(fid,hPayLoad);   break;
	case DIST_FID_GET_DETAILS: _dist_rx_GetStaDetails(fid,hPayLoad); break;
	}
}

//{消息接收方名称}/{消息发送方名称}/{操作类型}/{命令类型}/{扩展}
void distributorMsg_CallBack(char *topic, void *payload, uint32 payloadlen)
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
	_dist_rx_monitor(parse[4],pRoot);
_exit:
	if(parse)
	{
		if (mosquitto_sub_topic_tokens_free(&parse, funcNum) != (int)MOSQ_ERR_SUCCESS)
			Trace("Reversal free err");
	}
	if(pRoot)
		cJSON_Delete(pRoot);
}

static HPARA _dist_create_PayLoadHead(TDistJsnHead *pHead)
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

static BOOL _dist_make_PushTopic(uint8 fid,char *srcname,char *topic,uint8 topiclen)
{
	char fidName[50] = {0};

    if( _dist_GetfidName(fid,fidName) )
	{
		snprintf(topic,topiclen,"/sys.msgdpt/%s/S-distributor/%s",srcname,fidName);
		return TRUE;
	}
	return FALSE;
}

static void _dist_mqtt_PushMessage(TDistJsnHead *pHead,cJSON *pRoot)
{
	char *p = NULL;
	char topic[128];

	p = cJSON_PrintUnformatted(pRoot);
	if(p)
	{
		if(_dist_make_PushTopic(pHead->nfid,gpDistJsnHeadCtrl->szUserApp,topic,128))
		{
			mqtt_Publish(topic,(uint8 *)p,strlen(p));
			//			json_Trace(topic,p);
		}
		cJSON_free(p);
	}
}

static BOOL _dist_req_information(TDistJsnHead *pHead,cJSON *pRoot,uint32 dwMaxDelay,uint8 *pReponseData,uint16 *pwLen)
{
#define TIMER_LOOP	10

	BOOL bRc=FALSE;
	os_SEM_P(_PV_Distributor_pub);
	serialMsg_Rx->byRxValid	= 0;
	serialMsg_Rx->byFid = pHead->nfid;
	serialMsg_Rx->wDatalen = 0;
	memset(serialMsg_Rx->byData,0,sizeof(serialMsg_Rx->byData));
    _dist_mqtt_PushMessage(pHead,pRoot);

	while (dwMaxDelay>TIMER_LOOP)
	{
		if(serialMsg_Rx->byRxValid == 1)
		{
			if((*pwLen) < (uint16)serialMsg_Rx->wDatalen)
			{
				//Trace("Rx serialManager Tag%x Buf Need Adjust[%d]_[%d]!!!",dwMsgID,(*pwLen),serialMsg_Rx->dwLength);
			}
			else
				(*pwLen) = (uint16)serialMsg_Rx->wDatalen;
			if(pReponseData)
				memcpy(pReponseData,serialMsg_Rx->byData,(*pwLen));
			serialMsg_Rx->byRxValid	= 1;
			bRc	= TRUE;
			break;
		}
		os_Sleep(TIMER_LOOP);
		dwMaxDelay -= TIMER_LOOP;
	}
	if(!bRc)
		*pwLen	= 0;
	os_SEM_V(_PV_Distributor_pub);
	return bRc;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : distrib_GetState
//	函数功能 : 连接状态查询
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月1日
//	返 回 值 : void
//	参数说明 : pData 返回数据区
///////////////////////////////////////////////////////////////
BOOL distrib_GetState(uint8 *pData,uint16 wMaxLen)
{
	TDistJsnHead jsnHead={0};
	cJSON *pRoot = NULL;
	uint16 len = wMaxLen;
	BOOL bRc = FALSE;

	CHECKPTR(pData,FALSE);
	jsnHead.nfid = DIST_FID_GET_STA;
	jsnHead.jsn_token.byType = 2;
	_dist_make_token(&jsnHead.jsn_token.szToken[0]);
	pRoot = _dist_create_PayLoadHead(&jsnHead);
	CHECKPTR(pRoot,FALSE);
    bRc = _dist_req_information(&jsnHead,pRoot,1000,pData,&len);
	cJSON_Delete(pRoot);
	return bRc;
}

BOOL distrib_GetVersion(uint8 *pData,uint16 wMaxLen)
{
	TDistJsnHead jsnHead={0};
	cJSON *pRoot = NULL;
	uint16 len = wMaxLen;
	BOOL bRc = FALSE;

	CHECKPTR(pData,FALSE);
	jsnHead.nfid = DIST_FID_GET_VER;
	jsnHead.jsn_token.byType = 2;
	_dist_make_token(&jsnHead.jsn_token.szToken[0]);
	pRoot = _dist_create_PayLoadHead(&jsnHead);
	CHECKPTR(pRoot,FALSE);
    bRc = _dist_req_information(&jsnHead,pRoot,1000,pData,&len);
	cJSON_Delete(pRoot);
	return bRc;
}

static BOOL _dist_ask_AskSetState(TDistJsnHead *pHead,uint8 *pOutData,uint16 wMaxLen)
{
	cJSON *pRoot = NULL;
	cJSON *pData = NULL;
	uint16 len = wMaxLen;
	BOOL bRc = FALSE;

	pRoot = _dist_create_PayLoadHead(pHead);
	CHECKPTR(pRoot,FALSE);
	pData = cJSON_CreateObject();
	CHECKGOTO(pData,NULL,_exit);
	cJSON_AddItemToObject(pRoot,"data",pData);
	cJSON_AddStringToObject(pData,"channel",pHead->jsn_channel);
	cJSON_AddStringToObject(pData,"appLinkState",pHead->jsn_errmsg);
    bRc = _dist_req_information(pHead,pRoot,1000,pOutData,&len);
_exit:
	cJSON_Delete(pRoot);
	return bRc;
}

BOOL distrib_AskSetState(uint32 portid,uint8 linkstate,uint8 *pOutData,uint16 wMaxLen)
{
	TDistJsnHead jsnHead={0};
	uint32 pid = _sysPort2DistPort(portid,TD12);
	BOOL bRc = FALSE;

	jsnHead.nfid = DIST_FID_ASK_SETSTA;
	jsnHead.jsn_token.byType = 2;
	_dist_make_token(&jsnHead.jsn_token.szToken[0]);
    jsnHead.jsn_channel[0] = LHBYTE(pid);
	sprintf(&jsnHead.jsn_channel[1],"%02d",LLBYTE(pid));
	if(linkstate == e_dist_link_registsuccess)
		snprintf(jsnHead.jsn_errmsg,sizeof(jsnHead.jsn_errmsg),"%s","registsuccess");
	else if(linkstate == e_dist_link_registfail)
		snprintf(jsnHead.jsn_errmsg,sizeof(jsnHead.jsn_errmsg),"%s","registfail");
	else if(linkstate == e_dist_link_heartbeatfail)
		snprintf(jsnHead.jsn_errmsg,sizeof(jsnHead.jsn_errmsg),"%s","heartbeatfail");
	bRc = _dist_ask_AskSetState(&jsnHead,pOutData,wMaxLen);
	return bRc;
}

static BOOL _dist_get_GetStateDetails(TDistJsnHead *pHead,uint8 *pOutData,uint16 wMaxLen)
{
	cJSON *pRoot = NULL;
	cJSON *pData = NULL;
	uint16 len = wMaxLen;
	BOOL bRc = FALSE;

	pRoot = _dist_create_PayLoadHead(pHead);
	CHECKPTR(pRoot,FALSE);
	pData = cJSON_CreateObject();
	CHECKGOTO(pData,NULL,_exit);
	cJSON_AddItemToObject(pRoot,"data",pData);
	cJSON_AddStringToObject(pData,"channel",pHead->jsn_channel);
    bRc = _dist_req_information(pHead,pRoot,1000,pOutData,&len);
_exit:
	cJSON_Delete(pRoot);
	return bRc;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : distrib_GetStateDetails
//	函数功能 : 连接详细信息查询
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月1日
//	返 回 值 : void
//	参数说明 : PortId 端口 pOutBuf 返回数据区
///////////////////////////////////////////////////////////////
BOOL distrib_GetStateDetails(uint32 PortId,uint8 *pOutBuf,uint16 wMaxLen)
{
	TDistJsnHead jsnHead={0};
	uint32 chl = _sysPort2DistPort(PortId,TD12);
	BOOL bRc = FALSE;

	jsnHead.nfid = DIST_FID_GET_DETAILS;
	jsnHead.jsn_token.byType = 2;
	_dist_make_token(&jsnHead.jsn_token.szToken[0]);
	jsnHead.jsn_channel[0] = LHBYTE(chl);
	sprintf(&jsnHead.jsn_channel[1],"%02d",LLBYTE(chl));
    bRc = _dist_get_GetStateDetails(&jsnHead,pOutBuf,wMaxLen);
	return bRc;
}

static BOOL _dist_rpt_Report(TDistJsnHead *pHead,uint8 *pOutData,uint16 wMaxLen)
{
	cJSON *pRoot = NULL;
	cJSON *pData = NULL;
	uint16 len = wMaxLen;
	BOOL bRc = FALSE;

	pRoot = _dist_create_PayLoadHead(pHead);
	CHECKPTR(pRoot,FALSE);
	pData = cJSON_CreateObject();
	CHECKGOTO(pData,NULL,_exit);
	cJSON_AddItemToObject(pRoot,"data",pData);
	cJSON_AddStringToObject(pData,"timeout",pHead->jsn_timeout);
	cJSON_AddStringToObject(pData,"channel",pHead->jsn_channel);
	cJSON_AddStringToObject(pData,"encrypt",pHead->jsn_encrypt);
	cJSON_AddStringToObject(pData,"frame",(char*)pHead->jsn_frame);
    bRc = _dist_req_information(pHead,pRoot,20,pOutData,&len);
_exit:
	cJSON_Delete(pRoot);
	return bRc;
}

BOOL distrib_Report(DIST_REPORT_T *pReport,uint8 *pOutData,uint16 wMaxLen)
{
	TDistJsnHead jsnHead={0};
	uint32 len=0;
	uint8 *pBuff=NULL;
	BOOL bRc = FALSE;

	jsnHead.nfid = DIST_FID_REPORT;
	jsnHead.jsn_token.byType = 2;
	_dist_make_token(&jsnHead.jsn_token.szToken[0]);
	jsnHead.jsn_channel[0] = LHBYTE(pReport->portid);
	sprintf(&jsnHead.jsn_channel[1],"%02d",LLBYTE(pReport->portid));
	sprintf(jsnHead.jsn_timeout,"%d",pReport->timeout);
	if(pReport->encrypt)
		sprintf(jsnHead.jsn_encrypt,"%s","true");
	else
		sprintf(jsnHead.jsn_encrypt,"%s","false");
	pBuff = (uint8*)hex2string(pReport->pframe,(uint32)pReport->framelen,&len);
    CHECKPTR(pBuff,FALSE);
	jsnHead.jsn_frame = pBuff;
	bRc = _dist_rpt_Report(&jsnHead,pOutData,wMaxLen);
	free(pBuff);
	return bRc;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _dist_tx_CallData
//	函数功能 : 收到规约响应数据后，组建回复数据
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月1日
//	返 回 值 : void
//	参数说明 : hJsnInfo-端口等关联信息 pBuf-报文数据 datalen-报文长度
///////////////////////////////////////////////////////////////
static void _dist_tx_CallData(HPARA hJsnInfo, uint8 *pBuf,uint32 datalen)
{
	TDistJsnHead *pHead=(TDistJsnHead*)hJsnInfo;
	cJSON *pRoot = NULL;
	cJSON *pData = NULL;
	uint8 *pFrame= NULL;
	uint32 outlen = 0;

	CHECKPTR0(pHead);
	CHECKPTR0(pBuf);
	pRoot = (cJSON *)_dist_create_PayLoadHead(pHead);
	CHECKPTR0(pRoot);
	if(datalen)
	{
		cJSON_AddStringToObject(pRoot,"ack","true");
		cJSON_AddStringToObject(pRoot,"errmsg","ok");
		pData = cJSON_CreateObject();
		CHECKGOTO(pData,NULL,_exit);
		cJSON_AddItemToObject(pRoot,"data",pData);
		cJSON_AddStringToObject(pData,"channel",pHead->jsn_channel);
		cJSON_AddStringToObject(pData,"encrypt",pHead->jsn_encrypt);
		pFrame = (uint8*)hex2string(pBuf,datalen,&outlen);
		if(pFrame)
		{
			cJSON_AddStringToObject(pData,"frame",(char*)pFrame);
			free(pFrame);
		}
	}
	else
	{
		cJSON_AddStringToObject(pRoot,"ack","false");
		cJSON_AddStringToObject(pRoot,"errmsg","ID not supported");
	}
	_dist_mqtt_PushMessage(pHead,pRoot);
_exit:
	cJSON_Delete(pRoot);
}

void distributor_register_callbackfun(FB_DH fRec)
{//注册报文分发需要用到的回调函数
	_fun_dist_callball = fRec;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : distributor_ManagerInit
//	函数功能 : 报文分发管理
///////////////////////////////////////////////////////////////
void distributor_ManagerInit(char *szAppName)
{
	char topic[130];
	size_t len=strlen(szAppName);

	if(len > MAX_LEN_APP_NAME)
		len = MAX_LEN_APP_NAME;
	memset(topic,0,sizeof(topic));
	_PV_Distributor_pub= os_SEMInit();
	_PV_Distributor_Ptr= os_SEMInit();
	serialMsg_Rx	= MemAlloc(sizeof(TMsgResult));
	gpDistRxDataCtrl	= MemAlloc(sizeof(TDistRxDataCtrl));
	gpDistJsnHeadCtrl 	= MemAlloc(sizeof(TDistJsnHeadCtrl));
	if(gpDistJsnHeadCtrl==NULL)
		return;
	memset(gpDistJsnHeadCtrl->szUserApp,0,sizeof(gpDistJsnHeadCtrl->szUserApp));
	memcpy(gpDistJsnHeadCtrl->szUserApp,szAppName,len);
	sprintf(topic, "/%s/sys.msgdpt/S-distributor/#",gpDistJsnHeadCtrl->szUserApp);
	mqttSubscribe(topic, (FV_HHD)distributorMsg_CallBack,0xFFFFFFFF);
	sprintf(topic, "/sys.brd/sys.msgdpt/S-distributor/+");
	mqttSubscribe(topic, (FV_HHD)distributorMsg_CallBack,0xFFFFFFFF);
}

BOOL serial_getInfo(uint32 dwPortOAD,TDistributorData *pData)
{
	TDistRxDataCtrl *pRxDataCtrl=gpDistRxDataCtrl;
	uint32 dwIndex = _PortID2Idx( _sysPort2DistPort(dwPortOAD,TD12) );
	uint8 chlType;
	uint8 chlNumer;
	uint8 index;

	dwPortOAD = _sysPort2DistPort(dwPortOAD,TD12);
	chlType = LHBYTE(dwPortOAD);
	chlNumer= LLBYTE(dwPortOAD);
	if(NULL != pRxDataCtrl)
	{
		if(pRxDataCtrl->w_pos != pRxDataCtrl->r_pos[dwIndex])
		{
			index = pRxDataCtrl->r_pos[dwIndex]%MAX_DISTRX_NUM;
			if((pRxDataCtrl->dataArry[index].byChlType == chlType) && (pRxDataCtrl->dataArry[index].byChlNumer == chlNumer))
			{
				memcpy(pData,&pRxDataCtrl->dataArry[index],sizeof(TDistributorData));
				pRxDataCtrl->r_pos[dwIndex]++;
				return TRUE;
			}
			else
				pRxDataCtrl->r_pos[dwIndex]++;
		}
	}
	return FALSE;
}

uint8 distrib_makeHeadMsg(uint8 *buf,char *name,uint32 crc,uint8 next,uint8 encrypt)
{
	DIST_HEAD_MSG *pHead  = (DIST_HEAD_MSG *)buf;

	if((buf == NULL)||(NULL == name))
		return 0;
	memset(buf,0,sizeof(DIST_HEAD_MSG));
	memcpy(pHead->funName,name,sizeof(pHead->funName));
	pHead->crc=crc;
	pHead->next = next;
	pHead->encrypt = encrypt;
	return sizeof(DIST_HEAD_MSG);
}

int serialMQTTWrite(uint32 dwPortId,uint8 *pBuf,int32 dataLen,uint16 wCharTimeout,uint16 wFrameTimeOut)
{
	TDistJsnHead jsnHead={0};
	DIST_HEAD_MSG *pHead = (DIST_HEAD_MSG *)pBuf;
	uint32 paylen = 0;
	uint8 *payload;

	if(dataLen < sizeof(DIST_HEAD_MSG))
		return dataLen;
	paylen  = dataLen - sizeof(DIST_HEAD_MSG);
	payload = (uint8 *)(pHead+1);

	if(NULL != strstr(pHead->funName,"F-CallData"))
	{
		os_Sleep(100);
		if( _dist_get_JsonHead(dwPortId,DIST_FID_CALLDATA,pHead->next,pHead->crc,pHead->encrypt,&jsnHead) )
			_dist_tx_CallData(&jsnHead,payload,paylen);
	}
	else if(NULL != strstr(pHead->funName,"F-Report"))
	{
		uint32 portid = _sysPort2DistPort(dwPortId,TD12);
		DIST_REPORT_T rt;
		uint16 delayex= wCharTimeout;

		/* 先补足帧间隔，再上报，保证 MQTT 时间戳间隔 >= 100ms */
		if(delayex)
		{
			delayex = (delayex/10)*10+10;
			delayex = min(delayex,100);
			os_Sleep(delayex);
		}
		SET_DIST_REPORT_T(&rt,portid,10,0,paylen,payload);
		distrib_Report(&rt,NULL,0);
	}
	return dataLen;
}

int serialMQTTRead(uint32 dwPortOAD,uint8 *pBuf,int32 reqReadLen)
{
TDistributorData srcData;

	if( serial_getInfo(dwPortOAD,&srcData) )
	{
		if(srcData.dwLength > reqReadLen)
			Trace("serialMQTTRead buffer not enough %d/%d !",srcData.dwLength,reqReadLen);
		memcpy(pBuf,&srcData.Data[0],min(srcData.dwLength,reqReadLen));
		return min(srcData.dwLength,reqReadLen);
	}
	return 0;
}

int serial_QueryPara(uint32 dwPortOAD,uint8 *pNameList)
{
	return -1;
}

BOOL serial_setSlaveMode(uint32 dwPortOAD)
{
    return FALSE;
}

BOOL serial_cancelSlaveMode(uint32 dwPortOAD)
{
	return FALSE;
}

BOOL serial_TxData(uint32 dwPortOAD,uint8 *pBuf,int32 dataLen)
{
	return TRUE;
}

BOOL serial_setPortMode(uint32 dwPortOAD,uint8 mode,ComDCB *pcomDCB)
{//设置串口模式(只支持独占 主、从模式)
	return TRUE;
}

BOOL serial_NotifyErr(TCjTranInfo *pTraninfo,uint8 *pRevData,uint16 *pwRevcBufLen)
{
    return TRUE;
}

BOOL serialMQTTReset(uint32 dwPortOAD,uint8 byPortType_Mode,uint32 dwBaud, uint8 byCharSize,uint32 dwFlags)
{
	return TRUE;
}

