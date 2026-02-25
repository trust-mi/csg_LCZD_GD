///////////////////////////////////////////////////////////////
//	文 件 名 :JcVolFlick.c
//	文件功能 :电压长时闪变计算
//	作    者 :张顺
//	创建时间 :2025年10月24日
//	项目名称 :Apps
//	操作系统 : 
//	备    注 :
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include <math.h>
#include "app_jc.h"

static CircularBuffer pstBuffer;
static uint32 last_FlickMin = 0;

// 长时闪变Plt计算（2小时窗口）
float calculatePlt(uint8 ph)
{
uint8 i;
float sum;
	
	sum = 0;
    for(i=0; i<LONG_WINDOW; i++)
    {
        sum += pstBuffer.Flick_slip[i][ph] * pstBuffer.Flick_slip[i][ph] * pstBuffer.Flick_slip[i][ph];
    }
#if(MOS_LINUX)
    return cbrtf(sum/12.0); // 立方平均
#else
	return 10000.0;
#endif
}

static void Flick_Long_Count(void)
{
uint8 i;
uint32 Flicker[PH_NUM];
uint32 Flick_Plt[PH_NUM];
float fVal;

	if(pstBuffer.run_sec < LONG_WINDOW)
	{
		pstBuffer.run_sec ++;
	}
	Get_Data_From_JC_Dbase(JC_DBASE_FILCKER_SHORT, (void *)Flicker, NULL);
    for(i=0;i<PH_NUM;i++)
    {   
	    pstBuffer.Flick_slip[pstBuffer.min_cnt][i] = (float)(Flicker[i]/DOT4);
        if(pstBuffer.run_sec >= LONG_WINDOW)
        {
           fVal = calculatePlt(i);
		   Flick_Plt[i] = (uint32)(fVal*DOT4);//结算
	    }
    }
    if(pstBuffer.run_sec >= LONG_WINDOW)
    {
        Set_Data_To_JC_Dbase(JC_DBASE_FILCKER_LONG, (void *)Flick_Plt, sizeof(Flick_Plt));
	}

	if(++pstBuffer.min_cnt >= LONG_WINDOW)
	{
		pstBuffer.min_cnt = 0;
	}
}
/*
	长时间闪变计算
*/
void Task_LongFlick(void)
{
    if((uint32)(g_RelativeMin - last_FlickMin) >= SHORT_WINDOW)
	{
		last_FlickMin = g_RelativeMin;
        Flick_Long_Count();
	}
}




