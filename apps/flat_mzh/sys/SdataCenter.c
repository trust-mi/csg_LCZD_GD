///////////////////////////////////////////////////////////////
//	文 件 名 : SdataCenter.c
//	文件功能 : 数据中心S-datacenter服务接口实现
//	作    者 : WANG.KC
//	创建时间 : 2024年8月1日
//	项目名称 : Apps
//	操作系统 :
//	备    注 : 使用功能前先调用dataCenter_ManagerInit
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "usrmqtt.h"
#include "usrfunc.h"
#include "Flat_MZH.h"
#include "usros.h"
#include "gy.h"
#include "ttuBase.h"
#include "mosquitto.h"
#include "SdataCenter.h"
#include "hal.h"

#define MAX_TOPIC_LENGTH	64
static HPARA _PV_dataCenter = NULL;
static char *szAppName=NULL;
static char dstAppName[32];
static FD_HH fGetDevStatus=NULL;

typedef struct _TDBCMsgResult{
	uint8	byRxValid;				//参考DBC_ERR错误代码
	uint8   byFid;
	uint16  wDatalen;
	char	token[MQTT_TOKEN_LEN];
	uint8	byData[MAX_LEN_PAYLOAD];
} TDBCMsgResult;

typedef struct _TDBCJsnHead{
	uint8   nfid;
	TToken  jsn_token;
	char    jsn_metid[6];
	char    jsn_afn[3];
	char    jsn_dataid[10];
	char    jsn_crcaux[13];
	char    jsn_updatetype[2];
	char    jsn_updatefilter[30];
	char    jsn_idclass[3];
	char    jsn_timeofend[3];
	uint8   *jsn_databuff;
	char    jsn_handle[16];
    char    jsn_choice[3];
	char    jsn_from[30];
	char    jsn_to[30];
	char    jsn_order[5];
	char    jsn_ids[DBC_MAX_RECORD_ID_NUM][9];
	char    jsn_maxmetnum[10];
	char	jsn_maxsavenum[10];
	char    jsn_exattr[16];
}TDBCJsnHead;

static TDBCMsgResult *dbcMsg_Rx=NULL;

static uint16 _datacenter_token_value = 0;

static TFIDRefer _dbcFidRefer[] =
{
    {DBC_FID_ONLINE,			"F-Online"},
	{DBC_FID_GET_VER,			"F-GetVersion"},
	{DBC_FID_SET_SUB,			"F-SetSubscribe"},
	{DBC_FID_NOTIFY_UPD,		"F-NotifyUpdate"},
	{DBC_FID_NOTIFY_INIT,		"F-NotifyInit"},
	{DBC_FID_RD_DATA,			"F-ReadData"},
	{DBC_FID_WR_DATA,			"F-WriteData"},
	{DBC_FID_DEL_NORMAL_DATA,	"F-DelNormalData"},
	{DBC_FID_RD_REC_BEGIN,		"F-ReadRecordBegin"},
	{DBC_FID_RD_REC_STEP,		"F-ReadRecordStep"},
	{DBC_FID_RD_REC_END,		"F-ReadRecordEnd"},
	{DBC_FID_INS_REC,			"F-InsertRecord"},
	{DBC_FID_UPD_REC,			"F-UpdateRecord"},
	{DBC_FID_GET_SAVECOUNT,		"F-GetSaveCount"},
	{DBC_FID_GET_SUPPORTNUM,	"F-GetSupportNum"},
	{DBC_FID_SET_SUPPORTNUM,	"F-SetSupportNum"},
	{DBC_FID_FORMAT,			"F-FormatData"},
	{DBC_FID_DEL_DATA,			"F-DeleteData"},
	{DBC_FID_RST_FACTORY,		"F-FactoryReset"},
	{DBC_FID_ADD_USERDIC,		"F-AddUserDic"},
	{DBC_FID_DEL_USERDIC,		"F-DelUserDic"},

	{DBC_FID_GET_MODELSCH,		"F-GetModelSchema"},
	{DBC_FID_SET_MODEL,			"F-SetModel"},
	{DBC_FID_DEL_MODEL,			"F-DeleteModel"},
	{DBC_FID_GET_MODEL,			"F-GetModel"},
	{DBC_FID_GET_GUID,			"F-GetGUID"},
	{DBC_FID_SET_REGISTER,		"F-Register"},
	{DBC_FID_GET_REGISTER,		"F-GetRegister"},
	{DBC_FID_DEL_REGISTER,		"F-DelRegister"},
	{DBC_FID_SET_REAL,			"F-SetRealData"},
	{DBC_FID_SET_FROZEN,		"F-SetFrozenData"},
	{DBC_FID_GET_REAL,			"F-GetRealData"},
	{DBC_FID_GET_FROZEN,		"F-GetFrozenData"},
	{DBC_FID_SET_SOE,			"F-SetSOE"},
	{DBC_FID_GET_SOE,			"F-GetSOE"},
	{DBC_FID_SET_SOESTA,		"F-UpdateSoeStatus"},
	{DBC_FID_GET_SOESTA,		"F-GetSoeStatus"},
	{DBC_FID_SET_PARAM,			"F-SetPara"},
	{DBC_FID_GET_PARAM,			"F-GetPara"},
	{DBC_FID_DEL_PARAM,			"F-DelPara"},
	{DBC_FID_SET_CHILDMODEL,	"F-SetChildModel"},
	{DBC_FID_DEL_CHILDMODEL,	"F-DelChildModel"},
	{DBC_FID_GET_APPDEV,		"F-GetAppDev"},

	{DBC_FID_BRD_SOE,			"F-UpdateSOE"},
	{DBC_FID_BRD_DEVSTATUS,		"F-UpdateDevStatus"},
	{DBC_FID_BRD_REALDATA,		"F-UpdateRealData"},
	{DBC_FID_BRD_FROZEN,		"F-UpdateFrozenData"},

	{DBC_FID_GET_DEVSTATUS,		"F-GetDevStatus"},
};

#define		MAX_BDC_NOTIFY_USER		8
#define		MAX_BDC_NOTIFY_NUM		1024
typedef struct _TDBC_NotifyCtrl{
	uint16				wRptr[MAX_BDC_NOTIFY_USER];
	uint32				dwUser[MAX_BDC_NOTIFY_USER];
	DBC_UPDATEINF_T		tUpDateInfo[MAX_BDC_NOTIFY_NUM];
	uint16				wWptr;
}TDBC_NotifyCtrl;
static TDBC_NotifyCtrl gDbcNotifyCtrl;

static void _dbc_make_token(char *pData);
static HPARA _dbc_create_PayLoadHead(TDBCJsnHead *pHead);
static uint8 _dbc_brd_Information(TDBCJsnHead *pHead,cJSON *pRoot,uint32 dwMaxDelay,uint8 *pReponseData,uint16 *pwLen);

static BOOL _cmp_token(char *pTxToken,char *pRxToken)
{
	BOOL bRc = FALSE;

	if((NULL == pTxToken)||(NULL == pRxToken))
		return FALSE;
	if(strlen(pTxToken) == strlen(pRxToken))
	{
		if(memcmp(pTxToken,pRxToken,strlen(pTxToken)) == 0)
			bRc = TRUE;
	}
	return bRc;
}

static void _dbc_rx_Online(HPARA hPayLoad)
{

}

static void _dbc_rx_GetVersion(char *pToken,uint8 fid,HPARA hPayLoad)
{
	cJSON *pData=NULL;
	cJSON *pItem=NULL;

	CHECKPTR0(dbcMsg_Rx);

	if((dbcMsg_Rx->byRxValid==DBC_ERR_NULL) && (dbcMsg_Rx->byFid == fid)&&_cmp_token(dbcMsg_Rx->token,pToken))
	{
		pData = cJSON_GetObjectItem((cJSON *)hPayLoad,"data");
		if(!cJSON_IsObject(pData))
			return;
		pItem  = cJSON_GetObjectItem(pData,"version");
		if(!cJSON_IsString(pItem))
			return;
		memcpy(dbcMsg_Rx->byData,pItem->valuestring,dbcMsg_Rx->wDatalen);
		dbcMsg_Rx->wDatalen  = strlen(pItem->valuestring);
		dbcMsg_Rx->byRxValid = DBC_ERR_SUCCESS;
	}
}

static void _dbc_rx_GetSaveCount(char *pToken,uint8 fid,HPARA hPayLoad)
{
	cJSON *pData=NULL;
	cJSON *pItem=NULL;
	uint16 byNum = 0;

	CHECKPTR0(dbcMsg_Rx);
	
	if((dbcMsg_Rx->byRxValid==DBC_ERR_NULL) && (dbcMsg_Rx->byFid == fid)&&_cmp_token(dbcMsg_Rx->token,pToken))
	{
		pData = cJSON_GetObjectItem((cJSON *)hPayLoad,"data");
		if(!cJSON_IsObject(pData))
			return;
		pItem  = cJSON_GetObjectItem(pData,"savecount");
		if(!cJSON_IsString(pItem))
			return;
		byNum = (uint8)atoi(pItem->valuestring);
		dbcMsg_Rx->wDatalen  = 2;
		memcpy(dbcMsg_Rx->byData,&byNum,dbcMsg_Rx->wDatalen);
		dbcMsg_Rx->byRxValid = DBC_ERR_SUCCESS;
	}
}

static void _dbc_rx_AddUserDic(char *pToken,uint8 fid,HPARA hPayLoad)
{
	cJSON *pAck=NULL;
	
	CHECKPTR0(dbcMsg_Rx);
	if((dbcMsg_Rx->byRxValid==DBC_ERR_NULL) && (dbcMsg_Rx->byFid == fid)&&_cmp_token(dbcMsg_Rx->token,pToken))
	{
		pAck = cJSON_GetObjectItem((cJSON *)hPayLoad,"ack");
		if(!cJSON_IsString(pAck))
			return;
		if(strcmp(pAck->valuestring,"true") == 0)
		{
			dbcMsg_Rx->byRxValid = DBC_ERR_SUCCESS;
		}
		else
		{
			dbcMsg_Rx->byRxValid = DBC_ERR_FAIL;
		}
	}
}

static void _dbc_rx_SetSubscribe(char *pToken,uint8 fid,HPARA hPayLoad)
{
	cJSON *pAck=NULL;

	CHECKPTR0(dbcMsg_Rx);

	if((dbcMsg_Rx->byRxValid==DBC_ERR_NULL) && (dbcMsg_Rx->byFid == fid)&&_cmp_token(dbcMsg_Rx->token,pToken))
	{
		pAck = cJSON_GetObjectItem((cJSON *)hPayLoad,"ack");
		if(!cJSON_IsString(pAck))
			return;
		if(strcmp(pAck->valuestring,"true") == 0)
		{
			dbcMsg_Rx->byRxValid = DBC_ERR_SUCCESS;
		}
		else
		{
			dbcMsg_Rx->byRxValid = DBC_ERR_FAIL;
		}
	}
}

static void _dbc_rx_NotifyUpdate(uint8 fid,HPARA hPayLoad)
{
	cJSON *pData=NULL;
	cJSON *pArry=NULL;
	cJSON *pItem=NULL;
	cJSON *pSubItem=NULL;
	DBC_UPDATEINF_T updatefid;
	int i,num;

	pData = cJSON_GetObjectItem((cJSON *)hPayLoad,"data");
	if(!cJSON_IsObject(pData))
		return;
	pArry  = cJSON_GetObjectItem(pData,"updateinfo");
	if(!cJSON_IsArray(pArry))
		return;

	num = cJSON_GetArraySize(pArry);
	for (i=0;i<num;i++)
	{
		pItem = cJSON_GetArrayItem(pArry,i);
		if(!cJSON_IsObject(pItem))
			continue;
		pSubItem = cJSON_GetObjectItem(pItem,"metid");
		if(cJSON_IsString(pSubItem))
			updatefid.metid = (uint16)atoi(pSubItem->valuestring);
		pSubItem = cJSON_GetObjectItem(pItem,"afn");
		if(cJSON_IsString(pSubItem))
			updatefid.afn = (uint8)ASCII2INTEX(pSubItem->valuestring,strlen(pSubItem->valuestring));
		pSubItem = cJSON_GetObjectItem(pItem,"dataid");
		if(cJSON_IsString(pSubItem))
			updatefid.dataid = (uint32)ASCII2INTEX(pSubItem->valuestring,strlen(pSubItem->valuestring));
		upDateNotifyInfo(&updatefid);
	}
}
#if 0
static void _dbc_rx_NotifyInit(uint8 fid,HPARA hPayLoad)
{

}
#endif
///////////////////////////////////////////////////////////////
//	函 数 名 : _dbc_rx_ReadData
//	函数功能 : 数据中心-普通数据接收处理
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月1日
//	返 回 值 : void
//	参数说明 : szfid 接口功能字段 hPayLoad 数据区
///////////////////////////////////////////////////////////////
static void _dbc_rx_ReadData(char *pToken,uint8 fid,HPARA hPayLoad)
{
	cJSON *pData=NULL;
	cJSON *pArry=NULL;
	cJSON *pItem=NULL;
	cJSON *pSubItem=NULL;
	int i,num;

	CHECKPTR0(dbcMsg_Rx);

    if((dbcMsg_Rx->byRxValid==DBC_ERR_NULL) && (dbcMsg_Rx->byFid == fid)&&_cmp_token(dbcMsg_Rx->token,pToken))
	{
		DBC_READDATA_RESP_T *presp = (DBC_READDATA_RESP_T *)dbcMsg_Rx->byData;
		DBC_NORMDATA_RESP_T *pNormal = (DBC_NORMDATA_RESP_T *)&presp->dataitem;
//		TTime ttime;

		pData = cJSON_GetObjectItem((cJSON *)hPayLoad,"data");
		if(!cJSON_IsObject(pData))
			return;
		pArry  = cJSON_GetObjectItem(pData,"dataarray");
		if(!cJSON_IsArray(pArry))
		{
			dbcMsg_Rx->byRxValid = DBC_ERR_FAIL;
			return;
		}

		dbcMsg_Rx->wDatalen = sizeof(uint16);
		num = cJSON_GetArraySize(pArry);
		presp->arrynum = 0;
		for (i=0;i<num;i++)
		{
			pItem = cJSON_GetArrayItem(pArry,i);
			if(!cJSON_IsObject(pItem))
				continue;
			dbcMsg_Rx->wDatalen += sizeof(DBC_NORMDATA_RESP_T);
			presp->arrynum++;
			pSubItem = cJSON_GetObjectItem(pItem,"metid");
			if(cJSON_IsString(pSubItem))
				pNormal->metid = (uint16)atoi(pSubItem->valuestring);
			pSubItem = cJSON_GetObjectItem(pItem,"afn");
			if(cJSON_IsString(pSubItem))
				pNormal->afn = (uint8)ASCII2INTEX(pSubItem->valuestring,strlen(pSubItem->valuestring));
			pSubItem = cJSON_GetObjectItem(pItem,"dataid");
			if(cJSON_IsString(pSubItem))
				pNormal->dataid = (uint32)ASCII2INTEX(pSubItem->valuestring,strlen(pSubItem->valuestring));
// 			pSubItem = cJSON_GetObjectItem(pItem,"createdtime");
// 			if(cJSON_IsString(pSubItem)) {
// 				cJson_get_time(pSubItem->valuestring,&ttime);
// 				pNormal->createdtime = Time2Sec(&ttime);
// 			}
			pSubItem = cJSON_GetObjectItem(pItem,"source");
			if(cJSON_IsString(pSubItem))
				memcpy(pNormal->source,pSubItem->valuestring,min(strlen(pSubItem->valuestring),sizeof(pNormal->source)-1));
			pSubItem = cJSON_GetObjectItem(pItem,"databuff");
			if(cJSON_IsString(pSubItem)) {
				pNormal->datalen = (uint16)Str2Oct(pSubItem->valuestring,&pNormal->databuf[0],(uint32)(MAX_LEN_PAYLOAD-dbcMsg_Rx->wDatalen));
				if(pNormal->datalen)
					dbcMsg_Rx->wDatalen += (pNormal->datalen-1);
			}
			pNormal = (DBC_NORMDATA_RESP_T *)&dbcMsg_Rx->byData[dbcMsg_Rx->wDatalen];
		}
		dbcMsg_Rx->byRxValid = DBC_ERR_SUCCESS;
	}
}

static void _dbc_rx_WriteData(char *pToken,uint8 fid,HPARA hPayLoad)
{
	cJSON *pData=NULL;
	cJSON *pArry=NULL;
	cJSON *pItem=NULL;
	cJSON *pSubItem=NULL;
	int i,num;

	CHECKPTR0(dbcMsg_Rx);

	if((dbcMsg_Rx->byRxValid==DBC_ERR_NULL) && (dbcMsg_Rx->byFid == fid)&&_cmp_token(dbcMsg_Rx->token,pToken))
	{
		DBC_WRITEDATA_RESP_T *presp = (DBC_WRITEDATA_RESP_T *)dbcMsg_Rx->byData;

		pData = cJSON_GetObjectItem((cJSON *)hPayLoad,"data");
		if(!cJSON_IsObject(pData))
			return;
		pArry  = cJSON_GetObjectItem(pData,"rtnmsg");
		if(!cJSON_IsArray(pArry))
			return;

		num = cJSON_GetArraySize(pArry);
		presp->arrynum = 0;
		for (i=0;i<num;i++)
		{
			pItem = cJSON_GetArrayItem(pArry,i);
			if(!cJSON_IsObject(pItem))
				continue;
			pSubItem = cJSON_GetObjectItem(pItem,"metid");
			if(cJSON_IsString(pSubItem))
				presp->retmsg[ presp->arrynum ].metid = (uint16)atoi(pSubItem->valuestring);
			pSubItem = cJSON_GetObjectItem(pItem,"afn");
			if(cJSON_IsString(pSubItem))
				presp->retmsg[ presp->arrynum ].afn = (uint8)ASCII2INTEX(pSubItem->valuestring,strlen(pSubItem->valuestring));
			pSubItem = cJSON_GetObjectItem(pItem,"dataid");
			if(cJSON_IsString(pSubItem))
				presp->retmsg[ presp->arrynum ].dataid = (uint32)ASCII2INTEX(pSubItem->valuestring,strlen(pSubItem->valuestring));
			pSubItem = cJSON_GetObjectItem(pItem,"errmsg");
			if(cJSON_IsString(pSubItem))
				presp->retmsg[ presp->arrynum ].errmsg = (uint8)atoi(pSubItem->valuestring);

			presp->arrynum++;
		}
		dbcMsg_Rx->wDatalen  = sizeof(DBC_WRITEDATA_RESP_T);
		dbcMsg_Rx->byRxValid = DBC_ERR_SUCCESS;
	}
}

static void _dbc_rx_DelNormalData(char *pToken,uint8 fid,HPARA hPayLoad)
{
	cJSON *pAck=NULL;

	CHECKPTR0(dbcMsg_Rx);

	if((dbcMsg_Rx->byRxValid==DBC_ERR_NULL) && (dbcMsg_Rx->byFid == fid)&&_cmp_token(dbcMsg_Rx->token,pToken))
	{
		pAck = cJSON_GetObjectItem((cJSON *)hPayLoad,"ack");
		if(!cJSON_IsString(pAck))
			return;
		if(strcmp(pAck->valuestring,"true") == 0)
		{
			dbcMsg_Rx->byRxValid = DBC_ERR_SUCCESS;
		}
		else
		{
			dbcMsg_Rx->byRxValid = DBC_ERR_NULL;
			_dbc_rx_WriteData(pToken,fid,hPayLoad);
		}
	}
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _dbc_rx_ReadRecordBegin
//	函数功能 : 数据中心-开始读取记录型数据接收处理
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月1日
//	返 回 值 : void
//	参数说明 : szfid 接口功能字段 hPayLoad 数据区
///////////////////////////////////////////////////////////////
static void _dbc_rx_ReadRecordBegin(char *pToken,uint8 fid,HPARA hPayLoad)
{
	cJSON *pData=NULL;
	cJSON *pArry=NULL;
	cJSON *pItem=NULL;
	cJSON *pSubItem=NULL;
	cJSON *pBuf = NULL;
	int i,num;

	CHECKPTR0(dbcMsg_Rx);

	if((dbcMsg_Rx->byRxValid == DBC_ERR_NULL) && (dbcMsg_Rx->byFid == fid)&&_cmp_token(dbcMsg_Rx->token,pToken))
	{
		DBC_READRECORDBEGIN_RESP_T *presp = (DBC_READRECORDBEGIN_RESP_T *)dbcMsg_Rx->byData;
		DBC_RECORD_RESP_T *precord = (DBC_RECORD_RESP_T *)&presp->dataitem;
		TTime ttime;

		pData = cJSON_GetObjectItem((cJSON *)hPayLoad,"data");
		if(!cJSON_IsObject(pData))
		{
			dbcMsg_Rx->byRxValid = DBC_ERR_FAIL;
			return;
		}
		pArry  = cJSON_GetObjectItem(pData,"dataarray");
		if(!cJSON_IsArray(pArry))
		{
			dbcMsg_Rx->byRxValid = DBC_ERR_FAIL;
			return;
		}

		pItem = cJSON_GetObjectItem(pData,"dbhandle");
		if(cJSON_IsString(pItem))
			memcpy(presp->dbhandle,pItem->valuestring,min(strlen(pItem->valuestring),sizeof(presp->dbhandle)-1));
		pItem = cJSON_GetObjectItem(pData,"recordcount");
		if(cJSON_IsString(pItem))
			presp->recordcount = (uint16)atoi(pItem->valuestring);
		pItem = cJSON_GetObjectItem(pData,"currentnum");
		if(cJSON_IsString(pItem))
			presp->currentnum = (uint16)atoi(pItem->valuestring);

		dbcMsg_Rx->wDatalen = sizeof(DBC_READRECORDBEGIN_RESP_T) - sizeof(DBC_RECORD_RESP_T);
		num = cJSON_GetArraySize(pArry);
		presp->arrynum = 0;
		for (i=0;i<num;i++)
		{
			pItem = cJSON_GetArrayItem(pArry,i);
			if(!cJSON_IsObject(pItem))
				continue;
			pBuf = cJSON_GetObjectItem(pItem,"databuff");
			if(!cJSON_IsString(pBuf)) 
				continue;
			if((dbcMsg_Rx->wDatalen+sizeof(DBC_RECORD_RESP_T)+strlen(pBuf->valuestring)-1) > sizeof(dbcMsg_Rx->byData))
				break;
			dbcMsg_Rx->wDatalen += sizeof(DBC_RECORD_RESP_T);
			pSubItem = cJSON_GetObjectItem(pItem,"metid");
			if(cJSON_IsString(pSubItem))
				precord->metid = (uint16)atoi(pSubItem->valuestring);
			pSubItem = cJSON_GetObjectItem(pItem,"dataid");
			if(cJSON_IsString(pSubItem))
				precord->dataid = (uint32)ASCII2INTEX(pSubItem->valuestring,strlen(pSubItem->valuestring));
// 			pSubItem = cJSON_GetObjectItem(pItem,"createdtime");
// 			if(cJSON_IsString(pSubItem)) {
// 				cJson_get_time(pSubItem->valuestring,&ttime);
// 				precord->createdtime = Time2Sec(&ttime);
// 			}
			pSubItem = cJSON_GetObjectItem(pItem,"frozentime");
			if(cJSON_IsString(pSubItem)) {
				cJson_get_time(pSubItem->valuestring,&ttime);
				precord->frozentime = Time2Sec(&ttime);
			}
// 			pSubItem = cJSON_GetObjectItem(pItem,"source");
// 			if(cJSON_IsString(pSubItem))
// 				memcpy(precord->source,pSubItem->valuestring,min(strlen(pSubItem->valuestring),sizeof(precord->source)-1));
 			pSubItem = cJSON_GetObjectItem(pItem,"crcaux");
			if(cJSON_IsString(pSubItem))
				Str2Oct(pSubItem->valuestring,precord->crcaux,6);
			precord->datalen = (uint16)Str2Oct(pBuf->valuestring,&precord->databuf[0],(uint32)(MAX_LEN_PAYLOAD-dbcMsg_Rx->wDatalen));
			if(precord->datalen)
				dbcMsg_Rx->wDatalen += (precord->datalen-1);
			presp->arrynum++;
			precord = (DBC_RECORD_RESP_T *)&dbcMsg_Rx->byData[dbcMsg_Rx->wDatalen];
		}
		if(i == num)
			dbcMsg_Rx->byRxValid = DBC_ERR_SUCCESS;
		else
			dbcMsg_Rx->byRxValid = DBC_ERR_BREAK;
	}
}

static void _dbc_rx_ReadRecordStep(char *pToken,uint8 fid,HPARA hPayLoad)
{
	cJSON *pData=NULL;
	cJSON *pArry=NULL;
	cJSON *pItem=NULL;
	cJSON *pSubItem=NULL;
	cJSON *pBuf = NULL;
	int i,num;

	CHECKPTR0(dbcMsg_Rx);

	if((dbcMsg_Rx->byRxValid==DBC_ERR_NULL) && (dbcMsg_Rx->byFid == fid))
	{
		DBC_READRECORDSTEP_T *presp = (DBC_READRECORDSTEP_T *)dbcMsg_Rx->byData;
		DBC_RECORD_RESP_T *precord = (DBC_RECORD_RESP_T *)&presp->dataitem;
		TTime ttime;

		pData = cJSON_GetObjectItem((cJSON *)hPayLoad,"data");
		if(!cJSON_IsObject(pData))
			return;
		pArry  = cJSON_GetObjectItem(pData,"dataarray");
		if(!cJSON_IsArray(pArry))
			return;
		dbcMsg_Rx->wDatalen = sizeof(DBC_READRECORDSTEP_T) - sizeof(DBC_RECORD_RESP_T);
		num = cJSON_GetArraySize(pArry);
		presp->arrynum = 0;
		for (i=0;i<num;i++)
		{
			pItem = cJSON_GetArrayItem(pArry,i);
			if(!cJSON_IsObject(pItem))
				continue;
			pBuf = cJSON_GetObjectItem(pItem,"databuff");
			if(!cJSON_IsString(pBuf)) 
				continue;
			if((dbcMsg_Rx->wDatalen+sizeof(DBC_RECORD_RESP_T)+strlen(pBuf->valuestring)-1) > sizeof(dbcMsg_Rx->byData))
				break;
			dbcMsg_Rx->wDatalen += sizeof(DBC_RECORD_RESP_T);
			presp->arrynum++;
			pSubItem = cJSON_GetObjectItem(pItem,"metid");
			if(cJSON_IsString(pSubItem))
				precord->metid = (uint16)atoi(pSubItem->valuestring);
			pSubItem = cJSON_GetObjectItem(pItem,"dataid");
			if(cJSON_IsString(pSubItem))
				precord->dataid = (uint32)ASCII2INTEX(pSubItem->valuestring,strlen(pSubItem->valuestring));
// 			pSubItem = cJSON_GetObjectItem(pItem,"createdtime");
// 			if(cJSON_IsString(pSubItem)) {
// 				cJson_get_time(pSubItem->valuestring,&ttime);
// 				precord->createdtime = Time2Sec(&ttime);
// 			}
			pSubItem = cJSON_GetObjectItem(pItem,"frozentime");
			if(cJSON_IsString(pSubItem)) {
				cJson_get_time(pSubItem->valuestring,&ttime);
				precord->frozentime = Time2Sec(&ttime);;
			}
//			pSubItem = cJSON_GetObjectItem(pItem,"source");
//			if(cJSON_IsString(pSubItem))
//				memcpy(precord->source,pSubItem->valuestring,min(strlen(pSubItem->valuestring),sizeof(precord->source)-1));
			pSubItem = cJSON_GetObjectItem(pItem,"crcaux");
			if(cJSON_IsString(pSubItem))
				Str2Oct(pSubItem->valuestring,precord->crcaux,6);
			pSubItem = cJSON_GetObjectItem(pItem,"databuff");
			if(cJSON_IsString(pSubItem)) 
			{
				precord->datalen = (uint16)Str2Oct(pBuf->valuestring,&precord->databuf[0],(uint32)(MAX_LEN_PAYLOAD-dbcMsg_Rx->wDatalen));
				if(precord->datalen)
					dbcMsg_Rx->wDatalen += (precord->datalen-1);
			}
			precord = (DBC_RECORD_RESP_T *)&dbcMsg_Rx->byData[dbcMsg_Rx->wDatalen];
		}
		if(num == 0)
			dbcMsg_Rx->byRxValid = DBC_ERR_FAIL;
		else if(i== num)
			dbcMsg_Rx->byRxValid = DBC_ERR_SUCCESS;
		else
			dbcMsg_Rx->byRxValid = DBC_ERR_BREAK;
	}
}

static void _dbc_rx_ack(char *pToken,uint8 fid,HPARA hPayload)
{
	cJSON *pAck=NULL;

	CHECKPTR0(dbcMsg_Rx);

	if((dbcMsg_Rx->byRxValid==DBC_ERR_NULL) && (dbcMsg_Rx->byFid == fid)&&_cmp_token(dbcMsg_Rx->token,pToken))
	{
		pAck = cJSON_GetObjectItem((cJSON *)hPayload,"ack");
		if(!cJSON_IsString(pAck))
			return;
		if(strcmp(pAck->valuestring,"true") == 0)
			dbcMsg_Rx->byRxValid = DBC_ERR_SUCCESS;
		else
			dbcMsg_Rx->byRxValid = DBC_ERR_FAIL;
	}
}

static uint8 _dbc_GetfidValue(char *szfid)
{
	uint8 i;

	for(i = 0; i < ArraySize(_dbcFidRefer); i++)
	{
		if(strcmp(szfid, _dbcFidRefer[i].name) == 0)
			return _dbcFidRefer[i].id;
	}
	return 0;
}

static BOOL _dbc_GetfidName(uint8 fid,char *pName)
{
	uint8 i;

	for(i = 0; i < ArraySize(_dbcFidRefer); i++)
	{
		if(_dbcFidRefer[i].id == fid)
		{
			strncpy(pName,_dbcFidRefer[i].name,strlen(_dbcFidRefer[i].name));
			return TRUE;
		}
	}
	return FALSE;
}

static void _dbc_rx_getModelSch(char *pToken,uint8 fid,HPARA hPayload)
{
	cJSON *pData,*pItem;
	DBC_MODELSC *pRes;
	uint32 i;

	CHECKPTR0(dbcMsg_Rx);
	if((dbcMsg_Rx->byRxValid==DBC_ERR_NULL) && (dbcMsg_Rx->byFid == fid)&&_cmp_token(dbcMsg_Rx->token,pToken))
	{
		pRes = (DBC_MODELSC *)dbcMsg_Rx->byData;
		memset(pRes,0,sizeof(DBC_MODELSC));
		pData = cJSON_GetObjectItem((cJSON *)hPayload,"body");
		if(cJSON_IsArray(pData))
		{
			pRes->num = cJSON_GetArraySize(pData);
			if(pRes->num > 32)
				pRes->num = 32;
			for (i=0;i<pRes->num;i++)
			{
				pItem = cJSON_GetArrayItem(pData,i);
				snprintf(pRes->model[i],16,"%s",pItem->valuestring);
			}

		}
		dbcMsg_Rx->byRxValid = DBC_ERR_SUCCESS;
	}
}

static void _dbc_rx_delModel(char *pToken,uint8 fid,HPARA hPayload)
{

}
static void _dbc_rx_getModel(char *pToken,uint8 fid,HPARA hPayload)
{

}
static void _dbc_rx_getGuid(char *pToken,uint8 fid,HPARA hPayload)
{
	cJSON *pData,*pGuid,*pItem,*pAddr;
	DBC_Rxguid *pRes;
	uint32 i,num;
	TGuid *pGuidArray;

	CHECKPTR0(dbcMsg_Rx);
	if((dbcMsg_Rx->byRxValid==DBC_ERR_NULL) && (dbcMsg_Rx->byFid == fid)&&_cmp_token(dbcMsg_Rx->token,pToken))
	{
		pRes = (DBC_Rxguid*)dbcMsg_Rx->byData;
		pData = cJSON_GetObjectItem((cJSON *)hPayload,"body");
		if(cJSON_IsArray(pData))
		{
			num = cJSON_GetArraySize(pData);
			pRes->Count = num;
			pGuidArray = (TGuid*)(dbcMsg_Rx->byData + sizeof(DBC_Rxguid));
			pRes->item = pGuidArray;
			for (i=0;i<num;i++)
			{
				pItem = cJSON_GetArrayItem(pData,i);
				pGuid = cJSON_GetObjectItem(pItem,"guid");
				pAddr = cJSON_GetObjectItem(pItem,"addr");
				if(cJSON_IsString(pGuid) && cJSON_IsString(pAddr))
				{
					memcpy(pRes->item[i].addr,pAddr->valuestring,strlen(pAddr->valuestring));
					memcpy(pRes->item[i].guid,pGuid->valuestring,strlen(pGuid->valuestring));
				}
			}
			dbcMsg_Rx->wDatalen = sizeof(DBC_Rxguid) + num * sizeof(TGuid);
		}
		dbcMsg_Rx->byRxValid = DBC_ERR_SUCCESS;
	}
}

static void _dbc_rx_getRegister(char *pToken,uint8 fid,HPARA hPayload)
{
	CHECKPTR0(dbcMsg_Rx);
	if((dbcMsg_Rx->byRxValid==DBC_ERR_NULL) && (dbcMsg_Rx->byFid == fid)&&_cmp_token(dbcMsg_Rx->token,pToken))
	{
		dbcMsg_Rx->wDatalen=0;
		dbcMsg_Rx->byRxValid = DBC_ERR_SUCCESS;
	}
}
static void _dbc_rx_delRegister(char *pToken,uint8 fid,HPARA hPayload)
{
	CHECKPTR0(dbcMsg_Rx);
	if((dbcMsg_Rx->byRxValid==DBC_ERR_NULL) && (dbcMsg_Rx->byFid == fid)&&_cmp_token(dbcMsg_Rx->token,pToken))
	{
		dbcMsg_Rx->wDatalen=0;
		dbcMsg_Rx->byRxValid = DBC_ERR_SUCCESS;
	}
}
#if 0
static void _dbc_rx_setReal(char *pToken,uint8 fid,HPARA hPayload)
{
	CHECKPTR0(dbcMsg_Rx);
	if((dbcMsg_Rx->byRxValid==DBC_ERR_NULL) && (dbcMsg_Rx->byFid == fid)&&_cmp_token(dbcMsg_Rx->token,pToken))
	{
		dbcMsg_Rx->wDatalen=0;
		dbcMsg_Rx->byRxValid = DBC_ERR_SUCCESS;
	}
}
#endif // 0
#if 0
static void _dbc_rx_setFrozen(char *pToken,uint8 fid,HPARA hPayload)
{
	CHECKPTR0(dbcMsg_Rx);
	if((dbcMsg_Rx->byRxValid==DBC_ERR_NULL) && (dbcMsg_Rx->byFid == fid)&&_cmp_token(dbcMsg_Rx->token,pToken))
	{
		dbcMsg_Rx->wDatalen=0;
		dbcMsg_Rx->byRxValid = DBC_ERR_SUCCESS;
	}
}
#endif // 0
#if 0
static void _dbc_rx_getReal(char *pToken,uint8 fid,HPARA hPayload)
{
	CHECKPTR0(dbcMsg_Rx);
	if((dbcMsg_Rx->byRxValid==DBC_ERR_NULL) && (dbcMsg_Rx->byFid == fid)&&_cmp_token(dbcMsg_Rx->token,pToken))
	{
		dbcMsg_Rx->wDatalen=0;
		dbcMsg_Rx->byRxValid = DBC_ERR_SUCCESS;
	}
}
#endif // 0

static void _dbc_rx_getFrozen(char *pToken,uint8 fid,HPARA hPayload)
{
	CHECKPTR0(dbcMsg_Rx);
	if((dbcMsg_Rx->byRxValid==DBC_ERR_NULL) && (dbcMsg_Rx->byFid == fid)&&_cmp_token(dbcMsg_Rx->token,pToken))
	{
		dbcMsg_Rx->wDatalen=0;
		dbcMsg_Rx->byRxValid = DBC_ERR_SUCCESS;
	}
}

#if 0
static void _dbc_rx_setSoe(char *pToken,uint8 fid,HPARA hPayload)
{
	CHECKPTR0(dbcMsg_Rx);
	if((dbcMsg_Rx->byRxValid==DBC_ERR_NULL) && (dbcMsg_Rx->byFid == fid)&&_cmp_token(dbcMsg_Rx->token,pToken))
	{
		dbcMsg_Rx->wDatalen=0;
		dbcMsg_Rx->byRxValid = DBC_ERR_SUCCESS;	
	}
}
#endif // 0
static void _dbc_rx_getSoe(char *pToken,uint8 fid,HPARA hPayload)
{
	CHECKPTR0(dbcMsg_Rx);
	if((dbcMsg_Rx->byRxValid==DBC_ERR_NULL) && (dbcMsg_Rx->byFid == fid)&&_cmp_token(dbcMsg_Rx->token,pToken))
	{
		dbcMsg_Rx->wDatalen=0;
		dbcMsg_Rx->byRxValid = DBC_ERR_SUCCESS;
	}
}
static void _dbc_rx_setSubEvt(char *pToken,uint8 fid,HPARA hPayload)
{
	CHECKPTR0(dbcMsg_Rx);
	if((dbcMsg_Rx->byRxValid==DBC_ERR_NULL) && (dbcMsg_Rx->byFid == fid)&&_cmp_token(dbcMsg_Rx->token,pToken))
	{
		dbcMsg_Rx->wDatalen=0;
		dbcMsg_Rx->byRxValid = DBC_ERR_SUCCESS;
	}
}
static void _dbc_rx_setSoeSta(char *pToken,uint8 fid,HPARA hPayload)
{
	CHECKPTR0(dbcMsg_Rx);
	if((dbcMsg_Rx->byRxValid==DBC_ERR_NULL) && (dbcMsg_Rx->byFid == fid)&&_cmp_token(dbcMsg_Rx->token,pToken))
	{
		dbcMsg_Rx->wDatalen=0;
		dbcMsg_Rx->byRxValid = DBC_ERR_SUCCESS;
	}
}
static void _dbc_rx_getSoeSta(char *pToken,uint8 fid,HPARA hPayload)
{
	CHECKPTR0(dbcMsg_Rx);
	if((dbcMsg_Rx->byRxValid==DBC_ERR_NULL) && (dbcMsg_Rx->byFid == fid)&&_cmp_token(dbcMsg_Rx->token,pToken))
	{
		dbcMsg_Rx->wDatalen=0;
		dbcMsg_Rx->byRxValid = DBC_ERR_SUCCESS;
	}
}
static void _dbc_rx_setParam(char *pToken,uint8 fid,HPARA hPayload)
{
	CHECKPTR0(dbcMsg_Rx);
	if((dbcMsg_Rx->byRxValid==DBC_ERR_NULL) && (dbcMsg_Rx->byFid == fid)&&_cmp_token(dbcMsg_Rx->token,pToken))
	{
		dbcMsg_Rx->wDatalen=0;
		dbcMsg_Rx->byRxValid = DBC_ERR_SUCCESS;
	}
}
static void _dbc_rx_getParam(char *pToken,uint8 fid,HPARA hPayload)
{
	CHECKPTR0(dbcMsg_Rx);
	if((dbcMsg_Rx->byRxValid==DBC_ERR_NULL) && (dbcMsg_Rx->byFid == fid)&&_cmp_token(dbcMsg_Rx->token,pToken))
	{
		dbcMsg_Rx->wDatalen=0;
		dbcMsg_Rx->byRxValid = DBC_ERR_SUCCESS;
	}
}
static void _dbc_rx_delParam(char *pToken,uint8 fid,HPARA hPayload)
{
	CHECKPTR0(dbcMsg_Rx);
	if((dbcMsg_Rx->byRxValid==DBC_ERR_NULL) && (dbcMsg_Rx->byFid == fid)&&_cmp_token(dbcMsg_Rx->token,pToken))
	{
		dbcMsg_Rx->wDatalen=0;
		dbcMsg_Rx->byRxValid = DBC_ERR_SUCCESS;
	}
}
static void _dbc_rx_setChildModel(char *pToken,uint8 fid,HPARA hPayload)
{
	CHECKPTR0(dbcMsg_Rx);
	if((dbcMsg_Rx->byRxValid==DBC_ERR_NULL) && (dbcMsg_Rx->byFid == fid)&&_cmp_token(dbcMsg_Rx->token,pToken))
	{
		dbcMsg_Rx->wDatalen=0;
		dbcMsg_Rx->byRxValid = DBC_ERR_SUCCESS;
	}
}
static void _dbc_rx_delChildModel(char *pToken,uint8 fid,HPARA hPayload)
{
	CHECKPTR0(dbcMsg_Rx);
	if((dbcMsg_Rx->byRxValid==DBC_ERR_NULL) && (dbcMsg_Rx->byFid == fid)&&_cmp_token(dbcMsg_Rx->token,pToken))
	{
		dbcMsg_Rx->wDatalen=0;
		dbcMsg_Rx->byRxValid = DBC_ERR_SUCCESS;
	}
}
static void _dbc_rx_getAppDev(char *pToken,uint8 fid,HPARA hPayload)
{
	CHECKPTR0(dbcMsg_Rx);
	if((dbcMsg_Rx->byRxValid==DBC_ERR_NULL) && (dbcMsg_Rx->byFid == fid)&&_cmp_token(dbcMsg_Rx->token,pToken))
	{
		dbcMsg_Rx->wDatalen=0;
		dbcMsg_Rx->byRxValid = DBC_ERR_SUCCESS;
	}
}
static void _dbc_rx_repUpRegister(uint8 fid,HPARA hPayload)
{
}
static void _dbc_rx_repDelRegister(uint8 fid,HPARA hPayload)
{
}
static void _dbc_rx_repUpEvtRpt(uint8 fid,HPARA hPayload)
{
}
static void _dbc_rx_repUpParam(uint8 fid,HPARA hPayload)
{
}
static void _dbc_rx_repDelParam(uint8 fid,HPARA hPayload)
{
}
static void _dbc_rx_getDevStatus(uint8 fid,HPARA hPayload)
{
	TDBCJsnHead jsnHead;
	cJSON *pORoot,*pOBody,*pOData,*pOItem,*pOBody1;
	cJSON *pIBody,*pIData,*pIItem;
	cJSON *pIDev,*pIName,*pIModel;
	uint32 value;
	TTime tTime;
	char sztmp[32];
	uint32 i,num;

	GetTime(&tTime);
	jsnHead.nfid = DBC_FID_GET_DEVSTATUS;
	jsnHead.jsn_token.byType = TOKEN_STRING;
	_dbc_make_token(jsnHead.jsn_token.szToken);
	pORoot = _dbc_create_PayLoadHead(&jsnHead);
	if (NULL == pORoot)
		return;
	pOBody = cJSON_CreateArray();
	if(pOBody)
	{
		cJSON_AddItemToObject(pORoot,"body",pOBody);

		pIBody = cJSON_GetObjectItem((cJSON *)hPayload,"body");
		if(cJSON_IsArray(pIBody))
		{
			num = cJSON_GetArraySize(pIBody);
			for (i=0;i<num;i++)
			{
				//IN
				pIData = cJSON_GetArrayItem(pIBody,i);

				pIModel = cJSON_GetObjectItem(pIData,"model");
				pIDev = cJSON_GetObjectItem(pIData,"dev");
				pIName = cJSON_GetObjectItem(pIData,"name");
				
				if(cJSON_IsString(pIDev) && cJSON_IsString(pIModel) && cJSON_IsArray(pIName))
				{
					pOData = cJSON_CreateObject();
					if(NULL == pOData)
						continue;
					cJSON_AddItemToArray(pOBody,pOData);
					cJSON_AddStringToObject(pOData,"model",pIModel->valuestring);
					cJSON_AddStringToObject(pOData,"dev",pIDev->valuestring);
					
					pOItem = cJSON_CreateArray();
					if(pOItem == NULL)
						continue;
					cJSON_AddItemToObject(pOData,"body",pOItem);
					cJSON_ArrayForEach(pIItem, pIName) 
					{
						if(fGetDevStatus)
						{
							value = fGetDevStatus(pIDev->valuestring,pIItem->valuestring);
							if(value != 0xFF)
							{
								pOBody1 = cJSON_CreateObject();
								if(pOBody1)
								{
									cJSON_AddItemToArray(pOItem,pOBody1);
									cJSON_AddStringToObject(pOBody1,"name",pIData->valuestring);
									snprintf(sztmp,sizeof(sztmp),"%d",value?1:0);
									cJSON_AddStringToObject(pOBody1,"val",sztmp);
									snprintf(sztmp,sizeof(sztmp),"%04d-%02d-%02dT%02d:%02d:%02d.%03d+0800", tTime.wYear, tTime.Mon, tTime.Day, tTime.Hour, tTime.Min, tTime.Sec, tTime.wMSec);
									cJSON_AddStringToObject(pOBody1,"timestamp",sztmp);
								}
							}
						}
					}
				}
			}
		}
	}
	_dbc_brd_Information(&jsnHead,pORoot,1000,NULL,NULL);
	cJSON_Delete(pORoot);
}
///////////////////////////////////////////////////////////////
//	函 数 名 : _dbc_rx_monitor
//	函数功能 : 数据中心接收处理函数
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月1日
//	返 回 值 : void
//	参数说明 : szfid 接口功能字段 hPayLoad 数据区
///////////////////////////////////////////////////////////////
static void _dbc_rx_monitor(char *pToken,char *szfid,HPARA hPayLoad)
{
    uint8 fid = _dbc_GetfidValue(szfid);

	switch(fid)
	{
	case DBC_FID_ONLINE:			_dbc_rx_Online(hPayLoad);					break;
	case DBC_FID_GET_VER:			_dbc_rx_GetVersion(pToken,fid,hPayLoad);	break;
	case DBC_FID_SET_SUB:			_dbc_rx_SetSubscribe(pToken,fid,hPayLoad);	break;
	case DBC_FID_NOTIFY_UPD:		_dbc_rx_NotifyUpdate(fid,hPayLoad);			break;
    case DBC_FID_RD_DATA:			_dbc_rx_ReadData(pToken,fid,hPayLoad);		break;
	case DBC_FID_WR_DATA:			_dbc_rx_WriteData(pToken,fid,hPayLoad);		break;
	case DBC_FID_DEL_NORMAL_DATA:	_dbc_rx_DelNormalData(pToken,fid,hPayLoad);	break;
	case DBC_FID_RD_REC_BEGIN:		_dbc_rx_ReadRecordBegin(pToken,fid,hPayLoad);break;
	case DBC_FID_RD_REC_STEP:		_dbc_rx_ReadRecordStep(pToken,fid,hPayLoad);break;
	case DBC_FID_RD_REC_END:		_dbc_rx_ack(pToken,fid,hPayLoad);          	break;
	case DBC_FID_UPD_REC:           _dbc_rx_ack(pToken,fid,hPayLoad);			break;
	case DBC_FID_INS_REC:			_dbc_rx_ack(pToken,fid,hPayLoad);			break;
	case DBC_FID_GET_SAVECOUNT:     _dbc_rx_GetSaveCount(pToken,fid,hPayLoad);	break;
	case DBC_FID_ADD_USERDIC:		_dbc_rx_AddUserDic(pToken,fid,hPayLoad);	break;
	//-------------配电业务接口-------------
	case DBC_FID_GET_MODELSCH:		_dbc_rx_getModelSch(pToken,fid,hPayLoad);	break;
	case DBC_FID_SET_MODEL:			_dbc_rx_ack(pToken,fid,hPayLoad);			break;
	case DBC_FID_DEL_MODEL:			_dbc_rx_delModel(pToken,fid,hPayLoad);		break;
	case DBC_FID_GET_MODEL:			_dbc_rx_getModel(pToken,fid,hPayLoad);		break;
	case DBC_FID_GET_GUID:			_dbc_rx_getGuid(pToken,fid,hPayLoad);		break;
	case DBC_FID_SET_REGISTER:		_dbc_rx_ack(pToken,fid,hPayLoad);			break;
	case DBC_FID_GET_REGISTER:		_dbc_rx_getRegister(pToken,fid,hPayLoad);	break;
	case DBC_FID_DEL_REGISTER:		_dbc_rx_delRegister(pToken,fid,hPayLoad);	break;
	case DBC_FID_SET_REAL:			_dbc_rx_ack(pToken,fid,hPayLoad);			break;
	case DBC_FID_SET_FROZEN:		_dbc_rx_ack(pToken,fid,hPayLoad);			break;
	case DBC_FID_GET_REAL:			_dbc_rx_ack(pToken,fid,hPayLoad);			break;
	case DBC_FID_GET_FROZEN:		_dbc_rx_getFrozen(pToken,fid,hPayLoad);		break;
	case DBC_FID_SET_SOE:			_dbc_rx_ack(pToken,fid,hPayLoad);			break;
	case DBC_FID_GET_SOE:			_dbc_rx_getSoe(pToken,fid,hPayLoad);		break;
	case DBC_FID_SET_SUBEVT:		_dbc_rx_setSubEvt(pToken,fid,hPayLoad);		break;
	case DBC_FID_SET_SOESTA:		_dbc_rx_setSoeSta(pToken,fid,hPayLoad);		break;
	case DBC_FID_GET_SOESTA:		_dbc_rx_getSoeSta(pToken,fid,hPayLoad);		break;
	case DBC_FID_SET_PARAM:			_dbc_rx_setParam(pToken,fid,hPayLoad);		break;
	case DBC_FID_GET_PARAM:			_dbc_rx_getParam(pToken,fid,hPayLoad);		break;
	case DBC_FID_DEL_PARAM:			_dbc_rx_delParam(pToken,fid,hPayLoad);		break;
	case DBC_FID_SET_CHILDMODEL:	_dbc_rx_setChildModel(pToken,fid,hPayLoad);	break;
	case DBC_FID_DEL_CHILDMODEL:	_dbc_rx_delChildModel(pToken,fid,hPayLoad);	break;
	case DBC_FID_GET_APPDEV:		_dbc_rx_getAppDev(pToken,fid,hPayLoad);		break;
	case DBC_FID_REP_UPREGISTER:	_dbc_rx_repUpRegister(fid,hPayLoad);		break;
	case DBC_FID_REP_DELREGISTER:	_dbc_rx_repDelRegister(fid,hPayLoad);		break;
	case DBC_FID_REP_UPEVTRPT:		_dbc_rx_repUpEvtRpt(fid,hPayLoad);			break;
	case DBC_FID_REP_UPPARAM:		_dbc_rx_repUpParam(fid,hPayLoad);			break;
	case DBC_FID_REP_DELPARAM:		_dbc_rx_repDelParam(fid,hPayLoad);			break;
	case DBC_FID_GET_DEVSTATUS:     _dbc_rx_getDevStatus(fid,hPayLoad);			break; 
	}
}

static void dbcMsg_CallBack(char *topic, void *payload, uint32 payloadlen)
{
	cJSON *pRoot=NULL;
	cJSON *pItem=NULL;
	char **parse = NULL;
	int funcNum = 0,i;

#if EN_ZLOG
	log_mqtt(topic,payload);
#endif
	if (mosquitto_sub_topic_tokenise(topic, &parse, &funcNum) != (int)MOSQ_ERR_SUCCESS)
		return ;
	if(funcNum < 5)
		goto _exit;
	for (i=1;i<funcNum;i++)
	{//第一个parse为null,后面的不应为null
		if(NULL == parse[i])
			goto _exit;
	}
	if(strcmp(parse[3],"S-datacenter")&&(strcmp(parse[3],"S-dataservice")))
		goto _exit;
	if (strcmp(parse[4],"F-GetDevStatus") == 0)
		memcpy(dstAppName,parse[2],strlen(parse[2]));
	pRoot = cJSON_Parse(payload);
	if(NULL == pRoot)
		goto _exit;
	pItem = cJSON_GetObjectItem(pRoot,"token");
	if(!cJSON_IsString(pItem))
		goto _exit;
	_dbc_rx_monitor(pItem->valuestring,parse[4],pRoot);
_exit:
	if(parse)
	{
		if (mosquitto_sub_topic_tokens_free(&parse, funcNum) != (int)MOSQ_ERR_SUCCESS)
			Trace("Reversal free err");
	}
	if(pRoot)
		cJSON_Delete(pRoot);
}

static void _dbc_make_token(char *pData)
{
	sprintf(pData,"%d",_datacenter_token_value++);
}

static HPARA _dbc_create_PayLoadHead(TDBCJsnHead *pHead)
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

static BOOL _dbc_make_PushTopic(uint8 fid,char *srcname,char *topic,uint8 topiclen)
{
	char fidName[50] = {0};

    if( _dbc_GetfidName(fid,fidName) )
	{
		if(fid < DBC_FID_DATACENTER)
			snprintf(topic,topiclen,"/sys.dbc/%s/S-datacenter/%s",srcname,fidName);
		else if(fid < DBC_FID_BRD)
			snprintf(topic,topiclen,"/sys.dbc/%s/S-dataservice/%s",srcname,fidName);
		else if(fid < DBC_FID_GET)
			snprintf(topic,topiclen,"/sys.brd/%s/S-dataservice/%s",srcname,fidName);
		else
			snprintf(topic,topiclen,"/%s/%s/S-dataservice/%s",dstAppName,srcname,fidName);
		return TRUE;
	}
	return FALSE;
}

static void _dbc_mqtt_PushMessage(TDBCJsnHead *pHead,cJSON *pRoot)
{
	char *p = NULL;
	char topic[128];
	p = cJSON_PrintUnformatted(pRoot);
	if(p)
	{
		if(_dbc_make_PushTopic(pHead->nfid,szAppName,topic,128))
		{
#if EN_ZLOG
			log_mqtt(topic,p);
#endif
			mqtt_Publish(topic,(uint8 *)p,strlen(p));
			//			json_Trace(topic,p);
		}
		cJSON_free(p);
	}
}

static uint8 _dbc_req_Information(TDBCJsnHead *pHead,cJSON *pRoot,uint32 dwMaxDelay,uint8 *pReponseData,uint16 *pwLen)
{
	uint8 res = DBC_ERR_FAIL;
#define TIMER_LOOP	10
	
	CHECKPTR(dbcMsg_Rx,DBC_ERR_FAIL);
	os_SEM_P(_PV_dataCenter);
	dbcMsg_Rx->byRxValid	= DBC_ERR_NULL;
	dbcMsg_Rx->byFid = pHead->nfid;
	dbcMsg_Rx->wDatalen = 0;
	memcpy(dbcMsg_Rx->token,pHead->jsn_token.szToken,MQTT_TOKEN_LEN);
	memset(dbcMsg_Rx->byData,0,sizeof(dbcMsg_Rx->byData));

    _dbc_mqtt_PushMessage(pHead,pRoot);

	while (dwMaxDelay>TIMER_LOOP)
	{
		if((dbcMsg_Rx->byRxValid == DBC_ERR_SUCCESS)||(dbcMsg_Rx->byRxValid == DBC_ERR_BREAK))
		{
			if(pReponseData)
			{
				if((*pwLen) < (uint16)dbcMsg_Rx->wDatalen)
				{
					Trace("dbc rx %d buffer not enough %d / %d !",pHead->nfid,(*pwLen),dbcMsg_Rx->wDatalen);
					res = DBC_ERR_BREAK;
				}
				else
					(*pwLen) = (uint16)dbcMsg_Rx->wDatalen;
				memcpy(pReponseData,dbcMsg_Rx->byData,(*pwLen));
			}
			break;
		}
		else if(dbcMsg_Rx->byRxValid == DBC_ERR_FAIL)
			break;
		os_Sleep(TIMER_LOOP);
		dwMaxDelay -= TIMER_LOOP;
	}
	if(dbcMsg_Rx->byRxValid != DBC_ERR_NULL)
		res = dbcMsg_Rx->byRxValid ;
	os_SEM_V(_PV_dataCenter);
	return res;
}

static uint8 _dbc_brd_Information(TDBCJsnHead *pHead,cJSON *pRoot,uint32 dwMaxDelay,uint8 *pReponseData,uint16 *pwLen)
{
//	CHECKPTR(dbcMsg_Rx,DBC_ERR_FAIL);
//	os_SEM_P(_PV_dataCenter);
//	dbcMsg_Rx->byRxValid	= DBC_ERR_NULL;
//	dbcMsg_Rx->byFid = pHead->nfid;
//	dbcMsg_Rx->wDatalen = 0;
//	memset(dbcMsg_Rx->byData,0,sizeof(dbcMsg_Rx->byData));
    _dbc_mqtt_PushMessage(pHead,pRoot);
//	os_SEM_V(_PV_dataCenter);
	return DBC_ERR_SUCCESS;
}

static BOOL _dbc_get_GetVersion(TDBCJsnHead *pHead,uint8 *pOutData,uint16 wMaxLen)
{
	cJSON *pRoot = NULL;
	uint16 len = wMaxLen;
	BOOL bRc = FALSE;

	pRoot = _dbc_create_PayLoadHead(pHead);
	CHECKPTR(pRoot,FALSE);
	if(_dbc_req_Information(pHead,pRoot,1000,pOutData,&len) == DBC_ERR_SUCCESS)
		bRc = TRUE;
	cJSON_Delete(pRoot);
	return bRc;
}

BOOL dataCenter_GetVersion(uint8 *pOutData,uint16 wMaxLen)
{
	TDBCJsnHead jsnHead={0};

	jsnHead.nfid = DBC_FID_GET_VER;
	jsnHead.jsn_token.byType = 2;
	_dbc_make_token(jsnHead.jsn_token.szToken);
	if( _dbc_get_GetVersion(&jsnHead,pOutData,wMaxLen) )
	{
		return TRUE;
	}
	return FALSE;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : _dbc_set_SetSubscribe
//	函数功能 : 数据中心订阅设置
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2025年1月11日
//	返 回 值 : void
//	参数说明 : pHead 消息体相关参数 pOutData 返回数据存储区
///////////////////////////////////////////////////////////////
static BOOL _dbc_set_SetSubscribe(TDBCJsnHead *pHead,DBC_SETSUBSCRIBE_T *pSubs,uint8 *pOutData,uint16 wMaxLen)
{
	cJSON *pRoot = NULL;
	cJSON *pData = NULL;
	cJSON *pPara = NULL;
	cJSON *pItem = NULL;
	cJSON *pClass= NULL;
	uint16 len = wMaxLen;
	BOOL bRc = FALSE;
	uint8 i,j;

	if(pSubs->num == 0)
		return FALSE;
	pRoot = _dbc_create_PayLoadHead(pHead);
	CHECKPTR(pRoot,FALSE);
	pData = cJSON_CreateObject();
	CHECKGOTO(pData,NULL,_exit);
	cJSON_AddItemToObject(pRoot,"data",pData);
	pPara = cJSON_CreateArray();
	CHECKGOTO(pPara,NULL,_exit);
	cJSON_AddItemToObject(pData,"subparam",pPara);
    for(i=0; i<pSubs->num; i++)
	{
		pItem = cJSON_CreateObject();
		CHECKGOTO(pItem,NULL,_exit);
		cJSON_AddItemToArray(pPara,pItem);
		sprintf(pHead->jsn_metid,"%d",pSubs->params[i].metid);
		cJSON_AddStringToObject(pItem,"metid",pHead->jsn_metid);
		pClass = cJSON_CreateArray();
        CHECKGOTO(pClass,NULL,_exit);
		cJSON_AddItemToObject(pItem,"idclass",pClass);
		for(j=0; (j<pSubs->params[i].classnum)&&(j<ArraySize(pSubs->params[i].idclass)); j++)
		{
			sprintf(pHead->jsn_idclass,"%d",pSubs->params[i].idclass[j]);
			cJSON_AddItemToArray(pClass,cJSON_CreateString(&pHead->jsn_idclass[0]));
		}
	}
	if(DBC_ERR_SUCCESS == _dbc_req_Information(pHead,pRoot,1000,pOutData,&len))
	    bRc = TRUE;
_exit:
	cJSON_Delete(pRoot);
	return bRc;
}

BOOL dataCenter_SetSubscribe(DBC_SETSUBSCRIBE_T *pSubscribe,uint8 *pOutData,uint16 wMaxLen)
{
	TDBCJsnHead jsnHead={0};
	uint8 i;

	jsnHead.nfid = DBC_FID_SET_SUB;
	jsnHead.jsn_token.byType = 2;
	_dbc_make_token(jsnHead.jsn_token.szToken);

	for(i = 0; i < 2; i++)
	{
		if( _dbc_set_SetSubscribe(&jsnHead,pSubscribe,pOutData,wMaxLen) )
		{
			return TRUE;
		}
	}
	return FALSE;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : _dbc_rd_ReadNormalData
//	函数功能 : 数据中心读普通数据
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月1日
//	返 回 值 : void
//	参数说明 : pHead 消息体相关参数 pOutData 返回数据存储区
///////////////////////////////////////////////////////////////
static BOOL _dbc_rd_ReadNormalData(TDBCJsnHead *pHead,uint8 *pOutData,uint16 wMaxLen)
{
	cJSON *pRoot = NULL;
	cJSON *pData = NULL;
	cJSON *pReqq = NULL;
	cJSON *pItem = NULL;
	uint16 len = wMaxLen;
	BOOL bRc = FALSE;

	CHECKPTR(pOutData,FALSE);
	pRoot = _dbc_create_PayLoadHead(pHead);
	CHECKPTR(pRoot,FALSE);
	pData = cJSON_CreateObject();
	CHECKGOTO(pData,NULL,_exit);
	cJSON_AddItemToObject(pRoot,"data",pData);
	pReqq = cJSON_CreateArray();
	CHECKGOTO(pReqq,NULL,_exit);
	cJSON_AddItemToObject(pData,"reqdata",pReqq);
    pItem = cJSON_CreateObject();
	CHECKGOTO(pItem,NULL,_exit);
	cJSON_AddItemToArray(pReqq,pItem);
	cJSON_AddStringToObject(pItem,"metid",pHead->jsn_metid);
	cJSON_AddStringToObject(pItem,"afn",pHead->jsn_afn);
    cJSON_AddStringToObject(pItem,"dataid",pHead->jsn_dataid);
	if(DBC_ERR_SUCCESS == _dbc_req_Information(pHead,pRoot,1000,pOutData,&len))
		bRc = TRUE;
_exit:
	cJSON_Delete(pRoot);
	return bRc;
}

BOOL dataCenter_ReadNormalData(DBC_READDATA_T *pNormal,uint8 *pOutData,uint16 wMaxLen)
{
	TDBCJsnHead jsnHead={0};
	uint8 i;

	jsnHead.nfid = DBC_FID_RD_DATA;
	jsnHead.jsn_token.byType = 2;
	_dbc_make_token(jsnHead.jsn_token.szToken);
	sprintf(jsnHead.jsn_metid,"%d",pNormal->metid);
	sprintf(jsnHead.jsn_afn,"%02x",pNormal->afn);
	sprintf(jsnHead.jsn_dataid,"%08x",pNormal->dataid);

	for(i = 0; i < 1; i++)
	{
		if( _dbc_rd_ReadNormalData(&jsnHead,pOutData,wMaxLen) )
		{
			return TRUE;
		}
	}
	return FALSE;
}

BOOL dataCenter_mult_ReadNormalData(DBC_READDATA_T *pNormal,uint8 num,uint8 *pOutData,uint16 wMaxLen)
{
	TDBCJsnHead jsnHead={0};
	cJSON *pRoot = NULL;
	cJSON *pData = NULL;
	cJSON *pReqq = NULL;
	cJSON *pItem = NULL;
	uint16 len = wMaxLen;
	uint8 i;
	BOOL bRc = FALSE;
	
	if(num == 0)
		return FALSE;
	CHECKPTR(pNormal,FALSE);
	
	jsnHead.nfid = DBC_FID_RD_DATA;
	jsnHead.jsn_token.byType = 2;
	_dbc_make_token(jsnHead.jsn_token.szToken);
	
	CHECKPTR(pOutData,FALSE);
	pRoot = _dbc_create_PayLoadHead(&jsnHead);
	CHECKPTR(pRoot,FALSE);
	pData = cJSON_CreateObject();
	CHECKGOTO(pData,NULL,_exit);
	cJSON_AddItemToObject(pRoot,"data",pData);
	pReqq = cJSON_CreateArray();
	CHECKGOTO(pReqq,NULL,_exit);
	cJSON_AddItemToObject(pData,"reqdata",pReqq);
	for(i=0; i<num; i++)
	{
		pItem = cJSON_CreateObject();
		CHECKGOTO(pItem,NULL,_exit);
		cJSON_AddItemToArray(pReqq,pItem);
		
		memset(jsnHead.jsn_metid,0,sizeof(jsnHead.jsn_metid));
		memset(jsnHead.jsn_afn,0,sizeof(jsnHead.jsn_afn));
		memset(jsnHead.jsn_dataid,0,sizeof(jsnHead.jsn_dataid));
		sprintf(jsnHead.jsn_metid,"%d",pNormal->metid);
		sprintf(jsnHead.jsn_afn,"%02x",pNormal->afn);
		sprintf(jsnHead.jsn_dataid,"%08x",pNormal->dataid);
		pNormal++;
		
		cJSON_AddStringToObject(pItem,"metid",jsnHead.jsn_metid);
		cJSON_AddStringToObject(pItem,"afn",jsnHead.jsn_afn);
		cJSON_AddStringToObject(pItem,"dataid",jsnHead.jsn_dataid);
	}
	if(DBC_ERR_SUCCESS == _dbc_req_Information(&jsnHead,pRoot,1000,pOutData,&len))
	    bRc = TRUE;
_exit:
	cJSON_Delete(pRoot);
	return bRc;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _dbc_wr_WriteNormalData
//	函数功能 : 数据中心写普通数据
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月1日
//	返 回 值 : void
//	参数说明 : pHead 消息体相关参数 pOutData 返回数据存储区
///////////////////////////////////////////////////////////////
static BOOL _dbc_wr_WriteNormalData(TDBCJsnHead *pHead,uint8 *pOutData,uint16 wMaxLen)
{
	cJSON *pRoot = NULL;
	cJSON *pData = NULL;
	cJSON *pReqq = NULL;
	cJSON *pItem = NULL;
	uint16 len = wMaxLen;
	BOOL bRc = FALSE;

	pRoot = _dbc_create_PayLoadHead(pHead);
	CHECKPTR(pRoot,FALSE);
	pData = cJSON_CreateObject();
	CHECKGOTO(pData,NULL,_exit);
	cJSON_AddItemToObject(pRoot,"data",pData);
	pReqq = cJSON_CreateArray();
	CHECKGOTO(pReqq,NULL,_exit);
	cJSON_AddItemToObject(pData,"dataarray",pReqq);
    pItem = cJSON_CreateObject();
	CHECKGOTO(pItem,NULL,_exit);
	cJSON_AddItemToArray(pReqq,pItem);
	cJSON_AddStringToObject(pItem,"metid",pHead->jsn_metid);
	cJSON_AddStringToObject(pItem,"afn",pHead->jsn_afn);
    cJSON_AddStringToObject(pItem,"dataid",pHead->jsn_dataid);
    cJSON_AddStringToObject(pItem,"databuff",(char*)pHead->jsn_databuff);
	if(DBC_ERR_SUCCESS == _dbc_req_Information(pHead,pRoot,1000,pOutData,&len))
		bRc = TRUE;
_exit:
	cJSON_Delete(pRoot);
	return bRc;
}

BOOL dataCenter_WriteNormalData(DBC_WRITEDATA_T *pNormal,uint8 *pOutData,uint16 wMaxLen)
{
	TDBCJsnHead jsnHead={0};
	uint8 *pBuff = NULL;
	uint8 i;
	uint32 len;

	jsnHead.nfid = DBC_FID_WR_DATA;
	jsnHead.jsn_token.byType = 2;
	_dbc_make_token(jsnHead.jsn_token.szToken);
	sprintf(jsnHead.jsn_metid,"%d",pNormal->metid);
	sprintf(jsnHead.jsn_afn,"%02x",pNormal->afn);
	sprintf(jsnHead.jsn_dataid,"%08x",pNormal->dataid);
	pBuff = (uint8*)hex2string(pNormal->pdatabuff,(uint32)pNormal->datalen,&len);
	CHECKPTR(pBuff,FALSE);
	jsnHead.jsn_databuff = pBuff;
	for(i = 0; i < 2; i++)
	{
		if( _dbc_wr_WriteNormalData(&jsnHead,pOutData,wMaxLen) )
		{
			free(pBuff);
			return TRUE;
		}
	}
	free(pBuff);
	return FALSE;
}

BOOL dataCenter_mult_WriteNormalData(DBC_WRITEDATA_T *pNormal,uint8 num,uint8 *pOutData,uint16 wMaxLen)
{//写多个普通数据
	TDBCJsnHead jsnHead={0};
	cJSON *pRoot = NULL;
	cJSON *pData = NULL;
	cJSON *pReqq = NULL;
	cJSON *pItem = NULL;
	uint16 len = wMaxLen;
	uint8  Buff[2048]={0};
	uint8 i;
	BOOL bRc = FALSE;
	
	jsnHead.nfid = DBC_FID_WR_DATA;
	jsnHead.jsn_token.byType = 2;
	_dbc_make_token(jsnHead.jsn_token.szToken);
	
	pRoot = _dbc_create_PayLoadHead(&jsnHead);
	CHECKPTR(pRoot,FALSE);
	pData = cJSON_CreateObject();
	CHECKGOTO(pData,NULL,_exit);
	cJSON_AddItemToObject(pRoot,"data",pData);
	pReqq = cJSON_CreateArray();
	CHECKGOTO(pReqq,NULL,_exit);
	cJSON_AddItemToObject(pData,"dataarray",pReqq);
	for(i=0; i<num; i++)
	{
		pItem = cJSON_CreateObject();
		CHECKGOTO(pItem,NULL,_exit);
		cJSON_AddItemToArray(pReqq,pItem);	
		if(pNormal->datalen < sizeof(Buff)/2)
		{
			memset(jsnHead.jsn_metid,0,sizeof(jsnHead.jsn_metid));
			memset(jsnHead.jsn_afn,0,sizeof(jsnHead.jsn_afn));
			memset(jsnHead.jsn_dataid,0,sizeof(jsnHead.jsn_dataid));
			memset(Buff,0,sizeof(Buff));
			sprintf(jsnHead.jsn_metid,"%d",pNormal->metid);
			sprintf(jsnHead.jsn_afn,"%02x",pNormal->afn);
			sprintf(jsnHead.jsn_dataid,"%08x",pNormal->dataid);
			Oct2Str(pNormal->pdatabuff,pNormal->datalen,(char*)Buff,sizeof(Buff));
			
			cJSON_AddStringToObject(pItem,"metid",jsnHead.jsn_metid);
			cJSON_AddStringToObject(pItem,"afn",jsnHead.jsn_afn);
			cJSON_AddStringToObject(pItem,"dataid",jsnHead.jsn_dataid);
			cJSON_AddStringToObject(pItem,"databuff",(char*)Buff);
		}
		pNormal++;		
	}
	if(DBC_ERR_SUCCESS == _dbc_req_Information(&jsnHead,pRoot,1000,pOutData,&len))
		bRc = TRUE;
_exit:
	cJSON_Delete(pRoot);
	return bRc;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _dbc_del_DeleteNormalData
//	函数功能 : 数据中心删除普通数据
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月1日
//	返 回 值 : void
//	参数说明 : pHead 消息体相关参数 pOutData 返回数据存储区
///////////////////////////////////////////////////////////////
static BOOL _dbc_del_DeleteNormalData(TDBCJsnHead *pHead,uint8 *pOutData,uint16 wMaxLen)
{
	cJSON *pRoot = NULL;
	cJSON *pData = NULL;
	cJSON *pReqq = NULL;
	cJSON *pItem = NULL;
	uint16 len = wMaxLen;
	BOOL bRc = FALSE;

	pRoot = _dbc_create_PayLoadHead(pHead);
	CHECKPTR(pRoot,FALSE);
	pData = cJSON_CreateObject();
	CHECKGOTO(pData,NULL,_exit);
	cJSON_AddItemToObject(pRoot,"data",pData);
	pReqq = cJSON_CreateArray();
	CHECKGOTO(pReqq,NULL,_exit);
    cJSON_AddItemToObject(pData,"dataarray",pReqq);
    pItem = cJSON_CreateObject();
	CHECKGOTO(pItem,NULL,_exit);
	cJSON_AddItemToArray(pReqq,pItem);
	cJSON_AddStringToObject(pItem,"metid",pHead->jsn_metid);
	cJSON_AddStringToObject(pItem,"afn",pHead->jsn_afn);
    cJSON_AddStringToObject(pItem,"dataid",pHead->jsn_dataid);
	if(DBC_ERR_SUCCESS == _dbc_req_Information(pHead,pRoot,1000,pOutData,&len))
		bRc = TRUE;
_exit:
	cJSON_Delete(pRoot);
	return bRc;
}

BOOL dataCenter_DeleteNormalData(DBC_READDATA_T *pNormal,uint8 *pOutData,uint16 wMaxLen)
{
	TDBCJsnHead jsnHead={0};
	uint8 i;

	jsnHead.nfid = DBC_FID_DEL_NORMAL_DATA;
	jsnHead.jsn_token.byType = 2;
	_dbc_make_token(jsnHead.jsn_token.szToken);
	sprintf(jsnHead.jsn_metid,"%d",pNormal->metid);
	sprintf(jsnHead.jsn_afn,"%02x",pNormal->afn);
	sprintf(jsnHead.jsn_dataid,"%08x",pNormal->dataid);

	for(i = 0; i < 2; i++)
	{
		if( _dbc_del_DeleteNormalData(&jsnHead,pOutData,wMaxLen) )
		{
			return TRUE;
		}
	}
	return FALSE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _dbc_rd_ReadRecordBegin
//	函数功能 : 数据中心开始读记录型数据
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月1日
//	返 回 值 : void
//	参数说明 : pHead 消息体相关参数 pOutData 返回数据存储区
///////////////////////////////////////////////////////////////
static uint8 _dbc_rd_ReadRecordBegin(TDBCJsnHead *pHead,uint8 *pOutData,uint16 *len)
{
	cJSON *pRoot = NULL;
	cJSON *pData = NULL;
	cJSON *pArry = NULL;
	uint16 i;
	uint8 res = DBC_ERR_FAIL;

	CHECKPTR(pOutData,res);
	pRoot = _dbc_create_PayLoadHead(pHead);
	CHECKPTR(pRoot,res);
	pData = cJSON_CreateObject();
	CHECKGOTO(pData,NULL,_exit);
	cJSON_AddItemToObject(pRoot,"data",pData);
	cJSON_AddStringToObject(pData,"metid",pHead->jsn_metid);
	cJSON_AddStringToObject(pData,"afn",pHead->jsn_afn);
    cJSON_AddStringToObject(pData,"choice",pHead->jsn_choice);
	cJSON_AddStringToObject(pData,"from",pHead->jsn_from);
	cJSON_AddStringToObject(pData,"to",pHead->jsn_to);
	cJSON_AddStringToObject(pData,"orderby",pHead->jsn_order);
    pArry = cJSON_CreateArray();
	CHECKGOTO(pArry,NULL,_exit);
    cJSON_AddItemToObject(pData,"dataids",pArry);
    for(i=0; i<DBC_MAX_RECORD_ID_NUM; i++) {
        if(strlen(&pHead->jsn_ids[i][0]))
			cJSON_AddItemToArray(pArry,cJSON_CreateString(&pHead->jsn_ids[i][0]));
	}
	res = _dbc_req_Information(pHead,pRoot,1000,pOutData,len);
_exit:
	cJSON_Delete(pRoot);
	return res;
}

uint8 dataCenter_ReadRecordBegin(DBC_READRECORDBEGIN_T *pRecord,uint8 *pOutData,uint16 *len)
{
	TDBCJsnHead jsnHead={0};
	uint8 i;
	TTime timee;

	jsnHead.nfid = DBC_FID_RD_REC_BEGIN;
	jsnHead.jsn_token.byType = 2;
	_dbc_make_token(jsnHead.jsn_token.szToken);
	sprintf(jsnHead.jsn_metid,"%d",pRecord->metid);
	sprintf(jsnHead.jsn_afn,"%02x",pRecord->afn);
	sprintf(jsnHead.jsn_choice,"%d",pRecord->choice);
	switch(pRecord->choice)
	{
	default:
	case 1:
	case 2:
		Sec2Time(pRecord->tm_from,&timee);
		snprintf(jsnHead.jsn_from,sizeof(jsnHead.jsn_from),"%04d-%02d-%02dT%02d:%02d:%02d",
			timee.wYear, timee.Mon, timee.Day, timee.Hour, timee.Min, timee.Sec);
		Sec2Time(pRecord->tm_to,&timee);
		snprintf(jsnHead.jsn_to,sizeof(jsnHead.jsn_to),"%04d-%02d-%02dT%02d:%02d:%02d",
			timee.wYear, timee.Mon, timee.Day, timee.Hour, timee.Min, timee.Sec);
		break;
	case 3:
	case 4:
		snprintf(jsnHead.jsn_from,sizeof(jsnHead.jsn_from),"%d",pRecord->tm_from);
        snprintf(jsnHead.jsn_to,sizeof(jsnHead.jsn_to),"%d",pRecord->tm_to);
		break;
	case 5:
        snprintf(jsnHead.jsn_from,sizeof(jsnHead.jsn_from),"%08x",pRecord->tm_from);
        snprintf(jsnHead.jsn_to,sizeof(jsnHead.jsn_to),"%08x",pRecord->tm_to);
		break;
	}
	sprintf(jsnHead.jsn_order,"%d",pRecord->order);
	memset(jsnHead.jsn_ids,0,sizeof(jsnHead.jsn_ids));
	for(i=0; (i<pRecord->idnum) && (i<DBC_MAX_RECORD_ID_NUM); i++) {
		sprintf(&jsnHead.jsn_ids[i][0],"%08x",pRecord->dataids[i]);
	}
	return _dbc_rd_ReadRecordBegin(&jsnHead,pOutData,len);
}

static uint8 _dbc_rd_ReadRecordStep(TDBCJsnHead *pHead,uint8 *pOutData,uint16 *len)
{
	cJSON *pRoot = NULL;
	cJSON *pData = NULL;
	uint8 res = DBC_ERR_FAIL;

	pRoot = _dbc_create_PayLoadHead(pHead);
	CHECKPTR(pRoot,res);
	pData = cJSON_CreateObject();
	CHECKGOTO(pData,NULL,_exit);
	cJSON_AddItemToObject(pRoot,"data",pData);
	cJSON_AddStringToObject(pData,"dbhandle",pHead->jsn_handle);
	res = _dbc_req_Information(pHead,pRoot,1000,pOutData,len);
_exit:
	cJSON_Delete(pRoot);
	return res;
}

uint8 dataCenter_ReadRecordStep(char *pHandle,uint8 *pOutData,uint16 *len)
{
	TDBCJsnHead jsnHead={0};

	jsnHead.nfid = DBC_FID_RD_REC_STEP;
	jsnHead.jsn_token.byType = 2;
	_dbc_make_token(jsnHead.jsn_token.szToken);
	memcpy(jsnHead.jsn_handle,pHandle,min(strlen(pHandle),sizeof(jsnHead.jsn_handle)-1));
	return _dbc_rd_ReadRecordStep(&jsnHead,pOutData,len);
}

BOOL dataCenter_ReadRecordEnd(char *pHandle,uint8 *pOutData,uint16 wMaxLen)
{
	TDBCJsnHead jsnHead={0};

	jsnHead.nfid = DBC_FID_RD_REC_END;
	jsnHead.jsn_token.byType = 2;
	_dbc_make_token(jsnHead.jsn_token.szToken);
    memcpy(jsnHead.jsn_handle,pHandle,min(strlen(pHandle),sizeof(jsnHead.jsn_handle)-1));
	if(DBC_ERR_SUCCESS == _dbc_rd_ReadRecordStep(&jsnHead,pOutData,&wMaxLen) )
	{
		return TRUE;
	}
	return FALSE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _dbc_ins_InsertRecord
//	函数功能 : 数据中心写记录型数据
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月1日
//	返 回 值 : void
//	参数说明 : pHead 消息体相关参数 pOutData 返回数据存储区
///////////////////////////////////////////////////////////////
static BOOL _dbc_ins_InsertRecord(TDBCJsnHead *pHead,uint8 *pOutData,uint16 wMaxLen)
{
	cJSON *pRoot = NULL;
	cJSON *pData = NULL;
	cJSON *pArry = NULL;
	cJSON *pItem = NULL;
	uint16 len = wMaxLen;
	BOOL bRc = FALSE;

	pRoot = _dbc_create_PayLoadHead(pHead);
	CHECKPTR(pRoot,FALSE);
	pData = cJSON_CreateObject();
	CHECKGOTO(pData,NULL,_exit);
	cJSON_AddItemToObject(pRoot,"data",pData);
	pArry = cJSON_CreateArray();
	CHECKGOTO(pArry,NULL,_exit);
	cJSON_AddItemToObject(pData,"dataarray",pArry);
    pItem = cJSON_CreateObject();
	CHECKGOTO(pItem,NULL,_exit);
	cJSON_AddItemToArray(pArry,pItem);
	cJSON_AddStringToObject(pItem,"metid",pHead->jsn_metid);
	cJSON_AddStringToObject(pItem,"afn",pHead->jsn_afn);
    cJSON_AddStringToObject(pItem,"dataid",pHead->jsn_dataid);
	cJSON_AddStringToObject(pItem,"frozentime",pHead->jsn_from);
	cJSON_AddStringToObject(pItem,"crcaux",pHead->jsn_crcaux);
    cJSON_AddStringToObject(pItem,"databuff",(char*)pHead->jsn_databuff);
	if(DBC_ERR_SUCCESS == _dbc_req_Information(pHead,pRoot,1000,pOutData,&len))
	   bRc = TRUE;
_exit:
	cJSON_Delete(pRoot);
	return bRc;
}

BOOL dataCenter_InsertRecord(DBC_INSERTRECORD_T *pRecord,uint8 *pOutData,uint16 wMaxLen)
{
	TDBCJsnHead jsnHead={0};
	TTime timee;
	uint32 len = 0;
	uint8 i;
	uint8 *pBuff=NULL;
	BOOL bRc = FALSE;

	jsnHead.nfid = DBC_FID_INS_REC;
	jsnHead.jsn_token.byType = 2;
	_dbc_make_token(jsnHead.jsn_token.szToken);
	sprintf(jsnHead.jsn_metid,"%d",pRecord->metid);
	sprintf(jsnHead.jsn_afn,"%02x",pRecord->afn);
	sprintf(jsnHead.jsn_dataid,"%08x",pRecord->dataid);
	Sec2Time(pRecord->frozentime,&timee);
	snprintf(jsnHead.jsn_from,sizeof(jsnHead.jsn_from),"%04d-%02d-%02dT%02d:%02d:%02d",
		timee.wYear, timee.Mon, timee.Day, timee.Hour, timee.Min, timee.Sec);
	Oct2Str(pRecord->crcaux,6,jsnHead.jsn_crcaux,sizeof(jsnHead.jsn_crcaux));
	pBuff = (uint8*)hex2string(pRecord->pdatabuff,(uint32)pRecord->datalen,&len);
    CHECKPTR(pBuff,FALSE);
	jsnHead.jsn_databuff = pBuff;
	for(i = 0; i < 1; i++)
	{
		if( _dbc_ins_InsertRecord(&jsnHead,pOutData,wMaxLen) )
		{
			bRc = TRUE;
			break;
		}
	}
	free(pBuff);
	return bRc;
}

BOOL dataCenter_mult_InsertRecord(DBC_INSERTRECORD_T *pRecord,uint8 num,uint8 *pOutData,uint16 wMaxLen)
{//写多条记录数据
	TDBCJsnHead jsnHead={0};
	cJSON *pRoot = NULL;
	cJSON *pData = NULL;
	cJSON *pReqq = NULL;
	cJSON *pItem = NULL;
	uint16 len = wMaxLen;
	uint8  Buff[2048]={0};
	uint8 i;
	BOOL bRc = FALSE;
	TTime timee;
	
	jsnHead.nfid = DBC_FID_INS_REC;
	jsnHead.jsn_token.byType = 2;
	_dbc_make_token(jsnHead.jsn_token.szToken);
	
	pRoot = _dbc_create_PayLoadHead(&jsnHead);
	CHECKPTR(pRoot,FALSE);
	pData = cJSON_CreateObject();
	CHECKGOTO(pData,NULL,_exit);
	cJSON_AddItemToObject(pRoot,"data",pData);
	pReqq = cJSON_CreateArray();
	CHECKGOTO(pReqq,NULL,_exit);
	cJSON_AddItemToObject(pData,"dataarray",pReqq);
    for(i=0; i<num; i++)
	{
		pItem = cJSON_CreateObject();
		CHECKGOTO(pItem,NULL,_exit);
		cJSON_AddItemToArray(pReqq,pItem);	
		if(pRecord->datalen < sizeof(Buff)/2)
		{
			memset(Buff,0,sizeof(Buff));
			memset(jsnHead.jsn_metid,0,sizeof(jsnHead.jsn_metid));
			sprintf(jsnHead.jsn_metid,"%d",pRecord->metid);
			sprintf(jsnHead.jsn_afn,"%02x",pRecord->afn);
			sprintf(jsnHead.jsn_dataid,"%08x",pRecord->dataid);
			Sec2Time(pRecord->frozentime,&timee);
			snprintf(jsnHead.jsn_from,sizeof(jsnHead.jsn_from),"%04d-%02d-%02dT%02d:%02d:%02d",
				timee.wYear, timee.Mon, timee.Day, timee.Hour, timee.Min, timee.Sec);
			Oct2Str(pRecord->crcaux,6,jsnHead.jsn_crcaux,sizeof(jsnHead.jsn_crcaux));
			Oct2Str(pRecord->pdatabuff,(uint32)pRecord->datalen,(char *)Buff,sizeof(Buff));
			
			cJSON_AddStringToObject(pItem,"metid",jsnHead.jsn_metid);
			cJSON_AddStringToObject(pItem,"afn",jsnHead.jsn_afn);
			cJSON_AddStringToObject(pItem,"dataid",jsnHead.jsn_dataid);
			cJSON_AddStringToObject(pItem,"frozentime",jsnHead.jsn_from);
			cJSON_AddStringToObject(pItem,"crcaux",jsnHead.jsn_crcaux);
			cJSON_AddStringToObject(pItem,"databuff",(char*)Buff);
		}
		pRecord++;
	}
	if(DBC_ERR_SUCCESS == _dbc_req_Information(&jsnHead,pRoot,1000,pOutData,&len))
		bRc = TRUE;
_exit:
	cJSON_Delete(pRoot);
	return bRc;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : _dbc_up_UpdateRecord
//	函数功能 : 数据中心更新记录型数据
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月1日
//	返 回 值 : void
//	参数说明 : pHead 消息体相关参数 pOutData 返回数据存储区
///////////////////////////////////////////////////////////////
#if 1
static BOOL _dbc_up_UpdateRecord(TDBCJsnHead *pHead,uint8 *pOutData,uint16 wMaxLen)
{
	cJSON *pRoot = NULL;
	cJSON *pData = NULL;
	uint16 len = wMaxLen;
	BOOL bRc = FALSE;

	pRoot = _dbc_create_PayLoadHead(pHead);
	CHECKPTR(pRoot,FALSE);
	pData = cJSON_CreateObject();
	CHECKGOTO(pData,NULL,_exit);
	cJSON_AddItemToObject(pRoot,"data",pData);
	cJSON_AddStringToObject(pData,"metid",pHead->jsn_metid);
	cJSON_AddStringToObject(pData,"afn",pHead->jsn_afn);
    cJSON_AddStringToObject(pData,"dataid",pHead->jsn_dataid);
	cJSON_AddStringToObject(pData,"updatetype",pHead->jsn_updatetype);
	cJSON_AddStringToObject(pData,"updatefilter",pHead->jsn_updatefilter);
	cJSON_AddStringToObject(pData,"crcaux",pHead->jsn_crcaux);
	cJSON_AddStringToObject(pData,"databuff",(char*)pHead->jsn_databuff);
	if(DBC_ERR_SUCCESS == _dbc_req_Information(pHead,pRoot,1000,pOutData,&len))
		bRc = TRUE;
_exit:
	cJSON_Delete(pRoot);
	return bRc;
}
#endif

BOOL dataCenter_UpdateRecord(DBC_UPDATERECORD_T *pRecord,uint8 *pOutData,uint16 wMaxLen)
{
	TDBCJsnHead jsnHead={0};
	uint32 len = 0;
	uint8 i;
	TTime timee;
	uint8 *pBuff=NULL;

	jsnHead.nfid = DBC_FID_UPD_REC;
	jsnHead.jsn_token.byType = 2;
	_dbc_make_token(jsnHead.jsn_token.szToken);
	sprintf(jsnHead.jsn_metid,"%d",pRecord->metid);
	sprintf(jsnHead.jsn_afn,"%02x",pRecord->afn);
	sprintf(jsnHead.jsn_dataid,"%08x",pRecord->dataid);
	sprintf(jsnHead.jsn_updatetype,"%d",pRecord->updatetype);
	if(pRecord->updatetype == 1)
	{
		Sec2Time(pRecord->updatefilter,&timee);
		snprintf(jsnHead.jsn_updatefilter,sizeof(jsnHead.jsn_from),"%04d-%02d-%02dT%02d:%02d:%02d",
		timee.wYear, timee.Mon, timee.Day, timee.Hour, timee.Min, timee.Sec);
	}
	else
	{
        sprintf(jsnHead.jsn_updatefilter,"%d",pRecord->updatefilter);
	}
	pBuff = (uint8*)hex2string(pRecord->pdatabuff,(uint32)pRecord->datalen,&len);
    CHECKPTR(pBuff,FALSE);
	jsnHead.jsn_databuff = pBuff;

	for(i = 0; i < 1; i++)
	{
		if(DBC_ERR_SUCCESS == _dbc_up_UpdateRecord(&jsnHead,pOutData,wMaxLen) )
		{
			if (pBuff)
				free(pBuff);	
			return TRUE;
		}
	}
	if (pBuff)
		free(pBuff);
	return FALSE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _dbc_get_GetSaveCount
//	函数功能 : 数据中心获取存储记录条数
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月1日
//	返 回 值 : void
//	参数说明 : pHead 消息体相关参数 pOutData 返回数据存储区
///////////////////////////////////////////////////////////////
static BOOL _dbc_get_GetSaveCount(TDBCJsnHead *pHead,uint8 *pOutData,uint16 wMaxLen)
{
	cJSON *pRoot = NULL;
	cJSON *pData = NULL;
	uint16 len = wMaxLen;
	BOOL bRc = FALSE;

	CHECKPTR(pOutData,FALSE);
	pRoot = _dbc_create_PayLoadHead(pHead);
	CHECKPTR(pRoot,FALSE);
	pData = cJSON_CreateObject();
	CHECKGOTO(pData,NULL,_exit);
	cJSON_AddItemToObject(pRoot,"data",pData);
	cJSON_AddStringToObject(pData,"metid",pHead->jsn_metid);
	cJSON_AddStringToObject(pData,"afn",pHead->jsn_afn);
    cJSON_AddStringToObject(pData,"dataid",pHead->jsn_dataid);
	cJSON_AddStringToObject(pData,"choice",pHead->jsn_choice);
	cJSON_AddStringToObject(pData,"from",pHead->jsn_from);
	cJSON_AddStringToObject(pData,"to",pHead->jsn_to);
	if(DBC_ERR_SUCCESS == _dbc_req_Information(pHead,pRoot,1000,pOutData,&len))
		bRc = TRUE;
_exit:
	cJSON_Delete(pRoot);
	return bRc;
}

BOOL dataCenter_GetSaveCount(DBC_GETSAVECOUNT_T *pPara,uint8 *pOutData,uint16 wMaxLen)
{
	TDBCJsnHead jsnHead={0};
	uint8 i;
	TTime timee;

	jsnHead.nfid = DBC_FID_GET_SAVECOUNT;
	jsnHead.jsn_token.byType = 2;
	_dbc_make_token(jsnHead.jsn_token.szToken);
	sprintf(jsnHead.jsn_metid,"%d",pPara->metid);
	sprintf(jsnHead.jsn_afn,"%02x",pPara->afn);
	sprintf(jsnHead.jsn_dataid,"%08x",pPara->dataid);
	sprintf(jsnHead.jsn_choice,"%d",pPara->choice);
	Sec2Time(pPara->tm_from,&timee);
	snprintf(jsnHead.jsn_from,sizeof(jsnHead.jsn_from),"%04d-%02d-%02dT%02d:%02d:%02d",
		timee.wYear, timee.Mon, timee.Day, timee.Hour, timee.Min, timee.Sec);
	Sec2Time(pPara->tm_to,&timee);
	snprintf(jsnHead.jsn_to,sizeof(jsnHead.jsn_to),"%04d-%02d-%02dT%02d:%02d:%02d",
		timee.wYear, timee.Mon, timee.Day, timee.Hour, timee.Min, timee.Sec);

	for(i = 0; i < 3; i++)
	{
		if( _dbc_get_GetSaveCount(&jsnHead,pOutData,wMaxLen) )
		{
			return TRUE;
		}
	}
	return FALSE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _dbc_get_GetSupportNum
//	函数功能 : 数据中心获取存储记录最大深度
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月1日
//	返 回 值 : void
//	参数说明 : pHead 消息体相关参数 pOutData 返回数据存储区
///////////////////////////////////////////////////////////////
static BOOL _dbc_get_GetSupportNum(TDBCJsnHead *pHead,uint8 *pOutData,uint16 wMaxLen)
{
	cJSON *pRoot = NULL;
	cJSON *pData = NULL;
	uint16 len = wMaxLen;
	BOOL bRc = FALSE;

	CHECKPTR(pOutData,FALSE);
	pRoot = _dbc_create_PayLoadHead(pHead);
	CHECKPTR(pRoot,FALSE);
	pData = cJSON_CreateObject();
	CHECKGOTO(pData,NULL,_exit);
	cJSON_AddItemToObject(pRoot,"data",pData);
	cJSON_AddStringToObject(pData,"metid",pHead->jsn_metid);
	cJSON_AddStringToObject(pData,"afn",pHead->jsn_afn);
    cJSON_AddStringToObject(pData,"dataid",pHead->jsn_dataid);
	cJSON_AddStringToObject(pData,"choice",pHead->jsn_choice);
	cJSON_AddStringToObject(pData,"from",pHead->jsn_from);
	cJSON_AddStringToObject(pData,"to",pHead->jsn_to);
	if(DBC_ERR_SUCCESS == _dbc_req_Information(pHead,pRoot,1000,pOutData,&len))
		bRc = TRUE;
_exit:
	cJSON_Delete(pRoot);
	return bRc;
}

BOOL dataCenter_GetSupportNum(DBC_GETSUPPORTNUM_T *pPara,uint8 *pOutData,uint16 wMaxLen)
{
	TDBCJsnHead jsnHead={0};
	uint8 i;

	jsnHead.nfid = DBC_FID_GET_SUPPORTNUM;
	jsnHead.jsn_token.byType = 2;
	_dbc_make_token(jsnHead.jsn_token.szToken);
	sprintf(jsnHead.jsn_metid,"%d",pPara->metid);
	sprintf(jsnHead.jsn_afn,"%02x",pPara->afn);
	sprintf(jsnHead.jsn_dataid,"%08x",pPara->dataid);

	for(i = 0; i < 3; i++)
	{
		if( _dbc_get_GetSupportNum(&jsnHead,pOutData,wMaxLen) )
		{
			return TRUE;
		}
	}
	return FALSE;
}

static BOOL _dbc_set_SetSupportNum(TDBCJsnHead *pHead,uint8 *pOutData,uint16 wMaxLen)
{
	cJSON *pRoot = NULL;
	cJSON *pData = NULL;
	cJSON *pArry = NULL;
	cJSON *pItem = NULL;
	uint16 len = wMaxLen;
	BOOL bRc = FALSE;

	CHECKPTR(pOutData,FALSE);
	pRoot = _dbc_create_PayLoadHead(pHead);
	CHECKPTR(pRoot,FALSE);
	pData = cJSON_CreateObject();
	CHECKGOTO(pData,NULL,_exit);
	cJSON_AddItemToObject(pRoot,"data",pData);
	pArry = cJSON_CreateArray();
	CHECKGOTO(pArry,NULL,_exit);
    cJSON_AddItemToObject(pData,"diarray",pArry);
	pItem = cJSON_CreateObject();
	CHECKGOTO(pItem,NULL,_exit);
	cJSON_AddItemToArray(pArry,pItem);
	cJSON_AddStringToObject(pItem,"idclass",pHead->jsn_idclass);
	cJSON_AddStringToObject(pItem,"timeofend",pHead->jsn_timeofend);
	if(DBC_ERR_SUCCESS == _dbc_req_Information(pHead,pRoot,1000,pOutData,&len))
		bRc = TRUE;
_exit:
	cJSON_Delete(pRoot);
	return bRc;
}

BOOL dataCenter_SetSupportNum(uint8 idClass,uint16 timeofend,uint8 *pOutData,uint16 wMaxLen)
{
	TDBCJsnHead jsnHead={0};

	jsnHead.nfid = DBC_FID_SET_SUPPORTNUM;
	jsnHead.jsn_token.byType = 2;
	_dbc_make_token(jsnHead.jsn_token.szToken);
	sprintf(jsnHead.jsn_idclass,"%d",idClass);
	sprintf(jsnHead.jsn_timeofend,"%d",timeofend);

	if( _dbc_set_SetSupportNum(&jsnHead,pOutData,wMaxLen) )
	{
		return TRUE;
	}
	return FALSE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _dbc_init_FormatData
//	函数功能 : 数据中心数据初始化
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月1日
//	返 回 值 : void
//	参数说明 : pHead 消息体相关参数 pOutData 返回数据存储区
///////////////////////////////////////////////////////////////
static BOOL _dbc_init_FormatData(TDBCJsnHead *pHead,uint8 *pOutData,uint16 wMaxLen)
{
	cJSON *pRoot = NULL;
	uint16 len = wMaxLen;
	BOOL bRc = FALSE;

	pRoot = _dbc_create_PayLoadHead(pHead);
	CHECKPTR(pRoot,FALSE);
	if(DBC_ERR_SUCCESS == _dbc_req_Information(pHead,pRoot,1000,pOutData,&len))
		bRc = TRUE;
	cJSON_Delete(pRoot);
	return bRc;
}

BOOL dataCenter_FormatData(uint8 *pOutData,uint16 wMaxLen)
{
	TDBCJsnHead jsnHead={0};

	jsnHead.nfid = DBC_FID_FORMAT;
	jsnHead.jsn_token.byType = 2;
	_dbc_make_token(jsnHead.jsn_token.szToken);

	if( _dbc_init_FormatData(&jsnHead,pOutData,wMaxLen) )
	{
		return TRUE;
	}
	return FALSE;
}

static BOOL _dbc_del_DeleteData(TDBCJsnHead *pHead,uint8 *pOutData,uint16 wMaxLen)
{
	cJSON *pRoot = NULL;
	cJSON *pData = NULL;
	uint16 len = wMaxLen;
	BOOL bRc = FALSE;

	pRoot = _dbc_create_PayLoadHead(pHead);
	CHECKPTR(pRoot,FALSE);
	pData = cJSON_CreateObject();
	CHECKGOTO(pData,NULL,_exit);
	cJSON_AddItemToObject(pRoot,"data",pData);
	cJSON_AddStringToObject(pData,"idclass",pHead->jsn_idclass);
	if(DBC_ERR_SUCCESS == _dbc_req_Information(pHead,pRoot,1000,pOutData,&len))
	    bRc = TRUE;
_exit:
	cJSON_Delete(pRoot);
	return bRc;
}

BOOL dataCenter_DeleteData(uint8 idclass,uint8 *pOutData,uint16 wMaxLen)
{
	TDBCJsnHead jsnHead={0};

	jsnHead.nfid = DBC_FID_DEL_DATA;
	jsnHead.jsn_token.byType = 2;
	_dbc_make_token(jsnHead.jsn_token.szToken);
	sprintf(jsnHead.jsn_idclass,"%d",idclass);

	if( _dbc_del_DeleteData(&jsnHead,pOutData,wMaxLen) )
	{
		return TRUE;
	}
	return FALSE;
}

static BOOL _dbc_init_FactoryReset(TDBCJsnHead *pHead,uint8 *pOutData,uint16 wMaxLen)
{
	cJSON *pRoot = NULL;
	uint16 len = wMaxLen;
	BOOL bRc = FALSE;

	pRoot = _dbc_create_PayLoadHead(pHead);
	CHECKPTR(pRoot,FALSE);
	if(DBC_ERR_SUCCESS == _dbc_req_Information(pHead,pRoot,1000,pOutData,&len))
		bRc = TRUE;
	cJSON_Delete(pRoot);
	return bRc;
}

BOOL dataCenter_FactoryReset(uint8 *pOutData,uint16 wMaxLen)
{
	TDBCJsnHead jsnHead={0};

	jsnHead.nfid = DBC_FID_RST_FACTORY;
	jsnHead.jsn_token.byType = 2;
	_dbc_make_token(jsnHead.jsn_token.szToken);

	if( _dbc_init_FactoryReset(&jsnHead,pOutData,wMaxLen) )
	{
		return TRUE;
	}
	return FALSE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _dbc_add_AddUserDic
//	函数功能 : 数据中心添加扩展自定义字典信息
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月1日
//	返 回 值 : void
//	参数说明 : pHead 消息体相关参数 pOutData 返回数据存储区
///////////////////////////////////////////////////////////////
static BOOL _dbc_add_AddUserDic(TDBCJsnHead *pHead,const DBC_ADDUSERDIC_T *pPara,uint8 num,uint8 *pOutData,uint16 wMaxLen)
{
	cJSON *pRoot = NULL;
	cJSON *pData = NULL;
	cJSON *pReqq = NULL;
	cJSON *pItem = NULL;
	uint16 len = wMaxLen;
	char tmp[13];
	BOOL bRc = FALSE;
	uint8 i;

	pRoot = _dbc_create_PayLoadHead(pHead);
	CHECKPTR(pRoot,FALSE);
	pData = cJSON_CreateObject();
	CHECKGOTO(pData,NULL,_exit);
	cJSON_AddItemToObject(pRoot,"data",pData);
	pReqq = cJSON_CreateArray();
	CHECKGOTO(pReqq,NULL,_exit);
	cJSON_AddItemToObject(pData,"userdic",pReqq);
	for (i=0;i<num;i++,pPara++)
	{
		pItem = cJSON_CreateObject();
		if(NULL == pItem)
			continue;
		cJSON_AddItemToArray(pReqq,pItem);
		snprintf(tmp,sizeof(tmp),"%02x",pPara->afn);
		cJSON_AddStringToObject(pItem,"afn",tmp);
		snprintf(tmp,sizeof(tmp),"%08x",pPara->dataid);
		cJSON_AddStringToObject(pItem,"dataid",tmp);
		snprintf(tmp,sizeof(tmp),"%d",pPara->maxmetidnum);
		cJSON_AddStringToObject(pItem,"maxmetidnum",tmp);
		snprintf(tmp,sizeof(tmp),"%d",pPara->maxsavenum);
		cJSON_AddStringToObject(pItem,"maxsavenum",tmp);
		snprintf(tmp,sizeof(tmp),"%d",pPara->idclass);
		cJSON_AddStringToObject(pItem,"idclass",tmp);
		snprintf(tmp,sizeof(tmp),"%08x",pPara->exattr);
		cJSON_AddStringToObject(pItem,"exattr",tmp);
	}
	if(DBC_ERR_SUCCESS == _dbc_req_Information(pHead,pRoot,1000,pOutData,&len))
	    bRc = TRUE;
_exit:
	cJSON_Delete(pRoot);
	return bRc;
}

BOOL dataCenter_AddUserDic(const DBC_ADDUSERDIC_T *pPara,uint8 num,uint8 *pOutData,uint16 wMaxLen)
{
	TDBCJsnHead jsnHead={0};

	jsnHead.nfid = DBC_FID_ADD_USERDIC;
	jsnHead.jsn_token.byType = 2;
	_dbc_make_token(jsnHead.jsn_token.szToken);
	if( _dbc_add_AddUserDic(&jsnHead,pPara,num,pOutData,wMaxLen) )
	{
		return TRUE;
	}
	return FALSE;
}

static BOOL _dbc_del_DeleteUserDic(TDBCJsnHead *pHead,uint8 *pOutData,uint16 wMaxLen)
{
	cJSON *pRoot = NULL;
	uint16 len = wMaxLen;
	BOOL bRc = FALSE;

	CHECKPTR(pOutData,FALSE);
	pRoot = _dbc_create_PayLoadHead(pHead);
	CHECKPTR(pRoot,FALSE);
	if(DBC_ERR_SUCCESS == _dbc_req_Information(pHead,pRoot,1000,pOutData,&len))
	   bRc = TRUE;
	cJSON_Delete(pRoot);
	return bRc;
}

BOOL dataCenter_DeleteUserDic(DBC_DELUSERDIC_T *pPara,uint8 *pOutData,uint16 wMaxLen)
{
	TDBCJsnHead jsnHead;

	jsnHead.nfid = DBC_FID_DEL_USERDIC;
	jsnHead.jsn_token.byType = 2;
	_dbc_make_token(jsnHead.jsn_token.szToken);

	if( _dbc_del_DeleteUserDic(&jsnHead,pOutData,wMaxLen) )
	{
		return TRUE;
	}
	return FALSE;
}

//获取模型
BOOL dataCenter_getModelSch(HPARA hIn,HPARA hOut,uint16 *len)
{
	cJSON *pRoot = NULL;
	TDBCJsnHead jsnHead;
	BOOL bRc = FALSE;

	CHECKPTR(hOut,FALSE);
	jsnHead.nfid = DBC_FID_GET_MODELSCH;
	jsnHead.jsn_token.byType = TOKEN_STRING;
	_dbc_make_token(jsnHead.jsn_token.szToken);
	pRoot = _dbc_create_PayLoadHead(&jsnHead);
	CHECKPTR(pRoot,FALSE);
	if(DBC_ERR_SUCCESS == _dbc_req_Information(&jsnHead,pRoot,1000,hOut,len))
	    bRc = TRUE;
	cJSON_Delete(pRoot);
	return bRc;
}

static void _make_modelType(uint8 type,char *value,uint8 len)
{
	switch(type)
	{
	case MODEL_TYPE_FLOAT:	snprintf(value,len,"float");break;
	case MODEL_TYPE_STRING:	snprintf(value,len,"string");break;
	case MODEL_TYPE_INT:	snprintf(value,len,"int");break;
	case MODEL_TYPE_BOOL:	snprintf(value,len,"BOOL");break;
	default:				memset(value,0,len);break;
	}
}

BOOL dataCenter_setModel(HPARA hModel,HPARA hHody,uint32 num)
{
	cJSON *pRoot = NULL;
	cJSON *pBody = NULL;
	cJSON *pItem = NULL;
	DBC_Model *pModel = (DBC_Model *)hHody;
	TDBCJsnHead jsnHead;
	BOOL bRc = FALSE;
	char szTmp[12];
	uint16 len;
	uint32 i;

	CHECKPTR(hHody,FALSE);
	CHECKPTR(hModel,FALSE);
	jsnHead.nfid = DBC_FID_SET_MODEL;
	jsnHead.jsn_token.byType = TOKEN_STRING;
	_dbc_make_token(jsnHead.jsn_token.szToken);

	pRoot = _dbc_create_PayLoadHead(&jsnHead);
	CHECKPTR(pRoot,FALSE);
	cJSON_AddStringToObject(pRoot,"model",hModel);
	pBody = cJSON_CreateArray();
	if(pBody)
	{
		cJSON_AddItemToObject(pRoot,"body",pBody);
		for (i=0;i<num;i++,pModel++)
		{
			pItem = cJSON_CreateObject();
			if(NULL == pItem)
				continue;
			cJSON_AddStringToObject(pItem,"name",pModel->name);
			_make_modelType(pModel->type,szTmp,sizeof(szTmp));
			cJSON_AddStringToObject(pItem,"type",szTmp);
			cJSON_AddStringToObject(pItem,"unit",pModel->unit);
			snprintf(szTmp,sizeof(szTmp),"%.3f",pModel->deadzone);
			cJSON_AddStringToObject(pItem,"deadzone",szTmp);
			snprintf(szTmp,sizeof(szTmp),"%.3f",pModel->ratio);
			cJSON_AddStringToObject(pItem,"ratio",szTmp);
			snprintf(szTmp,sizeof(szTmp),"%d",pModel->isReport);
			cJSON_AddStringToObject(pItem,"isReport",szTmp);
			cJSON_AddStringToObject(pItem,"userdefine","");
			cJSON_AddItemToArray(pBody,pItem);
		}
		if(DBC_ERR_SUCCESS == _dbc_req_Information(&jsnHead,pRoot,1000,NULL,&len))
			bRc = TRUE;
	}
	cJSON_Delete(pRoot);
	return bRc;
}

BOOL dataCenter_delModel(HPARA hHody,uint32 num)
{
	cJSON *pRoot = NULL;
	cJSON *pBody = NULL;
	DBC_DelModel *pModel = (DBC_DelModel *)hHody;
	TDBCJsnHead jsnHead;
	BOOL bRc = FALSE;
	uint16 len;
	uint32 i;

	CHECKPTR(hHody,FALSE);
	jsnHead.nfid = DBC_FID_DEL_MODEL;
	jsnHead.jsn_token.byType = TOKEN_STRING;
	_dbc_make_token(jsnHead.jsn_token.szToken);

	pRoot = _dbc_create_PayLoadHead(&jsnHead);
	CHECKPTR(pRoot,FALSE);
	pBody = cJSON_CreateArray();
	if(pBody)
	{
		cJSON_AddItemToObject(pRoot,"body",pBody);
		for (i=0;i<num;i++,pModel++)
		{
			cJSON_AddItemToArray(pBody,cJSON_CreateString(pModel->name));
		}
		if(DBC_ERR_SUCCESS == _dbc_req_Information(&jsnHead,pRoot,1000,NULL,&len))
			bRc = TRUE;
	}
	cJSON_Delete(pRoot);
	return bRc;
}

BOOL dataCenter_getModel(HPARA hIn,HPARA hOut,uint32 len)
{
	return FALSE;
}
BOOL dataCenter_getGuid(HPARA hIn,uint32 num,HPARA hOut,uint16 *len)
{
	TDBCJsnHead jsnHead;
	DBC_Guid *pGuid = (DBC_Guid *)hIn;
	cJSON *pRoot,*pBody,*pItem;
	BOOL bRc = FALSE;
	uint8 byI;

	CHECKPTR(hIn,FALSE);
	CHECKPTR(hOut,FALSE);
	jsnHead.nfid = DBC_FID_GET_GUID;
	jsnHead.jsn_token.byType = TOKEN_STRING;
	_dbc_make_token(jsnHead.jsn_token.szToken);

//	printf("guid len %d \n",*len);
	pRoot = _dbc_create_PayLoadHead(&jsnHead);
	CHECKPTR(pRoot,FALSE);
	pBody = cJSON_CreateArray();
	if(pBody)
	{
		cJSON_AddItemToObject(pRoot,"body",pBody);
		for(byI=0;byI<num;byI++)
		{
			pItem = cJSON_CreateObject();
			if(pItem)
			{
				cJSON_AddItemToArray(pBody,pItem);
				cJSON_AddStringToObject(pItem,"model",pGuid[byI].name);
				cJSON_AddStringToObject(pItem,"port",pGuid[byI].port);
				cJSON_AddStringToObject(pItem,"addr",pGuid[byI].addr);
				cJSON_AddStringToObject(pItem,"desc",pGuid[byI].desc);
			}
		}
		if(DBC_ERR_SUCCESS == _dbc_req_Information(&jsnHead,pRoot,1000,hOut,len))
			bRc = TRUE;
	}
	cJSON_Delete(pRoot);
	return bRc;
}
BOOL dataCenter_setRegister(HPARA hIn,uint32 num)
{
	TDBCJsnHead jsnHead;
	DBC_Register *pReg = (DBC_Register *)hIn;
	cJSON *pRoot,*pBody,*pItem;
	uint32 i;
	uint16 len;
	BOOL bRc = FALSE;

	CHECKPTR(hIn,FALSE);
	jsnHead.nfid = DBC_FID_SET_REGISTER;
	jsnHead.jsn_token.byType = TOKEN_STRING;
	_dbc_make_token(jsnHead.jsn_token.szToken);

	pRoot = _dbc_create_PayLoadHead(&jsnHead);
	CHECKPTR(pRoot,FALSE);
	pBody = cJSON_CreateArray();
	if(pBody)
	{
		cJSON_AddItemToObject(pRoot,"body",pBody);
		for (i=0;i<num;i++,pReg++)
		{
			pItem = cJSON_CreateObject();
			if(NULL == pItem)
				continue;
			cJSON_AddItemToArray(pBody,pItem);
			cJSON_AddStringToObject(pItem,"model",pReg->name);
			cJSON_AddStringToObject(pItem,"port",pReg->port);
			cJSON_AddStringToObject(pItem,"addr",pReg->addr);
			cJSON_AddStringToObject(pItem,"desc",pReg->desc);
			cJSON_AddStringToObject(pItem,"manuID",pReg->manuID);
			cJSON_AddStringToObject(pItem,"manuName",pReg->manuName);
			cJSON_AddStringToObject(pItem,"proType",pReg->ProType);
			cJSON_AddStringToObject(pItem,"deviceType",pReg->deviceType);
			if(pReg->isReport)
				cJSON_AddStringToObject(pItem,"isReport","1");
			else
				cJSON_AddStringToObject(pItem,"isReport","0");
			cJSON_AddStringToObject(pItem,"nodeID",pReg->nodeID);
			cJSON_AddStringToObject(pItem,"productID",pReg->productID);
		}
		if(DBC_ERR_SUCCESS == _dbc_req_Information(&jsnHead,pRoot,1000,NULL,&len))
			bRc = TRUE;
	}
	cJSON_Delete(pRoot);
	return bRc;
}
BOOL dataCenter_getRegister(HPARA hIn,HPARA hOut,uint32 len)
{
	return FALSE;
}
BOOL dataCenter_delRegister(HPARA hIn,HPARA hOut,uint32 len)
{
	return FALSE;
}

BOOL dataCenter_setRealEx(HPARA hModel,HPARA hGuid,FV_H fMake)
{
	TDBCJsnHead jsnHead;
	cJSON *pRoot,*pBody;
	char szTmp[128];
	uint16 len;
	BOOL bRc= FALSE;

	if(fMake == NULL)
		return FALSE;
	jsnHead.nfid = DBC_FID_SET_REAL;
	jsnHead.jsn_token.byType = TOKEN_STRING;
	_dbc_make_token(jsnHead.jsn_token.szToken);
	pRoot = _dbc_create_PayLoadHead(&jsnHead);
	CHECKPTR(pRoot,FALSE);
	snprintf(szTmp,128,"%s_%s",(char *)hModel,(char *)hGuid);
	cJSON_AddStringToObject(pRoot,"dev",szTmp);
	pBody = cJSON_CreateArray();
	if(pBody)
	{
		cJSON_AddItemToObject(pRoot,"body",pBody);
		fMake((HPARA)pBody);
	}
	if(DBC_ERR_SUCCESS == _dbc_req_Information(&jsnHead,pRoot,1000,NULL,&len))
		bRc = TRUE;
	cJSON_Delete(pRoot);
	return bRc;
}

BOOL dataCenter_setReal(HPARA hIn)
{
	DBC_Real *pReal = (DBC_Real *)hIn;
	TDBCJsnHead jsnHead;
	cJSON *pRoot,*pBody,*pItem;
	uint32 i;
	char szTmp[128];
	uint16 len;
	BOOL bRc = FALSE;

	CHECKPTR(hIn,FALSE);
	jsnHead.nfid = DBC_FID_SET_REAL;
	jsnHead.jsn_token.byType = TOKEN_STRING;
	_dbc_make_token(jsnHead.jsn_token.szToken);

	pRoot = _dbc_create_PayLoadHead(&jsnHead);
	CHECKPTR(pRoot,FALSE);
	snprintf(szTmp,128,"%s_%s",pReal->model,pReal->guid);
	cJSON_AddStringToObject(pRoot,"dev",szTmp);
	pBody = cJSON_CreateArray();
	if(pBody)
	{
		cJSON_AddItemToObject(pRoot,"body",pBody);
		for (i=0;i<pReal->dataCount;i++)
		{
			pItem = cJSON_CreateObject();
			if(NULL == pItem)
				continue;
			cJSON_AddItemToArray(pBody, pItem);
			cJSON_AddStringToObject(pItem, "name", pReal->dataName[i]);
			memset(szTmp, 0, sizeof(szTmp));
			if (pReal->datatype)
			{
				cJSON_AddStringToObject(pItem, "val", pReal->datastring[i]);
			}
			else
			{
				snprintf(szTmp,64, "%f", pReal->dataValue[i]);
				cJSON_AddStringToObject(pItem, "val", szTmp);
			}
			snprintf(szTmp,64,"%d", pReal->quality);
			cJSON_AddStringToObject(pItem, "quality", szTmp);
			cJSON_AddStringToObject(pItem, "index", "0");
			cJSON_AddStringToObject(pItem, "timestamp", pReal->timestamp);
		}
		if(DBC_ERR_SUCCESS == _dbc_req_Information(&jsnHead,pRoot,1000,NULL,&len))
			bRc = TRUE;
	}
	cJSON_Delete(pRoot);
	return bRc;
}

BOOL dataCenter_setFrozenEx(HPARA hModel,HPARA hGuid,HPARA hFrozen,FV_H fMake)
{
	TDBCJsnHead jsnHead;
	cJSON *pRoot,*pBody;
	char szTmp[128];
	uint16 len;
	BOOL bRc= FALSE;
	
	if(fMake == NULL)
		return FALSE;
	jsnHead.nfid = DBC_FID_SET_FROZEN;
	jsnHead.jsn_token.byType = TOKEN_STRING;
	_dbc_make_token(jsnHead.jsn_token.szToken);
	pRoot = _dbc_create_PayLoadHead(&jsnHead);
	CHECKPTR(pRoot,FALSE);
	snprintf(szTmp,128,"%s_%s",(char *)hModel,(char *)hGuid);
	cJSON_AddStringToObject(pRoot,"dev",szTmp);
	snprintf(szTmp,128,"%s",(char *)hFrozen);
	cJSON_AddStringToObject(pRoot,"frozentype",szTmp);
	pBody = cJSON_CreateArray();
	if(pBody)
	{
		cJSON_AddItemToObject(pRoot,"body",pBody);
		fMake((HPARA)pBody);
	}
	if(DBC_ERR_SUCCESS == _dbc_req_Information(&jsnHead,pRoot,1000,NULL,&len))
		bRc = TRUE;
	cJSON_Delete(pRoot);
	return bRc;
}


//只支持写同一时刻的多个数据
BOOL dataCenter_setFrozen(HPARA hIn)
{
	DBC_Frozen *pFrozen = (DBC_Frozen *)hIn;
	TDBCJsnHead jsnHead;
	cJSON *pRoot,*pBody,*pItem,*pBody1,*pItem1;
	uint32 i;
	char szTmp[128];
	uint16 len;
	BOOL bRc = FALSE;
	
	CHECKPTR(hIn,FALSE);
	jsnHead.nfid = DBC_FID_SET_FROZEN;
	jsnHead.jsn_token.byType = TOKEN_STRING;
	_dbc_make_token(jsnHead.jsn_token.szToken);
	
	pRoot = _dbc_create_PayLoadHead(&jsnHead);
	CHECKPTR(pRoot,FALSE);
	snprintf(szTmp,128,"%s_%s",pFrozen->model,pFrozen->guid);
	cJSON_AddStringToObject(pRoot,"dev",szTmp);
	cJSON_AddStringToObject(pRoot,"frozentype",pFrozen->type);
	pBody = cJSON_CreateArray();
	if(pBody)
	{
		cJSON_AddItemToObject(pRoot,"body",pBody);
		pItem = cJSON_CreateObject();
		if(NULL == pItem)
			goto tail;
		cJSON_AddItemToArray(pBody, pItem);
		cJSON_AddStringToObject(pItem, "timestamp", pFrozen->timestamp);
		cJSON_AddStringToObject(pItem, "timestartgather", pFrozen->timestamp);
		cJSON_AddStringToObject(pItem, "timeendgather", pFrozen->timestamp);
		cJSON_AddStringToObject(pItem, "additionalcheck", pFrozen->check);
		pBody1 = cJSON_CreateArray();
		if(pBody1)
		{
			cJSON_AddItemToObject(pItem,"body",pBody1);
			for (i=0;i<pFrozen->dataCount;i++)
			{
				pItem1 = cJSON_CreateObject();
				if(NULL == pItem1)
					continue;
				cJSON_AddItemToArray(pBody1, pItem1);
				cJSON_AddStringToObject(pItem1, "name", pFrozen->dataName[i]);
				memset(szTmp, 0, sizeof(szTmp));
				snprintf(szTmp,64, "%.3f", pFrozen->dataValue[i]);
				cJSON_AddStringToObject(pItem1, "val", szTmp);
			}
		}
		if(DBC_ERR_SUCCESS == _dbc_req_Information(&jsnHead,pRoot,1000,NULL,&len))
			bRc = TRUE;
	}
tail:
	if(pRoot)
		cJSON_Delete(pRoot);
	return bRc;
}
BOOL dataCenter_getReal(HPARA hIn,HPARA hOut,uint32 len)
{
	return FALSE;
}
BOOL dataCenter_getFrozen(HPARA hIn,HPARA hOut,uint32 len)
{
	return FALSE;
}
BOOL dataCenter_setSoe(HPARA hIn)
{
	DBC_Soe *pSoe = (DBC_Soe *)hIn;
	TDBCJsnHead jsnHead;
	cJSON *pRoot,*pBody,*pItem,*pBody1,*pItem1;
	uint32 i;
	char szTmp[128];
	uint16 len;
	BOOL bRc = FALSE;
	
	CHECKPTR(hIn,FALSE);
	jsnHead.nfid = DBC_FID_SET_SOE;
	jsnHead.jsn_token.byType = TOKEN_STRING;
	_dbc_make_token(jsnHead.jsn_token.szToken);
	
	pRoot = _dbc_create_PayLoadHead(&jsnHead);
	CHECKPTR(pRoot,FALSE);
	cJSON_AddStringToObject(pRoot,"SourType","645");
	pBody = cJSON_CreateArray();
	if(pBody)
	{
		cJSON_AddItemToObject(pRoot,"body",pBody);
		for (i=0;i<1;i++)
		{
			pItem = cJSON_CreateObject();
			if(NULL == pItem)
				continue;
			cJSON_AddItemToArray(pBody, pItem);
			cJSON_AddStringToObject(pItem, "model", pSoe->model);
			snprintf(szTmp,128, "%s_%s", pSoe->model,pSoe->guid);
			cJSON_AddStringToObject(pItem, "dev", szTmp);
			cJSON_AddStringToObject(pItem, "event", pSoe->eventname);
			cJSON_AddStringToObject(pItem, "timestamp", pSoe->timestamp);
			cJSON_AddStringToObject(pItem, "timestartgather", pSoe->timestamp);
			cJSON_AddStringToObject(pItem, "timeendgather", pSoe->timestamp);
			cJSON_AddStringToObject(pItem, "starttimestamp", pSoe->timestamp);
			cJSON_AddStringToObject(pItem, "endtimestamp", pSoe->timestamp);
			cJSON_AddStringToObject(pItem, "HappenSrc", "00");
			cJSON_AddStringToObject(pItem, "IsNeedRpt", "Yes");
			cJSON_AddStringToObject(pItem, "occurnum", "1");
			cJSON_AddStringToObject(pItem, "EventLevel", "common");
			pBody1 = cJSON_CreateArray();
			if (pBody1)
			{
				cJSON_AddItemToObject(pItem,"RptStatus",pBody1);
				pItem1 = cJSON_CreateObject();
				if(NULL == pItem1)
					continue;
				cJSON_AddItemToArray(pBody1, pItem1);
				snprintf(szTmp,64, "%d", pSoe->ishappen);
				cJSON_AddStringToObject(pItem1, "Net-1", szTmp);
			}
			cJSON_AddStringToObject(pItem, "data", "");
			pBody1 = cJSON_CreateArray();
			if (pBody1)
			{
				cJSON_AddItemToObject(pItem,"extdata",pBody1);
			}
		}
		if(DBC_ERR_SUCCESS == _dbc_req_Information(&jsnHead,pRoot,1000,NULL,&len))
			bRc = TRUE;
	}
	if(pRoot)
		cJSON_Delete(pRoot);
	return bRc;
}
BOOL dataCenter_getSoe(HPARA hIn,HPARA hOut,uint32 len)
{
	return FALSE;
}
BOOL dataCenter_setSubEvt(HPARA hIn,HPARA hOut,uint32 len)
{
	return FALSE;
}
BOOL dataCenter_setSoeSta(HPARA hIn,HPARA hOut,uint32 len)
{
	return FALSE;
}
BOOL dataCenter_getSoeSta(HPARA hIn,HPARA hOut,uint32 len)
{
	return FALSE;
}
BOOL dataCenter_setParam(HPARA hIn,HPARA hOut,uint32 len)
{
	return FALSE;
}
BOOL dataCenter_getParam(HPARA hIn,HPARA hOut,uint32 len)
{
	return FALSE;
}
BOOL dataCenter_delParam(HPARA hIn,HPARA hOut,uint32 len)
{
	return FALSE;
}
BOOL dataCenter_setChildModel(HPARA hIn,HPARA hOut,uint32 len)
{
	return FALSE;
}
BOOL dataCenter_delChildModel(HPARA hIn,HPARA hOut,uint32 len)
{
	return FALSE;
}
BOOL dataCenter_getAppDev(HPARA hIn,HPARA hOut,uint32 len)
{
	return FALSE;
}
BOOL dataCenter_repUpRegister(HPARA hIn,HPARA hOut,uint32 len)
{
	return FALSE;
}
BOOL dataCenter_repDelRegister(HPARA hIn,uint32 num)
{
	TDBCJsnHead jsnHead;
	DBC_Delreg *pDel = (DBC_Delreg *)hIn;
	cJSON *pRoot,*pBody,*pItem;
	BOOL bRc = FALSE;
	uint8 byI;
	
	CHECKPTR(hIn,FALSE);
	jsnHead.nfid = DBC_FID_DEL_REGISTER;
	jsnHead.jsn_token.byType = TOKEN_STRING;
	_dbc_make_token(jsnHead.jsn_token.szToken);
	
	pRoot = _dbc_create_PayLoadHead(&jsnHead);
	CHECKPTR(pRoot,FALSE);
	pBody = cJSON_CreateArray();
	if(pBody)
	{
		cJSON_AddItemToObject(pRoot,"body",pBody);
		for(byI=0;byI<num;byI++)
		{
			pItem = cJSON_CreateObject();
			if(pItem)
			{
				cJSON_AddItemToArray(pBody,pItem);
				cJSON_AddStringToObject(pItem,"model",pDel[byI].name);
				cJSON_AddStringToObject(pItem,"port",pDel[byI].port);
				cJSON_AddStringToObject(pItem,"addr",pDel[byI].addr);
				cJSON_AddStringToObject(pItem,"desc",pDel[byI].desc);
			}
		}
		if(DBC_ERR_SUCCESS == _dbc_req_Information(&jsnHead,pRoot,1000,NULL,NULL))
			bRc = TRUE;
		cJSON_Delete(pRoot);
	}
	return bRc;
}
BOOL dataCenter_repUpEvtRpt(HPARA hIn,HPARA hOut,uint32 len)
{
	return FALSE;
}
BOOL dataCenter_repUpParam(HPARA hIn,HPARA hOut,uint32 len)
{
	return FALSE;
}
BOOL dataCenter_repDelParam(HPARA hIn,HPARA hOut,uint32 len)
{
	return FALSE;
}

BOOL dataCenter_brdRealdata(HPARA hIn)
{
	DBC_Real *pReal = (DBC_Real *)hIn;
	TDBCJsnHead jsnHead;
	cJSON *pRoot,*pBody,*pItem;
	uint32 i;
	char szTmp[128];
	uint16 len;
	BOOL bRc = FALSE;
	
	CHECKPTR(hIn,FALSE);
	jsnHead.nfid = DBC_FID_BRD_REALDATA;
	jsnHead.jsn_token.byType = TOKEN_STRING;
	_dbc_make_token(jsnHead.jsn_token.szToken);
	
	pRoot = _dbc_create_PayLoadHead(&jsnHead);
	CHECKPTR(pRoot,FALSE);
	snprintf(szTmp,128,"%s_%s",pReal->model,pReal->guid);
	cJSON_AddStringToObject(pRoot,"dev",szTmp);
	cJSON_AddStringToObject(pRoot,"model",pReal->model);
	pBody = cJSON_CreateArray();
	if(pBody)
	{
		cJSON_AddItemToObject(pRoot,"body",pBody);
		for (i=0;i<pReal->dataCount;i++)
		{
			pItem = cJSON_CreateObject();
			if(NULL == pItem)
				continue;
			cJSON_AddItemToArray(pBody, pItem);
			cJSON_AddStringToObject(pItem, "name", pReal->dataName[i]);
			memset(szTmp, 0, sizeof(szTmp));
			if (pReal->datatype)
			{
				cJSON_AddStringToObject(pItem, "val", pReal->datastring[i]);
			}
			else
			{
				snprintf(szTmp,64, "%f", pReal->dataValue[i]);
				cJSON_AddStringToObject(pItem, "val", szTmp);
			}
			snprintf(szTmp,64,"%d", pReal->quality);
			cJSON_AddStringToObject(pItem, "quality", szTmp);
			cJSON_AddStringToObject(pItem, "timestamp", pReal->timestamp);
		}
		if(DBC_ERR_SUCCESS == _dbc_brd_Information(&jsnHead,pRoot,1000,NULL,&len))
			bRc = TRUE;
		cJSON_Delete(pRoot);
	}
	return bRc;
}
BOOL dataCenter_brdDevstatus(HPARA hIn,uint32 num)
{
	DBC_Devstatus *pDev = (DBC_Devstatus *)hIn;
	TDBCJsnHead jsnHead;
	cJSON *pRoot,*pBody,*pItem;
	uint32 i;
	char szTmp[128];
	uint16 len;
	BOOL bRc = FALSE;
	
	CHECKPTR(hIn,FALSE);
	jsnHead.nfid = DBC_FID_BRD_DEVSTATUS;
	jsnHead.jsn_token.byType = TOKEN_STRING;
	_dbc_make_token(jsnHead.jsn_token.szToken);
	
	pRoot = _dbc_create_PayLoadHead(&jsnHead);
	CHECKPTR(pRoot,FALSE);
	
	pBody = cJSON_CreateArray();
	if(pBody)
	{
		cJSON_AddItemToObject(pRoot,"body",pBody);
		for (i=0;i<num;i++)
		{
			pItem = cJSON_CreateObject();
			if(NULL == pItem)
				continue;
			cJSON_AddItemToArray(pBody, pItem);
			cJSON_AddStringToObject(pItem,"model",pDev[i].model);
			snprintf(szTmp,128,"%s_%s",pDev[i].model,pDev[i].guid);
			cJSON_AddStringToObject(pItem,"dev",szTmp);
			cJSON_AddStringToObject(pItem, "name", "online");
			memset(szTmp, 0, sizeof(szTmp));
			snprintf(szTmp,64, "%d", pDev[i].dataValue);
			cJSON_AddStringToObject(pItem, "val", szTmp);
			cJSON_AddStringToObject(pItem, "timestamp", pDev[i].timestamp);
		}
		if(DBC_ERR_SUCCESS == _dbc_brd_Information(&jsnHead,pRoot,1000,NULL,&len))
			bRc = TRUE;
		cJSON_Delete(pRoot);
	}
	return bRc;
}
BOOL dataCenter_brdUpdatesoe(HPARA hIn)
{
	DBC_Soe *pSoe = (DBC_Soe *)hIn;
	TDBCJsnHead jsnHead;
	cJSON *pRoot,*pBody,*pItem,*pBody1;
	uint32 i;
	char szTmp[128];
	uint16 len;
	BOOL bRc = FALSE;
	
	CHECKPTR(hIn,FALSE);
	jsnHead.nfid = DBC_FID_BRD_SOE;
	jsnHead.jsn_token.byType = TOKEN_STRING;
	_dbc_make_token(jsnHead.jsn_token.szToken);
	
	pRoot = _dbc_create_PayLoadHead(&jsnHead);
	CHECKPTR(pRoot,FALSE);
	pBody = cJSON_CreateArray();
	if(pBody)
	{
		cJSON_AddItemToObject(pRoot,"body",pBody);
		for (i=0;i<1;i++)
		{
			pItem = cJSON_CreateObject();
			if(NULL == pItem)
				continue;
			cJSON_AddItemToArray(pBody, pItem);
			cJSON_AddStringToObject(pItem, "model", pSoe->model);
			snprintf(szTmp,128, "%s_%s", pSoe->model,pSoe->guid);
			cJSON_AddStringToObject(pItem, "dev", szTmp);
			cJSON_AddStringToObject(pItem, "event", pSoe->eventname);
			cJSON_AddStringToObject(pItem, "starttimestamp", pSoe->timestamp);
			cJSON_AddStringToObject(pItem, "endtimestamp", pSoe->timestamp);
			pBody1 = cJSON_CreateArray();
			if (pBody1)
			{
				cJSON_AddItemToObject(pItem,"extdata",pBody1);
			}
		}
		if(DBC_ERR_SUCCESS == _dbc_brd_Information(&jsnHead,pRoot,1000,NULL,&len))
			bRc = TRUE;
		cJSON_Delete(pRoot);
	}
	return bRc;
}

BOOL dataCenter_brdUpdateFrozenEx(HPARA hModel,HPARA hGuid,HPARA hFrozen,FV_H fMake)
{
	TDBCJsnHead jsnHead;
	cJSON *pRoot,*pBody;
	char szTmp[128];
	uint16 len;
	BOOL bRc= FALSE;
	
	if(fMake == NULL)
		return FALSE;
	jsnHead.nfid = DBC_FID_BRD_FROZEN;
	jsnHead.jsn_token.byType = TOKEN_STRING;
	_dbc_make_token(jsnHead.jsn_token.szToken);
	pRoot = _dbc_create_PayLoadHead(&jsnHead);
	CHECKPTR(pRoot,FALSE);
	snprintf(szTmp,128,"%s_%s",(char *)hModel,(char *)hGuid);
	cJSON_AddStringToObject(pRoot,"dev",szTmp);
	snprintf(szTmp,128,"%s",(char *)hFrozen);
	cJSON_AddStringToObject(pRoot,"frozentype",szTmp);
	pBody = cJSON_CreateArray();
	if(pBody)
	{
		cJSON_AddItemToObject(pRoot,"body",pBody);
		fMake((HPARA)pBody);
	}
	if(DBC_ERR_SUCCESS == _dbc_req_Information(&jsnHead,pRoot,1000,NULL,&len))
		bRc = TRUE;
	cJSON_Delete(pRoot);
	return bRc;
}


BOOL dataCenter_brdUpdateFrozen(HPARA hIn)
{
	DBC_Frozen *pFrozen = (DBC_Frozen *)hIn;
	TDBCJsnHead jsnHead;
	cJSON *pRoot,*pBody,*pItem,*pBody1,*pItem1;
	uint32 i;
	char szTmp[128];
	uint16 len;
	BOOL bRc = FALSE;
	
	CHECKPTR(hIn,FALSE);
	jsnHead.nfid = DBC_FID_BRD_FROZEN;
	jsnHead.jsn_token.byType = TOKEN_STRING;
	_dbc_make_token(jsnHead.jsn_token.szToken);
	
	pRoot = _dbc_create_PayLoadHead(&jsnHead);
	CHECKPTR(pRoot,FALSE);
	snprintf(szTmp,128,"%s_%s",pFrozen->model,pFrozen->guid);
	cJSON_AddStringToObject(pRoot,"model",pFrozen->model);
	cJSON_AddStringToObject(pRoot,"dev",szTmp);
	cJSON_AddStringToObject(pRoot,"frozentype",pFrozen->type);
	pBody = cJSON_CreateArray();
	if(pBody)
	{
		cJSON_AddItemToObject(pRoot,"body",pBody);
		{
			pItem = cJSON_CreateObject();
			if(NULL == pItem)
				goto tail;
			cJSON_AddItemToArray(pBody, pItem);
			cJSON_AddStringToObject(pItem, "timestamp", pFrozen->timestamp);
			cJSON_AddStringToObject(pItem, "timestartgather", pFrozen->timestamp);
			cJSON_AddStringToObject(pItem, "timeendgather", pFrozen->timestamp);
			pBody1 = cJSON_CreateArray();
			if(pBody1)
			{
				cJSON_AddItemToObject(pItem,"body",pBody1);
				for (i=0;i<pFrozen->dataCount;i++)
				{
					pItem1 = cJSON_CreateObject();
					if(NULL == pItem1)
						continue;
					cJSON_AddItemToArray(pBody1, pItem1);
					cJSON_AddStringToObject(pItem1, "name", pFrozen->dataName[i]);
					memset(szTmp, 0, sizeof(szTmp));
					snprintf(szTmp,64, "%.3f", pFrozen->dataValue[i]);
					cJSON_AddStringToObject(pItem1, "val", szTmp);
				}
			}
		}
		if(DBC_ERR_SUCCESS == _dbc_brd_Information(&jsnHead,pRoot,1000,NULL,&len))
			bRc = TRUE;
tail:
		cJSON_Delete(pRoot);
	}
	return bRc;
}

void dataCenter_register(uint8 type,HPARA func)
{
	if(DBC_REG_DEVSTATUS == type)
		fGetDevStatus = func;
}

void dataCenter_ManagerInit(char *szName)
{
	uint32 len= strlen(szName)+1;
	char topic[128]={0};

	_PV_dataCenter = os_SEMInit();
	szAppName	= MemAlloc(len);
	memcpy(szAppName,szName,len-1);
	dbcMsg_Rx = MemAlloc(sizeof(TDBCMsgResult));
	//2、数据中心订阅初始化
	sprintf(topic, "/%s/sys.dbc/+/+",szAppName);
	mqttSubscribe(topic,(FV_HHD)dbcMsg_CallBack,0xFFFFFFFF);

	sprintf(topic, "/sys.brd/sys.dbc/+/+");
	mqttSubscribe(topic,(FV_HHD)dbcMsg_CallBack,0xFFFFFFFF);
	
	sprintf(topic, "/%s/+/S-dataservice/F-GetDevStatus",szAppName);
	mqttSubscribe(topic,(FV_HHD)dbcMsg_CallBack,0xFFFFFFFF);
}

uint8 acquire_DBC_user(uint32 dwUser)
{
	TDBC_NotifyCtrl *pCtrl = &gDbcNotifyCtrl;
	uint8 byI;

	if(dwUser == 0)
		return 0xFF;
	for (byI=0;byI<MAX_BDC_NOTIFY_USER;byI++)
	{
		if (pCtrl->dwUser[byI] == 0)
		{
			pCtrl->dwUser[byI] = dwUser;
			pCtrl->wRptr[byI] = pCtrl->wWptr;
			return byI;
		}
	}
	return 0xFF;
}

void upDateNotifyInfo(DBC_UPDATEINF_T *pUpDateInfo)
{
	TDBC_NotifyCtrl *pCtrl = &gDbcNotifyCtrl;

	if (pUpDateInfo)
	{
		memcpy(&pCtrl->tUpDateInfo[pCtrl->wWptr%MAX_BDC_NOTIFY_NUM],pUpDateInfo,sizeof(DBC_UPDATEINF_T));
		pCtrl->wWptr ++;
	}
}

BOOL userGetNotifyInfo(uint8 byAppNo,DBC_UPDATEINF_T *pUpDateInfo)
{
	TDBC_NotifyCtrl *pCtrl = &gDbcNotifyCtrl;
	uint16 wNum;
	uint16 wRptr;

	CHECKPTR(pUpDateInfo,FALSE);
	if (byAppNo < MAX_BDC_NOTIFY_USER)
	{
		wNum = (uint16)(pCtrl->wWptr-pCtrl->wRptr[byAppNo]);
		if (wNum)
		{
			if (wNum > MAX_BDC_NOTIFY_NUM)
				pCtrl->wRptr[byAppNo] = (uint16)(pCtrl->wWptr-MAX_BDC_NOTIFY_NUM);

			wRptr = pCtrl->wRptr[byAppNo];
			memcpy(pUpDateInfo,&pCtrl->tUpDateInfo[wRptr%MAX_BDC_NOTIFY_NUM],sizeof(DBC_UPDATEINF_T));
			pCtrl->wRptr[byAppNo] ++;
			return TRUE;
		}
	}
	return FALSE;
}

BOOL delete_DBC_user(uint32 dwUser)
{
	TDBC_NotifyCtrl *pCtrl = &gDbcNotifyCtrl;
	uint8 byI;

	for (byI=0;byI<MAX_BDC_NOTIFY_USER;byI++)
	{
		if (pCtrl->dwUser[byI] == dwUser)
		{
			pCtrl->dwUser[byI] = 0;
			pCtrl->wRptr[byI] = 0;
			break;
		}
	}

	if (byI < MAX_BDC_NOTIFY_USER)
		return TRUE;
	else
		return FALSE;
}

