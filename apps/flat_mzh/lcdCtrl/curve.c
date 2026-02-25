#include "lcd.h"
#include "lcdflat.h"
#if(MLCD_CURVE && MTP_LCD)
#include "win.h"

#define X_SPACE	2	//x轴离窗口边距
#define Y_SPACE 2

///////////////////////////////////////////////////////////////
//	函 数 名 : OnInit
//	函数功能 : 处理编辑框控件初始化消息
//	处理过程 : 
//	备    注 : 
//	作    者 : 吴成谱
//	时    间 : 2004年2月4日
//	返 回 值 : void
//	参数说明 : HPARA hObj,编辑框控件句柄
///////////////////////////////////////////////////////////////
static void OnInit(HPARA hObj)
{
TCurve *p=(TCurve *)hObj;
TDCCfg *pc=&p->iCfg;
	pc->hObj = p; 
}

///////////////////////////////////////////////////////////////
//	函 数 名 : OnKey
//	函数功能 : 处理编辑框控件按键消息
//	处理过程 : 
//	备    注 : 
//	作    者 : 吴成谱
//	时    间 : 2004年2月4日
//	返 回 值 : void
//	参数说明 : HPARA hObj,编辑框控件句柄
//				uint32 dwKey
///////////////////////////////////////////////////////////////
static void OnKey(HPARA hObj,uint32 dwKey)
{
TCurve *p=(TCurve *)hObj;
TCurveCfg *pCC = &p->Cfg;
#define SpeedUp 4 //快速移动倍数

	switch(dwKey)
	{
	case KEY_DOWN: //缩小
		if( p->pCtrl )
		{
			if (p->pCtrl->byZoom>1)
			{
				p->pCtrl->byZoom /= 2;
				p->byYIndS = p->byCurX/p->pCtrl->byXInv - p->byCurX/(p->pCtrl->byXInv*p->pCtrl->byZoom);
				ClearWin();
			}
			else
			{//快速移动
				DX_PPLine( p->byCurX+p->shCurveXS, GetTop(0)+Y_SPACE, p->byCurX+p->shCurveXS,  GetTop(0)+pCC->Rc.Height-Y_SPACE, 1);
				p->byCurX += (uint8)(p->pCtrl->byXInv*SpeedUp);
				p->byCurX = (uint8)(p->byCurX/(p->pCtrl->byXInv*SpeedUp)*(p->pCtrl->byXInv*SpeedUp));//取步长整数倍
				if (p->byCurX>p->pCtrl->byXInv*((p->pCtrl->byYSize-1)/SpeedUp*SpeedUp) )
				{//出界
					p->byCurX = 0;
				}
			}
		}
		break;
	case KEY_UP: //放大
		if( p->pCtrl )
		{
			if (p->pCtrl->byZoom<8)
			{//最大放8倍
				p->pCtrl->byZoom *= 2;
			}
			p->byYIndS = p->byCurX/p->pCtrl->byXInv - p->byCurX/(p->pCtrl->byXInv*p->pCtrl->byZoom);
			ClearWin();
		}
		break;
	case KEY_LEFT:  
		if( p->pCtrl )
		{
			DX_PPLine( p->byCurX+p->shCurveXS, GetTop(0)+Y_SPACE, p->byCurX+p->shCurveXS,  GetTop(0)+pCC->Rc.Height-Y_SPACE, 1);
			if ( p->byCurX==0 && p->byYIndS!=0 )
			{//0点,但Y值不是0点，曲线右移
				--p->byYIndS;
				p->byCurX = 0;
				ClearWin();
			}
			else 
			{
				p->byCurX -= (uint8)(p->pCtrl->byXInv*p->pCtrl->byZoom);
				p->byCurX = (uint8)(p->byCurX/(p->pCtrl->byXInv*p->pCtrl->byZoom)*(p->pCtrl->byXInv*p->pCtrl->byZoom));//取步长整数倍
				if ( p->byCurX>=p->pCtrl->byXInv*((p->pCtrl->byYSize-1)/p->pCtrl->byZoom*p->pCtrl->byZoom) )
				{//出界
					if(p->pCtrl->byZoom==1)
					{
						p->byCurX = (uint8)(p->pCtrl->byXInv*((p->pCtrl->byYSize-1)/p->pCtrl->byZoom*p->pCtrl->byZoom));
					}
					else
					{//放大情况下，左右不互通
						p->byCurX = 0;
					}
				}
			}
		}
		break;
	case KEY_RIGHT:
		if( p->pCtrl )
		{
			DX_PPLine( p->byCurX+p->shCurveXS, GetTop(0)+Y_SPACE, p->byCurX+p->shCurveXS, GetTop(0)+pCC->Rc.Height-Y_SPACE, 1);
			if( p->byCurX>=p->pCtrl->byXInv*((p->pCtrl->byYSize-1)/p->pCtrl->byZoom*p->pCtrl->byZoom) //步长整数倍边界
				&& p->pCtrl->byYIndx < p->pCtrl->byYSize-1 )
			{//右临界曲线左移
				++p->byYIndS;
				p->byCurX = (uint8)(p->byCurX/(p->pCtrl->byXInv*p->pCtrl->byZoom)*(p->pCtrl->byXInv*p->pCtrl->byZoom));
				ClearWin();
			}
			else
			{
				p->byCurX += (uint8)(p->pCtrl->byXInv*p->pCtrl->byZoom);
				p->byCurX = (uint8)(p->byCurX/(p->pCtrl->byXInv*p->pCtrl->byZoom)*(p->pCtrl->byXInv*p->pCtrl->byZoom));//取步长整数倍
				if (p->byCurX>p->pCtrl->byXInv*((p->pCtrl->byYSize-1)/p->pCtrl->byZoom*p->pCtrl->byZoom) )
				{//出界
					if(p->pCtrl->byZoom==1)
					{
						p->byCurX = 0;
					}
					else
					{//放大情况下，左右不互通
						p->byCurX = (uint8)(p->pCtrl->byXInv*((p->pCtrl->byYSize-1)/p->pCtrl->byZoom*p->pCtrl->byZoom));
					}
				}
			}
		}
		break;
	case KEY_ENT:
	case KEY_ESC:
		//.MemFree( p->pYShowArray );
		//.p->pYShowArray = NULL;
		WinClose();
		return;
	default:
		return;
	}
	p->pCtrl->byYIndx = p->byYIndS + p->byCurX/p->pCtrl->byXInv/p->pCtrl->byZoom;
	p->byYIndE = (uint8)(p->byYIndS + (p->shCurveXE-p->shCurveXS)/(p->pCtrl->byXInv*p->pCtrl->byZoom)-1);//设p->byYIndS为0点
	if(pCC->UpdateData)
		pCC->UpdateData( p );
	WinOnPaint();
}

///////////////////////////////////////////////////////////////
//	处理过程 : 
//	备    注 : 
//	作    者 : 吴成谱
//	时    间 : 2004年2月4日
//	返 回 值 : void
//	参数说明 : TCurveCfg *p 编辑框控件指针
///////////////////////////////////////////////////////////////
void Curve_StdCfg(TCurveCfg *p)
{
	memset(p,0,sizeof(TCurveCfg));
	p->Rc.Height = 80;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : Curve_OnCreate
//	函数功能 : 处理编辑框控件创建信息
//	处理过程 : 
//	备    注 : 
//	作    者 : 吴成谱
//	时    间 : 2004年2月4日
//	返 回 值 : void
//	参数说明 : TCurveCfg *pc,编辑框控件配置表
//				TCurve *po   编辑框控件指针
///////////////////////////////////////////////////////////////
void Curve_OnCreate(TCurveCfg *pc,TCurve *po)
{
TDCCfg *p;

	memset(po,0,sizeof(*po));
	memcpy(&po->Cfg,pc,sizeof(*pc));

	p=&po->iCfg;
	memcpy(&p->Rc,&pc->Rc,sizeof(TRc));
	p->byLeftLM = 0x00;
	p->byRightLM= 0x00;
	p->nTopLH	= 0;
	p->nBottomLH= 0;
	p->hObj		= po;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : Curve_OnInit
//	函数功能 : 处理编辑框控件初始化信息
//	处理过程 : 
//	备    注 : 
//	作    者 : 吴成谱
//	时    间 : 2004年2月4日
//	返 回 值 : void
//	参数说明 : TCurveCfg *p 编辑框控件指针
///////////////////////////////////////////////////////////////
void Curve_OnInit(TCurve *p)
{
TDCCfg *pc=&p->iCfg;
TCurveCfg *pCC=&p->Cfg; 

	p->bInitOk = FALSE;
	if(!CreateDC(pc))
		return ;
	memcpy(&p->DC,pAD,sizeof(TDC));
	p->shCurveXS = (short)(X_SPACE+pCC->Rc.Left);
	p->shCurveXE = (short)(p->shCurveXS+p->pCtrl->byYSize*p->pCtrl->byXInv);
	if (p->pCtrl->byXInv==0)
		p->pCtrl->byXInv = 1;
	if( p->pCtrl->byZoom == 0)
		p->pCtrl->byZoom = 1;

	p->byCurX = (uint8)(p->pCtrl->byXInv*p->pCtrl->byZoom);
	p->byYIndS = 0;
	p->pCtrl->byYIndx = p->byYIndS + p->byCurX/p->pCtrl->byXInv/p->pCtrl->byZoom;

	//.p->pYShowArray = MemAlloc(sizeof(long)*p->pCtrl->byYSize);
	p->pYShowArray = &p->pCtrl->pYArray[p->pCtrl->byYSize];
	p->bInitOk = TRUE;
	DeleteDC();
}

void Trans2Show( int32 *pValArry, int32 *prShowArry,int nNum, uint32 dwYZero )
{//将实际的值转换到显示Y轴值
long i, nMax=pValArry[0];
int nStep;
	for ( i=0; i<nNum; ++i )
	{
		if (pValArry[i]&BIT31)
		{//无效数据不参与
			continue;
		}
		if (pValArry[i]>nMax)
			nMax = pValArry[i];
	}
	nStep = 1 + nMax/max(1,(HIWORD(dwYZero)-LOWORD(dwYZero)));
	for ( i=0; i<nNum; ++i )
	{
		if (pValArry[i]&BIT31)
		{//无效数据
			prShowArry[i] = HIWORD(dwYZero);
			continue;
		}
		prShowArry[i] = HIWORD(dwYZero)-pValArry[i]/nStep;
	}
}

void ShowXYCurve(TCurve *p)
{//画坐标线和曲线
TCurveCfg *pCC = &p->Cfg;
short shInd;
	//Y坐标线
	if (pCC->lXYArray&CT_COL_TOP)
	{//
		DX_Arrow( pCC->Rc.Left+X_SPACE, GetTop(0), CT_COL_TOP, 0 );
	}
	if (pCC->lXYArray&CT_COL_BTM)
	{//
		DX_Arrow( pCC->Rc.Left+X_SPACE, GetTop(0)+pCC->Rc.Height, CT_COL_BTM, 0 );
	}
	DX_PPLine( pCC->Rc.Left+Y_SPACE, GetTop(0), pCC->Rc.Left+Y_SPACE, GetTop(0)+pCC->Rc.Height, 0 );
	//X坐标线
	if (pCC->lXYArray&CT_ROW_RGHT)
	{//
		DX_Arrow( (pCC->Rc.Left+pCC->Rc.Width), GetTop(0)+pCC->Rc.Height-X_SPACE, CT_ROW_RGHT, 0 );
	}
	if (pCC->lXYArray&CT_ROW_LEFT)
	{//
		DX_Arrow( pCC->Rc.Left,GetTop(0)+pCC->Rc.Height-X_SPACE, CT_ROW_LEFT, 0 );
	}
	//画坐标间隔点
	for(shInd=p->shCurveXS; shInd<p->shCurveXE; shInd+=p->pCtrl->byXInv*p->pCtrl->byZoom )
	{
		DX_DrawPoint(shInd, GetTop(0)+pCC->Rc.Height-X_SPACE-1, 0 );
	}
	DX_PPLine( pCC->Rc.Left, GetTop(0)+pCC->Rc.Height-X_SPACE, (pCC->Rc.Left+pCC->Rc.Width), GetTop(0)+pCC->Rc.Height-X_SPACE, 0 );

	Trans2Show(p->pCtrl->pYArray, p->pYShowArray, p->pCtrl->byYSize, MDW(0,(uint8)(GetTop(0)+pCC->Rc.Height-X_SPACE), 0, (uint8)(GetTop(0)+6+X_SPACE)));
	DX_DrawCurve( p->shCurveXS,p->shCurveXE, MDW(0,p->pCtrl->byYIndMax, p->byYIndS, (uint8)(p->pCtrl->byZoom*p->pCtrl->byXInv)), p->pYShowArray );
}

static void OnPaint(HPARA hObj,BOOL bActive)
{
TCurve *p=(TCurve *)hObj;
TCurveCfg *pCC = &p->Cfg;
	
	if(!p->bInitOk)
		return ;
	ChangeDC(&p->DC);
	ShowXYCurve(p);
	DX_PPLine( p->byCurX+p->shCurveXS, GetTop(0)+Y_SPACE, p->byCurX+p->shCurveXS, GetTop(0)+pCC->Rc.Height-Y_SPACE, 0);
	ResetDC();
	//放在父DC环境中更新Status信息
	if (pCC->UpdateStatus)
	{
		pCC->UpdateStatus();
	}
}

///////////////////////////////////////////////////////////////
//	函 数 名 : Curve_OnPaint
//	函数功能 : 处理编辑框控件绘画信息
//	处理过程 : 
//	备    注 : 
//	作    者 : 吴成谱
//	时    间 : 2004年2月4日
//	返 回 值 : void
//	参数说明 : TCurveCfg *p 编辑框控件指针
//				BOOL bActive 活动标志
///////////////////////////////////////////////////////////////
void Curve_OnPaint(TCurve *p,BOOL bActive)
{
TCurveCfg *pCC = &p->Cfg;
TRc Rc = pCC->Rc;

	if(!p->bInitOk)
		return ;
	
	ChangeDC(&p->DC);
	ShowXYCurve(p);
	if(bActive)
	{
		Rc.Height -= 2*Rc.Top; //上下对称
		FillRc( &Rc, 0x5A );
		TxtOutEx(PS_WIN_CENT,PS_WIN_CENT,"\"确认\"进入",FONT16);
	}
	ResetDC();
}

///////////////////////////////////////////////////////////////
//	函 数 名 : Curve_OnActive
//	函数功能 : 处理编辑框控件激活消息
//	处理过程 : 
//	备    注 : 
//	作    者 : 吴成谱
//	时    间 : 2004年2月4日
//	返 回 值 : void
//	参数说明 : TCurveCfg *p 编辑框控件指针
///////////////////////////////////////////////////////////////
void Curve_OnActive(TCurve *p)
{
TDCCfg *pc=&p->iCfg;
TWin *pWin;	
	
	pWin= DC_WinCreate(pc);
	if(NULL==pWin)
		return;

	pc=&pWin->iCfg; 
	pc->hObj = p;

	//改变边框风格
	pc->byLeftLM = 0x00;
	pc->byRightLM = 0x00;

	pc->fOnInit = OnInit;
	pc->fOnKey = OnKey;
	pc->fOnPaint = OnPaint;

	DC_WinOnActive(pWin);
}
#endif

