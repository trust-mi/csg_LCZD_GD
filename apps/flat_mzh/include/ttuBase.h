#include "__def.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#ifndef _TTUBASE_H_
#define _TTUBASE_H_
#include "__def.h"
#include "usrtime.h"
#include "cJSON.h"


#define	MQTT_TOKEN_LEN		(40)	//数据中心token长度

#define TOKEN_NULL			0		//Number
#define TOKEN_NUMBER		1		//Number
#define TOKEN_STRING		2		//string

typedef struct  
{
	uint8	byType;		//类别，1-number，2-string
	union{
		char	szToken[MQTT_TOKEN_LEN];
		double	dToken;
	};
}TToken;

typedef struct _TFIDRefer{
	uint8  id;
	char   name[24]; /* 必须保证大于规范中定义的最大长度 */
}TFIDRefer;

BOOL cJson_get_time(char* time_buff,TTime *pTime);
BOOL cJson_get_ip(char* buff,uint32 *pIpAddr);
void cJson_get_token(cJSON *pItem, TToken *pToken);
uint16 cJson_get_Numtoken(cJSON *pItem);
BOOL cJson_make_head(cJSON *pRoot, TToken *pToken,BOOL IsDefaultNum);
BOOL cJson_make_head_csg(cJSON *pRoot, TToken *pToken,BOOL IsDefaultNum);
BOOL getKeyofSlash(char *ptopic,uint8 byNo,char *pKey);
void switch_channel(char *str,uint32 len,uint16 *channel,BOOL b12);
#endif



