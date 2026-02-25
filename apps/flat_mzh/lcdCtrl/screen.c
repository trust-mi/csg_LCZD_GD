#include "lcd.h"
#include "lcdflat.h"
#if(MTP_LCD)
#include "win.h"
static TWin OldWin;
TDC *pAD; //当前DC
TDC *pOldAD; //父窗口
static TDC TmpDC; //临时窗口

int GetTop(int Top)
{
	if(Top>pAD->VRc.Height)
	{//修正虚拟窗口高度
		pAD->VRc.Height=Top;
	}
	
	if(Top<=pAD->VRc.Top)
	{//在当前窗口上方
		return pAD->Rc.Top;//返回物理窗口上线坐标
	}

	Top+=pAD->Rc.Top;
	Top-=pAD->VRc.Top;

	//判是否超窗口底部
	if(Top >= pAD->Rc.Top + pAD->Rc.Height )
		return -1;//返回负数表示错误
	return Top; //获取物理窗口坐标
}

int GetBottom(int nBottom)
{
int Bottom;
	if(nBottom>pAD->VRc.Height)
	{//修正虚拟窗口高度
		pAD->VRc.Height=nBottom;
	}

	if(nBottom<=pAD->VRc.Top)
	{//在当前窗口上方
		return -1;//返回负数表示错误
	}

	nBottom+=pAD->Rc.Top;
	nBottom-=pAD->VRc.Top;
	
	Bottom=pAD->Rc.Top + pAD->Rc.Height;
	if(nBottom >= Bottom)
		return Bottom;//返回物理窗口底线坐标

	return nBottom; //获取物理窗口坐标
}

int GetLeft(int Left)
{
	if(Left>pAD->VRc.Width)
	{//修正虚拟窗口宽度
		pAD->VRc.Width=Left;
	}

	if(Left<=pAD->VRc.Left)
	{//在当前窗口上方
		return pAD->Rc.Left;//返回物理窗口左线坐标
	}

	Left+=pAD->Rc.Left;
	Left-=pAD->VRc.Left;

	if(Left >= pAD->Rc.Left + pAD->Rc.Width )
		Left= -1;//返回负数表示错误

	return Left; //获取物理窗口坐标
}

int GetRight(int nRight)
{
int Right;

	if(nRight>pAD->VRc.Width)
	{//修正虚拟窗口宽度
		pAD->VRc.Width=nRight;
	}

	if(nRight<=pAD->VRc.Left)
	{//在当前窗口上方
		return -1;//返回物理窗口左线坐标
	}

	nRight+=pAD->Rc.Left;
	nRight-=pAD->VRc.Left;
	Right=pAD->Rc.Left + pAD->Rc.Width; 
	if(nRight >= Right )
		return Right; //返回物理窗口底线坐标

	return nRight; //获取物理窗口坐标
}

//选择Rect区，与MSVC的GetDC()同效
void SelectDC(uint32 DcID)
{
	switch(DcID)
	{
	case MDC_TITLE://2   //选择标题区
		pAD= &pAW->TiTleDC; 
		break;	 
	case MDC_STATUS://   4   //选择状态区
		pAD=&pAW->StatusDC; 
		break;
	case MDC_USER:
		pAD=&pAW->UserDC; 
		break;
	case MDC_DESK://桌面用户区
		pAD=&pAW->DeskUsrDC;
		break;
	default:
		pAD= &pAW->WinDC; 
		break;
	}
}
//更新DC, 
//bDx-是否需要转换
BOOL UpdateDC(TDCCfg *p, BOOL bDx )
{
TDC *pCurAD = &pAW->UserDC;
TRc DxRc;
uint8 byBord=0;
	DC_Border(p,TRUE);

	if (!bDx)
	{//需要转换，暂时没验证
		pAD = pOldAD;
		if (pAD==NULL)
		{
			SelectDC(MDC_DESK);
		}
		if(ToDxRc(&p->Rc,&DxRc)!=TRUE)
			return FALSE;
		pAD = pCurAD;
	}
	else
	{
		memcpy( &DxRc, &p->Rc, sizeof(TRc) );
	}

	memcpy(&pCurAD->BRc,&DxRc,sizeof(TRc) );
	memcpy(&pCurAD->Rc,&DxRc,sizeof(TRc) );
	if(p->nTopLH)
	{
		pAD->Rc.Top    += p->nTopLH;
		pAD->Rc.Height -= p->nTopLH;
	}

	if(p->nBottomLH)
	{
		pAD->Rc.Height  -= p->nBottomLH;
	}
	byBord = (uint8)GetBitNum(GetBitMask(p->byLeftLM,TRUE), TRUE);
	if(byBord)
	{
		pAD->Rc.Left += byBord;
		pAD->Rc.Width -= byBord;
	}
	byBord = (uint8)GetBitNum(GetBitMask(p->byRightLM,TRUE), TRUE);
	if(byBord)
	{
		pAD->Rc.Width -= byBord;
	}
	DC_Border(p,FALSE);
	RedrawAll();
	return TRUE;
}

BOOL CreateDC(TDCCfg *p)
{
TRc DxRc;
uint8 byBord;
	pOldAD=pAD; //保存原始值
	
	if(ToDxRc(&p->Rc,&DxRc)!=TRUE)
		return FALSE;

	pAD=&TmpDC; 
	memset(pAD,0,sizeof(TDC));

	memcpy(&pAD->BRc, &DxRc,sizeof(TRc) );
	memcpy(&pAD->Rc, &DxRc,sizeof(TRc) );

	if(p->nTopLH)
	{
		pAD->Rc.Top    += p->nTopLH;
		pAD->Rc.Height -= p->nTopLH;
	}

	if(p->nBottomLH)
	{
		pAD->Rc.Height  -= p->nBottomLH;
	}
	
	byBord = (uint8)GetBitNum(GetBitMask(p->byLeftLM,TRUE), TRUE);
	if(byBord)
	{
		pAD->Rc.Left += byBord;
		pAD->Rc.Width -= byBord;
	}
	byBord = (uint8)GetBitNum(GetBitMask(p->byRightLM,TRUE), TRUE);
	if(byBord)
	{
		pAD->Rc.Width -= byBord;
	}

	DC_Border(p,FALSE);
	return TRUE;
}

void DeleteDC(void)
{
	UpdateWin( &pAD->BRc );
	pAD=pOldAD;
}

void DC_OnActive(TDCCfg *p)
{
TDCCfg *dp=&pAW->iCfg;

	memcpy(&OldWin,pAW,sizeof(TWin));
	memcpy(dp,p,sizeof(TDCCfg));
	if(p->pszStatus)
		SetStatus(0,PS_WIN_CENT,p->pszStatus);
}

void DC_OnDestroy(TDCCfg *p)
{
	memcpy(p,&pAW->iCfg,sizeof(TDCCfg));
	memcpy(pAW,&OldWin,sizeof(TWin));
	
	if(pAW->iCfg.pszStatus)
		SetStatus(0,PS_WIN_CENT,pAW->iCfg.pszStatus);
}

//=======================================================
//将Win Rc 转为 屏幕Rc
BOOL ToDxRc(TRc *ipRc,TRc *opRc)
{
int Top,Left, Bottom,Right,Height,Width;

	Bottom=ipRc->Top+ipRc->Height;
	Bottom=GetBottom(Bottom);
	if(Bottom<0)
		return FALSE;
	Top	= GetTop(ipRc->Top);
	if(Top<0)
		return FALSE;
	Left= GetLeft(ipRc->Left);
	Right = ipRc->Left+ipRc->Width;
	Right = GetRight(Right);
	if(Left<0||Right<0)
		return FALSE;
	Height=Bottom-Top;
	if(Height<=0)
		return FALSE;
	Width=Right-Left;
	if(Width<=0)
		return FALSE;
	opRc->Top = Top;
	opRc->Height = Height;
	opRc->Left = Left;
	opRc->Width = Width;
	return TRUE;
}

void DC_Border(TDCCfg *pc, BOOL bClear)
{
TRc *pRc=&pAD->BRc; 
int Top,Left,Bottom,Right,Len;
int nAddLen=0;
	DX_ClearRc(&pAD->BRc);

	Left=pRc->Left;
	Top=pRc->Top;
	Len=pRc->Width + GetBitNum(GetBitMask(pc->byRightLM,TRUE), TRUE);
	if(pc->nTopLH)
	{
		if (bClear)
			DX_RowLine(Top, Left, Len, pc->nTopLH,0x00);
		else
		{
			nAddLen += pc->nTopLH;
			DX_RowLine(Top, Left, Len, pc->nTopLH,0xFF);
		}
	}
	Bottom=pRc->Top + pRc->Height -pc->nBottomLH;
	if(pc->nBottomLH)
	{
		if (bClear)
			DX_RowLine(Bottom, Left, Len ,pc->nBottomLH,0x00);
		else
		{
			nAddLen += pc->nBottomLH;
			DX_RowLine(Bottom, Left, Len ,pc->nBottomLH,0xFF);
		}
	}
	Top=pAD->Rc.Top-pc->nTopLH;
	Len=pAD->Rc.Height+nAddLen; 
	if(pc->byLeftLM)
	{
		if (bClear)
			DX_ColLine(Top,Left,Len,0);
		else
		{
			DX_ColLine(Top,Left,Len,pc->byLeftLM);
		}
	}	
	if(pc->byRightLM)
	{
		Right=pRc->Left + pRc->Width;
		if (bClear)
			DX_ColLine(Top,Right,Len,0);
		else
			DX_ColLine(Top,Right,Len,pc->byRightLM);
	}	
}
#endif


