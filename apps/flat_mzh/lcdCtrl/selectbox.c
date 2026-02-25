#include "lcd.h"
#include "lcdflat.h"
#if(MLCD_SELECTBOX && MTP_LCD)
#include "win.h"
#include <string.h>

void SelectBox_OnCreate(TSelectBoxCfg *pc, TSelectBox *p)
{
	memcpy(p,pc,sizeof(TSelectBox));
}

void SelectBox_OnPaint(TSelectBox *p,BOOL bActive)
{
int Top	= p->Top ;
int Left = p->Left;  

	if(	*(p->piRealValue) == p->iValue)
		TxtOut(Top,Left,"\1i", GetFont());//1g:单选框(选中)
	else
		TxtOut(Top,Left,"\1j", GetFont());//1h:单选框(未选中)

	Left+=3;	
	if(bActive)
		XorTxtOut(Top,Left,p->szMsg,0);
	else
		TxtOut(Top,Left,p->szMsg, GetFont());
}

void SelectBox_OnActive(TSelectBox *p)
{
	*(p->piRealValue) = p->iValue;
}
#endif


