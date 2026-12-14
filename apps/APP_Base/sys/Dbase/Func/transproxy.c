///////////////////////////////////////////////////////////////
//	文 件 名 : proxy.c
//	文件功能 : 代理传输接口
//	作    者 : 张东
//	创建时间 : 2025年09月20日
//	项目名称 : 
//	操作系统 : 
//	备    注 : 代理传输采用异步方式实现,使用流程proxy_send --> proxy_revc --> proxy_distory
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "sysData.h"
#include "DbFlat.h"
#include "Smeter.h"
#include "transproxy.h"

extern uint32 Search645_07Frame(uint8 byDirect,BOOL bForce,HPARA hBuf,uint32 dwLen,uint32 *pdwOffset);

static HPARA _PV_proxy = NULL;
static uint8 sProxyId = 0;

//代理数据
static TProxy gproxy;

//初始化缓冲区
void init_proxy(void)
{
	_PV_proxy = os_SEMInit();
	memset(&gproxy,0,sizeof(TProxy));
}

static TPCache *pGetCache(uint8 id)
{
	if(id >= MAX_REALTASK_NUM)
		return NULL;
	return &gproxy.proxy[id];
}

//获取一个Key
static uint16 _proxy_key(void)
{
	static uint16 key = 0;

	key++;
	return key;
}

//申请一个代理缓冲区
static uint8 _proxy_apply(void)
{
	TPCache *pPCache;
	uint8 i,taskId=MAX_REALTASK_NUM;

	os_SEM_P(_PV_proxy);
	for (i=0;i<MAX_REALTASK_NUM;i++)
	{
		taskId = (sProxyId+i)%MAX_REALTASK_NUM;
		pPCache = pGetCache(taskId);
		if(NULL == pPCache)
			continue;
		if((pPCache->valid&(BIT7|BIT0)) == 0)
		{
			pPCache->valid = BIT7;
			sProxyId = (taskId+1)%MAX_REALTASK_NUM;
			break;
		}
	}
	os_SEM_V(_PV_proxy);
	return taskId;
}

//透出代理发送处理
uint8 proxy_send(TProxyInfo *pData,uint32 *hash)
{
	CLL_ADDREALTASK_RESP_T result;
	TPCache *pProxy;
	CLL_ADDREALTASK_T realTask;
	uint8 *pBuf = NULL;
	uint8 id,i;
	uint32 dwRes,dwOffset;

	if (pData->len)
	{
		//申请可用缓冲区
		id = _proxy_apply();
		if(id>=MAX_REALTASK_NUM)
			return PROXY_ERR_FULL;//没有缓冲区了
		memset(&realTask,0,sizeof(CLL_ADDREALTASK_T));
		for(i=0;i<6;i++)
		{
			if(pData->addr[0] != 0)
				break;
		}
		if(i==6)
		{//传入的地址全为0
			pBuf = (uint8 *)pData->hData;
			{
				dwRes	= Search645_07Frame(1,TRUE,pBuf,(uint32)pData->len,&dwOffset);
				if((dwRes & FM_SHIELD) == FM_OK)
				{
					memcpy(pData->addr,&pBuf[dwOffset+1],6);
					pData->protocol = 1;
				}
				else
				{
					if((uint8)pBuf[4] & BIT5) //有扩展逻辑地址
						memcpy(pData->addr,&pBuf[6],6);
					else
						memcpy(pData->addr,&pBuf[5],6);
				}
			}
		}
		//拷贝参数
		memcpy(&realTask.param,&pData->param,sizeof(CLL_PORT_PARAM_T));
		InvertBuf(6,pData->addr);
		memcpy(realTask.dstAddr,pData->addr,6);	
		realTask.patternword = pData->taskWord;
		realTask.portid = pData->port;
		realTask.protocol = pData->protocol;
		realTask.timeout = pData->timeOut;
		realTask.taskid = id;
		realTask.framelen = pData->len;
		realTask.pframe = pData->hData;
		pProxy = pGetCache(id);
		memset(&result,0,sizeof(result)); 
		if(cllMeter_AddRealTask(&realTask,(uint8 *)&result,sizeof(result)))
		{
			if(strcmp((char *)result.errmsg,"ok") == 0)
			{
				pProxy->len = 0;
				pProxy->port = 0;
				pProxy->key = _proxy_key();
				pProxy->sendTime = GetMSecs();
				pProxy->timeOut = pData->timeOut;
				if(hash)
					*hash = MDW2(pProxy->key,id);
				pProxy->valid = 1;
				return PROXY_ERR_SUCCESS;
			}
		}
		pProxy->valid = 0;
	}	
	return PROXY_ERR_FAIL;
}

//获取代理接收数据，通过timeout控制是否阻塞
uint8 proxy_revc(uint32 hash,HPARA *hData,uint16 *len,uint32 timeOut)
{
	uint32 nowTime = GetMSecs();
	TPCache *pProxy;
	uint16 loopStep = 100;
	uint32 diff = 0;
	uint8 id = LLBYTE(hash);

	if(id >= MAX_REALTASK_NUM)
		return PROXY_ERR_FAIL;
	pProxy = pGetCache(id);
	//key不正确
	if(pProxy->key != HIWORD(hash))
		return PROXY_ERR_FAIL;
	//数据无效
	if((pProxy->valid&BIT0) == 0)
		return PROXY_ERR_FAIL;
	if(pProxy->valid&BIT2)
		return PROXY_ERR_TIMEOUT;
	while ((diff <= timeOut*1000)&&(timeOut))
	{
		if(pProxy->valid&(BIT1|BIT2))
			break;
		os_Sleep(loopStep);
		diff = (uint32)(GetMSecs() - nowTime);
	}
	if(pProxy->valid&BIT0)
	{
		if(pProxy->valid&BIT1)
		{
			if(hData)
			{
				if(pProxy->type)
					*hData = pProxy->dnyBuf;
				else
					*hData = pProxy->staBuf;
			}
			if(len)
				*len = pProxy->len;
			return PROXY_ERR_SUCCESS;
		}
		return PROXY_ERR_ING;
	}
	return PROXY_ERR_DEL;
}

//删除代理缓冲区内容
static void _proxy_del(uint8 id)
{
	TPCache *pProxy;

	pProxy = pGetCache(id);
	if(NULL == pProxy)
		return;
	if(pProxy->type)
	{
		if(pProxy->dnyBuf)
			MemFree(pProxy->dnyBuf);
		pProxy->dnyBuf = NULL;
	}
	memset(pProxy,0,sizeof(TPCache));
}

//销毁代理缓冲区
void proxy_distory(uint32 hash)
{
	TPCache *pProxy;

	os_SEM_P(_PV_proxy);
	pProxy = pGetCache(LLBYTE(hash));
	if(pProxy)
	{
		if(pProxy->key == HIWORD(hash))
		{
			_proxy_del(LLBYTE(hash));
		}
	}
	os_SEM_V(_PV_proxy);
}

//MQTT消息回调处理
void proxy_dealMsg(uint16 id,uint8 *pBuf,uint16 len)
{
	TPCache *pProxy = pGetCache((uint8)id);

	if(pProxy == NULL)
		return;
	if((pProxy->valid&BIT0) == 0)
		return;
	if(len > sizeof(pProxy->staBuf))
	{
		pProxy->dnyBuf = MemAlloc((len+1023)/1024*1024);
		if(NULL == pProxy->dnyBuf)
			return;
		memcpy(pProxy->dnyBuf,pBuf,len);
		pProxy->type = 1;
	}
	else if(len!=0)
	{
		pProxy->type = 0;
		memcpy(pProxy->staBuf,pBuf,len);
	}
	if(len)
		pProxy->valid |= BIT1;
	else//超时
		pProxy->valid |= BIT2;
	pProxy->len = len;
	pProxy->revcTime = GetMSecs();
}

//超时检查
void proxy_timeout(void)
{
	TPCache *pProxy;
	uint32 nowTime = GetMSecs();
	uint8 i;
	
	os_SEM_P(_PV_proxy);
	for (i=0;i<MAX_REALTASK_NUM;i++)
	{
		pProxy = pGetCache(i);
		if(NULL == pProxy)
			continue;
		if(pProxy->valid&BIT0)
		{
			if((pProxy->valid&(BIT1|BIT2)) == 0)
			{//没有接收到数据
				if((uint32)(nowTime - pProxy->sendTime) > (uint32)(pProxy->timeOut*1000))//超时直接删除
				{
					_proxy_del(i);
				}
			}
			else
			{
				if((uint32)(nowTime - pProxy->revcTime) > 5*1000) //5秒不取走直接删除
					_proxy_del(i);
			}
		}
	}
	os_SEM_V(_PV_proxy);
}

//
void proxy_param(CLL_PORT_PARAM_T *param,uint32 bps,uint8 databit,uint8 parity,uint8 stopbit,uint16 timeout,uint16 len)
{
	if(NULL == param)
		return;
	param->bps = bps;
	param->databit = databit;
	param->max_byte = len;
	param->parity = parity;
	param->stopbit = stopbit;
	param->timeout_ms = timeout;
}

//根据测量获取相关参数
BOOL proxy_mpParam(uint16 mpNo,TProxyInfo *proxy,uint8 timeOut,uint16 len)
{
	CSG_METER_T *pMp;

	pMp = pGetMeter(mpNo);
	if((NULL == pMp)||(NULL == proxy))
		return FALSE;
	proxy->param.bps = csg_GetMPBaud(mpNo);
	proxy->param.databit = pMp->cfg.basic.compara.byDD;
	if((proxy->param.databit>8)||(proxy->param.databit<5))
		proxy->param.databit = 8;
	proxy->param.max_byte = len;
	if(pMp->cfg.basic.compara.byPP == 1)
		proxy->param.parity = 'E';
	else if(pMp->cfg.basic.compara.byPP == 2)
		proxy->param.parity = 'O';
	else
		proxy->param.parity = 'N';
	if(pMp->cfg.basic.compara.bySS == 2)
		proxy->param.stopbit  = 2;
	else
		proxy->param.stopbit  = 1;

	if (proxy->param.bps < 9600)
		proxy->param.timeout_ms = 500;
	else
		proxy->param.timeout_ms = 100;

	
	if(timeOut == 0)
	{
		if(pMp->cfg.basic.nport < 0x1F)
			proxy->timeOut = 5;
#ifdef FUNC_LVTS
		else if(pMp->cfg.basic.nport >=0x34 && pMp->cfg.basic.nport <=0x37)
			proxy->timeOut = 30;
#endif
		else
			proxy->timeOut = 30;
	}
	else
		proxy->timeOut = timeOut;
	memcpy(proxy->addr,pMp->cfg.basic.addr.szaddr,6);
#ifdef FUNC_LVTS
	csg_mp_fzAddr(mpNo,&proxy->addr[0]);
#endif
	proxy->port = pMp->cfg.basic.nport;
	proxy->protocol = pMp->cfg.basic.protocol;
	return TRUE;
}





