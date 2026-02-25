#include "lcd.h"
#include "lcdflat.h"
#if(MLCD_CHKBOX && MTP_LCD)
#include <string.h>
#include "win.h"

///////////////////////////////////////////////////////////////
//	函 数 名 : CheckBox_OnCreate
//	函数功能 : 处理复选框创建信息
//	处理过程 : 
//	备    注 : 
//	作    者 : 吴成谱
//	时    间 : 2004年2月4日
//	返 回 值 : void
//	参数说明 : TCheckBoxCfg *pc, 复选框控件的配置信息指针
//				TCheckBox *p 复选框控件的指针
///////////////////////////////////////////////////////////////
void CheckBox_OnCreate(TCheckBoxCfg *pc,TCheckBox *p)
{
	memcpy(p,pc,sizeof(TCheckBox));
}

///////////////////////////////////////////////////////////////
//	函 数 名 : CheckBox_OnPaint
//	函数功能 : 处理复选框控件绘画信息
//	处理过程 : 
//	备    注 : 
//	作    者 : 吴成谱
//	时    间 : 2004年2月4日
//	返 回 值 : void
//	参数说明 : TCheckBox *p,复选框控件指针
//				BOOL bActive 选中标志
///////////////////////////////////////////////////////////////
void CheckBox_OnPaint(TCheckBox *p,BOOL bActive)
{
int Top	= p->Top ;
int Left = p->Left;  

	if(p->bChecked)
		TxtOut( Top,Left,"\1h", GetFont() );//1h:复选框(选中)
	else
		TxtOut( Top,Left,"\1g", GetFont() );//1g:复选框(未选中)

	Left+=CCHAR_W(GetFont());	
	if(bActive)
		XorTxtOut(Top,Left,p->szMsg,0);
	else
		TxtOut(Top,Left,p->szMsg, FONT16);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : CheckBox_OnActive
//	函数功能 : 处理复选框被激活信息
//	处理过程 : 
//	备    注 : 
//	作    者 : 吴成谱
//	时    间 : 2004年2月4日
//	返 回 值 : void
//	参数说明 : TCheckBox *p,复选框控件指针
///////////////////////////////////////////////////////////////
void CheckBox_OnActive(TCheckBox *p)
{
	p->bChecked = !p->bChecked;
}
#endif

