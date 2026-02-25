#include "lcd.h"
#include "lcdflat.h"
#if(MTP_LCD)
uint8 LcdBuf[MLCD_HEIGHT][MLCD_WIDTH/8+1];
/*
注：
\1a：上箭头
\1b：下箭头
\1c：左箭头
\1d：右箭头
\1e：ESC
\1f：ENT
\1g：CHECKBOX  复选框（选中）
\1h：CHECKBOX  复选框（未选中）
\1i: SELECTBOX 单选框（选中）
\1j: SELECTBOX 单选框（未选中）
\1k：反显上箭头
\1l：反显下箭头
\1m：反显左箭头
\1n：反显右箭头
\1o: 遥信合
\1p: 遥信分
..
\1z:
\2a
.
.
\7z 共可组成182种图形
*/
uint8 *GetEMap(char ch, FONT_TYPE ft);
uint8 *GetCMap(char *p, FONT_TYPE ft);
uint8 *GetSMap(char *pSC, FONT_TYPE Font);

void EOut(int row,int col,char ch, FONT_TYPE Font)
{//写一英文字符
uint8 *p;
int i,j,ks=0;

	p	= GetEMap(ch, Font);
	for(i=0;i<ECHAR_H(Font);i++)
	{
		ks = col;
		for(j=0;j<ECHAR_W(Font)/8;j++,p++)
		{
			ks = DX_Outb(row,ks,*p, 0xFF);
		}
		if (ECHAR_W(Font)%8)
		{
			ks = DX_Outb( row,ks,*p, (uint8)(0xFF<<(8-(ECHAR_W(Font)%8))) );
			++p;
		}
		row++;
	}
}

//显示一个汉字
//int col 为点阵X轴像素数
int COut(int row,int col,char *pHz, uint32 Font)
{
uint8 *p;
int i,j,ks=0;

	p=GetCMap(pHz, (FONT_TYPE)Font);
	for(i=0;i<CCHAR_H(Font);i++)
	{
		ks = col;
		for(j=0;j<CCHAR_W(Font)/8;j++,p++)
		{
			ks = DX_Outb(row,ks,*p, 0xFF);
		}
		if (CCHAR_W(Font)%8)
		{
			ks = DX_Outb( row,ks,*p, (uint8)(0xFF<<(8-(CCHAR_W(Font)%8))) );
			++p;
		}
		row++;
	}
	return ks;
}

#if(MLCD_SCHAR)
void SOut(int row,int col,char *pSC, BOOL bOrFlag, FONT_TYPE ft)
{
uint8 *p;
int i,j,ks;

	p = GetSMap(pSC,ft);
	for(i=0;i<CCHAR_H(ft);i++)
	{
		ks = col;
		for(j=0;j<CCHAR_W(ft)/8;j++,p++)
		{
			if (bOrFlag&&(j==0))
			{//与前一个字或，各自一半
				ks+=ECHAR_W(ft);
				continue;
			}
			ks = DX_Outb(row,ks,*p, 0xFF);
		}
		if (CCHAR_W(ft)%8)
		{
			ks = DX_Outb( row,ks,*p, (uint8)(0xFF<<(8-(CCHAR_W(ft)%8))) );
			++p;
		}
		row++;
	}
}
#endif

int GetBitNum( uint8 byVal, BOOL bLeft )
{//获取位连续为1的位个数, 比如 11010111B的左连续位为2; 右连续位为3
	int i,j=0;
	if (bLeft)
	{
		for (i=7;i>=0;--i)
		{
			if ((byVal&(1<<i))==0)
				break;
			++j;
		}
		return j;
	}
	//从右到左
	for (i=0;i<8;++i)
	{
		if ((byVal&(1<<i))==0)
			break;
		++j;
	}
	return j;
}

uint8 GetBitMask( uint8 byVal, BOOL bLeft )
{//获取byVal的掩码,比如 01010000B的左掩码为11110000B; 右掩码为01111111B
	int i;
	uint8 Mask = 0xFF;
	if (bLeft)
	{
		for (i=0; i<8; ++i)
		{
			if (byVal&(1<<i))
			{
				break;
			}
			Mask &= ~(1<<i);
		}
	}
	else
	{
		for (i=7; i>=0; ++i)
		{
			if (byVal&(1<<i))
			{
				break;
			}
			Mask &= ~(1<<i);
		}
	}
	return Mask;
}

//int Col X轴像素点数
//Mask Data的有效值掩码，需从BIT7位开始为1,中间不可有0(比如11010000B是错误的)
//返回下一列X轴像素点数
int DX_Outb(int Row,int Col,uint8 Data, uint8 Mask)
{
int cInd = Col/8;
uint8 byOffSet = (uint8)(Col%8);
uint8 NextMask = (uint8)(Mask<<(8-byOffSet));
uint8 NextData = (uint8)(Data<<(8-byOffSet));

	if((Col >= MLCD_WIDTH)||(Row >= MLCD_HEIGHT))
	{
		return Col;
	}
	if (byOffSet)
	{//需要移位
		if( (LcdBuf[Row][cInd]&(Mask>>byOffSet))!=((Data&Mask)>>byOffSet) )
		{
			LcdBuf[Row][cInd] &= ~(Mask>>byOffSet);
			LcdBuf[Row][cInd] |= ((Data&Mask)>>byOffSet);
			LcdBuf[Row][MLCD_WIDTH/8]=0;
		}
		if (NextMask)
		{//下一个字节
			if( (LcdBuf[Row][cInd+1]&NextMask) != (NextData&NextMask) )
			{
				LcdBuf[Row][cInd+1] &= ~NextMask;
				LcdBuf[Row][cInd+1] |= (NextData&NextMask);
				LcdBuf[Row][MLCD_WIDTH/8]=0;
			}
		}
	}
	else
	{//8的整数倍
		if( (LcdBuf[Row][Col/8]&Mask)!=(Data&Mask) )
		{
			LcdBuf[Row][Col/8] &= ~Mask;
			LcdBuf[Row][Col/8] |= (Data&Mask);
			LcdBuf[Row][MLCD_WIDTH/8]=0;
		}
	}
	return GetBitNum(Mask, TRUE)+Col;
}

int DX_Xorb(int Row,int Col,uint8 Data, uint8 Mask)
{
uint8 byOld = LcdBuf[Row][Col/8], by5A = (Data!=0xFF);
int cInd = Col/8;
uint8 byOffSet = (uint8)(Col%8);
uint8 NextMask = (uint8)(Mask<<(8-byOffSet));
uint8 NextData = (uint8)(Data<<(8-byOffSet));

	if((Col >= MLCD_WIDTH)||(Row >= MLCD_HEIGHT))
	{
		return Col;
	}
	if (byOffSet)
	{//需要移位
		Data >>= byOffSet;
		Data &= (Mask>>byOffSet);
		if (by5A && (LcdBuf[Row][cInd]&(Mask>>byOffSet))!=0)
		{////0x55 0xAA异或
			LcdBuf[Row][cInd]^=Data;
		}
		LcdBuf[Row][cInd]^=Data;
		if (NextMask)
		{//下一个字节
			NextData &= NextMask;
			if (by5A && (LcdBuf[Row][cInd+1]&NextMask)!=0)
			{////0x55 0xAA异或
				LcdBuf[Row][cInd+1]^=NextData;
			}
			LcdBuf[Row][cInd+1]^=NextData;
		}
		LcdBuf[Row][MLCD_WIDTH/8]=0;
	}
	else
	{//8的整数倍
		byOld = LcdBuf[Row][cInd];
		Data &= Mask;
		if (by5A && (LcdBuf[Row][cInd]&Mask)!=0)
		{////0x55 0xAA异或
			LcdBuf[Row][cInd]^=Data;
		}
		LcdBuf[Row][cInd]^=Data;
		if (byOld!=LcdBuf[Row][cInd])
		{
			LcdBuf[Row][MLCD_WIDTH/8]=0;
		}
	}
	return GetBitNum(Mask, TRUE)+Col;
}

int DX_Orb(int Row,int Col,uint8 Data, uint8 Mask)
{
uint8 byOld;
int cInd = Col/8;
uint8 byOffSet = (uint8)(Col%8);
uint8 NextMask = (uint8)(Mask<<(8-byOffSet));
uint8 NextData = (uint8)(Data<<(8-byOffSet));

	if((Col >= MLCD_WIDTH)||(Row >= MLCD_HEIGHT))
	{
		return Col;
	}
	if (byOffSet)
	{//需要移位
		Data >>= byOffSet;
		Data &= (Mask>>byOffSet);
		LcdBuf[Row][cInd]|=Data;
		if (NextMask)
		{//下一个字节
			NextData &= NextMask;
			LcdBuf[Row][cInd+1]|=NextData;
		}
		LcdBuf[Row][MLCD_WIDTH/8]=0;
	}
	else
	{//8的整数倍
		byOld = LcdBuf[Row][Col/8];
		LcdBuf[Row][Col/8]|=(Data&Mask);
		if (byOld!=LcdBuf[Row][Col/8])
		{
			LcdBuf[Row][MLCD_WIDTH/8]=0;
		}
	}
	return GetBitNum(Mask, TRUE)+Col;
}
#endif
