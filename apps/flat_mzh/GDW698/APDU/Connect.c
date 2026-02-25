///////////////////////////////////////////////////////////////
//	文 件 名 :connect.c
//	文件功能 :698( 应用连接 )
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
FV_H	fGetVer=NULL;

///////////////////////////////////////////////////////////////
//	函 数 名 : get_Apdu_CONNECT_request_len
//	函数功能 : 获得APDU的总长度
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2017年6月16日
//	返 回 值 : uint32
//	参数说明 : uint8 *pAPDU
///////////////////////////////////////////////////////////////
uint32 get_Apdu_CONNECT_request_len(uint8 *pAPDU)
{
uint32 dwRc=0;
uint8 choice;

	dwRc	++;//PIID
	dwRc	+= objGetDataLen(dt_long_unsigned,&pAPDU[dwRc],MAX_NUM_NEST);
	dwRc	+= 8;	//协议一致性
	dwRc	+= 16;	//功能一致性
	dwRc	+= objGetDataLen(dt_long_unsigned,&pAPDU[dwRc],MAX_NUM_NEST);
	dwRc	+= objGetDataLen(dt_long_unsigned,&pAPDU[dwRc],MAX_NUM_NEST);
	dwRc	+= objGetDataLen(dt_unsigned,&pAPDU[dwRc],MAX_NUM_NEST);
	dwRc	+= objGetDataLen(dt_long_unsigned,&pAPDU[dwRc],MAX_NUM_NEST);
	dwRc	+= objGetDataLen(dt_double_long_unsigned,&pAPDU[dwRc],MAX_NUM_NEST);
	//认证请求对象
	choice	= pAPDU[dwRc++];
	switch(choice)
	{
	default:
	case	0:
		break;
	case	1: //一般密码
		dwRc	+= objGetDataLen(dt_visible_string,&pAPDU[dwRc],MAX_NUM_NEST);
		break;
	case	2:	//电表用  密文1 octet-string+  客户机签名1  octet-string
	case	3:	//终端用 密文2        octet-string+  客户机签名2  octet-string
		dwRc	+= objGetDataLen(dt_octet_str,&pAPDU[dwRc],MAX_NUM_NEST);
		dwRc	+= objGetDataLen(dt_octet_str,&pAPDU[dwRc],MAX_NUM_NEST);
		break;
	}
	return dwRc;
}

void rx_rq_Connect(TRxAPDU *pRxApdu)
{
TSGDW698 *p=(TSGDW698*)GethGy();
TCommIO *pTx=GetTx();
TCommIO *pRx=GetRx();
uint8 *pAPDU=(uint8*)pRxApdu->hMem;
uint32 dwRc=0,tx_data_len=0,dwDataLen,tmp,tmp2,i;
uint8 *pTxBuf=gdw698_malloc(4096);
uint8 piid,choice;
uint32 dwTimeOut;
uint16 wTmp;
TVer ver={0};

	if(NULL == pTxBuf)
		return;
	if(NULL == p)
	{
		gdw698_free(pTxBuf);
		return;
	}
	dwRc++;
	piid	= pAPDU[dwRc++];//PIID
	dwRc	+= objGetDataLen(dt_long_unsigned,&pAPDU[dwRc],MAX_NUM_NEST);
	dwRc	+= 8;	//协议一致性
	dwRc	+= 16;	//功能一致性
	dwRc	+= objGetDataLen(dt_long_unsigned,&pAPDU[dwRc],MAX_NUM_NEST);
	dwRc	+= objGetDataLen(dt_long_unsigned,&pAPDU[dwRc],MAX_NUM_NEST);
	dwRc	+= objGetDataLen(dt_unsigned,&pAPDU[dwRc],MAX_NUM_NEST);
	dwRc	+= objGetDataLen(dt_long_unsigned,&pAPDU[dwRc],MAX_NUM_NEST);
	dwRc	+= gdw698Buf_double_long_unsigned(&pAPDU[dwRc],&dwTimeOut,TD12);

	pTxBuf[tx_data_len++]	= CONNECT_Response;
	pTxBuf[tx_data_len++]	= (uint8)(piid&0xBF);
	if(fGetVer)
		fGetVer(&ver);
	strncpy((char*)&pTxBuf[tx_data_len],ver.Factory,4);
	tx_data_len	+= 4;
	strncpy((char*)&pTxBuf[tx_data_len],ver.proVer,4);
	tx_data_len	+= 4;
	//软件版本日期
	DF_sprintf((char*)&pTxBuf[tx_data_len],"%02d%02d%02d",ver.proTime.wYear%100,ver.proTime.Mon%100,ver.proTime.Day%100);
	tx_data_len	+= 6;
	strncpy((char*)&pTxBuf[tx_data_len],ver.hwVer,4);
	tx_data_len	+= 4;
	//硬件版本日期
	DF_sprintf((char*)&pTxBuf[tx_data_len],"%02d%02d%02d",ver.hwTime.wYear%100,ver.hwTime.Mon%100,ver.hwTime.Day%100);	
	tx_data_len	+= 6;
	strncpy((char*)&pTxBuf[tx_data_len],ver.Name,8);
	tx_data_len	+= 8;
	//服务器商定的应用层协议版本号  ComBCD4
	wTmp	= 0x115;
	tx_data_len	+= gdw698buf_WORD(&pTxBuf[tx_data_len],&wTmp,TD21);
	//商定的协议一致性块        ProtocolConformance，
	//商定的功能一致性块        FunctionConformance，
	memset(&pTxBuf[tx_data_len],0xFF,(16+8));
	tx_data_len	+= 24;
	//服务器发送帧最大尺寸      long-unsigned，
	//服务器接收帧最大尺寸      long-unsigned，
	if(pTx->BufSize > 0x8000)
		wTmp	= 0x8000;
	else
		wTmp	= (uint16)pTx->BufSize;//.//.MAX_TXDFM_SIZE;
	tx_data_len	+= gdw698buf_WORD(&pTxBuf[tx_data_len],&wTmp,TD21);
	if(pRx->BufSize > 0x3FFF)
	{
		wTmp	= BIT14;
		wTmp	|= (uint16)(pRx->BufSize/1024);
	}	
	else
		wTmp	= (uint16)pRx->BufSize;	
	tx_data_len	+= gdw698buf_WORD(&pTxBuf[tx_data_len],&wTmp,TD21);
	//服务器接收帧最大窗口尺寸  unsigned，
	pTxBuf[tx_data_len++]	= 6;
	//服务器最大可处理APDU尺寸 long-unsigned，	
	if(pRx->BufSize >= 0x3FFF)
	{
		wTmp	= BIT14;
		wTmp	|= (uint16)(pRx->BufSize/1024);
	}	
	else
		wTmp	= (uint16)pRx->BufSize;
	tx_data_len	+= gdw698buf_WORD(&pTxBuf[tx_data_len],&wTmp,TD21);
	tx_data_len	+= gdw698Buf_double_long_unsigned(&pTxBuf[tx_data_len],&dwTimeOut,TD21);
	choice	= pAPDU[dwRc++];
	//认证请求对象
	if(3 == choice)
	{
		dwRc	+= gdw698Buf_Num(&pAPDU[dwRc],&dwDataLen,TD12);
		tmp	= dwRc;
		dwRc	+= dwDataLen;
		if(dwDataLen == 0)
		{
			OOP_EVENT_T Event698={0};
			pTxBuf[tx_data_len++]	= 1;//密码错误
			pTxBuf[tx_data_len++]	= 0;
			WriteEvent(0,0x31090200,&Event698);
		}
		else
		{
			dwRc	+= gdw698Buf_Num(&pAPDU[dwRc],&tmp2,TD12);
			for(i=0;i<tmp2;i++)
			{
				pAPDU[tmp+dwDataLen+i]	= pAPDU[dwRc+i];
			}
			dwDataLen += tmp2;
			dwDataLen = (uint16)TESAM_SesionSetUpOrRecovery((uint16)dwDataLen,&pAPDU[tmp],&pAPDU[tmp]);
			if(dwDataLen == 0)
			{
			    OOP_EVENT_T Event698={0};
				pTxBuf[tx_data_len++]	= 3;//非对称解密错误
				pTxBuf[tx_data_len++]	= 0;
				WriteEvent(0,0x31090200,&Event698);
			}
			else
			{
				pTxBuf[tx_data_len++]	= 0;	//认证结果  允许建立应用连接
				pTxBuf[tx_data_len++]	= 1;
				pTxBuf[tx_data_len++]	= 0x30;
				memcpy(&pTxBuf[tx_data_len],&pAPDU[tmp],0x30);
				tx_data_len	+= 0x30;
				pTxBuf[tx_data_len++]	= 0x40;
				memcpy(&pTxBuf[tx_data_len],&pAPDU[tmp+0x30],0x40);
				tx_data_len	+= 0x40;
				p->bAppLink	= TRUE;
				p->secs_appconnect_timeout	= dwTimeOut;
			}
		}
	}
	else
	{
		GetTime(&p->AppConnectTime);
		pTxBuf[tx_data_len++]	= 0;
		pTxBuf[tx_data_len++]	= 0;
		p->bAppLink	= TRUE;
		p->secs_appconnect_timeout	= dwTimeOut;
	}
	pTxBuf[tx_data_len++]	= 0;
	pTxBuf[tx_data_len++]	= 0;
	MakeServerFrame((uint8)(CTRL_DIR | PRM | 3),0,pTxBuf,tx_data_len);
	gdw698_free(pTxBuf);
}

