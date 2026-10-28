///////////////////////////////////////////////////////////////
//	文 件 名 : sysaihis.c
//	文件功能 : 系统数据接口
//	作    者 : jjy
//	创建时间 : 2007年11月15日
//	项目名称 : Apps
//	操作系统 : Linux
//	备    注 :
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "csgFunc.h"

//刷新停电信息
static void _fresh_tdInfo(uint8 byType,uint32 dwTime)
{
	TSysData *p = pGetSysData();
	uint8 buf[10]={0};
//	uint8 addr[6] = {0};
	uint8 len;
	uint32 value;
	
	if (byType == 0)													
	{//日
		len = 0;
		buf[len++] = dt_octet_str;
		buf[len++] = 3;
		
		//停电总次数
		value = DWBin2Bcd(p->DData.Sta[7]);
		buf[len++] = LLBYTE(value);
		buf[len++] = LHBYTE(value);
		buf[len++] = HLBYTE(value);
		db_WriteRecordData(0, 0xE1008030, dwTime, buf, len);
		
		//停电总时间
		len = 0;
		buf[len++] = dt_octet_str;
		buf[len++] = 3;
		value = DWBin2Bcd(p->DData.Sta[6]);
		buf[len++] = LLBYTE(value);
		buf[len++] = LHBYTE(value);
		buf[len++] = HLBYTE(value);
		db_WriteRecordData(0, 0xE1008031, dwTime, buf, len);
//		app_Trace("td write day count %d time %d",p->DData.Sta[7],p->DData.Sta[6]);
	}
	else if (byType == 1)
	{//月
		len = 0;
		buf[len++] = dt_octet_str;
		buf[len++] = 3;
		
		//停电总次数
		value = DWBin2Bcd(p->MData.Sta[7]);
		buf[len++] = LLBYTE(value);
		buf[len++] = LHBYTE(value);
		buf[len++] = HLBYTE(value);
		db_WriteRecordData(0, 0xE100C030, dwTime, buf, len);
		
		//停电总时间
		len = 0;
		buf[len++] = dt_octet_str;
		buf[len++] = 3;
		value = DWBin2Bcd(p->MData.Sta[6]);
		buf[len++] = LLBYTE(value);
		buf[len++] = LHBYTE(value);
		buf[len++] = HLBYTE(value);
		db_WriteRecordData(0, 0xE100C031, dwTime, buf, len);
//		app_Trace("td write mon count %d time %d",p->DData.Sta[7],p->DData.Sta[6]);
	}
}

//刷新通信流量
static void _fresh_commtraffic(uint8 byType,uint32 dwTime)
{
	TSysData *p = pGetSysData();
	uint8 buf[10]={0};
	//	uint8 addr[6] = {0};
	uint8 len;
	uint32 value;
	
	if (byType == 0)													
	{//日
		len = 0;
		buf[len++] = dt_octet_str;
		buf[len++] = 2;
		
		//日冻结通信流量
		value = DWBin2Bcd(p->DData.Sta[8]);
		buf[len++] = LLBYTE(value);
		buf[len++] = LHBYTE(value);
		db_WriteRecordData(0, 0xE1800012, dwTime, buf, len);
	}
	else if (byType == 1)
	{//月
		len = 0;
		buf[len++] = dt_octet_str;
		buf[len++] = 3;
		
		//月冻结通信流量
		value = DWBin2Bcd(p->MData.Sta[8]);
		buf[len++] = LLBYTE(value);
		buf[len++] = LHBYTE(value);
		buf[len++] = HLBYTE(value);
		db_WriteRecordData(0, 0xE1800014, dwTime, buf, len);
	}
}

//刷新表内温度信息
static void _fresh_cputempInfo(uint32 dwTime)
{
	uint8 buf[10]={0};
	uint8 len;
	uint16 tem;
	uint32 dwtmp;
	
	len = 0;
	buf[len++] = dt_octet_str;
	buf[len++] = 2;
	tem = (uint16)get_cpu_temp();
	dwtmp = DWBin2Bcd((uint32)tem);
	buf[len++] = LLBYTE(dwtmp);
	buf[len++] = LHBYTE(dwtmp);
	db_WriteRecordData(0, 0x02800007, dwTime, buf, len);
}

void _sysSaveMAI2(uint32 dwTimeNow)
{
TSysData *p=pGetSysData();
TSysMData *pHMData=(TSysMData*)pHisBuf->Buf;
uint32 dwTime;
char iszName[80]={0};
TFileWrite FW;
TTime Time;

    GetFileFullName(FILE_MON_SYSDATA,iszName);
	Min2Time(dwTimeNow,&Time);
	Time.Mon --;
	if(Time.Mon == 0)
	{
		Time.Mon	= 12;
		Time.wYear--;
	}
	dwTime	= MDW((uint8)(Time.wYear%100),Time.Mon,0,0);
	if(dwTime == p->dwLastMSTM)
		return;
	{//月先不补
		TTime tTime;

		Min2Time(dwTimeNow,&tTime);
		tTime.Day = 1;
		tTime.Hour = 0;
		tTime.Min = 0;
		tTime.Sec = 0;
		_fresh_tdInfo(1,Time2Min(&tTime));
		_fresh_commtraffic(1,Time2Min(&tTime));
	}
	os_SEM_P(_PV_Hisbuf);
	memcpy(pHMData,&p->MData,sizeof(TSysMData));
	pHMData->dwTime	= dwTime;
	FW.iszName	= iszName;
	FW.ipvBuf	= pHMData;
	FW.idwBufLen= sizeof(TSysMData);
	FW.idwOffset= (uint32)((Time.Mon-1)*sizeof(TSysMData));
	FileWrite(&FW);
	pHisBuf->DataType	= 0xFF;
	pHisBuf->byDevNo	= 0xFF;
	pHisBuf->byDevType	= 0xFF;
	p->dwLastMSTM = dwTime;
	os_SEM_V(_PV_Hisbuf);
	//清除一些统计数据
	memset(&p->MData,0,sizeof(TSysMData));
}

static void _sysSaveDAI2(uint32 dwTimeNow)
{
TSysData *p=pGetSysData();
uint32 dwBlockLen=sizeof(TSysDData);
uint32 dwOffset;
TSysDData *pHDData=(TSysDData*)pHisBuf->Buf;
uint32 dwTime,dwTime2,dwTmp;
char iszName[80]={0};
TFileWrite FW;

    GetFileFullName(FILE_DAY_SYSDATA,iszName);
	dwTime	= (dwTimeNow/1440)*1440;
	if(p->dwLastDSTM > dwTime)			//时间向前修正了,将当前值保存一下
		p->dwLastDSTM = dwTime - 1440;
	dwTmp = (dwTime - p->dwLastDSTM);
	if(dwTmp < 1440)
		return;
	if((dwTmp > 1440) && (dwTmp/1440 < DAYS_SAVE))
	{//跳过时间超过1天
		dwTime2	= p->dwLastDSTM+1440;
		_fresh_tdInfo(0,dwTime2);
		_fresh_commtraffic(0,dwTime2);//通信流量
		dwOffset = ((dwTime2/1440)%DAYS_SAVE)*dwBlockLen;
		os_SEM_P(_PV_Hisbuf);
		memcpy(pHDData,&p->DData,sizeof(TSysDData));
		pHDData->dwTime	= dwTime2;

		FW.iszName	= iszName;
		FW.ipvBuf	= pHDData;
		FW.idwBufLen= dwBlockLen;
		FW.idwOffset= dwOffset;
		FileWrite(&FW);
		os_SEM_V(_PV_Hisbuf);
	}
	else
	{
		_fresh_tdInfo(0,dwTime);
		_fresh_commtraffic(0,dwTime);//通信流量
		dwOffset = ((dwTime/1440)%DAYS_SAVE)*dwBlockLen;
		os_SEM_P(_PV_Hisbuf);
		memcpy(pHDData,&p->DData,sizeof(TSysDData));
		pHDData->dwTime	= dwTime;

		FW.iszName	= iszName;
		FW.ipvBuf	= pHDData;
		FW.idwBufLen= dwBlockLen;
		FW.idwOffset= dwOffset;
		FileWrite(&FW);
		pHisBuf->DataType	= 0xFF;
		pHisBuf->byDevNo	= 0xFF;
		pHisBuf->byDevType	= 0xFF;
		os_SEM_V(_PV_Hisbuf);
	}
	p->dwLastDSTM	= dwTime;
	//清除日统计数据
	memset(&p->DData,0,sizeof(TSysDData));
	_sysSaveMAI2(dwTime);
	p->byAlmStatus &= ~BIT1;			//电池欠压一天上报一次
	p->byAlmStatus &= ~BIT0;            //流量越限一天上报一次
}


static void _sysSaveMinAI(uint32 dwTimeNow)
{
	TSysData *p=pGetSysData();
	uint32 dwTime,dwTmp;

	dwTime	= (dwTimeNow/15)*15;
	if(p->dwLastMinSTM > dwTime)
		p->dwLastMinSTM = dwTime - 15;
	dwTmp = (dwTime - p->dwLastMinSTM);
	if(dwTmp < 15)
		return;
	_fresh_cputempInfo(dwTime);	
	p->dwLastMinSTM	= dwTime;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : sys_SaveAI
//	函数功能 : 数据存贮接口
//	处理过程 :
//	备    注 :
//	作    者 : jiangjy
//	时    间 : 2015年4月7日
//	返 回 值 : void
//	参数说明 : uint32 dwTimeNow
///////////////////////////////////////////////////////////////
void sys_SaveAI(uint32 dwTimeNow)
{
TSysData *p=pGetSysData();
TTime Time;
	//存贮时间有效性检查
	if (p->dwLastMinSTM == 0)
	{
		p->dwLastMinSTM	= (dwTimeNow/15)*15;
	}
	if(p->dwLastDSTM == 0)
	{
		p->dwLastDSTM	= (dwTimeNow/1440)*1440;
	}
	if(p->dwLastMSTM == 0)
	{
		Min2Time(dwTimeNow,&Time);
		Time.Mon--;
		if(Time.Mon == 0)
		{
			Time.Mon	= 12;
			Time.wYear--;
		}
		p->dwLastMSTM	= MDW((uint8)(Time.wYear%100),Time.Mon,0,0);
	}
	//存贮日冻结数据
	_sysSaveDAI2(dwTimeNow);
	//15分钟冻结数据
	_sysSaveMinAI(dwTimeNow);
}

/**************************************************************
 *	函 数 名 : sys_ReadHisDStaMM
 *	函数功能 : 日冻结数据
 *	处理过程 :
 *	备    注 :
 *	作    者 : jjy
 *	时    间 : 2007年12月11日
 *	返 回 值 : BOOL
 *	参数说明 : TTime *pTime,
//				uint32 dwNo,
//0供电时间，1复位次数，2月电控跳闸次数
//3购电控跳闸次数，4--功控跳闸次数，5遥控跳闸次数
//6停电时间、7停电次数,8日流量统计,9登录次数，10掉线次数
//				uint32 *pData
**************************************************************/
BOOL sys_ReadHisDStaMM(uint8 byType,TTime *pTime,uint32 dwNo,uint8 *pData)
{
uint32 dwTime=(Time2Min(pTime)/1440)*1440;
uint32 dwBlockLen=sizeof(TSysDData);
uint32 dwOffset=((dwTime/1440)%DAYS_SAVE)*dwBlockLen;
TSysData *p=pGetSysData();
TSysDData *pHDData=(TSysDData*)pHisBuf->Buf;
TFileRead FR;
char iszName[80]={0};
BOOL bExist=FALSE;
uint32 dwRc;

    GetFileFullName(FILE_DAY_SYSDATA,iszName);
	if(p->dwLastDSTM < dwTime)
		return FALSE;
	os_SEM_P(_PV_Hisbuf);
	if((pHisBuf->DataType==MTP_DAISTA) && (pHisBuf->byDevType==MT_SYS))
	{
		if(pHDData->dwTime == dwTime)
			bExist	= TRUE;
	}
	if(!bExist)
	{
		FR.iszName	= iszName;
		FR.ipvBuf	= pHDData;
		FR.idwBufLen= dwBlockLen;
		FR.idwOffset= dwOffset;
		dwRc		= FileRead(&FR);
		if(dwRc || (pHDData->dwTime != dwTime))
		{
			pHisBuf->DataType	= 0xFF;
			pHisBuf->byDevNo	= 0xFF;
			pHisBuf->byDevType	= 0xFF;
			os_SEM_V(_PV_Hisbuf);
			return FALSE;
		}
		pHisBuf->DataType	= MTP_DAISTA;
		pHisBuf->byDevNo	= 0xFF;
		pHisBuf->byDevType	= MT_SYS;
	}
	switch(byType)
	{
	case MTP_STA:
		memcpy(pData,&pHDData->Sta[dwNo],4);
		break;
	case MTP_MM:
		memcpy(pData,&pHDData->MM[dwNo],sizeof(TMM2));
		break;
	case MTP_PF_ZONE:
		memcpy(pData,&pHDData->PowerFactor[dwNo][0],10*sizeof(uint32));
		break;
	default:
		break;
	}
	os_SEM_V(_PV_Hisbuf);
	return TRUE;
}

/**************************************************************
 *	函 数 名 : sys_ReadMStaMM
 *	函数功能 : 读月数据
 *	处理过程 :
 *	备    注 : 处理取日冻结时间是上一天还是当前
 *	作    者 : 张东
 *	时    间 : 2016年1月25日
 *	返 回 值 : BOOL
 *	参数说明 : TTime *pTime,
//				uint32 dwNo,
//				uint32 *pData
**************************************************************/
BOOL sys_ReadDStaMM(uint8 byType,TTime *pTime,uint32 dwNo,uint8 *pData)
{
uint32 dwTime;
TTime Time;

	dwTime = Time2Min(pTime);
	Min2Time(dwTime,&Time);
	return sys_ReadHisDStaMM(byType,&Time,dwNo,pData);
}
/**************************************************************
 *	函 数 名 : sys_ReadHisMStaMM
 *	函数功能 : 读月数据
 *	处理过程 :
 *	备    注 :
 *	作    者 : jjy
 *	时    间 : 2007年12月11日
 *	返 回 值 : BOOL
 *	参数说明 : TTime *pTime,
//				uint32 dwNo,
//0供电时间，1复位次数，2月电控跳闸次数
//3购电控跳闸次数，4--功控跳闸次数，5遥控跳闸次数
//6停电时间、7停电次数,8日流量统计,9登录次数，10掉线次数
//				uint32 *pData
**************************************************************/
BOOL sys_ReadHisMStaMM(uint8 byType,TTime *pTime,uint32 dwNo,uint8 *pData)
{
uint32 dwTime;
uint32 dwBlockLen=sizeof(TSysMData);
TSysData *p=pGetSysData();
TSysMData *pHMData=(TSysMData*)pHisBuf->Buf;
TFileRead FR;
char iszName[80]={0};
BOOL bExist=FALSE;
uint32 dwRc;

    GetFileFullName(FILE_MON_SYSDATA,iszName);
	dwTime		= MDW((uint8)(pTime->wYear%100),pTime->Mon,0,0);
	if(p->dwLastMSTM < dwTime)
		return FALSE;
	os_SEM_P(_PV_Hisbuf);
	if((pHisBuf->DataType==MTP_MAISTA) && (pHisBuf->byDevType==MT_SYS))
	{
		if(pHMData->dwTime == dwTime)
			bExist	= TRUE;
	}
	if(!bExist)
	{
		FR.iszName	= iszName;
		FR.ipvBuf	= pHMData;
		FR.idwBufLen= dwBlockLen;
		FR.idwOffset= (uint32)((pTime->Mon-1)*dwBlockLen);
		dwRc = FileRead(&FR);
		if(dwRc || (pHMData->dwTime != dwTime))
		{
			pHisBuf->DataType	= 0xFF;
			pHisBuf->byDevNo	= 0xFF;
			pHisBuf->byDevType	= 0xFF;
			os_SEM_V(_PV_Hisbuf);
			return FALSE;
		}
		pHisBuf->DataType	= MTP_MAISTA;
		pHisBuf->byDevNo	= 0xFF;
		pHisBuf->byDevType	= MT_SYS;
	}
	switch(byType)
	{
	case MTP_STA:
		memcpy(pData,&pHMData->Sta[dwNo],4);
		break;
	case MTP_MM:
		memcpy(pData,&pHMData->MM[dwNo],sizeof(TMM2));
		break;
	case MTP_PF_ZONE:
		memcpy(pData,&pHMData->PowerFactor[dwNo],10*sizeof(uint32));
		break;
	default:
		break;
	}
	os_SEM_V(_PV_Hisbuf);
	return TRUE;
}

/**************************************************************
 *	函 数 名 : sys_ReadMStaMM
 *	函数功能 : 读月数据
 *	处理过程 :
 *	备    注 : 处理取日冻结时间是上一天还是当前
 *	作    者 : 张东
 *	时    间 : 2016年1月25日
 *	返 回 值 : BOOL
 *	参数说明 : TTime *pTime,
//				uint32 dwNo,
//				uint32 *pData
**************************************************************/
BOOL sys_ReadMStaMM(uint8 byType,TTime *pTime,uint32 dwNo,uint8 *pData)
{
TTime Time;

	memcpy(&Time,pTime,sizeof(TTime));
	return sys_ReadHisMStaMM(byType,&Time,dwNo,pData);
}

