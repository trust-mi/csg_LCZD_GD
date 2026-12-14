///////////////////////////////////////////////////////////////
//	文 件 名 : sysai.c
//	文件功能 : 系统数据接口
//	作    者 : jjy
//	创建时间 : 2007年11月15日
//	项目名称 : Apps
//	操作系统 : Linux
//	备    注 :
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include <math.h>
#include "csgFunc.h"

static TDPortInfo g_DPortInfo={0};
static TSysData *gpSysData;
extern uint16 SortMaxToMin( uint16 wValue, uint8 bySize, uint16 *pWArray);
extern uint16 CalAverage( uint16 wValue, uint8 bySize, uint16 *pWArray);
extern BOOL IsAlm(uint8 byAlmType,uint8 byPhase);
extern BOOL JC_GetClockBattery(uint16 *pBattery);
extern BOOL JC_GetPfSecSta(uint8 byType,uint8 byNo,uint8 *pData);
extern BOOL JC_GetVol_Aux(uint16 *pVol);

#ifdef FUNC_CURDROP
static TCurInfo g_CurDrop={0};
#endif
static uint32 batErrTime = 0;

TSysData *pGetSysData(void)
{
	return gpSysData;
}

static void _InitSysData(void)
{
uint32 dwSize;
TFileRead FR;
TFileInfo FI;
BOOL bRc;
char szName[120]={0};

	dwSize = sizeof(TSysData);
	gpSysData = MemAlloc(dwSize);
	if (gpSysData)
	{
		bRc = TRUE;
		GetFileFullName(FILE_SYSDATA,szName);
		if (FileGetInfo(szName,&FI))
		{
			if (dwSize == FI.FileLen)
			{
				FR.iszName = szName;
				FR.idwOffset = 0;
				FR.idwBufLen = dwSize;
				FR.ipvBuf = gpSysData;
				if (FileRead(&FR) == 0)
				{
					if((gpSysData->dwImagicB==IMAGIC_START) && (gpSysData->dwImagicE==IMAGIC_END))
						bRc = FALSE;
				}
			}
			else
				app_Trace("----- Init SysData Fail len %d %d -----",dwSize,FI.FileLen);
		}

		if (bRc)
		{
			CreateFixed(szName,dwSize);
			memset(gpSysData,0,dwSize);
			gpSysData->dwImagicB = IMAGIC_START;
			gpSysData->dwImagicE = IMAGIC_END;
			app_Trace("----- Init SysData Fail -----");
		}
		gpSysData->DData.byTDMeterNum = 0;								//上电置为0
	}
	else
		app_Trace("SysData MemAlloc Fail:%u",dwSize);
}

/**************************************************************
 *	函 数 名 : sysInitHAI2
 *	函数功能 : 初始化历史数据文件
 *	处理过程 :
 *	作    者 : jjy
 *	时    间 : 2007年11月15日
 *	返 回 值 : void
 *	参数说明 : void
**************************************************************/
#if 0
static void sysInitHAI2(void)
{
uint32 dwBlockLen;
uint32 dwFileLen;
char iszName[80]={0};
TFileInfo FI;

    GetFileFullName(FILE_DAY_SYSDATA,iszName);
	dwBlockLen	= sizeof(TSysDData);
	dwFileLen	= dwBlockLen*DAYS_SAVE;
	FileGetInfo(iszName,&FI);
	if(FI.FileLen != dwFileLen)
		CreateFixed(iszName,dwFileLen);
	dwBlockLen	= sizeof(TSysMData);
	dwFileLen	= dwBlockLen*12;
    memset(iszName,0,sizeof(iszName));
	GetFileFullName(FILE_MON_SYSDATA,iszName);
	FileGetInfo(iszName,&FI);
	if(FI.FileLen != dwFileLen)
		CreateFixed(iszName,dwFileLen);
}
#endif // 0

void InitSysData(void)
{
//TSysData *p;
//TTime Time;

	//实时数据
	_InitSysData();
#if 0
	//历史数据
	sysInitHAI2();
	p	= gpSysData;
	//停电时间检查（根据铁电中最后一次的存贮时间，来确定终端是否异常复位）
	if(Var.OldRunTime.dwTime)
	{//更新日、月冻结数据时标
		if((uint32)(Var.OldRunTime.dwTime/60 - p->dwLastDSTM) > 1440)
		{//发生了异常复位或无电池复位
			memset(&p->DData,0,sizeof(TSysDData));
			p->DData.Sta[0]	= Var.OldRunTime.wDayRunMin;
			p->dwLastDSTM	= (Var.OldRunTime.dwTime/(1440*60))*1440;
			Sec2Time(Var.OldRunTime.dwTime,&Time);
			Time.Mon--;
			if(Time.Mon == 0)
			{
				Time.Mon	= 12;
				Time.wYear--;
			}
			p->dwLastMSTM	= MDW((uint8)(Time.wYear%100),Time.Mon,0,0);
			memset(&p->MData,0,sizeof(TSysMData));
			p->MData.Sta[0]	= Var.OldRunTime.wMonRunMin;
		}
	}
	sys_AddSta(1,1);
#endif
}

/**************************************************************
 *	函 数 名 : sys_AddSta
 *	函数功能 : 负控系统所用的一些统计数据
 *	处理过程 :
 *	备    注 :
 *	作    者 : jjy
 *	时    间 : 2007年11月15日
 *	返 回 值 : void
 *	参数说明 : uint32 dwNo
 //0供电时间，1复位次数，2电控跳闸次数
 //3购电控跳闸次数，4--功控跳闸次数，5遥控跳闸次数
 //6停电时间、7停电次数,8流量统计,9登录次数，10掉线次数
 **************************************************************/
void sys_AddSta(uint32 dwNo,uint32 dwInc)
{
TSysData *p=pGetSysData();
TCsgCfg *pSysPara=pGetCsgCfg();

	p->DData.Sta[dwNo]	+= dwInc;
	p->MData.Sta[dwNo]	+= dwInc;
//	Trace("sys sta info id %d value %d",dwNo,p->DData.Sta[dwNo]);
	if((dwNo == 0)&&(p->DData.Sta[dwNo] > 1440))
	{//0供电时间
		p->DData.Sta[dwNo]	= 1440;
	}

	if(dwNo == 8)
	{
		pSysPara->dwMaxMonFlow = sys_CSGGetMonFlow();
		pSysPara->dwMaxMonFlow *= 1024;
		if((p->MData.Sta[dwNo] >= pSysPara->dwMaxMonFlow)
			&&pSysPara->dwMaxMonFlow)
		{
			if((p->byAlmStatus & BIT0) == 0)
			{
				p->byAlmStatus |= BIT0;
				mpCSGWriteAlmARD10(0,0x3A,p->MData.Sta[dwNo]);
			}
		}
		else
			p->byAlmStatus &= ~BIT0;
	}
}

BOOL mpCSGReadUnbal(uint8 byDMType,uint8 byType,uint32 dwNo,uint8 *pData)
{
#if 0
TSysData *p=pGetSysData();
TSysDData *pDayAI;
TSysMData *pMonAI;

	if(byDMType == 0)
	{
		pDayAI=&p->DData;
		if((byType == MTP_MM)&&(dwNo>=2&&dwNo<=19))
		{
			((TMM*)pData)->dwValue	= pDayAI->MM[dwNo].dwVal;
			Sec2Time(pDayAI->MM[dwNo].dwTime,&((TMM*)pData)->Time);
			return TRUE;
		}
		else if((byType == MTP_STA)&&(dwNo>=12&&dwNo<=19))
		{
			memcpy(pData,&pDayAI->Sta[dwNo],4);
			return TRUE;
		}
	}
	else if(byDMType == 1)
	{
		pMonAI=&p->MData;

		if((byType == MTP_MM)&&(dwNo<=17))
		{
			((TMM*)pData)->dwValue	= pMonAI->MM[dwNo].dwVal;
			Sec2Time(pMonAI->MM[dwNo].dwTime,&((TMM*)pData)->Time);
			return TRUE;
		}
		else if((byType == MTP_STA)&&(dwNo>=12&&dwNo<=19))
		{
			memcpy(pData,&pMonAI->Sta[dwNo],4);
			return TRUE;
		}
	}
#endif
	return FALSE;
}


///////////////////////////////////////////////////////////////
//	函 数 名 : mpCSGReadPF
//	函数功能 : 读当日、月10个功率因数区段累计数据
//	处理过程 :
//	备    注 :
//	作    者 : 张东
//	时    间 : 2015年7月21日
//	返 回 值 :
//	参数说明 : byType  0为当日的数据 1为当月的数据
//			   byNo   0~3总ABC
//			   pData  具体时间
//			   index  区段n
///////////////////////////////////////////////////////////////
BOOL mpCSGReadPF(uint8 byType,uint8 byNo,uint8 *pData)
{
	return JC_GetPfSecSta(byType,byNo,pData);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : sys_ReadRSta
//	函数功能 : 读当前日月统计数据
//	处理过程 :
//	备    注 :
//	作    者 : jiangjy
//	时    间 : 2015年4月7日
//	返 回 值 : BOOL
//	参数说明 : uint32 dwNo,-见sys_AddSta
//				uint8 byType,0-当日，1-当月
//				uint32 *pData
///////////////////////////////////////////////////////////////
BOOL sys_ReadRSta(uint32 dwNo,uint8 byType,uint32 *pData)
{
TSysData *p=pGetSysData();

	if(byType == 0)
		*pData	= p->DData.Sta[dwNo];
	else
		*pData	= p->MData.Sta[dwNo];
//	Trace("read type %d id %d value %d",byType,dwNo,*pData);
	return TRUE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : sys_WriteAI
//	函数功能 : 系统遥测数据
//	处理过程 :
//	备    注 :
//	作    者 : jiangjy
//	时    间 : 2015年4月7日
//	返 回 值 : void
//	参数说明 : uint32 dwNo,0-GPRS信号强度，1-充电电池电压，2-时钟电池电压，3-温度，4~13-路由表
//				uint32 dwVal
///////////////////////////////////////////////////////////////
void sys_WriteAI(uint32 dwNo,uint32 dwVal)
{
	TSysData *p=pGetSysData();

	if(dwNo == 0)
	{//信号强度
		if(dwVal > p->DData.MM[1].dwVal)
		{
			p->DData.MM[1].dwVal	= dwVal;
			p->DData.MM[1].dwTime	= GetSec();
		}
		if((p->DData.MM[0].dwTime == 0)||(dwVal < p->DData.MM[0].dwVal))
		{
			p->DData.MM[0].dwVal	= dwVal;
			p->DData.MM[0].dwTime	= GetSec();
		}
	}
	else if(dwNo == 2)
	{//时钟电池是否欠压
	//	if(gdwRunCount > 30000)
		static uint8 batCnt = 0;  //时钟电池电压有时读出0，需防护
		
		if(1)
		{
			if(dwVal < 300)
			{
				if((p->byAlmStatus & BIT1) == 0)
				{
					batCnt++;
					if (batCnt >= 4)
					{
						if(CSGAlmIsCheck(0x32))
						{
							mpCSGWriteAlmARD1(0,0x32,1);//终端时钟电池欠压发生
						}
						p->byAlmStatus |= BIT1;
						gVars.bySysStatus	|= BIT0;
					}
					
				}
			}
			else
			{
				batCnt = 0;
				if((p->byAlmStatus & BIT1) == BIT1)
				{
					if(dwVal >= 330)//时钟电池3.6V很稳定，一般不超过正负0.05V
					{//电表超过3.4V才恢复，考虑到误差，此处3.3V
						if(CSGAlmIsCheck(0x32))
						{
							mpCSGWriteAlmARD1(0,0x32,0);
						}
						p->byAlmStatus &= ~BIT1;
						gVars.bySysStatus	&= ~BIT0;
					}
				}
			}
		}
		else
			gVars.bySysStatus	&= ~BIT0;
#if(MOS_MSVC)
		Trace("clock vol %d",dwVal);
#endif
	}
	else if(dwNo == 1)
	{//备用电池是否欠压
		static uint8 count = 0;
		uint32 nowTime = GetMSecs()/1000;

		if(dwVal < 400)
		{
			if(batErrTime == 0)
				batErrTime = nowTime;
			if((p->byAlmStatus & BIT5) == 0)								//发生
			{				
				if((uint32)(nowTime - batErrTime) >= (uint32)(3*24*60*60))	//持续3天处于欠压状态判断为电池异常
				{
#ifndef FUNC_CURDROP
					if(CSGAlmIsCheck(0x56))
						mpCSGWriteAlmARD33(0,0x56,1,(uint16)dwVal,1);
#endif
					p->byAlmStatus |= BIT5;
				}
			}
			count = 0;
		}
		else
		{
			batErrTime = nowTime;
			if (p->byAlmStatus&BIT5)										//恢复
			{
				count ++;
				if (count > 5)
					p->byAlmStatus &= ~BIT5;
			}
		}
	}
	p->AI[dwNo]		= dwVal;
	p->dwAIValid	|= (1<<dwNo);
}

BOOL sys_ReadAI(uint32 dwNo,uint32 *pdwVal)
{
TSysData *p=pGetSysData();

	*pdwVal	= p->AI[dwNo];
	return ((p->dwAIValid & (1<<dwNo)) != 0);
}

/**************************************************************
 *	函 数 名 : sysSaveNvRam
 *	函数功能 : 保留NvRAM
 *	处理过程 :
 *	备    注 :
 *	作    者 : jjy
 *	时    间 : 2007年11月15日
 *	返 回 值 : void
 *	参数说明 : void
**************************************************************/
void sysSaveNvRam(void)
{
char szName[80]={0};
TFileWrite FW;

    GetFileFullName(FILE_SYSDATA,szName);
	FW.iszName	= szName;
	FW.idwOffset = 0;
	FW.idwBufLen = sizeof(TSysData);
	FW.ipvBuf = gpSysData;
	FileWrite(&FW);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : sysFreshDaemon
//	函数功能 : 定时刷新任务
//	处理过程 :
//	备    注 :
//	作    者 : jiangjy
//	时    间 : 2015年4月10日
//	返 回 值 : void
//	参数说明 : void
///////////////////////////////////////////////////////////////
void sysFreshDaemon(void)
{
	TSysData *p=pGetSysData();
	uint32 dwTime=GetSec()/15;
	uint16 wTmp;
/*
	if(pSys->byPwdFlag)
	{
		if((uint32)(GetSec()-pSys->dwPwdErrTime)>60*60*24)
			pSys->byPwdFlag = 0;
	} */
	if((dwTime == p->dwLastFreshTime)
		||(!IsACSupply()))
		return;
	if((dwTime%4) == 0)
	{//供电时间
		sys_AddSta(0,1);
	}
	if(JC_GetClockBattery(&wTmp))
		sys_WriteAI(2,wTmp);
	p->dwLastFreshTime = dwTime;
}

void AuxVolDaemon(void)
{
	TCsgCfg *pCfg = NULL;
	TAuxAlam *pAuxAlam;
	uint16 wVal;
	uint16 wStd;
	uint16 wOff;
	uint16 wOn;

	if (JC_GetVol_Aux(&wVal))
	{
		pCfg = pGetCsgCfg();
		pAuxAlam = &pCfg->tAuxAlam;
		wStd = csg_mp_GetRatedVol(0);
		DEFAULT_VALUE(wStd,2200);
		wOff = (uint16)((wStd*60)/100);
		wOn = (uint16)((wStd*80)/100);
		if (wVal < wOff)
		{
			if (pAuxAlam->byStatus == 0x5A)
				pAuxAlam->byNum = 0;
			else
			{
				if (pAuxAlam->byNum >= 10)
				{
					mpCSGWriteAlmARD2(2000,0x33,GetSec(),1);
					pAuxAlam->byStatus = 0x5A;
				}
				else
					pAuxAlam->byNum ++;
			}
		}
		else if (wVal > wOn)
		{
			if (pAuxAlam->byStatus == 0x5A)
			{
				if (pAuxAlam->byNum >= 10)
				{
					mpCSGWriteAlmARD2(2000,0x34,GetSec(),1);
					pAuxAlam->byStatus = 0xA5;
				}
				else
					pAuxAlam->byNum ++;
			}
			else
				pAuxAlam->byNum = 0;
		}
		else
			pAuxAlam->byNum = 0;
	}
}
///////////////////////////////////////////////////////////////
//	函 数 名 : ResetSysData
//	函数功能 : 初始化终端数据
//	处理过程 :
//	备    注 :
//	作    者 : jiangjy
//	时    间 : 2015年4月27日
//	返 回 值 : void
//	参数说明 : void
///////////////////////////////////////////////////////////////
void ResetSysData(void)
{
TSysData *p=pGetSysData();
TTime Time;
uint32 dwTime,dwTime2;
uint8 byMon,byYear;
uint32 dwStopTime;
uint32 dwStartTime;

	GetTime(&Time);
	dwTime		= Time2Min(&Time);
	byMon		= Time.Mon;
	byYear		= (uint8)(Time.wYear%100);
	byMon--;
	if(byMon == 0)
	{
		byYear--;
		byMon	= 12;
	}
	dwTime2	= MDW(byYear,byMon,0,0);

	dwStartTime = p->dwStartTime;
	dwStopTime = p->dwStopTime;
	memset(p,0,sizeof(TSysData));
	p->dwStartTime = dwStartTime;
	p->dwStopTime = dwStopTime;

	p->dwLastMinSTM = (dwTime/15)*15;
	p->dwLastDSTM	= (dwTime/1440)*1440;
	p->dwLastMSTM	= dwTime2;
	p->lastDataInitTime = dwTime;
	p->dwImagicB = IMAGIC_START;
	p->dwImagicE = IMAGIC_END;
	SaveSysNvRam();
#if(!MOS_MSVC)
	sync();
#endif
}

void sysEventDaemon(void)
{
	static uint32 lastTime = 0;
	TSysData *pData = pGetSysData();
	uint8 buf[3];
	uint32 memTotal,flashTotal;
	uint16 cpuRate,memRate,flashRate;
	uint16 cpu,mem,flash;
	uint32 tem,temVal;
	uint32 nowTime;
	BOOL bOn = 0;

	if(CSGAlmIsCheck(0x70))
	{
		temVal = (uint32)get_cpu_temp();
		cpuRate = calculate_cpu_usage();
		memRate = calculate_memory_usage(&memTotal);
		flashRate = calculate_disk_usage(&flashTotal);
		nowTime = GetSec();

		if(sys_CSGGetSysAlmPara(0,buf,sizeof(buf)))
		{
			cpu = WBcd2Bin(MW(buf[1],buf[0]));
			if((cpuRate > cpu)&&(cpu))
				bOn = TRUE;
		}
		if(sys_CSGGetSysAlmPara(1,buf,sizeof(buf)))
		{
			mem = WBcd2Bin(MW(buf[1],buf[0]));
			if((memRate > mem)&&(mem))
				bOn = TRUE;
		}
		if(sys_CSGGetSysAlmPara(2,buf,sizeof(buf)))
		{
			flash = WBcd2Bin(MW(buf[1],buf[0]));
			if((flashRate > flash)&&(flash))
				bOn = TRUE;
		}
		if(sys_CSGGetSysAlmPara(3,buf,sizeof(buf)))
		{
			tem = DWBcd2Bin(MDW(0,buf[2],buf[1],buf[0]));
			if((temVal*100 > tem)&&(tem))
				bOn = TRUE;
		}
		if(lastTime == 0)
			lastTime = nowTime;
//		printf("%d cpu %d %d mem %d %d flash %d %d tem %d %d\n",bOn,cpu,cpuRate,mem,memRate,flash,flashRate,tem,temVal);
		if(bOn)
		{
			if((pData->byAlmStatus&BIT2) == 0)
			{
				if((uint32)(nowTime-lastTime) > 60)
				{
					Trace("-----------------on------------------");
					pData->byAlmStatus |= BIT2;
					mpCSGWriteAlmARD39(0x70,TRUE,(uint16)temVal,cpuRate,memRate,flashRate,memTotal,flashTotal);
				}
			}
			else
				lastTime = nowTime;
		}
		else
		{
			if(pData->byAlmStatus&BIT2)
			{
				if((uint32)(nowTime-lastTime) > 60)
				{
					Trace("-----------------off------------------");
					pData->byAlmStatus &= ~BIT2;
					mpCSGWriteAlmARD39(0x70,FALSE,(uint16)temVal,cpuRate,memRate,flashRate,memTotal,flashTotal);
				}
			}
			else
				lastTime =nowTime;
		}
	}
}

//更新通道通讯延时
void dport_freshDelay(uint16 mpno,uint32 delay)
{
	uint8 port = csg_mp_getPort(mpno);
	
	if(port >= 32)
		return;
	if(g_DPortInfo.delay[port].valid == 0)
		g_DPortInfo.delay[port].comminDelay = delay;
	else
		g_DPortInfo.delay[port].comminDelay = min(delay,g_DPortInfo.delay[port].comminDelay);
	g_DPortInfo.delay[port].valid = 1;
}

//获取通道延时
BOOL dport_getDelay(uint16 mpno,uint32 *delay)
{
	uint8 port = csg_mp_getPort(mpno);

	if(port >= 32)
		return FALSE;
	if(g_DPortInfo.delay[port].valid == 0)
		return FALSE;
	if(delay)
		*delay = g_DPortInfo.delay[port].comminDelay;
	return TRUE;
}


#ifdef FUNC_CURDROP
static void curDrop_Data(void)
{
	int32 value;
	uint8 i;
	BOOL bOK=FALSE;

	memset(g_CurDrop.Data[g_CurDrop.index],0,sizeof(int32)*6);
	for (i=0;i<6;i++)
	{
		if(mpReadAI(0,i,&value))
		{
			g_CurDrop.Data[g_CurDrop.index][i] = value;
			bOK = TRUE;
		}
	}
//	printf("index %d value %d \n",g_loadDrop.index,g_loadDrop.loadData[g_loadDrop.index][0]);
	if(bOK)
	{
		if(++g_CurDrop.index >= MAX_CURDROP_NUM)
		{
			g_CurDrop.index = 0;
			g_CurDrop.allFlag = 1;
		}
	}
}

static BOOL _curDrop_value(uint8 step,uint8 inter,int32 *value)
{
	uint16 i,j=0,k,num;
	float loadValue[6]={0};

	num = (inter*60)/step;
	num = max(num,1);
	num = min(num,MAX_CURDROP_NUM);
	if(g_CurDrop.allFlag)
	{//已循环
		for (i=0;i<num;i++)
		{
			j = g_CurDrop.index+MAX_CURDROP_NUM-i;
			j %= MAX_CURDROP_NUM;
			for (k=0;k<6;k++)
			{
				loadValue[k] += g_CurDrop.Data[j][k];
			}
		}
		for (k=0;k<6;k++)
			loadValue[k] /= num;
	}
	else
	{
		if(num < g_CurDrop.index)
		{
			for (i=0;i<num;i++)
			{
				j = g_CurDrop.index-1-i;
				for (k=0;k<6;k++)
					loadValue[k] += g_CurDrop.Data[j][k];
			}
			for (k=0;k<6;k++)
				loadValue[k] /= num;
		}
		else
		{
			return FALSE;
		}
	}

//	printf("num %d allflag %d now %d star %d end %d loadValue %f\n",num,g_loadDrop.allFlag,g_loadDrop.index,first,j,loadValue[0]);

	if(value)
	{
		for (i=0;i<6;i++)
		{
			value[i] = (int)loadValue[i];
		}
	}
	return TRUE;
}

static void curDrop_deal(uint8 inter,uint8 thresHold,uint32 lastrange)
{
	//uint32 nowTime = GetMSecs();
	int32 interValue[6]={0},value[6]={0};
	uint8 i,flag=0;
	BOOL V[3],I[3];
	
	if (thresHold == 0)
		return;

	if (!_curDrop_value(2,inter,interValue))
		return;

//	Trace("curDrop_deal IA %d IB %d IC %d",interValue[3],interValue[4],interValue[5]);
	for (i=0;i<6;i++)
	{
		if(mpReadAI(0,i,&value[i]))
		{
			if (i < 3)
			{
				if ((uint32)(value[i]*100) > (uint32)(gVars.ACSCfg.wStdVolt*60))
					V[i] = TRUE;
				else
					V[i] = FALSE;
			}
			else
			{
				if ((uint32)interValue[i] > lastrange)
					I[i-3] = TRUE;
				else
					I[i-3] = FALSE;
			}
		}
	}


	for (i=0;i<3;i++)
	{
		if (V[i] && I[i])
		{
//			Trace("curDrop_deal %d %d %d",i,value[i+3],thresHold);
			if (g_CurDrop.happenFlag[i] != 0x5A)
			{
				if ((value[i+3]*100) < (interValue[i+3]*(100-thresHold)))
				{
					if (g_CurDrop.happenTime[i] == 0)
						g_CurDrop.happenTime[i] = GetMSecs();
					if ((GetMSecs() - g_CurDrop.happenTime[i]) > (6*1000))
					{
						g_CurDrop.happenFlag[i] = 0x5A;
						g_CurDrop.happenTime[i] = 0;
						flag |= (1 << i);
					}
				}
				else
				{
					g_CurDrop.happenTime[i] = 0;
					g_CurDrop.happenFlag[i] = 0xA5;
				}
			}
			else
			{
				if ((value[i+3]*100) > (interValue[i+3]*(100-thresHold)))
				{
					g_CurDrop.happenTime[i] = 0;
					g_CurDrop.happenFlag[i] = 0xA5;
				}
			}
		}
	}

	if (flag != 0)
	{
		Trace("curDrop ON");
		mpCSGWriteAlmARD33(0,0xA2,flag,interValue,value);
	}
}

void curDrop_daemon(void)
{
	uint32 nowTime = GetMSecs();
	uint8 thresHold = 0,inter = 0;
	uint32 lastRange = 0;

	if(!sys_curDrop(&thresHold,&inter,&lastRange))
	{
		thresHold = 95;
		inter= 1;
		lastRange = 200;	//0.2A
	}

	if(inter == 0)
		inter = 1;
	if(lastRange==0)
		lastRange = 200;

//	app_Trace("load drop step %d inter %d hold %d duration %d",step,inter,thresHold,duration);
	if((uint32)(nowTime - g_CurDrop.lastTime) >= (uint32)(2*1000))
	{
		g_CurDrop.lastTime = nowTime;
		curDrop_Data();
	}
	curDrop_deal(inter,thresHold,lastRange);
}

#endif // FUNC_CURDROP
