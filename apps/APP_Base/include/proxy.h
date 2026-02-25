#ifndef _PROXY_H_
#define _PROXY_H_

//代理错误代码
enum _proxyErr{
	PROXY_ERR_SUCCESS,		//成功
	PROXY_ERR_FAIL,			//失败
	PROXY_ERR_TIMEOUT,		//超时
	PROXY_ERR_FULL,			//缓冲区满
};

//代理数据接口
typedef struct _proxyInfo
{
	CLL_PORT_PARAM_T	param;		//端口参数
	uint8				taskWord;	//任务字
	uint16				timeOut;	//超时时间
	uint8				protocol;
	uint8				addr[6];	//表地址
	uint16				len;		//长度
	HPARA				hData;		//报文长度
}TProxyParam;

typedef struct
{
	uint8				valid;		//启动标志BIT0-有效，BIT1-数据返回,BIT2-超时
	uint32				useTime;	//有效时间
	uint32				timeOut;	//超时时间
	uint8				type;		//0-静态，1-动态
	uint8				port;		//端口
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


#endif //_PROXY_H_
