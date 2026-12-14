///////////////////////////////////////////////////////////////
//	文 件 名 : SetGfParam.c
//	文件功能 : 光伏协议转换器有功功率百分比设置
//	作    者 : 终端软件
//	创建时间 : 2026年09月21日
//	项目名称 : 南网基础应用
//	操作系统 :
//	备    注 :
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"

#ifdef PV_CTRL

#define PV_INV_MAX			(12)
#define PV_PERCENT_MAX		(1000)	//100.0%

//光伏扩展:进入后先选参数设置或数据读取
//光伏扩展:抄电压电流有功无功功率因数，全部逆变器按页显示，FF显示XXX
static uint16 s_gfMpNo;

enum{
	PV_RD_VOL = 0,
		PV_RD_CUR,
		PV_RD_P,
		PV_RD_Q,
		PV_RD_PF,
		PV_RD_TYPE_NUM
};

enum{
	PV_PARAM_P_PERCENT = 0		//有功功率百分比设置
};

typedef struct _TGfReadCfg{
	uint16		wMPNo;
	TListCtrl	lsType;
	TListCtrl	lsInvNo;
}TGfReadCfg;

typedef struct _TGfReadShow{
	uint8	byType;
	uint8	byAll;
	uint8	byInv;
	uint8	byPercent;
	uint8	raw[256];
	char	Buf[WS_TXT_SIZE][31];
}TGfReadShow;

typedef struct _TGfParamCfg{
	uint16		wMPNo;
	TListCtrl	lsParamType;
	TListCtrl	lsInvNo;
	char		szPercent[8];
}TGfParamCfg;

static const uint8 s_pvItemN[PV_RD_TYPE_NUM] = {3,3,4,4,4};
static const uint8 s_pvItemL[PV_RD_TYPE_NUM] = {2,3,4,4,2};
static const uint8 s_pvSignAt[PV_RD_TYPE_NUM] = {0xFF,2,3,3,1};
static const uint32 s_pvScale[PV_RD_TYPE_NUM] = {10,100,10000,10000,1000};
static const uint8 s_pvDec[PV_RD_TYPE_NUM] = {1,2,4,4,3};
static const uint32 s_pvDiBase[PV_RD_TYPE_NUM] = {
	0x02E60100,0x02E60200,0x02E60300,0x02E60400,0x02E60500
};
static const char *s_pvName3[] = {"Ua","Ub","Uc"};
static const char *s_pvNameI[] = {"Ia","Ib","Ic"};
static const char *s_pvName4[] = {"总"," A"," B"," C"};
static const char *s_pvTitle[PV_RD_TYPE_NUM] = {
	"电压(V)","电流(A)","有功功率(kW)","无功功率(kvar)","功率因数"
};

static void _OnRdType(HPARA hPara);
static void _OnBtnRead(HPARA hPara);
static void _OnRdPaint(HPARA hPara,int nPage);
static void GfDataRead(HPARA hPara);
static void GfParamRead(HPARA hPara);
static void _OnBtnParamRead(HPARA hPara);
static void _OnParamRdType(HPARA hPara);
static void _OnGfMenuSet(HPARA hPara);
static void _OnParamType(HPARA hPara);
static void _OnInvNo(HPARA hPara);
static void _OnBtnSet(HPARA hPara);
extern BOOL ondeal_GfParamSetEx(uint16 mNo,uint32 dataid,uint8 *pData,uint32 len);
extern BOOL ondeal_GfParamSet(uint16 mNo,uint32 dataid,uint8 *pData,uint32 len);
extern BOOL bDirectGetData(uint16 wMPNo,uint32 *pDIList,uint8 byDINum,uint8 *pOutBuf,uint8 *status);
extern const WIN_STRUCT g_wsTxt[WS_TXT_SIZE];

static const WIN_STRUCT g_wsGfParam[] =
{
	{CT_STATIC, 0|PS_ROW_CENT,0,0, "参数设置", NULL, NULL, NULL, 0},
	{CT_LISTCTRL,0,9,19, NULL, NULL, _OnParamType, NULL, 0},

	{CT_STATIC, 3|PS_ROW_CENT,0,0, "逆变器", NULL, NULL, NULL, 0},
	{CT_LISTCTRL,3,9,19, NULL, NULL, _OnInvNo, NULL, 0},

	{CT_STATIC, 6|PS_ROW_CENT,0,0, "设置值", NULL, NULL, NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_DIT|CT_E_FLT|CT_E_FIX),6,9,8, NULL, NULL, NULL, NULL, 5}, //光伏扩展:设置值定长XXX.X，默认000.0
	{CT_STATIC, 6|PS_ROW_CENT,18,0, "%", NULL, NULL, NULL, 0},

	{CT_BTN,	12,PS_WIN_LEFT|6,6, "确定", NULL, _OnBtnSet, NULL, 0},
	{CT_BTN_CANCEL, 12,PS_WIN_RIGT|6,6, "取消",NULL, NULL, NULL, 0},
};

static BOOL _parse_percent(char *sz,uint16 *pBcd)
{
	int32 i;
	uint32 val = 0;
	uint8 fracDigits = 0;
	BOOL hasDot = FALSE;

	CHECKPTR(sz, FALSE);
	CHECKPTR(pBcd, FALSE);
	if(sz[0] == '\0')
		return FALSE;
	for(i=0; sz[i]; i++)
	{
		if(sz[i] == '.')
		{
			if(hasDot)
				return FALSE;
			hasDot = TRUE;
			continue;
		}
		if((sz[i] < '0')||(sz[i] > '9'))
			return FALSE;
		val = val * 10 + (uint32)(sz[i] - '0');
		if(hasDot)
			fracDigits++;
	}
	if(fracDigits == 0)
		val *= 10;
	else if(fracDigits > 1)
		return FALSE;
	if(val > PV_PERCENT_MAX)
		return FALSE;
	*pBcd = WBin2Bcd((uint16)val);
	return TRUE;
}

static void _OnParamType(HPARA hPara)
{
	TListInfo *p=(TListInfo *)hPara;

	switch(p->nSelectID)
	{
	case PV_PARAM_P_PERCENT:
		p->pszMsg = "有功功率百分比设置";
		break;
	default:
		p->pszMsg = "有功功率百分比设置";
		break;
	}
}

static void _OnInvNo(HPARA hPara)
{
	TListInfo *p=(TListInfo *)hPara;

	switch(p->nSelectID)
	{
	case 0:		p->pszMsg = "全部逆变器";	break;
	case 1:		p->pszMsg = "第1路逆变器";	break;
	case 2:		p->pszMsg = "第2路逆变器";	break;
	case 3:		p->pszMsg = "第3路逆变器";	break;
	case 4:		p->pszMsg = "第4路逆变器";	break;
	case 5:		p->pszMsg = "第5路逆变器";	break;
	case 6:		p->pszMsg = "第6路逆变器";	break;
	case 7:		p->pszMsg = "第7路逆变器";	break;
	case 8:		p->pszMsg = "第8路逆变器";	break;
	case 9:		p->pszMsg = "第9路逆变器";	break;
	case 10:	p->pszMsg = "第10路逆变器";	break;
	case 11:	p->pszMsg = "第11路逆变器";	break;
	case 12:	p->pszMsg = "第12路逆变器";	break;
	default:	p->pszMsg = "全部逆变器";	break;
	}
}

static void _OnBtnSet(HPARA hPara)
{
	TWin *pWin=GetActiveWin();
	TGfParamCfg *pLcdCfg;
	uint16 wBcd = 0;
	uint16 wData[PV_INV_MAX];
	uint8 byI;
	uint32 dataid;
	uint32 len;
	uint8 *pData;

	pLcdCfg = (TGfParamCfg *)(((size_t)pWin->hWinVar) + ArraySize(g_wsGfParam)*sizeof(PARA_WIN_STRUCT));
	if(!_parse_percent(pLcdCfg->szPercent, &wBcd))
	{
		MsgBox(NULL, "百分比格式错误");
		return;
	}

	if(pLcdCfg->lsInvNo.nSelectID == 0)
	{
		dataid = 0x04E608FF;
		for(byI=0; byI<PV_INV_MAX; byI++)
			wData[byI] = wBcd;
		pData = (uint8 *)wData;
		len = sizeof(wData);
	}
	else if((pLcdCfg->lsInvNo.nSelectID >= 1)&&(pLcdCfg->lsInvNo.nSelectID <= PV_INV_MAX))
	{
		dataid = 0x04E60800 + pLcdCfg->lsInvNo.nSelectID;
		wData[0] = wBcd;
		pData = (uint8 *)wData;
		len = sizeof(uint16);
	}
	else
	{
		MsgBox(NULL, "逆变器选择错误");
		return;
	}

	if(ondeal_GfParamSetEx(pLcdCfg->wMPNo, dataid, pData, len))
		MsgBox(NULL, "设置成功");
	else
		MsgBox(NULL, "设置失败");
}

void GfParamSet(HPARA hPara)
{
	TWin *pWin;
	TDCCfg *p;
	TGfParamCfg *pLcdCfg;
	PARA_WIN_STRUCT *pWinPara;

	pWin = WinOpenOnDesk();
	CHECKPTR0(pWin);
	p = &pWin->iCfg;
	pWin->hWinVar = MemAlloc(sizeof(TGfParamCfg) + ArraySize(g_wsGfParam)*sizeof(PARA_WIN_STRUCT));
	CHECKPTR0(pWin->hWinVar);
	pLcdCfg = (TGfParamCfg *)(((size_t)pWin->hWinVar) + ArraySize(g_wsGfParam)*sizeof(PARA_WIN_STRUCT));
	pWinPara = (PARA_WIN_STRUCT *)pWin->hWinVar;

	pWinPara[1].adwPara[1] = (size_t)&(pLcdCfg->lsParamType);
	pWinPara[3].adwPara[1] = (size_t)&(pLcdCfg->lsInvNo);
	pWinPara[5].adwPara[2] = (size_t)(pLcdCfg->szPercent);

	pLcdCfg->wMPNo = (uint16)(size_t)hPara;
	pLcdCfg->lsParamType.nSelectID = 0;
	pLcdCfg->lsParamType.nMaxNum = 1;
	pLcdCfg->lsInvNo.nSelectID = 0;
	pLcdCfg->lsInvNo.nMaxNum = PV_INV_MAX + 1;
	memset(pLcdCfg->szPercent, 0, sizeof(pLcdCfg->szPercent));
	DF_sprintf(pLcdCfg->szPercent, "000.0"); //光伏扩展:设置值定长XXX.X，默认000.0

	SetWinStruct(p, g_wsGfParam, ArraySize(g_wsGfParam), 1);
	WinOnActive(pWin);
}

static const WIN_STRUCT g_wsGfRead[] =
{
	{CT_STATIC, 0|PS_ROW_CENT,0,0, "数据类型", NULL, NULL, NULL, 0},
	{CT_LISTCTRL,0,9,19, NULL, NULL, _OnRdType, NULL, 0},

	{CT_STATIC, 3|PS_ROW_CENT,0,0, "逆变器", NULL, NULL, NULL, 0},
	{CT_LISTCTRL,3,9,19, NULL, NULL, _OnInvNo, NULL, 0},

	{CT_BTN,	8,PS_WIN_LEFT|6,6, "确定", NULL, _OnBtnRead, NULL, 0},
	{CT_BTN_CANCEL, 8,PS_WIN_RIGT|6,6, "取消",NULL, NULL, NULL, 0},
};

static const WIN_STRUCT g_wsGfParamRd[] =
{
	{CT_STATIC, 0|PS_ROW_CENT,0,0, "参数读取", NULL, NULL, NULL, 0},
	{CT_LISTCTRL,0,9,19, NULL, NULL, _OnParamRdType, NULL, 0},

	{CT_STATIC, 3|PS_ROW_CENT,0,0, "逆变器", NULL, NULL, NULL, 0},
	{CT_LISTCTRL,3,9,19, NULL, NULL, _OnInvNo, NULL, 0},

	{CT_BTN,	8,PS_WIN_LEFT|6,6, "确定", NULL, _OnBtnParamRead, NULL, 0},
	{CT_BTN_CANCEL, 8,PS_WIN_RIGT|6,6, "取消",NULL, NULL, NULL, 0},
};

static const WIN_STRUCT g_wsGfMenu[] =
{
	{CT_FIXED_MENU, 0, 0, 0, "参数设置", NULL, _OnGfMenuSet, NULL, 0},
	{CT_FIXED_MENU, 0, 0, 0, "参数读取", NULL, GfParamRead, NULL, 0},
	{CT_FIXED_MENU, 0, 0, 0, "数据读取", NULL, GfDataRead, NULL, 0},
};

static BOOL _pv_bcd_val(uint8 *p,uint8 itemLen,uint8 signAt,int32 *pVal)
{
	uint32 u = 0;
	uint8 i,b,sign = 0;

	for(i=0; i<itemLen; i++)
	{
		b = p[i];
		if((signAt != 0xFF)&&(i == signAt)&&(b & 0x80))
		{
			sign = 1;
			b = (uint8)(b & 0x7F);
		}
		u |= ((uint32)b) << (8*i);
	}
	if(!IsBCD(u))
		return FALSE;
	if(itemLen <= 2)
		*pVal = (int32)WBcd2Bin((uint16)u);
	else
		*pVal = (int32)DWBcd2Bin(u);
	if(sign)
		*pVal = 0 - *pVal;
	return TRUE;
}

static void _pv_fmt_item(char *dst,const char *name,int32 val,BOOL ok,uint32 scale,uint8 dec)
{
	uint32 av;

	if(!ok)
	{
		DF_sprintf(dst, "    %s:   XXX", name);
		return;
	}
	if(val < 0)
		av = (uint32)(0 - val);
	else
		av = (uint32)val;
	if(dec == 1)
		DF_sprintf(dst, "    %s:   %s%u.%u", name, (val<0)?"-":" ", av/scale, av%scale);
	else if(dec == 2)
		DF_sprintf(dst, "    %s:   %s%u.%02u", name, (val<0)?"-":" ", av/scale, av%scale);
	else if(dec == 3)
		DF_sprintf(dst, "    %s:   %s%u.%03u", name, (val<0)?"-":" ", av/scale, av%scale);
	else
		DF_sprintf(dst, "    %s:   %s%u.%04u", name, (val<0)?"-":" ", av/scale, av%scale);
}

static void _OnRdType(HPARA hPara)
{
	TListInfo *p=(TListInfo *)hPara;

	switch(p->nSelectID)
	{
	case PV_RD_VOL:	p->pszMsg = "电压";	break;
	case PV_RD_CUR:	p->pszMsg = "电流";	break;
	case PV_RD_P:	p->pszMsg = "有功功率";	break;
	case PV_RD_Q:	p->pszMsg = "无功功率";	break;
	case PV_RD_PF:	p->pszMsg = "功率因数";	break;
	default:		p->pszMsg = "电压";	break;
	}
}

static void _OnRdPaint(HPARA hPara,int nPage)
{
	TWin *pWin = GetActiveWin();
	TGfReadShow *pShow;
	int nInd;
	uint8 type,inv,item,nItem,itemLen;
	uint8 *pBlk;
	const char **names;
	int32 val;
	BOOL ok;

	pShow = (TGfReadShow *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	type = pShow->byType;
	if(type >= PV_RD_TYPE_NUM)
		type = PV_RD_VOL;
	if(pShow->byAll)
	{
		SetPageMax(PV_INV_MAX|MASK_PAGE_SHOW);
		if(nPage < 0)
			nPage = 0;
		if(nPage >= PV_INV_MAX)
			nPage = PV_INV_MAX-1;
		inv = (uint8)(nPage + 1);
	}
	else
	{
		SetPageMax(1);
		inv = pShow->byInv;
		nPage = 0;
	}
	SetLineInfo(FONT16, 0);
	SetTxtStyle(0, PS_WIN_LEFT);
	for(nInd=0; nInd<WS_TXT_SIZE; nInd++)
		pShow->Buf[nInd][0] = 0;
	nInd = 0;
	if(pShow->byPercent)
	{
		DF_sprintf(pShow->Buf[nInd++], "      有功功率百分比");
		DF_sprintf(pShow->Buf[nInd++], "      第%u路逆变器", inv);
		ok = _pv_bcd_val(pShow->raw + (uint16)nPage * 2, 2, 0xFF, &val);
		if(!ok)
			DF_sprintf(pShow->Buf[nInd++], "    设置值:   XXX");
		else
			DF_sprintf(pShow->Buf[nInd++], "    设置值:   %u.%u%%", (uint32)val/10, (uint32)val%10);
		return;
	}
	DF_sprintf(pShow->Buf[nInd++], "      %s", s_pvTitle[type]);
	DF_sprintf(pShow->Buf[nInd++], "      第%u路逆变器", inv);
	nItem = s_pvItemN[type];
	itemLen = s_pvItemL[type];
	pBlk = &pShow->raw[(uint16)nPage * (uint16)nItem * itemLen];
	if(type == PV_RD_CUR)
		names = s_pvNameI;
	else if(type == PV_RD_VOL)
		names = s_pvName3;
	else
		names = s_pvName4;
	for(item=0; item<nItem; item++)
	{
		ok = _pv_bcd_val(pBlk + (uint16)item*itemLen, itemLen, s_pvSignAt[type], &val);
		_pv_fmt_item(pShow->Buf[nInd++], names[item], val, ok, s_pvScale[type], s_pvDec[type]);
	}
}

static void _OnBtnRead(HPARA hPara)
{
	TWin *pWin = GetActiveWin();
	TGfReadCfg *pCfg;
	TGfReadShow *pShow;
	PARA_WIN_STRUCT *pWinPara;
	TWin *pShowWin;
	TDCCfg *p;
	uint32 di;
	uint8 type,invSel,byI;
	uint8 raw[256];

	pCfg = (TGfReadCfg *)(((size_t)pWin->hWinVar) + ArraySize(g_wsGfRead)*sizeof(PARA_WIN_STRUCT));
	type = (uint8)pCfg->lsType.nSelectID;
	invSel = (uint8)pCfg->lsInvNo.nSelectID;
	if(type >= PV_RD_TYPE_NUM)
		type = PV_RD_VOL;
	di = s_pvDiBase[type];
	if(invSel == 0)
		di += 0xFF;
	else if(invSel <= PV_INV_MAX)
		di += invSel;
	else
	{
		MsgBox(NULL, "读取失败");
		return;
	}
	memset(raw, 0xFF, sizeof(raw));
	if(!bDirectGetData(pCfg->wMPNo, &di, 1, raw, NULL))
	{
		MsgBox(NULL, "读取失败");
		return;
	}
	pShowWin = WinOpenOnDesk();
	CHECKPTR0(pShowWin);
	p = &pShowWin->iCfg;
	p->fOnPaint = (FV_HB)_OnRdPaint;
	pShowWin->hWinVar = MemAlloc(sizeof(TGfReadShow) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	CHECKPTR0(pShowWin->hWinVar);
	pShow = (TGfReadShow *)(((size_t)pShowWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	pWinPara = (PARA_WIN_STRUCT *)pShowWin->hWinVar;
	memset(pShow, 0, sizeof(*pShow));
	pShow->byType = type;
	pShow->byAll = (uint8)((invSel == 0) ? 1 : 0);
	pShow->byInv = (uint8)((invSel == 0) ? 1 : invSel);
	memcpy(pShow->raw, raw, sizeof(pShow->raw));
	for(byI=0; byI<WS_TXT_SIZE; byI++)
		pWinPara[byI].adwPara[2] = (size_t)pShow->Buf[byI];
	SetWinStruct(p, g_wsTxt, WS_TXT_SIZE, 1);
	WinOnActive(pShowWin);
}

static void _OnParamRdType(HPARA hPara)
{
	TListInfo *p=(TListInfo *)hPara;

	p->pszMsg = "有功功率百分比";
}

static void _OnBtnParamRead(HPARA hPara)
{
	TWin *pWin = GetActiveWin();
	TGfReadCfg *pCfg;
	TGfReadShow *pShow;
	PARA_WIN_STRUCT *pWinPara;
	TWin *pShowWin;
	TDCCfg *p;
	uint32 di;
	uint8 invSel,byI;
	uint8 raw[256];

	pCfg = (TGfReadCfg *)(((size_t)pWin->hWinVar) + ArraySize(g_wsGfParamRd)*sizeof(PARA_WIN_STRUCT));
	invSel = (uint8)pCfg->lsInvNo.nSelectID;
	di = 0x04E60800;
	if(invSel == 0)
		di += 0xFF;
	else if(invSel <= PV_INV_MAX)
		di += invSel;
	else
	{
		MsgBox(NULL, "读取失败");
		return;
	}
	memset(raw, 0xFF, sizeof(raw));
	if(!bDirectGetData(pCfg->wMPNo, &di, 1, raw, NULL))
	{
		MsgBox(NULL, "读取失败");
		return;
	}
	pShowWin = WinOpenOnDesk();
	CHECKPTR0(pShowWin);
	p = &pShowWin->iCfg;
	p->fOnPaint = (FV_HB)_OnRdPaint;
	pShowWin->hWinVar = MemAlloc(sizeof(TGfReadShow) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	CHECKPTR0(pShowWin->hWinVar);
	pShow = (TGfReadShow *)(((size_t)pShowWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	pWinPara = (PARA_WIN_STRUCT *)pShowWin->hWinVar;
	memset(pShow, 0, sizeof(*pShow));
	pShow->byPercent = 1;
	pShow->byAll = (uint8)((invSel == 0) ? 1 : 0);
	pShow->byInv = (uint8)((invSel == 0) ? 1 : invSel);
	memcpy(pShow->raw, raw, sizeof(pShow->raw));
	for(byI=0; byI<WS_TXT_SIZE; byI++)
		pWinPara[byI].adwPara[2] = (size_t)pShow->Buf[byI];
	SetWinStruct(p, g_wsTxt, WS_TXT_SIZE, 1);
	WinOnActive(pShowWin);
}

static void GfParamRead(HPARA hPara)
{
	TWin *pWin;
	TDCCfg *p;
	TGfReadCfg *pLcdCfg;
	PARA_WIN_STRUCT *pWinPara;

	pWin = WinOpenOnDesk();
	CHECKPTR0(pWin);
	p = &pWin->iCfg;
	pWin->hWinVar = MemAlloc(sizeof(TGfReadCfg) + ArraySize(g_wsGfParamRd)*sizeof(PARA_WIN_STRUCT));
	CHECKPTR0(pWin->hWinVar);
	pLcdCfg = (TGfReadCfg *)(((size_t)pWin->hWinVar) + ArraySize(g_wsGfParamRd)*sizeof(PARA_WIN_STRUCT));
	pWinPara = (PARA_WIN_STRUCT *)pWin->hWinVar;
	pWinPara[1].adwPara[1] = (size_t)&(pLcdCfg->lsType);
	pWinPara[3].adwPara[1] = (size_t)&(pLcdCfg->lsInvNo);
	pLcdCfg->wMPNo = s_gfMpNo;
	pLcdCfg->lsType.nSelectID = 0;
	pLcdCfg->lsType.nMaxNum = 1;
	pLcdCfg->lsInvNo.nSelectID = 0;
	pLcdCfg->lsInvNo.nMaxNum = PV_INV_MAX + 1;
	SetWinStruct(p, g_wsGfParamRd, ArraySize(g_wsGfParamRd), 1);
	WinOnActive(pWin);
}

static void GfDataRead(HPARA hPara)
{
	TWin *pWin;
	TDCCfg *p;
	TGfReadCfg *pLcdCfg;
	PARA_WIN_STRUCT *pWinPara;

	pWin = WinOpenOnDesk();
	CHECKPTR0(pWin);
	p = &pWin->iCfg;
	pWin->hWinVar = MemAlloc(sizeof(TGfReadCfg) + ArraySize(g_wsGfRead)*sizeof(PARA_WIN_STRUCT));
	CHECKPTR0(pWin->hWinVar);
	pLcdCfg = (TGfReadCfg *)(((size_t)pWin->hWinVar) + ArraySize(g_wsGfRead)*sizeof(PARA_WIN_STRUCT));
	pWinPara = (PARA_WIN_STRUCT *)pWin->hWinVar;
	pWinPara[1].adwPara[1] = (size_t)&(pLcdCfg->lsType);
	pWinPara[3].adwPara[1] = (size_t)&(pLcdCfg->lsInvNo);
	pLcdCfg->wMPNo = s_gfMpNo;
	pLcdCfg->lsType.nSelectID = 0;
	pLcdCfg->lsType.nMaxNum = PV_RD_TYPE_NUM;
	pLcdCfg->lsInvNo.nSelectID = 0;
	pLcdCfg->lsInvNo.nMaxNum = PV_INV_MAX + 1;
	SetWinStruct(p, g_wsGfRead, ArraySize(g_wsGfRead), 1);
	WinOnActive(pWin);
}

static void _OnGfMenuSet(HPARA hPara)
{
	GfParamSet((HPARA)(size_t)s_gfMpNo);
}

static void GfPvMenu(void)
{
	TWin *pWin;
	TDCCfg *p;

	pWin = WinOpenOnDesk();
	CHECKPTR0(pWin);
	p = &pWin->iCfg;
	SetLineInfoEx(FONT16, 0, p);
	SetWinStruct(p, g_wsGfMenu, ArraySize(g_wsGfMenu), 1);
	WinOnActive(pWin);
}

BOOL GfParamSelectMp(uint16 mpno)
{
	if(!csg_mp_IsValid(mpno))
	{
		MsgBox(NULL, "测量点无效");
		return FALSE;
	}
	s_gfMpNo = mpno;
	GfPvMenu();
	return TRUE;
}

#endif
