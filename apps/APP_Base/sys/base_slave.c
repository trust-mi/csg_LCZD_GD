///////////////////////////////////////////////////////////////
//	文 件 名 : Master.c
//	文件功能 : 从动式规约驱动
//	作    者 : 蒋剑跃
//	创建时间 : 2019年9月7日
//	项目名称 : DF62XX
//	操作系统 : 
//	备    注 : 1)由dbase.c发过来的任务启动时间为相对于2000年的分钟数
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "base_master.h"
#include "gy.h"
#include "userdb.h"
#include "./CSG2019/CSG2019.h"
#include "Smeter.h"

#define COMM_IDLE_MS		100				//通道空闲时间
#define	EV_SLAVE_TIMER		100

static void _csg_RxMonitor2(uint32 dwForce)
{
	TDncProxy *pSlave=os_GethApp();
	TProtocol *pProtocol=&pSlave->protocol;
	uint32 dwRc=FM_ERR,dwMin;
	uint32 dwOldPtr=pProtocol->m_Rxd.ReadPtr;
	TSGyInfo GyInfo;
	uint8 byI,byOldGyNo;
	int MsgLen;
	TSlavePara *pPara=(TSlavePara *)pProtocol->hPara;
	
	byOldGyNo	= (uint8)pProtocol->m_gyNo;
	memcpy(&GyInfo,&pProtocol->gyInfo,sizeof(TSGyInfo));
	while(1)
	{
		MsgLen = (int)(pProtocol->m_Rxd.WritePtr) - (int)(pProtocol->m_Rxd.ReadPtr);
		if(MsgLen <= 0)
		{
			if(IsInWatching(MDW2(pProtocol->wPortType,pProtocol->wPortNo))
				&&(pProtocol->m_Rxd.ReadPtr > dwOldPtr))
				WriteRxWatch(&pProtocol->m_Rxd.Buf[dwOldPtr],pProtocol->m_Rxd.ReadPtr-dwOldPtr,"ERR");
			pProtocol->m_Rxd.WritePtr	= 0;
			pProtocol->m_Rxd.ReadPtr	= 0;
			pProtocol->m_dwHaveRxdFm	= 0;
			return;
		}
		dwMin	= 0xFFFFFF;
		for(byI=0;byI<pProtocol->dwGyNum;byI++)
		{
			pPara->fGetGyInfo((uint16)pProtocol->GyRunInfo[(byI+byOldGyNo)%pProtocol->dwGyNum].dwGyNo,&pProtocol->gyInfo);
			pProtocol->m_gyNo	= (byI+byOldGyNo)%pProtocol->dwGyNum;
			dwRc	= pProtocol->gyInfo.fSearchOneFrame(&pProtocol->m_Rxd.Buf[pProtocol->m_Rxd.ReadPtr],(uint32)MsgLen,dwForce!=0);
			if(dwMin > (dwRc & (~FM_SHIELD)))
				dwMin = (dwRc & (~FM_SHIELD));
			if((dwRc & FM_SHIELD) == FM_OK)
			{
				dwMin			= (dwRc & (~FM_SHIELD));
				break;
			}
		}
		if((byI >= pProtocol->dwGyNum)
			&&(pProtocol->m_gyNo != byOldGyNo))
		{//!!!找不到有效帧而且规约发生变换,恢复原规约号
			memcpy(&pProtocol->gyInfo,&GyInfo,sizeof(TSGyInfo));
			pProtocol->m_gyNo	= byOldGyNo;
		}
		if((dwRc & FM_SHIELD) == FM_OK)
		{
			if(IsInWatching(MDW2(pProtocol->wPortType,pProtocol->wPortNo)))
				WriteRxWatch(&pProtocol->m_Rxd.Buf[dwOldPtr],dwMin+pProtocol->m_Rxd.ReadPtr-dwOldPtr,"OK");
			if(pProtocol->gyInfo.fRxMonitor)
				pProtocol->gyInfo.fRxMonitor();
			if(pProtocol->m_Txd.WritePtr > pProtocol->m_Txd.ReadPtr)
			{
				WriteToComm(0);
			}
			pProtocol->m_Rxd.ReadPtr+= dwMin;
			dwOldPtr	= pProtocol->m_Rxd.ReadPtr;
			pProtocol->m_dwOKFrameDelay	= 0;
		}
		else
		{
			if(dwForce)
			{
				if(dwMin == 0)
					dwMin++;
			}
			pProtocol->m_Rxd.ReadPtr	+= dwMin ;
			if(dwForce == 0)
			{
				if(IsInWatching(MDW2(pProtocol->wPortType,pProtocol->wPortNo))
					&&(pProtocol->m_Rxd.ReadPtr > dwOldPtr))
					WriteRxWatch(&pProtocol->m_Rxd.Buf[dwOldPtr],pProtocol->m_Rxd.ReadPtr-dwOldPtr,"??");
				pProtocol->m_dwHaveRxdFm	= 1;
				return;
			}
		}
	}
}

void _csgRxMonitor(void)
{
TDncProxy *pSlave=os_GethApp();
	
	pSlave->m_LinkDelay	= 0;
	_csg_RxMonitor2(0);
	
}

static void _OnEvent(uint32 dwEventID)
{
	TDncProxy *pSlave=os_GethApp();
	TSlavePara *pPara=(TSlavePara *)pSlave->protocol.hPara;
	

	pSlave->protocol.fEventMonitor(&pSlave->protocol,dwEventID);
	if(dwEventID & MEV_COMMIDLE)
	{
		pSlave->protocol.m_dwNoDataDelay	+= COMM_IDLE_MS;
		if((pSlave->protocol.wPortType == PORT_SERIAL)
			||(pSlave->protocol.wPortType == PORT_CAN))
		{//串口、CAN5分钟收不到合格的数据复位端口			
			pSlave->protocol.m_dwOKFrameDelay	+= COMM_IDLE_MS;
			if(pSlave->protocol.m_dwOKFrameDelay > 300000)
			{
				pSlave->protocol.m_dwOKFrameDelay	= 0;
				CtrlComm(pSlave->protocol.dwPortID,MCC_INITCOMM,0);
			}
		}
		if(pSlave->protocol.m_Rxd.WritePtr)
		{//上次数据没有处理完
			TGyCfg Cfg;
			if(pSlave->protocol.gyInfo.fGetCfg)
				pSlave->protocol.gyInfo.fGetCfg(&Cfg);
			if(pSlave->protocol.m_dwNoDataDelay >= Cfg.wCommIdleTime)
				_csg_RxMonitor2(1);
		}
		if(pSlave->protocol.m_gyNo == pSlave->m_mgyNo)
		{
			if((dwEventID & MEV_WRITECONT) == 0)
			{//上一次没发完不进
				if((pSlave->protocol.m_Txd.ReadPtr < pSlave->protocol.m_Txd.WritePtr)
					|| pSlave->protocol.m_TxdFrame.WritePtr)
				{
					Trace("error: %x[%d] Tx no finish, dwEventID = %x !!!",pSlave->protocol.wPortType,pSlave->protocol.wPortNo,dwEventID);
					WriteToComm(0);
				}
				else if(pSlave->protocol.gyInfo.fTxMonitor)
				{
					pSlave->protocol.gyInfo.fTxMonitor();
					if(pSlave->protocol.m_Txd.WritePtr > pSlave->protocol.m_Txd.ReadPtr)
					{
						WriteToComm(0);
					}
				}
			}
		}
		else if(pSlave->protocol.m_dwNoDataDelay > 120000)
		{//2分钟没有数据刷新切换到主规约
			pSlave->protocol.m_gyNo = pSlave->m_mgyNo;
			pPara->fGetGyInfo((uint16)pSlave->protocol.GyRunInfo[pSlave->m_mgyNo].dwGyNo,&pSlave->protocol.gyInfo);
		}
	}
	else
		pSlave->m_LinkDelay	= 0; 
}

static BOOL _Init(HPARA hArg)
{//打开端口上的驱动
	TDncProxy *pSlave=os_GethApp();
	TPMI PMI={0};
	uint8 i;
	TSGyInfo GyInfo;
	TSlavePara *pPara;
	TPort *pPort;
	uint8 PortID=(uint8)(size_t)hArg;

	PMI.dwMaxErrCount	= 60;			//连续出错dwMaxErrCount次后通知数据库
	PMI.dwMinLogicDevNum= 0;
	PMI.dwMinRealDevNum = 0;
	pPort	= pGetPort(PortID);
	pPara	= (TSlavePara *)pPort->hPara;
	PMI.dwMaxDevNum = pPara->wMaxDevNum;
	PMI.dwTxdRetryCount	= pPara->byRetryNum;
	if(pPara->dwMaxTxBufSize)
		PMI.dwTxdBufSize	= pPara->dwMaxTxBufSize;
	else
		PMI.dwTxdBufSize	= 4096;
	if(pPara->dwMaxRxBufSize)
		PMI.dwRxdBufSize	= pPara->dwMaxRxBufSize;
	else
		PMI.dwRxdBufSize	= 4096;//MAX_RXDFM_SIZE;
	if(NULL == pPara->fGetGyInfo)
		return FALSE;
	SetPMI(&pSlave->protocol,&PMI);
	pSlave->protocol.hPara	= pPort->hPara;
	pSlave->protocol.wPortType	= pPort->wPortType;
	pSlave->protocol.wPortNo	= pPort->wPortNo;
	pSlave->protocol.dwPortID	= PortID;
	pSlave->protocol.gyMode		= MGYM_SLAVE;
	if(proInit(&pSlave->protocol)!=TRUE)
	{
		MemFree(pSlave->protocol.hPara);
		return FALSE;
	}
	pSlave->m_mgyNo	= 0;
	//获得该端口支持的规约个数
	for(i=0;i<pPara->gyNum;i++)
	{
		if(pPara->fGetGyInfo(pPara->gyTab[i],&GyInfo))
		{
			GyInfo.dwGyNo	= pPara->gyTab[i];
			InstallGy(&pSlave->protocol,&GyInfo);
		}
	}
	//1、关联事件、消息处理(通道空闲、发送空闲、读、写消息)
	os_OnCommand(MCMD_ONEVENT,_OnEvent);
	StartCommEvent(&pSlave->protocol,MCC_CommIdle,COMM_IDLE_MS);
	StartCommEvent(&pSlave->protocol,MCC_ReadComm,256);
	//2、重置接收处理函数
	pSlave->protocol.fRxMonitor	= _csgRxMonitor;
	//3、对需要主动上报的端口向数据库订阅消息
	pSlave->protocol.m_gyNo	= pSlave->m_mgyNo;
	if(pPara->EnUp)
	{//对端口存在主动上报的规约		
	//	os_OnCommand(MCMD_ONTIMEOUT,_OnTimeOut);
	//	os_SetTimer(EV_SLAVE_TIMER,1000);
	}
	return TRUE;
}

void TK_CSG2019(HPARA hArg)
{
	StdTaskEntry(_Init,hArg,sizeof(TDncProxy));
}