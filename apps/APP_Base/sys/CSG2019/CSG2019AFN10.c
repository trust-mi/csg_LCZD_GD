///////////////////////////////////////////////////////////////
//	文 件 名 : CSG2019AFN10.c
//	文件功能 : 中继转发
//	作    者 : WANG.KC && YBJ
//	创建时间 : 2024.8.16
//	项目名称 : Apps
//	操作系统 : Linux
//	备    注 : 
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "transproxy.h"
#include "CSG2019.h"
#include "gy.h"

void MoveNextAfn10up( TCSG_DATA_SHELL_BASE *pShBase, uint32 dwDI )
{
	if(dwDI == 0xE3020001)
	{
		TCSG_E3020001up *pUp=(TCSG_E3020001up *)pShBase->_pCursor;
		pShBase->_pCursor = (void*)((size_t)pShBase->_pCursor+sizeof(TCSG_E3020001up)-1+pUp->byRMessageLen); 
	}
	else if(dwDI == 0xE3020002)
	{
		TCSG_E3020002up *pUp=(TCSG_E3020002up *)pShBase->_pCursor;
		pShBase->_pCursor = (void*)((size_t)pShBase->_pCursor+sizeof(TCSG_E3020002up)-1+pUp->wRMessageLen); 
	}
}

void MoveNextAfn10dwn( TCSG_DATA_SHELL_BASE *pShBase, uint32 dwDI )
{
	if(dwDI == 0xE3020001)
	{
		TCSG_E3020001dwn *pDwn=(TCSG_E3020001dwn *)pShBase->_pCursor;
		pShBase->_pCursor = (void*)((size_t)pShBase->_pCursor+sizeof(TCSG_E3020001dwn)-1+pDwn->byRMessageLen); 
	}
	else if(dwDI == 0xE3020002)
	{
		TCSG_E3020002dwn *pDwn=(TCSG_E3020002dwn *)pShBase->_pCursor;
		pShBase->_pCursor = (void*)((size_t)pShBase->_pCursor+sizeof(TCSG_E3020002dwn)-1+pDwn->wRMessageLen); 
	}
	else
		pShBase->_pCursor = (void*)((size_t)pShBase->_pCursor+4); 
}
 
void DealAfn10(TCSG_FULL_FRAME_AFN_BASE	*pAfnBaseDwn)
{
TCSG_DATA_SHELL_BASE shBaseDwn;
TCSG_DATA_SHELL_BASE shBaseUp;
TCSG_FULL_FRAME_AFN_BASE afnBaseUp;
TCSG2019	*p = (TCSG2019*)GethGy();
TCSG_POINT   afn10Pointdwn;
TCSG_E3020001up *pUp;
TCSG_E3020002up *pUp2;
TCSG_DATA_UNIT_ID DUId;//存储的临时的测量点信息和数据标识
TProxyInfo proxy;
HPARA hData=NULL;
uint16 len=0;
uint32 hash=0;
uint8 res;
uint8 *pRec;	
uint16 wRxLen=0;
uint8 cacheType=0;

	CHECKPTR0( p );
	if(!SmockReadAFNdwn( pAfnBaseDwn, &shBaseDwn, AT_AFN_10 ))
	{
		return;	
	}	
	if (WR_OK == SmockWriteAFNup( p->AckInfo.pTxCtrl, &afnBaseUp, &shBaseUp, AT_AFN_10, pAfnBaseDwn ))
	{//组上行帧
		GetCurpns(&shBaseDwn,p->pnArray);
		DUId = *(TCSG_DATA_UNIT_ID*)Data(&shBaseDwn);
		if(!MoveNext(&shBaseDwn,ATE_UNIT_ID,0))
		{
			AllDeny(&shBaseUp);
			return;
		}
		//最大化配置检测
		AddUnitID(pAfnBaseDwn, &shBaseUp,DUId.dwDI,p->pnArray[0],sizeof(TCSG_E3020001up)+255);				
		MoveNext(&shBaseUp,ATE_UNIT_ID,0);
		if((DUId.dwDI == 0xE3020001) || (DUId.dwDI == 0xE3020002))
		{//中继命令
			afn10Pointdwn.pDIE3020001dwn = (TCSG_E3020001dwn*)Data(&shBaseDwn);
			afn10Pointdwn.pDIE3020002dwn = (TCSG_E3020002dwn*)Data(&shBaseDwn);
			memset(&proxy,0,sizeof(TProxyInfo));
			//端口参数
			proxy.param.databit = afn10Pointdwn.pDIE3020001dwn->byDataBits;
			proxy.param.bps = (uint32)(afn10Pointdwn.pDIE3020001dwn->byBudNum*300);
			if(proxy.param.bps == 0)
				proxy.param.bps	= 2400;
			if(afn10Pointdwn.pDIE3020001dwn->byCsType == 1)
				proxy.param.parity = 'E';
			else if(afn10Pointdwn.pDIE3020001dwn->byCsType == 2)
				proxy.param.parity = 'O';
			else
				proxy.param.parity = 'N';
			if(afn10Pointdwn.pDIE3020001dwn->byStopBits == 2)
				proxy.param.stopbit  = 2;
			else
				proxy.param.stopbit  = 1;
			proxy.param.timeout_ms = 100;//字符超时100ms
			proxy.param.max_byte = 300;

			//协议配置
			proxy.timeOut = afn10Pointdwn.pDIE3020001dwn->byTimeout;
			if(proxy.timeOut == 0)
				proxy.timeOut = 3;
			proxy.taskWord = 0x80;
			proxy.port = afn10Pointdwn.pDIE3020001dwn->byPortNo;

            if(DUId.dwDI == 0xE3020001)
			{
				proxy.hData = &afn10Pointdwn.pDIE3020001dwn->byContent;
				proxy.len = afn10Pointdwn.pDIE3020001dwn->byRMessageLen;
			}
			else
			{
				proxy.hData = &afn10Pointdwn.pDIE3020002dwn->byContent;
				proxy.len = afn10Pointdwn.pDIE3020002dwn->wRMessageLen;
				if(proxy.len > afnBaseUp.pTxCtrl->cacheLen)
					proxy.len = afnBaseUp.pTxCtrl->cacheLen;
			}
			if (proxy.port <= 0x21)	//485端口(0~0x1E) 载波通道(0x1F) 无线通道(0x20) 光纤通道(0x21)
			{
				if(proxy_send(&proxy,&hash) == PROXY_ERR_SUCCESS)
				{
					res = proxy_revc(hash,&hData,&len,proxy.timeOut+1);
					if((res != PROXY_ERR_SUCCESS)&&(res!=PROXY_ERR_DEL))
					{
						proxy_distory(hash);
					}
					else
					{
						pRec = (uint8 *)hData;
						wRxLen = len;
					}
				}
			}
			else if(afn10Pointdwn.pDIE3020001dwn->byPortNo == 0x30) /* WSD扩展，代表交采端口 */
			{
				hData = MemAlloc(4096);
				len = 4096;
				cacheType = 1;
				if(hData)
				{
					if(JC_ProxyTrans((uint8*)proxy.hData,proxy.len,hData,&len))
					{
						pRec = (uint8 *)hData;
						wRxLen	= len;
					}
					else
						wRxLen = 0;
				}
				else
					wRxLen = 0;
			}
			else
				wRxLen	= 0;															//其他通道无法透传

			if(DUId.dwDI == 0xE3020001)
			{
				pUp	= (TCSG_E3020001up *)Data(&shBaseUp);
				pUp->byRelayType = afn10Pointdwn.pDIE3020001dwn->byRelayType;
				pUp->byRMessageLen = (uint8)wRxLen;
				if(wRxLen)
					memcpy(&pUp->byContent,pRec,wRxLen);
				MoveNext(&shBaseUp,AT_AFN_10,0xE3020001);
			}
			else
			{
				pUp2 = (TCSG_E3020002up *)Data(&shBaseUp);
				pUp2->byRelayType = afn10Pointdwn.pDIE3020002dwn->byRelayType;
				pUp2->wRMessageLen = wRxLen;
				if(wRxLen)
					memcpy(&pUp2->byContent,pRec,wRxLen);
				MoveNext(&shBaseUp,AT_AFN_10,0xE3020002);
			}
			//释放空间
			if(hData)
			{
				if(cacheType)
					MemFree(hData);
				else
					proxy_distory(hash);
			}
			
			//加尾即可
			AddTail( pAfnBaseDwn, &shBaseUp ,TRUE);
		}
		else //无法识别的DI
			AllDeny(&shBaseUp);
	}
}
//#endif
