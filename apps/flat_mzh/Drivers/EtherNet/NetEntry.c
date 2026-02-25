#include <stdlib.h>
#include <string.h>
#include "__def.h"
#include "usrfunc.h"
#include "usros.h"
#include "Flat_MZH.h"
#include "NetEntry.h"
#include "CSocket.h"
TSocketCtrl *m_pSocket[MAX_NET_LINK_NUM+1]={NULL};
static uint32 dwLinkNum=0;
uint32 gdwSideIP = 0,gdwPort = 0;
static void _OnTimeOut(uint32 dwTimerID)
{
uint32 i;
	
	if(dwTimerID == NET_EV_TIMER)
	{
		for(i=0; i<dwLinkNum; i++)
		{
			runCSocket(m_pSocket[i]);
		}
	}
}

static BOOL Init(HPARA hArg)
{
	os_SetTimer(NET_EV_TIMER,NET_TASK_TIMER);	
	os_OnCommand(MCMD_ONTIMEOUT,_OnTimeOut);
	return TRUE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : EthernetDaemon
//	函数功能 : 网络驱动入口
//	处理过程 : 
//	备    注 : 
//	作    者 : 蒋剑跃
//	时    间 : 2019年9月5日
//	返 回 值 : void
//	参数说明 : void
///////////////////////////////////////////////////////////////
void EthernetDaemon(void)
{
	StdTaskEntry(Init,0, 0);
}

int GetSocketID(uint32 dwPortID)
{
uint32 i;

	for(i=0; i<dwLinkNum; i++)
	{
		if(dwPortID == m_pSocket[i]->m_dwPortID)
			return (int)i;
	}
	return -1;
}

void SearchSamePort(void)
{
BOOL bSamePort;
TEthernetCfg netInfo;
TEthernetCfg netInfo1;
uint32 i,j;
	
	if(m_pSocket == NULL)
		return;
	
	for(i=0; i<dwLinkNum; i++)
	{
		if(!m_pSocket[i]->m_bFirstSamePort)
			continue;
		
		netInfo = m_pSocket[i]->m_netInfo;
		
		for(j=i+1; j<dwLinkNum; j++)
		{
			netInfo1 = m_pSocket[j]->m_netInfo;
			bSamePort = (netInfo1.dwSelfIP == netInfo.dwSelfIP);
			bSamePort &= (netInfo1.dwSelfPort == netInfo.dwSelfPort);
			
			if(bSamePort)
				m_pSocket[j]->m_bFirstSamePort = FALSE;
		}
	}
}

///////////////////////////////////////////////////////////////
//	函 数 名 : EthernetOpen
//	函数功能 : 打开网络端口
//	处理过程 : 
//	备    注 : 
//	作    者 : 蒋剑跃
//	时    间 : 2019年9月9日
//	返 回 值 : uint32
//	参数说明 : uint16 wPortType,
//				 uint16 wPortNo,
//				 TEthernetCfg *pCfg
///////////////////////////////////////////////////////////////
uint32 EthernetOpen(uint16 wPortType, uint16 wPortNo, TEthernetCfg *pCfg)
{
TSocketCtrl *pCtrl;
uint32 Rc=(uint32)-1;
	
	if(dwLinkNum >= MAX_NET_LINK_NUM)
		return Rc;
	pCtrl	= MemAlloc(sizeof(TSocketCtrl));
	pCtrl->m_hApp = os_GethTask();
	pCtrl->m_dwPortID	= MDW2(wPortType,wPortNo);
	{
		m_pSocket[dwLinkNum]	= pCtrl;
		initCSocket(pCtrl);
		//更新初始化连接状态
		if(pCfg->dwNetInitStatus)
			pCtrl->m_bClientEnLink	= TRUE;
		else
			pCtrl->m_bClientEnLink	= FALSE;
		memcpy(&pCtrl->m_netInfo,pCfg,sizeof(TEthernetCfg));
		InitCommMode(m_pSocket[dwLinkNum]);
		SearchSamePort();
		dwLinkNum++;
	}
	return 0;
}

uint32 EthernetRead(uint16 wPortType, uint16 wPortNo, uint8* pBuf, uint32 dwLen)
{
uint32 nRtn;
uint32 dwPortID=MDW2(wPortType,wPortNo);
int nNo;

	nNo = GetSocketID(dwPortID);	//查找连接对应的Socket
	if(nNo < 0 || nNo >= (int)dwLinkNum)
		return 0;
	nRtn =  ReadData(m_pSocket[nNo],pBuf,dwLen);
	return nRtn;
}

uint32 EthernetWrite(uint16 wPortType, uint16 wPortNo,uint8 *pBuf,uint32 dwLen,uint32 dwFlag)
{
int nNo;
uint32 dwPortID=MDW2(wPortType,wPortNo);

 	nNo = GetSocketID(dwPortID);	//查找连接对应的Socket
	if(nNo < 0 || nNo >= (int)dwLinkNum)
		return 0;

	return WriteData(m_pSocket[nNo],pBuf, dwLen);
}

uint32 EthernetControl(uint16 wPortType, uint16 wPortNo, uint32 EventID,size_t EventValue)
{	
uint32 dwRtn;
uint32 dwPortID=MDW2(wPortType,wPortNo);
int nNo;

	nNo = GetSocketID(dwPortID);
	if(nNo < 0 || nNo > (int)dwLinkNum)
		return 1;
	dwRtn =  NetControl(m_pSocket[nNo],EventID,EventValue);
	return dwRtn;
}

TSocketCtrl *AfxGetSocket(TEthernetCfg *pInfo, uint32 dwSideIP)
{
BOOL bSamePort;
TEthernetCfg netInfo;
uint32 i;

	if(m_pSocket == NULL || pInfo == NULL)
		return NULL;
	//1、搜索指定对方IP的情形
	for(i=0; i<dwLinkNum; i++)
	{
		netInfo		= m_pSocket[i]->m_netInfo;
		//判断服务器模式是否指定对方IP
		if((netInfo.dwMode & BIT30) == 0)
			continue;
		bSamePort	= (netInfo.dwSelfIP == pInfo->dwSelfIP);
		bSamePort	&= (netInfo.dwSelfPort == pInfo->dwSelfPort);		
		bSamePort	&= (netInfo.dwSideIP == dwSideIP);		
		bSamePort	&= IsServerMode(m_pSocket[i]);
		if(bSamePort)
			return m_pSocket[i];
	}
	//2、1)搜索不指定对方IP的情形(未连接IP组)
	for(i=0; i<dwLinkNum; i++)
	{		
		netInfo		= m_pSocket[i]->m_netInfo;
		//判断服务器模式是否指定对方IP
		if(netInfo.dwMode & BIT30)
			continue;
		//是否已连接
		if(m_pSocket[i]->m_bConnected)
			continue;		
		bSamePort	= (netInfo.dwSelfIP == pInfo->dwSelfIP);
		bSamePort	&= (netInfo.dwSelfPort == pInfo->dwSelfPort);
		bSamePort	&= IsServerMode(m_pSocket[i]);
		if(bSamePort)
			return m_pSocket[i];
	}
	//3、2)搜索不指定对方IP的情形(不分是否连接IP组)
	for(i=0; i<dwLinkNum; i++)
	{
		netInfo		= m_pSocket[i]->m_netInfo;
		//判断服务器模式是否指定对方IP
		if(netInfo.dwMode & BIT30)
			continue;		
		bSamePort	= (netInfo.dwSelfIP == pInfo->dwSelfIP);
		bSamePort	&= (netInfo.dwSelfPort == pInfo->dwSelfPort);		
		bSamePort	&= IsServerMode(m_pSocket[i]);
		if(bSamePort)
			return m_pSocket[i];
	}
	return NULL;
}
	
int AfxGetSamePortSocket(TEthernetCfg* pInfo)
{
	BOOL bSamePort;
	TEthernetCfg netInfo;
	uint32 i;

	if(pInfo == NULL)
		return INVALID_SOCKET;
	if(m_pSocket == NULL)
		return INVALID_SOCKET;
	
	bSamePort = FALSE;

	for(i=0; i<dwLinkNum; i++)
	{
		netInfo = m_pSocket[i]->m_netInfo;
		bSamePort = (netInfo.dwSelfIP == pInfo->dwSelfIP);
		bSamePort &= (netInfo.dwSelfPort == pInfo->dwSelfPort);
		
		if(bSamePort && m_pSocket[i]->m_bFirstSamePort)
			return m_pSocket[i]->m_hSocket;
	}
	return INVALID_SOCKET;
}

BOOL AfxCloseLink(uint32 dwPortID)
{//关闭指定端口ID的Socket的链路层连接
TSocketCtrl *pSocket;
int nSocketID;
uint32 i;
	
	if(LOWORD(dwPortID) == 0xFFFF)
	{//关闭该网络的所有连接
		for(i=0; i<dwLinkNum; i++)
		{
			if(HIWORD(m_pSocket[i]->m_dwPortID) == HIWORD(dwPortID))
				m_pSocket[i]->m_bNeedCloseLink	= TRUE;
		}
	}
	else
	{
		nSocketID = GetSocketID(dwPortID);
		if(nSocketID < 0 || nSocketID >= (int)dwLinkNum)
			return FALSE;
		
		pSocket = m_pSocket[nSocketID];
		pSocket->m_bNeedCloseLink = TRUE;
	}
	return TRUE;
}

BOOL AfxLinkCtrl(uint32 dwPortID,uint8 byCtrl)
{//关闭指定端口ID的Socket的链路层连接
TSocketCtrl *pSocket;
int nSocketID;
uint32 i;
	
	if(LOWORD(dwPortID) == 0xFFFF)
	{//允许该网络的所有连接
		for(i=0; i<dwLinkNum; i++)
		{
			if(HIWORD(m_pSocket[i]->m_dwPortID) == HIWORD(dwPortID))
			{
				if(byCtrl)
					m_pSocket[i]->m_bClientEnLink	= TRUE;
				else
					m_pSocket[i]->m_bClientEnLink	= FALSE;
			}	
		}
	}
	else
	{
		nSocketID = GetSocketID(dwPortID);
		if(nSocketID < 0 || nSocketID >= (int)dwLinkNum)
			return FALSE;
		
		pSocket = m_pSocket[nSocketID];
		if(byCtrl)
			pSocket->m_bClientEnLink	= TRUE;
		else
			pSocket->m_bClientEnLink	= FALSE;
	}
	return TRUE;
}

BOOL AfxUpdateLinkSta(uint32 dwPortID,uint8 byNum)
{
TSocketCtrl *pSocket;
int nSocketID;
	
	nSocketID = GetSocketID(dwPortID);
	if(nSocketID < 0 || nSocketID >= (int)dwLinkNum)
		return FALSE;
	
	pSocket = m_pSocket[nSocketID];
	pSocket->m_bUpdateNet = byNum;
	return TRUE;
}

void getAfxLinkInfo(uint32 *dwIP,uint32 *wPort)
{
	*dwIP  = gdwSideIP;
	*wPort = gdwPort;
}

//获取连接socket
BOOL getAfxLinkSocket(uint32 dwPortID,int *socket)
{
	TSocketCtrl *pSocket;
	int nSocketID;

	nSocketID = GetSocketID(dwPortID);
	if(nSocketID < 0 || nSocketID >= (int)dwLinkNum)
		return FALSE;
	pSocket = m_pSocket[nSocketID];
	*socket = pSocket->m_hASocket;
	return TRUE;
}

BOOL getAfxLinkSide(uint32 dwPortID,int *ip)
{
	TSocketCtrl *pSocket;
	int nSocketID;
	
	nSocketID = GetSocketID(dwPortID);
	if(nSocketID < 0 || nSocketID >= (int)dwLinkNum)
		return FALSE;
	pSocket = m_pSocket[nSocketID];
	*ip = pSocket->m_netInfo.dwSideIP;
	return TRUE;
}
