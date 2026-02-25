#include "lcd.h"
#include "lcdflat.h"
#if(MTP_LCD)
#include <string.h>
#include "win.h"

///////////////////////////////////////////////////////////////
//	函 数 名 : Button_StdCfg
//	函数功能 : 获取按钮控件的标准配置
//	处理过程 : 
//	备    注 : 
//	作    者 : 吴成谱
//	时    间 : 2004年2月4日
//	返 回 值 : void
//	参数说明 : TButtonCfg *p 输入/出，按钮控件指针
///////////////////////////////////////////////////////////////
void Button_StdCfg(TButtonCfg *p)
{
	memset(p,0,sizeof(TButtonCfg));
	p->Rc.Height = CCHAR_H(GetFont())+4;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : Button_OnCreate
//	函数功能 : 处理按钮控件创建信息
//	处理过程 : 
//	备    注 : 
//	作    者 : 吴成谱
//	时    间 : 2004年2月4日
//	返 回 值 : void
//	参数说明 : TButtonCfg *pc, 按钮控件的配置住信息指针
//				TButton *po 按钮控件的指针
///////////////////////////////////////////////////////////////
void Button_OnCreate(TButtonCfg *pc,TButton *po)
{
TDCCfg *p;

	memset(po,0,sizeof(TButton));
	memcpy(&po->Cfg,pc,sizeof(TButtonCfg));
	p=&po->iCfg;
	memcpy(&p->Rc,&pc->Rc,sizeof(TRc));
	p->byLeftLM	= 0x80;
	p->byRightLM= 0xC0;
	p->nTopLH	= 1;
	p->nBottomLH= 2;
	p->hObj		= po;
	p->pszStatus = pc->pszStatus; 
}

///////////////////////////////////////////////////////////////
//	函 数 名 : Button_OnInit
//	函数功能 : 处理按钮控件初始化信息
//	处理过程 : 
//	备    注 : 
//	作    者 : 吴成谱
//	时    间 : 2004年2月4日
//	返 回 值 : void
//	参数说明 : TButton *p 按钮控件指针
///////////////////////////////////////////////////////////////
void Button_OnInit(TButton *p)
{
TDCCfg *pc=&p->iCfg;

	p->bInitOk = FALSE;

	if(!CreateDC(pc))
		return ;
	memcpy(&p->DC,pAD,sizeof(TDC));

	p->bInitOk = TRUE;
	DeleteDC();
}

///////////////////////////////////////////////////////////////
//	函 数 名 : Button_OnPaint
//	函数功能 : 处理按钮控件绘画信息
//	处理过程 : 
//	备    注 : 
//	作    者 : 吴成谱
//	时    间 : 2004年2月4日
//	返 回 值 : void
//	参数说明 : TButton *p 按钮控件指针
//				BOOL bActive 当前是否处理活动状态
///////////////////////////////////////////////////////////////
void Button_OnPaint(TButton *p,BOOL bActive)
{
TDCCfg *pCfg = &p->iCfg;
	
	if(!p->bInitOk)
		return;	
	ChangeDC(&p->DC);
	ClearWin();	
	if(p->Cfg.pszMsg)
	{
		if((pCfg->byLeftLM == 0)&&(pCfg->nTopLH == 0))
		{//无框
			TxtOutEx(2,PS_WIN_CENT,p->Cfg.pszMsg, pCfg->curFont);
		}
		else
		{
			TxtOutEx(0,PS_WIN_CENT,p->Cfg.pszMsg, pCfg->curFont);
		}
	}
	if(bActive)
		DX_XorRc(&pAD->Rc,0);
	ResetDC();
}
#endif

