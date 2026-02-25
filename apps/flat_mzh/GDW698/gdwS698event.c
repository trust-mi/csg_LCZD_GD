#include "Flat_MZH.h"
#include "gdw698base.h"
#include "gy.h"
#include "userdb.h"
extern TAlmsCtrl *gpAlmCtrl;
extern uint16 ReadMeterTrans(uint32 MainOAD,RSD *prsdd,RCSD *pRCSD,uint8* pdata,uint16 wMaxBufLen);
extern uint16 Class1_Get(uint32 oadd,uint32 dwOffset,uint8 *pData,uint32 dwMaxBufLen,BOOL *bNext);
extern uint16 Class3_Get(uint32 oadd,uint32 dwOffset,uint8 *pData,uint32 dwMaxBufLen,BOOL *bNext);
extern uint16 Class5_Get(uint32 oadd,uint32 dwOffset,uint8 *pData,uint32 dwMaxBufLen,BOOL *bNext);
extern uint16 Class22_Get_Ex(uint32 oadd,uint32 dwOffset,uint8 *pData,uint32 dwMaxBufLen,BOOL *bNext);

///////////////////////////////////////////////////////////////
//	函 数 名 : acquire_Event_user
//	函数功能 : 申请用户事件管理
//	处理过程 : 
//	备    注 : 
//	作    者 : 蒋剑跃
//	时    间 : 2020年6月20日
//	返 回 值 : int
//	参数说明 : uint32 user_critical
///////////////////////////////////////////////////////////////
int acquire_Event_user(uint32 user_critical)
{
TAlmsCtrl *pAlmCtrl=gpAlmCtrl;
int i;

	if(NULL != pAlmCtrl)
    {
		for(i=0;i<MAX_EVENT_USERS;i++)
		{
			if(user_critical
				&&(pAlmCtrl->user_critical[i] == user_critical)
				&&(pAlmCtrl->user_flag[i] == 0)
				)
			{
				pAlmCtrl->user_flag[i] = 1;				
				return i;
			}
		}
		for(i=0;i<MAX_EVENT_USERS;i++)
		{
			if((pAlmCtrl->user_flag[i] == 0)
				&& (pAlmCtrl->user_critical[i] == 0))
			{
				pAlmCtrl->user_flag[i] = 1;
				pAlmCtrl->user_critical[i] = user_critical;
				pAlmCtrl->r_pos[i] = pAlmCtrl->wPtr;
				return i;
			}
		}
		for(i=0;i<MAX_EVENT_USERS;i++)
		{
			if(pAlmCtrl->user_flag[i] == 0)
			{
				pAlmCtrl->user_flag[i] = 1;
				pAlmCtrl->user_critical[i] = user_critical;
				pAlmCtrl->r_pos[i] = pAlmCtrl->wPtr;
				return i;
			}
		}		
	}
    return -1;
}

int release_Event_user(int user_no)
{//释放SOE用户号
TAlmsCtrl *pAlmCtrl=gpAlmCtrl;

	if((user_no < MAX_EVENT_USERS)&&(user_no >= 0))
	{
		if(pAlmCtrl->user_flag[user_no])
		{
			pAlmCtrl->user_flag[user_no] = 0;
			return 0;
		}
	}
	return -1;
}

BOOL alm_IsEn(uint32 dwOAD)
{//需要优化
TAlmsCtrl *pAlmCtrl=gpAlmCtrl;
uint16 oi=HIWORD(dwOAD);
uint8 byNo;

	if(pAlmCtrl==NULL) 
		return FALSE;
//.	if(HIWORD(dwOAD)==0x3100)
//.		return TRUE;
	
	if(OI_EventNo(&oi,&byNo,TD12))
	{
		if(pAlmCtrl->eventEnFlag[byNo>>3] & (1<<(byNo&0x07)))
			return TRUE;
	}
	return FALSE;
}


BOOL alm_freshEn(uint32 dwOAD,uint8 byFlag)
{
TAlmsCtrl *pAlmCtrl = gpAlmCtrl;
uint16 oi = HIWORD(dwOAD);
uint8 byNo;

	if(pAlmCtrl==NULL) 
		return FALSE;
	
	if(OI_EventNo(&oi,&byNo,TD12))
	{
		if(byFlag)
			pAlmCtrl->eventEnFlag[byNo>>3]	|= (1<<(byNo&0x07));
		else
			pAlmCtrl->eventEnFlag[byNo>>3]	&= ~(1<<(byNo&0x07));
		return TRUE;
	}
	return FALSE;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : GetEventNum
//	函数功能 : 获得指定用户类型未上报的事件个数
//	处理过程 : 
//	备    注 : 
//	作    者 : 蒋剑跃
//	时    间 : 2021年5月7日
//	返 回 值 : uint16
//	参数说明 : int userNo
///////////////////////////////////////////////////////////////
uint16 GetEventNum(int userNo)
{
TAlmsCtrl *pAlmCtrl=gpAlmCtrl;
uint16 Num = 0;

	if((userNo >= 0)&&(NULL != pAlmCtrl))
	{
		Num	= (uint16)(pAlmCtrl->wPtr-pAlmCtrl->r_pos[userNo]);
		if(Num > MAX_RAM_EVENT_NUM)
		{
			pAlmCtrl->r_pos[userNo]	= (uint16)(pAlmCtrl->wPtr-MAX_RAM_EVENT_NUM);
			Num	= MAX_RAM_EVENT_NUM;
		}
	}
	return Num;
}

void IncEventPtr(int userNo)
{
TAlmsCtrl *pAlmCtrl=gpAlmCtrl;

	if((userNo >= 0)&&(NULL != pAlmCtrl))
	{
		if(pAlmCtrl->r_pos[userNo] != pAlmCtrl->wPtr)
			pAlmCtrl->r_pos[userNo]++;	
	}	
}

static BOOL _alm_IsNeedUp(uint32 dwOAD)
{
TAlmsCtrl *pAlmCtrl=gpAlmCtrl;
uint16 oi;
uint8 byNo;	

	if(NULL != pAlmCtrl)
	{
		oi	= HIWORD(dwOAD);
		if(OI_EventNo(&oi,&byNo,TD12))
		{
			if(pAlmCtrl->eventEnUpFlag[byNo>>3] & (1<<(byNo&0x07)))
				return TRUE;
		}
	}
	return FALSE;
}

static BOOL _getEventContend(uint32 oad,uint8 *pSrcData,uint8 *pData,uint16 *wTmp)
{
uint8  i,byNum = pSrcData[3];
uint16 byIdx = 4;
uint32 dwOad = 0;
DATETIME_S dTime;
TTime tTime;
uint16 wLen = 0;

	if(pSrcData[0] == 0) 
		return FALSE;
	for (i=0;i<byNum;i++)
	{
		if(pSrcData[byIdx] == 0)
			byIdx	+= 1;
		else if(pSrcData[byIdx] == 1)
			byIdx	+= 5;
		else
			return FALSE;
		dwOad = (uint32)(MDW(pSrcData[byIdx],pSrcData[byIdx+1],pSrcData[byIdx+2],pSrcData[byIdx+3]));
#if ECU
		byIdx += sizeof(OAD);
#else
		byIdx += sizeof(OAD)+1; //标识增加一个字节
#endif
		if( oad == dwOad)
		{//目前一个数据项超过100个字节？？？？？？
			if(pSrcData[byIdx] == 0x82)
			{
				memcpy(pData,&pSrcData[byIdx+1+2],MW(pSrcData[byIdx+1],pSrcData[byIdx+2]));
				*wTmp	= MW(pSrcData[byIdx+1],pSrcData[byIdx+2]);
				byIdx	+= MW(pSrcData[byIdx+1],pSrcData[byIdx+2])+1+2;
			}
			else if(pSrcData[byIdx] == 0x81)
			{
				memcpy(pData,&pSrcData[byIdx+1+1],pSrcData[byIdx+1]);
				*wTmp	= pSrcData[byIdx+1];
				byIdx	+= pSrcData[byIdx]+1+1;
			}
			else if(pSrcData[byIdx])
			{
				if(dwOad == 0x33000200)
				{//上报通道根据实际上报通道更新
					TProtocol *pPro=GethProtocol();
					uint32 portOAD=0x45000200,tidx=0;
					if(pPro!=NULL)
					{
						if(pPro->wPortType == PORT_PPP1)
							portOAD	= 0x45000200;
						else if(pPro->wPortType == PORT_PPP2)
							portOAD	= 0x45010200;
						else if(pPro->wPortType == PORT_ETNERNETA)
							portOAD	= 0x45100200;
						else if(pPro->wPortType == PORT_ETNERNETB)
							portOAD	= 0x45110200;
					}
					pData[tidx++] = dt_array;pData[tidx++] = 1;pData[tidx++] = dt_structure;pData[tidx++] = 2;
					pData[tidx++] = dt_OAD;
					if(MAR_LIAO_NING==GetUserType())
					{
						uint32 dwTmp;
						pData[1] = 2;
						if((pPro->wPortType == PORT_PPP1)||(pPro->wPortType == PORT_PPP2))
						{//GPRS
							dwTmp = 0x45100200;
							tidx += gdw698buf_OAD(&pData[tidx],&portOAD,TD21);
							pData[tidx++] = dt_unsigned;
							pData[tidx++] = BIT0;
							pData[tidx++] = dt_structure;pData[tidx++] = 2;
							pData[tidx++] = dt_OAD;
							tidx += gdw698buf_OAD(&pData[tidx],&dwTmp,TD21);
							pData[tidx++] = dt_unsigned;
							pData[tidx++] = 0;
						}
						else
						{//Enthnet
							dwTmp = 0x45000200;
							tidx += gdw698buf_OAD(&pData[tidx],&dwTmp,TD21);
							pData[tidx++] = dt_unsigned;
							pData[tidx++] = 0;
							pData[tidx++] = dt_structure;pData[tidx++] = 2;
							pData[tidx++] = dt_OAD;
							tidx += gdw698buf_OAD(&pData[tidx],&portOAD,TD21);
							pData[tidx++] = dt_unsigned;
							pData[tidx++] = BIT0;
						}
					}
					else
					{
						tidx += gdw698buf_OAD(&pData[tidx],&portOAD,TD21);
						pData[tidx++] = dt_unsigned;
						pData[tidx++] = BIT0;
					}
					*wTmp = (uint16)tidx;
					return TRUE;
				}
				else
					memcpy(pData,&pSrcData[byIdx+1],pSrcData[byIdx]);
				*wTmp	= pSrcData[byIdx];
				byIdx	+= pSrcData[byIdx]+1;
			}
			else
			{
				*pData = pSrcData[byIdx];
				*wTmp = 1;
			}
			return TRUE;
		}
		else
		{
			if(pSrcData[byIdx] == 0x82)
			{
				byIdx += MW(pSrcData[byIdx+1],pSrcData[byIdx+2])+1+2; //长度超1024
			}
			else if(pSrcData[byIdx] == 0x81)
			{
				byIdx += pSrcData[byIdx+1]+1+1; //长度超1024
			}
			else
				byIdx += pSrcData[byIdx]+1; //长度超1024
		}
	}
	if(i>=byNum)
	{
		if(pSrcData[byIdx++] ==0 )
			return FALSE;
		switch(oad)
		{
		case 0x60400200://采集启动时标
			pData[wLen++]	= dt_datetime_s;
			Sec2Time(MDW(pSrcData[byIdx],pSrcData[byIdx+1],pSrcData[byIdx+2],pSrcData[byIdx+3]),&tTime);
			DATETIME_S_Time(&dTime,&tTime,TD21);
			wLen	+= gdw698buf_DATETIME_S(&pData[wLen],&dTime,TD21);
			*wTmp	= wLen;
			return TRUE;
		case 0x60410200://采集结束时标
			pData[wLen++]	= dt_datetime_s;
			Sec2Time(MDW(pSrcData[byIdx+4],pSrcData[byIdx+5],pSrcData[byIdx+6],pSrcData[byIdx+7]),&tTime);
			DATETIME_S_Time(&dTime,&tTime,TD21);
			wLen	+= gdw698buf_DATETIME_S(&pData[wLen],&dTime,TD21);
			*wTmp	= wLen;
			return TRUE;
		case 0x60420200://采集存储时标
			pData[wLen++]	= dt_datetime_s;
			Sec2Time(MDW(pSrcData[byIdx+8],pSrcData[byIdx+9],pSrcData[byIdx+10],pSrcData[byIdx+11]),&tTime);
			DATETIME_S_Time(&dTime,&tTime,TD21);
			wLen	+= gdw698buf_DATETIME_S(&pData[wLen],&dTime,TD21);
			*wTmp	= wLen;
			return TRUE;
		}
	}
	return FALSE;
}

static uint16 _Event2Buf(uint16 wMPNo,uint32 oadd,uint8 *rcsd,uint8 *pEvent,uint8 *pBuf,uint16 Max_buf_len,BOOL bHaveHead,BOOL bHeadFrist)
{
uint16 wLen=0,i,j=0,wCSDNum,wTmpLen=1;
uint8 *pRCSD;
uint8 *pBuf2 = MemAlloc(2048);
CSD csdd;
uint16 wOfSetNum = 0;

	if(NULL == pBuf2)
		return 0;
	if(NULL == rcsd)
	{
		MemFree(pBuf2);
		return 0;
	}
	if(bHaveHead)
	{
		pRCSD	= rcsd;
		wCSDNum	= (uint16)get_csd_num_of_RCSD(pRCSD);
		if( !( pEvent[0] && (pEvent[3]<=wCSDNum) && (pEvent[1]==0) && (pEvent[2]==0) ) )
		{
			MemFree(pBuf2);
			return 0;
		}
		if(bHeadFrist)
		{
			wLen	+= gdw698buf_OAD(&pBuf2[wLen],(uint32*)&oadd,TD21);
			wTmpLen	= (uint16)objGetDataLen(dt_RCSD,pRCSD,MAX_NUM_NEST);
			memcpy(&pBuf2[wLen],pRCSD,wTmpLen);
			wLen	+= wTmpLen;
			pBuf2[wLen++]	= 1;
			pBuf2[wLen++]	= 0;//个数
		}
		for(i=0;i<wCSDNum;i++)
		{
			get_no_csd_of_RCSD(pRCSD,i,&csdd);
			if(csdd.choice == 0)
			{
				if(csdd.oad.value==0x202A0200)
				{
					TSA sa={0};				
					if (!GetMPAddr(wMPNo, &sa))
					{	
						if(wMPNo == 0xeeee)
						    pBuf2[wLen++] = dt_null;
						else
						{
							pBuf2[wLen++] = dt_TSA;
							wLen	+= gdw698buf_TSA(&pBuf2[wLen],&sa,TD21,TRUE);
						}   
					}
					else
						pBuf2[wLen++] = dt_null;
				}
				else if(csdd.oad.value==0x202B0200)
				{					
					pBuf2[wLen++] = dt_long_unsigned;
					wLen	+= gdw698Buf_long_unsigned(&pBuf2[wLen],&wMPNo,TD21);
				}
				else
				{
					if( _getEventContend(csdd.oad.value,pEvent,&pBuf2[wLen],&wTmpLen) )
						wLen	+= wTmpLen;
					else
						pBuf2[wLen++] = 0;
				}
			}
			else
			{
				pBuf2[wLen++]	= dt_array;
				pBuf2[wLen++]	= (uint8)(csdd.road.oadCols.nNum);
				for (j=0;j<(uint8)(csdd.road.oadCols.nNum);j++)
				{
					if( _getEventContend(csdd.road.oadCols.oad[j].value,pEvent,&pBuf2[wLen],&wTmpLen) )
						wLen	+= wTmpLen;
					else
						pBuf2[wLen++] = 0;
				}
			}
		}
	}
	else
	{
		pRCSD	= rcsd;
		wCSDNum	= (uint16)get_csd_num_of_RCSD(pRCSD);
		if(wMPNo == 0)
		{
			pBuf2[wLen++]	= dt_structure;
			pBuf2[wLen++]	= (uint8)wCSDNum;//个数
		}
		if(!(pEvent[0]))
		{
			MemFree(pBuf2);
			return 0;
		}
		if(bHeadFrist)
		{
			wLen	+= gdw698buf_OAD(&pBuf2[wLen],(uint32*)&oadd,TD21);
			wTmpLen	= (uint16)objGetDataLen(dt_RCSD,pRCSD,MAX_NUM_NEST);
			memcpy(&pBuf2[wLen],pRCSD,wTmpLen);
			wLen	+= wTmpLen;
			pBuf2[wLen++]	= 1;
			wOfSetNum = wLen;
			pBuf2[wLen++]	= 0;//个数
		}
		for(i=0;i<wCSDNum;i++)
		{
			get_no_csd_of_RCSD(pRCSD,i,&csdd);
			if(csdd.choice == 0)
			{
				if(csdd.oad.value==0x202A0200)
				{
					TSA sa={0};
					pBuf2[wLen++] = 85;
					if (GetMPAddr(wMPNo, &sa))
						wLen	+= gdw698buf_TSA(&pBuf2[wLen],&sa,TD21,TRUE);
					else
						pBuf2[wLen++] = 0;
				}
				else if(csdd.oad.value==0x202B0200)
				{					
					pBuf2[wLen++] = dt_long_unsigned;
					wLen	+= gdw698Buf_long_unsigned(&pBuf2[wLen],&wMPNo,TD21);
				}
				else
				{
					if( _getEventContend(csdd.oad.value,pEvent,&pBuf2[wLen],&wTmpLen) )
						wLen	+= wTmpLen;
					else
						pBuf2[wLen++] = 0;
				}
			}
			else
			{
				pBuf2[wLen++]	= dt_array;
				pBuf2[wLen++]	= (uint8)(csdd.road.oadCols.nNum);
				for (j=0;j<(uint8)(csdd.road.oadCols.nNum);j++)
				{
					if( _getEventContend(csdd.road.oadCols.oad[j].value,pEvent,&pBuf2[wLen],&wTmpLen) )
						wLen	+= wTmpLen;
					else
						pBuf2[wLen++] = 0;
				}
			}
		}
	}
	if(wLen < Max_buf_len)
	{
		memcpy(pBuf,pBuf2,wLen);
		if(wOfSetNum)
			pBuf[wOfSetNum] = 1;
	}
	else
		wLen	= 0xFFFF;
	MemFree(pBuf2);
	return wLen;
}

static uint16 _ReadTTUEvent(uint32 oadd,RSD *rsd,uint8 *prcsd,uint8 *pData,uint16 Max_buf_len,BOOL bHeadAdd)
{//读终端事件
uint16 wEventLen=0,i,wDataLen = 0,wNum = 0;
uint32 wCSDNum=0;
uint8 *pEvent = MemAlloc(4096);
uint8 bySel = 0;
uint32 dwStart,dwEnd,dwHandle = 0;
TTime tTime;
CSD csdd2={0},csd={0};

	if(NULL == pEvent) 
		return 0;
	switch(rsd->choice)
	{
	case 2:
		if(rsd->sel2.oad.value	== 0x201E0200)
		{//事件发生时间
			if((rsd->sel2.from.type == dt_datetime_s)
				&&(rsd->sel2.to.type == dt_datetime_s)				
				&&(rsd->sel2.oad.value == 0x201e0200))
			{
				DATETIME_S sTime={0};
				memcpy(&sTime,&rsd->sel2.from.tmVal,sizeof(DATETIME_S));
				DATETIME_S_Time(&sTime,&tTime,TD12);
				dwStart	= Time2Sec(&tTime);
				memcpy(&sTime,&rsd->sel2.to.tmVal,sizeof(DATETIME_S));
				DATETIME_S_Time(&sTime,&tTime,TD12);
				dwEnd	= Time2Sec(&tTime);
				bySel = 2;
			}
		}
		break;
	case 6: //采集启动时标
	case 7:	//存贮时标
	case 8:
		DATETIME_S_Time(&rsd->sel7.start,&tTime,TD12);
		dwStart	= Time2Sec(&tTime);
		DATETIME_S_Time(&rsd->sel7.end,&tTime,TD12);
		dwEnd	= Time2Sec(&tTime);
		bySel = 2;
		break;
	case 9: //最近几次(指定电表)
		dwStart = 0;
		dwEnd   = 16;
		bySel	= 0xFF;
		if(rsd->sel9.nLast == 0)
			rsd->sel9.nLast = 1;
		break;
	}
	wCSDNum	= get_csd_num_of_RCSD(prcsd);
	csdd2.choice = 1;
	csdd2.road.oadMain.value = oadd;
	csdd2.road.oadCols.nNum = 0;
	for (i=0;i<wCSDNum;i++)
	{
		get_no_csd_of_RCSD(prcsd,i,&csd);
		csdd2.road.oadCols.nNum++;
		csdd2.road.oadCols.oad[i].value = csd.oad.value;
	}
	if(csdd2.choice == 1)
	{
		if ( !gdw698_read_event_record_begin(0, bySel,dwStart,dwEnd, &csdd2, &dwHandle, &wNum) )
		{
			MemFree(pEvent);
			return FALSE;
		}
	}
	for(i=0;i<wNum;i++)
	{
		wDataLen	= 4096;
		if( gdw698_read_event_record_step(dwHandle,NULL, pEvent, &wDataLen) )
		{
			wEventLen = _Event2Buf(0xFFFF,oadd,prcsd,pEvent,pData,Max_buf_len,FALSE,bHeadAdd);
			break;
		}
	}
	gdw698_read_event_record_stop(dwHandle);
	MemFree(pEvent);
	return wEventLen;
}

//byReqType = 1时按序号,其余按地址
BOOL ReadNewEvent(int userNo,uint8 byReqType,uint8 *pData,uint16 *pwdata_len,uint32 *mainoad)
{//读需要上报的事件
TAlmsCtrl *p=gpAlmCtrl;
uint16 i;
TMeterEvent *pMeterEvent;
uint32 CSDNum=0;
uint32 TmpLen=0;
uint8 rcsd[300];
CSD csdd;
RSD rsdd;

	if((userNo < 0)||(NULL == p))
		return FALSE;
	while(p->r_pos[userNo] != p->wPtr)
	{
		pMeterEvent = &p->meterEvent[(p->r_pos[userNo])%MAX_RAM_EVENT_NUM];
		if(pMeterEvent->validFlag == 0)
		{
			p->r_pos[userNo]++;
			continue;
		}
		if(((pMeterEvent->eventRoad.oadMain.value>>24) == 0x31) || ((pMeterEvent->eventRoad.oadMain.value>>24) == 0x32)
			|| (pMeterEvent->eventRoad.oadMain.value == 0x30300200) || (pMeterEvent->eventRoad.oadMain.value == 0x35000200)
			|| ( ( (pMeterEvent->eventRoad.oadMain.value == 0x36000200) || (pMeterEvent->eventRoad.oadMain.value == 0x36010200)
			|| (pMeterEvent->eventRoad.oadMain.value == 0x36020200) ) && pMeterEvent->wMPNo==0 )
			)
		{//终端事件
			if(!_alm_IsNeedUp(((pMeterEvent->eventRoad.oadMain.value&0xFFFF0000)+0x0800)))
			{			
				p->r_pos[userNo]++;
				continue;
			}
			break;
		}
		break;
	}
	if(p->r_pos[userNo] == p->wPtr)
		return FALSE;

	if(HIWORD(pMeterEvent->eventRoad.oadMain.value)==0x601B)
	{
		uint32 MainOAD=0x601B0200,oad=0x601A0200;
		rsdd.choice		= 1;
		rsdd.sel1.oad.value = 0x601B0200;
		rsdd.sel1.value.byVal    = LLBYTE(pMeterEvent->eventRoad.oadMain.value);
		//60 1A 02 00 01 00 60 1B 02 00 01 01
		TmpLen	+= gdw698buf_OAD(&pData[TmpLen],&oad,TD21);
		pData[TmpLen++] = 1;
		pData[TmpLen++] = 0;
		TmpLen	+= gdw698buf_OAD(&pData[TmpLen],&MainOAD,TD21);
		pData[TmpLen++] = dt_array;
		pData[TmpLen++] = 1;
		TmpLen += ReadMeterTrans(MainOAD,&rsdd,NULL,&pData[TmpLen],1024);
		*pwdata_len = (uint16)TmpLen;		
		pMeterEvent->eventRoad.oadMain.value = 0;
		pMeterEvent->eventRoad.oadCols.nNum = 0;
		return TRUE;
	}
	if(((pMeterEvent->eventRoad.oadMain.value>>24) == 0x31) || ((pMeterEvent->eventRoad.oadMain.value>>24) == 0x32)
		|| (pMeterEvent->eventRoad.oadMain.value == 0x30300200)
		|| ((pMeterEvent->wMPNo == 0)&&((pMeterEvent->eventRoad.oadMain.value == 0x35000200) 
		|| (pMeterEvent->eventRoad.oadMain.value == 0x36000200) || (pMeterEvent->eventRoad.oadMain.value == 0x36010200)
		|| (pMeterEvent->eventRoad.oadMain.value == 0x3E630200) || (pMeterEvent->eventRoad.oadMain.value == 0x3E640200)
		|| (pMeterEvent->eventRoad.oadMain.value == 0x36020200))))
	{
		uint32 dwTMMP = 0;
		TTime tTime;
		rsdd.choice = 6;
		if(pMeterEvent->dwLastNum==0) 
		{
			p->r_pos[userNo]++;
			return FALSE;
		}	
		Sec2Time(pMeterEvent->dwLastNum-1,&tTime);
		DATETIME_S_Time(&rsdd.sel6.start,&tTime,TD21);
		Sec2Time(pMeterEvent->dwLastNum+1,&tTime);
		DATETIME_S_Time(&rsdd.sel6.end,&tTime,TD21);
		if(pMeterEvent->eventRoad.oadCols.nNum==0)
		{
			CSDNum	= 4;
			TmpLen	= gdw698Buf_Num(rcsd,&CSDNum,TD21);
			csdd.choice	= 0;
			csdd.oad.value	= 0x20220200;
			TmpLen	+= gdw698buf_CSD(&rcsd[TmpLen],&csdd,TD21);
			csdd.oad.value	= 0x201E0200;
			TmpLen	+= gdw698buf_CSD(&rcsd[TmpLen],&csdd,TD21);
			csdd.oad.value	= 0x20200200;
			TmpLen	+= gdw698buf_CSD(&rcsd[TmpLen],&csdd,TD21);
			csdd.oad.value	= 0x20240200;
			TmpLen	+= gdw698buf_CSD(&rcsd[TmpLen],&csdd,TD21);
			if(pMeterEvent->eventRoad.oadMain.value == 0x31060200)
			{
				CSDNum++;
				dwTMMP = 0x33090206;
				csdd.choice	= 0;
				csdd.oad.value	= dwTMMP;
				TmpLen	+= gdw698buf_CSD(&rcsd[TmpLen],&csdd,TD21);
				gdw698Buf_Num(rcsd,&CSDNum,TD21);
			}			
		}
		else
		{
			csdd.choice	= 0;
			CSDNum = pMeterEvent->eventRoad.oadCols.nNum;
			TmpLen	= gdw698Buf_Num(rcsd,&CSDNum,TD21);
			for (i=0;i<CSDNum;i++)
			{
				csdd.oad.value	= pMeterEvent->eventRoad.oadCols.oad[i].value;
				TmpLen	+= gdw698buf_CSD(&rcsd[TmpLen],&csdd,TD21);
			}
		}
		*mainoad = pMeterEvent->eventRoad.oadMain.value;		
		*pwdata_len = _ReadTTUEvent(pMeterEvent->eventRoad.oadMain.value,&rsdd,rcsd,pData,1024,TRUE);
	}
	else if((pMeterEvent->eventRoad.oadMain.value>>16) ==0xFF10)
	{
		if(DB_Read_Normal(pMeterEvent->wMPNo,pMeterEvent->eventRoad.oadMain.value,pData,*pwdata_len))
		{
			TmpLen = MW(pData[0],pData[1]);
			if(TmpLen > 2)
			{
				memcpy(pData,&pData[2],(TmpLen-2));
				*pwdata_len = (uint16)(TmpLen-2);//去掉长度字节
			}
			else
				*pwdata_len = 0;
		}
		else
			*pwdata_len = 0;
		*mainoad = pMeterEvent->eventRoad.oadMain.value;		
	}
	else if( (pMeterEvent->eventRoad.oadMain.value>>16) == 0x6EF3 )
	{
		uint32 toad = 0x60120300;
		uint8 data[800];
		TmpLen	+= gdw698buf_OAD(&pData[TmpLen],&toad,TD21);
		pData[TmpLen++] = 2;
		pData[TmpLen++] = 0;
		toad = 0x202A0200;
		TmpLen	+= gdw698buf_OAD(&pData[TmpLen],&toad,TD21);
		pData[TmpLen++] = 0;
		toad = 0x6ef30200;
		TmpLen	+= gdw698buf_OAD(&pData[TmpLen],&toad,TD21);		
		if(DB_Read_Normal(pMeterEvent->wMPNo,pMeterEvent->eventRoad.oadMain.value,data,sizeof(data)) )
		{
			uint16 wTmp = MW(data[0],data[1]);
			if(wTmp > 2)
			{
				memcpy(&pData[TmpLen],&data[2],(wTmp-2));
				TmpLen += wTmp;
				*pwdata_len = (uint16)TmpLen;
			}
			else
			{
				*pwdata_len = 0;
			}
		}
		else
			*pwdata_len = 0;
	}
	else
	{
		rsdd.choice = 10;
		rsdd.sel10.ms.choice = 4;
		rsdd.sel10.ms.msi.idx[0] = pMeterEvent->wMPNo;
		rsdd.sel10.ms.msi.size   = 1;
		rsdd.sel10.nTimes = 1;
		CSDNum	= 2+3;
		TmpLen	= gdw698Buf_Num(rcsd,&CSDNum,TD21);
		csdd.choice	= 0;
		if(byReqType)
			csdd.oad.value	= 0x202B0200;//测量点序号
		else
			csdd.oad.value	= 0x202A0200;
		TmpLen	+= gdw698buf_CSD(&rcsd[TmpLen],&csdd,TD21);

		csdd.choice	= 0;
		csdd.oad.value	= 0x60400200;
		TmpLen	+= gdw698buf_CSD(&rcsd[TmpLen],&csdd,TD21);
		csdd.choice	= 0;
		csdd.oad.value	= 0x60410200;
		TmpLen	+= gdw698buf_CSD(&rcsd[TmpLen],&csdd,TD21);
		csdd.choice	= 0;
		csdd.oad.value	= 0x60420200;
		TmpLen	+= gdw698buf_CSD(&rcsd[TmpLen],&csdd,TD21);

		csdd.choice	= 1;
		csdd.road.oadMain.value = pMeterEvent->eventRoad.oadMain.value;
		csdd.road.oadCols.nNum = pMeterEvent->eventRoad.oadCols.nNum;
		for (i=0;i<csdd.road.oadCols.nNum;i++)
		{
			csdd.road.oadCols.oad[i].value = pMeterEvent->eventRoad.oadCols.oad[i].value;
		}
		TmpLen	+= gdw698buf_CSD(&rcsd[TmpLen],&csdd,TD21);
		*pwdata_len = ReadMeterEvent(0x60120300,pMeterEvent->wMPNo,&rsdd,rcsd,pData,1024,TRUE);
	}
	*mainoad = pMeterEvent->eventRoad.oadMain.value;
	//没有对应的事件
	if(*pwdata_len == 0)
		p->r_pos[userNo]++;
	return (*pwdata_len>0);
}

#define MAX_EVENT_NUM	16
uint16 GetOADEventMax(uint32 oadd)
{
uint16 wNum=0;

	DB_Read_Normal(0, oadd, &wNum,sizeof(uint16));
	if (wNum == 0 || wNum > MAX_EVENT_NUM)
		return MAX_EVENT_NUM;
	return wNum;
}

void SetOADEventMax(uint32 oadd, uint16 wNum)
{
	if (wNum == 0 || wNum > MAX_EVENT_NUM)
		wNum = MAX_EVENT_NUM;
	DB_Write_Normal(0, oadd, &wNum, sizeof(uint16));
}

///////////////////////////////////////////////////////////////
//	函 数 名 : ReadEvent
//	函数功能 : 读事件数据
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2017年8月1日
//	返 回 值 : DAR
//	参数说明 : uint32 oadd,
//				RSD *rsd,
//				uint8 *prcsd,--可能为空值
//				uint8 *pData,
//				uint16 Max_buf_len
///////////////////////////////////////////////////////////////
uint16 ReadEvent(uint32 oadd,TSA *psa,uint32 dwHandle,RSD *rsd,uint8 *prcsd,uint8 *pData,uint16 Max_buf_len,BOOL bHeadAdd)
{//读终端事件
uint16 wEventLen=0;

	if(NULL != pData)
	{
		wEventLen	= _Event2Buf(0,oadd,prcsd,pData,pData,Max_buf_len,TRUE,bHeadAdd);
	}	
	return wEventLen;
}

uint16 ReadMeterEvent(uint32 oadd,uint16 wMPNo,RSD *rsd,uint8 *prcsd,uint8 *pData,uint16 Max_buf_len,BOOL bHeadAdd)
{//读电表事件
uint16 wEventLen=0,i,wDataLen = 0,wNum = 0,wCSDNum, wReadNum = 1;
uint8 *pEvent = MemAlloc(2048);
uint8 bySel = 0, byRealNum = 0;
uint32 dwStart,dwEnd,dwHandle = 0;
TTime tTime;
CSD csdd2;
TSA sa={0};

	if(NULL != pEvent)
	{
		switch(rsd->choice)
		{
		case 2:
			if(rsd->sel2.oad.value	== 0x201E0200)
			{//事件发生时间
				if((rsd->sel2.from.type == dt_datetime_s)
					&&(rsd->sel2.to.type == dt_datetime_s)					
					&&(rsd->sel2.oad.value == 0x201e0200))
				{
					DATETIME_S sTime={0};
					memcpy(&sTime,&rsd->sel2.from.tmVal,sizeof(DATETIME_S));
					DATETIME_S_Time(&sTime,&tTime,TD12);
					dwStart	= Time2Sec(&tTime);
					memcpy(&sTime,&rsd->sel2.to.tmVal,sizeof(DATETIME_S));
					DATETIME_S_Time(&sTime,&tTime,TD12);
					dwEnd	= Time2Sec(&tTime);
					bySel = 2;
				}
			}
			break;
		case 6: //采集启动时标
		case 7:	//存贮时标
		case 8:
			DATETIME_S_Time(&rsd->sel7.start,&tTime,TD12);
			dwStart	= Time2Sec(&tTime);
			DATETIME_S_Time(&rsd->sel7.end,&tTime,TD12);
			dwEnd	= Time2Sec(&tTime);
			bySel = 2;
			break;
		case 10: //最近几次(指定电表)
			{
				TTime time;
				GetTime(&time);
				bySel = 2;
				dwStart = 0;
				dwEnd = Time2Sec(&time);
				if(rsd->sel10.nTimes > 0)
					wReadNum = rsd->sel10.nTimes;
				break;
			}
			break;
		}
		wCSDNum	= (uint16)get_csd_num_of_RCSD(prcsd);
		for (i=0;i<wCSDNum;i++)
		{
			get_no_csd_of_RCSD(prcsd,i,&csdd2);
			if(csdd2.choice == 1)
			{
				if(!gdw698_read_event_record_begin(wMPNo, bySel,dwStart,dwEnd, &csdd2, &dwHandle, &wNum) )
				{
					MemFree(pEvent);
					return FALSE;
				}
				if(wNum == 0)
					gdw698_read_event_record_stop(dwHandle);
				break;
			}			
		}
		if(wNum)
		{
			if(wMPNo == 0xeeee)
			{
				sa.len = 5;
				sa.addr[0] = 0x11;sa.addr[1] = 0x11;sa.addr[2] = 0x11;
				sa.addr[3] = 0x11;sa.addr[4] = 0x11;sa.addr[5] = 0x11;
			}		
			else if(wMPNo)
				GetMPAddr(wMPNo, &sa);
			for(i = 0; (i < wReadNum) && (i < wNum); i++)
			{
				wDataLen	= 2048;
				if( gdw698_read_event_record_step(dwHandle,&sa, pEvent, &wDataLen) )
				{
					uint16 wTmpLen = _Event2Buf(wMPNo,oadd,prcsd,pEvent,pData + wEventLen,Max_buf_len - wEventLen,FALSE,bHeadAdd);
					if((uint32)(wEventLen + (uint32)wTmpLen) > (uint32)Max_buf_len)
						break;
					wEventLen += wTmpLen;
					byRealNum++;
				}
			}
			if(10 == rsd->choice)
			{//用于返回上*次实际读到记录数
				rsd->sel10.nTimes = byRealNum;
			}
			gdw698_read_event_record_stop(dwHandle);
		}
		MemFree(pEvent);
	}	
	return wEventLen;
}

uint16 ReadOADEvent(CSD *pCSD,uint8 *pData,uint16 wMaxBufLen,uint8 *pEvent)
{
uint32 i =0;
uint16 wLen = 0,wTmpLen = 0;

	pData[wLen++] = dt_structure;
	pData[wLen++] = (uint8)(pCSD->road.oadCols.nNum);
 	for (i=0;i<(uint8)(pCSD->road.oadCols.nNum);i++)
	{
		if( _getEventContend(pCSD->road.oadCols.oad[i].value,pEvent,&pData[wLen],&wTmpLen) )
			wLen	+= wTmpLen;
		else
			pData[wLen++] = 0;
	}
	return wLen;
}

void WriteTimeSetEvent(uint16 wMPNo,TTime *pBTime,TTime *pFTime)
{//更新电能表对时事件
uint32 oadd = 0x31140300;
OOP_EVENT_T Event698={0};
uint8 wDataLen = 0,i=0;
OOP_EVT_OADS_T para={0};
OOP_EVTBUF_T *pData = &Event698.data;
DATETIME_S dateTime_s;

	if(!alm_IsEn((oadd)))
		return;
	//RCSD
	Event_Para_Read(oadd,&para);
	if(para.nNum>OOP_MAX_EVT_OADS)
		return;
	pData->cols.nNum = para.nNum;
	for(i=0;i<para.nNum;i++)
	{
		pData->cols.oad[i].value = para.oad[i].value;
	}
	//数据
	for(i=0;i<para.nNum;i++)
	{
		uint8 wTmpLen = 0;
		if(para.oad[i].value == 0x40002200)
		{
			pData->buf[wDataLen++] = dt_datetime_s;
			wTmpLen++;
			DATETIME_S_Time(&dateTime_s,pBTime,TD21);
			wDataLen	+= (uint8)gdw698buf_DATETIME_S(&pData->buf[wDataLen],&dateTime_s,TD21);
			wTmpLen		+= 7/*sizeof(DATETIME_S)*/;
		}
		else if(para.oad[i].value == 0x40008200)
		{
			wTmpLen++;
			pData->buf[wDataLen++] = dt_datetime_s;
			DATETIME_S_Time(&dateTime_s,pFTime,TD21);
			wDataLen	+= (uint8)gdw698buf_DATETIME_S(&pData->buf[wDataLen],&dateTime_s,TD21);
			wTmpLen		+= 7/*sizeof(DATETIME_S)*/;
		}
		else
		{
			pData->buf[wDataLen++] = 0;
			wTmpLen++;
		}
		pData->idLen[i] = wTmpLen;
	}
	DATETIME_S_Time(&Event698.tmStart,pBTime,TD21);
	DATETIME_S_Time(&Event698.tmEnd,pBTime,TD21);
	Event698.data.len	= wDataLen;	
	WriteEvent(0,0x31140200, &Event698);
}

void WriteEKAlmEvent(uint8 byGRPNo,uint16 wOI,GRP_CI fixVal)
{//电控告警
uint32 oadd = 0x32030300;
OOP_EVENT_T Event698={0};
int16 wDataLen = 0;
uint8 byI;
uint8 wTmpLen;
OI grpOAD=0x2300;
OOP_EVT_OADS_T para={0};
OOP_EVTBUF_T *pData = &Event698.data;

	if(!alm_IsEn(oadd))
		return;
	Event_Para_Read(oadd,&para);
	if(para.nNum>OOP_MAX_EVT_OADS)
		return;
	Event698.source.oi = wOI;
	grpOAD |= byGRPNo;
	pData->cols.nNum = para.nNum;
	for( byI=0; byI<para.nNum; byI++)
	{
		pData->cols.oad[byI].value = para.oad[byI].value;
	}
	for( byI=0; byI<para.nNum; byI++)
	{
		wTmpLen = 0;
		switch(para.oad[byI].value)
		{
		case 0x810E0200://控制对象
			pData->buf[wDataLen++] = dt_OI;
			wDataLen += gdw698buf_OI(&pData->buf[wDataLen],&grpOAD,TD21);
			wTmpLen = 3;
			break;
		case 0x81100200://定值
			pData->buf[wDataLen++] = dt_long64;
			wDataLen += gdw698Buf_long64(&pData->buf[wDataLen],&fixVal,TD21);
			wTmpLen = 9;
			break;
		default:
			pData->buf[wDataLen++] = 0;
			wTmpLen = 1;
			break;
		}
		pData->idLen[byI] = wTmpLen;
	}
	Event698.data.len	= (uint8)wDataLen;	
	WriteEvent(0,0x32030200, &Event698);
}

void WriteEKEvent(uint8 byGRPNo,uint8 byAlmSwNo,uint16 wOI,GRP_CI fixVal,GRP_CI nTmpDD)
{//电控跳闸事件
uint32 oadd = 0x32010300;
OOP_EVENT_T Event698={0};
int16 wDataLen = 0;
uint8 byI;
uint8 wTmpLen;
OI grpOAD=0x2300;
OOP_EVT_OADS_T para={0};
OOP_EVTBUF_T *pData = &Event698.data;
uint8 bySw = (1<<(byAlmSwNo-1));

	if(!alm_IsEn(oadd))
		return;
	Event_Para_Read(oadd,&para);
	if(para.nNum>OOP_MAX_EVT_OADS)
		return;
	Event698.source.oi = wOI;
	grpOAD |= byGRPNo;
	pData->cols.nNum = para.nNum;
	for( byI=0; byI<para.nNum; byI++)
	{
		pData->cols.oad[byI].value = para.oad[byI].value;
	}
	for( byI=0; byI<para.nNum; byI++)
	{
		wTmpLen = 0;
		switch(para.oad[byI].value)
		{
		case 0x810E0200://控制对象
			pData->buf[wDataLen++] = dt_OI;
			wDataLen += gdw698buf_OI(&pData->buf[wDataLen],&grpOAD,TD21);
			wTmpLen = 3;
			break;
		case 0x810F0200://轮次
			pData->buf[wDataLen++] = dt_bit_string;
			pData->buf[wDataLen++] = 8;
			wDataLen += gdw698buf_Bit8Str(&pData->buf[wDataLen],&bySw,TD21);
			wTmpLen = 3;
			break;
		case 0x81100200://定值
			pData->buf[wDataLen++] = dt_long64;
			wDataLen += gdw698Buf_long64(&pData->buf[wDataLen],&fixVal,TD21);
			wTmpLen = 9;
			break;
		case 0x23014900://总加组正向有功总电量
			pData->buf[wDataLen++] = dt_long64;
			wDataLen += gdw698Buf_long64(&pData->buf[wDataLen],&nTmpDD,TD21);
			wTmpLen = 9;
			break;
		default:
			pData->buf[wDataLen++] = 0;
			wTmpLen = 1;
			break;
		}
		pData->idLen[byI] = wTmpLen;
	}
	Event698.data.len	= (uint8)wDataLen;	
	WriteEvent(0,0x32010200, &Event698);
}

void WritePKEvent(uint8 byGRPNo,uint8 bySwNo,uint8 byYKJumpType,int64 n2MinPower,int64 nJumpPower)
{//写功控事件
uint32 oadd = 0x32000300;
OOP_EVENT_T Event698={0};
int16 wDataLen = 0;
uint8 byI;
uint8 wTmpLen;
OI grpOAD=0x2300;
OOP_EVT_OADS_T para={0};
OOP_EVTBUF_T *pData = &Event698.data;
uint8 bySw = (1<<(bySwNo-1));

	if(!alm_IsEn(oadd))
		return;
	Event_Para_Read(oadd,&para);
	if(para.nNum>OOP_MAX_EVT_OADS)
		return;
	if((byYKJumpType>=MT_PDPK) && (byYKJumpType<=MT_TMPK))
		Event698.source.oi = 0x8106 - (byYKJumpType-MT_PDPK);
	grpOAD |= byGRPNo;
	pData->cols.nNum = para.nNum;
	for( byI=0; byI<para.nNum; byI++)
	{
		pData->cols.oad[byI].value = para.oad[byI].value;
	}
	for( byI=0; byI<para.nNum; byI++)
	{
		wTmpLen = 0;
		switch(para.oad[byI].value)
		{
		case 0x810E0200://控制对象
			pData->buf[wDataLen++] = dt_OI;
			wDataLen += gdw698buf_OI(&pData->buf[wDataLen],&grpOAD,TD21);
			wTmpLen = 3;
			break;
		case 0x810F0200://轮次
			pData->buf[wDataLen++] = dt_bit_string;
			pData->buf[wDataLen++] = 8;
			wDataLen += gdw698buf_Bit8Str(&pData->buf[wDataLen],&bySw,TD21);
			wTmpLen = 3;
			break;
		case 0x20041201://2分钟后功率
			pData->buf[wDataLen++] = dt_long64;
			wDataLen += gdw698Buf_long64(&pData->buf[wDataLen],&n2MinPower,TD21);
			wTmpLen = 9;
			break;
		case 0x23012300://跳闸发生前总加有功功率
			pData->buf[wDataLen++] = dt_long64;
			wDataLen += gdw698Buf_long64(&pData->buf[wDataLen],&nJumpPower,TD21);
			wTmpLen = 9;
			break;
		default:
			pData->buf[wDataLen++] = 0;
			wTmpLen = 1;
			break;
		}
		pData->idLen[byI] = wTmpLen;
	}
	Event698.data.len	= (uint8)wDataLen;	
	WriteEvent(0,0x32000200, &Event698);
}

void WriteYKEvent(uint8 bySwNo,uint8 byType,int64 nJumpPower)
{//遥控跳闸事件
uint32 oadd = 0x31150200;
OOP_EVENT_T Event698={0};
uint8 Len=0;

	if(!alm_IsEn((oadd)))
		return;
	Event698.source.oad.value = 0xF2050200+bySwNo;//继电器单元
	Event698.data.cols.nNum = 1;
	Event698.data.cols.oad[0].value = 0x330A0206;
	Event698.data.buf[Len++] = dt_enum;
	Event698.data.buf[Len++] = byType;
	Event698.data.idLen[0] = Len;
	Event698.data.len = Len;
	WriteEvent(0,0x31150200, &Event698);
}

void WriteBEvent(uint8 byGRPNo,uint8 byEKType,int64 dlValue)
{//购电参数设置记录事件
uint32 oadd = 0x32020200;
OOP_EVENT_T Event698={0};
uint8 wDataLen = 0;

	if(!alm_IsEn((oadd)))
		return;
	Event698.source.oi	= 0x2300+byGRPNo;
	Event698.data.cols.nNum = 1;
	Event698.data.cols.oad[0].value = 0x810C2201;
	//RCSD
	Event698.data.buf[wDataLen++] = dt_long64;
	wDataLen	+= (uint8)gdw698Buf_long64(&Event698.data.buf[wDataLen],&dlValue,TD21);
	Event698.data.idLen[0] = wDataLen;
	Event698.data.len	= wDataLen;
	WriteEvent(0,0x32020200, &Event698);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : WritePowerOnEvent
//	函数功能 : 更新上电事件
//	处理过程 : 
//	备    注 : 
//	作    者 : 王本伟
//	时    间 : 2021年5月7日
//	返 回 值 : void
//	参数说明 : uint32 dwPowerOffTime,
//				uint32 dwPowerOnTime,
//				uint8 byProtery
///////////////////////////////////////////////////////////////
void WritePowerOnEvent(uint32 dwPowerOffTime,uint32 dwPowerOnTime,uint8 byProtery)
{
uint32 oadd = 0x31060200;
OOP_EVENT_T Event698={0};
uint8 byDataLen = 0;
TTime ttime;
int i;

	if(!alm_IsEn((oadd)))
		return;
	Sec2Time(dwPowerOffTime,&ttime);
	DATETIME_S_Time(&Event698.tmStart, &ttime, TD21);
	Sec2Time(dwPowerOnTime,&ttime);
	DATETIME_S_Time(&Event698.tmEnd, &ttime, TD21);
	//RCSD
	Event698.data.cols.nNum = 1;
	Event698.data.cols.oad[0].value = 0x33090206;

	//数据
	Event698.source.nValue = 1;
	Event698.data.buf[byDataLen++]   = dt_bit_string;
	Event698.data.buf[byDataLen++]   = 8;
	Event698.data.buf[byDataLen]     = 0;
	for(i=0;i<8;i++)
	{
		if(byProtery & (1<<i))
			Event698.data.buf[byDataLen] |= (uint8)(1<<(7-i));
	}
	byDataLen++;
	Event698.data.idLen[0] = byDataLen;
	Event698.data.len	= byDataLen;
	WriteEvent(0,oadd, &Event698);
}

void WritePowerOffEvent(uint32 dwStopTime,uint32 dwOnTime,BOOL bHaveOn)
{//终端停电
uint32 oadd = 0x31060200;
OOP_EVENT_T Event698={0};
uint8 byDataLen = 0;
uint8 byFlag = 0;
TTime ttime;

	if(!alm_IsEn((oadd)))
		return;
	Event698.data.cols.nNum = 1;
	Event698.data.cols.oad[0].value = 0x33090206;
	Sec2Time(dwStopTime,&ttime);
	DATETIME_S_Time(&Event698.tmStart, &ttime, TD21);
	if(bHaveOn)
	{
		Sec2Time(dwOnTime,&ttime);
		DATETIME_S_Time(&Event698.tmEnd,&ttime,TD21);
	}
	Event698.source.nValue = 0;
	Event698.data.buf[byDataLen++] = dt_bit_string;
	Event698.data.buf[byDataLen++] = 8;
	byFlag = BIT7;
	Event698.data.buf[byDataLen++] = byFlag;//..BIT7; //事件正常
	Event698.data.idLen[0]	= byDataLen;
	Event698.data.len		= byDataLen;
	WriteEvent(0,oadd, &Event698);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : WriteYXEvent
//	函数功能 :  更新遥信变位事件
//	处理过程 : 
//	备    注 : 
//	作    者 : 王本伟
//	时    间 : 2021年5月7日
//	返 回 值 : void
//	参数说明 : uint8 byStatus,
//				uint8 byBW
//				TTime pTime
///////////////////////////////////////////////////////////////
void WriteYXEvent(uint8 byStatus,uint8 byBW,TTime *pTime)
{
uint16 wDataLen=0,i;
uint32 oadd = 0x31040200;
OOP_EVENT_T Event698={0};
uint8 byJ=0,wTmpLen = 0;
OOP_EVT_OADS_T para={0};
OOP_EVTBUF_T *pData = &Event698.data;
TTime occtime;

	if(!alm_IsEn(oadd))
		return;
	if(NULL != pTime)
		memcpy(&occtime,pTime,sizeof(TTime));
	else
		GetTime(&occtime);
	Event_Para_Read(oadd,&para);
	if(para.nNum > OOP_MAX_EVT_OADS)
		return;
	pData->cols.nNum = para.nNum;
	for(i=0;i<para.nNum;i++)
	{
		pData->cols.oad[i].value = para.oad[i].value;
	}
	//数据
	for( i=0; i<para.nNum; i++)
	{
		wTmpLen = 0;
		if(para.oad[i].value == 0x201E4200)
		{
			DATETIME_S dateTime_s;
			DATETIME_S_Time(&dateTime_s,&occtime,TD21);
			pData->buf[wDataLen++] = dt_datetime_s;
			wTmpLen++;
			wDataLen	+= gdw698buf_DATETIME_S(&pData->buf[wDataLen],&dateTime_s,TD21);
			wTmpLen		+= 7;
		}
		else if(HIWORD(para.oad[i].value)==0xF203)
		{
			byJ = LLBYTE(para.oad[i].value);
			if(byJ)
			{
				pData->buf[wDataLen++] = dt_structure; //结构体
				pData->buf[wDataLen++] = 2;
				pData->buf[wDataLen++] = dt_unsigned;
				pData->buf[wDataLen++] = (byStatus&(1<<(byJ-1)))?1:0;
				pData->buf[wDataLen++] = dt_unsigned;
				pData->buf[wDataLen++] = (byBW&(1<<(byJ-1)))?1:0;
				wTmpLen = 6;
			}
		}
		else
		{
			pData->buf[wDataLen++] = 0;
			wTmpLen++;
		}
		pData->idLen[i] = wTmpLen;
	}
	DATETIME_S_Time(&Event698.tmStart, &occtime, TD21);
	DATETIME_S_Time(&Event698.tmEnd, &occtime, TD21);
	Event698.data.len	= (uint8)wDataLen;
	WriteEvent(0,oadd, &Event698);
}
///////////////////////////////////////////////////////////////
//	函 数 名 : WriteDoorBWEvent
//	函数功能 : 门节点上盖变位事件
//	处理过程 :
//	备    注 :
//	作    者 : myk
//	时    间 : 2022年8月3日
//	返 回 值 : void
//	参数说明 : uint8 byStatus,
//				uint8 byBWStatus
///////////////////////////////////////////////////////////////
void WriteDoorBWEvent(uint8 byStatus,uint8 byBWStatus)
{
uint16 wDataLen=0,i;
uint32 oadd = 0x35000200;
OOP_EVENT_T Event698={0};
uint8 byJ=0,wTmpLen = 0;
OOP_EVTBUF_T *pData = &Event698.data;
TTime occtime;

	if(!alm_IsEn(oadd))
		return;
	GetTime(&occtime);
	pData->cols.nNum = 4;
	pData->cols.oad[0].value = 0x201E4200;
	for(i=1;i<pData->cols.nNum;i++)
	{
		pData->cols.oad[i].value = 0xF2034600 + i;
	}
	for( i=0; i<pData->cols.nNum; i++)
	{
		wTmpLen = 0;
		if(pData->cols.oad[i].value == 0x201E4200)
		{
			DATETIME_S dateTime_s;
			DATETIME_S_Time(&dateTime_s,&occtime,TD21);
			pData->buf[wDataLen++] = dt_datetime_s;
			wTmpLen++;
			wDataLen += gdw698buf_DATETIME_S(&pData->buf[wDataLen],&dateTime_s,TD21);
			wTmpLen	 += 7;
		}
		else if(HIWORD(pData->cols.oad[i].value)==0xF203)
		{
			byJ = LLBYTE(pData->cols.oad[i].value);
			if(byJ)
			{
				pData->buf[wDataLen++] = dt_structure;
				pData->buf[wDataLen++] = 2;
				pData->buf[wDataLen++] = dt_unsigned;
				pData->buf[wDataLen++] = (byStatus&(1<<(byJ-1)))?1:0;
				pData->buf[wDataLen++] = dt_unsigned;
				pData->buf[wDataLen++] = (byBWStatus&(1<<(byJ-1)))?1:0;
				wTmpLen = 6;
			}
		}
		else
		{
			pData->buf[wDataLen++] = 0;
			wTmpLen++;
		}
		pData->idLen[i] = wTmpLen;
	}
	DATETIME_S_Time(&Event698.tmStart, &occtime, TD21);
	DATETIME_S_Time(&Event698.tmEnd, &occtime, TD21);
	Event698.data.len	= (uint8)wDataLen;
	WriteEvent(0,oadd, &Event698);
}

void WriteFlowYXEvent(uint32 dwLimitFlow,uint32 dwFlow)
{
uint32 oadd = 0x31100200;
uint16 wLen=0;
uint8 byI,byTmp;
OOP_EVENT_T Event698={0};
OOP_EVTBUF_T *pData = &Event698.data;
TTime time1;
	
	if(!alm_IsEn((oadd)))
		return;
	GetTime(&time1);
	DATETIME_S_Time(&Event698.tmStart,&time1,TD21);
	DATETIME_S_Time(&Event698.tmEnd,&time1,TD21);
	pData->cols.nNum = 2;
	pData->cols.oad[0].value = 0x22004202;//当月通信流量
	pData->cols.oad[1].value = 0x31100601;//流量门限
	for( byI=0; byI<pData->cols.nNum; byI++)
	{
		byTmp = 5;
		switch(pData->cols.oad[byI].value)
		{
		case 0x22004202:
			pData->buf[wLen++] = dt_double_long_unsigned;
			wLen += gdw698Buf_double_long_unsigned(&pData->buf[wLen],&dwFlow,TD21);
			break;
		case 0x31100601:
			pData->buf[wLen++] = dt_double_long_unsigned;
			wLen += gdw698Buf_double_long_unsigned(&pData->buf[wLen],&dwLimitFlow,TD21);
			break;
		default:
			pData->buf[wLen++] = 0;
			byTmp = 1;
			break;
		}
		pData->idLen[byI] = byTmp;
	}
	Event698.data.len = (uint8)wLen;
	WriteEvent(0,oadd, &Event698);
}

void WriteVersionEvent(char *pOldVer,char *pNewVer)
{
uint32 oadd = 0x31010200;
uint16 wLen=0;
uint8 byI;
OOP_EVENT_T Event698={0};
OOP_EVTBUF_T *pData = &Event698.data;
TTime time1;
char *pChar;
int strLen=0;

	if(!alm_IsEn((oadd)))
		return;
	GetTime(&time1);
	DATETIME_S_Time(&Event698.tmStart,&time1,TD21);
	DATETIME_S_Time(&Event698.tmEnd,&time1,TD21);
	pData->cols.nNum = 2;
	pData->cols.oad[0].value = 0x43002302;
	pData->cols.oad[1].value = 0x43004302;
	for( byI=0; byI<pData->cols.nNum; byI++)
	{
		if(pData->cols.oad[byI].value==0x43002302)
			pChar = pOldVer;
		else
			pChar = pNewVer;
		strLen = strlen(pChar);
		pData->buf[wLen++] = dt_visible_string;
		pData->buf[wLen++] = (uint8)strLen;
		memcpy(&pData->buf[wLen],pChar,strLen);
		wLen += strLen;
		pData->idLen[byI] = 2+strLen;
	}
	Event698.data.len = (uint8)wLen;
	WriteEvent(0,oadd, &Event698);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : WriteBatteryFailureEvent
//	函数功能 : 停电抄表电池失效事件
//	处理过程 : 
//	备    注 : 
//	作    者 : myk
//	时    间 : 2023年6月14日
//	返 回 值 : void
//	参数说明 : uint8 byFailure 错误类型
//             BOOL bOnOff 1:发生,0:恢复
///////////////////////////////////////////////////////////////
void WriteBatteryFailureEvent(uint8 byFailure,BOOL bOnOff)
{
uint32 oadd = 0x31980200;
OOP_EVENT_T Event698={0};
OOP_EVT_OADS_T para={0};
uint8 byI,byLen=0;
uint8 byDataLen=0;
TTime ttime;
	
	if(!alm_IsEn((oadd)))
		return;
	GetTime(&ttime);
	DATETIME_S_Time(&Event698.tmStart, &ttime, TD21);
	if(!bOnOff)
		DATETIME_S_Time(&Event698.tmEnd, &ttime, TD21);
	Event_Para_Read(oadd,&para);
	if(para.nNum > OOP_MAX_EVT_OADS)
		return;
	Event698.data.cols.nNum = para.nNum;
	for(byI=0;byI<para.nNum;byI++)
		Event698.data.cols.oad[byI].value = para.oad[byI].value;
	for( byI=0; byI<para.nNum; byI++)
	{
		byLen = 2;
		if( para.oad[byI].value == 0x33980206 )
		{
			Event698.data.buf[byDataLen++] = dt_enum;
			if(bOnOff)
				Event698.data.buf[byDataLen++] = 0;
			else
				Event698.data.buf[byDataLen++] = 1;
		}
		else if( para.oad[byI].value == 0x33980207 )
		{
			Event698.data.buf[byDataLen++] = dt_enum;
			Event698.data.buf[byDataLen++] = byFailure;
		}
		else
		{
			Event698.data.buf[byDataLen++] = 0;
			byLen = 1;
		}
		Event698.data.idLen[byI] = byLen;
	}
	Event698.data.len = byDataLen;
	WriteEvent(0,oadd, &Event698);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : WriteICCIDEvent
//	函数功能 : ICCID变更事件
//	处理过程 : 
//	备    注 : 
//	作    者 : myk
//	时    间 : 2023年6月14日
//	返 回 值 : void
//	参数说明 : uint32 
//				uint32 
///////////////////////////////////////////////////////////////
void WriteICCIDEvent(uint8 byDevNo,char *pICCID)
{
uint32 oadd = 0x31990200;
OOP_EVENT_T Event698={0};
OOP_EVT_OADS_T para={0};
uint8 byI,byLen=0,byDataLen=0;
TTime ttime;
char szCCID[21]={0};

	if(byDevNo>2)
		return;
	if(strlen(pICCID) == 0)
		return;
	DB_Read_Normal(byDevNo,0x45000700, szCCID, 20);
	if( strlen(szCCID) == 0)
	{
		DB_Write_Normal(byDevNo,0x45000700,pICCID,strlen(pICCID));
		return;
	}
	if(!alm_IsEn((oadd)))
		return;
	if((strlen(szCCID) != strlen(pICCID)) || (0 != memcmp(szCCID,pICCID,strlen(pICCID))))
	{
		GetTime(&ttime);
		DATETIME_S_Time(&Event698.tmStart, &ttime, TD21);
		DATETIME_S_Time(&Event698.tmEnd, &ttime, TD21);
		Event_Para_Read(oadd,&para);
		if(para.nNum > OOP_MAX_EVT_OADS)
			return;
		Event698.data.cols.nNum = para.nNum;
		for(byI=0;byI<para.nNum;byI++)
			Event698.data.cols.oad[byI].value = para.oad[byI].value;
		for( byI=0; byI<para.nNum; byI++)
		{
			 byLen = 22;
			if( para.oad[byI].value == 0x33990206 )
			{
				Event698.data.buf[byDataLen++] = dt_visible_string;
				Event698.data.buf[byDataLen++] = 20;
				memcpy(&Event698.data.buf[byDataLen],szCCID,20);
				byDataLen += 20;
			}
			else if( para.oad[byI].value == 0x33990207 )
			{
				Event698.data.buf[byDataLen++] = dt_visible_string;
				Event698.data.buf[byDataLen++] = 20;
				memcpy(&Event698.data.buf[byDataLen],pICCID,20);
				byDataLen += 20;
			}
			else
			{
				Event698.data.buf[byDataLen++] = 0;
				byLen = 1;
			}
			Event698.data.idLen[byI] = byLen;
		}
		Event698.data.len = byDataLen;
		WriteEvent(0,oadd, &Event698);
		DB_Write_Normal(byDevNo,0x45000700,pICCID,strlen(pICCID));
	}		
}

///////////////////////////////////////////////////////////////
//	函 数 名 : deviceErrEvent
//	函数功能 : 设备故障事件
//	处理过程 : 
//	备    注 : 
//	作    者 : myk
//	时    间 : 2023年7月28日
//	返 回 值 : void
//	参数说明 : uint8 byErrNo 错误代码
//            发生时间,结束时间
///////////////////////////////////////////////////////////////
void deviceErrEvent(uint8 byErrNo,uint32 stSecs,uint32 endSecs)
{
uint32 oadd = 0x310A0200;
OOP_EVENT_T Event698={0};
TTime ttime;
	
	if(!alm_IsEn((oadd)))
		return;
	Sec2Time(stSecs,&ttime);
	DATETIME_S_Time(&Event698.tmStart,&ttime,TD21);
	if(endSecs)
	{
		Sec2Time(endSecs,&ttime);
		DATETIME_S_Time(&Event698.tmEnd,&ttime,TD21);
	}
	Event698.source.nValue = byErrNo;
	WriteEvent(0,oadd, &Event698);
}

//光伏越限事件
// 并网点表地址
//越限类型∷=enum
// {
// 电压越限        （1），
// 有功功率越限    （2），
// 无功功率越限    （3），
// 功率因数越限    （4）
// 反向有功功率越限（5）
// }
void WriteGFExceedEvent(TSA *pSa,uint8 evtType,uint8 byOnOff,int32 *pVol)
{
uint32 dwTemp,oadd = 0x3E630200;
uint16 wVol,wLen=0;
uint8 byI,elentNum;
OOP_EVENT_T Event698={0};
OOP_EVTBUF_T *pData = &Event698.data;
TTime time1;

	if(!alm_IsEn((oadd)))
		return;
	GetTime(&time1);
	DATETIME_S_Time(&Event698.tmStart,&time1,TD21);
	if(byOnOff==0)
		DATETIME_S_Time(&Event698.tmEnd,&time1,TD21);
	memcpy(&Event698.source.add,pSa,sizeof(TSA));
	pData->cols.nNum = 1;
	pData->cols.oad[0].value = 0x3E760206;
	switch(evtType)
	{
	case 1: 
		elentNum = 3;
		dwTemp = 0x20002200; break;
	default:
	case 2:
	case 5: 
		elentNum = 4;
		dwTemp = 0x20040200; break;
	case 3: 
		elentNum = 4;
		dwTemp = 0x20050200; break;
	case 4: 
		elentNum = 4;
		dwTemp = 0x200A0200; break;
	}
	pData->buf[wLen++] = dt_structure;
	pData->buf[wLen++] = 3;
	pData->buf[wLen++] = dt_enum;
	pData->buf[wLen++] = evtType;
	pData->buf[wLen++] =  dt_OAD;
	wLen += (uint16)gdw698buf_OAD(&pData->buf[wLen],&dwTemp,TD21);
	pData->buf[wLen++] = dt_array;
	pData->buf[wLen++] = elentNum;
	for (byI=0;byI<elentNum;byI++)
	{
		if(evtType==1)
		{
			pData->buf[wLen++] = dt_long_unsigned;
			wVol = (uint16)pVol[byI];
			wLen	+= gdw698Buf_long_unsigned(&pData->buf[wLen],&wVol,TD21);
		}
		else if(evtType==4)
		{
			pData->buf[wLen++] = dt_long;
			wLen	+= gdw698Buf_long(&pData->buf[wLen],(short *)&pVol[byI],TD21);
		}
		else
		{
			pData->buf[wLen++] = dt_double_long;
			wLen	+= gdw698Buf_double_long(&pData->buf[wLen],&pVol[byI],TD21);
		}
	}
	Event698.data.idLen[0] = (uint8)wLen;
	Event698.data.len = (uint8)wLen;
	WriteEvent(0,oadd, &Event698);
}

//光伏越限控制事件
// 控制类型∷=enum
// {
// 自动调节     （0），
// 过压调节     （1），
// 过容调节     （2），
// 反向重过载   （3）
//}
void WriteGFCtlEvent(TSA *pSa,uint8 evtType,uint8 evtTypeCtl,BOOL bOnOff)
{
uint32 oadd = 0x3E640200;
uint16 wLen=0;
OOP_EVENT_T Event698={0};
OOP_EVTBUF_T *pData = &Event698.data;
TTime time1;

	if(!alm_IsEn((oadd)))
		return;
	GetTime(&time1);
	DATETIME_S_Time(&Event698.tmStart,&time1,TD21);
	if(bOnOff==0)
		DATETIME_S_Time(&Event698.tmEnd,&time1,TD21);
	memcpy(&Event698.source.add,pSa,sizeof(TSA));
	pData->cols.nNum = 2;
	pData->cols.oad[0].value = 0x3E770206;
	pData->cols.oad[1].value = 0x3E770207;
	pData->buf[wLen++] = dt_enum;
	pData->buf[wLen++] = evtType;
	pData->buf[wLen++] = dt_enum;
	pData->buf[wLen++] = evtTypeCtl;
	Event698.data.len = (uint8)wLen;
	Event698.data.idLen[0] = 2;
	Event698.data.idLen[1] = 2;
	WriteEvent(0,oadd, &Event698);
}
