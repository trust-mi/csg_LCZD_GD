///////////////////////////////////////////////////////////////
//	文 件 名 : USBFunc.c
//	文件功能 : USB功能
//	作    者 : 终端软件
//	创建时间 : 2025年10月05日
//	项目名称 : 南网基础应用
//	操作系统 : 
//	备    注 : 
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
#include "csgFunc.h"
extern void CheckPass( FV_H fvh ,HPARA hPara);
extern void _app_lcd_screen_refresh(void);
static void OnBtnOk(HPARA hUser);

const WIN_STRUCT g_wsUSB[]=
{
	{CT_FIXED_MENU, 1,PS_WIN_CENT,0, "1.程序升级",	NULL,	OnBtnOk,		NULL, 0},
	{CT_FIXED_MENU, 0,PS_WIN_CENT,0, "2.数据拷贝",	NULL,	OnBtnOk,		NULL, 1},
	{CT_FIXED_MENU, 0,PS_WIN_CENT,0, "3.日志拷贝",	NULL,	OnBtnOk,		NULL, 2},
	{CT_FIXED_MENU, 0,PS_WIN_CENT,0, "4.导入档案",	NULL,	OnBtnOk,		NULL, 3},
	{CT_FIXED_MENU, 0,PS_WIN_CENT,0, "5.录波拷贝",	NULL,	OnBtnOk,		NULL, 4},
};

void _USBFunc(HPARA hUser)
{	
TWin *pWin = WinOpenOnDesk();
TDCCfg *p;

	CHECKPTR0( pWin );
	p=&pWin->iCfg;

	SetLineInfoEx(FONT16, 5, p );
	SetWinStruct( p, g_wsUSB, ArraySize(g_wsUSB), 1 );
	WinOnActive(pWin);
}
void USBFunc(HPARA hUser)
{
	CheckPass(_USBFunc,0);
}
void OnBtnOk(HPARA hUser)
{
#if(MOS_LINUX)
uint8 type=(uint8)(size_t)hUser;
int iResult;

	if(!check_usb_mount())
	{
		MsgBox(NULL, "U盘未挂载...");
		return;
	}

    if(type == 0)
	{//程序升级
		MsgBox(NULL, "本功能暂时不启用");
	}
	else if((type == 1)||(type == 2)||(type==4))
	{//数据拷贝+日志拷贝
		char errMsg[32];

		MsgBox(NULL, "开始拷贝...");
#if (MOS_LINUX)
		_app_lcd_screen_refresh();
#endif
		if(type == 1)
			iResult = deal_usb_data(0);
		else if(type == 4)
			iResult = deal_usb_data(2);
		else
			iResult = deal_usb_data(1);
		if(iResult == 0)
		{
#if (MOS_LINUX)
			sync();
#endif
			MsgBox(NULL, " 拷贝成功!");
		}
		else
		{
			snprintf(errMsg,sizeof(errMsg),"错误代码 %d !!",iResult);
			MsgBox(NULL, errMsg);
		}
		os_Sleep(2000);
		WinClose();
	}
	else if(type == 3)
	{
		MsgBox(NULL, "本功能暂时不启用");
	}
	else
	{
		MsgBox("提示"," 操作受限!");
		os_Sleep(2000);
		WinClose();
		return;
	}
#endif
}