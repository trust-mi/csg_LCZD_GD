#include "lcd.h"
#include "lcdflat.h"
#if(MTP_LCD)
#include "win.h"
extern TWin *pAW; //活动窗口信息
static int gRow;
static int gCol;

FONT_TYPE SetFont( FONT_TYPE ft )
{
FONT_TYPE prvFont;
TDCCfg *pc = &pAW->iCfg;

	prvFont = pc->curFont;
	pc->curFont = ft;
	return prvFont;
}

FONT_TYPE GetFont(void)
{//返回当前的FONT_TYPE
	if (pAW)
		return pAW->iCfg.curFont;
	return FONT16;
}

void GotoCursor(int Row,int Col)
{
	gRow = Row;
	gCol = Col;
}

void FillRc(TRc *pRc,uint8 byData)
{
TRc DxRc;

	if(!ToDxRc(pRc,&DxRc))
		return;
	DX_FillRc(&DxRc,byData);
}

void XorRc(TRc *ipRc, int n5A)
{
TRc DxRc;
	if(ToDxRc(ipRc,&DxRc)!=TRUE)
		return;

	DX_XorRc(&DxRc,n5A);
}

int GetRowEx(int Row, int nSingleHigh, int nStartRow)
{//根据带格式的坐标获取窗口坐标
int nTmpRow;
TDCCfg *pc=&pAW->iCfg;
int nLineSpace = (pc->_nLineSpace&MASK_LINE_SPACE)+CCHAR_H(GetFont())-nSingleHigh;

	switch( Row&PS_STY_MASK )
	{
	case PS_WIN_CENT:
		nTmpRow = (GetBottom(MLCD_HEIGHT)-GetTop(nStartRow*CCHAR_H(GetFont()))-(nSingleHigh+nLineSpace))/2+PS_SIGN_VAL(Row)*CCHAR_H(GetFont())/2; 
		break;
	case PS_WIN_BTM: 
		nTmpRow = GetBottom(MLCD_HEIGHT)-GetTop(nStartRow*CCHAR_H(GetFont()))-(nSingleHigh+nLineSpace)-Row*CCHAR_H(GetFont())/2;
		break;
	case PS_WIN_TOP:
		nTmpRow=0;	
		break;
	case PS_ROW_CENT:
		nTmpRow = (Row&PS_VAL_MASK)*(nSingleHigh+nLineSpace)/2+nLineSpace/2;
		break;
	case PS_ROW_BTM:
		nTmpRow = (Row&PS_VAL_MASK)*(nSingleHigh+nLineSpace)/2+nLineSpace;
		break;
	case PS_WIN_PRENT:
		nTmpRow = GetBottom(MLCD_HEIGHT)-(pAW->ibStatus?MH_STATUS:0)-nStartRow*CCHAR_H(GetFont())-nSingleHigh;
		if (nTmpRow<0)
		{
			nTmpRow = GetBottom(MLCD_HEIGHT)-(pAW->ibStatus?MH_STATUS:0)-nSingleHigh;
		}
		else
		{
			nTmpRow = nStartRow*CCHAR_H(GetFont());
		}
		break;
	case PS_ROW_TOP:
	default: 		
		nTmpRow = (Row&PS_VAL_MASK)*(nSingleHigh+nLineSpace)/2;
		break;
	}
	return max(0,nTmpRow);
}

//Col 为半个字节数|格式
//nStrPixelLen 为字符串象素长度
int GetColEx(int Col, int nStrPixelLen)
{
int nTmpCol;
	switch( (uint32)Col&PS_STY_MASK )
	{
	case PS_WIN_CENT:
		nTmpCol = (GetRight(MLCD_WIDTH)-GetLeft(0)-nStrPixelLen)/2+PS_SIGN_VAL(Col)*ECHAR_W(GetFont()); 
		break;
	case PS_WIN_RIGT:	
		nTmpCol = GetRight(MLCD_WIDTH)-1-GetLeft(0)-nStrPixelLen-(Col&PS_VAL_MASK)*ECHAR_W(GetFont());
		break;
	case PS_WIN_LEFT:
	default:
		nTmpCol = ToPixelLen(Col);
		break;
	}
	return max(0,nTmpCol);
}

//Col 为半个字节数
int TxtOutEx( int Row, int Col, char *p, uint32 Font )
{
int nTmpRow, nTmpCol, nRet;
	FONT_TYPE ft = SetFont((FONT_TYPE)Font);
	nTmpRow = GetRowEx( Row, CCHAR_H(Font), 0 );
	nTmpCol = GetColEx( Col, GetStrPixelLen(p) );
	nRet = TxtOut( nTmpRow, nTmpCol, p, Font );
	SetFont(ft);
	return nRet;
}

static int GetCharLeft(int Left,int CharWidth)
{
int Right=Left+CharWidth;
int charLeft;	

	charLeft=GetLeft(Left);
	if(charLeft<0)//在窗口右侧
		return -1;

	Right=GetRight(Right);
	if(Right<0)//在窗口左侧
		return -2;
	if(Right-charLeft<(CharWidth-1))
		return -3;//宽度不够
	return charLeft;
}

//Col 步长为英文字节宽度
int TxtOut(int Row,int Col,char *p, uint32 Font )
{//返回下一行坐标

int Top,Bottom;
int Left=Col*ECHAR_W(Font); 
int nRtRow;	
char *sp;
TDCCfg *pc=&pAW->iCfg;	
BOOL bOrFlag = FALSE;
int nStrCol = GetStrPixelLen(p);

	Col &= PS_VAL_MASK; //屏蔽格式
	Row &= PS_VAL_MASK; //

	nRtRow=Row + (pc->_nLineSpace&MASK_LINE_SPACE);
	if(NULL==p)
	{
		return nRtRow;
	}

	if(nStrCol+Col>pAD->VRc.Width)
	{//修正虚拟窗口宽度
		pAD->VRc.Width=nStrCol+Col;
	}

	Bottom=GetBottom(Row+CCHAR_H(pc->curFont))+1;
	if(Bottom<0)//在窗口上侧
		return nRtRow;

	Top=GetTop(Row);
	if(Top<0)//在窗口下侧
		return nRtRow;
	if(Bottom-Top<CCHAR_H(Font))
		return nRtRow; //不足一行的空间
	
	while(*p)
	{
		if(p[0]=='\\' && p[1]=='a')	//给英文字符加框
		{
			Left=GetCharLeft(Col,ECHAR_W(Font));
			EOut(Top,Left+1,p[2], (FONT_TYPE)Font);
			DX_ColLine(Top,Left,ECHAR_H(Font),0x80);
			DX_ColLine(Top,Left+ECHAR_W(Font)+1,ECHAR_H(Font),0x80);
			DX_RowLine(Top,Left,ECHAR_W(Font)+1,1,0xFF);
			DX_RowLine(Top+ECHAR_H(Font)-1,Left,ECHAR_W(Font)+1,1,0xFF);
			p+=3;
			Col+=ECHAR_W(Font)+3;
			continue;
		}
		if(((p[0]&0x80) && (p[1]&0x80)))
		{//汉字
			Left=GetCharLeft(Col,CCHAR_W(Font));
			if(Left==-1)
			{//在窗口右侧
				return nRtRow;
			}
			if(Left>=0)
			{
				COut(Top,Left,p,Font);
			}
			p+=2;
			Col+= CCHAR_W(Font);
		}
		else
		{//英文或特殊符号
			bOrFlag = FALSE;
			if( p[0]=='\\'&&p[1]=='|' )
			{//与前一个字或
				p+=2;
				Col-=CCHAR_W(Font);
				bOrFlag = TRUE;
			}
			sp=p;			
			if(*p>=' ')
			{
				Left=GetCharLeft(Col,ECHAR_W(Font));
				p++;
				Col+=ECHAR_W(Font);
			}
			else
			{//特殊字符
				Left=GetCharLeft(Col,CCHAR_W(Font));
				p+=2;
				Col+=CCHAR_W(Font);
			}

			if(Left==-1)
			{//在窗口右侧
				return nRtRow;
			}

			if(Left>=0)
			{
				if(*sp>=' ')
				{
					if(!gbPwd)
					{
						EOut(Top,Left,*sp, (FONT_TYPE)Font);
					}
					else
					{
						EOut(Top,Left,'*', (FONT_TYPE)Font);
					}
				}
				else
				{
				#if(MLCD_SCHAR)
					SOut(Top,Left,sp, bOrFlag, (FONT_TYPE)Font);
				#endif
				}
			}
		}
	}
	return nRtRow;
}


//画横线
/*
单位：
Row - 半行
Left - uint8(半个字)
Len - uint8(半个字)
Height - 像素
*/
int RowLineEx(int Row,int Col,int Len,int Height,uint8 byData)
{
int nTmpRow = GetRowEx( Row, CCHAR_H(GetFont()), 0 );
int nTmpCol = GetColEx( Col, Len );
	return RowLine(nTmpRow, nTmpCol, ToPixelLen(Len), Height, byData);
}

int RowLine(int Top,int Left,int Len,int Height,uint8 byData)
{
int nRtRow=Top+Height;
TRc Rc;
TRc DxRc;
	Rc.Top=Top;
	Rc.Left =Left;
	Rc.Height =Height;
	Rc.Width = Len;

	if(ToDxRc(&Rc,&DxRc)!=TRUE)
		return nRtRow;
	
	DX_RowLine(DxRc.Top, DxRc.Left, DxRc.Width,DxRc.Height, byData);
	return nRtRow;
}

void ColLineEx(int Row,int Col,int Len, uint8 byData)
{
int nTmpRow = GetRowEx( Row, CCHAR_H(GetFont()), 0 );
int nTmpCol = GetColEx( Col, Len );
	ColLine(nTmpRow, nTmpCol, GetRowEx(Len, CCHAR_H(GetFont()), 0), byData);
}

//画竖线
void ColLine(int Top,int Left,int Len,uint8 byData)
{
TRc Rc;
TRc DxRc;

	Rc.Top=Top;
	Rc.Left =Left;
	Rc.Height =Len;
	Rc.Width = 1;
	if(ToDxRc(&Rc,&DxRc))
	{
		DX_ColLine(DxRc.Top,DxRc.Left,DxRc.Height,byData);
	}
	return ;
}

void SetPageMax( int nPageMax )
{
TDCCfg *pc = &pAW->iCfg;
	pc->byPageMax = (uint8)(max(1, nPageMax&~MASK_PAGE_SHOW)|nPageMax);
}

void SetLineInfo(FONT_TYPE ft,int LineSpace)
{
TDCCfg *pc = &pAW->iCfg;
	SetLineInfoEx(ft, LineSpace, pc );
}

void SetLineInfoEx(FONT_TYPE ft,int LineSpace, TDCCfg *pc )
{
	pc->curFont = ft;
	pc->_nLineSpace &= ~MASK_LINE_SPACE;
	pc->_nLineSpace |= (LineSpace&MASK_LINE_SPACE);
}

void SetKeyStep( uint16 wLineStep, TDCCfg *pc )
{
	pc->_nLineSpace &= (int32)~MASK_LINE_STEP;
	pc->_nLineSpace |= (wLineStep<<16);
}

//CT_TXT 格式的对齐方式 PS_ROW_TOP, 设0按缺省方式
void SetTxtStyle( int nRStyle, int nCStyle )
{
TDCCfg *pc = &pAW->iCfg;
	pc->_nRowStyle = nRStyle;
	pc->_nColStyle = nCStyle;
}

int XorTxtOut(int Row,int Col,char *szStr, int n5A)
{
TRc Rc;
int nRtRow;
TDCCfg *pc = &pAW->iCfg;

	nRtRow=TxtOut(Row,Col,szStr, pc->curFont);
	Rc.Top = Row;
	Rc.Left=Col;
	Rc.Height = CCHAR_H(pc->curFont);
	Rc.Width = GetStrPixelLen(szStr);
	XorRc(&Rc, n5A);
	return nRtRow;
}

static void DrawRowBar(int Top,int Left,int Start,int RealLen)
{
uint8 k;
int i;
TRc Rc;

	Rc.Top = Top;
	Rc.Height = BAR_HEIGHT;
	Rc.Width =1;
	Left+=(Start)/ECHAR_W(GetFont());
	//处理左边
	k=0;
	for(i=0;i<8 && RealLen ;i++)
	{
		if((Start%8)==0)
			break;
		RealLen--;
		Start++;
		k<<=1;
		k|=1;
	}
	if(k)
	{
		Rc.Left = Left;
		DX_OrRc(&Rc,k);
		Left++;
	}
	//处理中间
	if(RealLen>=8)
	{
		DX_RowLine(Top, Left,ToPixelLen(RealLen),BAR_HEIGHT,0xFF);
		Left+=ToPixelLen(RealLen);
		RealLen%=ECHAR_W(GetFont());
	}
	if(RealLen)
	{
		k=0;
		while(RealLen--)
		{
			k>>=1;
			k|=0x80;
		}
		Rc.Left = Left;
		DX_OrRc(&Rc,k);
	}
}

#if(MLCD_BAR)
static void RowStatusBar(void)
{//横型条 13*13点阵
//ＬＥＦＴ＝＝＝＝＝＝＝＝＝ＲＩＧＨＴ
TRc *pRc=&pAD->Rc;
int Top  = pRc->Top + pRc->Height;	
int Left = pRc->Left;
#if(BAR_HEIGHT==8)
int BarWidth = pRc->Width-4;
int i;
uint8 LeftBar[8]={0xFE,0xFE,0xF6,0xE6,0xC6,0xE6,0xF6,0xFE};
uint8 RightBar[8]={0x7F,0x7F,0x6F,0x67,0x63,0x67,0x6F,0x7F};
#else
int BarWidth = pRc->Width-4;
#endif
int Start; 
int Len; //OK;	
TRc Rc;

#if(BAR_HEIGHT==8)
	for(i=0;i<8;i++)
		DX_Outb(Top+i,Left,LeftBar[i]);
#else
 #if(MLCD_SCHAR)
	SOut(Top,Left,"\1m",0,FONT16);//反显上箭头
 #endif
#endif	

	Left+=2;
	Rc.Top    = Top;
	Rc.Left   = Left;
	Rc.Height = BAR_HEIGHT;

	if(pAD->VRc.Height > pAD->Rc.Height)
	{
	#if(BAR_HEIGHT==8)
		Rc.Width  = BarWidth + 4;
	#else
		Rc.Width  = BarWidth + 4;
	#endif
	}
	else
	{
		Rc.Width = BarWidth;
	}
	DX_XFillRc(&Rc);

#if(BAR_HEIGHT==8)
	Left+=BarWidth;
	for(i=0;i<8;i++)
		DX_Outb(Top+i,Left,RightBar[i]);
	Left-=BarWidth;
#else
 #if(MLCD_SCHAR)
	SOut(Top,Left+BarWidth,"\1n",0,FONT16);//反显右箭头
 #endif
#endif	
	BarWidth*=ECHAR_W(GetFont());
	//计算实体的起点
	Start=BarWidth*pAD->VRc.Left/pAD->VRc.Width; 
	//计算实体的长度
	Len=BarWidth*pRc->Width/pAD->VRc.Width; //OK;
	if(Start+Len+1>=BarWidth)
		Start=BarWidth-Len;

	DrawRowBar(Top,Left,Start,Len);
}

static void ColStatusBar(void)
{//竖型条 13*13点阵
TRc *pRc=&pAD->Rc;
int Top  = pRc->Top;	
int Left = pRc->Left+pRc->Width;

#if(BAR_HEIGHT==8)
int BarHeight = pRc->Height-8;
int i;
uint8 UpBar[5]={0xFF,0xF7,0xE3,0xFF,0x00};
uint8 DownBar[5]={0x00,0xFF,0xE3,0xF7,0xFF};

#else
int BarHeight = pRc->Height-BAR_HEIGHT*2;
#endif
int Start; 
int Len; //OK;	
int Stop;
TRc Rc;

#if(BAR_HEIGHT ==8 )
	for(i=0;i<5;i++)
		DX_Outb(Top+i,Left,UpBar[i]);
#else
#if(MLCD_SCHAR)
	SOut(Top,Left,"\1k",0,FONT16);//反显上箭头
#endif
#endif	

#if(BAR_HEIGHT==8)
	Top+=4;
#else
	Top+=BAR_HEIGHT;
#endif

#if(BAR_HEIGHT ==8)
	Stop=Top+BarHeight-1;
	for(i=0;i<5;i++)
		DX_Outb(Stop+i,Left,DownBar[i]);
#else
#if(MLCD_SCHAR)
	Stop=Top+BarHeight-1;
	SOut(Stop,Left,"\1l",0,FONT16);//反显下箭头
#endif
#endif

	BarHeight-=2;
	Top++;
	Rc.Top = Top;
	Rc.Left =Left;
	Rc.Height = BarHeight;
	Rc.Width = BAR_WIDTH;
	DX_XFillRc(&Rc);
	//计算实体的起点
	Start=Top + BarHeight*pAD->VRc.Top/pAD->VRc.Height; 

	//计算实体的长度
	Len=BarHeight*pAD->Rc.Height/pAD->VRc.Height; //OK;	
	
	if(Start+Len+1>Stop)
		Start = Stop-Len;
	DX_RowLine(Start,Left,BAR_WIDTH,Len,0xFF);
}

#endif

//自动显示水平或垂直状态条
#if(MLCD_BAR)
void DrawRowOrColBar(void)
{
int i;
BOOL RowBarShowed;
BOOL ColBarShowed;

	if(!pAW->iCfg.bBarEnable)
		return;
	RowBarShowed=FALSE;
	ColBarShowed=FALSE;
	for(i=0;i<2;i++)
	{
		if(!RowBarShowed)
		{
			if(pAD->Rc.Width < pAD->VRc.Width)
			{//行超
				RowBarShowed = TRUE;
				pAD->Rc.Height -= BAR_HEIGHT;
			}
		}
		if(!ColBarShowed)
		{//列超
			if(pAD->Rc.Height < pAD->VRc.Height)
			{
				ColBarShowed=TRUE;
				pAD->Rc.Width -= BAR_WIDTH;
			}
		}
	}

	if(RowBarShowed)
		RowStatusBar();
	if(ColBarShowed)
		ColStatusBar();

	if(RowBarShowed)
	{
		pAD->Rc.Height += BAR_HEIGHT;
		if(pAD->VRc.Height<pAD->Rc.Height)
			pAD->VRc.Height = pAD->Rc.Height + BAR_HEIGHT;
	}
	if(ColBarShowed)
	{
		pAD->Rc.Width += BAR_WIDTH;
		if(pAD->VRc.Width<pAD->Rc.Width )
			pAD->VRc.Width += BAR_WIDTH;
	}
}
#endif

int Display(char *p)
{//返回下一行坐标
int Top,Bottom;
int Width =	pAD->BRc.Width ;
int nHeight=pAW->iUnionHeight;
TDCCfg *pc=&pAW->iCfg;

#if(MLCD_BAR)
	Width -= BAR_WIDTH;
#endif
	while(*p)
	{
		if(p[0]=='\r')
		{//回车
			gCol=0;
			p++;
			continue;
		}
		if(p[0]=='\n')
		{//换行
			gRow+=nHeight;
			p++;
			continue;
		}
		if( (p[0]&0x80)&&p[1]==0 )
		{//半个中文字符，到结尾
			break;
		}
		if((p[0]&0x80)||(p[0]<2))
		{//汉字或特殊字符
			if(gCol+CCHAR_W(pc->curFont)>Width )
			{//自动换行
				gRow+=nHeight;
				gCol=0;
			}
			Bottom=GetBottom(gRow+nHeight);
			if(Bottom<0)//在窗口上侧
			{
				p+=2;
				gCol+=CCHAR_W(pc->curFont);
				continue;
			}
			Top=GetTop(gRow);
			if(Top<0)//在窗口下侧
			{
				p+=2;
				gCol+=CCHAR_W(pc->curFont);
				continue;
			}
			if(Bottom-Top<CCHAR_H(pc->curFont))
			{//不足一行的空间
				p+=2;
				gCol+=CCHAR_W(pc->curFont);
				continue;
			}
			if(p[0]&0x80)
			{
				COut(Top,pAD->Rc.Left + gCol,p, pc->curFont);
			}
			else
			{
		#if(MLCD_SCHAR)
				SOut(Top,pAD->Rc.Left + gCol,p,0, pc->curFont);
		#endif
			}
			p+=2;
			gCol+=CCHAR_W(pc->curFont);
		}
		else
		{//英文或特殊符号
			if(gCol+ECHAR_W(pc->curFont)>Width )
			{//自动换行
				gRow+=nHeight;
				gCol=0;
			}
			Bottom=GetBottom(gRow+nHeight);
			if(Bottom<0)//在窗口上侧
			{
				p++;
				gCol+=ECHAR_W(pc->curFont);
				continue;
			}
			Top=GetTop(gRow);
			if(Top<0)//在窗口下侧
			{
				p++;
				gCol+=ECHAR_W(pc->curFont);
				continue;
			}
			if(Bottom-Top<CCHAR_H(pc->curFont))
			{//不足一行的空间
				p++;
				gCol+=ECHAR_W(pc->curFont);
				continue;
			}
			EOut(Top,pAD->Rc.Left + gCol,*p, pc->curFont);
			p++;
			gCol+=ECHAR_W(pc->curFont);
		}
	}
	return gRow;
}

int GetMenuHeigh( int nLineSpace, int nLineCnt )
{
	return nLineCnt*(CCHAR_H(GetFont())+nLineSpace) + 4;
}

void SetWinStruct( TDCCfg *pCfg, const WIN_STRUCT *pWS, uint8 byWSSize, uint8 byPageMax )
{
int	nMaxSel=GetMaxSelect(pWS, byWSSize);
PARA_WIN_STRUCT *pPara;
char *szDesc;

	CHECKPTR0(pCfg);
	CHECKPTR0(pWS);
	if ( (pWS[0].ct&CT_MASK) == CT_POP_MENU )
	{
		pCfg->Rc.Top = GetRowEx(pWS[0].Top, byWSSize*(CCHAR_H(GetFont())+pCfg->_nLineSpace), pCfg->_nCurSelect);	//起始行
		if(pAW->hWinVar)
		{
			pPara	= (PARA_WIN_STRUCT *)pAW->hWinVar;
			szDesc	= (char *)pPara[0].adwPara[0];
		}
		else
			szDesc	= NULL;
		if(szDesc == NULL)
			szDesc	= pWS[0].szDesc;

		pCfg->Rc.Left  = GetColEx( pWS[0].Left, GetStrPixelLen(szDesc) );	//起始列
		pCfg->Rc.Width = GetStrPixelLen(szDesc)+((pCfg->byLeftLM?2:0)+(pCfg->byRightLM?2:0));	//宽度
		pCfg->Rc.Height = GetMenuHeigh(pCfg->_nLineSpace&MASK_LINE_SPACE, nMaxSel);	//高度
	}
	pCfg->pWinStruct = pWS;
	pCfg->byWinStructSize = byWSSize;
	pCfg->byPageMax = byPageMax;
	pCfg->byCurPage = 0;
}
#endif

