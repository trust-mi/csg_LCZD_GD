///////////////////////////////////////////////////////////////
//	文 件 名 :upEventDaemon.c
//	文件功能 :事件产生管理
//	作    者 : 蒋剑跃
//	创建时间 : 2021年12月6日
//	项目名称 ：ECU&SCU
//	操作系统 :
//	备    注 :HPLC深化应用测试时，顺序产生40个事件，在WriteEven()后必须延时1S，否则数据中心只记录最后一条
//	历史记录： :
//  回路巡检事件由回路巡检APP生成,本文件中事件生成去掉 2024.2.6 jjy
///////////////////////////////////////////////////////////////
#include "Flat_MZH.h"
#include "gdw698base.h"
#include "gy.h"
#include "userdb.h"
TAlmsCtrl *gpAlmCtrl=NULL;
#define MAX_RECFRESH_NUM	256
#define TIMEER_FIRST_1S  88
typedef struct _TDBRecFreshInfo{
	uint32 mainOad;
	uint32 oad;
	uint16 devNo;
}TDBRecFreshInfo;

typedef struct _TEventOadInfoCtrl{
	uint8	byRPtr;
	uint8	byWPtr;
	uint16  MPNo[256];
}TEventOadInfoCtrl;

typedef struct _TEventTask{
	TDBRecFreshInfo recInfo;
	uint8  reserve[256];//保留

	TEventOadInfoCtrl Oad_4000Ctrl;
	TEventOadInfoCtrl Oad_6002_2Ctrl;
	TEventOadInfoCtrl Oad_F209Ctrl;
	TEventOadInfoCtrl Oad_FFA0Ctrl;
	TEventOadInfoCtrl Oad_6002_5Ctrl;
	TEventOadInfoCtrl Oad_F2091500Ctrl;
	TEventOadInfoCtrl Oad_F2090CCtrl;
}TEventTask;

static TEventTask *s_EventApp=NULL;
static void _MeterFlyCheck(uint16 wMPNo,uint16 wGap,uint32 dwNewDD);
static void _addEventPoint(void);
extern void WriteEvent1K(uint16 wMPNo,uint32 oadd,OOP_EVENT_1K_T *pEvent);

TMeters_status *pGetMetersStatus(void)
{
	return &gpAlmCtrl->Meters_status;
}

void _addEventPoint(void)
{
TAlmsCtrl *pAlmCtrl=gpAlmCtrl;
TMeterEvent *pEvent;
TTime nowtime;
uint16 wI,wJ;
uint16 wMPNo;
uint32 mainOad,oad;

	wMPNo = s_EventApp->recInfo.devNo;
	mainOad = s_EventApp->recInfo.mainOad;
	oad = s_EventApp->recInfo.oad;
	for(wI=0;wI<MAX_TMP_EVENT_NUM;wI++)
	{
		if(pAlmCtrl->tmpEvent[wI].validFlag)
		{
			if((pAlmCtrl->tmpEvent[wI].wMPNo == wMPNo)
				&&(pAlmCtrl->tmpEvent[wI].eventRoad.oadMain.value == mainOad))
			{
				pEvent=&pAlmCtrl->tmpEvent[wI];
				for (wJ=0;(wJ<pEvent->eventRoad.oadCols.nNum)&&(wJ<(OOP_MAX_OADS+8-1));wJ++)
				{
					if(pEvent->eventRoad.oadCols.oad[wJ].value == oad)
					{
						break;
					}
				}
				if((wJ<pEvent->eventRoad.oadCols.nNum)&&(wJ< (OOP_MAX_OADS+8-1)))
				{//出现相同oad,同一测量点的新事件
					//更新事件
					memcpy(&pAlmCtrl->meterEvent[pAlmCtrl->wPtr%MAX_RAM_EVENT_NUM],pEvent,sizeof(TMeterEvent));
					pAlmCtrl->wPtr++;
					pEvent->validFlag	= 0;
				}
				else break;
			}
		}
	}
	if(wI >= MAX_TMP_EVENT_NUM)
	{
		for(wI=0;wI<MAX_TMP_EVENT_NUM;wI++)
		{
			if(pAlmCtrl->tmpEvent[wI].validFlag == 0)
				break;
		}
		if(wI >= MAX_TMP_EVENT_NUM)
		{
			return;
		}
	}
	pEvent=&pAlmCtrl->tmpEvent[wI];
	pEvent->dwFreshTime	= GetMSecs();
	if(pEvent->validFlag == 0)
	{//首次
		GetTime(&nowtime);
		pEvent->eventRoad.oadMain.value = mainOad;
		pEvent->eventRoad.oadCols.nNum = 0;
		pEvent->wMPNo		= wMPNo;
		pEvent->dwLastNum	= Time2Sec(&nowtime);
		pEvent->validFlag	= 1;
	}
	if(pEvent->eventRoad.oadCols.nNum < (OOP_MAX_OADS+8-1))
		pEvent->eventRoad.oadCols.oad[pEvent->eventRoad.oadCols.nNum++].value = oad;
	if(0xFF100B00 == s_EventApp->recInfo.mainOad)
	{//立即生成
		memcpy(&pAlmCtrl->meterEvent[pAlmCtrl->wPtr%MAX_RAM_EVENT_NUM],pEvent,sizeof(TMeterEvent));
		pAlmCtrl->wPtr++;
		pEvent->validFlag	= 0;
	}
}

static void _MeterStopCheck(uint16 wMPNo,uint32 dwOldDD,uint32 dwDD,long nPa,uint16 wInterl)
{//电能表停走检测
TMeters_status *pStatus=pGetMetersStatus();
OOP_EVENT_T Event698={0};
TTime Time,timeStart;
BOOL bRc=FALSE;
OOP_EVTCFG_310E_T tOAD310EPara={0};
uint16 wStopValue = 0;

	if(!alm_IsEn(0x310E0200)
		|| (wMPNo >= sizeof(pStatus->MeterStop)*8))
		return;
	if(!DB_Read_Normal(0,0x310E0600,&tOAD310EPara,sizeof(OOP_EVTCFG_310E_T)))
		return;
	switch(tOAD310EPara.threshold.unit)
	{
	case 0: wStopValue = tOAD310EPara.threshold.value/60;	break;	//秒
	case 1: wStopValue = tOAD310EPara.threshold.value;		break;	//分
	case 2: wStopValue = (uint16)(tOAD310EPara.threshold.value*60);	break;	//时
	case 3: wStopValue = (uint16)(tOAD310EPara.threshold.value*1440);	break;	//日
	case 4: wStopValue = 0xFFFF;	break;
	}
	if(wStopValue == 0)
		wStopValue	= 5;
	pStatus->MeterStopMins[wMPNo-1] = wInterl;
	if(wStopValue==0xFFFF)
		return;
	GetTime(&Time);
	if(dwOldDD != dwDD)
	{
		pStatus->MeterStopMins[wMPNo-1]	= 0;
		if(MeterIsStop(pStatus,wMPNo))
		{//停走恢复
			bRc	= TRUE;
			ClrMeterStop(pStatus,wMPNo);
			pStatus->MeterStopMins[wMPNo-1]	= 0;
			DATETIME_S_Time(&Event698.tmEnd,&Time,TD21);
		}
	}
	else if(!MeterIsStop(pStatus,wMPNo))
	{//判断是否有发生
		if(nPa > 100)
		{//至少有个最低功率
			if((pStatus->MeterStopMins[wMPNo-1]&0x7F) >= wStopValue)
			{
				bRc	= TRUE;
				SetMeterStop(pStatus,wMPNo);
				pStatus->dwTimeStopErr[wMPNo-1] = Time2Sec(&Time);
				pStatus->MeterStopMins[wMPNo-1]	= 0;
			}
		}
		else
			pStatus->MeterStopMins[wMPNo-1] = 0;
	}
	Min2Time((Time2Min(&Time)-wStopValue),&Time);
	if(bRc)
	{//需要生成事件
		uint32 oadd = 0x310E0300;
		uint8 wDataLen = 0,i=0,wCSDNum;
		OOP_EVT_OADS_T para={0};
		if(DB_Read_Normal(0,oadd,&para,sizeof(OOP_EVT_OADS_T)))
			wCSDNum	= (uint8)(para.nNum);
		else
			wCSDNum = 0;
		for(i=0;(i<wCSDNum)&&(i<OOP_MAX_OADS);i++)
		{
			Event698.data.cols.oad[i].value = para.oad[i].value;
		}
		//数据
		for(i=0;(i<min(12,para.nNum))&&(i<OOP_MAX_OADS);i++)
		{
			wDataLen = 0;
			if(para.oad[i].value == 0x00102201)
			{
				Event698.data.buf[wDataLen++] = dt_double_long_unsigned;
				wDataLen += (uint8)gdw698Buf_double_long_unsigned(&Event698.data.buf[wDataLen],&dwOldDD,TD21);
				Event698.data.idLen[Event698.data.cols.nNum] = wDataLen;
				Event698.data.cols.nNum++;
			}
			else
				Event698.data.buf[wDataLen++] = 0;
		}
		Event698.data.len	= wDataLen;
		if(wMPNo)
		{
			TSA sa={0};
			GetMPAddr(wMPNo,&sa);
			memcpy(&Event698.source.add,&sa,sizeof(TSA));
		}
		Sec2Time(pStatus->dwTimeStopErr[wMPNo-1],&timeStart);
		DATETIME_S_Time(&Event698.tmStart,&timeStart,TD21);
		WriteEvent(0,0x310E0200, &Event698);
	}
}

void _MeterFlyCheck(uint16 wMPNo,uint16 wGap,uint32 dwNewDD)
{//电能表能量超差、飞走
uint32 dwWireMode,dwV_Rated,dwIMax,dwTmp2,dwTmp3,dwTmp5,Sum,dwCI,dwDD;
short nDD_FlyErr = 0,nDD_MaxErr = 0;
uint8 byFlag=0,byI,byJ;
TMeters_status *pStatus = pGetMetersStatus();
OOP_EVTCFG_310X_T tOAD310C0600;
OOP_EVTCFG_310X_T tOAD310D0600;
TSA sa={0};
uint32 oadd;
OOP_EVENT_T Event698={0};
uint16 wCSDNum;
uint8 wDataLen = 0;
OOP_EVT_OADS_T para={0};
TTime time1;

	memset(&tOAD310C0600,0,sizeof(OOP_EVTCFG_310X_T));
	memset(&tOAD310D0600,0,sizeof(OOP_EVTCFG_310X_T));
	if(pStatus==NULL)
		return;
	if(DB_Read_Normal(0,0x310C0600,&tOAD310C0600,sizeof(OOP_EVTCFG_310X_T)))
		nDD_MaxErr	= (int16)tOAD310C0600.nValue;
	if(DB_Read_Normal(0,0x310D0600,&tOAD310D0600,sizeof(OOP_EVTCFG_310X_T)))
		nDD_FlyErr	= (int16)tOAD310D0600.nValue;
	
	dwDD = dwNewDD;

	if(nDD_MaxErr==0) nDD_MaxErr = 200;
	if(nDD_FlyErr==0) nDD_FlyErr = 400;
	if(!mp_GetBaseCfg(wMPNo,5,&dwWireMode))
		return;
	mp_GetBaseCfg(wMPNo,2,&dwV_Rated);
	mp_GetBaseCfg(wMPNo,3,&dwIMax);
	if(dwWireMode==4)
	{//三相四线 注意电能单位和wGap的单位,此处电能扩大100倍,wGap是分钟
		dwTmp3	= (3*(dwV_Rated/100)*(dwIMax/100)*wGap)/6000;
		dwTmp2	= (uint32)(dwTmp3*((nDD_FlyErr)/100));
		dwTmp5	= (uint32)(dwTmp3*((nDD_MaxErr)/100));
	}
	else if(dwWireMode==3)
	{//三相三线
		dwTmp3	= (173*(dwV_Rated/100)*(dwIMax/100)*wGap)/600000;
		dwTmp2	= (uint32)(dwTmp3*((nDD_FlyErr)/100));
		dwTmp5	= (uint32)(dwTmp3*((nDD_MaxErr)/100));
	}
	else if (dwWireMode==1)
	{
		dwTmp3	= (1*(dwV_Rated/100)*(dwIMax/100)*wGap)/6000;
		dwTmp2	= (uint32)(dwTmp3*((nDD_FlyErr)/100));
		dwTmp5	= (uint32)(dwTmp3*((nDD_MaxErr)/100));
	}
	else return;
	dwCI = pStatus->dwOldCI[wMPNo-1];
	if(dwCI==0)
		return;
	if(dwDD >= dwCI)
		Sum	= dwDD-dwCI;
	else
		return;
	byFlag	= 0;
	GetTime(&time1);
	if(nDD_MaxErr && alm_IsEn(0x310C0900) && tOAD310C0600.nTID)
	{//超差
		if(!MeterIsErr(pStatus,wMPNo))
		{//判断发生
			if(nDD_MaxErr && dwTmp5 && (Sum>=dwTmp5))
			{
				byFlag	|= BIT0;
				SetMeterErr(pStatus,wMPNo);
				pStatus->dwTimeCIErr[wMPNo-1] = Time2Sec(&time1);
			}
		}
		else if(Sum>0 && Sum < dwTmp5)
		{//判断恢复
			byFlag	|= BIT0;
			ClrMeterErr(pStatus,wMPNo);
			DATETIME_S_Time(&Event698.tmEnd,&time1,TD21);
		}
	}
	if(nDD_FlyErr && alm_IsEn(0x310D0900) && tOAD310D0600.nTID)
	{//飞走
		if(!MeterIsFly(pStatus,wMPNo))
		{//判断发生
			if(nDD_FlyErr && (Sum>=dwTmp2) && dwTmp2)
			{
				byFlag	|= BIT1;
				SetMeterFly(pStatus,wMPNo);
				pStatus->dwTimeFlyErr[wMPNo-1] = Time2Sec(&time1);
			}
		}
		else if(Sum>0 && Sum < dwTmp2)
		{//判断恢复
			byFlag	|= BIT1;
			ClrMeterFly(pStatus,wMPNo);
			DATETIME_S_Time(&Event698.tmEnd,&time1,TD21);
		}
	}
	for(byI=0;byI<2;byI++)
	{
		oadd = 0x310C0300+(byI<<16);
		if((byFlag & (1<<byI)) == 0)
			continue;
		if( !DB_Read_Normal(0,oadd,&para,sizeof(OOP_EVT_OADS_T)))
		{
			OOP_EVT_OADS_T para2;
			uint16 dwI = 0;
			memset(&para2,0,sizeof(OOP_EVT_OADS_T));
			if(Event_Para_Read(oadd,&para2))
			{
				para.nNum = min(para2.nNum,OOP_MAX_OADS);
				for(dwI=0;dwI<para.nNum;dwI++)
					para.oad[dwI] = para2.oad[dwI];
			}
		}
		wCSDNum	= (uint16)(para.nNum);
		Event698.data.cols.nNum = wCSDNum;
		for(byJ=0;(byJ<para.nNum)&&(byJ<OOP_MAX_OADS);byJ++)
		{
			Event698.data.cols.oad[byJ].value = para.oad[byJ].value;
		}
		//数据
		for(byJ=0;(byJ<para.nNum)&&(byJ<OOP_MAX_OADS);byJ++)
		{
			if(para.oad[byJ].value == 0x00102201)
			{
				Event698.data.buf[wDataLen++] = dt_double_long_unsigned;
				wDataLen += (uint8)gdw698Buf_double_long_unsigned(&Event698.data.buf[wDataLen],&dwCI,TD21);
				Event698.data.idLen[byJ] = 5;
			}
			else if(para.oad[byJ].value == 0x00108201)
			{
				Event698.data.buf[wDataLen++] = dt_double_long_unsigned;
				wDataLen += (uint8)gdw698Buf_double_long_unsigned(&Event698.data.buf[wDataLen],&dwDD,TD21);
				Event698.data.idLen[byJ] = 5;
			}
			else
			{
				Event698.data.buf[wDataLen++] = 0;
				Event698.data.idLen[byJ] = 1;
			}
		}
		if(wMPNo)
		{
			GetMPAddr(wMPNo,&sa);
			memcpy(&Event698.source.add,&sa,sizeof(TSA));
		}
		if( BIT1&byFlag && byI==1)
			Sec2Time(pStatus->dwTimeFlyErr[wMPNo-1],&time1);
		else if(BIT0&byFlag && byI==0 )
			Sec2Time(pStatus->dwTimeCIErr[wMPNo-1],&time1);
		DATETIME_S_Time(&Event698.tmStart,&time1,TD21);
		Event698.data.len = wDataLen;
		WriteEvent(0,0x310C0200+(byI<<16), &Event698);
	}
}

void _MeterErrCheck(uint16 wMPNo)
{//电能表停走
uint32 dwTmp3,dwCI,dwDD;
short wInterval;
uint8 byFlag=0,byI;
TMeters_status *pStatus = pGetMetersStatus();
OOP_EVTCFG_310B_T tOAD310B0600;
uint8 wlen = 0;
uint8 data[256]={0},dwData[100];
TTime ttTime;
uint16 wTmp = 0,wValid=0;
OOP_EVENT_T Event698={0};
uint8 wCSDNum,wDataLen = 0;
OOP_EVT_OADS_T para={0};
TSA sa={0};

	if((uint16)(wMPNo-1) >= sizeof(pStatus->MeterFly)*8)//最多指定个数
		return;
	memset(&tOAD310B0600,0,sizeof(OOP_EVTCFG_310B_T));
	GetTime(&ttTime);
	dwTmp3 = (Time2Min(&ttTime)/1440*1440)*60;
	wTmp	= sizeof(data);
	if (!gdw698_read_record(0,wMPNo,dwTmp3,Time2Sec(&ttTime)+1,0,0x00100200, data, &wTmp))
		return;
	if(get_data_content(0x00100200,&data[0],&dwData[0],&wTmp))
	{
		wlen = 0;
		if(wTmp && (dwData[wlen] == dt_array) && (dwData[wlen+1]) && (dwData[wlen+2] == dt_double_long_unsigned) )
		{
			gdw698Buf_double_long_unsigned(&dwData[wlen+3],&dwDD,TD12);
 			wValid	= 1;
		}
	}
	else
		return;
	if(pStatus->dwOldTime[wMPNo-1] == 0)
	{
		if(wValid)
		{
			pStatus->dwOldCI[wMPNo-1]	= dwDD;
			pStatus->dwOldTime[wMPNo-1] = Time2Min(&ttTime);
		}
		return;
	}
	wInterval = (short)abs((Time2Min(&ttTime) - pStatus->dwOldTime[wMPNo-1]));
	wTmp	= sizeof(data);
	if(gdw698_read_record(0,wMPNo,dwTmp3,Time2Sec(&ttTime)+1, 0, 0x20010200, data, &wTmp))
	{
		uint32 dwPower = 0;
		if(get_data_content(0x20010200,&data[0],&dwData[0],&wTmp))
		{
			wlen = 0;
			if(wTmp && (dwData[wlen] == dt_array) && (dwData[wlen+1]) && (dwData[wlen+2] == dt_double_long) )
			{
				gdw698Buf_double_long(&data[wlen+3],(int32*)&dwPower,TD12);
			}
			_MeterStopCheck(wMPNo,pStatus->dwOldCI[wMPNo-1],dwDD,(long)dwPower,(uint16)wInterval);
		}
	}
	else if(GetUserType() == MAR_HEI_LONG_JIANG)
	{
		OOP_EVTCFG_310E_T tOAD310EPara={0};
		if(DB_Read_Normal(0,0x310E0600,&tOAD310EPara,sizeof(OOP_EVTCFG_310E_T)))
		{//WUY 临时使用过台体
			if(tOAD310EPara.nTID > 0)
			{
				_MeterStopCheck(wMPNo,pStatus->dwOldCI[wMPNo-1],dwDD, 200,(uint16)wInterval);
			}
		}
	}
	if(alm_IsEn(0x310B0900))
	{//示度下降
		DB_Read_Normal(0,0x310B0600,&tOAD310B0600,sizeof(OOP_EVTCFG_310B_T));
		if( tOAD310B0600.nTID )
		{
			dwCI = pStatus->dwOldCI[wMPNo-1];
			if(!MeterIsDwn(pStatus,wMPNo))
			{
				if(dwDD < dwCI)
				{
					SetMeterDwn(pStatus,wMPNo);
					pStatus->dwTimeCIDwn[wMPNo-1] = Time2Sec(&ttTime);
					byFlag	= BIT0;
				}
			}
			else if(dwCI < dwDD)
			{
				byFlag	= BIT1;
				ClrMeterDwn(pStatus,wMPNo);
				DATETIME_S_Time(&Event698.tmEnd,&ttTime,TD21);
			}
			if(byFlag)
			{//发生了事件
				TTime timeStart;
				if(!DB_Read_Normal(0,0x310B0300,&para,sizeof(OOP_EVT_OADS_T)))
				{
					OOP_EVT_OADS_T para2;
					uint16 dwI = 0;
					memset(&para2,0,sizeof(OOP_EVT_OADS_T));
					if(Event_Para_Read(0x310B0300,&para2))
					{
						para.nNum = min(para2.nNum,OOP_MAX_OADS);
						for(dwI=0;dwI<para.nNum;dwI++)
							para.oad[dwI] = para2.oad[dwI];
					}
				}
				wCSDNum	= (uint8)(para.nNum);
				Event698.data.cols.nNum = wCSDNum;
				for(byI=0;(byI<para.nNum)&&(byI<OOP_MAX_OADS);byI++)
				{
					Event698.data.cols.oad[byI].value = para.oad[byI].value;
				}
				//数据
				for(byI=0;(byI<para.nNum)&&(byI<OOP_MAX_OADS);byI++)
				{
					if(para.oad[byI].value == 0x00102201)
					{
						
						Event698.data.buf[wDataLen++] = dt_double_long_unsigned;
						wDataLen += (uint8)gdw698Buf_double_long_unsigned(&Event698.data.buf[wDataLen],&dwCI,TD21);
						Event698.data.idLen[byI] = 5;
					}
					else if(para.oad[byI].value == 0x00108201)
					{
						
						Event698.data.buf[wDataLen++] = dt_double_long_unsigned;
						wDataLen += (uint8)gdw698Buf_double_long_unsigned(&Event698.data.buf[wDataLen],&dwDD,TD21);
						Event698.data.idLen[byI] = 5;
					}
					else
					{
						Event698.data.buf[wDataLen++] = 0;
						Event698.data.idLen[byI] = 1;
					}
				}
				if(wMPNo)
				{
					GetMPAddr(wMPNo,&sa);
					memcpy(&Event698.source.add,&sa,sizeof(TSA));
				}
				Sec2Time(pStatus->dwTimeCIDwn[wMPNo-1],&timeStart);
				DATETIME_S_Time(&Event698.tmStart,&timeStart,TD21);
				Event698.data.len = wDataLen;
				WriteEvent(0,0x310B0200, &Event698);
			}
		}
	}
	
	if(wMPNo && wInterval)
	{
		_MeterFlyCheck(wMPNo,(uint16)wInterval,dwDD);
		pStatus->dwOldCI[wMPNo-1] = dwDD;
		pStatus->dwOldTime[wMPNo-1] = Time2Min(&ttTime);
	}
}

BOOL _meterTimeSlip(uint16 wMPNo,TTime *pTime,TTime *pMeterTime)
{//时钟偏差事件
TMeters_status *pStatus=pGetMetersStatus();
uint8 byStatus=0;
OOP_EVENT_T Event698={0};
uint8 byI,wDataLen = 0;
int lTime=0;
TSA sa={0};
DATETIME_S dateTime_s;

	if(wMPNo)
	{
		GetMPAddr(wMPNo,&sa);
		lTime = abs(TimeComp(pTime,pMeterTime));
		if(!MeterTimeIsOK2(pStatus,wMPNo))
		{
			if((lTime < 60) || (lTime>300))
			{
				ClrMeterTimeSlip(pStatus,wMPNo);
				if(alm_IsEn(0x31A00900))
				{
					byStatus = 2;
				}
			}
		}
		else if(alm_IsEn(0x31A00900))
		{
			if((lTime >60)&&(lTime<300))
			{
				SetMeterTimeSlip(pStatus,wMPNo);
				byStatus = 1;
			}
		}
		if(byStatus)
		{
			DATETIME_S_Time(&Event698.tmStart,pTime,TD21);
			if(byStatus == 2)
				DATETIME_S_Time(&Event698.tmEnd,pTime,TD21);
			Event698.data.cols.nNum = 2;
			for( byI=0; byI<2; byI++)
				Event698.data.cols.oad[byI].value = (uint32)(0x33130206+byI);
			//数据
			Event698.data.buf[wDataLen++] = dt_datetime_s;
			DATETIME_S_Time(&dateTime_s,pMeterTime,TD21);
			wDataLen	+= (uint8)gdw698buf_DATETIME_S(&Event698.data.buf[wDataLen],&dateTime_s,TD21);
			Event698.data.idLen[0] = 8;
			Event698.data.buf[wDataLen++] = dt_datetime_s;
			DATETIME_S_Time(&dateTime_s,pTime,TD21);
			wDataLen += (uint8)gdw698buf_DATETIME_S(&Event698.data.buf[wDataLen],&dateTime_s,TD21);
			Event698.data.idLen[1] = 8;
			Event698.data.len = wDataLen;
			memcpy(&Event698.source.add,&sa,sizeof(TSA));
			WriteEvent(0,0x31A00200, &Event698);
			return TRUE;
		}
	}
	return FALSE;
}

void _MeterTimeCheckDaemon(void)
{
TEventTask *pEventTask=(TEventTask *)os_GethApp();
TMeters_status *pStatus=pGetMetersStatus();
int bRc=0;
OOP_EVTCFG_3105_T tOAD3105Para={0};
uint8 data[256]={0},dwData[50];
uint16 wTmp = 0,wlen =0,wMPNo;
TTime tMeterTime;
int nTime = 0,i=0;
TTime tmptime;
DATETIME_S dateTime_s;

	GetTime(&tmptime);
	while(pEventTask->Oad_4000Ctrl.byRPtr != pEventTask->Oad_4000Ctrl.byWPtr)
	{
		wMPNo	= pEventTask->Oad_4000Ctrl.MPNo[pEventTask->Oad_4000Ctrl.byRPtr++];
		wTmp	= sizeof(data);
		if(!gdw698_read_record(0,wMPNo,(Time2Min(&tmptime)/1440*1440)*60,Time2Sec(&tmptime)+1, 0, 0x40000200, data, &wTmp))
			continue;
		if(get_data_content(0x40000200,&data[0],&dwData[0],&wTmp))
		{
			wlen = 0;
			if(wTmp && (dwData[wlen] == dt_datetime_s))
			{
				wlen += gdw698buf_DATETIME_S(&dwData[wlen+1],&dateTime_s,TD12);
 				DATETIME_S_Time(&dateTime_s,&tMeterTime,TD12);
			}
			else 
			    continue;
		}
		else
			continue;
		nTime = abs(TimeComp(&tmptime,&tMeterTime));
		DB_Read_Normal(0,0x31050600,&tOAD3105Para,sizeof(OOP_EVTCFG_3105_T));
		if(tOAD3105Para.nValue == 0)
			tOAD3105Para.nValue	= 5*60;
		if(!MeterTimeIsOK(pStatus,wMPNo))
		{//时间错误
			if(nTime < tOAD3105Para.nValue)
			{
				ClrMeterTimeErr(pStatus,wMPNo);
				if(alm_IsEn(0x31050900))
				{
					bRc	= 2;
				}
			}
		}
		else if(alm_IsEn(0x31050900))
		{
			if(nTime >= tOAD3105Para.nValue)
			{
				SetMeterTimeErr(pStatus,wMPNo);
				pStatus->dwTimeTimeErr[wMPNo-1] = Time2Sec(&tmptime);
				bRc	= 1;
			}
		}
		if(bRc)
		{
			OOP_EVENT_T Event698={0};
			uint8 wDataLen = 0;
			TTime tTime,timeStart;
			GetTime(&tTime);
			Sec2Time(pStatus->dwTimeTimeErr[wMPNo-1],&timeStart);
			DATETIME_S_Time(&Event698.tmStart,&timeStart,TD21);
			if(bRc == 2)
				DATETIME_S_Time(&Event698.tmEnd,&tTime,TD21);
			Event698.data.cols.nNum = 2;
			for(i=0;i<2;i++)
				Event698.data.cols.oad[i].value = (uint32)(0x33130206+i);
			//数据
			Event698.data.buf[wDataLen++] = dt_datetime_s;
			DATETIME_S_Time(&dateTime_s,&tMeterTime,TD21);
			wDataLen	+= (uint8)gdw698buf_DATETIME_S(&Event698.data.buf[wDataLen],&dateTime_s,TD21);
			Event698.data.idLen[0] = 8;
			Event698.data.buf[wDataLen++] = dt_datetime_s;
			DATETIME_S_Time(&dateTime_s,&tmptime,TD21);
			wDataLen	+= (uint8)gdw698buf_DATETIME_S(&Event698.data.buf[wDataLen],&dateTime_s,TD21);
			Event698.data.idLen[1] = 8;
			Event698.data.len = wDataLen;
			if(wMPNo)
			{
				TSA sa={0};
				GetMPAddr(wMPNo,&sa);
				memcpy(&Event698.source.add,&sa,sizeof(TSA));
			}
			WriteEvent(0,0x31050200, &Event698);
		}
		if(_meterTimeSlip(wMPNo,&tmptime,&tMeterTime) || bRc)
			break;//一次只生成一个
	}
}

void _UnknownMeterEventDaemon(void)
{
uint32 oadd = 0x31110200;
OOP_EVENT_T tEvent={0};
uint16 wDataLen = 0,wI,wMPNo;
DATETIME_S dTime;
TTime tTime;
OOP_SEARCHMET_RES_T seachMeter;
OOP_SEARCHPARAM_T seachPara;
TMetCfg_Base Cfg;
TEventTask *pEventTask=(TEventTask *)os_GethApp();
//是否新增电能表

	while(pEventTask->Oad_6002_2Ctrl.byRPtr != pEventTask->Oad_6002_2Ctrl.byWPtr)
	{
		if( !alm_IsEn(0x31110200) )
		{
			pEventTask->Oad_6002_2Ctrl.byRPtr = pEventTask->Oad_6002_2Ctrl.byWPtr;
			return;
		}
		DB_Read_Normal(0,0x60020800,&seachPara,sizeof(OOP_SEARCHPARAM_T));
		if (seachPara.touchEvent == 0)
		{
			pEventTask->Oad_6002_2Ctrl.byRPtr = pEventTask->Oad_6002_2Ctrl.byWPtr;
			return;
		}
		wMPNo	= pEventTask->Oad_6002_2Ctrl.MPNo[pEventTask->Oad_6002_2Ctrl.byRPtr++];
		if( !DB_Read_Normal(wMPNo,0x60020200,&seachMeter,sizeof(OOP_SEARCHMET_RES_T)) )
			continue;
		for (wI=1;wI<=MAX_MP_NUM;wI++)
		{
			if(!MP_IsValid(wI)) //测量点有效
				continue;
			if(!sys_GetMPCfg(wI,&Cfg))
				continue;
			if(memcmp(Cfg.meter_addr.addr,seachMeter.commAdd.addr,6) == 0)
			{
				break;
			}
		}
		if(wI<MAX_MP_NUM)
		{//非新增电能表，生成事件
			continue;
		}
		GetTime(&tTime);
		tEvent.nIndex = wMPNo;
		DATETIME_S_Time(&tEvent.tmStart,&tTime,TD21);
		DATETIME_S_Time(&tEvent.tmEnd,&tTime,TD21);
		//RCSD
		tEvent.data.cols.nNum = 1;
		tEvent.data.cols.oad[0].value = 0x33030206;
		//数据
		tEvent.data.buf[wDataLen++]   = dt_array;
		tEvent.data.buf[wDataLen++]   = 1;
		tEvent.data.buf[wDataLen++]   = dt_structure;
		tEvent.data.buf[wDataLen++]   = 7;
		tEvent.data.buf[wDataLen++]   = dt_TSA;
		wDataLen	+= gdw698buf_TSA(&tEvent.data.buf[wDataLen],&seachMeter.commAdd,TD21,TRUE);
		if(seachMeter.collAdd.len)
		{
			tEvent.data.buf[wDataLen++]   = dt_TSA;
			wDataLen	+= gdw698buf_TSA(&tEvent.data.buf[wDataLen],&seachMeter.collAdd,TD21,TRUE);
		}
		else
			tEvent.data.buf[wDataLen++]   = dt_null;
		tEvent.data.buf[wDataLen++]   = dt_enum;
		tEvent.data.buf[wDataLen++]   = seachMeter.proto;
		tEvent.data.buf[wDataLen++]   = dt_enum;
		tEvent.data.buf[wDataLen++]   = seachMeter.phase;
		tEvent.data.buf[wDataLen++]   = dt_unsigned;
		tEvent.data.buf[wDataLen++]   = seachMeter.quality;
		tEvent.data.buf[wDataLen++]   = dt_datetime_s;
		DATETIME_S_Time(&dTime,&tTime,TD21);
		wDataLen	+= gdw698buf_DATETIME_S(&tEvent.data.buf[wDataLen],&dTime,TD21);
		tEvent.data.buf[wDataLen++]   = 0;
		tEvent.data.idLen[0] = (uint8)wDataLen;
		tEvent.data.len	= (uint8)wDataLen;
		WriteEvent(0,oadd, &tEvent);
		break;//1秒只生成
	}
}

void _NoTranMeterEventDaemon(void)
{
uint32 oadd = 0x31120200;
OOP_EVENT_T tEvent={0};
uint16 wDataLen = 0,wMPNo;
DATETIME_S dTime;
TTime tTime;
uint8 byTmpBuf[]={0xFF,0xFF,0xFF,0xFF,0xFF,0xFF};
OOP_ACROSSAREA_RES_T acEareMeter;
TEventTask *pEventTask=(TEventTask *)os_GethApp();

	if(pEventTask->Oad_6002_5Ctrl.byRPtr != pEventTask->Oad_6002_5Ctrl.byWPtr)
	{
		if( !alm_IsEn(0x31120200) )
		{
			pEventTask->Oad_6002_5Ctrl.byRPtr = pEventTask->Oad_6002_5Ctrl.byWPtr;
			return;
		}
		GetTime(&tTime);
		wMPNo	= pEventTask->Oad_6002_5Ctrl.MPNo[pEventTask->Oad_6002_5Ctrl.byRPtr++];
		DB_Read_Normal(wMPNo, 0x60020500, &acEareMeter,sizeof(OOP_ACROSSAREA_RES_T));
		DATETIME_S_Time(&tEvent.tmStart,&tTime,TD21);
		DATETIME_S_Time(&tEvent.tmEnd,&tTime,TD21);
		tEvent.source.nValue = dt_null;
		tEvent.nIndex = wMPNo;
		//RCSD
		tEvent.data.cols.nNum = 1;
		tEvent.data.cols.oad[0].value = 0x33040206;

		//数据
		tEvent.data.buf[wDataLen++]   = dt_array;
		tEvent.data.buf[wDataLen++]   = 1;
		tEvent.data.buf[wDataLen++]   = dt_structure;
		tEvent.data.buf[wDataLen++]   = 3;
		tEvent.data.buf[wDataLen++]   = dt_TSA;

		wDataLen	+= gdw698buf_TSA(&tEvent.data.buf[wDataLen],&acEareMeter.commAdd,TD21,TRUE);
		if(acEareMeter.netAdd.len)
		{
			if(memcmp(acEareMeter.netAdd.addr,byTmpBuf,6) == 0)
			{
				tEvent.data.buf[wDataLen++]   = dt_TSA;
				tEvent.data.buf[wDataLen++]   = 0;
				tEvent.data.buf[wDataLen++]   = 0;
				tEvent.data.buf[wDataLen++]   = 0;
				tEvent.data.buf[wDataLen++]   = 0;
				tEvent.data.buf[wDataLen++]   = 0;
				tEvent.data.buf[wDataLen++]   = 0;
			}
			else
			{
				tEvent.data.buf[wDataLen++]   = dt_TSA;
				wDataLen	+= gdw698buf_TSA(&tEvent.data.buf[wDataLen],&acEareMeter.netAdd,TD21,TRUE);
			}
		}
		else
			tEvent.data.buf[wDataLen++]   = dt_null;
		tEvent.data.buf[wDataLen++]   = dt_datetime_s;
		DATETIME_S_Time(&dTime,&tTime,TD21);
		wDataLen	+= gdw698buf_DATETIME_S(&tEvent.data.buf[wDataLen],&dTime,TD21);
		tEvent.data.idLen[0] = (uint8)wDataLen;
		tEvent.data.len	= (uint8)wDataLen;
		WriteEvent(0,oadd, &tEvent);
	}
}

void _leaveNetMeterEventDaemon(void)
{//离网
uint32 oadd = 0x311F0200;
OOP_EVENT_T tEvent={0};
uint16 wDataLen = 0,wMPNo;
uint8 byI,byNum;
TTime tTime;
OOP_REFUSESLAVE_T refuseMeter;
TEventTask *pEventTask=(TEventTask *)os_GethApp();

	if(pEventTask->Oad_F2091500Ctrl.byRPtr != pEventTask->Oad_F2091500Ctrl.byWPtr)
	{
		if( !alm_IsEn(0x311F0200) )
		{
			pEventTask->Oad_F2091500Ctrl.byRPtr = pEventTask->Oad_F2091500Ctrl.byWPtr;
			return;
		}
		wMPNo	= pEventTask->Oad_F2091500Ctrl.MPNo[pEventTask->Oad_F2091500Ctrl.byRPtr++];
		DB_Read_Normal(wMPNo, 0xF2091500, &refuseMeter,sizeof(OOP_REFUSESLAVE_T));
		GetTime(&tTime);
		DATETIME_S_Time(&tEvent.tmStart,&tTime,TD21);
		DATETIME_S_Time(&tEvent.tmEnd,&tTime,TD21);
		tEvent.source.nValue = dt_null;
		//RCSD
		tEvent.data.cols.nNum = 1;
		tEvent.data.cols.oad[0].value = 0x332F0206;

		//数据
		tEvent.data.buf[wDataLen++]   = dt_array;
		byNum = (uint8)(refuseMeter.nNum);
		tEvent.data.buf[wDataLen++]   = byNum;
		for (byI=0;byI<byNum;byI++)
		{
			tEvent.data.buf[wDataLen++]   = dt_octet_str;
			tEvent.data.buf[wDataLen++]   = 6;
			tEvent.data.buf[wDataLen++]   = refuseMeter.sa[byI].nValue[0];
			tEvent.data.buf[wDataLen++]   = refuseMeter.sa[byI].nValue[1];
			tEvent.data.buf[wDataLen++]   = refuseMeter.sa[byI].nValue[2];
			tEvent.data.buf[wDataLen++]   = refuseMeter.sa[byI].nValue[3];
			tEvent.data.buf[wDataLen++]   = refuseMeter.sa[byI].nValue[4];
			tEvent.data.buf[wDataLen++]   = refuseMeter.sa[byI].nValue[5];
		}
		tEvent.data.idLen[0] = (uint8)wDataLen;
		tEvent.data.len	= (uint8)wDataLen;
		WriteEvent(0,oadd, &tEvent);
	}
}

void _p2pMeterTimeEventDaemon(void)
{
OOP_EVENT_T Event698={0};
uint16 wDataLen = 0,i=0,wMPNo;
uint32  oadd = 0x311B0200;
OOP_CHK_TIMEINFO_T timeInfo;
int16 nTime=0,maxErrTime;
TEventTask *pEventTask=(TEventTask *)os_GethApp();
TTime  time;

	while(pEventTask->Oad_FFA0Ctrl.byRPtr != pEventTask->Oad_FFA0Ctrl.byWPtr)
	{
		if(!alm_IsEn(oadd))
		{
			pEventTask->Oad_FFA0Ctrl.byRPtr = pEventTask->Oad_FFA0Ctrl.byWPtr;
			return;
		}
		GetTime(&time);
		wMPNo	= pEventTask->Oad_FFA0Ctrl.MPNo[pEventTask->Oad_FFA0Ctrl.byRPtr++];
		DB_Read_Normal(wMPNo, 0xFFA00100, &timeInfo,sizeof(OOP_CHK_TIMEINFO_T));
		DATETIME_S_Time(&Event698.tmStart,&time,TD21);
		Event698.source.add.len = 5;
		for (i=0;i<6;i++)
		{
		#if(VER_2022)
			Event698.source.add.addr[i] = timeInfo.addr.value[i];
		#else
			Event698.source.add.addr[i] = timeInfo.addr.value[5-i];
		#endif
		}
		//RCSD
		Event698.data.cols.nNum = 2;
		Event698.data.cols.oad[0].value = 0x330D0206;
		Event698.data.cols.oad[1].value = 0x330D0207;
		//数据
		Event698.data.buf[wDataLen++] = dt_datetime_s;
		wDataLen	+= gdw698buf_DATETIME_S(&Event698.data.buf[wDataLen],&timeInfo.beforechkTime,TD21);
		Event698.data.buf[wDataLen++] = dt_Integer;
		nTime = (int16)(timeInfo.errorTime);
		if (nTime > 128)//超出后按最大值回
			maxErrTime = 0x7F;
		else
			maxErrTime = (char)(nTime);
		Event698.data.buf[wDataLen++] = (uint8)maxErrTime;
		Event698.data.idLen[0] = 8;
		Event698.data.idLen[1] = 2;
		Event698.data.len = (uint8)wDataLen;
		WriteEvent(0,0x311B0200, &Event698);
		break;
		//.os_Sleep(1020);
	}
}

void _NodeIDChangeEventDaemon(void)
{
TAlmsCtrl *pAlmCtrl=gpAlmCtrl;
OOP_EVENT_1K_T Event698={0};
uint32 wDataLen = 0,wStrLen=0;
uint32  oadd = 0x30300200;//,dwNum=0;
OOP_CHILDNODE_T nodeINFO;
TTime  time;
TEventTask *pEventTask=(TEventTask *)os_GethApp();
uint16 wMPNo;

	GetTime(&time);
	while(pEventTask->Oad_F209Ctrl.byRPtr != pEventTask->Oad_F209Ctrl.byWPtr)
	{
		wMPNo	= pEventTask->Oad_F209Ctrl.MPNo[pEventTask->Oad_F209Ctrl.byRPtr++];
		if(wMPNo == 0)
			continue;
		if(!DB_Read_Normal(wMPNo, 0xF2090500,&nodeINFO,sizeof(OOP_CHILDNODE_T)))
			continue;
		wStrLen = min(nodeINFO.id.nNum,216);
		if(strlen((char*)pAlmCtrl->chipChangId[wMPNo-1]) == 0)
		{
			memcpy(&pAlmCtrl->chipChangId[wMPNo-1][0],nodeINFO.id.value,wStrLen);
			continue;
		}
		wStrLen = min(nodeINFO.id.nNum,216);
		if(wStrLen==0)
			continue;
		if( memcmp((char*)pAlmCtrl->chipChangId[wMPNo-1],(char*)nodeINFO.id.value,wStrLen) == 0 )
			continue;
		if( ( strstr((char*)nodeINFO.id.value,"mmfrs=3;midformat=2;mid=FFFFFFFFFFFFFFFFFFFFFF")!= NULL )
			!= ( strstr((char*)pAlmCtrl->chipChangId[wMPNo-1],"mmfrs=3;midformat=2;mid=FFFFFFFFFFFFFFFFFFFFFF")!= NULL ) )
		{
			if(strstr((char*)pAlmCtrl->chipChangId[wMPNo-1],"mmfrs=3;midformat=2;mid=FFFFFFFFFFFFFFFFFFFFFF"))
				memcpy(&pAlmCtrl->chipChangId[wMPNo-1][0],nodeINFO.id.value,wStrLen);
			continue;
		}

		if( ( strstr((char*)nodeINFO.id.value,"type=3;mfrs=FFFF;idformat=2;id=FFFFFFFFFFFFFFFFFFFF")!= NULL )
			!= ( strstr((char*)pAlmCtrl->chipChangId[wMPNo-1],"type=3;mfrs=FFFF;idformat=2;id=FFFFFFFFFFFFFFFFFFFF")!= NULL ) )
		{
			if( strstr((char*)pAlmCtrl->chipChangId[wMPNo-1],"type=3;mfrs=FFFF;idformat=2;id=FFFFFFFFFFFFFFFFFFFF") )
				memcpy(&pAlmCtrl->chipChangId[wMPNo-1][0],nodeINFO.id.value,wStrLen);
			continue;
		}

		if(!alm_IsEn(oadd))
		{
			memcpy(&pAlmCtrl->chipChangId[wMPNo-1][0],nodeINFO.id.value,wStrLen);
			continue;
		}
		DATETIME_S_Time(&Event698.tmStart,&time,TD21);
		DATETIME_S_Time(&Event698.tmEnd,&time,TD21);
		if(wMPNo==0)
			Event698.source.oad.value = 0xF2090201;
		else
			Event698.source.oad.value = 0xF2090500;
		//RCSD
		Event698.data.cols.nNum = 3;
		Event698.data.cols.oad[0].value = 0x33120206;
		Event698.data.cols.oad[1].value = 0x33120207;
		Event698.data.cols.oad[2].value = 0x33120208;
		//数据
		Event698.data.buf[wDataLen++] = dt_octet_str;
		Event698.data.buf[wDataLen++] = 6;
		#if VER_2022
			Event698.data.buf[wDataLen++] = nodeINFO.add.add[0];
			Event698.data.buf[wDataLen++] = nodeINFO.add.add[1];
			Event698.data.buf[wDataLen++] = nodeINFO.add.add[2];
			Event698.data.buf[wDataLen++] = nodeINFO.add.add[3];
			Event698.data.buf[wDataLen++] = nodeINFO.add.add[4];
			Event698.data.buf[wDataLen++] = nodeINFO.add.add[5];
		#else
			Event698.data.buf[wDataLen++] = nodeINFO.add.add[5];
			Event698.data.buf[wDataLen++] = nodeINFO.add.add[4];
			Event698.data.buf[wDataLen++] = nodeINFO.add.add[3];
			Event698.data.buf[wDataLen++] = nodeINFO.add.add[2];
			Event698.data.buf[wDataLen++] = nodeINFO.add.add[1];
			Event698.data.buf[wDataLen++] = nodeINFO.add.add[0];
		#endif
		Event698.data.buf[wDataLen++] = dt_visible_string;
		//.dwNum = nodeINFO.id.nNum;
		Event698.data.buf[wDataLen++] = 0x82;
		Event698.data.buf[wDataLen++] = 0;
		Event698.data.buf[wDataLen++] = wStrLen;
		//wDataLen += gdw698Buf_Num(&Event698.data.buf[wDataLen],&dwNum,TD21);
		memcpy(&Event698.data.buf[wDataLen],&pAlmCtrl->chipChangId[wMPNo-1][0],wStrLen);
		wDataLen += nodeINFO.id.nNum;

		Event698.data.buf[wDataLen++] = dt_visible_string;
		Event698.data.buf[wDataLen++] = 0x82;
		Event698.data.buf[wDataLen++] = 0;
		Event698.data.buf[wDataLen++] = wStrLen;
		//wDataLen += gdw698Buf_Num(&Event698.data.buf[wDataLen],&dwNum,TD21);
		memcpy(&Event698.data.buf[wDataLen],nodeINFO.id.value,wStrLen);
		wDataLen += nodeINFO.id.nNum;

		Event698.data.idLen[0] = 8;
		Event698.data.idLen[1] = (nodeINFO.id.nNum+4);
		Event698.data.idLen[2] = (nodeINFO.id.nNum+4);
		Event698.data.len = wDataLen;
		WriteEvent1K(0,oadd, &Event698);
		memcpy(&pAlmCtrl->chipChangId[wMPNo-1][0],nodeINFO.id.value,wStrLen);
		break;
	}
}

void _NodeIDChangeEventDaemon2(void)
{
TAlmsCtrl *pAlmCtrl = gpAlmCtrl;
OOP_EVENT_1K_T Event698={0};
uint32 wDataLen = 0;
uint32  oadd = 0x30300200;//,dwNum=0;
OOP_NODEVERSIONINFO_T nodeINFO;
TTime  time;
TEventTask *pEventTask=(TEventTask *)os_GethApp();
uint16 wMPNo;

	GetTime(&time);
	while(pEventTask->Oad_F2090CCtrl.byRPtr != pEventTask->Oad_F2090CCtrl.byWPtr)
	{
		wMPNo	= pEventTask->Oad_F2090CCtrl.MPNo[pEventTask->Oad_F2090CCtrl.byRPtr++];
		if(wMPNo==0 && DB_Read_Normal(0,0xF2090C00,&nodeINFO,sizeof(OOP_NODEVERSIONINFO_T)) )
		{
			if( alm_IsEn(oadd)/* && strlen(nodeINFO.ic.value)*/
            && nodeINFO.dtVer.year!=0 &&  strlen(pAlmCtrl->routeInfo.factory.value) )
			{
				if( memcmp(&pAlmCtrl->routeInfo,&nodeINFO,sizeof(OOP_NODEVERSIONINFO_T)) == 0 )
					continue;
				DATETIME_S_Time(&Event698.tmStart,&time,TD21);
				DATETIME_S_Time(&Event698.tmEnd,&time,TD21);
				Event698.source.oad.value = 0xF2090201;
				Event698.data.cols.nNum = 3;
				Event698.data.cols.oad[0].value = 0x33120206;
				Event698.data.cols.oad[1].value = 0x33120207;
				Event698.data.cols.oad[2].value = 0x33120208;
				//数据
				Event698.data.buf[wDataLen++] = dt_octet_str;
				Event698.data.buf[wDataLen++] = 6;
                Event698.data.buf[wDataLen++] = nodeINFO.addr.nValue[0];
                Event698.data.buf[wDataLen++] = nodeINFO.addr.nValue[1];
                Event698.data.buf[wDataLen++] = nodeINFO.addr.nValue[2];
                Event698.data.buf[wDataLen++] = nodeINFO.addr.nValue[3];
                Event698.data.buf[wDataLen++] = nodeINFO.addr.nValue[4];
                Event698.data.buf[wDataLen++] = nodeINFO.addr.nValue[5];

				if(GetUserType() == MAR_AN_HUI) //gVars.byUserType==MAR_AN_HUI)
				{
					Event698.data.buf[wDataLen++] = dt_visible_string;
					Event698.data.buf[wDataLen++] = 11;
					memcpy(&Event698.data.buf[wDataLen],&pAlmCtrl->routeInfo.factory.value,2); //厂商代码 visible-string(SIZE(2))，
					wDataLen += 2;
					memcpy(&Event698.data.buf[wDataLen],&pAlmCtrl->routeInfo.ic.value,2); //芯片代码 visible-string(SIZE(2))，
					wDataLen += 2;
					memcpy(&Event698.data.buf[wDataLen],&pAlmCtrl->routeInfo.dtVer,5); //版本日期 Date octet-string（SIZE（5））
					wDataLen += 5;
					memcpy(&Event698.data.buf[wDataLen],&pAlmCtrl->routeInfo.wVer,2); //软件版本 visible-string(SIZE(2))，
					wDataLen += 2;
					Event698.data.buf[wDataLen++] = dt_visible_string;
					Event698.data.buf[wDataLen++] = 11;
					memcpy(&Event698.data.buf[wDataLen],&nodeINFO.factory.value,2); //厂商代码 visible-string(SIZE(2))，
					wDataLen += 2;
					memcpy(&Event698.data.buf[wDataLen],&nodeINFO.ic.value,2); //芯片代码 visible-string(SIZE(2))，
					wDataLen += 2;
					memcpy(&Event698.data.buf[wDataLen],&nodeINFO.dtVer,5); //版本日期 Date octet-string（SIZE（5））
					wDataLen += 5;
					memcpy(&Event698.data.buf[wDataLen],&nodeINFO.wVer,2); //软件版本 visible-string(SIZE(2))，
					wDataLen += 2;
					Event698.data.idLen[0] = 8;
					Event698.data.idLen[1] = 13;
					Event698.data.idLen[2] = 13;
				}
				Event698.data.len = wDataLen;
				WriteEvent1K(0,oadd, &Event698);
			}
			if(strlen(nodeINFO.factory.value) && nodeINFO.dtVer.year!=0 )
                memcpy(&gpAlmCtrl->routeInfo,&nodeINFO,sizeof(OOP_NODEVERSIONINFO_T));
		}
	}
}

void clearLcMonitorEvent(void)
{
uint16 wNo = 0;
TAlmsCtrl *pAlmCtrl=gpAlmCtrl;

	memset(&pAlmCtrl->lastLCStatus,0,sizeof(OOP_LOOPSTAT_T));
	memset(&pAlmCtrl->oldRunState,0,sizeof(OOP_TARUNMODE_T));
	for (wNo=0;wNo<min(MAX_MP_NUM,4096);wNo++)
		memset(&pAlmCtrl->chipChangId[wNo][0],0,218);
}

void eventDaemon(uint32 dwTimeID)
{
TEventTask *pEventTask=(TEventTask *)os_GethApp();
uint16 i,j,oi;
TAlmsCtrl *pAlmCtrl=gpAlmCtrl;
TDBFreshInfo oadInfo;
uint8 byNo,byClass,byFlag;
uint32 dwOAD,dwOAD2;
//.BOOL bFresh=TRUE;

	if(NULL == pAlmCtrl)
		return;
	//oad 刷新中找FF100A00,FF100B00
	if(pAlmCtrl->usrNo >= 0)
	{
		for(i=0;i<1024;i++)
		{
			if(!dbCenter_get_FreshInfo(pAlmCtrl->usrNo,&oadInfo))
				break;
			if((oadInfo.oad == 0xFF100A00)||(oadInfo.oad == 0xFF100B00))
			{
				SM_P(MPV_EVENTPTR);
				pEventTask->recInfo.devNo	= oadInfo.devNo;
				pEventTask->recInfo.mainOad	= oadInfo.oad;
				pEventTask->recInfo.oad		= 0;
				_addEventPoint();
				SM_V(MPV_EVENTPTR);
			}
			else
			{
				switch(oadInfo.oad)
				{
				case 0x00100200: _MeterErrCheck(oadInfo.devNo);	break;
				case 0x40000200:
					//._MeterTimeCheck(oadInfo.devNo);
					pEventTask->Oad_4000Ctrl.MPNo[pEventTask->Oad_4000Ctrl.byWPtr]	= oadInfo.devNo;
					pEventTask->Oad_4000Ctrl.byWPtr++;
					break;
				case 0x60020200: //搜表
					//._UnknownMeterEvent(oadInfo.devNo);
					pEventTask->Oad_6002_2Ctrl.MPNo[pEventTask->Oad_6002_2Ctrl.byWPtr]	= oadInfo.devNo;
					pEventTask->Oad_6002_2Ctrl.byWPtr++;
					break;
				case 0xF2090500:
					//._NodeIDChangeEvent(oadInfo.devNo);
					pEventTask->Oad_F209Ctrl.MPNo[pEventTask->Oad_F209Ctrl.byWPtr]	= oadInfo.devNo;
					pEventTask->Oad_F209Ctrl.byWPtr++;
					break;
				case 0xFFA00100: //单地址校时
					//._p2pMeterTimeEvent(oadInfo.devNo);
					pEventTask->Oad_FFA0Ctrl.MPNo[pEventTask->Oad_FFA0Ctrl.byWPtr]	= oadInfo.devNo;
					pEventTask->Oad_FFA0Ctrl.byWPtr++;
					break;
				case 0x60020500: //垮台区
					//._NoTranMeterEvent(oadInfo.devNo);
					pEventTask->Oad_6002_5Ctrl.MPNo[pEventTask->Oad_6002_5Ctrl.byWPtr]		= oadInfo.devNo;
					pEventTask->Oad_6002_5Ctrl.byWPtr++;
					break;
				case 0xF2091500: //离网
					//._leaveNetMeterEvent(oadInfo.devNo);
					pEventTask->Oad_F2091500Ctrl.MPNo[pEventTask->Oad_F2091500Ctrl.byWPtr]	= oadInfo.devNo;
					pEventTask->Oad_F2091500Ctrl.byWPtr++;
					break;
				case 0xF2090C00:
					//._NodeIDChangeEvent2(oadInfo.devNo); //安徽
					pEventTask->Oad_F2090CCtrl.MPNo[pEventTask->Oad_F2090CCtrl.byWPtr]	= oadInfo.devNo;
					pEventTask->Oad_F2090CCtrl.byWPtr++;
					break;
				default://更新事件投入标识
					oi	= HIWORD(oadInfo.oad);
					if(OI_EventNo(&oi,&byNo,TD12))
					{
						if( oi2class(oi,&byClass) )
						{
							if(byClass == 7)
								dwOAD	= MDW2(oi,0x0900);
							else
								dwOAD	= MDW2(oi,0x0C00);
							dwOAD2	= MDW2(oi,0x0800);
							if(dwOAD == oadInfo.oad)
							{
								if(!DB_Read_Normal(0, dwOAD, &byFlag,1))
									byFlag	= 0;
								if(byFlag)
									pAlmCtrl->eventEnFlag[byNo>>3]	|= (1<<(byNo&0x07));
								else
									pAlmCtrl->eventEnFlag[byNo>>3]	&= ~(1<<(byNo&0x07));
							}
							else if(dwOAD2 == oadInfo.oad)
							{//事件上报标识
								if(!DB_Read_Normal(0, dwOAD2, &byFlag,1))
									byFlag	= 0;
								if(byFlag)
									pAlmCtrl->eventEnUpFlag[byNo>>3]	|= (1<<(byNo&0x07));
								else
									pAlmCtrl->eventEnUpFlag[byNo>>3]	&= ~(1<<(byNo&0x07));
							}
						}
					}
					break;
				}
			}
			//.bFresh = FALSE;
		}
	}
	//事件生成监控
	_MeterTimeCheckDaemon();
	//未知电表事件
	_UnknownMeterEventDaemon()	;

	_NodeIDChangeEventDaemon();

	_p2pMeterTimeEventDaemon();

	_NoTranMeterEventDaemon();

	_leaveNetMeterEventDaemon();

	if(GetUserType() == MAR_AN_HUI)
		_NodeIDChangeEventDaemon2();
	//处理记录数据更新产生事件
	//.if(bFresh)
	{
		for(j=0;j<MAX_TMP_EVENT_NUM;j++)
		{
			if(pAlmCtrl->tmpEvent[j].validFlag)
			{//已开始
				if((uint32)(GetMSecs()-pAlmCtrl->tmpEvent[j].dwFreshTime) >= 1200)
				{
					SM_P(MPV_EVENTPTR);
					memcpy(&pAlmCtrl->meterEvent[pAlmCtrl->wPtr%MAX_RAM_EVENT_NUM],&pAlmCtrl->tmpEvent[j],sizeof(TMeterEvent));
					pAlmCtrl->wPtr++;
					pAlmCtrl->tmpEvent[j].validFlag	= 0;
					SM_V(MPV_EVENTPTR);
				}
			}
		}
	}
}

static void _EventNotic(uint8 *pBuf,uint32 dwDevNo,uint32 dwLen)
{//事件通知格式
uint16 i,offset=0,wNo=(uint16)dwDevNo;
uint32 oad,mainOad=MDW(pBuf[offset+1],pBuf[offset+2],pBuf[offset+3],pBuf[offset+4]);

	if( (mainOad&0xFFFFFF00)==0x601B0200 )
	{
		oad = MDW(pBuf[9],pBuf[10],pBuf[11],pBuf[12]);
		if(oadIsInTransSch(wNo,mainOad))
		{
			SM_P(MPV_EVENTPTR);
			s_EventApp->recInfo.devNo	= wNo;
			s_EventApp->recInfo.mainOad	= mainOad;
			s_EventApp->recInfo.oad	= oad;
			_addEventPoint();
			SM_V(MPV_EVENTPTR);
		}
	}
	else if((mainOad == 0xFF100A00)||(mainOad == 0xFF100B00))
	{
		SM_P(MPV_EVENTPTR);
		s_EventApp->recInfo.devNo	= wNo;
		s_EventApp->recInfo.mainOad	= mainOad;
		_addEventPoint();
		SM_V(MPV_EVENTPTR);
	}
	else
	{
		for (i=0;i<pBuf[offset+5];i++)
		{
			oad = MDW(pBuf[offset+6+4*i],pBuf[offset+7+4*i],pBuf[offset+8+4*i],pBuf[offset+9+4*i]);
			if(oad && (uint32)(offset+9+4*i)<dwLen)
			{	
				if((wNo && (wNo != 0xFFFF) && ((HHBYTE(mainOad)&0x30)==0x30) && oadIsInEventSch(wNo,mainOad))
					||((wNo==0xeeee) && (mainOad==0x30110200)))
				{	
					
					SM_P(MPV_EVENTPTR);
					s_EventApp->recInfo.devNo	= wNo;
					s_EventApp->recInfo.mainOad	= mainOad;

					s_EventApp->recInfo.oad = oad;
					_addEventPoint();
					SM_V(MPV_EVENTPTR);
				}
			}
		}
		if(( ((mainOad&0xFF000200)==0x31000200) || ((mainOad&0xFF000200)==0x32000200) || (mainOad==0x30300200) || (mainOad==0x35000200)
			|| (mainOad == 0x36000200) || (mainOad == 0x36010200) || (mainOad == 0x36020200) || (mainOad == 0x3E630200) || (mainOad == 0x3E640200))
			&&(wNo == 0))
		{
			SM_P(MPV_EVENTPTR);
			s_EventApp->recInfo.devNo	= wNo;
			s_EventApp->recInfo.mainOad	= mainOad;
			s_EventApp->recInfo.oad		= oad;
			_addEventPoint();
			SM_V(MPV_EVENTPTR);
		}
	}
}

///////////////////////////////////////////////////////////////
//	函 数 名 : alm_Init
//	函数功能 :
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2020年6月20日
//	返 回 值 : void
//	参数说明 : void
///////////////////////////////////////////////////////////////
void alm_Init(void)
{//告警数据初始化
TAlmsCtrl *pAlmCtrl;
int i;

	if(NULL == gpAlmCtrl)
	{
		pAlmCtrl	= MemAlloc(sizeof(TAlmsCtrl));
		gpAlmCtrl	= pAlmCtrl;
	}
	else
	{
		pAlmCtrl	= gpAlmCtrl;
	}
	for(i=0;i<MAX_EVENT_USERS;i++)
	{
		pAlmCtrl->user_flag[i] = 0;
	}
	DB_Read_Normal(0,0xF2090C00,&pAlmCtrl->routeInfo,sizeof(OOP_NODEVERSIONINFO_T));
}

static BOOL _EventInit(HPARA hArg)
{
TEventTask *pEventTask=(TEventTask *)os_GethApp();
TAlmsCtrl *pAlmCtrl=gpAlmCtrl;
uint8 byClass = 0,byNo,byFlag;
uint16 oi;
uint32 dwOAD;
	//初始化事件投入标识
	for(byNo=0;byNo<200;byNo++)
	{
		if(OI_EventNo(&oi,&byNo,TD21))
		{
			if( oi2class(oi,&byClass) )
			{
				if(byClass == 7)
					dwOAD	= MDW2(oi,0x0900);
				else
					dwOAD	= MDW2(oi,0x0C00);
				if(!DB_Read_Normal(0, dwOAD, &byFlag,1))
					byFlag	= 0;
				if(byFlag)
					pAlmCtrl->eventEnFlag[byNo>>3]	|= (1<<(byNo&0x07));
				else
					pAlmCtrl->eventEnFlag[byNo>>3]	&= ~(1<<(byNo&0x07));
				dwOAD	= MDW2(oi,0x0800);
				if(!DB_Read_Normal(0, dwOAD, &byFlag,1))
					byFlag	= 0;
				if(byFlag)
					pAlmCtrl->eventEnUpFlag[byNo>>3]	|= (1<<(byNo&0x07));
				else
					pAlmCtrl->eventEnUpFlag[byNo>>3]	&= ~(1<<(byNo&0x07));
			}
		}
	}
	//数据库记录数据更新接口函数
	pAlmCtrl->usrNo	= acquire_DBFresh_user(0x12345678);
	s_EventApp = pEventTask;
	dbCenter_set_RecFreshCtrl((FV_HDD)_EventNotic);
	os_OnCommand(MCMD_ONTIMEOUT,(HPARA)eventDaemon);
	os_SetTimer(TIMEER_FIRST_1S,1020);
	return TRUE;
}

void TK_EventDaemon(void)
{
	StdTaskEntry(_EventInit,0, sizeof(TEventTask));
}
