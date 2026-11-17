///////////////////////////////////////////////////////////////
//	文 件 名 : Smeter.c
//	文件功能 : 抄表调度S-meter服务接口实现
//	作    者 : WANG.KC
//	创建时间 : 2024年8月1日
//	项目名称 : Apps
//	操作系统 :
//	备    注 : 使用功能前先调用cllMeter_ManagerInit
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "usrmqtt.h"
#include "usrfunc.h"
#include "Flat_MZH.h"
#include "usros.h"
#include "gy.h"
#include "ttuBase.h"
#include "mosquitto.h"
#include "Smeter.h"

#define MAX_TOPIC_LENGTH	64
static HPARA _PV_cllmeter = NULL;
static char *szAppName = NULL;
static FV_WH _fSmeterRecData=NULL;
typedef struct _TCLLMsgResult{
	uint8	byRxValid;	//0表示等待报文，1表示接收的报文有效
	uint8   byFid;
	uint16  wDatalen;
	char	token[16];
	uint8	byData[MAX_LEN_PAYLOAD];
} TCLLMsgResult;

typedef struct _TCLLJsnHead{
	uint8   nfid;
	TToken  jsn_token;
	char    jsn_port[3];
	char    jsn_taskid[6];
	char    jsn_word[3];
	char    jsn_param[25];
	char    jsn_dstAddr[13];
	char    jsn_protocol[3];
	char    jsn_timeout[6];
	uint8   *jsn_frame;
	char    jsn_delalltask[6];
	char    jsn_startId[6];
	char    jsn_count[5];
}TCLLJsnHead;

static TCLLMsgResult *cllMsg_Rx=NULL;

static uint16 _cll_token_value = 0;

static TFIDRefer _cllFidRefer[] =
{
    {CM_FID_ONLINE,         "F-Online"},
	{CM_FID_GET_VER,        "F-GetVersion"},
	{CM_FID_ADD_NORMTASK,   "F-AddNormTask"},
	{CM_FID_DEL_TASK,       "F-DelTask"},
	{CM_FID_ADD_REALTASK,   "F-AddRealTask"},
	{CM_FID_RPT_DATA,       "F-ReportData"},
	{CM_FID_RPT_STA,        "F-ReportState"},
	{CM_FID_GET_TASKSTA,    "F-GetPortTaskState"},
	{CM_FID_GET_TASKLIST,   "F-GetPortTaskList"},
	{CM_FID_GET_RUNSTA,     "F-GetCurRunState"},
	{CM_FID_RPT_EVENT,      "F-ReportEvent"},
	{CM_FID_GET_SUMINFO,    "F-GetPortSumInfo"},
	{CM_FID_GET_DETAILINFO, "F-GetPortDetailInfo"},
	{CM_FID_RPT_CHG,        "F-ReportPortChg"},
	{CM_FID_COM_STA,        "F-PortCommState"},
	{CM_FID_PROXY,          "F-ProxyFrame"},
};

static void _cll_rx_Online(HPARA hPayLoad)
{

}

static void _cll_rx_GetVersion(uint8 fid,HPARA hPayLoad)
{
	cJSON *pData=NULL;
	cJSON *pItem=NULL;

	pData = cJSON_GetObjectItem((cJSON *)hPayLoad,"data");
	if(!cJSON_IsObject(pData))
		return;
	pItem = cJSON_GetObjectItem(pData,"version");
	if(!cJSON_IsString(pItem))
		return;
	if(cllMsg_Rx)
	{
		if((cllMsg_Rx->byRxValid==0) && (cllMsg_Rx->byFid == fid))
		{
			cllMsg_Rx->wDatalen  = set_data_buffer(cllMsg_Rx->byData,(uint8*)pItem->valuestring,strlen(pItem->valuestring));
			cllMsg_Rx->byRxValid = 1;
		}
	}
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _cll_rx_AddNormTask
//	函数功能 : 添加抄表任务-接收处理
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月1日
//	返 回 值 : void
//	参数说明 : fid 接口功能id hPayLoad 数据区
///////////////////////////////////////////////////////////////
static void _cll_rx_AddNormTask(uint8 fid,HPARA hPayLoad)
{
	cJSON *pData=NULL;
	cJSON *pArry=NULL;
	cJSON *pItem=NULL;
	int i,num,itemidx;
	uint16 len = 0;

	pData = cJSON_GetObjectItem((cJSON *)hPayLoad,"data");
	if(!cJSON_IsObject(pData))
		return;
    pArry  = cJSON_GetObjectItem(pData,"taskInfo");
	if(!cJSON_IsArray(pArry))
		return;

	if(cllMsg_Rx)
	{
		if((cllMsg_Rx->byRxValid==0) && (cllMsg_Rx->byFid == fid))
		{
			uint8 itemNum = 4;
			cJSON *pSubItems[4]={NULL};

			num = cJSON_GetArraySize(pArry);
			cllMsg_Rx->byData[0] = dt_array;
            cllMsg_Rx->byData[1] = 0;
			len += 2;
			for (i=0;i<num;i++)
			{
				pItem = cJSON_GetArrayItem(pArry,i);
				if(!cJSON_IsObject(pItem))
					continue;
				cllMsg_Rx->byData[1]++;
				cllMsg_Rx->byData[len++] = dt_array;
                cllMsg_Rx->byData[len++] = itemNum;
				pSubItems[0] = cJSON_GetObjectItem(pItem,"port");
				pSubItems[1] = cJSON_GetObjectItem(pItem,"taskID");
				pSubItems[2] = cJSON_GetObjectItem(pItem,"ack");
				pSubItems[3] = cJSON_GetObjectItem(pItem,"errmsg");
				for(itemidx=0; itemidx<itemNum; itemidx++)
				{
					if(cJSON_IsString(pSubItems[itemidx]))
					{
						cllMsg_Rx->byData[len++] = dt_octet_str;
						len += set_data_buffer(&cllMsg_Rx->byData[len],(uint8*)pSubItems[itemidx]->valuestring,strlen(pSubItems[itemidx]->valuestring));
					}
					else
					{
						cllMsg_Rx->byData[len++] = dt_null;
					}
				}
			}
			cllMsg_Rx->wDatalen  = len;
			cllMsg_Rx->byRxValid = 1;
		}
	}
}

static void _cll_rx_DelTask(uint8 fid,HPARA hPayLoad)
{
	cJSON *pItem=NULL;

	pItem = cJSON_GetObjectItem((cJSON *)hPayLoad,"ack");
	if(!cJSON_IsString(pItem))
		return;
	if(cllMsg_Rx)
	{
		if((cllMsg_Rx->byRxValid==0) && (cllMsg_Rx->byFid == fid))
		{
			cllMsg_Rx->wDatalen  = set_data_buffer(cllMsg_Rx->byData,(uint8*)pItem->valuestring,strlen(pItem->valuestring));
			cllMsg_Rx->byRxValid = 1;
		}
	}
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _cll_rx_AddRealTask
//	函数功能 : 添加抄表任务-接收处理
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月1日
//	返 回 值 : void
//	参数说明 : fid 接口功能id hPayLoad 数据区
///////////////////////////////////////////////////////////////
static void _cll_rx_AddRealTask(uint8 fid,HPARA hPayLoad)
{
	cJSON *pData=NULL;
	cJSON *pItem=NULL;

	CHECKPTR0(cllMsg_Rx);

	if((cllMsg_Rx->byRxValid==0) && (cllMsg_Rx->byFid == fid))
	{
		CLL_ADDREALTASK_RESP_T *presp = (CLL_ADDREALTASK_RESP_T *)cllMsg_Rx->byData;
		pData = cJSON_GetObjectItem((cJSON *)hPayLoad,"data");
		if(!cJSON_IsObject(pData))
			return;
		pItem = cJSON_GetObjectItem(pData,"port");
		if(!cJSON_IsString(pItem))
			return;
		presp->portid = (uint8)atoi(pItem->valuestring);
		pItem = cJSON_GetObjectItem(pData,"taskID");
		if(!cJSON_IsString(pItem))
			return;
		presp->taskid = (uint16)atoi(pItem->valuestring);
		pItem = cJSON_GetObjectItem(pData,"ack");
		if(!cJSON_IsString(pItem))
			return;
		pItem = cJSON_GetObjectItem(pData,"errmsg");
		if(!cJSON_IsString(pItem))
			return;
		memcpy(presp->errmsg,pItem->valuestring,min(strlen(pItem->valuestring),sizeof(presp->errmsg)-1));
		cllMsg_Rx->byRxValid = 1;
		cllMsg_Rx->wDatalen = sizeof(CLL_ADDREALTASK_RESP_T);
	}
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _cll_rx_ReportData
//	函数功能 : 上报任务数据-接收处理
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月1日
//	返 回 值 : void
//	参数说明 : fid 接口功能id hPayLoad 数据区
///////////////////////////////////////////////////////////////
static void _cll_rx_ReportData(uint8 fid,HPARA hPayLoad)
{
	cJSON *pData=NULL;
	cJSON *pItem=NULL;
	uint32 len = 0;
	CLL_REPORTDATA_T rptdata;
	uint8 *pBuf=NULL;

	pData = cJSON_GetObjectItem((cJSON *)hPayLoad,"data");
	if(!cJSON_IsObject(pData))
		return;
	pItem = cJSON_GetObjectItem(pData,"port");
	if(!cJSON_IsString(pItem))
		return;
	rptdata.portid = (uint8)ASCII2INTEX(pItem->valuestring,strlen(pItem->valuestring));
	pItem = cJSON_GetObjectItem(pData,"taskID");
	if(!cJSON_IsString(pItem))
		return;
	rptdata.taskid = (uint16)atoi(pItem->valuestring);
	pItem = cJSON_GetObjectItem(pData,"frame");
	if(!cJSON_IsString(pItem))
		return;
	len  = strlen(pItem->valuestring);
	len  = len/2 + 1;
	len  = ((len+1023)/1024)*1024;
	pBuf = gdw698_malloc(len);
	if(pBuf)
	{
		rptdata.datalen = (uint16)Str2Oct(pItem->valuestring,pBuf,len);
		rptdata.pframe  = pBuf;
		if(_fSmeterRecData)
			_fSmeterRecData(fid,(HPARA)&rptdata);
		gdw698_free(pBuf);
	}
}

static void _cll_rx_ReportState(uint8 fid,HPARA hPayLoad)
{
	cJSON *pData=NULL;
	cJSON *pItem=NULL;

	CHECKPTR0(cllMsg_Rx);

	if((cllMsg_Rx->byRxValid==0) && (cllMsg_Rx->byFid == fid))
	{
		CLL_REPORTSTATE_RESP_T *presp = (CLL_REPORTSTATE_RESP_T *)cllMsg_Rx->byData;
		pData = cJSON_GetObjectItem((cJSON *)hPayLoad,"data");
		if(!cJSON_IsObject(pData))
			return;
		pItem = cJSON_GetObjectItem(pData,"port");
		if(!cJSON_IsString(pItem))
			return;
		presp->portid = (uint8)ASCII2INTEX(pItem->valuestring,strlen(pItem->valuestring));
		pItem = cJSON_GetObjectItem(pData,"taskID");
		if(!cJSON_IsString(pItem))
			return;
		presp->taskid = (uint16)atoi(pItem->valuestring);
		pItem = cJSON_GetObjectItem(pData,"taskState");
		if(!cJSON_IsString(pItem))
			return;
        if(strcmp(pItem->valuestring,"noAccess") == 0)
			presp->taskstate = e_cll_state_noAccess;
		else if(strcmp(pItem->valuestring,"timeOutNotExec") == 0)
			presp->taskstate = e_cll_state_timeOutNotExec;
		else if(strcmp(pItem->valuestring,"timeOutExecuted") == 0)
			presp->taskstate = e_cll_state_timeOutExecuted;
		else if(strcmp(pItem->valuestring,"routerTimeout") == 0)
			presp->taskstate = e_cll_state_routerTimeout;
		else if(strcmp(pItem->valuestring,"routerRespErr") == 0)
			presp->taskstate = e_cll_state_routerRespErr;
		else if(strcmp(pItem->valuestring,"routerRespReject") == 0)
			presp->taskstate = e_cll_state_routerRespReject;
		else
			presp->taskstate = e_cll_state_otherErr;
		pItem = cJSON_GetObjectItem(pData,"routerResp");
		if(!cJSON_IsString(pItem))
			return;
		presp->routerResp = ASCII2INT(pItem->valuestring,strlen(pItem->valuestring));

		// TODO
		if(_fSmeterRecData)
			_fSmeterRecData(fid,(HPARA)&presp);
	}
}

static void _cll_rx_GetPortTaskState(uint8 fid,HPARA hPayLoad)
{
	cJSON *pData=NULL;
	cJSON *pArry=NULL;
	cJSON *pItem=NULL;
	cJSON *pSubItem=NULL;
	int i,num;

	CHECKPTR0(cllMsg_Rx);

	if((cllMsg_Rx->byRxValid==0) && (cllMsg_Rx->byFid == fid))
	{
		CLL_GETTASKSTATE_RESP_T *presp = (CLL_GETTASKSTATE_RESP_T *)cllMsg_Rx->byData;
		pData = cJSON_GetObjectItem((cJSON *)hPayLoad,"data");
		if(!cJSON_IsObject(pData))
			return;
		pArry = cJSON_GetObjectItem(pData,"portInfo");
		if(!cJSON_IsArray(pArry))
			return;
		num = cJSON_GetArraySize(pArry);
		presp->portnum = 0;
		for (i=0;(i<num) && (i<CLL_MAX_PORT_INFO);i++)
		{
			pItem = cJSON_GetArrayItem(pArry,i);
			if(!cJSON_IsObject(pItem))
				continue;
			pSubItem = cJSON_GetObjectItem(pItem,"port");
			if(cJSON_IsString(pSubItem))
				presp->portinfos[i].portid = (uint8)ASCII2INTEX(pItem->valuestring,strlen(pItem->valuestring));
			pSubItem = cJSON_GetObjectItem(pItem,"spareNum");
			if(cJSON_IsString(pSubItem))
				presp->portinfos[i].sparenum = (uint8)atoi(pSubItem->valuestring);
			pSubItem = cJSON_GetObjectItem(pItem,"curWaitNum");
			if(cJSON_IsString(pSubItem))
				presp->portinfos[i].curwaitnum = (uint8)atoi(pSubItem->valuestring);
			pSubItem = cJSON_GetObjectItem(pItem,"curExecNum");
			if(cJSON_IsString(pSubItem))
				presp->portinfos[i].curexecnum = (uint8)atoi(pSubItem->valuestring);
			presp->portnum ++;
		}
		cllMsg_Rx->wDatalen = sizeof(CLL_GETTASKSTATE_RESP_T);
	}
}

static void _cll_rx_GetPortTaskList(uint8 fid,HPARA hPayLoad)
{
	cJSON *pData=NULL;
	cJSON *pArry=NULL;
	cJSON *pItem=NULL;
	cJSON *pSubItem=NULL;
	int i,num;

	CHECKPTR0(cllMsg_Rx);

	if((cllMsg_Rx->byRxValid==0) && (cllMsg_Rx->byFid == fid))
	{
		CLL_GETTASKLIST_RESP_T *presp = (CLL_GETTASKLIST_RESP_T *)cllMsg_Rx->byData;
		pData = cJSON_GetObjectItem((cJSON *)hPayLoad,"data");
		if(!cJSON_IsObject(pData))
			return;
		pArry = cJSON_GetObjectItem(pData,"taskInfo");
		if(!cJSON_IsArray(pArry))
			return;
		num = cJSON_GetArraySize(pArry);
		presp->tasknum = 0;
		for (i=0;(i<num) && (i<CLL_MAX_TASK_LIST);i++)
		{
			pItem = cJSON_GetArrayItem(pArry,i);
			if(!cJSON_IsObject(pItem))
				continue;
			pSubItem = cJSON_GetObjectItem(pItem,"taskID");
			if(cJSON_IsString(pSubItem))
				presp->taskinfos[i].taskid = (uint16)atoi(pSubItem->valuestring);
			pSubItem = cJSON_GetObjectItem(pItem,"state");
			if(!cJSON_IsString(pSubItem))
				continue;
			if(strcmp(pSubItem->valuestring,"waiting") == 0)
				presp->taskinfos[i].state = e_cll_state_waiting;
			else
				presp->taskinfos[i].state = e_cll_state_executing;

			presp->tasknum ++;
		}
		cllMsg_Rx->wDatalen = sizeof(CLL_GETTASKLIST_RESP_T);
	}
}

static void _cll_rx_GetRunState(uint8 fid,HPARA hPayLoad)
{
	cJSON *pData=NULL;
	cJSON *pItem=NULL;

	CHECKPTR0(cllMsg_Rx);

	if((cllMsg_Rx->byRxValid==0) && (cllMsg_Rx->byFid == fid))
	{
		CLL_GETRUNSTATE_RESP_T *presp = (CLL_GETRUNSTATE_RESP_T *)cllMsg_Rx->byData;
		pData = cJSON_GetObjectItem((cJSON *)hPayLoad,"data");
		if(!cJSON_IsObject(pData))
			return;
		pItem = cJSON_GetObjectItem(pData,"totalExecRate");
		if(cJSON_IsString(pItem))
			presp->totalExecRate = (uint8)atoi(pItem->valuestring);
		pItem = cJSON_GetObjectItem(pData,"curAppExecRate");
		if(cJSON_IsString(pItem))
			presp->curAppExecRate = (uint8)atoi(pItem->valuestring);
		pItem = cJSON_GetObjectItem(pData,"curAppTaskProp");
		if(cJSON_IsString(pItem))
			presp->curAppTaskProp = (uint8)atoi(pItem->valuestring);
		pItem = cJSON_GetObjectItem(pData,"curAppTotalTasks");
		if(cJSON_IsString(pItem))
			presp->curAppTotalTasks = (uint8)atoi(pItem->valuestring);
		pItem = cJSON_GetObjectItem(pData,"totalSuccRate");
		if(cJSON_IsString(pItem))
			presp->totalSuccRate = (uint8)atoi(pItem->valuestring);
		pItem = cJSON_GetObjectItem(pData,"curAppSuccRate");
		if(cJSON_IsString(pItem))
			presp->curAppSuccRate = (uint8)atoi(pItem->valuestring);
		cllMsg_Rx->wDatalen = sizeof(CLL_GETRUNSTATE_RESP_T);
	}
}

static void _cll_rx_ReportEvent(uint8 fid,HPARA hPayLoad)
{
	cJSON *pData=NULL;
	cJSON *pItem=NULL;
	uint32 len = 0;
	CLL_REPORTEVENT_T rptevent;
	uint8 *pBuf=NULL;

	pData = cJSON_GetObjectItem((cJSON *)hPayLoad,"data");
	if(!cJSON_IsObject(pData))
		return;
	pItem = cJSON_GetObjectItem(pData,"port");
	if(!cJSON_IsString(pItem))
		return;
	rptevent.portid = (uint8)ASCII2INTEX(pItem->valuestring,strlen(pItem->valuestring));
	pItem = cJSON_GetObjectItem(pData,"srcAddr");
	if(!cJSON_IsString(pItem))
		return;
	Str2Oct(pItem->valuestring,rptevent.srcAddr,6);
	pItem = cJSON_GetObjectItem(pData,"DI");
	if(!cJSON_IsString(pItem))
		return;
	rptevent.DI = (uint32)ASCII2INTEX(pItem->valuestring,strlen(pItem->valuestring));
	pItem = cJSON_GetObjectItem(pData,"frame");
	if(!cJSON_IsString(pItem))
		return;
	len  = strlen(pItem->valuestring);
	len  = len/2 + 1;
	len  = ((len+1023)/1024)*1024;
	pBuf = gdw698_malloc(len);
	if(pBuf)
	{
		rptevent.datalen = (uint16)Str2Oct(pItem->valuestring,pBuf,strlen(pItem->valuestring));
		rptevent.pframe  = pBuf;
		if(_fSmeterRecData)
			_fSmeterRecData(fid,(HPARA)&rptevent);
		gdw698_free(pBuf);
	}
}

static void _cll_rx_GetPortSumInfo(uint8 fid,HPARA hPayLoad)
{
	cJSON *pData=NULL;
	cJSON *pArry=NULL;
	cJSON *pItem=NULL;
	cJSON *pSubItem=NULL;
	int i,num;

	CHECKPTR0(cllMsg_Rx);

	if((cllMsg_Rx->byRxValid==0) && (cllMsg_Rx->byFid == fid))
	{
		CLL_PORTSUM_T *presp = (CLL_PORTSUM_T *)cllMsg_Rx->byData;
		pData = cJSON_GetObjectItem((cJSON *)hPayLoad,"data");
		if(!cJSON_IsObject(pData))
			return;
		pArry = cJSON_GetObjectItem(pData,"portInfo");
		if(!cJSON_IsArray(pArry))
			return;
		num = cJSON_GetArraySize(pArry);
		presp->portnum = 0;
		for (i=0;(i<num) && (i<CLL_MAX_PORT_INFO);i++)
		{
			pItem = cJSON_GetArrayItem(pArry,i);
			if(!cJSON_IsObject(pItem))
				continue;
			pSubItem = cJSON_GetObjectItem(pItem,"port");
			if(!cJSON_IsString(pSubItem))
				continue;
			presp->chginfo[i].portid = (uint8)ASCII2INTEX(pSubItem->valuestring,strlen(pSubItem->valuestring));
			pSubItem = cJSON_GetObjectItem(pItem,"state");
			if(!cJSON_IsString(pSubItem))
				continue;
			if(strcmp(pSubItem->valuestring,"online") == 0)
				presp->chginfo[i].state = e_cll_state_online;
			else
				presp->chginfo[i].state = e_cll_state_offline;
			presp->portnum++;
		}
		cllMsg_Rx->byRxValid = 1;
		cllMsg_Rx->wDatalen = sizeof(CLL_PORTSUM_T);
	}
}

static void _cll_rx_GetPortDetailInfo(uint8 fid,HPARA hPayLoad)
{
	cJSON *pData=NULL;
	cJSON *pArry=NULL;
	cJSON *pItem=NULL;
	cJSON *pSubItem=NULL;
	int i,num,len;

	CHECKPTR0(cllMsg_Rx);

	if((cllMsg_Rx->byRxValid==0) && (cllMsg_Rx->byFid == fid))
	{
		CLL_GETDETAILINFO_RESP_T *presp = (CLL_GETDETAILINFO_RESP_T *)cllMsg_Rx->byData;
		pData = cJSON_GetObjectItem((cJSON *)hPayLoad,"data");
		if(!cJSON_IsObject(pData))
			return;
		pArry = cJSON_GetObjectItem(pData,"portInfo");
		if(!cJSON_IsArray(pArry))
			return;
		num = cJSON_GetArraySize(pArry);
		presp->portnum = 0;
		for (i=0;(i<num) && (i<CLL_MAX_PORT_INFO);i++)
		{
			pItem = cJSON_GetArrayItem(pArry,i);
			if(!cJSON_IsObject(pItem))
				continue;
			pSubItem = cJSON_GetObjectItem(pItem,"port");
			if(!cJSON_IsString(pSubItem))
				continue;
			presp->portinfos[i].portid = (uint8)ASCII2INTEX(pItem->valuestring,strlen(pItem->valuestring));
			pSubItem = cJSON_GetObjectItem(pItem,"port_func");
			if(!cJSON_IsString(pSubItem))
				continue;
			len = min(strlen(pSubItem->valuestring),sizeof(presp->portinfos[i].port_func)-1);
			memcpy(presp->portinfos[i].port_func,pSubItem->valuestring,len);
            pSubItem = cJSON_GetObjectItem(pItem,"port_devname");
			if(!cJSON_IsString(pSubItem))
				continue;
			len = min(strlen(pSubItem->valuestring),sizeof(presp->portinfos[i].port_devname)-1);
			memcpy(presp->portinfos[i].port_devname,pSubItem->valuestring,len);
			pSubItem = cJSON_GetObjectItem(pItem,"port_halname");
			if(!cJSON_IsString(pSubItem))
				continue;
			len = min(strlen(pSubItem->valuestring),sizeof(presp->portinfos[i].port_halname)-1);
			memcpy(presp->portinfos[i].port_halname,pSubItem->valuestring,len);
			pSubItem = cJSON_GetObjectItem(pItem,"channel_idx");
			if(!cJSON_IsString(pSubItem))
				continue;
			presp->portinfos[i].channel_idx = (uint8)atoi(pSubItem->valuestring);
			pSubItem = cJSON_GetObjectItem(pItem,"mod_slot");
			if(!cJSON_IsString(pSubItem))
				continue;
			presp->portinfos[i].mod_slot = (uint8)atoi(pSubItem->valuestring);
			pSubItem = cJSON_GetObjectItem(pItem,"mod_pid");
			if(!cJSON_IsString(pSubItem))
				continue;
			presp->portinfos[i].mod_pid = (uint32)ASCII2INTEX(pSubItem->valuestring,strlen(pSubItem->valuestring));
			pSubItem = cJSON_GetObjectItem(pItem,"mod_vid");
			if(!cJSON_IsString(pSubItem))
				continue;
			presp->portinfos[i].mod_vid = (uint32)ASCII2INTEX(pSubItem->valuestring,strlen(pSubItem->valuestring));
			pSubItem = cJSON_GetObjectItem(pItem,"mod_verdate");
			if(!cJSON_IsString(pSubItem))
				continue;
			len = min(strlen(pSubItem->valuestring),sizeof(presp->portinfos[i].mod_verdate)-1);
			memcpy(presp->portinfos[i].mod_verdate,pSubItem->valuestring,len);

			pSubItem = cJSON_GetObjectItem(pItem,"mod_ver");
			if(!cJSON_IsString(pSubItem))
				continue;
			len = min(strlen(pSubItem->valuestring),sizeof(presp->portinfos[i].mod_ver)-1);
			memcpy(presp->portinfos[i].mod_ver,pSubItem->valuestring,len);

			pSubItem = cJSON_GetObjectItem(pItem,"mod_vendorid");
			if(!cJSON_IsString(pSubItem))
				continue;
			len = min(strlen(pSubItem->valuestring),sizeof(presp->portinfos[i].mod_vendorid)-1);
			memcpy(presp->portinfos[i].mod_vendorid,pSubItem->valuestring,len);

			pSubItem = cJSON_GetObjectItem(pItem,"mod_chipid");
			if(!cJSON_IsString(pSubItem))
				continue;
			len = min(strlen(pSubItem->valuestring),sizeof(presp->portinfos[i].mod_chipid)-1);
			memcpy(presp->portinfos[i].mod_chipid,pSubItem->valuestring,len);

			pSubItem = cJSON_GetObjectItem(pItem,"mod_type");
			if(!cJSON_IsString(pSubItem))
				continue;
			len = min(strlen(pSubItem->valuestring),sizeof(presp->portinfos[i].mod_type)-1);
			memcpy(presp->portinfos[i].mod_type,pSubItem->valuestring,len);

			pSubItem = cJSON_GetObjectItem(pItem,"mod_id");
			if(!cJSON_IsString(pSubItem))
				continue;
			len = min(strlen(pSubItem->valuestring),sizeof(presp->portinfos[i].mod_id)-1);
			memcpy(presp->portinfos[i].mod_id,pSubItem->valuestring,len);

			presp->portnum++;
		}
		cllMsg_Rx->wDatalen = sizeof(CLL_PORTSUM_T);
	}
}

static void _cll_rx_GetReportPortChg(uint8 fid,HPARA hPayLoad)
{
	cJSON *pData=NULL;
	cJSON *pArry=NULL;
	cJSON *pItem=NULL;
	cJSON *pSubItem=NULL;
	CLL_REPORT_PORTCHG_T rptchg;
	int i,num;

	pData = cJSON_GetObjectItem((cJSON *)hPayLoad,"data");
	if(!cJSON_IsObject(pData))
		return;
	pArry = cJSON_GetObjectItem(pData,"portInfo");
	if(!cJSON_IsArray(pArry))
		return;
	num = cJSON_GetArraySize(pArry);
	rptchg.portnum = 0;
	for (i=0;(i<num) && (i<CLL_MAX_PORT_INFO);i++)
	{
		pItem = cJSON_GetArrayItem(pArry,i);
		if(!cJSON_IsObject(pItem))
			continue;
		pSubItem = cJSON_GetObjectItem(pItem,"port");
		if(!cJSON_IsString(pSubItem))
			continue;
		rptchg.chginfo[i].portid = (uint8)ASCII2INTEX(pSubItem->valuestring,strlen(pSubItem->valuestring));
		pSubItem = cJSON_GetObjectItem(pItem,"state");
		if(!cJSON_IsString(pSubItem))
			continue;
		if(strcmp(pSubItem->valuestring,"online") == 0)
			rptchg.chginfo[i].state = e_cll_state_online;
        else
			rptchg.chginfo[i].state = e_cll_state_offline;
		rptchg.portnum++;
	}
	if(_fSmeterRecData)
		_fSmeterRecData(fid,(HPARA)&rptchg);
}

static void _cll_rx_PortCommState(uint8 fid,HPARA hPayLoad)
{
	cJSON *pData=NULL;
	cJSON *pItem=NULL;

	CHECKPTR0(cllMsg_Rx);

	if((cllMsg_Rx->byRxValid==0) && (cllMsg_Rx->byFid == fid))
	{
		CLL_COMMSTATE_RESP_T *presp = (CLL_COMMSTATE_RESP_T *)cllMsg_Rx->byData;
		pData = cJSON_GetObjectItem((cJSON *)hPayLoad,"data");
		if(!cJSON_IsObject(pData))
			return;
		pItem = cJSON_GetObjectItem(pData,"port");
		if(!cJSON_IsString(pItem))
			return;
		presp->portid = (uint8)ASCII2INTEX(pItem->valuestring,strlen(pItem->valuestring));
		pItem = cJSON_GetObjectItem(pData,"state");
		if(!cJSON_IsString(pItem))
			return;
		if(strcmp(pItem->valuestring,"commNormal") == 0)
			presp->state = e_cll_comm_commNormal;
		else if(strcmp(pItem->valuestring,"portErr") == 0)
			presp->state = e_cll_comm_portErr;
		else if(strcmp(pItem->valuestring,"resetPort") == 0)
			presp->state = e_cll_comm_resetPort;
		pItem = cJSON_GetObjectItem(pData,"lastResetTime");
		if(!cJSON_IsString(pItem))
			return;
		pItem = cJSON_GetObjectItem(pData,"lastCommTime");
		if(!cJSON_IsString(pItem))
			return;
		cllMsg_Rx->wDatalen = sizeof(CLL_COMMSTATE_RESP_T);
	}
}

static void _cll_rx_ProxyFrame(uint8 fid,HPARA hPayLoad)
{
	cJSON *pData=NULL;
	cJSON *pItem=NULL;
	uint32 len = 0;
	uint8 *pBuf=NULL;

	CHECKPTR0(cllMsg_Rx);

	if((cllMsg_Rx->byRxValid==0) && (cllMsg_Rx->byFid == fid))
	{
		CLL_PROXYFRAME_RESP_T *presp = (CLL_PROXYFRAME_RESP_T *)cllMsg_Rx->byData;
		pData = cJSON_GetObjectItem((cJSON *)hPayLoad,"data");
		if(!cJSON_IsObject(pData))
			return;
		pItem = cJSON_GetObjectItem(pData,"errmsg");
		if(cJSON_IsString(pItem))
			memcpy(presp->errmsg,pItem->valuestring,min(strlen(pItem->valuestring),sizeof(presp->errmsg)-1));
		pItem = cJSON_GetObjectItem(pData,"taskID");
		if(cJSON_IsString(pItem))
			presp->taskid = (uint16)atoi(pItem->valuestring);
		pItem = cJSON_GetObjectItem(pData,"port");
		if(cJSON_IsString(pItem))
			presp->portid = (uint8)ASCII2INTEX(pItem->valuestring,strlen(pItem->valuestring));
		pItem = cJSON_GetObjectItem(pData,"frame");
		if(cJSON_IsString(pItem))
		{
			len  = strlen(pItem->valuestring);
			len  = len/2 + 1;
			len  = ((len+1023)/1024)*1024;
			pBuf = gdw698_malloc(len);
			if(pBuf)
			{
				presp->datalen = (uint16)Str2Oct(pItem->valuestring,pBuf,strlen(pItem->valuestring));
				if(presp->datalen < (sizeof(cllMsg_Rx->byData)-sizeof(CLL_PROXYFRAME_RESP_T)))
					memcpy(&presp->databuff[0],pBuf,presp->datalen);
				else
					presp->datalen = 0;
				gdw698_free(pBuf);
			}
		}
		//数据复制完成后再通知等待方；失败应答也返回，由调用方检查帧内容
		cllMsg_Rx->wDatalen = (uint16)(sizeof(CLL_PROXYFRAME_RESP_T)+presp->datalen);
		cllMsg_Rx->byRxValid = 1;
	}
}

static uint8 _cll_GetfidValue(char *szfid)
{
	uint8 i;

	for(i = 0; i < ArraySize(_cllFidRefer); i++)
	{
		if(strcmp(szfid, _cllFidRefer[i].name) == 0)
			return _cllFidRefer[i].id;
	}
	return 0;
}

static BOOL _cll_GetfidName(uint8 fid,char *pName)
{
	uint8 i;

	for(i = 0; i < ArraySize(_cllFidRefer); i++)
	{
		if(_cllFidRefer[i].id == fid)
		{
			strncpy(pName,_cllFidRefer[i].name,strlen(_cllFidRefer[i].name));
			return TRUE;
		}
	}
	return FALSE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _cll_rx_monitor
//	函数功能 : 抄表调度S-meter服务接收处理函数
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月1日
//	返 回 值 : void
//	参数说明 : szfid 接口功能字段 hPayLoad 数据区
///////////////////////////////////////////////////////////////
static void _cll_rx_monitor(char *szfid,HPARA hPayLoad)
{
    uint8 fid = _cll_GetfidValue(szfid);

	switch(fid)
	{
	case CM_FID_ONLINE:         _cll_rx_Online(hPayLoad);            break;
	case CM_FID_GET_VER:        _cll_rx_GetVersion(fid,hPayLoad);    break;
	case CM_FID_ADD_NORMTASK:   _cll_rx_AddNormTask(fid,hPayLoad);   break;
    case CM_FID_DEL_TASK:       _cll_rx_DelTask(fid,hPayLoad);       break;
	case CM_FID_ADD_REALTASK:   _cll_rx_AddRealTask(fid,hPayLoad);   break;
	case CM_FID_RPT_DATA:       _cll_rx_ReportData(fid,hPayLoad);    break;
	case CM_FID_RPT_STA:        _cll_rx_ReportState(fid,hPayLoad);    break;
	case CM_FID_GET_TASKSTA:    _cll_rx_GetPortTaskState(fid,hPayLoad); break;
	case CM_FID_GET_TASKLIST:   _cll_rx_GetPortTaskList(fid,hPayLoad); break;

	case CM_FID_GET_RUNSTA:     _cll_rx_GetRunState(fid,hPayLoad); break;
	case CM_FID_RPT_EVENT:      _cll_rx_ReportEvent(fid,hPayLoad); break;
	case CM_FID_GET_SUMINFO:    _cll_rx_GetPortSumInfo(fid,hPayLoad); break;
	case CM_FID_GET_DETAILINFO: _cll_rx_GetPortDetailInfo(fid,hPayLoad); break;
	case CM_FID_RPT_CHG:        _cll_rx_GetReportPortChg(fid,hPayLoad); break;
	case CM_FID_COM_STA:        _cll_rx_PortCommState(fid,hPayLoad); break;
	case CM_FID_PROXY:          _cll_rx_ProxyFrame(fid,hPayLoad); break;
	}
}

static void cllMsg_CallBack(char *topic, void *payload, uint32 payloadlen)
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
	_cll_rx_monitor(parse[4],pRoot);
_exit:
	if(parse)
	{
		if (mosquitto_sub_topic_tokens_free(&parse, funcNum) != (int)MOSQ_ERR_SUCCESS)
			Trace("Reversal free err");
	}
	if(pRoot)
		cJSON_Delete(pRoot);
}

static void _cll_make_portParam(CLL_PORT_PARAM_T *pPara,char *pData)
{
	char szparity[2] = {0};
	memcpy(szparity,&pPara->parity,1);
    sprintf(pData,"%d-%d-%s-%d-%d-%d",pPara->bps,pPara->databit,szparity,pPara->stopbit,pPara->timeout_ms,pPara->max_byte);
}

static void _cll_make_token(char *pData)
{
	sprintf(pData,"%d",_cll_token_value++);
}

static HPARA _cll_create_PayLoadHead(TCLLJsnHead *pHead)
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

static BOOL _cll_make_PushTopic(uint8 fid,char *srcname,char *topic,uint8 topiclen)
{
	char fidName[50] = {0};

    if( _cll_GetfidName(fid,fidName) )
	{
		snprintf(topic,topiclen,"/sys.tasksched/%s/S-meter/%s",srcname,fidName);
		return TRUE;
	}
	return FALSE;
}

static void _cll_mqtt_PushMessage(TCLLJsnHead *pHead,cJSON *pRoot)
{
	char *p = NULL;
	char topic[128];

	p = cJSON_PrintUnformatted(pRoot);
	if(p)
	{
		if(_cll_make_PushTopic(pHead->nfid,szAppName,topic,128))
		{
			mqtt_Publish(topic,(uint8 *)p,strlen(p));
			//			json_Trace(topic,p);
		}
		cJSON_free(p);
	}
}

static BOOL _cll_req_Information(TCLLJsnHead *pHead,cJSON *pRoot,uint32 dwMaxDelay,uint8 *pReponseData,uint16 *pwLen)
{
	BOOL bRc=FALSE;

#define TIMER_LOOP	10

	CHECKPTR(cllMsg_Rx,FALSE);

	os_SEM_P(_PV_cllmeter);
	cllMsg_Rx->byRxValid	= 0;
	cllMsg_Rx->byFid = pHead->nfid;
	cllMsg_Rx->wDatalen = 0;
	memset(cllMsg_Rx->byData,0,sizeof(cllMsg_Rx->byData));
    _cll_mqtt_PushMessage(pHead,pRoot);

	while (dwMaxDelay>TIMER_LOOP)
	{
		if(cllMsg_Rx->byRxValid == 1)
		{
			if(pReponseData)
			{
				if((*pwLen) < (uint16)cllMsg_Rx->wDatalen)
				{
					Trace("cll rx %d buffer not enough %d / %d !",pHead->nfid,(*pwLen),cllMsg_Rx->wDatalen);
				}
				else
					(*pwLen) = (uint16)cllMsg_Rx->wDatalen;
				memcpy(pReponseData,cllMsg_Rx->byData,(*pwLen));
			}
			bRc	= TRUE;
			break;
		}
		os_Sleep(TIMER_LOOP);
		dwMaxDelay -= TIMER_LOOP;
	}
	if(!bRc)
		*pwLen	= 0;
	os_SEM_V(_PV_cllmeter);
	return bRc;
}

static BOOL _cll_get_GetVersion(TCLLJsnHead *pHead,uint8 *pOutData,uint16 wMaxLen)
{
	cJSON *pRoot = NULL;
	uint16 len = wMaxLen;
	BOOL bRc = FALSE;

	pRoot = _cll_create_PayLoadHead(pHead);
	CHECKPTR(pRoot,FALSE);
    bRc = _cll_req_Information(pHead,pRoot,1000,pOutData,&len);
	cJSON_Delete(pRoot);
	return bRc;
}

BOOL cllMeter_GetVersion(uint8 *pOutData,uint16 wMaxLen)
{
	TCLLJsnHead jsnHead={0};

	jsnHead.nfid = CM_FID_GET_VER;
	jsnHead.jsn_token.byType = 2;
	_cll_make_token(jsnHead.jsn_token.szToken);
	if( _cll_get_GetVersion(&jsnHead,pOutData,wMaxLen) )
	{
		return TRUE;
	}
	return FALSE;
}

static BOOL _cll_add_AddNormTask(TCLLJsnHead *pHead,uint8 *pOutData,uint16 wMaxLen)
{
	cJSON *pRoot = NULL;
	cJSON *pData = NULL;
	cJSON *pTask = NULL;
	cJSON *pItem = NULL;
	uint16 len = wMaxLen;
	BOOL bRc = FALSE;

	CHECKPTR(pOutData,FALSE);
	pRoot = _cll_create_PayLoadHead(pHead);
	CHECKPTR(pRoot,FALSE);
	pData = cJSON_CreateObject();
	CHECKGOTO(pData,NULL,_exit);
	cJSON_AddItemToObject(pRoot,"data",pData);
	pTask = cJSON_CreateArray();
	CHECKGOTO(pTask,NULL,_exit);
	cJSON_AddItemToObject(pData,"taskInfo",pTask);
    pItem = cJSON_CreateObject();
	CHECKGOTO(pItem,NULL,_exit);
	cJSON_AddItemToArray(pTask,pItem);
	cJSON_AddStringToObject(pItem,"port",pHead->jsn_port);
	cJSON_AddStringToObject(pItem,"taskID",pHead->jsn_taskid);
    cJSON_AddStringToObject(pItem,"taskPatternWord",pHead->jsn_word);
	cJSON_AddStringToObject(pItem,"portParam",pHead->jsn_param);
	cJSON_AddStringToObject(pItem,"dstAddr",pHead->jsn_dstAddr);
	cJSON_AddStringToObject(pItem,"protocol",pHead->jsn_protocol);
	cJSON_AddStringToObject(pItem,"timeout",pHead->jsn_timeout);
    cJSON_AddStringToObject(pItem,"frame",(char*)pHead->jsn_frame);
    bRc = _cll_req_Information(pHead,pRoot,1000,pOutData,&len);
_exit:
	cJSON_Delete(pRoot);
	return bRc;
}

BOOL cllMeter_AddNormTask(CLL_ADDNORMTASK_T *pNormal,uint8 *pOutData,uint16 wMaxLen)
{
	TCLLJsnHead jsnHead={0};
	uint8 *pBuff = NULL;
	BOOL bRc = FALSE;
	uint32 len;
	uint8 i;

	jsnHead.nfid = CM_FID_ADD_NORMTASK;
	jsnHead.jsn_token.byType = 2;
	_cll_make_token(jsnHead.jsn_token.szToken);
	sprintf(jsnHead.jsn_port,"%02x",pNormal->portid);
	sprintf(jsnHead.jsn_taskid,"%d",pNormal->taskid);
	sprintf(jsnHead.jsn_word,"%02x",pNormal->patternword);
	_cll_make_portParam(&pNormal->param,jsnHead.jsn_param);
	Oct2Str(pNormal->dstAddr,6,jsnHead.jsn_dstAddr,sizeof(jsnHead.jsn_dstAddr));
    sprintf(jsnHead.jsn_protocol,"%02x",pNormal->protocol);
    sprintf(jsnHead.jsn_timeout,"%d",pNormal->timeout);
	pBuff = (uint8*)hex2string(pNormal->pframe,(uint32)pNormal->framelen,&len);
    CHECKPTR(pBuff,FALSE);
	jsnHead.jsn_frame = pBuff;
	for(i = 0; i < 1; i++)
	{
		if( _cll_add_AddNormTask(&jsnHead,pOutData,wMaxLen) )
		{
			bRc = TRUE;
			break;
		}
	}
	free(pBuff);
	return bRc;
}

static BOOL _cll_del_DelTask(TCLLJsnHead *pHead,uint8 *pOutData,uint16 wMaxLen)
{
	cJSON *pRoot = NULL;
	cJSON *pData = NULL;
	cJSON *pTask = NULL;
	cJSON *pItem = NULL;
	uint16 len = wMaxLen;
	BOOL bRc = FALSE;

	CHECKPTR(pOutData,FALSE);
	pRoot = _cll_create_PayLoadHead(pHead);
	CHECKPTR(pRoot,FALSE);
	pData = cJSON_CreateObject();
	CHECKGOTO(pData,NULL,_exit);
	cJSON_AddItemToObject(pRoot,"data",pData);
	cJSON_AddStringToObject(pData,"delAllTasks",pHead->jsn_delalltask);
	pTask = cJSON_CreateArray();
	CHECKGOTO(pTask,NULL,_exit);
	cJSON_AddItemToObject(pData,"delTaskInfo",pTask);
	if(strcmp(pHead->jsn_delalltask,"false") == 0)
	{
		pItem = cJSON_CreateObject();
		CHECKGOTO(pItem,NULL,_exit);
		cJSON_AddItemToArray(pTask,pItem);
		cJSON_AddStringToObject(pItem,"port",pHead->jsn_port);
		cJSON_AddStringToObject(pItem,"taskID",pHead->jsn_taskid);
	}
    bRc = _cll_req_Information(pHead,pRoot,1000,pOutData,&len);
_exit:
	cJSON_Delete(pRoot);
	return bRc;
}

BOOL cllMeter_DelTask(CLL_DELTASK_T *pDel,uint8 *pOutData,uint16 wMaxLen)
{
	TCLLJsnHead jsnHead={0};
	uint8 i;

	jsnHead.nfid = CM_FID_DEL_TASK;
	jsnHead.jsn_token.byType = 2;
	_cll_make_token(jsnHead.jsn_token.szToken);
	if(pDel->delall)
		sprintf(jsnHead.jsn_delalltask,"%s","true");
	else
		sprintf(jsnHead.jsn_delalltask,"%s","false");
	snprintf(jsnHead.jsn_port,sizeof(jsnHead.jsn_port),"%02x",pDel->portid);
	snprintf(jsnHead.jsn_taskid,sizeof(jsnHead.jsn_taskid),"%d",pDel->taskid);
	for(i = 0; i < 2; i++)
	{
		if( _cll_del_DelTask(&jsnHead,pOutData,wMaxLen) )
		{
			return TRUE;
		}
	}
	return FALSE;
}

static BOOL _cll_add_AddRealTask(TCLLJsnHead *pHead,uint8 *pOutData,uint16 wMaxLen)
{
	cJSON *pRoot = NULL;
	cJSON *pData = NULL;
	uint16 len = wMaxLen;
	BOOL bRc = FALSE;

	pRoot = _cll_create_PayLoadHead(pHead);
	CHECKPTR(pRoot,FALSE);
	pData = cJSON_CreateObject();
	CHECKGOTO(pData,NULL,_exit);
	cJSON_AddItemToObject(pRoot,"data",pData);
	cJSON_AddStringToObject(pData,"port",pHead->jsn_port);
	cJSON_AddStringToObject(pData,"taskID",pHead->jsn_taskid);
    cJSON_AddStringToObject(pData,"taskPatternWord",pHead->jsn_word);
	cJSON_AddStringToObject(pData,"portParam",pHead->jsn_param);
	cJSON_AddStringToObject(pData,"dstAddr",pHead->jsn_dstAddr);
	cJSON_AddStringToObject(pData,"protocol",pHead->jsn_protocol);
	cJSON_AddStringToObject(pData,"timeout",pHead->jsn_timeout);
    cJSON_AddStringToObject(pData,"frame",(char*)pHead->jsn_frame);
    bRc = _cll_req_Information(pHead,pRoot,1000,pOutData,&len);
_exit:
	cJSON_Delete(pRoot);
	return bRc;
}

BOOL cllMeter_AddRealTask(CLL_ADDREALTASK_T *pNormal,uint8 *pOutData,uint16 wMaxLen)
{
	TCLLJsnHead jsnHead={0};
	uint8 *pBuff = NULL;
	BOOL bRc = FALSE;
	uint32 len;
	uint8 i;

	jsnHead.nfid = CM_FID_ADD_REALTASK;
	jsnHead.jsn_token.byType = 2;
	_cll_make_token(jsnHead.jsn_token.szToken);
	sprintf(jsnHead.jsn_port,"%02x",pNormal->portid);
	sprintf(jsnHead.jsn_taskid,"%d",pNormal->taskid);
	sprintf(jsnHead.jsn_word,"%02x",pNormal->patternword);
	_cll_make_portParam(&pNormal->param,jsnHead.jsn_param);
	Oct2Str(pNormal->dstAddr,6,jsnHead.jsn_dstAddr,sizeof(jsnHead.jsn_dstAddr));
    sprintf(jsnHead.jsn_protocol,"%02x",pNormal->protocol);
    sprintf(jsnHead.jsn_timeout,"%d",pNormal->timeout);
	pBuff = (uint8*)hex2string(pNormal->pframe,(uint32)pNormal->framelen,&len);
    CHECKPTR(pBuff,FALSE);
	jsnHead.jsn_frame = pBuff;
	for(i = 0; i < 1; i++)
	{
		if( _cll_add_AddRealTask(&jsnHead,pOutData,wMaxLen) )
		{
			bRc = TRUE;
			break;
		}
	}
	free(pBuff);
	return bRc;
}

static BOOL _cll_get_GetPortTaskState(TCLLJsnHead *pHead,uint8 *pOutData,uint16 wMaxLen)
{
	cJSON *pRoot = NULL;
	cJSON *pData = NULL;
	cJSON *pPort = NULL;
	cJSON *pItem = NULL;
	uint16 len = wMaxLen;
	BOOL bRc = FALSE;

	CHECKPTR(pOutData,FALSE);
	pRoot = _cll_create_PayLoadHead(pHead);
	CHECKPTR(pRoot,FALSE);
	pData = cJSON_CreateObject();
	CHECKGOTO(pData,NULL,_exit);
	cJSON_AddItemToObject(pRoot,"data",pData);
	pPort = cJSON_CreateArray();
	CHECKGOTO(pPort,NULL,_exit);
	cJSON_AddItemToObject(pData,"portInfo",pPort);
	pItem = cJSON_CreateObject();
	CHECKGOTO(pItem,NULL,_exit);
	cJSON_AddItemToArray(pPort,pItem);
	cJSON_AddStringToObject(pItem,"port",pHead->jsn_port);
    bRc = _cll_req_Information(pHead,pRoot,1000,pOutData,&len);
_exit:
	cJSON_Delete(pRoot);
	return bRc;
}

BOOL cllMeter_GetPortTaskState(uint8 PortId,uint8 *pOutData,uint16 wMaxLen)
{
	TCLLJsnHead jsnHead={0};
	uint8 i;

	jsnHead.nfid = CM_FID_GET_TASKSTA;
	jsnHead.jsn_token.byType = 2;
	_cll_make_token(jsnHead.jsn_token.szToken);
	snprintf(jsnHead.jsn_port,sizeof(jsnHead.jsn_port),"%02x",PortId);
	for(i = 0; i < 2; i++)
	{
		if( _cll_get_GetPortTaskState(&jsnHead,pOutData,wMaxLen) )
		{
			return TRUE;
		}
	}
	return FALSE;
}

#if 0
static BOOL _cll_get_GetPortTaskList(TCLLJsnHead *pHead,uint8 *pOutData,uint16 wMaxLen)
{
	cJSON *pRoot = NULL;
	cJSON *pData = NULL;
	uint16 len = wMaxLen;
	BOOL bRc = FALSE;

	CHECKPTR(pOutData,FALSE);
	pRoot = _cll_create_PayLoadHead(pHead);
	CHECKPTR(pRoot,FALSE);
	pData = cJSON_CreateObject();
	CHECKGOTO(pData,NULL,_exit);
	cJSON_AddItemToObject(pRoot,"data",pData);
	cJSON_AddStringToObject(pData,"port",pHead->jsn_port);
	cJSON_AddStringToObject(pData,"startId",pHead->jsn_startId);
	cJSON_AddStringToObject(pData,"count",pHead->jsn_count);
    bRc = _cll_req_Information(pHead,pRoot,1000,pOutData,&len);
_exit:
	cJSON_Delete(pRoot);
	return bRc;
}
#endif

BOOL cllMeter_GetPortTaskList(CLL_GETTASKLIST_T *pReq,uint8 *pOutData,uint16 wMaxLen)
{
	TCLLJsnHead jsnHead={0};
	uint8 i;

	jsnHead.nfid = CM_FID_GET_TASKLIST;
	jsnHead.jsn_token.byType = 2;
	_cll_make_token(jsnHead.jsn_token.szToken);
	snprintf(jsnHead.jsn_port,sizeof(jsnHead.jsn_port),"%02x",pReq->portid);
	snprintf(jsnHead.jsn_startId,sizeof(jsnHead.jsn_startId),"%d",pReq->startId);
	snprintf(jsnHead.jsn_count,sizeof(jsnHead.jsn_count),"%d",pReq->count);
	for(i = 0; i < 2; i++)
	{
		if( _cll_get_GetPortTaskState(&jsnHead,pOutData,wMaxLen) )
		{
			return TRUE;
		}
	}
	return FALSE;
}

static BOOL _cll_get_GetCurRunState(TCLLJsnHead *pHead,uint8 *pOutData,uint16 wMaxLen)
{
	cJSON *pRoot = NULL;
	uint16 len = wMaxLen;
	BOOL bRc = FALSE;

	CHECKPTR(pOutData,FALSE);
	pRoot = _cll_create_PayLoadHead(pHead);
	CHECKPTR(pRoot,FALSE);
    bRc = _cll_req_Information(pHead,pRoot,1000,pOutData,&len);
	cJSON_Delete(pRoot);
	return bRc;
}

BOOL cllMeter_GetCurRunState(uint8 *pOutData,uint16 wMaxLen)
{
	TCLLJsnHead jsnHead={0};
	uint8 i;

	jsnHead.nfid = CM_FID_GET_RUNSTA;
	jsnHead.jsn_token.byType = 2;
	_cll_make_token(jsnHead.jsn_token.szToken);
	for(i = 0; i < 2; i++)
	{
		if( _cll_get_GetCurRunState(&jsnHead,pOutData,wMaxLen) )
		{
			return TRUE;
		}
	}
	return FALSE;
}

static BOOL _cll_get_GetPortSumInfo(TCLLJsnHead *pHead,uint8 *pOutData,uint16 wMaxLen)
{
	cJSON *pRoot = NULL;
	uint16 len = wMaxLen;
	BOOL bRc = FALSE;

	CHECKPTR(pOutData,FALSE);
	pRoot = _cll_create_PayLoadHead(pHead);
	CHECKPTR(pRoot,FALSE);
    bRc = _cll_req_Information(pHead,pRoot,1000,pOutData,&len);
	cJSON_Delete(pRoot);
	return bRc;
}

BOOL cllMeter_GetPortSumInfo(uint8 *pOutData,uint16 wMaxLen)
{
	TCLLJsnHead jsnHead={0};
	uint8 i;

	jsnHead.nfid = CM_FID_GET_SUMINFO;
	jsnHead.jsn_token.byType = 2;
	_cll_make_token(jsnHead.jsn_token.szToken);
	for(i = 0; i < 2; i++)
	{
		if( _cll_get_GetPortSumInfo(&jsnHead,pOutData,wMaxLen) )
		{
			return TRUE;
		}
	}
	return FALSE;
}


static BOOL _cll_get_GetPortDetailInfo(TCLLJsnHead *pHead,uint8 *pOutData,uint16 wMaxLen)
{
	cJSON *pRoot = NULL;
	cJSON *pData = NULL;
	cJSON *pPort = NULL;
	cJSON *pItem = NULL;
	uint16 len = wMaxLen;
	BOOL bRc = FALSE;

	CHECKPTR(pOutData,FALSE);
	pRoot = _cll_create_PayLoadHead(pHead);
	CHECKPTR(pRoot,FALSE);
	pData = cJSON_CreateObject();
	CHECKGOTO(pData,NULL,_exit);
	cJSON_AddItemToObject(pRoot,"data",pData);
	pPort = cJSON_CreateArray();
	CHECKGOTO(pPort,NULL,_exit);
	cJSON_AddItemToObject(pData,"portInfo",pPort);
	pItem = cJSON_CreateObject();
	CHECKGOTO(pItem,NULL,_exit);
	cJSON_AddItemToArray(pPort,pItem);
	cJSON_AddStringToObject(pItem,"port",pHead->jsn_port);
    bRc = _cll_req_Information(pHead,pRoot,1000,pOutData,&len);
_exit:
	cJSON_Delete(pRoot);
	return bRc;
}

BOOL cllMeter_GetPortDetailInfo(uint8 PortId,uint8 *pOutData,uint16 wMaxLen)
{
	TCLLJsnHead jsnHead={0};
	uint8 i;

	jsnHead.nfid = CM_FID_GET_DETAILINFO;
	jsnHead.jsn_token.byType = 2;
	_cll_make_token(jsnHead.jsn_token.szToken);
	snprintf(jsnHead.jsn_port,sizeof(jsnHead.jsn_port),"%02x",PortId);
	for(i = 0; i < 2; i++)
	{
		if( _cll_get_GetPortDetailInfo(&jsnHead,pOutData,wMaxLen) )
		{
			return TRUE;
		}
	}
	return FALSE;
}

static BOOL _cll_trans_ProxyFrame(TCLLJsnHead *pHead,uint8 *pOutData,uint16 *pOutLen,uint16 wMaxLen,uint16 wTimeOut)
{
	cJSON *pRoot = NULL;
	cJSON *pData = NULL;
	uint16 len = wMaxLen;
	BOOL bRc = FALSE;

	pRoot = _cll_create_PayLoadHead(pHead);
	CHECKPTR(pRoot,FALSE);
	pData = cJSON_CreateObject();
	CHECKGOTO(pData,NULL,_exit);
	cJSON_AddItemToObject(pRoot,"data",pData);
	cJSON_AddStringToObject(pData,"taskID",pHead->jsn_taskid);
	cJSON_AddStringToObject(pData,"port",pHead->jsn_port);
	cJSON_AddStringToObject(pData,"portParam",pHead->jsn_param);
	cJSON_AddStringToObject(pData,"timeout",pHead->jsn_timeout);
    cJSON_AddStringToObject(pData,"frame",(char*)pHead->jsn_frame);
    bRc = _cll_req_Information(pHead,pRoot,wTimeOut*1000,pOutData,&len);
	if(pOutLen)
		*pOutLen = len;
_exit:
	cJSON_Delete(pRoot);
	return bRc;
}

BOOL cllMeter_ProxyFrame(CLL_PROXYFRAME_T *pTrans,uint8 *pOutData,uint16 *pOutLen,uint16 wMaxLen)
{
	TCLLJsnHead jsnHead={0};
	uint8 *pBuff = NULL;
	BOOL bRc = FALSE;
	uint32 len;

	jsnHead.nfid = CM_FID_PROXY;
	jsnHead.jsn_token.byType = 2;
	_cll_make_token(jsnHead.jsn_token.szToken);
	sprintf(jsnHead.jsn_taskid,"%d",pTrans->taskid);
	sprintf(jsnHead.jsn_port,"%02x",pTrans->portid);
	_cll_make_portParam(&pTrans->param,jsnHead.jsn_param);
    sprintf(jsnHead.jsn_timeout,"%d",pTrans->timeout);
	pBuff = (uint8*)hex2string(pTrans->pframe,(uint32)pTrans->framelen,&len);
    CHECKPTR(pBuff,FALSE);
	jsnHead.jsn_frame = pBuff;
	bRc = _cll_trans_ProxyFrame(&jsnHead,pOutData,pOutLen,wMaxLen,pTrans->timeout);
	free(pBuff);
	return bRc;
}

void cllMeter_Register_RecFunction(FV_WH fRec)
{//设置记录数据刷新接口函数
	_fSmeterRecData = fRec;
}

void cllMeter_ManagerInit(char *szName)
{
	uint32 len= strlen(szName)+1;
	char topic[128]={0};

	_PV_cllmeter = os_SEMInit();
	szAppName	= MemAlloc(len);
	memcpy(szAppName,szName,len-1);
	cllMsg_Rx = MemAlloc(sizeof(TCLLMsgResult));
	//2、数据中心订阅初始化
	sprintf(topic, "/%s/sys.tasksched/S-meter/+",szAppName);
	mqttSubscribe(topic,(FV_HHD)cllMsg_CallBack,0xFFFFFFFF);

	sprintf(topic, "/sys.brd/sys.tasksched/S-meter/+");
	mqttSubscribe(topic,(FV_HHD)cllMsg_CallBack,0xFFFFFFFF);
}

