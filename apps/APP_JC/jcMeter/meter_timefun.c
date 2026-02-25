/*
	meter_timefun.c
	电表时间挂钩的相关内容
*/
#include "app_jc.h"
/* 系统全局变量 电表中当前时间与2000年1月1日0时0分之间的时间差，单位：分钟 (用函数api_CalcInTimeRelativeMin()计算值) */
uint32 g_RelativeMin;
//                            1   2   3   4   5   6   7   8   9   10  11  12
const uint8 NormalYearDay[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
//                      	1   2   3   4   5   6   7   8   9   10  11  12
const uint8 LeapYearDay[] = {31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

void api_PowerUpRtc(void)
{/*	RTC任务上电初始化 */
TTime ttim;
	
	GetTime(&ttim);
	g_RelativeMin = Time2Min(&ttim);
}

//-----------------------------------------------
//函数功能: 根据入口参数读取时间
//
//参数: 
//			Type[in]				需要获取的时间根式
//									bit15: 0：年月日星期时分秒 年在buf[0]且年是小端模式   1：秒分时星期日月年 年是小端模式
//									bit14: 0: Hex码  	1:BCD码
//									bit13-bit8:保留
//									bit7:年是否加2000  1：加2000
//									bit6-bit0:年月日星期时分秒  1:表示需要该位对应的数据
//			pBuf[out]				存放读出的数据
//                    
//返回值:  	返回读取的数据长度
//备注:     时间都是Hex码，年都是word类型
//#define DATETIME_SECOND_FIRST			BIT15//秒在buf[0]
//#define DATETIME_BCD					BIT14//读出数据是bcd
//#define DATETIME_20YY					(BIT7+BIT6)
//#define DATETIME_YY					BIT6
//#define DATETIME_MM					BIT5
//#define DATETIME_DD					BIT4
//#define DATETIME_WW					BIT3
//#define DATETIME_hh					BIT2
//#define DATETIME_mm					BIT1
//#define DATETIME_ss					BIT0
//
//#define DATETIME_YYMMDD				(BIT6+BIT5+BIT4)
//#define DATETIME_20YYMMDD				(BIT7+BIT6+BIT5+BIT4)
//#define DATETIME_YYMMDDWW				(BIT6+BIT5+BIT4+BIT3)
//#define DATETIME_20YYMMDDWW			(BIT7+BIT6+BIT5+BIT4+BIT3)
//#define DATETIME_hhmmss				(BIT2+BIT1+BIT0)
//
//#define DATETIME_MMDDhhmm				(BIT5+BIT4+BIT2+BIT1)
//#define DATETIME_YYMMDDhhmm			(BIT6+BIT5+BIT4+BIT2+BIT1)
//#define DATETIME_20YYMMDDhhmm			(BIT7+BIT6+BIT5+BIT4+BIT2+BIT1)
//#define DATETIME_MMDDhhmmss			(BIT5+BIT4+BIT2+BIT1+BIT0)
//#define DATETIME_YYMMDDhhmmss			(BIT6+BIT5+BIT4+BIT2+BIT1+BIT0)
//#define DATETIME_20YYMMDDhhmmss		(BIT7+BIT6+BIT5+BIT4+BIT2+BIT1+BIT0)
//-----------------------------------------------
uint16 api_GetRtcDateTime( uint16 Type, uint8 *pBuf )
{
uint8 i,Length;
uint16 wTmp;
TTime ttim;

	GetTime(&ttim);
	Length = 0;
	for( i=0; i<7; i++)
	{
		if( Type&(0x01<<i) )
		{
			switch( i )
			{
			case 0:	pBuf[Length++] = ttim.Sec;	break;
			case 1:	pBuf[Length++] = ttim.Min;	break;
			case 2:	pBuf[Length++] = ttim.Hour;	break;
			case 3:
				pBuf[Length++] = GetWeek(&ttim);
				break;
			case 4:	pBuf[Length++] = ttim.Day;	break;
			case 5:	pBuf[Length++] = ttim.Mon;	break;
			case 6:	pBuf[Length++] = ttim.wYear%100;	break;
			}
		}
	}	
	if( Type&0x4000 )//要求BCD码格式
	{
		for(i=0; i<Length; i++)
		{
			pBuf[i] = Bin2Bcd( pBuf[i] );
		}
	}
	
	if( (Type & 0xc0) == 0xc0 )//处理年是否加2000，这种情况要求年必须也选了
	{
		if( (Type&0x4000) == 0x0000 )//Hex码
		{
			Length -= 1;//到这长度不会为0的
			wTmp = ttim.wYear;
			memcpy( &pBuf[Length], &wTmp, sizeof(uint16) );
			Length += 2;
		}
		else//要求BCD码格式 uint16类型同意按小端模式处理
		{
			pBuf[Length] = 0x20;
			Length ++;
		}
	}
	
	if( (Type&0x8000) == 0x0000 )//如果要求 年月日星期时分秒 年在buf[0] 顺序
	{
		InvertBuf( Length, pBuf);
		if( (Type&0xc0) == 0xc0 )//处理年是否加2000，这种情况要求年必须也选了
		{
			InvertBuf( 2, pBuf);
		}
	}
	return Length;
}


//-----------------------------------------------
//函数功能: 计算相对时间的秒数
//
//参数: 
//			t[in]			绝对时间的时间格式，值必须是Hex码
//                    
//返回值:  	相对时间的秒数
//			0xffffffff  时间非法
//备注:     时间都是Hex码
//-----------------------------------------------
uint32 api_CalcInTimeRelativeSec(OOP_DATETIME_S_T * t)
{
TTime tTime={0};	

	tTime.wYear	= t->year;
	tTime.Mon	= t->month;
	tTime.Day	= t->day;
	tTime.Hour	= t->hour;
	tTime.Min	= t->minute;
	tTime.Sec	= t->second;

	return Time2Sec(&tTime);
}

//-----------------------------------------------
//函数功能: 计算相对时间的分钟数，以2000年1月1日0点0分为起点
//
//参数: 
//			t[in]			绝对时间的时间格式，值必须是Hex码
//                    
//返回值:  	相对时间值
//			0xffffffff  时间非法
//备注:     时间都是Hex码
//-----------------------------------------------
uint32 api_CalcInTimeRelativeMin(OOP_DATETIME_S_T *t)
{
uint32 TotalTime;
	
	TotalTime = api_CalcInTimeRelativeSec(t);
	if( TotalTime == ILLEGAL_VALUE_8F )
	{
		return ILLEGAL_VALUE_8F;
	}
	TotalTime /= 60;
	return(TotalTime);
}


