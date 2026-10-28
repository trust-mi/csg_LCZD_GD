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
static const char *PfSecStatFile = FOLDER_DATA_PATH"MyPfSecStat.dat";
static tPFSECSTAT MyPfSecStat;

/* 加载默认功率因数区段参数 */
void Load_Default_Pf_Sec_Para(TMeterPara *pPara)
{
	uint8 byI;
	for (byI=1;byI<=ArraySize(pPara->PfSecPara.Pf);byI++)
	{
		pPara->PfSecPara.Pf[byI-1] = (uint16)(0.1f*1000*byI);
	}
}

void Sync_dbCenter_Pf_Sec_Para_To_RAM(uint32 dwOad)
{
	uint8 Buf[512];
	TMeterPara *pPara = pGetPara();
	DBC_READDATA_RESP_T *pNormal;
	DBC_READDATA_T dbRd;
	uint16 wTmp;
	uint8 byI;

	pNormal = (DBC_READDATA_RESP_T *)Buf;
	if ((dwOad == 0xE0800205) || (dwOad == 0))
	{
		SET_DBC_ReadData_T(&dbRd,0,0x04,0xE0800205);
		if (dataCenter_ReadNormalData(&dbRd,Buf,sizeof(Buf)))
		{
			if (pNormal->dataitem.datalen)
			{
				for (byI=0;byI<ArraySize(pPara->PfSecPara.Pf);byI++)
				{
					wTmp = (uint16)((Bcd2Bin(pNormal->dataitem.databuf[byI*sizeof(uint16)])+Bcd2Bin(pNormal->dataitem.databuf[byI*sizeof(uint16)+1])*100));
					pPara->PfSecPara.Pf[byI] = wTmp;
				}
			}
		}
	}
}

static void _Task_PfSecStat(uint32 sec_now,BOOL bRecMM)
{
uint8 byPh;
uint8 byInd;
int16 Pf[PH_NUM+1];
uint32 dwTmp;
uint32 dwDiff;
uint32 dwMaxTime;
TMeterPara *pPara;
TTime tNowTime;
TTime tTime;

	pPara = pGetPara();
	if (MyPfSecStat.dwLastSaveTime == 0)
		MyPfSecStat.dwLastSaveTime = (uint32)(sec_now/86400*86400);
	else if (MyPfSecStat.dwLastSaveTime > sec_now)
	{
		for (byPh=0;byPh<(uint8)(PH_NUM+1);byPh++)
		{
			memset(&MyPfSecStat.tDaySecSta[byPh],0,sizeof(tSECSTATINFO));
			Set_Data_To_JC_Dbase((uint8)(JC_DBASE_PF_A_SEC_STAT_DAY+byPh), (void *)&MyPfSecStat.tDaySecSta[byPh],sizeof(tSECSTATINFO));
		}
		
		Sec2Time(sec_now,&tNowTime);
		Sec2Time(MyPfSecStat.dwLastSaveTime,&tTime);
		if ((tNowTime.wYear!=tTime.wYear) || (tNowTime.Mon!=tTime.Mon))
		{			
			for (byPh=0;byPh<(uint8)(PH_NUM+1);byPh++)
			{
				memset(&MyPfSecStat.tMonSecSta[byPh],0,sizeof(tSECSTATINFO));
				Set_Data_To_JC_Dbase((uint8)(JC_DBASE_PF_A_SEC_STAT_MON+byPh), (void *)&MyPfSecStat.tMonSecSta[byPh],sizeof(tSECSTATINFO));
			}
		}

		MyPfSecStat.dwLastSaveTime = (uint32)(sec_now/86400*86400);
	}

	dwTmp = (uint32)(sec_now-MyPfSecStat.dwLastSaveTime);
	if(dwTmp >= 86400)
	{
		SavePfSecStatic(sec_now,0x50040200);

		for (byPh=0;byPh<(uint8)(PH_NUM+1);byPh++)
		{
			memset(&MyPfSecStat.tDaySecSta[byPh],0,sizeof(tSECSTATINFO));
			Set_Data_To_JC_Dbase((uint8)(JC_DBASE_PF_A_SEC_STAT_DAY+byPh), (void *)&MyPfSecStat.tDaySecSta[byPh],sizeof(tSECSTATINFO));
		}

		Sec2Time(sec_now,&tNowTime);
		Sec2Time(MyPfSecStat.dwLastSaveTime,&tTime);
		if ((tNowTime.wYear!=tTime.wYear) || (tNowTime.Mon!=tTime.Mon))
		{
			if (tNowTime.Day == 1)
				SavePfSecStatic(sec_now,0x50060200);

			for (byPh=0;byPh<(uint8)(PH_NUM+1);byPh++)
			{
				memset(&MyPfSecStat.tMonSecSta[byPh],0,sizeof(tSECSTATINFO));
				Set_Data_To_JC_Dbase((uint8)(JC_DBASE_PF_A_SEC_STAT_MON+byPh), (void *)&MyPfSecStat.tMonSecSta[byPh],sizeof(tSECSTATINFO));
			}
		}
		MyPfSecStat.dwLastSaveTime = (uint32)(sec_now/86400*86400);
	}

	if(bRecMM)
	{
		if (MyPfSecStat.dwLastStatTime == 0)
			MyPfSecStat.dwLastStatTime = (uint32)(sec_now/60*60);
		else if (MyPfSecStat.dwLastStatTime > sec_now)
			MyPfSecStat.dwLastStatTime = (uint32)(sec_now/60*60);

		dwDiff = (uint32)(sec_now-MyPfSecStat.dwLastStatTime);
		if (dwDiff >= 60)
		{	
			dwDiff /= 60;
			MyPfSecStat.dwLastStatTime = (uint32)(sec_now/60*60);
			Get_Data_From_JC_Dbase(JC_DBASE_MMXU_PF_SHORTx4,(void *)&Pf,NULL);
			for (byPh=0;byPh<(uint8)(PH_NUM+1);byPh++)
			{
				if (pGetPara()->stdVolt == 1000)
				{
					if (byPh == 1)
						continue;
				}

				for (byInd=0;byInd<ArraySize(pPara->PfSecPara.Pf);byInd++)
				{
					if (abs(Pf[byPh]) < pPara->PfSecPara.Pf[byInd])
						break;
					else if (pPara->PfSecPara.Pf[byInd] == 0)
						break;
				}
#if(MOS_MSVC)
				Trace("Pf:%d [%u][%u][%u][%u][%u][%u][%u][%u][%u] %u",Pf[byPh],
					pPara->PfSecPara.Pf[0],pPara->PfSecPara.Pf[1],pPara->PfSecPara.Pf[2],
					pPara->PfSecPara.Pf[3],pPara->PfSecPara.Pf[4],pPara->PfSecPara.Pf[5],
					pPara->PfSecPara.Pf[6],pPara->PfSecPara.Pf[7],pPara->PfSecPara.Pf[8],
					byInd);
#endif
				MyPfSecStat.tDaySecSta[byPh].runMins += (uint16)dwDiff;
				if (MyPfSecStat.tDaySecSta[byPh].runMins > 1440)
					MyPfSecStat.tDaySecSta[byPh].runMins = 1440;
				
				MyPfSecStat.tDaySecSta[byPh].Mins[byInd] += dwDiff;
				if (MyPfSecStat.tDaySecSta[byPh].Mins[byInd] > MyPfSecStat.tDaySecSta[byPh].runMins)
					MyPfSecStat.tDaySecSta[byPh].Mins[byInd] = MyPfSecStat.tDaySecSta[byPh].runMins;
				
				Set_Data_To_JC_Dbase((uint8)(JC_DBASE_PF_A_SEC_STAT_DAY+byPh), (void *)&MyPfSecStat.tDaySecSta[byPh],sizeof(tSECSTATINFO));
				
				Sec2Time(sec_now,&tTime);
				dwMaxTime = GetMonMins(&tTime);
				MyPfSecStat.tMonSecSta[byPh].runMins += (uint16)dwDiff;	
				if (MyPfSecStat.tMonSecSta[byPh].runMins > (uint16)dwMaxTime)
					MyPfSecStat.tMonSecSta[byPh].runMins = (uint16)dwMaxTime;
				
				MyPfSecStat.tMonSecSta[byPh].Mins[byInd] += dwDiff;
				if (MyPfSecStat.tMonSecSta[byPh].Mins[byInd] > MyPfSecStat.tMonSecSta[byPh].runMins)
					MyPfSecStat.tMonSecSta[byPh].Mins[byInd] = MyPfSecStat.tMonSecSta[byPh].runMins;
				Set_Data_To_JC_Dbase((uint8)(JC_DBASE_PF_A_SEC_STAT_MON+byPh), (void *)&MyPfSecStat.tMonSecSta[byPh],sizeof(tSECSTATINFO));
			}
		}
	}
}

/*
	功率因数区段统计任务(秒任务)
*/
void Task_PfSecStat(uint32 sec_now)
{
	_Task_PfSecStat(sec_now,TRUE);
}

void ResetPfSecStat(void)
{
	uint8 byPh;

	for (byPh=0;byPh<(uint8)(PH_NUM+1);byPh++)
	{
		memset(&MyPfSecStat.tDaySecSta[byPh],0,sizeof(tSECSTATINFO));
		Set_Data_To_JC_Dbase((uint8)(JC_DBASE_PF_A_SEC_STAT_DAY+byPh), (void *)&MyPfSecStat.tDaySecSta[byPh],sizeof(tSECSTATINFO));
		memset(&MyPfSecStat.tMonSecSta[byPh],0,sizeof(tSECSTATINFO));
		Set_Data_To_JC_Dbase((uint8)(JC_DBASE_PF_A_SEC_STAT_MON+byPh), (void *)&MyPfSecStat.tMonSecSta[byPh],sizeof(tSECSTATINFO));
	}
}

void Hook_Save_PfSec_Stat_Dat(void)
{
	Safe_Write_Stat_Dat_To_FS(PfSecStatFile, (uint8 *)&MyPfSecStat, sizeof(tPFSECSTAT));
}

void PowerUp_PfSec_Stat_Dat(void)
{
	if(Safe_Read_Stat_Dat_From_FS(PfSecStatFile, (uint8 *)&MyPfSecStat, sizeof(tPFSECSTAT)) == FALSE)
	{
		memset(&MyPfSecStat, 0x00, sizeof(tPFSECSTAT));
		Trace("Read File %s Fail",PfSecStatFile);
	}
}