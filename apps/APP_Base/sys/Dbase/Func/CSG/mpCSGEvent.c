///////////////////////////////////////////////////////////////
//	文 件 名 : mpCSGEvent.c
//	文件功能 : 南网事件生成
//	作    者 : jiangjy
//	创建时间 : 2015年4月4日
//	项目名称 : Apps
//	操作系统 :
//	备    注 :
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include <math.h>

extern void csgWriteEvent(uint16 wMPNo,TCsgEvent *pEvent);
extern void csgWriteEventRecovery(uint8 byType,TCsgEvent *pEvent);
extern uint16 Period2Mins(uint8 unit,uint16 nvalue);
extern void mpCSGWriteAlmARD14(uint16 wMPNo,uint8 byAlmNo,uint32 dwTime,uint8 byStatus);
static void mpUIOverLoadJuger(uint16 wMPNo, uint8 byPhase);
static void mpCommErrDaemon(uint16 wMPNo);
void mpIerrPolarDaemon(uint16 wMPNo,uint8 byPhase);
#define CSG_ALM_DEBUG					NO

void InitStopAlmStatus2(uint16 wMPNo)
{
TMPSData *p=gMPSData;
TMPData2 *pData2;
uint16 wDevNo=wMPNo;

	if(!csg_mp_IsPublic(wDevNo))
		return;
	pData2=&p->mpData2[wDevNo];
	pData2->dwStopCalDD		= 0;
	pData2->dwStopLastRunCount	= 0;
	pData2->dwStopLastRunCount2	= 0;
	pData2->dwStopCalTime	= 0;
	pData2->byInitStop		= 0;
	pData2->dwFreshDDCount	= 0;
}
uint32 dwLastJCFlag;
//获取额定电压电流
void GetRatedCurVol(uint16 wMPNo,int32 *pNV,uint32 * pNA)
{
	if(!csg_mp_IsPublic(wMPNo))
	{
		if (pNV)
			*pNV = gVars.ACSCfg.wStdVolt;
		if(pNA)
		{
#if((MUSER == MAR_GUI_ZHOU) && (APP_SEL == APP_FK))
		*pNA = 5000;
#else
		*pNA = 1000;
#endif
		}
	}
	else
	{
		if (pNV)
		{
			*pNV = csg_mp_GetRatedVol(wMPNo);
			DEFAULT_VALUE(*pNV,(gVars.ACSCfg.wStdVolt));
		}

		if (pNA)
		{
			*pNA = csg_mp_GetRatedCurrent(wMPNo);
#if((MUSER == MAR_GUI_ZHOU) && (APP_SEL == APP_FK))
			DEFAULT_VALUE(*pNA,5000);
#else
			DEFAULT_VALUE(*pNA,1000);
#endif
		}
	}
}

void DayCommErrProc(TMPSData *p,uint32 dwDays)
{
uint8 byI , byJ;
uint8 byRc = 0;
uint8 MPFlag[100] = {0};

	if (dwDays != p->dwLastDays)
	{//天数不等->清空抄表成功的测量点
		memset(p->CallMeterSucc,0,3*100);
		p->dwLastDays = dwDays;
	}
	for (byJ = 0; byJ < 100; byJ++)
	{
		MPFlag[byJ] = p->CallMeterErr[0][byJ];
		for (byI = 1; byI < 3; byI++)
		{//对于每一个标志位与上
			MPFlag[byJ] &= p->CallMeterErr[byI][byJ];
		}
		if(0 != MPFlag[byJ])
		{
			byRc++;
			//清空当前所有超过三天的测量点失败标识
			p->CallMeterErr[0][byJ] &= (uint8)(~MPFlag[byJ]);
			p->CallMeterErr[1][byJ] &= (uint8)(~MPFlag[byJ]);
			p->CallMeterErr[2][byJ] &= (uint8)(~MPFlag[byJ]);
		}
	}
	if(byRc)
	{//有告警项
//#if(APP_SEL != APP_FK)
		mpCSGWriteAlmARD21(0,0x3D,MPFlag,100,1);
//#endif
	}
}

//停电监控
extern void mpSysXBOverLoad(uint16 wMPNo,uint8 byPhase);


void mpEventDaemon(uint16 wMPNo)
{//1分钟调用1次(直流供电不进入本函数)
TMPSData *p=gMPSData;
TMPData2 *pData2;
TMPData1 *pData1;
TMPStatus *pMPStatus;
TMPStatusEx *pMPStatusEx;
uint32 dwTmp;
uint8 byI;
uint16 wDevNo=wMPNo;
//当前时间减去启动时间为所需的时间差
uint32 dwDays = (GetSec()/(3600*24) - gVars.dwStartUpTime/(3600*24));
CSG_METER_T *p_mp=pGetMeter(wDevNo);

	if (!IsACSupply())
	{//无电压不判断
		return;
	}
	if( !csg_mp_IsPublic(wDevNo) )
		return;
	pData2=&p->mpData2[wDevNo];
	pData1=&p->mpData1[wDevNo];
	pMPStatus=&p->mpData1[wDevNo].MPStatus;
	pMPStatusEx=&p->mpStatusEx[wMPNo];
	if (0 != wMPNo)
	{
		DayCommErrProc(p,dwDays);
	}
	if(p_mp->cfg.basic.ncategory == MP_METER)
	{//通信故障直接返回
		if(pMPStatusEx->dwYXFlag & BIT30)
		{
			if(!(p->CallMeterSucc[dwDays%3][wMPNo/8] & (1<<(wMPNo&0x07))))
			{//当日抄表未成功
				p->CallMeterErr[dwDays%3][wMPNo/8] |= 1<<(wMPNo&0x07);
			}
			return;
		}
		if(pMPStatusEx->dwYXFlag & BIT31)
		{//上次发生了通信故障但未处理一些临时变量
			memset(pMPStatus->AlmPara,0,sizeof(uint32)*32);
			pMPStatusEx->dwYXFlag &= ~BIT31;
		}
		mpCommErrDaemon(wMPNo);
	}
	if(0 == wMPNo)
	{//记录断相前flag
		dwLastJCFlag = pMPStatus->dwAlmFlag;
	}
#define SY_MASK	(BIT1|BIT2|BIT3)
#define SL_MASK	(BIT26|BIT27|BIT28)
#define DX_MASK (BIT4|BIT5|BIT6)
	if (pMPStatus->dwAlmFlag &SY_MASK)
	{//失压总累计
		pData1->AIDaySta.Other[49+30] ++;	//时间
		pData1->AIMonSta.Other[49+30] ++;
		if ((pMPStatus->dwAlmFlag &SY_MASK)
			!= (dwLastJCFlag&SY_MASK))
		{
			pData1->AIMonSta.Other[45+30]++;
			pData1->AIDaySta.Other[45+30]++;
		}

	}
	if (pMPStatus->dwAlmFlag &DX_MASK)
	{//断相总累计
		pData1->AIDaySta.Other[4] ++;	//时间
		pData1->AIMonSta.Other[4] ++;
		if ((pMPStatus->dwAlmFlag &DX_MASK)
			!= (dwLastJCFlag&DX_MASK))
		{
			pData1->AIMonSta.Other[7]++;
			pData1->AIDaySta.Other[7]++;
		}
	}
	if (pMPStatus->dwAlmFlag &SL_MASK)
	{//失流总累计
		pData1->AIDaySta.Other[54+30] ++;	//时间
		pData1->AIMonSta.Other[54+30] ++;
		if ((pMPStatus->dwAlmFlag &SL_MASK)
			!= (dwLastJCFlag&SL_MASK))
		{
			pData1->AIMonSta.Other[50+30]++;
			pData1->AIDaySta.Other[50+30]++;
		}
	}
	for(byI=0;byI<3;byI++)
	{
		if(byI == 1)
		{//B相判断
			if(p_mp->cfg.basic.ncategory == MP_SAMPLE)
			{
				if(GetJCType() == 0x33)
					continue;
			}
			if(p_mp->cfg.extend.linetype == 0x03)
				continue;
		}
		dwTmp	= (1<<(9+byI));
		if(((pData2->AI.ai_validflag & dwTmp) == dwTmp)
			&&(pData2->AI.ai_validflag & (1<<byI))
			&&(pData2->AI.ai_validflag & (1<<(byI+3))))
		{
			mpSysXBOverLoad(wMPNo,byI);
//#if(MT_MODULE != MT_DF6203_JZQ)
			mpUIOverLoadJuger(wMPNo,byI);
//#endif
		}
	}
}

//是否是正常工作环境
BOOL ISResumEnV(uint16 wMPNo)
{
uint32 dwRV;
uint32 dwRI;
uint32 nTmp;
uint16 wPara[4];
uint8 byI;

	if( !csg_mp_IsPublic(wMPNo) )
		return TRUE;
	sys_CSGGetEnergyQualityPara(12,&wPara[0]);
	GetRatedCurVol(wMPNo,(int32 *)&dwRV,&dwRI);
	dwRV *= wPara[1];//pCfgEx->wPer_VResume;
	dwRV /=10000;
	dwRI *= wPara[2];//pCfgEx->wPer_Istart;
	dwRV /= 10000;
	for(byI = 0; byI>3;byI++)
	{
		if(!mpReadAI(0,byI,(int32 *)&nTmp))
			return FALSE;
		if(nTmp < dwRV)
			return FALSE;
		if (!mpReadAI(0,byI+3,(int32 *)&nTmp))
			return FALSE;
		if((uint32)abs(nTmp) < dwRI)
			return FALSE;
	}
	return TRUE;
}

void mpSysXBOverLoad(uint16 wMPNo,uint8 byPhase)
{
TMPSData *p=gMPSData;
TMPYC2 *pMPAI;
TMPStatus *pMPStatus;
uint16 wNo=wMPNo;
uint8 byHappenMins;
uint8 byRecvMins;
uint16 wVDistort;
uint16 wIDistort;
uint16 wVDistortOff;
uint16 wIDistortOff;
uint16 wResumeV = 0,wResumeI = 0;
uint16 wCurV,wCurI = 0;
int32 nVTHD;
int32 nITHD;
int32 nRatedV;
int32 nRateCur;
CSG_THRESHOLD_T thr;

    if( !csg_mp_IsPublic(wMPNo) )
		return;
	GetRatedCurVol(wMPNo,&nRatedV,(uint32 *)&nRateCur);

	sys_CSGGetEnergyQualityPara2(0,&wVDistort);		//V畸变发生值
	sys_CSGGetEnergyQualityPara2(1,&wIDistort);	    //I畸变发生值
	sys_CSGGetEnergyQualityPara2(2,&wVDistortOff);  //V畸变恢复值
	sys_CSGGetEnergyQualityPara2(3,&wIDistortOff);	//I畸变恢复值
	sys_CSGGetThreshold(&thr);
	byHappenMins = thr.th_upMin;
	byRecvMins = thr.th_upResmin;
	DEFAULT_VALUE(wVDistort,500);						//畸变默认值%5
	DEFAULT_VALUE(wVDistortOff,300);
	DEFAULT_VALUE(wIDistort,500);						//恢复默认值3%
	DEFAULT_VALUE(wIDistortOff,300);

	DEFAULT_VALUE(wResumeV,((gVars.ACSCfg.wStdVolt*85)/10));			//85%
	DEFAULT_VALUE(wResumeI,250);			//5%
	DEFAULT_VALUE(byHappenMins,15);
	DEFAULT_VALUE(byRecvMins,15);

	if(wNo <= MAX_MULTIMETER_NUM)
	{//公变用户

		pMPAI	= &p->mpData2[wNo].AI;
		nVTHD = pMPAI   -> XB[byPhase];		//电压畸变变
		nITHD = pMPAI   -> XB[byPhase+3];	//电流畸变率
		pMPStatus	= &p->mpData1[wNo].MPStatus;
		if(pMPAI->YC[byPhase+3] < 0)
		{
			wCurI	= (uint16)(0-pMPAI->YC[byPhase+3]);
		}
		else
		{
			wCurI = (uint16)pMPAI->YC[byPhase+3];
		}
		wCurV = (uint16)pMPAI->YC[byPhase];
		if((wCurV >= ((nRatedV*70)/100) )
			&&(wCurV <= ((nRatedV*130)/100)))
		{//技术条件
			if(pMPStatus->dwAlmFlagEx & XBOVERVTAG(byPhase))
			{//状态已经发生
				if (nVTHD <= (int32)wVDistortOff )
				{//畸变率小于恢复值
					pMPStatus->AlmParaEx[XBVOVELOD_INDEX(byPhase)]++;
					if(pMPStatus->AlmParaEx[XBVOVELOD_INDEX(byPhase)] >= byRecvMins)
					{//恢复时间到
						pMPStatus->dwAlmFlagEx &= ~ XBOVERVTAG(byPhase);
						mpCSGWriteAlmARD14(wMPNo,(uint8)(0x20+byPhase),GetSec(),0);
						pMPStatus->AlmParaEx[XBVOVELOD_INDEX(byPhase)] = 0;
					}

				}
				else
				{
					pMPStatus->AlmParaEx[XBVOVELOD_INDEX(byPhase)] = 0;
				}
			}
			else
			{//检测状态
				if (nVTHD > (int32)wVDistort )
				{
					pMPStatus->AlmParaEx[XBVOVELOD_INDEX(byPhase)]++;
#if(CSG_ALM_DEBUG)
					Trace("V畸变越：累计T:%d,越限T:%d,当前畸变:%d",pMPStatus->AlmParaEx[XBVOVELOD_INDEX(byPhase)],byHappenMins,nVTHD);
#endif

					if(pMPStatus->AlmParaEx[XBVOVELOD_INDEX(byPhase)] >= byHappenMins)
					{
						pMPStatus->dwAlmFlagEx |= XBOVERVTAG(byPhase);
						mpCSGWriteAlmARD14(wMPNo,(uint8)(0x20+byPhase),GetSec(),1);
						pMPStatus->AlmParaEx[XBVOVELOD_INDEX(byPhase)] = 0;
					}
				}
				else
				{
					pMPStatus->AlmParaEx[XBVOVELOD_INDEX(byPhase)] = 0;
				}

			}
		}
		wCurI+= abs(pMPAI->YC[3]);
		wCurI+= abs(pMPAI->YC[4]);
		wCurI+= abs(pMPAI->YC[5]);
		wCurI = wCurI/3;
		if(wCurI < (20*nRateCur)/100)
		{//平均值大于平均20%的额定电流才判断
			return;
		}
		//电流
		if(pMPStatus->dwAlmFlagEx & XBOVERITAG(byPhase))
		{//状态已经发生
			if (nITHD <= (int32)wIDistortOff )
			{
				pMPStatus->AlmParaEx[XBIOVELOD_INDEX(byPhase)]++;
				if(pMPStatus->AlmParaEx[XBIOVELOD_INDEX(byPhase)] >= byRecvMins)
				{//恢复时间到
					pMPStatus->dwAlmFlagEx &= ~ XBOVERITAG(byPhase);
					mpCSGWriteAlmARD14(wMPNo,(uint8)(0x23+byPhase),GetSec(),0);
					pMPStatus->AlmParaEx[XBIOVELOD_INDEX(byPhase)] = 0;
				}

			}
			else
			{
				pMPStatus->AlmParaEx[XBIOVELOD_INDEX(byPhase)] = 0;
			}
		}
		else
		{//检测状态
			if (nITHD > (int32)wIDistort )
			{
				pMPStatus->AlmParaEx[XBIOVELOD_INDEX(byPhase)]++;
#if(CSG_ALM_DEBUG)
				Trace("C畸变越：累计T:%d,越限T:%d,当前畸变:%d",pMPStatus->AlmParaEx[XBIOVELOD_INDEX(byPhase)],
																byHappenMins,nITHD);
#endif
				if(pMPStatus->AlmParaEx[XBIOVELOD_INDEX(byPhase)] >= byHappenMins )
				{//发生时间到
					pMPStatus->dwAlmFlagEx |= XBOVERITAG(byPhase);
					mpCSGWriteAlmARD14(wMPNo,(uint8)(0x23+byPhase),GetSec(),1);
					pMPStatus->AlmParaEx[XBIOVELOD_INDEX(byPhase)] = 0;
				}
			}
			else
			{
				pMPStatus->AlmParaEx[XBIOVELOD_INDEX(byPhase)] = 0;
			}
		}
	}
}
//过压过流告警判断
#define GY_TAG(phase)			((uint8)((phase) + 0x1A))											//过压
#define GL_TAG(phase)			((uint8)((phase) + 0x10))											//过流
void mpUIOverLoadJuger(uint16 wMPNo, uint8 byPhase)
{
TMPSData *p=gMPSData;
TMPStatus *pMPStatus;
//TMPData1 *pMPData1;
TMPYC2 *pMPYC;
uint8 byOffset_ov,byOffset_ol,byDwnMins = 0,byUpMins = 0;
uint16 wStartV = 0,wStartI = 0,wResumeV = 0,wResumeI = 0,wV,wI;
uint16 wNo=wMPNo;
int32 nRatedV;
int32 nRateCur;
CSG_THRESHOLD_T thr;

    if( !csg_mp_IsPublic(wNo) )
		return;
	GetRatedCurVol(wMPNo,&nRatedV,(uint32 *)&nRateCur);
	sys_CSGGetThreshold(&thr);
	pMPStatus	= &p->mpData1[wNo].MPStatus;
	//pMPData1	= &p->mpData1[wNo];
	pMPYC		= &p->mpData2[wNo].AI;
	byUpMins	= thr.th_upMin;
	byDwnMins   = thr.th_upResmin;
    {
		uint16 wV_MaxHg,wPer_IExLoad,wV_MinHg,wPer_IExLoadOff;
		sys_CSGGetEnergyQualityPara(2,&wV_MaxHg);
		sys_CSGGetEnergyQualityPara(4,&wPer_IExLoad);
		sys_CSGGetEnergyQualityPara(3,&wV_MinHg);
		sys_CSGGetEnergyQualityPara(9,&wPer_IExLoadOff);
		wStartV		= (wV_MaxHg*nRatedV)/100;
		wStartI		= (wPer_IExLoad*nRateCur)/100;
		wResumeV    = (wV_MinHg*nRatedV)/100;
		wResumeI    = (wPer_IExLoadOff*nRateCur)/100;
	}
	byOffset_ov	= (uint8)(ALMNO_GV+byPhase);
	byOffset_ol = (uint8)(ALMNO_GL+byPhase);

	//当前测量点当前相电流值
	if(pMPYC->YC[byPhase+3] < 0)
	{
		wI	= (uint16)(0-pMPYC->YC[byPhase+3]);
	}
	else
	{
		wI	= (uint16)pMPYC->YC[byPhase+3];
	}

	//当前测量点电压值
	wV		= (uint16)pMPYC->YC[byPhase];

	DEFAULT_VALUE(byDwnMins,15);
	DEFAULT_VALUE(byUpMins,15);
	DEFAULT_VALUE(wResumeV,(nRatedV/100)*93);			//93%
	DEFAULT_VALUE(wStartV,(nRatedV/100)*107);			//107%
	DEFAULT_VALUE(wStartI,(nRateCur/100)*130);			//130%
	DEFAULT_VALUE(wResumeI,(nRateCur/100)*100);			//100%
	if(pMPStatus->dwAlmFlag & (1<<byOffset_ov))
	{//过压中
		if((wV >= wResumeV)
			&&(wV < wStartV))
		{//过压恢复
			pMPStatus->AlmPara[byOffset_ov]++;							//当前过压恢复累计时间
			if(pMPStatus->AlmPara[byOffset_ov] >= byDwnMins)
			{//过压恢复告警
				if (wMPNo != 0)
					mpCSGWriteAlmARD2(wMPNo,GY_TAG(byPhase),GetSec(),0x00);
				pMPStatus->AlmPara[byOffset_ov]	= 0;
				pMPStatus->dwAlmFlag &= ~(1<<byOffset_ov);
			}
		}
		else
		{
			pMPStatus->AlmPara[byOffset_ov]	= 0;
		}
	}
	else
	{//过压检测中
		if((wV> wStartV)
			&&CSGAlmIsCheck(GY_TAG(byPhase)))
		{
			pMPStatus->AlmPara[byOffset_ov]++;										//当前过压时间
			if(pMPStatus->AlmPara[byOffset_ov] >= byUpMins)
			{//过压开始告警
				pMPStatus->dwAlmFlag |= (1<<byOffset_ov);
				pMPStatus->AlmPara[byOffset_ov]	= 0;
				if (wMPNo != 0)
					mpCSGWriteAlmARD2(wMPNo,GY_TAG(byPhase),GetSec(),0x01);
			}
		}
		else
		{
			pMPStatus->AlmPara[byOffset_ov]	= 0;
		}
	}

	if(pMPStatus->dwAlmFlag & (1<<byOffset_ol))
	{//过流中
		if(wI <= wResumeI)
		{//过流恢复
			pMPStatus->AlmPara[byOffset_ol]++;							//当前过流恢复累计时间
			if(pMPStatus->AlmPara[byOffset_ol] >= byDwnMins)
			{//过流恢复告警
				if (wMPNo != 0)
					mpCSGWriteAlmARD2(wMPNo,GL_TAG(byPhase),GetSec(),0x00);
				pMPStatus->AlmPara[byOffset_ol]	= 0;
				pMPStatus->dwAlmFlag &= ~(1<<byOffset_ol);
			}
		}
		else
		{
			pMPStatus->AlmPara[byOffset_ol]	= 0;
		}
	}
	else
	{//过流检测中
		if((wI > wStartI)
			&&CSGAlmIsCheck(GL_TAG(byPhase)))
		{
			pMPStatus->AlmPara[byOffset_ol]++;										//当前过流时间
			if(pMPStatus->AlmPara[byOffset_ol] >= byUpMins)
			{//过流开始告警
				pMPStatus->dwAlmFlag |= (1<<byOffset_ol);
				pMPStatus->AlmPara[byOffset_ol]	= 0;
				if (wMPNo != 0)
					mpCSGWriteAlmARD2(wMPNo,GL_TAG(byPhase),GetSec(),0x01);
			}
		}
		else
		{
			pMPStatus->AlmPara[byOffset_ol]	= 0;
		}
	}
}

///////////////////////////////////////////////////////////////
//	函 数 名 : mpIerrPolarDaemon
//	函数功能 : 反极性判断
//	处理过程 : (根据645-2007规约的状态字判断)
//	备    注 :
//	作    者 : jjy
//	时    间 : 2009年3月26日
//	返 回 值 : void
//	参数说明 : uint8 wMPNo,
//				uint8 byPhase
///////////////////////////////////////////////////////////////
void mpIerrPolarDaemon(uint16 wMPNo,uint8 byPhase)
{//反极性
TMPSData *p=gMPSData;
TMPData2 *pData2;
TMPStatus *pMPStatus;
uint8 byStatus;
uint8 byI;
uint16 wI;
uint8 byTmp;
uint16 wNo=wMPNo;
static uint8 byOldMin=0;
TTime ttime;
CSG_THRESHOLD_T thr;

	if((wMPNo != 0)||(byPhase))
		return;
	GetTime(&ttime);
	if(byOldMin == ttime.Min)
		return;
	byOldMin = ttime.Min;
	if( !csg_mp_IsPublic(wNo) )
		return;
	sys_CSGGetThreshold(&thr);
	pData2=&p->mpData2[wNo];
	pMPStatus=&p->mpData1[wNo].MPStatus;
	byStatus= (uint8)p->mpData1[wNo].MetData[11];
	if(pMPStatus->dwAlmFlag & (1<<ALMNO_ERRPOLAR))
	{//已经发生了反极性
		for(byI=0;byI<3;byI++)
		{
			if((pData2->AI.ai_validflag & (BIT3<<byI)) == 0)
				continue;
			wI	= abs(pData2->AI.YC[3+byI]);
			if((wI > 75)&&(byStatus&(1<<byI)))
			{
				pMPStatus->AlmPara[ALMNO_ERRPOLAR] = 0;
				break;
			}
		}
		if(byI >= 3)
		{
			byTmp	= thr.th_cPolarErrMin;
			pMPStatus->AlmPara[ALMNO_ERRPOLAR]++;
			if(pMPStatus->AlmPara[ALMNO_ERRPOLAR] >= byTmp)
			{//反极性恢复
				pMPStatus->dwAlmFlag	&= ~(1<<ALMNO_ERRPOLAR);
				pMPStatus->AlmPara[ALMNO_ERRPOLAR] = 0;
				mpCSGWriteAlmARD2(0,2,GetSec(),0);
			}
		}
	}
	else
	{//判断是否发生
		for(byI=0;byI<3;byI++)
		{
			if((pData2->AI.ai_validflag & (BIT3<<byI)) == 0)
				continue;
			wI	= abs(pData2->AI.YC[3+byI]);
			if((wI > 75)&&(byStatus&(1<<byI)))
			{
				byTmp	= thr.th_cPolarErrResMin;
				pMPStatus->AlmPara[ALMNO_ERRPOLAR]++;
				if(pMPStatus->AlmPara[ALMNO_ERRPOLAR] >= byTmp)
				{//反极性发生
					pMPStatus->dwAlmFlag	|= 1<<ALMNO_ERRPOLAR;
					pMPStatus->AlmPara[ALMNO_ERRPOLAR] = 0;
					mpCSGWriteAlmARD2(0,2,GetSec(),1);
				}
				break;
			}
		}
		if(byI >= 3)
			pMPStatus->AlmPara[ALMNO_ERRPOLAR] = 0;
	}
}

void MeterFail(uint16 wMPNo)
{//抄表失败时，清除瞬时数据
#if 0 //TODO
	TMPSData *p=gMPSData;
	TMPCIXL2 *pCIXL;
	uint16 wNo=wMPNo;

    if(wNo < CSG_MAX_MP_NUM)
	{
		pCIXL = &p->mpData1[wNo].RCIXL;
		memset(pCIXL->ci_validflags,0,4*(MAX_DD_NUM+31)/32);
		pCIXL->xl_validflag = 0;
	}
#endif
#ifdef FUNC_DATASHARE
	csg_mp_SetDevSta(wMPNo,0);
#endif
}

///////////////////////////////////////////////////////////////
//	函 数 名 : mpCommErr
//	函数功能 : 检查测量点通讯
//	处理过程 : (3个抄表周期没有收到数据清除瞬时数据)
//	备    注 :
//	作    者 : 张东
//	时    间 : 2017年7月10日
//	返 回 值 : void
//	参数说明 : uint16 wMPNo
///////////////////////////////////////////////////////////////
void mpCommErr(uint16 wMPNo,uint32 *pdwTime,BOOL flag)
{
	TMPSData *p=gMPSData;
	TMPStatusEx *pMPStatus=&p->mpStatusEx[wMPNo];
	uint32 dwMaxTime,dwTime;
	uint16 wNum;
	uint8 cjUnit=0,cjPeriod=0;
	CSG_METER_T *p_mp = pGetMeter(wMPNo);
	
	CHECKPTR0(p_mp);
	
	if(sys_GetPortCJCfg(p_mp->cfg.basic.nport,&cjUnit,&cjPeriod))
	{
		dwMaxTime = Period2Mins(cjUnit,(uint16)cjPeriod);
		if((dwMaxTime==0) || (dwMaxTime == 0xFFFF))
			dwMaxTime = 5;
		dwMaxTime *= 60;
	}
	else																						//485端口默认2min，载波和无线按实际情况处理
	{
		dwMaxTime = 2*60;
		if (csg_mp_IsZBPort(wMPNo))
		{
			wNum = csg_mp_GetNumInPort(0x1F,NULL);
			wNum += csg_mp_GetNumInPort(0x20,NULL);
			if (wNum < 2)
				dwMaxTime = 5*60;																//应对广东计量台体测试
			else
				dwMaxTime = 1*60*60;															//现场运行环境为1h
		}
	}
	if(csg_mp_IsZBPort(wMPNo)) //载波和无线1个周期判断为采集失败，其他端口为3个采集周期判断为采集失败
		dwMaxTime *= 1;
	else
		dwMaxTime *= 3;
	
	dwTime = GetSec()-p->mpDataEx2[wMPNo].dwLastOKTime;
	if(pdwTime)
		*pdwTime = dwMaxTime;
	if(dwTime < dwMaxTime)
		return;
	
	if (flag)
	{
		MeterFail(wMPNo);
		pMPStatus->dwYXFlag |= (BIT30|BIT31);
	}
}
///////////////////////////////////////////////////////////////
//	函 数 名 : mpCommErrDaemon
//	函数功能 : 通信错误检查
//	处理过程 : (3个抄表周期没有收到数据任务抄表失败)
//	备    注 :
//	作    者 : jjy
//	时    间 : 2009年3月25日
//	返 回 值 : void
//	参数说明 : uint16 wMPNo
///////////////////////////////////////////////////////////////
void mpCommErrDaemon(uint16 wMPNo)
{//通信故障(目前只有考核表可用)
	TMPSData *p=gMPSData;
	uint32 dwMaxTime,dwTime;
	uint16 wNo=wMPNo;
	//当前时间减去启动时间为所需的时间差
	uint32 dwDays = (GetSec()/(3600*24) - gVars.dwStartUpTime/(3600*24));

	if( !csg_mp_IsValid(wNo) )
		return;
	if(p->mpDataEx2[wMPNo].dwLastOKTime == 0)
		p->mpDataEx2[wMPNo].dwLastOKTime = GetSec();
	if(GetSec() < p->mpDataEx2[wMPNo].dwLastOKTime)
		p->mpDataEx2[wMPNo].dwLastOKTime = GetSec();
	dwTime = GetSec()-p->mpDataEx2[wMPNo].dwLastOKTime;
	mpCommErr(wMPNo,&dwMaxTime,FALSE);
	if(dwTime < dwMaxTime)
	{
		if ((p->mpDataEx2[wMPNo].OldTxNum == p->mpDataEx2[wMPNo].TxNum)&&(p->mpDataEx2[wMPNo].TxNum!=0))
		{//当日抄表有成功
			p->CallMeterSucc[dwDays%3][wMPNo/8] |= 1<<(wMPNo&0x07);
			p->CallMeterErr[dwDays%3][wMPNo/8] &= ~(1<<(wMPNo&0x07));
		}
		return;
	}
	else
	{//此处预防一下对时
		if((uint8)(p->mpDataEx2[wMPNo].TxNum - p->mpDataEx2[wMPNo].OldTxNum) <= 1)
		{
			return;
		}
	}
	p->mpDataEx2[wMPNo].dwLastOKTime = 0;
	if(wNo <= MAX_MULTIMETER_NUM)
	{
		TMPStatusEx *pMPStatus=&p->mpStatusEx[wMPNo];
		pMPStatus->dwYXFlag |= (BIT30|BIT31);

		InitStopAlmStatus2(wMPNo);
		mpCSGWriteAlmARD1(wMPNo,0x2F,1);
#ifdef FUNC_DATASHARE
		csg_mp_SetDevSta(wMPNo,0);
#endif
		//此处需要判断的原因在于将判断延时时间减少一分钟
		if(!(p->CallMeterSucc[dwDays%3][wMPNo/8] & (1<<(wMPNo&0x07))))
		{//当日抄表未成功
			p->CallMeterErr[dwDays%3][wMPNo/8] |= 1<<(wMPNo&0x07);
		}
	}
}

///////////////////////////////////////////////////////////////
//	函 数 名 : mpGetVUnbal
//	函数功能 : 取测量点电压不平衡度
//	处理过程 :
//	备    注 : 没有取到数据时返回无效数据(0xEEEE)
//	作    者 : jjy
//	时    间 : 2009年3月26日
//	返 回 值 : uint16
//	参数说明 : uint16 wMPNo
///////////////////////////////////////////////////////////////
uint16 mpGetVUnbal(uint16 wMPNo)
{
TMPSData *p=gMPSData;
TMPData2 *pData2;
int wVav = 0,wPer_Max=0;
uint16 wNo=wMPNo;
CSG_METER_T *p_mp=pGetMeter(wNo);

    if( !csg_mp_IsPublic(wNo) )
		return 0xEEEE;
	pData2=&p->mpData2[wNo];
	if(p_mp->cfg.extend.linetype == 0x03)
	{
		if((pData2->AI.ai_validflag&0x5) != 0x05)
			return 0xEEEE;
	}
	else // if(pMP->byConnectMode == 0x34)
	{
		if((pData2->AI.ai_validflag&0x07) != 0x07)
			return 0xEEEE;
	}
	if(wVav)
	{
		wPer_Max	= (wPer_Max*10000)/wVav;
	}
	else
		wPer_Max	= 0xEEEE;
	return wPer_Max;
}


///////////////////////////////////////////////////////////////
//	函 数 名 : mpGetIUnbal
//	函数功能 : 取电流不平衡度
//	处理过程 :
//	备    注 :
//	作    者 : jjy
//	时    间 : 2009年3月26日
//	返 回 值 : uint16
//	参数说明 : uint16 wMPNo
///////////////////////////////////////////////////////////////
uint16 mpGetIUnbal(uint16 wMPNo)
{
TMPSData *p=gMPSData;
TMPData2 *pData2;
uint16 wTmp;
uint16 wIav,wPer_Max,I[3];
uint8 byI;
uint16 wNo=wMPNo;
CSG_METER_T *p_mp = pGetMeter(wNo);

    if( !csg_mp_IsPublic(wNo) )
		return 0xEEEE;
	pData2=&p->mpData2[wNo];
	for(byI=0;byI<3;byI++)
	{
		if(pData2->AI.YC[byI+3] < 0)
			I[byI]	= (uint16)(0-pData2->AI.YC[byI+3]);
		else
			I[byI]	= (uint16)pData2->AI.YC[byI+3];
	}

	if(p_mp->cfg.extend.linetype == 0x03)
	{
		if((pData2->AI.ai_validflag&0x28) != 0x28)
			return 0xEEEE;
		wIav	= (uint16)((I[0]+I[2])/2);
		if(I[0] > wIav)
			wPer_Max	= (uint16)(I[0] - wIav);
		else
			wPer_Max	= (uint16)(I[2] - wIav);
	}
	else // if(pMP->byConnectMode == 0x34)
	{
		if((pData2->AI.ai_validflag&0x38) != 0x38)
			return 0xEEEE;
		wPer_Max	= 0;
		wIav	= (I[0]+I[1]+I[2])/3;
		for(byI=0;byI<3;byI++)
		{
			if(I[byI] > wIav)
				wTmp	= I[byI] - wIav;
			else
				wTmp	= wIav - I[byI];
			if(wTmp > wPer_Max)
				wPer_Max= wTmp;
		}
	}
	if(wIav)
	{
		wPer_Max	= (wPer_Max*10000)/wIav;
	}
	else
		wPer_Max	= 0xEEEE;
	return wPer_Max;
}

void mpAddTxCount(uint16 wMPNo)
{//发送次数
	TMPSData *p=gMPSData;
	
	if(wMPNo >= CSG_MAX_MP_NUM)
		return;
	p->mpDataEx2[wMPNo].TxNum++;
	mp_set_commfailcount(wMPNo,1);
}

void mpComResume(uint16 wMPNo)
{
TMPSData *p=gMPSData;
TMPStatusEx *pMPStatus=&p->mpStatusEx[wMPNo];

    mp_set_commfailcount(wMPNo,0);
	p->mpDataEx2[wMPNo].dwLastOKTime	= GetSec();
	p->mpDataEx2[wMPNo].OldTxNum	= p->mpDataEx2[wMPNo].TxNum;
	if((pMPStatus->dwYXFlag & BIT30) == 0)
	{
		return;
	}
	pMPStatus->dwYXFlag		&= ~BIT30;//通信恢复
#ifdef FUNC_DATASHARE
	csg_mp_SetDevSta(wMPNo,1);
#endif
	if (csg_mp_IsPublic(wMPNo))
	{
		mpCSGWriteAlmARD1(wMPNo,0x2F,0);
	}
}

//如下宏的作用在于有效的避免没写(uint32、uint16、uint8)等类型而照成的隐形BUG
//CMP代表减法、PLUS代表加法、MUL代表乘法、DIV代表除法依次类推
//大于
#define DW_CMP_GREAT(a,b,c)		(((uint32)((a) - (b)))>(c))
#define W_CMP_GREAT(a,b,c)		(((uint16)((a) - (b)))>(c))
#define BY_CMP_GREAT(a,b,c)		(((uint8)((a)- (b)))>(c))
//大于等于
#define DW_CMP_GREAT_EQ(a,b,c)		(((uint32)((a) - (b)))>=(c))
#define W_CMP_GREAT_EQ(a,b,c)		(((uint16)((a) - (b)))>=(c))
#define BY_CMP_GREAT_EQ(a,b,c)		(((uint8)((a)- (b)))>=(c))
//小于
#define DW_CMP_LESS(a,b,c)		(((uint32)((a) - (b)))<(c))
#define W_CMP_LESS(a,b,c)		(((uint16)((a) - (b)))<(c))
#define BY_CMP_LESS(a,b,c)		(((uint8)((a)- (b)))<(c))
//小于等于
#define DW_CMP_LESS_EQ(a,b,c)		(((uint32)((a) - (b)))<=(c))
#define W_CMP_LESS_EQ(a,b,c)		(((uint16)((a) - (b)))<=(c))
#define BY_CMP_LESS_EQ(a,b,c)		(((uint8)((a)- (b)))<=(c))

BOOL IsAlm(uint8 byAlmType,uint8 byPhase)
{
TMPSData *p = gMPSData;
TMPStatus *pMPStatus = NULL;
BOOL bRc;

	bRc = TRUE;
	pMPStatus = &p->mpData1[0].MPStatus;
	switch(byAlmType)
	{
	case ALMNO_DX:
		if(pMPStatus->dwAlmFlag & (1<<(byAlmType+byPhase)))
			bRc = FALSE;
		break;
	default:
		break;
	}
	return bRc;
}
