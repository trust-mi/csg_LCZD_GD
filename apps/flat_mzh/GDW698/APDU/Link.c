///////////////////////////////////////////////////////////////
//	文 件 名 :Link.c
//	文件功能 :链路连接
//	作    者 : 蒋剑跃
//	创建时间 : 2017年6月22日
//	项目名称 ：DF62XX
//	操作系统 : 
//	备    注 :混合模式的收到连接请求
//	历史记录： : 
///////////////////////////////////////////////////////////////
#include "Flat_MZH.h"
#include "gdw698base.h"
#include "gy.h"
#include "../SGDW698/SGDW698.h"
#include <stdlib.h>
#include "userdb.h"
void initTimeExact(void);

static void SetTimeExact(uint8 *pBufTime,uint8 result);
extern void WriteTimeSetEvent(uint16 wMPNo,TTime *pBTime,TTime *pFTime);

void tx_rq_link(uint8 byChoice)
{
TSGDW698 *p=(TSGDW698*)GethGy();
uint8 byLen=0,byCtrl=(uint8)(CTRL_DIR|1);
uint8 ApduBuf[80];
TTime time;
DATETIME date_time;
TProtocol *pPro=(TProtocol *)GethProtocol();
TSlavePara *pPara=(TSlavePara *)pPro->hPara;
uint16 wTick=(uint16)pPara->dwTickPeriod;
	
	if(byChoice == 0)
	{
		if(pPara->fAddSta)
			pPara->fAddSta(7,1);
		initTimeExact(); //登录后心跳校时需重新计数
	}	
	ApduBuf[byLen++]	= LINK_Request;
	//PIID
	if(byChoice == 1)
		ApduBuf[byLen++]	= 1;
	else
		ApduBuf[byLen++]	= 0;
	ApduBuf[byLen++]	= byChoice;

	byLen	+= (uint8)gdw698buf_WORD(&ApduBuf[byLen],&wTick,TD21);
	GetTime(&time);
	DATETIME_Time(&date_time,&time,TD21);
	byLen	+= (uint8)gdw698buf_DATETIME(&ApduBuf[byLen],&date_time,TD21);
	MakeServerFrame(byCtrl,0,ApduBuf,byLen);
	p->byLastUpAfn	= LINK_Request;
	p->byLinkChoice	= byChoice;	
}

void rx_rq_link_ex(TRxAPDU *pRxAPDU)
{
uint8 *pBuf=(uint8*)pRxAPDU->hMem;
uint8 ApduBuf[80];
uint8 byLen=0,rx_len=0,byCtrl=(uint8)(CTRL_DIR|PRM|1);
DATETIME dtTime;

	rx_len	+= 2;// LINK_Request + PIID
	if(pBuf[rx_len] != 1)	//心跳
		return;
	rx_len++;
	rx_len	+= (uint8)objGetDataLen(dt_long_unsigned,&pBuf[rx_len],MAX_NUM_NEST);
	gdw698buf_DATETIME(&pBuf[rx_len],&dtTime,TD12);
	//在SLAVE.c中，根据pPort->wIdleMins超过3个心跳周期，客户端重新建立连接
	ApduBuf[byLen++]	= LINK_Response;
	ApduBuf[byLen++]	= 1;//PIID
	ApduBuf[byLen++]	= 0x80;	//时间可信
	byLen	+= (uint8)gdw698buf_DATETIME(&ApduBuf[byLen],&dtTime,TD21);
	{
		TTime tmptime={0};
		GetTime(&tmptime);
		DATETIME_Time(&dtTime,&tmptime,TD21);
		byLen	+= (uint8)gdw698buf_DATETIME(&ApduBuf[byLen],&dtTime,TD21);
		byLen	+= (uint8)gdw698buf_DATETIME(&ApduBuf[byLen],&dtTime,TD21);
	}
	MakeServerFrame(byCtrl,0,ApduBuf,byLen);		
}

void initTimeExact(void)
{
TSGDW698 *p=(TSGDW698*)GethGy();

	p->byRxTickNum = 0;
	p->byValidNum  = 0;
	memset(&p->szlTimeDiff[0],0,sizeof(p->szlTimeDiff));
}

void BubbleSort(long *pIn, uint8 byLen)
{//从小到大排序
uint8 i, j;
long lTmp;

	if(pIn == NULL) return;
	if(byLen==0) return;
    for (j = 0; j < byLen - 1; j++)
	{
        for (i = 0; i < (byLen - 1 - j); i++)
        {
            if(pIn[i] > pIn[i + 1])
            {
                lTmp = pIn[i];
                pIn[i] = pIn[i + 1];
                pIn[i + 1] = lTmp;
            }
        }
	}
}
long GetAvg(long *p, uint8 byLen)
{
uint8 byI;
long lSum=0;
    
	if(p == NULL) return 0;
	if( byLen == 0 ) return 0;
    for (byI = 0; byI < byLen; byI++)
		lSum += p[byI];
  
	 return (long)(lSum/byLen);
}

void SetTimeExact(uint8 *pBufTime,uint8 result)
{
TSGDW698 *p=(TSGDW698*)GethGy();
long   lTime[4]={0}; //0、终端请求时间 1、主站收到时间 2、主站响应时间 3、终端收到报文时间
uint32 dwTmp;
uint16 wLen = 0;
TSUp698Para *pSUp698Para=pGetSUp698Para();

	CHECKPTR0( pBufTime);
	if( result & BIT7 )
	{//时钟可信标识
		TTime Time;
		long nTimeDiff;		
		DATETIME dtime;
		
		if( pSUp698Para->setTimeMode != 1 ) 
			return;		
		GetTime(&Time);    	
		lTime[3] = (long)Time2Sec(&Time); 
		wLen += gdw698buf_DATETIME(&pBufTime[wLen],&dtime,TD12);
		DATETIME_Time(&dtime,&Time,TD12);
		lTime[0] = (long)Time2Sec(&Time);
		wLen += gdw698buf_DATETIME(&pBufTime[wLen],&dtime,TD12);
		DATETIME_Time(&dtime,&Time,TD12);
		lTime[1] = (long)Time2Sec(&Time);
		wLen += gdw698buf_DATETIME(&pBufTime[wLen],&dtime,TD12);
		DATETIME_Time(&dtime,&Time,TD12);
		lTime[2] = (long)Time2Sec(&Time);

		nTimeDiff  = (long)(((lTime[1]-lTime[0])-(lTime[3]-lTime[2]))/2);	//((T2-T1)-(T4-T3))/2				
		
		p->szlTimeDiff[p->byValidNum] = nTimeDiff;
		p->byValidNum = (p->byValidNum+1)%32;//可信心跳个数		
	}	
	p->byRxTickNum++;
	if((p->byRxTickNum >= pSUp698Para->sysClockMode.nSum) && (p->byRxTickNum >=3) 
		&& pSUp698Para->sysClockMode.nValidNum && (p->byValidNum >= pSUp698Para->sysClockMode.nValidNum)) 
	{//至少收到两个心跳才能判断
		long lAvgTime = 0;		
		if (p->byRxTickNum > (pSUp698Para->sysClockMode.nMaxDelNum + pSUp698Para->sysClockMode.nMinDelNum))
		{			
			if (p->byRxTickNum >= (pSUp698Para->sysClockMode.nValidNum+pSUp698Para->sysClockMode.nMaxDelNum+pSUp698Para->sysClockMode.nMinDelNum))
			{//符合条件 先排序 剔除后计算平均值
				if((lTime[0] != 0) && (p->lLastTime[0] != 0))
				{
					BubbleSort(p->szlTimeDiff,(uint8)(min(p->byRxTickNum,31)));
					if(pSUp698Para->sysClockMode.nMinDelNum < 32)
					{//参数在系统支持的范围内才计算
						uint8 tt_calc_num=0;
						
						tt_calc_num = (uint8)(p->byRxTickNum-pSUp698Para->sysClockMode.nMaxDelNum - pSUp698Para->sysClockMode.nMinDelNum);
						tt_calc_num = min(tt_calc_num,32-pSUp698Para->sysClockMode.nMinDelNum);
						lAvgTime = GetAvg(&p->szlTimeDiff[pSUp698Para->sysClockMode.nMinDelNum], tt_calc_num);						
					}					
					if((labs(lAvgTime) >= pSUp698Para->sysClockMode.nDelay) && (labs(lAvgTime) > 2))//防止设置太小导致不停校时
					{//平均值大于阈值 按照NTP算法进行校时
						long lDiffTime,lCurTime;
						TTime Time,time2;

						long U1 = p->lLastTime[1] - p->lLastTime[0];
						long V1 = p->lLastTime[3] - p->lLastTime[2];
						long U2 = lTime[1] - lTime[0];
						long V2 = lTime[3] - lTime[2];

						if((U1-U2+V1-V2) == 0)
							lDiffTime = lAvgTime;
						else
							lDiffTime = (U2*V1-U1*V2)/(U1-U2+V1-V2);
						GetTime(&Time);
						dwTmp    = Time2Sec(&Time);
						lCurTime = (long)dwTmp;
						lCurTime += lDiffTime;
						Sec2Time((uint32)lCurTime,&Time);
						GetTime(&time2);						
					//.	if(time2.Day == Time.Day)//对时过天 不进行对时
						{							
							SetTime(&Time);
							WriteTimeSetEvent(0,&time2,&Time);						
						}		
					}
				}
				else if (lTime[0] == 0)
				{//此次心跳为无效时钟且开始对时时 等待下一次有效心跳
					p->byRxTickNum--;					
					return;
				}
			}
		}
		//开始下一轮校时
		p->byValidNum  = 0;
		p->byRxTickNum = 0;
		memset(&p->szlTimeDiff[0],0,sizeof(p->szlTimeDiff));
		return;
	}
	if(lTime[0] != 0)
	{//记录上次时间 用于计算延时
		memcpy(p->lLastTime,lTime,sizeof(lTime));
	}
}

///////////////////////////////////////////////////////////////
//	函 数 名 : rx_rs_link
//	函数功能 : 收到来自主站的链路应答
//	处理过程 : 
//	备    注 : 
//	作    者 : 蒋剑跃
//	时    间 : 2017年7月7日
//	返 回 值 : void
//	参数说明 : TRxAPDU *pRxAPDU
///////////////////////////////////////////////////////////////
void rx_rs_link(TRxAPDU *pRxAPDU)
{
TSGDW698 *p=(TSGDW698*)GethGy();
uint8 *pBuf=(uint8*)pRxAPDU->hMem;
uint8 result,byoffset=0;	

	byoffset+= 2;//LINK-Response + PIID	
	result	= pBuf[byoffset++];
	if((result & 0x07) == 0)
	{//成功
		//.if(result & BIT7)
		{//保留时间用于对钟
			SetTimeExact(&pBuf[byoffset],result);
		}
		if(p->byLinkChoice == 2)//退出登录
			p->byLinkStatus	&= ~BIT1;
		else
		{
			p->byLinkStatus	|= BIT1;
		}
		p->byLastUpAfn		= 0;		
	}	
}




