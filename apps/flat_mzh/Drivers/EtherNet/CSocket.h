#ifndef _SOCKET_CLASS
#define _SOCKET_CLASS

//和交流采样通信
#define CLIENT_SOCK_FILE "/tmp/dev/acmeter_tc"
#define SERVER_SOCK_FILE "/tmp/dev/acmeter"

#define TSOCKET				struct sockaddr

#define TXDBUFLEN			2048
#define RXDBUFLEN			2048
#if(MOS_MSVC)
#define ETHERNET_NORUN_COUNT 20
#else
#define ETHERNET_NORUN_COUNT (2000/NET_TASK_TIMER + 1)	//约2s
#endif
#define MAXBLOCKNUM			100
#define NOREADCOUNT			20

#ifndef EWOULDBLOCK
#define EWOULDBLOCK			11							/* Operation would block */
#endif

#ifndef EISCONN
#define EISCONN				127
#endif

#define  EINPROGRESS		115							/* Operation now in progress */

#define TESTLINKTIME		3000
#define MAXERRORTIME		((20000/NET_TASK_TIMER + 1)*60)//.(20000/NET_TASK_TIMER + 1)	//约20s

#define NET_SERVER_MASK 	0x01
#define NET_SERVER_MODE		0
#define NET_CLIENT_MODE		1

#define UDP_TCP_MASK		0x02
#define NET_TCP_MODE		0
#define NET_UDP_MODE		1

#define NET_GW_MASK			0x04
#define NET_UNGW_MODE		0
#define NET_ENGW_MODE		1

#define NET_SOCKET_FILE_MASK 0x08
#define NET_UNFILE_MODE		0
#define NET_ENFILE_MODE		1

/*----------------------------------------------------------------------------------------*/
/* 端口控制结构		                                                                      */
/*----------------------------------------------------------------------------------------*/
typedef struct  _TNotifyCount{
	uint32		dwNotifyWrite;
	uint32		dwNotifyTxdBreak;
	uint32		dwNotifyCommBreak;
}TNotifyCount;

typedef struct _TSocketCtrl{
	uint8 m_bEnGWMode;
	TNotifyCount m_CommCtrl;
	TNotifyCount notifyCount;

	BOOL m_bFirstSamePort;
	int m_hSocket;
	int m_hASocket;
	uint32 m_dwError;
	HPARA m_hApp;
	
	BOOL m_bNeedCloseLink;//需要关闭连接,用于SIEC104 lhl add 2005.6
	BOOL m_bClientEnLink;	//允许连接,物理层已连接上
	TEthernetCfg m_netInfo;
	uint8 m_bTcpMode;
	uint8 m_bServerMode;	
	uint8 m_bSocketFileMode;	

	uint8 m_bBockMode;
	uint32 m_dwPortID;
	uint32 m_dwPort;
	uint32 m_dwWriteBlockNum;

	BOOL m_bMulti;
	uint32 bAddress;				
	BOOL m_bOpend;		
	BOOL m_bConnected;
	BOOL m_bOldConnected;
	uint32 m_dwNoRunCount;
	BOOL m_bWriteContinue;
	BOOL m_bNotify;
	uint16 m_wRxdWritePtr;
	uint16 m_wRxdReadPtr;
	uint16 m_wTxdWritePtr;
	uint16 m_wTxdReadPtr;
	uint8* m_TxdBuf;
	uint8* m_RxdBuf;
	uint16 m_wTxdBufSize;
	uint16 m_wRxdBufSize;
	uint16 m_wMaxTxdLen;
	uint16 m_wMaxRxdLen;
	
	uint32 connectTime;
	uint8 m_bUpdateNet;
}TSocketCtrl;

void initCSocket(TSocketCtrl *pSocket);
void runCSocket(TSocketCtrl *pSocket);
void InitCommMode(TSocketCtrl *pSocket);
uint32  ReadData(TSocketCtrl *pSocket,uint8* pBuf, uint32 dwLen);
uint32 WriteData(TSocketCtrl *pSocket,uint8* pBuf, uint32 dwLen);
uint32 NetControl(TSocketCtrl *pSocket,uint32 EventID,size_t EventValue);
BOOL IsServerMode(TSocketCtrl *pSocket);
TSocketCtrl *AfxGetSocket(TEthernetCfg* pInfo, uint32 dwSideIP);

#endif
