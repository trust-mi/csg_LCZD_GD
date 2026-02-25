#include "Flat_MZH.h"
#include "gy.h"
TPort *gpPorts = NULL;

///////////////////////////////////////////////////////////////
//	函 数 名 : *pGetPort
//	函数功能 : 获得指定端口信息
//	处理过程 : 
//	备    注 : 
//	作    者 : 蒋剑跃
//	时    间 : 2020年6月17日
//	返 回 值 : TPort
//	参数说明 : uint8 byPortNo
///////////////////////////////////////////////////////////////
TPort *pGetPort(uint8 PortID)
{
	if(NULL != gpPorts)
		return &gpPorts[PortID];
	return NULL;
}

uint32 OpenComm(uint32 dwPortID,UCommInfo *pCommInfo)
{
uint32 dwStatus=1;//默认为错误
uint16 wPortType;
uint16 wPortNo;
static int serialDrv=-1,EtherNetDrv=-1;//,canDrv=-1;
TTKI tki={0}; 			

	wPortType = gpPorts[dwPortID].wPortType;	/*取端口类型*/
	wPortNo   = gpPorts[dwPortID].wPortNo;		/*取端口编号*/
	switch(wPortType)
	{
#if 0
	case PORT_CAN:	
	case PORT_BUS:
		SM_P(MPV_GVARS);
		if(canDrv < 0)
		{
			tki.bNoDetached	= NO;
			tki.ifTaskEntry	= (FV_H)canMisiDaemon;
			tki.iPri		= TP_MISI;
			tki.idwStackSize= TDF_SYSTEM_STACK;	
			tki.iszName		= "CAN";			
			canDrv		= os_tkInstall(&tki);						
		}
		dwStatus = canMisiOpen(wPortType,wPortNo,&pCommInfo->Serial);
		SM_V(MPV_GVARS);
		if(dwStatus == 0)
		{
			gpPorts[dwPortID].ReadComm	= canMisiRead;
			gpPorts[dwPortID].WriteComm	= canMisiWrite;
		}
		break;
#endif
	case PORT_SERIAL:		
		SM_P(MPV_GVARS);
		if(serialDrv < 0)//加载驱动任务
		{			
			tki.bNoDetached	= NO;
			tki.ifTaskEntry	= (FV_H)MisiDaemon;
			tki.iPri		= TP_MISI;
			tki.idwStackSize= TDF_SYSTEM_STACK;	
			tki.iszName		= NAME_DRV_SERIAL;			
			serialDrv		= os_tkInstall(&tki);
		}
		dwStatus = MisiOpen(wPortType,wPortNo,&pCommInfo->Serial);
		SM_V(MPV_GVARS);
		if(dwStatus==0)
		{
			gpPorts[dwPortID].ReadComm	= MisiRead;
			gpPorts[dwPortID].WriteComm	= MisiWrite;
		}
		break;
	case PORT_ETNERNETA:
	case PORT_ETNERNETB:
	case PORT_PPP1:
	case PORT_PPP2:
		SM_P(MPV_GVARS);
		if(EtherNetDrv < 0)
		{			
			tki.bNoDetached	= NO;
			tki.ifTaskEntry	= (FV_H)EthernetDaemon;
			tki.iPri		= TP_ETHERNETDRV;
			tki.idwStackSize= TDF_SYSTEM_STACK;	
			tki.iszName		= NAME_DRV_NET;
			
			EtherNetDrv		= os_tkInstall(&tki);
		}		
		dwStatus = EthernetOpen(wPortType,wPortNo,&pCommInfo->Ethernet);
		SM_V(MPV_GVARS);
		if(dwStatus == 0)
		{
			gpPorts[dwPortID].ReadComm=EthernetRead;
			gpPorts[dwPortID].WriteComm=EthernetWrite;
		}
		break;
	}
	return dwStatus;
}

/*------------------------------------------------------------------------------------------*/
/* 功能:读端口接收缓冲区内容,提供给规约任务程序的接口										*/
/* 输入:dwPortID 端口号；pBuf 存放接收数据的指针；wLen 要求读的长度；读模式					*/
/* 输出:pBuf 读到的缓冲区数据																*/
/* 返回:实际读到的长度																		*/
/*------------------------------------------------------------------------------------------*/
uint32 ReadComm(uint32 dwPortID,uint8 *pBuf,uint32 dwLen,uint32 dwFlag)
{
uint16 wPortType = gpPorts[dwPortID].wPortType;/*取端口类型*/
uint16 wPortNo   = gpPorts[dwPortID].wPortNo;/*取端口编号*/

	return (*gpPorts[dwPortID].ReadComm)(wPortType,wPortNo,pBuf,dwLen);
}

/*------------------------------------------------------------------------------------------*/
/* 功能:向端口发送缓冲区写数据,提供给规约任务程序的接口										*/
/* 输入:dwPortID 端口号；pBuf 写数据的首指针；wLen 请求写的长度；写模式							*/
/* 输出:无																					*/
/* 返回:实际写端口的长度																	*/
/*------------------------------------------------------------------------------------------*/
uint32 WriteComm(uint32 dwPortID,uint8 *pBuf,uint32 dwLen,uint32 dwMode)
{
uint16 wPortType = gpPorts[dwPortID].wPortType;/*取端口类型*/
uint16 wPortNo   = gpPorts[dwPortID].wPortNo;/*取端口编号*/

	return (*gpPorts[dwPortID].WriteComm)(wPortType,wPortNo,pBuf,dwLen,dwMode);
}

/*------------------------------------------------------------------------------------------*/
/* 功能:控制端口,提供给规约任务程序的接口													*/
/* 输入:dwPortID 端口号;EventID:控制端口的消息，EventValue:设置的值*/
/*消息类型*/
//MCC_ReadComm		(1<<0)  //需要SM_READCOMM消息
//MCC_WriteComm		(1<<1)  //需要SM_WRITECOMM消息
//MCC_CommIdle		(1<<2)  //需要SM_COMMIDLE消息
//MCC_CommTxdIdle		(1<<3)  //需要SM_TXDIDLE消息
/* 输出:无																					*/
/* 返回:ERR_SUCCESS 关闭成功,ERR_SERIAL_CHANNEL 关闭端口失败,ERR_SUPPORT端口不支持该功能	*/
/*------------------------------------------------------------------------------------------*/
uint32 CtrlComm(uint32 dwPortID,uint32 EventID,size_t EventValue)
{
uint16 wPortType = gpPorts[dwPortID].wPortType;/*取端口类型*/
uint16 wPortNo   = gpPorts[dwPortID].wPortNo;/*取端口编号*/
uint32 dwStatus=1;

	switch(wPortType)
	{
#if 0
	case PORT_BUS:
	case PORT_CAN:
		dwStatus = canMisiCtrl(wPortType,wPortNo,EventID,EventValue);
		break;
#endif
	case PORT_SERIAL:
		dwStatus = MisiCtrl(wPortType,wPortNo,EventID,EventValue);
		break;
	case PORT_ETNERNETA:
	case PORT_ETNERNETB:
	case PORT_PPP1:
	case PORT_PPP2:
		dwStatus = EthernetControl(wPortType,wPortNo,EventID,EventValue);
		break;
	}
	return dwStatus;
}

