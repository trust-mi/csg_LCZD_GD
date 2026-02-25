///////////////////////////////////////////////////////////////
//	文 件 名 :Class10_cj.c
//	文件功能 :7.3.10　采集监控接口类
//	作    者 : 蒋剑跃
//	创建时间 : 2017年8月18日
//	项目名称 ：DF62XX
//	操作系统 :
//	备    注 : 对象[0x6012]
//	历史记录： :
///////////////////////////////////////////////////////////////
#include "Flat_MZH.h"
#include "gdw698base.h"
#include "../GDW698.h"
#include "Class_698.h"
#include "userdb.h"
#include "../SGDW698/SGDW698.h"
extern BOOL gdw698_read_record_step(uint32 dbHandle,TSA *pSA,HPARA hPARA,uint16 *pwLen);
extern void get_csd_T(uint8 *pBuf,OOP_PCSD_T *pcsd);

static uint16 _gdw698Buf_6013(uint8 *pBuf,OOP_TASK_T *ptaskcfg,TRANS_DIR td)
{
uint16 offset=0,i,wTmp;

	switch(td)
	{
	case TD12:
		if((pBuf[offset] != dt_structure) || (pBuf[offset+1] != 12))
			return 0;
		offset	+= 2;
		//序号
		if(pBuf[offset++] != dt_unsigned)
			return 0;
		offset	+= gdw698Buf_unsigned(&pBuf[offset],&ptaskcfg->id,TD12);
		if(pBuf[offset++] != dt_TI)
			return 0;
		offset	+= gdw698buf_TI(&pBuf[offset],&ptaskcfg->acqFreq,TD12);
		if(pBuf[offset++] != dt_enum)
			return 0;
		ptaskcfg->planType	= pBuf[offset++];
		if((uint8)(ptaskcfg->planType-1) >= 6)
			return 0;
		//方案编号
		if(pBuf[offset++] != dt_unsigned)
			return 0;
		offset	+= gdw698Buf_unsigned(&pBuf[offset],&ptaskcfg->planID,TD12);
		//开始时间
		if(pBuf[offset++] != dt_datetime_s)
			return 0;
		offset	+= gdw698buf_DATETIME_S(&pBuf[offset],&ptaskcfg->startTime,TD12);
		if(pBuf[offset++] != dt_datetime_s)
			return 0;
		offset	+= gdw698buf_DATETIME_S(&pBuf[offset],&ptaskcfg->endTime,TD12);

		if(pBuf[offset++] != dt_TI)
			return 0;
		offset	+= gdw698buf_TI(&pBuf[offset],&ptaskcfg->acqDelay,TD12);
		//执行优先级
		if( (pBuf[offset] == dt_unsigned) || (pBuf[offset] == dt_enum) )
			offset++;
		else
			return 0;
		offset	+= gdw698Buf_unsigned(&pBuf[offset],&ptaskcfg->priority,TD12);
		if(pBuf[offset++] != dt_enum)
			return 0;
		ptaskcfg->state	= pBuf[offset++];
		if((uint8)(ptaskcfg->state-1) >= 2)
			return 0;

		if(pBuf[offset++] != dt_long_unsigned)
			return 0;
		offset	+= gdw698Buf_long_unsigned(&pBuf[offset],&wTmp,TD12);
		ptaskcfg->startScriptID	= wTmp;
		if(pBuf[offset++] != dt_long_unsigned)
			return 0;
		offset	+= gdw698Buf_long_unsigned(&pBuf[offset],&wTmp,TD12);
		ptaskcfg->endScriptID	= wTmp;
		//时段
		if((pBuf[offset] != dt_structure) || (pBuf[offset+1] != 2))
			return 0;
		offset	+= 2;
		if(pBuf[offset++] != dt_enum)
			return 0;
		ptaskcfg->workPeriod.type	= pBuf[offset++];
		if(ptaskcfg->workPeriod.type > 4)
			return 0;

		if(pBuf[offset++] != dt_array)
			return 0;
		ptaskcfg->workPeriod.nNum	= pBuf[offset++];
		if(ptaskcfg->workPeriod.nNum > OOP_MAX_WORKPERIOD)
			ptaskcfg->workPeriod.nNum	= OOP_MAX_WORKPERIOD;
		for(i=0;i<ptaskcfg->workPeriod.nNum;i++)
		{
			if((pBuf[offset] != dt_structure) || (pBuf[offset+1] != 4))
				return 0;
			offset	+= 2;
			if(pBuf[offset++] != dt_unsigned)
				return 0;
			offset	+= gdw698Buf_unsigned(&pBuf[offset],&ptaskcfg->workPeriod.period[i].startHour,TD12);
			if(pBuf[offset++] != dt_unsigned)
				return 0;
			offset	+= gdw698Buf_unsigned(&pBuf[offset],&ptaskcfg->workPeriod.period[i].startMin,TD12);
			if(pBuf[offset++] != dt_unsigned)
				return 0;
			offset	+= gdw698Buf_unsigned(&pBuf[offset],&ptaskcfg->workPeriod.period[i].endHour,TD12);
			if(pBuf[offset++] != dt_unsigned)
				return 0;
			offset	+= gdw698Buf_unsigned(&pBuf[offset],&ptaskcfg->workPeriod.period[i].endMin,TD12);
		}
		break;
	case TD21:
		pBuf[offset++] = dt_structure;
		pBuf[offset++] = 12;
		//序号
		pBuf[offset++] = dt_unsigned;
		offset	+= gdw698Buf_unsigned(&pBuf[offset],&ptaskcfg->id,TD21);
		pBuf[offset++] = dt_TI;
		offset	+= gdw698buf_TI(&pBuf[offset],&ptaskcfg->acqFreq,TD21);
		pBuf[offset++] = dt_enum;
		pBuf[offset++]	= ptaskcfg->planType;
		//方案编号
		pBuf[offset++] = dt_unsigned;
		offset	+= gdw698Buf_unsigned(&pBuf[offset],&ptaskcfg->planID,TD21);
		//开始时间
		pBuf[offset++] = dt_datetime_s;
		offset	+= gdw698buf_DATETIME_S(&pBuf[offset],&ptaskcfg->startTime,TD21);

		pBuf[offset++] = dt_datetime_s;
		offset	+= gdw698buf_DATETIME_S(&pBuf[offset],&ptaskcfg->endTime,TD21);
		pBuf[offset++] = dt_TI;
		offset	+= gdw698buf_TI(&pBuf[offset],&ptaskcfg->acqDelay,TD21);
		//执行优先级
		pBuf[offset++] = dt_unsigned;
		offset	+= gdw698Buf_unsigned(&pBuf[offset],&ptaskcfg->priority,TD21);
		pBuf[offset++] = dt_enum;
		pBuf[offset++]	= ptaskcfg->state;

		pBuf[offset++] = dt_long_unsigned;
		wTmp	= ptaskcfg->startScriptID;
		offset	+= gdw698Buf_long_unsigned(&pBuf[offset],&wTmp,TD21);
		pBuf[offset++] = dt_long_unsigned;
		wTmp	= ptaskcfg->endScriptID;
		offset	+= gdw698Buf_long_unsigned(&pBuf[offset],&wTmp,TD21);
		//时段
		pBuf[offset++] = dt_structure;
		pBuf[offset++] = 2;
		pBuf[offset++] = dt_enum;
		pBuf[offset++]	= ptaskcfg->workPeriod.type;

		pBuf[offset++] = dt_array;
		if(ptaskcfg->workPeriod.nNum > OOP_MAX_WORKPERIOD)
			ptaskcfg->workPeriod.nNum	= 0;
		pBuf[offset++]	= (uint8)min(OOP_MAX_WORKPERIOD,(uint8)(ptaskcfg->workPeriod.nNum));
		for(i=0;(i<(uint8)(ptaskcfg->workPeriod.nNum))&&(i<OOP_MAX_WORKPERIOD);i++)
		{
			pBuf[offset++] = dt_structure;
			pBuf[offset++] = 4;
			pBuf[offset++] = dt_unsigned;
			offset	+= gdw698Buf_unsigned(&pBuf[offset],&ptaskcfg->workPeriod.period[i].startHour,TD21);
			pBuf[offset++] = dt_unsigned;
			offset	+= gdw698Buf_unsigned(&pBuf[offset],&ptaskcfg->workPeriod.period[i].startMin,TD21);
			pBuf[offset++] = dt_unsigned;
			offset	+= gdw698Buf_unsigned(&pBuf[offset],&ptaskcfg->workPeriod.period[i].endHour,TD21);
			pBuf[offset++] = dt_unsigned;
			offset	+= gdw698Buf_unsigned(&pBuf[offset],&ptaskcfg->workPeriod.period[i].endMin,TD21);
		}
		break;
	}
	return offset;
}

uint16 Class10_Get(uint32 oadd,uint32 dwOffset,uint8 *pData,uint32 dwMaxBufLen,BOOL *bNext)
{
uint16 wLen=0,oi=HIWORD(oadd),wNum;
uint16 wMaxNum=31,wTaskNum;
uint8 byOffset = LLBYTE(oadd),Buf[1024]={0};
uint8 *pBuf=Buf;
OOP_TASK_T taskCfg={0};
uint16 wI,wTabNum=0,wTaskLen,wValidNum = 0;

	*bNext	= FALSE;
	switch(LHBYTE(oadd))
	{
	case 1://逻辑名
		wLen	= Classx_1_get(oi,pData);
		break;
	case 2://配置表
		pData[wLen++]	= dt_array;
		wLen++;
		wNum	= 0;
		wTaskNum	= (uint16)gdw698_get_storage_num(0x60120200);
		for(wI=1;(wI<=MAX_698TASK_NUM)&&(wNum<wTaskNum);wI++)
		{
			if (!DB_Read_Normal(wI, 0x60120200, &taskCfg,sizeof(OOP_TASK_T)))
				continue;
			wNum++;
			wValidNum++;
			if(wValidNum <= dwOffset)
				continue;
			if (LLBYTE(oadd) && (wValidNum < LLBYTE(oadd)))
			{
				continue;
			}
			wTaskLen	= _gdw698Buf_6013(pBuf,&taskCfg,TD21);
			if(wTaskLen >= sizeof(Buf))
			{
				Trace("6012 tmpbuf is too small!!!");
			}
			if((uint32)(wLen+wTaskLen) > dwMaxBufLen)
			{
				*bNext  = TRUE;
				break;
			}
			if((wTabNum +1) > wMaxNum)
			{
				*bNext  = TRUE;
				break;
			}
			memcpy(&pData[wLen],pBuf,wTaskLen);
			wLen	+= wTaskLen;
			wTabNum++;
			if (LLBYTE(oadd))
			{
				byOffset = 1;//	在 if(!get_X_data_of_buf(pData,byOffset,pData,&wLen)) 去了前面数组标识
				break;
			}
		}
		pData[1]	= (uint8)wTabNum;
		break;
	}
	if(wLen && LLBYTE(oadd))
	{
		if(!get_X_data_of_buf(pData,byOffset,pData,&wLen))
			wLen	= 0;
	}
	return wLen;
}

static BOOL _IsReqTimeData(uint8 *pBuf,uint32 dwReqOadd,TRecRead *pRecRead,uint16 wNum)
{
TTime tStartTime,tSaveTime,tSucTime;
uint8 Buf[32];
uint16 wDataLen;
DATETIME_S dTime;
uint32 dwTime,dwTime2,dwInterval;

	if((pRecRead->rsdd.choice < 6)
		|| (pRecRead->rsdd.choice >= 9))
		return TRUE;
	if(pRecRead->byFrzType == REQ_REAL)
		return TRUE;
	//采集启动时标
	if(get_data_content(0x60400200,&pBuf[0],Buf,&wDataLen))
	{
		gdw698buf_DATETIME_S(&Buf[1],&dTime,TD12);
		DATETIME_S_Time(&dTime,&tStartTime,TD12);
		dwInterval	= TI2Secs(&pRecRead->rsdd.sel6.ti);
	}
	//采集成功时间
	if(get_data_content(0x60410200,&pBuf[0],Buf,&wDataLen))
	{
		gdw698buf_DATETIME_S(&Buf[1],&dTime,TD12);
		DATETIME_S_Time(&dTime,&tSucTime,TD12);
		dwInterval	= TI2Secs(&pRecRead->rsdd.sel7.ti);
	}
	//采集存贮时间
	if(get_data_content(0x60420200,&pBuf[0],Buf,&wDataLen))
	{
		gdw698buf_DATETIME_S(&Buf[1],&dTime,TD12);
		DATETIME_S_Time(&dTime,&tSaveTime,TD12);
		dwInterval	= TI2Secs(&pRecRead->rsdd.sel8.ti);
	}
	if(dwInterval == 0)
	{
		if(pRecRead->byFrzType == REQ_MFRZ)
			dwInterval	= 0xFFFFFFFF;
		else if(pRecRead->byFrzType == REQ_DFRZ)
			dwInterval	= 86400;
		else
			dwInterval	= 900;//15 min
	}
	if(dwInterval && (dwInterval<=300))
	{//综合判断
		dwTime	=	Time2Sec(&tStartTime); //启动时间
		dwTime2	=	Time2Sec(&tSaveTime);  //存储时间
		if(dwTime2>dwTime)
		{
			 if( (dwTime2-dwTime) > dwInterval)
				 return FALSE;
		}
		else if(dwTime2<dwTime)
		{
			/* if( (dwTime-dwTime2) > dwInterval)
				 return FALSE;*/
			if((dwTime2%dwInterval) != 0)
				return FALSE;
		}
	}
	else if( (dwInterval==3600 || dwInterval==900) && (wNum>1) )
	{
		dwTime2	=	Time2Sec(&tSaveTime);  //存储时间
		if((dwTime2%dwInterval) != 0)
			return FALSE;
	}
	switch(pRecRead->rsdd.choice)
	{
	case 6: //按启动时标
		dwTime	=	Time2Sec(&tStartTime);
		if(dwInterval == 0xFFFFFFFF)
		{
			if((((dwTime/60)%1440) == 0)&&(tStartTime.Day == 1))
				return TRUE;
		}
		if((dwTime%dwInterval) == 0)
			return TRUE;
		dwTime	=	Time2Sec(&tSaveTime);
		if(dwInterval == 0xFFFFFFFF)
		{
			if(((dwTime/60%1440) == 0)&&(tStartTime.Day == 1))
				return TRUE;
		}
		if((dwTime%dwInterval) == 0)
			return TRUE;
		break;
	case 7:	//按存贮时标
		dwTime	=	Time2Sec(&tSaveTime);
		if(dwInterval == 0xFFFFFFFF)
		{
			if( (((dwTime/60%1440) == 0)||((dwTime/60%1440) == 1439))&&(tStartTime.Day == 1) )
				return TRUE;
		}
		if((dwTime%dwInterval) == 0)
			return TRUE;
		else if(((dwTime%dwInterval) == 86340)&&(pRecRead->byFrzType == REQ_DFRZ))
		{//23.59分,启动时标肯定
			dwTime2	=	Time2Sec(&tStartTime);
			if(dwTime2 > dwTime)//排除曲线
				return TRUE;
		}
		break;
	case 8:	//按成功时标
		return TRUE;
	default:
		break;
	}
	return FALSE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _IsOnlyFrozenTime
//	函数功能 : 判断是否只有0x20210200
//	处理过程 : 
//	备    注 : 
//	作    者 : 吴阳
//	时    间 : 2024年3月15日
//	返 回 值 : BOOL
//	参数说明 : uint8* pData,
//				 uint16 wDataLen
///////////////////////////////////////////////////////////////
static BOOL _IsOnlyFrozenTime(uint8* pData, uint16 wDataLen)
{
uint16 wIndex = 0;
uint32 num = 0;

	if(wDataLen <= 4)
		return FALSE;

	if(0 == pData[wIndex++])
		return FALSE;
	wIndex += 2;
	wIndex += gdw698Buf_Num(pData + wIndex, &num, TD12);
	if(1 != num)
		return FALSE;

	if(pData[wIndex++])
		wIndex += 4;

	if((wIndex + 4) >= wDataLen)
		return FALSE;

	gdw698Buf_double_long_unsigned(pData + wIndex, &num, TD12);
	if(0x20210200 == num)
		return TRUE;

	return FALSE;
}

static BOOL _Class10_Read_rec(uint32 oadd,TRecRead *pRecRead,uint8 *pData,uint32 *pwLen)
{
uint16 wLen=0,i=0,ii,iii,iiii,sumNum,wDataLen,wDataLen2,wNum=0,wRealRead=0,wLen2,wPointNum=0;
uint32 dwHandle,dwTmpNum,dwMaxLen=*pwLen;
OOP_METER_T meterCfg={0};
uint8 Buf[2048],BufBak[2048],bySelType=1,bySortMode=0;
OOP_TSA_T tsa={0};
BOOL bChangeFlag = FALSE,handValid=TRUE,bfined=FALSE;
uint16 tmpsumNum = 0,k;
BOOL bOnlyFrozenTime = FALSE;
TSGDW698 *p=(TSGDW698*)GethGy();

	pRecRead->byRealNum	= 0;
	pRecRead->bNext	= FALSE;
	if(pRecRead->byFrzType == REQ_EVENT_0)
	{//电表事件由事件处理RSD RCSD
		RSD tmpRsd = { 0 };
		memcpy(&tmpRsd, &pRecRead->rsdd, sizeof(tmpRsd));	//ReadMeterEvent有可能改动sel10.nTimes
		get_csd_T(Buf,&pRecRead->rcsdd);
		wLen = ReadMeterEvent(oadd,pRecRead->wMPNo,&tmpRsd,Buf,pData,(uint16)(*pwLen),FALSE);
		*pwLen	= wLen;
		if(wLen)
		{
			if(10 == pRecRead->rsdd.choice)
				pRecRead->byRealNum += tmpRsd.sel10.nTimes;
			else
				pRecRead->byRealNum++;
		}
		return (wLen != 0);
	}
	//只有0,4,10是反向查找
	switch(pRecRead->rsdd.choice)
	{
	case 0:			bySelType	= 0xFF;		bySortMode	= 1;break;
	case 4: 		bySelType	= 0x00;		bySortMode	= 1;break; 	//采集启动时间
	case 6:			bySelType	= 0x00;		break; 	//采集启动时间
	case 5: case 7: bySelType	= 0x02;		break; 	//采集存贮时间
	//.case 8:  //采集成功时间
	case 10:		bySortMode	= 1;	break;
	}
	//按时间区间读时只能读到终端的当前时间
	if((pRecRead->rsdd.choice >= 6) && (pRecRead->rsdd.choice <= 7))
	{
		uint32 dwCurTime = GetSec();
		if(pRecRead->dwEndTime > dwCurTime)
			pRecRead->dwEndTime = dwCurTime;
	}
	//数据类
	if(pRecRead->wMPNo<=MAX_MP_NUM)
	{//电表
		GetMP698Para(pRecRead->wMPNo,&meterCfg);
		memcpy(&tsa,&meterCfg.basic.tsa,sizeof(OOP_TSA_T));
	}
	else if(pRecRead->wMPNo<=GRPNO(MAX_GRP_NUM))
	{//总加组
		memset(&tsa,0,sizeof(OOP_TSA_T));
	}
	else if(pRecRead->wMPNo<=PULSENO(MAX_PULSE_INPUT))
	{//脉冲
		if( !GetMPAddrEx_698(pRecRead->wMPNo,&tsa) )
			memset(&tsa,0,sizeof(OOP_TSA_T));
	}

	if(pRecRead->byFrzType == REQ_REAL)
	{//实时数据
		if((pRecRead->rsdd.choice != 6) && (pRecRead->rsdd.choice != 7) && (pRecRead->rsdd.choice != 8))
			bySortMode	= 1;
		if( !gdw698_read_CSD_record_begin(0,pRecRead->wMPNo,MW(bySortMode,bySelType),pRecRead->dwStartTime,pRecRead->dwEndTime,&pRecRead->rcsdd, &dwHandle, &sumNum) )
			return FALSE;
	}
	else
	{//历史数据
		for(i=0;i<pRecRead->rcsdd.nNum;i++)
		{
			if(pRecRead->rcsdd.cols[i].choice != 1)//choice 为0时 0x202a0200、0x60400200、0x60410200、0x6042020
				continue;
			if (gdw698_read_RCSD_record_begin(0,pRecRead->wMPNo,MW(bySortMode,bySelType), pRecRead->dwStartTime,pRecRead->dwEndTime, &pRecRead->rcsdd.cols[i],&dwHandle,&sumNum) )
				break;
		}
	}
	if(i<pRecRead->rcsdd.nNum)
	{
		//.if((pRecRead->byFrzType==REQ_REAL)
		//.	||(pRecRead->rsdd.choice == 10))//最近一次
		//.	sumNum = min(1,sumNum);
		//.if(pRecRead->byFrzType != REQ_REAL && ((pRecRead->rsdd.choice==6 || pRecRead->rsdd.choice==7 || pRecRead->rsdd.choice==8)) )
		if(((pRecRead->rsdd.choice==6 || pRecRead->rsdd.choice==7 || pRecRead->rsdd.choice==8)) )
		{
			wPointNum =	GetTimePointNum(&pRecRead->rsdd.sel7.start,&pRecRead->rsdd.sel7.end,&pRecRead->rsdd.sel7.ti);
			if(wPointNum<sumNum && wPointNum)
			{
				gdw698_read_record_stop(dwHandle);
				sumNum = wPointNum;
				bChangeFlag = TRUE;
				handValid	= FALSE;
			}			
		}	
		else if((pRecRead->rsdd.choice == 10))
			sumNum = min(pRecRead->rsdd.sel10.nTimes,sumNum);
		else if((pRecRead->byFrzType==REQ_REAL)	)//最近一次
			sumNum = min(1,sumNum);
		for (ii=0;((ii<sumNum)&&(wRealRead<pRecRead->byReqNum));ii++)
		{
			if(bChangeFlag)
			{
				tmpsumNum = 0;
				if(handValid)
				{
					gdw698_read_record_stop(dwHandle);
					handValid	= FALSE;
				}
				if(pRecRead->byFrzType==REQ_REAL)
				{
					if (gdw698_read_CSD_record_begin(0,pRecRead->wMPNo,MW(bySortMode,bySelType),
						pRecRead->dwStartTime+ii*TI2Mins(&pRecRead->rsdd.sel6.ti)*60,
						pRecRead->dwStartTime+(ii+1)*TI2Mins(&pRecRead->rsdd.sel6.ti)*60, &pRecRead->rcsdd,&dwHandle,&tmpsumNum) )
					{						
						handValid	= TRUE;
						if( tmpsumNum==0 )
							continue;
					}
					else
						continue;
				}
				else if (gdw698_read_RCSD_record_begin(0,pRecRead->wMPNo,MW(bySortMode,bySelType),
					pRecRead->dwStartTime+ii*TI2Mins(&pRecRead->rsdd.sel6.ti)*60,
					pRecRead->dwStartTime+(ii+1)*TI2Mins(&pRecRead->rsdd.sel6.ti)*60, &pRecRead->rcsdd.cols[i],&dwHandle,&tmpsumNum) )
				{					
					handValid	= TRUE;
					if( tmpsumNum==0 )
						continue;
				}
				else
					continue;
			}
			bfined=FALSE;
			if(!bChangeFlag)
				tmpsumNum = sumNum;
			for(k=0;k<tmpsumNum;k++)
			{
				bfined=FALSE;
				wLen2	= 0;
				wDataLen = sizeof(Buf);
				memset(Buf,0,wDataLen);
				if(gdw698_read_record_step(dwHandle,&tsa,&Buf[0],&wDataLen))
				{
					//printf("  mid slect %ld ",GetMSecs());
					//1、判断该条记录时间点是否合适
					if(!_IsReqTimeData(Buf,wDataLen,pRecRead,tmpsumNum-k))
						continue;
					//2、跳过已经读取过的
					if( wNum < pRecRead->offset )
					{
						wNum++;
						break;
					}
					//3、判断数据库记录中是否只有0x20210200(排除只读0x20210200的情况)
					if((pRecRead->rcsdd.nNum > 1) && _IsOnlyFrozenTime(Buf, wDataLen))
					{
						bOnlyFrozenTime = TRUE;
						continue;
					}
					else
					{
						bOnlyFrozenTime = FALSE;
					}
					bfined=TRUE;
					break;
				}
			}
			if(bfined)
			{
				//2、将数据提取出来，比对现有的缓冲区是否够用
				uint32 dwStartTime=0,dwSucessTime=0;
				for(iii=0;iii<pRecRead->rcsdd.nNum;iii++)
				{
					if(pRecRead->rcsdd.cols[iii].choice == 0)
					{
						if(p && p->byUsrType==MAR_AN_HUI)
						{
							OOP_DATETIME_S_T tmpTime_s;
							TTime tmpTime;
							if(pRecRead->rcsdd.cols[iii].oad.value==0x60400200 &&
								get_data_content(pRecRead->rcsdd.cols[iii].oad.value,&Buf[0],&BufBak[wLen2],&wDataLen2))
							{
								gdw698buf_DATETIME_S(&BufBak[wLen2+1],&tmpTime_s,TD12);
								DATETIME_S_Time(&tmpTime_s,&tmpTime,TD12);
								dwStartTime = Time2Sec(&tmpTime);
								wLen2	+= wDataLen2;
							}
							else if(pRecRead->rcsdd.cols[iii].oad.value==0x60410200 &&
								get_data_content(pRecRead->rcsdd.cols[iii].oad.value,&Buf[0],&BufBak[wLen2],&wDataLen2))
							{
								gdw698buf_DATETIME_S(&BufBak[wLen2+1],&tmpTime_s,TD12);
								DATETIME_S_Time(&tmpTime_s,&tmpTime,TD12);
								dwSucessTime = Time2Sec(&tmpTime);
								if(dwStartTime-dwSucessTime==60)
									BufBak[wLen2++] = dt_null;
								else
									wLen2	+= wDataLen2;
							}
							else if(get_data_content(pRecRead->rcsdd.cols[iii].oad.value,&Buf[0],&BufBak[wLen2],&wDataLen2))
							{
								wLen2	+= wDataLen2;
							}
							else if(pRecRead->rcsdd.cols[iii].oad.value==0x202a0200)
							{
								BufBak[wLen2++]	= dt_TSA;
								wLen2	+= gdw698buf_TSA(&BufBak[wLen2],&tsa,TD21,TRUE);
							}
							else if(pRecRead->rcsdd.cols[iii].oad.value==0x202b0200)
							{
								BufBak[wLen2++]	= dt_long_unsigned;
								wLen2	+= gdw698Buf_long_unsigned(&BufBak[wLen2],&pRecRead->wMPNo,TD21);
							}
							else
							{
								pRecRead->byDataFlag	= 1;
								BufBak[wLen2++] = dt_null;
							}
						}
						else
						{
							if(get_data_content(pRecRead->rcsdd.cols[iii].oad.value,&Buf[0],&BufBak[wLen2],&wDataLen2))
							{
								wLen2	+= wDataLen2;
							}
							else if(pRecRead->rcsdd.cols[iii].oad.value==0x202a0200)
							{
								BufBak[wLen2++]	= dt_TSA;
								wLen2	+= gdw698buf_TSA(&BufBak[wLen2],&tsa,TD21,TRUE);
							}
							else if(pRecRead->rcsdd.cols[iii].oad.value==0x202b0200)
							{
								BufBak[wLen2++]	= dt_long_unsigned;
								wLen2	+= gdw698Buf_long_unsigned(&BufBak[wLen2],&pRecRead->wMPNo,TD21);
							}
						else if(pRecRead->rcsdd.cols[iii].oad.value==0x40010200)
						{
							uint16 wTmpLen2;
							BufBak[wLen2++]	= dt_octet_str;
							wTmpLen2 = wLen2;
							wLen2	+= gdw698buf_TSA(&BufBak[wLen2],&tsa,TD21,FALSE);
							BufBak[wTmpLen2] += 1;
						}
						else
							{
								pRecRead->byDataFlag	= 1;
								BufBak[wLen2++] = dt_null;
							}
						}
					}
					else if(i == iii)
					{
						BufBak[wLen2++]= dt_array;
						dwTmpNum	= pRecRead->rcsdd.cols[i].road.oadCols.nNum;
						wLen2		+= (uint16)gdw698Buf_Num(&BufBak[wLen2],&dwTmpNum,TD21);
						for(iiii=0;iiii<dwTmpNum;iiii++)
						{
							if(get_data_content(pRecRead->rcsdd.cols[i].road.oadCols.oad[iiii].value,&Buf[0],&BufBak[wLen2],&wDataLen2))
							{
								wLen2	+= wDataLen2;
							}
							else
							{
								pRecRead->byDataFlag	= 1;
								BufBak[wLen2++] = dt_null;
							}	
						}
					}
					else
						BufBak[wLen2++] = dt_null;
				}
				if(wLen+wLen2 > dwMaxLen)
				{//3、确定是否还有后续帧
					pRecRead->bNext	= TRUE;
					break;
				}
				memcpy(&pData[wLen],BufBak,wLen2);
				wLen	+= wLen2;
				wRealRead++;
			}
		}
		if(sumNum==0 && p && p->byUsrType==MAR_AN_HUI && pRecRead->wMPNo<=MAX_MP_NUM && meterCfg.basic.userType>1 )
		{//安徽未采集到填充空记录
			pRecRead->byDataFlag	= 1;
			for(iii=0;iii<pRecRead->rcsdd.nNum;iii++)
			{
				if(pRecRead->rcsdd.cols[iii].choice == 0)
				{
					if(pRecRead->rcsdd.cols[iii].oad.value==0x202a0200)
					{
						pData[wLen++]	= dt_TSA;
						wLen	+= gdw698buf_TSA(&pData[wLen],&tsa,TD21,TRUE);
					}
					else if(pRecRead->rcsdd.cols[iii].oad.value==0x60410200 || pRecRead->rcsdd.cols[iii].oad.value==0x60420200
						|| pRecRead->rcsdd.cols[iii].oad.value==0x60400200 )
					{
						OOP_DATETIME_S_T tStartTime;
						TTime dTime;
						if(pRecRead->rcsdd.cols[iii].oad.value==0x60410200)
							pData[wLen++]	= dt_null;
						else
						{
							pData[wLen++]	= dt_datetime_s;
							if(pRecRead->dwStartTime==0)
								GetTime(&dTime);
							else
								Sec2Time(pRecRead->dwStartTime,&dTime);
							DATETIME_S_Time(&tStartTime,&dTime,TD21);
							wLen	+= gdw698buf_DATETIME_S(&pData[wLen],&tStartTime,TD21);
						}
					}
					else
						pData[wLen++] = dt_null;
				}
				else if(i == iii)
				{
					pData[wLen++] = dt_array;
					dwTmpNum	= pRecRead->rcsdd.cols[i].road.oadCols.nNum;
					wLen		+= (uint16)gdw698Buf_Num(&pData[wLen],&dwTmpNum,TD21);
					for(iiii=0;iiii<dwTmpNum;iiii++)
					{
						pData[wLen++] = dt_null;
					}
				}
				else
					pData[wLen++] = dt_null;
			}
			if(wLen >= dwMaxLen)
			{//3、确定是否还有后续帧
				pRecRead->bNext	= TRUE;
			}
			wRealRead++;
		}
		pRecRead->byRealNum	= (uint8)wRealRead;
		if(handValid)
			gdw698_read_record_stop(dwHandle);
	}
	*pwLen	= wLen;
	return ((wLen != 0) | pRecRead->bNext | bOnlyFrozenTime);
}

static BOOL _6012_Read_rec(uint32 oadd,TRecRead *pRecRead,uint8 *pData,uint32 *pdwLen)
{
OOP_TASK_T *ptask;
uint8 Buf[1000],BufBak[1000];
uint16 wOffset=0,wCfgLen,wLen=0,wRealReadNum=0,wI,j,wTmp;
uint32 dwLen=0,dwMaxLen=*pdwLen;

	pRecRead->bNext	= FALSE;
	pRecRead->byRealNum	= 0;
	if((pRecRead->rsdd.choice > 3)
		|| pRecRead->wMPNo)
	{
		*pdwLen	= 0;
		return FALSE;
	}
	for(wI=1;(wI<=MAX_698TASK_NUM)&&(wRealReadNum<pRecRead->byReqNum);wI++)
	{
		ptask	= pGet698NoTaskCfg((uint8)wI);
		if(ptask == NULL)
			continue;
		if(pRecRead->rsdd.choice == 1)
		{
			if(pRecRead->rsdd.sel1.oad.value == 0x60130201)
			{
				if(pRecRead->rsdd.sel1.value.byVal != ptask->id)
					continue;
			}
			else if(pRecRead->rsdd.sel1.oad.value == 0x60130203)
			{
				if(pRecRead->rsdd.sel1.value.byVal != ptask->planType)
					continue;
			}
			else continue;
		}
		else if(pRecRead->rsdd.choice == 2)
		{
			if(pRecRead->rsdd.sel2.oad.value == 0x60130201)
			{
				if((ptask->id<pRecRead->rsdd.sel2.from.byVal)
					||(ptask->id>=pRecRead->rsdd.sel2.to.byVal))
					continue;
				if(pRecRead->rsdd.sel2.span.byVal == 0)
					pRecRead->rsdd.sel2.span.byVal = 1;
				if((ptask->id - pRecRead->rsdd.sel2.from.byVal) % pRecRead->rsdd.sel2.span.byVal)
					continue;
			}
			else continue;
		}
		if(wOffset < pRecRead->offset)
		{//pRecRead->offset以前的不读
			wOffset++;
			continue;
		}
		wCfgLen	= _gdw698Buf_6013(Buf,ptask,TD21);
		if(wCfgLen > sizeof(Buf))
		{
			Trace("6013 Buf[%d] config is too small,really need:%d!!!!", sizeof(Buf), wCfgLen);
		}
		wLen	= 0;
		for(j=0;j<pRecRead->rcsdd.nNum;j++)
		{
			if(pRecRead->rcsdd.cols[j].choice)
			{
				BufBak[wLen++]	= dt_null;
				continue;
			}
			if(LLBYTE(pRecRead->rcsdd.cols[j].oad.value))
			{
				get_X_data_of_buf(Buf,LLBYTE(pRecRead->rcsdd.cols[j].oad.value),&BufBak[wLen],&wTmp);
				wLen	+= wTmp;
			}
			else
			{
				memcpy(&BufBak[wLen],Buf,wCfgLen);
				wLen	+= wCfgLen;
			}
		}
		if(((dwLen+wLen) < dwMaxLen)
			&&(pRecRead->byRealNum < 6))
		{
			memcpy(&pData[dwLen],BufBak,wLen);
			dwLen	+= wLen;
			pRecRead->byRealNum++;
		}
		else
		{
			pRecRead->bNext	= TRUE;
			break;
		}
	}
	*pdwLen	= dwLen;
	return (pRecRead->byRealNum != 0);
}

BOOL Class10_Get_rec(uint32 oadd,TRecRead *pRecRead,uint8 *pData,uint32 *pdwBufLen)
{
	pRecRead->bNext	= FALSE;
	pRecRead->byRealNum	= 0;
	if(oadd == 0x60120200)
	{
		return _6012_Read_rec(oadd,pRecRead,pData,pdwBufLen);
	}
	else if(LHBYTE(oadd) == 3)
	{
		if(pRecRead->wMPNo)
			return _Class10_Read_rec(oadd,pRecRead,pData,pdwBufLen);
	}
	return FALSE;
}

BOOL Class10_Set(uint32 oadd,uint8 *pData,DAR *rc)
{
	*rc	= dar_read_write_denied;
	return FALSE;
}

static BOOL _add_task(uint8 *pBuf)
{
OOP_TASK_T tkcfg={0};

	if(_gdw698Buf_6013(pBuf,&tkcfg,TD12))
	{
		return sys_set_task_cfg(tkcfg.id,&tkcfg);
	}
	return FALSE;
}

static BOOL _add_tasks(uint8 *pBuf)
{
uint16 offset=0,i;
uint32 num;

	if(pBuf[offset++] != dt_array)
		return FALSE;
	offset	+= (uint16)gdw698Buf_Num(&pBuf[offset],&num,TD12);
	for(i=0;i<num;i++)
	{
		_add_task(&pBuf[offset]);
		offset	+= (uint16)objGetDataLen((OBJ_DATA_TYPE)pBuf[offset],&pBuf[offset+1],MAX_NUM_NEST)+1;
	}
	return TRUE;
}

static BOOL _del_tasks(uint8 *pBuf)
{
uint16 offset=0,i;
uint8 byTaskID;
uint32 num;

	if(pBuf[offset++] != dt_array)
		return FALSE;
	offset	+= (uint16)gdw698Buf_Num(&pBuf[offset],&num,TD12);
	for(i=0;i<num;i++)
	{
		if(pBuf[offset++] != dt_unsigned)
			return FALSE;
		offset	+= gdw698Buf_unsigned(&pBuf[offset],&byTaskID,TD12);
		sys_del_task_cfg(byTaskID);
	}
	return TRUE;
}

static BOOL _clear_tasks(uint8 *pBuf)
{//清除所有任务信息
	sys_del_task_cfg(0);
	return TRUE;
}

static BOOL _update_taskflag(uint8 *pBuf)
{
uint16 offset=0;
uint8 byTaskID,task_status;

	if((pBuf[offset] != dt_structure)||(pBuf[offset+1] != 2))
		return FALSE;
	offset	+= 2;
	if(pBuf[offset++] != dt_unsigned)
		return FALSE;
	offset	+= gdw698Buf_unsigned(&pBuf[offset],&byTaskID,TD12);
	if(pBuf[offset++] != dt_enum)
		return FALSE;
	task_status	= pBuf[offset];
	set_task_status(byTaskID,task_status);
	return TRUE;
}

BOOL Class10_action(uint32 oadd,uint8 *pData,uint8 *pOutData,uint32 *poutLen)
{
BOOL bRc=TRUE;

	*poutLen	= 0;
	switch(LHBYTE(oadd))
	{
	case 127: bRc	= _add_tasks(pData);	break;
	case 128: bRc	= _del_tasks(pData);	break;
	case 129: bRc	= _clear_tasks(pData);	break;
	case 130: bRc	= _update_taskflag(pData);break;
	}
	return bRc;
}


