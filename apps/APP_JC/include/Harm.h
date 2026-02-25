#ifndef __HARM_H
#define __HARM_H
#include "def_MyMeter.h"
enum{
	Harm_step_Null		=	0,
	Harm_step_Get_data_start,
	Harm_step_Get_data_end,
	Harm_step_Start,
	Harm_step_Copy,
	Harm_step_Pos_Reverse,
	Harm_step_FFT,
	Harm_step_RI_to_F,
	Harm_step_F_correct,
	Harm_step_RI_to_A,
	Harm_step_Update_RAM_F,
	Harm_step_Update_THD,
	Harm_step_Update_RAM_A,
};

enum{
	Harm_step_data_1	=	0,
	Harm_step_data_2,
	Harm_step_data_3,
	Harm_step_data_4,
	Harm_step_data_5,
	Harm_step_data_6,
	Harm_step_data_7,
	Harm_step_data_8,
};

enum{
	Channel_UA			=	0,
	Channel_UB			=	1,
	Channel_UC			=	2,
	Channel_IA			=	3,
	Channel_IB			=	4,
	Channel_IC			=	5,
	Channel_In          =   6,
	Channel_MAX			=	6,
};

// 平方
#define SQUARE(a)		((a)*(a))
#define PI				3.14159265358979f
#define Ang_Point_HARMWAVE	(100)				//相角x位小数(°)
//.#define  PH_NUM          (3)

/* 基波 */
#define BASE_WAVE_INDEX					(0)
//每次从7032读几个点
#define  DATA_NUM						(8)
//每个周波采样多少点?
#define FFT_ONE_CYC						(64)
//启动一次FFT累计多少个周波?
#define FFT_CYC_NUM						(1)
//启动一次FFT累计多少个采样点?
#define FFT_LEN							(FFT_CYC_NUM*FFT_ONE_CYC)
//谐波最大分析次数
//.#define HAMONIC_ANYSIS_NUM				(21)
//#define U_Point					(DOT2)				//电压x位小数(V)
//#define I_Point					(DOT4)				//电流x位小数(A)

//瞬时量采样点 和 DMA波形采样点之间的比例关系,不需要很准.主要用来计算零漂限值
#define k1								(8192)
//防零漂限值(单位为)
#define ZERO_U							(3 * U_Point)		//3V
#define ZERO_I							(0.05f * I_Point)	//0.05A

#if (FFT_LEN < 256)
typedef struct{
	uint8 ch;				//当前FFT通道
	uint8 order;			//当前第N阶蝶形算法
	uint8 any_ci;			//当前FFT分析到第N次谐波
	uint8 group;			//当前处理FFT的第N组蝶形运算
}tFFT_STEP_Ctrl;
#else
	#error:"重新设计结构体,变更成WORD或DWORD"
#endif

typedef struct{
	/* 谐波电压含有率(1~41) */
	uint16	harmU[PH_NUM][HAMONIC_ANYSIS_NUM];
	/* 谐波电流含有率(1~41) */
	uint16	harmI[PH_NUM][HAMONIC_ANYSIS_NUM];

	/* 谐波电压畸变率 */
	uint16	THD_U[PH_NUM];
	/* 谐波电流畸变率 */
	uint16 	THD_I[PH_NUM];

	//FFT计算的基波角度(2位小数),用来算逆相序,不平衡,对称分量法等
	/* 谐波电压相角(仅基波) */
	uint16	Ang_U[PH_NUM][1];
	/* 谐波电流相角(仅基波) */
	uint16	Ang_I[PH_NUM][1];

	/* 谐波结构体刷新时间戳 */
	uint32 	refresh_tick;
}RN2026_Harm_COM_Data;

/*定义复数类型 x1=a+jb */
typedef struct{
	float32 Re;		//实数部分
	float32 Im;		//虚数部分
}COMPLEX;
//复数加减法
#define cadd_fr32(a,b,c)    c.Re=a.Re+b.Re;c.Im=a.Im+b.Im
#define csub_fr32(a,b,c)    c.Re=a.Re-b.Re;c.Im=a.Im-b.Im
//复数乘法
#define cmul_fr32(a,b,c)	c.Re=a.Re*b.Re-a.Im*b.Im;\
							c.Im=a.Re*b.Im+a.Im*b.Re
/*复数模的平方*/
#define CPLX_SQUART(c)		(SQUARE(c.Re)+SQUARE(c.Im))

typedef enum{
	Process_Not_Complete	=	0,
	Process_OK				=	1,
}eProcessResult;

/*enum
{
	e_type_VOL 		=	0,		//电压
	e_type_CUR,					//电流
	e_type_MAX,
};*/
//.#define ARRAY(x)			(sizeof(x) / sizeof(x[0]))
//百分号小数位
#define percent100				(100)
#define DOT0				1
#define DOT1				10
#define DOT2				100
#define DOT3				1000
#define DOT4				10000
#define DOT5				100000
#define DOT6				1000000
#define DOT7				10000000

#define PI_0_5 1.570796326794897f// 0.5pi
#define PI_1_0 3.141592653589793f// 1 pi
#define PI_1_5 4.712388980384690f// 1.5pi
#define PI_2_0 6.283185307179586f// 2 pi
#define PI2DOT4 62832            /*4位小数2pi*/
#define Harm_A_Point			(DOT4)				//谐波相位x位位数(TTU 和 MZH 均不需要此项)
#define Harm_F_Point			(DOT2*percent100)	//谐波幅值含有率x位位数(%)
#define Harm_THD_Point			(DOT2*percent100)	//谐波畸变率THD小数位数(%)

//函数定义
float32 _ang_conv_rad(float32 ang);
void Init_Harm(void);
#endif

