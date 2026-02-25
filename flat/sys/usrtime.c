 ///////////////////////////////////////////////////////////////
//	文 件 名 :time.c
//	文件功能 :有关时间的定义与操作
//	作    者 : 蒋剑跃
//	创建时间 : 2015年7月15日
//	项目名称 ：用电信息软件组
//	操作系统 :
//	备    注 :
//	历史记录： :
///////////////////////////////////////////////////////////////
#include "os.h"
#include "usrtime.h"
#include <time.h>
#if (MOS_LINUX)
#include <stdio.h>
#include <sys/time.h>
#endif
#define HourSeconds        (60*60)		  /*时的总秒数*/
#define DaySeconds         (24*60*60)     /*日的总秒数*/
#define MaxMonth           (31*24*60*60)  /*大月份的总秒数*/
#define MinMonth           (30*24*60*60)  /*小月份的总秒数*/
#define Leap2Month         (29*24*60*60)  /*闰月时二月份的总秒数*/
#define NoneLeap2Month     (28*24*60*60)  /*不闰月时二月份的总秒数*/
#define LeapYearSecond     (366*24*60*60) /*闰年时每年的总秒数*/
#define NoneLeapYearSecond (365*24*60*60) /*不闰年时每年的总秒数*/

const uint32 MonthSeconds[12]={MaxMonth,NoneLeap2Month,MaxMonth,MinMonth,MaxMonth,MinMonth,MaxMonth,MaxMonth,MinMonth,MaxMonth,MinMonth,MaxMonth};
const uint8 MonthDays[12]={31,28,31,30,31,30,31,31,30,31,30,31};
static FB_H fSetTime=NULL;

#define STARYEAR			1970

void reSetfSetTime(FB_H ffun)
{//重新初始化对时函数
	fSetTime	= ffun;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : GetTime
//	函数功能 : 读系统时间
//	处理过程 :
//	备    注 :
//	作    者 : Administrator
//	时    间 : 2019年9月3日
//	返 回 值 : BOOL
//	参数说明 : TTime *pT
///////////////////////////////////////////////////////////////
BOOL GetTime(TTime *pT)
{
#if(MOS_MSVC)
	Win_GetTime(pT);
	return TRUE;
#else
time_t timep;
struct timespec tp;
struct tm *p;

	if(pT == NULL)
	{
		return FALSE;
	}
	clock_gettime(CLOCK_REALTIME, &tp);
	timep = (time_t)tp.tv_sec;
	pT->wMSec = (uint16)(tp.tv_nsec / 1000000);
	p	= localtime(&timep);
	if (p == NULL)
	{
		return FALSE;
	}
	pT->wYear	= (uint16)(p->tm_year+1900);
	if(pT->wYear < STARYEAR)
	{
		return FALSE;
	}
	pT->Mon		= (uint8)(p->tm_mon+1);
	pT->Day		= (uint8)(p->tm_mday);
	pT->Hour	= (uint8)(p->tm_hour);
	pT->Min		= (uint8)(p->tm_min);
	pT->Sec		= (uint8)(p->tm_sec);
	return TRUE;
#endif
}

uint32 GetMSecs(void)
{
uint32 dwMSecs=0;
struct timespec tp={0};

	clock_gettime(CLOCK_MONOTONIC, &tp);
	dwMSecs  = (uint32)(tp.tv_sec*1000+tp.tv_nsec/1000000);
	return dwMSecs;
}

uint32 GetRSecs(void)
{
	struct timespec tp={0};

	clock_gettime(CLOCK_MONOTONIC, &tp);
	return (uint32)tp.tv_sec;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : SetTime
//	函数功能 : 设置系统时间
//	处理过程 :
//	备    注 :
//	作    者 : jiangjy
//	时    间 : 2015年7月17日
//	返 回 值 : BOOL
//	参数说明 : TTime *pT
///////////////////////////////////////////////////////////////
BOOL SetTime(TTime *pT )
{
//struct tm ttime;
//struct timeval tv;
char szTime[120] = {0};
	
	if(TimeIsValid(pT)!=TRUE)
		return FALSE;
#if(MOS_MSVC)
//  Win_SetTime(pT);
#elif(MOS_LINUX)
	DF_sprintf(szTime,"date -s \"%04d-%02d-%02d %02d:%02d:%02d\"",pT->wYear,pT->Mon,pT->Day,pT->Hour,pT->Min,pT->Sec);
	Trace("%s",szTime);
	system(szTime);
#else
	ttime.tm_year= pT->wYear-1900;
	ttime.tm_mon	= pT->Mon-1;
	ttime.tm_mday= pT->Day;
	ttime.tm_hour= pT->Hour;
	ttime.tm_min = pT->Min;
	ttime.tm_sec = pT->Sec;
	ttime.tm_isdst = 0;
	ttime.tm_wday = 3;
	ttime.tm_yday = 1;
	
    tv.tv_sec  = mktime(&ttime);
    tv.tv_usec = 0;
    if (settimeofday(&tv, NULL) == -1)
	{
		return FALSE;
	}
#endif
	if(fSetTime)
		fSetTime(pT);
	return TRUE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : YearIsLeap
//	函数功能 : 闰年检查
//	处理过程 :
//	备    注 :
//	作    者 : crazy
//	时    间 : 2025年6月6日
//	返 回 值 : BOOL
//	参数说明 : uint16 year
///////////////////////////////////////////////////////////////
static BOOL YearIsLeap(uint16 year)
{
	if((((year%4) == 0)&&(year % 100 != 0))
		||(year % 400 == 0))
		return TRUE;
	return FALSE;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : TimeIsValid
//	函数功能 : 判断时间是否是合法时间
//	处理过程 :
//	备    注 :
//	作    者 : jiangjy
//	时    间 : 2015年7月17日
//	返 回 值 : BOOL
//	参数说明 : TTime *pTm
///////////////////////////////////////////////////////////////
BOOL TimeIsValid(TTime *pTm)
{
    if(pTm->Sec>59)
		return FALSE;
    if(pTm->Min>59)
		return FALSE;
    if(pTm->Hour>23)
		return FALSE;
    if((uint8)(pTm->Mon-1)>=12)
		return FALSE;
	if(pTm->wYear<STARYEAR)
		return FALSE;
	if(YearIsLeap(pTm->wYear))
	{
		if(pTm->Mon == 2)
		{
			if((uint8)(pTm->Day-1)>=29)
				return FALSE;
		}
		else if((uint8)(pTm->Day-1)>=MonthDays[pTm->Mon-1])
			return FALSE;
	}
	else if((uint8)(pTm->Day-1)>=MonthDays[pTm->Mon-1])
		return FALSE;
	return TRUE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : Time2Sec
//	函数功能 : 将时间转换为相对秒数
//	处理过程 :
//	备    注 :
//	作    者 : jiangjy
//	时    间 : 2015年7月17日
//	返 回 值 : uint32
//	参数说明 : TTime *pT，输入项，
///////////////////////////////////////////////////////////////
uint32 Time2Sec(TTime *pT)
{
uint32 dwSeconds=0;
uint16 wYear;
uint8 Mon;
uint32 dwTmp;

	if(!TimeIsValid(pT))
	{
		return 0;
	}
	for(wYear=STARYEAR;wYear<pT->wYear;wYear++)
	{
		if((wYear%4)==0)
			dwTmp=LeapYearSecond;
		else
			dwTmp=NoneLeapYearSecond;
		dwSeconds+=dwTmp;
	}
	for(Mon=0;Mon<pT->Mon-1;Mon++)
	{//闰年2月秒数在非闰年2月秒数基础上加1天
		if((Mon == 1)&&(YearIsLeap(pT->wYear)))
			dwTmp=MonthSeconds[Mon]+24*60*60;
		else
			dwTmp=MonthSeconds[Mon];
		dwSeconds+=dwTmp;
	}
	dwSeconds+=(pT->Day-1)*DaySeconds;
	dwSeconds+=pT->Hour*HourSeconds;
	dwSeconds+=pT->Min*60;
	dwSeconds+=pT->Sec;
	return dwSeconds;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : Sec2Time
//	函数功能 : 将相对秒数转换为系统时间格式
//	处理过程 :
//	备    注 :
//	作    者 : jiangjy
//	时    间 : 2015年7月17日
//	返 回 值 : void
//	参数说明 : uint32 dwSeconds,相对秒数
//				TTime *pT，输出项，系统时间地址
///////////////////////////////////////////////////////////////
void  Sec2Time(uint32 dwSeconds,TTime *pT)
{
uint16 wYear;
uint8 Mon;
uint32 dwTmp;

	for(wYear=STARYEAR;wYear<2100;wYear++)
	{
		if((wYear%4)==0)
			dwTmp=LeapYearSecond;
		else
			dwTmp=NoneLeapYearSecond;
		if(dwSeconds<dwTmp)
			break;
		dwSeconds-=dwTmp;
	}
	pT->wYear = wYear;
	for(Mon=0;Mon<12;Mon++)
	{
		if((Mon == 1)&&(YearIsLeap(wYear)))
			dwTmp=MonthSeconds[Mon]+24*60*60;
		else
			dwTmp=MonthSeconds[Mon];

		if(dwSeconds<dwTmp)
			break;
		dwSeconds-=dwTmp;
	}
	pT->Mon=Mon+1;
	pT->Day=(uint8)(dwSeconds/DaySeconds+1);
	dwSeconds%=DaySeconds;
	pT->Hour=(uint8)(dwSeconds/HourSeconds);
	dwSeconds%=HourSeconds;
	pT->Min=(uint8)(dwSeconds/60);
	pT->Sec=(uint8)(dwSeconds%60);
	pT->wMSec=0;
}

uint32 Time2Min(TTime *pT)
{
	return Time2Sec(pT)/60;
}

void  Min2Time(uint32 dwMins,TTime *pT)
{
	Sec2Time(dwMins*60,pT);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : GetWeek
//	函数功能 : 获取星期数
//	处理过程 :
//	备    注 :
//	作    者 : jiangjy
//	时    间 : 2015年7月17日
//	返 回 值 : uint8 0:周日，1-6，周一至周六
//	参数说明 : TTime *pT
///////////////////////////////////////////////////////////////
uint8 GetWeek(TTime *pT)
{
uint32 dwSecs=Time2Sec(pT);
uint8 byWeek;

	byWeek	= (uint8)((dwSecs/DaySeconds + 4)%7);
	//.if(byWeek == 0)
	//.	return 7;
	return byWeek;
}

long TimeComp(TTime *pT1,TTime *pT2)
{
uint32 dwTime1 = Time2Sec(pT1);
uint32 dwTime2 = Time2Sec(pT2);
uint32 dwRc;
	if(dwTime1 > dwTime2)
	{
		dwRc	= dwTime1 - dwTime2;
		if(dwRc > 0x7FFFFFFF)
			dwRc = 0x7FFFFFFF;
	}
	else
	{
		dwRc	= dwTime2 - dwTime1;
		if(dwRc > 0x7FFFFFFF)
			dwRc = 0x7FFFFFFF;
		dwRc	= 0-dwRc;
	}
	return (long)dwRc;
}

uint32 GetMonMins(TTime *pTime)
{
uint32 dwMins=MonthSeconds[pTime->Mon-1]/60;

	if(((pTime->wYear%4)==0)
		&&(pTime->Mon == 2))
		dwMins	+= 1440;
	return dwMins;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : TimeMonCalc
//	函数功能 : 对时间进行月运算
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年11月17日
//	返 回 值 : void
//	参数说明 : calcNum - 大于零往未来时间运算，小于零往过去时间运算
///////////////////////////////////////////////////////////////
void TimeMonCalc(TTime *pInTime,int calcNum, TTime *pOutTime)
{
	uint32 i,Num=0;

	memcpy(pOutTime,pInTime,sizeof(TTime));

	Num = (calcNum > 0) ? calcNum : 0-calcNum;
	for(i=0;i<Num;i++)
	{
		if(calcNum > 0)
		{
			pOutTime->Mon++;
			if(pOutTime->Mon > 12)
			{
				pOutTime->Mon = 1;
				pOutTime->wYear++;
			}
		}
		else
		{
			pOutTime->Mon--;
			if(pOutTime->Mon==0)
			{
				pOutTime->Mon = 12;
				pOutTime->wYear--;
			}
		}
	}
}

void MSec2Time(uint64 MSeconds, TTime *pT)
{
	uint32 Seconds = (uint32)(MSeconds/1000);

	Sec2Time(Seconds,pT);
	pT->wMSec = (uint16)(MSeconds % 1000);
}

uint64 Time2MSec(TTime *pT)
{
	uint64 MSeconds = (uint64)Time2Sec(pT);

	return MSeconds*1000+pT->wMSec;
}

uint32 GetSec(void)
{
	TTime tTime;

	GetTime(&tTime);
	return Time2Sec(&tTime);
}

uint32 GetMin(void)
{
	return (uint32)(GetSec()/60);
}

BOOL str2time(char* time_buff,TTime *pTime)
{
	int nRc;

	if ((NULL == time_buff) || (NULL == pTime))
		return FALSE;
	nRc = sscanf(time_buff, "%hd-%hhd-%hhdT%hhd:%hhd:%hhd.%hd", &pTime->wYear, &pTime->Mon, &pTime->Day, &pTime->Hour, &pTime->Min, &pTime->Sec, &pTime->wMSec);
	if(nRc == 0)
		nRc = sscanf(time_buff, "%hd-%hhd-%hhdT%hhd:%hhd:%hhd", &pTime->wYear, &pTime->Mon, &pTime->Day, &pTime->Hour, &pTime->Min, &pTime->Sec);
	if(nRc == 0)
		nRc = sscanf(time_buff, "%hd-%hhd-%hhdT%hhd:%hhd:%hhd+0800", &pTime->wYear, &pTime->Mon, &pTime->Day, &pTime->Hour, &pTime->Min, &pTime->Sec);
	return nRc!=0;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : GetMonCycle
//	函数功能 : 获取月周期时间
//	处理过程 :
//	备    注 :
//	作    者 : 张顺
//	时    间 : 2021年10月21日
//	返 回 值 : uint32
//	参数说明 : TTime *pTime
///////////////////////////////////////////////////////////////
uint32 GetMonCycle(TTime *pTime)
{
	uint32 dwTime;
	TTime Time;
	uint32 dwTmp;
	uint8 leap=28;

	dwTime = Time2Min(pTime);
	memcpy(&Time,pTime,sizeof(TTime));
	Time.Mon += 1;

	if (Time.Mon > 12)
	{
		Time.wYear ++;
		Time.Mon = 1;
	}
	
	if(YearIsLeap(pTime->wYear))
		leap = 29;
	if((Time.Mon == 2)&&(pTime->Day >= leap))
		Time.Day = leap;
	else if((Time.Mon == 3)&&(pTime->Day >= leap))
		Time.Day = 31;
	if ((Time.Mon==4) || (Time.Mon==6) || (Time.Mon==9)|| (Time.Mon==11))
	{
		if (pTime->Day >= 30)
			Time.Day = 30;
	}
	dwTmp = Time2Min(&Time);
	dwTmp -= dwTime;
	return dwTmp;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : GetMonRunTime
//	函数功能 : 获取本月已运行时间
//	处理过程 :
//	备    注 :
//	作    者 : 张顺
//	时    间 : 2025年01月10日
//	返 回 值 : uint32
//	参数说明 : TTime *pTime
///////////////////////////////////////////////////////////////
uint32 GetMonRunTime(TTime *pTime)
{
	TTime tTime;

	memset(&tTime,0,sizeof(TTime));
	tTime.wYear = pTime->wYear;
	tTime.Mon = pTime->Mon;
	tTime.Day = 1;
	return (uint32)(Time2Min(pTime)-Time2Min(&tTime));
}
///////////////////////////////////////////////////////////////
//	函 数 名 : GetDiffTime
//	函数功能 : 获取时间差
//	处理过程 :
//	备    注 :
//	作    者 : 
//	时    间 : 2026年01月29日
//	返 回 值 : uint32
//	参数说明 : uint32 Sec
///////////////////////////////////////////////////////////////
int32 GetDiffTime(uint32 secs)
{
	uint32 nowTime=GetSec();
	int32 diffTime;
	
	//相对终端当前时间 过去为+，未来为-
	if(nowTime > secs)
		diffTime = (int32)(nowTime - secs);
	else
		diffTime = -((int32)(secs - nowTime));

	return diffTime;
}