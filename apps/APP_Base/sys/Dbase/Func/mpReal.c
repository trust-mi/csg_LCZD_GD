///////////////////////////////////////////////////////////////
//	文 件 名 : mpReal.c
//	文件功能 : 测量点实时数据
//	作    者 : 蒋剑跃
//	创建时间 : 2009年3月13日
//	项目名称 : 版本管理
//	操作系统 :
//	备    注 :
//	历史记录 : 增加精确电能存储
///////////////////////////////////////////////////////////////
#include <stdlib.h>
#include "app_base.h"
#include "../../CSG2019/CSG2019.h"
#include "SdataCenter.h"

TMPSData g_MPSData;
TMPSData *gMPSData=NULL;
const uint8 PMax[]={10,11,12,13,22,23,24,25};//对应MM表中的项目
const uint8 PMin[]={18,19,20,21,26,27,28,29};//对应MM表中的项目

BOOL mpReadHPCI(uint16 wMPNo,uint32 dwNo,uint32 *pCI,uint8 *pllCI);
BOOL mpReadCI(uint16 wMPNo,uint32 dwNo,uint32 *pCI);
void DiffAlarmProc(uint16 wMPNo,uint32 dwNo,uint32 dwCI);
void OverLoadAlarmProc(uint16 wMPNo,uint32 dwNo,int32 dwAI);
static void _brDataTDAlarm(uint16 wMpNo);
extern BOOL JC_GetDD(uint8 byType,uint32 *pDD);
extern BOOL JC_GetYC(uint8 byType,int32 *pYC);
extern BOOL JC_GetXL(uint8 byType,TXLDBase *pXL);
extern BOOL JC_GetAngUI(uint16 *pYC);
extern BOOL JC_GetHarm(uint8 byType,uint8 byPh,uint16 byNo,uint16 *pHarm);
extern BOOL JC_GetHarmP(uint8 byType,uint8 byPh,uint16 byNo,int32 *pHarm);
extern BOOL JC_GetHarmAng(uint8 byType,uint8 byPh,uint16 byNo,uint16 *pHarm);
extern BOOL JC_GetOtherValue(uint32 oad,HPARA hData,uint8 num);
extern BOOL JC_GetOther(uint16 wNo,HPARA hData);
extern BOOL JC_GetVol_Aux(uint16 *pVol);
extern void GetRatedCurVol(uint16 wMPNo,int32 *pNV,uint32 * pNA);
extern void InitCCOInfo(void);
extern void mpIerrPolarDaemon(uint16 wMPNo,uint8 byPhase);
extern void csgWriteAlm(uint16 wMPNo,TCsgAlm *pAlm);
extern void SetSYSLFlag(uint8 bySY, uint8 status);
extern void dealMetDiffTime(uint32 sendTime,uint32 revTime,uint32 metTime,uint32 *diffTime,uint8 *valid);

uint16 mpSwitchVip(uint16 mpno)
{//to do 增加重点
	return 0;
}

void mpClearData(uint16 mpno)
{//清除测量点数据
	TMPSData *p=gMPSData;
	uint8 byI;

	if(mpno > CSG_MAX_MP_NUM)
		return ;
	memset(&p->mpData1[mpno],0,sizeof(TMPData1));
	memset(&p->mpData2[mpno],0,sizeof(TMPData2));
	memset(&p->mpDataEx2[mpno],0,sizeof(TMPDataEx2));

	for (byI=0;byI<ArraySize(p->mpOverloadData);byI++)
	{
		if (p->mpOverloadData[byI].mpNo == mpno)
		{
			memset(&p->mpOverloadData[byI],0,sizeof(TMPOverLoad));
			break;
		}
	}
}

void _mpWriteCI2(uint16 wMPNo,uint32 dwNo,uint32 dwCI)
{
	TMPSData *p=gMPSData;
	TMPCIXL2 *pCIXL=&p->mpData1[wMPNo].RCIXL;
	uint32 dwI=dwNo/32;
	uint32 dwJ=dwNo%32;

//	Trace("write ci mp %d no %d value %d",wMPNo,dwNo,dwCI);
	if(dwNo >= MAX_DD_NUM)
		return;
	pCIXL->CI[dwNo].uhp.energy.dataval	= dwCI;
	pCIXL->ci_validflags[dwI] |= (1<<dwJ);
	pCIXL->ci_dbaseflags[dwI] |= (1<<dwJ);
	if((dwNo/5) < MAX_TIME_NUM)
		pCIXL->ci_freshtimes[dwNo/5]	= GetSec();
}

static void _VMaxMinDaemon(uint16 wMPNo,uint32 dwNo,int32 nAI)
{
TMPSData *p=gMPSData;
TMPAIDaySta *pAIDaySta;
TMPAIMonSta *pAIMonSta;
uint32 rated_vol = csg_mp_GetRatedVol(wMPNo);
uint16 wStartV;

	pAIDaySta=&p->mpData1[wMPNo].AIDaySta;
	pAIMonSta=&p->mpData1[wMPNo].AIMonSta;
	wStartV	= rated_vol/5;//(20% 额定电压)
	if(wStartV == 0)
		wStartV	= 3000;
	if(((uint32)nAI > pAIDaySta->MM[dwNo].dwVal)
		|| (pAIDaySta->MM[dwNo].dwTime == 0))
	{//日最大电压
		pAIDaySta->MM[dwNo].dwVal	= (uint32)nAI;
		pAIDaySta->MM[dwNo].dwTime	= GetSec();
	}
	if(((uint32)nAI > pAIMonSta->MM[dwNo].dwVal)
		|| (pAIMonSta->MM[dwNo].dwTime==0))
	{//月最大电压
		pAIMonSta->MM[dwNo].dwVal	= (uint32)nAI;
		pAIMonSta->MM[dwNo].dwTime	= GetSec();
	}
	if((uint16)nAI >= wStartV)
	{
		if(((uint32)nAI < pAIDaySta->MM[dwNo+3].dwVal)
			||(pAIDaySta->MM[3+dwNo].dwTime == 0))
		{//日最小电压
			pAIDaySta->MM[3+dwNo].dwVal	= nAI;
			pAIDaySta->MM[3+dwNo].dwTime= GetSec();
		}
		if(((uint32)nAI < pAIMonSta->MM[3+dwNo].dwVal)
			||(pAIMonSta->MM[3+dwNo].dwTime == 0))
		{//月最小电压
			pAIMonSta->MM[3+dwNo].dwVal	= nAI;
			pAIMonSta->MM[3+dwNo].dwTime= GetSec();
		}
	}
}

static void _PMaxMinDaemon(uint16 wMPNo,uint32 dwNo,int32 nAI)
{
	uint32 dwI=dwNo-6;
	TMPSData *p=gMPSData;
	TMPStatus *pMPStatus;
	TMPAIDaySta *pAIDaySta;
	TMPAIMonSta *pAIMonSta;
	uint32 dwPower,dwAI=(uint32)nAI;
    CSG_METER_T *p_mp = pGetMeter(wMPNo);
	TMPYC2 *pAI;
	int nPowerTmp,nPowerS=0;
	uint8 byI;
	uint16 wNo=wMPNo;
	uint32 rated_vol = csg_mp_GetRatedVol(wMPNo);
	uint32 rated_cur = csg_mp_GetRatedCurrent(wMPNo);
	uint32 rated_w = p_mp->cfg.extend.v_capacity*100;

	pMPStatus=&p->mpData1[wNo].MPStatus;
	pAIDaySta=&p->mpData1[wNo].AIDaySta;
	pAIMonSta=&p->mpData1[wNo].AIMonSta;
	pAI=&p->mpData2[wNo].AI;
	if(nAI < 0)
	{
		dwAI	= (uint32)(0-nAI);
	}
	if((dwAI > (uint32)abs((int32)pAIDaySta->MM[PMax[dwI]].dwVal))
		|| pAIDaySta->MM[PMax[dwI]].dwTime == 0 )
	{//日最大有功功率
		pAIDaySta->MM[PMax[dwI]].dwVal	= nAI;
		pAIDaySta->MM[PMax[dwI]].dwTime	= GetSec();
	}
	if((dwAI > (uint32)abs((int32)pAIMonSta->MM[PMax[dwI]].dwVal))
		|| (pAIMonSta->MM[PMax[dwI]].dwTime==0))
	{//月最大有功功率
		pAIMonSta->MM[PMax[dwI]].dwVal	= nAI;
		pAIMonSta->MM[PMax[dwI]].dwTime	= GetSec();
	}
	dwPower	= (rated_vol * rated_cur)/200;//(5% 额定电电流)
	dwPower	/= 1000;
	if((dwPower && (dwAI > dwPower))
		||(dwNo>=10))
	{
		if((dwAI < (uint32)abs((int32)pAIDaySta->MM[PMin[dwI]].dwVal))
			||(pAIDaySta->MM[PMin[dwI]].dwTime == 0))
		{//日最小功率
			pAIDaySta->MM[PMin[dwI]].dwVal	= nAI;
			pAIDaySta->MM[PMin[dwI]].dwTime	= GetSec();
		}
		if((dwAI < (uint32)abs((int32)pAIMonSta->MM[PMin[dwI]].dwVal))
			||(pAIMonSta->MM[PMin[dwI]].dwTime == 0))
		{//月最小功率
			pAIMonSta->MM[PMin[dwI]].dwVal	= nAI;
			pAIMonSta->MM[PMin[dwI]].dwTime	= GetSec();
		}
		if(dwPower)
		{
			for(byI=0;byI<3;byI++)
			{
				if(byI == 1)
				{
					if(p_mp->cfg.extend.linetype == 3)
						continue;
				}
				if((uint32)(pAI->ai_validflag & (9<<byI)) == (uint32)(9<<byI))
				{
					nPowerTmp	= pAI->YC[byI]*pAI->YC[byI+3]/10000;//0.1VA
					if(nPowerTmp < 0)
						nPowerS	-= nPowerTmp;
					else
						nPowerS	+= nPowerTmp;
				}
			}
			nPowerS = max( nPowerS, max(pAI->YC[25],pAI->YC[6]) ); //取大者（兼容测试）
			if (rated_w!=0)
			{//额定负荷
				if((uint32)nPowerS>pAIDaySta->MM_BP[2].dwVal || pAIDaySta->MM_BP[2].dwTime==0)
				{//日最大负载率
					pAIDaySta->MM_BP[2].dwVal = nPowerS*10000/rated_w;
					pAIDaySta->MM_BP[2].dwTime= GetSec();
				}
				if((uint32)nPowerS<pAIDaySta->MM_BP[3].dwVal || pAIDaySta->MM_BP[3].dwTime==0)
				{//日最小负载率
					pAIDaySta->MM_BP[3].dwVal = nPowerS*10000/rated_w;
					pAIDaySta->MM_BP[3].dwTime= GetSec();
				}
				if((uint32)nPowerS>pAIMonSta->MM_BP[2].dwVal || pAIMonSta->MM_BP[2].dwTime==0)
				{//月最大负载率
					pAIMonSta->MM_BP[2].dwVal = nPowerS*10000/rated_w;
					pAIMonSta->MM_BP[2].dwTime= GetSec();
				}
				if((uint32)nPowerS<pAIMonSta->MM_BP[3].dwVal || pAIMonSta->MM_BP[3].dwTime==0)
				{//月最小负载率
					pAIMonSta->MM_BP[3].dwVal = nPowerS*10000/rated_w;
					pAIMonSta->MM_BP[3].dwTime= GetSec();
				}
			}
		}
	}
	if(dwNo < 10)
	{
		if(dwAI == 0)
			pMPStatus->dwYXFlag	|= 1<<(dwNo-6);
		else
			pMPStatus->dwYXFlag	&= ~(1<<(dwNo-6));
	}
}

static void _IMaxMinDaemon(uint16 wMPNo,uint32 dwNo,int32 nAI)
{
	TMPSData *p=gMPSData;
	TMPAIDaySta *pAIDaySta;
	TMPAIMonSta *pAIMonSta;
	uint32 dwAI=(uint32)nAI,dwStartI;
	uint16 wNo=wMPNo;
	uint32 rated_cur=csg_mp_GetRatedCurrent(wMPNo);

	pAIDaySta=&p->mpData1[wNo].AIDaySta;
	pAIMonSta=&p->mpData1[wNo].AIMonSta;
	dwStartI	= rated_cur/20;//(5% 额定电电流)
	if(nAI < 0)
	{
		dwAI = (uint32)(0 - nAI);
	}
	if(dwAI > pAIDaySta->MM[dwNo+3].dwVal || pAIDaySta->MM[dwNo+3].dwTime==0 )
	{//日最大电流
		pAIDaySta->MM[dwNo+3].dwVal	= dwAI;
		pAIDaySta->MM[dwNo+3].dwTime= GetSec();
	}
	if(dwAI > pAIMonSta->MM[dwNo+3].dwVal || pAIMonSta->MM[dwNo+3].dwTime==0 )
	{//月最大电流
		pAIMonSta->MM[dwNo+3].dwVal	= dwAI;
		pAIMonSta->MM[dwNo+3].dwTime= GetSec();
	}
	if(dwStartI && (dwAI >= dwStartI))
	{
		if((dwAI < pAIDaySta->MM[29+dwNo].dwVal)||(pAIDaySta->MM[29+dwNo].dwTime == 0))
		{//日最小电流
			pAIDaySta->MM[29+dwNo].dwVal	= dwAI;
			pAIDaySta->MM[29+dwNo].dwTime	= GetSec();
		}
		if((dwAI < pAIMonSta->MM[29+dwNo].dwVal)||(pAIMonSta->MM[29+dwNo].dwTime == 0))
		{//月最小电流
			pAIMonSta->MM[29+dwNo].dwVal	= dwAI;
			pAIMonSta->MM[29+dwNo].dwTime	= GetSec();
		}
	}
}

static void _PEMaxMinDaemon(uint16 wMPNo,uint32 dwNo,int32 nAI)
{
	TMPSData *p=gMPSData;
	TMPYC2 *pAI;
	TMPAIDaySta *pAIDaySta;
	TMPAIMonSta *pAIMonSta;
	uint32 dwAI;
	int32 nPower,nPower2;
	uint16 wNo=wMPNo;
	uint32 rated_vol = csg_mp_GetRatedVol(wMPNo);
	uint32 rated_cur = csg_mp_GetRatedCurrent(wMPNo);

	if(dwNo != 14)
		return;

	pAI		= &p->mpData2[wNo].AI;
	pAIDaySta=&p->mpData1[wNo].AIDaySta;
	pAIMonSta=&p->mpData1[wNo].AIMonSta;
	if(nAI < 0)
		dwAI	= (uint32)(0-nAI);
	else
		dwAI	= (uint32)nAI;
	if(pAI->YC[6] < 0)
		nPower2	= 0-pAI->YC[6];
	else
		nPower2	= pAI->YC[6];
	nPower	= (int32)((rated_vol * rated_cur)/200);//(5% 额定电电流)
	nPower	/= 1000;
	if(nPower && (nPower2 > nPower))
	{//至少1相正常工作时才能计算最大最小功率因素
		if(dwNo == 14)
		{
			if(dwAI > pAIDaySta->MM[30].dwVal || pAIDaySta->MM[30].dwTime==0 )
			{//日最大功率因素
				pAIDaySta->MM[30].dwVal	= dwAI;
				pAIDaySta->MM[30].dwTime= GetSec();
			}
			if(dwAI > pAIMonSta->MM[30].dwVal || pAIMonSta->MM[30].dwTime==0 )
			{//月最大功率因素
				pAIMonSta->MM[30].dwVal	= dwAI;
				pAIMonSta->MM[30].dwTime= GetSec();
			}
			if((dwAI < pAIDaySta->MM[31].dwVal)||(pAIDaySta->MM[31].dwTime == 0))
			{//日最小功率因素
				pAIDaySta->MM[31].dwVal	= dwAI;
				pAIDaySta->MM[31].dwTime= GetSec();
			}
			if((dwAI < pAIMonSta->MM[31].dwVal)||(pAIMonSta->MM[31].dwTime == 0))
			{//月最小功率因素
				pAIMonSta->MM[31].dwVal	= dwAI;
				pAIMonSta->MM[31].dwTime= GetSec();
			}
		}
	}
}

static void _I0MaxMinDaemon(uint16 wMPNo,int32 nAI)
{
	TMPSData *p=gMPSData;
	TMPAIDaySta *pAIDaySta;
	TMPAIMonSta* pAIMonSta;
	uint32 dwAI=(uint32)nAI;
	uint16 wNo=wMPNo;

	pAIDaySta	= &p->mpData1[wNo].AIDaySta;
	pAIMonSta = &p->mpData1[wNo].AIMonSta;
	if(nAI < 0)
	{
		dwAI	= (uint32)(0-nAI);
	}
	if(dwAI > pAIDaySta->MM[9].dwVal || pAIDaySta->MM[9].dwTime==0 )
	{//日最大电流
		pAIDaySta->MM[9].dwVal	= dwAI;
		pAIDaySta->MM[9].dwTime = GetSec();
	}
	if (dwAI > pAIMonSta->MM[9].dwVal || pAIMonSta->MM[9].dwTime == 0)
	{//月最大电流
		pAIMonSta->MM[9].dwVal = dwAI;
		pAIMonSta->MM[9].dwTime = GetSec();
	}
	if ((dwAI < pAIDaySta->MM[35].dwVal) || (pAIDaySta->MM[35].dwTime == 0))
	{//日最小电流
		pAIDaySta->MM[35].dwVal = dwAI;
		pAIDaySta->MM[35].dwTime = GetSec();
	}
	if ((dwAI < pAIMonSta->MM[35].dwVal) || (pAIMonSta->MM[35].dwTime == 0))
	{//月最小电流
		pAIMonSta->MM[35].dwVal = dwAI;
		pAIMonSta->MM[35].dwTime = GetSec();
	}
}

static void _analyzer_stop(uint16 mp,int32 nAi)
{
	TMPSData *p = gMPSData;
	CSG_THRESHOLD_T thr;
	uint32 threshold;
	uint32 timeCount,nowSec = GetSec();

	if(p->adwLastTime[mp] == 0)
		p->adwLastTime[mp] = nowSec;
	sys_CSGGetThreshold(&thr);
	if(abs(nAi) <= 3000)	//功率小于0.3KW不判断
	{//数据无效，清除判断过程数据
		p->adwCalDD[mp] = 0;
		p->stopDDFlag[mp]	= 0;
	}
	else
	{
		//先计算，兼容先采集p后采集电能的情况
		timeCount = (uint32)(nowSec - p->adwLastTime[mp]);
		p->adwCalDD[mp] += timeCount*abs(nAi);
		if(p->stopDDFlag[mp] == 0x03)
		{
			//阈值处理
			threshold = thr.th_ddStop;
			if(threshold == 0)
				threshold = 10;//默认0.1kWh
			//单位规整
			threshold *= 60*60*100;//时*分*功率单位(4个小数)

			//数据判断
//			Trace("stop adwCalDD %d timeCount %d AI %d threshold %d ",p->adwCalDD[mp],timeCount,nAi,threshold);
			if(p->adwCalDD[mp] >= threshold)
			{
				if((p->abyStop[mp/8] & (1<<(mp&0x07))) == 0)
				{
					mpCSGWriteAlmARD2(mp,0x2E,GetSec(),1);
					p->abyStop[mp/8] |= (1<<(mp&0x07));
				}
				p->adwCalDD[mp]	= 0;
			}
		}
	}
	p->adwLastTime[mp] = nowSec;
}

/*static */void _mpWriteAI2(uint16 wMPNo,uint32 dwNo,int32 nAI)
{
	TMPSData *p = gMPSData;
	TMPYC2 *pAI=&p->mpData2[wMPNo].AI;

	if(dwNo < ArraySize(pAI->YC))
	{
		pAI->YC[dwNo] = nAI;
		pAI->ai_validflag |= (1<<dwNo);
		pAI->ai_dbaseflag |= (1<<dwNo);
		pAI->last_freshtime = GetSec();
	}

	if(csg_mp_IsPublic(wMPNo))
	{
		if(dwNo < 3)
			_VMaxMinDaemon(wMPNo,dwNo,nAI);
		else if(dwNo < 6)
			_IMaxMinDaemon(wMPNo,dwNo,nAI);
		else if(dwNo < 14)
			_PMaxMinDaemon(wMPNo,dwNo,nAI);
		else if(dwNo < 18)//(dwNo == 14)
			_PEMaxMinDaemon(wMPNo,dwNo,nAI);
		else if(dwNo == 18)
			_I0MaxMinDaemon(wMPNo,nAI);
	}
	if(dwNo == 6)
		_analyzer_stop(wMPNo,nAI);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : mpCSGWriteAIEx
//	函数功能 : 南网扩充写AI
//	处理过程 :
//	备    注 :
//	作    者 : jiangjy
//	时    间 : 2015年5月5日
//	返 回 值 : void
//	参数说明 : uint16 wMPNo,
//				uint32 dwNo,0~1,A相失压次数、时间,...,6~7A相失流次数、时间,...,
//					12~13A相潮流反向次数、时间...16~17C相潮流反向次数、时间
//				uint32 dwAI
///////////////////////////////////////////////////////////////
void mpCSGWriteAIEx(uint16 wMPNo,uint32 dwNo,uint32 dwAI)
{
TMPSData *p=gMPSData;
uint16 wNo=wMPNo;
TCsgAlm Alm;
uint8 byI;
uint8 byALM[9] = {0x16,0x17,0x18,0x13,0x14,0x15,0x0D,0x0E,0x0F};
BOOL bRc;
	
	if((dwNo<=17)||((dwNo>=35)&&(dwNo<=36))||((dwNo>=30)&&(dwNo<=33)))//33逆相序
	{
		if(dwNo == 0)
			p->mpData1[wNo].abyCSGFlag[0]	= 0;
		else if(dwNo == 6)
			p->mpData1[wNo].abyCSGFlag[1]	= 0;
		else if(dwNo == 12)
			p->mpData1[wNo].abyCSGFlag[2]	= 0;
		if(((dwNo % 2) == 0)||(dwNo == 35)||((dwNo>=30)&&(dwNo<=33)))
		{//判断次数发生变化
			if (dwAI)
			{
				if (p->mpData2[wNo].AI.aiex_validflags[dwNo/8]&(1<<(dwNo&0x07)))
				{
					bRc = TRUE;
					if (p->mpData2[wNo].AI.AIEx[dwNo] == dwAI)
						bRc = FALSE;
					
					if (TRUE == bRc)
					{
						if(dwNo == 35)//全失压
							mpCSGWriteAlmARD2(wMPNo,0x19,GetSec(),1);
						else if ((dwNo>=30)&&(dwNo<=32))//断相
							mpCSGWriteAlmARD2(wMPNo,(uint8)(0x1d+dwNo-30),GetSec(),1);
						else if(dwNo == 33)//逆相序
							mpCSGWriteAlmARD2(wMPNo,0x03,GetSec(),1);
						else if(dwNo/2 < ArraySize(byALM))
							mpCSGWriteAlmARD2(wMPNo,byALM[dwNo/2],GetSec(),1);
						p->mpData1[wNo].abyCSGFlag[dwNo/6]	|= (1<<(dwNo%6));
					}
				}
			}
		}
		p->mpData2[wNo].AI.AIEx[dwNo]	= dwAI;
		
		bRc = TRUE;
#if(APP_SEL == APP_JZQ)
	#if(MUSER == MAR_SHEN_ZHEN)
		bRc = TRUE;
	#else
		bRc = FALSE;
	#endif
#endif
		if(TRUE == bRc)													//集中器不产生总次数变化
		{
			if((dwNo%6) == 5)
			{
				if(p->mpData1[wNo].abyCSGFlag[dwNo/6] && (p->mpData2[wNo].AI.aiex_validflags[dwNo/8] & (1<<(dwNo&0x07))))
				{//次数发生变化
					memset(&Alm,0,sizeof(TCsgAlm));
					Alm.Head.byStatus	= 1;
					Alm.Head.dwTime		= GetSec();
					Alm.Head.wMPNo		= wMPNo;
					Alm.Head.byAlmNo		= (uint8)(0x40+dwNo/6);
					Alm.Head.byType		= (uint8)(15+dwNo/6);
					if(dwNo/6 == 0)
					{
						for(byI=0;byI<3;byI++)
						{
							Alm.Ard.Ard15.staTime[2-byI]= (uint16)p->mpData2[wNo].AI.AIEx[dwNo-2*byI];
							Alm.Ard.Ard15.Num[2-byI]	= (uint16)p->mpData2[wNo].AI.AIEx[dwNo-2*byI-1];
						}
					}
					else if(dwNo/6 == 1)
					{
						for(byI=0;byI<3;byI++)
						{
							Alm.Ard.Ard16.staTime[2-byI]= (uint16)p->mpData2[wNo].AI.AIEx[dwNo-2*byI];
							Alm.Ard.Ard16.Num[2-byI]	= (uint16)p->mpData2[wNo].AI.AIEx[dwNo-2*byI-1];
						}
					}
					else if(dwNo/6 == 2)
					{
						for(byI=0;byI<3;byI++)
						{
							Alm.Ard.Ard17.staTime[2-byI]= (uint16)p->mpData2[wNo].AI.AIEx[dwNo-2*byI];
							Alm.Ard.Ard17.Num[2-byI]	= (uint16)p->mpData2[wNo].AI.AIEx[dwNo-2*byI-1];
						}
					}
					csgWriteAlm(wMPNo,&Alm);
				}
				p->mpData1[wNo].abyCSGFlag[dwNo/6]	= 0;
			}
		}
		p->mpData2[wNo].AI.aiex_validflags[dwNo/8]	|= (1<<(dwNo&0x07));
	}
}

BOOL mpCSGReadAIEx(uint16 wMPNo,uint32 dwNo,uint32 *pdwAI)
{
TMPSData *p=gMPSData;
uint16 wNo=wMPNo;

	if(!csg_mp_IsPublic(wNo))
		return FALSE;
	*pdwAI	= p->mpData2[wNo].AI.AIEx[dwNo];
	return ((p->mpData2[wNo].AI.aiex_validflags[dwNo/8]	& (1<<(dwNo&0x07))) != 0);
}


void mpResetData(void)
{//初始化测量点数据
	TMPSData *pMPSData=gMPSData;
	TTime tTime;
	uint16 wI;
	
	for(wI=0;wI<CSG_MAX_MP_NUM;wI++)
	{
		pMPSData->mpDataEx2[wI].dwLastOKTime = GetSec();	//初始化最后一次通信时间
		pMPSData->mpDataEx2[wI].OldTxNum = pMPSData->mpDataEx2[wI].TxNum;
		pMPSData->adwCalDD[wI]		= 0;					//累加电度
		pMPSData->adwLastTime[wI]	= GetMSecs();			//上次运算时间
		
		pMPSData->mpStatusEx[wI].dwYXFlag = 0;
		memset((uint8*)&pMPSData->mpData2[wI].AI.aiex_validflags[0],0,sizeof(pMPSData->mpData2[wI].AI.aiex_validflags));
	}
	GetTime(&tTime);
	pMPSData->dwPubMPLastDSTM	= (gVars.dwRunTime/1440)*1440;
	
	memset(pMPSData->dwDiffCI,0,sizeof(pMPSData->dwDiffCI));
	memset(pMPSData->byDiffTag,0,sizeof(pMPSData->byDiffTag));
	memset(pMPSData->byDiffSta,0,sizeof(pMPSData->byDiffSta));
	
	memset(pMPSData->abyTimeErr,0,sizeof(pMPSData->abyTimeErr));
	memset(pMPSData->abyBatErr,0,sizeof(pMPSData->abyBatErr));
	memset(pMPSData->abyFlyErr,0,sizeof(pMPSData->abyFlyErr));
	memset(pMPSData->abCIDrop,0,sizeof(pMPSData->abCIDrop));
	memset(pMPSData->abySegBG,0,sizeof(pMPSData->abySegBG));
	memset(pMPSData->abyDDAlm,0,sizeof(pMPSData->abyDDAlm));
	memset(pMPSData->flagInfo,0,sizeof(pMPSData->flagInfo));
	memset(pMPSData->adwLastTime,0,sizeof(pMPSData->adwLastTime));
	memset(pMPSData->stopDDFlag,0,sizeof(pMPSData->stopDDFlag));
	memset(pMPSData->abyPhaseErr,0,sizeof(pMPSData->abyPhaseErr));
	memset(pMPSData->abyStop,0,sizeof(pMPSData->abyStop));
	memset(pMPSData->mpChangeFlag,0,sizeof(pMPSData->mpChangeFlag));


	//后来加的用于判断抄表失败的标识
	memset(pMPSData->CallMeterErr,0,3*100);
	memset(pMPSData->CallMeterSucc,0,3*100);
	
	pMPSData->newMeterNum = 0;
	memset((uint8*)&pMPSData->newMeters[0],0,sizeof(pMPSData->newMeters));

	//清除电能表数据
	memset(pMPSData->mpData1,0,sizeof(pMPSData->mpData1));

	memset(pMPSData->mpData2,0,sizeof(pMPSData->mpData2));

	//清除事件过程数据
	memset(pMPSData->CSGDDErr,0,sizeof(pMPSData->CSGDDErr));
	
	//电表数据
	memset(pMPSData->MetPara,0,sizeof(pMPSData->MetPara));
	InitCCOInfo();
	
}

///////////////////////////////////////////////////////////////
//	函 数 名 : mpDataNvRam2File
//	函数功能 : 在掉电时将NvRam中的数据保存到文件中
//	处理过程 :
//	备    注 :
//	作    者 : jjy
//	时    间 : 2009年3月13日
//	返 回 值 : void
//	参数说明 : void
///////////////////////////////////////////////////////////////
void mpDataNvRam2File(void)
{
	TMPSData *p=gMPSData;
	uint32 dwFileLen=sizeof(TMPSData);
	TFileWrite FW;
	char iszName[120]={0};

	GetFileFullName(FILE_MPSDATA,iszName);
	p->dwImagicB	= IMAGIC_START;
	p->dwImagicE	= IMAGIC_END;
	FW.iszName	= iszName;
	FW.idwOffset= 0;
	FW.ipvBuf	= gMPSData;
	FW.idwBufLen= dwFileLen;
	FileWrite(&FW);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : mpDataInit
//	函数功能 : 测量点数据初始化
//	处理过程 : 创建实时数据空间
//	备    注 :
//	作    者 : jiangjy
//	时    间 : 2015年4月7日
//	返 回 值 : void
//	参数说明 : void
///////////////////////////////////////////////////////////////
void mpDataInit(void)
{
	uint32 dwFileLen=sizeof(TMPSData);
	TFileRead FR;
	TFileInfo FI;
	char szName[120]={0};
	uint32 nowTime = GetSec()/60/1440*1440;

    GetFileFullName(FILE_MPSDATA,szName);
	gMPSData = &g_MPSData;
	if((gMPSData->dwImagicB == IMAGIC_START)
		&& (gMPSData->dwImagicE == IMAGIC_END))
		return;
	if(!FileGetInfo(szName,&FI))
	{
		CreateFixed(szName,dwFileLen);
		memset(gMPSData,0,sizeof(TMPSData));
		return ;
	}
	FR.iszName	= szName;
	FR.idwOffset= 0;
	FR.idwBufLen= min(FI.FileLen,sizeof(TMPSData));
	FR.ipvBuf	= gMPSData;
	FileRead(&FR);
	if(FI.FileLen != dwFileLen)
		CreateFixed(szName,dwFileLen);
	else
	{
		if(gMPSData->dwPubMPLastDSTM != nowTime)
			memset(gMPSData->mpChangeFlag,0,sizeof(gMPSData->mpChangeFlag));
	}

	return ;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : mpWriteCI
//	函数功能 : 保存测量点当前电量数据
//	处理过程 :
//	备    注 : 电度序号0~4正有、5~9反有、10~14正无、15~19反无
//20~39 1~4象限无功、40~42A~C相正有、43~45A~C反有、46~48A~C相正无、49~51A~C反无	、52铜损、53铁损\54-剩余电度
// 55-59组合有功
//	作    者 : jjy
//	时    间 : 2009年3月14日
//	返 回 值 : void
//	参数说明 : uint16 wMPNo,
//				uint32 dwNo,
//				uint32 dwCI
///////////////////////////////////////////////////////////////
void mpWriteCI(uint16 wMPNo,uint32 dwNo,uint32 dwCI)
{
	TMPSData *p=gMPSData;
	TMPCIXL2 *pCIXL=&p->mpData1[wMPNo].RCIXL;
	uint32 dwOldCI=dwCI;
	BOOL bRc;
	BOOL bStop;

	bStop = FALSE;
	if ((dwNo==0) || (dwNo==5))	//生成电能表停走事件、示度下降事件
	{
		if (mpReadCI(wMPNo,dwNo,&dwOldCI))
		{
			if (dwCI == dwOldCI)
			{//电能相等
				if((uint32)(GetSec() - pCIXL->ci_freshtimes[dwNo/5]) >= 30)
				{//刷新时间超过30s,预防相同任务连续采集引起停走告警
					if(0 == dwNo)
						p->stopDDFlag[wMPNo] |= BIT0;
					if(5 == dwNo)
						p->stopDDFlag[wMPNo] |= BIT1;
				}
			}
			else
			{
				p->adwCalDD[wMPNo] = 0;						//累加电度
				p->stopDDFlag[wMPNo] = 0;

				if(p->abyStop[(wMPNo)/8] & (1<<((wMPNo)&0x07)))
				{
					p->abyStop[(wMPNo)/8] &= ~(1<<((wMPNo)&0x07));
					bStop = TRUE;
				}
			}

			if(wMPNo)
			{
#if((MUSER == MAR_GUANG_DONG)||(MUSER == MAR_GUANG_ZHOU))		//此处应对广东计量功能台体测试
				if (dwNo == 0)									//示度下降仅对正向有功进行判断
#else
				if (TRUE)
#endif
				{
					if(dwCI < dwOldCI)
					{
						if (dwOldCI >= 99999900)							//电能表电量走满自动复零不判断为示度下降
							bRc = FALSE;
						else if (p->abCIDrop[(wMPNo)/8]&(1<<((wMPNo)&0x07)))
							bRc = FALSE;
						else
							bRc = TRUE;

						if (bRc)
						{
							mpCSGWriteAlmARD3(wMPNo,0x2C,dwNo,dwCI);		//示度下降发生
							p->abCIDrop[(wMPNo)/8] |= (1<<((wMPNo)&0x07));
						}

					}
					else if((dwCI >= dwOldCI))								//示度下降恢复
						p->abCIDrop[(wMPNo)/8] &= ~(1<<((wMPNo)&0x07));
				}
			}
		}
	}
	
	_mpWriteCI2(wMPNo,dwNo,dwCI);
	if (dwNo == 0)
		DiffAlarmProc(wMPNo,dwNo,dwCI);
	
	if (bStop)
		mpCSGWriteAlmARD2(wMPNo,0x2E,GetSec(),0);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : mpWriteAI
//	函数功能 : 写测量点遥测数据
//	处理过程 :
//	备    注 : 0~2A~C电压、3~5A~C电流、6~9总及A~C有、10~13无功率、14~17总及A~C功率因素、
//             18零序电流、19~21A~C电压相位角、22~24A~C电流相位角、25~28视在功率、29-频率(0.001Hz) 30~33 15分钟平均功率
//	作    者 : 蒋剑跃
//	时    间 : 2009年3月13日
//	返 回 值 : void
//	参数说明 : uint16 wMPNo,
//				uint32 dwNo,
//				int32 nAI
///////////////////////////////////////////////////////////////
void mpWriteAI(uint16 wMPNo,uint32 dwNo,int32 nAI)
{
	if (dwNo == 25)
		OverLoadAlarmProc(wMPNo,dwNo,nAI);
	_mpWriteAI2(wMPNo,dwNo,nAI);
	if (dwNo == 5)
		_brDataTDAlarm(wMPNo);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : mpWriteDayCI
//	函数功能 : 保存表计测量点上日冻结电量数据
//	处理过程 :
//	备    注 :
//	作    者 : jjy
//	时    间 : 2010年7月6日
//	返 回 值 : void
//	参数说明 : uint8 byDay, -- 1:昨日 2：前日 3：大前日
//				uint16 wMPNo,uint32 dwNo,uint32 dwCI
///////////////////////////////////////////////////////////////
void mpWriteDayCI(uint8 byDay,uint16 wMPNo,uint32 dwNo,uint32 dwCI)
{
	TMPSData *p=gMPSData;
	TMPCIXL2 *pDCIXL;
	TMPCIXL2 *pMCIXL;
	uint8 byI=(uint8)dwNo/32;
	uint8 byJ=(uint8)dwNo%32;
	uint16 wNo=wMPNo;
	TTime ttime;

	//上日数据存在数组0位置，其他存在1位置
	if(byDay == 1)
		byDay	= 0;
	else
		byDay	= 1;

	if(dwNo >= MAX_DD_NUM)
		return;
	pDCIXL	= &p->mpData1[wNo].DCIXL[byDay];
	pMCIXL  = &p->mpData1[wNo].MonCIXL;
	pDCIXL->CI[dwNo].uhp.energy.dataval = dwCI;
	pDCIXL->CI[dwNo].uhp.energy.decimalval	= 0;
	pDCIXL->ci_validflags[byI]	|= (1<<byJ);
	pDCIXL->ci_dbaseflags[byI]	|= (1<<byJ);
	if((dwNo/5) < ArraySize(pDCIXL->ci_freshtimes))
	{
		pDCIXL->ci_freshtimes[dwNo/5]	= GetSec();
	}
	if(csg_mp_IsZBPort(wNo))
	{
		GetTime(&ttime);
		if((uint8)(ttime.Day-byDay) == 1)
		{
			pMCIXL->CI[dwNo].uhp.energy.dataval	= dwCI;
			pMCIXL->CI[dwNo].uhp.energy.decimalval  = 0;
			pMCIXL->ci_validflags[byI]	|= (1<<byJ);
			pMCIXL->ci_dbaseflags[byI]	|= (1<<byJ);
			if((dwNo/5) < ArraySize(pMCIXL->ci_freshtimes))
				pMCIXL->ci_freshtimes[dwNo/5] = GetSec();
		}
	}
}

///////////////////////////////////////////////////////////////
//	函 数 名 : mpWriteMCI
//	函数功能 : 保存表计测量点上月冻结电量数据(上一结算日)
//	处理过程 :
//	备    注 :
//	作    者 : jjy
//	时    间 : 2009年3月14日
//	返 回 值 : void
//	参数说明 : uint16 wMPNo,uint32 dwNo,uint32 dwCI
///////////////////////////////////////////////////////////////
void mpWriteMCI(uint16 wMPNo,uint32 dwNo,uint32 dwCI)
{
TMPSData *p=gMPSData;
TMPCIXL2 * pMonCIXL;
uint32 dwI=dwNo/32;
uint32 dwJ=dwNo%32;
uint16 wNo=wMPNo;

	if(dwNo >= MAX_DD_NUM)
		return;
	pMonCIXL=&p->mpData1[wNo].MonCIXL;
	pMonCIXL->CI[dwNo].uhp.energy.dataval = dwCI;
	pMonCIXL->CI[dwNo].uhp.energy.decimalval  = 0;
	pMonCIXL->ci_validflags[dwI] |= (1<<dwJ);
	pMonCIXL->ci_dbaseflags[dwI] |= (1<<dwJ);
	if((dwNo/5) < ArraySize(pMonCIXL->ci_freshtimes))
		pMonCIXL->ci_freshtimes[dwNo/5]	= GetMSecs();
}

///////////////////////////////////////////////////////////////
//	函 数 名 : mpReadCI
//	函数功能 : 读测量点实时电量数据
//	处理过程 :
//	备    注 :
//	作    者 : jiangjy
//	时    间 : 2015年4月8日
//	返 回 值 : BOOL
//	参数说明 : uint16 wMPNo,
//				uint32 dwNo,
//				uint32 *pCI
///////////////////////////////////////////////////////////////
BOOL mpReadCI(uint16 wMPNo,uint32 dwNo,uint32 *pCI)
{
	TMPSData *p=gMPSData;
	TMPCIXL2 *pCIXL=&p->mpData1[wMPNo].RCIXL;
	uint32 dwI=dwNo/32;
	uint32 dwJ=dwNo%32;

	if(dwNo >= MAX_DD_NUM)
		return FALSE;
	if(wMPNo == 0)
	{
		uint32 jcdd[OOP_FULL_RATES];

		if(dwNo < 40)
			JC_GetDD((uint8)(dwNo/5),&jcdd[0]);
		else if(dwNo < 52)
			JC_GetDD((uint8)(9+dwNo-40),&jcdd[0]);
		else if(dwNo>=55 && dwNo<=59)
			JC_GetDD(8,&jcdd[0]);
		else if((dwNo>=60)&&(dwNo<=69))
			JC_GetDD((uint8)((dwNo-60)/5+21),&jcdd[0]);
	}
	*pCI = pCIXL->CI[dwNo].uhp.energy.dataval;
	return ((pCIXL->ci_validflags[dwI]&(1<<dwJ)) != 0);
}

BOOL mpReadHPCI(uint16 wMPNo,uint32 dwNo,uint32 *pCI,uint8 *pllCI)
{
	TMPSData *p=gMPSData;
	TMPCIXL2 *pCIXL=&p->mpData1[wMPNo].RCIXL;
	uint32 dwI=dwNo/32;
	uint32 dwJ=dwNo%32;

	if(dwNo >= MAX_DD_NUM)
		return FALSE;
	*pCI	= pCIXL->CI[dwNo].uhp.energy.dataval;
	if(pllCI)
		*pllCI = pCIXL->CI[dwNo].uhp.energy.decimalval;
	return ((pCIXL->ci_validflags[dwI]&(1<<dwJ)) != 0);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : mpReadMCI
//	函数功能 : 终端存储的月冻结数据(月末表计日冻结数据)
//	处理过程 :
//	备    注 :
//	作    者 : jjy
//	时    间 : 2009年3月14日
//	返 回 值 : void
//	参数说明 : uint16 wMPNo,uint32 dwNo,uint32 dwCI
///////////////////////////////////////////////////////////////
BOOL mpReadMCI(uint16 wMPNo,uint32 dwNo,uint32 *pCI)
{
    return FALSE;
}

BOOL mpReadAI(uint16 wMPNo,uint32 dwNo,int32 *pAI)
{
	TMPSData *p=gMPSData;
	TMPYC2 *pMPAI;
	uint16 wNo=wMPNo;

	if(dwNo > 29)
		return FALSE;
	if(wMPNo == 0)
	{
		uint8 idx = 0xFF;
		int32 jcyc[6];
		if(dwNo < 3)													//电压
			idx = 0;
		else if(dwNo < 6)												//电流
			idx = 1;
		else if(dwNo < 10)												//有功功率
			idx = 2;
		else if(dwNo < 14)												//无功功率
			idx = 3;
		else if(dwNo < 17)												//功率因数
			idx = 4;
		else if (dwNo == 18)											//零线电流
			idx = 8;
		else if((dwNo>=19) && (dwNo<25))								//电压相位角
			idx = 5;
		else if((dwNo>=25) && (dwNo<29))								//视在功率
			idx = 6;
		else if (dwNo == 29)											//电网频率
			idx = 9;
		if(idx < 0xFF)
		{
			if (idx == 5)
				JC_GetAngUI((uint16*)&jcyc[0]);
			else
				JC_GetYC(idx,&jcyc[0]);
		}
	}
	pMPAI	= &p->mpData2[wNo].AI;
	*pAI	= pMPAI->YC[dwNo];
	return ((pMPAI->ai_validflag & (1<<dwNo))!=0);
}

BOOL mpProxyData(uint16 wMPNo,uint32 oad,HPARA hData,uint8 num)
{
	if(wMPNo == 0)
		return JC_GetOtherValue(oad,hData,num);
	return FALSE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : mpWriteXL
//	函数功能 : 保存当前需量数据
//	处理过程 :
//	备    注 : 0~4正有、5~9反有、10~14正无、15~19反无
//	作    者 : jjy
//	时    间 : 2009年3月14日
//	返 回 值 : void
//	参数说明 : uint16 wMPNo,
//				uint32 dwNo,
//				TXL *pXL
///////////////////////////////////////////////////////////////
void mpWriteXL(uint16 wMPNo,uint32 dwNo,TXL *pXL)
{
	TMPSData *p=gMPSData;
	TMPCIXL2 *pCIXL;
	TMPCIXL2 *pDCIXL;
	uint32 dwTime=Time2Sec(&pXL->Time);
	uint16 wNo=wMPNo;
	uint8 byTNo=0;

	if(dwNo>=MAX_XL_NUM)
		return;
	else
		byTNo=(uint8)dwNo/5;
	pCIXL	= &p->mpData1[wNo].RCIXL;
	pDCIXL	= &p->mpData1[wNo].DCIXL[0];
	//当前需量--需量清零已在交采实现
// 	if(dwNo == 0)
// 	{
// 		if((pCIXL->XL[dwNo].dwValue)&&(pCIXL->XL[dwNo].dwTime)&&(pCIXL->xl_validflag&(1<<dwNo))
// 			&&(pXL->dwValue==0)&&(dwTime==0)&&(p->mpData1[wNo].byXLclean == 0))
// 			mpCSGWriteERD2(2,wNo,GetSec());
// 	}
	pCIXL->XL[dwNo].dwValue	= pXL->dwValue;
	pCIXL->XL[dwNo].dwTime	= dwTime;
	pCIXL->xl_validflag	|= (1<<dwNo);
	pCIXL->xl_freshtime[byTNo]	= GetSec();
	//日需量(预置)(目前非载波表用实时冻结冻)
	if((pDCIXL->xl_validflag & (1<<dwNo)) == 0)
	{//日需量(预置)
		pDCIXL->XL[dwNo].dwValue= pXL->dwValue;
		pDCIXL->XL[dwNo].dwTime	= dwTime;
		pDCIXL->xl_validflag	 |= (1<<dwNo);
		pDCIXL->xl_freshtime[byTNo]	= GetSec();
	}
}

BOOL mpReadXL(uint16 wMPNo,uint32 dwNo,TXL *pXL)
{
	TMPSData *p=gMPSData;
	TMPCIXL2 *pCIXL;
	uint16 wNo=wMPNo;

	if(dwNo >= MAX_XL_NUM)
		return FALSE;
	if(wMPNo == 0)
	{
		TXLDBase jcxl[5];
		JC_GetXL((uint8)(dwNo/5),&jcxl[0]);
	}
	pCIXL=&p->mpData1[wNo].RCIXL;
	pXL->dwValue	= pCIXL->XL[dwNo].dwValue;
	Sec2Time(pCIXL->XL[dwNo].dwTime,&pXL->Time);
	return ((pCIXL->xl_validflag&(1<<dwNo)) != 0);
}

void mpWriteDayXL(uint16 wMPNo,uint32 dwNo,TXL *pXL)
{
	TMPSData *p=gMPSData;
	TMPCIXL2 *pDCIXL;
	uint16 wNo=wMPNo;
	uint8 byTNo;

	if (dwNo>=MAX_XL_NUM)
		return;
	else
		byTNo=(uint8)dwNo/5;
	pDCIXL	= &p->mpData1[wNo].DCIXL[0];
	pDCIXL->XL[dwNo].dwValue = pXL->dwValue;
	pDCIXL->XL[dwNo].dwTime = Time2Sec(&pXL->Time);
	pDCIXL->xl_validflag |= (1<<dwNo);
	pDCIXL->xl_freshtime[byTNo]= GetSec();
}

///////////////////////////////////////////////////////////////
//	函 数 名 : mpWriteMonXL
//	函数功能 : 保存表计上月冻结需量数据
//	处理过程 :
//	备    注 : 0~4正有、5~9反有、10~14正无、15~19反无
//	作    者 : jjy
//	时    间 : 2009年3月14日
//	返 回 值 : void
//	参数说明 : uint16 wMPNo,
//				uint32 dwNo,
//				TXL *pXL
///////////////////////////////////////////////////////////////
void mpWriteMonXL(uint16 wMPNo,uint32 dwNo,TXL *pXL)
{
	TMPSData *p=gMPSData;
	TMPCIXL2 *pMonCIXL;
	uint32 dwTime=Time2Sec(&pXL->Time);
	uint16 wNo=wMPNo;
	uint8 byNo;

	if (dwNo>=MAX_XL_NUM)
		return;
	byNo		= (uint8)(dwNo/5);
	pMonCIXL	= &p->mpData1[wNo].MonCIXL;
	pMonCIXL->XL[dwNo].dwValue= pXL->dwValue;
	pMonCIXL->XL[dwNo].dwTime	= dwTime;
	pMonCIXL->xl_validflag		|= (1<<dwNo);
	pMonCIXL->xl_freshtime[byNo]	= GetSec();
}

BOOL mpReadMonXL(uint16 wMPNo,uint32 dwNo,TXL *pXL)
{
	TMPSData *p=gMPSData;
	TMPCIXL2 *pCIXL;
	uint16 wNo=wMPNo;

	if (dwNo>=MAX_XL_NUM)
		return FALSE;
	pCIXL=&p->mpData1[wNo].MonCIXL;
	pXL->dwValue	= pCIXL->XL[dwNo].dwValue;
	Sec2Time(pCIXL->XL[dwNo].dwTime,&pXL->Time);
	return ((pCIXL->xl_validflag&(1<<dwNo)) != 0);
	return FALSE;
}

BOOL mpReadXB(uint16 wMPNo,uint32 dwDI,uint16 *pHarm)
{
	if (wMPNo == 0)
		return JC_GetHarm((uint8)(HLBYTE(dwDI)-0x0A),(uint8)(LHBYTE(dwDI)-1),LLBYTE(dwDI),pHarm);
	else
		return FALSE;
}

BOOL mpReadHarmP(uint16 wMPNo,uint32 dwDI,int32 *pHarm)
{
	if (wMPNo == 0)
		return JC_GetHarmP((uint8)(HLBYTE(dwDI)-0x0C),(uint8)(LHBYTE(dwDI)-1),LLBYTE(dwDI),pHarm);
	else
		return FALSE;
}

BOOL mpReadHarmAng(uint16 wMPNo,uint32 dwDI,uint16 *pHarm)
{
	if (wMPNo == 0)
		return JC_GetHarmAng((uint8)(HLBYTE(dwDI)-0x0D),(uint8)(LHBYTE(dwDI)-1),LLBYTE(dwDI),pHarm);
	else
		return FALSE;
}

BOOL mpReadDMXB(uint16 wMPNo,uint8 byType,uint32 dwNo,int32 *pnAI)
{//byType : 0 当日数据  1：当月数据

	return FALSE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : mpReadMDx
//	函数功能 : 读断相数据
//	处理过程 :
//	备    注 :
//	作    者 : jiangjy
//	时    间 : 2015年4月8日
//	返 回 值 : BOOL
//	参数说明 : uint16 wMPNo,
//				uint32 dwNo,
//				uint32 *pdwData
///////////////////////////////////////////////////////////////
BOOL mpReadMDx(uint16 wMPNo,uint32 dwNo,uint32 *pdwData)
{//当月断相数据
	TMPSData *p=gMPSData;
	TMPAIMonSta *pMPAIMonSta;
	uint16 wNo=wMPNo;

	pMPAIMonSta=&p->mpData1[wNo].AIMonSta;
	*pdwData	= pMPAIMonSta->Other[dwNo];
	return ((pMPAIMonSta->dwFlagOther[dwNo/32]&(1<<(dwNo%32))) != 0);
}

BOOL mpReadDDx(uint16 wMPNo,uint32 dwNo,uint32 *pdwData)
{//当日断相数据
	TMPSData *p=gMPSData;
	TMPAIDaySta *pMPAIDaySta;
	uint16 wNo=wMPNo;

	pMPAIDaySta=&p->mpData1[wNo].AIDaySta;
	*pdwData	= pMPAIDaySta->Other[dwNo];
	return ((pMPAIDaySta->dwFlagOther[dwNo/32]&(1<<(dwNo%32))) != 0);
}

BOOL mpReadDxSySl(uint8 byType,uint16 wMPNo,uint32 dwNo,uint32 *pdwData)
{
	if(0 == byType)//日
		mpReadDDx(wMPNo,dwNo,pdwData);
	else //月
		mpReadMDx(wMPNo,dwNo,pdwData);
	return TRUE;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : mpWriteMetCfg
//	函数功能 : 从电表中读取的一些参数
//	处理过程 :
//	备    注 : 0自动抄表日、1~2当前电表常数、3~10时段参数、11~12起始电度 13自动抄表日2 14自动抄表日3 15~16电能表互感器变更
//	作    者 : jjy
//	时    间 : 2009年3月14日
//	返 回 值 : void
//	参数说明 : uint16 wMPNo,
//				uint32 dwNo,
//				uint32 dwPara
///////////////////////////////////////////////////////////////
void mpWriteMetCfg(uint16 wMPNo,uint32 dwNo,uint32 dwPara)
{
	TMPSData *p=gMPSData;
	TMetPara *pMetPara=&p->MetPara[wMPNo];

	if(dwNo && (dwNo < 3))
	{//脉冲常数
		if((pMetPara->MPPara[dwNo] != dwPara)
			&&(pMetPara->dwValidFlag & (1<<dwNo)))
		{
			uint32 Para[4];
			if(pMetPara->dwValidFlag & BIT1)
				Para[0]	= pMetPara->MPPara[1];
			else
				Para[0]	= 0xFFFFFFFF;
			if(pMetPara->dwValidFlag & BIT2)
				Para[1]	= pMetPara->MPPara[2];
			else
				Para[1]	= 0xFFFFFFFF;

			Para[2]		= Para[0];
			Para[3]		= Para[1];
			if(dwNo == 1)
				Para[2]	= dwPara;
			else
				Para[3]	= dwPara;
			mpCSGWriteAlmARD6(wMPNo,0x37,Para);
		}
	}
	if((dwNo > 2) && (dwNo < 11))
	{
		if((pMetPara->MPPara[dwNo] != dwPara)
			&&(pMetPara->dwValidFlag	& (1<<dwNo)))
			p->abySegBG[(wMPNo)/8]	|= 1<<((wMPNo)&0x07);
// 		if((dwNo == 10)
// 			&&(p->abySegBG[(wMPNo)/8] & (1<<((wMPNo)&0x07))))
// 		{
// 			mpCSGWriteAlmARD1(wMPNo,0x36,1);
// 			p->abySegBG[(wMPNo)/8] &=  ~(1<<((wMPNo)&0x07));
// 		}
	}
	if((dwNo == 15)||(dwNo == 16))
	{//互感器
		if((pMetPara->MPPara[dwNo] != dwPara)
			&&(pMetPara->dwValidFlag & (1<<dwNo)))
		{
			uint16 Para[4];
			if(pMetPara->dwValidFlag & (1<<16))
				Para[0]	= (uint16)pMetPara->MPPara[16];
			else
				Para[0]	= 0xFFFF;
			if(pMetPara->dwValidFlag & (1<<15))
				Para[1]	= (uint16)pMetPara->MPPara[15];
			else
				Para[1]	= 0xFFFF;

			Para[2]		= Para[0];
			Para[3]		= Para[1];
			if(dwNo == 16)
				Para[2]	= (uint16)dwPara;
			else
				Para[3]	= (uint16)dwPara;
			mpCSGWriteAlmARD5(wMPNo,0x38,Para);
		}
	}
	if((dwNo >= 17) && (dwNo < 23))
	{
		if((pMetPara->MPPara[dwNo] != dwPara)
			&&(pMetPara->dwValidFlag	& (1<<dwNo)))
			p->abySegBG[(wMPNo)/8]	|= 1<<((wMPNo)&0x07);
		if((dwNo == 22)
			&&(p->abySegBG[(wMPNo)/8] & (1<<((wMPNo)&0x07))))
		{
			mpCSGWriteAlmARD1(wMPNo,0x36,1);
			p->abySegBG[(wMPNo)/8] &=  ~(1<<((wMPNo)&0x07));
		}
	}
	pMetPara->MPPara[dwNo]	= dwPara;
	pMetPara->dwValidFlag	|= (1<<dwNo);
}

BOOL mpReadMetCfg(uint16 wMPNo,uint32 dwNo,uint32 *pdwPara)
{
	if(wMPNo == 0)
	{
		*pdwPara = gVars.ACSCfg.wConst;
		return TRUE;
	}
	switch(dwNo)
	{
	case 1: *pdwPara = 5000; return TRUE;
	case 2: *pdwPara = 5000; return TRUE;
	}
    return FALSE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : mpClearDx
//	函数功能 : 清测量点断相数据
//	处理过程 :
//	备    注 :
//	作    者 : jiangjy
//	时    间 : 2015年4月9日
//	返 回 值 : BOOL
//	参数说明 : uint16 wMPNo
///////////////////////////////////////////////////////////////
BOOL mpClearDx(uint16 wMPNo)
{//清断相数据

	return TRUE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : mpReadCJTime
//	函数功能 : 读测量点实时数据采集时间
//	处理过程 :
//	备    注 :
//	作    者 : jiangjy
//	时    间 : 2015年4月18日
//	返 回 值 : BOOL
//	参数说明 : uint16 wMPNo,
//				uint32 dwNo,0~3 实时电量采集时间(正有、反有、正无、反无)
//							4~7 实时需量量采集时间(正有、反有、正无、反无)
//							8-遥测刷新时间 9~12上月电量采集时间(正有、反有、正无、反无)
//							13~16上月需量采集时间(正有、反有、正无、反无)
//							..
//							20~27-预付费采集时间(20-通断电抄表时间 21-预付费抄表时间 22- 开盖次数抄表时间 24-时段编程次数抄表时间)
//				uint32 *pdwTime
///////////////////////////////////////////////////////////////
BOOL mpReadCJTime(uint16 wMPNo,uint32 dwNo,uint32 *pdwTime)
{
	TMPSData *p=gMPSData;
	uint16 wNo=wMPNo;

	if(dwNo < 4)
	{//电量刷新时间
		*pdwTime	= p->mpData1[wNo].RCIXL.ci_freshtimes[dwNo];
		return ((p->mpData1[wNo].RCIXL.ci_validflags[0] & (1<<(dwNo*5))) != 0);
	}
	else if(dwNo < 8)
	{//需量
		*pdwTime	= p->mpData1[wNo].RCIXL.xl_freshtime[dwNo-4];
		return ((p->mpData1[wNo].RCIXL.xl_validflag & (1<<((dwNo-4)*5))) != 0);
	}
	else if(dwNo == 8)
	{//遥测刷新时间
		*pdwTime	= p->mpData2[wNo].AI.last_freshtime;
		return (p->mpData2[wNo].AI.ai_validflag != 0);
	}
	else if(dwNo < 13)
	{//上月电量刷新时间
		*pdwTime	= p->mpData1[wNo].MonCIXL.ci_freshtimes[dwNo];
		return ((p->mpData1[wNo].MonCIXL.ci_validflags[0] & (1<<((dwNo-9)*5))) != 0);
	}
	else if(dwNo < 17)
	{//需量
		*pdwTime	= p->mpData1[wNo].MonCIXL.xl_freshtime[dwNo-4];
		return ((p->mpData1[wNo].MonCIXL.xl_validflag & (1<<((dwNo-13)*5))) != 0);
	}
	return FALSE;
}

//刷新时间
void mpTime_fresh(uint16 mpno,uint32 secs)
{
	TMPSData *p=gMPSData;
	uint32 nowTime = GetSec();
	
	//相对终端当前时间 过去为-，未来为+
	if(nowTime > secs)
		p->mpData1[mpno].diffTime = (int32)(secs - nowTime);
	else
		p->mpData1[mpno].diffTime = -((int32)(nowTime - secs));
#if(MOS_MSVC)
	p->mpData1[mpno].diffTime  = 6*60;
#endif
	p->mpData1[mpno].timeFlag |= BIT0;
}
//检查是否超过5分钟
BOOL mpTime_getDiff(uint16 mpno,int32 *diffTime)
{
	TMPSData *p=gMPSData;
	
	if(mpno >= CSG_MAX_MP_NUM)
		return FALSE;
	if(p->mpData1[mpno].timeFlag == 0)
		return FALSE;
	if(diffTime)
		*diffTime = p->mpData1[mpno].diffTime;
	return TRUE;
}

//检查是否超过5分钟
BOOL mpTime_checkOverFlag(uint16 mpno)
{
	TMPSData *p=gMPSData;
	
	if(mpno >= CSG_MAX_MP_NUM)
		return FALSE;
	if(p->mpData1[mpno].timeFlag == 0)
		return FALSE;
	if(abs(p->mpData1[mpno].diffTime) < (5*60))
		return FALSE;
	if(abs(p->mpData1[mpno].diffTime) > (120*60))
		return FALSE;
	return TRUE;
}

//终端对时
void mpTime_setTime(int32 diffTime)
{
	TMPSData *p=gMPSData;
	uint16 i;

	for (i=1;i<CSG_MAX_MP_NUM;i++)
	{
		if(p->mpData1[i].timeFlag&BIT0)
			p->mpData1[i].diffTime+=diffTime;
	}
}

static void _save_diffTime(uint16 mpno,uint32 sendTime,uint32 revTime,uint32 metTime,uint32 saveTime)
{
	uint32 diffTime,tmp;
	uint8 data[32];
	uint8 len = 0;
	uint8 valid,i;
	TTime tTime;

	dealMetDiffTime(sendTime,revTime,metTime,&diffTime,&valid);
	data[len++] = dt_octet_str;
	data[len++] = 23;
	
	diffTime = DWBin2Bcd(diffTime);
	//终端和电表时钟差秒数
	data[len++] = LLBYTE(diffTime);
	data[len++] = LHBYTE(diffTime);
	data[len++] = HLBYTE(diffTime);
	data[len++] = HHBYTE(diffTime);
	//数据有效性
	data[len++] = valid;
	for(i=0;i<3;i++)
	{
		if(i == 0)
			tmp = sendTime;
		else if(i == 1)
			tmp = revTime;
		else
			tmp = metTime;
		Sec2Time(tmp,&tTime);
		data[len++] = Bin2Bcd(tTime.Sec);
		data[len++] = Bin2Bcd(tTime.Min);
		data[len++] = Bin2Bcd(tTime.Hour);
		data[len++] = Bin2Bcd(tTime.Day);
		data[len++] = Bin2Bcd(tTime.Mon);
		data[len++] = (uint8)(WBin2Bcd(tTime.wYear)-0x2000);
	}
	db_WriteRecordData(mpno,0xE1009D00,saveTime,data,(uint16)len);
}

static void _mpWritePubMeterData(uint16 wMPNo,uint32 dwNo,uint32 dwData)
{
	TMPSData *p=gMPSData;
	uint16 wNo=wMPNo;
	uint32 pData[6] = {0};

	if(dwNo == 2)
		p->mpData1[wNo].byXLclean = 0;
	if((dwNo <= 1)
		&&(p->mpData1[wNo].ValidMetData[dwNo/8] & (1<<(dwNo&0x07)))
		&&(p->mpData1[wNo].MetData[dwNo] != dwData)
		)
	{//电表编程时间变化
//		p->mpData1[wNo].MetData[dwNo]	= dwData;
		if(dwNo == 1)
		{//次数变更
			mpCSGWriteAlmARD18(wMPNo,0x43,dwData);
		}
		else
		{
			mpCSGWriteAlmARD2(wMPNo,0x35,GetSec(),1);
		}
	}
	else if(/*(dwNo == 2)*/(dwNo == 3)    /*南科院科陆台体虚拟表不回复清零记录，直接用次数判断 */
		&&(p->mpData1[wNo].ValidMetData[dwNo/8] & (1<<(dwNo&0x07)))
		&&(p->mpData1[wNo].MetData[dwNo] != dwData)
		)
	{//需量清0次数变化
		p->mpData1[wNo].MetData[dwNo]	= dwData;
		mpCSGWriteAlmARD7(wMPNo,0x31);
		p->mpData1[wNo].byXLclean = 1;
	}
	else if(dwNo == 12)
	{//继电器变位
		if (p->mpData1[wNo].ValidMetData[dwNo/8] & (1<<(dwNo&0x07)))
		{
			if ((p->mpData1[wNo].MetData[dwNo]^dwData)&BIT4)
			{
				p->mpData1[wNo].MetData[dwNo]	= dwData;
				mpCSGWriteAlmARD12(wMPNo,0x3B);
			}
		}
	}
	else if((dwNo == 21)
		&&(p->mpData1[wNo].ValidMetData[dwNo/8] & (1<<(dwNo&0x07)))
		&&(p->mpData1[wNo].MetData[dwNo]!= dwData))
	{//校时记录
		p->mpData1[wNo].MetData[dwNo]	= dwData;
		mpCSGWriteERD9CaliTime(wMPNo,dwData);
	}
	else if((dwNo == 18)
		&&(p->mpData1[wNo].ValidMetData[dwNo/8] & (1<<(dwNo&0x07)))
		&&(p->mpData1[wNo].MetData[dwNo]!= dwData))
	{//电表清零

		p->mpData1[wNo].MetData[dwNo]	= dwData;
		pData[0] = GetSec();
		pData[1] = dwData;
		mpCSGWriteERD3(0x0f,wMPNo,pData);
	}
	if ((dwNo>=13) && (dwNo<=15))
	{
		if((!(dwData & BIT0)) && (p->mpData1[wNo].MetData[dwNo]&BIT0))
		{//失压恢复
			mpCSGWriteAlmARD2(wMPNo,(uint8)(dwNo -13 +0x16),GetSec(),0);
		}
		if((!(dwData & BIT3)) && (p->mpData1[wNo].MetData[dwNo]&BIT3))
		{//失流恢复
			mpCSGWriteAlmARD2(wMPNo,(uint8)(dwNo -13 +0x13),GetSec(),0);
		}
		if((!(dwData & BIT6)) && (p->mpData1[wNo].MetData[dwNo]&BIT6))
		{//潮流反向恢复
			mpCSGWriteAlmARD2(wMPNo,(uint8)(dwNo -13 +0x0D),GetSec(),0);
		}
		if((!(dwData & BIT7)) && (p->mpData1[wNo].MetData[dwNo]&BIT7))
		{//断相恢复
			mpCSGWriteAlmARD2(wMPNo,(uint8)(dwNo -13 +0x1D),GetSec(),0);
		}
	}
#if(APP_SEL != APP_JZQ)
	if((dwNo>=26) && (dwNo<=28)
		&&(p->mpData1[wNo].ValidMetData[dwNo/8] & (1<<(dwNo&0x07)))
		&&(p->mpData1[wNo].MetData[dwNo] != dwData)
		)
	{
		mpCSGWriteAlmARD2(wMPNo,(uint8)(dwNo -26 +0x1A),GetSec(),1);
	}
#endif
	if((dwNo == 24)||(dwNo == 32))
	{
		if((p->mpData1[wNo].ValidMetData[dwNo/8] & (1<<(dwNo&0x07)))
		&&(p->mpData1[wNo].MetData[dwNo] != dwData))
		{
			mpCSGWriteAlmARD1(wMPNo,0x36,1);
		}
	}
	if(dwNo == 36)
	{//广播校时
//		app_Trace("broad time %d now %d",p->mpData1[wNo].MetData[dwNo],dwData);
		if(p->mpData1[wNo].ValidMetData[dwNo/8] & (1<<(dwNo&0x07)))
		{
			if(p->mpData1[wNo].MetData[dwNo] != dwData)
			{
				mpCSGWriteERD13(0x19,wMPNo,dwData);
			}
		}
	}
	if(dwNo == 6)
	{//时间
		mpTime_fresh(wMPNo,dwData);
	}
	else if(dwNo == 31)
	{
		_save_diffTime(wMPNo,p->mpData1[wNo].MetData[29],p->mpData1[wNo].MetData[30],p->mpData1[wNo].MetData[6],dwData);
	}

	p->mpData1[wNo].MetData[dwNo]	= dwData;
	p->mpData1[wNo].ValidMetData[dwNo/8]	|= (1<<(dwNo&0x07));
	if(dwNo == 11)
	{
		{//电流反向
			mpIerrPolarDaemon(wMPNo,0);
			mpIerrPolarDaemon(wMPNo,1);
			mpIerrPolarDaemon(wMPNo,2);
		}
	}
	else if(dwNo == 16)
	{//逆相序
		//mpErrPhaseDaemon(wMPNo);
	}
}

/**************************************************************
 *	函 数 名 : mpWriteMeterData
 *	函数功能 : 写表的一些特殊数据
 *	处理过程 :
 *	备    注 :
 *	作    者 : jjy
 *	时    间 : 2007年12月17日
 *	返 回 值 : void
 *	参数说明 : uint16 wMPNo,
//				uint32 dwNo, 0--最近一次编程时间、1--最近一次编程次数
//				2--最近一次需量清零时间、3--最近一次需量清零次数
//				4--电表状态字（时钟电池电压(内部)），5--电网状态字，6--电表时间(相对于2000年的秒数)
//				7--电池工作时间,8--周休日状态字,9--剩余电量、10~16新645规约电表状态字
//				17--电表清零时间(相对于2000年的秒数)，18-电表清零次数
//				19-电表事件清零时间(相对于2000年的秒数)，20-电表事件清零次数
//				21-电表最近校时时间(相对于2000年的秒数)，22-电表校时次数,23-电表校时前时间(相对于2000年的秒数)
//				24-时段表编程总次数，25-最近一次时段表编程时间 26~28 ABC过压总次数 29~31 详见E1009D00中T1/T2/T3
//				uint32 dwData
**************************************************************/
void mpWriteMeterData(uint16 wMPNo,uint32 dwNo,uint32 dwData)
{
	if(dwNo == 6)
		mpCSGTimeErrDaemon(wMPNo,dwData);
	else if(dwNo == 10)//电能表时钟电池异常监控
		mpCSGBatErrDaemon(wMPNo,dwData);

	_mpWritePubMeterData(wMPNo,dwNo,dwData);
}

void mpWriteOtherData(uint16 wMPNo,uint32 dwNo,uint32 dwData)
{
	TMPSData *p=gMPSData;

	if((wMPNo>=CSG_MAX_MP_NUM)||(dwNo>=MAX_OTHER_NUM))
		return;

	p->mpData1[wMPNo].Other[dwNo]	= dwData;
	p->mpData1[wMPNo].dwFlagOther[dwNo/32] |= (1<<(dwNo%32));
}

//不存储数据
BOOL mpDealInfo(uint16 wMPNo,uint32 dwNo,uint32 dwData)
{
	TMPSData *p=gMPSData;

//	app_Trace("mpno %d index %d value %d flag %x",wMPNo,dwNo,dwData,p->flagInfo[wMPNo]);
	if(dwNo == 0)
	{//上次日冻结时间判断
		if(dwData)
		{
			if((p->flagInfo[wMPNo]&BIT1)==0)
			{
				p->flagInfo[wMPNo] |= BIT0;
				return TRUE;
			}
		}
		else
			p->flagInfo[wMPNo] &= ~(BIT0|BIT1);
	}
	else if(dwNo == 1)
	{
		if(((p->flagInfo[wMPNo] & (BIT0|BIT1)) == BIT0)&&(CSGAlmIsCheck(0x3E)))
		{
			TCsgAlm Alm;
			TTime tTime;

			memset(&Alm,0,sizeof(TCsgAlm));
			Sec2Time(dwData,&tTime);
			Alm.Head.dwTime		= GetSec();
			Alm.Head.wMPNo		= wMPNo;
			Alm.Head.byType		= 13;
			Alm.Head.byAlmNo		= 0x3E;
			Alm.Head.byStatus	= 1;
			Alm.Ard.Ard13.dwMetTime	= dwData;
			Alm.Ard.Ard13.dwSysTime	= GetSec();
			p->flagInfo[wMPNo] |= BIT1;
			csgWriteAlm(wMPNo,&Alm);
//			app_Trace("day time err %d-%d-%d %d:%d",tTime.wYear,tTime.Mon,tTime.Day,tTime.Hour,tTime.Min);
		}
	}
	return FALSE;
}

/**************************************************************
 *	函 数 名 : mpReadMeterData
 *	函数功能 : 读测量点一些数据特殊
 *	处理过程 :
 *	备    注 :
 *	作    者 : jjy
 *	时    间 : 2007年11月16日
 *	返 回 值 : BOOL
 *	参数说明 : uint16 wMPNo,
//				uint32 dwNo,
//				uint32 dwNo, 0--最近一次编程时间、1--最近一次编程次数
//				2--最近一次需量清零时间、3--最近一次需量清零次数
//				4--电表状态字（时钟电池电压(内部)），5--电网状态字，6--电表时间(相对于2000年的秒数)
//				7--电池工作时间,8--周休日状态字,9--剩余电量、10~16新645规约电表状态字
//				17--电表清零时间(相对于2000年的秒数)，18-电表清零次数
//				19-电表事件清零时间(相对于2000年的秒数)，20-电表事件清零次数
//				21-电表最近校时时间(相对于2000年的秒数)，22-电表校时次数,23-电表校时前时间(相对于2000年的秒数)
//				24-时段表编程总次数，25-最近一次时段表编程时间 26~28 ABC过压总次数 29~31 详见E1009D00中T1/T2/T3
//				uint32 *pData
**************************************************************/
BOOL mpReadMeterData(uint16 wMPNo,uint32 dwNo,uint32 *pData)
{
	TMPSData *p=gMPSData;
	TMPData1 *pMPData1;
	uint16 wNo=wMPNo;

	if((wMPNo>=CSG_MAX_MP_NUM)||(dwNo>=MAX_METDATA_NUM))
		return FALSE;
	if(wNo == 0)
	{
        JC_GetOther((uint16)dwNo,NULL); 
	}
	pMPData1	= &p->mpData1[wNo];
	*pData		= pMPData1->MetData[dwNo];
	return ((pMPData1->ValidMetData[dwNo/8] & (1<<(dwNo&0x07))) != 0);
}

BOOL mpReadOtherData(uint16 wMPNo,uint32 dwNo,uint32 *pData)
{
	TMPSData *p=gMPSData;
	TMPData1 *pMPData1;
	uint16 wNo=wMPNo;
	
	if((wMPNo>=CSG_MAX_MP_NUM)||(dwNo>=MAX_OTHER_NUM))
		return FALSE;
	pMPData1	= &p->mpData1[wNo];
	*pData		= pMPData1->Other[dwNo];
	return ((pMPData1->dwFlagOther[dwNo/8] & (1<<(dwNo&0x07))) != 0);
}

static void mpCSGVHgSta(uint16 wMPNo,uint32 dwAddMins)
{//南网电压合格率越限统计

}

void mpFreshSta(uint16 wMPNo,uint32 dwAddMins)
{//一分钟进入一次
	TMPSData *p=gMPSData;
	TMPData1 *pMPData1;
	uint8 byI;
	uint16 wNo=wMPNo;

	if(wNo > MAX_MULTIMETER_NUM)
		return;
	pMPData1=&p->mpData1[wNo];
	for(byI=0;byI<4;byI++)
	{
		if(pMPData1->MPStatus.dwYXFlag & (1<<byI))
		{//功率为0时间
			pMPData1->AIDaySta.Other[byI+30]++;
			pMPData1->AIMonSta.Other[byI+30]++;
		}
	}
	//电压合格率判断
	mpCSGVHgSta(wMPNo,dwAddMins);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : mpWritePrepaid
//	函数功能 : 写入预付费信息函数
//				最近一次远程控制通电时间、断电时间
//				开盖次数、最近一次开盖时间
//				时段编程次数、最近一次时段编程时间
//              23组合有功总
//	备    注 :
//	作    者 : jjy
//	时    间 : 2009年3月14日
//	返 回 值 : void
//	参数说明 : uint16 wNo,uint32 dwNo,uint32 dwCI
//0 状态、(上1次)跳闸 合闸发生时刻 上1次总购电数、(当前)剩余金额、上1次累计购电金额、(当前)透支金额
//8 开盖次数 9最近一次开盖时间 10 时段编程次数 11最近一次时段编程时间 12 电池工作时间 13编程总次数
//14最近一次编程发生时刻 15电表清零总次数 16最近一次清零发生时刻 17需量清零总次数 18最近一次清零发生时刻
//19事件清零总次数 20最近一次清零发生时刻 21 校时总次数 22 最近一次校时前时刻 23最近一次校时后时间
//24最近一次开盖结束时间 25开端钮盒次数 26最近一次开端钮盒时间 27最近一次开端钮盒结束时间
//28电表掉电次数 29最近一次掉电时间 30最近一次掉电结束时间
///////////////////////////////////////////////////////////////
void mpWritePrepaid(uint16 wMPNo,uint32 dwNo,uint32 dwCI)
{
	TMPSData *p=gMPSData;
	TMPCIXL2 *pCIXL=&p->mpData1[wMPNo].RCIXL;
	TMPCIXL2 *pDCIXL=&p->mpData1[wMPNo].DCIXL[0];
	TMPCIXL2 *pMCIXL=&p->mpData1[wMPNo].MonCIXL;
	TTime ttime;

	if(dwNo == 4)
	{//预付费告警
		mpCSGPayAlmDaemon(wMPNo,dwCI);
	}
	if (dwNo >= MAX_PREPAID_NUM)
		return;
	GetTime(&ttime);
	pCIXL->pre_data.dwPrepaid[dwNo]		= dwCI;
	pCIXL->pre_data.dwPrepaidValidFlag[dwNo/32]	|= (1<<dwNo%32);
	//zhj 2014.3.24 购用电信息
	if(dwNo < 3)
		pCIXL->pre_data.dwPrepaidFreshTime[0]	= GetSec();
	else if(dwNo<8)
	{
		if((pDCIXL->pre_data.dwPrepaidValidFlag[dwNo/32] & (1<<dwNo%32)) == 0)
		{//无对应的日初数据
			pDCIXL->pre_data.dwPrepaid[dwNo]	= dwCI;
			pDCIXL->pre_data.dwPrepaidValidFlag[dwNo/32] |= (1<<dwNo%32);
			pDCIXL->pre_data.dwPrepaidFreshTime[1]	= GetSec();
		}
		if(((pMCIXL->pre_data.dwPrepaidValidFlag[dwNo/32] & (1<<dwNo%32)) == 0)
			&&(ttime.Day == 1))
		{//无对应的月初数据
			pMCIXL->pre_data.dwPrepaid[dwNo]	= dwCI;
			pMCIXL->pre_data.dwPrepaidValidFlag[dwNo/32] |= (1<<dwNo%32);
			pMCIXL->pre_data.dwPrepaidFreshTime[1]	= GetSec();
		}
		pCIXL->pre_data.dwPrepaidFreshTime[1]	= GetSec();
	}
	else if(dwNo < 14)
		pCIXL->pre_data.dwPrepaidFreshTime[dwNo-6]	= GetSec();
	else if(dwNo > 23)
		pCIXL->pre_data.dwPrepaidFreshTime[3]	= GetSec();
	if (dwNo >= 28)
	{
		if((pDCIXL->pre_data.dwPrepaidValidFlag[dwNo/32] & (1<<dwNo%32)) == 0)
		{
			pDCIXL->pre_data.dwPrepaid[dwNo]	= dwCI;
			pDCIXL->pre_data.dwPrepaidValidFlag[dwNo/32] |= (1<<dwNo%32);
			pDCIXL->pre_data.dwPrepaidFreshTime[1]	= GetSec();
		}
	}
}

BOOL mpReadPrepaid(uint16 wMPNo,uint32 dwNo,uint32 *pCI)
{
	TMPSData *p=gMPSData;
	TMPCIXL2 *pCIXL=&p->mpData1[wMPNo].RCIXL;
	
	*pCI	= pCIXL->pre_data.dwPrepaid[dwNo];	
	return ((pCIXL->pre_data.dwPrepaidValidFlag[dwNo/32] & (1<<dwNo%32)) != 0);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : mpWriteAIEx
//	函数功能 : 写扩充遥测数据
//	处理过程 :
//	备    注 :
//	作    者 : jiangjy
//	时    间 : 2015年4月23日
//	返 回 值 : void
//	参数说明 : uint16 wMPNo,
//				uint32 dwNo,0~1,A相失压次数、时间,...,6~7A相失流次数、时间,...,
//					12~13A相潮流反向次数、时间...18~19A相过流次数、时间
//				uint32 dwAI
///////////////////////////////////////////////////////////////
void mpWriteAIEx(uint16 wMPNo,uint32 dwNo,uint32 dwAI)
{
	TMPSData *p=gMPSData;
	uint16 wNo=wMPNo;

	mpCSGWriteAIEx(wNo,dwNo,dwAI);

	p->mpData2[wNo].AI.AIEx[dwNo]	= dwAI;
	p->mpData2[wNo].AI.aiex_validflags[dwNo/8]	|= (1<<(dwNo&0x07));
}

BOOL mpReadAIEx(uint16 wMPNo,uint32 dwNo,uint32 *pdwAI)
{
	TMPSData *p=gMPSData;
	uint16 wNo=wMPNo;

	*pdwAI	= p->mpData2[wNo].AI.AIEx[dwNo];
	return ((p->mpData2[wNo].AI.aiex_validflags[dwNo/8]	& (1<<(dwNo&0x07))) != 0);
}

#if(MUSER == MAR_GUI_ZHOU)
void CSGDDErrDaemon(uint16 wMPNo)
{//1分钟进来一次
	TMPSData *p=gMPSData;
	uint16 wNo=wMPNo;
	uint32 dwFlyErr;
	uint32 dwTmp;
	uint32 dwTmp2 = 0;
	uint32 dwTmp1 = 0;
	uint32 dwPow = 0;
	uint32 speed[2] = {0};
	uint8 byI;
	uint8 byMask;
	CSG_THRESHOLD_T thr;
	if (wMPNo == 0)
		return;

	if (NULL == p)
		return;
	sys_CSGGetThreshold(&thr);
	dwFlyErr = thr.th_flyErr;
	if(dwFlyErr == 0)
		dwFlyErr = 10;
//	if (wMPNo == 1)
//		Trace("adwIncDD %d %d",p->CSGDDErr[wNo].adwIncDD[0],p->CSGDDErr[wNo].adwIncDD[1]);
	for(byI=0;byI<2;byI++)
	{
		if((p->CSGDDErr[wNo].byFlag & (1<<byI)) == 0)
		{
			p->CSGDDErr[wNo].adwIncDD[byI] = 0;
			p->CSGDDErr[wNo].dwLastDD[byI] = 0;
			if(p->mpData1[wNo].RCIXL.ci_validflags[0] & (1<<byI*5))
			{
				p->CSGDDErr[wNo].OldDD[byI]	= p->mpData1[wNo].RCIXL.CI[byI*5].uhp.energy.dataval;
				p->CSGDDErr[wNo].byFlag |= (1<<byI);
			}
		}
		else if(p->mpData1[wNo].RCIXL.ci_validflags[0] & (1<<byI*5))
		{
			if(p->mpData1[wNo].RCIXL.CI[byI*5].uhp.energy.dataval > p->CSGDDErr[wNo].OldDD[byI])
			{
				p->CSGDDErr[wNo].adwIncDD[byI]	+= (uint32)(p->mpData1[wNo].RCIXL.CI[byI*5].uhp.energy.dataval - p->CSGDDErr[wNo].OldDD[byI]);
				p->CSGDDErr[wNo].dwLastDD[byI] = p->mpData1[wNo].RCIXL.CI[byI*5].uhp.energy.dataval - p->CSGDDErr[wNo].OldDD[byI];
			}
			p->CSGDDErr[wNo].OldDD[byI]	= p->mpData1[wNo].RCIXL.CI[byI*5].uhp.energy.dataval;
		}
	}
	//开始判断前正常更新之前的电量p->CSGDDErr[wNo].OldDD[byI]
	if(p->mpData2[wNo].AI.ai_validflag & BIT6)
	{
		dwPow = abs(p->mpData2[wNo].AI.YC[6]);
		p->CSGDDErr[wNo].dwIncDD		+= dwPow;			//应该累加实时值
		dwTmp	= (uint32)(p->CSGDDErr[wNo].dwIncDD/60);							//每分钟+1次然后(单位:0.1Wh)

		byMask = 0;
		for(byI=0;byI<2;byI++)
		{
			if (p->CSGDDErr[wNo].dwLastTime[byI] != p->mpData1[wNo].RCIXL.ci_freshtimes[byI])
			{
				speed[byI] = (p->CSGDDErr[wNo].dwLastDD[byI]*3600) / (p->mpData1[wNo].RCIXL.ci_freshtimes[byI] - p->CSGDDErr[wNo].dwLastTime[byI]);
				p->CSGDDErr[wNo].dwLastTime[byI] = p->mpData1[wNo].RCIXL.ci_freshtimes[byI];
				byMask |= (uint8)(1<<byI);
			}
		}

		if (byMask)
		{
//			if (wMPNo == 2)
//				Trace("速度1:%d 速度2:%d 功率增量:%d 当前功率:%d",speed[0],speed[1],dwTmp,p->mpData2[wNo].AI.YC[6]);
//			if (wMPNo == 1)
//				Trace("正有电量:%u",p->CSGDDErr[wNo].adwIncDD[0]);
			if (dwPow != 0)
			{
				dwTmp1	= (speed[0]*100)/dwPow;					//单位:0.1Wh
				dwTmp2	= (speed[1]*100)/dwPow;
			}
			
//			if (wMPNo == 2)
//				Trace("飞走阈值:%u 正有增量:%d 反有增量:%d",dwFlyErr,dwTmp1,dwTmp2);
			if(dwTmp1 < dwTmp2)
				dwTmp1 = dwTmp2;
				
			if (dwTmp1 >= dwFlyErr)
			{
				if(dwTmp > 1000 || dwTmp1 >= 18)
				{
					if((p->abyFlyErr[wNo/8] & (1<<(wNo&0x07))) == 0)
					{
						p->abyFlyErr[wNo/8] |= (1<<(wNo&0x07));
						if (CSGAlmIsCheck(0x2D))
						{
							mpCSGWriteAlmARD3Ex(wNo,0x2D,1);
						}
					}
				}
				else														//飞走恢复
				{
					if((p->abyFlyErr[wNo/8] & (1<<(wNo&0x07))))
					{
						p->abyFlyErr[wNo/8] &= ~(1<<(wNo&0x07));
						if (CSGAlmIsCheck(0x2D))
						{
							mpCSGWriteAlmARD3Ex(wNo,0x2D,0);
						}
					}
				}
				p->CSGDDErr[wNo].adwIncDD[0]= 0;
				p->CSGDDErr[wNo].adwIncDD[1]= 0;
				p->CSGDDErr[wNo].dwLastDD[0] = 0;
				p->CSGDDErr[wNo].dwLastDD[1] = 0;
				p->CSGDDErr[wNo].dwIncDD = 0;
			}
		}
	}
}
#else
void CSGDDErrDaemon(uint16 wMPNo)
{//1分钟进来一次
	TMPSData *p=gMPSData;
	uint16 wNo=wMPNo;
	uint32 dwFlyErr;
	uint32 dwTmp;
	uint32 dwTmp2;
	uint8 byI;
	uint8 byMask;
	CSG_THRESHOLD_T thr;
	if (NULL == p)
		return;
	sys_CSGGetThreshold(&thr);
	dwFlyErr = thr.th_flyErr;
	if(dwFlyErr == 0)
		dwFlyErr = 10;
	for(byI=0;byI<2;byI++)
	{
		if((p->CSGDDErr[wNo].byFlag & (1<<byI)) == 0)
		{
			p->CSGDDErr[wNo].adwIncDD[byI] = 0;
			p->CSGDDErr[wNo].dwLastDD[byI] = 0;
			if(p->mpData1[wNo].RCIXL.ci_validflags[0] & (1<<byI*5))
			{
				p->CSGDDErr[wNo].OldDD[byI]	= p->mpData1[wNo].RCIXL.CI[byI*5].uhp.energy.dataval;
				p->CSGDDErr[wNo].byFlag |= (1<<byI);
			}
		}
		else if(p->mpData1[wNo].RCIXL.ci_validflags[0] & (1<<byI*5))
		{
			if(p->mpData1[wNo].RCIXL.CI[byI*5].uhp.energy.dataval > p->CSGDDErr[wNo].OldDD[byI])
			{
				p->CSGDDErr[wNo].adwIncDD[byI]	+= (uint32)(p->mpData1[wNo].RCIXL.CI[byI*5].uhp.energy.dataval - p->CSGDDErr[wNo].OldDD[byI]);
				p->CSGDDErr[wNo].dwLastDD[byI] = p->mpData1[wNo].RCIXL.CI[byI*5].uhp.energy.dataval - p->CSGDDErr[wNo].OldDD[byI];
			}
			p->CSGDDErr[wNo].OldDD[byI]	= p->mpData1[wNo].RCIXL.CI[byI*5].uhp.energy.dataval;
		}
	}
	//开始判断前正常更新之前的电量p->CSGDDErr[wNo].OldDD[byI]
	if(p->mpData2[wNo].AI.ai_validflag & BIT6)
	{
		p->CSGDDErr[wNo].dwIncDD += abs(p->mpData2[wNo].AI.YC[6]);			//应该累加实时值
		dwTmp	= (uint32)(p->CSGDDErr[wNo].dwIncDD/60);							//每分钟+1次然后(单位:0.1Wh)
		byMask = 0;
		for(byI=0;byI<2;byI++)
		{
			if (p->CSGDDErr[wNo].dwLastTime[byI] != p->mpData1[wNo].RCIXL.ci_freshtimes[byI])
			{
				p->CSGDDErr[wNo].dwLastTime[byI] = p->mpData1[wNo].RCIXL.ci_freshtimes[byI];
				byMask |= (uint8)(1<<byI);
			}
		}

		if (byMask)
		{
//			if (wMPNo == 1)
//				Trace("累计增量:%d 功率增量:%d 当前功率:%d",p->CSGDDErr[wNo].dwIncDD,dwTmp,p->mpData2[wNo].AI.YC[6]);
			if(dwTmp > 1000)														//0.1kWh(单位:0.1Wh)
			{
//				if (wMPNo == 1)
//					Trace("正有电量:%u",p->CSGDDErr[wNo].adwIncDD[0]);
				dwTmp2	= (p->CSGDDErr[wNo].adwIncDD[0]*100)/dwTmp;					//单位:0.1Wh
				dwTmp	= (p->CSGDDErr[wNo].adwIncDD[1]*100)/dwTmp;					//单位:0.1Wh
				
//				if (wMPNo == 1)
//					Trace("飞走阈值:%u 正有增量:%d 反有增量:%d",dwFlyErr,dwTmp2,dwTmp);
				if(dwTmp < dwTmp2)
					dwTmp = dwTmp2;
				if(dwTmp >= dwFlyErr)
				{
					if((p->abyFlyErr[wNo/8] & (1<<(wNo&0x07))) == 0)
					{
						p->abyFlyErr[wNo/8] |= (1<<(wNo&0x07));
						if (CSGAlmIsCheck(0x2D))
						{
							mpCSGWriteAlmARD3Ex(wNo,0x2D,1);
						}
					}
				}
				else														//飞走恢复
				{
					if((p->abyFlyErr[wNo/8] & (1<<(wNo&0x07))))
					{
						p->abyFlyErr[wNo/8] &= ~(1<<(wNo&0x07));
						if (CSGAlmIsCheck(0x2D))
						{
							mpCSGWriteAlmARD3Ex(wNo,0x2D,0);
						}
					}
				}
				p->CSGDDErr[wNo].adwIncDD[0]= 0;
				p->CSGDDErr[wNo].adwIncDD[1]= 0;
				p->CSGDDErr[wNo].dwLastDD[0] = 0;
				p->CSGDDErr[wNo].dwLastDD[1] = 0;
				p->CSGDDErr[wNo].dwIncDD = 0;
			}
		}
	}
}
#endif

///////////////////////////////////////////////////////////////
//	函 数 名 : mpFreshDataDaemon
//	函数功能 : 测量点数据刷新
//	处理过程 :
//	备    注 :
//	作    者 : jiangjy
//	时    间 : 2015年4月13日
//	返 回 值 : void
//	参数说明 : void
///////////////////////////////////////////////////////////////
void mpFreshDataDaemon(void)
{
	uint16 wI,wMPNo;
	uint32 dwTime=GetSec()/5;
	TMPSData *p=gMPSData;

	if(p->dwLastFreshTime == dwTime)
		return;

	for(wI=0;wI<CSG_MAX_MP_NUM;wI++)
	{
		if( ! csg_mp_IsValid(wI) )
			continue;
		wMPNo = wI;
		if((dwTime % 12) == 0)
		{//每分钟定时
			if(csg_mp_IsPublic(wMPNo))
			{
				CSGDDErrDaemon(wMPNo);
				mpEventDaemon(wMPNo);
				mpFreshSta(wMPNo,1);
			}
			else
			{//非考核用户只更新瞬时数据
				if((p->mpStatusEx[wMPNo].dwYXFlag&BIT30)==0)
					mpCommErr(wMPNo,NULL,TRUE);
			}
		}
	}
	//运算量数据刷新

	//模拟量数据刷新
	//.
	p->dwLastFreshTime = dwTime;
}

/**************************************************************
 *	函 数 名 : mpWriteOpen
 *	函数功能 : 写表的尾盖相关
 *	处理过程 :
 *	备    注 :
 *	作    者 : myk
 *	时    间 : 2013年2月24日
 *	返 回 值 : void
 *	参数说明 : uint8 byMPNo,
//			   uint32 dwNo,
//	0-尾盖打开次数,最近一次尾盖打开时间(相对于2000/1/1的秒数),尾盖打开结束时间
//	1-开表盖次数,最近一次开表盖时间(相对于2000/1/1的秒数),开表盖结束时间
//  2-磁场干扰次数,最近一次干扰时间(相对于2000/1/1的秒数),最近一次结束干扰时间
//	byNo BIT0 次数 BIT1 事件所有信息
//			   uint32 *pData
**************************************************************/
void mpWriteOpen(uint16 mpno,uint8 id,uint8 flag,uint32 *base,uint32 *data)
{
	TMPSData *p=gMPSData;
	TMPData2 *pMPData2;
	uint16 wNo=mpno;
	TMetEvent1 *pEvent;
	uint32 attr[7];
	uint8 i;
	uint8 happen=0;

	pMPData2 = &p->mpData2[wNo];
	if(id>=ArraySize(pMPData2->event1))
		return;
	pEvent = &pMPData2->event1[id];
	if(pEvent->valid)
	{//数据都有效
		if(base[0])
		{
			if((pEvent->count != base[0])||(pEvent->starTm != base[1]))
				happen = 2;//发生
			else if(pEvent->endTm != base[2])
				happen = 1;//恢复
			if(happen)
			{//数据有效且有变化
//				Trace("event no %d status %d",id,happen);
				happen--;//告警状态
				memset(attr,0,sizeof(attr));
				attr[0] = base[1];
				if(id<=1)
				{
					if(base[2])
					{
						attr[1] = base[2];
						attr[2] = (uint32)(data[6]-data[0]);
						attr[3] = (uint32)(data[7]-data[1]);
						attr[4] = (uint32)((data[8]+data[11])-(data[2]+data[5]));
						attr[5] = (uint32)((data[9]+data[10])-(data[3]+data[4]));
					}
				}
				else if(id == 2)
				{
					attr[0] = base[1];
					attr[1] = base[2];
					for (i=0;i<4;i++)
						attr[i+2] = data[i];
				}
				if(id == 0)
				{
					mpCSGWriteERD3(0x11,mpno,attr);
					mpCSGWriteAlmARD11(mpno,0x4D,happen,1,base[0],data);
				}
				else if(id == 1)
				{
					mpCSGWriteERD3(0x12,mpno,attr);
					mpCSGWriteAlmARD11(mpno,0x4E,happen,1,base[0],data);
				}
				else if(id == 2)
				{
					mpCSGWriteERD10(0x16,mpno,attr);
					mpCSGWriteAlmARD1(mpno,0x53,happen);
				}
				else if (id == 3)
				{
					mpCSGWriteAlmARD2(mpno,0x64,base[1],happen);
				}
			}
		}
	}
	pEvent->count = base[0];
	pEvent->starTm = base[1];
	pEvent->endTm = base[2];
	pEvent->valid = 1;
}


//////////////////////////////////////////////////////////////
//	函 数 名 : SortMaxToMin
//	函数功能 : 按照从大到小排列
//	处理过程 :
//	备    注 :
//	作    者 : myk
//	时    间 : 2013-1-16
//	返 回 值 : uint16
//	参数说明 : uint16 wValue, 输入的数据
//             uint8 bySize, 数组的大小
//			   uint16 *pWArray, 数组的指针
uint16 SortMaxToMin( uint16 wValue, uint8 bySize, uint16 *pWArray)
{
uint8 byNo1,byNo2;
uint16 wIN = wValue;
uint16 wTmp;

	for (byNo1=0;byNo1<bySize;byNo1++)
	{
		if ( pWArray[byNo1] <= wIN )
		{
			wTmp = pWArray[byNo1];
			pWArray[byNo1] = wIN;
			wIN = wTmp;
			for( byNo2=byNo1+1;byNo2<bySize;byNo2++)
			{
				wTmp = pWArray[byNo2];
				pWArray[byNo2] = wIN;
				wIN = wTmp;
			}
			break;
		}
	}
	return pWArray[bySize-1];
}

//////////////////////////////////////////////////////////////
//	函 数 名 : CalAverage
//	函数功能 : 计算平均值
//	处理过程 :
//	备    注 :
//	作    者 : 张东
//	时    间 : 2015-07-13
//	返 回 值 : uint16
//	参数说明 : uint16 wValue, 输入的数据
//             uint8 bySize, 数组的大小
//			   uint16 *pWArray, 数组的指针 0 整数 1 余数 2 计算次数
//////////////////////////////////////////////////////////////
uint16 CalAverage( uint16 wValue, uint8 bySize, uint16 *pWArray)
{
uint32 dwTmp;

	dwTmp = pWArray[0]*pWArray[2] +pWArray[1]+wValue;
	pWArray[2]++;
	if(pWArray[2])
	{
		pWArray[0] = (uint16)(dwTmp/pWArray[2]);
		pWArray[1] = (uint16)(dwTmp%pWArray[2]);
	}
	return pWArray[0];
}

void mpWriteMetDiffInfo(uint16 wMPNo,uint32 dwNo,uint32 dwVal)
{
	mpWriteMeterData(wMPNo,29+dwNo,dwVal);
}

BOOL mpReadMetDiffInfo(uint16 wMPNo,uint32 *dwValue)
{
	uint32 dwTmp[3];

	uint8 byI = 0;
	for(byI = 0;byI<3;byI++)
	{
		if(!mpReadMeterData(wMPNo,29+byI,&dwTmp[byI]))
			return FALSE;
	}
	for(byI = 0;byI<3;byI++)
	{
		dwValue[byI] = dwTmp[byI];
	}
	return TRUE;
}

uint16 GetSuccNum(uint8 byType,uint8 byPortNo)
{
	TMPSData *pMPSData;
	TMPCIXL2 *pDCIXL;
	CSG_METER_T *pMp;
	uint8 byI;
	uint8 byJ;
	uint16 wMPNo;
	uint16 wNum;
	uint32 dwNo;
	BOOL bRc;

	wNum = 0;
	dwNo = 0;
	byI = (uint8)(dwNo/32);
	byJ = (uint8)(dwNo%32);
	pMPSData = (TMPSData *)&gMPSData;
	for (wMPNo=0;wMPNo<CSG_MAX_MP_NUM;wMPNo++)
	{
		bRc = FALSE;
		pMp = pGetMeter(wMPNo);
		if (pMp)
		{
			if (pMp->cfg.basic.nvalid == 1)
			{
				if (pMp->cfg.basic.nport == byPortNo)
				{
					if (byType == 0)								//所有表计
						bRc = TRUE;
					else if (byType == 1)							//重点用户
					{
						if (pMp->cfg.basic.usertype == 1)
							bRc = TRUE;
					}
				}
			}
		}
		if (bRc)
		{
			pDCIXL = &pMPSData->mpData1[wMPNo].DCIXL[0];
			if (pDCIXL->ci_validflags[byI]&(uint32)(1<<byJ))
				wNum ++;
		}
	}
	return wNum;
}

//获取失败列表
uint16 getFailNum(uint8 type,BOOL bOk)
{
	TMPCIXL2 *pXL;
	uint16 i,num=0;	
	
	for (i=1;i<CSG_MAX_MP_NUM;i++)
	{
		if (csg_mp_IsValid(i))
		{
			if(type == 0)
				pXL = &gMPSData->mpData1[i].DCIXL[0];
			else
				pXL = &gMPSData->mpData1[i].MonCIXL;
			if(((pXL->ci_validflags[0]&(uint32)(1<<0)) ==0)&&(!bOk))
				num ++;
			else if(((pXL->ci_validflags[0]&(uint32)(1<<0)))&&(bOk))
				num ++;
		}
	}
	return num;
}

uint16 getFailList(uint16 start,uint16 *list,uint8 listNum)
{
	TMPCIXL2 *pDCIXL;
	uint16 i,num=0,index=0;	
	
	for (i=1;i<CSG_MAX_MP_NUM;i++)
	{
		if (csg_mp_IsValid(i))
		{
			pDCIXL = &gMPSData->mpData1[i].DCIXL[0];
			if ((pDCIXL->ci_validflags[0]&(uint32)(1<<0)) ==0)
			{
				num ++;
				if(num >= start)
				{
					list[index++]=i;
					if(index >= listNum)
						break;
				}
			}
		}
	}
	return index;
}

void diffAlarmJcInit(uint8 id,uint32 dataId)
{
	TMPSData *pMPSData;
	uint32 value;
	
	pMPSData = gMPSData;
	if(id>=MAX_DIFF_NUM)
		return;
	if(dataId != 0x00010000)
		return;
	if (mpReadCI(0,0,&value))
	{
		pMPSData->dwDiffCI[id][0] = value;
		pMPSData->dwDiffInc[id][0] = 0;
	}
}

///////////////////////////////////////////////////////////////
//	函 数 名 : DiffAlarmProc
//	函数功能 : 计量差异告警处理
//	处理过程 :
//	备    注 :
//	作    者 : ZhangShun
//	时    间 : 2025年03月15日
//	返 回 值 : void
//	参数说明 : uint16 wMPNo,uint32 dwNo,uint32 dwCI
///////////////////////////////////////////////////////////////
void DiffAlarmProc(uint16 wMPNo,uint32 dwNo,uint32 dwCI)
{
	uint8 byI;
	uint8 byTag;
	int32 nVol;
	uint32 nCur;
	uint32 nLimit;
	uint32 dwVal[2];
	uint32 dwDiff;
	uint32 nInc,rate;
	BOOL bRc;
	TCsgCfg *pSysPara;
	TDiffCfg *pDiffCfg;
	TMPSData *pMPSData;

	pMPSData = gMPSData;
	pSysPara = pGetCsgCfg();
	pDiffCfg = &pSysPara->DiffCfg;
	if (pDiffCfg->byNum)
	{
		for (byI=0;byI<ArraySize(pDiffCfg->DiffRule);byI++)
		{
			byTag = (uint8)(1<<byI%8);
			if (pDiffCfg->byTag[byI/8]&byTag)
			{
				if (pDiffCfg->DiffRule[byI].wMPNo[1] == wMPNo)
				{
					if (pDiffCfg->DiffRule[byI].wMPNo[0] == 0)
					{
						if (pDiffCfg->DiffRule[byI].dwDI == 0x00010000)
							break;
					}
				}
			}			
		}
		if (byI < MAX_DIFF_NUM)
		{
			if (mpReadCI(0,dwNo,&dwVal[0]) && mpReadCI(wMPNo,dwNo,&dwVal[1]))
			{
				if (pMPSData->dwDiffCI[byI][0] == 0)
					pMPSData->dwDiffInc[byI][0] = 0;
				else
					pMPSData->dwDiffInc[byI][0] += (uint32)(dwVal[0]-pMPSData->dwDiffCI[byI][0]);

				pMPSData->dwDiffCI[byI][0] = dwVal[0];
#if(MOS_MSVC)
				Trace("AC:%u-%u",pMPSData->dwDiffCI[byI][0],pMPSData->dwDiffInc[byI][0]);
#endif
				if (pMPSData->dwDiffCI[byI][1] == 0)
					pMPSData->dwDiffInc[byI][1] = 0;
				else if (pMPSData->dwDiffCI[byI][1] > dwVal[1])
					pMPSData->dwDiffInc[byI][1] = 0;
				else
					pMPSData->dwDiffInc[byI][1] += (uint32)(dwVal[1]-pMPSData->dwDiffCI[byI][1]);
				pMPSData->dwDiffCI[byI][1] = dwVal[1];
#if(MOS_MSVC)
				Trace("MP:%u-%u",pMPSData->dwDiffCI[byI][1],pMPSData->dwDiffInc[byI][1]);
#endif
				GetRatedCurVol(0,&nVol,&nCur);
				if (pDiffCfg->DiffRule[byI].dwMM == 0)							//差动比率报警的最小绝对差值 默认值
				{
					if(GetJCType() == 0x34)
					nLimit = (uint32)(nVol*nCur*3);								//转换为w.h
					else
						nLimit = (uint32)(nVol*nCur*2);
					nLimit /= 10000;
				}
				else
					nLimit = (uint32)(pDiffCfg->DiffRule[byI].dwMM*10);			//转换为w.h
#if(MOS_MSVC)
				Trace("AC Vol:%u Cur:%u Limit:%u",nVol,nCur,nLimit);
#endif
				if (pMPSData->dwDiffInc[byI][0])
				{
					if (pMPSData->dwDiffInc[byI][0] > pMPSData->dwDiffInc[byI][1])
						dwDiff = (uint32)(pMPSData->dwDiffInc[byI][0]-pMPSData->dwDiffInc[byI][1]);
					else
						dwDiff = (uint32)(pMPSData->dwDiffInc[byI][1]-pMPSData->dwDiffInc[byI][0]);
					dwDiff *= 100;
					rate = (dwDiff/pMPSData->dwDiffInc[byI][0]);		//计算差动比例
					rate *= 100;												//转换为规约数据格式
#if(MOS_MSVC)
					Trace("Diff:%u Rate:%u RR:%u SS:%u",dwDiff,rate,pDiffCfg->DiffRule[byI].wRR,pDiffCfg->DiffRule[byI].wSS);
#endif
					byTag = (uint8)(1<<(byI%8));
					if (pMPSData->byDiffTag[byI/8]&byTag)
						bRc = FALSE;
					else
						bRc = TRUE;

					if (bRc)													//待发生
					{
						nInc = (uint32)(pMPSData->dwDiffInc[byI][0]*10);		//转换为w.h
#if(MOS_MSVC)
						Trace("Inc:%u Limit:%u",nInc,nLimit);
#endif
						if (nInc >= nLimit)
						{
							if ((pMPSData->byDiffSta[byI] == 0x5A)||(GetJCType() == 0x33))
							{//33当前周期就进，台体跑数太慢+2分钟采集周期
								if (rate > pDiffCfg->DiffRule[byI].wRR)
								{
									pMPSData->byDiffTag[byI/8] |= byTag;
									if (CSGAlmIsCheck(0x30))
										mpCSGWriteAlmARD3Ex(wMPNo,0x30,1);
									Trace("diff alm on");

									pMPSData->dwDiffInc[byI][0] = 0;
									pMPSData->dwDiffInc[byI][1] = 0;
								}
								pMPSData->byDiffSta[byI] = 0x5A;
							}
							else
								pMPSData->byDiffSta[byI] = 0x5A;
						}
						else
							pMPSData->byDiffSta[byI] = 0;
					}
					else														//待恢复
					{
						if (rate < pDiffCfg->DiffRule[byI].wSS)
						{
							pMPSData->byDiffTag[byI/8] &= ~byTag;
							if (CSGAlmIsCheck(0x30))
								mpCSGWriteAlmARD3Ex(wMPNo,0x30,0);
							Trace("diff alm off");
						}

						pMPSData->dwDiffInc[byI][0] = 0;
						pMPSData->dwDiffInc[byI][1] = 0;
						pMPSData->byDiffSta[byI] = 0;
					}
				}
			}
		}
	}
}

//获取电压电流最大值
static BOOL _get_maxUI(uint16 mpno,uint32 *vol,uint32 *cul)
{
	uint32 volMax=0,curMax=0;
	int32 value;
	uint8 i,flag=0;

	if(!csg_mp_IsValid(mpno))
		return FALSE;
	for (i=0;i<3;i++)
	{
		if(mpReadAI(mpno,i,&value))
		{
			volMax = max(volMax,(uint32)value);
			flag|=BIT0;
		}
		if(mpReadAI(mpno,i+3,&value))
		{
			curMax = max(curMax,(uint32)abs(value));
			flag|=BIT1;
		}
	}
	if(flag == 0x03)
	{
		if(vol)
			*vol = volMax;
		if(cul)
			*cul = curMax;
		return TRUE;
	}
	return FALSE;
}

//分支数据监测单元停电告警
void _brDataTDAlarm(uint16 wMpNo)
{
	TMPSData *pMPSData;
	CSG_METER_T *p_mp = pGetMeter(wMpNo);
	uint32 maxv = 0,maxi = 0;

	pMPSData = gMPSData;

	if (wMpNo < 1500 || wMpNo > 1519)
		return;
	
	if ((p_mp->cfg.basic.ncategory != 0x20) || (p_mp->cfg.basic.ntype != 0x20))
		return;

	if(!_get_maxUI(wMpNo,&maxv,&maxi))
		return;
	
//	Trace("mp %d maxv %d maxi %d %d %d",wMpNo,maxv,maxi,csg_mp_GetRatedVol(wMpNo),csg_mp_GetRatedCurrent(wMpNo));

	if (pMPSData->BrdaTdFlag[wMpNo-1500] != 0x5A)
	{
		if (((uint32)(maxv*100) < (uint32)(csg_mp_GetRatedVol(wMpNo)*60)) 
			&& ((uint32)(maxi*100) < (uint32)(csg_mp_GetRatedCurrent(wMpNo)*50)))
		{
			Trace("BrData ON");
			pMPSData->BrdaTdFlag[wMpNo-1500] = 0x5A;
			mpCSGWriteAlmARD97(0xFC,wMpNo,p_mp->cfg.basic.addr.szaddr,1);
		}
	}
	else
	{
		if ((uint32)(maxv*100) > (uint32)(csg_mp_GetRatedVol(wMpNo)*80))
		{
			if (pMPSData->BrdaTdFlag[wMpNo-1500] == 0x5A)
			{
				Trace("BrData OFF");
				pMPSData->BrdaTdFlag[wMpNo-1500] = 0xA5;
				mpCSGWriteAlmARD97(0xFC,wMpNo,p_mp->cfg.basic.addr.szaddr,2);
			}
		}
	}
}
///////////////////////////////////////////////////////////////
//	函 数 名 : OverLoadAlarmProc
//	函数功能 : 负荷过载告警处理
//	处理过程 :
//	备    注 :
//	作    者 : 
//	时    间 : 2026年01月21日
//	返 回 值 : void
//	参数说明 : uint16 wMPNo,uint32 dwNo,int32 dwAI
///////////////////////////////////////////////////////////////
void OverLoadAlarmProc(uint16 wMPNo,uint32 dwNo,int32 dwAI)
{
	uint8 byI;
	BOOL bRc;
	uint32 dwtime = GetSec();
	uint32 activelimit,recoverlimit;
	CSG_METER_T *p_mp = pGetMeter(wMPNo);
	TCsgCfg *pSysPara;
	TOverLoadCfg *pOverLoadCfg;
	TMPSData *pMPSData;
	
	if (wMPNo == 0)
		return;

	pMPSData = gMPSData;
	pSysPara = pGetCsgCfg();

	CHECKPTR0(pMPSData);
	CHECKPTR0(pSysPara);
	CHECKPTR0(p_mp);

#if(APP_SEL != APP_FK)
	if (p_mp->cfg.basic.istotal != 1)
		return;
#endif
	
	pOverLoadCfg = &pSysPara->OverLoadCfg;

	if (p_mp->cfg.extend.r_capacity == 0)
		return;

	if (pOverLoadCfg->active_limit == 0)
		pOverLoadCfg->active_limit = 120;
	
	if (pOverLoadCfg->recover_limit == 0)
		pOverLoadCfg->recover_limit = 95;
	
	if (pOverLoadCfg->active_time == 0)
		pOverLoadCfg->active_time = 15;
	
	if (pOverLoadCfg->recover_time == 0)
		pOverLoadCfg->recover_time = 15;
	
	for (byI=0;byI<ArraySize(pMPSData->mpOverloadData);byI++)
	{
		if (pMPSData->mpOverloadData[byI].mpNo == wMPNo)
			break;
	}
	
	if (byI >= ArraySize(pMPSData->mpOverloadData))
	{
		for (byI=0;byI<ArraySize(pMPSData->mpOverloadData);byI++)
		{
			if (pMPSData->mpOverloadData[byI].mpNo == 0)
				break;
		}

		if (byI >= ArraySize(pMPSData->mpOverloadData))
			return;
	}

	activelimit = (uint32)((float)(pOverLoadCfg->active_limit/100.0)*(WBcd2Bin(p_mp->cfg.extend.r_capacity)*100));
	recoverlimit = (uint32)((float)(pOverLoadCfg->recover_limit/100.0)*(WBcd2Bin(p_mp->cfg.extend.r_capacity)*100));

//	Trace("AI %d active_limit %d recover_limit %d active_time %d recover_time %d sta %X",dwAI,activelimit,recoverlimit,pOverLoadCfg->active_time,pOverLoadCfg->recover_time,pMPSData->mpOverloadData[byI].bySta);

	if ((uint32)dwAI > activelimit)
	{
		if (pMPSData->mpOverloadData[byI].dwActiveTime == 0)
			pMPSData->mpOverloadData[byI].dwActiveTime = dwtime;
		else if ((uint32)(dwtime-pMPSData->mpOverloadData[byI].dwActiveTime) > (uint32)(pOverLoadCfg->active_time*60))
		{
			if (pMPSData->mpOverloadData[byI].bySta == 0x5A)
				bRc = FALSE;
			else
				bRc = TRUE;
			if (bRc)
			{
				pMPSData->mpOverloadData[byI].bySta = 0x5A;
				if (CSGAlmIsCheck(0x29))
					mpCSGWriteAlmARD2(wMPNo,0x29,dwtime,1);	
				Trace("OverLoadAlarm on");
			}
		}
		pMPSData->mpOverloadData[byI].dwRecoverTime = 0;
	}
	else if ((uint32)dwAI < recoverlimit)
	{
		if (pMPSData->mpOverloadData[byI].dwRecoverTime == 0)
			pMPSData->mpOverloadData[byI].dwRecoverTime = dwtime;
		else if ((uint32)(dwtime-pMPSData->mpOverloadData[byI].dwRecoverTime) > (uint32)(pOverLoadCfg->recover_time*60))
		{
			if (pMPSData->mpOverloadData[byI].bySta == 0x5A)
				bRc = TRUE;
			else
				bRc = FALSE;
			if (bRc)
			{
				pMPSData->mpOverloadData[byI].bySta = 0xA5;
				if (CSGAlmIsCheck(0x29))
					mpCSGWriteAlmARD2(wMPNo,0x29,dwtime,0);
				Trace("OverLoadAlarm off");
			}
		}
		pMPSData->mpOverloadData[byI].dwActiveTime = 0;
	}
	else
	{
		pMPSData->mpOverloadData[byI].dwActiveTime = 0;
		pMPSData->mpOverloadData[byI].dwRecoverTime = 0;
	}
}

BOOL mpChange_check(uint16 mpNo)
{
	TMPSData *p = gMPSData;

	if(mpNo > CSG_MAX_MP_NUM)
		return FALSE;
	return (p->mpChangeFlag[mpNo/8]&(1<<(mpNo%8)));
}

void mpChange_set(uint16 mpNo)
{
	TMPSData *p = gMPSData;
	
	if(mpNo > CSG_MAX_MP_NUM)
		return;
	p->mpChangeFlag[mpNo/8] |= (1<<(mpNo%8));
}

uint8 mp_get_commfailcount(uint16 mpno)
{//获取测量点累计通讯失败数
	TMPSData *p = gMPSData;
	if(mpno >= CSG_MAX_MP_NUM)
		return 0;
	return p->commfail_count[mpno];
}

void mp_set_commfailcount(uint16 mpno,uint8 count)
{//设置测量点通讯失败次数
	TMPSData *p = gMPSData;
	
	if(mpno < CSG_MAX_MP_NUM)
	{
		if(count == 0) //通讯成功，归0
			p->commfail_count[mpno] = 0;
		else 
		{//累加失败次数
			if((uint8)(p->commfail_count[mpno] + count) < 255)
				p->commfail_count[mpno] += count;
		}
	}
}

uint8 mp_get_mpstatus(uint16 mpno,uint8 type)
{//获取测点状态 0断相 1极性 2逆相序
	TMPSData *p = gMPSData;
	
	if(mpno < CSG_MAX_MP_NUM)
	{
		switch(type)
		{
		case 0:
			return p->abyPhaseLoss[mpno];
		case 1:
			return p->abyRevPoarity[mpno];
		case 2:
			return p->abyPhaseErr[mpno/8]&(1<<(mpno&0x07));
		}
	}
	return 0;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : mpIsCommFail
//	函数功能 : 判断测量点是否（暂时性）通讯失败
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2025年10月11日
//	返 回 值 : BOOL
//	参数说明 : [IN] failnum 当前任务累计的通讯失败数
///////////////////////////////////////////////////////////////
BOOL mpIsCommFail(uint16 mpno,uint16 failnum)
{
    if(mp_get_commfailcount(mpno) < 30)
	{//1、总累计通讯失败次数小于30，连续6帧失败，认定暂时通讯异常，可切换测量点
		if(failnum > 6)
			return TRUE;
	}
	else if(mp_get_commfailcount(mpno) < 100)
	{//2、连续3帧失败，切换测量点
        if(failnum > 3)
			return TRUE;
	}
	else
	{//3、连续2帧失败，切换测量点
		if(failnum > 2)
			return TRUE;
	}
	return FALSE;
}

void JCSetRealStatus(uint8 phase,uint8 status,BOOL isRevPhase)
{
	TMPSData *p=gMPSData;
	
	if (NULL == gMPSData)
		return;
	if (isRevPhase)
	{
		if (status & BIT0)
			p->abyPhaseErr[0] |= BIT0;
		else
			p->abyPhaseErr[0] &= ~BIT0;
	}
	else
	{
		if (status & BIT0)//失压
		{
			p->SY |= phase;
			SetSYSLFlag(1,p->SY);
		}
		else
		{
			p->SY &= ~phase;
			SetSYSLFlag(1,p->SY);
		}
		if (status & BIT3)//失流
		{
			p->SL |= phase;	
			SetSYSLFlag(0,p->SL);
		}
		else
		{
			p->SL &= ~phase;	
			SetSYSLFlag(0,p->SL);
		}
		if (status & BIT6)//极性
			p->abyRevPoarity[0] |= phase;
		else
			p->abyRevPoarity[0] &= ~phase;
		if (status & BIT7)//断相
			p->abyPhaseLoss[0]  |= phase;
		else
			p->abyPhaseLoss[0]  &= ~phase;
	}
}
