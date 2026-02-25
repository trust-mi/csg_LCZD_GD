///////////////////////////////////////////////////////////////
//	文 件 名 :MDLT645.c
//	文件功能 :645规约实现
//	作    者 : 蒋剑跃
//	创建时间 : 2021年8月2日
//	项目名称 ：Apps
//	操作系统 :
//	备    注 :
//	1、对一个OAD有多个DI 直接参照0x40000200填充Real_Tab
//  2、对时 召唤总及分不回需要单独召唤 总的参照正向有功  spDIstab (表中的DI 在Real_Tab能找到)
//	历史记录： :
// 2021.10.9  马玉可 扩充结算日冻结、修正3相表曲线数据处理
// 2024.3.24  jjy  当采集任务列表中有冻结时间时,且时间对时应该保存(应对重庆现场任务)
///////////////////////////////////////////////////////////////
#include "MDLT645.h"
//#ifdef MD_MDLT645
#if 0
#include "Esam.h"
extern void BrostTimeCheck(uint16 wMPNo,uint32 dwSecs);
static BOOL _IsSelectCURVOad(uint32 dwOad,uint32 *pdwDI);
const TOad_DI07_tab Real_Tab[]={
	{0x00100200,0x0001FF00 },
	{0x00100201,0x00010000 },
	{0x00100202,0x00010100 },
	{0x00100203,0x00010200 },
	{0x00100204,0x00010300 },
	{0x00100205,0x00010400 },
	{0x00200200,0x0002FF00},
	{0x00200201,0x00020000 },
	{0x00200202,0x00020100 },
	{0x00200203,0x00020200 },
	{0x00200204,0x00020300 },
	{0x00200205,0x00020400 },
	{0x00300200,0x0003FF00 },//组合无功1
	{0x00300201,0x00030000 },
	{0x00300202,0x00030100 },
	{0x00300203,0x00030200 },
	{0x00300204,0x00030300 },
	{0x00300205,0x00030400 },
	{0x00400200,0x0004FF00 },//组合无功2
	{0x00400201,0x00040000 },
	{0x00400202,0x00040100 },
	{0x00400203,0x00040200 },
	{0x00400204,0x00040300 },
	{0x00400205,0x00040400 },
	{0x00500200,0x0005FF00 },//1象限
	{0x00500201,0x00050000 },
	{0x00500202,0x00050100 },
	{0x00500203,0x00050200 },
	{0x00500204,0x00050300 },
	{0x00500205,0x00050400 },
	{0x00600200,0x0006FF00 },//2象限
	{0x00600201,0x00060000 },
	{0x00600202,0x00060100 },
	{0x00600203,0x00060200 },
	{0x00600204,0x00060300 },
	{0x00600205,0x00060400 },
	{0x00700200,0x0007FF00 },//3象限
	{0x00700201,0x00070000 },
	{0x00700202,0x00070100 },
	{0x00700203,0x00070200 },
	{0x00700204,0x00070300 },
	{0x00700205,0x00070400 },
	{0x00800200,0x0008FF00 },//4象限
	{0x00800201,0x00080000 },
	{0x00800202,0x00080100 },
	{0x00800203,0x00080200 },
	{0x00800204,0x00080300 },
	{0x00800205,0x00080400 },

	{0x00110200,0x00150000 },//分相计量数据
	{0x00210200,0x00160000 },
	{0x00310200,0x00170000 },
	{0x00410200,0x00180000 },
	{0x00120200,0x00290000 },
	{0x00220200,0x002A0000 },
	{0x00320200,0x002B0000 },
	{0x00420200,0x002C0000 },
	{0x00130200,0x003D0000 },
	{0x00230200,0x003E0000 },
	{0x00330200,0x003F0000 },
	{0x00430200,0x00400000 },

	{0x20000200,0x0201FF00 },//电压
	{0x20000201,0x02010100 },
	{0x20000202,0x02010200 },
	{0x20000203,0x02010300 },
	{0x20010200,0x0202FF00 },
	{0x20010201,0x02020100 },
	{0x20010202,0x02020200 },
	{0x20010203,0x02020300 },
	{0x20010400,0x02800001 },
	
	{0x20030200,0x0207FF00},//相角数据
	{0x20030201,0x02070100},
	{0x20030202,0x02070200},
	{0x20030203,0x02070300},

	{0x20040200,0x0203FF00 },
	{0x20040201,0x02030000 },
	{0x20040202,0x02030100 },
	{0x20040203,0x02030200 },
	{0x20040204,0x02030300 },

	{0x20050200,0x0204FF00},
	{0x20050201,0x02040000},
	{0x20050202,0x02040100},
	{0x20050203,0x02040200},
	{0x20050204,0x02040300},

	{0x20060200,0x0205FF00},
	{0x20060201,0x02050000},
	{0x20060202,0x02050100},
	{0x20060203,0x02050200},
	{0x20060204,0x02050300},

	{0x20170200,0x02800004}, //当前有功需量
	{0x20180200,0x02800005}, //当前无功需量

	{0x200A0200,0x0206FF00},
	{0x200A0201,0x02060000},
	{0x200A0202,0x02060100},
	{0x200A0203,0x02060200},
	{0x200A0204,0x02060300},
	{0x202C0200,0x00900200},
	{0x202C0200,0x03330201},
	{0x21310201,0x03100100},//电压合格率
	{0x21320201,0x03100200},
	{0x21330201,0x03100300},
	{0x10100200,0x0101FF00}, //当前正有最大需量及发生时间
	{0x10200200,0x0102FF00},
	{0x10300200,0x0103FF00},
	{0x10400200,0x0104FF00},
	{0x20140200,0x040005FF}, //运行状态字
	{0x40000200,0x04000101}, //日期!!!!
	{0x40000200,0x04000102}, //时间---依靠日期进行置位抄读
	{0x20010500,0x0290FF00}, //断路器当前剩余电流值和最大相
	{0x40040200,0x09010102} //智能锁具经纬度
};

const TOad_DI07_tab Day_Tab[]={
//.	{0x20210200,0x05060001}, //优先抄读靠前 日数据冻结时标.
	{0x00100200,0x05060101}, //电量
	{0x00200200,0x05060201},
	{0x00300200,0x05060301},
	{0x00400200,0x05060401},
	{0x00500200,0x05060501},
	{0x00600200,0x05060601},
	{0x00700200,0x05060701},
	{0x00800200,0x05060801},

	{0x00100201,0x05060101}, //总电量
	{0x00200201,0x05060201},
	{0x00300201,0x05060301},
	{0x00400201,0x05060401},
	{0x00500201,0x05060501},
	{0x00600201,0x05060601},
	{0x00700201,0x05060701},
	{0x00800201,0x05060801},

	{0x10100200,0x05060901}, //需量
	{0x10200200,0x05060A01},
	{0x10300200,0x0103FF00}, //黑龙江使用实时
	{0x10400200,0x0104FF00}, //黑龙江使用实时
};

const TOad_DI07_tab Mon_Tab[]={
	{0x00000200,0x0000ff01}, //上1结算日组合有
	{0x00100200,0x0001ff01}, //上1结算日正有
	{0x00110200,0x00150001},//A相
	{0x00120200,0x00290001},//B相
	{0x00130200,0x003d0001},//C相
	{0x00200200,0x0002ff01},
	{0x00210200,0x00160001},//A相
	{0x00220200,0x002a0001},//B相
	{0x00230200,0x003e0001},//C相
	{0x00300200,0x0003ff01},
	{0x00310200,0x00170001},//A相
	{0x00320200,0x002b0001},//B相
	{0x00330200,0x003f0001},//C相
	{0x00400200,0x0004ff01},
	{0x00410200,0x00180001},//A相
	{0x00420200,0x002c0001},//B相
	{0x00430200,0x00400001},//C相
	{0x00500200,0x0005ff01},
	{0x00510200,0x00190001},//A相
	{0x00520200,0x002d0001},//B相
	{0x00530200,0x00410001},//C相
	{0x00600200,0x0006ff01},
	{0x00610200,0x001a0001},//A相
	{0x00620200,0x002e0001},//B相
	{0x00630200,0x00420001},//C相
	{0x00700200,0x0007ff01},
	{0x00710200,0x001b0001},//A相
	{0x00720200,0x002f0001},//B相
	{0x00730200,0x00430001},//C相
	{0x00800200,0x0008ff01},
	{0x00810200,0x001c0001},//A相
	{0x00820200,0x00300001},//B相
	{0x00830200,0x00440001},//C相

	{0x10100200,0x0101ff01}, //上1结算日需量
	{0x10200200,0x0102ff01},
	{0x10300200,0x0103ff01},
	{0x10400200,0x0104ff01},
	{0x10500200,0x0105ff01},
	{0x10600200,0x0106ff01},
	{0x10700200,0x0107ff01},
	{0x10800200,0x0108ff01},
	{0x21310202,0x03100101}, //A 上月电压合格率
	{0x21320202,0x03100201}, //B 上月电压合格率
	{0x21330202,0x03100301} //C 上月电压合格率
};

const TOad_DI07_tab Frz_Tab_HLJ[]={//黑龙江特殊的冻结对应表
	{0x00110200,0x00150000},
	{0x00120200,0x00290000},
	{0x00130200,0x003D0000},
	{0x00210200,0x00160000},//A相
	{0x00220200,0x002a0000},//B相
	{0x00230200,0x003e0000} //C相
};


const TOad_DI07_tab Frz_Tab_JiLin[]={	//吉林特殊的冻结对应表
	{0x00100200,0x05000101},
	{0x00200200,0x05000201},
	{0x00300200,0x05000301},
	{0x00400200,0x05000401},
	{0x00500200,0x05000501},
	{0x00600200,0x05000601},
	{0x00700200,0x05000701},
	{0x00800200,0x05000801},
	{0x00110200,0x00150000},
	{0x00120200,0x00290000},
	{0x00130200,0x003D0000},
	{0x00210200,0x00160000},//A相
	{0x00220200,0x002a0000},//B相
	{0x00230200,0x003e0000},//C相
	{0x21310201,0x03100100},//当前电压合格率
	{0x21320201,0x03100200},
	{0x21330201,0x03100300},
	{0x21310202,0x03100101},//上月电压合格率
	{0x21320202,0x03100201},
	{0x21330202,0x03100301},
	{0x10100200,0x05000901}, //需量
	{0x10200200,0x05000A01}
};

BOOL real_Oad2DI(uint32 oad,uint32 *pListDI,uint8 *pbyNum)
{
uint16 wI;
uint8 byRc=0;

	for(wI=0;wI<ArraySize(Real_Tab);wI++)
	{
		if(Real_Tab[wI].oadd == oad)
		{
			pListDI[byRc++]	= Real_Tab[wI].dataID;
			if(byRc >= (*pbyNum))
				break;
		}
	}
	*pbyNum	= byRc;
	return (byRc != 0);
}

static BOOL _Day_Oad2DI(uint32 oad,uint32 *pListDI,uint8 *pbyNum)
{
uint16 wI;
uint8 byRc=0;

#if(JZQ_2022)
	if(GetUserType() == MAR_JI_LIN)
	{//吉林先从指定的OAD对应关系表中查找
		for(wI=0;wI<ArraySize(Frz_Tab_JiLin);wI++)
		{
			if(Frz_Tab_JiLin[wI].oadd == oad)
			{
				pListDI[byRc++]	= Frz_Tab_JiLin[wI].dataID;
				if(byRc >= (*pbyNum))
					break;
			}
		}
		if(byRc != 0)
		{
			*pbyNum	= byRc;
			return (byRc != 0);
		}
	}
	else if(GetUserType() == MAR_HEI_LONG_JIANG)
	{
		for(wI=0;wI<ArraySize(Frz_Tab_HLJ);wI++)
		{
			if(HIWORD(Frz_Tab_HLJ[wI].oadd) == HIWORD(oad))
			{
				pListDI[byRc++]	= Frz_Tab_HLJ[wI].dataID;
				if(byRc >= (*pbyNum))
					break;
			}
		}
		if(byRc != 0)
		{
			*pbyNum	= byRc;
			return (byRc != 0);
		}		
	}
#endif
	for(wI=0;wI<ArraySize(Day_Tab);wI++)
	{
		if(Day_Tab[wI].oadd == oad)
		{
			pListDI[byRc++]	= Day_Tab[wI].dataID;
			if(byRc >= (*pbyNum))
				break;
		}
	}
	*pbyNum	= byRc;
	return (byRc != 0);
}

static BOOL _Mon_Oad2DI(uint32 oad,uint32 *pListDI,uint8 *pbyNum)
{
uint16 wI;
uint8 byRc=0;

#if(JZQ_2022)
	if(GetUserType() == MAR_JI_LIN)
	{//吉林先从指定的OAD对应关系表中查找
		for(wI=0;wI<ArraySize(Frz_Tab_JiLin);wI++)
		{
			if(Frz_Tab_JiLin[wI].oadd == oad)
			{
				//电压合格率表中为本月，需要改为上月
				if((Frz_Tab_JiLin[wI].dataID == 0x03100100) || (Frz_Tab_JiLin[wI].dataID == 0x03100200) || (Frz_Tab_JiLin[wI].dataID == 0x03100300))
					pListDI[byRc++]	= Frz_Tab_JiLin[wI].dataID + 1;
				else
					pListDI[byRc++]	= Frz_Tab_JiLin[wI].dataID;
				if(byRc >= (*pbyNum))
					break;
			}
		}
		if(byRc != 0)
		{
			*pbyNum	= byRc;
			return (byRc != 0);
		}
	}
#endif
	for(wI=0;wI<ArraySize(Mon_Tab);wI++)
	{
		if(HIWORD(Mon_Tab[wI].oadd) == HIWORD(oad))
		{
			pListDI[byRc++]	= Mon_Tab[wI].dataID;
			if(byRc >= (*pbyNum))
				break;
		}
	}
	*pbyNum	= byRc;
	return (byRc != 0);
}

static BOOL _Day2MonFixedOffset(uint32 dwDI, uint8* pOffset)
{
	CHECKPTR(pOffset, FALSE);

	//电压合格率
	if(((dwDI & 0xFFFFFF00) == 0x03100100) || ((dwDI & 0xFFFFFF00) == 0x03100200) || ((dwDI & 0xFFFFFF00) == 0x03100300))
	{
		//如果已经为上*月，则偏移*pOffset等于0
		if(LLBYTE(dwDI) > 0)
			*pOffset = 0;
		else
			*pOffset = 1;
		return TRUE;
	}
	else if((0x00 == HHBYTE(dwDI)) && (0x00 == LHBYTE(dwDI)))
	{//特定的A/B/C相数据
		uint8 byTmp = HLBYTE(dwDI);
		uint8 byI;
		for(byI = 0; byI < 3; byI++)	
		{
			if(((byTmp >= 0x15) && (byTmp <= 0x1E)) || ((byTmp >= 0x94) && (byTmp <= 0x9A)))
			{
				//已经为上*结算日，直接返回
				if(LLBYTE(dwDI) > 0)
					return FALSE;
#if(JZQ_2022)
				if(GetUserType() == MAR_JI_LIN)
				{
					*pOffset = 0;	//吉林要求用当前
					return TRUE;
				}
#endif
				*pOffset = 1;
				return TRUE;
			}
			byTmp -= 0x14;	//A/B/C每项之间相差0x14
		}
	}
	return FALSE;
}

static BOOL _IsMonOffset(uint32 dwDI)	//判断DI的最低字节是否为上*月
{
	if((0x00 == HHBYTE(dwDI)) && (0x00 == LHBYTE(dwDI)))
	{//特定的A/B/C相数据
		uint8 byTmp = HLBYTE(dwDI);
		uint8 byI;
		for(byI = 0; byI < 3; byI++)	
		{
			if(((byTmp >= 0x15) && (byTmp <= 0x1E)) || ((byTmp >= 0x94) && (byTmp <= 0x9A)))
			{
				return TRUE;
			}
			byTmp -= 0x14;	//A/B/C每项之间相差0x14
		}
	}
	
	//组合无功1、组合无功2
	if((0x0103FF00 == (dwDI & 0xFFFFFF00)) || (0x0104FF00 == (dwDI & 0xFFFFFF00)))
		return TRUE;

	return FALSE;
}

static BOOL mdlt645_GetGyCfg(TGyCfg *pCfg)
{
	pCfg->wTxdIdleTime	= 200;	//接收帧与发送帧间隔
	pCfg->wCommIdleTime	= 500;	//字符最大间隔
	pCfg->dwRxDelayMax	= 5000; //最长等待时间
	pCfg->dwAPPSize		= sizeof(TMDLT645);
	return TRUE;
}

const TDI07_spDIstab spDIstab[]={
	{0x0001FF00,{0x00010000}, 1},
	{0x0002FF00,{0x00020000}, 1},
};

static uint8 _GetDIRetryDI(uint32 dwDI,uint32 *pDI)
{
int i;
uint8 byNum=0;

	for(i=0;i<ArraySize(spDIstab);i++)
	{
		if(dwDI == spDIstab[i].DI)
		{
			memcpy(pDI,spDIstab[i].spDI,sizeof(uint32)*spDIstab[i].byNum);
			byNum	= spDIstab[i].byNum;
		}
	}
	return byNum;
}

BOOL mdlt645_TxNext(HPARA pPara,TSA *pSa,uint8 *pBuf,uint16 *pwFrameLen,uint32 *fNext)
{//发送后续帧
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMDLT645 *pApp=(TMDLT645 *)pFramePara->App;
TMeterEvtInfo *pEvtInfo;
uint32 dwOffset=0,dwDI;
uint8 byI,byJ,byTxFrame=0,byNum,byCJNum;
TTime tTime;
uint8 Buf[10];
uint16 wMPNo;

	*fNext	= 0;
	*pwFrameLen	= 0;
	if( pFramePara->byMaxFrame > 8 )
		pFramePara->byMaxFrame = 8;
	if(pFramePara->dwMainOad == 0xDF620302)
	{//召唤突发上送的事件
		if(!TSA2MPSeqNo(pSa,0,&wMPNo))
			return FALSE;
		if(pFramePara->wReqType == 0)
		{
			if(pApp->byCJDIRPtr < pApp->byCJDINum)
			{
				*pwFrameLen= Tx_M645_07_Read(pFramePara->bAddPrefix,pApp->DILst[pApp->byCJDIRPtr++],NULL,0,pSa->addr,pBuf);
				*fNext	= (uint32)mdlt645_TxNext;
				return TRUE;
			}
			pEvtInfo= pGetEvtInfo(wMPNo);
			byNum	= GetMeterEventTypeNum();
			for(;pFramePara->byStep<byNum;pFramePara->byStep++)
			{
				if(pEvtInfo->EventIncNum[pFramePara->byStep])
				{
					if(GetUpMeterEventDI(wMPNo,pFramePara->byStep, &byCJNum, (uint8*)&pApp->DILst[0]))
					{
						pApp->byCJDINum	= byCJNum;
						pApp->byCJDIRPtr	= 1;
						*pwFrameLen= Tx_M645_07_Read(pFramePara->bAddPrefix,pApp->DILst[0],NULL,0,pSa->addr,pBuf);
						if(byCJNum > 1)
							*fNext	= (uint32)mdlt645_TxNext;
						pFramePara->byStep++;
						return TRUE;
					}
				}
			}
			pApp->byCJDIRPtr	= (uint8)(pApp->byCJDINum+1);
		}
		return FALSE;
	}
	else if(pApp->byFrameFlag & BIT1)
	{//收到否认
		if(pFramePara->dwMainOad == 0)
		{
			//确定否认的包
			for(byI=0;byI<pApp->byNum;byI++)
			{
				if(pApp->CJInfo[byI].byRxValid)
					continue;
				if(pApp->CJInfo[byI].byreTryDINo < pApp->CJInfo[byI].byreTryDINum)
				{//需要重发
					for(;(pApp->CJInfo[byI].byreTryDINo<pApp->CJInfo[byI].byreTryDINum)&&(byTxFrame<pFramePara->byMaxFrame);pApp->CJInfo[byI].byreTryDINo++)
					{
						byTxFrame++;
						dwOffset	+= Tx_M645_07_Read(pFramePara->bAddPrefix,pApp->CJInfo[byI].reTryDI[pApp->CJInfo[byI].byreTryDINo],NULL,0,pSa->addr,&pBuf[dwOffset]);
					}
				}
			}
			if(byI >= pApp->byNum)
				pApp->byFrameFlag &= ~BIT1;
		}	
		else if(pFramePara->dwMainOad == 0xDF620301)
		{//事件采集
			pApp->byFrameFlag &= ~BIT1;
			switch(pFramePara->eventRoad.oadMain.value)
			{
			case 0x30110200: dwDI	= 0x03110001;	break;//掉电事件
			case 0x302C0200: dwDI	= 0x03370001;	break;//电源事件
			case 0x301B0200: dwDI	= 0x03300D01;	break;//开盖事件
			case 0x302A0200: dwDI	= 0x03350001;	break;//恒定磁场事件
			case 0x301C0200: dwDI	= 0x03300E01;	break;//开端钮事件
			case 0x300F0200: dwDI	= 0x1400FF01;	break;//电压逆相序
			case 0x302B0200: dwDI	= 0x03360001;	break; //负荷开关误动作
			case 0x30120200: dwDI	= 0x03300001;   break;//编程
			case 0x30130200: dwDI	= 0x03300101;	break;//恒定磁场事件
			case 0x30140200: dwDI	= 0x03300201;   break;//需量清零
			case 0x30150200: dwDI	= 0x03300301;   break;//事件清零
			case 0x30160200: dwDI	= 0x03300401;   break;//校时事件
			case 0x30010700: dwDI	= 0x1101FF01;   break;//欠压事件
			case 0x30010800: dwDI	= 0x1102FF01;   break;//欠压事件
			case 0x30010900: dwDI	= 0x1103FF01;   break;//欠压事件
			case 0x30030700: dwDI	= 0x1301FF01;   break;//断相事件
			case 0x30030800: dwDI	= 0x1302FF01;   break;//断相事件
			case 0x30030900: dwDI	= 0x1303FF01;   break;//断相事件
			case 0x30050700: dwDI	= 0x1901FF01;   break;//过流事件 A相
			case 0x30050800: dwDI	= 0x1902FF01;   break;//过流事件 B相
			case 0x30050900: dwDI	= 0x1903FF01;   break;//过流事件 C相				
			case 0x30170200: dwDI	= 0x03300501;	break;//时段表编程事件
			case 0x30180200: dwDI	= 0x03300601;	break;//时区表编程事件
			case 0x30190200: dwDI	= 0x03300701;	break;//周休日编程总次数
			case 0x301A0200: dwDI	= 0x03300C01;	break;//结算日编程事件
			case 0x301D0200: dwDI   = 0x1600FF01;	break;//电压不平衡总次数
			case 0x301E0200: dwDI   = 0x1700FF01;	break;//电流不平衡总次数
			case 0x301F0200: dwDI	= 0x1D00FF01;	break;//电能表跳闸记录
			case 0x30200200: dwDI	= 0x1E00FF01;	break;//电能表合闸记录
			case 0x30000700: dwDI	= 0x1001FF01;	break; //A失压事件
			case 0x30020700: dwDI	= 0x1201FF01;	break; //A过压事件
			case 0x30040700: dwDI	= 0x1801FF01;	break; //A失流事件
			case 0x30060700: dwDI	= 0x1A01FF01;	break; //A断流事件
			case 0x30070700: dwDI	= 0x1B01FF01;	break; //A 功率反向
			case 0x30080700: dwDI	= 0x1C01FF01;	break; //A 过载
			case 0x30000800: dwDI	= 0x1002FF01;	break; //B失压事件
			case 0x30020800: dwDI	= 0x1202FF01;	break; //B过压事件
			case 0x30040800: dwDI	= 0x1802FF01;	break; //B失流事件
			case 0x30060800: dwDI	= 0x1A02FF01;	break; //B断流事件
			case 0x30070800: dwDI	= 0x1B02FF01;	break; //B 功率反向
			case 0x30080800: dwDI	= 0x1C02FF01;	break; //B 过载
			case 0x30000900: dwDI	= 0x1003FF01;	break; //C失压事件
			case 0x30020900: dwDI	= 0x1203FF01;	break; //C过压事件
			case 0x30040900: dwDI	= 0x1803FF01;	break; //C失流事件
			case 0x30060900: dwDI	= 0x1A03FF01;	break; //C断流事件
			case 0x30070900: dwDI	= 0x1B03FF01;	break; //C 功率反向
			case 0x30080900: dwDI	= 0x1C03FF01;	break; //C 过载
			case 0x300C0200: dwDI	= 0x1F00FF01;	break; //总功率因数超下限事件
			case 0x300D0200: dwDI	= 0x03050001;	break; //全失压  总累计时间
			case 0x300E0200: dwDI	= 0x03060001;	break; //辅助电源失电总次数 总累计时间
			default:	return FALSE;
			}
			*pwFrameLen	= Tx_M645_07_Read(pFramePara->bAddPrefix,dwDI,NULL,0,pSa->addr,pBuf);
			return TRUE;
		}		
		if(dwOffset)
		{
			*fNext	= (uint32)mdlt645_TxNext;
			*pwFrameLen	= (uint16)dwOffset;
			return TRUE;
		}
	}
	if((pFramePara->dwMainOad == 0x50020200)||(pFramePara->dwMainOad == 0x50030200))
	{
		if(pApp->dwCurvCjStep == 0)
		{//块抄						
			if((pApp->dwCurvBlockValid != 0x55AAaa55) && pApp->curvNoData)
			{//块抄回否认进入曲线抄读
				pApp->dwCurvCjStep++;//召唤曲线模式				
				for(byI=0;byI<pFramePara->realTxOadNum;byI++)
				{
					if(_IsSelectCURVOad(pFramePara->txOads[byI],&dwDI))
					{//单相表采用分块召						
						if(dwDI != 0xFFFFFFFF)
						{			
							pApp->oldTxDI = 0x06100100;	
							Sec2Time(pFramePara->dwDataSaveTime,&tTime);
							Buf[0] = 1;
							Buf[1] = Bin2Bcd(tTime.Min);
							Buf[2] = Bin2Bcd(tTime.Hour);
							Buf[3] = Bin2Bcd(tTime.Day);
							Buf[4] = Bin2Bcd(tTime.Mon);
							Buf[5] = Bin2Bcd((uint8)(tTime.wYear-2000));
							dwOffset	+= Tx_M645_07_Read(pFramePara->bAddPrefix,dwDI,Buf,6,pSa->addr,&pBuf[dwOffset]);														
							continue;
						}
					}			
				}
				if(dwOffset)
				{					
					*fNext	= (uint32)mdlt645_TxNext;				
					*pwFrameLen	= (uint16)dwOffset;
					return TRUE;
				}
			}				
		}
		else if(pApp->dwCurvCjStep == 1)
		{//MODE_CURV 模式						
			if((pApp->noCurvDataCount)
				&&(pApp->haveCurvDataCount == 0))
			{//判断有否认无数据接收则认为无曲线
				if(TSA2MPSeqNo(pSa,0,&wMPNo))
				{
					if(pFramePara->byExtFunc&BIT2)
					{
						SetMeter_645CurvCjMode(wMPNo,MODE_REAL);
						pFramePara->byReal_Frz	= 1;
					}
					else
						return FALSE;
				}
				pApp->dwCurvCjStep++;//进入实时转曲线模式
				pApp->byNum	= 0;
				for(byI=0;byI<pFramePara->realTxOadNum;byI++)
				{
					if(byI>=ArraySize(pFramePara->txOads) || byI>=ArraySize(pApp->CJInfo))
						break;
					if(real_Oad2DI(pFramePara->txOads[byI],pApp->CJInfo[pApp->byNum].DI,&byNum))
					{
						if((byNum > 1)||(byNum == 0))
							continue;							
						pApp->CJInfo[pApp->byNum].oadd	= pFramePara->txOads[byI];
						dwOffset	+= Tx_M645_07_Read(pFramePara->bAddPrefix,pApp->CJInfo[pApp->byNum].DI[0],NULL,0,pSa->addr,&pBuf[dwOffset]);						
						pApp->CJInfo[pApp->byNum].byDINum = byNum;
					}
					else//该OAD没有对应的DI
					{
						pApp->CJInfo[pApp->byNum].oadd	= 0xFFFFFFFF;
					}
					pApp->byNum++;
				}
			}
			if(dwOffset)
			{
				*pwFrameLen	= (uint16)dwOffset;
				return TRUE;
			}
		}					
	}
	if(pApp->byFrameFlag & BIT0)
	{//发送上一包没有发送结束的帧
		for(byJ=pApp->byStepy;(byJ<pApp->CJInfo[pApp->byStepx].byDINum)&&(byTxFrame<pFramePara->byMaxFrame);byJ++)
		{
			byTxFrame++;
			dwOffset	+= Tx_M645_07_Read(pFramePara->bAddPrefix,pApp->CJInfo[pApp->byStepx].DI[byJ],NULL,0,pSa->addr,&pBuf[dwOffset]);
		}
		pApp->byStepy= byJ;
		if(byJ>=pApp->CJInfo[pApp->byStepx].byDINum)
		{
			pApp->byFrameFlag &= ~BIT0;
		}
		else
		{
			pApp->byStepy	= byJ;
			*fNext	= (uint32)mdlt645_TxNext;
		}
	}
	*pwFrameLen	= (uint16)dwOffset;
	return (byTxFrame != 0);
}

static BOOL _IsSelectCURVOad(uint32 dwOad,uint32 *pdwDI)
{
	if((dwOad&0xFFFFFF00) == 0x20000200)
	{
		TDataSPCjPara *pDataSPCjPara=pGetDataSPCjPara();
		if(NULL != pDataSPCjPara)
		{
			if(HIWORD(pDataSPCjPara->singleCURVDI) == 0x0610)
			{
				*pdwDI	=  pDataSPCjPara->singleCURVDI;
				return TRUE;
			}				
		}	
	}
	switch(dwOad/*&0xFFFFFF00*/)
	{
	case 0x20000201:	*pdwDI	 = 0x06100101; return TRUE;
	case 0x20010201:	*pdwDI	 = 0x06100201; return TRUE;//电流
	case 0x20040201:	*pdwDI	 = 0x06100300; return TRUE;//有功
	case 0x200A0201:	*pdwDI	 = 0x06100500; return TRUE;//功率因素	
	case 0x20050201:	*pdwDI	 = 0x06100400; return TRUE;//无功功率 无功单相表没有	
#if(JZQ_2022 && (!(defined _USE_SERIALMANAGER)))	//专变抄FF
	case 0x20000200:	*pdwDI	 = 0x061001FF; return TRUE;
	case 0x20010200:	*pdwDI	 = 0x061002FF; return TRUE;//电流
	case 0x20040200:	*pdwDI	 = 0x061003FF; return TRUE;//有功
	case 0x200A0200:	*pdwDI	 = 0x061005FF; return TRUE;//功率因素
	case 0x20050200:	*pdwDI	 = 0x061004FF; return TRUE;//无功功率 无功单相表没有
#else
	case 0x20000200:	*pdwDI	 = 0x06100101; return TRUE;
	case 0x20010200:	*pdwDI	 = 0x06100201; return TRUE;//电流
	case 0x20040200:	*pdwDI	 = 0x06100300; return TRUE;//有功
	case 0x200A0200:	*pdwDI	 = 0x06100500; return TRUE;//功率因素
	case 0x20050200:	*pdwDI	 = 0x06100400; return TRUE;//无功功率 无功单相表没有
#endif					
	case 0x00100201:
	case 0x00100200:	*pdwDI	 = 0x06100601; return TRUE;//正有
	case 0x00200201:
	case 0x00200200:	*pdwDI	 = 0x06100602; return TRUE;//反有
	case 0x00300201:
	case 0x00300200:	*pdwDI	 = 0x06100603; return TRUE;//组合1
	case 0x00400201:
	case 0x00400200:	*pdwDI	 = 0x06100604; return TRUE;//组合2

	case 0x00500201:
	case 0x00500200:	*pdwDI	 = 0x06100701; return TRUE;//一
	case 0x00600201:
	case 0x00600200:	*pdwDI	 = 0x06100702; return TRUE;//二
	case 0x00700201:
	case 0x00700200:	*pdwDI	 = 0x06100703; return TRUE;//三
	case 0x00800201:
	case 0x00800200:	*pdwDI	 = 0x06100704; return TRUE;//四

	case 0x20010400:
	case 0x20010600:	*pdwDI	 = 0x02800001; return TRUE;//零线电流
	}
	return FALSE;
}

static void _InversionBuf(uint32 BufLen, BYTE *pBuf)
{//对缓冲中数据倒位
uint32 i, j;
BYTE b;

	j = BufLen / 2;
	for(i=0; i<j; i++)
	{
		b = pBuf[i];
		pBuf[i] = pBuf[BufLen-i-1];
		pBuf[BufLen-i-1] = b;
	}
}

static BOOL mdlt645_TxMonitor(HPARA pPara,TSA *pSa,uint8 *pBuf,uint16 *pwFrameLen,uint32 *fNext)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMDLT645 *pApp=(TMDLT645 *)pFramePara->App;
uint32 dwOffset=0,dwDI;
uint8 byI,byJ,byNum,byTxFrame=0;
uint8 Buf[20],byCJNum;
TTime tTime;
TMeterEvtInfo *pEvtInfo;
uint16 wMPNo;

	*fNext	= 0;
	if(pFramePara->dwMainOad == 0xDF620302)
	{//突发事件采集!!!不要使用pAPP（中断的以前的采集规约不一定是645_07）
		if(!TSA2MPSeqNo(pSa,0,&wMPNo))
			return FALSE;
		if(pFramePara->wReqType == 0)
		{
			pEvtInfo= pGetEvtInfo(wMPNo);
			byNum	= GetMeterEventTypeNum();
			if(pFramePara->byStep == 0)
			{
				if(pEvtInfo->ValidFlag[3] & BIT3)
				{
				/*	pEvtInfo->ValidFlag[3] &= ~BIT3;
					dwDI	= 0x04401602;
					*pwFrameLen= Tx_M645_07_Read(pFramePara->bAddPrefix,dwDI,NULL,0,pSa->addr,&pBuf[0]);
					pFramePara->byStep	= byNum;
					return TRUE;*/
				}
			}
			else if(pFramePara->byStep == 0x80)
			{//召读状态字
				*pwFrameLen= Tx_M645_07_Read(pFramePara->bAddPrefix,0x04001501,NULL,0,pSa->addr,pBuf);
				pFramePara->byStep++;
				return TRUE;
			}
			for(;pFramePara->byStep<byNum;pFramePara->byStep++)
			{
				if(pEvtInfo->EventIncNum[pFramePara->byStep])
				{
					if(GetUpMeterEventDI(wMPNo,pFramePara->byStep, &byCJNum, (uint8*)&pApp->DILst[0]))
					{
						pApp->byCJDINum	= byCJNum;
						pApp->byCJDIRPtr= 1;
						pApp->byRxWptr	= 0;
						pApp->byRxDINum	= 0;
						*pwFrameLen= Tx_M645_07_Read(pFramePara->bAddPrefix,pApp->DILst[0],NULL,0,pSa->addr,pBuf);
						if(byCJNum > 1)
							*fNext	= (uint32)mdlt645_TxNext;
						pFramePara->byStep++;
						return TRUE;
					}
				}
			}
		}
		else if(pFramePara->wReqType == 1)
		{//单点校时的读时间
			if(pFramePara->byStep == 0)
			{
				memset(&pApp->meterTime,0xFF,sizeof(TTime));
				dwOffset	+= Tx_M645_07_Read(pFramePara->bAddPrefix,0x04000101,NULL,0,pSa->addr,&pBuf[dwOffset]);
				dwOffset	+= Tx_M645_07_Read(pFramePara->bAddPrefix,0x04000102,NULL,0,pSa->addr,&pBuf[dwOffset]);
				*pwFrameLen = (uint16)dwOffset;
				pFramePara->byStep++;
				return TRUE;
			}
		}
		return FALSE;
	}
	if(pFramePara->dwMainOad == 0xDF620305)
	{//转加密
		if(pFramePara->byStep == 0)
		{//1. 表号
			OOP_ENCRYPTRES_T cfgResult={0};
			if( DB_Read_Normal(pFramePara->planID,0x60200200,&cfgResult,sizeof(OOP_ENCRYPTRES_T)) )
			{
				//if( TSA2MPSeqNo(&sa,0,&wMPNo) )
				{
					memcpy(cfgResult.ms.addr[cfgResult.ms.nNum++].nValue,pSa->addr,6);
					if(cfgResult.ms.nNum<=cfgResult.nMetTotal)
						DB_Write_Normal(pFramePara->planID,0x60200200,&cfgResult,sizeof(OOP_ENCRYPTRES_T));
				}
			}
			dwOffset	+= Tx_M645_07_Read(pFramePara->bAddPrefix,0x04000402,NULL,0,pSa->addr,&pBuf[dwOffset]);
			*pwFrameLen = (uint16)dwOffset;
			pFramePara->byStep++;
			return TRUE;
		}
		else if(pFramePara->byStep == 1)
		{//2. 安全认证
			uint8 aSendArray[256],rnd[8]={0},tmpNum = 0;
			//pApp->tMeterPara.secMeterData.nNum = Meter_EnSec_Data(pFramePara->encryptData.apdu.value,pFramePara->encryptData.apdu.nNum,pApp->tMeterPara.secMeterData);
					//TraceHex("apdu:",pMaster->framePara.encryptData.apdu.value,pMaster->framePara.encryptData.apdu.nNum);
			pApp->tMeterPara.secMeterKey.nNum = Meter_EnSec_Data(pFramePara->secKey.value,
						pFramePara->secKey.nNum,pApp->tMeterPara.secMeterKey.value);
			tmpNum = min(32,pApp->tMeterPara.secMeterKey.nNum);
			TESAM_GetRandom(rnd,8);
			tmpNum = (uint8)TESAM_645Auth(pApp->tMeterPara.meterNo,rnd,pApp->tMeterPara.secMeterKey.value,tmpNum,aSendArray);
			_InversionBuf(tmpNum,&aSendArray[0]);
			memcpy(&aSendArray[tmpNum],rnd,8); //随机数1
			_InversionBuf(8,&aSendArray[tmpNum]);
			memcpy(&aSendArray[tmpNum+8],pApp->tMeterPara.meterNo,8);
			_InversionBuf(8,&aSendArray[tmpNum+8]);
			dwOffset	+= Tx_M645_07_Write(pFramePara->bAddPrefix,3,0x070000FF,aSendArray,(uint8)(tmpNum+16),pSa->addr,&pBuf[dwOffset]);
			*pwFrameLen = (uint16)dwOffset;
			pFramePara->byStep++;
			return TRUE;
		}
		else if(pFramePara->byStep == 2)
		{//3. 转加密
			uint8 aSendArray[32],byNum=0,len=0;
			GetTime(&tTime);
			Buf[len++] = tTime.wYear%256;
			Buf[len++] = tTime.Mon;
			Buf[len++] = tTime.Day;
			Buf[len++] = GetWeek(&tTime);
			Buf[len++] = tTime.Hour;
			Buf[len++] = tTime.Min;
			Buf[len++] = tTime.Sec;
			pApp->tMeterPara.secMeterData.nNum = Meter_EnSec_Data(pFramePara->encryptData.apdu.value,pFramePara->encryptData.apdu.nNum,pApp->tMeterPara.secMeterData.value);
			byNum = (uint8)TESAM_645EnSecTime(Buf,&pApp->tMeterPara.secMeterData,pApp->tMeterPara.secMeterKey.value,&pApp->tMeterPara.rand2[8],aSendArray);
			dwOffset	+= Tx_M645_07_Write(pFramePara->bAddPrefix,0x14,0x0400010C,aSendArray,byNum,pSa->addr,&pBuf[dwOffset]);
			*pwFrameLen = (uint16)dwOffset;
			pFramePara->byStep++;
			return TRUE;
		}
		pFramePara->byStep = 0;
		return FALSE;
	}
	pApp->byFrameFlag	= 0;
	pApp->oldTxDI		= 0;
	pApp->noCurvDataCount	= 0;
	pApp->haveCurvDataCount	= 0;	
	if(pFramePara->byMaxFrame == 0)
		pFramePara->byMaxFrame	= 1;
	else if(pFramePara->byMaxFrame >= 8)
		pFramePara->byMaxFrame = 8;
	pFramePara->realTxOadNum	= 0;
	memset(pApp->CJInfo,0,sizeof(pApp->CJInfo));
	pApp->byNum	= 0;
	if(pFramePara->dwMainOad == 0xDF620301)
	{//事件抄读(分2部分1)先读个数,个数有变化置标识byFrameFlag,在mdlt645_TxNext召唤实际数据)
		switch(pFramePara->eventRoad.oadMain.value)
		{
		case 0x30110200: dwDI	= 0x03110000;	break;//掉电事件
		case 0x302C0200: dwDI	= 0x03370000;	break;//电源事件
		case 0x301B0200: dwDI	= 0x03300D00;	break;//开盖事件
		case 0x301C0200: dwDI	= 0x03300E00;	break;//开端钮事件
		case 0x300F0200: dwDI	= 0x14000001;	break;//电压逆相序
		case 0x302B0200: dwDI	= 0x03360000;	break; //负荷开关误动作
		case 0x302A0200: dwDI	= 0x03350000;	break;//恒定磁场事件
		case 0x30120200: dwDI	= 0x03300000;   break;//编程
		case 0x30130200: dwDI	= 0x03300100;	break;//恒定磁场事件
		case 0x30140200: dwDI	= 0x03300200;   break;//需量清零
		case 0x30150200: dwDI	= 0x03300300;   break;//事件清零
		case 0x30160200: dwDI	= 0x03300400;   break;//校时事件
		case 0x30170200: dwDI	= 0x03300500;	break;//时段表编程事件
		case 0x30180200: dwDI	= 0x03300600;	break;//时区表编程事件
		case 0x30190200: dwDI	= 0x03300700;	break;//周休日编程总次数
		case 0x301A0200: dwDI	= 0x03300C00;	break;//结算日编程事件总次数
		case 0x301D0200: dwDI   = 0x16000001;	break;//电压不平衡总次数
		case 0x301E0200: dwDI   = 0x17000001;	break;//电流不平衡总次数
		case 0x301F0200: dwDI	= 0x1D000001;	break;//电能表跳闸事件
		case 0x30200200: dwDI	= 0x1E000001;	break;//电能表合闸事件
		case 0x30000700: dwDI	= 0x10010001;	break; //A失压事件
		case 0x30020700: dwDI	= 0x12010001;	break; //A过压事件
		case 0x30040700: dwDI	= 0x18010001;	break; //A失流事件
		case 0x30060700: dwDI	= 0x1A010001;	break; //A断流事件
		case 0x30070700: dwDI	= 0x1B010001;	break; //A 功率反向
		case 0x30080700: dwDI	= 0x1C010001;	break; //A 过载
		case 0x30000800: dwDI	= 0x10020001;	break; //B失压事件
		case 0x30020800: dwDI	= 0x12020001;	break; //B过压事件
		case 0x30040800: dwDI	= 0x18020001;	break; //B失流事件
		case 0x30060800: dwDI	= 0x1A020001;	break; //B断流事件
		case 0x30070800: dwDI	= 0x1B020001;	break; //B 功率反向
		case 0x30080800: dwDI	= 0x1C020001;	break; //B 过载
		case 0x30000900: dwDI	= 0x10030001;	break; //C失压事件
		case 0x30020900: dwDI	= 0x12030001;	break; //C过压事件
		case 0x30040900: dwDI	= 0x18030001;	break; //C失流事件
		case 0x30060900: dwDI	= 0x1A030001;	break; //C断流事件
		case 0x30070900: dwDI	= 0x1B030001;	break; //C 功率反向
		case 0x30080900: dwDI	= 0x1C030001;	break; //C 过载
		case 0x300C0200: dwDI	= 0x1F000001;	break; //总功率因数超下限事件
		case 0x300D0200: dwDI	= 0x03050000;	break; //全失压  总累计时间
		case 0x300E0200: dwDI	= 0x03060000;	break; //辅助电源失电总次数 总累计时间
		case 0x30010700: dwDI	= 0x11010001;   break; //欠压事件
		case 0x30010800: dwDI	= 0x11020001;   break; //欠压事件
		case 0x30010900: dwDI	= 0x11030001;   break;//欠压事件
		case 0x30030700: dwDI	= 0x13010001;   break; //断相事件
		case 0x30030800: dwDI	= 0x13020001;   break; //断相事件
		case 0x30030900: dwDI	= 0x13030001;   break; //断相事件
		case 0x30050700: dwDI	= 0x19010001;   break;//过流事件 A相
		case 0x30050800: dwDI	= 0x19020001;   break;//过流事件 B相
		case 0x30050900: dwDI	= 0x19030001;   break;//过流事件 C相			
		default:	return FALSE;
		}
		*pwFrameLen= Tx_M645_07_Read(pFramePara->bAddPrefix,dwDI,NULL,0,pSa->addr,pBuf);
		pFramePara->realTxOadNum	= 1;
		*fNext	= (uint32)mdlt645_TxNext;
		return TRUE;
	}
	/*if((pFramePara->dwMainOad == 0x50020200)
		||(pFramePara->dwMainOad == 0x50030200))
	{//判断该表数据是否来源于实时数据冻结,改为由上层控制,否则不好处理补抄
		if(TSA2MPSeqNo(pSa,0,&wMPNo))
		{
			if(GetMeter_645CurvCjMode(wMPNo) == MODE_REAL)
			{
				pFramePara->byReal_Frz	= 1;				
			}			
		}
	}*/		
	for(byI=0;byI<pFramePara->oadNum;byI++)
	{
		if((pFramePara->dwMainOad == 0)||pFramePara->byReal_Frz)
		{//实时数据或者由实时转冻结
			if((pFramePara->dwMainOad == 0x50020200)&&pFramePara->byReal_Frz)
			{//电能抄表内,遥测实时转存的情形
				if((pApp->dwCurvBlockValid == 0x55AAaa55) && (pFramePara->txOads[byI] != 0x20010400) && (pFramePara->txOads[byI] != 0x20010600))
				{//在块接收时赋值	//上次已经处理好了
					pFramePara->realTxOadNum++;
					pApp->CJInfo[pApp->byNum].oadd	= 0xFFFFFFFF;
					pApp->byNum++;
					continue;
				}
			}
			if((pFramePara->dwMainOad==0x50020200)&&pFramePara->byReal_Frz)
			{//1次抄读多个时间点曲线时,刷新存储时间
				if(pFramePara->dwTMOffset!=pApp->byOldTMOffset)
				{
					pApp->byOldTMOffset = (uint8)pFramePara->dwTMOffset;
					pApp->byFreshFrzTime = 0;
				}
			}
			byNum=ArraySize(pApp->DI);
			if(real_Oad2DI(pFramePara->txOads[byI],pApp->CJInfo[pApp->byNum].DI,&byNum))
			{
				if(pFramePara->txOads[byI] == 0x40000200)	//时间分2次接收，可能不全
					memset(&pApp->meterTime,0xFF,sizeof(TTime));
				else if(pFramePara->txOads[byI] == 0x202C0200)	//钱包文件分2次接收
					memset(&pApp->meterWalletFile, 0xFF, sizeof(pApp->meterWalletFile));
				pApp->CJInfo[pApp->byNum].oadd	= pFramePara->txOads[byI];
				if(pFramePara->realTxOadNum)
				{
					if((byNum+byTxFrame) > pFramePara->byMaxFrame)
					{//缓冲不足
						break;
					}
				}
				//一、!!!!!!特殊表计处理
				if(byNum == 1)
				{//!!!!对现场出现的特殊表记（正反有不回，需要召唤分费率）
					pApp->CJInfo[pApp->byNum].byreTryDINum	= _GetDIRetryDI(pApp->CJInfo[pApp->byNum].DI[0],pApp->CJInfo[pApp->byNum].reTryDI);
				}
				for(byJ=0;(byJ<byNum)&&(byJ<pFramePara->byMaxFrame);byJ++)
				{
					if(byTxFrame >= pFramePara->byMaxFrame)
						break;
					byTxFrame++;
					dwOffset	+= Tx_M645_07_Read(pFramePara->bAddPrefix,pApp->CJInfo[pApp->byNum].DI[byJ],NULL,0,pSa->addr,&pBuf[dwOffset]);
				}
				pApp->CJInfo[pApp->byNum].byDINum = byNum;
				if(byJ<byNum)
				{
					pApp->byStepx= pApp->byNum;
					pApp->byStepy= byJ;
					*fNext	= (uint32)mdlt645_TxNext;
					//发送分帧
					pApp->byFrameFlag	|= BIT0;
					pApp->byNum++;
				}
				else if(pApp->CJInfo[pApp->byNum].byreTryDINum)
				{//异常情况下重读
					*fNext	= (uint32)mdlt645_TxNext;
				}
				pFramePara->realTxOadNum++;
				if(pApp->byFrameFlag & BIT0)
					break;
			}
			else//该OAD没有对应的DI
			{
				pFramePara->realTxOadNum++;
				pApp->CJInfo[pApp->byNum].oadd	= 0xFFFFFFFF;
			}
			pApp->byNum++;
		//	pApp->dwCurvFrzTime	= 0;
		}
		else if((pFramePara->dwMainOad == 0x50020200)||(pFramePara->dwMainOad == 0x50030200))
		{//分钟冻结、小时冻结			
			ModCurv_645 meterCurvCjMode=MODE_NONE;
			if(pFramePara->dwDataSaveTime != pApp->dwCurvFrzTime)
			{				
				if(byTxFrame)
					break;
				pApp->dwCurvFrzTime	= pFramePara->dwDataSaveTime;
				pApp->byFreshFrzTime= 0;
				pApp->dwCurvBlockValid	= 0;
				pApp->dwCurvCjStep	= 0;	
				if(TSA2MPSeqNo(pSa,0,&wMPNo))
				{
					meterCurvCjMode	= GetMeter_645CurvCjMode(wMPNo);
					if(meterCurvCjMode == MODE_CURV)
						pApp->dwCurvCjStep	= 1;						
					pApp->curvNoData	= 0;
				}
			}
			else if(pApp->dwCurvBlockValid == 0x55AAaa55)
			{//在块接收时赋值
				//上次已经处理好了
				pFramePara->realTxOadNum++;
				continue;
			}
			if(pApp->dwCurvCjStep == 0)
			{					
				meterCurvCjMode	= GetMeter_645CurvCjMode(wMPNo);				
				if(meterCurvCjMode == MODE_CURV_BLOCK)
				{//下次不再进来
					pFramePara->realTxOadNum	= pFramePara->oadNum;
				}	
				else if(_IsSelectCURVOad(pFramePara->txOads[byI],&dwDI))
				{//单相表采用分块召						
					if(dwDI != 0xFFFFFFFF)
					{
						if(byTxFrame < pFramePara->byMaxFrame)
						{								
							byTxFrame++;
							pFramePara->realTxOadNum++;									
							if(pFramePara->realTxOadNum < pFramePara->oadNum)
								continue;
						}
					}
					else
						pFramePara->realTxOadNum++;			
				}
				else
					pFramePara->realTxOadNum++;							
				if((byTxFrame >= pFramePara->byMaxFrame)					
					||(pFramePara->realTxOadNum	== pFramePara->oadNum))
				{
					Sec2Time(pFramePara->dwDataSaveTime,&tTime);
					Buf[0] = 1;
					Buf[1] = Bin2Bcd(tTime.Min);
					Buf[2] = Bin2Bcd(tTime.Hour);
					Buf[3] = Bin2Bcd(tTime.Day);
					Buf[4] = Bin2Bcd(tTime.Mon);
					Buf[5] = Bin2Bcd((uint8)(tTime.wYear-2000));	
					dwOffset	= Tx_M645_07_Read(pFramePara->bAddPrefix,0x06000001,Buf,6,pSa->addr,&pBuf[dwOffset]);//负荷记录数据块
					pApp->oldTxDI = 0x06000001;
					*pwFrameLen	= (uint16)dwOffset;
					if(meterCurvCjMode != MODE_CURV_BLOCK)
						*fNext	= (uint32)mdlt645_TxNext;					
					return TRUE;
				}
				continue;
			}
			else if(_IsSelectCURVOad(pFramePara->txOads[byI],&dwDI))
			{//MODE_CURV 模式 //单相表采用分块召						
				if(dwDI != 0xFFFFFFFF)
				{
					if(byTxFrame >= pFramePara->byMaxFrame)
						break;						
					pApp->oldTxDI = 0x06100100;	
					byTxFrame++;
					Sec2Time(pFramePara->dwDataSaveTime,&tTime);
					Buf[0] = 1;
					Buf[1] = Bin2Bcd(tTime.Min);
					Buf[2] = Bin2Bcd(tTime.Hour);
					Buf[3] = Bin2Bcd(tTime.Day);
					Buf[4] = Bin2Bcd(tTime.Mon);
					Buf[5] = Bin2Bcd((uint8)(tTime.wYear-2000));
					dwOffset	+= Tx_M645_07_Read(pFramePara->bAddPrefix,dwDI,Buf,6,pSa->addr,&pBuf[dwOffset]);
					pFramePara->realTxOadNum++;
					pApp->CJInfo[pApp->byNum++].oadd	= pFramePara->txOads[byI];
					continue;
				}
			}
			pFramePara->realTxOadNum++;			
		}
		else if(pFramePara->dwMainOad == 0x50040200)
		{//日冻结
			uint32 dwTemp;
			byNum=ArraySize(pApp->DI);
			GetTime(&tTime);
			dwTemp = Time2Sec(&tTime)/60;
			pApp->byLastDays = (uint8)((dwTemp/1440) - (pFramePara->dwDataReqTime/60/1440));//当前时间与请求时间的差,上x日
			if(pApp->byDayFrzTimeCj == 0)
			{	
				uint32 dwDIType=0x05060001;
#if(JZQ_2022)
				if(GetUserType() == MAR_JI_LIN)
					dwDIType = 0x05000001;	//吉林指定用（上一次）定时冻结时标
#endif
				pApp->byDayFrzTimeValid	= 0;
				dwOffset	= Tx_M645_07_Read(pFramePara->bAddPrefix,(dwDIType+pApp->byLastDays),NULL,0,pSa->addr,&pBuf[0]);
				*pwFrameLen	= (uint16)dwOffset;
				return TRUE;
			}
			else if(pApp->byDayFrzTimeValid)
			{
				if(pApp->byDayFrzTimeValid==1 &&_Day_Oad2DI(pFramePara->txOads[byI],pApp->CJInfo[pApp->byNum].DI,&byNum))
				{
					pApp->CJInfo[pApp->byNum].oadd	= pFramePara->txOads[byI];
					if(pFramePara->realTxOadNum)
					{
						if((byNum+byTxFrame) > pFramePara->byMaxFrame)
						{//缓冲不足
							break;
						}
					}
					for(byJ=0;(byJ<byNum)&&(byJ<pFramePara->byMaxFrame);byJ++)
					{
						if((pApp->byLastDays > 0) && _IsMonOffset(pApp->CJInfo[pApp->byNum].DI[byJ]))		//对于偏移值为偏移整个月的， 不补抄上*日的日冻结
							break;
						if(byTxFrame >= pFramePara->byMaxFrame)
							break;
						byTxFrame++;
						dwOffset	+= Tx_M645_07_Read(pFramePara->bAddPrefix,(pApp->CJInfo[pApp->byNum].DI[byJ]+pApp->byLastDays),NULL,0,pSa->addr,&pBuf[dwOffset]);
					}
					pApp->CJInfo[pApp->byNum].byDINum = byJ;
					pFramePara->realTxOadNum++;
				}
				else if(pApp->byDayFrzTimeValid==0xFF && (real_Oad2DI(pFramePara->txOads[byI],pApp->CJInfo[pApp->byNum].DI,&byNum)))
				{//立即采集实时转冻结
					pFramePara->byReal_Frz = 1;
					pApp->CJInfo[pApp->byNum].oadd	= pFramePara->txOads[byI];
					if(pFramePara->realTxOadNum)
					{
						if((byNum+byTxFrame) > pFramePara->byMaxFrame)
						{//缓冲不足
							break;
						}
					}
					for(byJ=0;(byJ<byNum)&&(byJ<pFramePara->byMaxFrame);byJ++)
					{
						if(byTxFrame >= pFramePara->byMaxFrame)
							break;
						byTxFrame++;
						dwOffset	+= Tx_M645_07_Read(pFramePara->bAddPrefix,pApp->CJInfo[pApp->byNum].DI[byJ],NULL,0,pSa->addr,&pBuf[dwOffset]);
					}
					pApp->CJInfo[pApp->byNum].byDINum = byJ;
					pFramePara->realTxOadNum++;
				}
				else//该OAD没有对应的DI
				{
					pFramePara->realTxOadNum++;
					pApp->CJInfo[pApp->byNum].oadd	= 0xFFFFFFFF;
				}
			}
			pApp->byNum++;
		//	pApp->dwCurvFrzTime	= 0;
		}
		else if(pFramePara->dwMainOad == 0x50050200)
		{
			byNum=ArraySize(pApp->DI);
			if(_Mon_Oad2DI(pFramePara->txOads[byI],pApp->CJInfo[pApp->byNum].DI,&byNum))
			{
				pApp->CJInfo[pApp->byNum].oadd	= pFramePara->txOads[byI];
				if(pFramePara->realTxOadNum)
				{
					if((byNum+byTxFrame) > pFramePara->byMaxFrame)
					{//缓冲不足
						break;
					}
				}
				for(byJ=0;(byJ<byNum)&&(byJ<pFramePara->byMaxFrame);byJ++)
				{
					if(byTxFrame >= pFramePara->byMaxFrame)
						break;
					byTxFrame++;
					dwOffset += Tx_M645_07_Read(pFramePara->bAddPrefix,pApp->CJInfo[pApp->byNum].DI[byJ],NULL,0,pSa->addr,&pBuf[dwOffset]);
				}
				pApp->CJInfo[pApp->byNum].byDINum = byJ;
				pFramePara->realTxOadNum++;
			}
			else//该OAD没有对应的DI
			{
				pFramePara->realTxOadNum++;
				pApp->CJInfo[pApp->byNum].oadd	= 0xFFFFFFFF;
			}
			pApp->byNum++;
		//	pApp->dwCurvFrzTime	= 0;
		}
		else if(pFramePara->dwMainOad == 0x50060200)
		{//月冻结
			uint32 dwDIType=0x05060001;
#if(JZQ_2022)
			if(GetUserType() == MAR_JI_LIN)
				dwDIType = 0x05000001;
#endif
			byNum=ArraySize(pApp->DI);
			if(pFramePara->byDataSource&BIT0)
			{
				if(pApp->byMonTimeCJ == 0)
				{				
					pApp->byMonTimeValid = 0;	
					GetTime(&tTime);
					pApp->byDaysNum = tTime.Day - 1;
					dwDIType += pApp->byDaysNum;
					dwOffset	= Tx_M645_07_Read(pFramePara->bAddPrefix,dwDIType,NULL,0,pSa->addr,&pBuf[0]);
					*pwFrameLen	= (uint16)dwOffset;
					return TRUE;
				}
				else if(pApp->byMonTimeValid)
				{
					if(_Day_Oad2DI(pFramePara->txOads[byI],pApp->CJInfo[pApp->byNum].DI,&byNum))
					{
						pApp->CJInfo[pApp->byNum].oadd	= pFramePara->txOads[byI];
						if(pFramePara->realTxOadNum)
						{
							if((byNum+byTxFrame) > pFramePara->byMaxFrame)
							{//缓冲不足
								break;
							}
						}
						for(byJ=0;(byJ<byNum)&&(byJ<pFramePara->byMaxFrame);byJ++)
						{
							uint8 byMonOffset = 0;
							if(byTxFrame >= pFramePara->byMaxFrame)
								break;
							byTxFrame++;
							//判断日DI转月DI是否需要加特定偏移
							if(_Day2MonFixedOffset(pApp->CJInfo[pApp->byNum].DI[byJ], &byMonOffset))
								dwDIType = pApp->CJInfo[pApp->byNum].DI[byJ] + byMonOffset;
							else
								dwDIType = pApp->CJInfo[pApp->byNum].DI[byJ] + pApp->byDaysNum;
							dwOffset	+= Tx_M645_07_Read(pFramePara->bAddPrefix,dwDIType,NULL,0,pSa->addr,&pBuf[dwOffset]);
						}
						pApp->CJInfo[pApp->byNum].byDINum = byJ;
						pFramePara->realTxOadNum++;
					}
					else//该OAD没有对应的DI
					{
						pFramePara->realTxOadNum++;
						pApp->CJInfo[pApp->byNum].oadd	= 0xFFFFFFFF;
					}
				}
				pApp->byNum++;
			//	pApp->dwCurvFrzTime	= 0;
			}
			else
			{
				if(_Mon_Oad2DI(pFramePara->txOads[byI],pApp->CJInfo[pApp->byNum].DI,&byNum))
				{
					pApp->CJInfo[pApp->byNum].oadd	= pFramePara->txOads[byI];
					if(pFramePara->realTxOadNum)
					{
						if((byNum+byTxFrame) > pFramePara->byMaxFrame)
						{//缓冲不足
							break;
						}
					}
					for(byJ=0;(byJ<byNum)&&(byJ<pFramePara->byMaxFrame);byJ++)
					{
						if(byTxFrame >= pFramePara->byMaxFrame)
							break;
						byTxFrame++;
						dwOffset += Tx_M645_07_Read(pFramePara->bAddPrefix,pApp->CJInfo[pApp->byNum].DI[byJ],NULL,0,pSa->addr,&pBuf[dwOffset]);
					}
					pApp->CJInfo[pApp->byNum].byDINum = byJ;
					pFramePara->realTxOadNum++;
				}
				else//该OAD没有对应的DI
				{
					pFramePara->realTxOadNum++;
					pApp->CJInfo[pApp->byNum].oadd	= 0xFFFFFFFF;
				}
				pApp->byNum++;
			//	pApp->dwCurvFrzTime	= 0;
			}
		}
	}
	*pwFrameLen	= (uint16)dwOffset;
	return (pFramePara->realTxOadNum != 0);
}

static void _Rx_Date(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint8 *pBuf,uint8 byLen)
{
TMDLT645 *p=(TMDLT645*)pPara->App;

	if(byLen==4)
	{
		p->meterTime.wYear = 2000+Bcd2Bin(pBuf[3]);
		p->meterTime.Mon   = Bcd2Bin(pBuf[2]);
		p->meterTime.Day   = Bcd2Bin(pBuf[1]);
	}
}

static void _Rx_Time(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint8 *pBuf,uint8 byLen)
{
TMDLT645 *p=(TMDLT645*)pPara->App;
DATETIME_S dtime;
uint8 data[32] = {0};
uint8 len = 0;
//.uint32 dwTimeSucSec,dwTimeSaveSecs;

	if(byLen == 3)
	{
		p->meterTime.Hour = Bcd2Bin(pBuf[2]);
		p->meterTime.Min  = Bcd2Bin(pBuf[1]);
		p->meterTime.Sec  = Bcd2Bin(pBuf[0]);
		p->meterTime.wMSec = 0;
		if(TimeIsValid(&p->meterTime))
		{
			TTime tNowTime;
			data[len++] = dt_datetime_s;
			dtime.year  = p->meterTime.wYear;
			dtime.month = p->meterTime.Mon;
			dtime.day   = p->meterTime.Day;
			dtime.hour  = p->meterTime.Hour;
			dtime.minute = p->meterTime.Min;
			dtime.second = p->meterTime.Sec;
			len	+= gdw698buf_DATETIME_S(&data[len],&dtime,TD21);
			GetTime(&tNowTime);
			//.dwTimeSucSec	= Time2Sec(&tNowTime);
			//.dwTimeSaveSecs	= dwTimeSucSec;
			BrostTimeCheck(wMPNo,Time2Sec(&p->meterTime));
			if(pPara->dwMainOad != 0xDF620302)
				gdw698_write_record(wMPNo, pPara->dwDataReqTime,pPara->dwTimeSuc,pPara->dwDataSaveTime,pPara->dwMainOad, oad, data, len);			
		}
		else if(((p->meterTime.Mon != 0xFF)&&(p->meterTime.Day != 0xFF)))
			Trace("meter time err[%02d-%02d-%02d %02d:%02d:%02d]!!!",p->meterTime.wYear%100,p->meterTime.Mon,p->meterTime.Day,p->meterTime.Hour,p->meterTime.Min,p->meterTime.Sec);
	}
	else
		Trace("frame length[%d]error!!!",byLen);
}

static void _Rx_DD(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint8 *pBuf,uint8 byLen)
{
uint8 byNo;//减数据标识
uint32 dwDD,len=0;
uint8 data[50] = {0};

	if( LLBYTE(oad)==0x00 )
	{
		data[len++] = dt_array;
		data[len++] = min((byLen/4),OOP_FULL_RATES);
	}
	else
	{
		data[len++] = dt_array;
		data[len++] = LLBYTE(oad);
		for (byNo=0;byNo<LLBYTE(oad)-1;byNo++)
			data[len++] = dt_null;
	}
	for(byNo=0;(byNo<(byLen/4))&&(byNo<OOP_FULL_RATES);byNo++)
	{
		//将BCD转化为二进制
		dwDD = MDW(pBuf[3],pBuf[2],pBuf[1],pBuf[0]);
		if((HIWORD(oad)==0x0000) ||  (HIWORD(oad) == 0x0030) || (HIWORD(oad)==0x0040))
		{
			if (pBuf[3]&BIT7)
				dwDD = MDW((uint8)(pBuf[3]&0x7F),pBuf[2],pBuf[1],pBuf[0]);
		}
		if(IsBCD(dwDD))
		{
			dwDD = DWBcd2Bin(dwDD);
			if((HIWORD(oad)==0x0000) ||  (HIWORD(oad) == 0x0030) || (HIWORD(oad)==0x0040))
			{
			    int32 ltmp = 0;
				data[len++] = dt_double_long;
				if (pBuf[3]&BIT7)
					ltmp	= (int32)(0-dwDD);
				else
					ltmp	= (int32)dwDD;
				len	+= gdw698Buf_double_long(&data[len],&ltmp,TD21);
			}
			else
			{
				data[len++] = dt_double_long_unsigned;
				len	+= gdw698Buf_double_long_unsigned(&data[len],&dwDD,TD21);
			}
		}
		else
			data[len++] = dt_null;
		//指向下一数据块
		pBuf += 4;
	}
	gdw698_write_record(wMPNo,pPara->dwDataReqTime,pPara->dwTimeSuc,pPara->dwDataSaveTime,pPara->dwMainOad, (oad&0xFFFFFF00), data, len);
}

static void _Rx_VCV(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint8 *pBuf,uint8 byLen)
{
uint16 wVCV;
uint8 byNo,len = 0;
uint8 data[30] = {0};

	len = 0;
	if( LLBYTE(oad)==0x00 )
	{
		data[len++] = dt_array;
		data[len++] = min((byLen/2),3);
	}
	else
	{
		data[len++] = dt_array;
		data[len++] = 1;
	}
	for(byNo=0;(byNo<(byLen/2))&&(byNo<3);byNo++)
	{//将BCD转化为二进制
		wVCV = MW(pBuf[1],pBuf[0]);
		if(IsBCD(wVCV))
		{
			data[len++] = dt_long_unsigned;
			wVCV = WBcd2Bin(wVCV);
			len	+= gdw698Buf_long_unsigned(&data[len],&wVCV,TD21);
		}
		else
			data[len++] = dt_null;
		pBuf += 2;
	}
	gdw698_write_record(wMPNo,pPara->dwDataReqTime,pPara->dwTimeSuc,pPara->dwDataSaveTime,pPara->dwMainOad, (oad&0xFFFFFF00), data, len);
}

static void _Rx_VCI(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint8 *pBuf,uint8 byLen)
{
uint32 dwVCI;
int32 dwValue = 0;
uint8 byNo,len = 0;
uint8 data[30] = {0};

	len = 0;
	if(oad != 0x20010400)
	{
		if( LLBYTE(oad)==0x00 )
		{
			data[len++] = dt_array;
			data[len++] = min((byLen/3),3);
		}
		else
		{
			data[len++] = dt_array;
			data[len++] = 1;
		}
	}
	for(byNo=0;(byNo<(byLen/3))&&(byNo<3);byNo++)
	{
		//将BCD转化为二进制
		dwVCI = MDW(0,(uint8)(pBuf[2]&0x7f),pBuf[1],pBuf[0]);
		if(IsBCD(dwVCI))
		{
			dwVCI = DWBcd2Bin(dwVCI);
			data[len++] = dt_double_long;
			if(pBuf[2]&0x80)
			{//取符号
				dwValue = (0-dwVCI);
			}
 			else
 				dwValue = dwVCI;
			
			//断路器规约（电流应乘100）			
			if((pPara->byUsrType>=71)&&(pPara->byUsrType<=73))//断路器电流应乘100
				dwValue *= 100;
			len	+= gdw698Buf_double_long(&data[len],(int32*)&dwValue,TD21);
		}
		else
			data[len++] = dt_null;
		//指向下一数据块
		pBuf += 3;
	}
	gdw698_write_record(wMPNo,pPara->dwDataReqTime,pPara->dwTimeSuc,pPara->dwDataSaveTime,pPara->dwMainOad, (oad&0xFFFFFF00), data, len);
}

static void _Rx_P07(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint8 *pBuf,uint8 byLen)
{
uint32 dwData;
int32 dwValue = 0;
uint8 byNo,len = 0;
uint8 data[30] = {0};

	len = 0;
	if( LLBYTE(oad)==0x00 )
	{
		data[len++] = dt_array;
		data[len++] = min((byLen/3),4);
	}
	else
	{
		data[len++] = dt_array;
		data[len++] = 1;
	}
	for(byNo=0;(byNo<(byLen/3))&&(byNo<4);byNo++)
	{
		//将BCD转化为二进制
		dwData		= MDW(0,(uint8)(pBuf[2]&0x7f),pBuf[1],pBuf[0]);
		if(IsBCD(dwData))
		{
			dwData		= DWBcd2Bin(dwData);
			data[len++] = dt_double_long;
			if(pBuf[2]&0x80)
			{//取符号
				dwValue = (0-dwData);
			}
 			else
 				dwValue = dwData;
			//断路器规约（功率应乘100）			
			if((pPara->byUsrType>=71)&&(pPara->byUsrType<=73))//断路器功率应乘100
				dwValue *= 100;
			len	+= gdw698Buf_double_long(&data[len],(int32*)&dwValue,TD21);
		}
		else
			data[len++] = dt_null;
		//指向下一数据块
		pBuf += 3;
	}
	gdw698_write_record(wMPNo,pPara->dwDataReqTime,pPara->dwTimeSuc,pPara->dwDataSaveTime,pPara->dwMainOad, (oad&0xFFFFFF00), data, len);
}

static void _Rx_PE07(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint8 *pBuf,uint8 byLen)
{
uint16 wData;
long dwValue = 0;
uint8 byNo,len = 0;
uint8 data[30] = {0};

	len = 0;
	if( LLBYTE(oad)==0x00 )
	{
		data[len++] = dt_array;
		data[len++] = min((byLen/2),4);
	}
	else
	{
		data[len++] = dt_array;
		data[len++] = 1;
	}
	for(byNo=0;(byNo<(byLen/2))&&(byNo<4);byNo++)
	{
		//将BCD转化为二进制
		wData = MW((uint8)(pBuf[1]&0x7f),pBuf[0]);
		if(IsBCD(wData))
		{
			wData		= WBcd2Bin(wData);
			data[len++] = dt_long;
			if(pBuf[1]&0x80)
			{//取符号
				dwValue = (0-wData);
			}
 			else
 				dwValue = wData;
			len	+= gdw698Buf_long(&data[len],(short*)&dwValue,TD21);
		}
		else
			data[len++] = dt_null;
		//指向下一数据块
		pBuf += 2;
	}
	gdw698_write_record(wMPNo,pPara->dwDataReqTime,pPara->dwTimeSuc,pPara->dwDataSaveTime,pPara->dwMainOad, (oad&0xFFFFFF00), data, len);
}

static void _Rx_XL07(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint8 *pBuf,uint8 byLen)
{
uint8 byNo;
uint32 len = 0,dwValue = 0;
uint8 data[100] = {0};
DATETIME_S dtime;
int32 ldata=0;

	if( LLBYTE(oad)==0x00 )
	{
		data[len++] = dt_array;
		data[len++] = min((byLen/8),OOP_FULL_RATES);
	}
	for(byNo=0;(byNo<(byLen/8))&&(byNo<OOP_FULL_RATES);byNo++)
	{
		data[len++] = dt_structure;
		data[len++] = 2;

		if((oad==0x10300200) || (oad==0x10400200))//只有无功有符号
		{
			if((pBuf[2]&0x80)==0x80)//1: 组合无功最大需量的最高位是符号位，0正1负。取值范围：0.0000～79.0000。
			{
				pBuf[2]&=0x7F;
				dwValue = DWBcd2Bin(MDW(0,pBuf[2],pBuf[1],pBuf[0]));
				ldata = (int32)(0-dwValue);
			}
			else
			{
				dwValue = DWBcd2Bin(MDW(0,pBuf[2],pBuf[1],pBuf[0]));
				ldata = (int32)(dwValue);
			}
			data[len++] = dt_double_long;
			len	+= gdw698Buf_double_long(&data[len],&ldata,TD21);
		}
		else
		{
			dwValue = DWBcd2Bin(MDW(0,pBuf[2],pBuf[1],pBuf[0]));
			data[len++] = dt_double_long_unsigned;
			len	+= gdw698Buf_double_long_unsigned(&data[len],&dwValue,TD21);
		}
		data[len++] = dt_datetime_s;
		dtime.year  = 2000+Bcd2Bin(pBuf[7]);
		dtime.month =  Bcd2Bin(pBuf[6]);
		dtime.day   =  Bcd2Bin(pBuf[5]);
		dtime.hour  =  Bcd2Bin(pBuf[4]);
		dtime.minute = Bcd2Bin(pBuf[3]);
		dtime.second = 0;
		len	+= gdw698buf_DATETIME_S(&data[len],&dtime,TD21);
		//指向下一数据块
		pBuf += 8;
	}
	gdw698_write_record(wMPNo,pPara->dwDataReqTime,pPara->dwTimeSuc,pPara->dwDataSaveTime,pPara->dwMainOad, oad, data, len);
}

static uint8 _invertBit(uint8 data)
{
	int i =0;
	char byTmp = 0, byVal= 0;
	for(i=0;i<8;i++)
	{
		byTmp = (data&(1<<i))?1:0;
		byVal |= (byTmp <<(7-i) );
	}
	return byVal;
}
static void _Rx_Status07(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint8 *pBuf,uint8 byLen)
{//M-ccoRouter/Broadcast/0003/0001
//03 06 00 47 44 4d 2d 63 63 6f 52 6f 75 74 65 72 00 42 72 6f 61 64 63 61 73 74 2f 30 30 30 33 2f 30 30 30 31 00 01 00 03 00 2E f2 09 02 01 02 01 1E 68 11 11 11 11 11 11 68 91 12 34 48 33 37 33 33 33 33 33 33 33 33 33 33 33 33 dd dd dd 16 01 00 03 03 00 00 00 00 00
uint8 len=0,byI;
uint8 data[60] = {0};

	data[len++] = dt_array;
	data[len++] = min(byLen/2,12);
 	for(byI=0;byI<min(byLen/2,12);byI++)
 	{
		data[len++] = dt_bit_string;
		data[len++] = 16;
		data[len++] = _invertBit(pBuf[0]);
		data[len++] = _invertBit(pBuf[1]);
 		pBuf += 2;
 	}
	if(byLen==0)
		data[len++] = dt_null;
	gdw698_write_record(wMPNo,pPara->dwDataReqTime,pPara->dwTimeSuc,pPara->dwDataSaveTime,pPara->dwMainOad, oad, data, len);
}

//钱包文件--剩余金额
static void _Rx_Remain_Amount(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint8 *pBuf,uint8 byLen)
{
TMDLT645 *p=(TMDLT645*)pPara->App;

	if(4 != byLen)
		return;

	p->meterWalletFile.dwRemainAmount = DWBcd2Bin(MDW(pBuf[3], pBuf[2], pBuf[1], pBuf[0]));
}

//钱包文件--购买次数
static void _Rx_Buy_Elec_Times(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint8 *pBuf,uint8 byLen)
{
TMDLT645 *p=(TMDLT645*)pPara->App;

	if(2 != byLen)
		return;

	p->meterWalletFile.dwBuyTimes = DWBcd2Bin(MDW(0, 0, pBuf[1], pBuf[0]));
	if(0xFFFFFFFF != p->meterWalletFile.dwRemainAmount)
	{
		uint8 data[16] = { 0 };
		uint16 wLen = 0;
		data[wLen++] = dt_structure;
		data[wLen++] = 2;
		data[wLen++] = dt_double_long_unsigned;
		wLen += gdw698Buf_double_long_unsigned(data + wLen, &(p->meterWalletFile.dwRemainAmount), TD21);
		data[wLen++] = dt_double_long_unsigned;
		wLen += gdw698Buf_double_long_unsigned(data + wLen, &(p->meterWalletFile.dwBuyTimes), TD21);
		gdw698_write_record(wMPNo,pPara->dwDataReqTime,pPara->dwTimeSuc,pPara->dwDataSaveTime,pPara->dwMainOad, (oad&0xFFFFFF00), 
								data, wLen);
	}
	else
	{
		Trace("Meter wallet file remaining amount error");
	}
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _RxMonitor_Real
//	函数功能 : 实时数据接收处理
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2021年7月5日
//	返 回 值 : void
//	参数说明 : HPARA pPara,
//				uint16 wMPNo,
//				uint8 *pBuf
///////////////////////////////////////////////////////////////
static void _RxMonitor_Real(HPARA pPara,uint16 wMPNo,uint8 *pBuf)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMDLT645 *pApp=(TMDLT645 *)pFramePara->App;
uint32 dwDI,dwOAD=0xFFFFFFFF;
uint8 byRLen,byErr,byI,byJ,byK;
TMDlt645Fm *pRxFm=(TMDlt645Fm *)pBuf;
uint8 *pRxData=(uint8 *)&pRxFm[1];
uint8 *pRead=&pRxData[4];
uint8 OldValue[60],Len;
TTime tTime;
DATETIME_S dt_time;

	pFramePara->rxValid	= 1;
	byRLen	= MDlt645_07_RxDeal(pBuf,&dwDI,&byErr);
	if(pFramePara->byReal_Frz && (pApp->byFreshFrzTime == 0))
	{//一轮接收只写一次
		uint32 dwTime;
		Len	 = 0;
		pApp->byFreshFrzTime = 1;
		if(pFramePara->dwMainOad == 0x50040200)
		{
			dwTime = abs(pFramePara->dwDataReqTime-pFramePara->dwDataSaveTime);
			if(dwTime==60)//上日23:59
				dwTime = pFramePara->dwDataSaveTime + 60;
			else if(dwTime==86400)//上日00:00
				dwTime = pFramePara->dwDataSaveTime + 86400;
			else
				dwTime = pFramePara->dwDataSaveTime;
		}
		else
			dwTime = pFramePara->dwDataSaveTime;
		Sec2Time(dwTime,&tTime);
		OldValue[Len++] = dt_datetime_s;
		dt_time.year  = tTime.wYear;
		dt_time.month = tTime.Mon;
		dt_time.day   = tTime.Day;
		dt_time.hour  = tTime.Hour;
		dt_time.minute = tTime.Min;
		dt_time.second = tTime.Sec;
		Len	+= gdw698buf_DATETIME_S(&OldValue[Len],&dt_time,TD21);
		gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad,0x20210200,OldValue,Len);
	}
	if(byErr == 0)
	{
		for(byI=0;byI<pApp->byNum;byI++)
		{
			if(pApp->CJInfo[byI].oadd == 0xFFFFFFFF)
				continue;
			if(pFramePara->txOads[byI] != pApp->CJInfo[byI].oadd)
			{//发送和接收的OAD对不起来
				Trace("645 DI[0x%08x]_[0x%08x]error!!!",pFramePara->txOads[byI],pApp->CJInfo[byI].oadd);
				continue;
			}
			for(byJ=0;byJ<pApp->CJInfo[byI].byDINum;byJ++)
			{//根据DI反推到OAD
				if(pApp->CJInfo[byI].DI[byJ] == dwDI)
				{
					pApp->CJInfo[byI].byRxValid++;
					dwOAD	= pFramePara->txOads[byI];
					break;
				}
				//对诸如正反有功电量存在读不成功换一个DI读的情形
				for(byK=0;byK<pApp->CJInfo[byI].byreTryDINum;byK++)
				{
					if(pApp->CJInfo[byI].reTryDI[byK] == dwDI)
					{
						pApp->CJInfo[byI].byRxValid++;
						dwOAD	= pFramePara->txOads[byI];
						break;
					}
				}
			}
		}
		if(dwOAD == 0xFFFFFFFF)
		{
			Trace("645 DI0x[%08x] mp_%d can't find oad!!!",dwDI,wMPNo);
			return;
		}
	}
	else
	{
		if(byErr != 1)
			Trace("645 recv length[%d]err DI[%x]!!!",pBuf[9],dwDI);
		else
		{//对正反有无功电能在回应异常的情况下，需要检验是否需要重读
			pApp->byFrameFlag |= BIT1;
		}
		return;
	}
	switch(dwDI)
	{
	case 0x04000101: _Rx_Date(pFramePara,wMPNo,dwOAD,pRead,byRLen);	return;//日期
	case 0x04000102: _Rx_Time(pFramePara,wMPNo,dwOAD,pRead,byRLen);	return;//时间
	case 0x0000ff00:
	case 0x0001ff00: //正向有功
	case 0x00010000:
	case 0x00010100:
	case 0x00010200:
	case 0x00010300:
	case 0x00010400:

	case 0x0002ff00:
	case 0x00020000:
	case 0x00020100:
	case 0x00020200:
	case 0x00020300:
	case 0x00020400:

	case 0x0003ff00:
	case 0x00030000:
	case 0x00030100:
	case 0x00030200:
	case 0x00030300:
	case 0x00030400:
		
	case 0x0004ff00:
	case 0x00040000:
	case 0x00040100:
	case 0x00040200:
	case 0x00040300:
	case 0x00040400:

	case 0x0005ff00:
	case 0x00050000:
	case 0x00050100:
	case 0x00050200:
	case 0x00050300:
	case 0x00050400:
	case 0x0006ff00:
	case 0x00060000:
	case 0x00060100:
	case 0x00060200:
	case 0x00060300:
	case 0x00060400:
	case 0x0007ff00:
	case 0x00070000:
	case 0x00070100:
	case 0x00070200:
	case 0x00070300:
	case 0x00070400:
	case 0x0008ff00:
	case 0x00080000:
	case 0x00080100:
	case 0x00080200:
	case 0x00080300:
	case 0x00080400:
	//分相计量数据
	case 0x00150000:
	case 0x00160000:
	case 0x00170000:
	case 0x00180000:
	case 0x00290000:
	case 0x002A0000:
	case 0x002B0000:
	case 0x002C0000:
	case 0x003D0000:
	case 0x003E0000:
	case 0x003F0000:
	case 0x00400000: _Rx_DD(pFramePara,wMPNo,dwOAD,pRead,byRLen);	return;
	case 0x0201ff00:
	case 0x02010100:
	case 0x02010200:
	case 0x02010300:
	case 0x0207FF00:
	case 0x02070100:
	case 0x02070200:
	case 0x02070300:_Rx_VCV(pFramePara,wMPNo,dwOAD,pRead,byRLen);	return;
	case 0x0202ff00:
	case 0x02020100:
	case 0x02020200:
	case 0x02020300:
	case 0x02800001: 
	case 0x02800004:
	case 0x02800005: _Rx_VCI(pFramePara,wMPNo,dwOAD,pRead,byRLen);	return;
	case 0x0203ff00: //有功
	case 0x02030000:
	case 0x02030100:
	case 0x02030200:
	case 0x02030300:
	case 0x0204ff00: //无功
	case 0x02040000:
	case 0x02040100:
	case 0x02040200:
	case 0x02040300:
	case 0x0205FF00: //视在
	case 0x02050000:
	case 0x02050100:
	case 0x02050200:
	case 0x02050300: _Rx_P07(pFramePara,wMPNo,dwOAD,pRead,byRLen);	return;
	case 0x0206ff00:
	case 0x02060000:
	case 0x02060100:
	case 0x02060200:
	case 0x02060300: _Rx_PE07(pFramePara,wMPNo,dwOAD,pRead,byRLen);	return;
	case 0x0101ff00:
	case 0x0102ff00:
	case 0x0103ff00:
	case 0x0104ff00: _Rx_XL07(pFramePara,wMPNo,dwOAD,pRead,byRLen);	return;//MSF_RRXL	*/
	case 0x040005ff: _Rx_Status07(pFramePara,wMPNo,dwOAD,pRead,byRLen); return;
	case 0x00900200: _Rx_Remain_Amount(pFramePara,wMPNo,dwOAD,pRead,byRLen); return;
	case 0x03330201: _Rx_Buy_Elec_Times(pFramePara,wMPNo,dwOAD,pRead,byRLen); return;
	case 0x03100100: case 0x03100200: case 0x03100300: //电压合格率
		Rx_MonVolRate(pFramePara,wMPNo,dwOAD,pRead,byRLen);
		return;
	default:
		Trace("%x_DLT645 [%04x] no deal!!!",pFramePara->dwMainOad,dwDI);
		break;
	}
}

static uint8 _SwitchToNextDataBlock(uint8 *pBuf)
{
uint8 byI;

	for(byI=0;byI<100;byI++)
	{
		if(pBuf[byI] == 0xAA)
		{
			break;
		}
	}
	return (uint8)(byI+1);
}

static BOOL _Rx_Curve(TMasterFramePara *pPara,uint16 wMPNo,uint8 *pInBuf,uint8 byLen)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
uint8 byI,byInd=0,byCheckSum=0,byCurvLen=pInBuf[16];
uint8 *pBuf=&pInBuf[14];
uint8 Data[50]={0},tmpData[512];
uint8 byTmp,len=0,byStep=0;
uint16 wTmp,wTmpLen;
TTime TCTime,svTime;
uint32 dwTmp;
uint32 suboad;
int32 nTmp;
DATETIME_S dtime;

	//1、基本信息判断
	if((byLen==0)&&(!(pFramePara->byExtFunc&BIT2)))
	{	
		if(GetUserType() == MAR_AN_HUI)
		{//安徽要求报空,所以需要写时间
			if(!gdw698_read_record(0,wMPNo,pFramePara->dwDataSaveTime,pFramePara->dwDataSaveTime,pFramePara->dwMainOad,0x20210200,tmpData,&wTmpLen))
			{
				Sec2Time(pFramePara->dwDataSaveTime,&svTime);
				len = 0;
				Data[len++] = dt_datetime_s;
				dtime.year  = svTime.wYear;
				dtime.month = svTime.Mon;
				dtime.day   = svTime.Day;
				dtime.hour  = svTime.Hour;
				dtime.minute = svTime.Min;
				dtime.second = 0;
				len	+= gdw698buf_DATETIME_S(&Data[len],&dtime,TD21);
				gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwDataReqTime-60,pFramePara->dwDataSaveTime,pFramePara->dwMainOad, 0x20210200, Data, len);
			}			
		}
		return TRUE;//表回的是91 04 34 33 33 39,原因是表没有请求时间的记录
	}
	if((byLen < 10) || (pBuf[0] != 0xA0)|| (pBuf[1] != 0xA0) || (byCurvLen > byLen))
	{
		TDataSPCjPara *pDataSPCjPara=pGetDataSPCjPara();
		if((pInBuf[8]==0x91) && (pInBuf[9]==0x3a) && (pInBuf[19]==0xA0) && (pInBuf[20]==0xA0))
		{//台体测试错误应答,真实表不这样回复			
			if(NULL != pDataSPCjPara)
				pDataSPCjPara->singleCURVDI = 0x061001FF;
		}
		if( (pInBuf[8]==0x91) && (pInBuf[9]==0x0a) && (pInBuf[19]==0x00))
		{//台体测试错误应答			
			if(NULL != pDataSPCjPara)
				pDataSPCjPara->singleCURVDI = 0x061001FF;
		}
		return FALSE;
	}	
	//2、计算校验
	for(byI=0;byI<(uint8)(byCurvLen+3);byI++)
	{
		byCheckSum	+= pBuf[byI];
	}
	if(byCheckSum != pBuf[byI])
		return FALSE;		
	pBuf	+= 3;
	while(byInd<byCurvLen)
	{
		byTmp	= _SwitchToNextDataBlock(&pBuf[0]);
		memset(Data,0,sizeof(Data));
		len = 0;
		switch(byStep)
		{
		case 0: //时间
			TCTime.wMSec = 0;
			TCTime.Sec	 = 0;
			TCTime.Min	 = Bcd2Bin(pBuf[0]);
			TCTime.Hour	 = Bcd2Bin(pBuf[1]);
			TCTime.Day	 = Bcd2Bin(pBuf[2]);
			TCTime.Mon	 = Bcd2Bin(pBuf[3]);
			TCTime.wYear = Bcd2Bin(pBuf[4])+2000;
			dwTmp = Time2Sec(&TCTime);			
			if(dwTmp != pFramePara->dwDataSaveTime)			
			{
				if(pFramePara->byExtFunc&BIT2)
					return FALSE;
				Sec2Time(pFramePara->dwDataSaveTime,&svTime);
				if((TCTime.Hour != svTime.Hour)||(TCTime.Min != svTime.Min)
					|| ((TCTime.Day != svTime.Day)&&(GetUserType() == MAR_AN_HUI)))//东方原电表曲线有问题,需兼容(安徽用户追查例外)
				{
					if(GetUserType() == MAR_AN_HUI)
					{
						len = 0;
						Data[len++] = dt_datetime_s;
						dtime.year  = svTime.wYear;
						dtime.month = svTime.Mon;
						dtime.day   = svTime.Day;
						dtime.hour  = svTime.Hour;
						dtime.minute = svTime.Min;
						dtime.second = 0;
						len	+= gdw698buf_DATETIME_S(&Data[len],&dtime,TD21);
						gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwDataReqTime-60,pFramePara->dwDataSaveTime,pFramePara->dwMainOad, 0x20210200, Data, len);
					}
					return TRUE;
				}
				//兼容自家电表时间异常(此时只有时和分是正常的)
				TCTime.wYear	= svTime.wYear;
				TCTime.Mon		= svTime.Mon;
				TCTime.Day		= svTime.Day;
			}
			Data[len++] = dt_datetime_s;
			dtime.year  = TCTime.wYear;
			dtime.month = TCTime.Mon;
			dtime.day   = TCTime.Day;
			dtime.hour  = TCTime.Hour;
			dtime.minute = TCTime.Min;
			dtime.second = 0;
			len	+= gdw698buf_DATETIME_S(&Data[len],&dtime,TD21);
			gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad, 0x20210200, Data, len);
			byStep	= 1;
		case 1: //电压、电流、频率
			len = 0;
			if(byTmp == 23)
			{
				Data[len++] = dt_array;
				Data[len++] = 3;
				//电压
				for( byI=0; byI<3; byI++ )
				{
					wTmp = MW(pBuf[byI*2+1+5],pBuf[byI*2+5]);
					if(IsBCD(wTmp))
					{
						Data[len++] = dt_long_unsigned;
						wTmp	= (WBcd2Bin(wTmp));
						len	+= gdw698Buf_long_unsigned(&Data[len],&wTmp,TD21);
					}
					else
					{
						Data[len++] = dt_null;
					}
				}
				//写电压
				gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad, 0x20000200, Data, len);
				//电流
				memset(Data,0,sizeof(Data));
				len = 0;
				Data[len++] = dt_array;
				Data[len++] = 3;
				for( byI=0; byI<3; byI++ )
				{
					dwTmp	= MDW(0,(uint8)(pBuf[6+3*byI+2+5]&0x7f),pBuf[6+3*byI+1+5],pBuf[6+3*byI+5]);
					if(IsBCD(dwTmp))
					{
						Data[len++] = dt_double_long;
						nTmp	= (int32)DWBcd2Bin(dwTmp);
						if(pBuf[6+3*byI+2+5] & 0x80)
						{
							nTmp = 0-nTmp;
						}
						len	+= gdw698Buf_double_long(&Data[len],(int32*)&nTmp,TD21);
					}
					else
						Data[len++] = dt_null;
				}
				gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad, 0x20010200, Data, len);
			}
			break;
		case 2: //有无功功率
			if(byTmp == 25)
			{
				Data[len++] = dt_array;
				Data[len++] = 4;
				suboad = 0x20040200;
				for( byI=0; byI<8; byI ++)
				{
					if( byI==4)
					{
						suboad = 0x20050200;
						memset(Data,0,sizeof(Data));
						len = 0;
						Data[len++] = dt_array;
						Data[len++] = 4;
					}
					dwTmp	= MDW(0,(uint8)(pBuf[byI*3+2]&0x7f),pBuf[byI*3+1],pBuf[byI*3]);
					if(IsBCD(dwTmp))
					{
						Data[len++] = dt_double_long;
						nTmp	= (int32)DWBcd2Bin(dwTmp);
						if((pBuf[3*byI+2]&0x80)==0x80)//取符号
						{
							nTmp = 0-nTmp;
						}
						len	+= gdw698Buf_double_long(&Data[len],(int32*)&nTmp,TD21);
					}
					else
						Data[len++] = dt_null;
					if((byI==3) || (byI==7))
						gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad, suboad, Data, len);
				}
			}
			break;
		case 3: //功率因素
			if(byTmp == 9)
			{
				Data[len++] = dt_array;
				Data[len++] = 4;
				for( byI=0; byI<4; byI ++)
				{
					wTmp	= MW((uint8)(pBuf[byI*2+1]&0x7f),pBuf[byI*2]);
					if(IsBCD(wTmp))
					{
						Data[len++] = dt_long;
						nTmp	= (short)WBcd2Bin(wTmp);
						if((pBuf[byI*2+1]&0x80)==0x80)//取符号
						{
							nTmp = 0-nTmp;
						}
						len	+= gdw698Buf_long(&Data[len],(short*)&nTmp,TD21);
					}
					else
						Data[len++] = dt_null;
				}
				gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad, 0x200A0200, Data, len);
			}
			break;
		case 4: //有无功总电能
			if(byTmp == 17)
			{
				for( byI=0; byI<4; byI++)
				{
					len = 0;
					Data[len++] = dt_array;
					Data[len++] = 1;
					suboad = 0x00100200 + (byI<<20);
					if( byI<2 )
						dwTmp = MDW((pBuf[byI*4+3]),pBuf[byI*4+2],pBuf[byI*4+1],pBuf[byI*4]);
					else
						dwTmp = MDW((pBuf[byI*4+3]&0x7F),pBuf[byI*4+2],pBuf[byI*4+1],pBuf[byI*4]);
					if(IsBCD(dwTmp))
					{
						dwTmp = DWBcd2Bin(dwTmp);
						if( byI<2 )
						{
							Data[len++] = dt_double_long_unsigned;
							len	+= gdw698Buf_double_long_unsigned(&Data[len],&dwTmp,TD21);
						}
						else
						{
							int32 ltemp;
							Data[len++] = dt_double_long;
							if(pBuf[byI*4+3]&BIT7)
								ltemp = (int32)(0-dwTmp);
							else
								ltemp = (int32)dwTmp;
							len	+= gdw698Buf_double_long(&Data[len],&ltemp,TD21);
						}		
					}
					else
						Data[len++] = dt_null;
					gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad, suboad, Data, len);
				}
			}
			break;
		case 5: //四象限无功电能
			if(byTmp == 17)
			{
				for( byI=0; byI<4; byI ++)
				{
					len = 0;
					Data[len++] = dt_array;
					Data[len++] = 1;
					suboad = 0x00500200 + (byI<<20);
					dwTmp = MDW(pBuf[byI*4+3],pBuf[byI*4+2],pBuf[byI*4+1],pBuf[byI*4]);
					if(IsBCD(dwTmp))
					{
						Data[len++] = dt_double_long_unsigned;
						dwTmp = DWBcd2Bin(dwTmp);
						len	+= gdw698Buf_double_long_unsigned(&Data[len],&dwTmp,TD21);
					}
					else
						Data[len++] = dt_null;
					gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad, suboad, Data, len);
				}
			}
			break;
		case 6: //当前需量
			if(byTmp == 7)
			{
				for( byI=0; byI<2; byI++)
				{
					len = 0;
					nTmp = MDW(0,pBuf[byI*3+2]&0x7F,pBuf[byI*3+1],pBuf[byI*3]);
					nTmp = DWBcd2Bin(nTmp);
					Data[len++] = dt_double_long;
					suboad = 0x20170200 + (byI<<16);
					len	+= gdw698Buf_double_long(&Data[len],&nTmp,TD21);
					gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad, suboad, Data, len);
				}
			}
			break;
		default:
			byTmp	= 100;
			break;
		}
		if(byTmp >= 100)
		{
			break;
		}
		pBuf	+= byTmp;
		byInd	+= byTmp;
		byStep++;
	}
	return TRUE;
}

static void _Rx_CurveEx(TMasterFramePara *pPara,uint16 wMPNo,uint8 *pInBuf,uint8 byLen)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMDLT645 *pApp=(TMDLT645 *)pFramePara->App;
uint8 Data[50]={0},dataLen;
uint16 wTmp,i,Num=3;
uint32 dwType,dwTmp,suboad=0x00100200;
uint8 *pBuf=&pInBuf[10],*pBuf2=NULL;
int32 nTmp;
short sTmp;
TTime tTime;
DATETIME_S dt_time;

	dwType	= MDW((uint8)(pBuf[3]-0x33),(uint8)(pBuf[2]-0x33),(uint8)(pBuf[1]-0x33),(uint8)(pBuf[0]-0x33));
	switch(dwType)
	{
		case 0x06100602: 
			suboad = 0x00200200;//有功总电能
			break;
		case 0x06100603:
			suboad = 0x00300200;//组合1
			break;
		case 0x06100604:
			suboad = 0x00400200;//组合2
			break;
		case 0x06100701: 
			suboad = 0x00500200;//一象
			break;
		case 0x06100702:
			suboad = 0x00600200;//二象
			break;
		case 0x06100703:
			suboad = 0x00700200;//三象
			break;
		case 0x06100704:
			suboad = 0x00800200;//四象
			break;
	}
	pBuf	+= 4;	//DI	
	pBuf2 = pBuf;
	if(pApp->byFreshFrzTime == 0)
	{//一轮接收只写一次
		pApp->byFreshFrzTime	= 1;
		dataLen	= 0;
		Sec2Time(pFramePara->dwDataSaveTime,&tTime);
		Data[dataLen++] = dt_datetime_s;
		dt_time.year  = tTime.wYear;
		dt_time.month = tTime.Mon;
		dt_time.day   = tTime.Day;
		dt_time.hour  = tTime.Hour;
		dt_time.minute = tTime.Min;
		dt_time.second = 0;
		dataLen	+= gdw698buf_DATETIME_S(&Data[dataLen],&dt_time,TD21);
		gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad,0x20210200,Data,dataLen);
	}
	pBuf	+= 5;	//5字节时间	
	switch(dwType)
	{
	case 0x06100101: 			
	case 0x061001FF:	
		if(byLen < (2+5))
			return;
		Num = (byLen-5)/2;
		if(Num>3) 
			return;
		Data[0] = dt_array;
		Data[1] = max(3,Num);
		dataLen	= 2;
		for(i=0;i<Num;i++)
		{
			wTmp	= MW(pBuf[i*2+1],pBuf[i*2]);
			if(IsBCD(wTmp))
			{
				Data[dataLen++] = dt_long_unsigned;
				wTmp	= (WBcd2Bin(wTmp));
				dataLen	+= gdw698Buf_long_unsigned(&Data[dataLen],&wTmp,TD21);
			}
			else
				Data[dataLen++] = dt_null;
		}
		for(i=Num;i<3;i++)
			Data[dataLen++] = dt_null;		
		gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad, 0x20000200, &Data[0], dataLen);
		break;
	case 0x06100201: //电流
	case 0x061002FF:
		if(byLen < (3+5))
			return;
		Num = (byLen-5)/3;
		if(Num>3) 
			return;
		Data[0] = dt_array;
		Data[1] = max(3,Num);
		dataLen = 2;
		for(i=0;i<Num;i++)
		{
			dwTmp	= MDW(0,(uint8)(pBuf[i*3+2]&0x7f),pBuf[i*3+1],pBuf[i*3]);
			if(IsBCD(dwTmp))
			{
				Data[dataLen++] = dt_double_long;
				nTmp = (int32)DWBcd2Bin(dwTmp);
				if((pBuf[i*3+2]&0x80)==0x80)
				{
					nTmp = 0-nTmp;
				}
				dataLen	+= gdw698Buf_double_long(&Data[dataLen],(int32*)&nTmp,TD21);
			}
			else
				Data[dataLen++] = dt_null;
		}
		for(i=Num;i<3;i++)
			Data[dataLen++] = dt_null;
		gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad, 0x20010200, &Data[0], dataLen);
		break;
	case 0x06100300: //功率
		if(byLen < (3+5))
			return;
		Data[0] = dt_array;
		Data[1] = 4;
		dataLen = 2;
		dwTmp	= MDW(0,(uint8)(pBuf[2]&0x7f),pBuf[1],pBuf[0]);
		if(IsBCD(dwTmp))
		{
			Data[dataLen++] = dt_double_long;
			nTmp = (int32)DWBcd2Bin(dwTmp);
			if((pBuf[2]&0x80)==0x80)
			{
				nTmp = 0-nTmp;
			}
			dataLen	+= gdw698Buf_double_long(&Data[dataLen],(int32*)&nTmp,TD21);
			Data[dataLen++] = dt_double_long;
			dataLen	+= gdw698Buf_double_long(&Data[dataLen],(int32*)&nTmp,TD21);
		}
		else
		{
			Data[dataLen++] = dt_null;
			Data[dataLen++] = dt_null;
		}
		Data[dataLen++] = dt_null;
		Data[dataLen++] = dt_null;
		gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad, 0x20040200, &Data[0], dataLen);
		break;
	case 0x06100400: //功率
		if(byLen < (3+5))
			return;
		Data[0] = dt_array;
		Data[1] = 4;
		dataLen = 2;
		dwTmp	= MDW(0,(uint8)(pBuf[2]&0x7f),pBuf[1],pBuf[0]);
		if(IsBCD(dwTmp))
		{
			Data[dataLen++] = dt_double_long;
			nTmp = (int32)DWBcd2Bin(dwTmp);
			if((pBuf[2]&0x80)==0x80)
			{
				nTmp = 0-nTmp;
			}
			dataLen	+= gdw698Buf_double_long(&Data[dataLen],(int32*)&nTmp,TD21);
			Data[dataLen++] = dt_double_long;
			dataLen	+= gdw698Buf_double_long(&Data[dataLen],(int32*)&nTmp,TD21);
		}
		else
		{
			Data[dataLen++] = dt_null;
			Data[dataLen++] = dt_null;
		}
		Data[dataLen++] = dt_null;
		Data[dataLen++] = dt_null;
		gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad, 0x20050200, &Data[0], dataLen);
		break;
	case 0x061003FF: //功率
		if(byLen < (3*4+5))
			return;
		Num = (byLen-5)/3;
		if(Num>4) 
			return;
		Data[0] = dt_array;
		Data[1] = max(4,Num);
		dataLen = 2;
		for(i=0;i<Num;i++)
		{
			dwTmp	= MDW(0,(uint8)(pBuf[3*i+2]&0x7f),pBuf[3*i+1],pBuf[3*i]);
			if(IsBCD(dwTmp))
			{
				Data[dataLen++] = dt_double_long;
				nTmp = (int32)DWBcd2Bin(dwTmp);
				if((pBuf[3*i+2]&0x80)==0x80)
				{
					nTmp = 0-nTmp;
				}
				dataLen	+= gdw698Buf_double_long(&Data[dataLen],(int32*)&nTmp,TD21);
			}
			else
			{
				Data[dataLen++] = dt_null;
			}
		}
		for(i=Num;i<4;i++)
			Data[dataLen++] = dt_null;
		gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad, 0x20040200, &Data[0], dataLen);
		break;
	case 0x061004FF: //功率
		if(byLen < (3*4+5))
			return;
		Num = (byLen-5)/3;
		if(Num>4) 
			return;
		Data[0] = dt_array;
		Data[1] = max(4,Num);
		dataLen = 2;
		for(i=0;i<Num;i++)
		{
			dwTmp	= MDW(0,(uint8)(pBuf[3*i+2]&0x7f),pBuf[3*i+1],pBuf[3*i]);
			if(IsBCD(dwTmp))
			{
				Data[dataLen++] = dt_double_long;
				nTmp = (int32)DWBcd2Bin(dwTmp);
				if((pBuf[3*i+2]&0x80)==0x80)
				{
					nTmp = 0-nTmp;
				}
				dataLen	+= gdw698Buf_double_long(&Data[dataLen],(int32*)&nTmp,TD21);
			}
			else
			{
				Data[dataLen++] = dt_null;
			}
		}
		for(i=Num;i<4;i++)
			Data[dataLen++] = dt_null;
		gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad, 0x20050200, &Data[0], dataLen);
		break;
	case 0x06100500: //功率因素
		if(byLen < (2+5))
			return;
		Data[0] = dt_array;
		Data[1] = 4;
		dataLen = 2;
		wTmp = MW((uint8)(pBuf[1]&0x7f),pBuf[0]);
		if(IsBCD(wTmp))
		{
			Data[dataLen++] = dt_long;
			sTmp = (short)WBcd2Bin(wTmp);
			if((pBuf[1]&0x80)==0x80)
			{
				sTmp = 0-sTmp;
			}
			dataLen	+= gdw698Buf_long(&Data[dataLen],&sTmp,TD21);
			Data[dataLen++] = dt_long;
			dataLen	+= gdw698Buf_long(&Data[dataLen],&sTmp,TD21);
		}
		else
		{
			Data[dataLen++] = dt_null;
			Data[dataLen++] = dt_null;
		}
		Data[dataLen++] = dt_null;
		Data[dataLen++] = dt_null;
		gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad, 0x200A0200, &Data[0], dataLen);
		break;
	case 0x061005FF: //功率因素
		if(byLen < (4*2+5))
			return;
		Num = (byLen-5)/2;
		if(Num>4) 
			return;
		Data[0] = dt_array;
		Data[1] = max(4,Num);
		dataLen = 2;		
		for(i=0;i<Num;i++)
		{
			wTmp = MW((uint8)(pBuf[2*i+1]&0x7f),pBuf[2*i]);
			if(IsBCD(wTmp))
			{
				Data[dataLen++] = dt_long;
				sTmp = (short)WBcd2Bin(wTmp);
				if((pBuf[2*i+1]&0x80)==0x80)
				{
					sTmp = 0-sTmp;
				}
				dataLen	+= gdw698Buf_long(&Data[dataLen],&sTmp,TD21);
			}
			else
			{
				Data[dataLen++] = dt_null;
			}
		}	
		for(i=Num;i<4;i++)
			Data[dataLen++] = dt_null;
		gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad, 0x200A0200, &Data[0], dataLen);
		break;
	case 0x06100601:
	case 0x06100602: 
	case 0x06100701:
	case 0x06100702:
	case 0x06100703:
	case 0x06100704:
		if(byLen < (4+5))
			return;
		Data[0] = dt_array;
		Data[1] = 1;
		dataLen = 2;
		dwTmp = MDW(pBuf[3],pBuf[2],pBuf[1],pBuf[0]);
		Data[dataLen++] = dt_double_long_unsigned;
		if(IsBCD(dwTmp))
		{
			dwTmp = DWBcd2Bin(dwTmp);
			dataLen	+= gdw698Buf_double_long_unsigned(&Data[dataLen],&dwTmp,TD21);
		}
		else
			Data[dataLen++] = dt_null;
		gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad, suboad, &Data[0], dataLen);
		break;
	case 0x06100603:
	case 0x06100604:
		if(byLen < (4+5))
			return;
		Data[0] = dt_array;
		Data[1] = 1;
		dataLen = 2;
		dwTmp = MDW(pBuf[3]&0x7F,pBuf[2],pBuf[1],pBuf[0]);
		Data[dataLen++] = dt_double_long;
		if(IsBCD(dwTmp))
		{
			nTmp = DWBcd2Bin(dwTmp);
			if((pBuf[3]&0x80)==0x80)
				nTmp = 0-nTmp;
			dataLen	+= gdw698Buf_double_long(&Data[dataLen],&nTmp,TD21);
		}
		else
			Data[dataLen++] = dt_null;
		gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad, suboad, &Data[0], dataLen);
		break;
	case 0x02800001:
		if(byLen < 3)
			return;
		dataLen = 0;
		dwTmp	= MDW(0,(uint8)(pBuf2[2]&0x7f),pBuf2[1],pBuf2[0]);
		if(IsBCD(dwTmp))
		{
			Data[dataLen++] = dt_double_long;
			nTmp = (int32)DWBcd2Bin(dwTmp);
			if((pBuf2[2]&0x80)==0x80)
			{
				nTmp = 0-nTmp;
			}
			dataLen	+= gdw698Buf_double_long(&Data[dataLen],(int32*)&nTmp,TD21);
		}
		else
		{
			Data[dataLen++] = dt_null;
		}
		gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad, 0x20010400, &Data[0], dataLen);
		break;
	}
}

static void _RxMonitor_Curv(HPARA pPara,uint16 wMPNo,uint8 *pBuf)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMDLT645 *pApp=(TMDLT645 *)pFramePara->App;
uint32 dwDI;
uint8 byRLen,byErr;

	byRLen	= MDlt645_07_RxDeal(pBuf,&dwDI,&byErr);
	if(byErr == 0)
	{		
		if(dwDI == 0x06000001)
		{			
			if(_Rx_Curve(pPara,wMPNo,pBuf,byRLen))
			{//台体收到的是异常报文,此时不能认为是块抄方式
				if(byRLen)
					pFramePara->rxValid	= 1;
				pApp->byFrameFlag	&= ~BIT1;
				SetMeter_645CurvCjMode(wMPNo,MODE_CURV_BLOCK);//设置645表曲线采集负荷曲线块模式
				pApp->dwCurvBlockValid = 0x55AAaa55;
			}
			else
			{
				pApp->curvNoData	= 1;
				if (pFramePara->byExtFunc&BIT2)
				{
					pApp->dwCurvCjStep ++;
					pApp->noCurvDataCount ++;
				}
			}
		}	
		else 
		{
			pApp->byFrameFlag	&= ~BIT1;
			if(2 == pApp->dwCurvCjStep)
			{//读不到数据块和负荷曲线时，按照实时转冻结解析
				pApp->haveCurvDataCount++;
				if(byRLen)
				{
					pFramePara->rxValid	= 1;
					_RxMonitor_Real(pPara,wMPNo,pBuf);
				}
			}
			else if((HIWORD(dwDI) == 0x0610) || (dwDI == 0x02800001))
			{			
				if(byRLen)
				{
					SetMeter_645CurvCjMode(wMPNo,MODE_CURV);	
					pApp->haveCurvDataCount++;
					pFramePara->rxValid	= 1;
					_Rx_CurveEx(pPara,wMPNo,pBuf,byRLen);
				}
				else
				{
					if(pFramePara->byExtFunc&BIT2)
						pApp->noCurvDataCount++;
				}
			}	
		}
	}
	else if(byErr == 1)
	{//无数据		
		if(pApp->oldTxDI == 0x06000001)	
			pApp->curvNoData	= 1;
		else if(pApp->oldTxDI == 0x06100100)	
			pApp->noCurvDataCount++;			
	}
}

static void _Rx_DayTM(TMasterFramePara *pPara,uint16 wMPNo,uint32 dwDI,uint32 oad,uint8 *pBuf,uint8 byLen)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMDLT645 *pApp=(TMDLT645 *)pFramePara->App;
uint8 data[512] = {0};
uint16 len = 0;
DATETIME_S dtime;
TTime tTime={0};
uint32 dwTmpSec,dwReqTimeSec;

	dwReqTimeSec = pFramePara->dwDataReqTime/86400*86400;
	tTime.wYear = (uint16)(Bcd2Bin(pBuf[4])+2000);
	tTime.Mon	= Bcd2Bin(pBuf[3]);
	tTime.Day	= Bcd2Bin(pBuf[2]);
	tTime.Hour	= Bcd2Bin(pBuf[1]);
	tTime.Min	= Bcd2Bin(pBuf[0]);
	dwTmpSec = Time2Sec(&tTime);
	if((dwTmpSec != dwReqTimeSec) && (dwTmpSec != (dwReqTimeSec-60)))
	{
		tTime.Hour = 0;
		tTime.Min  = 0;
		if(pFramePara->dwMainOad==0x50060200)
		{
			if(tTime.Day != 1)
			{
				pFramePara->rxValid	= 1;
				return;
			}
		}
		else if(pFramePara->dwMainOad==0x50040200)
		{
			if(((pFramePara->byExtFunc&BIT0)&&(pFramePara->recdRow.choice != 1))//按上一次采集时忽略时间的正确性
				&&((dwDI & 0xFFFFFF00) != 0x05000000))//吉林按0x05000001
				return;
			else if(pFramePara->byExtFunc&BIT6)	//日冻结补抄上*日按上*次采集时，时标不对不存储
			{
				pFramePara->rxValid = 1;
				return;
			}
			else if((pFramePara->byExtFunc&BIT0) && (GetUserType()==MAR_GAN_SU))//甘肃抄读上1次需判时标
				return;
			if((GetUserType() == MAR_JI_LIN)&&(pFramePara->recdRow.choice != 1)&&((dwDI & 0xFFFFFF00) == 0x05000000))//..吉林要求终端采集645表计数据不能通过(台体测试用上一次),但同时又要求实际抄表不支持05000001要实时转存
			{
				pApp->byDayFrzTimeValid = 0xFF;
				return;
			}
		}
	}
	if((pApp->byDayFrzTimeValid==1) || (pApp->byMonTimeValid==1))
		return;
	//只要有应答且符合要求则认为接收有效（天津任务都是不支持的OAD会导致不停的抄）
	pFramePara->rxValid	= 1;

	len = sizeof(data)-2;
	if(gdw698_read_record(0,wMPNo,pFramePara->dwDataSaveTime,pFramePara->dwDataSaveTime,pFramePara->dwMainOad,oad,data,&len))
	{
		if(pFramePara->dwMainOad==0x50040200)
		{		
			if(pFramePara->txOads[0] == 0x20210200)
				pFramePara->rxValid	= 1;
			pApp->byDayFrzTimeValid	= 1;
		}	
		else
		{
			pApp->byMonTimeValid = 1;
			pApp->byMonTimeCJ = 1;
		}
		return;
	}
	len = 0;
	data[len++] = dt_datetime_s;
	dtime.year  = (uint16)(Bcd2Bin(pBuf[4])+2000);
	dtime.month = Bcd2Bin(pBuf[3]);
	dtime.day   = Bcd2Bin(pBuf[2]);
	dtime.hour  = Bcd2Bin(pBuf[1]);
	dtime.minute = Bcd2Bin(pBuf[0]);
	dtime.second = 0;
	len	+= gdw698buf_DATETIME_S(&data[len],&dtime,TD21);
	gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad, oad, &data[0], len);
	//时间有效可以进行后面的召唤
	if(pFramePara->dwMainOad==0x50040200)
	{
		if(pFramePara->txOads[0] == 0x20210200)
			pFramePara->rxValid	= 1;
		pApp->byDayFrzTimeValid	= 1;
	}	
	else
	{
		pApp->byMonTimeValid = 1;
		pApp->byMonTimeCJ = 1;
	}
}

static void _Rx_DayXL(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint8 *pInBuf,uint8 byLen)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
uint8 byNo;
uint32 len = 0,dwValue = 0;
uint8 data[100] = {0};
DATETIME_S dtime;
uint8 *pBuf=pInBuf;

	if(LLBYTE(oad) == 0x00)
	{
		data[len++] = dt_array;
		data[len++] = min((byLen/8),OOP_FULL_RATES);
	}
	for(byNo=0;(byNo<(byLen/8))&&(byNo<OOP_FULL_RATES);byNo++)
	{
		data[len++] = dt_structure;
		data[len++] = 2;
		dwValue		= DWBcd2Bin(MDW(0,pBuf[2],pBuf[1],pBuf[0]));
		data[len++] = dt_double_long_unsigned;
		len	+= gdw698Buf_double_long_unsigned(&data[len],&dwValue,TD21);

		data[len++] = dt_datetime_s;
		dtime.year  = 2000+Bcd2Bin(pBuf[7]);
		dtime.month =  Bcd2Bin(pBuf[6]);
		dtime.day   =  Bcd2Bin(pBuf[5]);
		dtime.hour  =  Bcd2Bin(pBuf[4]);
		dtime.minute = Bcd2Bin(pBuf[3]);
		dtime.second = 0;
		len	+= gdw698buf_DATETIME_S(&data[len],&dtime,TD21);
		//指向下一数据块
		pBuf += 8;
	}
	gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad, oad, &data[0], len);
}

void Rx_MonVolRate(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint8 *pBuf,uint8 byLen)
{
uint16 wValue = 0;
uint32 dwValue,len=0;
uint8 data[50] = {0};

	data[len++] = dt_structure;
	data[len++] = 5;
	data[len++] = dt_double_long_unsigned;
	dwValue = DWBcd2Bin(MDW(0,pBuf[2],pBuf[1],pBuf[0]));
	len	+= gdw698Buf_double_long_unsigned(&data[len],&dwValue,TD21);

	data[len++] = dt_long_unsigned;
	wValue = (uint16)(DWBcd2Bin(MDW(0,pBuf[5],pBuf[4],pBuf[3])));
	len	+= gdw698Buf_long_unsigned(&data[len],&wValue,TD21);

	data[len++] = dt_long_unsigned;
	wValue = (uint16)(DWBcd2Bin(MDW(0,pBuf[8],pBuf[7],pBuf[6])));
	len	+= gdw698Buf_long_unsigned(&data[len],&wValue,TD21);

	data[len++] = dt_double_long_unsigned;
	dwValue = DWBcd2Bin(MDW(0,pBuf[11],pBuf[10],pBuf[9]));
	len	+= gdw698Buf_double_long_unsigned(&data[len],&dwValue,TD21);

	data[len++] = dt_double_long_unsigned;
	dwValue = DWBcd2Bin(MDW(0,pBuf[14],pBuf[13],pBuf[12]));
	len	+= gdw698Buf_double_long_unsigned(&data[len],&dwValue,TD21);

	gdw698_write_record(wMPNo,pPara->dwDataReqTime,pPara->dwTimeSuc,pPara->dwDataSaveTime,pPara->dwMainOad, oad, data, len);
}

static void _RxMonitor_Day(HPARA pPara,uint16 wMPNo,uint8 *pBuf)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMDLT645 *pApp=(TMDLT645 *)pFramePara->App;
uint32 dwDI,dwOAD=0xFFFFFFFF;
uint8 byRLen,byErr;
uint8 byI,byJ;
TMDlt645Fm *pRxFm=(TMDlt645Fm *)pBuf;
uint8 *pRxData=(uint8 *)&pRxFm[1];
uint8 *pRead=&pRxData[4];

	byRLen	= MDlt645_07_RxDeal(pBuf,&dwDI,&byErr);
	pApp->byDayFrzTimeCj	= 1;
	dwDI -= pApp->byLastDays;
	if(byErr == 0)
	{
		if((dwDI != 0x05060001) && (dwDI != 0x05000001))
		{
			pFramePara->rxValid	= 1;
			for(byI=0;byI<pApp->byNum;byI++)
			{
				if(pApp->CJInfo[byI].oadd == 0xFFFFFFFF)
					continue;
				if(pFramePara->txOads[byI] != pApp->CJInfo[byI].oadd)
				{//发送和接收的OAD对不起来
					Trace("645 DI[0x%08x]_[0x%08x] error!!!",pFramePara->txOads[byI],pApp->CJInfo[byI].oadd);
					continue;
				}
				for(byJ=0;byJ<pApp->CJInfo[byI].byDINum;byJ++)
				{//根据DI反推到OAD
					if(pApp->CJInfo[byI].DI[byJ] == dwDI)
					{
						pApp->CJInfo[byI].byRxValid++;
						dwOAD	= pFramePara->txOads[byI];
						break;
					}
				}
			}
			if(dwOAD == 0xFFFFFFFF)
			{
				Trace("645 DI0x[%08x]can't find oad!!!",dwDI);
				return;
			}
		}
	}
	else
	{//不支持的类型不再召唤
		//吉林转为实时转
		if((GetUserType() == MAR_JI_LIN)&&(pFramePara->recdRow.choice != 1)&&(pApp->byDayFrzTimeValid == 0))//..吉林要求终端采集645表计数据不能通过(台体测试用上一次),但同时又要求实际抄表不支持05000001要实时转存
			pApp->byDayFrzTimeValid	= 0xFF; //时间无效 实时转冻结
		else 
			pFramePara->rxValid	= 1;
		return;
	}

	if((dwDI & 0xFF00FFFF) == 0)
	{//解析特定的A/B/C相数据
		uint8 byTmp = HLBYTE(dwDI);
		for(byI = 0; byI < 3; byI++)	
		{
			if(((byTmp >= 0x15) && (byTmp <= 0x1E)) || ((byTmp >= 0x94) && (byTmp <= 0x9A)))
			{
				_Rx_DD(pFramePara,wMPNo,dwOAD,pRead,byRLen);
				return;
			}
			byTmp -= 0x14;	//A/B/C每项之间相差0x14
		}
	}
	switch(dwDI)
	{//指定DI解析
	case 0x03100100: case 0x03100200: case 0x03100300: //电压合格率
		Rx_MonVolRate(pFramePara,wMPNo,dwOAD,pRead,byRLen);
		return;
	default:
		break;
	}
	switch(dwDI)
	{
	case 0x05000001:
	case 0x05060001:
		_Rx_DayTM(pFramePara,wMPNo,dwDI,0x20210200,pRead,byRLen);		
		return;
	case 0x05000101:case 0x05000201:case 0x05000301:case 0x05000401:
	case 0x05000501:case 0x05000601:case 0x05000701:case 0x05000801:
	case 0x05060101:case 0x05060201:case 0x05060301:case 0x05060401:
	case 0x05060501:case 0x05060601:case 0x05060701:case 0x05060801:
		pFramePara->rxValid	= 1;
		_Rx_DD(pFramePara,wMPNo,dwOAD,pRead,byRLen);
		return;
	case 0x05000901: case 0x05000A01: case 0x05060901: case 0x05060A01: case 0x0103FF00: case 0x0104FF00:
		pFramePara->rxValid	= 1;
		_Rx_DayXL(pFramePara,wMPNo,dwOAD,pRead,byRLen);
		return;
	}
}

static void _RxMonitor_Mon(HPARA pPara,uint16 wMPNo,uint8 *pBuf)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMDLT645 *pApp=(TMDLT645 *)pFramePara->App;
uint32 dwDI,dwOAD=0xFFFFFFFF;
uint8 byRLen,byErr;
uint8 byI,byJ;
TMDlt645Fm *pRxFm=(TMDlt645Fm *)pBuf;
uint8 *pRxData=(uint8 *)&pRxFm[1];
uint8 *pRead=&pRxData[4];
uint32 dwTemp;

	byRLen	= MDlt645_07_RxDeal(pBuf,&dwDI,&byErr);	
	pApp->byMonTimeCJ	= 1;
	if(byErr == 0)
	{
		if((dwDI != (uint32)(0x05060001+pApp->byDaysNum)) && (dwDI != (uint32)(0x05000001+pApp->byDaysNum)))
		{
			pFramePara->rxValid	= 1;
			for(byI=0;byI<pApp->byNum;byI++)
			{
				if(pApp->CJInfo[byI].oadd == 0xFFFFFFFF)
					continue;
				if(pFramePara->txOads[byI] != pApp->CJInfo[byI].oadd)
				{//发送和接收的OAD对不起来
					Trace("645 DI[0x%08x]_[0x%08x] error!!!",pFramePara->txOads[byI],pApp->CJInfo[byI].oadd);
					continue;
				}
				for(byJ=0;byJ<pApp->CJInfo[byI].byDINum;byJ++)
				{//根据DI反推到OAD
					dwTemp = pApp->CJInfo[byI].DI[byJ];
					if(pFramePara->byDataSource&BIT0)
					{
						uint8 byMonOffset = 0;
						if(_Day2MonFixedOffset(pApp->CJInfo[byI].DI[byJ], &byMonOffset))
							dwTemp += byMonOffset;
						else
							dwTemp += pApp->byDaysNum;
					}
					if(dwTemp == dwDI)
					{
						pApp->CJInfo[byI].byRxValid++;
						dwOAD = pFramePara->txOads[byI];
						break;
					}
				}
			}
			if(dwOAD == 0xFFFFFFFF)
			{
				Trace("645 DI0x[%08x]can't find oad!!!",dwDI);
				return;
			}
		}
	}
	else
	{
		pFramePara->rxValid	= 1;
		return;
	}
	if(pFramePara->byDataSource&BIT0)
	{
		if((0x00 == HHBYTE(dwDI)) && (0x00 == LHBYTE(dwDI)))
		{//解析特定的A/B/C相数据
			uint8 byTmp = HLBYTE(dwDI);
			for(byI = 0; byI < 3; byI++)	
			{
				if(((byTmp >= 0x15) && (byTmp <= 0x1E)) || ((byTmp >= 0x94) && (byTmp <= 0x9A)))
				{
					_Rx_DD(pFramePara,wMPNo,dwOAD,pRead,byRLen);
					return;
				}
				byTmp -= 0x14;	//A/B/C每项之间相差0x14
			}
		}
		switch(dwDI)
		{//指定DI解析
		case 0x03100101: case 0x03100201: case 0x03100301: //本月电压合格率
			Rx_MonVolRate(pFramePara,wMPNo,dwOAD,pRead,byRLen);
			return;
		default:
			break;
		}
		switch(LHBYTE(dwDI))
		{
		case 0x00: 
			if(((dwDI & 0xFFFFFF00) == 0x05000000) || ((dwDI & 0xFFFFFF00) == 0x05060000))
				_Rx_DayTM(pFramePara,wMPNo,(dwDI & 0xFFFFFF00),0x20210200,pRead,byRLen);
			break;
		case 0x01: case 0x02: case 0x03: case 0x04:
		case 0x05: case 0x06: case 0x07: case 0x08: 
			_Rx_DD(pFramePara,wMPNo,dwOAD,pRead,byRLen);break;
		case 0x09:
		case 0x0A: _Rx_XL07(pFramePara,wMPNo,dwOAD,pRead,byRLen);break;
		default:break;
		}
	}
	else
	{
		if((pFramePara->byDataSource&BIT1)&&(pApp->byFreshFrzTime == 0))
		{//结算日数据没有冻结时间
			uint8 Len = 0;
			uint8 data[15];
			TTime tTime;
			DATETIME_S dt_time;
			pApp->byFreshFrzTime = 1;
			Sec2Time(pFramePara->dwDataReqTime,&tTime);
			if(pFramePara->dwMainOad==0x50060200)
				tTime.Day = 1;
			data[Len++] = dt_datetime_s;
			dt_time.year  = tTime.wYear;
			dt_time.month = tTime.Mon;
			dt_time.day   = tTime.Day;
			dt_time.hour  = 0;
			dt_time.minute = 0;
			dt_time.second = 0;
			Len	+= gdw698buf_DATETIME_S(&data[Len],&dt_time,TD21);
			gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad,0x20210200,data,Len);
		}
		switch(dwDI)
		{
		case 0x0001ff01:case 0x0002ff01:case 0x0003ff01:case 0x0004ff01:
		case 0x0005ff01:case 0x0006ff01:case 0x0007ff01:case 0x0008ff01:
		case 0x00150001:case 0x00160001:case 0x00170001:case 0x00180001:
		case 0x00190001:case 0x001a0001:case 0x001b0001:case 0x001c0001:
		case 0x00290001:case 0x002a0001:case 0x002b0001:case 0x002c0001:
		case 0x002d0001:case 0x002e0001:case 0x002f0001:case 0x00300001:
		case 0x003d0001:case 0x003e0001:case 0x003f0001:case 0x00400001:
		case 0x00410001:case 0x00420001:case 0x00430001:case 0x00440001:
			_Rx_DD(pFramePara,wMPNo,dwOAD,pRead,byRLen);
			return;
		case 0x0101ff01: case 0x0102ff01: case 0x0103ff01: case 0x0104ff01:
		case 0x0105ff01: case 0x0106ff01: case 0x0107ff01: case 0x0108ff01:
			_Rx_XL07(pFramePara,wMPNo,dwOAD,pRead,byRLen);
			return;
		case 0x03100101: case 0x03100201: case 0x03100301: //本月电压合格率
			Rx_MonVolRate(pFramePara,wMPNo,dwOAD,pRead,byRLen);
			return;
		}
	}
}

static void _Rx_EventCount(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint8 *pInBuf,uint8 byLen)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMDLT645 *pApp=(TMDLT645 *)pFramePara->App;
TMeterEvtInfo *pEvtInfo=pGetEvtInfo(wMPNo);
uint32 dwNum = MDW(0,pInBuf[2],pInBuf[1],pInBuf[0]);
uint16 wOI=HIWORD(oad);
uint8 byNo;

	if(NULL == pEvtInfo)
		return;
	if(IsBCD(dwNum) && OI_EventNo(&wOI,&byNo,TD12) )
	{
		if( byNo<64 )
		{
			if( (pEvtInfo->ValidFlag[byNo>>3] & (1<<(byNo&0x07))) == 0 )
				DB_Read_Normal(wMPNo,0xDF300200+byNo,pEvtInfo,sizeof(TMeterEvtInfo));
			
			if(pEvtInfo->ValidFlag[byNo>>3] & (1<<(byNo&0x07)))
			{
				if(pEvtInfo->EventNum[byNo] != dwNum)
				{//抄事件
					pApp->byFrameFlag	|= BIT1;
				}
			}
			else
			{
				pEvtInfo->ValidFlag[byNo>>3] |= (1<<(byNo&0x07));
				if((pFramePara->byExtFunc&BIT3) && dwNum)
					pApp->byFrameFlag |= BIT1;
			}
			pEvtInfo->EventNum[byNo] = dwNum;
			if( pApp->byFrameFlag )
				DB_Write_Normal(wMPNo,0xDF300200+byNo,pEvtInfo,sizeof(TMeterEvtInfo));
		}
	}
}

static void _makeVaiantData(uint8 *pBufIn,Variant *pVar,uint8 dataType)
{
uint32 dwTmp;
long ltemp=0;

	switch(dataType)
	{
	case 0x1C:
		pVar->tmVal.second = Bcd2Bin((uint8)(pBufIn[0]&0x7f));
		pVar->tmVal.minute = Bcd2Bin((uint8)(pBufIn[1]&0x7f));
		pVar->tmVal.hour   = Bcd2Bin((uint8)(pBufIn[2]&0x7f));
		pVar->tmVal.day    = Bcd2Bin((uint8)(pBufIn[3]&0x7f));
		pVar->tmVal.month  = Bcd2Bin((uint8)(pBufIn[4]&0x7f));
		pVar->tmVal.year   = (uint16)(Bcd2Bin((uint8)pBufIn[5]) + 2000);
		break;
	case 0x5:
		dwTmp = MDW(0,(uint8)(pBufIn[2]&0x7F),pBufIn[1],pBufIn[0]);
		dwTmp = DWBcd2Bin(dwTmp);
		if(pBufIn[2]&0x80)
			ltemp = (long)(0-dwTmp);
		else
			ltemp = (long)dwTmp;
		pVar->nVal = ltemp;
		break;
	case 0x6:
		dwTmp = MDW(pBufIn[3],pBufIn[2],pBufIn[1],pBufIn[0]);
		pVar->dwVal = DWBcd2Bin(dwTmp);
		break;
	case 0x12:
		dwTmp = MDW(0,0,pBufIn[1],pBufIn[0]);
		pVar->wVal = (uint16)DWBcd2Bin(dwTmp);
		break;
	default:break;
	}
	pVar->type = dataType;
}

static uint16 _FindOadValue(uint8 *pBuf,uint32 dwDataDI,uint32 dwOad,uint8 *pOADValue,TTime *stime,TTime *etime)
{
uint8 byTmp=0;
uint16 wLen1=0;
uint32 dwTemp=0;
uint16 wOI = (uint16)(dwDataDI>>16);
Variant var;

	memset(&var,0,sizeof(Variant));
	var.type = 0;
	switch(dwOad)
	{
	case 0x201E0200://开始时间
	case 0x40002200:
		if(dwDataDI==0x03300401)//校时记录
			pBuf += 4;
		_makeVaiantData(pBuf,&var,0x1C);
		DATETIME_S_Time(&var.tmVal,stime,TD12);
		break;
	case 0x20200200://结束时间
	case 0x40008200:
		if(dwDataDI == 0x03300401)
			pBuf += 10;
		else if( wOI==0x1001 || wOI==0x1002 || wOI==0x1003 || wOI==0x1101 || wOI==0x1102 || wOI==0x1103 ||
			wOI==0x1201 || wOI==0x1202 || wOI==0x1203 || wOI==0x1301 || wOI==0x1302 || wOI==0x1303 )
			pBuf += 125;
		else if( wOI==0x1400 || wOI==0x1500 || wOI==0x1B01 || wOI==0x1B02 ||
			wOI==0x1B03|| wOI==0x1C01 || wOI==0x1C02 || wOI==0x1C03 )
			pBuf += 70;
		else if(wOI==0x1600 || wOI==0x1700 || wOI==0x2000)
			pBuf += 73;
		else if(wOI==0x1F00)
			pBuf += 22;
		else if( wOI==0x1801 || wOI==0x1802 || wOI==0x1803 || wOI==0x1901 ||
			wOI==0x1902 || wOI==0x1903 || wOI==0x1A01 || wOI==0x1A02 || wOI==0x1A03 )
			pBuf += 109;
		else if(wOI==0x0311 || wOI==0x0306 || dwDataDI==0x03300D01 || dwDataDI==0x03300E01 ||
			dwDataDI==0x03301201 || dwDataDI==0x03350001 || dwDataDI==0x03360001 || dwDataDI==0x03370001)
		{
			pBuf += 6;
		}
		else if(wOI==0x0305)//全失压
			pBuf += 9;
		else if(dwDataDI==0x03300101)
		{
			var.type = 0x1C;
			break;
		}
		_makeVaiantData(pBuf,&var,0x1C);
		DATETIME_S_Time(&var.tmVal,etime,TD12);
		break;
	case 0x00102201://发生时正有总
		if(dwDataDI==0x03300D01 || dwDataDI==0x03300E01 || dwDataDI==0x03370001 || dwDataDI==0x03350001)
			pBuf += 12;
		else if(dwDataDI == 0x03360001)
			pBuf += 13;
		else if(dwDataDI == 0x03300101)
			pBuf += 10;
		else if(wOI==0x1400 || wOI==0x1B01 || wOI==0x1B02 || wOI==0x1B03)
			pBuf += 6;
 		else//..没有返回空，防止大数据
 		{
 			pOADValue[wLen1++] = dt_null;
 			return wLen1;
 		}
		_makeVaiantData(pBuf,&var,0x6);
		break;
	case 0x00108201://结束时正有总
		if(dwDataDI==0x03300D01 || dwDataDI==0x03300E01)
			pBuf += 36;
		else if(dwDataDI == 0x03350001)
			pBuf += 20;
		else if(dwDataDI == 0x03360001)
			pBuf += 21;
		else if(wOI==0x1400 || wOI==0x1B01 || wOI==0x1B02 || wOI==0x1B03)
			pBuf += 76;
 		else//..没有返回空，防止大数据
 		{
 			pOADValue[wLen1++] = dt_null;
 			return wLen1;
 		}
		_makeVaiantData(pBuf,&var,0x6);
		break;
	case 0x00202201://发生时反有总
		if(dwDataDI == 0x03300101)
			pBuf += 14;
		else if((dwDataDI == 0x03370001)||(dwDataDI == 0x03300D01)||(dwDataDI == 0x03300E01)||(dwDataDI==0x03350001))
			pBuf += 16;
		else//..没有返回空，防止大数据
		{
			pOADValue[wLen1++] = dt_null;
			return wLen1;
 		}
		_makeVaiantData(pBuf,&var,0x6);
		break;
	case 0x00208201://结束时反有总
		if((dwDataDI == 0x03300D01)||(dwDataDI == 0x03300E01))
			pBuf += 40;
		else if(dwDataDI==0x03350001)
			pBuf += 24;
		else
		{
			pOADValue[wLen1++] = dt_null;
			return wLen1;
		}
		_makeVaiantData(pBuf,&var,0x6);
		break;
	case 0x00502201:
		if((dwDataDI == 0x03300D01)||(dwDataDI == 0x03300E01))
			pBuf += 20;
		else
		{
			pOADValue[wLen1++] = dt_null;
			return wLen1;
		}
		_makeVaiantData(pBuf,&var,0x6);
		break;
	case 0x00602201:
		if((dwDataDI == 0x03300D01)||(dwDataDI == 0x03300E01))
			pBuf += 24;
		else
		{
			pOADValue[wLen1++] = dt_null;
			return wLen1;
		}
		_makeVaiantData(pBuf,&var,0x6);
		break;
	case 0x00702201:
		if((dwDataDI == 0x03300D01)||(dwDataDI == 0x03300E01))
			pBuf += 28;
		else
		{
			pOADValue[wLen1++] = dt_null;
			return wLen1;
		}
		_makeVaiantData(pBuf,&var,0x6);
		break;
	case 0x00802201:
		if((dwDataDI == 0x03300D01)||(dwDataDI == 0x03300E01))
			pBuf += 32;
		else
		{
			pOADValue[wLen1++] = dt_null;
			return wLen1;
		}
		_makeVaiantData(pBuf,&var,0x6);
		break;
	case 0x00508201:
		if((dwDataDI == 0x03300D01)||(dwDataDI == 0x03300E01))
			pBuf += 44;
		else
		{
			pOADValue[wLen1++] = dt_null;
			return wLen1;
		}
		_makeVaiantData(pBuf,&var,0x6);
		break;
	case 0x00608201:
		if((dwDataDI == 0x03300D01)||(dwDataDI == 0x03300E01))
			pBuf += 48;
		else
		{
			pOADValue[wLen1++] = dt_null;
			return wLen1;
		}
		_makeVaiantData(pBuf,&var,0x6);
		break;
	case 0x00708201:
		if((dwDataDI == 0x03300D01)||(dwDataDI == 0x03300E01))
			pBuf += 52;
		else
		{
			pOADValue[wLen1++] = dt_null;
			return wLen1;
		}
		_makeVaiantData(pBuf,&var,0x6);
		break;
	case 0x00808201:
		if((dwDataDI == 0x03300D01)||(dwDataDI == 0x03300E01))
			pBuf += 56;
		else
		{
			pOADValue[wLen1++] = dt_null;
			return wLen1;
		}
		_makeVaiantData(pBuf,&var,0x6);
		break;
	case 0x20002200://电压
		if(1)
		{
			pOADValue[wLen1++] = dt_array;
			pOADValue[wLen1++] = 3;
			for (byTmp=0;byTmp<3;byTmp++)
			{
				if( !((wOI==0x1001 || wOI==0x1101 || wOI==0x1201 || wOI==0x1301 || wOI==0x1801 || wOI==0x1901)
					||(wOI==0x1002 || wOI==0x1102 || wOI==0x1202 || wOI==0x1302 || wOI==0x1802 || wOI==0x1902)
					||(wOI==0x1003 || wOI==0x1103 || wOI==0x1203 || wOI==0x1303 || wOI==0x1803 || wOI==0x1903))
					)
				{
					pOADValue[wLen1++] = dt_null;
					continue;
				}
				if( byTmp==0 )
				{//A
					pBuf += 38;
				}
				if( byTmp==1 )
				{//B
					pBuf += (67-38);
				}
				if(  byTmp==2 )
				{//C
					pBuf += (96-67);
				}
				_makeVaiantData(pBuf,&var,0x12);
				wLen1 +=gdw698Buf_Variant(&pOADValue[wLen1],&var,TD21);
			}
			return wLen1;
		}
	case 0x20002201:
	case 0x20002202:
	case 0x20002203:
		if(wOI==0x1001 || wOI==0x1101 || wOI==0x1201 || wOI==0x1301 || wOI==0x1801 || wOI==0x1901)
		{//A
			pBuf += 38;
		}
		else if(wOI==0x1002 || wOI==0x1102 || wOI==0x1202 || wOI==0x1302 || wOI==0x1802 || wOI==0x1902)
		{//B
			pBuf += 67;
		}
		else if(wOI==0x1003 || wOI==0x1103 || wOI==0x1203 || wOI==0x1303 || wOI==0x1803 || wOI==0x1903)
		{//C
			pBuf += 96;
		}
		else
		{
			pOADValue[wLen1++] = dt_null;
			return wLen1;
		}
		_makeVaiantData(pBuf,&var,0x12);
		break;
	case 0x20012200://电流
		if(1)
		{
			if(wOI==0x0305)
			{
				pOADValue[wLen1++] = dt_array;
				pOADValue[wLen1++] = 1;
				pBuf += 6;
				_makeVaiantData(pBuf,&var,0x5);
				wLen1 +=gdw698Buf_Variant(&pOADValue[wLen1],&var,TD21);
				return wLen1;
			}
			pOADValue[wLen1++] = dt_array;
			pOADValue[wLen1++] = 3;
			for (byTmp=0;byTmp<3;byTmp++)
			{
				if( !((wOI==0x1001 || wOI==0x1101 || wOI==0x1201 || wOI==0x1301 || wOI==0x1801 || wOI==0x1901)
					||(wOI==0x1002 || wOI==0x1102 || wOI==0x1202 || wOI==0x1302 || wOI==0x1802 || wOI==0x1902)
					||(wOI==0x1003 || wOI==0x1103 || wOI==0x1203 || wOI==0x1303 || wOI==0x1803 || wOI==0x1903))
					)
				{
					pOADValue[wLen1++] = dt_null;
					continue;
				}
				if(byTmp==0)
				{
					pBuf += 40;
				}
				if(byTmp==1)
				{
					pBuf += (69-40);
				}
				if(byTmp==2)
				{
					pBuf += (98-69);
				}
				_makeVaiantData(pBuf,&var,0x5);
				wLen1 +=gdw698Buf_Variant(&pOADValue[wLen1],&var,TD21);
			}
			return wLen1;
		}
	case 0x20012201:
	case 0x20012202:
	case 0x20012203:
		if(wOI==0x1001 || wOI==0x1101 || wOI==0x1201 || wOI==0x1301 || wOI==0x1801 || wOI==0x1901)
		{
			pBuf += 40;
		}
		else if(wOI==0x1002 || wOI==0x1102 || wOI==0x1202 || wOI==0x1302 || wOI==0x1802 || wOI==0x1902)
		{
			pBuf += 69;
		}
		else if(wOI==0x1003 || wOI==0x1103 || wOI==0x1203 || wOI==0x1303 || wOI==0x1803 || wOI==0x1903)
		{
			pBuf += 98;
		}
		else if(wOI==0x0305)
		{
			pBuf += 6;
		}
		else
		{
			pOADValue[wLen1++] = dt_null;
			return wLen1;
		}
		_makeVaiantData(pBuf,&var,0x5);
		break;
	case 0x20266200://电压不平衡率
		if(wOI == 0x1600)
		{
			pBuf += 70;
			dwTemp = MDW(0,pBuf[2],pBuf[1],pBuf[0]);
			var.wVal = (uint16)DWBcd2Bin(dwTemp);
			var.type = 0x12;
		}
		else
		{
			pOADValue[wLen1++] = dt_null;
			return wLen1;
		}
		break;
		}
	wLen1 +=gdw698Buf_Variant(&pOADValue[wLen1],&var,TD21);
	return wLen1;
}

static void _Rx_EventInfo(TMasterFramePara *pPara,uint16 wMPNo,uint32 oad,uint8 *pInBuf,uint8 byLen,uint32 dwDI)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TTime bTime;
TMeterEvtInfo *pEvtInfo=pGetEvtInfo(wMPNo);
OOP_EVENT_T Event698={0};
uint16 wDataLen = 0;
uint8 byI,byNo;
uint16 wOI = HIWORD(oad);

	Event698.nIndex = 0;
	if(NULL == pEvtInfo)
		return;
	for (byI=0;(byI<pFramePara->eventRoad.oadCols.nNum)&&(byI<32);byI++)
	{
		if(pFramePara->eventRoad.oadCols.oad[byI].value==0x20220200)
		{//事件次数填充进去
			if(OI_EventNo(&wOI,&byNo,TD12))
				Event698.nIndex = DWBcd2Bin(pEvtInfo->EventNum[byNo]);
		}
		else if(pFramePara->eventRoad.oadCols.oad[byI].value == 0x201E0200 )
		{
			 _FindOadValue(pInBuf,dwDI,0x201E0200,Event698.data.buf,&bTime,&bTime);
			 DATETIME_S_Time(&Event698.tmStart,&bTime,TD21);
		}
		else if(pFramePara->eventRoad.oadCols.oad[byI].value == 0x20200200)
		{
			_FindOadValue(pInBuf,dwDI,0x20200200,Event698.data.buf,&bTime,&bTime);
			if(dwDI>0x03300000 && dwDI<0x03300D00 && dwDI!=0x03300401)
				memset(&Event698.tmEnd,0xFF,7);
			else
				DATETIME_S_Time(&Event698.tmEnd,&bTime,TD21);
		}
		else
		{
			Event698.data.cols.oad[Event698.data.cols.nNum].value = pFramePara->eventRoad.oadCols.oad[byI].value;
			Event698.data.idLen[Event698.data.cols.nNum] = (uint8)_FindOadValue(pInBuf,dwDI,pFramePara->eventRoad.oadCols.oad[byI].value,&Event698.data.buf[wDataLen],&bTime,&bTime);
			wDataLen += Event698.data.idLen[Event698.data.cols.nNum];
			Event698.data.cols.nNum++;
		}
	}
	Event698.data.len = (uint8)wDataLen;
	WriteEvent(wMPNo,(oad&0xFFFFFF00), &Event698);
}

static void _RxMonitor_Event(HPARA pPara,uint16 wMPNo,uint8 *pBuf)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
uint32 dwDI;
uint8 byRLen,byErr;
TMDlt645Fm *pRxFm=(TMDlt645Fm *)pBuf;
uint8 *pRxData=(uint8 *)&pRxFm[1];

	byRLen	= MDlt645_07_RxDeal(pBuf,&dwDI,&byErr);
	pFramePara->rxValid	= 1;
	if(byErr)
		return;
	switch(dwDI)
	{
	default:
		break;
	case 0x03110000://掉电次数
	case 0x03370000://电源异常
	case 0x03300D00://开盖
	case 0x03300E00://开端钮盒
	case 0x03360000://负荷开关误动作
	case 0x03350000://恒定磁场
	case 0x03300000://编程
	case 0x03300100://电表清零
	case 0x03300200: //需量清零
	case 0x03300300: //事件清零
	case 0x03300400: //校时事件
	case 0x14000001://电压逆相序
	case 0x03020000: //欠压事件(停用)
	case 0x11010001:
	case 0x11020001: //欠压事件
	case 0x11030001://欠压事件
	case 0x13010001: //断相事件
	case 0x13020001: //断相事件
	case 0x13030001: //断相事件
	case 0x19010001://过流A相
	case 0x19020001://过流B相
	case 0x19030001://过流C相
	case 0x03300500:
	case 0x03300600:
	case 0x03300700://周休日编程总次数
	case 0x03300C00://结算日编程事件总次数	
	case 0x16000001://电压不平衡总次数
	case 0x17000001://电流不平衡总次数
	case 0x1D000001://电能表跳闸总次数
	case 0x1E000001://电能表合闸总次数
	case 0x10010001: //A失压事件
	case 0x12010001: //A过压事件
	case 0x18010001: //A失流事件
	case 0x1A010001: //A断流事件
	case 0x1B010001: //A 功率反向
	case 0x1C010001: //A 过载
	
	case 0x10020001: //B失压事件
	case 0x18020001: //B失流事件
	case 0x1A020001: //B断流事件
	case 0x1B020001: //B 功率反向
	case 0x1C020001: //B 过载
	case 0x10030001: //C失压事件
	case 0x18030001: //C失流事件
	case 0x1A030001: //C断流事件
	case 0x1B030001: //C 功率反向
	case 0x1C030001: //C 过载
	case 0x1F000001: //总功率因数超下限事件
	case 0x03050000: //全失压  总累计时间
	case 0x03060000: //辅助电源失电总次数 总累计时间
		if(byRLen==6) 
			byRLen = 3;
		_Rx_EventCount(pFramePara,wMPNo,pFramePara->eventRoad.oadMain.value,&pRxData[4],byRLen);
		return;
	case 0x03300D01://开盖事件
	case 0x03300E01://开端钮盒事件
	case 0x03360001://负荷开关误动作事件
	case 0x03350001://恒定磁场事件
	case 0x03110001://掉电事件
	case 0x03370001://电源事件
	case 0x03300001://编程
	case 0x03300101://恒定磁场事件
	case 0x03300201: //需量清零
	case 0x03300301: //事件清零
	case 0x03300401: //校时事件
	case 0x1400FF01: //电压逆相序事件
	case 0x1101FF01:
	case 0x1102FF01: //欠压事件
	case 0x1103FF01://欠压事件
	case 0x1301FF01: //断相事件
	case 0x1302FF01: //断相事件
	case 0x1303FF01: //断相事件
	case 0x1901FF01://过流A相
	case 0x1902FF01://过流B相
	case 0x1903FF01://过流C相		
	case 0x03300501:
	case 0x03300601:
	case 0x03300701://周休日编程
	case 0x03300C01://结算日编程事件
	case 0x1600FF01://电压不平衡
	case 0x1700FF01://电流不平衡
	case 0x1D00FF01://电能表跳闸
	case 0x1E00FF01://电能表合闸
	case 0x1001FF01: //A失压事件
	case 0x1201FF01: //A过压事件
	case 0x1801FF01: //A失流事件
	case 0x1A01FF01: //A断流事件
	case 0x1B01FF01: //A 功率反向
	case 0x1C01FF01: //A 过载
	case 0x1002FF01: //B失压事件
	case 0x1202FF01: //B过压事件
	case 0x1802FF01: //B失流事件
	case 0x1A02FF01: //B断流事件
	case 0x1B02FF01: //B 功率反向
	case 0x1C02FF01: //B 过载
	case 0x1003FF01: //C失压事件
	case 0x1203FF01: //C过压事件
	case 0x1803FF01: //C失流事件
	case 0x1A03FF01: //C断流事件
	case 0x1B03FF01: //C 功率反向
	case 0x1C03FF01: //C 过载		
	case 0x1F00FF01: //总功率因数超下限事件
	case 0x03050001: //全失压  总累计时间
	case 0x03060001: //辅助电源失电总次数 总累计时间
		_Rx_EventInfo(pFramePara,wMPNo,pFramePara->eventRoad.oadMain.value,&pRxData[4],byRLen,dwDI);
		return;
	}
}

static void _RxMonitor_CjEx(HPARA pPara,uint16 wMPNo,uint8 *pBuf)
{// 收到状态字后的召唤
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMDLT645 *pApp=(TMDLT645 *)pFramePara->App;
TDataCjPara *pDataCjPara;
uint32 dwDI,dwTmp;
uint8 byRLen,byErr;
uint16 wlen = 0, count = 0;
uint8 eventBuf[1024];
OOP_METER_T meterCfg;

	if(pFramePara->wReqType || (pFramePara->byStep != 0x81))//非重新召读状态字(byStep == 0x81)时进行解析(-0x33),MastHPLC.c中对事件透传时需要完整帧(_DealReport645)
		byRLen	= MDlt645_07_RxDeal(pBuf,&dwDI,&byErr); // 数据域长度	
	if(pFramePara->wReqType == 0)
	{
		if(pFramePara->byStep >= 0x80)//重抄状态字
			return;
		if(byErr == 0)
		{
			if(dwDI == pApp->DILst[pApp->byCJDIRPtr-1])
			{
				if((byRLen+pApp->byRxWptr) >= 247)
				{					
					if(pApp->byRxDINum)
					{
						wlen = 0;
						wlen += 2;//前面两个字节存储长度
						GetMP698Para(wMPNo,&meterCfg);
						wlen += gdw698buf_OAD(&eventBuf[wlen],&meterCfg.basic.port.value,TD21);
						eventBuf[wlen++] = 0;
						if((pApp->byCJDINum != 1)||(pApp->DILst[0] != 0x04001501))
						{
							eventBuf[6]	= pApp->byRxDINum;
							memcpy(&eventBuf[wlen],pApp->EventBuf,pApp->byRxWptr);
							wlen	+= pApp->byRxWptr;
						}
						eventBuf[0] = HIBYTE(wlen);
						eventBuf[1] = LOBYTE(wlen);
						if(eventBuf[6])
						{
							pDataCjPara	= pGetDataCjPara();
							SM_P(MPV_GVARS);
							dwTmp	= ++pDataCjPara->dwEvNo;
							SM_V(MPV_GVARS);
							DB_Write_Normal((uint16)(dwTmp%MAX_MP_NUM),0xFF100B00,eventBuf,wlen);									
						}
						pApp->byRxDINum	= 0;
						pApp->byRxWptr	= 0;
					}
					else return;
				}
				dwTmp	= byRLen+LEN_645FM_HEAD+LEN_645FM_TAIL+4;
				pApp->byRxWptr	+= (uint8)gdw698Buf_Num(&pApp->EventBuf[pApp->byRxWptr],&dwTmp,TD21);				    
				for(count=0;count<byRLen;count++)
				{
					pBuf[14+count] += 0x33;
				}					
				memcpy(&pApp->EventBuf[pApp->byRxWptr], &pBuf[0], dwTmp);
				pApp->byRxWptr	+= (uint8)dwTmp;
				pApp->byRxDINum++;
			}
		}
		if(pApp->byCJDIRPtr >= pApp->byCJDINum)
		{//写事件
			if(pApp->byRxDINum)
			{
				wlen = 0;
				wlen += 2;//前面两个字节存储长度
				GetMP698Para(wMPNo,&meterCfg);
				wlen += gdw698buf_OAD(&eventBuf[wlen],&meterCfg.basic.port.value,TD21);
				eventBuf[wlen++] = 0;
				if((pApp->byCJDINum != 1)||(pApp->DILst[0] != 0x04001501))
				{
					eventBuf[6]	= pApp->byRxDINum;
					memcpy(&eventBuf[wlen],pApp->EventBuf,pApp->byRxWptr);
					wlen	+= pApp->byRxWptr;
				}
				eventBuf[0] = HIBYTE(wlen);
				eventBuf[1] = LOBYTE(wlen);
				if(eventBuf[6])
				{
					pDataCjPara	= pGetDataCjPara();
					SM_P(MPV_GVARS);
					dwTmp	= ++pDataCjPara->dwEvNo;
					SM_V(MPV_GVARS);
					DB_Write_Normal((uint16)(dwTmp%MAX_MP_NUM),0xFF100B00,eventBuf,wlen);					
				}
				pApp->byRxDINum	= 0;
				pApp->byRxWptr	= 0;
			}
		}
	}
	else if(pFramePara->wReqType == 1)
	{//单点校时
		if(dwDI == 0x04000101)
			_Rx_Date(pFramePara,wMPNo,0x40000200,&pBuf[14],byRLen);	//日期
		else if(dwDI == 0x04000102)
			_Rx_Time(pFramePara,wMPNo,0x40000200,&pBuf[14],byRLen);	//时间
	}
}

static void _RxMonitor_Sec(HPARA pPara,uint16 wMPNo,uint8 *pBuf)
{// 收到转加密
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMDLT645 *pApp=(TMDLT645 *)pFramePara->App;
TMDlt645Fm *pRxFm=(TMDlt645Fm *)pBuf;
uint8 *pRxData=(uint8 *)&pRxFm[1];
uint8 *pRead=&pRxData[4];
uint32 dwDI;
uint8 byRLen,byErr,byI;
uint16 wlen = 0;

	byRLen	= MDlt645_07_RxDeal(pBuf,&dwDI,&byErr); // 数据域长度
	if(pFramePara->wReqType == 0)
	{//表号
		if(dwDI == 0x04000402)
		{
			wlen = min(8,byRLen);
			for (byI=0;byI<wlen;byI++)
				pApp->tMeterPara.meterNo[8-wlen+byI] = pRead[wlen-byI-1];

		}
		else if(dwDI == 0x070000FF)
		{//安全认证
			for (byI=0;byI<byRLen;byI++)
				pApp->tMeterPara.rand2[byI] = pRead[byRLen-byI-1];
			//.TraceHex("0x070000FF = ",pApp->tMeterPara.rand2,byRLen);
		}
		else if(byErr==0 && byRLen==0)
		{
//			OOP_ENCRYPTRES_T statusInfo;
//			OOP_METER_T meterCfg;
//			if(!GetMP698Para(wMPNo,&meterCfg))
//				return;
// 			if( DB_Read_Normal(pFramePara->planID,0x60200200,&statusInfo,sizeof(OOP_ENCRYPTRES_T)) )
// 			{
// 				//if( TSA2MPSeqNo(&sa,0,&wMPNo) )
// 				{
// 					memcpy(statusInfo.ms.addr[statusInfo.ms.nNum++].nValue,&meterCfg.basic.tsa.addr[0],6);
// 					if(statusInfo.ms.nNum<statusInfo.nMetTotal)
// 						DB_Write_Normal(pFramePara->planID,0x60200200,&statusInfo,sizeof(OOP_ENCRYPTRES_T));
// 				}
// 			}	
//			TraceHex("ajust = ",pBuf,byRLen+16);
		}	
	}
}

static void mdlt645_2007_RxMonitor(HPARA pPara,uint8 *pAddr,uint8 *pBuf)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
uint16 wMPNo;
TSA sa={0};
uint8 i;
	for(i=0;i<6;i++)
	{
	#if VER_2022
		sa.addr[5-i] = pBuf[i+1];
	#else
		sa.addr[i] = pBuf[i+1];
	#endif
	}
	if(memcmp(pAddr,sa.addr,6) == 0)
	{
		sa.len	= 5;
		memcpy(sa.addr,pAddr,6);
		if(!TSA2MPSeqNo(&sa,0,&wMPNo))
			return;
		if((pFramePara->dwMainOad == 0)||pFramePara->byReal_Frz)
		{
			_RxMonitor_Real(pPara,wMPNo,pBuf);
		}
		else if((pFramePara->dwMainOad == 0x50020200)||(pFramePara->dwMainOad == 0x50030200))
		{//分钟冻结、小时冻结
			_RxMonitor_Curv(pPara,wMPNo,pBuf);
		}
		else if(pFramePara->dwMainOad == 0x50040200)
		{//日冻结
			_RxMonitor_Day(pPara,wMPNo,pBuf);
		}
		else if((pFramePara->dwMainOad == 0x50060200)||(pFramePara->dwMainOad == 0x50050200))
		{//月冻结
			_RxMonitor_Mon(pPara,wMPNo,pBuf);
		}
		else if(pFramePara->dwMainOad == 0xDF620301)
		{//事件采集
			_RxMonitor_Event(pPara,wMPNo,pBuf);
		}
		else if(pFramePara->dwMainOad == 0xDF620302)
		{//突发采集
			_RxMonitor_CjEx(pPara,wMPNo,pBuf);
		}
		else if(pFramePara->dwMainOad == 0xDF620305)
		{//转加密
			_RxMonitor_Sec(pPara,wMPNo,pBuf);
		}
	}
	else
		Trace("recv err address[%02x%02x%02x%02x%02x%02x]data!!!",pBuf[6],pBuf[5],pBuf[4],pBuf[3],pBuf[2],pBuf[1]);
}

void gy_MDLT645(HPARA hPara)
{
TMGyInfo *pGyInfo=(TMGyInfo *)hPara;

	pGyInfo->fGetCfg	= (FB_H)mdlt645_GetGyCfg;
	pGyInfo->fRxMonitor	= (FV_HHH)mdlt645_2007_RxMonitor;
	pGyInfo->fSearchOneFrame = (FD_DBHDH)Search645_07Frame;
	pGyInfo->fTxMonitor	= (FB_HHHHH)mdlt645_TxMonitor; 
}
#endif
