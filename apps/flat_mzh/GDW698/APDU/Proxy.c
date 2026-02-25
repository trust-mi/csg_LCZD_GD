///////////////////////////////////////////////////////////////
//	文 件 名 :proxy.c
//	文件功能 :698( 代理 )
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
#include "userdb.h"
#include "../SGDW698/SGDW698.h"
#include "../Class/Class_698.h"
#include "Proxy.h"
extern uint32 getTxApduLen(TCommIO *pTx,uint8 byType);

static uint32 _Search645_07Frame(uint8 byDirect,BOOL bForce,HPARA hBuf,uint32 dwLen,uint32 *pdwOffset)
{
TMDlt645Fm *pRxFm;//.=(TMDlt645Fm *)hBuf;
uint8 *pBuf=(uint8 *)hBuf;//.=(uint8 *)(pRxFm+1);
uint32 dwFmLen,dwRc,dwOffset=0,dwDataLen=dwLen;

	while(1)
	{
		dwDataLen	= dwLen-dwOffset;
		if(dwDataLen < 12)
		{
			*pdwOffset	= dwOffset;
			return FM_LESS | dwDataLen;
		}
		dwRc = SearchHead2(&pBuf[dwOffset],dwDataLen,0,0x68,7,0x68);
		if(dwRc)
		{
			dwOffset	+= dwRc;
			continue;
		}
		pRxFm	= (TMDlt645Fm *)&pBuf[dwOffset];
		//检验帧长度是否合格
		dwFmLen = pRxFm->byDataLen + 10 + 2;
		if(dwFmLen > 240)
		{
			dwOffset++;
			continue;
		}
		if(dwFmLen > dwDataLen)
		{
			if(bForce)
			{
				dwOffset++;
				continue;
			}
			*pdwOffset	= dwOffset;
			return FM_LESS | dwDataLen;
		}
		//判断传送方向
		if(byDirect)
		{//发送
			if(pRxFm->byCtrl&0x80)
			{
				dwOffset++;
				continue;
			}
		}
		else if(((pRxFm->byCtrl&0x80) == 0) && (pRxFm->byCtrl != 0x14))
		{
			dwOffset++;
			continue;
		}
		//检验校验是否合格
		if(pBuf[pRxFm->byDataLen+dwOffset+10] != CheckSum(&pBuf[dwOffset],pRxFm->byDataLen + 10))
		{
			dwOffset++;
			continue;
		}
		if(pBuf[dwOffset+pRxFm->byDataLen+1+10] != 0x16 )
		{
			dwOffset++;
			continue;
		}
		*pdwOffset	= dwOffset;
		return FM_OK | dwFmLen;
	}
}

uint16 TransparentSend(TTrans *pTrans)
{
TTransProxy Para={0};
	
	memset(&Para,0,sizeof(TTransProxy));
	Para.dwPortOAD	= pTrans->portoad.value;
#if (ECU && (VER_2022 == NO))
	Para.wCtrl		= (uint8)(pTrans->commdcb.baud<<5);
#else
 	/*Para.wCtrl		= (uint8)(pTrans->commdcb.baud);
	if( (pTrans->commdcb.databits>=5) && (pTrans->commdcb.databits<9) )
		Para.wCtrl		|= ((pTrans->commdcb.databits-5)<<8);
	else
		Para.wCtrl		|= ((8-5)<<8);
	if( pTrans->commdcb.parity==0x20 ) //偶
		pTrans->commdcb.parity = 2;
	if( pTrans->commdcb.parity==0x10 ) //奇
		pTrans->commdcb.parity = 1;
	if( pTrans->commdcb.parity > 2)
		pTrans->commdcb.parity = 2;//偶
	Para.wCtrl		|= ((pTrans->commdcb.parity)<<10);
	if( (pTrans->commdcb.stopbits==1) || (pTrans->commdcb.stopbits==2) )
		Para.wCtrl		|= ((pTrans->commdcb.stopbits-1)<<12);
	Para.wCtrl		|= ((pTrans->commdcb.flowctrl)<<13);*/
	memcpy(&Para.commdcb,&pTrans->commdcb,sizeof(ComDCB));
#endif
	Para.pRxBuf		= pTrans->pRx;
	Para.wCharTimeout= (uint16)pTrans->dwMaxCharTimeOut;
	Para.dwFrameTimeout= pTrans->dwMaxRxTimeOut;
	if(pTrans->wRxLen)
		Para.wMaxRxBufSize	= pTrans->wRxLen;
	else
		Para.wMaxRxBufSize	= 512;
	if(TransProxyData(&Para,pTrans->pTx,pTrans->wTxLen))
	{
		pTrans->wRxLen	= Para.wRxDataLen;
	}
	else
		pTrans->wRxLen	= 0;
	return pTrans->wRxLen;
}

BOOL _mpRead698MeterData(TMetCfg_Base *pCfg,uint32 dwDI,uint8 *pRx,uint16 *pRxLen,BOOL bAll)
{
TTrans Trans={0};
TCommIO JLRx;
uint8 Buf[230],TxBuf[130];
uint32 dwAPDULen=0,dwOffset=0,dwTmpOffset=0;
uint8 *pAPDU;
uint32 dwTmp;
RSD rsdd={0};

	JLRx.ReadPtr	= 0;
	JLRx.WritePtr	= 0;
	JLRx.Buf		= Buf;
	JLRx.BufSize	= sizeof(Buf);
	if(HIWORD(pCfg->dwPortOAD) == 0xF209)
	{
		Trans.dwMaxRxTimeOut	= 50000;
	}
	else
		Trans.dwMaxRxTimeOut	= 10000;
	Trans.dwMaxCharTimeOut	= 500;
	Trans.portoad.value = pCfg->dwPortOAD;
	Trans.pRx	= JLRx.Buf;
	Trans.wRxLen= sizeof(Buf);
	Trans.pTx	= TxBuf;
	Trans.byMode= 0;
	MetCfg2SerCfg(pCfg,&Trans.commdcb);
	dwOffset	= Make698FrameHead(&pCfg->meter_addr,TxBuf,0,0);
	pAPDU	= &TxBuf[dwOffset];
	switch(dwDI)
	{
	case 0x30110200: //记录型
		pAPDU[dwAPDULen++]	= Security_Request;
		pAPDU[dwAPDULen++]	= 0; //明文
		dwTmpOffset = dwAPDULen;
		pAPDU[dwAPDULen++]	= 0; //长度
		pAPDU[dwAPDULen++]	= GET_Request;
		pAPDU[dwAPDULen++]	= 3;
		pAPDU[dwAPDULen++]	= 0; //PIID
		dwDI = 0x30110200;
		dwAPDULen+= gdw698buf_OAD(&pAPDU[dwAPDULen],&dwDI,TD21);
		rsdd.choice	= 9;
		rsdd.sel9.nLast	= 1;
		dwAPDULen	+= gdw698buf_RSD(&pAPDU[dwAPDULen],&rsdd,TD21);
		pAPDU[dwAPDULen++]= 2;
		pAPDU[dwAPDULen++]= 0;
		dwTmp = 0x201E0200;
		dwAPDULen	+= gdw698buf_OAD(&pAPDU[dwAPDULen],&dwTmp,TD21);
		pAPDU[dwAPDULen++]   = 0;
		dwTmp = 0x20200200;
		dwAPDULen	+= gdw698buf_OAD(&pAPDU[dwAPDULen],&dwTmp,TD21);
		pAPDU[dwAPDULen++]   = 0;
		pAPDU[dwTmpOffset]   = (uint8)(dwAPDULen-3);
		pAPDU[dwAPDULen++]   = 1;
		pAPDU[dwAPDULen++]   = 16;
		pAPDU[dwAPDULen++] = 0;pAPDU[dwAPDULen++] = 0;pAPDU[dwAPDULen++] = 0;pAPDU[dwAPDULen++] = 0;
		pAPDU[dwAPDULen++] = 0;pAPDU[dwAPDULen++] = 0;pAPDU[dwAPDULen++] = 0;pAPDU[dwAPDULen++] = 0;
		pAPDU[dwAPDULen++] = 0;pAPDU[dwAPDULen++] = 0;pAPDU[dwAPDULen++] = 0;pAPDU[dwAPDULen++] = 0;
		pAPDU[dwAPDULen++] = 0;pAPDU[dwAPDULen++] = 0;pAPDU[dwAPDULen++] = 0;pAPDU[dwAPDULen++] = 0;
		break;
	case 0xF1010200:
		pAPDU[dwAPDULen++]	= GET_Request;
		pAPDU[dwAPDULen++]	= 1;
		pAPDU[dwAPDULen++]	= 1; //PIID
		dwAPDULen += gdw698buf_OAD(&pAPDU[dwAPDULen],&dwDI,TD21);
		pAPDU[dwAPDULen++]   = 0;
		break;
	case 0x00100200:
		pAPDU[dwAPDULen++]	= GET_Request;
		pAPDU[dwAPDULen++]	= 1;
		pAPDU[dwAPDULen++]	= 1; //PIID
		dwAPDULen += gdw698buf_OAD(&pAPDU[dwAPDULen],&dwDI,TD21);
		pAPDU[dwAPDULen++]   = 0;
		break;
	default:
		pAPDU[dwAPDULen++]	= Security_Request;
		pAPDU[dwAPDULen++]	= 0; //明文
		dwTmpOffset = dwAPDULen;
		pAPDU[dwAPDULen++]	= 0; //长度
		pAPDU[dwAPDULen++]	= GET_Request;
		pAPDU[dwAPDULen++]	= 1;
		pAPDU[dwAPDULen++]	= 1; //PIID
		dwAPDULen += gdw698buf_OAD(&pAPDU[dwAPDULen],&dwDI,TD21);
		pAPDU[dwAPDULen++]	= 0;
		pAPDU[dwTmpOffset]   = (uint8)(dwAPDULen-3);
		pAPDU[dwAPDULen++]   = 1;
		pAPDU[dwAPDULen++]   = 16;
		pAPDU[dwAPDULen++] = 0;pAPDU[dwAPDULen++] = 0;pAPDU[dwAPDULen++] = 0;pAPDU[dwAPDULen++] = 0;
		pAPDU[dwAPDULen++] = 0;pAPDU[dwAPDULen++] = 0;pAPDU[dwAPDULen++] = 0;pAPDU[dwAPDULen++] = 0;
		pAPDU[dwAPDULen++] = 0;pAPDU[dwAPDULen++] = 0;pAPDU[dwAPDULen++] = 0;pAPDU[dwAPDULen++] = 0;
		pAPDU[dwAPDULen++] = 0;pAPDU[dwAPDULen++] = 0;pAPDU[dwAPDULen++] = 0;pAPDU[dwAPDULen++] = 0;
		break;
	}
	Trans.wTxLen	= (uint16)Add698FrameTail(TxBuf,BIT6 | 3,(uint16)(dwAPDULen+dwOffset-1));
	//.Trans.dwMaxRxTimeOut	= 12*1000;
	Trans.dwMaxCharTimeOut	= 800;
	if(Trans.dwMaxCharTimeOut == 0)
		Trans.dwMaxCharTimeOut	= 500;
	if(Trans.dwMaxRxTimeOut==0)
		Trans.dwMaxRxTimeOut = 5000;
	JLRx.WritePtr	= JLRx.ReadPtr	= 0;
	if(TransparentSend(&Trans))
	{
		uint32 tmp = 0;
		TFrame698_FULL_BASE afnBase;
		uint32 dwRc	= gdw698_SearchOneFrame(0,TRUE,Trans.pRx,Trans.wRxLen,&dwOffset);
		JLRx.WritePtr	= Trans.wRxLen;
		if((dwRc & FM_SHIELD) == FM_OK)
		{
			JLRx.ReadPtr	= dwOffset;
			if(bAll)
			{//保留全部原始报文
				memcpy(pRx,&JLRx.Buf[JLRx.ReadPtr],(uint8)(JLRx.WritePtr-JLRx.ReadPtr));
				*pRxLen	= (uint8)(JLRx.WritePtr-JLRx.ReadPtr);
				return TRUE;
			}
			else
			{
				objSmockRead(&afnBase,&Trans.pRx[JLRx.ReadPtr]);
				pAPDU	= afnBase.pDataAPDU;
				if(pAPDU[0] == Security_Response)
				{//数据解密
					dwAPDULen	= 2;
					dwAPDULen	+= gdw698Buf_Num(&pAPDU[dwAPDULen],&tmp,TD12);
				}
				else
					dwAPDULen = 0;
				tmp = objGetAPDUSize(&afnBase); //mac 暂不处理
				memcpy(pRx,&pAPDU[dwAPDULen],tmp);
				*pRxLen	= (uint8)tmp;
				return TRUE;
			}
		}
	}
	return FALSE;
}

uint32 _Search188Head(uint8 *pBuf,uint32 dwLen,uint8 Offset,uint8 Key)
{
uint8 *Buf = pBuf;
uint16 wDI;
uint32 dwI;
uint32 Len=0;

	if(Buf==NULL)
		return Len;
	if(Offset>dwLen)
		return Len;
	Len = Offset;
	for(dwI=0;dwI<(dwLen-Len);dwI++)
	{
		if(Buf[Offset+dwI]==Key)
		{
			wDI = MW(Buf[Offset+dwI+11],Buf[Offset+dwI+12]);
			if((wDI==0x901F) || (wDI==0x1F90))
				return dwI;
		}
	}
	return dwI;
}

uint32 _Search188Frame(BOOL bForce,HPARA hBuf,uint32 dwLen,uint32 *pdwOffset)
{
TMCJT188FmRx *pRxFm;
uint8 *pBuf=(uint8 *)hBuf;
uint32 dwFmLen,dwRc,dwOffset=0,dwDataLen=dwLen;

	while(1)
	{
		dwDataLen	= dwLen-dwOffset;
		if(dwDataLen < 13)
		{
			*pdwOffset	= dwOffset;
			return FM_LESS | dwDataLen;
		}
		dwRc = _Search188Head(&pBuf[dwOffset],dwDataLen,0,0x68);
		if(dwRc)
		{
			dwOffset	+= dwRc;
			continue;
		}
		pRxFm	= (TMCJT188FmRx *)&pBuf[dwOffset];
		//检验帧长度是否合格
		dwFmLen = pRxFm->byDataLen + 11 + 2;
		if(dwFmLen > 128)
		{
			dwOffset++;
			continue;
		}
		if(dwFmLen > dwDataLen)
		{
			if(bForce)
			{
				dwOffset++;
				continue;
			}
			*pdwOffset	= dwOffset;
			return FM_LESS | dwDataLen;
		}
		//判断传送方向
		if((pRxFm->byCtrl&0x80) == 0)
		{
			dwOffset++;
			continue;
		}
		//检验校验是否合格
		if(pBuf[pRxFm->byDataLen+dwOffset+11] != CheckSum(&pBuf[dwOffset],pRxFm->byDataLen + 11))
		{
			dwOffset++;
			continue;
		}
		if(pBuf[dwOffset+pRxFm->byDataLen+1+11] != 0x16 )
		{
			dwOffset++;
			continue;
		}
		*pdwOffset	= dwOffset;
		return FM_OK | dwFmLen;
	}
}

uint16 _Tx_Fm188Read(uint32 dwOAD,uint8 byMeterType,uint8 *pAddres,uint8 *pBuf)
{
uint32 dwLen=0;
uint8 byCS;
uint8 Buf[20] = {0};

	Buf[dwLen++] = 0x68;
	Buf[dwLen++] = byMeterType;
  #if(VER_2022)
	{
		uint8 byI;
		for(byI=0;byI<7;byI++)
			Buf[dwLen++] = pAddres[6-byI];
	}
  #else	
	memcpy(&Buf[dwLen],pAddres,7);
	dwLen += 7;
  #endif
	Buf[dwLen++] = 0x01;
	Buf[dwLen++] = 0x03;
	Buf[dwLen++] = LLBYTE(dwOAD);
	Buf[dwLen++] = LHBYTE(dwOAD);
	Buf[dwLen++] = 0x01;
	byCS = CheckSum(&Buf[0],dwLen);
	Buf[dwLen++] = byCS;
	Buf[dwLen++] = 0x16;
	memset(pBuf,0xFE,4);
	memcpy(&pBuf[4],Buf,dwLen);
	return (uint16)(dwLen+4);
}

BOOL _mpRead188MeterData(TMetCfg_Base *pCfg,uint32 dwDI,uint8 byType,uint8 *pRx,uint16 *pRxLen)
{
TTrans Trans={0};
TCommIO JLRx;
uint8 Buf[230],TxBuf[130];
uint32 dwOffset=0;

	JLRx.ReadPtr	= 0;
	JLRx.WritePtr	= 0;
	JLRx.Buf		= Buf;
	JLRx.BufSize	= sizeof(Buf);
	if(HIWORD(pCfg->dwPortOAD) == 0xF209)
	{
		Trans.dwMaxRxTimeOut	= 50000;
	}
	else
		Trans.dwMaxRxTimeOut	= 10000;
	Trans.dwMaxCharTimeOut	= 500;
	Trans.portoad.value = pCfg->dwPortOAD;
	Trans.pRx	= JLRx.Buf;
	Trans.wRxLen= sizeof(Buf);
	Trans.pTx	= TxBuf;
	Trans.byMode= 0;
	MetCfg2SerCfg(pCfg,&Trans.commdcb);
	Trans.wTxLen = _Tx_Fm188Read(dwDI,byType,pCfg->meter_addr.addr,TxBuf);
	Trans.dwMaxRxTimeOut	= 12*1000;
	Trans.dwMaxCharTimeOut	= 800;
	if(Trans.dwMaxCharTimeOut == 0)
		Trans.dwMaxCharTimeOut	= 500;
	if(Trans.dwMaxRxTimeOut==0)
		Trans.dwMaxRxTimeOut = 5000;
	JLRx.WritePtr = JLRx.ReadPtr	= 0;
	if(TransparentSend(&Trans))
	{
		uint32 dwRc;
		TMCJT188FmRx *pRxFm;
		JLRx.WritePtr	= Trans.wRxLen;
		dwRc = _Search188Frame(TRUE,JLRx.Buf,Trans.wRxLen,&dwOffset);
		if((dwRc & FM_SHIELD) != FM_OK)
			return FALSE;
		JLRx.ReadPtr = dwOffset;
		pRxFm = (TMCJT188FmRx *)&JLRx.Buf[JLRx.ReadPtr];
		memcpy(pRx,(uint8 *)&pRxFm[1],pRxFm->byDataLen);
		*pRxLen	= pRxFm->byDataLen;
		return TRUE;
	}
	return FALSE;
}

static uint8 _MDlt645_RxMonitor(BOOL bIsDlt6452007,uint8 *pBuf,uint32 *pdwRxDI,uint8 *pbyErr)
{
uint8 *pRxData=(uint8 *)&pBuf[10];
uint8 *pRead;
uint8 byI,byLen;

	if((!bIsDlt6452007)&&((pBuf[8]&0x0f)!=1))
	{
		*pbyErr = 1;
		return 0;
	}
	//无所请求的数据
	if(pBuf[8] & 0x40)
	{
		*pbyErr	= 1;
		return 0;
	}
	*pbyErr	= 0;
	if(pBuf[9])
	{//恢复数据类型
		if(bIsDlt6452007)
		{
			*pdwRxDI	= MDW((uint8)(pRxData[3]-0x33),(uint8)(pRxData[2]-0x33),(uint8)(pRxData[1]-0x33),(uint8)(pRxData[0]-0x33));
			pRead	= &pRxData[4];
			byLen	= (uint8)(pBuf[9]-4);
		}
		else
		{
			*pdwRxDI= MW((uint8)(pRxData[1]-0x33),(uint8)(pRxData[0]-0x33));
			pRead	= &pRxData[2];
			byLen	= (uint8)(pBuf[9]-2);
		}
		if(byLen >= 250)
		{
			*pbyErr	= 2;
			return 0;
		}
		for(byI=0;byI<byLen;byI++)
		{
			pRead[byI]	-= 0x33;
		}
	}
	else byLen	= 0;//设置成功应答 对时和跳闸测试.....
	return byLen;
}

void _Tx_Fm645Read(BOOL bDlt645_2007,uint32 dwDI,uint8 *pData,uint8 byDataLen,uint8 *pAddr,TCommIO *pTx)
{
TMDlt645Fm *pTxFm=(TMDlt645Fm *)&pTx->Buf[4];
uint8 *pBuf=(uint8 *)(pTxFm+1);
uint8 byI;

	pTx->ReadPtr		= pTx->WritePtr = 0;
	if(pTx->BufSize < (uint16)(0x14+byDataLen))
		return;
	memset(pTx->Buf,0xFE,4);
	pTxFm->byS68	= 0x68;
#if(VER_2022)
	{uint8 byJ;
		for(byJ=0;byJ<6;byJ++)
			pTxFm->Addr[byJ] = pAddr[5-byJ];
	}
#else	
	memcpy(pTxFm->Addr,pAddr,6);
#endif
	pTxFm->byE68	= 0x68;
	if(bDlt645_2007)
	{
		pTxFm->byCtrl	= 0x11;
		pTxFm->byDataLen= (uint8)(0x04+byDataLen);
		pBuf[0]			= (uint8)(LLBYTE(dwDI)+0x33);
		pBuf[1]			= (uint8)(LHBYTE(dwDI)+0x33);
		pBuf[2]			= (uint8)(HLBYTE(dwDI)+0x33);
		pBuf[3]			= (uint8)(HHBYTE(dwDI)+0x33);
		if(byDataLen)
		{
			for(byI=0;byI<byDataLen;byI++)
				pBuf[4+byI]	= (uint8)(pData[byI]+0x33);
		}
		pBuf[4+byDataLen]= CheckSum(&pTxFm->byS68,14+byDataLen);
		pBuf[5+byDataLen]= 0x16;
		pTx->WritePtr		= (uint16)(0x14+byDataLen);
	}
	else
	{
		pTxFm->byCtrl	= 0x01;
		pTxFm->byDataLen= 0x02;
		pBuf[0]			= (uint8)(LLBYTE(dwDI)+0x33);
		pBuf[1]			= (uint8)(LHBYTE(dwDI)+0x33);
		if(byDataLen)
		{
			for(byI=0;byI<byDataLen;byI++)
				pBuf[2+byI]	= (uint8)(pData[byI]+0x33);
		}
		pBuf[2+byDataLen]= CheckSum(&pTxFm->byS68,12+byDataLen);
		pBuf[3+byDataLen]= 0x16;
		pTx->WritePtr		= (uint16)(0x12+byDataLen);
	}
}

BOOL mpReadMeterData(TMetCfg_Base *pCfg,uint32 dwDI,uint8 *pRx,uint16 *pRxLen,BOOL bAll)
{
TTrans Trans={0};
TCommIO JLRx;
TCommIO JLTx;
uint8 Buf[230],TxBuf[60],byErr,byRxLen,byI,byNum=1,byJ,byRxLenEx=0;
BOOL bDlt645_2007=TRUE;
uint32 dwRxDI,DITx[2],dwOffset,dwRc;

	JLTx.ReadPtr	= 0;
	JLTx.WritePtr	= 0;
	JLTx.BufSize	= 60;
	JLTx.Buf		= TxBuf;
	JLRx.WritePtr	= 0;
	JLRx.ReadPtr	= 0;
	JLRx.Buf		= Buf;
	JLRx.BufSize	= sizeof(Buf);
	if(HIWORD(pCfg->dwPortOAD) == 0xF209)
	{
		Trans.dwMaxRxTimeOut	= 60000;
	}
	else
		Trans.dwMaxRxTimeOut	= 3500;
	Trans.dwMaxCharTimeOut	= 500;

	Trans.pRx	= JLRx.Buf;
	Trans.pTx	= JLTx.Buf;
	Trans.byMode= 0;
	Trans.portoad.value = pCfg->dwPortOAD;
	Trans.wRxLen	= sizeof(Buf);
	if(pCfg->byProtocolNo == 2)
		bDlt645_2007= TRUE;
	else if(pCfg->byProtocolNo==1)
	{
		switch(dwDI)
		{
		default : return FALSE;
		case 0x03300001: dwDI	= 0xB210;	break;
		case 0x03300000: dwDI	= 0xB212;	break;
		//上月电度
		case 0x0001FF01: dwDI	= 0x941f;	break;	//正有(上月)
		case 0x0002FF01: dwDI	= 0x942f;	break;	//反有
		case 0x0003FF01: dwDI	= 0x951f;	break;	//正无
		case 0x0004FF01: dwDI	= 0x952f;	break;	//反无
		case 0x0005FF01: dwDI	= 0x953f;	break;	//一
		case 0x0006FF01: dwDI	= 0x955f;	break;	//二
		case 0x0007FF01: dwDI	= 0x956f;	break;	//三
		case 0x0008FF01: dwDI	= 0x954f;	break;	//四
		//上月需量
		case 0x0101FF01: dwDI	= MDW2(0xb41f,0xa41f);	break;	//正有(上月)
		case 0x0102FF01: dwDI	= MDW2(0xb42f,0xa42f);	break;	//反有
		case 0x0103FF01: dwDI	= MDW2(0xb51f,0xa51f);	break;	//正无
		case 0x0104FF01: dwDI	= MDW2(0xb52f,0xa52f);	break;	//反无
		case 0x0105FF01: dwDI	= MDW2(0xb53f,0xa53f);	break;	//一
		case 0x0106FF01: dwDI	= MDW2(0xb55f,0xa55f);	break;	//二
		case 0x0107FF01: dwDI	= MDW2(0xb56f,0xa56f);	break;	//三
		case 0x0108FF01: dwDI	= MDW2(0xb54f,0xa54f);	break;	//四
		//实时电度
		case 0x0001FF00: dwDI	= 0x901f;	break;	//正有
		case 0x0002FF00: dwDI	= 0x902f;	break;	//反有
		case 0x0003FF00: dwDI	= 0x911f;	break;	//正无
		case 0x0004FF00: dwDI	= 0x912f;	break;	//反无
		case 0x0005FF00: dwDI	= 0x913f;	break;	//一
		case 0x0006FF00: dwDI	= 0x915f;	break;	//二
		case 0x0007FF00: dwDI	= 0x916f;	break;	//三
		case 0x0008FF00: dwDI	= 0x914f;	break;	//四
		//需量
		case 0x0101FF00: dwDI	= MDW2(0xb01f,0xa01f);	break;	//正有
		case 0x0102FF00: dwDI	= MDW2(0xb02f,0xa02f);	break;	//反有
		case 0x0103FF00: dwDI	= MDW2(0xb11f,0xa11f);	break;	//正无
		case 0x0104FF00: dwDI	= MDW2(0xb12f,0xa12f);	break;	//反无
		case 0x0105FF00: dwDI	= MDW2(0xb13f,0xa13f);	break;	//一
		case 0x0106FF00: dwDI	= MDW2(0xb15f,0xa15f);	break;	//二
		case 0x0107FF00: dwDI	= MDW2(0xb16f,0xa16f);	break;	//三
		case 0x0108FF00: dwDI	= MDW2(0xb14f,0xa14f);	break;	//四
		case 0x04000101: dwDI	= 0xc010;	break;	//电表日期
		case 0x04000102: dwDI	= 0xc011;	break;	//电表时间
		}
		bDlt645_2007= FALSE;
	}
	else if(pCfg->byProtocolNo == 3 || pCfg->byProtocolNo == 8)
		return _mpRead698MeterData(pCfg,dwDI,pRx,pRxLen,bAll);
	else return FALSE;
	MetCfg2SerCfg(pCfg,&Trans.commdcb);
	if((!bDlt645_2007) && HIWORD(dwDI))
	{//需量
		DITx[0]	= LOWORD(dwDI); //需量值
		DITx[1]	= HIWORD(dwDI); //需量发生时间
		byNum	= 2;
	}
	else
		DITx[0]	= dwDI;
	for(byI=0;byI<byNum;byI++)
	{//组发送帧
		_Tx_Fm645Read(bDlt645_2007,DITx[byI],NULL,0,pCfg->meter_addr.addr,&JLTx);
		JLRx.WritePtr	= JLRx.ReadPtr	= 0;
		Trans.wTxLen	= (uint16)JLTx.WritePtr;
		if(TransparentSend(&Trans) == 0)
			return FALSE;
		JLRx.WritePtr	= Trans.wRxLen;
		dwRc	= _Search645_07Frame(0,TRUE,JLRx.Buf,Trans.wRxLen,&dwOffset);
		if((dwRc & FM_SHIELD) != FM_OK)
			return FALSE;
		JLRx.ReadPtr	= dwOffset;
		if(bAll)
		{
			memcpy(&pRx[byRxLenEx],&JLRx.Buf[JLRx.ReadPtr],(uint8)(JLRx.WritePtr-JLRx.ReadPtr));
			byRxLenEx	+= (uint8)(JLRx.WritePtr-JLRx.ReadPtr);
			continue;
		}
		byRxLen	= _MDlt645_RxMonitor(bDlt645_2007,&JLRx.Buf[JLRx.ReadPtr],&dwRxDI,&byErr);
		if(byErr == 0)
		{
			if(dwRxDI == DITx[byI])
			{
				JLRx.ReadPtr	+= 10;
				if(bDlt645_2007)
					JLRx.ReadPtr	+= 4;
				else
					JLRx.ReadPtr	+= 2;
				if(byNum == 2)
				{//97表需量
					if(byI == 0)
					{
						for(byJ=0;byJ<byRxLen/3;byJ++)
						{
							memcpy(&pRx[8*byJ],&JLRx.Buf[JLRx.ReadPtr+byJ*3],3);
						}
					}
					else
					{
						for(byJ=0;byJ<byRxLen/4;byJ++)
						{
							memcpy(&pRx[8*byJ+3],&JLRx.Buf[JLRx.ReadPtr+byJ*4],4);
						}
						byRxLenEx	+= byRxLen*2;
					}
				}
				else
				{
					memcpy(pRx,&JLRx.Buf[JLRx.ReadPtr],byRxLen);
					byRxLenEx	+= byRxLen;
				}
			}
		}
	}
	*pRxLen	= byRxLenEx;
	return (*pRxLen != 0);
}
///////////////////////////////////////////////////////////////
//	函 数 名 : get_C_Apdu_PROXY_len
//	函数功能 : 获得APDU的总长度
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2017年6月16日
//	返 回 值 : uint16
//	参数说明 : uint8 *pAPDU
///////////////////////////////////////////////////////////////
uint32 get_Apdu_PROXY_request_len(uint8 *pAPDU)
{
uint32 dwRc=0,dwNum,i,dwNum2,j;
uint8 choice;

	choice	= pAPDU[dwRc++];
	dwRc++;//跳过PIID
	switch(choice)
	{
	case 1:	//代理读取若干个服务器的若干个对象属性请求             [1] ProxyGetRequestList，
		dwRc	+= objGetDataLen(dt_long_unsigned,&pAPDU[dwRc],MAX_NUM_NEST);
		dwRc	+= gdw698Buf_Num(&pAPDU[dwRc],&dwNum,TD12);
		for(i=0;i<dwNum;i++)
		{
			dwRc	+= objGetDataLen(dt_TSA,&pAPDU[dwRc],MAX_NUM_NEST);
			dwRc	+= objGetDataLen(dt_long_unsigned,&pAPDU[dwRc],MAX_NUM_NEST);
			dwRc	+= gdw698Buf_Num(&pAPDU[dwRc],&dwNum2,TD12);
			for(j=0;j<dwNum2;j++)
				dwRc	+= objGetDataLen(dt_OAD,&pAPDU[dwRc],MAX_NUM_NEST);
		}
		break;
	case 2:	//代理读取一个服务器的一个记录型对象属性请求           [2] ProxyGetRequestRecord，
		dwRc	+= objGetDataLen(dt_long_unsigned,&pAPDU[dwRc],MAX_NUM_NEST);
		dwRc	+= objGetDataLen(dt_TSA,&pAPDU[dwRc],MAX_NUM_NEST);
		dwRc	+= objGetDataLen(dt_OAD,&pAPDU[dwRc],MAX_NUM_NEST);
		dwRc	+= objGetDataLen(dt_RSD,&pAPDU[dwRc],MAX_NUM_NEST);
		dwRc	+= objGetDataLen(dt_RCSD,&pAPDU[dwRc],MAX_NUM_NEST);
		break;
	case 3:	//代理设置若干个服务器的若干个对象属性请求             [3] ProxySetRequestList，
		dwRc	+= objGetDataLen(dt_long_unsigned,&pAPDU[dwRc],MAX_NUM_NEST);
		dwRc	+= gdw698Buf_Num(&pAPDU[dwRc],&dwNum,TD12);
		for(i=0;i<dwNum;i++)
		{
			dwRc	+= objGetDataLen(dt_TSA,&pAPDU[dwRc],MAX_NUM_NEST);
			dwRc	+= objGetDataLen(dt_long_unsigned,&pAPDU[dwRc],MAX_NUM_NEST);
			dwRc	+= gdw698Buf_Num(&pAPDU[dwRc],&dwNum2,TD12);
			for(j=0;j<dwNum2;j++)
			{
				dwRc	+= objGetDataLen(dt_OAD,&pAPDU[dwRc],MAX_NUM_NEST);
				dwRc	+= objGetDataLen((OBJ_DATA_TYPE)pAPDU[dwRc],&pAPDU[dwRc+1],MAX_NUM_NEST)+1;
			}
		}
		break;
	case 4:	//代理设置后读取若干个服务器的若干个对象属性请求       [4] ProxySetThenGetRequestList，
		dwRc	+= objGetDataLen(dt_long_unsigned,&pAPDU[dwRc],MAX_NUM_NEST);
		dwRc	+= gdw698Buf_Num(&pAPDU[dwRc],&dwNum,TD12);
		for(i=0;i<dwNum;i++)
		{
			dwRc	+= objGetDataLen(dt_TSA,&pAPDU[dwRc],MAX_NUM_NEST);
			dwRc	+= objGetDataLen(dt_long_unsigned,&pAPDU[dwRc],MAX_NUM_NEST);
			dwRc	+= gdw698Buf_Num(&pAPDU[dwRc],&dwNum2,TD12);
			for(j=0;j<dwNum2;j++)
			{
				dwRc	+= objGetDataLen(dt_OAD,&pAPDU[dwRc],MAX_NUM_NEST);
				dwRc	+= objGetDataLen((OBJ_DATA_TYPE)pAPDU[dwRc],&pAPDU[dwRc+1],MAX_NUM_NEST)+1;
				dwRc	+= objGetDataLen(dt_OAD,&pAPDU[dwRc],MAX_NUM_NEST);
				dwRc	+= objGetDataLen(dt_unsigned,&pAPDU[dwRc],MAX_NUM_NEST);
			}
		}
		break;
	case 5:	//代理操作若干个服务器的若干个对象方法请求             [5] ProxyActionRequestList，
		dwRc	+= objGetDataLen(dt_long_unsigned,&pAPDU[dwRc],MAX_NUM_NEST);
		dwRc	+= gdw698Buf_Num(&pAPDU[dwRc],&dwNum,TD12);
		for(i=0;i<dwNum;i++)
		{
			dwRc	+= objGetDataLen(dt_TSA,&pAPDU[dwRc],MAX_NUM_NEST);
			dwRc	+= objGetDataLen(dt_long_unsigned,&pAPDU[dwRc],MAX_NUM_NEST);
			dwRc	+= gdw698Buf_Num(&pAPDU[dwRc],&dwNum2,TD12);
			for(j=0;j<dwNum2;j++)
			{
				dwRc	+= objGetDataLen(dt_OMD,&pAPDU[dwRc],MAX_NUM_NEST);
				dwRc	+= objGetDataLen((OBJ_DATA_TYPE)pAPDU[dwRc],&pAPDU[dwRc+1],MAX_NUM_NEST)+1;
			}
		}
		break;
	case 6:	//代理操作后读取若干个服务器的若干个对象方法和属性请求 [6] ProxyActionThenGetRequestList，
		dwRc	+= objGetDataLen(dt_long_unsigned,&pAPDU[dwRc],MAX_NUM_NEST);
		dwRc	+= gdw698Buf_Num(&pAPDU[dwRc],&dwNum,TD12);
		for(i=0;i<dwNum;i++)
		{
			dwRc	+= objGetDataLen(dt_TSA,&pAPDU[dwRc],MAX_NUM_NEST);
			dwRc	+= objGetDataLen(dt_long_unsigned,&pAPDU[dwRc],MAX_NUM_NEST);
			dwRc	+= gdw698Buf_Num(&pAPDU[dwRc],&dwNum2,TD12);
			for(j=0;j<dwNum2;j++)
			{
				dwRc	+= objGetDataLen(dt_OMD,&pAPDU[dwRc],MAX_NUM_NEST);
				dwRc	+= objGetDataLen((OBJ_DATA_TYPE)pAPDU[dwRc],&pAPDU[dwRc+1],MAX_NUM_NEST)+1;
				dwRc	+= objGetDataLen(dt_OAD,&pAPDU[dwRc],MAX_NUM_NEST);
				dwRc	+= objGetDataLen(dt_unsigned,&pAPDU[dwRc],MAX_NUM_NEST);
			}
		}
		break;
	case 7:	//代理透明转发命令请求                                 [7] ProxyTransCommandRequest
		dwRc	+= objGetDataLen(dt_OAD,&pAPDU[dwRc],MAX_NUM_NEST);
		dwRc	+= objGetDataLen(dt_COMDCB,&pAPDU[dwRc],MAX_NUM_NEST);
		dwRc	+= objGetDataLen(dt_long_unsigned,&pAPDU[dwRc],MAX_NUM_NEST);
		dwRc	+= objGetDataLen(dt_long_unsigned,&pAPDU[dwRc],MAX_NUM_NEST);
		dwRc	+= objGetDataLen(dt_octet_str,&pAPDU[dwRc],MAX_NUM_NEST);
		break;
	case 9:
		dwRc	+= gdw698Buf_Num(&pAPDU[dwRc],&dwNum,TD12);
		for(i=0;i<dwNum;i++)
		{
			dwRc	+= objGetDataLen(dt_octet_str,&pAPDU[dwRc],MAX_NUM_NEST);
		}
		break;
	}
	return dwRc;
}

void ProxyResponse(uint8 byType,TProxyResponsePara *para)
{
TCommIO *pTx=GetTx();
uint32 dwLen,dwAPDULen=0,dwTmp;
uint8 *pAPDU;
TSA	sa;

	GetSysCfgTSA(&sa);
	dwLen	= Make698FrameHead(&sa,pTx->Buf,0,get_client_addr());
	pAPDU	= &pTx->Buf[dwLen];
	pAPDU[dwAPDULen++]	= PROXY_Response;
	pAPDU[dwAPDULen++]	= byType;
	pAPDU[dwAPDULen++]	= para->PIID; //PIID
	switch(byType)
	{
	case 1:
	case 3:
	case 4:
	case 5:
	case 6:
		dwTmp	= para->wNum;
		dwAPDULen	+= gdw698Buf_Num(&pAPDU[dwAPDULen],&dwTmp,TD21);
		break;
	}
	pTx->ReadPtr	= 0;
	memcpy(&pAPDU[dwAPDULen],para->pTxBuff,para->wBufLen);
	dwAPDULen	+= para->wBufLen;
	pAPDU[dwAPDULen++]	= 0; //follow
	pAPDU[dwAPDULen++]	= 0; //无时间标签
	pTx->WritePtr	= Add698FrameTail(pTx->Buf,(uint8)(CTRL_DIR | PRM | 3),(uint32)(dwAPDULen+dwLen-1));
}

DAR ProxyRequestDeal(uint8 byType,TProxyReqInfo *pProxyReqInfo)
{
uint32 dwMaxTxApdu=1024,dwAPDULen=0,dwOffset,dwOffset2=0,tmp=0,num,i,j,tmp1 = 0,dwAPDULen1 = 0;
TMetCfg_Base cfg={0};
uint8 *pTxBuf,*pAPDU;
TTrans Trans={0};
uint32 dwRc,dwTmp;
DAR ar;
uint8 choice;

	sys_GetMPCfg(pProxyReqInfo->wMPReqNo,&cfg);
	if(HIWORD(cfg.dwPortOAD)==0xF208)
	{
		memset(&cfg.meter_addr.addr[0],0xAA,6);
		cfg.meter_addr.len = 5;
		cfg.meter_addr.type = 1;
	}
	pTxBuf	= gdw698_malloc(dwMaxTxApdu);
	if(NULL == pTxBuf)
		return dar_temporary_failure;
	dwOffset	= Make698FrameHead(&cfg.meter_addr,pTxBuf,0,get_client_addr());
	pAPDU	= &pTxBuf[dwOffset];
	//1、组下行包
	switch(byType)
	{
	case 1: //代理读取若干个服务器的若干个对象属性请求
		tmp	+= objGetDataLen(dt_OAD,pProxyReqInfo->pTxData,MAX_NUM_NEST)*pProxyReqInfo->wNum;
		pAPDU[dwAPDULen++]	= GET_Request;
		pAPDU[dwAPDULen++]	= 2;//请求OAD列表
		pAPDU[dwAPDULen++]	= 0;//PIID
		dwTmp	= 	pProxyReqInfo->wNum;
		dwAPDULen	+= gdw698Buf_Num(&pAPDU[dwAPDULen],&dwTmp,TD21);
		break;
	case 2: //代理读取一个服务器的一个记录型对象属性请求
		tmp	= objGetDataLen(dt_OAD,pProxyReqInfo->pTxData,MAX_NUM_NEST);
		tmp	+= objGetDataLen(dt_RSD,&pProxyReqInfo->pTxData[tmp],MAX_NUM_NEST);
		tmp	+= objGetDataLen(dt_RCSD,&pProxyReqInfo->pTxData[tmp],MAX_NUM_NEST);

		pAPDU[dwAPDULen++]	= GET_Request;
		pAPDU[dwAPDULen++]	= 3;//请求OAD列表
		pAPDU[dwAPDULen++]	= 0;//PIID
		break;
	case 3:
		for(i=0;i<pProxyReqInfo->wNum;i++)
		{
			tmp	+= objGetDataLen(dt_OAD,&pProxyReqInfo->pTxData[tmp],MAX_NUM_NEST);
			tmp	+= objGetDataLen((OBJ_DATA_TYPE)pProxyReqInfo->pTxData[tmp],&pProxyReqInfo->pTxData[tmp+1],MAX_NUM_NEST)+1;
		}
		pAPDU[dwAPDULen++]	= SET_Request;
		pAPDU[dwAPDULen++]	= 2;
		pAPDU[dwAPDULen++]	= 0;//PIID
		dwTmp	= pProxyReqInfo->wNum;
		dwAPDULen	+= gdw698Buf_Num(&pAPDU[dwAPDULen],&dwTmp,TD21);
		break;
	case 4:
		for(i=0;i<pProxyReqInfo->wNum;i++)
		{
			tmp	+= objGetDataLen(dt_OAD,&pProxyReqInfo->pTxData[tmp],MAX_NUM_NEST);
			tmp	+= objGetDataLen((OBJ_DATA_TYPE)pProxyReqInfo->pTxData[tmp],&pProxyReqInfo->pTxData[tmp+1],MAX_NUM_NEST)+1;
			tmp	+= objGetDataLen(dt_OAD,&pProxyReqInfo->pTxData[tmp],MAX_NUM_NEST);
			tmp	+= objGetDataLen(dt_unsigned,&pProxyReqInfo->pTxData[tmp],MAX_NUM_NEST);
		}
		pAPDU[dwAPDULen++]	= SET_Request;
		pAPDU[dwAPDULen++]	= 3;
		pAPDU[dwAPDULen++]	= 0;//PIID
		dwTmp	= pProxyReqInfo->wNum;
		dwAPDULen	+= gdw698Buf_Num(&pAPDU[dwAPDULen],&dwTmp,TD21);
		break;
	case 5:
		for(i=0;i<pProxyReqInfo->wNum;i++)
		{
			tmp	+= objGetDataLen(dt_OMD,&pProxyReqInfo->pTxData[tmp],MAX_NUM_NEST);
			tmp	+= objGetDataLen((OBJ_DATA_TYPE)pProxyReqInfo->pTxData[tmp],&pProxyReqInfo->pTxData[tmp+1],MAX_NUM_NEST)+1;
		}
		pAPDU[dwAPDULen++]	= ACTION_Request;
		pAPDU[dwAPDULen++]	= 2;
		pAPDU[dwAPDULen++]	= 0;//PIID
		dwTmp	= pProxyReqInfo->wNum;
		dwAPDULen	+= gdw698Buf_Num(&pAPDU[dwAPDULen],&dwTmp,TD21);
		break;
	case 6:
		for(i=0;i<pProxyReqInfo->wNum;i++)
		{
			tmp	+= objGetDataLen(dt_OMD,&pProxyReqInfo->pTxData[tmp],MAX_NUM_NEST);
			tmp	+= objGetDataLen((OBJ_DATA_TYPE)pProxyReqInfo->pTxData[tmp],&pProxyReqInfo->pTxData[tmp+1],MAX_NUM_NEST)+1;
			tmp	+= objGetDataLen(dt_OAD,&pProxyReqInfo->pTxData[tmp],MAX_NUM_NEST);
			tmp	+= objGetDataLen(dt_unsigned,&pProxyReqInfo->pTxData[tmp],MAX_NUM_NEST);
		}
		pAPDU[dwAPDULen++]	= ACTION_Request;
		pAPDU[dwAPDULen++]	= 3;
		pAPDU[dwAPDULen++]	= 0;//PIID
		dwTmp	= pProxyReqInfo->wNum;
		dwAPDULen	+= gdw698Buf_Num(&pAPDU[dwAPDULen],&dwTmp,TD21);
		break;
	}
	memcpy(&pAPDU[dwAPDULen],pProxyReqInfo->pTxData,tmp);
	dwAPDULen	+= tmp;
	pAPDU[dwAPDULen++]	= 0;//无时间标签
	//1.2 加随机数
	if((byType == 1) || (byType == 2))
	{
		uint8 Head[10];
		uint8 Rand[16] = {0};
		uint32 wI;
		Head[dwOffset2++] = Security_Request;
		Head[dwOffset2++] = 0;
		dwOffset2	+= gdw698Buf_Num(&Head[dwOffset2],&dwAPDULen,TD21);
		//调整APDU插入安全报文
		for(wI=0;wI<dwAPDULen;wI++)
			pAPDU[dwAPDULen-1-wI+dwOffset2]	= pAPDU[dwAPDULen-1-wI];
		memcpy(pAPDU,Head,dwOffset2);
		dwAPDULen	+= dwOffset2;
		pAPDU[dwAPDULen++]	= 1;//随机数
		pAPDU[dwAPDULen++]	= 16;//随机数长度
		memcpy(&pAPDU[dwAPDULen],Rand,16);
		dwAPDULen	+= 16;
	}
	MetCfg2SerCfg(&cfg,&Trans.commdcb);
	Trans.portoad.value = cfg.dwPortOAD;
	Trans.pTx	 = pTxBuf;
	Trans.wTxLen = (uint16)Add698FrameTail(pTxBuf,BIT6 | 3,(uint16)(dwAPDULen+dwOffset-1));
	Trans.pRx	 = pTxBuf;
	Trans.wRxLen = (uint16)dwMaxTxApdu;

	if(pProxyReqInfo->fm_timeOut_sec > 60)
		pProxyReqInfo->fm_timeOut_sec	= 60;
	Trans.dwMaxRxTimeOut	= pProxyReqInfo->fm_timeOut_sec*1000;
	Trans.dwMaxCharTimeOut	= pProxyReqInfo->char_timeout_msec;

	if(Trans.dwMaxRxTimeOut<6000)
		Trans.dwMaxRxTimeOut = 6000;
	if( Trans.dwMaxCharTimeOut < 200 )
		Trans.dwMaxCharTimeOut = 200;
	if( HIWORD(Trans.portoad.value)==0xF201 && Trans.dwMaxRxTimeOut>30000)
		Trans.dwMaxRxTimeOut = 30000;
	if(TransparentSend(&Trans))
	{
		dwRc	= gdw698_SearchOneFrame(0,TRUE,Trans.pRx,Trans.wRxLen,&tmp);
		if((dwRc & FM_SHIELD) == FM_OK)
		{
			pAPDU	= &Trans.pRx[tmp+(Trans.pRx[tmp+4]&0x0F)+1+2+6];
			//2、解析应答包
			//2.1 去掉随机数据
			if((byType == 1)||(byType == 2))
			{
				if(pAPDU[0] == Security_Response)
				{
					dwAPDULen1	= 2;
					dwAPDULen1	+= gdw698Buf_Num(&pAPDU[dwAPDULen1],&tmp1,TD12);
					pAPDU		+=	dwAPDULen1;
				}
			}
			switch(byType)
			{
			case 1: //代理读取若干个服务器的若干个对象属性请求
				pAPDU	+= 3;//PIId
				pAPDU	+= gdw698Buf_Num(pAPDU,&num,TD12);
				dwAPDULen	= 0;
				for(i=0;i<num;i++)
				{
					dwAPDULen	+= objGetDataLen(dt_OAD,&pAPDU[dwAPDULen],MAX_NUM_NEST);
					if(pAPDU[dwAPDULen++] == 1)
					{
						dwAPDULen	+= objGetDataLen((OBJ_DATA_TYPE)pAPDU[dwAPDULen],&pAPDU[dwAPDULen+1],MAX_NUM_NEST)+1;
					}
					else
						dwAPDULen++;
					if(dwAPDULen > 512)
						break;
				}
				break;
			case 2: //代理读取一个服务器的一个记录型对象属性请求
				dwAPDULen	= 0;
				pAPDU	+= 3;//PIId
				{
					uint32 wCSDNum,wTMMPP2;
					dwAPDULen	= objGetDataLen(dt_OAD,pAPDU,MAX_NUM_NEST);
					wCSDNum		= get_csd_num_of_RCSD(&pAPDU[dwAPDULen]);
					dwAPDULen	+= objGetDataLen(dt_RCSD,&pAPDU[dwAPDULen],MAX_NUM_NEST);
					if(pAPDU[dwAPDULen++] == 1)
					{
						dwAPDULen	+= gdw698Buf_Num(&pAPDU[dwAPDULen],&wTMMPP2,TD12);
						for(j=0;j<wTMMPP2;j++)
						{
							for(i=0;i<wCSDNum;i++)
								dwAPDULen	+= objGetDataLen((OBJ_DATA_TYPE)pAPDU[dwAPDULen],&pAPDU[dwAPDULen+1],MAX_NUM_NEST)+1;
						}
					}
					else
						dwAPDULen++;
				}
				break;
			case 3:
				pAPDU	+= 3;//PIId
				pAPDU	+= gdw698Buf_Num(pAPDU,&num,TD12);
				dwAPDULen	= 0;
				for(i=0;i<num;i++)
				{
					dwAPDULen	+= objGetDataLen(dt_OAD,&pAPDU[dwAPDULen],MAX_NUM_NEST);
					dwAPDULen	+= objGetDataLen(dt_DAR,&pAPDU[dwAPDULen],MAX_NUM_NEST);
					if(dwAPDULen > 512)
						break;
				}
				break;
			case 4:
				pAPDU	+= 3;//PIId
				pAPDU	+= gdw698Buf_Num(pAPDU,&num,TD12);
				dwAPDULen= 0;
				for(i=0;i<num;i++)
				{
					dwAPDULen	+= objGetDataLen(dt_OAD,&pAPDU[dwAPDULen],MAX_NUM_NEST);
					dwAPDULen	+= objGetDataLen(dt_DAR,&pAPDU[dwAPDULen],MAX_NUM_NEST);
					dwAPDULen	+= objGetDataLen(dt_OAD,&pAPDU[dwAPDULen],MAX_NUM_NEST);
					if(pAPDU[dwAPDULen++] == 1)
						dwAPDULen	+= objGetDataLen((OBJ_DATA_TYPE)pAPDU[dwAPDULen],&pAPDU[dwAPDULen+1],MAX_NUM_NEST)+1;
					else
						dwAPDULen++;
				}
				break;
			case 5:
				pAPDU	+= 3;//PIId
				pAPDU	+= gdw698Buf_Num(pAPDU,&num,TD12);
				dwAPDULen= 0;
				for(i=0;i<num;i++)
				{
					dwAPDULen	+= objGetDataLen(dt_OMD,&pAPDU[dwAPDULen],MAX_NUM_NEST);
					dwAPDULen	+= objGetDataLen(dt_DAR,&pAPDU[dwAPDULen],MAX_NUM_NEST);
					choice	= pAPDU[dwAPDULen++];
					if(choice == 1)
						dwAPDULen	+= objGetDataLen((OBJ_DATA_TYPE)pAPDU[dwAPDULen],&pAPDU[dwAPDULen+1],MAX_NUM_NEST)+1;
				}
				break;
			case 6:
				pAPDU	+= 3;//PIId
				pAPDU	+= gdw698Buf_Num(pAPDU,&num,TD12);
				dwAPDULen	= 0;
				for(i=0;i<num;i++)
				{
					dwAPDULen	+= objGetDataLen(dt_OMD,&pAPDU[dwAPDULen],MAX_NUM_NEST);
					dwAPDULen	+= objGetDataLen(dt_DAR,&pAPDU[dwAPDULen],MAX_NUM_NEST);
					choice	= pAPDU[dwAPDULen++];
					if(choice == 1)
						dwAPDULen	+= objGetDataLen((OBJ_DATA_TYPE)pAPDU[dwAPDULen],&pAPDU[dwAPDULen+1],MAX_NUM_NEST)+1;
					dwAPDULen	+= objGetDataLen(dt_OAD,&pAPDU[dwAPDULen],MAX_NUM_NEST);
					if(pAPDU[dwAPDULen++] == 1)
						dwAPDULen	+= objGetDataLen((OBJ_DATA_TYPE)pAPDU[dwAPDULen],&pAPDU[dwAPDULen+1],MAX_NUM_NEST)+1;
					else
						dwAPDULen	+= objGetDataLen(dt_DAR,&pAPDU[dwAPDULen],MAX_NUM_NEST);
				}
				break;
			}
			memcpy(pProxyReqInfo->pRxData,pAPDU,dwAPDULen);
			pProxyReqInfo->wRealRxLen	= (uint16)dwAPDULen;
			ar	= dar_success;
		}
		else
			ar	= dar_request_timeout;
	}
	else
		ar	= dar_request_timeout;
	gdw698_free(pTxBuf);
	return ar;
}

uint32 OAD2DataID(OAD objOAD)
{
uint16 wOI;
uint32 index;
uint32 dwDI = 0;

	wOI = HIWORD(objOAD.value);
	index = LLBYTE(objOAD.value);//(uint32)objOAD.ObjID.nIndex;
	switch(wOI)
	{
	case 0x0000: dwDI = 0x0000FF00;break;
	case 0x0010: dwDI = 0x0001FF00;break;
	case 0x0020: dwDI = 0x0002FF00;break;
	case 0x0030: dwDI = 0x0003FF00;break;
	case 0x0040: dwDI = 0x0004FF00;break;
	case 0x0050: dwDI = 0x0005FF00;break;
	case 0x0060: dwDI = 0x0006FF00;break;
	case 0x0070: dwDI = 0x0007FF00;break;
	case 0x0080: dwDI = 0x0008FF00;break;
	case 0x2000: dwDI = 0x0201FF00;break;
	case 0x2001:
		if ( (LHBYTE(objOAD.value)) == 4 )//零线电流
			dwDI = 0x02800001;
		else
			dwDI = 0x0202FF00;
		break;
	case 0x2004: dwDI = 0x0203FF00;break;
	case 0x2005: dwDI = 0x0204FF00;break;
	case 0x2006: dwDI = 0x0205FF00;break;
	case 0x200A: dwDI = 0x0206FF00;break;
	case 0x4000: return 0x04000101;
	case 0x1010: dwDI = 0x0101FF00;break;
	case 0x1020: dwDI = 0x0102FF00;break;
	case 0x1030: dwDI = 0x0103FF00;break;
	case 0x1040: dwDI = 0x0104FF00;break;
	default: return dwDI;
	}

	if(index)
	{
		if (objOAD.value == 0x04020120)//零线电流
			return 0x02800001;
		if((wOI != 0x2000)&&(wOI != 0x2001))
			index -= 1;

		dwDI &= 0xFFFF00FF;
		dwDI |= (index<<8);
	}
	return dwDI;
}

DAR ProxyRequestDeal645(uint8 byType,TProxyReqInfo *pProxyReqInfo)
{
uint16 wRxLen=0,num,i,j,k;
uint16 wData,wDataLen = 0;
uint32 dwDI,dwData;
TMetCfg_Base cfg={0};
uint8 RxBuf[256];
uint8 *pBuf = RxBuf;
uint8 byDTtype,byDILen;
TTime t_met_time = {0};
uint8 * pUpAPDU = pProxyReqInfo->pRxData;
int32 ltmp;
short stmp;
DATETIME_S tmpTime;

	//1、组下行包
	switch(byType)
	{
	case 1: //代理读取若干个服务器的若干个对象属性请求
		break;
	default:
		return dar_temporary_failure;
	}

	sys_GetMPCfg(pProxyReqInfo->wMPReqNo,&cfg);
	for(i=0;i<pProxyReqInfo->wNum;i++)
	{
		uint8 *poad;
		OAD obj_oad;
		uint8 index;

		poad = (uint8*)&pProxyReqInfo->pTxData[i*4];
		obj_oad.value = MDW(poad[0],poad[1],poad[2],poad[3]);//*poad;

		dwDI = OAD2DataID(obj_oad);
		index = LLBYTE(obj_oad.value);
		memcpy(&pUpAPDU[wDataLen],&pProxyReqInfo->pTxData[i*4],4);
		wDataLen += 4;
		if (dwDI==0)
		{
			pUpAPDU[wDataLen++] = 0;
			pUpAPDU[wDataLen++] = dar_object_unavailable;
			continue;
		}
		else if (dwDI == 0x04000101)
			num = 2;
		else
			num = 1;

		for (j=0;j<num;j++)
		{//为了读日期时间 循环两次
			if( mpReadMeterData(&cfg,(uint32)(dwDI+j),RxBuf,&wRxLen,FALSE) )
			{
				if(wRxLen==0)
				{
					pUpAPDU[wDataLen++] = 0;
					pUpAPDU[wDataLen++] = dar_read_write_denied;
					break;
				}
				switch(HIWORD(obj_oad.value))
				{
				case 0x0010:
				case 0x0020:
				case 0x0050:
				case 0x0060:
				case 0x0070:
				case 0x0080:
					byDILen	 = 4;
					byDTtype = dt_double_long_unsigned;
					break;
				case 0x0000:
				case 0x0030:
				case 0x0040:
					byDILen = 4;
					byDTtype = dt_double_long;
					break;
				case 0x2000:
					byDILen = 2;
					byDTtype = dt_long_unsigned;
					break;
				case 0x2001:
				case 0x2004:
				case 0x2005:
				case 0x2006:
					byDILen = 3;
					byDTtype = dt_double_long;
					break;
				case 0x200A:
					byDILen = 2;
					byDTtype = dt_long;
					break;
				case 0x4000:
					byDILen = 0;
					if(j==0)
					{
						t_met_time.Day = Bcd2Bin(RxBuf[1]);
						t_met_time.Mon = Bcd2Bin(RxBuf[2]);
						t_met_time.wYear = Bcd2Bin(RxBuf[3])+2000;
					}
					else if (j==1)
					{
						t_met_time.Sec = Bcd2Bin(RxBuf[0]);
						t_met_time.Min = Bcd2Bin(RxBuf[1]);
						t_met_time.Hour= Bcd2Bin(RxBuf[2]);
						pUpAPDU[wDataLen++] = 1;
						pUpAPDU[wDataLen++] = dt_datetime_s;
						DATETIME_S_Time(&tmpTime,&t_met_time,TD21);
						wDataLen += gdw698buf_DATETIME_S(&pUpAPDU[wDataLen],&tmpTime,TD21);
					}
					break;
				case 0x1010:
				case 0x1020:
					byDILen = 8; byDTtype = dt_double_long_unsigned; break;
				case 0x1030:
				case 0x1040:
					byDILen = 8; byDTtype = dt_double_long; break;
				default:
					byDILen = 0;
					break;
				}
				if (byDILen)
				{
					pUpAPDU[wDataLen++] = 1;
					pBuf = RxBuf;
					if ((index == 0)&&((obj_oad.value) != 0x20010400))
					{
						pUpAPDU[wDataLen++] = dt_array;
						pUpAPDU[wDataLen++] = (uint8)(wRxLen/byDILen);
					}

					for(k=0; (k<wRxLen/byDILen); k++)
					{
						switch(byDILen)
						{
						case 2:
							if(byDTtype == dt_long_unsigned)
							{//电压
								wData = MW(pBuf[1],pBuf[0]);
								if (IsBCD(wData))
								{
									wData = WBcd2Bin(wData);
									pUpAPDU[wDataLen++] = byDTtype;
									wDataLen += gdw698Buf_long_unsigned(&pUpAPDU[wDataLen],&wData,TD21);
								}
								else
									pUpAPDU[wDataLen++] = dt_null;
							}
							else if(byDTtype == dt_long)
							{//功率因数
								wData = MW((uint8)(pBuf[1]&0x7f),pBuf[0]);
								if (IsBCD(wData))
								{
									wData = WBcd2Bin(wData);
									if(pBuf[1]&0x80)	//取符号
										stmp = (short)(0l-wData);
									else
										stmp = (short)wData;
									pUpAPDU[wDataLen++] = byDTtype;
									wDataLen += gdw698Buf_long(&pUpAPDU[wDataLen],&stmp,TD21);
								}
								else
									pUpAPDU[wDataLen++] = dt_null;
							}
							break;
						case 3://电流、有功、无功
							dwData = MDW(0,(uint8)(pBuf[2]&0x7f),pBuf[1],pBuf[0]);
							if (IsBCD(dwData))
							{
								dwData = DWBcd2Bin(dwData);
								if(pBuf[2]&0x80)//取符号
									ltmp= (int32)(0l-dwData);
								else
									ltmp = (int32)dwData;
								pUpAPDU[wDataLen++] = byDTtype;
								wDataLen += gdw698Buf_double_long(&pUpAPDU[wDataLen],&ltmp,TD21);
							}
							else
								pUpAPDU[wDataLen++] = dt_null;
							break;
						case 4:
							dwData = MDW(pBuf[3],pBuf[2],pBuf[1],pBuf[0]);
							if((dwDI==0x0003FF00) || (dwDI==0x0004FF00))
							{
								if(pBuf[3]&BIT7)
									dwData = MDW((uint8)(pBuf[3]&0x7F),pBuf[2],pBuf[1],pBuf[0]);
							}
							if (IsBCD(dwData))
							{
								dwData = DWBcd2Bin(dwData);
								pUpAPDU[wDataLen++] = byDTtype;
								if((dwDI==0x0003FF00) || (dwDI==0x0004FF00) || (dwDI==0x0000FF00))
								{
									int32 ntemp;
									if(pBuf[3]&BIT7)
										ntemp = (int32)(0-dwData);
									else
										ntemp = (int32)dwData;
									wDataLen += gdw698Buf_double_long(&pUpAPDU[wDataLen],&ntemp,TD21);
								}
								else
									wDataLen += gdw698Buf_double_long_unsigned(&pUpAPDU[wDataLen],&dwData,TD21);
							}
							else
								pUpAPDU[wDataLen++] = dt_null;
							break;
						case 8:
							pUpAPDU[wDataLen++] = dt_structure;
							pUpAPDU[wDataLen++] = 2;
							dwData = MDW(0,pBuf[2],pBuf[1],pBuf[0]);
							if((dwDI==0x0103FF00)||(dwDI==0x0104FF00))
							{
								if(pBuf[2]&BIT7)
									dwData = MDW(0,(uint8)(pBuf[2]&0x7F),pBuf[1],pBuf[0]);
							}
							if(IsBCD(dwData))
							{
								dwData = DWBcd2Bin(dwData);
								pUpAPDU[wDataLen++] = byDTtype;
								if((dwDI==0x0103FF00) || (dwDI==0x0104FF00))
								{
									int32 ntemp;
									if(pBuf[2]&BIT7)
										ntemp = (int32)(0-dwData);
									else
										ntemp = (int32)dwData;
									wDataLen += gdw698Buf_double_long(&pUpAPDU[wDataLen],&ntemp,TD21);
								}
								else
									wDataLen += gdw698Buf_double_long_unsigned(&pUpAPDU[wDataLen],&dwData,TD21);
							}
							else
								pUpAPDU[wDataLen++] = dt_null;
							t_met_time.Min = Bcd2Bin(pBuf[3]);
							t_met_time.Hour= Bcd2Bin(pBuf[4]);
							t_met_time.Day = Bcd2Bin(pBuf[5]);
							t_met_time.Mon = Bcd2Bin(pBuf[6]);
							t_met_time.wYear = 2000 + Bcd2Bin(pBuf[7]);
							pUpAPDU[wDataLen++] = dt_datetime_s;
							DATETIME_S_Time(&tmpTime,&t_met_time,TD21);
							wDataLen += gdw698buf_DATETIME_S(&pUpAPDU[wDataLen],&tmpTime,TD21);
							break;
						}
						pBuf += byDILen;
					}
				}
				else if (num == 1)
				{
					pUpAPDU[wDataLen++] = 0;
					pUpAPDU[wDataLen++] = dar_other_reason;
				}
			}
			else
			{
				pUpAPDU[wDataLen++] = 0;
				pUpAPDU[wDataLen++] = dar_request_timeout;
				break;//第一帧失败 直接跳出
			}
		}
	}
	pProxyReqInfo->wRealRxLen	= wDataLen;
	return dar_success;
}

DAR ProxyRequestDeal188(TProxyReqInfo *pProxyReqInfo)
{
uint16 wRxLen=0,i,j;
uint16 wDataLen = 0;
uint32 dwDI,dwData;
OOP_METER_T metercfg={0};
TMetCfg_Base cfg={0};
uint8 RxBuf[256];
uint8 *pBuf = RxBuf;
uint8 byOffset,byClass;
uint8 *poad;
uint32 oad;
uint8 index;
uint8 *pUpAPDU = pProxyReqInfo->pRxData;

	if( !GetMP698Para(pProxyReqInfo->wMPReqNo,&metercfg) )
		return dar_read_write_denied;
	if( !(metercfg.annex.annexObj[0].oad.value==0x40360200) )
		return dar_read_write_denied;
	byClass = metercfg.annex.annexObj[0].value[2];
	sys_GetMPCfg(pProxyReqInfo->wMPReqNo,&cfg);
	dwDI = 0x1F90;
	for(i=0;i<pProxyReqInfo->wNum;i++)
	{	
		poad = (uint8*)&pProxyReqInfo->pTxData[i*4];
		oad = MDW(poad[0],poad[1],poad[2],poad[3]);
		memcpy(&pUpAPDU[wDataLen],&pProxyReqInfo->pTxData[i*4],4);
		wDataLen += 4;
		if(_mpRead188MeterData(&cfg,dwDI,byClass,RxBuf,&wRxLen))
		{
			if(wRxLen==0)
			{
				pUpAPDU[wDataLen++] = 0;
				pUpAPDU[wDataLen++] = dar_read_write_denied;
				break;
			}
			pBuf = RxBuf;
			index = HLBYTE(oad);
			switch(HIWORD(oad))
			{
			case 0x2500:
				if(byClass==0x20)
					byOffset = 23;
				else
					byOffset = 3;
				break;
			case 0x2501:
			case 0x2502: byOffset = 3;  break;
			case 0x2503: byOffset = 13; break;
			case 0x2504: byOffset = 34; break;
			case 0x2505: byOffset = 28; break;
			case 0x2506:
				if(byClass==0x20)
					byOffset = 44;
				else
					byOffset = 20;
				break;
			default: byOffset = 0;break;
			}
			if(byOffset)
			{
				pUpAPDU[wDataLen++] = 1;
				pBuf += byOffset;
				switch(index)
				{
				case 0://累计水热流量
				case 1:
					if(byClass==0x20)//热表数据单位可能在前,也可能在后
						dwData = MDW(pBuf[4],pBuf[3],pBuf[2],pBuf[1]);
					else
						dwData = MDW(pBuf[3],pBuf[2],pBuf[1],pBuf[0]);
					if(IsBCD(dwData))
					{
						dwData = DWBcd2Bin(dwData)*100;
						pUpAPDU[wDataLen++] = dt_double_long_unsigned;
						wDataLen += gdw698Buf_double_long_unsigned(&pUpAPDU[wDataLen],&dwData,TD21);
					}
					else
						pUpAPDU[wDataLen++] = dt_null;
					break;
				case 2:
				case 3:
					if(byClass==0x20)
					{
						dwData = MDW(pBuf[4],pBuf[3],pBuf[2],pBuf[1]);
						if(IsBCD(dwData))
						{
							dwData = DWBcd2Bin(dwData);
							pUpAPDU[wDataLen++] = dt_double_long_unsigned;
							wDataLen += gdw698Buf_double_long_unsigned(&pUpAPDU[wDataLen],&dwData,TD21);
						}
						else
							pUpAPDU[wDataLen++] = dt_null;
					}
					else
						pUpAPDU[wDataLen++] = dt_null;
					break;
				case 4://累计工作时间
					if(byClass==0x20)
					{
						dwData = MDW(0,pBuf[2],pBuf[1],pBuf[0]);
						if (IsBCD(dwData))
						{
							dwData = DWBcd2Bin(dwData);
							pUpAPDU[wDataLen++] = dt_double_long_unsigned;
							wDataLen += gdw698Buf_double_long_unsigned(&pUpAPDU[wDataLen],&dwData,TD21);
						}
						else
							pUpAPDU[wDataLen++] = dt_null;
					}
					else
						pUpAPDU[wDataLen++] = dt_null;
					break;
				case 5://温度
					pUpAPDU[wDataLen++] = dt_structure;
					pUpAPDU[wDataLen++] = 2;
					if(byClass==0x20)
					{
						for(j=0;j<2;j++)
						{
							dwData = MDW(0,pBuf[2],pBuf[1],pBuf[0]);
							if(IsBCD(dwData))
							{
								dwData = DWBcd2Bin(dwData);
								pUpAPDU[wDataLen++] = dt_double_long_unsigned;
								wDataLen += gdw698Buf_double_long_unsigned(&pUpAPDU[wDataLen],&dwData,TD21);
							}
							else
								pUpAPDU[wDataLen++] = dt_null;
							pBuf += 3;
						}
					}
					else
					{
						pUpAPDU[wDataLen++] = dt_null;
						pUpAPDU[wDataLen++] = dt_null;
					}
					break;
				case 6://ST
					pUpAPDU[wDataLen++] = dt_structure;
					pUpAPDU[wDataLen++] = 2;
					pUpAPDU[wDataLen++] = dt_enum;
					if((pBuf[0]&0x03)==2)
						pUpAPDU[wDataLen++] = dt_null;
					else
						pUpAPDU[wDataLen++] = pBuf[0]&0x03;
					pUpAPDU[wDataLen++] = dt_enum;
					pUpAPDU[wDataLen++] = (pBuf[0]>>2)&BIT0;
					break;
				}
			}
			else
			{
				pUpAPDU[wDataLen++] = 0;
				pUpAPDU[wDataLen++] = dar_other_reason;
			}
		}
		else
		{
			pUpAPDU[wDataLen++] = 0;
			pUpAPDU[wDataLen++] = dar_request_timeout;
		}
	}
	pProxyReqInfo->wRealRxLen	= wDataLen;
	return dar_success;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : Rx_ProxyGetRequestList
//	函数功能 : 代理读取若干个服务器的若干个对象属性
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2017年7月6日
//	返 回 值 : void
//	参数说明 : uint8 *pData
///////////////////////////////////////////////////////////////
void Rx_ProxyGetRequestList(uint8 *pData,TRxAPDU *pRxApdu)
{
uint32 dwTimeCount=GetMSecs();
uint32 dwLen=0,dwNum,i,dwNum2,j,tx_data_len=0,old_tx_len;
uint32 dwMaxTxApdu;
uint16 wTimeOut,fmdelay,wMPSeqNo;
TSA sa;
TProxyResponsePara para={0};
uint8 byTimeOut=0,byAddrErr,byTimeOut2;
//.OAD oadd;
uint8 *pTxData;
DAR ar;
uint32 dwTmp;

	para.PIID	= pRxApdu->byPIID;
	dwMaxTxApdu	= getTxApduLen(GetTx(),0);
	pTxData	= gdw698_malloc(dwMaxTxApdu);
	if(NULL != pTxData)
	{
		dwLen++;	//跳过PIID
		dwLen	+= gdw698Buf_long_unsigned(&pData[dwLen],&wTimeOut,TD12);
		dwLen	+= gdw698Buf_Num(&pData[dwLen],&dwNum,TD12);
		for(i=0;i<dwNum;i++)
		{
			dwLen	+= gdw698buf_TSA(&pData[dwLen],&sa,TD12,TRUE);
			dwLen	+= gdw698Buf_long_unsigned(&pData[dwLen],&fmdelay,TD12);
			dwLen	+= gdw698Buf_Num(&pData[dwLen],&dwNum2,TD12);
			//防止填充数据太长，回退准备
			old_tx_len	= tx_data_len;
			tx_data_len	+= gdw698buf_TSA(&pTxData[tx_data_len],&sa,TD21,TRUE);
			tx_data_len	+= gdw698Buf_Num(&pTxData[tx_data_len],&dwNum2,TD21);
			if(((pRxApdu->byCtrl & (BIT4 | BIT0)) == (BIT4 | BIT0))
				||((pRxApdu->byCtrl&BIT4) == 0))
			{
				if(TSA2MPSeqNo(&sa,0,&wMPSeqNo))
					byAddrErr	= 0;
				else
					byAddrErr	= 1;
			}
			else
				byAddrErr	= 2;
			byTimeOut2	= 0;
			if(byTimeOut == 0)
			{//判断系统是否已超时
				if((uint32)(GetMSecs()-dwTimeCount) >= (uint32)(wTimeOut*1000))//判断整帧是否超时
					byTimeOut	= 1;
				if(byAddrErr == 0)
				{//透传
					TProxyReqInfo Info={0};
					TMetCfg_Base cfg ={0};

					Info.char_timeout_msec	= 500;
					Info.fm_timeOut_sec	= fmdelay;
					if(Info.fm_timeOut_sec > 60)
						Info.fm_timeOut_sec	= 60;
					Info.wNum		= (uint16)dwNum2;
					Info.pRxData	= &pTxData[tx_data_len];
					Info.pTxData	= &pData[dwLen];
					Info.wMPReqNo	= wMPSeqNo;
					sys_GetMPCfg(wMPSeqNo,&cfg);
					//ProxyRequestDeal(1,&Info);
					if(cfg.byProtocolNo == 3)
						ar	= ProxyRequestDeal(1,&Info);
					else if(cfg.byProtocolNo==4)
						ar = ProxyRequestDeal188(&Info);
					else
						ar	= ProxyRequestDeal645(1,&Info);
					if(ar == dar_success)
					{
						tx_data_len	+= Info.wRealRxLen;
						if(tx_data_len >= (dwMaxTxApdu-MAX_OBJ_DATA_LEN))
						{
							tx_data_len	= old_tx_len;
							break;
						}
						//正常
						for(j=0;(j<dwNum2);j++)
						{
						    dwLen	+= gdw698buf_OAD(&pData[dwLen],&dwTmp,TD12);
						    //.oadd.value  = dwTmp;
						}
						continue;
					}
					else
						byTimeOut2	= 1;
				}
			}
			//异常
			for(j=0;(j<dwNum2);j++)
			{

				dwLen	+= gdw698buf_OAD(&pData[dwLen],&dwTmp,TD12);
				//.oadd.value  = dwTmp;
				tx_data_len	+= gdw698buf_OAD(&pTxData[tx_data_len],&dwTmp,TD21);
				if(byTimeOut || byTimeOut2)
				{//1、判整体超时,单帧超时
					ar	= dar_request_timeout;
				}
				else if(byAddrErr == 2)
					ar	= dar_timeflag_invalid;
				else//地址错误处理
					ar	= dar_address_exception;
				pTxData[tx_data_len++]	= 0;
				tx_data_len	+= gdw698buf_DAR(&pTxData[tx_data_len],&ar,TD21);
			}
		}
		if(i)
		{
			para.wNum	= (uint16)i;
			para.pTxBuff= pTxData;
			para.wBufLen= (uint16)tx_data_len;
			ProxyResponse(1,&para);
		}
		gdw698_free(pTxData);
	}
}

void Rx_ProxyGetRequestRecord(uint8 *pData,TRxAPDU *pRxApdu)
{
uint32 dwLen=0,dwNum,tx_data_len=0,dwTmpLen,dwMaxTxApdu;
uint16 wMPSeqNo,wTimeOut;
TSA sa;
RSD rsdd;
uint8 *pRCSD;
TProxyResponsePara para={0};
uint8 byAddrErr,byTimeOut2;
OAD oadd;
uint8 *pTxData;
DAR ar;
uint32 dwTmp;

	para.PIID	= pRxApdu->byPIID;
	dwMaxTxApdu	= getTxApduLen(GetTx(),0);
	pTxData	= gdw698_malloc(dwMaxTxApdu);
	if(NULL != pTxData)
	{
		dwLen++;	//跳过PIID
		dwLen	+= gdw698Buf_long_unsigned(&pData[dwLen],&wTimeOut,TD12);
		dwLen	+= gdw698buf_TSA(&pData[dwLen],&sa,TD12,TRUE);
		dwNum	= gdw698buf_OAD(&pData[dwLen],&dwTmp,TD12);
		oadd.value  = dwTmp;
		dwNum	+= gdw698buf_RSD(&pData[dwLen+dwNum],&rsdd,TD12);
		pRCSD	= &pData[dwLen+dwNum];
		dwTmpLen	= objGetDataLen(dt_RCSD,&pData[dwLen+dwNum],MAX_NUM_NEST);
		dwNum	+= dwTmpLen;

		tx_data_len	+= gdw698buf_TSA(&pTxData[tx_data_len],&sa,TD21,TRUE);
		if(((pRxApdu->byCtrl & (BIT4 | BIT0)) == (BIT4 | BIT0))
			||((pRxApdu->byCtrl&BIT4) == 0))
		{
			if(TSA2MPSeqNo(&sa,0,&wMPSeqNo))
				byAddrErr	= 0;
			else
				byAddrErr	= 1;
		}
		else
			byAddrErr	= 2;
		byTimeOut2	= 0;
		if(byAddrErr == 0)
		{//透传
			TProxyReqInfo Info={0};
			Info.char_timeout_msec	= 500;
			Info.fm_timeOut_sec	= wTimeOut;
			if(Info.fm_timeOut_sec > 60)
				Info.fm_timeOut_sec	= 60;
			Info.pRxData	= &pTxData[tx_data_len];
			Info.pTxData	= &pData[dwLen];
			Info.wMPReqNo	= wMPSeqNo;
			ar	= ProxyRequestDeal(2,&Info);
			if(ar == dar_success)
			{
				tx_data_len	+= Info.wRealRxLen;
				//正常
			}
			else
				byTimeOut2	= 1;
		}
		//异常
		if(byTimeOut2 | byAddrErr)
		{
			tx_data_len	+= gdw698buf_OAD(&pTxData[tx_data_len],&oadd.value,TD21);
			memcpy(&pTxData[tx_data_len],pRCSD,dwTmpLen);
			tx_data_len	+= dwTmpLen;
			if(byTimeOut2)
			{//1、判整体超时,单帧超时
				ar	= dar_request_timeout;
			}
			else if(byAddrErr == 2)
				ar	= dar_timeflag_invalid;
			else//地址错误处理
				ar	= dar_address_exception;
			pTxData[tx_data_len++]	= 0;
			tx_data_len	+= gdw698buf_DAR(&pTxData[tx_data_len],&ar,TD21);
		}
		para.wNum	= 0;
		para.pTxBuff= pTxData;
		para.wBufLen= (uint16)tx_data_len;
		ProxyResponse(2,&para);
		gdw698_free(pTxData);
	}
}

void Rx_ProxySetRequestList(uint8 *pData,TRxAPDU *pRxApdu)
{
uint32 dwTimeCount=GetMSecs();
uint32 dwLen=0,dwNum,i,dwNum2,j,tx_data_len=0,old_tx_len,dwMaxTxApdu;
uint16 wMPSeqNo,fmdelay,wTimeOut;
TSA sa;
TProxyResponsePara para={0};
uint8 byTimeOut=0,byAddrErr,byTimeOut2;
OAD oadd;
uint8 *pTxData;
DAR ar;

	para.PIID	= pRxApdu->byPIID;
	dwMaxTxApdu	= getTxApduLen(GetTx(),0);
	pTxData	= gdw698_malloc(dwMaxTxApdu);
	if(NULL != pTxData)
	{
		dwLen++;	//跳过PIID
		dwLen	+= gdw698Buf_long_unsigned(&pData[dwLen],&wTimeOut,TD12);
		dwLen	+= gdw698Buf_Num(&pData[dwLen],&dwNum,TD12);
		for(i=0;i<dwNum;i++)
		{
			dwLen	+= gdw698buf_TSA(&pData[dwLen],&sa,TD12,TRUE);
			dwLen	+= gdw698Buf_long_unsigned(&pData[dwLen],&fmdelay,TD12);
			dwLen	+= gdw698Buf_Num(&pData[dwLen],&dwNum2,TD12);
			//防止填充数据太长，回退准备
			old_tx_len	= tx_data_len;
			tx_data_len	+= gdw698buf_TSA(&pTxData[tx_data_len],&sa,TD21,TRUE);
			tx_data_len	+= gdw698Buf_Num(&pTxData[tx_data_len],&dwNum2,TD21);
			if(((pRxApdu->byCtrl & (BIT4 | BIT0)) == (BIT4 | BIT0))
				||((pRxApdu->byCtrl&BIT4) == 0))
			{
				if(TSA2MPSeqNo(&sa,0,&wMPSeqNo))
					byAddrErr	= 0;
				else
					byAddrErr	= 1;
			}
			else
				byAddrErr	= 2;
			byTimeOut2	= 0;
			if(byTimeOut == 0)
			{
				if((uint32)(GetMSecs()-dwTimeCount) >= (uint32)(wTimeOut*1000))
					byTimeOut	= 1;
				if(byAddrErr == 0)
				{//透传
					TProxyReqInfo Info={0};
					Info.char_timeout_msec	= 500;
					Info.fm_timeOut_sec	= fmdelay;
					if(Info.fm_timeOut_sec > 60)
						Info.fm_timeOut_sec	= 60;
					Info.pRxData	= &pTxData[tx_data_len];
					Info.pTxData	= &pData[dwLen];
					Info.wMPReqNo	= wMPSeqNo;
					Info.wNum	= (uint16)dwNum2;
					ar	= ProxyRequestDeal(3,&Info);
					if(ar == dar_success)
					{
						tx_data_len	+= Info.wRealRxLen;
						if(tx_data_len >= (uint32)(dwMaxTxApdu-MAX_OBJ_DATA_LEN))
						{
							tx_data_len	= old_tx_len;
							break;
						}
						//正常
						for(j=0;(j<dwNum2);j++)
						{
							dwLen	+= objGetDataLen(dt_OAD,&pData[dwLen],MAX_NUM_NEST);
							dwLen	+= objGetDataLen((OBJ_DATA_TYPE)pData[dwLen],&pData[dwLen+1],MAX_NUM_NEST)+1;
						}
						continue;
					}
					else
						byTimeOut2	= 1;
				}
			}
			//异常
			for(j=0;(j<dwNum2);j++)
			{
				dwLen	+= gdw698buf_OAD(&pData[dwLen],&oadd.value,TD12);
				tx_data_len	+= gdw698buf_OAD(&pTxData[tx_data_len],&oadd.value,TD21);
				if(byTimeOut || byTimeOut2)
				{//1、判整体超时,单帧超时
					ar	= dar_request_timeout;
				}
				else if(byAddrErr == 2)
					ar	= dar_timeflag_invalid;
				else //.if(byAddrErr)	//地址错误处理
					ar	= dar_address_exception;
				tx_data_len	+= gdw698buf_DAR(&pTxData[tx_data_len],&ar,TD21);
				dwLen	+= objGetDataLen((OBJ_DATA_TYPE)pData[dwLen],&pData[dwLen+1],MAX_NUM_NEST)+1;
			}
			if(j < dwNum2)
			{//缓冲区无法承载一组OADs
				tx_data_len	= old_tx_len;
				break;
			}
		}
		if(i)
		{
			para.wNum	= (uint16)i;
			para.pTxBuff= pTxData;
			para.wBufLen= (uint16)tx_data_len;
			ProxyResponse(3,&para);
		}
		gdw698_free(pTxData);
	}
}

void Rx_ProxySetThenGetRequestList(uint8 *pData,TRxAPDU *pRxApdu)
{
uint32 dwTimeCount=GetMSecs();
uint32 dwLen=0,dwNum,i,dwNum2,j,tx_data_len=0,old_tx_len,dwMaxTxApdu;
uint16 wMPSeqNo,fmdelay,wTimeOut;
TSA sa;
TProxyResponsePara para={0};
uint8 byTimeOut=0,byAddrErr,byTimeOut2;
OAD oadd;
uint8 *pTxData;
DAR ar;

	para.PIID	= pRxApdu->byPIID;
	dwMaxTxApdu	= getTxApduLen(GetTx(),0);
	pTxData	= gdw698_malloc(dwMaxTxApdu);
	if(NULL == pTxData)
		return;
	dwLen++;	//跳过PIID
	dwLen	+= gdw698Buf_long_unsigned(&pData[dwLen],&wTimeOut,TD12);
	dwLen	+= gdw698Buf_Num(&pData[dwLen],&dwNum,TD12);
	for(i=0;i<dwNum;i++)
	{
		dwLen	+= gdw698buf_TSA(&pData[dwLen],&sa,TD12,TRUE);
		dwLen	+= gdw698Buf_long_unsigned(&pData[dwLen],&fmdelay,TD12);
		dwLen	+= gdw698Buf_Num(&pData[dwLen],&dwNum2,TD12);
		//防止填充数据太长，回退准备
		old_tx_len	= tx_data_len;
		tx_data_len	+= gdw698buf_TSA(&pTxData[tx_data_len],&sa,TD21,TRUE);
		tx_data_len	+= gdw698Buf_Num(&pTxData[tx_data_len],&dwNum2,TD21);
		if(((pRxApdu->byCtrl & (BIT4 | BIT0)) == (BIT4 | BIT0))
			||((pRxApdu->byCtrl&BIT4) == 0))
		{
			if(TSA2MPSeqNo(&sa,0,&wMPSeqNo))
				byAddrErr	= 0;
			else
				byAddrErr	= 1;
		}
		else
			byAddrErr	= 2;
		byTimeOut2	= 0;
		if(byTimeOut == 0)
		{
			if((uint32)(GetMSecs()-dwTimeCount) >= (uint32)(wTimeOut*1000))
				byTimeOut	= 1;
			if(byAddrErr == 0)
			{//透传
				TProxyReqInfo Info={0};
				Info.char_timeout_msec	= 500;
				Info.fm_timeOut_sec	= fmdelay;
				if(Info.fm_timeOut_sec > 60)
					Info.fm_timeOut_sec	= 60;
				Info.pRxData	= &pTxData[tx_data_len];
				Info.pTxData	= &pData[dwLen];
				Info.wMPReqNo	= wMPSeqNo;
				Info.wNum		= (uint16)dwNum2;
				ar	= ProxyRequestDeal(4,&Info);
				if(ar == dar_success)
				{
					tx_data_len	+= Info.wRealRxLen;
					if(tx_data_len >= (dwMaxTxApdu-MAX_OBJ_DATA_LEN))
					{
						tx_data_len	= old_tx_len;
						break;
					}
					//正常
					for(j=0;(j<dwNum2);j++)
					{
						dwLen	+= objGetDataLen(dt_OAD,&pData[dwLen],MAX_NUM_NEST);
						dwLen	+= objGetDataLen((OBJ_DATA_TYPE)pData[dwLen],&pData[dwLen+1],MAX_NUM_NEST)+1;
						dwLen	+= objGetDataLen(dt_OAD,&pData[dwLen],MAX_NUM_NEST);
						dwLen	+= objGetDataLen(dt_unsigned,&pData[dwLen],MAX_NUM_NEST);
					}
					continue;
				}
				else
					byTimeOut2	= 1;
			}
		}
		//异常
		for(j=0;(j<dwNum2);j++)
		{
			dwLen	+= gdw698buf_OAD(&pData[dwLen],&oadd.value,TD12);
			dwLen	+= objGetDataLen((OBJ_DATA_TYPE)pData[dwLen],&pData[dwLen+1],MAX_NUM_NEST)+1;
			tx_data_len	+= gdw698buf_OAD(&pTxData[tx_data_len],&oadd.value,TD21);
			dwLen	+= gdw698buf_OAD(&pData[dwLen],&oadd.value,TD12);
			dwLen	+= objGetDataLen(dt_unsigned,&pData[dwLen],MAX_NUM_NEST);
			if(byTimeOut || byTimeOut2)
			{//1、判整体超时,单帧超时
				ar	= dar_request_timeout;
			}
			else if(byAddrErr == 2)
				ar	= dar_timeflag_invalid;
			else //.if(byAddrErr)			//地址错误处理
				ar	= dar_address_exception;
			tx_data_len	+= gdw698buf_DAR(&pTxData[tx_data_len],&ar,TD21);
			tx_data_len	+= gdw698buf_OAD(&pTxData[tx_data_len],&oadd.value,TD21);
			pTxData[tx_data_len++]	= 0;
			tx_data_len	+= gdw698buf_DAR(&pTxData[tx_data_len],&ar,TD21);
		}
		if(j < dwNum2)
		{//缓冲区无法承载一组OADs
			tx_data_len	= old_tx_len;
			break;
		}
	}
	if(i)
	{
		para.wNum	= (uint16)i;
		para.pTxBuff= pTxData;
		para.wBufLen= (uint16)tx_data_len;
		ProxyResponse(4,&para);
	}
	gdw698_free(pTxData);
}

void Rx_ProxyActionRequestList(uint8 *pData,TRxAPDU *pRxApdu)
{
uint32 dwTimeCount=GetMSecs();
uint32 dwLen=0,dwNum,i,dwNum2,j,tx_data_len=0,old_tx_len,dwMaxTxApdu;
uint16 wMPSeqNo,fmdelay,wTimeOut;
TSA sa;
TProxyResponsePara para={0};
uint8 byTimeOut=0,byAddrErr,byTimeOut2;
OMD omdd;
uint8 *pTxData;
DAR ar;

	para.PIID	= pRxApdu->byPIID;
	dwMaxTxApdu	= getTxApduLen(GetTx(),0);
	pTxData	= gdw698_malloc(dwMaxTxApdu);
	if(NULL != pTxData)
	{
		dwLen++;	//跳过PIID
		dwLen	+= gdw698Buf_long_unsigned(&pData[dwLen],&wTimeOut,TD12);
		dwLen	+= gdw698Buf_Num(&pData[dwLen],&dwNum,TD12);
		for(i=0;i<dwNum;i++)
		{
			dwLen	+= gdw698buf_TSA(&pData[dwLen],&sa,TD12,TRUE);
			dwLen	+= gdw698Buf_long_unsigned(&pData[dwLen],&fmdelay,TD12);
			dwLen	+= gdw698Buf_Num(&pData[dwLen],&dwNum2,TD12);
			//防止填充数据太长，回退准备
			old_tx_len	= tx_data_len;
			tx_data_len	+= gdw698buf_TSA(&pTxData[tx_data_len],&sa,TD21,TRUE);
			tx_data_len	+= gdw698Buf_Num(&pTxData[tx_data_len],&dwNum2,TD21);
			if(((pRxApdu->byCtrl & (BIT4 | BIT0)) == (BIT4 | BIT0))
				||((pRxApdu->byCtrl&BIT4) == 0))
			{
				if(TSA2MPSeqNo(&sa,0,&wMPSeqNo))
					byAddrErr	= 0;
				else
					byAddrErr	= 1;
			}
			else
				byAddrErr	= 2;
			byTimeOut2	= 0;
			if(byTimeOut == 0)
			{
				if((uint32)(GetMSecs()-dwTimeCount) >= (uint32)(wTimeOut*1000))
					byTimeOut	= 1;
				if(byAddrErr == 0)
				{//透传
					TProxyReqInfo Info={0};
					Info.char_timeout_msec	= 500;
					Info.fm_timeOut_sec	= fmdelay;
					if(Info.fm_timeOut_sec > 60)
						Info.fm_timeOut_sec	= 60;
					Info.pRxData	= &pTxData[tx_data_len];
					Info.pTxData	= &pData[dwLen];
					Info.wMPReqNo	= wMPSeqNo;
					Info.wNum		= (uint16)dwNum2;
					ar	= ProxyRequestDeal(5,&Info);
					if(ar == dar_success)
					{
						tx_data_len	+= Info.wRealRxLen;
						if(tx_data_len >= (uint32)(dwMaxTxApdu-MAX_OBJ_DATA_LEN))
						{
							tx_data_len	= old_tx_len;
							break;
						}
						//正常
						for(j=0;(j<dwNum2);j++)
						{
							dwLen	+= objGetDataLen(dt_OMD,&pData[dwLen],MAX_NUM_NEST);
							dwLen	+= objGetDataLen((OBJ_DATA_TYPE)pData[dwLen],&pData[dwLen+1],MAX_NUM_NEST)+1;
						}
						continue;
					}
					else
						byTimeOut2	= 1;
				}
			}
			//异常
			for(j=0;(j<dwNum2);j++)
			{
				dwLen	+= gdw698buf_OMD(&pData[dwLen],&omdd,TD12);
				tx_data_len	+= gdw698buf_OMD(&pTxData[tx_data_len],&omdd,TD21);
				if(byTimeOut || byTimeOut2)
				{//1、判整体超时,单帧超时
					ar	= dar_request_timeout;
				}
				else if(byAddrErr == 2)
					ar	= dar_timeflag_invalid;
				else //.if(byAddrErr)	//地址错误处理
					ar	= dar_address_exception;
				tx_data_len	+= gdw698buf_DAR(&pTxData[tx_data_len],&ar,TD21);
				pTxData[tx_data_len++]	= 0;//无数据
				dwLen	+= objGetDataLen((OBJ_DATA_TYPE)pData[dwLen],&pData[dwLen+1],MAX_NUM_NEST)+1;
				//数据长度判断(超长)
				if(tx_data_len >= (uint32)(dwMaxTxApdu-MAX_OBJ_DATA_LEN))
					break;
			}
			if(j < dwNum2)
			{//缓冲区无法承载一组OADs
				tx_data_len	= old_tx_len;
				break;
			}
		}
		if(i)
		{
			para.wNum	= (uint16)i;
			para.pTxBuff= pTxData;
			para.wBufLen= (uint16)tx_data_len;
			ProxyResponse(5,&para);
		}
		gdw698_free(pTxData);
	}
}

void Rx_ProxyActionThenGetRequestList(uint8 *pData,TRxAPDU *pRxApdu)
{//ok
uint32 dwTimeCount=GetMSecs();
uint32 wLen=0,wNum,i,wNum2,j,tx_data_len=0,old_tx_len,dwMaxTxApdu;
uint16 wMPSeqNo,wTimeOut,fmdelay;
TSA sa;
TProxyResponsePara para={0};
uint8 byTimeOut=0,byAddrErr,byTimeOut2;
OMD omdd;
OAD oadd;
uint8 *pTxData;
DAR ar;

	para.PIID	= pRxApdu->byPIID;
	dwMaxTxApdu	= getTxApduLen(GetTx(),0);//.GetTxMaxApduSize();
	pTxData	= gdw698_malloc(dwMaxTxApdu);
	if(NULL != pTxData)
	{
		wLen++;	//跳过PIID
		wLen	+= gdw698Buf_long_unsigned(&pData[wLen],&wTimeOut,TD12);
		wLen	+= gdw698Buf_Num(&pData[wLen],&wNum,TD12);
		for(i=0;i<wNum;i++)
		{
			wLen	+= gdw698buf_TSA(&pData[wLen],&sa,TD12,TRUE);
			wLen	+= gdw698Buf_long_unsigned(&pData[wLen],&fmdelay,TD12);
			wLen	+= gdw698Buf_Num(&pData[wLen],&wNum2,TD12);
			//防止填充数据太长，回退准备
			old_tx_len	= tx_data_len;
			tx_data_len	+= gdw698buf_TSA(&pTxData[tx_data_len],&sa,TD21,TRUE);
			tx_data_len	+= gdw698Buf_Num(&pTxData[tx_data_len],&wNum2,TD21);
			if(((pRxApdu->byCtrl & (BIT4 | BIT0)) == (BIT4 | BIT0))
				||((pRxApdu->byCtrl&BIT4) == 0))
			{
				if(TSA2MPSeqNo(&sa,0,&wMPSeqNo))
					byAddrErr	= 0;
				else
					byAddrErr	= 1;
			}
			else
				byAddrErr	= 2;
			byTimeOut2	= 0;
			if(byTimeOut == 0)
			{
				if((uint32)(GetMSecs()-dwTimeCount) >= (uint32)(wTimeOut*1000))
					byTimeOut	= 1;
				if(byAddrErr == 0)
				{//透传
					TProxyReqInfo Info={0};
					Info.char_timeout_msec	= 500;
					Info.fm_timeOut_sec	= fmdelay;
					if(Info.fm_timeOut_sec > 60)
						Info.fm_timeOut_sec	= 60;
					Info.pRxData	= &pTxData[tx_data_len];
					Info.pTxData	= &pData[wLen];
					Info.wMPReqNo	= wMPSeqNo;
					Info.wNum		= (uint16)wNum2;
					ar	= ProxyRequestDeal(6,&Info);
					if(ar == dar_success)
					{
						tx_data_len	+= Info.wRealRxLen;
						if(tx_data_len >= (uint32)(dwMaxTxApdu-MAX_OBJ_DATA_LEN))
						{
							tx_data_len	= old_tx_len;
							break;
						}
						//正常
						for(j=0;(j<wNum2);j++)
						{
							wLen	+= objGetDataLen(dt_OMD,&pData[wLen],MAX_NUM_NEST);
							wLen	+= objGetDataLen((OBJ_DATA_TYPE)pData[wLen],&pData[wLen+1],MAX_NUM_NEST)+1;
							wLen	+= objGetDataLen(dt_OAD,&pData[wLen],MAX_NUM_NEST);
							wLen	+= objGetDataLen(dt_unsigned,&pData[wLen],MAX_NUM_NEST);
						}
						continue;
					}
					else
						byTimeOut2	= 1;
				}
			}
			//异常
			for(j=0;(j<wNum2);j++)
			{
				wLen	+= gdw698buf_OMD(&pData[wLen],&omdd,TD12);
				wLen	+= objGetDataLen((OBJ_DATA_TYPE)pData[wLen],&pData[wLen+1],MAX_NUM_NEST)+1;
				tx_data_len	+= gdw698buf_OMD(&pTxData[tx_data_len],&omdd,TD21);
				wLen	+= gdw698buf_OAD(&pData[wLen],&oadd.value,TD12);
				wLen	+= objGetDataLen(dt_unsigned,&pData[wLen],MAX_NUM_NEST);
				if(byTimeOut || byTimeOut2)
				{//1、判整体超时,单帧超时
					ar	= dar_request_timeout;
				}
				else if(byAddrErr == 2)
					ar	= dar_timeflag_invalid;
				else//地址错误处理
					ar	= dar_address_exception;
				tx_data_len	+= gdw698buf_DAR(&pTxData[tx_data_len],&ar,TD21);
				pTxData[tx_data_len++]	= 0;//NULL
				tx_data_len	+= gdw698buf_OAD(&pTxData[tx_data_len],&oadd.value,TD21);
				pTxData[tx_data_len++]	= 0;
				tx_data_len	+= gdw698buf_DAR(&pTxData[tx_data_len],&ar,TD21);
				//数据长度判断(超长)
				if(tx_data_len >= (uint32)(dwMaxTxApdu-MAX_OBJ_DATA_LEN))
					break;
			}
			if(j < wNum2)
			{//缓冲区无法承载一组OADs
				tx_data_len	= old_tx_len;
				break;
			}
		}
		if(i)
		{
			para.wNum	= (uint16)i;
			para.pTxBuff= pTxData;
			para.wBufLen= (uint16)tx_data_len;
			ProxyResponse(6,&para);
		}
		gdw698_free(pTxData);
	}
}

///////////////////////////////////////////////////////////////
//	函 数 名 : Rx_ProxyTransCommandRequest
//	函数功能 : 透明转发数据
//	处理过程 :
//	备    注 : ok
//	作    者 : 蒋剑跃
//	时    间 : 2017年7月6日
//	返 回 值 : void
//	参数说明 : uint8 *pData
///////////////////////////////////////////////////////////////
void Rx_ProxyTransCommandRequest(uint8 *pData,TRxAPDU *pRxApdu)
{
TTrans Trans={0};
uint32 tx_data_len=0,dwLen=0,tmp,dwMaxTxApdu;
uint16 wTmp;
uint8 *pTxData;
uint8 *pRxData;
DAR ar=dar_success;
TProxyResponsePara para={0};
uint32 dwTmp;

	para.PIID	= pRxApdu->byPIID;
	dwMaxTxApdu	= getTxApduLen(GetTx(),0);
	pRxData		= MemAlloc(dwMaxTxApdu);
	if (NULL == pRxData)
		return;

	pTxData	= gdw698_malloc(dwMaxTxApdu);
	if(NULL != pTxData)
	{
		dwLen++;//PIID
		dwLen	+= gdw698buf_OAD(&pData[dwLen],&dwTmp,TD12);
		Trans.portoad.value = dwTmp;
		dwLen	+= gdw698buf_ComDCB(&pData[dwLen],&Trans.commdcb,TD12);
		dwLen	+= gdw698Buf_long_unsigned(&pData[dwLen],&wTmp,TD12);

		if(HIWORD(Trans.portoad.value) == 0xF209)
		{
			if(wTmp > 60)
				wTmp	= 60;
		}
		else if(wTmp > 38)
			wTmp	= 38;

		Trans.dwMaxRxTimeOut	= wTmp*1000;
		dwLen	+= gdw698Buf_long_unsigned(&pData[dwLen],&wTmp,TD12);
		Trans.dwMaxCharTimeOut	= wTmp;
		if(Trans.dwMaxCharTimeOut < 500)
			Trans.dwMaxCharTimeOut = 500;

		dwLen	+= gdw698Buf_Num(&pData[dwLen],&tmp,TD12);
		Trans.pTx	= &pData[dwLen];
		Trans.pRx	= pRxData;
		Trans.wTxLen = (uint16)tmp;
		dwTmp   = Trans.portoad.value;
		tx_data_len	+= gdw698buf_OAD(&pTxData[tx_data_len],&dwTmp,TD21);
		if((((pRxApdu->byCtrl & (BIT4 | BIT0)) == (BIT4 | BIT0))||((pRxApdu->byCtrl&BIT4) == 0))
			&&ComDCBIsValid(&Trans.commdcb))
		{
			Trans.byMode = 1;
			if(TransparentSend(&Trans))
			{
				pTxData[tx_data_len++]	= 1;
				tmp	= Trans.wRxLen;
				tx_data_len	+= gdw698Buf_Num(&pTxData[tx_data_len],&tmp,TD21);
				memcpy(&pTxData[tx_data_len],Trans.pRx,Trans.wRxLen);
				tx_data_len	+= Trans.wRxLen;
			}
			else
			{
				ar	= dar_request_timeout;
			}
		}
		else
		{
			if(!ComDCBIsValid(&Trans.commdcb))
				ar	= dar_other_reason;
			else
				ar	= dar_timeflag_invalid;
		}
		if(ar != dar_success)
		{
			pTxData[tx_data_len++]	= 0;
			tx_data_len	+= gdw698buf_DAR(&pTxData[tx_data_len],&ar,TD21);
		}
		para.pTxBuff	= pTxData;
		para.wBufLen	= (uint16)tx_data_len;
		ProxyResponse(7,&para);
		//.MemFree(Trans.pRx);
		gdw698_free(pTxData);
	}
	MemFree(pRxData);
}


///////////////////////////////////////////////////////////////
//	函 数 名 : Rx_ProxyTransCommandRequest
//	函数功能 : 透明转发数据
//	处理过程 :
//	备    注 : ok
//	作    者 : 蒋剑跃
//	时    间 : 2017年7月6日
//	返 回 值 : void
//	参数说明 : uint8 *pData
///////////////////////////////////////////////////////////////
void Rx_ProxyTransCommandRequest_SD(uint8 *pData,TRxAPDU *pRxApdu)
{
uint32 tx_data_len=0,dwLen=0,tmp,dwMaxTxApdu,tmp2=0,offset=0,tmp3=0;
uint8 *pTxData;
uint8 *pRxData;
DAR ar=dar_success;
TProxyResponsePara para={0};
uint32 dwTmp;

	para.PIID	= pRxApdu->byPIID;
	dwMaxTxApdu	= getTxApduLen(GetTx(),0);
	pRxData		= MemAlloc(dwMaxTxApdu);
	if (NULL == pRxData)
		return;

	pTxData	= gdw698_malloc(dwMaxTxApdu);
	if(NULL != pTxData)
	{
		uint8 eventBuf[1024];
		uint16 wDataLen = 6;
		dwLen++;//PIID
		offset = dwLen;
		tmp2 = gdw698Buf_Num(&pData[dwLen],&tmp,TD12);
		dwLen	+= tmp2;
		for(dwTmp=0;dwTmp<tmp;dwTmp++)
		{
			dwLen += gdw698Buf_Num(&pData[dwLen],&tmp3,TD12);
			dwLen += tmp3;
		}
		if(dwLen>offset)
			tmp2 = dwLen-offset;
		else
			ar	= dar_other_reason;
		eventBuf[0] = HIBYTE(tmp2+wDataLen);
		eventBuf[1] = LOBYTE(tmp2+wDataLen);
		eventBuf[2] = 0xF2;eventBuf[3] = 1;eventBuf[4] = 2;eventBuf[5] = 2;
		if(ar == dar_success)
		{
			memcpy(&eventBuf[wDataLen],&pData[offset],min(tmp2,1000));
			DB_Write_Normal(dwTmp,0xFF100B00,eventBuf,tmp2+wDataLen);	
		}
		{
			tx_data_len	+= gdw698buf_DAR(&pTxData[tx_data_len],&ar,TD21);
		}
		para.pTxBuff	= pTxData;
		para.wBufLen	= (uint16)tx_data_len;
		ProxyResponse(9,&para);
		gdw698_free(pTxData);
	}
	MemFree(pRxData);
}

void rx_Proxy_request(TRxAPDU *pRxApdu)
{
uint8 *pBuf=(uint8*)pRxApdu->hMem;
uint8 choice=pBuf[1];

	pRxApdu->byPIID	= pBuf[2];
	switch(choice)
	{
	case 1: Rx_ProxyGetRequestList(&pBuf[2],pRxApdu);		break;
	case 2: Rx_ProxyGetRequestRecord(&pBuf[2],pRxApdu);		break;
	case 3: Rx_ProxySetRequestList(&pBuf[2],pRxApdu);		break;
	case 4: Rx_ProxySetThenGetRequestList(&pBuf[2],pRxApdu);break;
	case 5: Rx_ProxyActionRequestList(&pBuf[2],pRxApdu);	break;
	case 6: Rx_ProxyActionThenGetRequestList(&pBuf[2],pRxApdu);	break;
	case 7: Rx_ProxyTransCommandRequest(&pBuf[2],pRxApdu);	break;
	case 9: Rx_ProxyTransCommandRequest_SD(&pBuf[2],pRxApdu);	break;
	}
}


