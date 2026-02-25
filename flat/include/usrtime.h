#ifndef _USRTIME_H_
#define _USRTIME_H_
#ifdef __cplusplus
 #if __cplusplus
	extern "C" {
 #endif
#endif
typedef struct _TTime{
    uint16	wYear;	/*年*/
    uint8    Mon;	/*月*/
    uint8    Day;    /*日*/
    uint8    Hour;   /*时*/
    uint8    Min;	/*分*/
    uint8    Sec;	/*秒*/
    uint16    wMSec;	/*毫秒*/
}TTime;

///////////////////////////////////////////////////////////////
//	函 数 名 : GetTime
//	函数功能 : 获取系统时间
//	处理过程 : 
//	备    注 : 
//	作    者 : jiangjy
//	时    间 : 2015年7月17日
//	返 回 值 : BOOL 成功则返回TRUE，否则返回FALSE
//	参数说明 : TTime *pT 输出项：系统时钟
///////////////////////////////////////////////////////////////
BOOL GetTime(TTime *pT);
uint32 GetMSecs(void);
uint32 GetRSecs(void);
void reSetfSetTime(FB_H ffun);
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
BOOL SetTime(TTime *pT );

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
BOOL TimeIsValid(TTime *pTm);

///////////////////////////////////////////////////////////////
//	函 数 名 : Time2Sec
//	函数功能 : 将时间转换为相对于2000/1/1的秒数
//	处理过程 : 
//	备    注 : 
//	作    者 : jiangjy
//	时    间 : 2015年7月17日
//	返 回 值 : uint32
//	参数说明 : TTime *pT，输入项，
///////////////////////////////////////////////////////////////
uint32 Time2Sec(TTime *pT);

///////////////////////////////////////////////////////////////
//	函 数 名 : Sec2Time
//	函数功能 : 将相对于2000/1/1的秒数转换为系统时间格式
//	处理过程 : 
//	备    注 : 
//	作    者 : jiangjy
//	时    间 : 2015年7月17日
//	返 回 值 : void
//	参数说明 : uint32 dwSeconds,相对2000/1/1的秒数
//				TTime *pT，输出项，系统时间地址
///////////////////////////////////////////////////////////////
void  Sec2Time(uint32 dwSeconds,TTime *pT);

//时间转换为相对于2000年的分钟数
uint32 Time2Min(TTime *pT);
//相对于2000年的分钟数转换为时间
void  Min2Time(uint32 dwMins,TTime *pT);

///////////////////////////////////////////////////////////////
//	函 数 名 : GetWeek
//	函数功能 : 获取星期数
//	处理过程 : 
//	备    注 : 
//	作    者 : jiangjy
//	时    间 : 2015年7月17日
//	返 回 值 : uint8 7:周日，1-6，周一至周六
//	参数说明 : TTime *pT
///////////////////////////////////////////////////////////////
uint8 GetWeek(TTime *pT);
long TimeComp(TTime *pT1,TTime *pT2);
uint32 GetMonMins(TTime *pTime);
uint32 GetMonRunTime(TTime *pTime);

int32 GetDiffTime(uint32 secs);
void MSec2Time(uint64 MSeconds, TTime *pT);
uint64 Time2MSec(TTime *pT);
uint32 GetSec(void);
uint32 GetMin(void);
BOOL str2time(char* time_buff,TTime *pTime);
void TimeMonCalc(TTime *pInTime,int calcNum, TTime *pOutTime);
#ifdef __cplusplus
 #if __cplusplus
	}
 #endif
#endif
#endif

