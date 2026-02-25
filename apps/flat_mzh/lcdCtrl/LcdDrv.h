#ifndef _LCDDRV_H_
#define _LCDDRV_H_
//刷新屏幕
void DX_UpdateWin(TRc *pRc);
//画横线
void DX_RowLine(int Top,int Left,int Len,int width,uint8 bData);
//画竖线
void DX_ColLine(int Top,int Left,int Len,uint8 bData);
//两点间画线
void DX_PPLine(long x1,long y1,long x2,long y2,uint8 byDel);
void DX_PPLine2(TPOINT pt1,TPOINT pt2,uint8 byDel);
TPOINT DX_PPLine3(TPOINT pt1,int angle, int len,uint8 byDel);
void DX_DrawCurve(int32 nXStart,int32 nXEnd, int32 nInvl,int32 *pYArray );
void DX_DrawPoint(long nX,long nY,uint8 byDel);
void DX_Arrow(int nX, int nY, int at, uint8 byDel);

//写一英文字符
void EOut(int row,int col,char ch, FONT_TYPE ft);
void SOut(int row,int col,char *pSC, BOOL bOrFlag, FONT_TYPE ft);

//显示一个汉字
int COut(int row,int col,char *pHz, uint32 Font);
uint8 GetBitMask( uint8 byVal, BOOL bLeft );
int GetBitNum( uint8 byVal, BOOL bLeft );

int DX_Outb(int Row,int Col,uint8 Data, uint8 Mask);
int DX_Xorb(int Row,int Col,uint8 Data, uint8 Mask);
int DX_Orb(int Row,int Col,uint8 Data, uint8 Mask);

void DX_FillRc(TRc *ipRc,uint8 byData);
void DX_XFillRc(TRc *ipRc);
#define DX_ClearRc(x) DX_FillRc(x,0);
void DX_XorRc(TRc *ipRc, int n5A);
void DX_OrRc(TRc *ipRc,uint8 byData);

#endif //_LCDDRV_H_
