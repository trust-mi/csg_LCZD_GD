///////////////////////////////////////////////////////////////
//	文 件 名 :grpReal.c
//	文件功能 :总加组实时数据处理
//	作    者 : jjy
//	创建时间 : 2009年3月25日
//	项目名称 : 版本管理
//	操作系统 :
//	备    注 :
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "ctrl.h"

TCtrlData *gpCtrlData;

TCtrlData *pGetCtrlData(void)
{
	return gpCtrlData;
}

static BOOL _initCtrlSta(void)
{
	TCtrlData *p;
	uint32 dwFileLen;
	TFileRead FR;
	TFileInfo FI;
	char szName[120]={0};

	p	= MemAlloc(sizeof(TCtrlData));
	gpCtrlData		= p;
	if((p->dwImagicB == IMAGIC_START) && (p->dwImagicE == IMAGIC_END))
		return TRUE;
	dwFileLen	= sizeof(TCtrlData);
	GetFileFullName(FILE_GRPINFO,szName);
	if(!FileGetInfo(szName,&FI))
	{
		CreateFixed(szName,dwFileLen);
		memset(p,0,sizeof(TCtrlData));
		return FALSE;
	}
	FR.iszName	= szName;
	FR.idwOffset= 0;
	FR.idwBufLen= min(dwFileLen,FI.FileLen);
	FR.ipvBuf	= p;
	FileRead(&FR);
//	printf("read left dd %lld alm %d \n",p->ekSta.nLeftDD,p->ekSta.nDD_BEKAlarm);
	if((p->dwImagicB != IMAGIC_START) || (p->dwImagicE != IMAGIC_END))
	{
		memset(gpCtrlData,0,sizeof(TCtrlData));
		return FALSE;
	}
	return TRUE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : ctrlInit
//	函数功能 : 1、创建总加组NVRAM\冻结数据文件2、从文件中恢复NVRAM的数据3、补存掉电前NVRAM的数据
//	处理过程 :
//	备    注 :
//	作    者 : jjy
//	时    间 : 2009年3月25日
//	返 回 值 : void
//	参数说明 : void
///////////////////////////////////////////////////////////////
void ctrlInit(void)
{
	//先初始化数据，在初始化参数
	_initCtrlSta();
	InitCtrlParas();
}

void ctrlNvRam2File(void)
{//掉电数据处理
TCtrlData *p=pGetCtrlData();
uint32 dwFileLen;
TFileWrite FW;
char szName[80]={0};
	
    GetFileFullName(FILE_GRPINFO,szName);
	dwFileLen	= sizeof(TCtrlData);
	p->dwImagicB = IMAGIC_START;
	p->dwImagicE = IMAGIC_END;
	FW.iszName	 = szName;
	FW.idwOffset = 0;
	FW.idwBufLen = dwFileLen;
	FW.ipvBuf	 = p;
	FileWrite(&FW);
//	printf("write left dd %lld \n",p->ekSta.nLeftDD);
}

void ctrlWriteLeftDD(DLONG nLeftDD)
{
	TCtrlData *p=pGetCtrlData();

	p->ekSta.nLeftDD = nLeftDD;
	p->ekSta.nLeftValid = 1;
	ctrlNvRam2File();
}

BOOL ctrlReadLeftDD(DLONG *pnLeftDD)
{
	TCtrlData *p=pGetCtrlData();

	if(NULL == p)
		return FALSE;
	*pnLeftDD = p->ekSta.nLeftDD;
	return (p->ekSta.nLeftValid == 1);
}

/**************************************************************
 *	函 数 名 : ctrlReadPQ
 *	函数功能 : 总加组当前遥测数据
 *	处理过程 :
 *	备    注 : 0有功功率、1无功功率
 *	作    者 : jjy
 *	时    间 : 2007年11月19日
 *	返 回 值 : BOOL
 *	参数说明 : uint8 byGRPNo,
//				uint32 dwNo,
//				int *pAI
**************************************************************/
BOOL ctrlReadPQ(uint8 id,int64 *pAI)
{
TCtrlData *p=pGetCtrlData();

	if(id >= 2)
		return FALSE;
	*pAI	= p->PData.Power[id];
	return TRUE;
}

int64 ctrlAvgPower(uint8 byMins)
{
TCtrlData *p=pGetCtrlData();
int64 nPa=0;
uint16 i,wTmp=byMins*4;//15秒一个数据故×4

	if(wTmp == 0)
		wTmp = 1;
	else if(wTmp > 256)
		wTmp = 256;
	for(i=0;i<wTmp;i++)
		nPa	+= p->PData.PowerBuf[0][(p->PData.byPaWPtr-i-1)&0xFF];
	nPa	/= wTmp;
	return nPa;
}


static void _ctrl_freshPData(void)
{
TCtrlParam *pCtrl=pGetCtrlParam();
TCtrlCfg *pCfg=&pCtrl->pkParam.Cfg;
TCtrlData *p=pGetCtrlData();
CSG_METER_T *p_mp=NULL;
int64 Pa,Pq;
int32 AI[2];
DLONG TempAI[2];
uint16 wNo,wMPNo,wTmp,wPT,wCT;
uint8 byI;

	if(!ctrl_valid(CTRL_PK))
		return;
	Pa	= Pq	= 0;
	for(byI=0;byI<min(8,pCfg->byMPNum);byI++)
	{
		wMPNo = pCfg->MP[byI];
		if(!csg_mp_IsValid(wMPNo))
			continue;
		p_mp = pGetMeter(wMPNo);
		if(NULL == p_mp)
			continue;
		wPT = WBcd2Bin(p_mp->cfg.basic.TV);
		wCT = WBcd2Bin(p_mp->cfg.basic.TA);
		if(!mpReadAI(wMPNo,6,&AI[0]))
			AI[0]	= 0;
		if(!mpReadAI(wMPNo,10,&AI[1]))
			AI[1]	= 0;
		if(AI[0] < 0)
			AI[0]	= -AI[0];
		if(AI[1] < 0)
			AI[1]	= -AI[1];
		if(wCT && wPT)
		{//加入PT、CT
			TempAI[0]	= (DLONG)(AI[0]*wCT*wPT);//0.1w
			TempAI[1]	= (DLONG)(AI[1]*wCT*wPT);//0.1w
			AI[0]		= (int32)(TempAI[0]/10);//1w
			AI[1]		= (int32)(TempAI[1]/10);//1w
		}
		else
		{
			AI[0]		/= 10;//1w
			AI[1]		/= 10;//1w
		}
		if(pCfg->AddFlag[byI] & BIT7)
		{
			Pa	-= AI[0];
			Pq	-= AI[1];
		}
		else
		{
			Pa	+= AI[0];
			Pq	+= AI[1];
		}
	}
	if(Pa < 0)
		Pa	= -Pa;
	if(Pq < 0)
		Pq	= -Pq;
	p->PData.PowerBuf[0][p->PData.byPaWPtr]	= Pa;
	p->PData.PowerBuf[1][p->PData.byPqWPtr]	= Pq;
	if(pCtrl->pkParam.byMin_Slide)
	{
		Pa	= Pq	= 0;
		wTmp	= pCtrl->pkParam.byMin_Slide*4;
		if(wTmp > 256)
			wTmp	= 256;
		for(wNo=0;wNo<wTmp;wNo++)
		{
			Pa	+= p->PData.PowerBuf[0][(p->PData.byPaWPtr-wNo)&0xFF];
			Pq	+= p->PData.PowerBuf[1][(p->PData.byPqWPtr-wNo)&0xFF];
		}
		Pa	/= wTmp;
		Pq	/= wTmp;
	}
	p->PData.Power[0]	= Pa;
	p->PData.Power[1]	= Pq;
	p->PData.byPaWPtr++;
	p->PData.byPqWPtr++;
}

static void _ctrl_freshDData(void)
{
TCtrlParam *pCtrl=pGetCtrlParam();
TCtrlCfg *pCfg=&pCtrl->ekParam.Cfg;
TCtrlData *p=pGetCtrlData();
CSG_METER_T *p_mp=NULL;
DLONG DD[10] = {0},nDD;
uint32 OldDD[10];
uint16 wMPNo,wTmp2,wFlag,wPT,wCT;
uint8 byI,byJ;

	if(!ctrl_valid(CTRL_EK))
		return;
	memset(DD,0,sizeof(DLONG)*10);
	for(byI=0;byI<min(8,pCfg->byMPNum);byI++)
	{
		wMPNo	= pCfg->MP[byI];
		if(!csg_mp_IsValid(wMPNo))
			continue;
		p_mp = pGetMeter(wMPNo);
		if(NULL == p_mp)
			continue;
		wPT = WBcd2Bin(p_mp->cfg.basic.TV);
		wCT = WBcd2Bin(p_mp->cfg.basic.TA);
		wFlag	= 0;
		for(byJ=0;byJ<5;byJ++)
		{
			if(mpReadCI(wMPNo,byJ,&OldDD[byJ]))
			{//分费率有功
				wFlag	|= 1<<byJ;
			}
		}
		if(wFlag == 0)
			continue;
//		printf("mp %d ct %d pt %d \n",wMPNo,wCT,wPT);
		wTmp2	= byI;//grpMP2No(byGRPNo,wMPNo);
		for(byJ=0;byJ<10;byJ++)
		{
			if((wFlag & (1<<byJ)) == 0)
				continue;
			if(p->DData.FlagValid[wTmp2] & (1<<byJ))
			{//测试用
				nDD	= (DLONG)OldDD[byJ]-p->DData.OldVal[wTmp2][byJ];
				if(wCT && wPT)
					nDD	*= (DLONG)wCT*wPT;
				if(nDD > 0)
				{
					if(pCfg->AddFlag[byI] & BIT7)
						DD[byJ]	-= nDD;
					else
						DD[byJ]	+= nDD;
				}
			}
			else
			{
				p->DData.FlagValid[wTmp2]	|= (1<<byJ);
				p->DData.LeftDD[byJ] = 0;
			}
			p->DData.OldVal[wTmp2][byJ]	= (int32)OldDD[byJ];
		}
	}
	for(byJ=0;byJ<10;byJ++)
	{
		DD[byJ]	+= p->DData.LeftDD[byJ];
		p->DData.LeftDD[byJ]	= (uint16)(DD[byJ]%100);//0.01kwh
		DD[byJ]	/= 100;//1kwh
	}
	for(byJ=0;byJ<10;byJ++)
	{//更新月数据
		p->ekSta.monDD[byJ] += (DLONG)DD[byJ];
	}
	if(pCtrl->ekParam.byFlag_EK & BIT1)
	{//购电控投入
		if(DD[0])
		{
			p->ekSta.nLeftDD -= (DLONG)DD[0];
			ctrlWriteLeftDD(p->ekSta.nLeftDD);
		}
	}
}

//
static void _event_power(void)
{
	static uint32 eventCount = 0;
	TCtrlParam *pCtrl = pGetCtrlParam();
	TMPSData *p=gMPSData;
	TMPStatus *pMPStatus;
	TTime tTime;
	int64 tmPwFix,nPower;
	uint32 dwDelay=15*60;
	uint32 nowTime;
	uint8 mins;

	if(NULL == p)
		return;
	if(NULL == pCtrl)
		return;
	pMPStatus	= &p->mpData1[0].MPStatus;
	GetTime(&tTime);
	if(CSGAlmIsCheck(0x28))
	{//功率超定值
		if(get_timePowerFix(&tTime,&tmPwFix,NULL))
		{
			nowTime = GetSec();
			if(eventCount == 0)
				eventCount = nowTime;
			nPower = ctrlAvgPower(pCtrl->pkParam.byMin_Slide);
//			app_Trace("group %lld fix %lld inter %d flag %d",nPower,tmPwFix,pCtrl->pkParam.byMin_Slide,(pMPStatus->dwAlmFlagEx & (1<<PW_INDEX)));
			if(pMPStatus->dwAlmFlagEx & (1<<PW_INDEX))
			{
				if (nPower <= tmPwFix)
				{//小于或等于恢复功率
					if(sys_getRecoverTime(&mins))
						dwDelay = (uint32)(mins*60);
//					app_Trace("1 delay %d %d",(nowTime - eventCount),dwDelay);
					if( ((uint32)(nowTime - eventCount)) >= dwDelay)
					{
						mpCSGWriteAlmARD2(0,0x28,GetSec(),0);
						pMPStatus->dwAlmFlagEx &= ~(1<<PW_INDEX);
						eventCount = nowTime;
					}
				}
				else
				{
					eventCount = nowTime;
				}
			}
			else
			{
				if (nPower > tmPwFix)
				{
					if(sys_getOccurTime(&mins))
						dwDelay = (uint32)(mins*60);
//					app_Trace("2 delay %d %d",(nowTime - eventCount),dwDelay);
					if(((uint32)(nowTime - eventCount)) >= dwDelay)
					{
						mpCSGWriteAlmARD2(0,0x28,GetSec(),1);
						pMPStatus->dwAlmFlagEx |= (1<<PW_INDEX);
						eventCount = nowTime;
					}
				}
				else
				{
					eventCount = nowTime;
				}
			}
		}
	}
}

void ctrlSaveData(void)
{
	TCtrlData *p=pGetCtrlData();
	TTime tTime;
	uint32 monTime;

	GetTime(&tTime);
	monTime = tTime.wYear*12+tTime.Mon;
	if(p->dwLastMSTM != monTime)
	{
		memset(p->ekSta.monDD,0,sizeof(p->ekSta.monDD));
		memset(&p->DData,0,sizeof(TDData));
		p->dwLastMSTM = monTime;
		ctrlNvRam2File();
	}
}

///////////////////////////////////////////////////////////////
//	函 数 名 : ctrlFreshDataDaemon
//	函数功能 : 控制数据监控
//	处理过程 :
//	备    注 :
//	作    者 : jiangjy
//	时    间 : 2015年4月9日
//	返 回 值 : void
//	参数说明 : void
///////////////////////////////////////////////////////////////
void ctrlFreshDataDaemon(void)
{
	static uint32 lastFreshTime = 0;
	static uint8 lastSaveCount=0;
	uint32 dwTime=GetSec();

	dwTime	= (dwTime/15);
	if(lastFreshTime != dwTime)
	{
		//15秒调用1次(交流供电进入)
		_ctrl_freshPData();
		_ctrl_freshDData();
		lastFreshTime	= dwTime;
		if(++lastSaveCount == 20)
		{//5分钟定时存贮,防止异常复位
			ctrlNvRam2File();
			lastSaveCount=0;
		}
	}
	_event_power();
}

void ctrlResetData(BOOL bData)
{//数据区初始化
TCtrlData *p=pGetCtrlData();
TTime tTime;
uint32 dwTime;

	//清功率数据
	memset(&p->PData,0,sizeof(p->PData));
	//清电能过程数据
	memset(&p->DData,0,sizeof(p->DData));
	//攻控
	if(bData)
	{
		int64	nPower_XDPKFix;		//临时限电控时功率值
		uint32	dwPDOnTime;			//临时限电的起始时间

		nPower_XDPKFix = p->pkSta.nPower_XDPKFix;
		dwPDOnTime = p->pkSta.dwPDOnTime;
		memset(&p->pkSta,0,sizeof(p->pkSta));

		p->pkSta.nPower_XDPKFix = nPower_XDPKFix;
		p->pkSta.dwPDOnTime = dwPDOnTime;
	}
	else
	{
		memset(&p->pkSta,0,sizeof(p->pkSta));
		memset(&p->ekSta,0,sizeof(p->ekSta));
	}
	GetTime(&tTime);
	dwTime		= Time2Min(&tTime);
	p->dwLastSTM = (dwTime/15)*15;
	p->dwLastMSTM = tTime.wYear*12+tTime.Mon;
	ctrlNvRam2File();
}

//获取电控数据 type 0-剩余电量/费 1-月电量
BOOL ctrlReadMEKData(uint8 id,HPARA hDATA)
{
	TCtrlData *p=pGetCtrlData();

	if(id>=10)
		return FALSE;
	*(DLONG *)hDATA = p->ekSta.monDD[id];
	return TRUE;
}

BOOL check_bdSta(void)
{
	TCtrlParam *pCtrl = pGetCtrlParam();
	
	if(pCtrl->commParam.bdFlag)
		return TRUE;
	if(gVars.autoBD&(BIT0|BIT1))
		return TRUE;
	return FALSE;
}
