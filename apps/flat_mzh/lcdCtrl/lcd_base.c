#include "lcd.h"
#include "lcdflat.h"
#if(MTP_LCD)
#include <math.h>
extern uint8 LcdBuf[MLCD_HEIGHT][MLCD_WIDTH/8+1];

void DX_DrawPoint(long nX,long nY,uint8 byDel)
{
	if (byDel)
	{//擦除某点
		if( LcdBuf[nY][nX/8]&(1<<(7-nX%8)) )
		{//本来有点
			LcdBuf[nY][nX/8] &= ~(1<<(7-nX%8));
			LcdBuf[nY][MLCD_WIDTH/8]=0;
		}
	}
	else
	{//画某点
		if( 0==(LcdBuf[nY][nX/8]&(1<<(7-nX%8))) )
		{
			LcdBuf[nY][nX/8] |= (1<<(7-nX%8));
			LcdBuf[nY][MLCD_WIDTH/8]=0;
		}
	}
}
//画曲线, dwInvl LLBYTE-x轴间隔；LHBYTE-pYArray起始下标；HLBYTE-pYArray显示最大下标
void DX_DrawCurve(int32 nXStart,int32 nXEnd, int32 nInvl,int32 *pYArray )
{
long nX;
uint8 byYIndS=LHBYTE(nInvl);
uint8 byXIndNext = max(1,LLBYTE(nInvl));

	for( nX=0; nX<nXEnd-nXStart-byXIndNext; nX += byXIndNext  )
	{
		if (byYIndS+1>=HLBYTE(nInvl))
		{//数组显示边界
			break;
		}
		DX_PPLine(nX+nXStart,pYArray[byYIndS],nX+nXStart+byXIndNext,pYArray[byYIndS+1],0);
		++byYIndS;
	}
}

//两点间划线
void DX_PPLine(long x1,long y1,long x2,long y2,uint8 byDel)
{//Bresenham画斜线算法
long dx,dy,e;
    dx=x2-x1;
    dy=y2-y1;

    if(dx>=0)
    {
        if(dy >= 0)
        {// dy>=0
            if(dx>=dy)
            {// 1/8 octant
                e=dy-dx/2;
                while(x1<=x2)
                {
                    DX_DrawPoint(x1,y1,byDel);
                    if(e>0){y1+=1;e-=dx;}
                    x1+=1;
                    e+=dy;
                }
            }
            else
            {// 2/8 octant
                e=dx-dy/2;
                while(y1<=y2)
                {
                    DX_DrawPoint(x1,y1,byDel);
                    if(e>0){x1+=1;e-=dy;}
                    y1+=1;
                    e+=dx;
                }
            }
        }
        else
        {// dy<0
            dy=-dy;   // dy=abs(dy)
            if(dx>=dy)
            {// 8/8 octant
                e=dy-dx/2;
                while(x1<=x2)
                {
                    DX_DrawPoint(x1,y1,byDel);
                    if(e>0){y1-=1;e-=dx;}
                    x1+=1;
                    e+=dy;
                }
            }
            else
            {// 7/8 octant
                e=dx-dy/2;
                while(y1>=y2)
                {
                    DX_DrawPoint(x1,y1,byDel);
                    if(e>0){x1+=1;e-=dy;}
                    y1-=1;
                    e+=dx;
                }
            }
        }
    }
    else
    {//dx<0
        dx=-dx;//dx=abs(dx)
        if(dy >= 0)
        {// dy>=0
            if(dx>=dy)
            {// 4/8 octant
                e=dy-dx/2;
                while(x1>=x2)
                {
                    DX_DrawPoint(x1,y1,byDel);
                    if(e>0){y1+=1;e-=dx;}
                    x1-=1;
                    e+=dy;
                }
            }
            else
            {// 3/8 octant
                e=dx-dy/2;
                while(y1<=y2)
                {
                    DX_DrawPoint(x1,y1,byDel);
                    if(e>0){x1-=1;e-=dy;}
                    y1+=1;
                    e+=dx;
                }
            }
        }
        else
        {// dy<0
            dy=-dy;   // dy=abs(dy)
            if(dx>=dy) 
            {// 5/8 octant
                e=dy-dx/2;
                while(x1>=x2)
                {
                    DX_DrawPoint(x1,y1,byDel);
                    if(e>0){y1-=1;e-=dx;}
                    x1-=1;
                    e+=dy;
                }
            }
            else
            {// 6/8 octant
                e=dx-dy/2;
                while(y1>=y2)
                {
                    DX_DrawPoint(x1,y1,byDel);
                    if(e>0){x1-=1;e-=dy;}
                    y1-=1;
                    e+=dx;
                }
            }
        }
    }
}

void DX_PPLine2(TPOINT pt1,TPOINT pt2,uint8 byDel)
{
	DX_PPLine( pt1.nX, pt1.nY, pt2.nX, pt2.nY, byDel );
}

TPOINT DX_PPLine3(TPOINT pt1,int angle, int len,uint8 byDel)
{
#define PRECISION	100000
#define pi			3.1415926535
double radians;
TPOINT pt2;

	switch(angle)
	{
	case 0	:	pt2.nX = pt1.nX + len;	pt2.nY = pt1.nY;		break;
	case 180:	pt2.nX = pt1.nX - len;	pt2.nY = pt1.nY;		break;
	case 90	:	pt2.nX = pt1.nX;		pt2.nY = pt1.nY-len;	break;
	case 270:	pt2.nX = pt1.nX;		pt2.nY = pt1.nY+len;	break;
	default	:
		radians = (angle*pi)/180;
		pt2.nX = (int)((pt1.nX*PRECISION + len*cos(radians)*PRECISION)/PRECISION);
		pt2.nY = (int)((pt1.nY*PRECISION - len*sin(radians)*PRECISION)/PRECISION);	
		break;
	}	
	DX_PPLine( pt1.nX, pt1.nY, pt2.nX, pt2.nY, byDel );
	return pt2;
}

void DX_Arrow(int nX, int nY, int at, uint8 byDel)
{
TPOINT point, ptDes;
double radians = pi+(at&CT_MASK)*pi/180;
double dbVal=1;
int Len = 3;	//箭头大小

	point.nX = nX;
	point.nY = nY;
	switch(at&~CT_MASK)
	{
 	case CT_ROW_LEFT:
 		ptDes.nX = point.nX + 3*Len;
		ptDes.nY = point.nY - Len;
		DX_PPLine2( point, ptDes, 0 );
		ptDes.nY = point.nY + Len;
		DX_PPLine2( point, ptDes, 0 );
		break;
	case CT_ROW_RGHT:
		ptDes.nX = point.nX - 3*Len;
		ptDes.nY = point.nY - Len;
		DX_PPLine2( point, ptDes, 0 );
		ptDes.nY = point.nY + Len;
		DX_PPLine2( point, ptDes, 0 );
		break;
	case CT_COL_TOP:
		ptDes.nY = point.nY + 3*Len;
		ptDes.nX = point.nX + Len;
		DX_PPLine2( point, ptDes, 0 );
		ptDes.nX = point.nX - Len;
		DX_PPLine2( point, ptDes, 0 );
		break;
	case CT_COL_BTM:
		ptDes.nY = point.nY - 3*Len;
		ptDes.nX = point.nX + Len;
		DX_PPLine2( point, ptDes, 0 );
		ptDes.nX = point.nX - Len;
		DX_PPLine2( point, ptDes, 0 );
		break;
	case CT_COL_ANG:
		dbVal = sin(radians-0.3)*PRECISION;
		ptDes.nY = (int)((point.nY*PRECISION - 3*Len*dbVal)/PRECISION);
		dbVal = cos(radians-0.3)*PRECISION;
		ptDes.nX = (int)((point.nX*PRECISION + 3*Len*dbVal)/PRECISION);
		DX_PPLine2( point, ptDes, 0 );
		dbVal = sin(radians+0.3)*PRECISION;
		ptDes.nY = (int)((point.nY*PRECISION - 3*Len*dbVal)/PRECISION);
		dbVal = cos(radians+0.3)*PRECISION;
		ptDes.nX = (int)((point.nX*PRECISION + 3*Len*dbVal)/PRECISION);
		DX_PPLine2( point, ptDes, 0 );
		break;
	}
}

//画横线
void DX_RowLine(int Top,int Left,int Len,int Width,uint8 byData)
{
int Row=Top;
int Col;
int i,j;

	for(i=0;i<Width;i++,Row++)
	{
		Col=Left;
		for(j=0; j<Len/8; ++j)
		{
			Col = DX_Outb(Row,Col,byData, byData);
		}
		if (Len%8)
		{
			Col = DX_Outb(Row,Col,byData, (uint8)(byData<<(8-(Len%8))) );
		}
	}
}

//画竖线
void DX_ColLine(int Top,int Left,int Len,uint8 byData)
{
int Row=Top;
int i;

	for(i=0;i<Len;i++,Row++)
	{
		DX_Orb(Row, Left, byData, 0xFF);
	}
}

void DX_FillRc(TRc *pRc,uint8 byData)
{
int Row,Col;
int i,j;
int Len=pRc->Width;

	Row=pRc->Top;
	for(i=0;i<pRc->Height;i++,Row++)
	{
		Col = pRc->Left;  
		for(j=0; j<Len/8; ++j)
		{
			Col = DX_Outb(Row,Col,byData, 0xFF);
		}
		if(Len%8)
		{
			Col = DX_Outb(Row,Col,byData, (uint8)(0xFF<<(8-(Len%8))) );
		}
	}
}

void DX_XorRc(TRc *pRc, int n5A)
{
int Row,Col;
int i,j;
int Len=pRc->Width;
uint8 byData[2] = {0xFF,0xFF};

	if (n5A)
	{
		byData[0] = 0x55;
		byData[1] = 0xAA;
	}
	Row=pRc->Top;
	for(i=0;i<pRc->Height;i++,Row++)
	{
		Col=pRc->Left;  
		for(j=0;j<Len/8;++j)
		{
			Col = DX_Xorb(Row,Col,byData[i%2], 0xFF);
		}
		if(Len%8)
		{
			Col = DX_Xorb(Row,Col,byData[i%2], (uint8)(0xFF<<(8-(Len%8))) );
		}
	}
}

void DX_XFillRc(TRc *pRc)
{//背景区域填充
int Row,Col;
int i,j;
uint8 byData;
int Len=pRc->Width;

	Row=pRc->Top;
	for(i=0;i<pRc->Height;i++,Row++)
	{
		Col=pRc->Left;  

		if(Row%2)
			byData=0x55;
		else
			byData=0xAA;
		
		for(j=0; j<Len/8; ++j)
		{
			Col = DX_Outb(Row,Col,byData, 0xFF);
		}
		if(Len%8)
		{
			Col = DX_Outb(Row,Col,byData, (uint8)(0xFF<<(8-(Len%8))) );
		}
	}
}

void DX_OrRc(TRc *pRc,uint8 byData)
{//区域或填充
int Row,Col;
int i,j;
int Len=pRc->Width;

	Row=pRc->Top;
	for(i=0;i<pRc->Height;i++,Row++)
	{
		Col=pRc->Left;  
		for(j=0; j<Len/8; ++j)
		{
			Col = DX_Orb(Row,Col,byData, 0xFF);
		}
		if(Len%8)
		{
			Col = DX_Orb(Row,Col,byData, (uint8)(0xFF<<(8-(Len%8))) );
		}
	}
}
#endif

