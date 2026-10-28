///////////////////////////////////////////////////////////////
//	文 件 名 :func.c
//	文件功能 :系统用基本功能函数
//	作    者 : jiangjy
//	创建时间 : 2015年7月22日
//	项目名称 ：
//	操作系统 :
//	备    注 :
//	历史记录： :
///////////////////////////////////////////////////////////////
#include "__def.h"
#include <string.h>
#include <malloc.h>

const uint8 chCRCHTalbe[]={
	0x00, 0x3D, 0x7A, 0x47, 0xF5, 0xC8, 0x8F, 0xB2, 0xD6, 0xEB, 0xAC, 0x91, 0x23, 0x1E, 0x59, 0x64,
	0x91, 0xAC, 0xEB, 0xD6, 0x64, 0x59, 0x1E, 0x23, 0x47, 0x7A, 0x3D, 0x00, 0xB2, 0x8F, 0xC8, 0xF5,
	0x1E, 0x23, 0x64, 0x59, 0xEB, 0xD6, 0x91, 0xAC, 0xC8, 0xF5, 0xB2, 0x8F, 0x3D, 0x00, 0x47, 0x7A,
	0x8F, 0xB2, 0xF5, 0xC8, 0x7A, 0x47, 0x00, 0x3D, 0x59, 0x64, 0x23, 0x1E, 0xAC, 0x91, 0xD6, 0xEB,
	0x3D, 0x00, 0x47, 0x7A, 0xC8, 0xF5, 0xB2, 0x8F, 0xEB, 0xD6, 0x91, 0xAC, 0x1E, 0x23, 0x64, 0x59,
	0xAC, 0x91, 0xD6, 0xEB, 0x59, 0x64, 0x23, 0x1E, 0x7A, 0x47, 0x00, 0x3D, 0x8F, 0xB2, 0xF5, 0xC8,
	0x23, 0x1E, 0x59, 0x64, 0xD6, 0xEB, 0xAC, 0x91, 0xF5, 0xC8, 0x8F, 0xB2, 0x00, 0x3D, 0x7A, 0x47,
	0xB2, 0x8F, 0xC8, 0xF5, 0x47, 0x7A, 0x3D, 0x00, 0x64, 0x59, 0x1E, 0x23, 0x91, 0xAC, 0xEB, 0xD6,
	0x7A, 0x47, 0x00, 0x3D, 0x8F, 0xB2, 0xF5, 0xC8, 0xAC, 0x91, 0xD6, 0xEB, 0x59, 0x64, 0x23, 0x1E,
	0xEB, 0xD6, 0x91, 0xAC, 0x1E, 0x23, 0x64, 0x59, 0x3D, 0x00, 0x47, 0x7A, 0xC8, 0xF5, 0xB2, 0x8F,
	0x64, 0x59, 0x1E, 0x23, 0x91, 0xAC, 0xEB, 0xD6, 0xB2, 0x8F, 0xC8, 0xF5, 0x47, 0x7A, 0x3D, 0x00,
	0xF5, 0xC8, 0x8F, 0xB2, 0x00, 0x3D, 0x7A, 0x47, 0x23, 0x1E, 0x59, 0x64, 0xD6, 0xEB, 0xAC, 0x91,
	0x47, 0x7A, 0x3D, 0x00, 0xB2, 0x8F, 0xC8, 0xF5, 0x91, 0xAC, 0xEB, 0xD6, 0x64, 0x59, 0x1E, 0x23,
	0xD6, 0xEB, 0xAC, 0x91, 0x23, 0x1E, 0x59, 0x64, 0x00, 0x3D, 0x7A, 0x47, 0xF5, 0xC8, 0x8F, 0xB2,
	0x59, 0x64, 0x23, 0x1E, 0xAC, 0x91, 0xD6, 0xEB, 0x8F, 0xB2, 0xF5, 0xC8, 0x7A, 0x47, 0x00, 0x3D,
	0xC8, 0xF5, 0xB2, 0x8F, 0x3D, 0x00, 0x47, 0x7A, 0x1E, 0x23, 0x64, 0x59, 0xEB, 0xD6, 0x91, 0xAC //High
};

const uint8 chCRCLTalbe[]={
	0x00, 0x65, 0xCA, 0xAF, 0x94, 0xF1, 0x5E, 0x3B, 0x4D, 0x28, 0x87, 0xE2, 0xD9, 0xBC, 0x13, 0x76, //LOW
	0xFF, 0x9A, 0x35, 0x50, 0x6B, 0x0E, 0xA1, 0xC4, 0xB2, 0xD7, 0x78, 0x1D, 0x26, 0x43, 0xEC, 0x89,
	0x9B, 0xFE, 0x51, 0x34, 0x0F, 0x6A, 0xC5, 0xA0, 0xD6, 0xB3, 0x1C, 0x79, 0x42, 0x27, 0x88, 0xED,
	0x64, 0x01, 0xAE, 0xCB, 0xF0, 0x95, 0x3A, 0x5F, 0x29, 0x4C, 0xE3, 0x86, 0xBD, 0xD8, 0x77, 0x12,
	0x36, 0x53, 0xFC, 0x99, 0xA2, 0xC7, 0x68, 0x0D, 0x7B, 0x1E, 0xB1, 0xD4, 0xEF, 0x8A, 0x25, 0x40,
	0xC9, 0xAC, 0x03, 0x66, 0x5D, 0x38, 0x97, 0xF2, 0x84, 0xE1, 0x4E, 0x2B, 0x10, 0x75, 0xDA, 0xBF,
	0xAD, 0xC8, 0x67, 0x02, 0x39, 0x5C, 0xF3, 0x96, 0xE0, 0x85, 0x2A, 0x4F, 0x74, 0x11, 0xBE, 0xDB,
	0x52, 0x37, 0x98, 0xFD, 0xC6, 0xA3, 0x0C, 0x69, 0x1F, 0x7A, 0xD5, 0xB0, 0x8B, 0xEE, 0x41, 0x24,
	0x6C, 0x09, 0xA6, 0xC3, 0xF8, 0x9D, 0x32, 0x57, 0x21, 0x44, 0xEB, 0x8E, 0xB5, 0xD0, 0x7F, 0x1A,
	0x93, 0xF6, 0x59, 0x3C, 0x07, 0x62, 0xCD, 0xA8, 0xDE, 0xBB, 0x14, 0x71, 0x4A, 0x2F, 0x80, 0xE5,
	0xF7, 0x92, 0x3D, 0x58, 0x63, 0x06, 0xA9, 0xCC, 0xBA, 0xDF, 0x70, 0x15, 0x2E, 0x4B, 0xE4, 0x81,
	0x08, 0x6D, 0xC2, 0xA7, 0x9C, 0xF9, 0x56, 0x33, 0x45, 0x20, 0x8F, 0xEA, 0xD1, 0xB4, 0x1B, 0x7E,
	0x5A, 0x3F, 0x90, 0xF5, 0xCE, 0xAB, 0x04, 0x61, 0x17, 0x72, 0xDD, 0xB8, 0x83, 0xE6, 0x49, 0x2C,
	0xA5, 0xC0, 0x6F, 0x0A, 0x31, 0x54, 0xFB, 0x9E, 0xE8, 0x8D, 0x22, 0x47, 0x7C, 0x19, 0xB6, 0xD3,
	0xC1, 0xA4, 0x0B, 0x6E, 0x55, 0x30, 0x9F, 0xFA, 0x8C, 0xE9, 0x46, 0x23, 0x18, 0x7D, 0xD2, 0xB7,
	0x3E, 0x5B, 0xF4, 0x91, 0xAA, 0xCF, 0x60, 0x05, 0x73, 0x16, 0xB9, 0xDC, 0xE7, 0x82, 0x2D, 0x48
};

static const uint16 crc16tab[256]= {
    0x0000,0x1021,0x2042,0x3063,0x4084,0x50a5,0x60c6,0x70e7,
    0x8108,0x9129,0xa14a,0xb16b,0xc18c,0xd1ad,0xe1ce,0xf1ef,
    0x1231,0x0210,0x3273,0x2252,0x52b5,0x4294,0x72f7,0x62d6,
    0x9339,0x8318,0xb37b,0xa35a,0xd3bd,0xc39c,0xf3ff,0xe3de,
    0x2462,0x3443,0x0420,0x1401,0x64e6,0x74c7,0x44a4,0x5485,
    0xa56a,0xb54b,0x8528,0x9509,0xe5ee,0xf5cf,0xc5ac,0xd58d,
    0x3653,0x2672,0x1611,0x0630,0x76d7,0x66f6,0x5695,0x46b4,
    0xb75b,0xa77a,0x9719,0x8738,0xf7df,0xe7fe,0xd79d,0xc7bc,
    0x48c4,0x58e5,0x6886,0x78a7,0x0840,0x1861,0x2802,0x3823,
    0xc9cc,0xd9ed,0xe98e,0xf9af,0x8948,0x9969,0xa90a,0xb92b,
    0x5af5,0x4ad4,0x7ab7,0x6a96,0x1a71,0x0a50,0x3a33,0x2a12,
    0xdbfd,0xcbdc,0xfbbf,0xeb9e,0x9b79,0x8b58,0xbb3b,0xab1a,
    0x6ca6,0x7c87,0x4ce4,0x5cc5,0x2c22,0x3c03,0x0c60,0x1c41,
    0xedae,0xfd8f,0xcdec,0xddcd,0xad2a,0xbd0b,0x8d68,0x9d49,
    0x7e97,0x6eb6,0x5ed5,0x4ef4,0x3e13,0x2e32,0x1e51,0x0e70,
    0xff9f,0xefbe,0xdfdd,0xcffc,0xbf1b,0xaf3a,0x9f59,0x8f78,
    0x9188,0x81a9,0xb1ca,0xa1eb,0xd10c,0xc12d,0xf14e,0xe16f,
    0x1080,0x00a1,0x30c2,0x20e3,0x5004,0x4025,0x7046,0x6067,
    0x83b9,0x9398,0xa3fb,0xb3da,0xc33d,0xd31c,0xe37f,0xf35e,
    0x02b1,0x1290,0x22f3,0x32d2,0x4235,0x5214,0x6277,0x7256,
    0xb5ea,0xa5cb,0x95a8,0x8589,0xf56e,0xe54f,0xd52c,0xc50d,
    0x34e2,0x24c3,0x14a0,0x0481,0x7466,0x6447,0x5424,0x4405,
    0xa7db,0xb7fa,0x8799,0x97b8,0xe75f,0xf77e,0xc71d,0xd73c,
    0x26d3,0x36f2,0x0691,0x16b0,0x6657,0x7676,0x4615,0x5634,
    0xd94c,0xc96d,0xf90e,0xe92f,0x99c8,0x89e9,0xb98a,0xa9ab,
    0x5844,0x4865,0x7806,0x6827,0x18c0,0x08e1,0x3882,0x28a3,
    0xcb7d,0xdb5c,0xeb3f,0xfb1e,0x8bf9,0x9bd8,0xabbb,0xbb9a,
    0x4a75,0x5a54,0x6a37,0x7a16,0x0af1,0x1ad0,0x2ab3,0x3a92,
    0xfd2e,0xed0f,0xdd6c,0xcd4d,0xbdaa,0xad8b,0x9de8,0x8dc9,
    0x7c26,0x6c07,0x5c64,0x4c45,0x3ca2,0x2c83,0x1ce0,0x0cc1,
    0xef1f,0xff3e,0xcf5d,0xdf7c,0xaf9b,0xbfba,0x8fd9,0x9ff8,
    0x6e17,0x7e36,0x4e55,0x5e74,0x2e93,0x3eb2,0x0ed1,0x1ef0
};

const uint32 bit32_mask[32] = {
	0x00000001,0x00000002,0x00000004,0x00000008,0x00000010,0x00000020,0x00000040,0x00000080,
	0x00000100,0x00000200,0x00000400,0x00000800,0x00001000,0x00002000,0x00004000,0x00008000,
	0x00010000,0x00020000,0x00040000,0x00080000,0x00100000,0x00200000,0x00400000,0x00800000,
	0x01000000,0x02000000,0x04000000,0x08000000,0x10000000,0x20000000,0x40000000,0x80000000};
const uint16 bit16_mask[16] = {
	0x0001,0x0002,0x0004,0x0008,0x0010,0x0020,0x0040,0x0080,
	0x0100,0x0200,0x0400,0x0800,0x1000,0x2000,0x4000,0x8000};
const uint8 bit8_mask[8] = {0x01,0x02,0x04,0x08,0x10,0x20,0x40,0x80};

//定义base64编码表
static char *Base64_ectable = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
//根据base64表，以字符找到对应的十进制数据
const uint8 Base64_detable[] = {
	00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00,
	00, 00, 00, 00,	00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00, 00,
	00, 00, 00, 62, 00, 00, 00,	63, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 00, 00,
	00, 00, 00, 00, 00, 00, 01, 02, 03, 04, 05, 06, 07,  8,  9, 10, 11, 12, 13, 14,
	15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 00, 00, 00, 00, 00, 00, 26, 27, 28,
	29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48,
	49, 50, 51};

BOOL IsBigEndian(void)
{
int32 a=1 ;

    if(((char*)&a)[sizeof(int32)-1] == 1)
        return TRUE ;
    else
        return FALSE ;
}

uint16 SwapWord(uint16 iw)
{
uint16 w;
uint8 *sp=(uint8 *)&iw;
uint8 *dp=(uint8 *)&w;

	dp[0]=sp[1];
	dp[1]=sp[0];
	return w;
}

uint32 SwapDWord(uint32 idw)
{
uint32 dw;
uint8 *sp=(uint8 *)&idw;
uint8 *dp=(uint8 *)&dw;

	dp[0]=sp[3];
	dp[1]=sp[2];
	dp[2]=sp[1];
	dp[3]=sp[0];
	return dw;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : WX86
//	函数功能 : 将当前数据转换为小端存贮模式数据
//	处理过程 :
//	备    注 :
//	作    者 : jiangjy
//	时    间 : 2015年7月22日
//	返 回 值 : uint16
//	参数说明 : uint16 wVal
///////////////////////////////////////////////////////////////
uint16 WX86(uint16 wVal)
{
	if(IsBigEndian())
	{
		return SwapWord(wVal);
	}
	return wVal;
}

uint32 DWX86(uint32 dwVal)
{
	if(IsBigEndian())
	{
		return SwapDWord(dwVal);
	}
	return dwVal;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : W68K
//	函数功能 : 将当前数据转换为大端存贮模式数据
//	处理过程 :
//	备    注 :
//	作    者 : jiangjy
//	时    间 : 2015年7月22日
//	返 回 值 : uint16
//	参数说明 : uint16 wVal
///////////////////////////////////////////////////////////////
uint16 W68K(uint16 wVal)
{
	if(!IsBigEndian())
	{
		return SwapWord(wVal);
	}
	return wVal;
}

uint32 DW68K(uint32 dwVal)
{
	if(!IsBigEndian())
	{
		return SwapDWord(dwVal);
	}
	return dwVal;
}

uint32 SearchHead1(HPARA hBuf, uint32 Len,uint32 Offset1,uint8 Key1)
{
uint8 *Buf=(uint8 *)hBuf;
uint32 i;

	for(i=0;i<(uint32)(Len-Offset1);i++)
	{
		if(Buf[Offset1+i] == Key1)
			return i;
	}
	return i;
}

uint32 SearchHead2(HPARA hBuf, uint32 Len,uint32 Offset1,uint8 Key1,uint32 Offset2,uint8 Key2)
{
uint8 *Buf = (uint8 *)hBuf;
uint32 i;
uint32 MLen;

	if(Offset1<Offset2)
		MLen=Offset2;
	else
		MLen=Offset1;
	for(i=0;i<(uint32)(Len-MLen);i++)
	{
		if(Buf[Offset1+i]==Key1&&Buf[Offset2+i]==Key2)
			return i;
	}
	return i;
}

//*******************************************************************************************//
//  函数名称：BCDTOBIN
//  函数功能：将一个字节的BCD码转化为BIN码
//  输入参数：uint8 byIn,输入的一个字节
//  返回值：  uint8 byOut,输出的一个字节
//*******************************************************************************************//
uint8 Bcd2Bin(uint8 byIn)
{//OK
uint8 byOut;

	byOut=((byIn>>4)&0xf)*10+(byIn&0xf);
	return byOut;
}

//*******************************************************************************************//
//  函数名称：BCDTOBIN
//  函数功能：将一个字的BCD码转化为BIN码
//  输入参数：uint16 wIn,输入的一个字
//  返回值：  uint16 wOut,输出的一个字
//*******************************************************************************************//
uint16 WBcd2Bin(uint16 wIn)
{//OK
uint8 byHigh,byLow;
uint16 wOut;

	byHigh=HIBYTE(wIn);
	byLow=LOBYTE(wIn);
	wOut=((byHigh>>4)&0xf)*1000+(byHigh&0xf)*100+((byLow>>4)&0xf)*10+(byLow&0xf);
	return wOut;
}

uint32 DWBcd2Bin(uint32 dwIn)
{//NO TEST
uint8 HH,HL,LH,LL;
uint32 dwOut;
	HH=HHBYTE(dwIn);
	HL=HLBYTE(dwIn);
	LH=LHBYTE(dwIn);
	LL=LLBYTE(dwIn);
//12345678
	dwOut=
		 ((HH>>4)&0x0F)*10000000 +
		 (HH&0x0F)*1000000 +
		 ((HL>>4)&0x0F)*100000 +
		 (HL&0x0F)*10000 +
		 ((LH>>4)&0x0F)*1000 +
		 (LH&0x0F)*100 +
		 ((LL>>4)&0x0F)*10 +
		 (LL&0x0F);

	return dwOut;
}

//Bin转换为Bcd
uint8   Bin2Bcd(uint8 byIn)
{
uint8 byOut;
uint8 d1,d2;

	d1=byIn/10;
	d2=byIn%10;
	byOut=d1;
	byOut<<=4;
	byOut+=d2;
	return byOut;
}

uint16  WBin2Bcd(uint16 wIn)
{
uint16 wOut;
uint16 d[4];
int i;
	for(i=3;i>=0;i--)
	{
		d[i]=wIn%10;
		wIn/=10;
	}
	wOut=0;
	for(i=0;i<4;i++)
	{
		wOut<<=4;
		wOut+=d[i];
	}
	return wOut;
}

uint32 DWBin2Bcd(uint32 dwIn)
{
uint32 dwOut;
uint32 d[8];
int i;
	for(i=7;i>=0;i--)
	{
		d[i]=dwIn%10;
		dwIn/=10;
	}
	dwOut=0;
	for(i=0;i<8;i++)
	{
		dwOut<<=4;
		dwOut+=d[i];
	}
	return dwOut;
}

uint64 DL64Bcd2Bin(uint64 dlBcd) 
{
    uint64 result = 0;
    uint8 *bcd = (uint8*)&dlBcd;
	int i;

    for (i = 7; i >= 0; i--) 
	{
        // 处理高四位
        result = result * 10 + ((bcd[i] >> 4) & 0x0F);
        // 处理低四位
        result = result * 10 + (bcd[i] & 0x0F);
    }
	return result;
}

uint64 DL64Bin2Bcd(uint64 dlBin) 
{
uint64 result;
uint64 d[16];
int i;
	
	for(i=15;i>=0;i--)
	{
		d[i]=dlBin%10;
		dlBin/=10;
	}
	result=0;
	for(i=0;i<16;i++)
	{
		result<<=4;
		result+=d[i];
	}
	return result;
}

//BCD到十进制数
uint8 Bcd2Dec(uint8 byBcd)
{
	if((byBcd>='0')&&(byBcd<='9'))
	{
		return byBcd-'0';
	}
	if((byBcd>='A')&&(byBcd<='F'))
	{
		return (byBcd-'A')+10;
	}
	if((byBcd>='a')&&(byBcd<='f'))
	{
		return (byBcd-'a')+10;
	}
	return 0;
}

//十进制数到BCD
uint8 Dec2Bcd(uint8 byDec)
{
	if(byDec<=9)
	{
		return byDec+'0';
	}
	if((byDec>=0xa)&&(byDec<=0x0f))
	{
		return byDec+'A'-10;
	}
	return '0';
}

int32 ASCII2INT(char *p,int32 MaxLen)
{
//MaxLen:最大长度
int32 iRc=0;

	if(MaxLen==0)
		MaxLen=100;
	while(*p && (MaxLen--))
	{
		if ((*p<'0')||(*p>'9'))
		{//非数字停止
			return iRc;
		}
		iRc	*= 10;
		iRc	+= *p-'0';
		p++;
	}
	return iRc;
}

int32 ASCII2INTEX(char *p,int32 MaxLen)
{//MaxLen:最大长度
int32 iRc=0;

    if(MaxLen==0)
		MaxLen=100;
	while(*p && (MaxLen--))
	{
		if ((*p>='0')&&(*p<='9'))
		{//非数字停止
			iRc	*= 0x10;
			iRc	+= *p-'0';
		}
		else if((*p>='a')&&(*p<='f'))
		{
			iRc *= 0x10;
			iRc += (*p - 'a') + 10;
		}
		else if((*p>='A')&&(*p<='F'))
		{
			iRc *= 0x10;
			iRc += (*p - 'A') + 10;
		}
		else break;//非数字停止
		p++;
	}
	return iRc;
}

uint8 Hex2ASCII(uint8 byData,char *pStr,BOOL bCapsLock)
{
uint8 byTmp;
uint8 byLen;
char *pData;
uint8 byIndex;

	pData = pStr;
	byLen = 0;
	for (byIndex=0;byIndex<2;byIndex++)
	{
		if (byIndex == 0)
			byTmp = (uint8)((byData>>4)&0x0F);
		else
			byTmp = (uint8)(byData&0x0F);

		if ((byTmp>=0x00) && (byTmp<=0x09))
		{
			byTmp += 0x30;
			pData[byLen++] = (char)byTmp;
		}
		else if ((byTmp>=0x0A) && (byTmp<=0x0F))
		{
			byTmp += 0x37;
			if(bCapsLock==FALSE)
				byTmp += 0x20;	//小写字母
			pData[byLen++] = (char)byTmp;
		}
	}
	return byLen;
}

uint32 a2Hex(char *p,int MaxLen)
{//MaxLen:最大长度
uint32 dwRc=0;
	
	if(MaxLen==0)
		MaxLen	= 8;
	while(*p && MaxLen--)
	{
		if ( *p == 0)
		{
			return dwRc;
		}
		else if((*p == '\r')||(*p == '\n'))
			break;
		dwRc <<=4 ;
		dwRc	+= Bcd2Dec(*p);
		p++;
	}
	return dwRc;
}

int a2i(char *p,int MaxLen)
{//MaxLen:最大长度
int iRc=0;
char *s = strdup(p);
	
    if(MaxLen == 0)
		MaxLen=10000;
	if(s==NULL) 
		return 0;
	while(*p && MaxLen--)
	{
		if(*(p+1) == '-')
			p+=2;
		if(*p == 0x20)
			p++;
		if ( *p<'0'||*p>'9' )
		{//非数字停止
			free(s);
			return iRc;
		}
		iRc*=10;
		iRc+=*p-'0';
		p++;
	}
	if (*(s+1) == '-')
		iRc = 0-iRc;
	free(s);
	return iRc;
}

uint32 DWCheckSum(HPARA pBuf,uint32 dwLen)
{
uint8 *p=(uint8 *)pBuf;
uint32 dwSum=0;
uint32 i;

	for(i=0;i<dwLen;i++)
	{
		dwSum += p[i];
	}
	return dwSum;
}

uint8 CheckSum(HPARA pBuf,uint32 dwLen)
{
	return (uint8)DWCheckSum(pBuf,dwLen);
}

uint16 CRC16_1021(uint16 crc,uint8 *pBuf,uint32 count)
{
uint32 dwI,dwJ;
uint16 wCRC=crc,wVal;

	for(dwI=0;dwI<count;dwI++)
	{
		wVal	= (uint16)(pBuf[dwI]<<8);
		for(dwJ=0;dwJ<8;dwJ++)
		{
			if((short)(wVal ^ wCRC) < 0)
				wCRC	= (uint16)(wCRC<<1)^0x1021;
			else
				wCRC	<<= 1;
			wVal<<= 1;
		}
	}
	return wCRC;
}

#if 0
void InvertUint8(uint8 *dBuf, uint8 *srcBuf)
{
	int i;
	uint8 tmp = 0;

	for (i = 0; i < 8; i++)
	{
		if (srcBuf[0] & (1 << i))
			tmp |= 1 << (7 - i);
	}
	dBuf[0] = tmp;
}

void InvertUint16(uint16 *dBuf, uint16 *srcBuf)
{
	int i;
	uint16 tmp;

	for (i = 0; i < 16; i++)
	{
		if (srcBuf[0] & (1 << i))
			tmp |= 1 << (15 - i);
	}
	dBuf[0] = tmp;
}

uint16 CRC16_CCITT(uint16 wCRCin, uint8 *data, uint32 datalen)
{
	uint16 wCPoly = 0x1021;
	uint8 wChar = 0,i;
	
	while (datalen--)
	{
		wChar = *(data++);
		InvertUint8(&wChar, &wChar);
		wCRCin ^= (wChar << 8);
		for (i = 0; i < 8; i++)
		{
			if (wCRCin & 0x8000)
				wCRCin = (wCRCin << 1) ^ wCPoly;
			else
				wCRCin = wCRCin << 1;
		}
	}
	InvertUint16(&wCRCin, &wCRCin);
	return (wCRCin);
}


uint16 CRC16_CCITT1(uint16 wCRCin, uint8 *data, uint32 datalen)
{
    uint16 wCPoly = 0x1021;
    uint16 wChar = 0;
	uint8 i;
    
    InvertUint16(&wCPoly,&wCPoly);
    while (datalen--)
    {
        wCRCin ^= *data;
        for(i = 0;i < 8;i++)
        {
            if(wCRCin & 0x01)
                wCRCin = (wCRCin >> 1) ^ wCPoly;
            else
                wCRCin = wCRCin >> 1;
        }
		data++;
    }
    return (wCRCin);
}
#endif

uint16 CRC16_CCITT(uint16 crc,uint8 *pdata,uint32 len)
{
	uint32 i, j;

	for ( j=0; j<len;j++)
	{
		crc^=pdata[j];
		
		for (i=0; i<8; i++)
		{
			if( (crc&0x0001) >0)
			{
				crc = (crc >> 1) ^ 0x8408;//0x1021 翻转  0x8408
			}
			else
				crc >>= 1;
		}
	}
	return crc;
}

void SetDot  (uint8 *pBuf,  uint32 DotNo,uint32 dwMax)
{//在pBuf的DotNo处设置标记点
uint32 ByteNo; //DotNo所处的字节号
uint32 BitNo;  //DotNo在字节内所处的位号

	if(NULL == pBuf)
		return;
	if(DotNo>= dwMax )//越界
	   	return ;
    ByteNo = DotNo>>3;
	BitNo  = DotNo&0x7;
	pBuf[ByteNo] |= (uint8)(1<<BitNo);
}

void ClearDot(uint8 *pBuf,uint32 DotNo,uint32 dwMax)
{//在pBuf的DotNo处清除标记点
uint32 ByteNo; //DotNo所处的字节号
uint32 BitNo;  //DotNo在字节内所处的位号

	if(NULL == pBuf)
		return;

	if(DotNo>= dwMax )//越界
      	return ;

    ByteNo = DotNo>>3;
	BitNo  = DotNo&0x7;
	pBuf[ByteNo] &= (uint8)(~(1<<BitNo));
}

uint8 GetDot  (uint8 *pBuf, uint32 DotNo,uint32 dwMax)
{//获取pBuf的DotNo处标记点
uint32 ByteNo; //DotNo所处的字节号
uint32 BitNo;  //DotNo在字节内所处的位号

	if(NULL == pBuf)
		return 0;
	if(DotNo>= dwMax )//越界
      	return 0;

    ByteNo = DotNo>>3;
	BitNo  = DotNo&7;

	return pBuf[ByteNo] & (uint8)(1<<BitNo);
}

uint32 GetDot_1_Num(uint8 *pBuf,uint32 dwMax)
{
uint32 dwI,dwNum=0;

	for(dwI=0;dwI<dwMax;dwI++)
	{
		if(GetDot(pBuf,dwI,dwMax))
			dwNum++;
	}
	return dwNum;
}

void InvertBuf(uint16 wBufLen, uint8 *pBuf)
{//将缓冲区中数据反序处理
uint16 i,L;
uint8 b;

	L = wBufLen / 2;
	for(i=0; i<L; i++)
	{
		b = pBuf[i];
		pBuf[i] = pBuf[(wBufLen-i)-1];
		pBuf[(wBufLen-i)-1] = b;
	}
}

///////////////////////////////////////////////////////////////
//	函 数 名 : IsBCD
//	函数功能 : 是否是合格的BCD格式
//	处理过程 :
//	备    注 :
//	作    者 : jiangjy
//	时    间 : 2016年5月11日
//	返 回 值 : BOOL
//	参数说明 : uint32 dwData
///////////////////////////////////////////////////////////////
BOOL IsBCD(uint32 dwData)
{
uint8 byI;
uint32 dwTmp=dwData;

	for(byI=0;byI<8;byI++)
	{
		if((dwTmp & 0x0f) > 9)
			return FALSE;
		dwTmp	>>= 4;
	}
	return TRUE;
}

//-----------------------------------------------------------------------------
//  函数名称: BCC
//  函数功能: 求缓冲区内指定的字节数的异或值
//  输入参数: 缓冲区的开始地址，计算的长度
//  返回值：  异或值
//-----------------------------------------------------------------------------
uint8 BCC(uint8 *pBuf,uint32 dwLen)
{
	uint8 x;
	uint32 i;

	x = pBuf[0];
	for(i=1;i<dwLen;i++)
	{
		x ^= pBuf[i];
	}
	return x;
}

/*****************************************
*	对缓冲区中数据减33
******************************************/
void Sub33(uint8 *pBuf, uint16 wLen)
{
	uint16 i;
	
	for(i=0; i<wLen; i++)
	{
		pBuf[i] = pBuf[i] - 0x33;
	}
}
/*****************************************
*	对缓冲区中数据加33
******************************************/
void Add33(uint8 *pBuf, uint16 wLen)
{
	uint16 i;
	
	for(i=0; i<wLen; i++)
	{
		pBuf[i] = pBuf[i] + 0x33;
	}
}
/*! ***************************************************
* make data block 求和 checkcode
* @param[in] uint8 *buf 	data block head point
* @param[in] uint32 len	data block length
* @return uint16	crc16 checkcode
*******************************************************/
uint16 lrc_block(uint8 *buf, uint16 len)
{
uint16 lrc = 0;

	while(len)
	{
		lrc += *buf++;
		len--;
	}
	return 	lrc;
}

int comp_TSA_addr(TSA *s1,TSA *s2)
{
	uint8 i;

	if(s1->len > s2->len)
		return 1;
#if(VER_2022)
	if(s1->vxd != s2->vxd)
		return 1;
#endif
	else if(s1->len < s2->len)
		return -1;
	for(i=0;i<(s1->len+1);i++)
	{
		if(s1->addr[i] > s2->addr[i])
			return 1;
		else if(s1->addr[i] < s2->addr[i])
			return -1;
	}
	return 0;
}

BOOL comp_data(HPARA data1,HPARA data2,uint32 datalen)
{
	uint32 i;
	uint8 *comp1=(uint8 *)data1;
	uint8 *comp2=(uint8 *)data2;

	if((NULL==comp1)||(comp2==NULL))
		return FALSE;
	for (i=0;i<datalen;i++,comp1++,comp2++)
	{
		if(*comp1 != *comp2)
			return FALSE;
	}
	return TRUE;
}

/*! ***************************************************
* esam 查表法 CRC 算法返回4字节校验码
*******************************************************/
uint32 CRC32(uint8 *buf, uint32 len)
{
    uint32 counter;
    uint32 crc = 0;

    for (counter = 0; counter < len; counter++)
        crc = (crc<<8) ^ crc16tab[((crc>>8) ^ *buf++) & 0x00FF];
    return crc;
}

/*base64编码
*将输入字符串按字节切分，取得每个字节对应的二进制值（若不足8比特则高位补0），然后将这些二进制数值串联起来，
*再按照6比特一组进行切分（因为2^6=64），最后一组若不足6比特则末尾补0。将每组二进制值转换成十进制，然后在上
*述表格中找到对应的符号并串联起来就是Base64编码结果。不足时使用=补充
*/
char *Base64_encode(HPARA hCode,uint32 dwCodeLen,uint32 *pdwLen)
{
	uint8 *pHex = (uint8 *)hCode;
	uint32 dwLen;
	uint8 byMod;
	char *pRes;
	uint32 i, j;

	//计算经过base64编码后的字符串长度
	byMod = (dwCodeLen % 3);
	if (dwCodeLen % 3 == 0)
		dwLen = (dwCodeLen / 3) * 4;
	else
		dwLen = (dwCodeLen / 3 + 1) * 4;
	//多申请1个，在与存放结束符
	pRes = malloc(dwLen+1);
	if(NULL == pRes)
	{
		*pdwLen = 0;
		return pRes;
	}
	//以3个8位字符为一组进行编码
	for (i = 0, j = 0; i < (dwLen - 2); j += 3, i += 4)
	{
		pRes[i]		= Base64_ectable[pHex[j] >> 2];
		if((i+4)>=(dwLen - 2))
		{//下一循环结束
			if(byMod==2)
			{
				pRes[i + 1] = Base64_ectable[(pHex[j] & 0x3) << 4 | (pHex[j + 1] >> 4)];
				pRes[i + 2] = Base64_ectable[(pHex[j + 1] & 0xf) << 2];
				continue;
			}
			else if(byMod == 1)
			{
				pRes[i + 1] = Base64_ectable[(pHex[j] & 0x3) << 4];
				continue;
			}
		}
		pRes[i + 1] = Base64_ectable[(pHex[j] & 0x3) << 4 | (pHex[j + 1] >> 4)];
		pRes[i + 2] = Base64_ectable[(pHex[j + 1] & 0xf) << 2 | (pHex[j + 2] >> 6)];
		pRes[i + 3] = Base64_ectable[pHex[j + 2] & 0x3f];
	}
	//不足填充=
	switch (byMod)
	{
	case 1:
		pRes[i - 2] = '=';
		pRes[i - 1] = '=';
		break;
	case 2:
		pRes[i - 1] = '=';
		break;
	}
	pRes[dwLen] = '\0';
	*pdwLen = dwLen;
	return pRes;
}
/*base64解码
*每4个编码值一组组成一个24位的数据流，解码为3个字符
*/
char *Base64_decode(HPARA hCode,uint32 dwCodeLen,uint32 *pdwLen)
{
	uint8 *pStr = (uint8 *)hCode;
	uint32 dwLen;
	uint8 byEqualNum=0;
	uint8 *pRes;
	uint32 i, j;

	//判断编码后的字符串后是否有=
	if (strstr((char *)pStr, "=="))
		byEqualNum = 2;
	else if (strstr((char *)pStr, "="))
		byEqualNum = 1;
	//长度
	dwLen = (dwCodeLen / 4) * 3 -byEqualNum;
	pRes = malloc(dwLen);
	if(NULL == pRes)
	{
		*pdwLen = 0;
		return NULL;
	}

	//以4个字符为一位进行解码
	for (i = 0, j = 0; i < (dwCodeLen - 2); j += 3, i += 4)
	{
		pRes[j]	= (uint8)((uint8)Base64_detable[pStr[i]] << 2)	| (((uint8)Base64_detable[pStr[i + 1]]) >> 4);
		if((i+4)>=(dwCodeLen-2))
		{//下一循环结束
			if(byEqualNum <= 1)//有一个=，
				pRes[j + 1] = (uint8)(((uint8)Base64_detable[pStr[i + 1]]) << 4) | (((uint8)Base64_detable[pStr[i + 2]]) >> 2);
			if(byEqualNum < 1)
				pRes[j + 2] = (uint8)(((uint8)Base64_detable[pStr[i + 2]]) << 6) | ((uint8)Base64_detable[pStr[i + 3]]);
		}
		else
		{
			pRes[j + 1] = (uint8)(((uint8)Base64_detable[pStr[i + 1]]) << 4) | (((uint8)Base64_detable[pStr[i + 2]]) >> 2);
			pRes[j + 2] = (uint8)(((uint8)Base64_detable[pStr[i + 2]]) << 6) | ((uint8)Base64_detable[pStr[i + 3]]);
		}
	}
	*pdwLen = dwLen;
	return (char *)pRes;
}


/*************************************************************
*	函 数 名 : string2hex
*	函数功能 : 字符串转二进制
*	处理过程 :
*	备    注 :
*	作    者 : 张东
*	时    间 : 2021年1月7日
*	返 回 值 : void
*	参数说明 : uint8 *pBuf, uint16 *pwLen, char *pstr, uint16 wLen
*************************************************************/
uint8 *string2hex(char *pBuf, uint32 dwCodeLen, uint32 *pdwLen)
{
	uint8 *pRes=NULL;
	uint32 dwI, dwLen = 0,dwTotal;
	uint8 byTmp=0;
	
	if((NULL == pBuf)||(0 == dwCodeLen))
		return NULL;
	dwTotal = (dwCodeLen+1)/2;
	dwTotal = (dwTotal+127)/128*128;
	pRes = malloc(dwTotal);
	if(NULL == pRes)
		return NULL;
	
	for (dwI = 0; dwI < dwCodeLen; dwI++,pBuf++)
	{
		byTmp *= 0x10;
		if ((*pBuf <= 'F') && (*pBuf >= 'A'))
			byTmp += (*pBuf - 'A' + 10);
		else if ((*pBuf <= 'f') && (*pBuf >= 'a'))
			byTmp += (*pBuf - 'a' + 10);
		else if ((*pBuf <= '9') && (*pBuf >= '0'))
			byTmp += (*pBuf - '0');
		else//非法字符
			break;
		if (dwI % 2)
		{
			pRes[dwLen++] = byTmp;
			byTmp = 0;
		}
	}
	if(pdwLen)
		*pdwLen = dwLen;
	return pRes;
}

void string2hexFree(uint8 *p)
{
	if(p)
		free(p);
}

/*************************************************************
*	函 数 名 : hex2string
*	函数功能 : 二进制转为字符串
*	处理过程 :
*	备    注 :
*	作    者 : 张东
*	时    间 : 2021年1月7日
*	返 回 值 : void
*	参数说明 : uint8 *pBuf, uint32 dwLen, char *pstr
*************************************************************/
char *hex2string(uint8 *pBuf, uint32 dwCodeLen, uint32 *pdwLen)
{
	char *pRes=NULL;
	uint32 dwI;
	size_t dwLen = 0;
	
	if((dwCodeLen == 0)||(NULL == pBuf))
		return NULL;
	//长度
	dwLen = (dwCodeLen*2+127)/128*128;
	if(dwLen < 1024)
		dwLen = 1024;
	else if(dwLen < 2048)
		dwLen = 2048;
	pRes = malloc(dwLen);
	if(NULL == pRes)
		return NULL;
	
	for (dwI = 0; dwI < dwCodeLen; dwI++)
	{
		sprintf(&pRes[dwI * 2], "%02X", pBuf[dwI]);
	}
	pRes[dwI * 2] = '\0';
	if(pdwLen)
		*pdwLen = dwI * 2;
	return pRes;
}

/*************************************************************
*	函 数 名 : InterceptString
*	函数功能 : 用于截取相同字段间数据
*	处理过程 :
*	备    注 :
*	作    者 : 张东
*	时    间 : 2021年1月7日
*	返 回 值 : BOOL
*	参数说明 : char *pSource,	原数据
				char *pKey,		关键字
				uint8 byStar,	起始序号
				uint8 byEnd,		结束序号
				char *pResult,	返回结果
				uint8 byMaxLen	返回结果长度
*************************************************************/
BOOL InterceptString(char *pSource, char *pKey, uint8 byStar,uint8 byEnd, char *pResult, uint8 byMaxLen)
{
	char *pStr = pSource;
	char *pStart = pSource;
	char *pEnd = NULL;
	uint8 byNo;
	
	if ((NULL == pSource) || (pKey == NULL) || (pResult == NULL))
		return FALSE;
	if(byStar>=byEnd)
		return FALSE;
	for (byNo = 0; byNo < byStar; byNo++)
	{
		if (pStr == NULL)
			break;
		pStr = strstr(pStr, pKey);
		pStr += strlen(pKey);
	}
	if(NULL == pStr)
		return FALSE;
	pStart = pStr;
	pStr = pSource;
	for (byNo = 0; byNo < byEnd; byNo++)
	{
		if (pStr == NULL)
			break;
		pStr = strstr(pStr + strlen(pKey), pKey);
	}
	pEnd = pStr;
	if (NULL == pEnd)
		snprintf(pResult, byMaxLen, "%s", pStart);
	else
		snprintf(pResult, min(pEnd - pStart + 1, byMaxLen), "%s", pStart);
	return TRUE;
}

uint16 GetTextPosition(char* szStr,char* szResult)
{//找到字符串的偏移
char *pStr=szStr;
char *pST;
	
	if((pStr == NULL) || (szResult == NULL))
		return 0xFFFF;
	pST = strstr(pStr,szResult);
	if(pST)
		return (pST - pStr);
	return 0xFFFF;
}

BOOL GetMiddleStr(char* szString, char* szStart, char* szEnd, char* szResult)
{//查找夹在指定字符串头尾的字符数据
uint16 wLen1,wLen2;
	
	wLen1 = GetTextPosition(szString,szStart);
	if(wLen1 != 0xFFFF)
	{
		wLen1 += strlen(szStart);
		wLen2 = GetTextPosition(&szString[wLen1], szEnd);
		if(wLen2 != 0xFFFF)
		{
			memcpy((HPARA)szResult, &szString[wLen1], (wLen2));
			szResult[wLen2] = 0;
			return TRUE;
		}
	}
	szResult[0] = 0;
	return FALSE;
}

int32 SearchValue(char* szString, char* szStart, char* szEnd)
{//查找夹在指定字符串头尾的字符数据并将之转换成16进制数据
char szTmp[50];
	
	if(!GetMiddleStr(szString, szStart, szEnd, szTmp))
		return -1;
	
	return a2i(szTmp,8);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : Oct2Str
//	函数功能 : 将oct串转为字符串,返回转化后的字符串长度
//	处理过程 : 
//	备    注 : 
//	作    者 : 吴阳
//	时    间 : 2024年3月12日
//	返 回 值 : uint32
//	参数说明 : uint8 *oct,
//				 uint32 dwOctLen,
//				 char *str,
//				 uint32 dwStrLen
///////////////////////////////////////////////////////////////
uint32 Oct2Str(uint8 *oct, uint32 dwOctLen, char *str, uint32 dwStrLen)
{
uint32 dwLen = (dwStrLen - 1) / 2;
uint32 i;

	CHECKPTR(oct, 0);
	CHECKPTR(str, 0);
	
	if((0 == dwOctLen) || (0 == dwStrLen))
		return 0;
	
	if(dwOctLen < dwLen)
		dwLen = dwOctLen;
	for(i = 0; i < dwLen; i++)
		sprintf(str + (i * 2), "%02x", oct[i]);
	str[i * 2] = 0x00;
	return (i * 2);
}


///////////////////////////////////////////////////////////////
//	函 数 名 : Str2Oct
//	函数功能 : 将字符串转为oct串,返回转化后的oct串长度
//	处理过程 :
//	备    注 :
//	作    者 : 吴阳
//	时    间 : 2022年10月27日
//	返 回 值 : uint32		生成oct串的实际长度
//	参数说明 : char *str,
//				 uint8 *oct,
//				 uint32 dwMaxLen		//oct串的最大长度
///////////////////////////////////////////////////////////////
uint32 Str2Oct(char *str, uint8 *oct, uint32 dwMaxLen)
{
uint32 i = 0, j = 0;
uint32 dwStrLen = strlen(str);
uint8 byValue = 0;

	CHECKPTR(oct, 0);
	CHECKPTR(str, 0);
	
	for(; (i < dwStrLen) && (j < dwMaxLen); i += 2)
	{
		uint8 byTmp;
		char c;
		byValue = 0;
		for(byTmp = 0; byTmp < 2; byTmp++)
		{
			c = str[i + byTmp];
			if ((c>='0') && (c<='9'))
			{//非数字停止
				byValue	*= 0x10;
				byValue	+= c -'0';
			}
			else if((c>='a') && (c<='f'))
			{
				byValue *= 0x10;
				byValue += (c - 'a') + 10;
			}
			else if((c>='A') && (c<='F'))
			{
				byValue *= 0x10;
				byValue += (c - 'A') + 10;
			}
			else
				return j;
		}
		oct[j++] = byValue;
	}
	return j;
}



//数组转字符串
BOOL arrayToStr(uint8 *buf, uint32 buflen, char *out,uint32 outlen)
{
    uint32 i;
    uint32 len;
	
	CHECKPTR(buf,FALSE);
	CHECKPTR(out,FALSE);
	memset(out,0,outlen);
	if((buflen*2) > outlen)//空间不足
		return FALSE;
	len  = min(outlen/2,buflen);
    for(i = 0; i < len; i++)
    {
        sprintf(&out[i*2], "%02X", buf[i]);
    }
    return TRUE;
}

//字符串转数组
BOOL StrToArray(char *str, uint8 *out,uint32 maxlen,uint32 *outlen)
{
	uint32 i = 0, ret = 0,len=0;
	uint8 tmp = 0,tmpEx;
	
	CHECKPTR(str,FALSE);
	CHECKPTR(out,FALSE);
	
    ret = min(strlen(str),maxlen*2);
    for (i = 0; i < ret; i++)
	{
        tmp *= 0x10;
		if ((*str <= 'F') && (*str >= 'A'))
			tmpEx = (*str - 'A' + 10);
		else if ((*str <= 'f') && (*str >= 'a'))
			tmpEx = (*str - 'a' + 10);
		else if ((*str <= '9') && (*str >= '0'))
			tmpEx = (*str - '0');
		else
			break;
		tmp += tmpEx;
		tmpEx = 0;
		str++;
		if (i % 2)
		{
			out[len++] = tmp;
			tmp = 0;
		}
	}
    if (outlen!= NULL)
        *outlen = len;
    return TRUE;
}

//是否全为BCD数据
BOOL bIsBcdBuf(uint8 *pBuf, uint16 len)
{
	uint16 i;
	for(i=0; i<len; i++)
	{
		if(pBuf[i] >= 0xA0)
			return FALSE;
		if((pBuf[i]&0x0F) > 0x09)
			return FALSE;
	}
	return TRUE;
}

BOOL bIsNullBuf(uint8 *pBuf,uint32 dwLen)
{
	uint32 dwIndex;
	BOOL bRc;

	bRc = TRUE;
	for (dwIndex=0;dwIndex<dwLen;dwIndex++)
	{
		if (pBuf[dwIndex])
		{
			bRc = FALSE;
			break;
		}
	}
	return bRc;
}

BOOL check_dataSame(uint8 *data,uint32 len,uint8 key)
{
	uint32 i;
	
	if(data == NULL)
		return FALSE;
	for (i=0;i<len;i++)
	{
		if(data[i]!=key)
			break;
	}
	return i==len;
}