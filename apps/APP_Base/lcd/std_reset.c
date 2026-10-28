///////////////////////////////////////////////////////////////
//	文 件 名 : Std_Reset.c
//	文件功能 : 系统复位管理
//	作    者 : 终端软件
//	创建时间 : 2025年10月05日
//	项目名称 : 南网基础应用
//	操作系统 : 
//	备    注 : 
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
#include "SdataCenter.h"
#include "Sappmanager.h"
#include "csgFunc.h"
typedef struct _TLcdReset{
	uint8	byType;
	char szDesc[2][40];
}TLcdReset;
static void OnBtnOk(HPARA hObj);
extern void SystemReset(char *Msg);
extern void clear_taskcfg_factory(void);
#ifdef FUNC_DATASHARE
extern void del_pdshare_model(BOOL isMeter);
#endif

const WIN_STRUCT g_wsLR[] = {
	{CT_STATIC,								3,			PS_WIN_CENT,	0,	NULL,	NULL,	NULL,	NULL, 0},
	{CT_STATIC,								5,			PS_WIN_CENT,	0,	NULL,	NULL,	NULL,	NULL, 0},
	{CT_BTN_OK,								9,			PS_WIN_LEFT|6,	6,	"确定", NULL,	OnBtnOk,NULL, 0},
	{(CTRL_TYPE)(CT_BTN_CANCEL|CT_DEFAULT),	9,			PS_WIN_RIGT|6,	6,	"取消",	NULL,	NULL,	NULL, 0},
};

static void OnPaint(HPARA hPara,BOOL bActive)
{
TWin *pWin=GetActiveWin();
TLcdReset *pLcdCfg=(TLcdReset *)(((size_t)pWin->hWinVar)+ArraySize(g_wsLR)*sizeof(PARA_WIN_STRUCT));

	memset(pLcdCfg->szDesc,0,sizeof(pLcdCfg->szDesc));
	if(pLcdCfg->byType == 0)
	{
		DF_sprintf(pLcdCfg->szDesc[0],"应用将被复位");
	}
	if(pLcdCfg->byType == 1)
	{
		DF_sprintf(pLcdCfg->szDesc[0],"数据将被清除");
	}
	else if(pLcdCfg->byType == 2)
	{
		DF_sprintf(pLcdCfg->szDesc[0],"恢复出厂参数");
		DF_sprintf(pLcdCfg->szDesc[1],"(保留通信参数)");
	}
	else if(pLcdCfg->byType == 3)
	{
		DF_sprintf(pLcdCfg->szDesc[0],"所有表档案将被清除");
	}
	else if(pLcdCfg->byType == 4)
	{
		DF_sprintf(pLcdCfg->szDesc[0],"任务将被清除");
	}
	else if(pLcdCfg->byType == 5)
	{
		DF_sprintf(pLcdCfg->szDesc[0],"抄表配置将被清除");
	}
	else if(pLcdCfg->byType == 7)
	{
		DF_sprintf(pLcdCfg->szDesc[0],"录波文件将被清除");
	}
}

void LcdReset(uint8 byType)
{
TWin *pWin;
TDCCfg *p;
TLcdReset *pLcdCfg;
PARA_WIN_STRUCT *pWinPara;
	
	pWin=WinOpenOnDesk();
	if(NULL==pWin)
		return;
	pWin->hWinVar = MemAlloc(sizeof(TLcdReset) + ArraySize(g_wsLR)*sizeof(PARA_WIN_STRUCT));
	pLcdCfg		= (TLcdReset *)(((size_t)pWin->hWinVar) + ArraySize(g_wsLR)*sizeof(PARA_WIN_STRUCT));
	pWinPara	= (PARA_WIN_STRUCT *)pWin->hWinVar;
	pWinPara[0].adwPara[0]	= (size_t)pLcdCfg->szDesc[0];
	pWinPara[1].adwPara[0]	= (size_t)pLcdCfg->szDesc[1];
	pLcdCfg->byType	= byType;
	p=&pWin->iCfg;
	if(byType == 0)
		p->pszStatus = "重启应用";
	else if(byType == 1)
		p->pszStatus = "数据初始化";
	else if(byType == 2)
		p->pszStatus = "参数初始化";
	else if(byType == 3)
		p->pszStatus = "清除表档案";
	else if(byType == 4)
		p->pszStatus = "清除任务参数";
	else if(byType == 7)
		p->pszStatus = "清除录波文件";
	else
		p->pszStatus = "清除抄表配置扩展";

	p->fOnPaint		= OnPaint;
	SetWinStruct( p, g_wsLR, ArraySize(g_wsLR), 1 );
	WinOnActive(pWin);
}

static void _ResetSystem(uint8 byType)
{
	switch(byType)
	{
	case 0:
	#ifdef FUNC_NEW_BD
		mpCSGWriteERD16(0x1A,0);
	#endif
		SystemReset("reboot");
		break;
	case 1: //数据初始化	
		dataCenter_FormatData(NULL,0);
		appman_emergency("datainit","datainit");
		InitFKData(TRUE);
		gVars.byInitStatus = 1;
		break;
	case 2: //恢复出厂参数
		dataCenter_FactoryReset(NULL,0);
		dataCenter_FormatData(NULL,0);
#ifdef FUNC_DATASHARE
		del_pdshare_model(FALSE);
#endif
		os_Sleep(2000);
		appman_emergency("paramini","paramini");
		gVars.byParaInitIng = 1;
		InitFKData(FALSE);
		InitPara(0);
		gVars.byParaInitIng = 0;
		#ifdef FUNC_NEW_BD
		mpCSGWriteERD16(0x1A,0);
		#endif
		SystemReset("reboot_init");
		break;
	case 3: //清除表档案
		dataCenter_DeleteData(4,NULL,0);
		csg_mp_clearAll();
#ifdef FUNC_DATASHARE
		del_pdshare_model(TRUE);
#endif
		break;
	case 4: //清除任务参数
		dataCenter_DeleteData(3,NULL,0);
		task_clear_all();
		break;
	case 5: //清除抄表配置
        clear_taskcfg_factory();
		break;
	case 7:
		delete_patchFile(FOLDER_WAVE_PATH);
		break;
	}
}

void OnBtnOk(HPARA hObj)
{
TWin *pWin=GetActiveWin();
TLcdReset *pLcdCfg=(TLcdReset *)(((size_t)pWin->hWinVar)+ArraySize(g_wsLR)*sizeof(PARA_WIN_STRUCT));

	_ResetSystem(pLcdCfg->byType);
}

void LcdReset0(HPARA hUser)
{
	LcdReset(0);
}
void LcdReset1(HPARA hUser)
{
	LcdReset(1);
}
void LcdReset2(void)
{
	LcdReset(2);
}
void LcdReset3(void)
{
	LcdReset(3);
}
void LcdReset4(void)
{
	LcdReset(4);
}
void LcdReset5(void)
{
	LcdReset(5);
}
void LcdReset6(void)
{

}

void LcdReset7(void)
{
	LcdReset(7);
}
