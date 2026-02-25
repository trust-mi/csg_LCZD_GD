#ifndef _ETNERNET_ENTRY
#define _ETNERNET_ENTRY

#define NET_TASK_TIMER		20
#define NET_EV_TIMER		0x04
#define MAX_SOCKET_NUM		0x20

#define INVALID_SOCKET		(-1)
#define SOCKET_ERROR		(-1)

#ifndef INVALID_IP_ADDRESS  
#define INVALID_IP_ADDRESS  0x01000000
#endif

/*---------------------------------------------------------------------------------------*/
/* 以太网参数结构定义(还应该增加本网口和对方网口的IP地址）								 */
/*---------------------------------------------------------------------------------------*/
typedef struct _TEthernetCfg{
	uint32		dwSelfIP;				/*本地IP地址*/
	uint32		dwSelfMask;				/*本地子网掩码*/
	uint32		dwSelfGate;				/*本地网关*/
	uint32		dwSelfPort;				/*本地端口号*/
	uint32		dwSideIP;				/*对方IP地址*/
	uint32		dwSideMask;				/*对方子网掩码*/
	uint32		dwSideGate;				/*对方网关*/
	uint32		dwSidePort;				/*对方端口号*/
	uint32		dwMode;					/*D0=0作为服务器端,=1作为客户端，*/
										/*D1=0使用TCP方式,=1使用UDP方式*/
										/*D3=0不使用FILE方式,=1使用FILE方式*/
										/*D30=0服务器模式不指定对方IP,=1服务器模式指定对方IP*/			
										/*D31=0备机状态禁止发送,=1备机状态允许发送*/
	char		nif[16];				//网络接口名称
	uint32		dwNetInitStatus;		//1-网络在线,0-网络不在线
}TEthernetCfg;

void EthernetDaemon(void);
int GetSocketID(uint32 dwPortID);
void SearchSamePort(void);

uint32 EthernetOpen(uint16 wPortType, uint16 wPortNo, TEthernetCfg *pCfg);
uint32 EthernetControl(uint16 wPortType, uint16 wPortNo, uint32 EventID,size_t EventValue);
uint32 EthernetRead(uint16 wPortType, uint16 wPortNo, uint8* pBuf, uint32 wLen);
uint32 EthernetWrite(uint16 wPortType, uint16 wPortNo,uint8 *pBuf,uint32 dwLen,uint32 dwFlag);

int AfxGetSamePortSocket(TEthernetCfg* pInfo);
BOOL AfxCloseLink(uint32 dwPortID);
BOOL AfxLinkCtrl(uint32 dwPortID,uint8 byCtrl);
BOOL AfxUpdateLinkSta(uint32 dwPortID,uint8 byNum);
#endif

