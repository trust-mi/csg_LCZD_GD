#include "app_base.h"
#include "MServer.h"
#include "module.h"
#include "mosquitto.h"
#include "usrmqtt.h"
#if defined(FUNC_DATASHARE) || defined(FUNC_LVTS)
static void CallBack_base(HPARA hTopic, HPARA hPayLoad, uint32 dwLen);
extern void yx_mcReset(uint8 id);

#ifdef FUNC_LVTS
extern FZSta FzStatus;
static uint16 _FZ_token_value = 0;
FZData FzDatas={0};
#endif

void Init_baseTopic(void)
{
	char szTmp[128]={0};

#ifdef FUNC_LVTS
	snprintf(szTmp,128,"/%s/+/+/#",APP_NAME);
#else
	snprintf(szTmp,128,"/%s/+/S-base/#",APP_NAME);
#endif
	mqttSubscribe(szTmp, CallBack_base, 0xFFFFFFFF);
}

static cJSON *creat_payload_head(THead *head)
{
	cJSON *pRoot=NULL;

	pRoot = cJSON_CreateObject();
	CHECKPTR(pRoot,NULL);
	CHECKGOTO(cJson_make_head_csg(pRoot,&head->base.token,FALSE),FALSE,_exit);
	return pRoot;
_exit:
	cJSON_Delete(pRoot);
	return NULL;
}
/*************************************************************
*	函 数 名 : _north_parse_funCode
*	函数功能 : 通过主题功能字段解析功能码
*	处理过程 :
*	备    注 :
*	作    者 : 张东
*	时    间 : 2024年4月29日
*	返 回 值 : void
*	参数说明 : char *name
*************************************************************/
static uint8 _north_parse_funCode(char *sid,char *fid)
{
	if(strcmp(sid,"S-base") == 0)
	{
		if(strcmp(fid,"F-SetChannelFun") == 0)
			return FC_SET_YXFUNC;
		else if(strcmp(fid,"F-GetRemoteSignal") == 0)
			return FC_GET_YX;
	}
#ifdef FUNC_LVTS
	else if(strcmp(sid,"S-baseself") == 0)
	{
		if(strcmp(fid,"F-Regist") == 0)
			return FC_SET_Regist;
	}
	else if(strcmp(sid,"S-application") == 0)
	{
		if(strcmp(fid,"F-RealData") == 0)
			return FC_GET_RealData;
	}
#endif
	return FC_FUN_NULL;
}
/*************************************************************
*	函 数 名 : make_ErrName
*	函数功能 : 写错误代码
*	处理过程 :
*	备    注 :
*	作    者 : 张东
*	时    间 : 2021年1月7日
*	返 回 值 : void
*	参数说明 : uint8 byResut, char *pName, uint8 byLen
*************************************************************/
void make_ErrName(uint8 byResut, char *pName, uint8 byLen)
{
	switch (byResut)
	{
	case BASE_ERR_SUCCESS:		snprintf(pName,	byLen, "OK");					break;	//成功
	case BASE_ERR_FAIL:			snprintf(pName,	byLen, "FAIL");					break;	//错误
	}
}
/*************************************************************
*	函 数 名 : _make_push_topic
*	函数功能 : 生成发布主题
*	处理过程 :
*	备    注 :
*	作    者 : 张东
*	时    间 : 2024年5月21日
*	返 回 值 : BOOL
*	参数说明 : uint8 funcode,char *sname,char *topic,uint8 topiclen
*************************************************************/
static BOOL _make_push_topic(uint8 funcode,char *sname,char *topic,uint8 topiclen)
{
	switch (funcode)
	{
	case FC_REP_ONLINE:	    snprintf(topic,topiclen,"/sys.brd/%s/S-base/F-Online", APP_NAME); break;
	case FC_GET_YX:			snprintf(topic,topiclen,"/%s/%s/S-base/F-GetRemoteSignal", sname, APP_NAME);break;
	case FC_REP_YXCHAGE:	snprintf(topic,topiclen,"/sys.brd/%s/S-base/F-UpdateRemoteSignal",APP_NAME);break;
	case FC_SET_YXFUNC:		snprintf(topic,topiclen,"/%s/%s/S-base/F-SetChannelFun", sname, APP_NAME);break;
#ifdef FUNC_LVTS
	case FC_SET_Regist:		snprintf(topic,topiclen,"/%s/%s/S-baseself/F-Regist", sname, APP_NAME);break;
	case FC_GET_RealData:	snprintf(topic,topiclen,"/%s/%s/S-application/F-RealData", sname, APP_NAME);break;
#endif
	default:return FALSE;
	}
	return TRUE;
}
/*************************************************************
*	函 数 名 : _push_mqtt_message
*	函数功能 : 消息推送
*	处理过程 :
*	备    注 :
*	作    者 : 张东
*	时    间 : 2024年5月21日
*	返 回 值 : void
*	参数说明 : THead *head,cJSON *pRoot
*************************************************************/
static void _push_mqtt_message(THead *head,cJSON *pRoot)
{
	char *p = NULL;
	char topic[128];

	p = cJSON_Print(pRoot);
//	p = cJSON_PrintUnformatted(pRoot);
	if(p)
	{
		if(_make_push_topic(head->base.funCode,head->appName,topic,128))
		{
			mqtt_Publish(topic,(uint8 *)p,strlen(p));
			//json_Trace(topic,p);
		}
		cJSON_free(p);
	}
}
/*************************************************************
*	函 数 名 : _push_online
*	函数功能 : 微应用上线
*	处理过程 :
*	备    注 :
*	作    者 : 张东
*	时    间 : 2024年4月29日
*	返 回 值 : void
*	参数说明 : Head *head
*************************************************************/
static void _push_online(THead *head)
{
	cJSON *pRoot=NULL;
	cJSON *pData = NULL;

	pRoot = creat_payload_head(head);
	CHECKPTR0(pRoot);
	pData = cJSON_CreateObject();
	CHECKGOTO(pData,NULL,_exit);
	cJSON_AddItemToObject(pRoot,"data",pData);
	cJSON_AddStringToObject(pData,"version",APP_VERSION_CSG);
	_push_mqtt_message(head,pRoot);
_exit:
	cJSON_Delete(pRoot);
}


#ifdef FUNC_DATASHARE
/*************************************************************
*	函 数 名 : _push_get_RemoteSignal
*	函数功能 : 查询槽位信息
*	处理过程 :
*	备    注 :
*	作    者 :
*	时    间 :
*	返 回 值 :
*	参数说明 :
*************************************************************/
static void _push_get_RemoteSignal(THead *head,uint32 num,HPARA hData,uint8 rc)
{
	cJSON *pRoot,*pData,*pItem;
	cJSON *pSlot,*pInfo;
	uint8 i,j,func,status,funType;
	char szTmp[64];
	uint8 *slot = (uint8*)hData;

	pRoot = creat_payload_head(head);
	CHECKPTR0(pRoot);
	make_ErrName(rc,szTmp,32);
	cJSON_AddStringToObject(pRoot,"errmsg",szTmp);
	pData = cJSON_CreateArray();
	CHECKGOTO(pData,NULL,_exit);
	cJSON_AddItemToObject(pRoot,"data",pData);

	for (i=0;i<num;i++)
	{
		if(slot[i] == 0)
		{//本体
			TYxShark yxInfo;

			yx_pd_getStatus(&yxInfo);
			pItem = cJSON_CreateObject();
			if(NULL == pItem)
				continue;
			yx_funcGet(0,&funType,NULL);
			cJSON_AddItemToArray(pData,pItem);
			snprintf(szTmp,sizeof(szTmp),"%d",slot[i]);
			cJSON_AddStringToObject(pItem,"slotNum",szTmp);
			snprintf(szTmp,sizeof(szTmp),"%d",PD_SHAKE_TIME);
			cJSON_AddStringToObject(pItem,"DebounceTimeMs",szTmp);
			cJSON_AddStringToObject(pItem,"errmsg","ok");
			pSlot = cJSON_CreateArray();
			if(NULL == pSlot)
				continue;
			cJSON_AddItemToObject(pItem,"slotInfo",pSlot);
			for (j=1;j<=2;j++)
			{
				pInfo = cJSON_CreateObject();
				if(NULL == pInfo)
					continue;
				cJSON_AddItemToArray(pSlot,pInfo);

				snprintf(szTmp,sizeof(szTmp),"%d",j);
				cJSON_AddStringToObject(pInfo,"channelIdx",szTmp);
				snprintf(szTmp,sizeof(szTmp),"%d",(funType&(1<<(j-1)))?1:0);
				cJSON_AddStringToObject(pInfo,"channelFun",szTmp);
				if ((funType&(1<<(j-1))) == 0)
					cJSON_AddStringToObject(pInfo,"status",(yxInfo.yxshakeSta&(1<<j))?"0":"1");
				else
				{
					snprintf(szTmp,sizeof(szTmp),"%d",yxInfo.mcCount[j]);
					cJSON_AddStringToObject(pInfo,"pulseCnt",szTmp);
					yx_mcReset(j);
				}
				snprintf(szTmp,sizeof(szTmp),"%04d-%02d-%02dT%02d:%02d:%02d.%03d+0800",\
					yxInfo.tTime[j].wYear, yxInfo.tTime[j].Mon, yxInfo.tTime[j].Day, yxInfo.tTime[j].Hour, \
					yxInfo.tTime[j].Min, yxInfo.tTime[j].Sec,yxInfo.tTime[j].wMSec);
				cJSON_AddStringToObject(pInfo,"changeTime",szTmp);
			}
			yx_staClear();
		}
		else
		{
			TCsgYxBw info;
			uint8 index = slot[i]-1;

			func = module_getType(index);
			status = module_getStatus(index);

			pItem = cJSON_CreateObject();
			if(NULL == pItem)
				continue;
			cJSON_AddItemToArray(pData,pItem);
			snprintf(szTmp,sizeof(szTmp),"%d",slot[i]);
			cJSON_AddStringToObject(pItem,"slotNum",szTmp);
			snprintf(szTmp,sizeof(szTmp),"%d",PD_SHAKE_TIME);
			cJSON_AddStringToObject(pItem,"DebounceTimeMs",szTmp);
			if ((func == MODULE_TYPE_YX)&&(status))
				cJSON_AddStringToObject(pItem,"errmsg","ok");
			else
				cJSON_AddStringToObject(pItem,"errmsg","failed");

			pSlot = cJSON_CreateArray();
			if(NULL == pSlot)
				continue;
			cJSON_AddItemToObject(pItem,"slotInfo",pSlot);
			if ((func == MODULE_TYPE_YX)&&(status))
			{
				if(module_yxPdData(index,&info))
				{
					yx_funcGet(slot[i],&funType,NULL);
//					app_Trace("slot %d ",index);
					for (j=0;j<6;j++)
					{
						pInfo = cJSON_CreateObject();
						if(NULL == pInfo)
							continue;
						cJSON_AddItemToArray(pSlot,pInfo);

						snprintf(szTmp,sizeof(szTmp),"%d",j+1);
						cJSON_AddStringToObject(pInfo,"channelIdx",szTmp);
						snprintf(szTmp,sizeof(szTmp),"%d",(funType&(1<<j))?1:0);
						cJSON_AddStringToObject(pInfo,"channelFun",szTmp);
						if ((funType&(1<<j)) == 0)
							cJSON_AddStringToObject(pInfo,"status",(info.shakeSta&(1<<(j)))?"0":"1");
						else
						{
							uint32 mcCount = 0;

							module_yxMcData(index,j,&mcCount);
							snprintf(szTmp,sizeof(szTmp),"%d",mcCount);
							cJSON_AddStringToObject(pInfo,"pulseCnt",szTmp);
						}
						snprintf(szTmp,sizeof(szTmp),"%04d-%02d-%02dT%02d:%02d:%02d.%03d+0800",\
							info.tTime[j].wYear, info.tTime[j].Mon, info.tTime[j].Day, \
							info.tTime[j].Hour, info.tTime[j].Min, info.tTime[j].Sec,info.tTime[j].wMSec);
						cJSON_AddStringToObject(pInfo,"changeTime",szTmp);
						module_freshData(index,2,j,NULL);
					}
				}
			}
			else
				continue;
		}
	}
	_push_mqtt_message(head,pRoot);
_exit:
	cJSON_Delete(pRoot);
}
/*************************************************************
*	函 数 名 : _push_rep_RemoteSignal
*	函数功能 : 广播遥信变化
*	处理过程 :
*	备    注 :
*	作    者 :
*	时    间 :
*	返 回 值 :
*	参数说明 :
*************************************************************/
static void _push_rep_RemoteSignal(THead *head)
{
	cJSON *pRoot,*pChild,*pData;
	char szTmp[64];
	uint8 terNum,moduleNum;
	uint8 i,j,func,funType,status;

	terNum = yx_change_num();
	moduleNum = module_yxPdChange();
	if((terNum+moduleNum) == 0)
		return;
	pRoot = creat_payload_head(head);
	CHECKPTR0(pRoot);
	pData = cJSON_CreateArray();
	CHECKGOTO(pData,NULL,_exit);
	cJSON_AddItemToObject(pRoot,"data",pData);

	//终端本体
	if(terNum)
	{
		TYxShark yxInfo;

		yx_pd_getStatus(&yxInfo);
		yx_funcGet(0,&funType,NULL);
		for (i=1;i<=2;i++)
		{
			if((yxInfo.yxChangeFlag&(1<<i)) == 0)
				continue;
			pChild = cJSON_CreateObject();
			if (!pChild)
				continue;
			cJSON_AddItemToArray(pData,pChild);

			cJSON_AddStringToObject(pChild,"slotNum","0");
			sprintf(szTmp,"%d",i);
			cJSON_AddStringToObject(pChild,"channelIdx",szTmp);
			snprintf(szTmp,sizeof(szTmp),"%d",(funType&(1<<(i-1)))?1:0);
			cJSON_AddStringToObject(pChild,"channelFun",szTmp);
			if ((funType&(1<<(i-1))) == 0)
			{
				cJSON_AddStringToObject(pChild,"status",(yxInfo.yxshakeSta&(1<<(i)))?"0":"1");
			}
			else
			{
				snprintf(szTmp,sizeof(szTmp),"%d",yxInfo.mcCount[i]);
				cJSON_AddStringToObject(pChild,"pulseCnt",szTmp);
				yx_mcReset(i);
			}
			snprintf(szTmp,sizeof(szTmp),"%04d-%02d-%02dT%02d:%02d:%02d.%03d+0800",\
				yxInfo.tTime[i].wYear, yxInfo.tTime[i].Mon, yxInfo.tTime[i].Day, \
				yxInfo.tTime[i].Hour, yxInfo.tTime[i].Min, yxInfo.tTime[i].Sec,yxInfo.tTime[i].wMSec);
			cJSON_AddStringToObject(pChild,"changeTime",szTmp);
		}
		yx_staClear();
	}
	if(moduleNum)
	{
		for(i=0;i<5;i++)
		{
			TCsgYxBw info;

			func = module_getType(i);
			status = module_getStatus(i);
			yx_funcGet((uint8)(i+1),&funType,NULL);
			if ((func == MODULE_TYPE_YX)&&(status))
			{
				if(module_yxPdData(i,&info))
				{
					if(info.change == 0)
						continue;
					pChild = cJSON_CreateObject();
					if (!pChild)
						continue;
					cJSON_AddItemToArray(pData,pChild);
					for (j=0;j<6;j++)
					{
						if((info.change&(1<<j)) == 0)
							continue;
						snprintf(szTmp,sizeof(szTmp),"%d",i+1);
						cJSON_AddStringToObject(pChild,"slotNum",szTmp);
						sprintf(szTmp,"%d",j+1);
						cJSON_AddStringToObject(pChild,"channelIdx",szTmp);
						snprintf(szTmp,sizeof(szTmp),"%d",(funType&(1<<j))?1:0);
						cJSON_AddStringToObject(pChild,"channelFun",szTmp);
						if ((funType&(1<<i)) == 0)
						{
							cJSON_AddStringToObject(pChild,"status",(info.shakeSta&(1<<(j)))?"0":"1");
						}
						else
						{
							uint32 mcCount = 0;

							module_yxMcData(i,j,&mcCount);
							snprintf(szTmp,sizeof(szTmp),"%d",mcCount);
							cJSON_AddStringToObject(pChild,"pulseCnt",szTmp);
						}
						app_Trace("slot %d change index %d",i,j);
						snprintf(szTmp,sizeof(szTmp),"%04d-%02d-%02dT%02d:%02d:%02d.%03d+0800",\
							info.tTime[j].wYear, info.tTime[j].Mon, info.tTime[j].Day, \
							info.tTime[j].Hour, info.tTime[j].Min, info.tTime[j].Sec,info.tTime[j].wMSec);
						cJSON_AddStringToObject(pChild,"changeTime",szTmp);
					}
					module_ycClearChange(i);
				}
			}
		}
	}
	_push_mqtt_message(head,pRoot);
_exit:
	cJSON_Delete(pRoot);
}
/*************************************************************
*	函 数 名 : _push_set_ChannelFun
*	函数功能 :
*	处理过程 :
*	备    注 :
*	作    者 :
*	时    间 :
*	返 回 值 :
*	参数说明 :
*************************************************************/
static void _push_set_ChannelFun(THead *head,uint8 rc)
{
	cJSON *pRoot=NULL;

	pRoot = creat_payload_head(head);
	CHECKPTR0(pRoot);
	if (rc == BASE_ERR_SUCCESS)
		cJSON_AddStringToObject(pRoot,"ack","true");
	else
		cJSON_AddStringToObject(pRoot,"ack","false");
	_push_mqtt_message(head,pRoot);
	cJSON_Delete(pRoot);
}

/*************************************************************
*	函 数 名 : _parse_get_RemoteSignal
*	函数功能 :
*	处理过程 :
*	备    注 :
*	作    者 :
*	时    间 :
*	返 回 值 :
*	参数说明 :
*************************************************************/
static void _parse_get_RemoteSignal(THead *head,HPARA hPayload)
{
	uint8 soltNum[5] = {0};
	uint8 num = 0;
	cJSON *pItem,*pData,*pSlot;

	pData = cJSON_GetObjectItem((cJSON *)hPayload,"data");
	if (cJSON_IsArray(pData))
	{
		cJSON_ArrayForEach(pItem,pData)
		{
			pSlot = cJSON_GetObjectItem(pItem,"slotNum");
			if(cJSON_IsString(pSlot))
			{
				soltNum[num] = (uint8)atoi(pSlot->valuestring);
				num++;
			}
		}
	}
	push_base_message(head,num,soltNum,BASE_ERR_SUCCESS);
}
/*************************************************************
*	函 数 名 : _parse_set_ChannelFun
*	函数功能 :
*	处理过程 :
*	备    注 :
*	作    者 :
*	时    间 :
*	返 回 值 :
*	参数说明 :
*************************************************************/
static void _parse_set_ChannelFun(THead *head,HPARA hPayload)
{
	uint8 slotNum,funCode;
	cJSON *pItem,*pData,*pSlot,*pFun;

	pData = cJSON_GetObjectItem((cJSON *)hPayload,"data");
	if (cJSON_IsArray(pData))
	{
		cJSON_ArrayForEach(pItem,pData)
		{
			pSlot = cJSON_GetObjectItem(pItem,"slotNum");
			pFun = cJSON_GetObjectItem(pItem,"channelValue");
			if(cJSON_IsString(pSlot) && cJSON_IsString(pFun))
			{
				slotNum = (uint8)atoi(pSlot->valuestring);
				funCode = (uint8)a2Hex(pFun->valuestring,strlen(pFun->valuestring));
				yx_funcSet(slotNum,funCode);
			}
		}
	}
	push_base_message(head,0,NULL,BASE_ERR_SUCCESS);
}
#endif

#ifdef FUNC_LVTS
static void _push_fzregist_resp(THead *head,uint8 rc)
{
	cJSON *pRoot=NULL;

	pRoot = creat_payload_head(head);
	CHECKPTR0(pRoot);
	if (rc == BASE_ERR_SUCCESS)
		cJSON_AddStringToObject(pRoot,"ack","true");
	else
		cJSON_AddStringToObject(pRoot,"ack","false");
	cJSON_AddStringToObject(pRoot,"errmsg","");
	_push_mqtt_message(head,pRoot);
	cJSON_Delete(pRoot);
}

BOOL push_FzGetRealData(uint16 mpno,uint32 dwDI,uint32 dwMaxDelay)
{//测量点屏蔽后向业务APP查询分支数据
	cJSON *pRoot=NULL;
	cJSON *data_array = NULL;
    cJSON *item = NULL;
	THead head;
	uint16 loop =10;

	memset(&head,0,sizeof(THead));
	head.base.funCode = FC_GET_RealData;
	memcpy(head.appName,FzStatus.appName,min(MAX_APPNAME_LEN-1,strlen(FzStatus.appName)));
	head.base.token.byType = TOKEN_STRING;
	sprintf(head.base.token.szToken,"%d",_FZ_token_value++);

	memset(&FzDatas,0,sizeof(FZData));
	//转换测量点
    sprintf(FzDatas.metid_str, "%d", mpno);
	//转换DI
    sprintf(FzDatas.DI_str, "%08x", dwDI);

	pRoot = creat_payload_head(&head);
	if(pRoot ==NULL)
		return FALSE;
	data_array = cJSON_CreateArray();
	if(data_array ==NULL)
		return FALSE;
	cJSON_AddItemToObject(pRoot, "data", data_array);
	item = cJSON_CreateObject();
	if(item ==NULL)
		return FALSE;
	cJSON_AddStringToObject(item, "metid", FzDatas.metid_str);
    cJSON_AddStringToObject(item, "dataid", FzDatas.DI_str);
    cJSON_AddItemToArray(data_array, item);

	_push_mqtt_message(&head,pRoot);
	cJSON_Delete(pRoot);
	FzDatas.requesttime = GetMSecs();//请求数据时间

	while (dwMaxDelay > loop)
	{
		if(FzDatas.byRxValid == 1)
		{//获取到数据
			return TRUE;
		}
		os_Sleep(loop);
		dwMaxDelay -= loop;
	}
	return FALSE;
}

static void _parse_register_message(THead *head,HPARA hPayload)
{
	cJSON *pData,*type_obj,*metid_array,*item;
	BOOL regischeck=FALSE;
	uint16 array_size,i,mpno,bit_pos;

	pData = cJSON_GetObjectItem((cJSON *)hPayload,"data");
    if (!cJSON_IsObject(pData))
	{
        return;
    }

	// 提取 type
    type_obj = cJSON_GetObjectItem(pData, "type");
    if (!cJSON_IsString(type_obj))
	{
        return;
    }

	if(strcmp(type_obj->valuestring, "register") == 0)
		regischeck = TRUE;
	else if(strcmp(type_obj->valuestring, "cancel") == 0)
		regischeck = FALSE;

    // 提取 metid 数组
    metid_array = cJSON_GetObjectItem(pData, "metid");
    if (!cJSON_IsArray(metid_array))
	{
        return;
    }

    array_size = cJSON_GetArraySize(metid_array);
    for (i = 0; i < array_size; i++)
	{
        item = cJSON_GetArrayItem(metid_array, i);
        if (!cJSON_IsString(item))
			continue;

        mpno = atoi(item->valuestring);   // 转换为整数

        // 判断属于哪个范围并设置对应位
        if (mpno >= 1600 && mpno <= 1611)
		{//分支测量点
			bit_pos = mpno - 1600;   // 0~11
            if (regischeck)
			{
                FzStatus.Fzmp_Regisvalid |= (1 << bit_pos);
            }
			else
			{
                FzStatus.Fzmp_Regisvalid &= ~(1 << bit_pos);
            }
        }
		else if (mpno >= 1640 && mpno <= 1651)
		{//分支感应模块测量点
            bit_pos = mpno - 1640;   // 0~11
            if (regischeck)
			{
                FzStatus.Fzsensormp_Regisvalid |= (1 << bit_pos);
            }
			else
			{
                FzStatus.Fzsensormp_Regisvalid &= ~(1 << bit_pos);
            }
        }
        // 其他测量点忽略
    }
	memcpy(FzStatus.appName,head->appName,min(MAX_APPNAME_LEN -1,strlen(head->appName)));
	push_base_message(head,0,NULL,BASE_ERR_SUCCESS);
}

static void _parse_RealData_message(HPARA hPayload)
{
	cJSON *ack_obj,*data_array;
	cJSON *metid_obj,*dataid_obj,*databuff_obj,*item;
    int array_size,i;
	uint8 *p=NULL;

	memset(FzDatas.databuff, 0, sizeof(FzDatas.databuff));
    //检查 ack 字段
    ack_obj = cJSON_GetObjectItem((cJSON *)hPayload, "ack");
    if (cJSON_IsString(ack_obj))
    {
        if (strcmp(ack_obj->valuestring, "false") == 0)
        {//无数据
            return;
        }
    }
    // 获取 data 数组
    data_array = cJSON_GetObjectItem((cJSON *)hPayload, "data");
    if (!cJSON_IsArray(data_array))
    {
        return;
    }

    array_size = cJSON_GetArraySize(data_array);
    //遍历数组，查找匹配的 metid 和 dataid
    for (i = 0; i < array_size; i++)
    {
        item = cJSON_GetArrayItem(data_array, i);
        if (item == NULL)
        {
            continue;
        }
        // 获取 metid
        metid_obj = cJSON_GetObjectItem(item, "metid");
        if (!cJSON_IsString(metid_obj))
        {
            continue;
        }
        // 获取 dataid
        dataid_obj = cJSON_GetObjectItem(item, "dataid");
        if (!cJSON_IsString(dataid_obj))
        {
            continue;
        }

        // 比对 metid 和 dataid 是否与请求的一致
        if (strcmp(metid_obj->valuestring, FzDatas.metid_str) == 0 &&
            strcmp(dataid_obj->valuestring, FzDatas.DI_str) == 0)
        {
            // 匹配成功，提取 databuff
            databuff_obj = cJSON_GetObjectItem(item, "databuff");
            if (cJSON_IsString(databuff_obj))
            {
                // 复制 databuff 到结构体
				p = string2hex(databuff_obj->valuestring, strlen(databuff_obj->valuestring), &FzDatas.len);
				if(FzDatas.len <= sizeof(FzDatas.databuff))
				{//
					memcpy(FzDatas.databuff,p,FzDatas.len);
					FzDatas.byRxValid =1;//数据有效
				}
            }
            break;// 找到匹配的就退出循环
        }
    }
	if(p)
		string2hexFree(p);
    return;
}
#endif

void push_base_message(THead *head,uint32 num,HPARA hData,uint8 rc)
{
	switch(head->base.funCode)
	{
#ifdef FUNC_DATASHARE
	case FC_REP_ONLINE:		_push_online(head);				break;
	case FC_GET_YX:		    _push_get_RemoteSignal(head,num,hData,rc);	break;
	case FC_REP_YXCHAGE:	_push_rep_RemoteSignal(head);	break;
	case FC_SET_YXFUNC:		_push_set_ChannelFun(head,rc);	break;
#endif
#ifdef FUNC_LVTS
	case FC_SET_Regist:		_push_fzregist_resp(head,rc);	break;
#endif
	default: break;
	}
}

/*************************************************************
*	函 数 名 : _parse_topic_code
*	函数功能 : 消息解析
*	处理过程 :
*	备    注 :
*	作    者 : 张东
*	时    间 : 2020年11月24日
*	返 回 值 : void
*	参数说明 : THead *head,HPARA hPayLoad
*************************************************************/
static void _parse_topic_code(THead *head,HPARA hPayLoad)
{
	switch(head->base.funCode)
	{
#ifdef FUNC_DATASHARE
	case FC_GET_YX:		_parse_get_RemoteSignal(head,hPayLoad);break;
	case FC_SET_YXFUNC:	_parse_set_ChannelFun(head,hPayLoad);break;
#endif
#ifdef FUNC_LVTS
	case FC_SET_Regist:	_parse_register_message(head,hPayLoad);break;
	case FC_GET_RealData: _parse_RealData_message(hPayLoad);break;
#endif
	default: return;
	}
}
/*************************************************************
*	函 数 名 : CallBack_base
*	函数功能 :
*	处理过程 :
*	备    注 :
*	作    者 : 张东
*	时    间 : 2020年11月24日
*	返 回 值 : void
*	参数说明 : HPARA hTopic, HPARA hPayLoad, uint32 dwLen
*************************************************************/
void CallBack_base(HPARA hTopic, HPARA hPayLoad, uint32 dwLen)
{//
	cJSON *pRoot=NULL;
	cJSON *pItem=NULL;
	char **parse = NULL;
	int funcNum = 0,i;
	THead head;
	BOOL bCallBack = FALSE;

	if (mosquitto_sub_topic_tokenise(hTopic, &parse, &funcNum) != (int)MOSQ_ERR_SUCCESS)
		return ;
	if(funcNum < 4)
		goto _exit;
	for (i=1;i<funcNum;i++)
	{//第一个parse为null
		if(NULL == parse[i])
			goto _exit;
	}
	{
		memset(&head,0,sizeof(THead));
		json_Trace(hTopic,(char *)hPayLoad);
		head.base.funCode = _north_parse_funCode(parse[3],parse[4]);
		memcpy(head.appName,parse[2],min(MAX_APPNAME_LEN,strlen(parse[2])));
		pRoot = cJSON_Parse(hPayLoad);
		if(NULL == pRoot)
			goto _exit;
		pItem = cJSON_GetObjectItem(pRoot,"token");
		if(!cJSON_IsString(pItem))
		{
			goto _exit;
		}
		cJson_get_token(pItem,&head.base.token);
		if((FC_FUN_NULL != head.base.funCode))
		{//
			_parse_topic_code(&head,pRoot);
		}
	}
_exit:
	if(parse)
	{
		if (mosquitto_sub_topic_tokens_free(&parse, funcNum) != (int)MOSQ_ERR_SUCCESS)
			app_Trace("Reversal free err");
	}
	if((pRoot)&&(!bCallBack))
	{
		cJSON_Delete(pRoot);
	}
}
#endif
