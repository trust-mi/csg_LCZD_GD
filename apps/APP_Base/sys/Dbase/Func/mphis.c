///////////////////////////////////////////////////////////////
//	文 件 名 : mphis.c
//	文件功能 :
//	作    者 :
//	创建时间 : 2004年2月4日
//	项目名称 : DF6200
//	操作系统 :
//	备    注 :
//	历史记录 :
///////////////////////////////////////////////////////////////
#include <stdlib.h>
#include "app_base.h"
#include "SdataCenter.h"

extern uint16 getMinuteData(uint16 mpno,uint32 frztime,uint8 curvetype,uint8 *pOutBuf);
static void _mpWriteCurSta(uint16 wmpno, uint32 id,uint32 dwTime,TMM2 max,TMM2 min)
{
	uint8 pBuf[128];
	uint8 *p = pBuf;
	uint16 len;
	
	*p++	= dt_structure;
	*p++	= 4;			
	*p++	= dt_double_long;
	p	+= gdw698Buf_double_long(p,(int32*)&max.dwVal,TD21);				//最高电流
	
	*p++	= dt_double_long_unsigned;
	p	+= gdw698Buf_double_long_unsigned(p,&max.dwTime,TD21);      //最高电流出现时间
	
	*p++	= dt_double_long;
	p	+= gdw698Buf_double_long(p,(int32*)&min.dwVal,TD21);				//最低电流
	
	*p++	= dt_double_long_unsigned;
	p	+= gdw698Buf_double_long_unsigned(p,&min.dwTime,TD21);      //最低电流出现时间
			
	len = (uint16)(p - pBuf);
	
	db_WriteRecordData(wmpno,id,dwTime,pBuf,len);
}

static void _mpWritePowSta(uint16 wmpno, uint32 id,uint32 dwTime,TMM2 max,TMM2 min)
{
	uint8 pBuf[128];
	uint8 *p = pBuf;
	uint16 len;

	*p++	= dt_structure;
	*p++	= 4;

	*p++	= dt_double_long;
	p	+= gdw698Buf_double_long(p,(int32*)&max.dwVal,TD21);				//最高功率

	*p++	= dt_double_long_unsigned;
	p	+= gdw698Buf_double_long_unsigned(p,&max.dwTime,TD21);//最高功率出现时间

	*p++	= dt_double_long;
	p	+= gdw698Buf_double_long(p,(int32*)&min.dwVal,TD21);				//最低功率

	*p++	= dt_double_long_unsigned;
	p	+= gdw698Buf_double_long_unsigned(p,&min.dwTime,TD21);//最低功率出现时间

	len = (uint16)(p - pBuf);

	db_WriteRecordData(wmpno,id,dwTime,pBuf,len);
}

static void _mpWritePfSta(uint16 wmpno, uint32 id,uint32 dwTime,TMM2 max,TMM2 min)
{
	uint8 pBuf[128];
	uint8 *p = pBuf;
	uint16 len;

	*p++	= dt_structure;
	*p++	= 4;

	*p++	= dt_long;
	p	+= gdw698Buf_long(p,(short*)&max.dwVal,TD21);						//最高功率因数

	*p++	= dt_double_long_unsigned;
	p	+= gdw698Buf_double_long_unsigned(p,&max.dwTime,TD21);	//最高功率因数出现时间

	*p++	= dt_long;
	p	+= gdw698Buf_long(p,(short*)&min.dwVal,TD21);						//最低功率因数

	*p++	= dt_double_long_unsigned;
	p	+= gdw698Buf_double_long_unsigned(p,&min.dwTime,TD21);	//最低功率因数出现时间

	len = (uint16)(p - pBuf);

	db_WriteRecordData(wmpno,id,dwTime,pBuf,len);
}

//存储分钟级任务统计数据
void _Save_MinCurv_Stats(uint32 dwTime,CycleData_t *pData)
{
	uint8 pBuf[128];
	uint8 *p = pBuf;
	uint16 len;

	len = 0;
	*p++	= dt_structure;
	*p++	= 5;

	*p++	= dt_double_long_unsigned;
	p	+= gdw698Buf_double_long_unsigned(p,&pData->timestamp,TD21);

	*p++	= dt_long;
	p	+= gdw698Buf_long(p,(short*)&pData->cycle_duration,TD21);

	*p++	= dt_long;
	p	+= gdw698Buf_long(p,(short*)&pData->avg_point_time,TD21);

	*p++	= dt_long;
	p	+= gdw698Buf_long(p,(short*)&pData->total_points,TD21);

	*p++	= dt_long;
	p	+= gdw698Buf_long(p,(short*)&pData->valid_points,TD21);

	len = (uint16)(p - pBuf);
	db_WriteRecordData(0, 0xE1800060, dwTime, pBuf, len);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _mpSaveDDSta
//	函数功能 : 存储电表日统计数据
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 : 2025年12月6号
//	返 回 值 :
//	参数说明 :
///////////////////////////////////////////////////////////////
static void _mpSaveDaySta(uint32 dwTime)
{
	TMPSData *p=gMPSData;
	TMPAIDaySta *pAIDaySta;
	uint16 i;

	for (i=1;i<CSG_MAX_MP_NUM;i++)
	{
		if (csg_mp_IsValid(i)&&csg_mp_IsPublic(i))
		{
			pAIDaySta	= &p->mpData1[i].AIDaySta;
			_mpWriteCurSta(i,0xE1008015,dwTime,pAIDaySta->MM[6], pAIDaySta->MM[32]);//A
			_mpWriteCurSta(i,0xE1008016,dwTime,pAIDaySta->MM[7], pAIDaySta->MM[33]);//B
			_mpWriteCurSta(i,0xE1008017,dwTime,pAIDaySta->MM[8], pAIDaySta->MM[34]);//C
			_mpWriteCurSta(i,0xE100801D,dwTime,pAIDaySta->MM[9], pAIDaySta->MM[35]);//0
			_mpWritePowSta(i,0xE1008018,dwTime,pAIDaySta->MM[10],pAIDaySta->MM[18]);
			_mpWritePowSta(i,0xE1008019,dwTime,pAIDaySta->MM[22],pAIDaySta->MM[26]);
			_mpWritePfSta(i,0xE100801A,dwTime,pAIDaySta->MM[30],pAIDaySta->MM[31]);
		}
	}
}
///////////////////////////////////////////////////////////////
//	函 数 名 : mpSaveData
//	函数功能 : 历史数据存储
//	处理过程 :
//	备    注 :
//	作    者 : Administrator
//	时    间 : 2013年1月4日
//	返 回 值 : void
//	参数说明 : uint32 dwTimeNew --当前分钟数
///////////////////////////////////////////////////////////////
void mpSaveData(uint32 dwTimeNew)
{
	TMPSData *p=gMPSData;
	uint32 dwTime,dwTmp;
	uint16 i;
//	TTime Time;

	dwTime	= ((dwTimeNew/1440)*1440);
	if(p->dwPubMPLastDSTM == 0)
		p->dwPubMPLastDSTM = dwTime;
	else if(p->dwPubMPLastDSTM > dwTime)
		p->dwPubMPLastDSTM = dwTime;

	dwTmp = (uint32)(dwTime-p->dwPubMPLastDSTM);
	if(dwTmp >= 1440)
	{
		p->dwPubMPLastDSTM = dwTime;
		//月冻结
//		Min2Time(dwTimeNew,&Time);
//		dwTime	= MDW((uint8)(Time.wYear%100),Time.Mon,0,0);
//		if(p->dwPubMPLastMSTM == 0)
//			p->dwPubMPLastMSTM = dwTime;
//		else if (p->dwPubMPLastMSTM > dwTime)
//			p->dwPubMPLastMSTM = dwTime;

// 		if(dwTime != p->dwPubMPLastMSTM)
// 		{
// 			Time.Day  = 1;
// 			Time.Hour = 0;
// 			Time.Min  = 0;
// 			_savePowerOffInfo(1,Time2Min(&Time));
// 			p->dwPubMPLastMSTM = dwTime;
// 		}
		//存储测量点日冻结
		_mpSaveDaySta(dwTime);
		//过日清除电能表时钟超差事件标志，保证每日产生一次
		memset(p->abyTimeErr,0,sizeof(p->abyTimeErr));
		memset(p->abyFlyErr,0,sizeof(p->abyFlyErr));
		memset(p->mpChangeFlag,0,sizeof(p->mpChangeFlag));
		//清除日冻结数据有效信息
		for(i=0; i<CSG_MAX_MP_NUM; i++)
		{
			memset(p->mpData1[i].DCIXL[0].ci_validflags,0,sizeof(p->mpData1[i].DCIXL[0].ci_validflags));
			p->flagInfo[i] &= ~(BIT0|BIT1);
		}
	}
}

static BOOL csg_dbasebuf_volsta(uint8 *pBuf,uint32 datalen,DATA_SET_UNION *pdsu)
{
	uint16 tmp = 1;
	uint16 stadata = 0;
	uint8 errcnt = 0;
	uint8 strunum = pBuf[tmp++];

	if ((strunum == 0x09) || (strunum == 0x0A))
	{
		pdsu->dvolsta.strunum = strunum;
		if (pBuf[tmp ++] != dt_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_long_unsigned(&pBuf[tmp],&stadata,TD12);
		pdsu->dvolsta.runtime = stadata;

		if (pBuf[tmp ++] != dt_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_long_unsigned(&pBuf[tmp],&stadata,TD12);
		pdsu->dvolsta.passrate = stadata;

		if (pBuf[tmp ++] != dt_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_long_unsigned(&pBuf[tmp],&stadata,TD12);
		pdsu->dvolsta.overrate = stadata;

		if (pBuf[tmp ++] != dt_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_long_unsigned(&pBuf[tmp],&stadata,TD12);
		pdsu->dvolsta.uptime = stadata;

		if (pBuf[tmp ++] != dt_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_long_unsigned(&pBuf[tmp],&stadata,TD12);
		pdsu->dvolsta.dwtime = stadata;

		if (pBuf[tmp ++] != dt_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_long_unsigned(&pBuf[tmp],&stadata,TD12);
		pdsu->dvolsta.maxvol = stadata;

		if (pBuf[tmp ++] != dt_double_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_double_long_unsigned(&pBuf[tmp],&pdsu->dvolsta.maxtime,TD12);

		if (pBuf[tmp ++] != dt_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_long_unsigned(&pBuf[tmp],&stadata,TD12);
		pdsu->dvolsta.minvol = stadata;

		if (pBuf[tmp ++] != dt_double_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_double_long_unsigned(&pBuf[tmp],&pdsu->dvolsta.mintime,TD12);

		if(strunum == 0x0A)
		{
			if (pBuf[tmp ++] != dt_long_unsigned)
				errcnt++;
			tmp += gdw698Buf_long_unsigned(&pBuf[tmp],&stadata,TD12);
			pdsu->dvolsta.avgvol = stadata;
		}

		if(errcnt == 0)
		{
		    pdsu->dvolsta.validflag = TRUE;
			return TRUE;
		}
	}
	pdsu->dvolsta.validflag = FALSE;
	memset(pdsu->buff,0,sizeof(pdsu->buff));
	return FALSE;
}

static BOOL csg_dbasebuf_pfsta(uint8 *pBuf,uint32 datalen,DATA_SET_UNION *pdsu)
{
	uint16 tmp = 1;
	uint8 errcnt = 0;
	uint8 i,num=0;

	if(pBuf[tmp++] == 0x02)
	{
		if(pBuf[tmp++] != dt_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_long_unsigned(&pBuf[tmp],&pdsu->dpf.runtime,TD12);

		if(pBuf[tmp++] != dt_array)
			errcnt++;
		num = pBuf[tmp++];
		for (i=0;((i<num)&&(i<10));i++)
		{
			if(pBuf[tmp++] != dt_long_unsigned)
			{
				errcnt++;
				break;
			}
			tmp += gdw698Buf_long_unsigned(&pBuf[tmp],&pdsu->dpf.pfZone[i],TD12);
		}
	}
	if(errcnt == 0)
	{
		pdsu->dpf.validflag = TRUE;
		return TRUE;
	}
	pdsu->dpf.validflag = FALSE;
	memset(pdsu->buff,0,sizeof(pdsu->buff));
	return FALSE;
}

static BOOL csg_dbasebuf_mm_current(uint8 *pBuf,uint32 datalen,DATA_SET_UNION *pdsu)
{
	uint16 tmp = 1;
	uint8 errcnt = 0;
	int32 nTmp;

	if (pBuf[tmp++] == 0x04)
	{
		if (pBuf[tmp ++] != dt_double_long)
			errcnt++;
		tmp += gdw698Buf_double_long(&pBuf[tmp],&nTmp,TD12);
		pdsu->dcmmt.maxcurrent = (uint32)((nTmp > 0)? nTmp : (0 - nTmp));

		if (pBuf[tmp ++] != dt_double_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_double_long_unsigned(&pBuf[tmp],&pdsu->dcmmt.maxtime,TD12);

		if (pBuf[tmp ++] != dt_double_long)
			errcnt++;
		tmp += gdw698Buf_double_long(&pBuf[tmp],&nTmp,TD12);
		pdsu->dcmmt.mincurrent = (uint32)((nTmp > 0)? nTmp : (0 - nTmp));

		if (pBuf[tmp ++] != dt_double_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_double_long_unsigned(&pBuf[tmp],&pdsu->dcmmt.mintime,TD12);

		if(errcnt == 0)
		{
			pdsu->dcmmt.validflag = TRUE;
			return TRUE;
		}
	}
	pdsu->dcmmt.validflag = FALSE;
	memset(pdsu->buff,0,sizeof(pdsu->buff));
	return FALSE;
}

static BOOL csg_dbasebuf_mm_factor(uint8 *pBuf,uint32 datalen,DATA_SET_UNION *pdsu)
{
	uint16 tmp = 1;
	uint8 errcnt = 0;
	short sTmp;

	if (pBuf[tmp++] == 0x04)
	{
		if (pBuf[tmp ++] != dt_long)
			errcnt++;
		tmp += gdw698Buf_long(&pBuf[tmp],&sTmp,TD12);
		pdsu->dcmmt.maxcurrent = (uint16)((sTmp>0) ? sTmp : (0 - sTmp));

		if (pBuf[tmp ++] != dt_double_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_double_long_unsigned(&pBuf[tmp],&pdsu->dcmmt.maxtime,TD12);

		if (pBuf[tmp ++] != dt_long)
			errcnt++;
		tmp += gdw698Buf_long(&pBuf[tmp],&sTmp,TD12);
		pdsu->dcmmt.mincurrent = (uint16)((sTmp>0) ? sTmp : (0 - sTmp));

		if (pBuf[tmp ++] != dt_double_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_double_long_unsigned(&pBuf[tmp],&pdsu->dcmmt.mintime,TD12);

		if(errcnt == 0)
		{
			pdsu->dcmmt.validflag = TRUE;
			return TRUE;
		}
	}
	pdsu->dcmmt.validflag = FALSE;
	memset(pdsu->buff,0,sizeof(pdsu->buff));
	return FALSE;
}

static BOOL csg_dbasebuf_unbal_sta(uint8 *pBuf,uint32 datalen,DATA_SET_UNION *pdsu)
{
	uint16 tmp = 1;
	uint8 errcnt = 0;
	uint16 wdata;

	if (pBuf[tmp++] == 0x03)
	{
		if (pBuf[tmp ++] != dt_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_long_unsigned(&pBuf[tmp],&wdata,TD12);
		pdsu->dunsta.unbal_vale = wdata;

		if (pBuf[tmp ++] != dt_double_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_double_long_unsigned(&pBuf[tmp],&pdsu->dunsta.starttime,TD12);

		if (pBuf[tmp ++] != dt_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_long_unsigned(&pBuf[tmp],&wdata,TD12);
		pdsu->dunsta.totaltime = wdata;

		if(errcnt == 0)
		{
			pdsu->dunsta.validflag = TRUE;
			return TRUE;
		}
	}
	pdsu->dunsta.validflag = FALSE;
	memset(pdsu->buff,0,sizeof(pdsu->buff));
	return FALSE;
}

static BOOL csg_dbasebuf_frz_uabal_cur(uint8 *pBuf,uint32 datalen,DATA_SET_UNION *pdsu)
{
	uint16 tmp = 1;
	uint8 errcnt = 0;
	uint16 wdata;

	if (pBuf[tmp++] == 0x06)
	{
		if (pBuf[tmp ++] != dt_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_long_unsigned(&pBuf[tmp],&wdata,TD12);
		pdsu->ddubcur.max_unbal_vale = wdata;

		if (pBuf[tmp ++] != dt_double_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_double_long_unsigned(&pBuf[tmp],&pdsu->ddubcur.max_starttime,TD12);

		if (pBuf[tmp ++] != dt_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_long_unsigned(&pBuf[tmp],&wdata,TD12);
		pdsu->ddubcur.min_unbal_vale = wdata;

		if (pBuf[tmp ++] != dt_double_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_double_long_unsigned(&pBuf[tmp],&pdsu->ddubcur.min_starttime,TD12);

		if (pBuf[tmp ++] != dt_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_long_unsigned(&pBuf[tmp],&wdata,TD12);
		pdsu->ddubcur.avg_unbal_vale = wdata;

		if (pBuf[tmp ++] != dt_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_long_unsigned(&pBuf[tmp],&wdata,TD12);
		pdsu->ddubcur.rate_95_vale = wdata;

		if(errcnt == 0)
		{
			pdsu->ddubcur.validflag = TRUE;
			return TRUE;
		}
	}
	pdsu->ddubcur.validflag = FALSE;
	memset(pdsu->buff,0,sizeof(pdsu->buff));
	return FALSE;
}

static BOOL csg_dbasebuf_frz_uabal_vol(uint8 *pBuf,uint32 datalen,DATA_SET_UNION *pdsu)
{
	uint16 tmp = 1;
	uint8 errcnt = 0;
	uint16 wdata;

	if (pBuf[tmp++] == 0x0A)
	{
		if (pBuf[tmp ++] != dt_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_long_unsigned(&pBuf[tmp],&wdata,TD12);
		pdsu->ddubvol.runtime = wdata;

		if (pBuf[tmp ++] != dt_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_long_unsigned(&pBuf[tmp],&wdata,TD12);
		pdsu->ddubvol.passrate = wdata;

		if (pBuf[tmp ++] != dt_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_long_unsigned(&pBuf[tmp],&wdata,TD12);
		pdsu->ddubvol.overrate = wdata;

		if (pBuf[tmp ++] != dt_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_long_unsigned(&pBuf[tmp],&wdata,TD12);
		pdsu->ddubvol.uptime = wdata;

		if (pBuf[tmp ++] != dt_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_long_unsigned(&pBuf[tmp],&wdata,TD12);
		pdsu->ddubvol.max_unbal_vale = wdata;

		if (pBuf[tmp ++] != dt_double_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_double_long_unsigned(&pBuf[tmp],&pdsu->ddubvol.max_starttime,TD12);

		if (pBuf[tmp ++] != dt_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_long_unsigned(&pBuf[tmp],&wdata,TD12);
		pdsu->ddubvol.min_unbal_vale = wdata;

		if (pBuf[tmp ++] != dt_double_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_double_long_unsigned(&pBuf[tmp],&pdsu->ddubvol.min_starttime,TD12);

		if (pBuf[tmp ++] != dt_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_long_unsigned(&pBuf[tmp],&wdata,TD12);
		pdsu->ddubvol.avg_unbal_vale = wdata;

		if (pBuf[tmp ++] != dt_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_long_unsigned(&pBuf[tmp],&wdata,TD12);
		pdsu->ddubvol.rate_95_vale = wdata;

		if(errcnt == 0)
		{
			pdsu->ddubvol.validflag = TRUE;
			return TRUE;
		}
	}
	pdsu->ddubvol.validflag = FALSE;
	memset(pdsu->buff,0,sizeof(pdsu->buff));
	return FALSE;
}

static void csg_dbasebuf_energy(uint8 *pBuf,uint32 datalen,DATA_SET_UNION *pdsu)
{
	int i;
	uint16 len;
	uint8 datBuf[512];

	for(i=0; i<pBuf[1]; i++)
	{
		memset(datBuf,0,sizeof(datBuf));
		if(!get_X_data_of_buf(pBuf,(uint8)(i+1),datBuf,&len))
			continue;
		if(datBuf[0] == dt_double_long)
		{
			gdw698Buf_double_long(&datBuf[1],(int32*)&pdsu->ent.dd[i],TD12);
			pdsu->ent.validflag |= (1<<i);
		}
		else if(datBuf[0] == dt_double_long_unsigned)
		{
			gdw698Buf_double_long_unsigned(&datBuf[1],&pdsu->ent.dd[i],TD12);
			pdsu->ent.validflag |= (1<<i);
		}
	}
}

static void csg_dbasebuf_hp_energy(uint8 *pBuf,uint32 datalen,DATA_SET_UNION *pdsu)
{
	int i;
	uint16 len;
	uint8 datBuf[512];

	for(i=0; i<pBuf[1]; i++)
	{
		memset(datBuf,0,sizeof(datBuf));
		if(!get_X_data_of_buf(pBuf,(uint8)(i+1),datBuf,&len))
			continue;
		if(datBuf[0] == dt_long64)
		{
			gdw698Buf_long64(&datBuf[1],(DLONG*)&pdsu->hnt.dd[i],TD12);
			pdsu->hnt.validflag |= (1<<i);
		}
		else if(datBuf[0] == dt_long64_unsigned)
		{
			gdw698Buf_long64_unsigned(&datBuf[1],&pdsu->hnt.dd[i],TD12);
			pdsu->hnt.validflag |= (1<<i);
		}
	}
}

static void csg_dbasebuf_xl(uint8 *pBuf,uint32 datalen,DATA_SET_UNION *pdsu)
{
	int i;
	uint16 len;
	uint8 datBuf[512];
	DATETIME_S dtime;
	TTime ttime;

	for(i=0; i<pBuf[1]; i++)
	{
		memset(datBuf,0,sizeof(datBuf));
		if(!get_X_data_of_buf(pBuf,(uint8)(i+1),datBuf,&len))
			continue;
		if((datBuf[0] != dt_structure) || (datBuf[1] != 2))
			continue;
		if(datBuf[2] == dt_double_long)
			gdw698Buf_double_long(&datBuf[3],(int32*)&pdsu->dxt.xl_val[i].dwValue,TD12);
		else if(datBuf[2] == dt_double_long_unsigned)
			gdw698Buf_double_long_unsigned(&datBuf[3],&pdsu->dxt.xl_val[i].dwValue,TD12);
		if(datBuf[7] == dt_datetime_s)
		{
			gdw698buf_DATETIME_S(&datBuf[8],&dtime,TD12);
			ttime.wYear = dtime.year;
			ttime.Mon   = dtime.month;
			ttime.Day   = dtime.day;
			ttime.Hour  = dtime.hour;
			ttime.Min   = dtime.minute;
			ttime.Sec   = dtime.second;
			pdsu->dxt.xl_val[i].dwTime = Time2Sec(&ttime);
			pdsu->dxt.validflag |= (1<<i);
		}
	}
}

#ifdef	PV_CTRL
static void csg_dbasebuf_voltage_pv(uint8 *pBuf,uint32 datalen,DATA_SET_UNION *pdsu)
{
	int i,j;
	uint16 len;
	uint8 datBuf[512];

	for(i=0; i<(pBuf[1]/3); i++)
	{//逆变器数量
		for(j=0; j<3; j++)
		{//ABC三相
			memset(datBuf,0,sizeof(datBuf));
			if(!get_X_data_of_buf(pBuf,(uint8)(3*i+j+1),datBuf,&len))
				continue;
			if(datBuf[0] != dt_long_unsigned)
				continue;
			gdw698Buf_long_unsigned(&datBuf[1],(uint16*)&pdsu->dvt_gf.vol_val[i][j],TD12);
		}
		pdsu->dvt_gf.validflag |= (1<<i);
	}
}

static void csg_dbasebuf_current_pv(uint8 *pBuf,uint32 datalen,DATA_SET_UNION *pdsu)
{
	int i,j;
	uint16 len;
	uint8 datBuf[512];

	for(i=0; i<(pBuf[1]/3); i++)
	{
		for(j=0; j<3; j++)
		{
			memset(datBuf,0,sizeof(datBuf));
			if(!get_X_data_of_buf(pBuf,(uint8)(3*i+j+1),datBuf,&len))
				continue;
			if(datBuf[0] != dt_double_long)
				continue;
			gdw698Buf_double_long(&datBuf[1],&pdsu->dct_gf.curr_val[i][j],TD12);
		}
		pdsu->dct_gf.validflag |= (1<<i);
	}
}

static void csg_dbasebuf_power_pv(uint8 *pBuf,uint32 datalen,DATA_SET_UNION *pdsu)
{
	int i,j;
	uint16 len;
	uint8 datBuf[512];

	for(i=0; i<(pBuf[1]/4); i++)
	{
		for(j=0; j<4; j++)
		{
			memset(datBuf,0,sizeof(datBuf));
			if(!get_X_data_of_buf(pBuf,(uint8)(4*i+j+1),datBuf,&len))
				continue;
			if(datBuf[0] != dt_double_long)
				continue;
			gdw698Buf_double_long(&datBuf[1],&pdsu->dpt_gf.pwr_val[i][j],TD12);
		}
		pdsu->dpt_gf.validflag |= (1<<i);
	}
}

static void csg_dbasebuf_factor_pv(uint8 *pBuf,uint32 datalen,DATA_SET_UNION *pdsu)
{
	int i,j;
	uint16 len;
	uint8 datBuf[512];

	for(i=0; i<(pBuf[1]/4); i++)
	{
		for(j=0; j<4; j++)
		{
			memset(datBuf,0,sizeof(datBuf));
			if(!get_X_data_of_buf(pBuf,(uint8)(4*i+j+1),datBuf,&len))
				continue;
			if(datBuf[0] != dt_long)
				continue;
			gdw698Buf_long(&datBuf[1],&pdsu->dft_gf.factor_val[i][j],TD12);
		}
		pdsu->dft_gf.validflag |= (1<<i);
	}
}
#endif

static void csg_dbasebuf_voltage(uint8 *pBuf,uint32 datalen,DATA_SET_UNION *pdsu)
{
	int i;
	uint16 len;
	uint8 datBuf[512];

	for(i=0; i<pBuf[1]; i++)
	{
		memset(datBuf,0,sizeof(datBuf));
		if(!get_X_data_of_buf(pBuf,(uint8)(i+1),datBuf,&len))
			continue;
		if(datBuf[0] != dt_long_unsigned)
			continue;
		gdw698Buf_long_unsigned(&datBuf[1],(uint16*)&pdsu->dvt.vol_val[i],TD12);
		pdsu->dvt.validflag |= (1<<i);
	}
}

static void csg_dbasebuf_current(uint8 *pBuf,uint32 datalen,DATA_SET_UNION *pdsu)
{
	int i;
	uint16 len;
	uint8 datBuf[512];

	for(i=0; i<pBuf[1]; i++)
	{
		memset(datBuf,0,sizeof(datBuf));
		if(!get_X_data_of_buf(pBuf,(uint8)(i+1),datBuf,&len))
			continue;
		if(datBuf[0] != dt_double_long)
			continue;
		gdw698Buf_double_long(&datBuf[1],&pdsu->dct.curr_val[i],TD12);
		pdsu->dct.validflag |= (1<<i);
	}
}

static void csg_dbasebuf_power(uint8 *pBuf,uint32 datalen,DATA_SET_UNION *pdsu)
{
	int i;
	uint16 len;
	uint8 datBuf[512];

	for(i=0; i<pBuf[1]; i++)
	{
		memset(datBuf,0,sizeof(datBuf));
		if(!get_X_data_of_buf(pBuf,(uint8)(i+1),datBuf,&len))
			continue;
		if(datBuf[0] != dt_double_long)
			continue;
		gdw698Buf_double_long(&datBuf[1],&pdsu->dpt.pwr_val[i],TD12);
		pdsu->dpt.validflag |= (1<<i);
	}
}

static void csg_dbasebuf_factor(uint8 *pBuf,uint32 datalen,DATA_SET_UNION *pdsu)
{//
	int i;
	uint16 len;
	short stmp;
	uint8 datBuf[512];

	for(i=0; i<pBuf[1]; i++)
	{
		memset(datBuf,0,sizeof(datBuf));
		if(!get_X_data_of_buf(pBuf,(uint8)(i+1),datBuf,&len))
			continue;
		if(datBuf[0] != dt_long)
			continue;
		gdw698Buf_long(&datBuf[1],&stmp,TD12);
		pdsu->dft.factor_val[i] = stmp;
		pdsu->dft.validflag |= (1<<i);
	}
}

static void csg_dbasebuf_phAng(uint8 *pBuf,uint32 datalen,DATA_SET_UNION *pdsu)
{//相角
	int i;
	uint16 len;
	uint8 datBuf[512];

	for(i=0; i<pBuf[1]; i++)
	{
		memset(datBuf,0,sizeof(datBuf));
		if(!get_X_data_of_buf(pBuf,(uint8)(i+1),datBuf,&len))
			continue;
		if(datBuf[0] != dt_long_unsigned)
			continue;
		gdw698Buf_long_unsigned(&datBuf[1],(uint16*)&pdsu->dpht.ph_vale[i],TD12);
		pdsu->dpht.validflag |= (1<<i);
	}
}

static void csg_dbasebuf_freq(uint8 *pBuf,uint32 datalen,DATA_SET_UNION *pdsu)
{
	int i;
	uint16 len;
	uint8 datBuf[512];

	for(i=0; i<pBuf[1]; i++)
	{
		memset(datBuf,0,sizeof(datBuf));
		if(!get_X_data_of_buf(pBuf,(uint8)(i+1),datBuf,&len))
			continue;
		if(datBuf[0] != dt_long_unsigned)
			continue;
		gdw698Buf_long_unsigned(&datBuf[1],&pdsu->dht.freq_val[i],TD12);
		pdsu->dht.validflag |= (1<<i);
	}
}

static void csg_dbasebuf_curve_dd(uint8 *pBuf,uint32 datalen,DATA_SET_UNION *pdsu)
{
	int i;
	uint16 len;
	uint8 datBuf[512];

	for(i=0; i<pBuf[1]; i++)
	{
		memset(datBuf,0,sizeof(datBuf));
		if(!get_X_data_of_buf(pBuf,(uint8)(i+1),datBuf,&len))
			continue;
		if(datBuf[0] == dt_double_long)
		{
			gdw698Buf_double_long(&datBuf[1],(int32*)&pdsu->den4t.data[i],TD12);
			pdsu->den4t.validflag |= (1<<i);
		}
		else if(datBuf[0] == dt_double_long_unsigned)
		{
			gdw698Buf_double_long_unsigned(&datBuf[1],&pdsu->den4t.data[i],TD12);
			pdsu->den4t.validflag |= (1<<i);
		}
	}
}

static void csg_dbasebuf_curve_highdd(uint8 *pBuf,uint32 datalen,DATA_SET_UNION *pdsu)
{
	int i;
	uint16 len;
	uint8 datBuf[512];

	for(i=0; i<pBuf[1]; i++)
	{
		memset(datBuf,0,sizeof(datBuf));
		if(!get_X_data_of_buf(pBuf,(uint8)(i+1),datBuf,&len))
			continue;
		if(datBuf[0] == dt_long64)
		{
			gdw698Buf_long64(&datBuf[1],(DLONG*)&pdsu->dhn4t.data[i],TD12);
			pdsu->dhn4t.validflag |= (1<<i);
		}
		else if(datBuf[0] == dt_long64_unsigned)
		{
			gdw698Buf_long64_unsigned(&datBuf[1],&pdsu->dhn4t.data[i],TD12);
			pdsu->dhn4t.validflag |= (1<<i);
		}
	}
}

static void csg_dbasebuf_harmonic(uint8 *pBuf,uint32 datalen,DATA_SET_UNION *pdsu)
{
	int i;
	uint16 len;
	uint8 datBuf[512];

	for(i=0; i<pBuf[1]; i++)
	{
		memset(datBuf,0,sizeof(datBuf));
		if(!get_X_data_of_buf(pBuf,(uint8)(i+1),datBuf,&len))
			continue;
		if(datBuf[0] == dt_long)
		{
			gdw698Buf_long(&datBuf[1],(short*)&pdsu->dxbt.xbdata[i],TD12);
			pdsu->dxbt.validflag |= (1<<i);
		}
		else if(datBuf[0] == dt_double_long)
		{
			gdw698Buf_double_long(&datBuf[1],(int32*)&pdsu->dxbt.xbdata[i],TD12);
			pdsu->dxbt.validflag |= (1<<i);
		}
		else if(datBuf[0] == dt_long_unsigned)
		{
			gdw698Buf_long_unsigned(&datBuf[1],&pdsu->dxbt.xbdata[i],TD12);
			pdsu->dxbt.validflag |= (1<<i);
		}
	}
}

static BOOL csg_dbasebuf_mm_current_ex(uint8 *pBuf,uint32 datalen,DATA_SET_UNION *pdsu)
{
	uint16 tmp = 1;
	uint8 errcnt = 0;
	int32 nTmp;

	if (pBuf[tmp++] == 0x05)
	{
		if (pBuf[tmp ++] != dt_double_long)
			errcnt++;
		tmp += gdw698Buf_double_long(&pBuf[tmp],&nTmp,TD12);
		pdsu->dcmmet.maxcurrent = (uint32)((nTmp>0) ? nTmp : (0 - nTmp));

		if (pBuf[tmp ++] != dt_double_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_double_long_unsigned(&pBuf[tmp],&pdsu->dcmmet.maxtime,TD12);

		if (pBuf[tmp ++] != dt_double_long)
			errcnt++;
		tmp += gdw698Buf_double_long(&pBuf[tmp],&nTmp,TD12);
		pdsu->dcmmet.mincurrent = (uint32)((nTmp>0) ? nTmp : (0 - nTmp));

		if (pBuf[tmp ++] != dt_double_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_double_long_unsigned(&pBuf[tmp],&pdsu->dcmmet.mintime,TD12);

		if (pBuf[tmp ++] != dt_double_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_double_long_unsigned(&pBuf[tmp],(uint32 *)&nTmp,TD12);
		pdsu->dcmmet.avgcurrent = (uint32)nTmp;

		if(errcnt == 0)
		{
			pdsu->dcmmet.validflag = TRUE;
			return TRUE;
		}
	}
    pdsu->dcmmet.validflag = FALSE;
	memset(pdsu->buff,0,sizeof(pdsu->buff));
	return FALSE;
}

static BOOL csg_dbasebuf_frz_uabal_cur_ex(uint8 *pBuf,uint32 datalen,DATA_SET_UNION *pdsu)
{
	uint16 tmp = 1;
	uint8 errcnt = 0;
	uint16 wdata;

	if (pBuf[tmp++] == 0x04)
	{
		if (pBuf[tmp ++] != dt_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_long_unsigned(&pBuf[tmp],&wdata,TD12);
		pdsu->ddubcur.max_unbal_vale = wdata;

		if (pBuf[tmp ++] != dt_double_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_double_long_unsigned(&pBuf[tmp],&pdsu->ddubcur.max_starttime,TD12);

		if (pBuf[tmp ++] != dt_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_long_unsigned(&pBuf[tmp],&wdata,TD12);
		pdsu->ddubcur.min_unbal_vale = wdata;

		if (pBuf[tmp ++] != dt_double_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_double_long_unsigned(&pBuf[tmp],&pdsu->ddubcur.min_starttime,TD12);

		if(errcnt == 0)
		{
			pdsu->ddubcur.validflag = TRUE;
			return TRUE;
		}
	}
	pdsu->ddubcur.validflag = FALSE;
	memset(pdsu->buff,0,sizeof(pdsu->buff));
	return FALSE;
}

static BOOL csg_dbasebuf_frz_freq_stat(uint8 *pBuf,uint32 datalen,DATA_SET_UNION *pdsu)
{
	uint16 tmp = 1;
	uint8 errcnt = 0;

	if (pBuf[tmp++] == 0x09)
	{
		if (pBuf[tmp ++] != dt_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_long_unsigned(&pBuf[tmp],&pdsu->dfst.runtime,TD12);

		if (pBuf[tmp ++] != dt_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_long_unsigned(&pBuf[tmp],&pdsu->dfst.passrate,TD12);

		if (pBuf[tmp ++] != dt_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_long_unsigned(&pBuf[tmp],&pdsu->dfst.overrate,TD12);

		if (pBuf[tmp ++] != dt_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_long_unsigned(&pBuf[tmp],&pdsu->dfst.uptime,TD12);

		if (pBuf[tmp ++] != dt_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_long_unsigned(&pBuf[tmp],&pdsu->dfst.dwtime,TD12);

		if (pBuf[tmp ++] != dt_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_long_unsigned(&pBuf[tmp],&pdsu->dfst.max_value,TD12);

		if (pBuf[tmp ++] != dt_double_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_double_long_unsigned(&pBuf[tmp],&pdsu->dfst.max_starttime,TD12);

		if (pBuf[tmp ++] != dt_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_long_unsigned(&pBuf[tmp],&pdsu->dfst.min_value,TD12);

		if (pBuf[tmp ++] != dt_double_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_double_long_unsigned(&pBuf[tmp],&pdsu->dfst.min_starttime,TD12);

		if(errcnt == 0)
		{
			pdsu->dfst.validflag = TRUE;
			return TRUE;
		}
	}
	pdsu->dfst.validflag = FALSE;
	memset(pdsu->buff,0,sizeof(pdsu->buff));
	return FALSE;
}

static BOOL csg_dbasebuf_aber_stat(uint8 *pBuf,uint32 datalen,DATA_SET_UNION *pdsu)
{
uint16 tmp = 1;
uint8 errcnt = 0;

	if (pBuf[tmp++] == 0x02)
	{
		if (pBuf[tmp ++] != dt_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_long_unsigned(&pBuf[tmp],&pdsu->dat.max_value,TD12);

		if (pBuf[tmp ++] != dt_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_long_unsigned(&pBuf[tmp],&pdsu->dat.overrate,TD12);
		if (errcnt == 0)
		{
			pdsu->dat.validflag = TRUE;
			return TRUE;
		}
	}
	pdsu->dat.validflag = FALSE;
	memset(pdsu->buff,0,sizeof(pdsu->buff));
	return FALSE;
}

static BOOL csg_dbasebuf_flick_vol(uint8 *pBuf,uint32 datalen,DATA_SET_UNION *pdsu)
{
	uint16 tmp = 1;
	uint8 errcnt = 0;

	if (pBuf[tmp++] == 0x0A)
	{
		if (pBuf[tmp ++] != dt_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_long_unsigned(&pBuf[tmp],&pdsu->dfvt.runtime,TD12);

		if (pBuf[tmp ++] != dt_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_long_unsigned(&pBuf[tmp],&pdsu->dfvt.passrate,TD12);

		if (pBuf[tmp ++] != dt_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_long_unsigned(&pBuf[tmp],&pdsu->dfvt.overrate,TD12);

		if (pBuf[tmp ++] != dt_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_long_unsigned(&pBuf[tmp],&pdsu->dfvt.uptime,TD12);

		if (pBuf[tmp ++] != dt_double_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_double_long_unsigned(&pBuf[tmp],&pdsu->dfvt.max_value,TD12);

		if (pBuf[tmp ++] != dt_double_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_double_long_unsigned(&pBuf[tmp],&pdsu->dfvt.max_starttime,TD12);

		if (pBuf[tmp ++] != dt_double_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_double_long_unsigned(&pBuf[tmp],&pdsu->dfvt.min_value,TD12);

		if (pBuf[tmp ++] != dt_double_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_double_long_unsigned(&pBuf[tmp],&pdsu->dfvt.min_starttime,TD12);

		if (pBuf[tmp ++] != dt_double_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_double_long_unsigned(&pBuf[tmp],&pdsu->dfvt.avg_value,TD12);

		if (pBuf[tmp ++] != dt_double_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_double_long_unsigned(&pBuf[tmp],&pdsu->dfvt.rate_value,TD12);

		if(errcnt == 0)
		{
			pdsu->dfvt.validflag = TRUE;
			return TRUE;
		}
	}
	pdsu->dfvt.validflag = FALSE;
	memset(pdsu->buff,0,sizeof(pdsu->buff));
	return FALSE;
}

static BOOL csg_dbasebuf_fluc_vol(uint8 *pBuf,uint32 datalen,DATA_SET_UNION *pdsu)
{
	uint16 tmp = 1;
	uint8 errcnt = 0;

	if (pBuf[tmp++] == 0x06)
	{
		if (pBuf[tmp ++] != dt_double_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_double_long_unsigned(&pBuf[tmp],&pdsu->dfluc.max_value,TD12);

		if (pBuf[tmp ++] != dt_double_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_double_long_unsigned(&pBuf[tmp],&pdsu->dfluc.max_starttime,TD12);

		if (pBuf[tmp ++] != dt_double_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_double_long_unsigned(&pBuf[tmp],&pdsu->dfluc.min_value,TD12);

		if (pBuf[tmp ++] != dt_double_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_double_long_unsigned(&pBuf[tmp],&pdsu->dfluc.min_starttime,TD12);

		if (pBuf[tmp ++] != dt_double_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_double_long_unsigned(&pBuf[tmp],&pdsu->dfluc.avg_value,TD12);

		if (pBuf[tmp ++] != dt_double_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_double_long_unsigned(&pBuf[tmp],&pdsu->dfluc.rate_value,TD12);

		if(errcnt == 0)
		{
			pdsu->dfluc.validflag = TRUE;
			return TRUE;
		}
	}
	pdsu->dfluc.validflag = FALSE;
	memset(pdsu->buff,0,sizeof(pdsu->buff));
	return FALSE;
}

static BOOL csg_dbasebuf_aber_stat_ex(uint8 *pBuf,uint32 datalen,DATA_SET_UNION *pdsu)
{
	uint16 tmp = 1;
	uint8 errcnt = 0;

	if (pBuf[tmp++] == 0x08)
	{
		if (pBuf[tmp ++] != dt_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_long_unsigned(&pBuf[tmp],&pdsu->dat.runtime,TD12);

		if (pBuf[tmp ++] != dt_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_long_unsigned(&pBuf[tmp],&pdsu->dat.passrate,TD12);

		if (pBuf[tmp ++] != dt_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_long_unsigned(&pBuf[tmp],&pdsu->dat.overrate,TD12);

		if (pBuf[tmp ++] != dt_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_long_unsigned(&pBuf[tmp],&pdsu->dat.uptime,TD12);

		if (pBuf[tmp ++] != dt_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_long_unsigned(&pBuf[tmp],&pdsu->dat.max_value,TD12);

		if (pBuf[tmp ++] != dt_double_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_double_long_unsigned(&pBuf[tmp],&pdsu->dat.max_starttime,TD12);

		if (pBuf[tmp ++] != dt_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_long_unsigned(&pBuf[tmp],&pdsu->dat.min_value,TD12);

		if (pBuf[tmp ++] != dt_double_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_double_long_unsigned(&pBuf[tmp],&pdsu->dat.min_starttime,TD12);

		if(errcnt == 0)
		{
			pdsu->dat.validflag = TRUE;
			return TRUE;
		}
	}
	pdsu->dat.validflag = FALSE;
	memset(pdsu->buff,0,sizeof(pdsu->buff));
	return FALSE;
}

static BOOL csg_dbasebuf_quality_stat(uint8 *pBuf,uint32 datalen,DATA_SET_UNION *pdsu)
{
	uint16 tmp = 1;
	uint8 errcnt = 0;

	if (pBuf[tmp++] == 0x04)
	{
		if (pBuf[tmp ++] != dt_double_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_double_long_unsigned(&pBuf[tmp],&pdsu->dquality.Freq,TD12);

		if (pBuf[tmp ++] != dt_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_long_unsigned(&pBuf[tmp],&pdsu->dquality.maxDuration,TD12);

		if (pBuf[tmp ++] != dt_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_long_unsigned(&pBuf[tmp],&pdsu->dquality.minDuration,TD12);

		if (pBuf[tmp ++] != dt_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_long_unsigned(&pBuf[tmp],&pdsu->dquality.maxValue,TD12);

		if(errcnt == 0)
		{
			pdsu->dquality.validflag = TRUE;
			return TRUE;
		}
	}
	pdsu->dquality.validflag = FALSE;
	memset(pdsu->buff,0,sizeof(pdsu->buff));
	return FALSE;
}

static BOOL csg_dbasebuf_dx_stat(uint8 *pBuf,uint32 datalen,DATA_SET_UNION *pdsu)
{
	uint16 tmp = 1;
	uint8 errcnt = 0,i;

	if (pBuf[tmp++] == 16)
	{
		for(i=0;i<4;i++)
		{
			if (pBuf[tmp ++] != dt_double_long_unsigned)
				errcnt++;
			tmp += gdw698Buf_double_long_unsigned(&pBuf[tmp],&pdsu->ddx.count[i],TD12);
		}

		//时间
		for(i=0;i<4;i++)
		{
			if (pBuf[tmp ++] != dt_double_long_unsigned)
				errcnt++;
			tmp += gdw698Buf_double_long_unsigned(&pBuf[tmp],&pdsu->ddx.accTime[i],TD12);
		}
		//最近一次断相起始时刻
		for(i=0;i<4;i++)
		{
			if (pBuf[tmp ++] != dt_double_long_unsigned)
				errcnt++;
			tmp += gdw698Buf_double_long_unsigned(&pBuf[tmp],&pdsu->ddx.sTime[i],TD12);
		}

		//最近一次断相结束时刻
		for(i=0;i<4;i++)
		{
			if (pBuf[tmp ++] != dt_double_long_unsigned)
				errcnt++;
			tmp += gdw698Buf_double_long_unsigned(&pBuf[tmp],&pdsu->ddx.eTime[i],TD12);
		}
		if(errcnt == 0)
		{
			pdsu->ddx.validflag = TRUE;
			return TRUE;
		}
	}
	pdsu->ddx.validflag = FALSE;
	memset(pdsu->buff,0,sizeof(pdsu->buff));
	return FALSE;
}

static BOOL csg_dbasebuf_syl_stat(uint8 *pBuf,uint32 datalen,DATA_SET_UNION *pdsu)
{
	uint16 tmp = 1;
	uint8 errcnt = 0,i;

	if (pBuf[tmp++] == 12)
	{
		for(i=0;i<4;i++)
		{
			if (pBuf[tmp ++] != dt_double_long_unsigned)
				errcnt++;
			tmp += gdw698Buf_double_long_unsigned(&pBuf[tmp],&pdsu->dsyl.count[i],TD12);
		}

		//时间
		for(i=0;i<4;i++)
		{
			if (pBuf[tmp ++] != dt_double_long_unsigned)
				errcnt++;
			tmp += gdw698Buf_double_long_unsigned(&pBuf[tmp],&pdsu->dsyl.accTime[i],TD12);
		}
		for(i=0;i<4;i++)
		{
			if (pBuf[tmp ++] != dt_double_long_unsigned)
				errcnt++;
			tmp += gdw698Buf_double_long_unsigned(&pBuf[tmp],&pdsu->dsyl.accEnergy[i],TD12);
		}
		if(errcnt == 0)
		{
			pdsu->dsyl.validflag = TRUE;
			return TRUE;
		}
	}
	pdsu->dsyl.validflag = FALSE;
	memset(pdsu->buff,0,sizeof(pdsu->buff));
	return FALSE;
}

static BOOL csg_dbasebuf_metstatus(uint8 *pBuf,uint32 datalen,DATA_SET_UNION *pdsu)
{
	uint16 tmp = 1;
	uint8 i,errcnt = 0;

	if ((pBuf[tmp] == 0x07) || (pBuf[tmp] == 0x09))
	{
		uint8 num = pBuf[tmp++];
		for(i=0; i<num; i++)
		{
			if (pBuf[tmp ++] != dt_long_unsigned)
				errcnt++;
			tmp += gdw698Buf_long_unsigned(&pBuf[tmp],&pdsu->dmetstat.status[i],TD12);
			pdsu->dmetstat.validflag |= (1<<i);
		}
		if(errcnt == 0)
		{
			return TRUE;
		}
	}
	pdsu->dmetstat.validflag = FALSE;
	memset(pdsu->buff,0,sizeof(pdsu->buff));
	return FALSE;
}
static BOOL csg_mincurv_statis_vol(uint8 *pBuf,uint32 datalen,DATA_SET_UNION *pdsu)
{
	uint16 tmp = 1;
	uint8 errcnt = 0;

	if (pBuf[tmp++] == 0x05)
	{
		if (pBuf[tmp ++] != dt_double_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_double_long_unsigned(&pBuf[tmp],&pdsu->dmst.timestamp,TD12);

		if (pBuf[tmp ++] != dt_long)
			errcnt++;
		tmp += gdw698Buf_long(&pBuf[tmp],(short*)&pdsu->dmst.cycle_duration,TD12);

		if (pBuf[tmp ++] != dt_long)
			errcnt++;
		tmp += gdw698Buf_long(&pBuf[tmp],(short*)&pdsu->dmst.avg_point_time,TD12);

		if (pBuf[tmp ++] != dt_long)
			errcnt++;
		tmp += gdw698Buf_long(&pBuf[tmp],(short*)&pdsu->dmst.total_points,TD12);

		if (pBuf[tmp ++] != dt_long)
			errcnt++;
		tmp += gdw698Buf_long(&pBuf[tmp],(short*)&pdsu->dmst.valid_points,TD12);

		if(errcnt == 0)
		{
			pdsu->dmst.validflag = TRUE;
			return TRUE;
		}
	}
	pdsu->dfluc.validflag = FALSE;
	memset(pdsu->buff,0,sizeof(pdsu->buff));
	return FALSE;
}

static BOOL csg_dbasebuf_ECDayDD(uint8* pBuf, uint32 datalen, DATA_SET_UNION* pdsu)
{
	uint16 tmp = 1;
	uint8 errcnt = 0;
	DATETIME_S dt;
	TTime tTime;
	if (pBuf[tmp++] == 0x05)
	{
		if (pBuf[tmp++] != dt_unsigned)
			errcnt++;
		pdsu->dECdd.byLen = pBuf[tmp++];
		if (pBuf[tmp++] != dt_datetime_s)
			errcnt++;
		tmp += gdw698buf_DATETIME_S(&pBuf[tmp], &dt, TD12);
		DATETIME_S_Time(&dt, &tTime, TD12);
		pdsu->dECdd.dwTime = Time2Min(&tTime);
		if (pBuf[tmp++] != dt_long64_unsigned)
			errcnt++;
		tmp += gdw698Buf_long64_unsigned(&pBuf[tmp], &pdsu->dECdd.EC_Quantity, TD12);
		if (pBuf[tmp++] != dt_double_long_unsigned)
			errcnt++;
		tmp += gdw698Buf_double_long_unsigned(&pBuf[tmp], &pdsu->dECdd.EC_Factor, TD12);
		if (pBuf[tmp++] != dt_long64_unsigned)
			errcnt++;
		tmp += gdw698Buf_long64_unsigned(&pBuf[tmp], &pdsu->dECdd.EC_DD, TD12);
		if (errcnt == 0)
		{
			pdsu->dECdd.validflag = TRUE;
			return TRUE;
		}
	}
	pdsu->dECdd.validflag = FALSE;
	memset(pdsu->buff, 0, sizeof(pdsu->buff));
	return FALSE;
}
static BOOL csg_dbasebuf_LOADIDF(uint8* pBuf, uint32 datalen, DATA_SET_UNION* pdsu)
{
	uint16 tmp = 1;
	uint8 errcnt = 0, i;
	DATETIME_S dt;
	TTime tTime;
	if (pBuf[tmp++] == 0x03)
	{
		if (pBuf[tmp++] != dt_unsigned)
			errcnt++;
		pdsu->dLoadIDF.byLen = pBuf[tmp++];
		if (pBuf[tmp++] != dt_datetime_s)
			errcnt++;
		tmp += gdw698buf_DATETIME_S(&pBuf[tmp], &dt, TD12);
		DATETIME_S_Time(&dt, &tTime, TD12);
		pdsu->dLoadIDF.dwTime = Time2Min(&tTime);
		if (pBuf[tmp++] != dt_array)
			errcnt++;
		if (pBuf[tmp++] != 0x06)
			errcnt++;
		for (i = 0; i < 6; i++)
		{
			if (pBuf[tmp++] != dt_structure)
				errcnt++;
			if (pBuf[tmp++] != 3)
				errcnt++;
			if (pBuf[tmp++] != dt_unsigned)
				errcnt++;
			pdsu->dLoadIDF.data[i].byType = pBuf[tmp++];
			if (pBuf[tmp++] != dt_double_long_unsigned)
				errcnt++;
			tmp += gdw698Buf_double_long_unsigned(&pBuf[tmp], &pdsu->dLoadIDF.data[i].dwLoadData, TD12);
			if (pBuf[tmp++] != dt_long_unsigned)
				errcnt++;
			tmp += gdw698Buf_long_unsigned(&pBuf[tmp], &pdsu->dLoadIDF.data[i].wLoadTime, TD12);
		}
		if (errcnt == 0)
		{
			pdsu->dLoadIDF.validflag = TRUE;
			return TRUE;
		}
	}
	pdsu->dLoadIDF.validflag = FALSE;
	memset(pdsu->buff, 0, sizeof(pdsu->buff));
	return FALSE;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : csg_dbasebuf_2_structdata
//	函数功能 : 对数据库存储的数据进行结构化处理
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月28日
//	返 回 值 : void
//	参数说明 : datatype - 数据类型 pBuf - 数据 datalen - 数据长度
//           : hData[OUT] - 输出结构体
///////////////////////////////////////////////////////////////
void csg_dbasebuf_2_structdata(uint8 byType,uint8 *pBuf,uint32 datalen,HPARA hData)
{
	DATA_SET_UNION *pdsu=(DATA_SET_UNION*)hData;
	uint16 tmp;

	if(pBuf[0] == dt_array)
	{
		switch(byType)
		{
		case MTP_CI:
		case MTP_DCI:
		case MTP_MCI:
		case MTP_HOUR_DD:
			csg_dbasebuf_energy(pBuf,datalen,pdsu);
			break;
		case MTP_HCI:
		case MTP_HDCI:
		case MTP_HMCI:
			csg_dbasebuf_hp_energy(pBuf,datalen,pdsu);
			break;
		case MTP_XL:
		case MTP_MXL:
			csg_dbasebuf_xl(pBuf,datalen,pdsu);
			break;
		case MTP_RR_VOL:
		case MTP_AI_VOL:
			csg_dbasebuf_voltage(pBuf,datalen,pdsu);
			break;
		case MTP_RR_CUR:
		case MTP_RR_IN:
		case MTP_AI_CUR:
		case MTP_AI_I0:
			csg_dbasebuf_current(pBuf,datalen,pdsu);
			break;
        case MTP_RR_PWR:
		case MTP_AI_PWR:
		case MTP_AI_XL:
			csg_dbasebuf_power(pBuf,datalen,pdsu);
			break;
		case MTP_RR_PF:
		case MTP_AI_PF:
			csg_dbasebuf_factor(pBuf,datalen,pdsu);
			break;
		case MTP_RR_ANG:
			csg_dbasebuf_phAng(pBuf,datalen,pdsu);
			break;
		case MTP_AI_EN2:
		case MTP_AI_EN4:
			csg_dbasebuf_curve_dd(pBuf,datalen,pdsu);
			break;
		case MTP_AI_HN2:
		case MTP_AI_HN4:
			csg_dbasebuf_curve_highdd(pBuf,datalen,pdsu);
			break;
		case MTP_RR_HZ:
			csg_dbasebuf_freq(pBuf,datalen,pdsu);
			break;
		case MTP_DXB:
		case MTP_MXB:
		case MTP_XB_ANG:
		case MTP_XB_PWR:
			csg_dbasebuf_harmonic(pBuf,datalen,pdsu);
			break;
		case MTP_METSTAT:
            csg_dbasebuf_metstatus(pBuf,datalen,pdsu);
			break;
#ifdef	PV_CTRL
		case MTP_RR_VOL_PV://云南光伏
			csg_dbasebuf_voltage_pv(pBuf,datalen,pdsu);
			break;
		case MTP_RR_CUR_PV:
			csg_dbasebuf_current_pv(pBuf,datalen,pdsu);
			break;
		case MTP_RR_PWR_PV:
			csg_dbasebuf_power_pv(pBuf,datalen,pdsu);
			break;
		case MTP_RR_PF_PV:
			csg_dbasebuf_factor_pv(pBuf,datalen,pdsu);
			break;
#endif
		default:
			break;
		}
	}
	else if (pBuf[0] == dt_structure)
	{
		switch(byType)
		{
		case MTP_VHG:
			csg_dbasebuf_volsta(pBuf,datalen,pdsu);
			break;
		case MTP_MM_CUR:
		case MTP_MM_PWR:
			csg_dbasebuf_mm_current(pBuf,datalen,pdsu);
			break;
		case MTP_MM_PF:
			csg_dbasebuf_mm_factor(pBuf,datalen,pdsu);
			break;
		case MTP_UB_VOL:
		case MTP_UB_CUR:
			csg_dbasebuf_unbal_sta(pBuf,datalen,pdsu);
			break;
		case MTP_DUB_CUR:
			csg_dbasebuf_frz_uabal_cur(pBuf,datalen,pdsu);
			break;
		case MTP_DUB_VOL:
		case MTP_MUB_VOL:
			csg_dbasebuf_frz_uabal_vol(pBuf,datalen,pdsu);
			break;
		case MTP_PF_ZONE:
			csg_dbasebuf_pfsta(pBuf,datalen,pdsu);
			break;
		case MTP_MM_CUR_EX:
			csg_dbasebuf_mm_current_ex(pBuf,datalen,pdsu);
			break;
		case MTP_DUB_CUR_EX:
			csg_dbasebuf_frz_uabal_cur_ex(pBuf,datalen,pdsu);
			break;
		case MTP_FREQ_STAT:
			csg_dbasebuf_frz_freq_stat(pBuf,datalen,pdsu);
			break;
		case MTP_ABER_STAT:
			csg_dbasebuf_aber_stat(pBuf,datalen,pdsu);
			break;
		case MTP_FLICK_STAT:
			csg_dbasebuf_flick_vol(pBuf,datalen,pdsu);
			break;
		case MTP_FLUC_STAT:
			csg_dbasebuf_fluc_vol(pBuf,datalen,pdsu);
			break;
		case MTP_ABER_STAT_EX:
			csg_dbasebuf_aber_stat_ex(pBuf,datalen,pdsu);
			break;
		case MTP_QUALITY_STAT:
			csg_dbasebuf_quality_stat(pBuf,datalen,pdsu);
			break;
		case MTP_DX_STAT:
			csg_dbasebuf_dx_stat(pBuf,datalen,pdsu);
			break;
		case MTP_SYL_STAT:
			csg_dbasebuf_syl_stat(pBuf,datalen,pdsu);
			break;
		case MTP_MINCUR_STAT:
			csg_mincurv_statis_vol(pBuf,datalen,pdsu);
			break;
		case MTP_EC_DD:
			csg_dbasebuf_ECDayDD(pBuf, datalen, pdsu);
			break;
		case MTP_LOADIDF://负荷辨识
			csg_dbasebuf_LOADIDF(pBuf, datalen, pdsu);
			break;
		default:
			{
				uint8 i;

				tmp=1;
				pdsu->d32.num = pBuf[tmp++];//zhangdong
				for (i=0;i<pdsu->d32.num;i++)
				{
					if(pBuf[tmp++] == dt_long_unsigned)
						tmp += gdw698Buf_long_unsigned(&pBuf[tmp],(uint16*)&pdsu->d32.data[i],TD12);
					else if (pBuf[tmp ++] == dt_double_long_unsigned)
						tmp += gdw698Buf_double_long_unsigned(&pBuf[tmp],&pdsu->d32.data[i],TD12);
					else if(pBuf[tmp ++] == dt_unsigned)
						tmp += gdw698Buf_unsigned(&pBuf[tmp],(uint8 *)&pdsu->d32.data[i],TD12);
					else if(pBuf[tmp ++] == dt_double_long)
						tmp += gdw698Buf_double_long(&pBuf[tmp],(int32*)&pdsu->d32.data[i],TD12);
					else if(pBuf[tmp ++] == dt_long)
						tmp += gdw698Buf_long(&pBuf[tmp],(short *)&pdsu->d32.data[i],TD12);
					else if(pBuf[tmp ++] == dt_Integer)
						tmp += gdw698Buf_Integer(&pBuf[tmp],(char *)&pdsu->d32.data[i],TD12);
					else
						pdsu->d32.data[i] = 0;
				}
			}
			break;
		}
	}
	else if(pBuf[0] == dt_datetime_s)
	{
		DATETIME_S dtime;

		gdw698buf_DATETIME_S(&pBuf[1],&dtime,TD12);
		switch(byType)
		{
		case MTP_DTM:
			pdsu->commont.valid = 1;
			pdsu->commont.len = 5;
			pdsu->commont.data[0] = Bin2Bcd(dtime.minute);
            pdsu->commont.data[1] = Bin2Bcd(dtime.hour);
			pdsu->commont.data[2] = Bin2Bcd(dtime.day);
			pdsu->commont.data[3] = Bin2Bcd(dtime.month);
			pdsu->commont.data[4] = Bin2Bcd((uint8)(dtime.year-2000));
			break;
		case MTP_DATE:
			pdsu->commont.valid = 1;
			pdsu->commont.len = 4;
			pdsu->commont.data[0] = Bin2Bcd(dtime.week);
			pdsu->commont.data[1] = Bin2Bcd(dtime.day);
			pdsu->commont.data[2] = Bin2Bcd(dtime.month);
			pdsu->commont.data[3] = Bin2Bcd((uint8)(dtime.year-2000));
			break;
		case MTP_TIME:
			pdsu->commont.valid = 1;
			pdsu->commont.len = 3;
			pdsu->commont.data[0] = Bin2Bcd(dtime.second);
			pdsu->commont.data[1] = Bin2Bcd(dtime.minute);
            pdsu->commont.data[2] = Bin2Bcd(dtime.hour);
			break;
		case MTP_DTTM:
			pdsu->commont.valid = 1;
			pdsu->commont.len = 7;
			pdsu->commont.data[0] = Bin2Bcd(dtime.second);
			pdsu->commont.data[1] = Bin2Bcd(dtime.minute);
            pdsu->commont.data[2] = Bin2Bcd(dtime.hour);
			pdsu->commont.data[3] = Bin2Bcd(dtime.week);
			pdsu->commont.data[4] = Bin2Bcd(dtime.day);
			pdsu->commont.data[5] = Bin2Bcd(dtime.month);
			pdsu->commont.data[6] = Bin2Bcd((uint8)(dtime.year-2000));
			break;
		default:
			break;
		}
	}
	else if(pBuf[0] == dt_octet_str)
	{//直接拷贝原始数据
		uint32 size;
		uint8 len=1;

		pdsu->commont.valid = 1;
		len += gdw698Buf_Num(&pBuf[len],&size,TD12);
		pdsu->commont.len = (uint8)min(sizeof(pdsu->commont.data),size);
		memcpy(pdsu->commont.data,&pBuf[len],pdsu->commont.len);
	}
}

BOOL mpReadCurvData(uint16 wMPNo,uint8 byType,TTime *pTime,uint32 dwID,HPARA hData)
{
//	uint32 dwTime=Time2Min(pTime);
	uint16 len;
	uint8 *pBuf = NULL;

#ifdef FUNC_MINUTE_CJ
    if(HIWORD(dwID) == 0x0612)
	{//广州分钟采集，先检查内存
		uint8 curveBuf[64] = {0};

        len = getMinuteData(wMPNo,Time2Min(pTime),LHBYTE(dwID),curveBuf);
		if(len)
		{
			csg_dbasebuf_2_structdata(byType,curveBuf,len,hData);
			return TRUE;
		}
	}
#endif

	pBuf = (uint8 *)cache_getTimeRecord(wMPNo,Time2Sec(pTime),dwID,&len);
	if(pBuf)
	{
		csg_dbasebuf_2_structdata(byType,pBuf,len,hData);
#if (MUSER != MAR_HAI_NAN)
		//交采相位曲线正向序，特殊处理
		if ((dwID == 0x0207FF00) && (wMPNo==0))
		{
			DATA_SET_UNION *pdsu=(DATA_SET_UNION*)hData;
			if (pdsu->dpht.validflag  & (1<<1))
			{
				pdsu->dpht.ph_vale[1] =  (uint16)(3600-pdsu->dpht.ph_vale[1]);	//转为逆向序
			}
			if (pdsu->dpht.validflag  & (1<<2))
			{
				pdsu->dpht.ph_vale[2] =  (uint16)(3600-pdsu->dpht.ph_vale[2]);	//转为逆向序
			}
		}
#endif
		return TRUE;
	}
	return FALSE;
}

BOOL mpReadRealData(uint16 wMPNo,uint8 byType,uint32 dwID,HPARA hData)
{
	uint8 *pstr = gdw698_malloc(2048);

	CHECKPTR(pstr,FALSE);

	if(db_ReadNormalData(wMPNo,0x0C,dwID,pstr,2048))
	{
		DBC_READDATA_RESP_T *presp = (DBC_READDATA_RESP_T*)pstr;
		if(presp->arrynum)
		{
			if(presp->dataitem.datalen)
				csg_dbasebuf_2_structdata(byType,presp->dataitem.databuf,presp->dataitem.datalen,hData);
			gdw698_free(pstr);
			return TRUE;
		}
	}
	gdw698_free(pstr);
	return FALSE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : mpReadDData
//	函数功能 : 测量点日冻结数据
//	处理过程 :
//	备    注 :
//	作    者 : Administrator
//	时    间 : 2011年5月27日
//	返 回 值 : BOOL
//	参数说明 : uint16 wMPNo,uint8 byType,TTime *pTime,
//				uint32 dwNo,uint32 *pData
///////////////////////////////////////////////////////////////
BOOL mpReadDData(uint16 wMPNo,uint8 byType,TTime *pTime,uint32 dataid,uint32 *pData)
{
	uint32 dwTime;
	uint16 len;
	uint8 *pBuf = NULL;

	dwTime=Time2Min(pTime);
	pBuf = (uint8 *)cache_getTimeRecord(wMPNo,dwTime*60,dataid,&len);
	if(pBuf)
	{
		csg_dbasebuf_2_structdata(byType,pBuf,len,pData);
		return TRUE;
	}
	return FALSE;
}

BOOL mpReadStepDCI(uint16 wMPNo,TTime *pTime,uint32 dwNo,uint32 *pCI)
{
uint32 dwTime=(Time2Min(pTime)/1440)*1440;
uint32 dwCI,dwOldCI;
int32 nDD;
TTime Time;

	if(!mpReadDData(wMPNo,MTP_CI,pTime,dwNo,&dwCI))
		return FALSE;
	Min2Time(dwTime-1440,&Time);
	if(!mpReadDData(wMPNo,MTP_CI,&Time,dwNo,&dwOldCI))
		return FALSE;
	nDD	= (int32)(dwCI-dwOldCI);
	if(nDD < 0)
	{
		*pCI = 0;
		return FALSE;
	}
	*pCI = (uint32)nDD;

	return TRUE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : mpReadMData
//	函数功能 : 读历史月冻结数据
//	处理过程 :
//	备    注 :
//	作    者 : jiangjy
//	时    间 : 2015年4月17日
//	返 回 值 : BOOL
//	参数说明 : uint16 wMPNo,
//				uint8 byType,
//				TTime *pTime,
//				uint32 dwNo,
//				uint32 *pData
///////////////////////////////////////////////////////////////
BOOL mpReadMData(uint16 wMPNo,uint8 byType,TTime *pTime,uint32 dataid,uint32 *pData)
{
//	TTime tTime;
//	uint32 dwTime=Time2Min(pTime);
	uint16 len;
	uint8 *pBuf = NULL;

// 	Min2Time(dwTime,&tTime);
// 	if(tTime.Mon == 12)
// 	{
// 		tTime.Mon=1;
// 		tTime.wYear++;
// 	}
// 	else
// 		tTime.Mon++;
// 	tTime.Day  = 1;
// 	tTime.Hour = 0;
// 	tTime.Min  = 0;
// 	tTime.Sec  = 0;

	pBuf = (uint8 *)cache_getTimeRecord(wMPNo,Time2Sec(pTime),dataid,&len);
	if(pBuf)
	{
		csg_dbasebuf_2_structdata(byType,pBuf,len,pData);
		return TRUE;
	}
	return FALSE;
}

BOOL mpReadPhaseDData(uint16 wMPNo,TTime *tTime,uint8 *pPhase,uint8 *pType)
{
TPhaseInfoCtrl *pPhaseInfo = pGetPhaseInfoCtrl();
uint8 TmpAddr[6]={0};
uint16 i;

	CHECKPTR(pPhaseInfo,FALSE);
	csg_mp_info(wMPNo,&TmpAddr[0],NULL,NULL);
	InvertBuf(6,TmpAddr);
	for(i=0;i<pPhaseInfo->nodeNum;i++)
	{
		if(memcmp(TmpAddr,pPhaseInfo->phaseArray[i].nodeAddr,6) == 0)
		{
			memcpy(pPhase,&pPhaseInfo->phaseArray[i].nodePhase[0],1);
			memcpy(pType,&pPhaseInfo->phaseArray[i].nodePhase[1],1);
			return TRUE;
		}
	}
	memcpy(pPhase,&pPhaseInfo->phaseArray[wMPNo].nodePhase[0],1);
	memcpy(pType,&pPhaseInfo->phaseArray[wMPNo].nodePhase[1],1);
	return TRUE;
}

BOOL mpReadAssetData(uint16 wMPNo,TTime *tTime,uint8 *pData)
{
TNodeAsset *pNodeInfo = pGetNodeInfoCtrl();
uint8 byIndex;

	CHECKPTR(pNodeInfo,FALSE);

	if (wMPNo < CSG_MAX_MP_NUM)
	{
		byIndex = 0;

		memcpy(&pData[byIndex],pNodeInfo->tNodeArry[wMPNo].szAssetCode,32);		//模块资产编号
		byIndex += 32;

		memcpy(&pData[byIndex],pNodeInfo->tNodeArry[wMPNo].szFac,2);			//厂商代码
		byIndex += 2;

		memcpy(&pData[byIndex],pNodeInfo->tNodeArry[wMPNo].byVer,2);			//软件版本信息（ 模块）
		byIndex += 2;

		pData[byIndex] = pNodeInfo->tNodeArry[wMPNo].bybootVer;					//Bootloader 版本号
		byIndex += 1;

		memcpy(&pData[byIndex],pNodeInfo->tNodeArry[wMPNo].szChip,2);			//芯片厂商代码
		byIndex += 2;

		memcpy(&pData[byIndex],pNodeInfo->tNodeArry[wMPNo].bySVerTime_M,3);		//固件发布日期（ 模块）
		byIndex += 3;

		memcpy(&pData[byIndex],pNodeInfo->tNodeArry[wMPNo].byMainAddr_M,6);		//模块出厂 MAC 地址
		byIndex += 6;

		memcpy(&pData[byIndex],pNodeInfo->tNodeArry[wMPNo].byHVer_M,2);			//硬件版本信息（ 模块）
		byIndex += 2;

		memcpy(&pData[byIndex],pNodeInfo->tNodeArry[wMPNo].byHVerTime_M,3);		//硬件发布日期（ 模块）
		byIndex += 3;

		memcpy(&pData[byIndex],pNodeInfo->tNodeArry[wMPNo].bySVer_C,2);			//软件版本号（ 芯片）
		byIndex += 2;

		memcpy(&pData[byIndex],pNodeInfo->tNodeArry[wMPNo].bySVerTime_C,3);		//软件发布日期（ 芯片）
		byIndex += 3;

		memcpy(&pData[byIndex],pNodeInfo->tNodeArry[wMPNo].byHVer_C,2);			//硬件版本号（ 芯片）
		byIndex += 2;

		memcpy(&pData[byIndex],pNodeInfo->tNodeArry[wMPNo].byHVerTime_C,3);		//硬件发布日期（ 芯片）
		byIndex += 3;

		memcpy(&pData[byIndex],pNodeInfo->tNodeArry[wMPNo].byYVer,2);			//应用程序版本号
		byIndex += 2;

		return TRUE;
	}
	else
		return FALSE;
}
