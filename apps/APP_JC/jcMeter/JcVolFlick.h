//////////////////////////////////////////////////////////////////////////
//	文 件 名 :JcVolFlick.h
//	文件功能 :电压长时闪变计算
//	作    者 :张顺
//	创建时间 :2025年10月24日
//	项目名称 :Apps
//	操作系统 : 
//	备    注 :
//	历史记录 : 
//////////////////////////////////////////////////////////////////////////
#ifndef JcVolFlick_H
#define JcVolFlick_H

#define SHORT_WINDOW 10													//短时窗口10Min
#define LONG_WINDOW  12													//长时窗口120Min

typedef struct
{
	uint8 min_cnt;
	uint16 run_sec;
	float Flick_slip[LONG_WINDOW][PH_NUM];
}CircularBuffer;

void Task_LongFlick(void);

#endif