///////////////////////////////////////////////////////////////
//	文 件 名 :AckMsgBox.c
//	文件功能 :消息框
//	作    者 : jiangjy
//	创建时间 : 2015年11月13日
//	项目名称 ：DF62XX
//	操作系统 : 
//	备    注 :
//	历史记录： : 
///////////////////////////////////////////////////////////////
#include "lcd.h"
#include "lcdflat.h"
#if(MLCD_MSGBOX && MTP_LCD)
#include <string.h>
#include "win.h"
static void OnKey(HPARA hObj,uint32 dwKey);
static void OnPaint(HPARA hObj,BOOL bActive);
static FV_H fFun[2];
static void* Para[2];
static int iSelect;

void AckMsgBox(char* pszTitle,FV_H fAck,void* AckPara, FV_H fNak, void*NakPara)
{
TWin *pWin;
TDCCfg *p; 
uint32 Len;

	pWin	= WinOpen();
	if(NULL == pWin)
		return;
	iSelect	= 1;
	p		= &pWin->iCfg;
	p->Rc.Height = (MLCD_HEIGHT>60)?60:MLCD_HEIGHT;//高度
	Len		= strlen(pszTitle)*2;
	if(Len < 20)
		Len = 20;
	p->Rc.Width = MLCD_WIDTH-16;//宽度
	p->fOnKey	= OnKey;
	p->fOnPaint	= OnPaint;
	pWin->ibStatus = FALSE;
	pWin->ipszTitle = pszTitle;
	pWin->ibKeepBackGround = TRUE;
	WinOnActive(pWin);
	fFun[0]=fAck;
	fFun[1]=fNak;
	Para[0]=AckPara;
	Para[1]=NakPara;
}

void OnKey(HPARA hObj,uint32 dwKey)
{
	switch(dwKey)
	{
	case KEY_UP		:		
	case KEY_DOWN	:		
	case KEY_LEFT	:	
	case KEY_RIGHT	:	
		StandarSelectKey(dwKey,&iSelect,2,1);
		WinOnPaint();
		break;
	case KEY_ENT:
		WinClose();
		if(fFun[iSelect])
			fFun[iSelect](Para[iSelect]);
		WinOnPaint();
		return;
	}
}

void OnPaint(HPARA hObj,BOOL bActive)
{
TButton BOk;
TButtonCfg Bc;
TButton BCancel;

	Button_StdCfg(&Bc);
	Bc.Rc.Top = 11;
	Bc.Rc.Left = pAD->Rc.Width /2-8-50;
	Bc.Rc.Width = 50;
	Bc.pszMsg = "确定";
	Button_OnCreate(&Bc,&BOk);
	Button_OnInit(&BOk);
	Button_OnPaint(&BOk,iSelect==0);
	Bc.Rc.Left = pAD->Rc.Width /2 + 8;
	Bc.Rc.Width = 50;
	Bc.pszMsg = "取消";
	Button_OnCreate(&Bc,&BCancel);
	Button_OnInit(&BCancel);
	Button_OnPaint(&BCancel,iSelect==1);
}
#endif

