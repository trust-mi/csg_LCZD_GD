///////////////////////////////////////////////////////////////
//	文 件 名 :JcPowFacStat.c
//	文件功能 :交采功率因数极值统计
//	作    者 :张顺
//	创建时间 :2024年4月18日
//	项目名称 :Apps
//	操作系统 : 
//	备    注 :
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_jc.h"
#include "SdataCenter.h"
static const char *ImbStatFile = FOLDER_DATA_PATH"MyImbStat.dat";
static tIMBSTAT MyImbStat;

/* 加载默认不平衡度阈值参数 */
void Load_Default_Imb_Para(TMeterPara *pPara)
{
	pPara->VolImbPara.UpImb	= (uint16)(1.03f * 100);

	if (pGetPara()->stdVolt == 1000)
		pPara->CurImbPara.UpImb	= (uint16)(0.3f * 100);
	else
		pPara->CurImbPara.UpImb	= (uint16)(0.5f * 100);
}

void Sync_dbCenter_Imb_Para_To_RAM(uint32 dwOad)
{
	uint8 Buf[512];
	TMeterPara *pPara = pGetPara();
	DBC_READDATA_RESP_T *pNormal;
	DBC_READDATA_T dbRd;
	uint16 wTmp;

	pNormal = (DBC_READDATA_RESP_T *)Buf;
	if ((dwOad == 0xE080010F) || (dwOad == 0))
	{
		SET_DBC_ReadData_T(&dbRd,0,0x04,0xE080010F);
		if (dataCenter_ReadNormalData(&dbRd,Buf,sizeof(Buf)))
		{		
			if (pNormal->dataitem.datalen)
			{
				wTmp = (uint16)((Bcd2Bin(pNormal->dataitem.databuf[0])+Bcd2Bin(pNormal->dataitem.databuf[1])*100));
				pPara->CurImbPara.UpImb = wTmp;

				wTmp = (uint16)((Bcd2Bin(pNormal->dataitem.databuf[20])+Bcd2Bin(pNormal->dataitem.databuf[21])*100));
				pPara->VolImbPara.UpImb = wTmp;
			}
		}
	}
}

static void _Task_ImbStat(uint32 sec_now,BOOL bRecMM)
{
uint8 byChange;
uint16 Imb;
uint32 dwTmp;
uint32 dwDiff;
uint32 dwMaxTime;
TTime tNowTime;
TTime tTime;
BOOL bRc;
	
	if (MyImbStat.dwLastSaveTime == 0)
		MyImbStat.dwLastSaveTime = (uint32)(sec_now/86400*86400);
	else if (MyImbStat.dwLastSaveTime > sec_now)
	{
		MyImbStat.wVolDayStaCnt = 0;
		memset(&MyImbStat.tVolImbDaySta,0,sizeof(tIMBSTATINFO));
		Set_Data_To_JC_Dbase(JC_DBASE_VOL_IMB_STAT_DAY, (void *)&MyImbStat.tVolImbDaySta,sizeof(tIMBSTATINFO));
		
		MyImbStat.wCurDayStaCnt = 0;
		memset(&MyImbStat.tCurImbDaySta,0,sizeof(tIMBSTATINFO));
		Set_Data_To_JC_Dbase(JC_DBASE_CUR_IMB_STAT_DAY, (void *)&MyImbStat.tCurImbDaySta,sizeof(tIMBSTATINFO));

		Sec2Time(sec_now,&tNowTime);
		Sec2Time(MyImbStat.dwLastSaveTime,&tTime);
		if ((tNowTime.wYear!=tTime.wYear) || (tNowTime.Mon!=tTime.Mon))
		{
			MyImbStat.wVolMonStaCnt = 0;
			memset(&MyImbStat.tVolImbMonSta,0,sizeof(tPFSTATINFO));
			Set_Data_To_JC_Dbase(JC_DBASE_VOL_IMB_STAT_MON, (void *)&MyImbStat.tVolImbMonSta,sizeof(tIMBSTATINFO));
			
			MyImbStat.wCurMonStaCnt = 0;
			memset(&MyImbStat.tCurImbMonSta,0,sizeof(tPFSTATINFO));
			Set_Data_To_JC_Dbase(JC_DBASE_CUR_IMB_STAT_MON, (void *)&MyImbStat.tCurImbMonSta,sizeof(tIMBSTATINFO));			
		}

		MyImbStat.dwLastSaveTime = (uint32)(sec_now/86400*86400);
	}

	dwTmp = (uint32)(sec_now-MyImbStat.dwLastSaveTime);
	if(dwTmp >= 86400)
	{
		SaveImbStatic(sec_now,0x50040200);

		MyImbStat.wVolDayStaCnt = 0;
		memset(&MyImbStat.tVolImbDaySta,0,sizeof(tIMBSTATINFO));
		Set_Data_To_JC_Dbase(JC_DBASE_VOL_IMB_STAT_DAY, (void *)&MyImbStat.tVolImbDaySta,sizeof(tIMBSTATINFO));
		
		MyImbStat.wCurDayStaCnt = 0;
		memset(&MyImbStat.tCurImbDaySta,0,sizeof(tIMBSTATINFO));
		Set_Data_To_JC_Dbase(JC_DBASE_CUR_IMB_STAT_DAY, (void *)&MyImbStat.tCurImbDaySta,sizeof(tIMBSTATINFO));

		Sec2Time(sec_now,&tNowTime);
		Sec2Time(MyImbStat.dwLastSaveTime,&tTime);
		if ((tNowTime.wYear!=tTime.wYear) || (tNowTime.Mon!=tTime.Mon))
		{
			if (tNowTime.Day == 1)
				SaveImbStatic(sec_now,0x50060200);

			MyImbStat.wVolMonStaCnt = 0;
			memset(&MyImbStat.tVolImbMonSta,0,sizeof(tPFSTATINFO));
			Set_Data_To_JC_Dbase(JC_DBASE_VOL_IMB_STAT_MON, (void *)&MyImbStat.tVolImbMonSta,sizeof(tIMBSTATINFO));
			
			MyImbStat.wCurMonStaCnt = 0;
			memset(&MyImbStat.tCurImbMonSta,0,sizeof(tPFSTATINFO));
			Set_Data_To_JC_Dbase(JC_DBASE_CUR_IMB_STAT_MON, (void *)&MyImbStat.tCurImbMonSta,sizeof(tIMBSTATINFO));			
		}
		MyImbStat.dwLastSaveTime = (uint32)(sec_now/86400*86400);
	}

	if(bRecMM)
	{
		if (MyImbStat.dwLastStatTime == 0)
			MyImbStat.dwLastStatTime = (uint32)(sec_now/60*60);
		else if (MyImbStat.dwLastStatTime > sec_now)
			MyImbStat.dwLastStatTime = (uint32)(sec_now/60*60);

		dwDiff = (uint32)(sec_now-MyImbStat.dwLastStatTime);
		if (dwDiff >= 60)
		{
			bRc = TRUE;
			MyImbStat.dwLastStatTime = (uint32)(sec_now/60*60);			
			dwDiff /= 60;
		}
		else
			bRc = FALSE;

		byChange = 0;
 		Get_Data_From_JC_Dbase(JC_DBASE_MMXU_U_UNBALANCE_WORDx1,(void *)&Imb,NULL);

		if ((Imb<MyImbStat.tVolImbDaySta.minVal) || (MyImbStat.tVolImbDaySta.minValTime==0))
		{
			MyImbStat.tVolImbDaySta.minVal = Imb;
			MyImbStat.tVolImbDaySta.minValTime = sec_now;
			byChange |= BIT0;
		}
		if ((Imb>MyImbStat.tVolImbDaySta.maxVal) || (MyImbStat.tVolImbDaySta.maxValTime==0))
		{
			MyImbStat.tVolImbDaySta.maxVal = Imb;
			MyImbStat.tVolImbDaySta.maxValTime = sec_now;
			byChange |= BIT0;
		}

		if (bRc)
		{
			dwTmp = (uint32)(MyImbStat.tVolImbDaySta.avgVal*MyImbStat.wVolDayStaCnt);
			dwTmp += Imb;
			MyImbStat.wVolDayStaCnt += 1;
			MyImbStat.tVolImbDaySta.avgVal = (uint16)(dwTmp/MyImbStat.wVolDayStaCnt);		

			if (Imb > pGetPara()->VolImbPara.UpImb)
				MyImbStat.tVolImbDaySta.upMins += (uint16)dwDiff;

			MyImbStat.tVolImbDaySta.runMins += (uint16)dwDiff;
			if(MyImbStat.tVolImbDaySta.runMins > 1440)
				MyImbStat.tVolImbDaySta.runMins = 1440;
			
			if (MyImbStat.tVolImbDaySta.upMins > MyImbStat.tVolImbDaySta.runMins)
				MyImbStat.tVolImbDaySta.upMins = MyImbStat.tVolImbDaySta.runMins;

			byChange |= BIT0;

#if(MOS_MSVC)				
			Trace("电压[Day] Imb:%u Min:%u Max:%u Avg:%u Cnt:%u Limt:%u RunMin:%u UpMin:%u",Imb,
				MyImbStat.tVolImbDaySta.minVal,
				MyImbStat.tVolImbDaySta.maxVal,
				MyImbStat.tVolImbDaySta.avgVal,
				MyImbStat.wVolDayStaCnt,
				pGetPara()->VolImbPara.UpImb,
				MyImbStat.tVolImbDaySta.runMins,
				MyImbStat.tVolImbDaySta.upMins);
#endif
		}
		else
		{
#if(MOS_MSVC)				
			Trace("电压[Day] Imb:%u Min:%u Max:%u",Imb,MyImbStat.tVolImbDaySta.minVal,MyImbStat.tVolImbDaySta.maxVal);
#endif			
		}

		if ((Imb<MyImbStat.tVolImbMonSta.minVal) || (MyImbStat.tVolImbMonSta.minValTime==0))
		{
			MyImbStat.tVolImbMonSta.minVal = Imb;
			MyImbStat.tVolImbMonSta.minValTime = sec_now;
			byChange |= BIT1;
		}
		if ((Imb>MyImbStat.tVolImbMonSta.maxVal) || (MyImbStat.tVolImbMonSta.maxValTime==0))
		{
			MyImbStat.tVolImbMonSta.maxVal = Imb;
			MyImbStat.tVolImbMonSta.maxValTime = sec_now;
			byChange |= BIT1;
		}

		if (bRc)
		{
			dwTmp = (uint32)(MyImbStat.tVolImbMonSta.avgVal*MyImbStat.wVolMonStaCnt);
			dwTmp += Imb;
			MyImbStat.wVolMonStaCnt += 1;
			MyImbStat.tVolImbMonSta.avgVal = (uint16)(dwTmp/MyImbStat.wVolMonStaCnt);			

			Sec2Time(sec_now,&tTime);
			dwMaxTime = GetMonMins(&tTime);

			if (Imb > pGetPara()->VolImbPara.UpImb)
				MyImbStat.tVolImbMonSta.upMins += (uint16)dwDiff;

			MyImbStat.tVolImbMonSta.runMins += (uint16)dwDiff;
			if(MyImbStat.tVolImbMonSta.runMins > (uint16)dwMaxTime)
				MyImbStat.tVolImbMonSta.runMins = (uint16)dwMaxTime;
			
			if (MyImbStat.tVolImbDaySta.upMins > MyImbStat.tVolImbMonSta.runMins)
				MyImbStat.tVolImbMonSta.upMins = MyImbStat.tVolImbMonSta.runMins;
			
			byChange |= BIT1;
#if(MOS_MSVC)				
			Trace("电压[Mon] Imb:%u Min:%u Max:%u Avg:%u Cnt:%u Limt:%u RunMin:%u UpMin:%u",Imb,
				MyImbStat.tVolImbMonSta.minVal,
				MyImbStat.tVolImbMonSta.maxVal,
				MyImbStat.tVolImbMonSta.avgVal,
				MyImbStat.wVolMonStaCnt,
				pGetPara()->VolImbPara.UpImb,
				MyImbStat.tVolImbMonSta.runMins,
				MyImbStat.tVolImbMonSta.upMins);
#endif
		}
		else
		{
#if(MOS_MSVC)				
			Trace("电压[Mon] Imb:%u Min:%u Max:%u",Imb,MyImbStat.tVolImbMonSta.minVal,MyImbStat.tVolImbMonSta.maxVal);
#endif			
		}

		Get_Data_From_JC_Dbase(JC_DBASE_MMXU_I_UNBALANCE_WORDx1,(void *)&Imb,NULL);
		if ((Imb<MyImbStat.tCurImbDaySta.minVal) || (MyImbStat.tCurImbDaySta.minValTime==0))
		{
			MyImbStat.tCurImbDaySta.minVal = Imb;
			MyImbStat.tCurImbDaySta.minValTime = sec_now;
			byChange |= BIT2;
		}
		if ((Imb>MyImbStat.tCurImbDaySta.maxVal) || (MyImbStat.tCurImbDaySta.maxValTime==0))
		{
			MyImbStat.tCurImbDaySta.maxVal = Imb;
			MyImbStat.tCurImbDaySta.maxValTime = sec_now;
			byChange |= BIT2;
		}

#if(MOS_MSVC)				
		Trace("电流[Day] Imb:%u Min:%u Max:%u",Imb,MyImbStat.tCurImbDaySta.minVal,MyImbStat.tCurImbDaySta.maxVal);
#endif

		if (bRc)
		{
			dwTmp = (uint32)(MyImbStat.tCurImbDaySta.avgVal*MyImbStat.wCurDayStaCnt);
			dwTmp += Imb;
			MyImbStat.wCurDayStaCnt += 1;
			MyImbStat.tCurImbDaySta.avgVal = (uint16)(dwTmp/MyImbStat.wCurDayStaCnt);			

			if (Imb > pGetPara()->CurImbPara.UpImb)
				MyImbStat.tCurImbDaySta.upMins += (uint16)dwDiff;

			MyImbStat.tCurImbDaySta.runMins += (uint16)dwDiff;
			if(MyImbStat.tCurImbDaySta.runMins > 1440)
				MyImbStat.tCurImbDaySta.runMins = 1440;
			
			if (MyImbStat.tCurImbDaySta.upMins > MyImbStat.tCurImbDaySta.runMins)
				MyImbStat.tCurImbDaySta.upMins = MyImbStat.tCurImbDaySta.runMins;

			byChange |= BIT2;

#if(MOS_MSVC)				
			Trace("电流[Day] Imb:%u Min:%u Max:%u Avg:%u Cnt:%u Limt:%u RunMin:%u UpMin:%u",Imb,
				MyImbStat.tCurImbDaySta.minVal,
				MyImbStat.tCurImbDaySta.maxVal,
				MyImbStat.tCurImbDaySta.avgVal,
				MyImbStat.wCurDayStaCnt,
				pGetPara()->CurImbPara.UpImb,
				MyImbStat.tCurImbDaySta.runMins,
				MyImbStat.tCurImbDaySta.upMins);
#endif
		}

		if ((Imb<MyImbStat.tCurImbMonSta.minVal) || (MyImbStat.tCurImbMonSta.minValTime==0))
		{
			MyImbStat.tCurImbMonSta.minVal = Imb;
			MyImbStat.tCurImbMonSta.minValTime = sec_now;
			byChange |= BIT3;
		}
		if ((Imb>MyImbStat.tCurImbMonSta.maxVal) || (MyImbStat.tCurImbMonSta.maxValTime==0))
		{
			MyImbStat.tCurImbMonSta.maxVal = Imb;
			MyImbStat.tCurImbMonSta.maxValTime = sec_now;
			byChange |= BIT3;
		}
#if(MOS_MSVC)				
		Trace("电流[Mon] Imb:%u Min:%u Max:%u",Imb,MyImbStat.tCurImbMonSta.minVal,MyImbStat.tCurImbMonSta.maxVal);
#endif
		if (bRc)
		{
			dwTmp = (uint32)(MyImbStat.tCurImbMonSta.avgVal*MyImbStat.wCurMonStaCnt);
			dwTmp += Imb;
			MyImbStat.wCurMonStaCnt += 1;
			MyImbStat.tCurImbMonSta.avgVal = (uint16)(dwTmp/MyImbStat.wCurMonStaCnt);

			if (Imb > pGetPara()->CurImbPara.UpImb)
				MyImbStat.tCurImbMonSta.upMins += (uint16)dwDiff;

			MyImbStat.tCurImbMonSta.runMins += (uint16)dwDiff;
			if(MyImbStat.tCurImbMonSta.runMins > 1440)
				MyImbStat.tCurImbMonSta.runMins = 1440;
			
			if (MyImbStat.tCurImbMonSta.upMins > MyImbStat.tCurImbMonSta.runMins)
				MyImbStat.tCurImbMonSta.upMins = MyImbStat.tCurImbMonSta.runMins;

			byChange |= BIT3;

#if(MOS_MSVC)				
			Trace("电流[Mon] Imb:%u Min:%u Max:%u Avg:%u Cnt:%u Limt:%u RunMin:%u UpMin:%u",Imb,
				MyImbStat.tCurImbMonSta.minVal,
				MyImbStat.tCurImbMonSta.maxVal,
				MyImbStat.tCurImbMonSta.avgVal,
				MyImbStat.wCurMonStaCnt,
				pGetPara()->CurImbPara.UpImb,
				MyImbStat.tCurImbMonSta.runMins,
				MyImbStat.tCurImbMonSta.upMins);
#endif
		}
	}

	if(byChange & BIT0)
		Set_Data_To_JC_Dbase(JC_DBASE_VOL_IMB_STAT_DAY, (void *)&MyImbStat.tVolImbDaySta,sizeof(tIMBSTATINFO));
	
	if(byChange & BIT1)
		Set_Data_To_JC_Dbase(JC_DBASE_VOL_IMB_STAT_MON, (void *)&MyImbStat.tVolImbMonSta,sizeof(tIMBSTATINFO));

	if(byChange & BIT2)
		Set_Data_To_JC_Dbase(JC_DBASE_CUR_IMB_STAT_DAY, (void *)&MyImbStat.tCurImbDaySta,sizeof(tIMBSTATINFO));
	
	if(byChange & BIT3)
		Set_Data_To_JC_Dbase(JC_DBASE_CUR_IMB_STAT_MON, (void *)&MyImbStat.tCurImbMonSta,sizeof(tIMBSTATINFO));
}

/*
	不平衡度越限统计任务(秒任务)
*/
void Task_ImbStat(uint32 sec_now)
{
	_Task_ImbStat(sec_now,TRUE);
}

void ResetImbStat(void)
{
	MyImbStat.wVolDayStaCnt = 0;
	memset(&MyImbStat.tVolImbDaySta,0,sizeof(tIMBSTATINFO));
	Set_Data_To_JC_Dbase(JC_DBASE_VOL_IMB_STAT_DAY, (void *)&MyImbStat.tVolImbDaySta,sizeof(tIMBSTATINFO));

	MyImbStat.wVolMonStaCnt = 0;
	memset(&MyImbStat.tVolImbMonSta,0,sizeof(tIMBSTATINFO));
	Set_Data_To_JC_Dbase(JC_DBASE_VOL_IMB_STAT_MON, (void *)&MyImbStat.tVolImbMonSta,sizeof(tIMBSTATINFO));

	MyImbStat.wCurDayStaCnt = 0;
	memset(&MyImbStat.tCurImbDaySta,0,sizeof(tIMBSTATINFO));
	Set_Data_To_JC_Dbase(JC_DBASE_CUR_IMB_STAT_DAY, (void *)&MyImbStat.tCurImbDaySta,sizeof(tIMBSTATINFO));

	MyImbStat.wCurMonStaCnt = 0;
	memset(&MyImbStat.tCurImbMonSta,0,sizeof(tIMBSTATINFO));
	Set_Data_To_JC_Dbase(JC_DBASE_CUR_IMB_STAT_MON, (void *)&MyImbStat.tCurImbMonSta,sizeof(tIMBSTATINFO));
}

void Hook_Save_Imb_Stat_Dat(void)
{
	Safe_Write_Stat_Dat_To_FS(ImbStatFile, (uint8 *)&MyImbStat, sizeof(tIMBSTAT));
}

void PowerUp_Imb_Stat_Dat(void)
{
	if(Safe_Read_Stat_Dat_From_FS(ImbStatFile, (uint8 *)&MyImbStat, sizeof(tIMBSTAT)) == FALSE)
	{
		memset(&MyImbStat, 0x00, sizeof(tIMBSTAT));
		Trace("Read File %s Fail",ImbStatFile);
	}
}