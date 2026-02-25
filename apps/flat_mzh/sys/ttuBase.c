#include "ttuBase.h"
#include "usrfunc.h"
static uint32 dwToken = 0;

BOOL cJson_get_time(char* time_buff,TTime *pTime)
{
char szTmp[10];
int data[7]={0},i,j,offset=0;

	/*  "timestamp" : "2020-6-6T21:12:56.980+0800",*/
    //"timestamp":	"2020-09-15 14:46:32",
	for(i=0;i<7;i++)	
	{
		memset(szTmp,0,sizeof(szTmp));
		for(j=0;j<9;j++)
		{
			if((time_buff[offset] > '9')||(time_buff[offset] < '0'))
				break;
			szTmp[j]	= time_buff[offset++];
		}		
		data[i]	= atoi(szTmp);

		if (time_buff[offset] == '\0')
			break;
		offset++;
	}	
	pTime->wYear= (uint16)data[0];
	pTime->Mon	= (uint8)data[1];	
	pTime->Day	= (uint8)data[2];		
	pTime->Hour = (uint8)data[3];		
	pTime->Min	= (uint8)data[4];			
	pTime->Sec	= (uint8)data[5];				
	pTime->wMSec= (uint16)data[6];	
	return TRUE;
}

BOOL cJson_get_ip(char* buff,uint32 *pIpAddr)
{
	uint8 i;
	uint8 j;
	uint8 offset;
	uint32 dwIp;
	char szTmp[3];

	dwIp = 0;
	offset = 0;
	for(i=0;i<4;i++)	
	{
		memset(szTmp,0,sizeof(szTmp));
		for(j=0;j<sizeof(szTmp);j++)
		{
			if((buff[offset] > '9')||(buff[offset] < '0'))
				break;
			szTmp[j]	= buff[offset ++];
		}
		dwIp |= atoi(szTmp);
		if (i < 3)
			dwIp <<= 8;
		if (buff[offset] == '\0')
			break;
		offset ++;	
	}
	*pIpAddr = dwIp;
	return TRUE;
}

void cJson_get_token(cJSON *pItem, TToken *pToken)
{
	if(NULL == pToken)
		return;
	if(NULL == pItem)
	{
		memset(pToken,0,sizeof(TToken));
		return;
	}
	if (cJSON_IsString(pItem))
	{
		pToken->byType = TOKEN_STRING;
		memcpy(pToken->szToken, pItem->valuestring, min(strlen(pItem->valuestring), MQTT_TOKEN_LEN));
	}
	else
	{
		pToken->byType = TOKEN_NUMBER;
		pToken->dToken = pItem->valuedouble;
	}
}

uint16 cJson_get_Numtoken(cJSON *pItem)
{
	uint16 wToken = 0;
	
	if (cJSON_IsNumber(pItem))
		wToken = (uint16)(pItem->valueint);
	else if (cJSON_IsString(pItem))
		wToken = (uint16)atoi(pItem->valuestring);
	return wToken;
}
static BOOL _cJson_make_token(cJSON *pRoot, TToken *pToken,BOOL IsDefaultNum)
{
	TToken tToken;
	BOOL bMake=TRUE;
	
	memset(&tToken,0,sizeof(TToken));
	if(pToken)
	{
		if(pToken->byType!=TOKEN_NULL)
			bMake = FALSE;
	}
   	if (bMake)
	{
		if(IsDefaultNum)
		{
			tToken.byType = TOKEN_NUMBER;
			tToken.dToken = dwToken;
		}
		else
		{
			tToken.byType = TOKEN_STRING;
			snprintf(tToken.szToken,MQTT_TOKEN_LEN,"%d",dwToken);
		}
		dwToken++;
	}	
	else
	{
		memcpy(&tToken,pToken,sizeof(TToken));
	}
	if(tToken.byType == TOKEN_NUMBER)
		cJSON_AddNumberToObject(pRoot, "token", tToken.dToken);
	else
		cJSON_AddStringToObject(pRoot,"token",tToken.szToken);
	return TRUE;
}

static void _cJson_make_time(cJSON *pRoot, char *name)
{
	char szTmp[50];
	TTime Time;
	
	GetTime(&Time);
	snprintf(szTmp,sizeof(szTmp),"%04d-%02d-%02dT%02d:%02d:%02d.%03d+0800",
		Time.wYear, Time.Mon, Time.Day, Time.Hour, Time.Min, Time.Sec,Time.wMSec);
	cJSON_AddStringToObject(pRoot, name, szTmp);
	return ;
}

BOOL cJson_make_head(cJSON *pRoot, TToken *pToken,BOOL IsDefaultNum)
{
	if(!_cJson_make_token(pRoot,pToken,IsDefaultNum))
		return FALSE;
	_cJson_make_time(pRoot,"timestamp");
	return TRUE;
}

BOOL cJson_make_head_csg(cJSON *pRoot, TToken *pToken,BOOL IsDefaultNum)
{
	if(!_cJson_make_token(pRoot,pToken,IsDefaultNum))
		return FALSE;
	_cJson_make_time(pRoot,"time");
	return TRUE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : getKeyofSlash
//	函数功能 : 获得第byNo斜杆后的关键字(在下一个'/'或'\0'结束)
//	处理过程 : 
//	备    注 : 
//	作    者 : 蒋剑跃
//	时    间 : 2021年3月26日
//	返 回 值 : BOOL
//	参数说明 : uint8 byNo,
//				char *pKey
///////////////////////////////////////////////////////////////
BOOL getKeyofSlash(char *ptopic,uint8 byNo,char *pKey)
{
int len=(int)strlen(ptopic);
int i,j;
uint8 byOffset=0;
	
	for(i=0;i<len;i++)
	{
		if(byOffset == byNo)
		{
			for(j=i+1;(j<len)&&((ptopic[j] != '/'));j++)
			{
				pKey[j-i-1]		= ptopic[j];
			}
			return TRUE;
		}
		if(ptopic[i] == '/')
			byOffset++;
	}
	return FALSE;
}

void switch_channel(char *str,uint32 len,uint16 *channel,BOOL b12)
{
	uint8 type,no;
	
	if(b12)
	{
		no = atoi(&str[1]);
		*channel = MW(str[0],no);
	}
	else
	{
		type = HIBYTE(*channel);
		no = LOBYTE(*channel);
		snprintf(str,len,"%c%02d",type,no);
	}
}


