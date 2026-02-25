///////////////////////////////////////////////////////////////
//	文 件 名 :CSocket.c
//	文件功能 :
//	作    者 : 蒋剑跃
//	创建时间 : 2021年11月9日
//	项目名称 ：Apps
//	操作系统 : 
//	备    注 :
//	历史记录： : 
// 11.9 修改OpenTcpClientLink 每次检查是否连接时间由2秒改为1毫秒,进入函数时间由以前的10s改为2s
///////////////////////////////////////////////////////////////
#include <stdlib.h>
#include <string.h>
#include "__def.h"
#include "usrfunc.h"
#include "NetEntry.h"
#include "usros.h"
#include "Flat_MZH.h"
#include "CSocket.h"
#if(MOS_LINUX)
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <net/if.h>
#endif

extern uint32 gdwSideIP,gdwPort;
uint32 GetLastError(void)
{
	uint32 dwErr;

	dwErr = (uint32)errno;
	return dwErr;
}

void initCSocket(TSocketCtrl *pSocket)
{
	pSocket->m_wRxdWritePtr = 0;
	pSocket->m_wRxdReadPtr	= 0;
	pSocket->m_wTxdWritePtr = 0;
	pSocket->m_wTxdReadPtr	= 0;
	pSocket->m_dwNoRunCount = 0;
	pSocket->m_dwWriteBlockNum = 0;
	pSocket->m_bFirstSamePort = TRUE;

	memset(&pSocket->m_netInfo, 0, sizeof(pSocket->m_netInfo));
	memset(&pSocket->m_CommCtrl, 0, sizeof(pSocket->m_CommCtrl));

	pSocket->m_bConnected	= FALSE;
	pSocket->m_bClientEnLink= FALSE;
	pSocket->m_bOldConnected	= FALSE;
	pSocket->m_bBockMode	= 1;
	pSocket->m_hSocket		= INVALID_SOCKET;
	pSocket->m_hASocket		= INVALID_SOCKET;

	pSocket->m_TxdBuf	= NULL;
	pSocket->m_RxdBuf	= NULL;
	pSocket->m_wTxdBufSize = TXDBUFLEN;
	pSocket->m_wRxdBufSize = RXDBUFLEN;

	pSocket->m_TxdBuf = MemAlloc(pSocket->m_wTxdBufSize);
	pSocket->m_RxdBuf = MemAlloc(pSocket->m_wRxdBufSize);

	pSocket->m_bWriteContinue = FALSE;
	pSocket->m_dwError = 0;
	pSocket->m_bNeedCloseLink = FALSE;
}

static int CloseSocket(TSocketCtrl *pSocket,int hSocket)
{
	if(hSocket != INVALID_SOCKET)
	{		
		os_eventPost(pSocket->m_hApp,MEV_LINKBREAK);
		return close(hSocket);//关闭指定的Socket
	}
	return 0;
}

static void ResetBuf(TSocketCtrl *pSocket)
{
	pSocket->m_wRxdWritePtr = 0;
	pSocket->m_wRxdReadPtr = 0;
	pSocket->m_wTxdWritePtr = 0;
	pSocket->m_wTxdReadPtr = 0;
}

void SetWriteMask(TSocketCtrl *pSocket)
{
	pSocket->notifyCount.dwNotifyTxdBreak ++;
	pSocket->notifyCount.dwNotifyCommBreak ++;
}

void ClearWriteMask(TSocketCtrl *pSocket)
{
	pSocket->notifyCount.dwNotifyTxdBreak = 0;
	pSocket->notifyCount.dwNotifyCommBreak = 0;
}

void SetReadMask(TSocketCtrl *pSocket)
{
	pSocket->notifyCount.dwNotifyCommBreak ++;
}

void ClearReadMask(TSocketCtrl *pSocket)
{
	pSocket->notifyCount.dwNotifyCommBreak = 0;
}

BOOL IsServerMode(TSocketCtrl *pSocket)
{
	if(pSocket->m_bServerMode == NET_SERVER_MODE)
		return TRUE;
	return FALSE;
}

BOOL IsTcpClientMode(TSocketCtrl *pSocket)
{
	if((pSocket->m_bTcpMode == NET_TCP_MODE)
		&& (pSocket->m_bServerMode == NET_CLIENT_MODE))
		return TRUE;
	return FALSE;

}

BOOL IsUdpMode(TSocketCtrl *pSocket)
{
	if(pSocket->m_bTcpMode == NET_UDP_MODE)
		return TRUE;
	return FALSE;
}

uint32 GetBroadAddr(TSocketCtrl *pSocket)
{
	uint32 dwBroadAddr;

	dwBroadAddr = pSocket->m_netInfo.dwSelfIP | ~pSocket->m_netInfo.dwSelfMask;

	return dwBroadAddr;
}

//对于TCP客户端方式，返回目的IP，
//对于TCP服务器及UDP方式，返回本侧可接收的IP
uint32 GetTargetAddr(TSocketCtrl *pSocket)
{
	if(IsServerMode(pSocket) && IsUdpMode(pSocket))
		return GetBroadAddr(pSocket);
	return pSocket->m_netInfo.dwSideIP;
}

static void CloseLink(TSocketCtrl *pSocket)
{
	pSocket->m_bConnected = FALSE;
	pSocket->m_dwError  = 0;

	if(pSocket->m_hASocket != INVALID_SOCKET)
	{
		CloseSocket(pSocket,pSocket->m_hASocket);
		pSocket->m_hASocket = INVALID_SOCKET;
	}
	ClearWriteMask(pSocket);
	ClearReadMask(pSocket);
	ResetBuf(pSocket);	
	pSocket->m_dwNoRunCount		= 0;
	pSocket->m_dwWriteBlockNum	= 0;
}

void WriteRxdBuf(TSocketCtrl *pSocket,uint8* pBuf, uint16 wNum)
{
	int i;

	for(i = 0; i < wNum; i++)
	{
		pSocket->m_RxdBuf[pSocket->m_wRxdWritePtr] = pBuf[i];
		pSocket->m_wRxdWritePtr ++;
		if(pSocket->m_wRxdWritePtr >= pSocket->m_wRxdBufSize)
			pSocket->m_wRxdWritePtr = 0;
	}
}

void WriteTxdBuf(TSocketCtrl *pSocket,uint8* pBuf, uint16 wNum)
{
	int i;

	for(i = 0; i < wNum; i++)
	{
		pSocket->m_TxdBuf[pSocket->m_wTxdWritePtr] = pBuf[i];
		pSocket->m_wTxdWritePtr ++;
		pSocket->m_wTxdWritePtr %= pSocket->m_wTxdBufSize;
	}
}

//获取接收缓冲区中尚未取走的数据长度
uint32 GetLeftRxdNum(TSocketCtrl *pSocket)
{
	uint16 wLen;
	uint16 wRxdWritePtr;
	uint16 wRxdReadPtr;

	wRxdWritePtr = pSocket->m_wRxdWritePtr;/////资源保护,防止在进行下列操作时，指针变化
	wRxdReadPtr = pSocket->m_wRxdReadPtr;///////

	if(wRxdWritePtr >= wRxdReadPtr)
		wLen = wRxdWritePtr - wRxdReadPtr;
	else
		wLen = pSocket->m_wRxdBufSize - (wRxdReadPtr-wRxdWritePtr);

	return wLen;
}

//获取发送缓冲区剩余的缓冲空间大小
uint32 GetCanWriteNum(TSocketCtrl *pSocket)
{
	uint32 dwLen;
	uint32 dwTxdWritePtr;
	uint32 dwTxdReadPtr;

	dwTxdWritePtr = pSocket->m_wTxdWritePtr;
	dwTxdReadPtr = pSocket->m_wTxdReadPtr;

	dwLen = (pSocket->m_wTxdBufSize+dwTxdReadPtr-dwTxdWritePtr-1)%pSocket->m_wTxdBufSize;

	return dwLen;
}

BOOL IsTcpServerMode(TSocketCtrl *pSocket)
{
	if((pSocket->m_bTcpMode == NET_TCP_MODE)
		&& (pSocket->m_bServerMode == NET_SERVER_MODE))
		return TRUE;
	return FALSE;
}

BOOL NeedListening(TSocketCtrl *pSocket)
{
	if(pSocket->m_bFirstSamePort && IsTcpServerMode(pSocket))
	{
		return TRUE;
	}
	return FALSE;
}

void NetReadError(TSocketCtrl *pSocket)
{
	uint32 dwErr;

	if(IsTcpServerMode(pSocket))//Tcp服务器端要判断，对客户端长时间没收到数据可认为连接断开，重新连接
	{
		dwErr = GetLastError();
		if(dwErr == EWOULDBLOCK)
			return;
	}
	pSocket->m_dwError ++;
	if(pSocket->m_dwError > MAXERRORTIME)	//长时间读失败，断开连接
	{
		pSocket->m_dwError = 0;
		CloseLink(pSocket);
	}
}

void TcpNetRead(TSocketCtrl *pSocket)
{
	int32 nReadNum;
	uint8 bBuf[RXDBUFLEN];
	uint16 wCanRecLen;
	uint16 wRxdWritePtr;
	uint16 wRxdReadPtr;

	if(pSocket->m_bTcpMode != NET_TCP_MODE)
		return;
	if(pSocket->m_hASocket == INVALID_SOCKET)
		return;
	//获取接收缓冲区剩余的缓冲空间大小
	wRxdWritePtr = pSocket->m_wRxdWritePtr;//资源保护,防止在进行下列操作时，指针变化
	wRxdReadPtr = pSocket->m_wRxdReadPtr;
	wCanRecLen = (pSocket->m_wRxdBufSize+wRxdReadPtr - wRxdWritePtr-1)%pSocket->m_wRxdBufSize;
	if(wCanRecLen == 0)
		return;
	nReadNum = recv(pSocket->m_hASocket, (char*)bBuf, wCanRecLen, 0);

	if(nReadNum > 0)	//读取数据成功
	{
		WriteRxdBuf(pSocket,bBuf, (uint16)nReadNum);
		ClearReadMask(pSocket);	
		os_eventPost(pSocket->m_hApp, MEV_READCOMM);
		pSocket->m_dwError = 0;
	}
	else if (nReadNum == 0) //连接断开
	{
		CloseLink(pSocket);
		os_eventPost(pSocket->m_hApp,MEV_LINKBREAK);
	}
	else	//读取数据不成功，达到一定次数后断开连接
	{
		NetReadError(pSocket);
	}
}

void UdpNetRead(TSocketCtrl *pSocket)
{
	long nReadNum=-1;
	uint8 bBuf[RXDBUFLEN];
	uint16 wMaxRead;
	int nAddrLen;
	struct sockaddr_in toAddr;

	if(pSocket->m_bTcpMode != NET_UDP_MODE)
		return;
	if(pSocket->m_hASocket == INVALID_SOCKET)
		return;

	wMaxRead = (pSocket->m_wRxdBufSize <= 1023 ? pSocket->m_wRxdBufSize-1 : 1023);

	if(pSocket->m_bSocketFileMode == NET_ENFILE_MODE)
	{
	#if(MOS_LINUX)
		struct sockaddr_un address;
		bzero(&address, sizeof(address));
		address.sun_family = AF_UNIX;
		strcpy(address.sun_path, SERVER_SOCK_FILE);
		nAddrLen = sizeof(address);
		nReadNum = recvfrom(pSocket->m_hASocket,  (void*)bBuf, (int)wMaxRead, 0, (struct sockaddr *)&address, (socklen_t*)&nAddrLen);	
	#endif
	}
	else
	{
		memset((void *)&toAddr,0 ,sizeof(struct sockaddr_in));
		nAddrLen = sizeof(struct sockaddr_in);

		toAddr.sin_family = AF_INET;
		toAddr.sin_port = htons((uint16)pSocket->m_netInfo.dwSidePort);
		toAddr.sin_addr.s_addr = htonl(pSocket->m_netInfo.dwSideIP);

		nReadNum = recvfrom(pSocket->m_hASocket, (void*)bBuf, (int)wMaxRead, 0, (struct sockaddr*)&toAddr, (socklen_t*)&nAddrLen);
	}


	if(nReadNum < 0)
		NetReadError(pSocket);
	if(nReadNum > 0)
	{
		uint32 dwRxdIP = ntohl(toAddr.sin_addr.s_addr);
		uint16 wPort = ntohs(toAddr.sin_port);
		pSocket->m_dwError = 0;
		//如果发送方的IP或端口号不等于自身，处理报文
		if((dwRxdIP != pSocket->m_netInfo.dwSelfIP) || (wPort != pSocket->m_netInfo.dwSelfPort) || (pSocket->m_bSocketFileMode == NET_ENFILE_MODE))// && dwRxdPort == m_netInfo.dwSidePort)
		{
			WriteRxdBuf(pSocket,bBuf, (uint16)nReadNum);
			os_eventPost(pSocket->m_hApp,MEV_READCOMM);
		}
	}
	if(nReadNum == 0)//连接已断开
		NetReadError(pSocket);
}

static void ReadTask(TSocketCtrl *pSocket)
{
	if(pSocket->m_bTcpMode == NET_TCP_MODE)
	{
		TcpNetRead(pSocket);
	}
	if(pSocket->m_bTcpMode == NET_UDP_MODE)
	{
		UdpNetRead(pSocket);
	}
}

void NetWriteError(TSocketCtrl *pSocket)
{
	uint32 dwErr;

	dwErr = GetLastError();
	if(dwErr == EWOULDBLOCK)
	{
		pSocket->m_dwWriteBlockNum ++;
		if(pSocket->m_dwWriteBlockNum > MAXBLOCKNUM)
		{
			pSocket->m_dwWriteBlockNum = 0;
			CloseLink(pSocket);
		}
		return;
	}
	pSocket->m_dwError ++;
	if(pSocket->m_dwError > MAXERRORTIME)
	{
		pSocket->m_dwError = 0;
		CloseLink(pSocket);
	}
}

//获取发送缓冲区中剩余的待发送数据长度
uint16 GetCanSendNum(TSocketCtrl *pSocket)
{
	uint16 wLen;
	uint16 wTxdWritePtr;
	uint16 wTxdReadPtr;

	wTxdWritePtr = pSocket->m_wTxdWritePtr;
	wTxdReadPtr  = pSocket->m_wTxdReadPtr;

	if(wTxdWritePtr >= wTxdReadPtr)
		wLen =  wTxdWritePtr - wTxdReadPtr;
	else
		wLen =  pSocket->m_wTxdBufSize - (wTxdReadPtr - wTxdWritePtr);

	return wLen;
}

uint16 MakeSendBuf(TSocketCtrl *pSocket,uint8* pBuf, uint16 wBufSize)
{
	uint16 wNum;
	uint16 wReadPtr;
	int i;

	if(pBuf == NULL)
		return 0;

	wNum = GetCanSendNum(pSocket);	//获取发送缓冲区剩余的数据长度
	wNum = (wBufSize<wNum ? wBufSize : wNum);

	if(pSocket->m_bTcpMode == NET_UDP_MODE)
		wNum = (wNum>1023?1023:wNum);
	else
		wNum = (wNum>2047?2047:wNum);

	if(wNum == 0)
		return 0;
	wReadPtr = pSocket->m_wTxdReadPtr;

	for(i=0; i<wNum; i++)
	{
		pBuf[i] = pSocket->m_TxdBuf[wReadPtr];
		wReadPtr ++;
		if(wReadPtr >= pSocket->m_wTxdBufSize)
			wReadPtr = 0;
	}

	return wNum;
}

void IncTxdReadPtr(TSocketCtrl *pSocket,uint16 wNum)
{
	pSocket->m_wTxdReadPtr += wNum;
	pSocket->m_wTxdReadPtr %= pSocket->m_wTxdBufSize;
}

void NetWrite(TSocketCtrl *pSocket)
{
	long lgRtn=0;
	uint8 bBuf[2048];
	uint16 wNum;

	if(pSocket->m_hASocket == INVALID_SOCKET)
		return;
	wNum = MakeSendBuf(pSocket,bBuf, 2048);	//把待发送数据放入bBuf，并返回bBuf中放入的数据长度
	if(wNum == 0)
		return;
	if(pSocket->m_bTcpMode == NET_UDP_MODE)	//UDP方式
	{
		if(pSocket->m_bSocketFileMode == NET_ENFILE_MODE)
		{
		#if(MOS_LINUX)
			struct sockaddr_un address;
			int len;
			bzero(&address, sizeof(address));
			address.sun_family = AF_UNIX;
			strcpy(address.sun_path, SERVER_SOCK_FILE);
			len = sizeof(address);
			/*lgRtn = */sendto(pSocket->m_hASocket, (char*)bBuf, wNum,0, (TSOCKET *)&address, len);
			lgRtn	= (long)wNum;//没有必要缓存报文[App层有重发处理]			
		#endif		
		}
		else
		{
			int nAddrLen = sizeof(struct sockaddr_in);
			uint32 dwBoradAddr = GetTargetAddr(pSocket);
			struct sockaddr_in toAddr;
			toAddr.sin_family	= AF_INET;
			toAddr.sin_port		= htons((uint16)(pSocket->m_netInfo.dwSidePort));
			toAddr.sin_addr.s_addr = htonl(dwBoradAddr);
			lgRtn = sendto(pSocket->m_hASocket, (char*)bBuf, wNum, 0, (TSOCKET*)&toAddr, nAddrLen);
		}
	}
	else	//TCP方式，服务器与客户端相同
	{
		lgRtn = send(pSocket->m_hASocket, (char*)bBuf, wNum, 0);
	}
	if(lgRtn > 0)	//发送成功
	{
		pSocket->m_dwError = 0;
		pSocket->m_dwWriteBlockNum = 0;
		IncTxdReadPtr(pSocket,(uint16)lgRtn);	//移动发送读指针
		ClearWriteMask(pSocket);	//add by xubaoguo
	}
	else			//发送失败
	{
		NetWriteError(pSocket);
	}
}

void WriteTask(TSocketCtrl *pSocket)
{
	NetWrite(pSocket);
}

//进行各种通道消息的处理
void NotifyTask(TSocketCtrl *pSocket)
{
	if(pSocket->m_bWriteContinue && GetCanWriteNum(pSocket))	//还有待发送数据且发送缓冲区未满
	{
		pSocket->m_bWriteContinue = FALSE;
		os_eventPost(pSocket->m_hApp, MEV_WRITECONT);	//此消息驱动再次向本 CSocket 的发送缓冲区写入待发送数据
	}
	SetReadMask(pSocket);	//通道读空闲次数++
	SetWriteMask(pSocket);	//通道写空闲次数++

	if( pSocket->m_CommCtrl.dwNotifyTxdBreak > 0 //如果需要 MEV_COMMTXDIDLE 消息
		&&	pSocket->notifyCount.dwNotifyTxdBreak >= pSocket->m_CommCtrl.dwNotifyTxdBreak)//并且发送空闲时间大于给定的空闲时间
	{
		os_eventPost(pSocket->m_hApp, MEV_COMMTXDIDLE);
		ClearWriteMask(pSocket);
	}

	if( pSocket->m_CommCtrl.dwNotifyCommBreak > 0 //如果需要 MEV_COMMIDLE 消息
		&& (pSocket->notifyCount.dwNotifyCommBreak >= 2*pSocket->m_CommCtrl.dwNotifyCommBreak)//并且收发空闲时间均大于给定的时间
		&& (GetCanSendNum(pSocket) == 0))	
	{
		os_eventPost(pSocket->m_hApp, MEV_COMMIDLE);
		ClearReadMask(pSocket);
		ClearWriteMask(pSocket);
	}

	if( pSocket->m_CommCtrl.dwNotifyWrite > 0 //如果需要 MEV_COMMIDLE 消息
		&& GetCanSendNum(pSocket) <= pSocket->m_CommCtrl.dwNotifyWrite)//并且待发送数据已小于指定的下限
	{
		os_eventPost(pSocket->m_hApp, MEV_WRITECOMM);	//此消息驱动对应的规约任务的 TxdMonitor()
	}
}

BOOL AcceptLink(TSocketCtrl *pSocket,int hSocket,uint32 dwSideIP)
{
	if(!IsTcpServerMode(pSocket))
		return FALSE;

	if(pSocket->m_hASocket != INVALID_SOCKET)
	{
		CloseSocket(pSocket,pSocket->m_hASocket);
		pSocket->m_hASocket = INVALID_SOCKET;
	}

	pSocket->m_hASocket = hSocket;
	pSocket->m_bConnected = TRUE;
	pSocket->m_netInfo.dwSideIP = dwSideIP;

	return TRUE;
}

void OnListeningLink(TSocketCtrl *pSocket)
{
	int hSocket;
	TSocketCtrl *pSocket2;
	struct timeval timeout;
	struct sockaddr_in acceptAddr;
	fd_set rd;
	long lgRtn;
	int bLen;

	if(pSocket->m_hSocket == INVALID_SOCKET)
		return;

	timeout.tv_sec =0;
	timeout.tv_usec = 0;

	FD_ZERO(&rd);
	FD_SET(pSocket->m_hSocket, &rd);

	lgRtn = 0;
	lgRtn = select(FD_SETSIZE, &rd, NULL, NULL, &timeout);

	if(lgRtn <= 0)
		return;

	acceptAddr.sin_family = AF_INET;
	acceptAddr.sin_addr.s_addr = htonl(pSocket->m_netInfo.dwSideIP);
	acceptAddr.sin_port = htons((uint16)pSocket->m_netInfo.dwSelfPort);

	bLen = sizeof(TSOCKET);
	hSocket = accept(pSocket->m_hSocket, (TSOCKET*)&acceptAddr, (socklen_t*)&bLen);

	if(hSocket == INVALID_SOCKET)
		return;

	//设置发送超时1000ms
	timeout.tv_sec=1;
	timeout.tv_usec=0;
	setsockopt(hSocket, SOL_SOCKET, SO_SNDTIMEO, (char*)&timeout, sizeof(struct timeval));
	//设置接收超时20ms
	timeout.tv_sec=0;
	timeout.tv_usec=20000;
	setsockopt(hSocket, SOL_SOCKET, SO_RCVTIMEO, (char*)&timeout, sizeof(struct timeval));

	pSocket2 = AfxGetSocket(&pSocket->m_netInfo, htonl(acceptAddr.sin_addr.s_addr));

	if(pSocket2 == NULL)
	{
		CloseSocket(pSocket,hSocket);
		return;
	}

	if(!AcceptLink(pSocket2,hSocket,htonl(acceptAddr.sin_addr.s_addr)))
	{
		CloseSocket(pSocket,hSocket);
	}
}

int CreateSocket(TSocketCtrl *pSocket)
{
	int nSocketType;
	int nBufLen;
	int bReuseAddr, bDontRoute;
	int hSocket,nBio;
	long nRtn = 0;

	nSocketType = (int)(pSocket->m_bTcpMode == NET_UDP_MODE ? SOCK_DGRAM : SOCK_STREAM);

	if(pSocket->m_bSocketFileMode == NET_ENFILE_MODE)
	{
		hSocket = socket(PF_UNIX, nSocketType, 0);		
	}	
	else
		hSocket = socket(AF_INET, nSocketType, 0);
	if(hSocket == INVALID_SOCKET)
	{
		nRtn = (long)GetLastError();
		return INVALID_SOCKET;
	}

	nBufLen = 8*1024;
	setsockopt(hSocket, SOL_SOCKET, SO_RCVBUF, (char*)&nBufLen, sizeof(int));
	setsockopt(hSocket, SOL_SOCKET, SO_SNDBUF, (char*)&nBufLen, sizeof(int));
	bReuseAddr = TRUE;

	nRtn = (int)setsockopt(hSocket, SOL_SOCKET, SO_REUSEADDR, (char*)&bReuseAddr, sizeof(int));//ss=0:success;-1:fail

	if(pSocket->m_bEnGWMode == NET_ENGW_MODE)
	{
		bDontRoute = FALSE;
		nRtn = setsockopt(hSocket, SOL_SOCKET, SO_DONTROUTE, (char*)&bDontRoute, sizeof(int));
	}

	if(nRtn == -1)
	{
		nRtn = (long)GetLastError();

		CloseSocket(pSocket,hSocket);
		return INVALID_SOCKET;
	}

	nBio = pSocket->m_bBockMode;
	if(SOCKET_ERROR == ioctl(hSocket,FIONBIO ,(char*)&nBio) )
	{
		CloseSocket(pSocket,hSocket);
		return INVALID_SOCKET;
	}
	return hSocket;
}

int OpenTcpServerLink(TSocketCtrl *pSocket)
{
struct sockaddr_in selfAddr;
long lgListen ;
int hSocket;

	hSocket = INVALID_SOCKET;
	if(pSocket->m_bTcpMode != NET_TCP_MODE || pSocket->m_bServerMode != NET_SERVER_MODE)
		return INVALID_SOCKET;

	CloseLink(pSocket);

	hSocket = CreateSocket(pSocket);

	if(hSocket == INVALID_SOCKET)
		return INVALID_SOCKET;
	//need bind	//bind local address
	memset((char *)&selfAddr, 0, sizeof(struct sockaddr_in));
	selfAddr.sin_family = AF_INET;
	selfAddr.sin_addr.s_addr = htonl(INADDR_ANY);//htonl(pSocket->m_netInfo.dwSelfIP);
	selfAddr.sin_port = htons((uint16)pSocket->m_netInfo.dwSelfPort);

	if(SOCKET_ERROR == bind(hSocket, (TSOCKET*)&selfAddr,sizeof(TSOCKET)))
	{
		CloseSocket(pSocket,hSocket);
		hSocket = INVALID_SOCKET;

		return INVALID_SOCKET;
	}
	lgListen = listen(hSocket, 4);
	if(lgListen == SOCKET_ERROR)
	{
		CloseSocket(pSocket,hSocket);
		return INVALID_SOCKET;
	}
	return hSocket;
}

int GetServerSocket(TSocketCtrl *pSocket)
{
	int hSocket;

	hSocket = AfxGetSamePortSocket(&pSocket->m_netInfo);

	return hSocket;
}

int CreateListeningSocket(TSocketCtrl *pSocket)
{
	int hSocket;

	if(pSocket->m_bFirstSamePort)
		hSocket =  OpenTcpServerLink(pSocket);
	else
		hSocket = GetServerSocket(pSocket);

	return hSocket;
}

void ListeningTask(TSocketCtrl *pSocket)
{
	if(pSocket->m_hSocket == INVALID_SOCKET)
	{
		pSocket->m_hSocket = CreateListeningSocket(pSocket);
		if(pSocket->m_hSocket == INVALID_SOCKET)
			return;
	}
	OnListeningLink(pSocket);
}

void TcpServerLink(TSocketCtrl *pSocket)
{
	if(NeedListening(pSocket))
		ListeningTask(pSocket);
}

void OpenTcpClientLink(TSocketCtrl *pSocket)
{
struct sockaddr_in sideAddr;//.,selfAddr;
int32 lgRtn=-1;
int hSocket,nBio;

	if(pSocket->m_hASocket == INVALID_SOCKET)
	{
		if((!pSocket->m_bClientEnLink)
			/*&&pSocket->m_netInfo.nif[0]*/)
		{//物理通道未建立时禁止连接，避免PPP通道连接未建立时连接主站
			//if(NULL == strstr(pSocket->m_netInfo.nif,"ppp"))
			{//物理网口(非PPP拨号端口)				
				return;
			}				
		}		
		hSocket = INVALID_SOCKET;		
		CloseLink(pSocket);		
		hSocket = CreateSocket(pSocket);
		if(hSocket == INVALID_SOCKET)
			return;
		//bind local address
		/*memset((char *)&selfAddr, 0, sizeof(struct sockaddr_in));
		selfAddr.sin_family = AF_INET;
		selfAddr.sin_addr.s_addr = htonl(pSocket->m_netInfo.dwSelfIP);
		selfAddr.sin_port = htons((uint16)pSocket->m_netInfo.dwSelfPort);*/
		if(pSocket && strstr(pSocket->m_netInfo.nif,"ppp"))
		{
			gdwSideIP        = pSocket->m_netInfo.dwSideIP;
			gdwPort = pSocket->m_netInfo.dwSidePort;			
		}
		sideAddr.sin_family = AF_INET;
		sideAddr.sin_addr.s_addr = htonl(pSocket->m_netInfo.dwSideIP);
		sideAddr.sin_port	= htons((uint16)pSocket->m_netInfo.dwSidePort);
		nBio = pSocket->m_bBockMode;	//block ==0 noblock	
		if(SOCKET_ERROR == ioctl(hSocket, FIONBIO ,(int *)&nBio) )
		{
			CloseSocket(pSocket,hSocket);			
			return;
		}
		lgRtn = connect(hSocket, (TSOCKET*)&sideAddr,sizeof(TSOCKET));		
		pSocket->m_hASocket	= hSocket;
		if (lgRtn >= 0)
		{				
			pSocket->m_bConnected	= TRUE;
			return;
		}
		pSocket->connectTime	= GetMSecs();
	}
	else
	{
		hSocket	= pSocket->m_hASocket;
	}
	if(GetLastError() == EISCONN)//已经创建
	{		
		pSocket->m_bConnected	= TRUE;
		return;
	}	
#if(!MOS_MSVC)
//.	if(GetLastError() == EINPROGRESS)
	{
		fd_set wd;
		struct timeval tVal;
		tVal.tv_sec = 0;//2;
		tVal.tv_usec = 1000;//1ms
		
		FD_ZERO(&wd);
		FD_SET(hSocket, &wd);
		lgRtn = select(FD_SETSIZE, NULL, &wd, NULL, &tVal);		
		if(lgRtn > 0 )
		{			
			pSocket->m_bConnected	= TRUE;
			return;//connect ok
		}	
		else if((uint32)(GetMSecs()-pSocket->connectTime) < 5000)//等待5秒
			return;
	}
	CloseSocket(pSocket,hSocket);
	pSocket->m_hASocket = INVALID_SOCKET;	
#else
//	pSocket->m_bConnected	= TRUE;
#endif
}

int OpenUdpLink(TSocketCtrl *pSocket)
{
	struct sockaddr_in selfAddr;
	int hSocket;
	int nRtn;
	BOOL bReuseAddr = TRUE;

	hSocket = INVALID_SOCKET;

	if(!IsUdpMode(pSocket))
		return INVALID_SOCKET;

	CloseLink(pSocket);

	if(pSocket->m_bSocketFileMode != NET_ENFILE_MODE)
	{
		if(!pSocket->m_bFirstSamePort)
		{
			hSocket = GetServerSocket(pSocket);
			return hSocket;
		}
	}
	hSocket = CreateSocket(pSocket);

	if(hSocket == INVALID_SOCKET)
		return INVALID_SOCKET;

	if(pSocket->m_bSocketFileMode == NET_ENFILE_MODE)
	{
	#if(MOS_LINUX)
		struct sockaddr_un local;
		bzero(&local, sizeof(local));
		local.sun_family = AF_UNIX;
		strncpy(local.sun_path, CLIENT_SOCK_FILE, sizeof(local.sun_path) - 1);
		unlink(CLIENT_SOCK_FILE);		
		if(	bind(hSocket, (struct sockaddr *)&local, sizeof(local))<0 )
		{			
			unlink(CLIENT_SOCK_FILE);
			CloseSocket(pSocket,hSocket);			
			return INVALID_SOCKET;
		}			
	#endif
	}
	else
	{
		//bind local address
		memset((char *)&selfAddr, 0, sizeof(struct sockaddr_in));
		selfAddr.sin_family = AF_INET;
		//selfAddr.sin_addr.s_addr = htonl(INADDR_ANY);
		selfAddr.sin_addr.s_addr = htonl(pSocket->m_netInfo.dwSelfIP);
		selfAddr.sin_port = htons((uint16)pSocket->m_netInfo.dwSelfPort);

		if(SOCKET_ERROR == bind(hSocket, (TSOCKET*)&selfAddr, sizeof(TSOCKET)))
		{
			CloseSocket(pSocket,hSocket);
			return INVALID_SOCKET;
		}

		nRtn = (int)setsockopt(hSocket, SOL_SOCKET, SO_BROADCAST, (char*)&bReuseAddr,sizeof(int));
		//. nRtn = (int)setsockopt(hSocket, SOL_SOCKET, SO_REUSEADDR, (char*)&bReuseAddr, sizeof(int));//ss=0:success;-1:fail
		//.	nRtn = (int)setsockopt(hSocket, SOL_SOCKET, SO_REUSEPORT, (char*)&bReuseAddr, sizeof(int));//JBY 20041129 ADD
		if(nRtn == -1)
		{
			nRtn = (long)GetLastError();
			CloseSocket(pSocket,hSocket);
			return INVALID_SOCKET;
		}
	}
	return hSocket;
}

BOOL CreateLink(TSocketCtrl *pSocket)
{//建立连接
	if(IsTcpClientMode(pSocket))
	{
		OpenTcpClientLink(pSocket);
		return pSocket->m_bConnected;		
	}
	if(IsUdpMode(pSocket))
	{
		if(pSocket->m_hASocket == INVALID_SOCKET)
		{
			pSocket->m_hASocket = OpenUdpLink(pSocket);
			if(pSocket->m_hASocket == INVALID_SOCKET)
				return FALSE;
			pSocket->m_hSocket = pSocket->m_hASocket;
			pSocket->m_bConnected = TRUE;

			return TRUE;
		}
	}
	return FALSE;
}

void runCSocket(TSocketCtrl *pSocket)
{
	if(pSocket->m_bNeedCloseLink)
	{//需要断开连接,用于SIEC104规约
		pSocket->m_bNeedCloseLink	= FALSE;
		CloseLink(pSocket);
	}
	if(IsTcpServerMode(pSocket))
	{//当本CSocket作为TCP服务器时的处理
		TcpServerLink(pSocket);
	}
	else
	{//当本CSocket作为TCP客户端或采用UDP方式时的处理
		if(pSocket->m_bUpdateNet)		//连接失败，不能进行任何处理
		{		
			os_eventPost(pSocket->m_hApp,MEV_UPDATENET|(pSocket->m_bUpdateNet<<24));
			pSocket->m_bUpdateNet = 0;
			return;
		}
		if(!pSocket->m_bConnected)	
		{	
			pSocket->m_dwError = 0;
			if(pSocket->m_dwNoRunCount == 0)
				CreateLink(pSocket);

			pSocket->m_dwNoRunCount ++;
			if(pSocket->m_dwNoRunCount >= ETHERNET_NORUN_COUNT)
				pSocket->m_dwNoRunCount = 0;
		}
	}
	if(!pSocket->m_bConnected)		//连接失败，不能进行任何处理
	{		
		if(pSocket->m_bOldConnected)
		{			
			pSocket->m_bOldConnected	= FALSE;
			os_eventPost(pSocket->m_hApp,MEV_LINKBREAK);
		}
		return;
	}
	else if(!pSocket->m_bOldConnected)
	{		
		pSocket->m_bOldConnected	= TRUE;
	}
	pSocket->m_dwNoRunCount = 0;	//清掉断线计时器
	WriteTask(pSocket);
	ReadTask(pSocket);
	NotifyTask(pSocket);			//进行各种通道消息的处理
}

uint32  ReadData(TSocketCtrl *pSocket,uint8* pBuf, uint32 dwLen)
{
	uint32 dwLeft,i;

	ClearReadMask(pSocket);

	dwLeft = GetLeftRxdNum(pSocket);	//获取接收缓冲区中尚未取走的数据长度
	dwLen = (dwLen<dwLeft) ? dwLen : dwLeft;
	if(dwLen == 0 || pBuf == NULL)
		return 0;

	for(i = 0; i< dwLen; i++)
	{
		pBuf[i] = pSocket->m_RxdBuf[pSocket->m_wRxdReadPtr];
		pSocket->m_wRxdReadPtr ++;
		if(pSocket->m_wRxdReadPtr >= pSocket->m_wRxdBufSize)
			pSocket->m_wRxdReadPtr = 0;
	}
	return dwLen;
}

uint32 WriteData(TSocketCtrl *pSocket,uint8* pBuf, uint32 dwLen)
{
	uint32 dwLeft,i;

	pSocket->m_bWriteContinue = FALSE;

	ClearWriteMask(pSocket);	//清除与发送相关的break计数

	dwLeft = GetCanWriteNum(pSocket);//获取发送缓冲区剩余的缓冲空间大小

	if(dwLen > dwLeft)	//待发送的数据长度大于缓冲区剩余的空间大小
	{
		dwLen = dwLeft;
		pSocket->m_bWriteContinue = TRUE;	//置未传送完标志
	}

	if(dwLen == 0 || pBuf == NULL)
		return 0;

	for(i = 0; i< dwLen; i++)
	{
		pSocket->m_TxdBuf[pSocket->m_wTxdWritePtr] = pBuf[i];
		pSocket->m_wTxdWritePtr ++;
		if(pSocket->m_wTxdWritePtr >= pSocket->m_wTxdBufSize)
			pSocket->m_wTxdWritePtr = 0;
	}
	return dwLen;
}

uint32 NetControl(TSocketCtrl *pSocket,uint32 EventID,size_t EventValue)
{
	uint32 dwNetMonitorPeriod = NET_TASK_TIMER;
	TEthernetCfg* pEthernet;

	switch(EventID)
	{
	case MCC_WriteComm:
		if(EventValue > pSocket->m_wTxdBufSize)
			EventValue = pSocket->m_wTxdBufSize;
		pSocket->m_CommCtrl.dwNotifyWrite =(uint32)EventValue;
		break;
	case MCC_CommIdle:	//把毫秒值转换为停顿次数
		pSocket->m_CommCtrl.dwNotifyCommBreak = ((uint32)EventValue+dwNetMonitorPeriod-1)/dwNetMonitorPeriod;
		break;
	case MCC_CommTxdIdle:
		pSocket->m_CommCtrl.dwNotifyTxdBreak = ((uint32)EventValue+dwNetMonitorPeriod-1)/dwNetMonitorPeriod;
		break;
	case MCC_ChangeAddr:	//用于修改对端的IP和端口号
		pEthernet = (TEthernetCfg*)EventValue;
		pSocket->m_netInfo.dwSideIP = pEthernet->dwSideIP;
		pSocket->m_netInfo.dwSidePort = pEthernet->dwSidePort;
		break;
	}
	return 0;
}

void InitCommMode(TSocketCtrl *pSocket)
{
	uint32 dwMode;

	dwMode = pSocket->m_netInfo.dwMode;

	if ((dwMode & NET_SERVER_MASK) == NET_SERVER_MODE)
		pSocket->m_bServerMode = NET_SERVER_MODE;
	else
		pSocket->m_bServerMode = NET_CLIENT_MODE;

	if ((dwMode & UDP_TCP_MASK) == NET_TCP_MODE)
		pSocket->m_bTcpMode = NET_TCP_MODE;
	else
		pSocket->m_bTcpMode = NET_UDP_MODE;

	if ((dwMode & NET_GW_MASK) == NET_UNGW_MODE)
		pSocket->m_bEnGWMode = NET_UNGW_MODE;
	else
		pSocket->m_bEnGWMode = NET_ENGW_MODE;

	if ((dwMode & NET_SOCKET_FILE_MASK) == NET_UNFILE_MODE)
		pSocket->m_bSocketFileMode = NET_UNFILE_MODE;
	else
		pSocket->m_bSocketFileMode = NET_ENFILE_MODE;
}
