///////////////////////////////////////////////////////////////
//	文 件 名 :Release.c
//	文件功能 :698( 释放应用连接 )
//	作    者 : 蒋剑跃
//	创建时间 : 2017年6月16日
//	项目名称 ：DF62XX
//	操作系统 : 
//	备    注 :
//	历史记录： : 
///////////////////////////////////////////////////////////////
#include "Flat_MZH.h"
#include "gdw698base.h"
#include "gy.h"
#include "../SGDW698/SGDW698.h"
#include "Release.h"
///////////////////////////////////////////////////////////////
//	函 数 名 : get_Apdu_RELEASE_request_len
//	函数功能 : 获得APDU的总长度
//	处理过程 : 
//	备    注 : 
//	作    者 : 蒋剑跃
//	时    间 : 2017年6月16日
//	返 回 值 : uint16
//	参数说明 : uint8 *pAPDU
///////////////////////////////////////////////////////////////
uint16 get_Apdu_RELEASE_request_len(uint8 *pAPDU)
{
	return 1;
}

void rx_rq_Release(TRxAPDU *pRxApdu)
{
uint8 TxAPDU[10],byLen=0;	
uint8 byCtrl=(uint8)(CTRL_DIR | PRM | 3);
uint8 *pAPDU=(uint8*)pRxApdu->hMem;

	TxAPDU[byLen++]	= RELEASE_Response;
	TxAPDU[byLen++]	= (uint8)(pAPDU[1]&0xBF);
	TxAPDU[byLen++]	= 0;//follow
	TxAPDU[byLen++]	= 0;//时间标签
	MakeServerFrame(byCtrl,0,TxAPDU,byLen);
}

void tx_rq_Release_Notification(void)
{//超时释放连接
TSGDW698 *p=(TSGDW698*)GethGy();
uint8 APDU[50],byLen=0;	
TTime Time;
uint8 byCtrl=(uint8)(CTRL_DIR | 3);

	APDU[byLen++]	= RELEASE_Notification;
	APDU[byLen++]	= 0;
	GetTime(&Time);
	{
		DATETIME_S tmpTime;
		DATETIME_S_Time(&tmpTime,&p->AppConnectTime,TD21);
		byLen	+= gdw698buf_DATETIME_S(&APDU[byLen],&tmpTime,TD21);
		DATETIME_S_Time(&tmpTime,&Time,TD21);
		byLen	+= gdw698buf_DATETIME_S(&APDU[byLen],&tmpTime,TD21);
	}
	MakeServerFrame(byCtrl,0,APDU,byLen);
}


