 ///////////////////////////////////////////////////////////////
//	文 件 名 : ctrlPara.c
//	文件功能 : 控制参数配置
//	作    者 : jjy
//	创建时间 : 2007年11月14日
//	项目名称 : 版本管理
//	操作系统 : 
//	备    注 :
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "ctrl.h"
#include "grp.h"
#include "SdataCenter.h"
#include "module.h"

static BOOL _deal_ctrl_param(uint32 dataid,uint8 *pData,BOOL bGy);
extern BOOL ctrlReadLeftDD(DLONG *pnLeftDD);

TCtrlParam gCtrlParam;

static void _load_db_ctrlParam(uint32 dataid,uint8 *buf,uint16 len)
{
	DBC_READDATA_RESP_T *pNormal = (DBC_READDATA_RESP_T *)buf;
	DBC_READDATA_T dbRd;

	SET_DBC_ReadData_T(&dbRd,0,0x04,dataid);
	if(dataCenter_ReadNormalData(&dbRd,buf,len))
	{
		if((pNormal->arrynum)&&(pNormal->dataitem.datalen))
		{
			_deal_ctrl_param(dataid,pNormal->dataitem.databuf,FALSE);
		}
		return ;
	}
//	app_Trace("read dataid %08X param fail",dataid);
}

static void _load_ctrl_comm(void)
{
	uint8 buf[1024];
	
	_load_db_ctrlParam(0xE0000C40,buf,sizeof(buf));
	_load_db_ctrlParam(0xE0000C68,buf,sizeof(buf));
	_load_db_ctrlParam(0xE0000C50,buf,sizeof(buf));
	_load_db_ctrlParam(0xE0000E32,buf,sizeof(buf));
	_load_db_ctrlParam(0xE0000C3F,buf,sizeof(buf));
}

static void _load_ctrl_ek(void)
{
	uint8 buf[1024];
	
	_load_db_ctrlParam(0xE0000C6A,buf,sizeof(buf));
	_load_db_ctrlParam(0xE0000C61,buf,sizeof(buf));
	_load_db_ctrlParam(0xE0000C62,buf,sizeof(buf));
	_load_db_ctrlParam(0xE0000C64,buf,sizeof(buf));
	_load_db_ctrlParam(0xE0000C65,buf,sizeof(buf));
	_load_db_ctrlParam(0xE0000E00,buf,sizeof(buf));
	_load_db_ctrlParam(0xE0000E01,buf,sizeof(buf));
	_load_db_ctrlParam(0xE0000E02,buf,sizeof(buf));
	_load_db_ctrlParam(0xE0000C6C,buf,sizeof(buf));
	_load_db_ctrlParam(0xE0000E04,buf,sizeof(buf));
}

static void _load_ctrl_pk(void)
{
	uint8 buf[1024];

	_load_db_ctrlParam(0xE0000C69,buf,sizeof(buf));
	_load_db_ctrlParam(0xE0000C70,buf,sizeof(buf));
	_load_db_ctrlParam(0xE0000E10,buf,sizeof(buf));
	_load_db_ctrlParam(0xE0000C60,buf,sizeof(buf));
	_load_db_ctrlParam(0xE0000C63,buf,sizeof(buf));
	_load_db_ctrlParam(0xE0000C6D,buf,sizeof(buf));
	_load_db_ctrlParam(0xE0000C71,buf,sizeof(buf));
	_load_db_ctrlParam(0xE0000E11,buf,sizeof(buf));
	_load_db_ctrlParam(0xE0000C66,buf,sizeof(buf));
	_load_db_ctrlParam(0xE0000C67,buf,sizeof(buf));
	_load_db_ctrlParam(0xE0000C6B,buf,sizeof(buf));
	_load_db_ctrlParam(0xE0000D0F,buf,sizeof(buf));
	_load_db_ctrlParam(0xE0000D1F,buf,sizeof(buf));
	_load_db_ctrlParam(0xE0000D2F,buf,sizeof(buf));
	_load_db_ctrlParam(0xE0000D3F,buf,sizeof(buf));
}

void InitCtrlParas(void)
{
	_load_ctrl_comm();
	_load_ctrl_ek();
	_load_ctrl_pk();
}

//设定保电状态
BOOL sys_setBD(void)
{//更新数据中心
	uint8 data=1;
	
	return db_WriteNormalData(0,0x04,0xE0000C50,&data,(uint16)sizeof(uint8)) == 0;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : pGetCtrlParam
//	函数功能 : 控制参数配置
//	处理过程 :
//	备    注 :
//	作    者 : 张东
//	时    间 : 2025年3月1日
//	返 回 值 : TCtrlParam
//	参数说明 : void
///////////////////////////////////////////////////////////////
TCtrlParam *pGetCtrlParam(void)
{
	return &gCtrlParam;
}

BOOL ctrl_valid(uint8 type)
{	
	TCtrlParam *p=pGetCtrlParam();
	
	if(type == CTRL_EK)
		return p->ekParam.byValid!=0;
	else if(type == CTRL_PK)
		return p->pkParam.byValid!=0;
	return FALSE;
}

//to do 此函数与上面ctrl_pkFixVal进行整合
BOOL get_timePowerFix(TTime *pTime,int64 *pnFixVal,uint32 *pdwRc)
{
	TCtrlParam *p=pGetCtrlParam();
	TCtrlPKParam *pCtrl=&p->pkParam;
	uint8 byI,byJ,byWeek;
	uint32 dwTime,dwTmp;
	uint16 wTime;
	
	dwTime = Time2Min(pTime);
	for(byI=0;byI<4;byI++)
	{
		uint32 dwStart,dwEnd;
		
		pCtrl->PkTM[byI].TimeStart.wYear = pTime->wYear;
		pCtrl->PkTM[byI].TimeEnd.wYear   = pTime->wYear;
		dwStart	= Time2Min(&pCtrl->PkTM[byI].TimeStart);
		dwEnd	= Time2Min(&pCtrl->PkTM[byI].TimeEnd);
		if((dwTime >= dwStart)&&(dwTime < dwEnd))
		{
			switch(pCtrl->PkTM[byI].byFreq)
			{
			case 4://按日
				if(LLBYTE(pCtrl->PkTM[byI].dwFlag))
				{
					dwTmp	= (dwTime/1440)*1440 - (dwStart/1440)*1440;
					if(dwTmp%LLBYTE(pCtrl->PkTM[byI].dwFlag)) //修改部分
						return FALSE;
				}					
				break;
			case 5://按周
				byWeek	= GetWeek(pTime);
				if(byWeek == 7)
					byWeek	= 0;
				if((pCtrl->PkTM[byI].dwFlag & (1<<byWeek)) == 0)
					return FALSE;
				break;
			default:
			case 6://按月
				if((pCtrl->PkTM[byI].dwFlag & (1<<(pTime->Day-1))) == 0)
					return FALSE;
				break;
			}
			wTime	= (uint16)(pTime->Hour*60+pTime->Min);
			for(byJ=0;(byJ<8)&&(byJ<(pCtrl->PkTM[byI].byTmNum));byJ++)
			{
				if(wTime >= pCtrl->PkTM[byI].awStartMin[byJ])
				{//找到对应时段
					if((byJ+1) < pCtrl->PkTM[byI].byTmNum)
					{
						if(wTime < pCtrl->PkTM[byI].awStartMin[byJ+1])
						{
							if(pCtrl->PkTM[byI].byTMValid&(1<<byJ))
								break;
						}
					}
					else if(pCtrl->PkTM[byI].byTMValid&(1<<byJ))
						break;
				}
			}
			if((byJ >= 8) || (byJ >= (pCtrl->PkTM[byI].byTmNum)))
				return FALSE;
// 			if(byJ == (pCtrl->PkTM[byI].byTmNum - 1))
// 			{
// 				if(wTime >= pCtrl->PkTM[byI].awStartMin[byJ])
// 				{
// 					if((pCtrl->PkTM[byI].byTMValid&(1<<byJ)) == 0)
// 						return FALSE;
// 				}
// 				else
// 					return FALSE;
// 			}
			*pnFixVal	= pCtrl->PkTM[byI].adwFixVal[byJ];
			if(pCtrl->byDir_PKCoft)
				*pnFixVal	-= ((*pnFixVal)*pCtrl->wPer_PKCoft)/100;
			else
				*pnFixVal	+= ((*pnFixVal)*pCtrl->wPer_PKCoft)/100;
			if(pdwRc)
				*pdwRc	= MDW(0,0,byI,(pCtrl->PkTM[byI].byTMValid&(1<<byJ)));
			return TRUE;
		}
	}
	return FALSE;
}

/**************************************************************
 *	函 数 名 : grp_GetPKFixVal
 *	函数功能 : 获取总加组功控定值
 *	处理过程 : 
 *	备    注 : 
 *	作    者 : jjy
 *	时    间 : 2008年1月22日
 *	返 回 值 : BOOL
 *	参数说明 : uint8 byGRPNo,
//				uint8 *pbyType,--控制类型
//				int32 *pnFixVal,--定值
//				uint32 *pdwRc--时段控的一些特殊数据MDW（0，0，时段，时段类型）
**************************************************************/
BOOL ctrl_pkFixVal(uint8 *pbyType,int64 *pnFixVal,uint32 *pdwRc)
{
	TCtrlParam *p=pGetCtrlParam();
	TCtrlData *pData = pGetCtrlData();
	TCtrlPKParam *pCtrl=&p->pkParam;
	TTime tTime;
	uint16 wTime;
	uint8 byWeek;
	uint32 dwTmp;

	if((pCtrl->byFlag_PK & BIT0) == 0)
		return FALSE;
	GetTime(&tTime);
	if(pCtrl->byFlag_PK & BIT2)
	{//临时限电控
		*pbyType	= CTRL_XDPK;
		*pnFixVal	= pData->pkSta.nPower_XDPKFix-(pData->pkSta.nPower_XDPKFix*pCtrl->byCoft_LSPK)/100;
		dwTmp			= (GetSec()-pData->pkSta.dwPDOnTime)/60;
		if((dwTmp < (uint32)pCtrl->wMins_LSXD)||(pCtrl->wMins_LSXD == 0))
		{
			if(*pnFixVal < pCtrl->nPower_Safe)
				*pnFixVal = pCtrl->nPower_Safe;
			return TRUE;
		}
	}
	else if(pCtrl->byFlag_PK & BIT1)
	{//厂休控
		*pbyType	= CTRL_FRPK;
		*pnFixVal	= (int64)pCtrl->nPower_FRFix;
		if(pCtrl->byDir_PKCoft)
			*pnFixVal	-= ((*pnFixVal)*pCtrl->wPer_PKCoft)/100;
		else
			*pnFixVal	+= ((*pnFixVal)*pCtrl->wPer_PKCoft)/100;
		byWeek		= GetWeek(&tTime);
		if(byWeek == 0)
			byWeek	= 7;
		if(pCtrl->byFlag_FRXD & (1<<(byWeek)))
		{
			wTime	= tTime.Hour*60+tTime.Min;
			if((wTime>=pCtrl->wMins_FRStart) && (wTime<(uint16)(pCtrl->wMins_FRStart+pCtrl->wMins_FRXD)))
			{
				if(*pnFixVal == 0)
				{
					*pnFixVal = pCtrl->nPower_Safe;	
					return FALSE;
				}
				if(*pnFixVal < pCtrl->nPower_Safe)
					*pnFixVal = pCtrl->nPower_Safe;
				return TRUE;
			}
		}
	}
	else if(pCtrl->byFlag_PK & BIT0)
	{//时段控
		*pbyType	= CTRL_TMPK;
		if(get_timePowerFix(&tTime,pnFixVal,pdwRc))
		{
			if(*pnFixVal < pCtrl->nPower_Safe)
				*pnFixVal = pCtrl->nPower_Safe;
			return TRUE;
		}
		else
			return FALSE;
	}
	return FALSE;
}

BOOL ctrl_ekFixVal(uint8 byType,uint8 lc,DLONG *pnFixVal)
{
	TCtrlParam *p=pGetCtrlParam();
	TCtrlEKParam *pCtrl=&p->ekParam;
	DLONG nFixVal;

	if(byType == CTRL_BEK)
	{
		*pnFixVal	= 0;
		return TRUE;
	}		
	else if(byType == CTRL_MEK)
	{
		nFixVal	= (DLONG)pCtrl->nDD_MonFix;
		if(pCtrl->byDir_MEKCoft)
			nFixVal	-= ((pCtrl->wPer_MEKCoft/100)*nFixVal)/100;
		else
			nFixVal	+= ((pCtrl->wPer_MEKCoft/100)*nFixVal)/100;
		*pnFixVal	= nFixVal;
		if(*pnFixVal == 0)
			return FALSE;

		*pnFixVal = nFixVal + lc*pCtrl->nDD_SWSkp/10;
	}
	else return FALSE;
	return TRUE;
}

BOOL ctrl_ekAlmVal(uint8 byType,uint8 lc,DLONG *pnAlmVal)
{
	TCtrlParam *p=pGetCtrlParam();
	TCtrlData *pData=pGetCtrlData();
	TCtrlEKParam *pCtrl=&p->ekParam;
	DLONG nFixVal;

	if(byType == CTRL_BEK)
	{
		*pnAlmVal	= (DLONG)pData->ekSta.nDD_BEKAlarm;
	}
	else if(byType == CTRL_MEK)
	{
		nFixVal	= (DLONG)pCtrl->nDD_MonFix;
		if(pCtrl->byDir_MEKCoft)
			nFixVal	-= ((pCtrl->wPer_MEKCoft/100)*nFixVal)/100;
		else
			nFixVal	+= ((pCtrl->wPer_MEKCoft/100)*nFixVal)/100;
		if(lc)
			*pnAlmVal	= nFixVal+(lc-1)*pCtrl->nDD_SWSkp/10+(pCtrl->nDD_SWSkp/10*4)/5;
		else
			*pnAlmVal	= (nFixVal*4)/5;
	}
	else return FALSE;
	return TRUE;
}

//更新控制累计参数
static BOOL _fresh_ctrlAdd(uint8 type,uint8 *pBuf)
{
	TCtrlParam *p=pGetCtrlParam();
	TCtrlCfg Cfg={0};
	uint8 i=0;
	uint16 wMPNo;
	
	if(NULL == p)
		return FALSE;
	if((type != CTRL_EK)&&(type != CTRL_PK))
		return FALSE;
	Cfg.byNo	= type;
	Cfg.byMPNum	= 0;
	Cfg.byCSGAddFlag= pBuf[0];
	for(i=0;i<8;i++)
	{
		wMPNo	= MW(pBuf[i*2+2],pBuf[i*2+1]);
		Cfg.MP[i]	= wMPNo;
		if(wMPNo == 0xFFFF)
			continue;
		Cfg.MP[Cfg.byMPNum]	= WBcd2Bin(wMPNo);
		if(pBuf[0] & (1<<i))
			Cfg.AddFlag[Cfg.byMPNum]	= 0;
		else
			Cfg.AddFlag[Cfg.byMPNum]	= BIT7;
		Cfg.byMPNum++;
	}
	if(Cfg.byMPNum==0)
	{
		if(type == CTRL_EK)
			memset(&p->ekParam,0,sizeof(p->ekParam));
		else
			memset(&p->pkParam,0,sizeof(p->pkParam));
	}
	else
	{
		if(type == CTRL_EK)
		{
			memcpy(&p->ekParam.Cfg,&Cfg,sizeof(TCtrlCfg));
			p->ekParam.byValid = 1;
		}
		else
		{
			memcpy(&p->pkParam.Cfg,&Cfg,sizeof(TCtrlCfg));
			p->pkParam.byValid = 1;
		}
	}
	return TRUE;
}

static BOOL _fresh_ctrlEkParam(uint8 id,uint8 *pData,BOOL bGy)
{
	TCtrlParam *p=pGetCtrlParam();
	TCtrlEKParam *pCtrl = &p->ekParam;
	uint32 data;

	data = pData[0];
	switch(id)
	{
	case 0: 
		pCtrl->flag_MEKSw=pData[0];
		if(bGy)
			popInfoWrite(5,&data,20);
		break;//月电控轮次
	case 1: 
		pCtrl->flag_BEKSw=pData[0];
		if(bGy)
			popInfoWrite(6,&data,20);
		break;//购电控轮次
	case 2://月电控
		if(pData[0])
			pCtrl->byFlag_EK |= BIT0;
		else
			pCtrl->byFlag_EK &= ~BIT0;
		if(bGy)
			popInfoWrite(2,&data,20);
		break;
	case 3://购电控
		if(pData[0])
			pCtrl->byFlag_EK |= BIT1;
		else
			pCtrl->byFlag_EK &= ~BIT1;
		if(bGy)
			popInfoWrite(3,&data,20);
		break;
	case 4://月电量控定值
		pCtrl->nDD_MonFix = DWBcd2Bin(MDW(pData[3],pData[2],pData[1],pData[0]));
		if(bGy)
			popInfoWrite(10,NULL,20);
		break;
	case 5://轮次电量
		pCtrl->nDD_SWSkp = DWBcd2Bin(MDW(pData[3],pData[2],pData[1],pData[0]));
		if(bGy)
			popInfoWrite(10,NULL,20);
		break;
	case 6://本次购电
		if((pCtrl->dwBEKSheetNo != pData[4])||(!bGy))
		{
			TCtrlData *p=pGetCtrlData();
			uint32 dwTmp;
			DLONG nLeftDD;

			pCtrl->dwBEKSheetNo	= pData[4];
			pCtrl->byBEKFlag	= (pData[3]>>4)&0x0F;
			dwTmp				= MDW((uint8)(pData[3]&0x0F),pData[2],pData[1],pData[0]);
			pCtrl->nDD_BEK		= DWBcd2Bin(dwTmp);
			if(bGy)
			{
				if(!ctrlReadLeftDD(&nLeftDD))
					nLeftDD = 0;
//				printf("read dd %lld add %d flag %d\n",nLeftDD,pCtrl->nDD_BEK,pCtrl->byBEKFlag);
				if(pCtrl->byBEKFlag)
					nLeftDD	-= pCtrl->nDD_BEK;
				else
					nLeftDD	+= pCtrl->nDD_BEK;
				p->ekSta.nDD_BEKAlarm = (long)(nLeftDD/5);
				ctrlWriteLeftDD(nLeftDD);
				popInfoWrite(11,NULL,20);
			}
//			printf("dbc lm %d \n",p->ekSta.nDD_BEKAlarm);
		}
		else
		{
			return FALSE;
		}
		break;
	case 7://剩余电量
		if(bGy)
		{
			TCtrlData *p=pGetCtrlData();
			uint32 dwTmp;
			DLONG nLeftDD = Bcd2Bin((uint8)(pData[4]&0x0f));

			nLeftDD	*= 100000000;
			dwTmp	= MDW(pData[3],pData[2],pData[1],pData[0]);
			dwTmp	= DWBcd2Bin(dwTmp);
			nLeftDD		+= dwTmp;
			if(pData[4] & 0xf0)
				nLeftDD	= 0-nLeftDD;
			nLeftDD /= 10;//电控计算是1kw级别
			ctrlWriteLeftDD(nLeftDD);
			p->ekSta.nDD_BEKAlarm = (long)(nLeftDD/5);
		}
		break;
	case 8://月电量控定值浮动系数
		pCtrl->wPer_MEKCoft	= (pData[0]&0x7F)*100;
		if(pData[0] & BIT7)
			pCtrl->byDir_MEKCoft= 1;
		else
			pCtrl->byDir_MEKCoft= 0;
		break;
// 	case 9://终端电能量费率时段和费率数
// 		{
// 			uint8 i;
// 			
// 			for(i=0;i<48;i++)
// 				pCtrl->EkTM.Type_TM[i]	= Bcd2Bin(pData[i]);
// 			pCtrl->EkTM.byFvNum	= Bcd2Bin(pData[i]);
// 		}
// 		break;
	default: return FALSE;
	}
	return TRUE;
}

static BOOL _fresh_ctrlPkParam(uint8 id,uint8 *pData,BOOL bGy)
{
	TCtrlParam *p=pGetCtrlParam();
	TCtrlPKParam *pCtrl = &p->pkParam;
	uint32 data = pData[0];
	
	switch(id)
	{
	case 0: //功控轮次
		pCtrl->byFlag_PKSw = pData[0];
		if(bGy)
			popInfoWrite(4,&data,20);
		break;
	case 1://最低负荷
		pCtrl->nPower_Safe = (int64)DWBcd2Bin(MDW(pData[3],pData[2],pData[1],pData[0]))*10;
		break;
	case 2://功控是否投入
		if(pData[0])
			pCtrl->byFlag_PK	|= BIT0;
		else
			pCtrl->byFlag_PK	&= ~BIT0;
		if(bGy)
			popInfoWrite(1,&data,20);
		break;
	case 3://厂休控
		if(pData[0])
			pCtrl->byFlag_PK |= BIT1;
		else
			pCtrl->byFlag_PK &= ~BIT1;
		if(bGy)
			popInfoWrite(7,&data,20);
		break;
	case 4:
		{//临时限电控 to test
			TCtrlData *pCtrlData = pGetCtrlData();
			if(pData[3])
				pCtrl->byFlag_PK |= BIT2;
			else
				pCtrl->byFlag_PK &= ~BIT2;
			
			pCtrl->byCoft_LSPK		= Bcd2Bin(pData[2]);
			pCtrl->wMins_LSXD		= Bcd2Bin(pData[1])*60+Bcd2Bin(pData[0]);
			if(bGy)
			{
				pCtrlData->pkSta.nPower_XDPKFix	= ctrlAvgPower(pCtrl->byMin_Slide);
				pCtrlData->pkSta.dwPDOnTime		= GetSec();	
				popInfoWrite(16,&data,20);
			}
		}
		break;
	case 5://临时限电滑差时间
		pCtrl->byMin_Slide = Bcd2Bin(pData[0]);
		break;
	case 6://厂休控定值
		{
			uint32 dwTmp=MDW(pData[3],pData[2],pData[1],pData[0]);
			uint16 wTmp;
			
			dwTmp	= DWBcd2Bin(dwTmp)*10;
			if(pData[4]&0x0F)
				pCtrl->nPower_FRFix	= (int64)(0-dwTmp);
			else
				pCtrl->nPower_FRFix	= dwTmp;
			//厂休控限电起始日期
			pCtrl->wMins_FRStart = Bcd2Bin(pData[6])*60+Bcd2Bin(pData[5]);
			//限电时间
			wTmp = MW(pData[8],pData[7]);
			pCtrl->wMins_FRXD	= WBcd2Bin(wTmp);
			//厂休限电标志(D1~D7代表周一到周日),
			pCtrl->byFlag_FRXD	= pData[9];
			if(bGy)
				popInfoWrite(8,NULL,20);
		}
		break;
	case 7:
		pCtrl->dwSecs_PKJumpAlm	= Bcd2Bin(pData[0])+Bcd2Bin(pData[1])*60+Bcd2Bin(pData[2])*3600;
		break;
	case 8:
		pCtrl->dwSecs_PKResume	= Bcd2Bin(pData[0])+Bcd2Bin(pData[1])*60+Bcd2Bin(pData[2])*3600;
		break;
	case 9://功率定值浮动系数
		{
			pCtrl->wPer_PKCoft		= (uint16)(pData[0]&0x7F);
			if(pData[0] & BIT7)
				pCtrl->byDir_PKCoft	= 1;
			else
				pCtrl->byDir_PKCoft	= 0;
		}
		break;
	default: return FALSE;
	}
	return TRUE;
}

static void _fresh_ctrlPkTm(uint8 id,uint8 no,uint8 *pData,BOOL bGy)
{
	TCtrlParam *p=pGetCtrlParam();
	TCtrlPKParam *pCtrl = &p->pkParam;
	TPkTM *pTm;
	uint8 i,num;

	if(no>=4)
		return;
	pTm = &pCtrl->PkTM[no];
	if(id == 0x0F)
	{
		i=0;
		num = 9;
	}
	else
	{
		i=id;
		num = id;
	}
	for (;i<=num;i++)
	{
		if(i == 0)
		{//时段数
			pTm->byTmNum	= Bcd2Bin(pData[0]);
			if(pTm->byTmNum > 8)
				pTm->byTmNum	= 8;
			pData++;
		}
		else if((i >= 1)&&(i < 9))
		{//时段byNo
			pTm->awStartMin[i-1]	= Bcd2Bin(pData[1])*60+Bcd2Bin(pData[0]);
			if(pData[2])
				pTm->byTMValid	|= (1<<(i-1));
			else
				pTm->byTMValid	&= ~(1<<(i-1));
			pTm->adwFixVal[i-1]	= (int64)DWBcd2Bin(MDW(pData[6],pData[5],pData[4],pData[3]))*10;//
			pData+=7;
		}
		else if(i == 9)
		{//执行时间
			pTm->TimeStart.Mon	= Bcd2Bin(pData[1]);
			pTm->TimeStart.Day	= Bcd2Bin(pData[0]);
			pTm->TimeEnd.Mon	= Bcd2Bin(pData[3]);
			pTm->TimeEnd.Day	= Bcd2Bin(pData[2]);
			pTm->byFreq			= pData[8];
			pTm->dwFlag			= MDW(pData[7],pData[6],pData[5],pData[4]);
			pData+=9;
		}
	}
	if(bGy)
		popInfoWrite(9,NULL,20);
}

static void _fresh_ykSw(uint8 ykNo,uint8 *pData)
{
	TCtrlParam *p=pGetCtrlParam();
	uint8 i,num;
	
	if((ykNo >= MAX_YK_NUM)&&(ykNo!=0x0F))
		return;
	if(ykNo==0x0F)
	{
		i=0;
		num = 0x0E;
	}
	else
	{
		i=ykNo;
		num = ykNo;
	}
	for (;i<=num;i++)
	{
		p->commParam.Sw2YK[i] = pData[0];
//		app_Trace("set lc %d switch is %d",i,pData[0]);
		pData++;
	}
}

//开关到轮次转换
uint8 switchSw2Lc(uint8 sw)
{
	TCtrlParam *p = pGetCtrlParam();
	uint8 i;

	for (i=0;i<sizeof(p->commParam.Sw2YK);i++)
	{
		if(p->commParam.Sw2YK[i] != 0)
			break;
	}
	if(i==sizeof(p->commParam.Sw2YK))
	{//开关轮次没有设置
		return sw;
	}
	if(sw >= sizeof(p->commParam.Sw2YK))
		return 0xFF;
	return p->commParam.Sw2YK[sw];
}

static BOOL _fresh_ctrlComm(uint8 id,uint8 *pData,BOOL bGy)
{
	TCtrlParam *p=pGetCtrlParam();
	TCtrlCommParam *pCtrl=&p->commParam;

	switch(id)
	{
	case 0:
		pCtrl->wMins_YKTime	= Bcd2Bin(pData[1])*60+Bcd2Bin(pData[0]);
		break;
	case 1:
		pCtrl->wMins_YKAlm	= Bcd2Bin(pData[0]);
		break;
	case 2:
		pCtrl->bdFlag = pData[0];
		if(bGy)
		{
			uint32 data = pData[0];

			popInfoWrite(0,&data,20);
			if(pData[0])//保电投入
				mpCSGWriteCtrlEvent(0,2);
			else
			{
				gVars.autoBD = (BIT7|BIT6);
				mpCSGWriteCtrlEvent(0,3);
			}
		}
		break;
	case 3:
		pCtrl->autoBdTime = WBcd2Bin(MW(pData[1],pData[0]));
		break;
	default: return FALSE;
	}
	return TRUE;
}

BOOL _deal_ctrl_param(uint32 dataid,uint8 *pData,BOOL bGy)
{
	switch(dataid)
	{
	case 0xE0000C69: return _fresh_ctrlAdd(CTRL_PK,pData);//功率控制累加标识
	case 0xE0000C6A: return _fresh_ctrlAdd(CTRL_EK,pData);//电量控制累加标识
		//电控相关
	case 0xE0000C61: return _fresh_ctrlEkParam(2,pData,bGy);//月电控是否投入
	case 0xE0000C62: return _fresh_ctrlEkParam(3,pData,bGy);//购电控是否投入
	case 0xE0000C64: return _fresh_ctrlEkParam(0,pData,bGy);//月电控轮次
	case 0xE0000C65: return _fresh_ctrlEkParam(1,pData,bGy);//购电控轮次
	case 0xE0000E00: return _fresh_ctrlEkParam(4,pData,bGy);//月电量控制，月电量限额
	case 0xE0000E01: return _fresh_ctrlEkParam(5,pData,bGy);//月电控轮次电量
	case 0xE0000E02: return _fresh_ctrlEkParam(6,pData,bGy);//本次购电
	case 0xE0000E03: return _fresh_ctrlEkParam(7,pData,bGy);//剩余电量
	case 0xE0000C6C: return _fresh_ctrlEkParam(8,pData,bGy);//月电量控定值浮动系数
//	case 0xE0000E04: return _fresh_ctrlEkParam(9,pData,bGy);//终端电能量费率时段和费率数
		//功控相关
	case 0xE0000C70: return _fresh_ctrlPkParam(4,pData,bGy);//临时限电控
	case 0xE0000E10: return _fresh_ctrlPkParam(3,pData,bGy);//厂休控是否投入
	case 0xE0000C60: return _fresh_ctrlPkParam(2,pData,bGy);//功控是否投入
	case 0xE0000C63: return _fresh_ctrlPkParam(0,pData,bGy);//功控轮次
	case 0xE0000C6D: return _fresh_ctrlPkParam(1,pData,bGy);//最低负荷
	case 0xE0000C71: return _fresh_ctrlPkParam(5,pData,bGy);//功率控制的计算滑窗时间
	case 0xE0000E11: return _fresh_ctrlPkParam(6,pData,bGy);//厂休控参数
	case 0xE0000C66: return _fresh_ctrlPkParam(7,pData,bGy);//超过定制跳闸时间
	case 0xE0000C67: return _fresh_ctrlPkParam(8,pData,bGy);//超过设定值跳闸恢复的负荷恢复持续时间
	case 0xE0000C6B: return _fresh_ctrlPkParam(9,pData,bGy);//功率定值浮动系数
		
	case 0xE0000C40: return _fresh_ctrlComm(0,pData,bGy);//遥控拉闸时间
	case 0xE0000C68: return _fresh_ctrlComm(1,pData,bGy);//拉闸命令告警时间
	case 0xE0000C50: return _fresh_ctrlComm(2,pData,bGy);//保电
	case 0xE0000E32: return _fresh_ctrlComm(3,pData,bGy);//与主站无通讯进入保电时间
	}
	if((dataid >= 0xE0000D00)&&(dataid <= 0xE0000D3F))
	{
		_fresh_ctrlPkTm((uint8)(LLBYTE(dataid)&0x0F),(uint8)(((LLBYTE(dataid)>>4)&0x0F)),pData,bGy);
	}
	else if ((dataid >= 0xE0000C30)&&(dataid <= 0xE0000C3F))
	{//输出开关编号
		_fresh_ykSw((uint8)((LLBYTE(dataid)&0x0F)),pData);
	}
	else
		return FALSE;
	return TRUE;
}


BOOL ondeal_CSGCtrl(uint16 mNo,uint32 dataid,uint8 *pData,uint32 len)
{
	return _deal_ctrl_param(dataid,pData,TRUE);
}
 





