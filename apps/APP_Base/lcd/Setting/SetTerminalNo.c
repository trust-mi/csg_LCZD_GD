///////////////////////////////////////////////////////////////
//	文 件 名 : SetTerminalNo.c
//	文件功能 : 设置终端地址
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
static void OnBtnAsk(HPARA hPara);
extern BOOL sys_TerminalAddrRead(uint32 *pCity,uint32 *pAddr);
extern BOOL sys_TerminalAddrWrite(uint32 *pCity,uint32 *pAddr);
uint32 Ascii2Hex(char *str, int nLen);
static void OnPaint(HPARA hPara,int nPage);

typedef struct _TLcdTerminalNo{
	uint32 dwOldFKAddr; //当前终端地址
	char BDistrictCode[7];
	char BLocalAddress[7];
}TLcdTerminalNo;

typedef struct __TLcdTerminalNo{
	char Buf[WS_TXT_SIZE][31];
}TLcdTerminalNo1;

/*static const WIN_STRUCT g_wsBH[] =
{
	{CT_STATIC, 0|PS_ROW_CENT,PS_WIN_CENT,0, "终端编号查询", NULL, NULL, NULL, 0},

	{CT_STATIC, 2|PS_ROW_CENT,1,0, "行政区码(16进制):", NULL, NULL, NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_DIT),	2,9,7, NULL,	NULL, NULL, NULL, 6},

	{CT_STATIC, 4|PS_ROW_CENT,1,0, "终端地址(16进制):", NULL, NULL, NULL, 0},
	{CT_EDIT|CT_E_HEX,	4,9,7, NULL,	NULL, NULL, NULL, 6},

	{CT_STATIC, 6|PS_ROW_CENT,1,0, "行政区码(10进制):", NULL, NULL, NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_DIT),	6,9,7, NULL,	NULL, NULL, NULL, 6},

	{CT_STATIC, 8|PS_ROW_CENT,1,0, "终端地址(10进制):", NULL, NULL, NULL, 0},
	{CT_EDIT|CT_E_HEX,	8,9,7, NULL,	NULL, NULL, NULL, 6},

};*/

static const WIN_STRUCT g_wsBH[] =
{
	{CT_STATIC, 0|PS_ROW_CENT,PS_WIN_CENT,0, "终端编号设置", NULL, NULL, NULL, 0},

	{CT_STATIC, 4|PS_ROW_CENT,1,0, "行政区码", NULL, NULL, NULL, 0},
	{(CTRL_TYPE)(CT_EDIT|CT_E_DIT),	4,9,7, NULL,	NULL, NULL, NULL, 6},

	{CT_STATIC, 8|PS_ROW_CENT,1,0, "终端地址", NULL, NULL, NULL, 0},
	{CT_EDIT|CT_E_HEX,	8,9,7, NULL,	NULL, NULL, NULL, 6},

	{CT_BTN,	12,PS_WIN_LEFT|6,6, "确定", NULL, OnBtnAsk, NULL, BTN_MOD_ADDR},
	{CT_BTN_CANCEL,	12,PS_WIN_CENT|6,6, "取消",NULL, NULL, NULL, 0},
};

void TerminalNo(HPARA hUser)
{
TWin *pWin = WinOpenOnDesk();
TDCCfg *p;
PARA_WIN_STRUCT *pWinPara;
uint32 dwAddr[2]= {0};
uint8 root = (uint8)(size_t)hUser;
uint8 byI;

	CHECKPTR0(pWin);
	if (root)
	{
		TLcdTerminalNo *pCfg;
		pWin->hWinVar = MemAlloc(sizeof(TLcdTerminalNo)+ArraySize(g_wsBH)*sizeof(PARA_WIN_STRUCT));
		pCfg		= (TLcdTerminalNo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsBH)*sizeof(PARA_WIN_STRUCT));
		pWinPara	= (PARA_WIN_STRUCT *)pWin->hWinVar;

		pWinPara[2].adwPara[2]	= (size_t)(pCfg->BDistrictCode);
		pWinPara[4].adwPara[2]	= (size_t)(pCfg->BLocalAddress);

		p=&pWin->iCfg;

		if (sys_TerminalAddrRead(&dwAddr[0],&dwAddr[1]))
		{
			DF_sprintf(pCfg->BDistrictCode,"%06X",dwAddr[0]);
			DF_sprintf(pCfg->BLocalAddress,"%06X",dwAddr[1]);
			pCfg->dwOldFKAddr	=	dwAddr[1];
		}
		else
		{
			DF_sprintf(pCfg->BDistrictCode,"000000");
			DF_sprintf(pCfg->BLocalAddress,"000000");
			pCfg->dwOldFKAddr	=	0;
		}
		SetWinStruct(p, g_wsBH, ArraySize(g_wsBH),1);
		WinOnActive(pWin);
	}
	else
	{
		TLcdTerminalNo1 *pCfg;
		p=&pWin->iCfg;
		p->fOnPaint = OnPaint;
		p->fOnTimeOut	= StdTimeOut;
		pWin->hWinVar = MemAlloc(sizeof(TLcdTerminalNo1) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
		pCfg	= (TLcdTerminalNo1 *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
		pWinPara	= (PARA_WIN_STRUCT *)pWin->hWinVar;
		for(byI=0;byI<WS_TXT_SIZE;byI++)
			pWinPara[byI].adwPara[2] = (size_t)pCfg->Buf[byI];
		SetWinStruct( p,g_wsTxt, ArraySize(g_wsTxt), 1 );
		WinOnActive(pWin);
	}
}

static void OnBtnAddr(HPARA hObj)
{
uint32 dwAddr[2]= {0};
TWin *pWin=GetActiveWin();
TLcdTerminalNo *pCfg=(TLcdTerminalNo *)(((size_t)pWin->hWinVar)+ArraySize(g_wsBH)*sizeof(PARA_WIN_STRUCT));

	dwAddr[0] = Ascii2Hex(pCfg->BDistrictCode,strlen(pCfg->BDistrictCode));
	dwAddr[1] = Ascii2Hex(pCfg->BLocalAddress,strlen(pCfg->BLocalAddress));

	if (sys_TerminalAddrWrite(&dwAddr[0],&dwAddr[1]))
	{
		MsgBox("提示","修改成功!");
		os_Sleep(1500);
		WinClose();														//关闭提示窗口
	}
	else
	{
		MsgBox("提示","修改失败!");
		os_Sleep(1500);
	}
	WinClose();															//关闭提示窗口
}

static void OnBtnAsk(HPARA hPara)
{
	AckMsgBox("确认修改地址?",OnBtnAddr,  NULL, NULL, NULL);
}

static void OnPaint(HPARA hPara,int nPage)
{
TWin *pWin=GetActiveWin();
TLcdTerminalNo1 *pCfg	= (TLcdTerminalNo1 *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nIndx=0;
uint32 dwAddr[2]= {0};

	SetTxtStyle( 0, 1|PS_WIN_LEFT );
	SetPageMax(1);
	SetLineInfo( FONT16, 1 );
	if(nPage == 0)
	{
		DF_sprintf(pCfg->Buf[nIndx++],"    终端编号查询");
		nIndx++;
		if (sys_TerminalAddrRead(&dwAddr[0],&dwAddr[1]))
		{
			DF_sprintf(pCfg->Buf[nIndx++],"行政区码(16进制):%06X",dwAddr[0]);
			DF_sprintf(pCfg->Buf[nIndx++],"终端地址(16进制):%06X",dwAddr[1]);
			DF_sprintf(pCfg->Buf[nIndx++],"终端地址(10进制):%d",dwAddr[1]);
		}
		else
		{
			DF_sprintf(pCfg->Buf[nIndx++],"行政区码(16进制):000000");
			DF_sprintf(pCfg->Buf[nIndx++],"终端地址(16进制):000000");
			DF_sprintf(pCfg->Buf[nIndx++],"终端地址(10进制):0");
		}
	}
}
///////////////////////////////////////////////////////////////
//	函 数 名 : Ascii2Hex
//	函数功能 : Ascii码转换成16进制，并保存为Dword
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 : 2015年3月28日
//	返 回 值 : uint32	转换后得到的uint32类型的值
//	参数说明 : char *str:	ASCII码的字符串
//			   uint8 byLen:	字符串长度
///////////////////////////////////////////////////////////////
uint32 Ascii2Hex(char *str, int nLen)
{
char Hex[16]={'0','1','2','3','4','5','6','7','8','9','A','B','C','D','E','F'};
uint8 byI,byJ;
uint32 wVal=0;
char Ch;

	for(byI=0; byI<(uint8)nLen; byI++)
	{
		Ch = str[byI];
		for(byJ=0; byJ<16; byJ++)
		{
			if(Hex[byJ] == Ch)
			{
				wVal = (wVal<<4)+byJ;
				break;
			}
		}
		if(byJ >= 16)
			wVal = 0;
	}
	return wVal;
}
