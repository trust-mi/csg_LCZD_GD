#ifndef _PROXY_H_
#define _PROXY_H_
typedef struct _TProxyResponsePara{
	uint8 *pTxBuff;
	uint16 wBufLen;
	uint16 wNum;
	uint8 PIID;
}TProxyResponsePara;

typedef struct _TProxyReqInfo{
	uint16 wMPReqNo;				//测量点序号
	uint16 fm_timeOut_sec;		//帧超时				
	uint16 char_timeout_msec;		//字符超时
	uint16 wNum;	
	uint8 *pTxData;
	uint8 *pRxData;
	uint16 wRealRxLen;			//实际接收数据长度	
}TProxyReqInfo;

uint32 get_Apdu_PROXY_request_len(uint8 *pAPDU);
void rx_Proxy_request(TRxAPDU *pRxApdu);
#endif
