#include "MDLT645_97.h"
#ifdef MD_MDLT645_97

///////////////////////////////////////////////////////////////
//	函 数 名 : Tx_M645_97_Write
//	函数功能 : 
//	处理过程 :
//	备    注 :
//	作    者 : myk
//	时    间 : 2024年2月29日
//	返 回 值 : uint8
//	参数说明 : BOOL bAddPrefix,--是否加入4字节前缀0xFE
//				uint8 byCtrl,
//				uint16 wDI,
//				uint8 *pData,
//				uint8 byDataLen,
//				uint8 *pAddr,
//				uint8 *pOutBuf
///////////////////////////////////////////////////////////////
uint8 Tx_M645_97_Write(BOOL bAddPrefix,uint8 byCtrl,uint16 wDI,uint8 *pData,uint8 byDataLen,uint8 *pAddr,uint8 *pOutBuf)
{
TMDlt645_97Fm *pTxFm;
uint8 *pBuf;
uint8 byI=0,byJ,byFrameLen=0;

	if(bAddPrefix)
	{
		memset(pOutBuf,0xFE,4);
		pTxFm=(TMDlt645_97Fm *)&pOutBuf[4];
	}
	else
		pTxFm=(TMDlt645_97Fm *)&pOutBuf[0];
	pBuf=(uint8 *)(pTxFm+1);
	pTxFm->byS68	= 0x68;
#if(VER_2022)
	for(byJ=0;byJ<6;byJ++)
		pTxFm->Addr[byJ] = pAddr[5-byJ];
#else	
	memcpy(pTxFm->Addr,pAddr,6);
#endif
	pTxFm->byE68	= 0x68;
	pTxFm->byCtrl	= byCtrl;
	if(byCtrl == CTRL_BROADCAST)
	{//目前只支持广播校时
		pTxFm->byDataLen= byDataLen;
		for(byI=0;byI<byDataLen;byI++)
		{
			pBuf[byI]	= (uint8)(pData[byI]+0x33);
		}
		pBuf[byDataLen] 	= CheckSum(&pTxFm->byS68,(byDataLen+10));
		pBuf[byDataLen+1]	= 0x16;
		byFrameLen	= (uint8)(byDataLen+10+2);
	}
	else
	{
		pTxFm->byDataLen= (uint8)(byDataLen+2);
		pBuf[byI++]	= (uint8)(LOBYTE(wDI)+0x33);
		pBuf[byI++]	= (uint8)(HIBYTE(wDI)+0x33);
		for(byJ=0;byJ<byDataLen;byJ++)
		{
			pBuf[byI++]	= (uint8)(pData[byJ]+0x33);
		}
		pBuf[byI] = CheckSum(&pTxFm->byS68,(byI+10));
		byI++;
		pBuf[byI++]	= 0x16;
		byFrameLen	= (byI+10);
	}
	if(bAddPrefix)	
		byFrameLen	+= 4;
	return byFrameLen;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : Tx_M645_97_Read
//	函数功能 : 
//	处理过程 :
//	备    注 :
//	作    者 : 
//	时    间 : 2024年2月29日
//	返 回 值 : uint8
//	参数说明 : BOOL bAddPrefix,
//				uint16 wDI,
//				uint8 *pData,
//				uint8 byDataLen,
//				uint8 *pAddr,
//				uint8 *pOutBuf
///////////////////////////////////////////////////////////////
uint8 Tx_M645_97_Read(BOOL bAddPrefix,uint16 wDI,uint8 *pData,uint8 byDataLen,uint8 *pAddr,uint8 *pOutBuf)
{
TMDlt645_97Fm *pTxFm;
uint8 *pBuf;
uint8 byI,byJ,byLen=0;

	if(bAddPrefix)
	{
		memset(pOutBuf,0xFE,4);
		pTxFm=(TMDlt645_97Fm *)&pOutBuf[4];
	}
	else
		pTxFm=(TMDlt645_97Fm *)&pOutBuf[0];
	pBuf=(uint8 *)(pTxFm+1);
	pTxFm->byS68	= 0x68;
#if(VER_2022)
	for(byJ=0;byJ<6;byJ++)
		pTxFm->Addr[byJ] = pAddr[5-byJ];
#else	
	memcpy(pTxFm->Addr,pAddr,6);
#endif
	pTxFm->byE68	= 0x68;
	pTxFm->byCtrl	= 0x01;
	pTxFm->byDataLen= (uint8)(0x02+byDataLen);
	pBuf[0]			= (uint8)(LOBYTE(wDI)+0x33);
	pBuf[1]			= (uint8)(HIBYTE(wDI)+0x33);
	if(byDataLen)
	{
		for(byI=0;byI<byDataLen;byI++)
			pBuf[2+byI]	= (uint8)(pData[byI]+0x33);
	}
	pBuf[2+byDataLen]= CheckSum(&pTxFm->byS68,LEN_64597FM_HEAD+2+byDataLen);
	pBuf[3+byDataLen]= 0x16;
	byLen	= (uint8)(LEN_64597FM_HEAD+2+LEN_64597FM_TAIL+byDataLen);
	if(bAddPrefix)
		byLen	+= 4;
	return byLen;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : Search645_97Frame
//	函数功能 : 
//	处理过程 :
//	备    注 :
//	作    者 : 
//	时    间 : 2024年2月29日
//	返 回 值 : uint32
//	参数说明 : uint8 byDirect,
//				BOOL bForce,
//				HPARA hBuf,
//				uint32 dwLen,
//				uint32 *pdwOffset
///////////////////////////////////////////////////////////////
uint32 Search645_97Frame(uint8 byDirect,BOOL bForce,HPARA hBuf,uint32 dwLen,uint32 *pdwOffset)
{
TMDlt645_97Fm *pRxFm;//.=(TMDlt645Fm *)hBuf;
uint8 *pBuf=(uint8 *)hBuf;//.=(uint8 *)(pRxFm+1);
uint32 dwFmLen,dwRc,dwOffset=0,dwDataLen=dwLen;

	while(1)
	{
		dwDataLen	= dwLen-dwOffset;
		if(dwDataLen < MIN_RX64597FM_SIZE)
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
		pRxFm	= (TMDlt645_97Fm *)&pBuf[dwOffset];
		//检验帧长度是否合格
		dwFmLen = pRxFm->byDataLen + LEN_64597FM_HEAD + LEN_64597FM_TAIL;
		if(dwFmLen > MAX_RX64597FM_SIZE)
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
		if(pBuf[pRxFm->byDataLen+dwOffset+LEN_64597FM_HEAD] != CheckSum(&pBuf[dwOffset],pRxFm->byDataLen + LEN_64597FM_HEAD))
		{
			dwOffset++;
			continue;
		}
		if(pBuf[dwOffset+pRxFm->byDataLen+1+LEN_64597FM_HEAD] != 0x16 )
		{
			dwOffset++;
			continue;
		}
		*pdwOffset	= dwOffset;
		return FM_OK | dwFmLen;
	}
}

uint8 MDlt645_97_RxDeal(uint8 *pBuf,uint16 *pwRxDI,uint8 *pbyErr)
{
TMDlt645_97Fm *pRxFm=(TMDlt645_97Fm *)pBuf;
uint8 *pRxData=(uint8 *)&pRxFm[1];
uint8 *pRead;
uint8 byI,byLen;

	//无所请求的数据
	if(pRxFm->byCtrl & ACKERROR)
	{
		*pbyErr	= 1;
		return 0;
	}
	*pbyErr	= 0;
	if(pRxFm->byDataLen)
	{//恢复数据类型
		*pwRxDI= MW((uint8)(pRxData[1]-0x33),(uint8)(pRxData[0]-0x33));
		pRead	= &pRxData[2];
		byLen	= (uint8)(pRxFm->byDataLen-2);
		if(byLen >= MAX_RX64597FM_SIZE)
		{
			*pbyErr	= 2;
			return 0;
		}
		for(byI=0;byI<byLen;byI++)
		{
			pRead[byI]	-= 0x33;
		}
	}
	else 
		byLen	= 0;
	return byLen;
}
#endif
