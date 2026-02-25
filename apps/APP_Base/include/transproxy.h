#ifndef _TRANSPROXY_H_
#define _TRANSPROXY_H_
#include "Smeter.h"

//代理错误代码
enum _proxyErr{
	PROXY_ERR_SUCCESS,		//成功
	PROXY_ERR_FAIL,			//失败
	PROXY_ERR_TIMEOUT,		//超时
	PROXY_ERR_FULL,			//缓冲区满
	PROXY_ERR_ING,			//正在处理
	PROXY_ERR_DEL,			//超时已删除
};

//代理数据接口
typedef struct 
{
	CLL_PORT_PARAM_T	param;		//端口参数
	uint8				port;
	uint8				taskWord;	//任务字
	uint8				timeOut;	//超时时间
	uint8				protocol;
	uint8				addr[6];	//表地址
	uint16				len;		//长度
	HPARA				hData;		//报文长度
}TProxyInfo;

typedef struct
{
	uint8				valid;		//启动标志BIT0-有效，BIT1-数据返回,BIT2-超时,BIT7-申请
	uint32				sendTime;	//使用时间
	uint8				timeOut;	//超时时间(秒)
	uint32				revcTime;	//接收时间
	uint8				type;		//0-静态，1-动态
	uint8				port;		//端口
	uint16				key;		//关键字，用于描述当前缓冲区谁在使用
	uint16				len;		//数据有效长度
	uint8				staBuf[256];//静态报文数据
	uint8				*dnyBuf;	//动态报文数据
}TPCache;

typedef struct
{
	uint8				portValid[8];		//端口状态	
	TPCache				proxy[MAX_REALTASK_NUM];
}TProxy;

void init_proxy(void);

//发送数据
uint8 proxy_send(TProxyInfo *pData,uint32 *hash);

//接收数据
uint8 proxy_revc(uint32 hash,HPARA *hData,uint16 *len,uint32 timeOut);

//删除
void proxy_distory(uint32 hash);

//mqtt消息处理
void proxy_dealMsg(uint16 id,uint8 *pBuf,uint16 len);

BOOL proxy_mpParam(uint16 mpNo,TProxyInfo *proxy,uint8 timeOut,uint16 len);

void proxy_param(CLL_PORT_PARAM_T *param,uint32 bps,uint8 databit,uint8 parity,uint8 stopbit,uint16 timeout,uint16 len);

#endif //_TRANSPROXY_H_
