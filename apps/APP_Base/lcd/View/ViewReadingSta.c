///////////////////////////////////////////////////////////////
//	文 件 名 : ViewReadingStat.c
//	文件功能 : 抄表统计数据
//	作    者 : 终端软件
//	创建时间 : 2025年10月05日
//	项目名称 : 南网基础应用
//	操作系统 :
//	备    注 :
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
extern const WIN_STRUCT g_wsTxt[WS_TXT_SIZE];

typedef struct _TLcdCBInfo{
	char Buf[WS_TXT_SIZE][31];
}TLcdCBInfo;

static void _showStat(uint8 type)
{
	TWin *pWin = GetActiveWin();
	TLcdCBInfo *pCfg = (TLcdCBInfo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	uint8 index=0;
	uint16 totalNum = 0;
	uint16 succNum = 0;
	
	
	SetLineInfo(FONT16,4);
	SetTxtStyle(0,PS_WIN_LEFT|0);
	DF_sprintf(pCfg->Buf[index++], "      %s正向有功抄表统计",type==0?"日":"月");
	totalNum = GetMPNum(0,NULL);
	DF_sprintf(pCfg->Buf[index++], "电能表总数量:%u",totalNum);
	succNum = getFailNum(type,TRUE);
	if (succNum > totalNum)
		succNum = totalNum;
	DF_sprintf(pCfg->Buf[index++], "抄表成功数量:%u",succNum);
	
	DF_sprintf(pCfg->Buf[index++], "抄表失败数量:%u",totalNum - succNum);
}

static void OnPaint(HPARA hPara,int nPage)
{
	SetPageMax(2);
	switch(nPage)
	{
	case 0:	
	case 1:		_showStat((uint8)(nPage));	break;
	default:	return;
	}
}

void MeterReadStat(HPARA hPara)
{
	TWin *pWin=WinOpenOnDesk();
	TLcdCBInfo *pCfgPara;
	PARA_WIN_STRUCT *pWinPara;
	TDCCfg *p;
	uint8 byI;
	
	CHECKPTR0(pWin);
	p = &pWin->iCfg;
	p->fOnPaint  = OnPaint;
	p->fOnTimeOut	= StdTimeOut;
	pWin->hWinVar = MemAlloc(sizeof(TLcdCBInfo) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	pCfgPara	= (TLcdCBInfo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	pWinPara	= (PARA_WIN_STRUCT *)pWin->hWinVar;
	for(byI=0;byI<WS_TXT_SIZE;byI++)
	{
		pWinPara[byI].adwPara[2] = (size_t)pCfgPara->Buf[byI];
	}
	SetLineInfoEx(FONT16, 0, p );
	SetWinStruct( p, g_wsTxt, ArraySize(g_wsTxt), 1 );//2
	WinOnActive(pWin);
}


