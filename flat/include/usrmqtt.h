#ifndef _USRMQTT_H_
#define _USRMQTT_H_
#ifdef __cplusplus
 #if __cplusplus
	extern "C" {
 #endif
#endif
#include <stdarg.h>
#include "__def.h"

#define MAX_LEN_PAYLOAD			8192

typedef struct _TMqttPub_Topic_t{
	uint8 topic;
	char topic_pub[256];
}TMqttPub_Topic;

typedef struct _TMqttLink{	
	char clientPubID[256];
	char clientSubID[256];
	uint32 dwKeepAlive;	
	uint32 dwIP;	
	uint16  wPortNo;
	uint16  wMode;				
	FV_V  fSubInit;	 
}TMqttLink;

void initMQtt(TMqttLink *pLink);
///////////////////////////////////////////////////////////////
//	函 数 名 : mqttSubscribe
//	函数功能 : 订阅一个主题
//	处理过程 : 
//	备    注 : 
//	作    者 : 蒋剑跃
//	时    间 : 2019年9月28日
//	返 回 值 : int
//	参数说明 : char *topic,
//				FV_HHD fCallBack,
//				uint32 dwTimeout
///////////////////////////////////////////////////////////////
int mqttSubscribe(char *topic,FV_HHD fCallBack,uint32 dwTimeout);

///////////////////////////////////////////////////////////////
//	函 数 名 : mqtt_Publish
//	函数功能 : 发布数据
//	处理过程 : 
//	备    注 : 
//	作    者 : 蒋剑跃
//	时    间 : 2019年9月28日
//	返 回 值 : void
//	参数说明 : char *pTopic,
//				uint8 *pData,
//				uint32 dwDataLen
///////////////////////////////////////////////////////////////
void mqtt_Publish(const char *pTopic,uint8 *pData,uint32 dwDataLen);

///////////////////////////////////////////////////////////////
//	函 数 名 : ReversalTopic
//	函数功能 : 反转主题
//	处理过程 :
//	备    注 :
//	作    者 : 张东
//	时    间 : 2022年1月8日
//	返 回 值 : void
//	参数说明 : char *Intopic,		传入主题
//				char *putTopic,		返回主题
//				WORD wLen			返回主题空间大小
///////////////////////////////////////////////////////////////
void ReversalTopic(char *Intopic, char *putTopic,uint16 wLen);

BOOL mqtt_isConnect(void);
#ifdef __cplusplus
 #if __cplusplus
	}
 #endif
#endif
#endif


