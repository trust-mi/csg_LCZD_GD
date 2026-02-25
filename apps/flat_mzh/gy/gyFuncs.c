///////////////////////////////////////////////////////////////
//	文 件 名 :gyFuncs.c
//	文件功能 :通信规约基类
//	作    者 : 蒋剑跃
//	创建时间 : 2019年9月6日
//	项目名称 ：DF62XX
//	操作系统 : 
//	备    注 :
//	历史记录： : 
///////////////////////////////////////////////////////////////
#include "Flat_MZH.h"
#include "gy.h"

void RegisterCommEvent(uint32 dwCommStatus)
{//通知数据库通讯事件
TProtocol *pProtocol=GethProtocol();

	if(pProtocol->m_PMI.dwTxdBufSize
		||pProtocol->m_PMI.dwRxdBufSize)
	{		
		if(pProtocol->gyMode == MGYM_MASTER)
		{
			TMasterPara *pMasterPara=(TMasterPara *)pProtocol->hPara;
			if(pMasterPara->fSetComErr)
				pMasterPara->fSetComErr(pProtocol->m_dwDevID,dwCommStatus);		
		}		
	}
}

void DevCommRegister(uint32 Flag)
{
TProtocol *pProtocol=GethProtocol();

	if(pProtocol->m_PMI.dwMinRealDevNum == 0)		
		return;//无模块类规约不注册	
	switch(Flag)
	{
	case DCR_Rxd:		
		pGetDevInfo()->dwErrCnt = 0;	//复位错误计数		
		if(pGetDevInfo()->byFlag & BIT0)//当前通讯是坏的
		{
			pGetDevInfo()->byFlag &= ~BIT0;			
			RegisterCommEvent(COMM_OK);			//通知数据库			
		}
		break;
	case DCR_Txd:
		if(pGetDevInfo()->byFlag & BIT0)//当前通讯是坏的
			return;
		pGetDevInfo()->dwErrCnt++;		//错误计数+1
		if(pGetDevInfo()->dwErrCnt < pProtocol->m_PMI.dwMaxErrCount)
			return;
		pGetDevInfo()->byFlag |= BIT0;					
		RegisterCommEvent(COMM_ERR);			//通知数据库
		break;
	}
}

void NeatenIoBuf(TCommIO *pCommIO)
{
uint32 i,j;
	
	if(pCommIO == NULL)
		return;
	
    if(pCommIO->ReadPtr == 0)
		return ; //读指针已经为0
	
    //容错处理
    if(pCommIO->ReadPtr >= pCommIO->WritePtr)//读指针>=写指针为出错
    {
        pCommIO->ReadPtr=pCommIO->WritePtr=0;
        return ;
    }
	
    //容错处理
    if(pCommIO->WritePtr >= pCommIO->BufSize)//写指针>缓冲区大小
    {
        pCommIO->ReadPtr=pCommIO->WritePtr=0;
        return ;
    }
	
    //向前移动数据
    i = 0; 
	j = pCommIO->ReadPtr;
    
	while(j<pCommIO->WritePtr)
        pCommIO->Buf[i++]=pCommIO->Buf[j++];
	
    pCommIO->ReadPtr=0; //重置读指针
    pCommIO->WritePtr=i; //重置写指针
}

static int32 _ReadFromComm(TProtocol *pProtocol)
{
uint32 Rc;
TSlavePara *pPara;
	
	if(pProtocol->m_Rxd.WritePtr >= pProtocol->m_Rxd.BufSize)
	{
		pProtocol->m_Rxd.ReadPtr	= 0;
		pProtocol->m_Rxd.WritePtr	= 0;
	}	
	NeatenIoBuf(&pProtocol->m_Rxd);			//整理m_Rxd内存（清理已处理数据）	
    Rc=ReadComm(pProtocol->dwPortID,&pProtocol->m_Rxd.Buf[pProtocol->m_Rxd.WritePtr],pProtocol->m_Rxd.BufSize-pProtocol->m_Rxd.WritePtr,0);	
	if(Rc)
	{
		pProtocol->m_dwNoDataDelay	= 0;
		pProtocol->m_dwHaveRxdFm	= 1;
		pProtocol->m_Rxd.WritePtr	+= Rc;
		if(pProtocol->gyMode == MGYM_SLAVE)
		{
			pPara	= (TSlavePara *)pProtocol->hPara;
			if(pPara->fAddSta)
				pPara->fAddSta(8,Rc);	//10		
		}
	}
	else
		pProtocol->m_dwHaveRxdFm	= 0;
    return (int32)Rc;
}

void ResetRxdPtr(TProtocol *pProtocol)
{
	//清当前的主口的缓冲区
	_ReadFromComm(pProtocol);
	
	pProtocol->m_Rxd.WritePtr	= 0;
	pProtocol->m_Rxd.ReadPtr	= 0;
	pProtocol->m_dwHaveRxdFm	= 0;
}

void ResetTxdPtr(TProtocol *pProtocol)
{
	pProtocol->m_Txd.ReadPtr	= 0;
	pProtocol->m_Txd.OldReadPtr	= 0;
	pProtocol->m_Txd.WritePtr	= 0;
}

void DisableRetry(TProtocol *pProtocol)
{//禁止重发
	pProtocol->m_dwRetryCount	= 1000;
}   

uint16 GetRetryCount(TProtocol *pProtocol)
{//获取重发次数
	return pProtocol->m_dwRetryCount;
} 

void ResetRetryCount(TProtocol *pProtocol)
{ //重发次数清0
	pProtocol->m_dwRetryCount=0;
}   

void IncRetryCount(TProtocol *pProtocol)
{//重发次数加1  
	pProtocol->m_dwRetryCount++;
}     

BOOL SetPMI(TProtocol *pProtocol,TPMI *pPMI)
{//设置ProtocolMsgInfo;
	memcpy(&pProtocol->m_PMI,pPMI,sizeof(TPMI)); 
	return TRUE;
}

BOOL GetCommInfo(TProtocol *pProtocol, UCommInfo* pCommInfo)
{
TPort *pPort=pGetPort((uint8)pProtocol->dwPortID);

	if (NULL == pPort)
		return FALSE;

	memcpy(pCommInfo, &pPort->Info, sizeof(UCommInfo));
	return TRUE;
}

BOOL CommOpen(TProtocol *pProtocol)//打开通讯驱动
{
UCommInfo CommInfo={0};
	
    if(pProtocol->m_PMI.dwTxdBufSize 
		|| pProtocol->m_PMI.dwRxdBufSize)
    {
		if (GetCommInfo(pProtocol,&CommInfo) == FALSE)
		{
			return FALSE;
		}
		if(OpenComm(pProtocol->dwPortID,&CommInfo) != 0)
		{
			return FALSE;
		}
		if(pProtocol->wPortType == PORT_SERIAL)
		{
			if(CommInfo.Serial.dwBaud == 0)
				pProtocol->m_dwMaxResetTime = 20;
			else
				pProtocol->m_dwMaxResetTime = 5*255*11/CommInfo.Serial.dwBaud;
		}
		if(pProtocol->m_dwMaxResetTime < 4)
			pProtocol->m_dwMaxResetTime = 4;		
	}
	else //虚拟端口
	{
		pProtocol->m_dwMaxResetTime			= 0xFFFFFFFF;//no reset
	}	
	return TRUE;
}

static BOOL _InitCfgTab(TProtocol *pProtocol)
{//初始化设备配置表
uint32 dwDevNo;
uint32 dwDevID;
TDeviceCfg DeviceCfg;
uint32 i;
	
	if(pProtocol->m_PMI.dwMaxDevNum < pProtocol->m_dwDevNum)
		pProtocol->m_PMI.dwMaxDevNum = pProtocol->m_dwDevNum;	
	if(pProtocol->m_PMI.dwMaxDevNum)
	{		
		pProtocol->m_pDevInfo=(TDevInfo *)MemAlloc(sizeof(TDevInfo)*pProtocol->m_PMI.dwMaxDevNum);
		if(NULL == pProtocol->m_pDevInfo)
		{			
			return FALSE;
		}
	}
	if(pProtocol->m_dwRealDevNum)
	{//先初始化实际库	
		TMasterPara *pMasterPara=pProtocol->hPara;			
		dwDevNo = 0;
		for(i=0; i<pProtocol->m_dwRealDevNum; i++)
		{
			if(!pMasterPara->fGetRealDev(MDW2(pProtocol->wPortType,(uint16)(pProtocol->wPortNo+1)),i,&dwDevID))
				continue;
			if(!pMasterPara->fGetDeviceCfg( dwDevID, &DeviceCfg ))
				continue;
			pProtocol->m_pDevInfo[dwDevNo].dwDevID	= dwDevID;			
			pProtocol->m_pDevInfo[dwDevNo].dwAddress= DeviceCfg.dwAddress;
			pProtocol->m_pDevInfo[dwDevNo].dwMAddress= DeviceCfg.dwMAddress;
			memcpy(&pProtocol->m_pDevInfo[dwDevNo].saAddr,&DeviceCfg.saAddr,sizeof(TSA));
			dwDevNo++;
		}
		pProtocol->m_dwRealDevNum	= dwDevNo;
	}		
	if(pProtocol->m_dwLogicDevNum)
	{//再初始化逻辑库
		TSlavePara *pSlavePara=pProtocol->hPara;		
		dwDevNo = 0;
		for(i=0; i<pProtocol->m_dwLogicDevNum; i++,dwDevNo++)
		{			
			if(!pSlavePara->fGetLogicDev(MDW2(pProtocol->wPortType,(uint16)(pProtocol->wPortNo+1)),i,&dwDevID))
				continue;
			if( !pSlavePara->fGetDeviceCfg( dwDevID, &DeviceCfg ))
				continue;
			pProtocol->m_pDevInfo[dwDevNo].dwDevID=dwDevID;
			pProtocol->m_pDevInfo[dwDevNo].dwAddress=DeviceCfg.dwAddress;
			pProtocol->m_pDevInfo[dwDevNo].dwMAddress=DeviceCfg.dwMAddress;			
			dwDevNo++;
		}
		pProtocol->m_dwLogicDevNum	= dwDevNo;
	}
	return TRUE;
}

BOOL CheckLogicDevNum(TProtocol *pProtocol)
{//ok
TSlavePara *pSlavePara=pProtocol->hPara;

	if(pProtocol->gyMode == MGYM_SLAVE)
	{		
		if(pSlavePara->fGetLogicDevNum)
			pProtocol->m_dwLogicDevNum	= pSlavePara->fGetLogicDevNum( pProtocol->dwPortID );
		if(pProtocol->m_dwLogicDevNum < pProtocol->m_PMI.dwMinLogicDevNum)
			return FALSE;
	}
	else
		pProtocol->m_dwLogicDevNum	= 0;	
	return TRUE;
}

BOOL CheckRealDevNum(TProtocol *pProtocol)
{//ok	
TMasterPara *pMasterPara=pProtocol->hPara;

	if(pProtocol->gyMode == MGYM_MASTER)
	{
		if(NULL != pMasterPara)
		{
			if(pMasterPara->fGetRealDevNum)
				pProtocol->m_dwRealDevNum	= pMasterPara->fGetRealDevNum( MDW2(pProtocol->wPortType,(uint16)(pProtocol->wPortNo+1)));		
		}
		if(pProtocol->m_dwRealDevNum < pProtocol->m_PMI.dwMinRealDevNum)
		{		
			return FALSE;
		}
	}
	else
		pProtocol->m_dwRealDevNum	= 0;
	return TRUE;
}

BOOL InitDBase(TProtocol *pProtocol)
{//ok
	if(pProtocol->gyMode == MGYM_SLAVE)
	{
		if(!CheckLogicDevNum(pProtocol))
			return FALSE;
	}
	else if(pProtocol->gyMode == MGYM_MASTER)
	{
		if(!CheckRealDevNum(pProtocol))
			return FALSE;
	}
	else return FALSE;
	pProtocol->m_dwDevNum	= pProtocol->m_dwRealDevNum+pProtocol->m_dwLogicDevNum;
	if(!_InitCfgTab(pProtocol))
		return FALSE;
	return TRUE;
}

BOOL InitMemory(TProtocol *pProtocol)
{
	pProtocol->m_Txd.BufSize = pProtocol->m_PMI.dwTxdBufSize;
	pProtocol->m_TxdFrame.BufSize = pProtocol->m_PMI.dwTxdBufSize;
	pProtocol->m_Rxd.BufSize = pProtocol->m_PMI.dwRxdBufSize;
	
	if(pProtocol->m_Txd.BufSize) //申请发送区
	{
		pProtocol->m_Txd.Buf	= (uint8*)MemAlloc(pProtocol->m_Txd.BufSize);
		if(NULL == pProtocol->m_Txd.Buf)
			return FALSE;
	}
	if(pProtocol->m_TxdFrame.BufSize) //申请发送区
	{
		pProtocol->m_TxdFrame.Buf	= (uint8*)MemAlloc(pProtocol->m_TxdFrame.BufSize);
		if(NULL == pProtocol->m_TxdFrame.Buf)
			return FALSE;
	}
	if(pProtocol->m_Rxd.BufSize)//申请接收区
	{
		pProtocol->m_Rxd.Buf	= (uint8*)MemAlloc(pProtocol->m_Rxd.BufSize);
		if(NULL == pProtocol->m_Rxd.Buf)
			return FALSE;
	}
    return TRUE;
}

BOOL StartCommEvent(TProtocol *pProtocol,uint32 EventID,size_t EventValue)
{
    return CtrlComm(pProtocol->dwPortID,EventID,EventValue);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : OnReadComm
//	函数功能 : 读消息处理
//	处理过程 : 
//	备    注 : 
//	作    者 : 蒋剑跃
//	时    间 : 2019年9月6日
//	返 回 值 : void
//	参数说明 : TProtocol *pProtocol,
//				uint32 dwPortID
///////////////////////////////////////////////////////////////
void OnReadComm(TProtocol *pProtocol)
{
	_ReadFromComm(pProtocol);
	if(pProtocol->m_dwHaveRxdFm)
		pProtocol->fRxMonitor();		
}

uint16 WriteToComm(uint32 Flag)
{
uint32 MyFlag;
uint32 Rc,Address,dwLeft,dwTxNum;
TProtocol *pProtocol=GethProtocol();
TSlavePara *pPara;
	
	IncRetryCount(pProtocol);
	Address = pProtocol->m_Txd.Address;
	MyFlag = Address | Flag;
	if(Address == pProtocol->m_PMI.dwGBAddress)
	{
		MyFlag |= WCF_BROADCAST;//广播报文
		DisableRetry(pProtocol);
	}
	else if(pProtocol->m_PMI.dwMinRealDevNum)
		DevCommRegister(DCR_Txd);//注册向当前设备发送一报文

	pProtocol->m_Txd.Address= (uint16)Address;
	pProtocol->m_Txd.Flag	= Flag;	
	pProtocol->m_Txd.OldReadPtr = pProtocol->m_Txd.ReadPtr;	
	if(pProtocol->m_TxdFrame.WritePtr > pProtocol->m_TxdFrame.ReadPtr)
	{
		Rc = WriteComm(pProtocol->dwPortID, &pProtocol->m_TxdFrame.Buf[pProtocol->m_TxdFrame.ReadPtr], pProtocol->m_TxdFrame.WritePtr-pProtocol->m_TxdFrame.ReadPtr, pProtocol->m_Txd.Address|pProtocol->m_Txd.Flag);
		pProtocol->m_TxdFrame.ReadPtr += Rc;
	}
	NeatenIoBuf(&pProtocol->m_TxdFrame);
	if(pProtocol->m_Txd.WritePtr > pProtocol->m_Txd.ReadPtr)
		dwTxNum	= pProtocol->m_Txd.WritePtr-pProtocol->m_Txd.ReadPtr;
	else
		dwTxNum	= 0;
	if(pProtocol->m_TxdFrame.WritePtr)
	{//
		dwLeft = (pProtocol->m_TxdFrame.BufSize - pProtocol->m_TxdFrame.WritePtr);	
		if(dwTxNum > dwLeft)
			dwTxNum = dwLeft;
		if(dwTxNum)
		{
			memcpy(&pProtocol->m_TxdFrame.Buf[pProtocol->m_TxdFrame.WritePtr], &pProtocol->m_Txd.Buf[pProtocol->m_Txd.ReadPtr], dwTxNum);
			pProtocol->m_TxdFrame.WritePtr	+= dwTxNum;
			pProtocol->m_Txd.ReadPtr	+= dwTxNum;						
		}
	}
	else
	{		
		if(dwTxNum)
		{
			Rc = WriteComm(pProtocol->dwPortID, &pProtocol->m_Txd.Buf[pProtocol->m_Txd.ReadPtr], dwTxNum, pProtocol->m_Txd.Address|pProtocol->m_Txd.Flag);	
			if(IsInWatching(MDW2(pProtocol->wPortType,pProtocol->wPortNo)))
				WriteTxWatch(&pProtocol->m_Txd.Buf[pProtocol->m_Txd.ReadPtr],Rc,"OK");	
			pProtocol->m_Txd.ReadPtr	+= Rc;	
			if(pProtocol->gyMode == MGYM_SLAVE)
			{
				pPara	= (TSlavePara *)pProtocol->hPara;
				if(pPara->fAddSta)
					pPara->fAddSta(8,Rc); //10			
			}
		}	
		dwLeft = (pProtocol->m_Txd.WritePtr - pProtocol->m_Txd.ReadPtr);
		memcpy(pProtocol->m_TxdFrame.Buf, &pProtocol->m_Txd.Buf[pProtocol->m_Txd.ReadPtr], dwLeft);
		pProtocol->m_TxdFrame.WritePtr = dwLeft;		
		pProtocol->m_Txd.ReadPtr	+= dwLeft;			
	}	
	return 0;
}

BOOL TxdRetry(TProtocol *pProtocol)
{
	pProtocol->m_Txd.ReadPtr=pProtocol->m_Txd.OldReadPtr;
	WriteToComm(pProtocol->m_Txd.Flag);
	return TRUE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : OnWriteComm
//	函数功能 : 写消息处理
//	处理过程 : 
//	备    注 : 
//	作    者 : 蒋剑跃
//	时    间 : 2019年9月6日
//	返 回 值 : void
//	参数说明 : TProtocol *pProtocol
///////////////////////////////////////////////////////////////
void OnWriteComm(TProtocol *pProtocol)
{
	if (pProtocol->gyInfo.fTxMonitor)
	{
		pProtocol->gyInfo.fTxMonitor();
	}
}

///////////////////////////////////////////////////////////////
//	函 数 名 : OnWriteCont
//	函数功能 : 继续写处理
//	处理过程 : 
//	备    注 : 
//	作    者 : 蒋剑跃
//	时    间 : 2019年9月6日
//	返 回 值 : void
//	参数说明 : TProtocol *pProtocol
///////////////////////////////////////////////////////////////
void OnWriteCont(TProtocol *pProtocol)
{
uint32 Rc;
uint32 dwLeft,dwTxNum;

	if(pProtocol->m_TxdFrame.WritePtr > pProtocol->m_TxdFrame.ReadPtr)
	{
		Rc = WriteComm(pProtocol->dwPortID, &pProtocol->m_TxdFrame.Buf[pProtocol->m_TxdFrame.ReadPtr], pProtocol->m_TxdFrame.WritePtr-pProtocol->m_TxdFrame.ReadPtr, pProtocol->m_Txd.Address|pProtocol->m_Txd.Flag);
		pProtocol->m_TxdFrame.ReadPtr += Rc;
	}
	NeatenIoBuf(&pProtocol->m_TxdFrame);
	if(pProtocol->m_Txd.WritePtr > pProtocol->m_Txd.ReadPtr)
		dwTxNum	= (pProtocol->m_Txd.WritePtr-pProtocol->m_Txd.ReadPtr);
	else
		dwTxNum	= 0;
	if(pProtocol->m_TxdFrame.WritePtr)
	{//
		dwLeft = (pProtocol->m_TxdFrame.BufSize - pProtocol->m_TxdFrame.WritePtr);	
		if(dwTxNum > dwLeft)
			dwTxNum = dwLeft;
		if(dwTxNum)
		{
			memcpy(&pProtocol->m_TxdFrame.Buf[pProtocol->m_TxdFrame.WritePtr], &pProtocol->m_Txd.Buf[pProtocol->m_Txd.ReadPtr], dwTxNum);
			pProtocol->m_TxdFrame.WritePtr	+= dwTxNum;
			pProtocol->m_Txd.ReadPtr	+= dwTxNum;									
		}
	}
	else
	{
		if(dwTxNum)
		{
			Rc = WriteComm(pProtocol->dwPortID, &pProtocol->m_Txd.Buf[pProtocol->m_Txd.ReadPtr], dwTxNum, pProtocol->m_Txd.Address|pProtocol->m_Txd.Flag);	
			pProtocol->m_Txd.ReadPtr	+= Rc;				
		}	
		dwLeft = (pProtocol->m_Txd.WritePtr - pProtocol->m_Txd.ReadPtr);
		memcpy(pProtocol->m_TxdFrame.Buf, &pProtocol->m_Txd.Buf[pProtocol->m_Txd.ReadPtr], dwLeft);
		pProtocol->m_TxdFrame.WritePtr = dwLeft;		
		pProtocol->m_Txd.ReadPtr	+= dwLeft;			
	}	
}

void EventMonitor(TProtocol *pProtocol,uint32 dwEvent)
{
	if(dwEvent & MEV_READCOMM)
	{
		OnReadComm(pProtocol);
	}

	if(dwEvent & MEV_WRITECOMM)
	{
		OnWriteComm(pProtocol);
	}

	if(dwEvent & MEV_WRITECONT)
	{
		OnWriteCont(pProtocol);
	}
}

BOOL SwitchToDevNo(TProtocol *pProtocol,uint32 dwDevNo)
{
	if(dwDevNo>=pProtocol->m_dwDevNum)
		return FALSE;
	pProtocol->m_dwDevNo = dwDevNo;
	pProtocol->m_dwDevID = pGetDevInfo()->dwDevID;	
	return TRUE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : SwitchToNext
//	函数功能 : 切换到当前设备的下一个设备
//	处理过程 : 
//	备    注 : 
//	作    者 : 蒋剑跃
//	时    间 : 2019年9月25日
//	返 回 值 : BOOL
//	参数说明 : TProtocol *pProtocol
///////////////////////////////////////////////////////////////
BOOL SwitchToNext(TProtocol *pProtocol)
{
	return SwitchToDevNo(pProtocol,pProtocol->m_dwDevNo+1);
}

static void RxMonitor(void)
{
}

uint32 GetPortID(void)
{
TProtocol *pProtocol=(TProtocol *)GethProtocol();

	return MDW2(pProtocol->wPortType,pProtocol->wPortNo);
}

uint16 GetPortNo(void)
{
TProtocol *pProtocol=(TProtocol *)GethProtocol();
	
	return pProtocol->wPortNo;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : proInit
//	函数功能 : 协议基类初始化
//	处理过程 : 
//	备    注 : 
//	作    者 : 蒋剑跃
//	时    间 : 2019年9月24日
//	返 回 值 : BOOL
//	参数说明 : TProtocol *pProtocol
///////////////////////////////////////////////////////////////
BOOL proInit(TProtocol *pProtocol)
{
	//初始化数据库
	if(!InitDBase(pProtocol))
		return FALSE;
	//初始化所需内存
	if(!InitMemory(pProtocol))
	{
		if(NULL != pProtocol->m_pDevInfo)
			MemFree(pProtocol->m_pDevInfo);
		return FALSE;
	}
	if(!CommOpen(pProtocol))			//打开通讯驱动
	{
		MemFree(pProtocol->m_pDevInfo);
		MemFree(pProtocol->m_Txd.Buf);
		MemFree(pProtocol->m_TxdFrame.Buf);
		MemFree(pProtocol->m_Rxd.Buf);
		return FALSE;
	}	
	//切换到第一个模块
	SwitchToDevNo(pProtocol,0);		
	pProtocol->fEventMonitor= (FV_HD)EventMonitor;
	pProtocol->fRxMonitor	= RxMonitor;
	return TRUE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : InstallGy
//	函数功能 : 将一个规约加载到协议驱动任务中
//	处理过程 : 
//	备    注 : 
//	作    者 : 蒋剑跃
//	时    间 : 2019年9月12日
//	返 回 值 : void
//	参数说明 : TProtocol *pProtocol,
//				TSGyInfo *pGyInfo
///////////////////////////////////////////////////////////////
BOOL InstallGy(TProtocol *pProtocol,TSGyInfo *pGyInfo)
{
TGyCfg Cfg={0};
BOOL bRc=FALSE;

	if((pProtocol->dwGyNum >= MAX_GY_OF_PORT)
		||(pGyInfo->fGetCfg == NULL))
		return FALSE;	
	pProtocol->GyRunInfo[pProtocol->dwGyNum].dwGyNo	= pGyInfo->dwGyNo;
	pProtocol->GyRunInfo[pProtocol->dwGyNum].hApp	= NULL;	
	pProtocol->m_gyNo	= pProtocol->dwGyNum;
	pGyInfo->fGetCfg(&Cfg);
	if(Cfg.dwAPPSize)
		pProtocol->GyRunInfo[pProtocol->dwGyNum].hApp	= MemAlloc(Cfg.dwAPPSize);			
	
	if(pGyInfo->fInit(0))
	{
		if(pProtocol->dwGyNum == 0)
		{			
			memcpy(&pProtocol->gyInfo,pGyInfo,sizeof(TSGyInfo));
		}
		pProtocol->dwGyNum++;		
		bRc		= TRUE;
	}
	else 
	{
		if(pProtocol->GyRunInfo[pProtocol->dwGyNum].hApp != NULL)
			MemFree(pProtocol->GyRunInfo[pProtocol->dwGyNum].hApp);
	}	
	return bRc;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : GethProtocol
//	函数功能 : 获得当前运行的协议
//	处理过程 : 
//	备    注 : 
//	作    者 : 蒋剑跃
//	时    间 : 2019年9月12日
//	返 回 值 : HPARA
//	参数说明 : void
///////////////////////////////////////////////////////////////
HPARA GethProtocol(void)
{
TProtocol *pProtocol=os_GethApp();

	return pProtocol;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : GethGy
//	函数功能 : 获得当前规约私有空间
//	处理过程 : 
//	备    注 : 
//	作    者 : 蒋剑跃
//	时    间 : 2019年9月12日
//	返 回 值 : HPARA
//	参数说明 : void
///////////////////////////////////////////////////////////////
HPARA GethGy(void)
{
TProtocol *pProtocol=(TProtocol *)GethProtocol();

	return pProtocol->GyRunInfo[pProtocol->m_gyNo].hApp;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : *pGetDevInfo
//	函数功能 : 获得当前抄读的设备信息
//	处理过程 : 
//	备    注 : 
//	作    者 : 蒋剑跃
//	时    间 : 2019年9月12日
//	返 回 值 : TDevInfo
//	参数说明 : void
///////////////////////////////////////////////////////////////
TDevInfo *pGetDevInfo(void)
{
TProtocol *pProtocol=(TProtocol *)GethProtocol();
	
	return &pProtocol->m_pDevInfo[pProtocol->m_dwDevNo];
}

///////////////////////////////////////////////////////////////
//	函 数 名 : GetTSA
//	函数功能 : 获得当前设备TSA型地址
//	处理过程 : 
//	备    注 : 
//	作    者 : 蒋剑跃
//	时    间 : 2019年9月12日
//	返 回 值 : BOOL
//	参数说明 : TSA *sa
///////////////////////////////////////////////////////////////
BOOL GetTSA(TSA *sa)
{
TDevInfo *pDevInfo=pGetDevInfo();

	memcpy(sa,&pDevInfo->saAddr,sizeof(TSA));
	return TRUE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : GetTx
//	函数功能 : 获得当前发送缓冲区
//	处理过程 : 
//	备    注 : 
//	作    者 : 蒋剑跃
//	时    间 : 2019年9月12日
//	返 回 值 : TCommIO
//	参数说明 : void
///////////////////////////////////////////////////////////////
TCommIO *GetTx(void)
{
TProtocol *pProtocol=(TProtocol *)GethProtocol();

	return &pProtocol->m_Txd;
}

TCommIO *GetRx(void)
{
TProtocol *pProtocol=(TProtocol *)GethProtocol();
	
	return &pProtocol->m_Rxd;
}

HPARA GetRxFm(void)
{
TCommIO *pComIO=GetRx();

	return &pComIO->Buf[pComIO->ReadPtr];
}

BOOL gyIsEnUp(TProtocol *pPro)
{//是否允许规约主动
TSlavePara *pCfg=(TSlavePara *)pPro->hPara;

	if(pCfg->EnUp && (pPro->m_gyNo == 0))
		return TRUE;
	return FALSE;
}

void AddLinkBreakHook(FV_V fFun)
{
TProtocol *pProtocol=(TProtocol *)GethProtocol();

	if(pProtocol->gyMode == MGYM_SLAVE)
		pProtocol->fLinkBreak	= fFun;		
}

void AddUpdateNetHook(FV_D fFun)
{
TProtocol *pProtocol=(TProtocol *)GethProtocol();

	if(pProtocol->gyMode == MGYM_SLAVE)
		pProtocol->fUpdateNet	= fFun;		
}