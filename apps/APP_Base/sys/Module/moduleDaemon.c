///////////////////////////////////////////////////////////
//	文 件 名 : moduleDaemon.c
//	文件功能 : 模组功能
//	作    者 : 张东
//	创建时间 : 2025年07月10日
//	项目名称 : Apps
//	操作系统 : Linux
//	备    注 : 模组、连接状态周期维护
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "__def.h"
#include "usrtime.h"
#include "module.h"
#include "moduleDaemon.h"
//创建5个进程，用于管理5个模组（除5G模组+电池模组）
//根据moduleinfo获取当前模组功能，根据当前模组功能实现模组管控
#define	DNC_IDLE_MS			50
//串口读写状态
#define FRAME_STS_IDLE		1		//空闲
#define FRAME_STS_TXING		2		//发送中
#define FRAME_STS_RXING		3		//接收中

static uint32 dwTimer_module = 50;
static void _RxMonitor(uint8 byType);

extern void gy_dev_mdevice(HPARA hPara);
/*************************************************************
*	函 数 名 : _OnEvent
*	函数功能 : 事件回调接口
*	处理过程 :
*	备    注 :
*	作    者 : 张东
*	时    间 : 2021年1月7日
*	返 回 值 : void
*	参数说明 : uint32 dwEventID,uint32 dwEventArg0
*************************************************************/
static void _OnEvent(uint32 dwEventID,uint32 dwEventArg0)
{
TModProxy *pMod=os_GethApp();
TGyCfg gyCfg;
uint8 byTmp = 0;

	if(dwEventID & (MEV_COMMIDLE))
	{
		switch (pMod->proStep)
		{
		case FRAME_STS_RXING:
			if(pMod->protocol.gyInfo.fGetCfg)
				pMod->protocol.gyInfo.fGetCfg(&gyCfg);
			if((pMod->protocol.m_dwHaveRxdFm)/*&&(pMod->protocol.m_Rxd.WritePtr!=pMod->protocol.m_Rxd.ReadPtr)*/)
			{
				pMod->protocol.m_dwNoDataDelay = GetMSecs();
				pMod->protocol.m_dwHaveRxdFm = 0;
				pMod->bRev = TRUE;
			}
			if(pMod->bRev)
			{
				if((uint32)(GetMSecs() - pMod->protocol.m_dwNoDataDelay) >= gyCfg.wCommIdleTime)
					byTmp = 1;
			}
			else /*if(gyCfg.dwRxDelayMax)*/
			{
				if((uint32)(GetMSecs() - pMod->protocol.m_dwNoDataDelay) >= gyCfg.dwRxDelayMax)
				{
					byTmp = 2;
				}
			}
			if(byTmp)
			{
				if(byTmp == 1)
					_RxMonitor(byTmp);
				pMod->protocol.m_dwNoDataDelay = 0;
				pMod->proStep = FRAME_STS_IDLE;
			}
			break;
		default:
			pMod->protocol.m_dwNoDataDelay = 0;
			pMod->proStep = FRAME_STS_IDLE;
		case FRAME_STS_IDLE:
			pMod->protocol.m_dwOKFrameDelay	+= DNC_IDLE_MS;
			if((pMod->protocol.m_dwOKFrameDelay > 900000)||(pMod->resetFlag))
			{//15分钟收不到合格的数据复位端口
				uint8 setType = 1;

				pMod->protocol.m_dwOKFrameDelay	= 0;
				pMod->resetFlag = 0;
				CtrlComm(pMod->protocol.dwPortID,MCC_INITCOMM,0);
				if(pMod->protocol.gyInfo.fFreshCfg)
					pMod->protocol.gyInfo.fFreshCfg(&setType,NULL,NULL);
			}
			if(pMod->protocol.gyInfo.fTxMonitor)
			{
				pMod->protocol.gyInfo.fTxMonitor();
				if(pMod->protocol.m_Txd.WritePtr > pMod->protocol.m_Txd.ReadPtr)
				{
					pMod->proStep = FRAME_STS_TXING;
//					TraceHex("Tx",pMod->protocol.m_Txd.Buf,(uint16)pMod->protocol.m_Txd.WritePtr);
				}
			}
			break;
		case FRAME_STS_TXING:
			WriteToComm(0);
			if(pMod->protocol.m_Txd.WritePtr <= pMod->protocol.m_Txd.ReadPtr)
			{
				pMod->protocol.m_dwNoDataDelay = GetMSecs();
				pMod->bRev = FALSE;
				pMod->proStep = FRAME_STS_RXING;
			}
			break;
		}
	}
	pMod->protocol.fEventMonitor(&pMod->protocol,dwEventID);
}
/*************************************************************
*	函 数 名 : _RxMonitor
*	函数功能 : 数据接收处理
*	处理过程 :
*	备    注 :
*	作    者 : 张东
*	时    间 : 2021年1月7日
*	返 回 值 : void
*	参数说明 : uint8 byType 0-正常接收，1-字符超时，2-帧超时
*************************************************************/
void _RxMonitor(uint8 byType)
{
TModProxy *pMod=os_GethApp();
TProtocol *pProtocol=&pMod->protocol;
int nMsgLen;
TGyCfg gyCfg;
uint32 dwRc=FM_ERR,dwMin,dwRxFrame=0;

	while(1)
	{
		nMsgLen = (int)(pProtocol->m_Rxd.WritePtr-pProtocol->m_Rxd.ReadPtr);
		if(nMsgLen<=0)
		{
			pProtocol->m_Rxd.WritePtr	= 0;
			pProtocol->m_Rxd.ReadPtr	= 0;
			pProtocol->m_dwHaveRxdFm	= 0;
			//对有回应的人为制造超时
			if(dwRxFrame)
			{
				if(pMod->protocol.gyInfo.fGetCfg)
					pMod->protocol.gyInfo.fGetCfg(&gyCfg);
				pMod->protocol.m_dwNoDataDelay = (uint32)(GetMSecs() - gyCfg.dwRxDelayMax);
			}
			return;
		}
		dwRc = pProtocol->gyInfo.fSearchOneFrame(&pProtocol->m_Rxd.Buf[pProtocol->m_Rxd.ReadPtr],(uint32)nMsgLen,byType!=0);
		dwMin = dwRc & (~FM_SHIELD);		//已处理过的字节数
		switch(dwRc & FM_SHIELD)
		{
		case FM_OK:
			dwRxFrame ++;
			pProtocol->m_dwResetPortCnt	= 0;	//清自动复位端口计数器
			pProtocol->m_dwOKFrameDelay	= 0;
			DisableRetry(pProtocol);
			pProtocol->m_RxdFrame.Buf	= &pProtocol->m_Rxd.Buf[pProtocol->m_Rxd.ReadPtr];  //记录有效报文的起始地址
			pProtocol->m_RxdFrame.WritePtr = dwMin; //记录有效报文的长度
//			TraceHex("Rx",&pMod->protocol.m_Rxd.Buf[pProtocol->m_Rxd.ReadPtr],(uint16)dwMin);
			if(pProtocol->gyInfo.fRxMonitor)
			{
				pProtocol->gyInfo.fRxMonitor();
				if(pMod->protocol.m_Txd.WritePtr > pMod->protocol.m_Txd.ReadPtr)
				{
//					TraceHex("Tx",pMod->protocol.m_Txd.Buf,(uint16)pMod->protocol.m_Txd.WritePtr);
					WriteToComm(0);
				}
			}
			pProtocol->m_Rxd.ReadPtr	+= dwMin; //指针移到下一报文处
			break;
		case FM_ERR:
			if(dwMin == 0)
				pProtocol->m_Rxd.ReadPtr ++;
			else
			{
//				frame_Trace("Er",&pMod->protocol.m_Rxd.Buf[pProtocol->m_Rxd.ReadPtr],(uint16)(dwMin));
				pProtocol->m_Rxd.ReadPtr += dwMin; //指针移到下一报文处
			}
			break;
		case FM_LESS:
			if(byType != 0)
			{
				pProtocol->m_Rxd.ReadPtr ++;
				continue;
			}
//			pProtocol->m_dwHaveRxdFm	= 1;
//			else
//				pProtocol->m_Rxd.ReadPtr +=	dwMin; //指针移到下一报文处
			return;
		}
	}
}

/*************************************************************
*	函 数 名 : _mapRxMonitor
*	函数功能 : 代理数据接口
*	处理过程 : 有数据返回时调用
*	备    注 :
*	作    者 : 张东
*	时    间 : 2021年1月7日
*	返 回 值 : void
*	参数说明 : void
*************************************************************/
void _moduleRxMonitor(void)
{
	TModProxy *pMod=os_GethApp();

	if(pMod->protocol.m_Txd.WritePtr > pMod->protocol.m_Txd.ReadPtr)
		WriteToComm(0);
	_RxMonitor(0);
}

//检查模组状态
static void _mdevice_check(void)
{
	TModProxy *pMod=os_GethApp();
	uint8 type;
	
	//检查模组状态
	type = module_getType(pMod->slotPort);
	if(type != 0xFF)
	{//模组存在
		if(!module_baseUseType(type))
			type = MODULE_TYPE_NULL;
	}
	else
	{//模组不存在
		type = MODULE_TYPE_NULL;
	}
	if(pMod->type != type)
	{//模组状态发生变化
		pMod->type = type;
		//重新刷新下模组
		pMod->resetFlag = 1;
	}
}

/*************************************************************
*	函 数 名 : _OnTimeOut
*	函数功能 : 定时器
*	处理过程 :
*	备    注 :
*	作    者 : 张东
*	时    间 : 2021年1月7日
*	返 回 值 : void
*	参数说明 : uint32 dwTimerID
*************************************************************/
static void _OnTimeOut(uint32 dwTimerID)
{
	//模组状态检查
	_mdevice_check();
}

/*************************************************************
*	函 数 名 : _mdevice_init
*	函数功能 : 任务相关初始化
*	处理过程 :
*	备    注 :
*	作    者 : 张东
*	时    间 : 2021年1月7日
*	返 回 值 : BOOL
*	参数说明 : HPARA hArg	端口号
*************************************************************/
static BOOL _mdevice_init(HPARA hArg)
{
	TModProxy *pMod=os_GethApp();
	TPMI PMI={0};
	TPort *pPort;
	uint8 PortID=(uint8)((size_t)hArg);
	TSGyInfo GyInfo;
	
	pPort	= pGetPort(PortID);
	PMI.dwTxdBufSize	= 2048;
	PMI.dwRxdBufSize	= 2048;
	
	pMod->slotPort = (uint8)(pPort->wPortNo-13);
	SetPMI(&pMod->protocol,&PMI);
	pMod->protocol.hPara		= pPort->hPara;
	pMod->protocol.wPortType	= pPort->wPortType;
	pMod->protocol.wPortNo	= pPort->wPortNo;
	pMod->protocol.dwPortID	= PortID;
	pMod->protocol.gyMode	= MGYM_MASTER;
	if(proInit(&pMod->protocol)!=TRUE)
	{
		MemFree(pMod->protocol.hPara);
		return FALSE;
	}
	gy_dev_mdevice(&GyInfo);
	GyInfo.dwGyNo = 0;
	
	InstallGy(&pMod->protocol,&GyInfo);
	//1、关联事件处理(通道空闲、发送空闲、读、写消息)
	os_OnCommand(MCMD_ONEVENT,_OnEvent);
	//2、设置缺省事件时间
	
	StartCommEvent(&pMod->protocol,MCC_CommIdle,DNC_IDLE_MS);
	StartCommEvent(&pMod->protocol,MCC_ReadComm,1);
	//接收处理
	pMod->protocol.fRxMonitor	= _moduleRxMonitor;
	pMod->proStep = FRAME_STS_IDLE;
	pMod->resetFlag = 0;
	pMod->type = MODULE_TYPE_NULL;
	os_SetTimer(dwTimer_module,dwTimer_module);
	os_OnCommand(MCMD_ONTIMEOUT,_OnTimeOut);
	return TRUE;
}
/*************************************************************
*	函 数 名 : TK_mdeviceTask
*	函数功能 : 模组数据任务接口
*	处理过程 :
*	备    注 :
*	作    者 : 张东
*	时    间 : 2021年1月7日
*	返 回 值 : void
*	参数说明 : HPARA hArg
*************************************************************/
void TK_mdeviceTask(HPARA hArg)
{
	StdTaskEntry(_mdevice_init,hArg, sizeof(TModProxy));
}

