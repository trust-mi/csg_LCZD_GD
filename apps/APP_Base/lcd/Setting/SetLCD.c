///////////////////////////////////////////////////////////////
//	文 件 名 : SetLCD.c
//	文件功能 : 调节液晶对比度&亮度
//	作    者 : 终端软件
//	创建时间 : 2025年10月05日
//	项目名称 : 南网基础应用
//	操作系统 : 
//	备    注 : 
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
extern void SetContrast(int32 nLevel);
static void OnBtnSet(HPARA hPara);
static int32 _lastLcdRadio = -1;

typedef struct _TLcdScreenSet{
	int32 nRatio;
}TLcdScreenSet;

static const WIN_STRUCT g_wsLSM[]=
{
	{CT_STATIC, 2|PS_ROW_CENT,	PS_WIN_CENT,0, "液晶调节", NULL, NULL,		NULL,	0},
		
	{CT_STATIC, 5|PS_ROW_CENT,	PS_WIN_CENT,0, "对比度",	NULL, NULL,		NULL,	0},
	{CT_BTN,	5,				2,			3,		"-",	NULL, OnBtnSet, NULL,	CONTRAST_MINUS},
	{CT_BTN,	5,				24,			3,		"+",	NULL, OnBtnSet, NULL,	CONTRAST_PLUS},
	
 	{CT_STATIC, 8|PS_ROW_CENT,	PS_WIN_CENT,0, "背光亮度",	NULL, NULL,		NULL,	0},
 	{CT_BTN,	8,				2,			3,		"-",	NULL, OnBtnSet, NULL,	BACKLIGHT_MINUS},
 	{CT_BTN,	8,				24,			3,		"+",	NULL, OnBtnSet, NULL,	BACKLIGHT_PLUS},
	
};

void LcdSet(HPARA hPara)
{
TWin *pWin;
TDCCfg *p;
TLcdScreenSet *pLcdCfg;
	
	pWin = WinOpenOnDesk();
	CHECKPTR0(pWin);

	pWin->hWinVar = MemAlloc(sizeof(TLcdScreenSet) + ArraySize(g_wsLSM)*sizeof(PARA_WIN_STRUCT));
	pLcdCfg	= (TLcdScreenSet *)(((size_t)pWin->hWinVar) + ArraySize(g_wsLSM)*sizeof(PARA_WIN_STRUCT));

	if((_lastLcdRadio >= 0) && (_lastLcdRadio <= 15))
		pLcdCfg->nRatio = _lastLcdRadio;	
	else
		pLcdCfg->nRatio = 8; //对比度0-15，8最合适

	p = &pWin->iCfg;
	SetWinStruct(p, g_wsLSM, ArraySize(g_wsLSM), 1);
	SetLineInfoEx(FONT16, 4, p );
	WinOnActive(pWin);
}

static void OnBtnSet(HPARA hPara)
{
TWin *pWin=GetActiveWin();
TLcdScreenSet *pLcdCfg=(TLcdScreenSet *)(((size_t)pWin->hWinVar)+ArraySize(g_wsLSM)*sizeof(PARA_WIN_STRUCT));
int32 nType;
	
	nType = (int32)(size_t)hPara;
	switch(nType)
	{
	case CONTRAST_MINUS:
		if (pLcdCfg->nRatio)
		{
			pLcdCfg->nRatio --;
			_lastLcdRadio = pLcdCfg->nRatio;
			SetContrast(pLcdCfg->nRatio);
		}
		break;
	case CONTRAST_PLUS:
		if (pLcdCfg->nRatio < 15)
		{
			pLcdCfg->nRatio ++;
			_lastLcdRadio = pLcdCfg->nRatio;
			SetContrast(pLcdCfg->nRatio);
		}
		break;
	default:
		break;
	}
}
