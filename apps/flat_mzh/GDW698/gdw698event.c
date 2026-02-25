#include "Flat_MZH.h"
#include "gdw698base.h"
#include "gy.h"
#include "userdb.h"
const uint16 EventNoList[108] ={
	//电表事件号0x3000~0x3030共64个(49个事件+15个预留) 0x304C(新扩互感器异常事件）
	0x3000,0x3001,0x3002,0x3003,0x3004,0x3005,0x3006,0x3007,0x3008,0x3009,
	0x300A,0x300B,0x300C,0x300D,0x300E,0x300F,0x3010,0x3011,0x3012,0x3013,
	0x3014,0x3015,0x3016,0x3017,0x3018,0x3019,0x301A,0x301B,0x301C,0x301D,
	0x301E,0x301F,0x3020,0x3021,0x3022,0x3023,0x3024,0x3025,0x3026,0x3027,
	0x3028,0x3029,0x302A,0x302B,0x302C,0x302D,0x302E,0x302F,0x3030,0x3031,
	0x3032,0x3033,0x3034,0x3035,0x3036,0x3037,0x3038,0x3039,0x303A,0x303B,
	0x303C,0x303D,0x303E,0x303F,0x3100,0x3101,0x3104,0x3105,0x3106,0x3107,
	0x3108,0x3109,0x310A,0x310B,0x310C,0x310D,0x310E,0x310F,0x3110,0x3111,
	0x3112,0x3114,0x3115,0x3116,0x3117,0x3118,0x3119,0x311A,0x311B,0x311C,
	0x311F,0x3200,0x3201,0x3202,0x3203,0x3120,0x3121,0x3140,0x304C,0x3500,
	0x3600,0x3601,0x3602,0x31A0,0x3198,0x3199,0x3E63,0x3E64
};

///////////////////////////////////////////////////////////////
//	函 数 名 : OI_EventNo
//	函数功能 : 事件OI和内部事件序号转换
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2017年7月8日
//	返 回 值 : BOOL
//	参数说明 : uint16 *OI,
//				uint8 *pbyNo,
//				TRANS_DIR td
///////////////////////////////////////////////////////////////
BOOL OI_EventNo(uint16 *pOI,uint8 *pbyNo,TRANS_DIR td)
{
BOOL bRc=FALSE;
uint32 i;

	switch(td)
	{
	case TD12:
		for(i=0;i<ArraySize(EventNoList);i++)
		{
			if(EventNoList[i] == (*pOI))
			{
				bRc	= TRUE;
				*pbyNo	= (uint8)i;
				break;
			}
		}
		if(i >= ArraySize(EventNoList))
			*pbyNo	= 0xFF;
		break;
	case TD21:
		if((*pbyNo) < (uint8)ArraySize(EventNoList))
		{
			*pOI	= EventNoList[(*pbyNo)];
			bRc	= TRUE;
		}
	}
	return bRc;
}

uint8 isEventType(uint32 mainOAD)
{
	mainOAD = HIWORD(mainOAD);
	if (mainOAD==0x300F||(mainOAD==0x3010)
		||(mainOAD==0x301D)||(mainOAD==0x301E)
		|| (mainOAD>=0x3000 && mainOAD<0x3008))
		return 1;
	if(mainOAD==0x3120)
		return 2;
	return 0;
}
//从数据库中读事件记录
BOOL gdw698_read_event_record_begin(uint16 wMPNo,uint8 bySel,uint32 dwBegin,uint32 dwEnd,CSD *pcsd,HPARA hPARA,uint16 *pwLen)
{
uint8 byNo,i,byResult;
DB00050012_T req = {0};
BOOL bRc=FALSE;

	req.logicDevNo	= 0;
	req.mainID	= pcsd->road.oadMain.value;
	if( isEventType(req.mainID)==2 )
		req.logicDevNo = 2; //固定
	else if( (req.mainID==0x302A0200)|| (req.mainID==0x30300200))
		req.logicDevNo = 0;
	else if( wMPNo==0 && isEventType(req.mainID)==1 )
	{
		req.logicDevNo = 1;
	}
	else
		req.logicDevNo = 0;
	req.subIDNum = (uint16)(pcsd->road.oadCols.nNum);
	for (byNo=0; byNo<min(MAX_NUM_SUBID,req.subIDNum); byNo++)
	{
		req.subID[byNo]	= pcsd->road.oadCols.oad[byNo].value;
	}
	req.selMode	= bySel;
	if(bySel != 0xFF)
	{
		req.dwBegin	= dwBegin;
		req.dwEnd	= dwEnd;
	}
	req.infoPoint = wMPNo;
	req.orderMode = 1;//降序
	for(i=0;i<3;i++)
	{
		if(dbCenter_request_read_record_begin(&req, hPARA, pwLen,&byResult))
		{
			if(byResult)
				bRc	= TRUE;
			break;	
		}	
	}
	return bRc;
}

BOOL gdw698_read_event_record_step(uint32 dbHandle,TSA *pSA,HPARA hPARA,uint16 *pwLen)
{
uint8 byNo,i;
DB00050013_T req = {0};

	req.dbHandle	= dbHandle;
	req.wMaxRxLen	= *pwLen;
	if(pSA !=NULL )
	{
		for (byNo=0; byNo<MAX_LEN_VERIFIY; byNo++)
		{
		#if(VER_2022)
			req.verify[byNo] = pSA->addr[byNo];
		#else
			req.verify[byNo] = pSA->addr[5-byNo];
		#endif	
		}
		req.dataLength = MAX_LEN_VERIFIY;
	}
	else
		req.dataLength = MAX_LEN_VERIFIY;
	for(i=0;i<3;i++)
	{
		if(dbCenter_request_read_record_step(&req, hPARA,pwLen))
			break;
	}
	return TRUE;
}

BOOL gdw698_read_event_record_stop(uint32 dbHandle)
{
uint8 i,byResult;

	for(i=0;i<3;i++)
	{
		if(dbCenter_request_read_record_stop(dbHandle,&byResult))
		{
			if(byResult)
				return TRUE;
			return FALSE;
		}	
	}
	return FALSE;
}

uint16 GetOADEventNum(uint32 oad)
{//1
uint32 dwHandle = 0;
uint16 wNum = 0;
CSD csdd2;
TTime time;

	GetTime(&time);
	csdd2.choice		= 1;
	csdd2.road.oadMain.value = oad;
	csdd2.road.oadCols.nNum = 1;
	csdd2.road.oadCols.oad[0].value = 0x201E0200;
	if(gdw698_read_event_record_begin(0, 2,0,Time2Sec(&time)+1, &csdd2, &dwHandle, &wNum))
		gdw698_read_event_record_stop(dwHandle);
	return wNum;
}

static BOOL _gdw698_write_event(uint16 wNo,uint32 dwbeginTime,uint32 dwEndTime,uint32 dwSuccessTime, uint32 mainOAD,uint32 subOAD,HPARA hPARA,uint32 dwLen)
{
uint8 byNo;
DB00050015_T req;
TSA tsa={0};

	memset(&tsa,0,sizeof(TSA));
	if(wNo&&wNo!=0xeeee)
	{
		if( !GetMPAddr(wNo,&tsa))
			return FALSE;
	}
	else if(wNo==0xeeee)
	{
		tsa.len = 5;
		tsa.addr[0]=0x11;tsa.addr[1]=0x11;tsa.addr[2]=0x11;
		tsa.addr[3]=0x11;tsa.addr[4]=0x11;tsa.addr[5]=0x11;
	}
	if(isEventType(mainOAD)==2)
		req.logicDevNo	= 2;
	else if( isEventType(mainOAD)==1 &&(wNo == 0))//只有交采的写数据采用逻辑设备1
		req.logicDevNo	= 1;	
	else
		req.logicDevNo	= 0;
	if(wNo)
		req.wType = 5;//电表事件
	else
		req.wType = 4;//终端类事件
	req.mainID	= mainOAD;
	req.subOPT	= 1;
	req.subID	= subOAD;
	req.timeBegin	= dwbeginTime;
	req.timeEnd		= dwEndTime;
	req.timeSave	= dwSuccessTime;
	req.infoPoint	= wNo;
	for (byNo=0; byNo<MAX_LEN_VERIFIY; byNo++)
	{
	#if(VER_2022)
		req.verify[byNo] = tsa.addr[byNo];
	#else
		req.verify[byNo] = tsa.addr[5-byNo];
	#endif	
	}
	req.dataLength = dwLen;
	memcpy(req.dataBuf, hPARA, dwLen);
	return dbCenter_request_write_record(&req);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : WriteEvent
//	函数功能 : 向数据库中更新事件
//	处理过程 : 
//	备    注 : 
//	作    者 : 王本伟
//	时    间 : 2021年8月12日
//	返 回 值 : void
//	参数说明 : uint16 wMPNo,
//				uint32 oadd,
//				OOP_EVENT_T *pEvent
///////////////////////////////////////////////////////////////
void WriteEvent(uint16 wMPNo,uint32 oadd,OOP_EVENT_T *pEvent)
{
uint8 byIdx = 0;
uint16 wTMPLen = 0,wlen=0;
uint32 dwStartTime = 0;
uint32 dwEndTime = 0xFFFFFFFF,dwNum=0;
TTime time,saveTime;
uint8 dataBuf[20] = {0xFF};

	GetTime(&saveTime);
	DATETIME_S_Time(&pEvent->tmStart,&time,TD12);
	if(!TimeIsValid(&time))
	{
		if(HHBYTE(oadd)==0x30)
		{
			memset(&pEvent->tmStart,0,sizeof(OOP_DATETIME_S_T));
		}
		else
		{
			GetTime(&time);
			DATETIME_S_Time(&pEvent->tmStart,&time,TD21);	
		}

	}
	if ( (oadd == 0x31200200) )
	{
	    if( pEvent->source.nValue == 1 )
			dwStartTime = Time2Sec(&time); 
	    else
	    {//恢复
			DATETIME_S_Time(&pEvent->tmEnd,&time,TD12);
			if( TimeIsValid(&time) )
				dwStartTime = Time2Sec(&time); 
			else
				dwStartTime = Time2Sec(&saveTime);
	    }
	}
	else
	    dwStartTime = Time2Sec(&saveTime);
	dwEndTime	= dwStartTime;
	//序号
	dataBuf[wlen++]	= (uint8)dt_double_long_unsigned;
	if(pEvent->nIndex==0)
	{
		if(MAR_HEI_LONG_JIANG==GetUserType())
		{//终端类事件从记录序号1开始
			if((HHBYTE(oadd)==0x31)||(HHBYTE(oadd)==0x32) || (HHBYTE(oadd)==0x35))
				dwNum = gdw698_get_storage_num(oadd) + 1;
			else
				dwNum = gdw698_get_storage_num(oadd);
		}
		else
			dwNum = gdw698_get_storage_num(oadd);
	}
	else
		dwNum = pEvent->nIndex;
	wlen += (uint16)gdw698buf_DWORD(&dataBuf[wlen],&dwNum,TD21);	
	_gdw698_write_event(wMPNo,dwStartTime,dwEndTime,dwStartTime,oadd,0x20220200, dataBuf,wlen);
	//发生时间
	wlen = 0;
	if((oadd == 0x30110200) && memcmp(&pEvent->tmEnd,&pEvent->tmStart,sizeof(OOP_DATETIME_S_T)-1)==0) 
		dataBuf[wlen++]	= (uint8)dt_null;
	else
	{
		dataBuf[wlen++]	= (uint8)dt_datetime_s;
		wlen	+= gdw698buf_DATETIME_S(&dataBuf[wlen],&pEvent->tmStart,TD21);
	}
	_gdw698_write_event(wMPNo,dwStartTime,dwEndTime,dwStartTime,oadd,0x201E0200, dataBuf,wlen);
	//结束时间
	wlen = 0;
	if((pEvent->tmEnd.year < 2010) || (pEvent->tmEnd.year == 0xFFFF))
	{
		if(HHBYTE(oadd)==0x30)
		{
			if(pEvent->tmEnd.year==0xFFFF && pEvent->tmEnd.month==0xFF && pEvent->tmEnd.day==0xFF)
			{
				dataBuf[wlen++]	= (uint8)dt_null;
			}
			else
			{
				memset(&pEvent->tmEnd,0,sizeof(OOP_DATETIME_S_T));
				dataBuf[wlen++]	= (uint8)dt_datetime_s;
				wlen	+= gdw698buf_DATETIME_S(&dataBuf[wlen],&pEvent->tmEnd,TD21);				
			}
		}
		else
			dataBuf[wlen++]	= (uint8)dt_null;
	}
	else
	{
		dataBuf[wlen++]	= (uint8)dt_datetime_s;
		wlen	+= gdw698buf_DATETIME_S(&dataBuf[wlen],&pEvent->tmEnd,TD21);
	}
	_gdw698_write_event(wMPNo,dwStartTime,dwEndTime,dwStartTime, oadd,0x20200200, dataBuf,wlen);
	wlen = 0;
	switch(HIWORD(oadd))
	{
	default:
		dataBuf[wlen++]	= (uint8)dt_null; break;
	case 0x3011:
		{
			OOP_METER_T meterPara;
			memset(&meterPara,0,sizeof(OOP_METER_T));
			if( GetMP698Para(wMPNo,&meterPara) )
			{
				if(HIWORD(meterPara.basic.port.value)==0xF209)
				{
					dataBuf[wlen++]	= (uint8)dt_OAD;
					dataBuf[wlen++]	= 0xF2;
					dataBuf[wlen++]	= 0x09;
					dataBuf[wlen++]	= 0x02;
					dataBuf[wlen++]	= 0x01;
				}
				else
					dataBuf[wlen++]	= dt_null;
			}
			else
				dataBuf[wlen++]	= dt_null;
		}
		break;
	case 0x304C:
	case 0x3105:
	case 0x310B:
	case 0x310C:
	case 0x310D:
	case 0x310E:
	case 0x310F:
	case 0x311B:
	case 0x311C:
	case 0x31A0:
	case 0x3E11:
	case 0x3E12:
	case 0x3E63:
	case 0x3E64:
		dataBuf[wlen++]	= (uint8)dt_TSA;
		wlen += gdw698buf_TSA(&dataBuf[wlen],&pEvent->source.add,TD21,TRUE);
		break;
	case 0x3106:
	case 0x310A:
	case 0x3120:
		dataBuf[wlen++]	= (uint8)dt_enum;
		dataBuf[wlen++] = pEvent->source.nValue;
		break;
	case 0x3115:
	case 0x3030:
		dataBuf[wlen++] = (uint8)dt_OAD;
		wlen += gdw698buf_OAD(&dataBuf[wlen],&pEvent->source.oad.value,TD21);
		break;
	case 0x3200:
	case 0x3201:
	case 0x3202:
	case 0x3203:
		dataBuf[wlen++] = (uint8)dt_OI;
		wlen += gdw698Buf_long_unsigned(&dataBuf[wlen],&pEvent->source.oi,TD21);
		break;
	case 0x3E40:
		dataBuf[wlen++]	= (uint8)dt_enum;
		dataBuf[wlen++] = pEvent->source.choice;
		break;
	}	
	_gdw698_write_event(wMPNo,dwStartTime,dwEndTime,dwStartTime, oadd,0x20240200, dataBuf,wlen);
	wlen = 0;
	dataBuf[wlen++]	= 1;dataBuf[wlen++]	= 1;
	dataBuf[wlen++]	= 2;dataBuf[wlen++]	= 2;
	dataBuf[wlen++]	= 0x51;dataBuf[wlen++]	= 0x45;dataBuf[wlen++]	= 0;dataBuf[wlen++]	= 2;dataBuf[wlen++]	= 0;
	dataBuf[wlen++]	= 0x11;dataBuf[wlen++]	= 0;
	if(MAR_LIAO_NING==GetUserType())
	{
		dataBuf[1]	= 2;
		dataBuf[wlen++]	= 2;dataBuf[wlen++]	= 2;
		dataBuf[wlen++]	= 0x51;dataBuf[wlen++]	= 0x45;dataBuf[wlen++]	= 0x10;dataBuf[wlen++]	= 2;dataBuf[wlen++]	= 0;
		dataBuf[wlen++]	= 0x11;dataBuf[wlen++]	= 0;
	}
	//上报状态0x33000200
	_gdw698_write_event(wMPNo,dwStartTime,dwEndTime,dwStartTime, oadd,0x33000200,dataBuf,wlen);
	for (byIdx=0;byIdx<min(pEvent->data.cols.nNum,OOP_MAX_OADS);byIdx++)
	{//关联属性
		_gdw698_write_event(wMPNo,dwStartTime,dwEndTime,dwStartTime,
			oadd,pEvent->data.cols.oad[byIdx].value, &pEvent->data.buf[wTMPLen],pEvent->data.idLen[byIdx]);
		wTMPLen += pEvent->data.idLen[byIdx];
	}	
}
void WriteEvent1K(uint16 wMPNo,uint32 oadd,OOP_EVENT_1K_T *pEvent)
{
uint8 byIdx = 0;
uint16 wTMPLen = 0,wlen=0;
uint32 dwStartTime = 0;
uint32 dwEndTime = 0xFFFFFFFF,dwNum=0;
TTime time,saveTime;
uint8 dataBuf[20] = {0xFF};

	GetTime(&saveTime);
	DATETIME_S_Time(&pEvent->tmStart,&time,TD12);
	if(!TimeIsValid(&time))
	{
		GetTime(&time);
		DATETIME_S_Time(&pEvent->tmStart,&time,TD21);
	}
	dwStartTime = Time2Sec(&saveTime);
	dwEndTime	= dwStartTime;
	//序号
	dataBuf[wlen++]	= (uint8)dt_double_long_unsigned;
	if(pEvent->nIndex==0)
	{
		if(MAR_HEI_LONG_JIANG == GetUserType())
		{//终端类事件从记录序号1开始
			if((HHBYTE(oadd)==0x31)||(HHBYTE(oadd)==0x32) || (HHBYTE(oadd)==0x35))
				dwNum = gdw698_get_storage_num(oadd) + 1;
			else
				dwNum = gdw698_get_storage_num(oadd);
		}
		else
			dwNum = gdw698_get_storage_num(oadd);
	}
	else
		dwNum = pEvent->nIndex;
	wlen += (uint16)gdw698buf_DWORD(&dataBuf[wlen],&dwNum,TD21);	
	_gdw698_write_event(wMPNo,dwStartTime,dwEndTime,dwStartTime,oadd,0x20220200, dataBuf,wlen);
	//发生时间
	wlen = 0;
	dataBuf[wlen++]	= (uint8)dt_datetime_s;
	wlen	+= gdw698buf_DATETIME_S(&dataBuf[wlen],&pEvent->tmStart,TD21);
	_gdw698_write_event(wMPNo,dwStartTime,dwEndTime,dwStartTime,oadd,0x201E0200, dataBuf,wlen);
	//结束时间
	wlen = 0;
	if((pEvent->tmEnd.year < 2000) || (pEvent->tmEnd.year == 0xFFFF))
	{
		dataBuf[wlen++]	= (uint8)dt_null;
	}
	else
	{
		dataBuf[wlen++]	= (uint8)dt_datetime_s;
		wlen	+= gdw698buf_DATETIME_S(&dataBuf[wlen],&pEvent->tmEnd,TD21);
	}
	_gdw698_write_event(wMPNo,dwStartTime,dwEndTime,dwStartTime, oadd,0x20200200, dataBuf,wlen);
	wlen = 0;
	switch(HIWORD(oadd))
	{
	default:
		dataBuf[wlen++]	= (uint8)dt_null; break;
	case 0x3011:
		if( pEvent->source.oad.value!=0 )
		{
			dataBuf[wlen++]	= (uint8)dt_OAD;
			wlen += gdw698buf_OAD(&dataBuf[wlen],&pEvent->source.oad.value,TD21);
		}
		else
			dataBuf[wlen++]	= (uint8)dt_null;
		break;
	case 0x304C:
	case 0x3105:
	case 0x310B:
	case 0x310C:
	case 0x310D:
	case 0x310E:
	case 0x310F:
	case 0x311B:
	case 0x311C:
	case 0x3E11:
	case 0x3E12:
	case 0x3E63:
	case 0x3E64:
		dataBuf[wlen++]	= (uint8)dt_TSA;
		wlen += gdw698buf_TSA(&dataBuf[wlen],&pEvent->source.add,TD21,TRUE);
		break;
	case 0x3106:
	case 0x3120:
	case 0x3600:
	case 0x3601:
	case 0x3602:
		dataBuf[wlen++]	= (uint8)dt_enum;
		dataBuf[wlen++] = pEvent->source.nValue;
		break;
	case 0x3115:
	case 0x3030:
		dataBuf[wlen++] = (uint8)dt_OAD;
		wlen += gdw698buf_OAD(&dataBuf[wlen],&pEvent->source.oad.value,TD21);
		break;
	case 0x3202:
		dataBuf[wlen++] = (uint8)dt_OI;
		wlen += gdw698Buf_long_unsigned(&dataBuf[wlen],&pEvent->source.oi,TD21);
		break;
	case 0x3E40:
		dataBuf[wlen++]	= (uint8)dt_enum;
		dataBuf[wlen++] = pEvent->source.choice;
		break;
	}	
	_gdw698_write_event(wMPNo,dwStartTime,dwEndTime,dwStartTime, oadd,0x20240200, dataBuf,wlen);
	wlen = 0;
	dataBuf[wlen++]	= 1;dataBuf[wlen++]	= 1;
	dataBuf[wlen++]	= 2;dataBuf[wlen++]	= 2;
	dataBuf[wlen++]	= 0x51;dataBuf[wlen++]	= 0x45;dataBuf[wlen++]	= 0;dataBuf[wlen++]	= 2;dataBuf[wlen++]	= 0;
	dataBuf[wlen++]	= 0x11;dataBuf[wlen++]	= 0;
	if(MAR_LIAO_NING == GetUserType())
	{
		dataBuf[1]	= 2;
		dataBuf[wlen++]	= 2;dataBuf[wlen++]	= 2;
		dataBuf[wlen++]	= 0x51;dataBuf[wlen++]	= 0x45;dataBuf[wlen++]	= 0x10;dataBuf[wlen++]	= 2;dataBuf[wlen++]	= 0;
		dataBuf[wlen++]	= 0x11;dataBuf[wlen++]	= 0;
	}
	//上报状态0x33000200
	_gdw698_write_event(wMPNo,dwStartTime,dwEndTime,dwStartTime, oadd,0x33000200,dataBuf,wlen);
	for (byIdx=0;byIdx<min(pEvent->data.cols.nNum,OOP_MAX_OADS);byIdx++)
	{//关联属性
		_gdw698_write_event(wMPNo,dwStartTime,dwEndTime,dwStartTime,
			oadd,pEvent->data.cols.oad[byIdx].value, &pEvent->data.buf[wTMPLen],pEvent->data.idLen[byIdx]);
		wTMPLen += pEvent->data.idLen[byIdx];
	}	
}
///////////////////////////////////////////////////////////////
//	函 数 名 : WritJKEvent
//	函数功能 : 更新电能表数据变更事件监控
//	处理过程 : 
//	备    注 : 
//	作    者 : 王本伟
//	时    间 : 2021年8月12日
//	返 回 值 : void
//	参数说明 : uint8 task_no,
//				TSA *ptsa,
//				uint32 oad,
//				uint8 *pOldValue,
//				uint8 *pNewValue,
//				uint16 wLen
///////////////////////////////////////////////////////////////
void WritJKEvent(uint8 task_no,TSA *ptsa,uint32 oad,uint8 *pOldValue,uint8 *pNewValue,uint16 wLen)
{
uint8 byValid=0;
uint8 wDataLen=0,wCSDNum;
uint32 oadd = 0x311C0200;
OOP_EVENT_T Event698={0};
TTime tTime;
CSD csdd;

	if(!DB_Read_Normal(0,0x311C0900,&byValid,1))
		byValid = 0;
	if(!byValid)
		return;
	if(wLen)
	{		
		if(memcmp(pOldValue,pNewValue,wLen))
		{		
			GetTime(&tTime);
			wCSDNum	= 3;
			DATETIME_S_Time(&Event698.tmStart,&tTime,TD21);
			DATETIME_S_Time(&Event698.tmEnd,&tTime,TD21);
			Event698.data.cols.nNum = wCSDNum;
			Event698.data.cols.oad[0].value	= 0x330F0206;
			Event698.data.cols.oad[1].value	= 0x330F0207;
			Event698.data.cols.oad[2].value	= 0x330F0208;
			Event698.data.buf[wDataLen++] = (uint8)dt_CSD;
			csdd.choice = 0;
			csdd.oad.value    = oad;
			wDataLen	+= (uint8)gdw698buf_CSD(&Event698.data.buf[wDataLen],&csdd,TD21);
			Event698.data.idLen[0] = wDataLen;
			memcpy(&Event698.data.buf[wDataLen],pOldValue,wLen); //变化前数据    Data，
			Event698.data.idLen[1] = (uint8)wLen;
			wDataLen += (uint8)wLen;
			memcpy(&Event698.data.buf[wDataLen],pNewValue,wLen); //变化后数据    Data，
			wDataLen += (uint8)wLen;
			Event698.data.idLen[2] = (uint8)wLen;
			Event698.source.choice = 1;
			memcpy(&Event698.source.add,ptsa,sizeof(TSA));
			Event698.data.len = wDataLen;
			WriteEvent(0,oadd, &Event698);
		}
	}
}

///////////////////////////////////////////////////////////////
//	函 数 名 : ReadEventStartTime
//	函数功能 : 
//	处理过程 : 
//	备    注 : 
//	作    者 : 张顺
//	时    间 : 2024年2月29日
//	返 回 值 : BOOL
//	参数说明 : WORD wMPNo,
//				uint32 dwOAD,
//				TTime *pStartTime,
//				TTime *pStopTime,
//				uint8 bySourceNo	事件发生源，部分事件需要
///////////////////////////////////////////////////////////////
BOOL ReadEventStartTime(uint16 wMPNo,uint32 dwOAD,TTime *pStartTime,TTime *pStopTime,uint8 bySourceNo)
{
	CSD csdd;
	TTime Time;
	BOOL bRc;
	DATETIME_S dtStart;
	DATETIME_S dtStop;
	uint8 *pBuf;
	uint32 dwHanle;
	uint32 dwMainOad;
	uint32 dwSubOad;
	uint32 dwTmp;
	uint16 wNum;
	uint16 wLen;
	uint16 wSize;
	uint16 wI;
	uint8 byNum;
	uint8 byI;

	bRc = FALSE;
	memset(&csdd,0,sizeof(CSD));
	csdd.choice = 1;
	csdd.road.oadMain.value = dwOAD;
	if (dwOAD == 0x310A0200)
	{
		csdd.road.oadCols.nNum = 3;		
		csdd.road.oadCols.oad[0].value = 0x201E0200;						//开始时间
		csdd.road.oadCols.oad[1].value = 0x20200200;						//结束时间
		csdd.road.oadCols.oad[2].value = 0x20240200;						//事件发生源
	}
	else
	{
		csdd.road.oadCols.nNum = 2;
		csdd.road.oadCols.oad[0].value = 0x201E0200;						//开始时间
		csdd.road.oadCols.oad[1].value = 0x20200200;						//结束时间
	}
	
	wLen = 2048;
	pBuf = MemAlloc(wLen);
	if (pBuf)
	{
		dwHanle = 0;
		GetTime(&Time);
		if (gdw698_read_event_record_begin(wMPNo,2,0,Time2Sec(&Time),&csdd,&dwHanle,&wNum))
		{
			if (dwHanle)
			{
				if (wNum)
				{
					if (dwOAD == 0x310A0200)
					{
						for (wI=0;wI<wNum;wI++)
						{
							if (gdw698_read_event_record_step(dwHanle,NULL,pBuf,&wLen))
							{
								wSize = 0;
								if (pBuf[wSize ++])								//OPTIONAL
								{
									wSize += 2;									//信息点号
									byNum = pBuf[wSize ++];
									for (byI=0;byI<byNum;byI++)
									{
										if (pBuf[wSize ++])						//OPTIONAL
										{
											wSize += (uint16)get_double_long_unsigned_buffer(&pBuf[wSize],&dwMainOad);
											if (dwMainOad == dwOAD)
											{
												wSize += (uint16)get_double_long_unsigned_buffer(&pBuf[wSize],&dwSubOad);
												if (dwSubOad == 0x20240200)
												{											
													wSize += get_length_buffer(&pBuf[wSize],&dwTmp);
													if (dwTmp == 2)
													{
														if (pBuf[wSize ++] == dt_enum)
														{
															if (bySourceNo == pBuf[wSize ++])
																bRc = TRUE;
														}
														else
															wSize += get_length_buffer(&pBuf[wSize],&dwTmp);
													}
													else
														wSize += get_length_buffer(&pBuf[wSize],&dwTmp);											
												}
												else if (dwSubOad == 0x201E0200)
												{
													wSize += get_length_buffer(&pBuf[wSize],&dwTmp);
													if (dwTmp == 8)
													{
														if (pBuf[wSize ++] == dt_datetime_s)
														{
															wSize += (uint16)gdw698buf_DATETIME_S(&pBuf[wSize],&dtStart,TD12);
															DATETIME_S_Time(&dtStart,&Time,TD12);
															memcpy(pStartTime,&Time,sizeof(TTime));
														}
														else
															wSize += get_length_buffer(&pBuf[wSize],&dwTmp);
													}
													else
														wSize += get_length_buffer(&pBuf[wSize],&dwTmp);										
												}
												else if (dwSubOad == 0x20200200)
												{
													wSize += get_length_buffer(&pBuf[wSize],&dwTmp);
													if (dwTmp == 8)
													{
														if (pBuf[wSize ++] == dt_datetime_s)
														{
															wSize += (uint16)gdw698buf_DATETIME_S(&pBuf[wSize],&dtStop,TD12);
															DATETIME_S_Time(&dtStop,&Time,TD12);
															memcpy(pStopTime,&Time,sizeof(TTime));
														}
														else
															wSize += get_length_buffer(&pBuf[wSize],&dwTmp);
													}
													else
														wSize += get_length_buffer(&pBuf[wSize],&dwTmp);
												}
												else
													wSize += get_length_buffer(&pBuf[wSize],&dwTmp);
											}
										}
									}
								}
							}
							if (bRc)
								break;
						}
					}
					else
					{
						if (gdw698_read_event_record_step(dwHanle,NULL,pBuf,&wLen))
						{
							wSize = 0;
							if (pBuf[wSize ++])								//OPTIONAL
							{
								wSize += 2;									//信息点号
								byNum = pBuf[wSize ++];
								for (byI=0;byI<byNum;byI++)
								{
									if (pBuf[wSize ++])						//OPTIONAL
									{
										wSize += (uint16)get_double_long_unsigned_buffer(&pBuf[wSize],&dwMainOad);
										if (dwMainOad == dwOAD)
										{
											wSize += (uint16)get_double_long_unsigned_buffer(&pBuf[wSize],&dwSubOad);
											if (dwSubOad == 0x201E0200)
											{
												wSize += get_length_buffer(&pBuf[wSize],&dwTmp);
												if (dwTmp == 8)
												{
													if (pBuf[wSize ++] == dt_datetime_s)
													{
														wSize += (uint16)gdw698buf_DATETIME_S(&pBuf[wSize],&dtStart,TD12);
														DATETIME_S_Time(&dtStart,&Time,TD12);
														memcpy(pStartTime,&Time,sizeof(TTime));
													}
													else
														wSize += get_length_buffer(&pBuf[wSize],&dwTmp);
												}
												else
													wSize += get_length_buffer(&pBuf[wSize],&dwTmp);										
											}
											else if (dwSubOad == 0x20200200)
											{
												wSize += get_length_buffer(&pBuf[wSize],&dwTmp);
												if (dwTmp == 8)
												{
													if (pBuf[wSize ++] == dt_datetime_s)
													{
														wSize += (uint16)gdw698buf_DATETIME_S(&pBuf[wSize],&dtStop,TD12);
														DATETIME_S_Time(&dtStop,&Time,TD12);
														memcpy(pStopTime,&Time,sizeof(TTime));
													}
													else
														wSize += get_length_buffer(&pBuf[wSize],&dwTmp);
												}
												else
													wSize += get_length_buffer(&pBuf[wSize],&dwTmp);
											}
											else
												wSize += get_length_buffer(&pBuf[wSize],&dwTmp);
										}
									}
								}
							}
						}
						bRc = TRUE;
					}
				}
				gdw698_read_event_record_stop(dwHanle);
			}
		}
		MemFree(pBuf);
	}
	return bRc;
}


BOOL ReadEventLastIndex(uint32 dwOAD, uint32* pIndex)
{
CSD csdd = { 0 };
TTime Time = { 0 };
BOOL bRc = FALSE;
uint8 Buf[64] = { 0 };
uint32 dwHanle = 0, dwNum = 0, dwMainOad = 0, dwSubOad = 0;
uint16 i = 0, wLen = sizeof(Buf), wNum = 0;

	CHECKPTR(pIndex, bRc);
	
	csdd.choice = 1;
	csdd.road.oadMain.value = dwOAD;
	csdd.road.oadCols.nNum = 1;
	csdd.road.oadCols.oad[0].value = 0x20220200;	//事件记录号
	
	GetTime(&Time);
	if (gdw698_read_event_record_begin(0,2,0,Time2Sec(&Time),&csdd,&dwHanle,&wNum))
	{
		if(0 == wNum)
		{
			gdw698_read_event_record_stop(dwHanle);
			return bRc;
		}
		//只读最后一条
		if (gdw698_read_event_record_step(dwHanle,NULL,Buf,&wLen) && Buf[i++])
		{
			i+= 2; //跳过信息点号
			i += (uint16)gdw698Buf_Num(Buf + i, &dwNum, TD12);
			if((1 != dwNum) || (0 == Buf[i++]))
			{
				gdw698_read_event_record_stop(dwHanle);
				return bRc;
			}
			//读取主OAD和子OAD
			i += (uint16)gdw698Buf_double_long_unsigned(Buf + i, &dwMainOad, TD12);
			i += (uint16)gdw698Buf_double_long_unsigned(Buf + i, &dwSubOad, TD12);
			if((dwOAD != dwMainOad) || (0x20220200 != dwSubOad))
			{
				gdw698_read_event_record_stop(dwHanle);
				return bRc;
			}
			//读取0x20220200数据域
			i += (uint16)gdw698Buf_Num(Buf + i, &dwNum, TD12);
			if((dwNum != 5) || (dt_double_long_unsigned != Buf[i++]))
			{
				gdw698_read_event_record_stop(dwHanle);
				return bRc;
			}
			//读取索引号
			gdw698Buf_double_long_unsigned(Buf + i, &dwNum, TD12);
			*pIndex = dwNum;
			bRc = TRUE;
		}
		gdw698_read_event_record_stop(dwHanle);
	}

	return bRc;
}