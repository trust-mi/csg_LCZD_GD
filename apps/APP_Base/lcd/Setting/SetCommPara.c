///////////////////////////////////////////////////////////////
//	文 件 名 : SetCommPara.c
//	文件功能 : 设置通道参数
//	作    者 : 终端软件
//	创建时间 : 2025年10月05日
//	项目名称 : 南网基础应用
//	操作系统 : 
//	备    注 : 
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
extern void SetCommPara(HPARA hPara);
extern void setOperatorParam(HPARA hPara);
extern void CheckPass( FV_H fvh ,HPARA hPara);

static const WIN_STRUCT g_wsSPM[] =
{
	{CT_FIXED_MENU, 0, PS_WIN_LEFT, 0, "通讯参数设置", NULL, SetCommPara, NULL, 0},
	{CT_FIXED_MENU, 0, PS_WIN_LEFT, 0, "扩展参数设置", NULL, setOperatorParam,NULL, 0},
};

void _SetCommunicatePara(HPARA hPara)
{
TWin *pWin;
TDCCfg *p;
	
	pWin	= WinOpenOnDesk();
	if(NULL == pWin)
		return;
	p=&pWin->iCfg;
	SetWinStruct( p, g_wsSPM, ArraySize(g_wsSPM), 1 );
	SetLineInfoEx( FONT16, 4, p );
	WinOnActive(pWin);
}

void SetCommunicatePara(HPARA hPara)
{
	CheckPass(_SetCommunicatePara,0);
}
