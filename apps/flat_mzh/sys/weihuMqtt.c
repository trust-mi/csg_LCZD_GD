///////////////////////////////////////////////////////////////
//	文 件 名 :weihuMqtt.c
//	文件功能 : 进程间的维护通讯
//	作    者 : 吴阳
//	创建时间 : 2023年3月29日
//	项目名称 ：
//	操作系统 : 
//	备    注 :	目前支持0xFFFF0010(保存TRACE)、0xFFFF0011(读取trace信息)、0xFFFF0012（开启watch）
//					、0xFFFF0013(取消watch)、0xFFFF0014(读取watch信息)
//	历史记录： : 
///////////////////////////////////////////////////////////////

#include "__def.h"
#include "usrtime.h"
#include "usrfunc.h"
#include "usrdos.h"
#include "usros.h"
#include "usrmqtt.h"
#include <stdio.h>
#include "Flat_MZH.h"
#include "userdb.h"

#define TIMER_LOOP	10
#define WEIHU_BUF_SIZE	1024
#define WEIHU_NAME		"WsdWeihu"

typedef struct _TpWeihuMqttCtrl{
	uint32 dwFlag;
	char szUserApp[MAX_LEN_APP_NAME+2];
	char szSourceApp[MAX_LEN_APP_NAME+2];
	uint8	byUserNum;
	uint32	dwInitFlag;		//初始化标识
}TpWeihuMqttCtrl;

static uint8*	_pWeihuBuf = NULL;	//用于维护回复前的缓存信息
static TMsgResult*	_pWeihuMqtt_Rx = NULL;		//接收的MQTT消息信息
static TpWeihuMqttCtrl*	_pWeihuMqttCtrl = NULL;	//接收的MQTT消息报文头
static HPARA	_PV_weihuMqtt_sub  = NULL;
static FV_HDHD	_fWeihuMqttMsgDeal = NULL;
static uint16	_wMsgNo=0;

extern BOOL Weihu_SetAppName(char* szAppName);

static uint32 _send_weihuMqtt(uint8 byPriory, uint32 dwMsgFlag, char *szSAppName,char *szDAppName,uint32 msgTag, void* msgPayload, uint32 msgLength)
{
uint8 *msgBuf=MemAlloc(MAX_LEN_PAYLOAD);
char topic[128]={0};
uint16 wOffset=5;
uint32 len;

	ASSERT1_HANDLE(msgBuf, FALSE);
	msgBuf[0]	= byPriory;
	set_double_long_unsigned_Bin(msgBuf + 1, dwMsgFlag);
#if(SCU_2022 == NO)
	msgBuf[wOffset++]	= 'M';
	msgBuf[wOffset++]	= '-';
#endif
	len	= strlen(szSAppName);
	if(len > MAX_LEN_APP_NAME)
		len	= MAX_LEN_APP_NAME;
	memcpy(&msgBuf[wOffset],szSAppName,len);
	wOffset	+= (uint16)len;
	msgBuf[wOffset++]	= 0;
#if(SCU_2022 == NO)
	msgBuf[wOffset++]	= 'M';
	msgBuf[wOffset++]	= '-';
#endif
	len	= strlen(szDAppName);
	if(len > MAX_LEN_APP_NAME)
		len	= MAX_LEN_APP_NAME;
	memcpy(&msgBuf[wOffset],szDAppName,len);
	wOffset	+= (uint16)len;
	msgBuf[wOffset++]	= 0;

	wOffset	+= (uint16)set_double_long_unsigned_Bin(&msgBuf[wOffset], msgTag);
	wOffset	+= (uint16)set_data_buffer(&msgBuf[wOffset], msgPayload, msgLength);
#if(SCU_2022)
	sprintf(topic, "%s/%s/A-XDR", WEIHU_NAME, szDAppName);
#else
	sprintf(topic,"M-%s/M-%s", WEIHU_NAME,szDAppName);
#endif

	mqtt_Publish(topic, msgBuf, wOffset);
	MemFree(msgBuf);
	return dwMsgFlag;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : res_weihuMQTT
//	函数功能 : 用于回复MQTT消息
//	处理过程 : 
//	备    注 : 
//	作    者 : 吴阳
//	时    间 : 2022年7月6日
//	返 回 值 : BOOL
//	参数说明 : uint32 dwMsgID,
//				 uint8* resData,
//				 uint16 wDataLen
///////////////////////////////////////////////////////////////
BOOL res_weihuMQTT(uint32 dwMsgID, uint8* resData, uint16 wDataLen)
{
BOOL bRc=FALSE;
	
	if(0 == strlen(_pWeihuMqttCtrl->szUserApp) || 0 == strlen(_pWeihuMqttCtrl->szSourceApp))
		return bRc;
	
	_send_weihuMqtt(0, _pWeihuMqttCtrl->dwFlag, _pWeihuMqttCtrl->szUserApp, _pWeihuMqttCtrl->szSourceApp, dwMsgID, resData, wDataLen);
	
	return TRUE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _WeihuDefaultDeal
//	函数功能 : 默认的MQTT请求消息的处理函数
//	处理过程 : 
//	备    注 : 
//	作    者 : 吴阳
//	时    间 : 2023年3月29日
//	返 回 值 : void
//	参数说明 : HPARA hTopic,
//				uint32 dwTag,
//				uint8 *pBuf
///////////////////////////////////////////////////////////////
static void _weihuDefaultDeal(HPARA hTopic,uint32 dwTag,uint8 *pBuf, uint32 dwLen)
{
uint8 buffer[8] = { 0 };
uint16 index = 0;

	if(HIWORD(dwTag) != 0xFFFF)
		goto RETCODE;

	switch(LOWORD(dwTag))
	{
	case 0x0010://保存trace日志
		SaveTraceFile();

		_pWeihuBuf[0] = 0x01;
		res_weihuMQTT(dwTag, _pWeihuBuf, 1);
		return;
	case 0x0011:	//读取trace信息
		if(dwLen < 4)
			break;
		{
			uint32 dwIndex = 0;
			get_double_long_unsigned_buffer(pBuf, &dwIndex);
			//读取trace信息
			dwIndex = ReadLogInfo(dwIndex, _pWeihuBuf);
			res_weihuMQTT(dwTag, _pWeihuBuf, (uint16)dwIndex);
		}
		return;
	case 0x0012:	//开始watch端口
		if(dwLen < 6)
			break;
		{
			uint8 i = 0, count = 0;
			uint32 dwOffset = 0, dwPort = 0;
			uint8 byFlag = pBuf[dwOffset++];
			count = pBuf[dwOffset++];

			if((byFlag < 1) || (byFlag > 4))
				break;
			else if((4 != byFlag) &&(1 != count))
				break;

			if((dwOffset + 4 * count) > dwLen)
				break;
			for(i = 0; i < count; i++)
			{
				dwOffset += get_double_long_unsigned_buffer(pBuf + dwOffset, &dwPort);
				SetWatch(dwPort, byFlag);
			}
			_pWeihuBuf[0] = 0x01;
			res_weihuMQTT(dwTag, _pWeihuBuf, 1);
		}
		return;
	case 0x0013:	//取消监视
		CancelWatch();
		_pWeihuBuf[0] = 0x01;
		res_weihuMQTT(dwTag, _pWeihuBuf, 1);
		return;
	case 0x0014:	//读取watch信息
		if(dwLen < 2)
			break;
		{
			uint16 wLen = 0;
			get_long_unsigned_buffer(pBuf, &wLen);	//一次允许读取的最大长度
			if(0 == wLen)
				break;
			//读取watch信息
			wLen = (uint16)ReadWatch(_pWeihuBuf,wLen);
			res_weihuMQTT(dwTag, _pWeihuBuf, wLen);
		}
		return;	
	case 0x0015:	//读取终端时钟
		{
			TTime tTime;
			GetTime(&tTime);
			_pWeihuBuf[0] = HIBYTE(tTime.wYear);
			_pWeihuBuf[1] = LOBYTE(tTime.wYear);
			_pWeihuBuf[2] = tTime.Mon;
			_pWeihuBuf[3] = tTime.Day;
			_pWeihuBuf[4] = tTime.Hour;
			_pWeihuBuf[5] = tTime.Min;
			_pWeihuBuf[6] = tTime.Sec;
			_pWeihuBuf[7] = HIBYTE(tTime.wMSec);
			_pWeihuBuf[8] = LOBYTE(tTime.wMSec);
			res_weihuMQTT(dwTag, _pWeihuBuf, 10);
		}
		return;
	}

RETCODE:
	//IOP不支持时，返回0x00000014
	index += set_double_long_unsigned_buffer(buffer, dwTag);
	index += set_long_unsigned_buffer(buffer + index, 0xFFFF);
	res_weihuMQTT(0x00000014, buffer, index);
}

static void _weihuMQTT_CallBack(char *topic, void *payload, uint32 payloadlen)
{/** @brief WEIHU回调函数	*/
uint32 dwLen;
uint32 dwTag,dwFlag;
uint8* pBuf = (uint8*)payload;
uint8* pStart = (uint8*)payload;
uint8 byPrio=pBuf[0];
uint32 strLen = 0;

	if(payloadlen < 5)
		return;
	dwFlag	= MDW(pBuf[4],pBuf[3],pBuf[2],pBuf[1]);
	pBuf += 5;
#if(SCU_2022 == NO)
	//跳过"M-"
	pBuf += 2;
#endif
	if((uint32)(pBuf - pStart) > payloadlen)
		return;
	strLen = strlen((char*)pBuf);
	if(strLen < 1 || strLen > MAX_LEN_APP_NAME)
		return;
	if((strLen + (uint32)(pBuf - pStart) + 7) > payloadlen)
		return;

	_pWeihuMqttCtrl->dwFlag = dwFlag;
	//发送方app name
	strncpy(_pWeihuMqttCtrl->szSourceApp, (char*)pBuf, strLen);
	_pWeihuMqttCtrl->szSourceApp[strLen] = 0x00;
	pBuf += strLen + 1;
	pBuf += strlen((char*)pBuf)+1;
	if((uint32)(pBuf - pStart) > payloadlen)
		return;
	//msg tag
	pBuf += get_double_long_unsigned_Bin(pBuf, &dwTag);
	//msg length
	pBuf += get_length_buffer(pBuf, &dwLen);
	if((uint32)(pBuf - pStart + dwLen) > payloadlen)
		return;

	//接收消息处理
	if(byPrio & BIT0)
	{//查询请求
		if(_fWeihuMqttMsgDeal)
			_fWeihuMqttMsgDeal(topic, dwTag, pBuf, dwLen);
		else
			_weihuDefaultDeal(topic, dwTag, pBuf, dwLen);
	}
	else if(_pWeihuMqtt_Rx->byRxValid == 0)
	{
		if(_pWeihuMqtt_Rx->dwMsgFlag == dwFlag)
		{
			if(_pWeihuMqtt_Rx->dwTag == dwTag)
			{
				if(dwLen > sizeof(_pWeihuMqtt_Rx->byData))
				{
					Trace("!!!weihuManager Buf config Need Adjust[%x]!!!",dwTag);
					dwLen = sizeof(_pWeihuMqtt_Rx->byData);
				}
				memcpy(_pWeihuMqtt_Rx->byData, pBuf, dwLen);
				_pWeihuMqtt_Rx->dwLength		= dwLen;
				_pWeihuMqtt_Rx->byRxValid	= 1;
			}
			else if((dwTag == 0x14)&&(dwLen == 6))
			{//错误信息
				memcpy(_pWeihuMqtt_Rx->byData, &pBuf[4], 2);
				_pWeihuMqtt_Rx->dwLength		= 2;
				_pWeihuMqtt_Rx->byRxValid	= 2;
			}
		}
	}
}

BOOL req_WeihuMsg(char *szAppName,uint32 dwMsgID,uint8 *reqData,uint16 wDataLen,uint32 dwMaxDelay,uint8 *pReponseData,uint16 *pwLen)
{
BOOL bRc=FALSE;
	
	os_SEM_P(_PV_weihuMqtt_sub);
	_pWeihuMqtt_Rx->byRxValid	= 0;
	_pWeihuMqtt_Rx->dwTag		= dwMsgID;
	_pWeihuMqtt_Rx->dwMsgFlag	= MDW2(0x0001, _wMsgNo);
	_send_weihuMqtt(1, _pWeihuMqtt_Rx->dwMsgFlag, _pWeihuMqttCtrl->szUserApp, szAppName, dwMsgID, reqData, wDataLen);
	_wMsgNo++;
	while (dwMaxDelay>TIMER_LOOP)
	{
		if(_pWeihuMqtt_Rx->byRxValid == 1)
		{
			if((NULL == pReponseData) || (NULL == pwLen) || (0 == *pwLen))
			{
				os_SEM_V(_PV_weihuMqtt_sub);
				return TRUE;
			}
			else if((*pwLen) < (uint16)_pWeihuMqtt_Rx->dwLength)
			{
				Trace("Rx sysManager Tag%x Buf Need Adjust[%d]_[%d]!!!",dwMsgID,(*pwLen),_pWeihuMqtt_Rx->dwLength);
			}
			else
				(*pwLen) = (uint16)_pWeihuMqtt_Rx->dwLength;
			memcpy(pReponseData,_pWeihuMqtt_Rx->byData,(*pwLen));
			bRc	= TRUE;
			break;
		}
		
		else if(_pWeihuMqtt_Rx->byRxValid == 2)
		{//命令发送错误
			Trace("req_WeihuMsg format error[0x%04x]!!!",dwMsgID);
			break;
		}
		os_Sleep(TIMER_LOOP);
		dwMaxDelay -= TIMER_LOOP;
	}
	if(!bRc)
		*pwLen	= 0;
	os_SEM_V(_PV_weihuMqtt_sub);
	return bRc;
}


///////////////////////////////////////////////////////////////
//	函 数 名 : weihuOperateLog
//	函数功能 : 请求是否打开日志
//	处理过程 : 
//	备    注 : 
//	作    者 : 吴阳
//	时    间 : 2023年3月29日
//	返 回 值 : BOOL
//	参数说明 : char* szAppName,
//
//	MQTT规约:	req = NULL	
//				res = BOOL
///////////////////////////////////////////////////////////////
BOOL weihuSaveTraceLog(char* szAppName)
{
BOOL bRc = FALSE;
uint8 buffer[2] = { 0 };
uint16 wLen = sizeof(buffer);

	if((NULL == szAppName) || (0 == strlen(szAppName)))
	{
		Trace("Operate log saved or cancel failed: app name error");
		return FALSE;
	}

	if(req_WeihuMsg(szAppName, 0xFFFF0010, NULL, 0, 10000, buffer, &wLen))
	{
		if(1 <= wLen)
		{
			bRc = (buffer[0] > 0) ? TRUE : FALSE;
		}
	}

	return bRc;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : weihuReadTrace
//	函数功能 : 
//	处理过程 : 
//	备    注 : 
//	作    者 : 吴阳
//	时    间 : 2023年3月29日
//	返 回 值 : BOOL
//	参数说明 : char* szAppName,
//				 uint32 dwTraceIndex,
//				 uint8* pTrace,	得到的trace信息
//				 uint16* pwLen	送入pTrace的最大长度，并返回trace信息的实际长度	
//
//	MQTT规约:	req = double_long_unsigned	索引
//				res = octet_string			Trace信息
///////////////////////////////////////////////////////////////
BOOL weihuReadTrace(char* szAppName, uint32 dwTraceIndex, uint8* pTrace, uint16* pwLen)
{
BOOL bRc = FALSE;
uint8 buffer[4];

	if((NULL == pTrace) || (NULL == pwLen))
	{
		Trace("Weihu read trace failed:trace buffer is null");
		return FALSE;
	}
	if(0 == *pwLen)
	{
		Trace("Weihu read trace failed: trace buffer length is 0");
		return FALSE;
	}

	set_double_long_unsigned_buffer(buffer, dwTraceIndex);
	if(req_WeihuMsg(szAppName, 0xFFFF0011, buffer, 4, 10000, pTrace, pwLen))
	{
		if(*pwLen > 0)
			bRc = TRUE;
	}
	else
	{
		*pwLen = 0;
	}

	return bRc;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : weihuOpenWatch
//	函数功能 : 
//	处理过程 : 
//	备    注 : 
//	作    者 : 吴阳
//	时    间 : 2023年3月30日
//	返 回 值 : BOOL
//	参数说明 : char* szAppName,
//				 uint32* pPort,
//				 uint16 wCount,
//				 uint8 byFlag	监视标志位，1为接收，2为发送，3为接收和发送，4为监视多个端口
//
//	MQTT规约:	req =	{
//							unsigned flag,		监视标志
//							SEQUENCE OF double-long-unsigned,	监视端口
//						}
//				res = BOOL
///////////////////////////////////////////////////////////////
BOOL weihuOpenWatch(char* szAppName, uint32* pPort, uint8 count, uint8 byFlag)
{
uint8* pBuf = NULL;
uint16 wLen = 0;
uint8 i = 0;
uint16 wOffset = 0;
BOOL bRc = FALSE;

	if((NULL == szAppName) || (0 == strlen(szAppName)))
		return FALSE;
	if((NULL == pPort) || (0 == count) || (count > 100))
		return FALSE;

	if((byFlag < 1) || (byFlag > 4))
	{
		Trace("Weihu open watch failed:error watch flag[%d]", byFlag);
		return FALSE;
	}
	if((byFlag != 4) &&(count != 1))
	{
		Trace("Weihu open watch failed:watch flag[%d], watch count[%d]", byFlag, count);
		return FALSE;
	}
	
	pBuf = MemAlloc(512);
	wLen = 512;

	pBuf[wOffset++] = byFlag;
	pBuf[wOffset++] = count;
	for(i = 0; i < count; i++)
	{
		wOffset += (uint16)set_double_long_unsigned_buffer(pBuf + wOffset, pPort[i]);
	}

	if(req_WeihuMsg(szAppName, 0xFFFF0012, pBuf, wOffset, 10000, pBuf, &wLen))
	{
		if((1 == wLen) && (pBuf[0] >0))
			bRc = TRUE;
	}

	MemFree(pBuf);
	return bRc;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : weihuCloseWatch
//	函数功能 : 取消监视
//	处理过程 : 
//	备    注 : 
//	作    者 : 吴阳
//	时    间 : 2023年3月30日
//	返 回 值 : BOOL
//	参数说明 : char* szAppName
//
//	MQTT规约:	req = NULL
//				res = BOOL			
///////////////////////////////////////////////////////////////
BOOL weihuCloseWatch(char* szAppName)
{
uint8 ch = 0;
uint16 wLen = sizeof(ch);

	if((NULL == szAppName) || (0 == strlen(szAppName)))
		return FALSE;

	if(req_WeihuMsg(szAppName, 0xFFFF0013, NULL, 0, 10000, &ch, &wLen))
	{
		if((1 == wLen) && (ch > 0))
			return TRUE;
	}

	return FALSE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : weihuReadWatch
//	函数功能 : 
//	处理过程 : 
//	备    注 : 
//	作    者 : 吴阳
//	时    间 : 2023年3月29日
//	返 回 值 : BOOL
//	参数说明 : char* szAppName,
//				 uint8* pWatch,
//				 uint16* pwLen
//
//	MQTT规约:	req = long_unsinged			读取watch信息的最大长度
//				res = octet_string			watch信息
///////////////////////////////////////////////////////////////
BOOL weihuReadWatch(char* szAppName, uint8* pWatch, uint16* pwLen)
{
BOOL bRc = FALSE;
uint8 buffer[2] = { 0 };

	if((NULL == pWatch) || (NULL == pwLen))
	{
		Trace("Weihu read watch failed: watch buffer is null");
		return FALSE;
	}
	if(0 == *pwLen)
	{
		Trace("Weihu read watch failed: watch buffer length is 0");
		return FALSE;
	}

	set_long_unsigned_buffer(buffer, *pwLen);
	if(req_WeihuMsg(szAppName, 0xFFFF0014, buffer, 2, 10000, pWatch, pwLen))
	{
		if(*pwLen > 0)
			bRc = TRUE;
	}
	else
	{
		*pwLen = 0;
	}

	return bRc;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : weihuReadClock
//	函数功能 : 
//	处理过程 : 
//	备    注 : 
//	作    者 : 吴阳
//	时    间 : 2023年5月8日
//	返 回 值 : BOOL
//	参数说明 : char* szAppName,
//				 TTime* pTime
//
//	MQTT规约:	req = NULL			
//				res = {
//							uint16		年
//							uint8		月
//							uint8		日
//							uint8		时
//							uint8		分
//							uint8		秒
//							uint16		毫秒
//					   }
///////////////////////////////////////////////////////////////
BOOL weihuReadClock(char* szAppName, TTime* pTime)
{
TTime tTime = { 0 };
uint8 buffer[10] = { 0 };
uint16 wLen = (uint16)sizeof(buffer);
BOOL bRc = FALSE;

	if(req_WeihuMsg(szAppName, 0xFFFF0015, NULL, 0, 10000, buffer, &wLen))
	{
		if(wLen >= 9)
		{
			bRc = TRUE;

			tTime.wYear = MW(buffer[0], buffer[1]);
			tTime.Mon = buffer[2];
			tTime.Day = buffer[3];
			tTime.Hour = buffer[4];
			tTime.Min = buffer[5];
			tTime.Sec = buffer[6];
			tTime.wMSec = MW(buffer[7], buffer[8]);

			if(NULL != pTime)
				memcpy(pTime, &tTime, sizeof(TTime));
		}
	}
	return bRc;
}


///////////////////////////////////////////////////////////////
//	函 数 名 : weihuMQTT_Init
//	函数功能 : 
//	处理过程 : 
//	备    注 : 维护的IID为0xFFFF
//	作    者 : 吴阳
//	时    间 : 2022年7月6日
//	返 回 值 : void
//	参数说明 : char *szAppName,
//				FV_HDD fMsgDeal
///////////////////////////////////////////////////////////////
void weihuMQTT_Init(char *szAppName,FV_HDHD fMsgDeal)
{
char topic[130];
size_t len=strlen(szAppName);

	_pWeihuBuf = MemAlloc(WEIHU_BUF_SIZE);
	_pWeihuMqtt_Rx = MemAlloc(sizeof(TMsgResult));
	_pWeihuMqttCtrl = MemAlloc(sizeof(TpWeihuMqttCtrl));
	memset(_pWeihuBuf, 0, WEIHU_BUF_SIZE);
	memset(_pWeihuMqtt_Rx, 0, sizeof(TMsgResult));
	memset(_pWeihuMqttCtrl, 0, sizeof(TpWeihuMqttCtrl));
	_PV_weihuMqtt_sub = os_SEMInit();

	if(len > MAX_LEN_APP_NAME)
		len = MAX_LEN_APP_NAME;
	memcpy(_pWeihuMqttCtrl->szUserApp,szAppName,len);
	if(NULL != fMsgDeal)
		_fWeihuMqttMsgDeal	= fMsgDeal;

	Weihu_SetAppName(szAppName);
	//MQTT维护发送方名称暂定WsdWeihu
	sprintf(topic,"M-%s/M-%s", WEIHU_NAME, szAppName);
	mqttSubscribe(topic,(FV_HHD)_weihuMQTT_CallBack,0xFFFFFFFF);
}