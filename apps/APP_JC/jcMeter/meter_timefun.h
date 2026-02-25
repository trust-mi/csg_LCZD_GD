/*
	meter_timefun.h
*/

#ifndef meter_timefun_h
#define meter_timefun_h

#include "usrtime.h"
#include "oopType.h"

#define MY_METER_POWER_ON_DELAY_SEC								(30)

//-----------------------------------------------
//				宏定义
//-----------------------------------------------
#define MAX_VALID_MONTH		12
#define MAX_VALID_DAY		31
#define MAX_VALID_HOUR		23
#define MAX_VALID_MINUTE	59


#define DATETIME_SECOND_FIRST			BIT15//秒在buf[0]
#define DATETIME_BCD					BIT14//读出数据是bcd
#define DATETIME_20YY					(BIT7+BIT6)
#define DATETIME_YY						BIT6
#define DATETIME_MM						BIT5
#define DATETIME_DD						BIT4
#define DATETIME_WW						BIT3
#define DATETIME_hh						BIT2
#define DATETIME_mm						BIT1
#define DATETIME_ss						BIT0

#define DATETIME_YYMMDD					(BIT6+BIT5+BIT4)
#define DATETIME_20YYMMDD				(BIT7+BIT6+BIT5+BIT4)
#define DATETIME_YYMMDDWW				(BIT6+BIT5+BIT4+BIT3)
#define DATETIME_20YYMMDDWW				(BIT7+BIT6+BIT5+BIT4+BIT3)
#define DATETIME_hhmmss					(BIT2+BIT1+BIT0)

#define DATETIME_MMDDhhmm				(BIT5+BIT4+BIT2+BIT1)
#define DATETIME_YYMMDDhhmm				(BIT6+BIT5+BIT4+BIT2+BIT1)
#define DATETIME_YYMMDDWWhhmm			(BIT6+BIT5+BIT4+BIT3+BIT2+BIT1)
#define DATETIME_YYMMDDWWhhmmss			(BIT6+BIT5+BIT4+BIT3+BIT2+BIT1+BIT0)
#define DATETIME_20YYMMDDhhmm			(BIT7+BIT6+BIT5+BIT4+BIT2+BIT1)
#define DATETIME_MMDDhhmmss				(BIT5+BIT4+BIT2+BIT1+BIT0)
#define DATETIME_YYMMDDhhmmss			(BIT6+BIT5+BIT4+BIT2+BIT1+BIT0)
#define DATETIME_20YYMMDDhhmmss			(BIT7+BIT6+BIT5+BIT4+BIT2+BIT1+BIT0)

extern uint32 g_RelativeMin;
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
uint16 api_GetRtcDateTime( uint16 Type, uint8 *pBuf );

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
uint32 api_CalcInTimeRelativeSec(OOP_DATETIME_S_T * t);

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
uint32 api_CalcInTimeRelativeMin(OOP_DATETIME_S_T * t);


/*	RTC任务上电初始化 */
void api_PowerUpRtc(void);
#endif

