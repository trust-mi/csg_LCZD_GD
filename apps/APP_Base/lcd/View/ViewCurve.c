///////////////////////////////////////////////////////////////
//	文 件 名 : ViewCurve.c
//	文件功能 : 查看曲线数据
//	作    者 : 终端软件
//	创建时间 : 2025年10月05日
//	项目名称 : 南网基础应用
//	操作系统 : 
//	备    注 : 
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
extern BOOL mpReadCurvData(uint16 wMPNo,uint8 byType,TTime *pTime,uint32 dwID,HPARA hData);
extern uint8 sys_GetBlockDataIdAndIndex(uint32 dataid,uint32 *poutid);

#define CURVE_PT_NUM 96 //曲线点数
static void OnCurCtrl(HPARA hObj);
static void UpdateStatus(void);
static void OnSelectDay(HPARA hObj);
static void OnCurveType(HPARA hObj);
typedef struct CURVE_TYPE{
	uint32	oad;
	uint8	startno;
	uint8	byDotNum; //小数点位数
	char	*pDesc;
	char	*pUnit;
	uint8   data_type;
}CURVE_TYPE;

typedef struct _TLcdViewCurve{
	int32		nValue[CURVE_PT_NUM*2];		//BIT31 0-数据有效;1-无效	//2组CURVE_PT_NUM 其中一组用于显示
	uint8		byFlag[(CURVE_PT_NUM+7)/8];	//当前点数据
	uint8		byGetFlag[(CURVE_PT_NUM+7)/8];//数据读取标志
	char		szHint[30];					//输出内容
	TListCtrl	SelectDay;
	uint32		dwMins;
	TListCtrl	CurveType;
	int32		nPrvCurvType;
	TCurveCtrl	curCtrl;
	char		szDay[4];
	uint16		wMPNo;
}TLcdViewCurve;

const WIN_STRUCT g_wsVCD[]={
	{(CTRL_TYPE)(CT_CURVE_CTRL|CT_COL_TOP|CT_ROW_RGHT), 1, 1, 13, (char*)UpdateStatus, NULL, OnCurCtrl, NULL, 80},
	{CT_LISTCTRL,11,1,18, NULL,	NULL, OnCurveType, NULL, 0},
	{CT_STATIC, 1,16,0, "最", NULL, NULL, NULL, 0},
	{CT_STATIC, 3,16,0, "近", NULL, NULL, NULL, 0},
	{CT_LISTCTRL,5,15,4, NULL,NULL, OnSelectDay, NULL, 0},
	{CT_STATIC, 8,16,0, "天", NULL, NULL, NULL, 0},
};

const CURVE_TYPE s_ctGrp[]={0
	//{0x23010300,	0, 4, "总加有功功率",	"kW"},
	//{0x23010400,	1, 4, "总加无功功率",	"kavr"},
};

const CURVE_TYPE s_ctMP[]={
	{0x061006ff,	0, 2, "正有总电能示值", "kWh" ,MTP_AI_EN4},
	{0x061006ff,	1, 2, "反有总电能示值", "kWh",MTP_AI_EN4},
	{0x061006ff,	2, 2, "正无总电能示值", "kvarh",MTP_AI_EN4},
	{0x061006ff,	3, 2, "反无总电能示值", "kvarh",MTP_AI_EN4},

	{0x061001ff,	0, 1, "A相电压",		"V",MTP_AI_VOL},
	{0x061001ff,	1, 1, "B相电压",		"V",MTP_AI_VOL},
	{0x061001ff,	2, 1, "C相电压",		"V",MTP_AI_VOL},
	{0x061002ff,	0, 3, "A相电流",		"A",MTP_AI_CUR},
	{0x061002ff,	1, 3, "B相电流",		"A",MTP_AI_CUR},
	{0x061002ff,	2, 3, "C相电流",		"A",MTP_AI_CUR},

//	{0x20040200,	0, 4, "总有功功率",		"kW"},
//	{0x20040200,	1, 4, "A相有功功率",	"kW"},
//	{0x20040200,	2, 4, "B相有功功率",	"kW"},
//	{0x20040200,	3, 4, "C相有功功率",	"kW"},

//	{0x20050200,	0, 4, "总无功功率",		"kvar"},
//	{0x20050200,	1, 4, "A相无功功率",	"kvar"},
//	{0x20050200,	2, 4, "B相无功功率",	"kvar"},
//	{0x20050200,	3, 4, "C相无功功率",	"kvar"},

//	{0x200A0200,	0, 3, "总功率因数",		""},
//	{0x200A0200,	1, 3, "A相功率因数",	""},
//	{0x200A0200,	2, 3, "B相功率因数",	""},
//	{0x200A0200,	3, 3, "C相功率因数",	""},
};

void UpdateStatus(void)
{
TWin *pWin=GetActiveWin();
TLcdViewCurve *pLcdCfg=(TLcdViewCurve *)(((size_t)pWin->hWinVar) + ArraySize(g_wsVCD)*sizeof(PARA_WIN_STRUCT));
const CURVE_TYPE *s_ct = s_ctMP;
TTime tTime;
BOOL  bNegative=FALSE;
uint32 dwData=0;

	if(pLcdCfg->wMPNo & BIT15)
		s_ct = s_ctGrp;
	Min2Time(pLcdCfg->dwMins,&tTime);
	if(pLcdCfg->nValue[pLcdCfg->curCtrl.byYIndx]<0)
	{
		dwData = (uint32)(0-pLcdCfg->nValue[pLcdCfg->curCtrl.byYIndx]);
		bNegative = TRUE;
	}
	else
		dwData = pLcdCfg->nValue[pLcdCfg->curCtrl.byYIndx];
	if(pLcdCfg->byFlag[pLcdCfg->curCtrl.byYIndx/8]&(1<<(pLcdCfg->curCtrl.byYIndx%8)))
	{
		switch(s_ct[pLcdCfg->CurveType.nSelectID].byDotNum)
		{
		case 1:
			DF_sprintf(pLcdCfg->szHint, "[%02d:%02d]%c%d.%d %s", pLcdCfg->curCtrl.byYIndx/4, (pLcdCfg->curCtrl.byYIndx%4)*15,bNegative?'-':' ',
					dwData/10, dwData%10, s_ct[pLcdCfg->CurveType.nSelectID].pUnit);
			break;
		case 2:
			DF_sprintf(pLcdCfg->szHint, "[%02d:%02d]%c%d.%02d %s", pLcdCfg->curCtrl.byYIndx/4, (pLcdCfg->curCtrl.byYIndx%4)*15,bNegative?'-':' ',
					dwData/100, dwData%100, s_ct[pLcdCfg->CurveType.nSelectID].pUnit);
			break;
		case 3:
			DF_sprintf(pLcdCfg->szHint, "[%02d:%02d]%c%d.%03d %s", pLcdCfg->curCtrl.byYIndx/4, (pLcdCfg->curCtrl.byYIndx%4)*15,bNegative?'-':' ',
					dwData/1000, dwData%1000, s_ct[pLcdCfg->CurveType.nSelectID].pUnit);
			break;
		case 4:
			DF_sprintf(pLcdCfg->szHint, "[%02d:%02d]%c%d.%04d %s", pLcdCfg->curCtrl.byYIndx/4, (pLcdCfg->curCtrl.byYIndx%4)*15,bNegative?'-':' ',
					dwData/10000, dwData%10000, s_ct[pLcdCfg->CurveType.nSelectID].pUnit);
			break;
		default:
			DF_sprintf(pLcdCfg->szHint, "[%02d:%02d]%c%d %s", pLcdCfg->curCtrl.byYIndx/4, (pLcdCfg->curCtrl.byYIndx%4)*15,bNegative?'-':' ',
				dwData, s_ct[pLcdCfg->CurveType.nSelectID].pUnit);
		}
	}
	else
	{
		DF_sprintf(pLcdCfg->szHint, "[%02d:%02d] null", pLcdCfg->curCtrl.byYIndx/4, (pLcdCfg->curCtrl.byYIndx%4)*15);
	}
	SetStatus(0,0,pLcdCfg->szHint);
//	desktopGui_freshStatusBar(NAME_APP,pLcdCfg->szHint,2);
}

static void OnSelectDay(HPARA hObj)
{
TListInfo *p=(TListInfo *)hObj;
TWin *pWin=GetActiveWin();
TLcdViewCurve *pLcdCfg=(TLcdViewCurve *)(((size_t)pWin->hWinVar) + ArraySize(g_wsVCD)*sizeof(PARA_WIN_STRUCT));
TTime tTime;

	DF_sprintf( pLcdCfg->szDay, "%d", p->nSelectID );
	p->pszMsg = pLcdCfg->szDay;
	GetTime(&tTime);
	pLcdCfg->dwMins = (Time2Min(&tTime)/1440-p->nSelectID)*1440;
	Min2Time(pLcdCfg->dwMins,&tTime);
	DF_sprintf(pLcdCfg->szHint, "选择日期:%04d-%02d-%02d",tTime.wYear,tTime.Mon,tTime.Day);
//	SetStatus(0,0,pLcdCfg->szHint);
//	desktopGui_freshStatusBar(NAME_APP,pLcdCfg->szHint,5);
}

static void OnCurveType(HPARA hObj)
{
TListInfo *p=(TListInfo *)hObj;
TWin *pWin=GetActiveWin();
TLcdViewCurve *pLcdCfg=(TLcdViewCurve *)(((size_t)pWin->hWinVar) + ArraySize(g_wsVCD)*sizeof(PARA_WIN_STRUCT));

	if(pLcdCfg->wMPNo & BIT15)
	{
		p->pszMsg = s_ctGrp[p->nSelectID].pDesc;
	}
	else
		p->pszMsg = s_ctMP[p->nSelectID].pDesc;
	pLcdCfg->nPrvCurvType = p->nSelectID;
	memset(pLcdCfg->nValue,0,sizeof(pLcdCfg->nValue));
	memset(pLcdCfg->byFlag,0,sizeof(pLcdCfg->byFlag));
	memset(pLcdCfg->byGetFlag,0,sizeof(pLcdCfg->byGetFlag));
}

static void OnCurCtrl(HPARA hObj)
{
TWin *pWin=GetActiveWin();
TLcdViewCurve *pLcdCfg=(TLcdViewCurve *)(((size_t)pWin->hWinVar) + ArraySize(g_wsVCD)*sizeof(PARA_WIN_STRUCT));
const CURVE_TYPE *s_ct = s_ctMP;
uint32 dwSTime;
uint8 byID,byI,byIndx,byYIndx=pLcdCfg->curCtrl.byYIndx;
DATA_SET_UNION uDataSet;
BOOL bRc = FALSE;
TTime pTQuery;
uint32 dataId;

	if(byYIndx >= CURVE_PT_NUM)
		byIndx = 0;
	if(pLcdCfg->byFlag[byYIndx/8]&(1<<(byYIndx%8)))
		return;
	if(pLcdCfg->byGetFlag[byYIndx/8]&(1<<(byYIndx%8)))
		return;
	if(pLcdCfg->wMPNo & BIT15)
		s_ct = s_ctGrp;
	byYIndx = byYIndx/12*12;
	for (byI=0;byI<12;byI++)
	{//一次读取12个目的在于，坐标框x轴显示12个
		byIndx = byYIndx+byI;
		if(pLcdCfg->byFlag[byIndx/8]&(1<<(byIndx%8)))
			continue;
		if(byIndx >= CURVE_PT_NUM)
			return;
		dwSTime = pLcdCfg->dwMins+(byIndx)*15;
	
		sys_GetBlockDataIdAndIndex(s_ct[pLcdCfg->nPrvCurvType].oad,&dataId);
		if(!cache_checkIn(pLcdCfg->wMPNo,0x0D,dataId,dwSTime*60))
		{//数据不在缓冲区内
			readRecord(pLcdCfg->wMPNo,dwSTime*60,(dwSTime+12*15)*60,0x0D,dataId,2,0);
		}
		Min2Time(dwSTime,&pTQuery);
		memset((uint8*)&uDataSet,0,sizeof(uDataSet));
		bRc = mpReadCurvData(pLcdCfg->wMPNo,s_ct[pLcdCfg->nPrvCurvType].data_type,&pTQuery,s_ct[pLcdCfg->nPrvCurvType].oad,(HPARA)&uDataSet);
		if(bRc)
		{
			byID = s_ct[pLcdCfg->nPrvCurvType].startno;
			if (byID < 5)
			{
				switch(s_ct[pLcdCfg->nPrvCurvType].data_type)
				{
				case MTP_AI_EN4:
					if (uDataSet.den4t.validflag & (1<<byID))
					{
						pLcdCfg->nValue[byIndx] = (int32)uDataSet.den4t.data[byID];
						pLcdCfg->byFlag[byIndx/8]|=(1<<(byIndx%8));
					}
					break;
				case MTP_AI_VOL:
					if (uDataSet.dvt.validflag & (1<<byID))
					{
						pLcdCfg->nValue[byIndx] = uDataSet.dvt.vol_val[byID];
						pLcdCfg->byFlag[byIndx/8]|=(1<<(byIndx%8));
					}
					break;
				case MTP_AI_CUR:
					if (uDataSet.dpt.validflag & (1<<byID))
					{
						pLcdCfg->nValue[byIndx] = (int32)uDataSet.dpt.pwr_val[byID];
						pLcdCfg->byFlag[byIndx/8]|=(1<<(byIndx%8));
					}
					break;
				default:
					break;
				}
			}
		}
		pLcdCfg->byGetFlag[byIndx/8]|=(1<<(byIndx%8));
	}
}

void ViewCurveData(HPARA hPara)
{
TWin *pWin;
TDCCfg *p;
uint16 wMPNo=(uint16)((size_t)hPara);
TLcdViewCurve *pLcdCfg;
PARA_WIN_STRUCT *pWinPara;

	pWin=WinOpenOnDesk();
	if(NULL==pWin)
		return;
	p=&pWin->iCfg;
	pWin->hWinVar = MemAlloc(sizeof(TLcdViewCurve) + ArraySize(g_wsVCD)*sizeof(PARA_WIN_STRUCT));
	pLcdCfg		= (TLcdViewCurve *)(((size_t)pWin->hWinVar) + ArraySize(g_wsVCD)*sizeof(PARA_WIN_STRUCT));
	pWinPara	= (PARA_WIN_STRUCT *)pWin->hWinVar;
	pWinPara[0].adwPara[1]	= (size_t)&pLcdCfg->curCtrl;
	pWinPara[1].adwPara[1]	= (size_t)&pLcdCfg->CurveType;
	pWinPara[4].adwPara[1]	= (size_t)&pLcdCfg->SelectDay;
	if (wMPNo&BIT15)
	{//总加组
		pLcdCfg->CurveType.nMaxNum	= ArraySize(s_ctGrp);
	}
	else
	{//测量点
		pLcdCfg->CurveType.nMaxNum = ArraySize(s_ctMP);
	}
	memset(pLcdCfg->byFlag,0,sizeof(pLcdCfg->byFlag));
	pLcdCfg->wMPNo	= wMPNo;
	pLcdCfg->CurveType.nSelectID = 0;
	pLcdCfg->dwMins	= 0;
	pLcdCfg->nPrvCurvType	= -1;
	pLcdCfg->SelectDay.nSelectID = 0;
	pLcdCfg->SelectDay.nMaxNum	= 30;
	pLcdCfg->curCtrl.byXInv	= 1;
	pLcdCfg->curCtrl.byZoom	= 1; //放大8倍，减少一次性读入过多数据
	pLcdCfg->curCtrl.byYIndx= 0;
	pLcdCfg->curCtrl.byYIndMax	= CURVE_PT_NUM;
	pLcdCfg->curCtrl.byYSize	= CURVE_PT_NUM;
	pLcdCfg->curCtrl.pYArray	= (int32 *)&pLcdCfg->nValue[0];
	SetLineInfoEx(FONT16, 1, p);
	SetWinStruct( p, g_wsVCD, ArraySize(g_wsVCD), 1 );
	WinOnActive(pWin);
}
