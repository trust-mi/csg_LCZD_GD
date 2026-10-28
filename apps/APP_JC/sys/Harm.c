
#include "app_jc.h"
#if(MOS_LINUX)
#include "tgmath.h"
#else
#include <math.h>
#endif
//谐波计算结果(含有率,2位小数)
RN2026_Harm_COM_Data com_harm;
//谐波计算状态机
uint8 Harm_step = Harm_step_Get_data_start;
uint8 data_ready=0;
//FFT状态机控制结构体
static tFFT_STEP_Ctrl Harm_step_ctrl;
//波形数据缓冲区
static int16 wave_xn[FFT_LEN][Channel_MAX];
//FFT中间计算缓冲区
//static COMPLEX harm_pro_buf[FFT_LEN];
//FFT阶次
static int32 fft_order;
/* 防零飘限值 */
static uint16 zero_u_val ;
static uint16 zero_i_val ;
/********************************************************************
 * 旋转因子(RN2026内存吃紧,将其算好存成const)
 *	uint8 i;
 *
 *	for (i = 0; i < FFT_LEN; i++)
 *	{//用欧拉公式计算旋转因子
 *		Wn[i].Re = cos(2 * PI / FFT_LEN * i);
 *		Wn[i].Im = -1 * sin(2 * PI / FFT_LEN * i);
 *	}
 *
**/
#if(FALSE)
static const COMPLEX Wn[FFT_LEN] = {
	{1.000000,	 -0.000000	},{0.995185,	-0.098017	},{0.980785,	-0.195090	},{0.956940,	-0.290285},
	{0.923880,	 -0.382683	},{0.881921,	-0.471397	},{0.831470,	-0.555570	},{0.773010,	-0.634393},
	{0.707107,	-0.707107	},{0.634393,	-0.773010	},{0.555570,	-0.831470	},{0.471397,	-0.881921},
	{0.382683,	-0.923880	},{0.290285,	-0.956940	},{0.195090,	-0.980785	},{0.098017,	-0.995185},
	{0.000000,	-1.000000	},{-0.098017,	-0.995185	},{-0.195090,	-0.980785	},{-0.290285,	-0.956940},
	{-0.382683,	-0.923880	},{-0.471397,	-0.881921	},{-0.555570,	-0.831470	},{-0.634393,	-0.773010},
	{-0.707107,	-0.707107	},{-0.773010,	-0.634393	},{-0.831470,	-0.555570	},{-0.881921,	-0.471397},
	{-0.923880,	-0.382683	},{-0.956940,	-0.290285	},{-0.980785,	-0.195090	},{-0.995185,	-0.098017},
	{-1.000000,	-0.000000	},{-0.995185,	0.098017	},{-0.980785,	0.195090	},{-0.956940,	 0.290285},
	{-0.923880, 0.382683	},{-0.881921,	0.471397	},{-0.831470,	0.555570	},{-0.773010,	0.634393},
	{-0.707107, 0.707107	},{-0.634393,	0.773010	},{-0.555570,	0.831470	},{-0.471397,	0.881921},
	{-0.382683, 0.923880	},{-0.290285,	0.956940	},{-0.195090,	0.980785	},{-0.098017,	0.995185},
	{-0.000000, 1.000000	},{0.098017,	0.995185	},{0.195090,	0.980785	},{0.290285,	0.956940},
	{0.382683,   0.923880	},{0.471397,	0.881921	},{0.555570,	0.831470	},{0.634393,	0.773010},
	{0.707107,  0.707107	},{0.773010,	0.634393	},{0.831470,	0.555570	},{0.881921,	0.471397},
	{0.923880,  0.382684	},{0.956940,	0.290285	},{0.980785,	0.195090	},{0.995185,	0.098017},
	{-1.000000, -0.000000	},{-0.998795,	0.049068	},{-0.995185,	0.098017	},{-0.989177,	0.146730},
	{-0.980785, 0.195090	},{-0.970031,	0.242980	},{-0.956940,	0.290285	},{-0.941544,	0.336890},
	{-0.923880, 0.382683	},{-0.903989,	0.427555	},{-0.881921,	0.471397	},{-0.857729,	0.514103},
	{-0.831470, 0.555570	},{-0.803208,	0.595699	},{-0.773010,	0.634393	},{-0.740951,	0.671559},
	{-0.707107, 0.707107	},{-0.671559,	0.740951	},{-0.634393,	0.773010	},{-0.595699,	0.803208},
	{-0.555570, 0.831470	},{-0.514103,	0.857729	},{-0.471397,	0.881921	},{-0.427555,	0.903989},
	{-0.382683, 0.923880	},{-0.336890,	0.941544	},{-0.290285,	0.956940	},{-0.242980,	0.970031},
	{-0.195090, 0.980785	},{-0.146730,	0.989177	},{-0.098017,	0.995185	},{-0.049068,	0.998795},
	{-0.000000, 1.000000	},{0.049068,	0.998795	},{0.098017,	0.995185	},{0.146730,	0.989177},
	{0.195090,	0.980785	},{0.242980,	0.970031	},{0.290285,	0.956940	},{0.336890,	0.941544},
	{0.382683,	0.923880	},{0.427555,	0.903989	},{0.471397,	0.881921	},{0.514103,	0.857729},
	{0.555570,	0.831470	},{0.595699,	0.803208	},{0.634393,	0.773010	},{0.671559,	0.740951},
	{0.707107,	0.707107	},{0.740951,	0.671559	},{0.773010,	0.634393	},{0.803208,	0.595699},
	{0.831470,	0.555570	},{0.857729,	0.514103	},{0.881921,	0.471397	},{0.903989,	0.427555},
	{0.923880,	0.382683	},{0.941544,	0.336890	},{0.956940,	0.290285	},{0.970031,	0.242980},
	{0.980785,	0.195090	},{0.989177,	0.146730	},{0.995185,	0.098017	},{0.998795,	0.049068},
};
#endif
/*
	弧度转角度
*/
float32 _rad_conv_ang(float32 rad)
{
	while(rad < 0)
	{
		rad += PI_2_0;
	}
	return (rad / PI_2_0 * 360);
}

/*
	角度转弧度
*/
float32 _ang_conv_rad(float32 ang)
{
	while(ang < 0)
	{
		ang += 360;
	}
	return (ang / 180 * PI);
}

/*
	初始化谐波计算App
*/
void Init_Harm(void)
{
	Harm_step = Harm_step_Get_data_start;
	fft_order = (int32)(log(FFT_LEN) / log(2));
	memset(&Harm_step_ctrl, 0x00, sizeof(Harm_step_ctrl));

	zero_u_val = 300;//(uint16)(ZERO_U * chipflashpara.AcsPara.div_scalexu / k1);
	zero_i_val = 300;//(uint16)(ZERO_I * chipflashpara.AcsPara.div_scalexi / k1);
}

void Sampling_get_data(uint32 data[][Channel_MAX+1])
{
	TMeterPara *pPara=pGetPara();
	uint8 i,j;

	for(i=0;i<FFT_LEN;i++)
	{
		for (j = 0; j < (Channel_MAX+1); j++)
		{
			if(j ==Channel_In)     //零线数据舍去
			{

			}
			else
			{
				if( ( (j==Channel_UB) || (j==Channel_IB) ) && (pPara->stdVolt == 1000) )
				{
					wave_xn[i][j]=0;
				}
				else
				{
					wave_xn[i][j]=(int16)(data[i][j]&0xffff);
				}
			}

		}
	}
	Harm_step = Harm_step_Copy;
}

/*
	将波形数据转换为 复数形式
*/
#if 0
static void Copy_Samp_buf(uint8 ch)
{
	int32 i;

	for(i=0;i<FFT_LEN;i++)
	{
		harm_pro_buf[i].Im = 0.0f;
		harm_pro_buf[i].Re = wave_xn[i][ch];
	}
}

/*
	FFT按频率抽选-时域波形倒位序
*/
static void FFT_Pos_Reverse(COMPLEX *xn, int32 fftNum, int32 order_max)
{
	int32 i, j, k, l;
	float32 tmp_f;

	//倒位序,按频率抽选的FFTr2
	for (i = 0; i < fftNum; i++)
	{
		k = i;
		j = 0;
		l = order_max;
		while ((l--) > 0)    //利用按位与以及循环实现码位颠倒
		{
			j = j << 1;
			j |= (k & 1);
			k = k >> 1;
		}
		if (j > i)    //将x(n)的码位互换
		{
			tmp_f = xn[i].Re;
			xn[i].Re = xn[j].Re;
			xn[j].Re = tmp_f;
		}
	}
}

/*
	FFT基本蝶形运算
*/
static void FFT_Base_Butterfly(COMPLEX *xn, const COMPLEX *wn, int32 fftNum, int32 group, int32 top)
{
	int32 i;
	COMPLEX tmp_clx, product;

	for(i=0;i<top;i++)
	{
		cmul_fr32(xn[group + i + top], wn[fftNum*i / 2 / top], product);
		cadd_fr32(xn[group + i], product, tmp_clx);
		csub_fr32(xn[group + i], product, xn[group + i + top]);
		xn[group + i] = tmp_clx;
	}
}
/*
	FFT分级蝶形运算
*/
static eProcessResult FFT_OneLevel_Butterfly(COMPLEX *xn, const COMPLEX *wn, int32 fftNum, int32 order)
{
	/*一组蝶形运算 group,每个group的蝶形因子乘数不同*/
	FFT_Base_Butterfly(xn, wn, fftNum, Harm_step_ctrl.group, 1 << order);

	Harm_step_ctrl.group += 1 << (order + 1);
	if(Harm_step_ctrl.group >= fftNum)
	{
		Harm_step_ctrl.group = 0;
		return Process_OK;
	}
	return Process_Not_Complete;
}

//基2-蝶形算法的FFT(按频率抽选算法)--非阻塞_分散CPU负载型
static eProcessResult FFT_r2(COMPLEX *xn, const COMPLEX *wn, int32 fftNum, int32 order_max)
{
	if(FFT_OneLevel_Butterfly(xn, wn, fftNum, Harm_step_ctrl.order) == Process_OK)
	{
		if(++Harm_step_ctrl.order >= order_max)
		{
			Harm_step_ctrl.order = 0;
			return Process_OK;
		}
	}
	return Process_Not_Complete;
}

/*
	FFT 幅值转换
*/
static void FFT_F_Conv(COMPLEX *fx, float32 *val, int32 fftNum, int32 anysis_ci, int32 cyc_num)
{
	int32 pos ;
	float32 tmp;

	/*谐波位置*/
	pos = cyc_num * anysis_ci + cyc_num;//跳过直流分量
	/* 计算幅值 */
	tmp = CPLX_SQUART(fx[pos]);
	/* 调整为有效值 */
	val[anysis_ci] = sqrt(2 * tmp) / fftNum;
}
#endif

/*计算相角--弧度*/
float32 _calc_angle_of_complex(COMPLEX cplx)
{
	float32 tmp;

	/* 在轴上 */
	if ((cplx.Re < 0.00001f) && (-0.00001f < cplx.Re))
	{
		return (cplx.Im > 0.0f) ? (PI_0_5) : (PI_1_5);  /* 正负半轴 */
	}
	else if ((cplx.Im < 0.00001f) && (-0.00001f < cplx.Im))/* x轴 */
	{
		return (cplx.Re > 0.0f) ? (0.0f) : (PI_1_0);    /* 正负半轴 */
	}
	/*不在轴上*/
	tmp = cplx.Im/cplx.Re;
	tmp = (float32)atan(tmp);
	if (cplx.Re > 0.0f)/* 第一象限 第四象限 */
	{
		return (tmp < 0.0f) ? (tmp + PI_2_0) : (tmp);
	}
	else/* 第二三象限 */
	{
		return (tmp + PI_1_0);
	}
}

/*
	FFT 角度转换
*/
#if 0
static void FFT_A_Conv(COMPLEX *fx, float32 *ang, int32 fftNum, int32 anysis_ci, int32 cyc_num)
{
	int32 pos ;

	/*谐波位置*/
	pos = cyc_num * anysis_ci + cyc_num;//跳过直流分量
	/* 计算相角 */
	ang[anysis_ci] = _calc_angle_of_complex(fx[pos]);
}

/*
	更新谐波幅值结果
*/
static void Update_Harm_F_Result(uint8 ch, float32 *val)
{
	uint8 i;
	uint16 *toRAM_F;
	uint16 limit;

	if((ch >= Channel_MAX) || (val == NULL))
	{
		/*ASSERT(1, 1);*/return ;
	}

	if(ch < Channel_UA)
	{
		toRAM_F = com_harm.harmI[ch];
		limit = zero_i_val;
	}
	else
	{
		toRAM_F = com_harm.harmU[ch-Channel_UA];
		limit = zero_u_val;
	}

	if(val[0] < limit)
	{	//基波过小 不予处理
		for(i=1;i<HAMONIC_ANYSIS_NUM;i++)
		{
			toRAM_F[i] = 	0;
		}
		toRAM_F[0] = 1.0f * Harm_F_Point;		//基波永远为100%
	}
	else
	{
		for(i=1;i<HAMONIC_ANYSIS_NUM;i++)
		{
			toRAM_F[i] = 	(uint16)(val[i] / val[0] * Harm_F_Point);
		}
		toRAM_F[0] = 1.0f * Harm_F_Point;		//基波永远为100%
	}
}

/*
	更新 谐波电压电流畸变率
*/
static void Update_THD_UI(uint8 ch)
{
	float32 tmpf_32;
	uint8 i;
	uint16 *dbase;
	uint16 *out;

	if(ch < Channel_UA)
	{
		dbase = &com_harm.harmI[ch][0];
		out = &com_harm.THD_I[ch];
	}
	else
	{
		dbase = &com_harm.harmU[ch-Channel_UA][0];
		out = &com_harm.THD_U[ch-Channel_UA];
	}

	tmpf_32 = 0;
	for(i=1;i<HAMONIC_ANYSIS_NUM;i++)
	{
		tmpf_32 += SQUARE(dbase[i]);
	}

	tmpf_32 = sqrt(tmpf_32);

	*out = (uint16)tmpf_32;
}

/*
	更新基波/谐波相位结果
*/
static void Update_Harm_A_Result(uint8 ch, float32 UA_ang_ref, float32 *harm_ang)
{
	uint8 i;

	if((ch >= Channel_MAX) || (harm_ang == NULL))
	{
		/*ASSERT(1, 1);*/return;
	}

	for(i=0;i<1;i++)
	{	/* 基波相角:正数 2位小数 0~36000 : 0°~360° */
		if(ch < Channel_UA)
		{	/* 电流 */
			com_harm.Ang_I[ch][i] = (uint16)(_rad_conv_ang(harm_ang[i] - UA_ang_ref) * Ang_Point_HARMWAVE);
		}
		else
		{	/* 电压 */
			com_harm.Ang_U[ch-Channel_UA][i] = (uint16)(_rad_conv_ang(harm_ang[i] - UA_ang_ref) * Ang_Point_HARMWAVE);
		}
	}
}
#endif




