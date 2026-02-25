#ifndef _SECURITY_H_
#define _SECURITY_H_
#pragma pack(1)

#define DATA_PLAINTEXT		0	//明文		
#define DATA_CRYPTOGRAPH	1	//密文
#define DATA_ERR			2	//异常错误（响应）

typedef struct _TSecurity_Request{
	uint8	securityType;		//安全类型
								//报文(长度+内容)
	//数据验证信息
}PACK TSecurity_Request;

#define AUTHENTICATION_SID_MAC	0	//数据验证码
#define AUTHENTICATION_RN		1	//随机数
#define AUTHENTICATION_RN_MAC	2	//随机数+数据MAC
#define AUTHENTICATION_SID		3	//安全标识

typedef struct _TSecurity_Request2{
	uint8	authentication;		//验证信息
								
	//信息内容
}PACK TSecurity_Request2;

typedef struct _TSecurity_Response{
	uint8 securityType;			
									//0,1报文(长度+内容),2-DAR
}PACK TSecurity_Response;

BOOL rq_Security(TRxAPDU *pRxApdu);
void rs_Security(uint8 byChoice,uint8 byPrivate,uint8 *pRand,uint8 *pdata,uint16 wDataLen);


#pragma pack()
#endif
