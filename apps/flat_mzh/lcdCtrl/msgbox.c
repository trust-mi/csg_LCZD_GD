#include "lcd.h"
#include "lcdflat.h"
#if(MLCD_MSGBOX && MTP_LCD)
#include "usrtime.h"
#include "win.h"
static char *gpszMsg;
static uint32 dwWaitSec = 0;
static uint32 dwOpenTime = 0;
static void OnKey(HPARA hObj,uint32 dwKey);
static void OnPaint(HPARA hObj,BOOL bActive);
static void OnTimeOut(HPARA hPara);

void MsgBox(char *pszTille,char *pszMsg)
{
TWin *pWin;
TDCCfg *p; 
uint32 Len1;
uint32 Len;

	pWin	= WinOpen();
	if(NULL	== pWin)
		return;
	gpszMsg=pszMsg;
	p=&pWin->iCfg;
	
	p->Rc.Height = 3*CCHAR_H(GetFont());//高度
	Len1 = (uint32)GetStrPixelLen(pszTille);
	Len = (uint32)GetStrPixelLen(pszMsg);

	Len = max((uint32)(5*CCHAR_W(GetFont())),max(Len, Len1) );
	p->Rc.Width = min(MLCD_WIDTH, Len + 2*CCHAR_W(GetFont()));
	p->nTopLH =1;//上框高度
	p->nBottomLH =1;//底框高度
	if (p->Rc.Width==MLCD_WIDTH)
	{
		p->byLeftLM = 0X80;//左框样式
		p->byRightLM = 0x80; //右框样式
	}
	else
	{
		p->byLeftLM = 0XF6;//左框样式
		p->byRightLM = 0xDE; //右框样式
	}

	p->fOnKey		= OnKey;
	p->fOnPaint		= OnPaint;
	pWin->ibStatus = FALSE;
	pWin->ibTitle = FALSE;

	pWin->ibKeepBackGround = TRUE;
	WinOnActive(pWin);
}

void MsgBoxAutoClose(char *pszTille,char *pszMsg, uint32 dwSec)
{
TWin *pWin;
TDCCfg *p; 
uint32 Len1;
uint32 Len;

	pWin	= WinOpen();
	if(NULL	== pWin)
		return;
	gpszMsg=pszMsg;
	p=&pWin->iCfg;
	
	p->Rc.Height = 3*CCHAR_H(GetFont());//高度
	Len1 = (uint32)GetStrPixelLen(pszTille);
	Len = (uint32)GetStrPixelLen(pszMsg);

	Len = max((uint32)(5*CCHAR_W(GetFont())),max(Len, Len1) );
	p->Rc.Width = min(MLCD_WIDTH, Len + 2*CCHAR_W(GetFont()));
	p->nTopLH =1;//上框高度
	p->nBottomLH =1;//底框高度
	if (p->Rc.Width==MLCD_WIDTH)
	{
		p->byLeftLM = 0X80;//左框样式
		p->byRightLM = 0x80; //右框样式
	}
	else
	{
		p->byLeftLM = 0XF6;//左框样式
		p->byRightLM = 0xDE; //右框样式
	}

	p->fOnKey		= OnKey;
	p->fOnPaint		= OnPaint;
	p->fOnTimeOut   = OnTimeOut;
	pWin->ibStatus = FALSE;
	pWin->ibTitle = FALSE;

	pWin->ibKeepBackGround = TRUE;
	WinOnActive(pWin);

	dwWaitSec = dwSec;
	dwOpenTime = GetSec();
}

void OnKey(HPARA hObj,uint32 dwKey)
{
	switch(dwKey)
	{
	case KEY_ESC:
	case KEY_ENT:
		WinClose();
		return;
	}
}

static void OnTimeOut(HPARA hPara)
{
	if((uint32)((GetSec() - dwOpenTime)) > dwWaitSec)
	{
		WinClose();
	}
}

void OnPaint(HPARA hObj,BOOL bActive)
{
	TxtOutEx(PS_WIN_CENT, PS_WIN_CENT, gpszMsg, GetFont());
}
#endif

