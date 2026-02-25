///////////////////////////////////////////////////////////////
//	文 件 名 : SetHplcHz.c
//	文件功能 : 设置HPLC频段
//	作    者 : 终端软件
//	创建时间 : 2025年10月05日
//	项目名称 : 南网基础应用
//	操作系统 : 
//	备    注 : 
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "module.h"
#include "lcd.h"
static void OnHzBtnOk(HPARA hObj);
static void OnHplcSet(HPARA hObj);
static void OnPwBtnOk(HPARA hObj);
static void OnPwSet(HPARA hObj);
static void OnModuleFac(HPARA hObj);
extern BOOL router_setParam(uint8 afn,uint32 dataId,uint8 *buf,uint8 len);

typedef struct _TLcdHzBtn{
	TListCtrl plcHz;
}TLcdHplcHz;

static const WIN_STRUCT g_wsHplcFunc[] =
{
	{CT_STATIC, 0|PS_ROW_CENT,PS_WIN_CENT,0, "宽带载波频段", NULL, NULL, NULL, 0},

	{CT_STATIC, 6|PS_ROW_CENT,0,0, "工作频段:", NULL, NULL, NULL, 0},
	{CT_LISTCTRL,6,9,17, NULL,	NULL, OnHplcSet, NULL, 0},
	
	{CT_BTN_OK,	12,PS_WIN_LEFT|4,6, "设置", NULL, OnHzBtnOk, NULL, 0},
	{CT_BTN_CANCEL,	12,PS_WIN_CENT|4,6, "取消",NULL, NULL, NULL, 0},
};

static void OnHplcSet(HPARA hObj)
{
	TListInfo *p=(TListInfo *)hObj;
	
	switch(p->nSelectID)
	{
	case 0: p->pszMsg = "0:1.953~11.96MHz";	break;
	case 1: p->pszMsg = "1:2.441~5.615MHz";	break;
	case 2: p->pszMsg = "2:0.781~2.930MHz";	break;
	}
}

static void OnHzBtnOk(HPARA hObj)
{
	TWin *pWin=GetActiveWin();
	TLcdHplcHz *pLcdCfg=(TLcdHplcHz *)(((size_t)pWin->hWinVar)+ArraySize(g_wsHplcFunc)*sizeof(PARA_WIN_STRUCT));
	uint8 hplcHz;
	
	hplcHz = pLcdCfg->plcHz.nSelectID;
	if(sys_CSGxxParaWrite(0,0xE0000040,&hplcHz,1))
	{
		MsgBoxAutoClose( "提示","修改失败!",2);	
	}
}

void MenuHplcHzSet(HPARA hUser)
{
	TWin *pWin;
	TDCCfg *p;
	TLcdHplcHz *pLcdCfg;
	PARA_WIN_STRUCT *pWinPara;
	uint8 plcHz;
	
	pWin=WinOpenOnDesk();
	if(NULL==pWin)
		return ;
	pWin->hWinVar = MemAlloc(sizeof(TLcdHplcHz) + ArraySize(g_wsHplcFunc)*sizeof(PARA_WIN_STRUCT));
	pLcdCfg	= (TLcdHplcHz *)(((size_t)pWin->hWinVar) + ArraySize(g_wsHplcFunc)*sizeof(PARA_WIN_STRUCT));
	pWinPara	= (PARA_WIN_STRUCT *)pWin->hWinVar;
	
	pWinPara[2].adwPara[1] = (size_t)&(pLcdCfg->plcHz);
	
	if(sys_CSGxxParaRead(0,0xE0000040,&plcHz,1)==CSG_PARAM_SUCCESS)
		pLcdCfg->plcHz.nSelectID = plcHz;
	else
		pLcdCfg->plcHz.nSelectID = 0;
	if(pLcdCfg->plcHz.nSelectID >= 3)
		pLcdCfg->plcHz.nSelectID = 0;
	pLcdCfg->plcHz.nMaxNum = 3;
	
	p=&pWin->iCfg;
	SetLineInfoEx(FONT16, 0, p );
	SetWinStruct( p, g_wsHplcFunc, ArraySize(g_wsHplcFunc), 1 );
	WinOnActive(pWin);
}

/*******************************************分界线*******************************************/
typedef struct _TLcdPowerBtn{
	TListCtrl pw;
	TListCtrl fac;
}TLcdCcoPw;

static const WIN_STRUCT g_wsPwFunc[] =
{
	{CT_STATIC, 0|PS_ROW_CENT,PS_WIN_CENT,0, "本地通信发射功率", NULL, NULL, NULL, 0},
		
// 	{CT_STATIC, 2|PS_ROW_CENT,0,0, "HPLC:", NULL, NULL, NULL, 0},
// 	{(CTRL_TYPE)(CT_EDIT|CT_E_DIT),2,9,10, NULL,NULL, NULL, NULL, 3},
// 	{CT_STATIC, 2|PS_ROW_CENT,20,0, "SBuv", NULL, NULL, NULL, 0},
// 	
// 	{CT_STATIC, 4|PS_ROW_CENT,0,0, "HRF:", NULL, NULL, NULL, 0},
// 	{(CTRL_TYPE)(CT_EDIT|CT_E_DIT),4,9,10, NULL,NULL, NULL, NULL, 3},
// 	{CT_STATIC, 4|PS_ROW_CENT,20,0, "dBM", NULL, NULL, NULL, 0},

	{CT_STATIC, 4|PS_ROW_CENT,0,0, "状态:", NULL, NULL, NULL, 0},
	{CT_LISTCTRL,4,9,10, NULL,	NULL, OnPwSet, NULL, 0},

	{CT_STATIC, 8|PS_ROW_CENT,0,0, "厂商:", NULL, NULL, NULL, 0},
	{CT_LISTCTRL,8,9,10, NULL,	NULL, OnModuleFac, NULL, 0},
	
	{CT_BTN,	12,PS_WIN_LEFT|4,6, "确定", NULL, OnPwBtnOk, NULL, 0},
	{CT_BTN_CANCEL,	12,PS_WIN_CENT|4,6, "取消",NULL, NULL, NULL, 0},
};

static void OnPwSet(HPARA hObj)
{
	TListInfo *p=(TListInfo *)hObj;
	
	switch(p->nSelectID)
	{
	case 0: p->pszMsg = "开启";	break;
	case 1: p->pszMsg = "关闭";	break;
	}
}

static void OnModuleFac(HPARA hObj)
{
	TListInfo *p=(TListInfo *)hObj;
	
	switch(p->nSelectID)
	{
	case 0: p->pszMsg = "航天中电";	break;
	case 1: p->pszMsg = "备用";	break;
	}
}


static void OnPwBtnOk(HPARA hObj)
{
	TWin *pWin=GetActiveWin();
	TLcdCcoPw *pLcdCfg=(TLcdCcoPw *)(((size_t)pWin->hWinVar)+ArraySize(g_wsPwFunc)*sizeof(PARA_WIN_STRUCT));	
	uint8 index = module_getFunIndex(MODULE_TYPE_LOCAL,1);
	
	if(0xFF != index)
	{
		uint8 chip[3]={0};
		
		module_getIndexInfo(index,4,chip,2);
		if((pLcdCfg->fac.nSelectID == 0)
			&&(chip[0] == 'H')&&(chip[1]=='T'))
		{//航天中电
			uint8 buf[14]={0};

			buf[0] = 0xBE;
			buf[1] = 0xBA;
			buf[11] = pLcdCfg->pw.nSelectID?0:5;
			buf[12] = 137;
			buf[13] = 15;
			router_setParam(0xF0,0xE802F0DB,buf,14);
			MsgBoxAutoClose( "提示","设置成功!",2);
		}
		else
		{
			MsgBoxAutoClose( "提示","厂商与模组不匹配!",2);	
		}
	}
	else
	{
		MsgBoxAutoClose( "提示","未识别到模块!",2);	
	}
}

void MenuCcoPwSet(HPARA hUser)
{
	TWin *pWin;
	TDCCfg *p;
	TLcdCcoPw *pLcdCfg;
	PARA_WIN_STRUCT *pWinPara;
	
	pWin=WinOpenOnDesk();
	if(NULL==pWin)
		return ;
	pWin->hWinVar = MemAlloc(sizeof(TLcdCcoPw) + ArraySize(g_wsPwFunc)*sizeof(PARA_WIN_STRUCT));
	pLcdCfg	= (TLcdCcoPw *)(((size_t)pWin->hWinVar) + ArraySize(g_wsPwFunc)*sizeof(PARA_WIN_STRUCT));
	pWinPara	= (PARA_WIN_STRUCT *)pWin->hWinVar;
	
	pWinPara[2].adwPara[1] = (size_t)&(pLcdCfg->pw);
	pWinPara[4].adwPara[1] = (size_t)&(pLcdCfg->fac);
	
	pLcdCfg->pw.nSelectID = 0;
	pLcdCfg->pw.nMaxNum = 2;

	pLcdCfg->fac.nSelectID = 0;
	pLcdCfg->fac.nMaxNum = 2;
	
	p=&pWin->iCfg;
	SetLineInfoEx(FONT16, 0, p );
	SetWinStruct( p, g_wsPwFunc, ArraySize(g_wsPwFunc), 1 );
	WinOnActive(pWin);
}
