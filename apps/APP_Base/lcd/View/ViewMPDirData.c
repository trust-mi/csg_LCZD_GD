///////////////////////////////////////////////////////////////
//	文 件 名 : ViewMPDirData.c
//	文件功能 : 查看计量点立即抄表数据
//	作    者 : 终端软件
//	创建时间 : 2025年10月05日
//	项目名称 : 南网基础应用
//	操作系统 : 
//	备    注 : 
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
static BOOL bDirectRead = FALSE;
static void OnPaint(HPARA hPara,int nPage);
static void OnDestroy(HPARA hPara);
static void OnCreate(HPARA hPara);
extern const WIN_STRUCT g_wsTxt[WS_TXT_SIZE];
extern uint8 byLineShow;
extern uint16 g_LCDMPNo;
//extern uint32 DWSub33(uint32 dwData);
extern void _app_lcd_screen_refresh(void);
extern BOOL bDirectGetData(uint16 wMPNo,uint32 *pDIList,uint8 byDINum,uint8 *pOutBuf,uint8 *status);

BOOL TransparentDI(uint16 wMPNo,uint32 dwDI,uint8 **pRxBuf,uint8 *pRxLen);
typedef struct TLcdDirectData{
	char Buf[WS_TXT_SIZE][31];
	uint16 wNo;
}TLcdDirectData;
///////////////////////////////////////////////////////////////
/* 立即抄表:645数据块实时抄读。电能只显示总尖峰平谷。测量点0为交采，读终端本体 */
enum{
	DIR_P_IMP = 0,
	DIR_P_EXP,
	DIR_Q_IMP,
	DIR_Q_EXP,
	DIR_U,
	DIR_I,
	DIR_P,
	DIR_Q,
	DIR_PF,
	DIR_TYPE_NUM
};

typedef struct _TDirSel{
	uint16		wMPNo;
	TListCtrl	lsType;
}TDirSel;

static uint8 s_dirType;
static const uint32 s_dirDi[DIR_TYPE_NUM] = {
	0x0001FF00,0x0002FF00,0x0003FF00,0x0004FF00,
	0x0201FF00,0x0202FF00,0x0203FF00,0x0204FF00,0x0206FF00
};
static const uint8 s_dirN[DIR_TYPE_NUM] = {5,5,5,5,3,3,4,4,4};
static const uint8 s_dirL[DIR_TYPE_NUM] = {4,4,4,4,2,3,3,3,2};
static const uint8 s_dirSign[DIR_TYPE_NUM] = {0xFF,0xFF,3,3,0xFF,2,2,2,1};
static const uint32 s_dirScale[DIR_TYPE_NUM] = {100,100,100,100,10,1000,10000,10000,1000};
static const uint8 s_dirDec[DIR_TYPE_NUM] = {2,2,2,2,1,3,4,4,3};
static const uint16 s_dirCiBase[4] = {0,5,10,15};
static const uint16 s_dirAiBase[5] = {0,3,6,10,14};
static const char *s_rateName[] = {"总","尖","峰","平","谷"};
static const char *s_abcName[] = {"总","A","B","C"};
static const char *s_uName[] = {"Ua","Ub","Uc"};
static const char *s_iName[] = {"Ia","Ib","Ic"};
static const char *s_dirTitle[DIR_TYPE_NUM] = {
	"正向有功电能","反向有功电能","正向无功电能","反向无功电能",
	"电压","电流","有功功率","无功功率","功率因数"
};
static const char *s_dirUnit[DIR_TYPE_NUM] = {"kWh","kWh","kvarh","kvarh","V","A","kW","kvar",""};


static void _OnDirType(HPARA hPara);
static void _OnDirOk(HPARA hPara);
static void _dir_open_show(void);

static const WIN_STRUCT g_wsDirSel[] =
{
	{CT_STATIC, 0|PS_ROW_CENT,0,0, "数据项", NULL, NULL, NULL, 0},
	{CT_LISTCTRL,0,9,18, NULL, NULL, _OnDirType, NULL, 0},
	{CT_BTN, 8,PS_WIN_LEFT|6,6, "确定", NULL, _OnDirOk, NULL, 0},
	{CT_BTN_CANCEL, 8,PS_WIN_RIGT|6,6, "取消", NULL, NULL, NULL, 0},
};

static BOOL _dir_pick(uint8 *p,uint8 itemLen,uint8 signAt,int32 *pVal)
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

static void _dir_dd_line(char *dst,const char *name,int32 val,BOOL ok)
{
	uint32 av;

	if(!ok)
	{
		DF_sprintf(dst, "    %s:------.--", name);
		return;
	}
	if(val < 0)
		av = (uint32)(0 - val);
	else
		av = (uint32)val;
	if(val < 0)
		DF_sprintf(dst, "    %s:-%u.%02u", name, av/100, av%100);
	else
		DF_sprintf(dst, "    %s:%u.%02u", name, av/100, av%100);
}

static void _dir_num_line(char *dst,const char *name,int32 val,BOOL ok,uint32 scale,uint8 dec)
{
	uint32 av;
	const char *inv1 = "---.-";
	const char *inv3 = "---.---";
	const char *inv4 = "--.----";
	const char *inv;

	if(dec == 1)
		inv = inv1;
	else if(dec == 3)
		inv = inv3;
	else
		inv = inv4;
	if(!ok)
	{
		DF_sprintf(dst, "    %s:%s", name, inv);
		return;
	}
	if(val < 0)
		av = (uint32)(0 - val);
	else
		av = (uint32)val;
	if(dec == 1)
		DF_sprintf(dst, "    %s:%s%u.%u", name, (val<0)?"-":"", av/scale, av%scale);
	else if(dec == 3)
		DF_sprintf(dst, "    %s:%s%u.%03u", name, (val<0)?"-":"", av/scale, av%scale);
	else
		DF_sprintf(dst, "    %s:%s%u.%04u", name, (val<0)?"-":"", av/scale, av%scale);
}

static const char *_dir_item_name(uint8 type,uint8 item)
{
	if(type <= DIR_Q_EXP)
		return s_rateName[item];
	if(type == DIR_U)
		return s_uName[item];
	if(type == DIR_I)
		return s_iName[item];
	return s_abcName[item];
}

static void _dir_show_time(TLcdDirectData *pCfg,int *pInd)
{
	TTime tTime;

	if(*pInd >= WS_TXT_SIZE)
		return;
	GetTime(&tTime);
	DF_sprintf(pCfg->Buf[(*pInd)++], "    时间%02d/%02d/%02d %02d:%02d", tTime.wYear%100, tTime.Mon, tTime.Day, tTime.Hour, tTime.Min);
}
static void _dir_paint_jc(TLcdDirectData *pCfg,uint8 type)
{
	int nInd,i;
	uint32 dw = 0;
	int32 ai,val;
	BOOL ok;
	BOOL sub800;
	uint16 base;

	nInd = 0;
	DF_sprintf(pCfg->Buf[nInd++], "    %s%s%s", s_dirTitle[type], s_dirUnit[type][0]?" ":"", s_dirUnit[type]);
	if(type <= DIR_Q_EXP)
	{
		base = s_dirCiBase[type];
		for(i=0; i<5; i++)
		{
			ok = mpReadCI(g_LCDMPNo, (uint32)(base+i), &dw);
			val = (int32)dw;
			if((type == DIR_Q_IMP)||(type == DIR_Q_EXP))
				_dir_dd_line(pCfg->Buf[nInd++], s_rateName[i], val, ok);
			else
				_dir_dd_line(pCfg->Buf[nInd++], s_rateName[i], (ok?(int32)dw:0), ok);
		}
		_dir_show_time(pCfg, &nInd);
		return;
	}
	base = s_dirAiBase[type-DIR_U];
	sub800 = (BOOL)((type == DIR_I)||(type == DIR_P)||(type == DIR_Q));
	for(i=0; i<s_dirN[type]; i++)
	{
		ok = mpReadAI(g_LCDMPNo, (uint32)(base+i), &ai);
		if(ok && sub800 && (ai > 800000))
			ai = ai - 800000;
		_dir_num_line(pCfg->Buf[nInd++], _dir_item_name(type,(uint8)i), ai, ok, s_dirScale[type], s_dirDec[type]);
	}
	_dir_show_time(pCfg, &nInd);
}

static void _dir_paint_645(TLcdDirectData *pCfg,uint8 type,uint8 *data,BOOL okRead,uint8 status)
{
	int nInd,i;
	int32 val;
	BOOL ok;
	uint8 itemLen;

	nInd = 0;
	DF_sprintf(pCfg->Buf[nInd++], "    %s%s%s", s_dirTitle[type], s_dirUnit[type][0]?" ":"", s_dirUnit[type]);
	if(!okRead)
	{
		DF_sprintf(pCfg->Buf[nInd++], "    不支持");
		return;
	}
	if(status == 1)
	{
		DF_sprintf(pCfg->Buf[nInd++], "    通讯正常");
		return;
	}
	itemLen = s_dirL[type];
	for(i=0; i<s_dirN[type]; i++)
	{
		ok = _dir_pick(data + (uint16)i*itemLen, itemLen, s_dirSign[type], &val);
		if(type <= DIR_Q_EXP)
			_dir_dd_line(pCfg->Buf[nInd++], _dir_item_name(type,(uint8)i), val, ok);
		else
			_dir_num_line(pCfg->Buf[nInd++], _dir_item_name(type,(uint8)i), val, ok, s_dirScale[type], s_dirDec[type]);
	}
	_dir_show_time(pCfg, &nInd);
}

static void _OnDirType(HPARA hPara)
{
	TListInfo *p=(TListInfo *)hPara;

	if(p->nSelectID < DIR_TYPE_NUM)
		p->pszMsg = (char *)s_dirTitle[p->nSelectID];
	else
		p->pszMsg = (char *)s_dirTitle[0];
}

static void _dir_open_show(void)
{
TWin *pWin=WinOpenOnDesk();
TLcdDirectData *pCfgPara;
PARA_WIN_STRUCT *pWinPara;
TDCCfg *p;
uint8 byI;

	CHECKPTR0(pWin);
	p = &(pWin->iCfg);
	bDirectRead = TRUE;
	p->fOnPaint  = OnPaint;
	p->fOnDestroy = OnDestroy;
	p->fOnCreate = OnCreate;
	pWin->hWinVar = MemAlloc(sizeof(TLcdDirectData) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	pCfgPara	= (TLcdDirectData *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	p->hObj = &pCfgPara->wNo;
	pWinPara	= (PARA_WIN_STRUCT *)pWin->hWinVar;
	pCfgPara->wNo = g_LCDMPNo;
	for(byI=0;byI<WS_TXT_SIZE;byI++)
		pWinPara[byI].adwPara[2] = (size_t)pCfgPara->Buf[byI];
	SetWinStruct(p, g_wsTxt, WS_TXT_SIZE, 1);
	WinOnActive(pWin);
}

static void _OnDirOk(HPARA hPara)
{
	TWin *pWin = GetActiveWin();
	TDirSel *pCfg;

	pCfg = (TDirSel *)(((size_t)pWin->hWinVar) + ArraySize(g_wsDirSel)*sizeof(PARA_WIN_STRUCT));
	s_dirType = (uint8)pCfg->lsType.nSelectID;
	if(s_dirType >= DIR_TYPE_NUM)
		s_dirType = DIR_P_IMP;
	_dir_open_show();
}

void MeterDirectData(HPARA hPara)
{
TWin *pWin;
TDCCfg *p;
TDirSel *pCfg;
PARA_WIN_STRUCT *pWinPara;

	pWin = WinOpenOnDesk();
	CHECKPTR0(pWin);
	p = &pWin->iCfg;
	pWin->hWinVar = MemAlloc(sizeof(TDirSel) + ArraySize(g_wsDirSel)*sizeof(PARA_WIN_STRUCT));
	CHECKPTR0(pWin->hWinVar);
	pCfg = (TDirSel *)(((size_t)pWin->hWinVar) + ArraySize(g_wsDirSel)*sizeof(PARA_WIN_STRUCT));
	pWinPara = (PARA_WIN_STRUCT *)pWin->hWinVar;
	pWinPara[1].adwPara[1] = (size_t)&(pCfg->lsType);
	pCfg->wMPNo = g_LCDMPNo;
	pCfg->lsType.nSelectID = 0;
	pCfg->lsType.nMaxNum = DIR_TYPE_NUM;
	SetLineInfoEx(FONT16, 0, p);
	SetWinStruct(p, g_wsDirSel, ArraySize(g_wsDirSel), 1);
	WinOnActive(pWin);
}
void OnDestroy(HPARA hPara)
{
	byLineShow = 0;
}

void OnCreate(HPARA hPara)
{
	SetPageMax(1);
}

void OnPaint(HPARA hPara,int nPage)
{
TWin *pWin=GetActiveWin();
TLcdDirectData *pCfg=(TLcdDirectData *)(((size_t)pWin->hWinVar)+ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nInd;
uint32 dwValue;
uint32 dwDI;
uint16 wMPNo;
uint8 Data[256];
uint8 status = 0;
uint8 type;
BOOL okRead;

	if (!bDirectRead)
		return;
	bDirectRead = FALSE;
	for(nInd=0; nInd<WS_TXT_SIZE; nInd++)
		pCfg->Buf[nInd][0] = 0;
	nInd = 0;
	wMPNo = g_LCDMPNo;
	type = s_dirType;
	if(type >= DIR_TYPE_NUM)
		type = DIR_P_IMP;
	byLineShow = 0;
	SetLineInfo(FONT16, 0);
	SetTxtStyle(0, PS_WIN_LEFT);
	if((wMPNo != 0) && (!csg_mp_IsValid(wMPNo)))
	{
		DF_sprintf(pCfg->Buf[nInd++], "    计量点无效");
		bDirectRead = FALSE;
		return;
	}
	/* 测量点0是交采，读终端本体 */
	if(wMPNo == 0)
	{
		bDirectRead = FALSE;
		_dir_paint_jc(pCfg, type);
		return;
	}
	if(csg_mp_IsGy97(wMPNo) && (type != DIR_P_IMP))
	{
		bDirectRead = FALSE;
		DF_sprintf(pCfg->Buf[nInd++], "    %s%s%s", s_dirTitle[type], s_dirUnit[type][0]?" ":"", s_dirUnit[type]);
		DF_sprintf(pCfg->Buf[nInd++], "    不支持");
		return;
	}
	if(csg_mp_IsGy97(wMPNo))
		dwDI = 0x9010;
	else
		dwDI = s_dirDi[type];
	MsgBox(NULL,"正在抄表，请等待...");
#if (MOS_LINUX)
	_app_lcd_screen_refresh();
#endif
	memset(Data,0xFF,sizeof(Data));
	bDirectRead = FALSE;
	status = 0;
	okRead = bDirectGetData(wMPNo,&dwDI,1,Data,&status);
	WinClose();
	if(csg_mp_IsGy97(wMPNo))
	{
		DF_sprintf(pCfg->Buf[nInd++], "    %s%s%s", s_dirTitle[type], s_dirUnit[type][0]?" ":"", s_dirUnit[type]);
		if(okRead && (status != 1))
		{
			dwValue = DWBcd2Bin(MDW(Data[3],Data[2],Data[1],Data[0]));
			_dir_dd_line(pCfg->Buf[nInd++], "总", (int32)dwValue, TRUE);
		}
		else if(status == 1)
			DF_sprintf(pCfg->Buf[nInd++], "    通讯正常");
		else
			_dir_dd_line(pCfg->Buf[nInd++], "总", 0, FALSE);
		_dir_show_time(pCfg, &nInd);
		return;
	}
	_dir_paint_645(pCfg, type, Data, TRUE, status);
}
