///////////////////////////////////////////////////////////////
//	文 件 名 : SetMacAddr.c
//	文件功能 : 设置mac地址
//	作    者 : 终端软件
//	创建时间 : 2025年10月05日
//	项目名称 : 南网基础应用
//	操作系统 : 
//	备    注 : 
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
uint8 sys_CSGxxParaRead(uint16 mNo,uint32 dataid,uint8 *pData,uint32 size);
uint8 sys_CSGxxParaWrite(uint16 mNo,uint32 dataid,uint8 *pData,uint32 wMaxLen);
static void OnBtnAddr(HPARA hObj);
extern uint32 Ascii2Hex(char *str, int nLen);

typedef struct _TLcdMacAddr{
	char macEth0[13];
	char macEth1[13];
}TLcdMacAddr;

static const WIN_STRUCT g_wsMAC[] = 
{
	{CT_STATIC, 0|PS_ROW_CENT,PS_WIN_CENT,0, "终端MAC地址设置", NULL, NULL, NULL, 0},

	{CT_STATIC, 4|PS_ROW_CENT,1,0, "以太网1(上)", NULL, NULL, NULL, 0},
	{CT_EDIT|CT_E_HEX,	4,12,13, NULL,	NULL, NULL, NULL, 12},
	
	{CT_STATIC, 8|PS_ROW_CENT,1,0, "以太网2(下)", NULL, NULL, NULL, 0},
	{CT_EDIT|CT_E_HEX,	8,12,13, NULL,	NULL, NULL, NULL, 12},
	
	{CT_BTN_OK,	12,PS_WIN_LEFT|6,6, "确定", NULL, OnBtnAddr, NULL, BTN_MOD_ADDR},
	{CT_BTN_CANCEL,	12,PS_WIN_CENT|6,6, "取消",NULL, NULL, NULL, 0},
};

void SetMAClNo(HPARA hUser)
{
TWin *pWin = WinOpenOnDesk();
TDCCfg *p;
TLcdMacAddr *pCfg = NULL;
PARA_WIN_STRUCT *pWinPara;
uint8 buf[13];
	
	CHECKPTR0(pWin);
	
	pWin->hWinVar = MemAlloc(sizeof(TLcdMacAddr)+ArraySize(g_wsMAC)*sizeof(PARA_WIN_STRUCT));
	pCfg		= (TLcdMacAddr *)(((size_t)pWin->hWinVar) + ArraySize(g_wsMAC)*sizeof(PARA_WIN_STRUCT));
	pWinPara	= (PARA_WIN_STRUCT *)pWin->hWinVar;

	pWinPara[2].adwPara[2]	= (size_t)(pCfg->macEth0);
	pWinPara[4].adwPara[2]	= (size_t)(pCfg->macEth1);
	if(sysCSGGetMac(buf,sizeof(buf)))
	{
		if(buf[0]>=1)
			DF_sprintf(pCfg->macEth0,"%02X%02X%02X%02X%02X%02X",buf[6],buf[5],buf[4],buf[3],buf[2],buf[1]);
		else
			DF_sprintf(pCfg->macEth0,"000000000000");
		if(buf[0]>=2)
			DF_sprintf(pCfg->macEth1,"%02X%02X%02X%02X%02X%02X",buf[12],buf[11],buf[10],buf[9],buf[8],buf[7]);
		else
			DF_sprintf(pCfg->macEth1,"000000000000");
	}
	else
	{
		DF_sprintf(pCfg->macEth0,"000000000000");
		DF_sprintf(pCfg->macEth1,"000000000000");
	}

	p=&pWin->iCfg;
	SetWinStruct(p, g_wsMAC, ArraySize(g_wsMAC),1);
	WinOnActive(pWin);
}

static void OnBtnAddr(HPARA hObj)
{
TWin *pWin=GetActiveWin();
TLcdMacAddr *pCfg=(TLcdMacAddr *)(((size_t)pWin->hWinVar)+ArraySize(g_wsMAC)*sizeof(PARA_WIN_STRUCT));
uint8 buf[13],i;
	
	buf[0]=2;
	for (i=0;i<6;i++)
	{
		buf[6-i] = Ascii2Hex(&pCfg->macEth0[i*2],2);
		buf[12-i] = Ascii2Hex(&pCfg->macEth1[i*2],2);
	}
	
	if(sys_CSGxxParaWrite(0,0xEFFFFFFD,buf,(uint16)sizeof(buf)))
	{
		MsgBox("提示","修改失败!");
		os_Sleep(1500);
	}
	else
	{
		MsgBox("提示","修改成功!");
		os_Sleep(1500);
	}
	WinClose();//关闭提示窗口
}

