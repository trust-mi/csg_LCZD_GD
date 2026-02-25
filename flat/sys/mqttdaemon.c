#include "os.h"
#include <stdio.h>
#include "usrmqtt.h"
#include "mosquitto.h"
#define EV_MQTT_TIMER			100
#define QOS						0
#if MOS_MSVC
	#pragma comment(lib, "mosquitto.lib")
#endif
/*
 *	MQTT系统相关
 */
#define	MAX_TOPIC_LEN			128
#define	MAX_TOPIC_NUM			24			//最多主题个数
typedef struct _TMQtt_topic_Obj{
	char topic[MAX_TOPIC_LEN];
	FV_HHD fmsgarrvdSub;
}TMQtt_topic_Obj;

TMqttLink linkInfo;
TMQtt_topic_Obj *pmqttTopic[MAX_TOPIC_NUM]={0};
static int subClientLink=(int)MOSQ_ERR_CONN_PENDING;
static int pubClientLink=(int)MOSQ_ERR_CONN_PENDING;
struct mosquitto *mosq_pub = NULL;
struct mosquitto *mosq_sub = NULL;
static HPARA _PV_pub,_PV_sub;

static void pub_connect_callback(struct mosquitto *mosq, void *userdata, int result)
{
	Trace("mqtt publish connect");
	pubClientLink = (int)MOSQ_ERR_SUCCESS;
}
static void pub_disconnect_callback(struct mosquitto *mosq, void *userdata, int result)
{
	Trace("mqtt publish disconnect \r\n");
	pubClientLink = (int)MOSQ_ERR_CONN_PENDING;
}

static void sub_connect_callback(struct mosquitto *mosq, void *userdata, int result)
{
int i;

	Trace("mqtt subscribe connect");
	subClientLink = (int)MOSQ_ERR_SUCCESS;
	//订阅主题
	for(i=0;i<MAX_TOPIC_NUM;i++)
	{
		if(NULL != pmqttTopic[i])
			mosquitto_subscribe(mosq_sub, NULL, pmqttTopic[i]->topic, QOS);
	}
}

static void sub_disconnect_callback(struct mosquitto *mosq, void *userdata, int result)
{
	Trace("mqtt subscribe disconnect \r\n");
	subClientLink = (int)MOSQ_ERR_CONN_PENDING;
}

static void _message_callback(struct mosquitto *mosq, void *userdata, const struct mosquitto_message *message)
{
int i;

	for(i=0;i<MAX_TOPIC_NUM;i++)
	{
		if(NULL != pmqttTopic[i])
		{
			bool result = false;
			if ((int)MOSQ_ERR_SUCCESS == mosquitto_topic_matches_sub(pmqttTopic[i]->topic, message->topic, &result) && result)
			{
				if(pmqttTopic[i]->fmsgarrvdSub)
					pmqttTopic[i]->fmsgarrvdSub(message->topic,message->payload,(uint32)(message->payloadlen));
			}
		}
	}
}

#if MOS_LINUX
static int net_get_ifr(unsigned long req, struct ifreq *dst, const char *eth)
{
struct ifconf ifc;
struct ifreq ifr[32];
int ret = -1;

	int sock = socket(AF_INET, SOCK_DGRAM, 0);
	if (sock < 0)
		return ret;

	ifc.ifc_len = sizeof(ifr);
	ifc.ifc_buf = (char *)ifr;
	if (ioctl(sock, SIOCGIFCONF, &ifc) < 0)
	{
		goto _done;
	}

	/* search eth at irf tables */
	int i = 0, found = 0;
	for (; i < ifc.ifc_len / (int)sizeof(ifr[0]); i++)
	{
		if (!strcmp(ifr[i].ifr_name, eth))
		{
			found = 1;
			break;
		}
	}

	if (found)
	{
		if (dst && req != 0)
		{
			if (ioctl(sock, req, &ifr[i]) < 0)
			goto _done;
			memcpy(dst, &ifr[i], sizeof(*dst));
		}
		ret = 0;
	}
	_done:
	close(sock);
	return ret;
}

int net_get_ip(const char *eth, struct sockaddr_in *addr)
{
struct ifreq ifr;

	if (!net_get_ifr(SIOCGIFADDR, &ifr, eth))
	{
		memcpy(addr, (struct sockaddr_in *)&ifr.ifr_addr,
		sizeof(*addr));
		return 0;
	}
	return -1;
}

static int app_is_run_in_docker(void)
{
#if VER_2022
	const char *env = getenv("container");
	if(env && !strcmp(env,"lxc"))
	{
		printf("running in lxc container \n");
		return 1;
	}
	else if( access("/.dockerenv",F_OK)==0)
	{
		printf("running in docker container \n");
		return 1;
	}
	return 0;
#else
	FILE *fp = fopen("/usr/local/monitor/appctl-daemon", "r");

	if (fp)
	fclose(fp);

	return fp != NULL;
#endif
}
#endif

void pubClient(void)
{
char host[20]={0};

	while(mosq_pub == NULL)
	{
		mosq_pub = mosquitto_new(linkInfo.clientPubID,(bool)true,NULL);
		if(mosq_pub == NULL){
			Trace("create pub client failed..\r\n");
			os_Sleep(5000);
			continue;
		}
		mosquitto_threaded_set(mosq_pub,(bool)TRUE);
		mosquitto_disconnect_callback_set(mosq_pub, pub_disconnect_callback);
		mosquitto_connect_callback_set(mosq_pub, pub_connect_callback);
		sprintf(host,"%d.%d.%d.%d",HHBYTE(linkInfo.dwIP),HLBYTE(linkInfo.dwIP),LHBYTE(linkInfo.dwIP),LLBYTE(linkInfo.dwIP));
#if MOS_MSVC
		if (mosquitto_connect(mosq_pub, host, linkInfo.wPortNo, linkInfo.dwKeepAlive))
			Trace("pub client unable to connect.\r\n");
		else {
			//循环处理网络消息
			mosquitto_loop_forever(mosq_pub, -1, 1);
		}
#else
		if ( !app_is_run_in_docker() )
		{
			if (mosquitto_connect_bind(mosq_pub, host, linkInfo.wPortNo, linkInfo.dwKeepAlive,"127.0.0.1" ))
			{
				printf("pub client unable to connect.\r\n");
			}
			else
			{//循环处理网络消息
				mosquitto_loop_forever(mosq_pub, -1, 1);
			}
		}
		else
		{
			if (mosquitto_connect(mosq_pub, host, linkInfo.wPortNo, linkInfo.dwKeepAlive))
				printf("pub client unable to connect.\r\n");
			else
			{//循环处理网络消息
				mosquitto_loop_forever(mosq_pub, -1, 1);
			}
		}
#endif
		os_SEM_P(_PV_pub);
		mosquitto_destroy(mosq_pub);
		mosq_pub	= NULL;
		os_SEM_V(_PV_pub);
		os_Sleep(2000);
	}
}

void subClient(void)
{
char host[20]={0};

	while(mosq_sub == NULL)
	{
		mosq_sub = mosquitto_new(linkInfo.clientSubID,(bool)true,NULL);
		if(mosq_sub == NULL){
			Trace("create sub client failed..\r\n");
			os_Sleep(5000);
			continue;
		}
		mosquitto_threaded_set(mosq_sub,(bool)TRUE);
		//设置回调函数
		mosquitto_disconnect_callback_set(mosq_sub, sub_disconnect_callback);
		mosquitto_connect_callback_set(mosq_sub, sub_connect_callback);
		mosquitto_message_callback_set(mosq_sub, _message_callback);
		sprintf(host,"%d.%d.%d.%d",HHBYTE(linkInfo.dwIP),HLBYTE(linkInfo.dwIP),LHBYTE(linkInfo.dwIP),LLBYTE(linkInfo.dwIP));
#if MOS_MSVC
		if (mosquitto_connect(mosq_sub, host, linkInfo.wPortNo, linkInfo.dwKeepAlive))
			Trace("Sub client unable to connect.\r\n");
		else {
			//循环处理网络消息
			mosquitto_loop_forever(mosq_sub, -1, 1);
		}
#else
		if( !app_is_run_in_docker() )
		{
			if (mosquitto_connect_bind(mosq_sub, host, linkInfo.wPortNo, linkInfo.dwKeepAlive, "127.0.0.1" ))
			{
				printf("Sub client unable to connect.\r\n");
			}
			else
			{//循环处理网络消息
				mosquitto_loop_forever(mosq_sub, -1, 1);
			}
		}
		else
		{
			if (mosquitto_connect(mosq_sub, host, linkInfo.wPortNo, linkInfo.dwKeepAlive))
				printf("Sub client unable to connect.\r\n");
			else
			{//循环处理网络消息
				mosquitto_loop_forever(mosq_sub, -1, 1);
			}
		}
#endif
		os_SEM_P(_PV_sub);
		mosquitto_destroy(mosq_sub);
		mosq_sub	= NULL;
		os_SEM_V(_PV_sub);
		os_Sleep(2000);
	}
}

void initMQtt(TMqttLink *pLink)
{
static uint8 bInit=0;
TTKI tki;

	if(bInit)
		return;
	bInit	= 1;
	mosquitto_lib_init();
	//1、创建PV
	_PV_pub			= os_SEMInit();
	_PV_sub			= os_SEMInit();
	//2、保留连接信息
	memcpy(&linkInfo,pLink,sizeof(TMqttLink));
	if(NULL != linkInfo.fSubInit)
		linkInfo.fSubInit();
	//3、启动发布端消息处理
	tki.bNoDetached	= NO;
	tki.ifTaskEntry	= (FV_H)pubClient;
	tki.iPri		= 110;
	tki.idwStackSize= 0x20000;
	tki.iszName		= "mqtt_Pub";
	os_tkInstall(&tki);
	//4、启动订阅端消息处理
	tki.ifTaskEntry	= (FV_H)subClient;
	tki.iPri		= 110;
	tki.idwStackSize= 0x20000;
	tki.iszName		= "mqtt_Sub";
	os_tkInstall(&tki);
}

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
int mqttSubscribe(char *topic,FV_HHD fCallBack,uint32 dwTimeout)
{//mosquitto_subscribe线程相关，不直接调用（会导致异常）
int i;
int len=(int)strlen(topic);

	if(len >= MAX_TOPIC_LEN)
		len	= (int)(MAX_TOPIC_LEN-1);
	//是不是已经订阅过
	for(i=0;i<MAX_TOPIC_NUM;i++)
	{
		if(NULL != pmqttTopic[i])
		{
			if(strncmp(pmqttTopic[i]->topic,topic,(uint32)len) == 0)
			{
				pmqttTopic[i]->fmsgarrvdSub	= fCallBack;
				return i;
			}
		}
	}

	for(i=0;i<MAX_TOPIC_NUM;i++)
	{
		if(NULL == pmqttTopic[i])
		{
			pmqttTopic[i]	= MemAlloc(sizeof(TMQtt_topic_Obj));
			pmqttTopic[i]->fmsgarrvdSub	= fCallBack;
			strncpy(pmqttTopic[i]->topic,topic,(uint32)len);
			return i;
		}
	}
	return -1;
}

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
void mqtt_Publish(const char *pTopic,uint8 *pData,uint32 dwDataLen)
{
	if(pubClientLink == MOSQ_ERR_SUCCESS)
	{
		os_SEM_P(_PV_pub);
		mosquitto_publish(mosq_pub,NULL,pTopic, (int)dwDataLen,pData,QOS,(bool)0);
		os_SEM_V(_PV_pub);
	}
}

BOOL mqtt_isConnect(void)
{
	return (pubClientLink == MOSQ_ERR_SUCCESS);
}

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
//				uint16 wLen			返回主题空间大小
///////////////////////////////////////////////////////////////
void ReversalTopic(char *Intopic, char *putTopic,uint16 wLen)
{
	char **parse = NULL;
	int FuncNum = 0,i;
	char *p;

	if (mosquitto_sub_topic_tokenise(Intopic, &parse, &FuncNum) != (int)MOSQ_ERR_SUCCESS)
	{
		Trace("Reversal topic :%s fail!!!", Intopic);
		return ;
	}
	memset(putTopic,0,wLen);
	if(FuncNum == 5)
	{//老架构
		if(strcmp(parse[2],"request") == 0)
			snprintf(putTopic, wLen, "%s/%s/response/%s/%s", parse[3], parse[1], parse[0], parse[4]);
		else
			snprintf(putTopic, wLen, "%s/%s/%s/%s/%s", parse[3], parse[1], parse[2],parse[0], parse[4]);
	}
	else
	{//新架构包含（兼容A-XDR、JSON、IOT相关主题）
		for (i=0;i<FuncNum;i++)
		{
			if(i==0)
				p = parse[1];
			else if(i==1)
				p = parse[0];
			else
				p = parse[i];
			if((strlen(putTopic)+1)>wLen)
				break;
			if(i)
				strncat(putTopic,"/",1);
			if((strlen(putTopic)<wLen))
			{
				if(strcmp(p,"request") == 0)
					strncat(putTopic,"response",min(8,(wLen-strlen(putTopic))));
				else
					strncat(putTopic,p,min(strlen(p),(wLen-strlen(putTopic))));
			}
			else
				break;
		}
	}
	if(parse)
	{
		if (mosquitto_sub_topic_tokens_free(&parse, FuncNum) != (int)MOSQ_ERR_SUCCESS)
			Trace("Reversal free err");
	}

}




