#include "MDLT645.h"
//#ifdef MD_MDLT645
 #if 0
//事件在主动上报状态字中的字节序号(1-61)
const uint8 EventNo[]={
	0xFF,20,36,52,69,14,15,16,32,48,
	17,33,49,18,34,50,19,35,51,21,
	37,53,23,39,55,24,40,56,22,38,
	54,64,65,66,67,71,74,80,81,82,
	83,84,85,86,87,88,89,90,91,92,
	10,11,70,72,73,93,94,95,12,0,
	13,68,25,26,27};

//除序号0，14，15及序号52特殊外，其余最低字节为1,必抄项为2个，
const uint32 EventCountDI[]={0x04001501//电能表主动上报状态字
	,0x19010001,0x19020001,0x19030001,0x03110000,0x1d000001,0x1e000001,0x10010001,0x10020001,0x10030001,0x11010001
	,0x11020001,0x11030001,0x12010001,0x12020001,0x12030001,0x18010001,0x18020001,0x18030001,0x1c010001,0x1C020001
	,0x1C030001,0x13010001,0x13020001,0x13030001,0x1a010001,0x1a020001,0x1a030001,0x1b010001,0x1b020001,0x1b030001
	,0x14000001,0x15000001,0x16000001,0x17000001,0x1f000001,0x03050000,0x03300000,0x03300100,0x03300200,0x03300300
	,0x03300400,0x03300500,0x03300600,0x03300700,0x03300800,0x03300900,0x03300a00,0x03300b00,0x03300c00,0x03300d00
	,0x03300e00,0x03120000,0x20000001,0x21000000,0x03300f00,0x03301000,0x03301200,0x03350000,0x03360000,0x03370000
	,0x03060000,0x03810204,0x03810204
};

//开始及结束时间DI之间的增量（次高字节）
const uint8 EventBEInc[]={0
	,0x20,0x20,0x20,0x00,0x00,0x00,0x24,0x24,0x24,0x24
	,0x24,0x24,0x24,0x24,0x24,0x20,0x20,0x20,0x11,0x11
	,0x11,0x24,0x24,0x24,0x20,0x20,0x20,0x11,0x11,0x11
	,0x11,0x11,0x12,0x12,0x05,0x00,0x00,0x00,0x00,0x00
	,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00
	,0x00,0x00,0x12,0x00,0x00,0x00,0x00,0x00,0x00,0x00
	,0x00,0x00,0x00
};

uint8 GetMeterEventTypeNum(void)
{
	return ArraySize(EventNo);
}

BOOL No2EventNo(uint8 *pbyNo,uint8 *pbyEventNo,BOOL bDirect)
{//上报状态字中序号转换成对应的事件号(最多62个)
uint8 byI;

	if(bDirect)
	{
		for(byI=1;byI<ArraySize(EventNo);byI++)
		{
			if(*pbyNo == EventNo[byI])
			{
				*pbyEventNo	= byI;
				return TRUE;
			}
		}
		if((*pbyNo) < 96)
		{
			*pbyEventNo	= 0;
			return TRUE;
		}
	}
	else if((*pbyEventNo)&&((*pbyEventNo)<ArraySize(EventNo)))
	{
		*pbyNo	= EventNo[*pbyEventNo];
		return TRUE;
	}
	return FALSE;
}

uint8 GetMPIncNum(TMeterEvtInfo *pEvent,uint8 byType)
{
uint8 byI,byEventNo,byNum=0,byOffset=0;
uint8 *pBuf=&pEvent->UpStatus[0];//12是AA，13开始是增加的次数

	pBuf	+= 13;//12是AA，13开始是增加的次数
	if((pEvent->byFramLen <= 12)
		|| (byType == 0)
		|| (pBuf[0] == 0xAA))
		return 0;
	for(byI=0;byI<96;byI++)
	{
		if(pEvent->UpStatus[byI>>3] & (1<<(byI&0x07)))
		{
			if(No2EventNo(&byI,&byEventNo,TRUE))
			{
				if(byEventNo == byType)
				{
					byNum	= pBuf[byOffset];
					break;
				}
			}
			byOffset++;
			if(pBuf[byOffset] == 0xAA)
				break;
		}
	}
	return byNum;
}

static BOOL _DI2EventInfo(uint32 dwDI,uint8 *pbyType)
{
uint8 byI;

	for(byI=1;byI<ArraySize(EventCountDI);byI++)
	{
		if(dwDI == EventCountDI[byI])
		{
			*pbyType	= byI;//位置！
			return TRUE;
		}
	}
	return FALSE;
}


static BOOL _GetMPEventExFlag(uint16 wMPNo,uint32 dwDI,uint8 *pbyNum,uint32 *pDI)
{//获得事件扩充标识，如发生时间、结束时间
uint8 byI,byJ,byNo2,byNum=0,byNum2;
uint32 LstDI[6];

	if(!_DI2EventInfo(dwDI,&byNo2))
		return FALSE;
	if(byNum == 0) //..这里完全是记录了，没有抄读必抄项？？？？？？有些不对
	{//没配事件发生时间，有记录的需要完整记录，否则加入必抄项
		if(EventBEInc[byNo2])
		{
			pDI[byNum++]	= (dwDI | 0x0000FF00);
		}
	}
	if(dwDI == 0x03120000)
	{//需量超限
		LstDI[0]= 0x03120101;
		LstDI[1]= 0x03120201;
		LstDI[2]= 0x03120301;
		LstDI[3]= 0x03120401;
		LstDI[4]= 0x03120501;
		LstDI[5]= 0x03120601;
		byNum2	= 6;
	}
	else if((dwDI & BIT0)||(dwDI==0x03810204))// 0x03810204 断路器跳闸新增次数
	{//带事件记录的
		//..???????????		if((byNo2 == 14) || (byNo2 == 15))
		if((byNo2 == 5) || (byNo2 == 6))
		{//合闸及跳闸次数特殊
			LstDI[0]= dwDI + 0x100;
			byNum2	= 1;
		}
		else if((byNo2==62) || (byNo2==63))
		{
			LstDI[0] = 0x03910001;
			byNum2 = 1;
		}
		else
		{
			LstDI[0]= dwDI + 0x100;
			LstDI[1]= LstDI[0]+(EventBEInc[byNo2]<<8);
			byNum2	= 2;
		}
	}
	else
	{
		LstDI[0]= dwDI+1;
		byNum2	= 1;
	}
	for(byI=0;byI<byNum;byI++)
	{
		//如果有抄记录信息的，不需要再抄发生事件结束时间
		if(LHBYTE(pDI[byI]) == 0xFF)
		{
			*pbyNum	= byNum;
			return TRUE;
		}
	}
	for(byI=0;byI<byNum2;byI++)
	{
		for(byJ=0;byJ<byNum;byJ++)
		{//查找该标识有无
			if(LstDI[byI] == pDI[byJ])
				break;
		}
		if(byJ >= byNum)
		{
			pDI[byNum++]	= LstDI[byI];
		}
	}
	*pbyNum	= byNum;
	return TRUE;
}

BOOL GetUpMeterEventDI(uint16 wMPNo,uint8 byMaxDINum,uint8 *pbyNum,uint8 *pDIBuf)
{/*
TMeterEvtInfo *pEvtInfo=pGetEvtInfo(wMPNo);
uint32 dwDI;
uint8 byI,byJ,byLen=0,byNum=0,byCount=0;
uint32 DI[12];
	//非主动上报状态字,判断该表有没有配置该事件(获得测量点采集方案小于6)
	if(NULL == pEvtInfo)
		return FALSE;
	dwDI	= EventCountDI[byMaxDINum];
	if(byMaxDINum)
	{
		if(!_GetMPEventExFlag(wMPNo,dwDI,&byNum,DI))
			return FALSE;
	}
	pDIBuf[byLen++]	= LLBYTE(dwDI);
	pDIBuf[byLen++]	= LHBYTE(dwDI);
	pDIBuf[byLen++]	= HLBYTE(dwDI);
	pDIBuf[byLen++]	= HHBYTE(dwDI);
	if(byMaxDINum)
	{
		for(byI=0;byI<pEvtInfo->EventIncNum[byMaxDINum];byI++)
		{
			for(byJ=0;byJ<byNum;byJ++)
			{
				pDIBuf[byLen++]	= LLBYTE(DI[byJ]+byCount);
				pDIBuf[byLen++]	= LHBYTE(DI[byJ]);
				pDIBuf[byLen++]	= HLBYTE(DI[byJ]);
				pDIBuf[byLen++]	= HHBYTE(DI[byJ]);
			}
			byCount++;
			if(byCount >= 10)//最多上报最近10次
				break;
		}
		*pbyNum	= (uint8)(byNum*byCount+1);
	}
	else
		*pbyNum	= 1; */
	return TRUE;
}
#endif
///////////////////////////////////////////////////////////////
//	函 数 名 : Tx_M645_07_Write
//	函数功能 : 645_07规约写
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2021年6月11日
//	返 回 值 : uint8
//	参数说明 : BOOL bAddPrefix,--是否加入4字节前缀0xFE
//				uint8 byCtrl,
//				uint32 dwDI,
//				uint8 *pData,
//				uint8 byDataLen,
//				uint8 *pAddr,
//				uint8 *pOutBuf
///////////////////////////////////////////////////////////////
uint8 Tx_M645_07_Write(BOOL bAddPrefix,uint8 byCtrl,uint32 dwDI,uint8 *pData,uint8 byDataLen,uint8 *pAddr,uint8 *pOutBuf)
{
TMDlt645Fm *pTxFm;
uint8 *pBuf;
uint8 byI=0,byJ,byFrameLen=0;

	if(bAddPrefix)
	{
		memset(pOutBuf,0xFE,4);
		pTxFm=(TMDlt645Fm *)&pOutBuf[4];
	}
	else
		pTxFm=(TMDlt645Fm *)&pOutBuf[0];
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
	if(byCtrl == CTRL_W_BROADCAST)
	{//目前只支持广播校时
		pTxFm->byDataLen= byDataLen;
		for(byI=0;byI<byDataLen;byI++)
		{
			pBuf[byI]	= (uint8)(pData[byI]+0x33);
		}
		pBuf[byDataLen] 	= CheckSum(&pTxFm->byS68,(byDataLen+10));
		pBuf[byDataLen+1]	= 0x16;
		byFrameLen	= (uint8)(byDataLen+10+6);
	}
	else
	{
		pTxFm->byDataLen= (uint8)(byDataLen+4);
		pBuf[byI++]	= (uint8)(LLBYTE(dwDI)+0x33);
		pBuf[byI++]	= (uint8)(LHBYTE(dwDI)+0x33);
		pBuf[byI++]	= (uint8)(HLBYTE(dwDI)+0x33);
		pBuf[byI++]	= (uint8)(HHBYTE(dwDI)+0x33);
		for(byJ=0;byJ<byDataLen;byJ++)
		{
			pBuf[byI++]	= (uint8)(pData[byJ]+0x33);
		}
		pBuf[byI] = CheckSum(&pTxFm->byS68,(byI+10));
		byI++;
		pBuf[byI++]	= 0x16;
		byFrameLen	= (byI+14);
	}
	if(!bAddPrefix)	
		byFrameLen	-= 4;
	return byFrameLen;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : Tx_M645_07_Read
//	函数功能 : 645规约读
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2021年6月11日
//	返 回 值 : uint8
//	参数说明 : BOOL bAddPrefix,
//				uint32 dwDI,
//				uint8 *pData,
//				uint8 byDataLen,
//				uint8 *pAddr,
//				uint8 *pOutBuf
///////////////////////////////////////////////////////////////
uint8 Tx_M645_07_Read(BOOL bAddPrefix,uint32 dwDI,uint8 *pData,uint8 byDataLen,uint8 *pAddr,uint8 *pOutBuf)
{
TMDlt645Fm *pTxFm;
uint8 *pBuf;
uint8 byI,byLen=0;

	if(bAddPrefix)
	{
		memset(pOutBuf,0xFE,4);
		pTxFm=(TMDlt645Fm *)&pOutBuf[4];
	}
	else
		pTxFm=(TMDlt645Fm *)&pOutBuf[0];
	pBuf=(uint8 *)(pTxFm+1);
	pTxFm->byS68	= 0x68;
// #if(VER_2022)
// 	{uint8 byJ;
// 		for(byJ=0;byJ<6;byJ++)
// 			pTxFm->Addr[byJ] = pAddr[5-byJ];
// 	}
// #else	
	memcpy(pTxFm->Addr,pAddr,6);
/*#endif*/
	pTxFm->byE68	= 0x68;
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
	byLen	= (uint8)(0x10+byDataLen);
	if(bAddPrefix)
		byLen	+= 4;
	return byLen;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : Search645_07Frame
//	函数功能 : 检查645 07规约格式是否正确
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2021年6月11日
//	返 回 值 : uint32
//	参数说明 : uint8 byDirect,
//				BOOL bForce,
//				HPARA hBuf,
//				uint32 dwLen,
//				uint32 *pdwOffset
///////////////////////////////////////////////////////////////
uint32 Search645_07Frame(uint8 byDirect,BOOL bForce,HPARA hBuf,uint32 dwLen,uint32 *pdwOffset)
{
TMDlt645Fm *pRxFm;//.=(TMDlt645Fm *)hBuf;
uint8 *pBuf=(uint8 *)hBuf;//.=(uint8 *)(pRxFm+1);
uint32 dwFmLen,dwRc,dwOffset=0,dwDataLen=dwLen;

	while(1)
	{
		dwDataLen	= dwLen-dwOffset;
		if(dwDataLen < MIN_RX645FM_SIZE)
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
		dwFmLen = pRxFm->byDataLen + LEN_645FM_HEAD + LEN_645FM_TAIL;
		if(dwFmLen > MAX_RX645FM_SIZE)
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
		if(pBuf[pRxFm->byDataLen+dwOffset+LEN_645FM_HEAD] != CheckSum(&pBuf[dwOffset],pRxFm->byDataLen + LEN_645FM_HEAD))
		{
			dwOffset++;
			continue;
		}
		if(pBuf[dwOffset+pRxFm->byDataLen+1+LEN_645FM_HEAD] != 0x16 )
		{
			dwOffset++;
			continue;
		}
		*pdwOffset	= dwOffset;
		return FM_OK | dwFmLen;
	}
}

uint8 MDlt645_07_RxDeal(uint8 *pBuf,uint32 *pdwRxDI,uint8 *pbyErr)
{
TMDlt645Fm *pRxFm=(TMDlt645Fm *)pBuf;
uint8 *pRxData=(uint8 *)&pRxFm[1];
uint8 *pRead;
uint8 byI,byLen;

	//无所请求的数据
	if(pRxFm->byCtrl & NODATA)
	{
		*pbyErr	= 1;
		return 0;
	}
	*pbyErr	= 0;
	if(pRxFm->byDataLen)
	{//恢复数据类型
		*pdwRxDI= MDW((uint8)(pRxData[3]-0x33),(uint8)(pRxData[2]-0x33),(uint8)(pRxData[1]-0x33),(uint8)(pRxData[0]-0x33));
		pRead	= &pRxData[4];
		byLen	= (uint8)(pRxFm->byDataLen-4);
		if(byLen >= MAX_RX645FM_SIZE)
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
//#endif
