///////////////////////////////////////////////////////////////
//	文 件 名 :mcj698_ECU.c
//	文件功能 : 能源控制器双芯基于698的通信(管理芯:SCM701 计量芯:RN2026)
//	作    者 : 孙可
//	创建时间 : 2021年1月6日
//	项目名称 ：Apps
//	操作系统 :
//	备    注 :
//	历史记录： :
//	V1.0 2020-08-17
///////////////////////////////////////////////////////////////
#include "app_jc.h"
#include "alarm.h"
#include "spi_acs.h"
#include "gy.h"
#include "app_log.h"
#include "Smessage.h"
#if(MOS_LINUX)
#include <unistd.h>
#endif
#include <math.h>

TVars gVars;
TUsrCfg_6203 gUsrCfg;
TSpiPassThrough* gSpiPassThrough = NULL;

extern BOOL Flag_TimeTable;
extern uint8 CurrSegTable;
extern BOOL Flag_Measure,Flag_Measure2026;
extern uint16 sync_oadArray[19];
extern void _Save_Topo_Event(OOP_TOPO_INFO_T *para);
extern void fresh_terCfg(void);

#define TIMER_20MS				20
#define PORT_MCJ				((PORT_SERIAL<<16)+1)
#define GET_TIME_WAIT_INTERVAL	600	//发送get time后等待600ms,再处理spi回复

typedef struct _TSpiInitTime {
	uint8	nGetTimeIndex;
	uint8	nSeconds[2];			//数组中第一个值为系统时钟的秒数，第二值为时钟芯片的秒数
	uint8	nTimeDiffer[2];			//数组中第一个值为系统时钟的时间差，第二值为时钟芯片的时间差
}TSpiInitTime;

typedef struct _TMcj698_spi{
	uint8	byInit;					//1、代表初始化成功
	uint8	byStep;					//2、双芯通信步聚
	uint8	DotNo;
	uint8	byMaxRetryNum;
	uint8	byRetryCount;
	uint16	wFrameDelay;			//3、帧延时
	uint8   SpiMaxRetryNum;         //重招次数

	uint8	CurrSegTable;
	uint8	clrEnergyFlag;
	tJCTRCtrl jc_tr;
	uint32	dwOldTxTime;
	uint32	dwRxOKTime;
	uint32	msCount;				//4、毫秒计数
	uint32	dwRunCount;				//毫秒运行计数
	uint32	dwGetTimeCount;
	uint8	Flag[((JC_FLAG_MAX+7)>>3)];
	uint16  wFrameDelay_rated;
	uint8	byInitTimeFromMCU;		//从交采芯片初始化时间到linux
	uint8	TimeFromMCU;			//时间来自于底层MCU (目前专变和集中器)

	TSpiInitTime	spiInitTime;	//从时钟芯片初始化时间(目前专变和集中器)
	uint32	dwOldVer;
	uint8	byWaveInd;
	uint32	dwWaveCnt;
}TMcj698_spi;

/* 相位remap */
const uint8 ph_remap[PH_NUM+1] = {PH_T, PH_A, PH_B, PH_C};
static uint8 clrEnergyFlag=0;
//by lch
//谐波相关函数、变量
extern uint8 Harm_step;
extern void Sampling_get_data(uint32 data[][Channel_MAX+1]);
//谐波报文
const uint8 meg_harmwave[6][41]={
	{0x68 ,0xAA ,0xAA ,0xAA ,0xAA ,0xAA ,0xAA ,0x68 ,
		0x14 ,0x15 ,0x0E ,0x12 ,0x12 ,0x37 ,0x35 ,0x33 ,0x33 ,0x33 ,0x37 ,0x36 ,
		0x35 ,0x34 ,0x34 ,0x35 ,0x12 ,0x0E ,0xBB ,0xBB ,0xBB ,0xBB ,0x34 ,0xAB ,0x16
	},
	{0x68 ,0xAA ,0xAA ,0xAA ,0xAA ,0xAA ,0xAA ,0x68 ,0x14 ,
		0x1C ,0x0E ,0x12 ,0x12 ,0x37 ,0x35 ,0x33 ,0x33 ,0x33 ,0x37 ,0x36 ,0x35 ,
		0x34 ,0x34 ,0x39 ,0x12 ,0x0E ,0xBB ,0xBB ,0xBB ,0xBB ,0x78 ,0x33 ,0x37 ,
		0x33 ,0x33 ,0x33 ,0x33 ,0x33 ,0x63 ,0x16
	},
	{0x68 ,0xAA ,0xAA ,0xAA ,0xAA ,0xAA ,0xAA ,0x68 ,0x14 ,
		0x1C ,0x0E ,0x12 ,0x12 ,0x37 ,0x35 ,0x33 ,0x33 ,0x33 ,0x37 ,0x36 ,0x35 ,
		0x34 ,0x34 ,0x39 ,0x12 ,0x0E ,0xBB ,0xBB ,0xBB ,0xBB ,0x78 ,0x33 ,0x37 ,
		0x33 ,0x35 ,0x33 ,0x33 ,0x33 ,0x65 ,0x16
	},
	{0x68 ,0xAA ,0xAA ,0xAA ,0xAA ,0xAA ,0xAA ,0x68 ,0x11 ,
		0x0C ,0x0E ,0x12 ,0x12 ,0x37 ,0x34 ,0x39 ,0x12 ,0x0E ,0xB1 ,0x73 ,0x36 ,0x33 ,0x6C ,0x16
	},
	{0x68 ,0xAA ,0xAA ,0xAA ,0xAA ,0xAA ,0xAA ,0x68 ,0x11 ,
		0x0C ,0x0E ,0x12 ,0x12 ,0x37 ,0x34 ,0x39 ,0x12 ,0x0E ,0xB2 ,0x73 ,0x36 ,0x33 ,0x6D ,0x16
	},
	{0x68 ,0xaa ,0xaa ,0xaa ,0xaa ,0xaa ,0xaa ,0x68 ,0x14 ,0x1B ,0x0E ,0x12 ,0x12 ,
		0x37 ,0x35 ,0x33 ,0x33 ,0x33 ,0x37 ,0x36 ,0x35 ,0x34 ,0x34 ,0x39 ,0x12 ,
		0x0E ,0xBB ,0xBB ,0xBB ,0xBB ,0x74 ,0x33 ,0x36 ,0x33 ,0x33 ,0x33 ,0x33 ,0x2A ,0x16
	}
	};
const uint8 meg_harmwave_ctl[6]={0x94,0x94,0x94,0x91,0x91,0x94};
const uint8 meg_len[6]={33,40,40,24,24,39};

static uint8 step_meg_harm=0;
//记录读取到的谐波点数
static uint16 harm_read_count=0;
uint8 harm_new=TRUE;
//报文中获取谐波数据
static uint32 _recv_645_up_apdu_get_harmwave(uint8 *data,uint16 data_len)
{
	uint8 *p=data;
	uint16 harmwave;
	uint8 ll;
	uint8 lh;
	uint8 hl;
	uint8 hh;
	ll=p[data_len-5]-0x33;
	lh=p[data_len-4]-0x33;
	hl=p[data_len-3]-0x33;
	hh=0;
	harmwave=MDW(hh,hl,lh,ll);

	return harmwave;
}

//计算645校验
static uint8 Count_645_CS(uint8 *data,uint16 data_len)
{
	uint8 CS=0;
	uint32 i;

	for(i=0;i<data_len;i++)
	{
		CS+=*data;
		data++;
	}

	return CS;
}

static uint16 _make_645_down_apdu_get_harmwave(HPARA pDat)
{
	uint8 *p = (uint8 *)pDat;
	uint16 len=0;
	uint8 addr[3];
	uint8 CS;

	//len = strlen((int8 *)meg_harmwave[step_meg_harm]);
	len=meg_len[step_meg_harm];
	memcpy(p,meg_harmwave[step_meg_harm],len);

	if(step_meg_harm==5)
	{
		addr[0]=0x00+0x33;
		addr[1]=HIBYTE(harm_read_count)+0x33;
		addr[2]=LOBYTE(harm_read_count)+0x33;
		p[len-3]=addr[0];
		p[len-4]=addr[1];
		p[len-5]=addr[2];
		CS=Count_645_CS(p,(uint16)(len-2));
		p[len-2]=CS;
	}

	return len;
}

//判断是否为645报文
static BOOL SearchOneVaildFrame_jc645(uint8 *pDat, uint16 datalen, uint16 *apdu_offset, uint16 *apdu_len)
{
	uint8 *end = pDat + datalen;
	uint8 *p = pDat;
	uint16 left = (uint16)(end - p);
	uint32 index1;
	uint16 addrlen=6;
	uint8 *index2;
	uint8 ctl;
	uint16 data_length;
	uint8 CS;
	uint16 length;


	if(p == NULL)
	{
		return FALSE;
	}
	while(1)
	{
		//找0x68报文头
		index1 =  SearchHead1(p, left,0,0x68);
		p += index1;
		left = (uint16)(end - p);
		//判断剩余长度
		if(left<12)
			return FALSE;

		//判断第二个起始符0x68
		index2=p+1+addrlen;
		if(index2[0]!=0x68)
		{
			p+=1;
			left--;
			continue;
		}

		//判断控制字，数据域长度
		ctl=index2[1];
		data_length=index2[2];
		if(0x94==ctl)
		{
			if(data_length!=0){
				p+=1;
				left--;
				continue;
			}
		}
		else if(0x91==ctl)
		{
			if(data_length<=4){
				p+=1;
				left--;
				continue;
			}
		}
		else
		{
			p+=1;
			left--;
			continue;
		}

		//判断结束符0x16，长度
		length=1+addrlen+1+2+data_length+2;
		if(length>left)
			return FALSE;
		if(p[length-1]!=0x16)
		{
			p+=1;
			left--;
			continue;
		}

		//判断校验cs
		CS=p[length-2];
		if(CS!=Count_645_CS(p,(uint16)(length-2)))
		{
			p+=1;
			left--;
			continue;
		}

		*apdu_offset = (uint16)(index2 - pDat);
		*apdu_len = length-addrlen-1;

		return TRUE;
	}
}

void exception_handing(uint32 harm_data[][Channel_MAX+1])
{
	static uint8 harm_5_lose=0;

	if(step_meg_harm==4)
	{
		step_meg_harm	= 5;
	}
	else if(step_meg_harm==5)
	{
		harm_5_lose++;
		if(harm_5_lose>=3)
		//连续3次通信异常，重新同步缓存
		{
			harm_read_count=0;
			harm_5_lose=0;
			step_meg_harm=0;
		}
	}
	else//非抄读数据时丢包，重新同步缓存
	{
		harm_read_count=0;
		step_meg_harm=0;
	}
}
//end

static void recv_rn2026_Loop_status(uint8 *data)
{
uint8 *p = data;
uint8 i;
uint8 value;
uint8 Loop_status[PH_NUM];

	if(*p++ != dt_array)
		return ;
	if(*p++ != PH_NUM)
		return ;
	for(i=0;i<PH_NUM;i++)
	{
		if(*p++ != dt_enum)
			return ;
		p += gdw698Buf_unsigned(p, &value, TD12);
		Loop_status[i] = value;
	}
#if(MOS_MSVC)
	Trace("Loop:%u-%u-%u",Loop_status[0],Loop_status[1],Loop_status[2]);
#endif
	Set_Data_To_JC_Dbase(JC_DBASE_MMXU_LOOP_STATUS_BYTEx3, (void *)Loop_status, sizeof(Loop_status));
}

static void _recv_rn2026_vol_data(uint8 *data)
{
uint8 *p = data;
uint8 i;
uint16 wVal;
uint16 Vol[PH_NUM];

	if(*p++ != dt_array)
		return ;
	if(*p++ != PH_NUM)
		return ;
	for(i=0;i<PH_NUM;i++)
	{
		if(*p++ != dt_long_unsigned)
			return ;
		p += gdw698Buf_long_unsigned(p, &wVal, TD12);
		Vol[i] = wVal;
	}
	Set_Data_To_JC_Dbase(JC_DBASE_MMXU_VOL_WORDx3, (void *)Vol, sizeof(Vol));
}

static void _recv_rn2026_vol_seq_data(uint8 *data)
{
uint8 *p = data;
uint8 i;
uint16 wVal;
uint16 Vol[SEQUENCE_MAX];

	if(*p++ != dt_array)
		return ;
	if(*p++ != SEQUENCE_MAX)
		return ;
	for(i=0;i<SEQUENCE_MAX;i++)
	{
		if(*p++ != dt_long_unsigned)
			return ;
		p += gdw698Buf_long_unsigned(p, &wVal, TD12);
		Vol[i] = wVal;
	}
	Set_Data_To_JC_Dbase(JC_DBASE_MMXU_VOL_SEQ_WORDx3, (void *)Vol, sizeof(Vol));
}

static void _recv_rn2026_vol_line_data(uint8 *data)
{
uint8 *p = data;
uint8 i;
uint16 wVal;
uint16 Vol[LINE_NUM_3];

	if(*p++ != dt_array)
		return ;
	if(*p++ != LINE_NUM_3)
		return ;
	for(i=0;i<LINE_NUM_3;i++)
	{
		if(*p++ != dt_long_unsigned)
			return ;
		p += gdw698Buf_long_unsigned(p, &wVal, TD12);
		Vol[i] = wVal;
	}
	Set_Data_To_JC_Dbase(JC_DBASE_MMXU_VOL_LINE_WORDx3,(void *)Vol, sizeof(Vol));
}

static void _recv_rn2026_cur_data(uint8 *data)
{
uint8 *p = data;
uint8 i;
int32 lVal;
int32 Cur[PH_NUM];

	if(*p++ != dt_array)
		return ;
	if(*p++ != PH_NUM)
		return ;
	for(i=0;i<PH_NUM;i++)
	{
		if(*p++ != dt_double_long)
			return ;
		p += gdw698Buf_double_long(p, (int32 *)&lVal, TD12);
		Cur[i] = lVal;
	}
	Set_Data_To_JC_Dbase(JC_DBASE_MMXU_CUR_INTx3, (void *)Cur, sizeof(Cur));
}

static void _recv_rn2026_cur_seq_data(uint8 *data)
{
uint8 *p = data;
uint8 i;
int32 lVal;
int32 Cur[SEQUENCE_MAX];

	if(*p++ != dt_array)
		return ;
	if(*p++ != SEQUENCE_MAX)
		return ;
	for(i=0;i<SEQUENCE_MAX;i++)
	{
		if(*p++ != dt_double_long)
			return ;
		p += gdw698Buf_double_long(p, (int32 *)&lVal, TD12);
		Cur[i] = lVal;
	}
	Set_Data_To_JC_Dbase(JC_DBASE_MMXU_CUR_SEQ_INTx3, (void *)Cur, sizeof(Cur));
}

static void _recv_rn2026_cur_IN_data(uint8 *data)
{
uint8 *p = data;
int32 lVal;
int32 CurIn;

	if(*p++ != dt_double_long)
		return ;
	p += gdw698Buf_double_long(p, (int32 *)&lVal, TD12);
	CurIn = lVal;
	Set_Data_To_JC_Dbase(JC_DBASE_MMXU_CUR_I0_INTx1, (void *)&CurIn, sizeof(CurIn));
}

static void _recv_rn2026_cur_ZERO_data(uint8 *data)
{
uint8 *p = data;
int32 lVal;
int32 CurIn;

	if(*p++ != dt_double_long)
		return ;
	p += gdw698Buf_double_long(p, (int32 *)&lVal, TD12);
	CurIn = lVal;
	Set_Data_To_JC_Dbase(JC_DBASE_MMXU_CUR_ZERO_INTx1, (void *)&CurIn, sizeof(CurIn));
}

static void _recv_rn2026_AngU_data(uint8 *data)
{
uint8 *p = data;
uint8 i;
uint8 offset[PH_NUM];
uint16 wVal;
uint16 Ang_U[PH_NUM]={0};
TMcj698_spi* pApp = (TMcj698_spi*)os_GethApp();

	if(*p++ != dt_array)
		return ;
	if(*p++ != PH_NUM)
		return ;
	for(i=0;i<PH_NUM;i++)
		offset[i]	= i;
#if(JC_TYPE == 0x6025)
	{//6025上来的相角是AB BC AC
		memset(offset,0xFF,sizeof(offset));
		if(pGetPara()->stdVolt == 1000)
		{//三相三线取第1个和第3个
			offset[1]	= 2;
		}
		else
		{//3相4线第1个和第2个
			offset[0]	= 1;
			offset[1]	= 2;
		}
	}
#else
	if( pApp->dwOldVer)//通过版本来兼容以前的错误
	{//老版本相角显示有问题
		if(pGetPara()->stdVolt != 1000)
		{//
			offset[1] = 2;
			offset[2] = 1;
		}
	}
#endif
	for(i=0;i<PH_NUM;i++)
	{
		if(*p++ != dt_long_unsigned)
			return ;
		p += gdw698Buf_long_unsigned(p, &wVal, TD12);
		if(offset[i] < PH_NUM)
		{
			if((JC_TYPE == 0x2026)&&pApp->dwOldVer&&(i==2)&&(pGetPara()->stdVolt == 1000)&&wVal)
			{//ECU老版本 三相三线C相需要处理
				Ang_U[offset[i]] = abs(3600-wVal);
			}
			else
				Ang_U[offset[i]] = wVal;
		}
	}
	Set_Data_To_JC_Dbase(JC_DBASE_MMXU_ANG_U_WORDx3, (void *)Ang_U, sizeof(Ang_U));
}

static void _recv_rn2026_AngI_data(uint8 *data)
{
uint8 *p = data;
uint8 i;
uint16 wVal;
uint16 Ang_I[PH_NUM];

	if(*p++ != dt_array)
		return ;
	if(*p++ != PH_NUM)
		return ;
	for(i=0;i<PH_NUM;i++)
	{
		if(*p++ != dt_long_unsigned)
			return ;
		p += gdw698Buf_long_unsigned(p, &wVal, TD12);
		Ang_I[i] = wVal;
	}
	Set_Data_To_JC_Dbase(JC_DBASE_MMXU_ANG_I_WORDx3, (void *)Ang_I, sizeof(Ang_I));
}

static void _recv_rn2026_AngUI_data(uint8 *data)
{
uint8 *p = data;
uint8 i;
uint16 wVal;
uint16 Ang_UI[PH_NUM];

	if(*p++ != dt_array)
		return ;
	if(*p++ != PH_NUM)
		return ;
	for(i=0;i<PH_NUM;i++)
	{
		if(*p++ != dt_long_unsigned)
			return ;
		p += gdw698Buf_long_unsigned(p, &wVal, TD12);
		Ang_UI[i] = wVal;
	}

#if(JC_TYPE == 0x2026)
	{
		TMcj698_spi* pApp = (TMcj698_spi*)os_GethApp();
		if(pApp->dwOldVer)
		{//老的2026版本
			int32 Cur[PH_NUM];

			Get_Data_From_JC_Dbase(JC_DBASE_MMXU_CUR_INTx3, (void *)&Cur[0], NULL);
			for(i=0;i<PH_NUM;i++)
			{
				if(abs(Cur[i])<=pGetPara()->AcsPara.Istart_D3)
					Ang_UI[i] = 0;
				else if(Ang_UI[i])
					Ang_UI[i] = abs( Ang_UI[i] - 3600 );
			}
		}
	}
#endif
	Set_Data_To_JC_Dbase(JC_DBASE_MMXU_ANG_UI_WORDx3, (void *)Ang_UI, sizeof(Ang_UI));
}

/*
	通过有功、视在功率倒推出功率因数
*/
float Calc_PF_Val_By_PS(float P, float Q, float S)
{
	float P_abs;
    float PF;
    int PF_diff_D3;

	P_abs = (P < 0) ? (P * -1) : P;

	if(S < P_abs)
	{
		S = (float)sqrt(P * P + Q * Q);
	}
	/* 视在功率过小 */
	if(S < 0.1f)    //起动功率
	{
		return 1.0f;
	}
	else
	{
        PF = P / S;
        PF_diff_D3 = (int)(PF * 1000);
        if((PF_diff_D3 < 2) && (PF_diff_D3 > -2))
        {
            PF = 0;
        }
        return PF;
	}
}


static void _recv_rn2026_Cos_data(uint8 *data)
{
uint8 *p = data;
uint8 i;
int16 sVal;
int16 Cos[PH_NUM+1];
int32 P[PH_NUM+1];
int32 Q[PH_NUM+1];
int32 S[PH_NUM+1];

	if(*p++ != dt_array)
		return ;
	if(*p++ != (PH_NUM+1))
		return ;
	for(i=0;i<(PH_NUM+1);i++)
	{
		if(*p++ != dt_long)
			return ;
		p += gdw698Buf_long(p, &sVal, TD12);
		Cos[ph_remap[i]] = sVal;
        /*增加功率因数归零防护*/
		if(Cos[ph_remap[i]] == 0)
        {
            Get_Data_From_JC_Dbase(JC_DBASE_MMXU_P_INTx4, (void *)P, NULL);
            Get_Data_From_JC_Dbase(JC_DBASE_MMXU_Q_INTx4, (void *)Q, NULL);
            Get_Data_From_JC_Dbase(JC_DBASE_MMXU_S_INTx4, (void *)S, NULL);
            Cos[ph_remap[i]] = (SHORT)(Calc_PF_Val_By_PS((float)P[ph_remap[i]] / PQS_Point,
					(float)Q[ph_remap[i]] / PQS_Point,
					(float)S[ph_remap[i]] / PQS_Point) * PF_Point);
        }
	}
	Set_Data_To_JC_Dbase(JC_DBASE_MMXU_PF_SHORTx4, (void *)Cos, sizeof(Cos));
}

static void _recv_rn2026_P_data(uint8 *data)
{
uint8 *p = data;
uint8 i;
int32 lVal;
int32 P[PH_NUM+1];

	if(*p++ != dt_array)
		return ;
	if(*p++ != (PH_NUM+1))
		return;
	for(i=0;i<(PH_NUM+1);i++)
	{
		if(*p++ != dt_double_long)
			return ;
		p += gdw698Buf_double_long(p, (int32 *)&lVal, TD12);
		P[ph_remap[i]] = lVal;
	}
	Set_Data_To_JC_Dbase(JC_DBASE_MMXU_P_INTx4, (void *)P, sizeof(P));
}

static void _recv_rn2026_Q_data(uint8 *data)
{
	uint8 *p = data;
	uint8 i;
	int32 lVal;
	int32 Q[PH_NUM+1];

	if(*p++ != dt_array)
		return ;
	if(*p++ != (PH_NUM+1))
		return;
	for(i=0;i<(PH_NUM+1);i++)
	{
		if(*p++ != dt_double_long)
			return ;
		p += gdw698Buf_double_long(p, (int32 *)&lVal, TD12);
		Q[ph_remap[i]] = lVal;
	}
	Set_Data_To_JC_Dbase(JC_DBASE_MMXU_Q_INTx4, (void *)Q, sizeof(Q));
}

static void recv_rn2026_QBaseWave_Ratio_data(uint8 *data)
{
	uint8 *p = data;
	uint8 i;
	int32 lVal;
	int32 Base_Q[PH_NUM];

	if(*p++ != dt_array)
		return ;
	if(*p++ != (PH_NUM))
		return;
	for(i=0;i<(PH_NUM);i++)
	{
		if(*p++ != dt_double_long)
			return ;
		p += gdw698Buf_double_long(p, (int32 *)&lVal, TD12);
		Base_Q[i] = lVal;
	}
	Set_Data_To_JC_Dbase(JC_DBASE_HARM_Q_BASE_INTx3, (void *)Base_Q, sizeof(Base_Q));
}

static void _recv_rn2026_S_data(uint8 *data)
{
uint8 *p = data;
uint8 i;
int32 lVal;
int32	S[PH_NUM+1];

	if(*p++ != dt_array)
		return ;
	if(*p++ != (PH_NUM+1))
		return;
	for(i=0;i<(PH_NUM+1);i++)
	{
		if(*p++ != dt_double_long)
			return ;
		p += gdw698Buf_double_long(p, (int32 *)&lVal, TD12);
		S[ph_remap[i]] = lVal;
	}
	Set_Data_To_JC_Dbase(JC_DBASE_MMXU_S_INTx4, (void *)S, sizeof(S));
}

static void _recv_rn2026_Hz_data(uint8 *data)
{
uint8 *p = data;
uint16 wVal;
uint16 Freq;

	if(*p++ != dt_long_unsigned)
		return ;
	p += gdw698Buf_long_unsigned(p, &wVal, TD12);
	Freq = wVal;
	Set_Data_To_JC_Dbase(JC_DBASE_MMXU_FREQ_WORDx1, (void *)&Freq, sizeof(Freq));
}

static void _recv_rn2026_temperture_data(uint8 *data)
{
uint8 *p = data;
int16 sVal;
int16 temperture;

	if(*p++ != dt_long)
		return;
	p += gdw698Buf_long(p, &sVal, TD12);
	temperture = sVal;
	Set_Data_To_JC_Dbase(JC_DBASE_MMXU_TEMP_SHORTx1, (void *)&temperture, sizeof(temperture));
}

static void _recv_rn2026_Batv_data(uint8 *data)
{
uint8 *p = data;
uint16 batv;

	if(*p++ != dt_long_unsigned)
		return;
	p += gdw698Buf_long_unsigned(p, &batv, TD12);
	Set_Data_To_JC_Dbase(JC_DBASE_MMXU_BATV_SHORTx1, (void *)&batv, sizeof(batv));
}

static void _recv_rn2026_MeterWord_data(uint8 *data)
{
uint8 *p = data;
uint8 i;
uint32 num;
uint8 tmpl,tmph;
uint16 MeterWord[7];

	if(*p++ != dt_array)
		return;
	if(*p++ != 7)
		return;
	for(i=0;i<7;i++)
	{
		if(*p++ != dt_bit_string)
			return;
		p += gdw698Buf_Num(p, &num, TD12);
		if(num != 16)
			return ;
		gdw698buf_Bit8Str(p,&tmpl,TD12);
		p++;
		gdw698buf_Bit8Str(p,&tmph,TD12);
		p++;
		MeterWord[i] = MW(tmph, tmpl);
	}
	//状态字不采用2026
	Set_Data_To_JC_Dbase(JC_DBASE_MMXU_METERWORD_WORDx7, (void *)MeterWord, sizeof(MeterWord));
}

static void recv_rn2026_Unbalance_Zero(uint8 *data)
{
uint8 *p = data;
uint16 wVal;
uint16 U_unbalance;

	if(*p++ != dt_long_unsigned)
		return;
	p += gdw698Buf_long_unsigned(p, &wVal, TD12);
	U_unbalance = wVal;
#if(MOS_MSVC)
	Trace("Unbalance:%u",U_unbalance);
#endif
	Set_Data_To_JC_Dbase(JC_DBASE_MMXU_U_UNBALANCE_ZERO_WORDx1, (void *)&U_unbalance, sizeof(U_unbalance));
}

static void _recv_rn2026_U_unbalance_data(uint8 *data)
{
uint8 *p = data;
uint16 wVal;
uint16 U_unbalance;

	if(*p++ != dt_long_unsigned)
		return;
	p += gdw698Buf_long_unsigned(p, &wVal, TD12);
	U_unbalance = wVal;
	Set_Data_To_JC_Dbase(JC_DBASE_MMXU_U_UNBALANCE_WORDx1, (void *)&U_unbalance, sizeof(U_unbalance));
}

static void _recv_rn2026_U_Diff_data(uint8 *data)
{
uint8 i;
uint8 *p = data;
int16 sVal;
int16 Diff[PH_NUM];

	if(*p++ != dt_array)
		return;
	if(*p++ != PH_NUM)
		return;
	for(i=0;i<PH_NUM;i++)
	{
		if(*p++ != dt_long)
			return;
		p += gdw698Buf_long(p, &sVal, TD12);
		if (pGetPara()->AcsPara.Un)
			Diff[i] = (int16)(sVal*100/pGetPara()->AcsPara.Un);
	}
#if(MOS_MSVC)
	Trace("U_Diff:%d-%d-%d",Diff[0],Diff[1],Diff[2]);
#endif
	if (pGetPara()->AcsPara.Un)
		Set_Data_To_JC_Dbase(JC_DBASE_MMXU_U_DIFF_SHORTx3, (void *)Diff, sizeof(Diff));
}

static void _recv_rn2026_F_Diff_data(uint8 *data)
{
uint8 *p = data;
int16 sVal;
uint16 Diff;

	if(*p++ != dt_long)
		return;
	p += gdw698Buf_long(p, &sVal, TD12);
	if (pGetPara()->AcsPara.Freq)
		Diff = (uint16)(abs(sVal)*10000/pGetPara()->AcsPara.Freq);			//精度调整为xx.xx%
#if(MOS_MSVC)
	Trace("F_Diff:%d %d %u",Diff,sVal,pGetPara()->AcsPara.Freq);
#endif
	if (pGetPara()->AcsPara.Freq)
		Set_Data_To_JC_Dbase(JC_DBASE_MMXU_F_DIFF_WORDx1, (void *)&Diff, sizeof(Diff));
}

static void _recv_rn2026_P_Permin_data(uint8 *data)
{
uint8 *p = data;
uint8 i;
int32 lVal;
int32 P[PH_NUM+1];

	if(*p++ != dt_array)
		return ;
	if(*p++ != (PH_NUM+1))
		return;
	for(i=0;i<(PH_NUM+1);i++)
	{
		if(*p++ != dt_double_long)
			return ;
		p += gdw698Buf_double_long(p, (int32 *)&lVal, TD12);
		P[ph_remap[i]] = lVal;
	}
	Set_Data_To_JC_Dbase(JC_DBASE_MMXU_P_MIN_INTx4, (void *)P, sizeof(P));
}

static void _recv_rn2026_U_Aux_data(uint8 *data)
{
uint8 *p = data;
uint16 nVal;

	if(*p++ != dt_long_unsigned)
		return ;
	p += gdw698Buf_long_unsigned(p, (uint16 *)&nVal, TD12);
	Set_Data_To_JC_Dbase(JC_DBASE_MMXU_AUX_WORDx1, (void *)&nVal, sizeof(uint16));
}

static void _recv_rn2026_I_unbalance_data(uint8 *data)
{
uint8 *p = data;
uint16 wVal;
uint16 I_unbalance;

	if(*p++ != dt_long_unsigned)
		return;
	p += gdw698Buf_long_unsigned(p, &wVal, TD12);
	I_unbalance = wVal;
	Set_Data_To_JC_Dbase(JC_DBASE_MMXU_I_UNBALANCE_WORDx1, (void *)&I_unbalance, sizeof(I_unbalance));
}

static void recv_rn2026_LoadRatio_data(uint8 *data)
{
uint8 *p = data;
uint16 wVal;
uint16 LoadRatio;

	if(*p++ != dt_long_unsigned)
		return;
	p += gdw698Buf_long_unsigned(p, &wVal, TD12);
	LoadRatio = wVal;
	Set_Data_To_JC_Dbase(JC_DBASE_MMXU_LOADRATIO_WORDx1, (void *)&LoadRatio, sizeof(LoadRatio));
}

static void recv_rn2026_Ahour_data(uint8 *data)
{
uint8 i;
uint8 *p = data;
uint32 dwVal;
uint32 Ahour[PH_NUM+1];

	if(*p++ != dt_array)
		return;
	if(*p++ != (PH_NUM+1))
		return;
	for(i=0;i<(PH_NUM+1);i++)
	{
		if(*p++ != dt_double_long_unsigned)
			return;
		p += gdw698Buf_double_long_unsigned(p, &dwVal, TD12);
		Ahour[ph_remap[i]] = dwVal;
	}
	Set_Data_To_JC_Dbase(JC_DBASE_EXTEND_AHORT_DWORDx4, (void *)Ahour, sizeof(Ahour));
}

static void recv_rn2026_harmUA_Ratio_data(uint8 *data)
{
uint8 *p = data;
uint8 i,num;
int16 sVal;
uint16 Harm_U_percent[HAMONIC_ANYSIS_NUM]={0};

	if(*p++ != dt_array)
		return ;
	num	= *p++;
	for(i=0;i<num;i++)
	{
		if(*p++ != dt_long)
			return ;
		p += gdw698Buf_long(p, &sVal, TD12);
		if(i>=HAMONIC_ANYSIS_NUM)
			continue;
		Harm_U_percent[i] = (uint16)sVal;
	}
	Set_Data_To_JC_Dbase(JC_DBASE_HARM_UA_PERCENT_WORDx41, (void *)Harm_U_percent, sizeof(Harm_U_percent));
}

static void recv_rn2026_harmUB_Ratio_data(uint8 *data)
{
uint8 *p = data;
uint8 i,num;
int16 sVal;
uint16 Harm_U_percent[HAMONIC_ANYSIS_NUM]={0};

	if(*p++ != dt_array)
		return ;
	num	= *p++;
	for(i=0;i<num;i++)
	{
		if(*p++ != dt_long)
			return ;
		p += gdw698Buf_long(p, &sVal, TD12);
		if(i>=HAMONIC_ANYSIS_NUM)
			continue;
		Harm_U_percent[i] = (uint16)sVal;
	}
	Set_Data_To_JC_Dbase(JC_DBASE_HARM_UB_PERCENT_WORDx41, (void *)Harm_U_percent, sizeof(Harm_U_percent));
}

static void recv_rn2026_harmUC_Ratio_data(uint8 *data)
{
uint8 *p = data;
uint8 i,num;
int16 sVal;
uint16 Harm_U_percent[HAMONIC_ANYSIS_NUM]={0};

	if(*p++ != dt_array)
		return ;
	num	= *p++;
	for(i=0;i<num;i++)
	{
		if(*p++ != dt_long)
			return ;
		p += gdw698Buf_long(p, &sVal, TD12);
		if(i>=HAMONIC_ANYSIS_NUM)
			continue;
		Harm_U_percent[i] = (uint16)sVal;
	}
	Set_Data_To_JC_Dbase(JC_DBASE_HARM_UC_PERCENT_WORDx41, (void *)Harm_U_percent, sizeof(Harm_U_percent));
}
#if(FALSE)
static void recv_rn2026_harmvolA_Ratio_data(uint8 *data)
{
uint8 *p = data;
uint8 i,num;
uint16 sVal;
uint16 Harm_U_percent[HAMONIC_ANYSIS_NUM]={0};

	if(*p++ != dt_array)
		return ;
	num	= *p++;
	for(i=0;i<num;i++)
	{
		if(*p++ != dt_long_unsigned)
			return ;
		p += gdw698Buf_long_unsigned(p, &sVal, TD12);
		if(i>=HAMONIC_ANYSIS_NUM)
			continue;
		Harm_U_percent[i] = (uint16)sVal;
	}
	Set_Data_To_JC_Dbase(JC_DBASE_HARM_UA_Harm_WORDx41, (void *)Harm_U_percent, sizeof(Harm_U_percent));
}

static void recv_rn2026_harmvolB_Ratio_data(uint8 *data)
{
uint8 *p = data;
uint8 i,num;
uint16 sVal;
uint16 Harm_U_percent[HAMONIC_ANYSIS_NUM]={0};

	if(*p++ != dt_array)
		return ;
	num	= *p++;
	for(i=0;i<num;i++)
	{
		if(*p++ != dt_long_unsigned)
			return ;
		p += gdw698Buf_long_unsigned(p, &sVal, TD12);
		if(i>=HAMONIC_ANYSIS_NUM)
			continue;
		Harm_U_percent[i] = (uint16)sVal;
	}
	Set_Data_To_JC_Dbase(JC_DBASE_HARM_UB_Harm_WORDx41, (void *)Harm_U_percent, sizeof(Harm_U_percent));
}

static void recv_rn2026_harmvolC_Ratio_data(uint8 *data)
{
uint8 *p = data;
uint8 i,num;
uint16 sVal;
uint16 Harm_U_percent[HAMONIC_ANYSIS_NUM]={0};

	if(*p++ != dt_array)
		return ;
	num	= *p++;
	for(i=0;i<num;i++)
	{
		if(*p++ != dt_long_unsigned)
			return ;
		p += gdw698Buf_long_unsigned(p, &sVal, TD12);
		if(i>=HAMONIC_ANYSIS_NUM)
			continue;
		Harm_U_percent[i] = (uint16)sVal;
	}
	Set_Data_To_JC_Dbase(JC_DBASE_HARM_UC_Harm_WORDx41, (void *)Harm_U_percent, sizeof(Harm_U_percent));
}
#endif
static void recv_rn2026_base_wave_U_Val_data(uint8 *data)
{
	uint8 *p = data;
	uint8 i;
	uint16 wVal;
	uint16 U_base[PH_NUM];

	if(*p++ != dt_array)
		return ;
	if(*p++ != PH_NUM)
		return;
	for(i=0;i<PH_NUM;i++)
	{
		if(*p++ != dt_long_unsigned)
			return ;
		p += gdw698Buf_long_unsigned(p, &wVal, TD12);
		U_base[i] = wVal;
	}
	Set_Data_To_JC_Dbase(JC_DBASE_HARM_UBASE_WORDx3, (void *)U_base, sizeof(U_base));
}

static void recv_rn2026_THD_U_Ratio_data(uint8 *data)
{
	uint8 *p = data;
	uint8 i;
	short wVal;
	uint16 U_THD[PH_NUM];

	if(*p++ != dt_array)
		return ;
	if(*p++ != PH_NUM)
		return;
	for(i=0;i<PH_NUM;i++)
	{
		if(*p++ != dt_long)
			return ;
		p += gdw698Buf_long(p, &wVal, TD12);
		U_THD[i] =(uint16) wVal;
	}
#if(MOS_MSVC)
	Trace("THD_U:[%d][%d][%d]",U_THD[0],U_THD[1],U_THD[2]);
#endif
	Set_Data_To_JC_Dbase(JC_DBASE_HARM_U_ABERRATION_WORDx3, (void *)U_THD, sizeof(U_THD));
}

static void recv_rn2026_THD_I_Ratio_data(uint8 *data)
{
uint8 *p = data;
uint8 i;
short wVal;
uint16 U_THD[PH_NUM];

	if(*p++ != dt_array)
		return ;
	if(*p++ != PH_NUM)
		return;
	for(i=0;i<PH_NUM;i++)
	{
		if(*p++ != dt_long)
			return ;
		p += gdw698Buf_long(p, &wVal, TD12);
		U_THD[i] = (uint16)wVal;
	}
#if(MOS_MSVC)
	Trace("THD_I:[%u][%u][%u]",U_THD[0],U_THD[1],U_THD[2]);
#endif
	Set_Data_To_JC_Dbase(JC_DBASE_HARM_I_ABERRATION_WORDx3, (void *)U_THD, sizeof(U_THD));
}

static void recv_rn2026_base_wave_U_Ang_data(uint8 *data)
{
uint8 *p = data;
uint8 i;
uint16 wVal;
uint16 Base_U_Ang[PH_NUM];

	if(*p++ != dt_array)
		return ;
	if(*p++ != PH_NUM)
		return;
	for(i=0;i<PH_NUM;i++)
	{
		if(*p++ != dt_long_unsigned)
			return ;
		p += gdw698Buf_long_unsigned(p, &wVal, TD12);
		Base_U_Ang[i] = wVal;
	}
	Set_Data_To_JC_Dbase(JC_DBASE_HARM_UBASE_ANG_WORDx3, (void *)Base_U_Ang, sizeof(Base_U_Ang));
}

static void recv_rn2026_harmIA_Ratio_data(uint8 *data)
{
uint8 *p = data;
uint8 i,num;
int16 sVal;
uint16 Harm_I_percent[HAMONIC_ANYSIS_NUM]={0};

	if(*p++ != dt_array)
		return ;
	num	= *p++;
	for(i=0;i<num;i++)
	{
		if(*p++ != dt_long)
			return ;
		p += gdw698Buf_long(p, &sVal, TD12);
		if(i>=HAMONIC_ANYSIS_NUM)
			continue;
		Harm_I_percent[i] = (uint16)sVal;
	}
	Set_Data_To_JC_Dbase(JC_DBASE_HARM_IA_PERCENT_WORDx41, (void *)Harm_I_percent, sizeof(Harm_I_percent));
}

static void recv_rn2026_harmIB_Ratio_data(uint8 *data)
{
uint8 *p = data;
uint8 i,num;
int16 sVal;
uint16 Harm_I_percent[HAMONIC_ANYSIS_NUM]={0};

	if(*p++ != dt_array)
		return ;
	num	= *p++;
	for(i=0;i<num;i++)
	{
		if(*p++ != dt_long)
			return ;
		p += gdw698Buf_long(p, &sVal, TD12);
		if(i>=HAMONIC_ANYSIS_NUM)
			continue;
		Harm_I_percent[i] = (uint16)sVal;
	}
	Set_Data_To_JC_Dbase(JC_DBASE_HARM_IB_PERCENT_WORDx41, (void *)Harm_I_percent, sizeof(Harm_I_percent));
}

static void recv_rn2026_harmIC_Ratio_data(uint8 *data)
{
uint8 *p = data;
uint8 i,num;
int16 sVal;
uint16 Harm_I_percent[HAMONIC_ANYSIS_NUM]={0};

	if(*p++ != dt_array)
		return ;
	num	= *p++;
	for(i=0;i<num;i++)
	{
		if(*p++ != dt_long)
			return ;
		p += gdw698Buf_long(p, &sVal, TD12);
		if(i>=HAMONIC_ANYSIS_NUM)
			continue;
		Harm_I_percent[i] = (uint16)sVal;
	}
	Set_Data_To_JC_Dbase(JC_DBASE_HARM_IC_PERCENT_WORDx41, (void *)Harm_I_percent, sizeof(Harm_I_percent));
}

static void recv_rn2026_harmcurA_Ratio_data(uint8 *data)
{
uint8 *p = data;
uint8 i,num;
int32 sVal;
int32 Harm_I_percent[HAMONIC_ANYSIS_NUM]={0};

	if(*p++ != dt_array)
		return ;
	num	= *p++;
	for(i=0;i<num;i++)
	{
		if(*p++ != dt_double_long)
			return ;
		p += gdw698Buf_double_long(p, &sVal, TD12);
		if(i>=HAMONIC_ANYSIS_NUM)
			continue;
		Harm_I_percent[i] = sVal;
	}
	Set_Data_To_JC_Dbase(JC_DBASE_HARM_IA_Harm_INTx41, (void *)Harm_I_percent, sizeof(Harm_I_percent));
}

static void recv_rn2026_harmP_data(uint8 attr,uint8 *data)
{
uint8 *p = data;
uint8 i,num;
int32 sVal;
int32 Harm_P[HAMONIC_ANYSIS_NUM]={0};

	if(*p++ != dt_array)
		return ;
	num	= *p++;
	for(i=0;i<num;i++)
	{
		if(*p++ != dt_double_long)
			return ;
		p += gdw698Buf_double_long(p, &sVal, TD12);						//0.0001W
		if(i>=HAMONIC_ANYSIS_NUM)
			continue;
		Harm_P[i] = (int32)(sVal/1000);									//0.1W
	}
	Set_Data_To_JC_Dbase((uint8)(JC_DBASE_HARM_PA_Harm_INTx41+attr-2), (void *)Harm_P, sizeof(Harm_P));
}

static void recv_rn2026_harmAng_data(uint8 attr,uint8 *data)
{
uint8 *p = data;
uint8 i,num;
uint16 wVal;
uint16 Harm_Ang[HAMONIC_ANYSIS_NUM]={0};
	
	if(*p++ != dt_array)
		return ;
	num	= *p++;
	for(i=0;i<num;i++)
	{
		if(*p++ != dt_long_unsigned)
			return ;
		p += gdw698Buf_long_unsigned(p, &wVal, TD12);
		if(i>=HAMONIC_ANYSIS_NUM)
			continue;
		Harm_Ang[i] = (int32)(wVal/10);
	}
	Set_Data_To_JC_Dbase((uint8)(JC_DBASE_HARM_ANGA_WORDx21+attr-2), (void *)Harm_Ang, sizeof(Harm_Ang));
}

static void recv_rn2026_harmcurB_Ratio_data(uint8 *data)
{
uint8 *p = data;
uint8 i,num;
int32 sVal;
int32 Harm_I_percent[HAMONIC_ANYSIS_NUM]={0};

	if(*p++ != dt_array)
		return ;
	num	= *p++;
	for(i=0;i<num;i++)
	{
		if(*p++ != dt_double_long)
			return ;
		p += gdw698Buf_double_long(p, &sVal, TD12);
		if(i>=HAMONIC_ANYSIS_NUM)
			continue;
		Harm_I_percent[i] = sVal;
	}
	Set_Data_To_JC_Dbase(JC_DBASE_HARM_IB_Harm_INTx41, (void *)Harm_I_percent, sizeof(Harm_I_percent));
}

static void recv_rn2026_harmcurC_Ratio_data(uint8 *data)
{
uint8 *p = data;
uint8 i,num;
int32 sVal;
int32 Harm_I_percent[HAMONIC_ANYSIS_NUM]={0};

	if(*p++ != dt_array)
		return ;
	num	= *p++;
	for(i=0;i<num;i++)
	{
		if(*p++ != dt_double_long)
			return ;
		p += gdw698Buf_double_long(p, &sVal, TD12);
		if(i>=HAMONIC_ANYSIS_NUM)
			continue;
		Harm_I_percent[i] = sVal;
	}
	Set_Data_To_JC_Dbase(JC_DBASE_HARM_IC_Harm_INTx41, (void *)Harm_I_percent, sizeof(Harm_I_percent));
}

static void recv_rn2026_base_wave_I_Val_data(uint8 *data)
{
uint8 *p = data;
uint8 i;
int32 lVal;
int32 I_base[PH_NUM];

	if(*p++ != dt_array)
		return ;
	if(*p++ != PH_NUM)
		return;
	for(i=0;i<PH_NUM;i++)
	{
		if(*p++ != dt_double_long)
			return ;
		p += gdw698Buf_double_long(p, &lVal, TD12);
		I_base[i] = lVal;
	}
	Set_Data_To_JC_Dbase(JC_DBASE_HARM_IBASE_INTx3, (void *)I_base, sizeof(I_base));
}

static void recv_rn2026_base_wave_I_Ang_data(uint8 *data)
{
uint8 *p = data;
uint8 i;
uint16 wVal;
uint16 Base_I_Ang[PH_NUM];

	if(*p++ != dt_array)
		return ;
	if(*p++ != PH_NUM)
		return;
	for(i=0;i<PH_NUM;i++)
	{
		if(*p++ != dt_long_unsigned)
			return ;
		p += gdw698Buf_long_unsigned(p, &wVal, TD12);
		Base_I_Ang[i] = wVal;
	}
	Set_Data_To_JC_Dbase(JC_DBASE_HARM_IBASE_ANG_WORDx3, (void *)Base_I_Ang, sizeof(Base_I_Ang));
}

static void recv_rn2026_normal_eng_data(uint32 OAD, uint8 *data)
{
uint8 *p = data;
uint8 i;
uint8 ph;
uint8 enum_type;
uint8 rate_num;
DLONG dlVal[OOP_FULL_RATES]={0};
DLONG ddwVal;

	if(*p++ != dt_array)
		return ;
	rate_num = *p++;
	if(rate_num > OOP_FULL_RATES)
		return;
	/* 区分 合相/A/B/C */
	ph = HIWORD(OAD) & 0xf;
	switch (OAD & ~0xF0000)
	{
	case OAD_G_H_ACTIVE_POS:	enum_type = JC_DBASE_ENERGY_ACTIVE_POS_A_DLONGx5;	break;
	case OAD_G_H_ACTIVE_NEG:	enum_type = JC_DBASE_ENERGY_ACTIVE_NEG_A_DLONGx5;	break;
	case OAD_G_H_REACTIVE_I:	enum_type = JC_DBASE_ENERGY_REACTIVE_I_A_DLONGx5;	break;
	case OAD_G_H_REACTIVE_II:	enum_type = JC_DBASE_ENERGY_REACTIVE_II_A_DLONGx5;	break;
	case OAD_G_H_REACTIVE_III:	enum_type = JC_DBASE_ENERGY_REACTIVE_III_A_DLONGx5;	break;
	case OAD_G_H_REACTIVE_IV:	enum_type = JC_DBASE_ENERGY_REACTIVE_IV_A_DLONGx5;	break;
	default:	return;
	}
	ph = (ph==0) ? PH_T: ph - 1;

	for(i=0;i<rate_num;i++)
	{
		if(*p++ != dt_long64_unsigned)
			break ;
		p += gdw698Buf_long64_unsigned(p, (UDLONG * )&ddwVal, TD12);
		dlVal[i] = ddwVal;
	}
	Set_Data_To_JC_Dbase((uint8)(enum_type + ph), (void *)dlVal, sizeof(dlVal));
}

static void recv_rn2026_comb_eng_data(uint32 OAD, uint8 *data)
{
	uint8 *p = data;
	uint8 i;
	uint8 ph;
	uint8 enum_type;
	uint8 rate_num;
	DLONG dlVal[OOP_FULL_RATES]={0};
	DLONG ddwVal;

	if(*p++ != dt_array)
		return ;
	rate_num = *p++;
	if(rate_num > OOP_FULL_RATES)
		return;
	/* 区分 合相/A/B/C */
	ph = HIWORD(OAD) & 0xf;
	switch (OAD & ~0xF0000)
	{
	case OAD_G_H_ACTIVE_COMB:	enum_type = JC_DBASE_ENERGY_ACTIVE_COMB_A_DLONGx5;		break;
	case OAD_G_H_REACTIVE_COMB1:enum_type = JC_DBASE_ENERGY_REACTIVE_COMB1_A_DLONGx5;	break;
	case OAD_G_H_REACTIVE_COMB2:enum_type = JC_DBASE_ENERGY_REACTIVE_COMB2_A_DLONGx5;	break;
	default:	return;
	}
	ph = ph==0 ? PH_T: ph - 1;
	for(i=0;i<rate_num;i++)
	{
		if(*p++ != dt_long64)
			break;
		p += gdw698Buf_long64(p, (DLONG *)&ddwVal, TD12);
		dlVal[i] = ddwVal;
	}
	Set_Data_To_JC_Dbase((uint8)(enum_type + ph), (void *)dlVal, sizeof(dlVal));
}

static void recv_rn2026_extend_eng_data(uint32 OAD, uint8 *data)
{
uint8 *p = data;
uint8 i;
uint8 ph;
uint8 enum_type;
uint8 rate_num;
DLONG dlVal[OOP_FULL_RATES]={0};
DLONG ddwVal;

	if(*p++ != dt_array)
		return ;
	rate_num = *p++;
	if(rate_num > OOP_FULL_RATES)
		return;
	/* 区分 合相/A/B/C */
	ph = HIWORD(OAD) & 0xf;
	switch (OAD & ~0xF0000)
	{
	case OAD_G_H_APPARENT_POS:	enum_type = JC_DBASE_ENERGY_APPARENT_POS_A_DLONGx5;		break;
	case OAD_G_H_APPARENT_NEG:	enum_type = JC_DBASE_ENERGY_APPARENT_NEG_A_DLONGx5;		break;
	case OAD_G_H_BASE_ACTIVE_POS:enum_type = JC_DBASE_ENERGY_BASE_ACTIVE_POS_A_DLONGx5;	break;
	case OAD_G_H_BASE_ACTIVE_NEG:enum_type = JC_DBASE_ENERGY_BASE_ACTIVE_NEG_A_DLONGx5;	break;
	case OAD_G_H_HARM_ACTIVE_POS:enum_type = JC_DBASE_ENERGY_HARM_ACTIVE_POS_A_DLONGx5;	break;
	case OAD_G_H_HARM_ACTIVE_NEG:enum_type = JC_DBASE_ENERGY_HARM_ACTIVE_NEG_A_DLONGx5;	break;
	default:	return;
	}
	ph = ph==0 ? PH_T: ph - 1;
	for(i=0;i<rate_num;i++)
	{
		if(*p++ != dt_long64_unsigned)
			return ;
		p += gdw698Buf_long64_unsigned(p, (UDLONG *)&ddwVal, TD12);
		dlVal[i] = ddwVal;
	}
	Set_Data_To_JC_Dbase((uint8)(enum_type + ph), (void *)dlVal, sizeof(dlVal));
}

/*	读取时间 */
static uint16 _make_698_down_apdu_get_time(HPARA pDat)
{
uint8 *p = (uint8 *)pDat;
uint32 OAD = 0x40000200;
TMcj698_spi* pApp = (TMcj698_spi*)os_GethApp();

	*p++ = GET_Request;
	*p++ = 1;
	*p++ = 0; //PIID
	p += gdw698buf_OAD(p, &OAD, TD21);

	if((NULL != pApp) && (pApp->TimeFromMCU))
	{
		TTime ttim;
		GetTime(&ttim);
		if(0 == pApp->spiInitTime.nGetTimeIndex)
			pApp->spiInitTime.nSeconds[0] = ttim.Sec;
		else
			pApp->spiInitTime.nTimeDiffer[0] = ((ttim.Sec < pApp->spiInitTime.nSeconds[0]) ? 60: 0) + ttim.Sec - pApp->spiInitTime.nSeconds[0];
	}
	return (uint16)(p - (uint8 *)pDat);
}

static uint16 _recv_698_up_apdu_get_time(HPARA pDat, uint16 len)
{
TMcj698_spi *pApp=(TMcj698_spi *)os_GethApp();
uint8 *p = (uint8 *)pDat;
uint32 OAD;
DATETIME_S datetims;
char szDate[128] = { 0 };

	if(*p++ != GET_Response)
	{
		return len;
	}
	if(*p++ != 1)
	{
		return len;
	}
	p += 1;
	p += gdw698buf_OAD(p, &OAD, TD12);
	if((OAD != 0x40000200) || (*p != 0x01))
	{
		Trace("set jc rtc[%x] failed! dar = %d",OAD, *p);
	}
	p += 2;
	p += gdw698buf_DATETIME_S(p, &datetims, TD12);

	if((NULL != pApp) && (pApp->TimeFromMCU))
	{
		TTime tTime = { 0 };
		uint32 nSec = 0;
		BOOL bStableTime = FALSE;

		if(0 == pApp->spiInitTime.nGetTimeIndex)
		{
			pApp->spiInitTime.nSeconds[1] = datetims.second;
			pApp->spiInitTime.nGetTimeIndex++;
		}
		else
		{
			//判断是否差值加1
			pApp->spiInitTime.nTimeDiffer[1] = ((datetims.second < pApp->spiInitTime.nSeconds[1]) ? 60 : 0)+ datetims.second - pApp->spiInitTime.nSeconds[1];
			if(pApp->spiInitTime.nTimeDiffer[1] == (pApp->spiInitTime.nTimeDiffer[0] + 1))
			{//芯片时间的差值增加1秒
				DATETIME_S_Time(&datetims, &tTime, TD12);
				//弥补spi通讯的时长
				nSec = Time2Sec(&tTime);
				nSec += 1;
				Sec2Time(nSec, &tTime);
				if((pApp->jc_tr.comwaitms / 2) < 1000)
					os_Sleep(1000 - (pApp->jc_tr.comwaitms) / 2);
				bStableTime = TRUE;
			}
			else if(pApp->spiInitTime.nGetTimeIndex == 9)
			{//从0毫秒到900毫秒,芯片时间均未加1
				DATETIME_S_Time(&datetims, &tTime, TD12);
				nSec = Time2Sec(&tTime);
				nSec += 2;
				Sec2Time(nSec, &tTime);
				if((pApp->jc_tr.comwaitms / 2) < 1000)
					os_Sleep(1000 - (pApp->jc_tr.comwaitms) / 2);
				bStableTime = TRUE;
			}
			pApp->spiInitTime.nGetTimeIndex++;
		}

		if(bStableTime)
		{
			sprintf(szDate, "date -s \"%04d-%02d-%02d %02d:%02d:%02d\"", tTime.wYear, tTime.Mon, tTime.Day, tTime.Hour,tTime.Min, tTime.Sec);
			system(szDate);
			pApp->byInitTimeFromMCU = 1;
			pApp->spiInitTime.nGetTimeIndex = 0;
		}
	}
	else
		pApp->byInitTimeFromMCU = 1;

	return (uint16)(p - (uint8 *)pDat);
}

/*	设置时间 */
static uint16 _make_698_down_apdu_set_time(HPARA pDat)
{
uint8 *p = (uint8 *)pDat;
TTime ttim;
DATETIME_S datetims;
uint32 OAD = 0x40000200;
TMcj698_spi* pApp = (TMcj698_spi*)os_GethApp();
uint32 nSec;
uint16 wSecWait, wMSecWait;

	*p++ = SET_Request;
	*p++ = 1;
	*p++ = 0; //PIID
	p += gdw698buf_OAD(p, &OAD, TD21);

	GetTime(&ttim);

	wSecWait = (pApp->jc_tr.comwaitms / 2) / 1000 + 1;
	wMSecWait = (pApp->jc_tr.comwaitms / 2) % 1000;
	if(ttim.wMSec < (1000 - wMSecWait))
	{
		uint16 nSleep = 1000 - wMSecWait - ttim.wMSec;
		os_Sleep(nSleep);
	}
	nSec = Time2Sec(&ttim);
	nSec += wSecWait;
	Sec2Time(nSec, &ttim);

	datetims.year = ttim.wYear;
	datetims.month = ttim.Mon;
	datetims.day = ttim.Day;
	datetims.hour = ttim.Hour;
	datetims.minute = ttim.Min;
	datetims.second = ttim.Sec;

	*p++ = dt_datetime_s;
	p += gdw698buf_DATETIME_S(p, &datetims, TD21);

	return (uint16)(p - (uint8 *)pDat);
}

static uint16 _recv_698_up_apdu_set_time(HPARA pDat, uint16 len)
{
uint8 *p = (uint8 *)pDat;
uint32 OAD;

	if(*p++ != SET_Response)
	{
		return len;
	}
	if(*p++ != 1)
	{
		return len;
	}
	p += 1;
	p += gdw698buf_OAD(p, &OAD, TD12);
	if((OAD != 0x40000200) || (*p++ != dar_success))
	{
		Trace("set jc rtc[%x] failed! dar = %d",OAD, *p);
	}
	return (uint16)(p - (uint8 *)pDat);
}

static uint16 _make_698_down_apdu_set_pluse(HPARA pDat)
{
	uint8 *p = (uint8 *)pDat;
	uint32 OAD = 0xDF210200;

	*p++ = ACTION_Request;
	*p++ = 1;
	*p++ = 0; //PIID
	p += gdw698buf_OAD(p, &OAD, TD21);

	*p++= 0x16;
	*p++=0;
	return (uint16)(p - (uint8 *)pDat);
}

static uint16 _recv_698_up_apdu_set_pluse(HPARA pDat, uint16 len)
{
	uint8 *p = (uint8 *)pDat;
	uint32 OAD;

	if(*p++ != SET_Response)
	{
		return len;
	}
	if(*p++ != 1)
	{
		return len;
	}
	p += 1;
	p += gdw698buf_OAD(p, &OAD, TD12);
	if((OAD != 0xDF210200) || (*p++ != dar_success))
	{
		Trace("set jc rtc[%x] failed! dar = %d",OAD, *p);
	}
	return (uint16)(p - (uint8 *)pDat);
}

/*
	获取3p3/3p4状态
*/
static uint16 _make_698_down_apdu_get_SampleRates(HPARA pDat)
{
uint32 OAD=0xDF540200;
uint8 *p = (uint8 *)pDat;

	*p++ = GET_Request;
	*p++ = 1;				//设置多个对象
	*p++ = 0; //PIID
     p += gdw698buf_OAD(p, &OAD , TD21);
	return (uint16)(p - (uint8 *)pDat);
}

static uint16 _recv_698_up_apdu_get_SampleRates(HPARA pDat, uint16 len)
{
uint8 *p = (uint8 *)pDat;
uint8 choice;
uint32 OAD;
uint8 byI;

	if(*p++ != GET_Response)
	{
		return len;
	}
	if(*p++ != 1)
	{//是否有数据
		return len;
	}
	p += 1;
	p += gdw698buf_OAD(p, &OAD, TD12);
	choice = *p++;
	if(choice == 1)
	{
		if(*p++ != dt_structure)
			return len;

		if(*p++ != 6)
			return len;

		for (byI=0;byI<6;byI++)
		{
			if(*p++ != dt_float32)
				return len;
			if (byI < ArraySize(pGetPara()->Rates))
				p += gdw698buf_float32(p,&pGetPara()->Rates[byI],TD12);
		}
		return (uint16)(p - (uint8 *)pDat);
	}
	else
		return len;	
}
/*
	获取3p3/3p4状态
*/
static uint16 _make_698_down_apdu_get_MeterMode(HPARA pDat)
{
uint32 OAD=0x41040200;
uint8 *p = (uint8 *)pDat;

	*p++ = GET_Request;
	*p++ = 1;				//设置多个对象
	*p++ = 0; //PIID
     p += gdw698buf_OAD(p, &OAD , TD21);
	return (uint16)(p - (uint8 *)pDat);
}

static uint16 _recv_698_up_apdu_get_MeterMode(HPARA pDat, uint16 len)
{
uint8 *p = (uint8 *)pDat;
uint8 choice;
uint32 OAD;
int stdVolt;
uint8 dataLen=0;

	if(*p++ != GET_Response)
	{
		return len;
	}
	if(*p++ != 1)
	{//是否有数据
		return len;
	}
	p += 1;		//PIID
	p += gdw698buf_OAD(p, &OAD, TD12);
	choice = *p++;
	if(choice == 1)
	{
		if(*p++ != dt_visible_string)
			return len;
		dataLen = *p;
		p++;
//		stdVolt	= ASCII2INT((char*)&p[1],p[0]);
		stdVolt = (int)(atof(p)*10);
		p += dataLen;

		if((stdVolt != 1000)&&(stdVolt != 2200)&&(stdVolt != 577))
			stdVolt	= 2200;
		pGetPara()->stdVolt = stdVolt;
//		Trace("stdVolt:%u",pGetPara()->stdVolt);
		return (uint16)(p - (uint8 *)pDat);
	}
	else
		return len;	
}

static uint16 _make_698_down_apdu_get_base_para(HPARA pDat)
{
//额定电流、最大电流、有功准确度等级、无功准确度等级、有功常数、无功常数
const uint32 OAD_list[]={0x41050200,0x41060200,0x41090200,0x410A0200,0x41070200,0x41080200 ,OAD_G_DEMAND_PERIOD,OAD_G_DEMAND_SLIP_MINUTEs,OAD_G_P_CTRL_WORD,OAD_G_Q_CTRL_WORD_1,OAD_G_Q_CTRL_WORD_2,OAD_G_TIMEZONE_NUM};
uint8 *p = (uint8 *)pDat;
uint8 i;
uint8 num;

	*p++ = GET_Request;
	*p++ = 2;				//设置多个对象
	*p++ = 0; //PIID
	num = ArraySize(OAD_list);
	*p++ = num;
	for(i=0;i<num;i++)
	{
		p += gdw698buf_OAD(p, (uint32 *)&OAD_list[i] , TD21);
	}
	return (uint16)(p - (uint8 *)pDat);
}

static uint16 _recv_698_up_apdu_get_base_para(HPARA pDat, uint16 len)
{
TMeterPara *pPara=pGetPara();
uint8 *p = (uint8 *)pDat;
uint8 choice;
uint32 OAD;
uint32 i, num;

	if(*p++ != GET_Response)
	{
		return len;
	}
	choice = *p++;
	if(choice == 1)
	{
		Trace("ASSERT : choice error!");
		return len;
	}
	else
	{
		p += 1;		//PIID
		p += gdw698Buf_Num(p, &num, TD12);
		for(i=0;i<num;i++)
		{
			p += gdw698buf_OAD(p, &OAD, TD12);
			choice = *p++;
			if(choice == 1)
			{	/* 有数据 */
				switch (OAD)
				{
				case OAD_G_DEMAND_PERIOD://最大需量周期
					if(p[0] == dt_unsigned)
					{
						gdw698Buf_unsigned(&p[1],&pPara->DemandPeriod,TD12);
					}
					break;
				case OAD_G_DEMAND_SLIP_MINUTEs: //滑差时间
					if(p[0] == dt_unsigned)
					{
						gdw698Buf_unsigned(&p[1],&pPara->DemandControl,TD12);
					}
					break;
				case OAD_G_P_CTRL_WORD:	/* 有功特征字 */
					if((p[0] == dt_visible_string)&&(p[1] == 8))
					{
						gdw698buf_Bit8Str(&p[2],&pPara->PControl,TD12);
					}
					break;
				case OAD_G_Q_CTRL_WORD_1:	/* 无功特征字1 */
					if((p[0] == dt_visible_string)&&(p[1] == 8))
					{
						gdw698buf_Bit8Str(&p[2],&pPara->QControl[0],TD12);
					}
					break;
				case OAD_G_Q_CTRL_WORD_2:	/* 无功特征字2 */
					if((p[0] == dt_visible_string)&&(p[1] == 8))
					{
						gdw698buf_Bit8Str(&p[2],&pPara->QControl[1],TD12);
					}
					break;
				case OAD_G_TIMEZONE_NUM:	/* 时区时段数 */
					if((p[0] == dt_structure)&&(p[1] == 5))
					{
						pPara->periodPara.yPeriod	= p[3];
						pPara->periodPara.dPeriodMet = p[5];
						pPara->periodPara.dPeriod	= p[7];
						pPara->periodPara.rate		= p[9];
						pPara->periodPara.pubHoliday= p[11];
					}
					break;
				case 0x41050200:	/* 额定电流 */
					if(p[0] == dt_visible_string)
					{
						int stdCur;
						BOOL bRc;

						stdCur	= ASCII2INT((char*)&p[2],p[1]);
						if(stdCur==1)
							bRc = FALSE;
						else if(stdCur==5)
							bRc = FALSE;
						else if(stdCur==10)
							bRc = FALSE;
						else 
							bRc = TRUE;
						if(bRc)
							stdCur = 1;
						pGetPara()->stdCur = stdCur;
//						Trace("stdCur:%u",pGetPara()->stdCur);
					}
					break;
				case 0x41060200:	/* 最大电流 */
					if(p[0] == dt_visible_string)
					{
						int maxCur;

						maxCur	= ASCII2INT((char*)&p[2],p[1]);
						if ((maxCur!=10) && (maxCur!=80))
							maxCur = 10;
						pGetPara()->maxCur = maxCur;
//						Trace("maxCur:%u",pGetPara()->maxCur);
					}
				case 0x41060300:
				case 0x41060400:
				case 0x41070200:
				case 0x41080200:
					if(p[0] == dt_visible_string)
					{
						//Dbase_WriteNormal(LOGICNO_JC,MPNO_JC,OAD,&p[1],p[1]+1);
					}
					break;
				case 0x41090200: //电表有功常数
					if(p[0] == dt_double_long_unsigned)
					{
						gdw698Buf_double_long_unsigned(&p[1],&pGetPara()->pulse,TD12);
//						Trace("pulse:%u",pGetPara()->pulse);
						////Dbase_WriteNormal(LOGICNO_JC,MPNO_JC,OAD,&p[1],4);
					}
					break;
				case 0x410A0200: //电表无功常数
					if(p[0] == dt_double_long_unsigned)
					{
						////Dbase_WriteNormal(LOGICNO_JC,MPNO_JC,OAD,&p[1],4);
					}
					break;
				default:		break;
				}
				p += objGetDataLen(p[0], &p[1], MAX_NUM_NEST) + 1;
			}
			else//跳过错误码
				p++;
		}
		gVars.mcuParaInitOK	= 1;
		Trace("mcu para init ok");
		return (uint16)(p - (uint8 *)pDat);;
	}
}

/*	读取故障录波数据 */
static uint16 _make_698_down_apdu_get_wave(HPARA pDat)
{
TMcj698_spi *pApp = (TMcj698_spi *)os_GethApp();
uint8 *p = (uint8 *)pDat;
uint32 OAD;

	*p++ = GET_Request;
	*p++ = 1;
	*p++ = 0; //PIID
	OAD = (uint32)(0xDF530200+pApp->byWaveInd);
	p += gdw698buf_OAD(p, &OAD, TD21);
	return (uint16)(p - (uint8 *)pDat);
}

/*	接收故障录波数据 */
static uint16 _recv_698_up_apdu_get_wave(HPARA pDat, uint16 len)
{
TMcj698_spi *pApp = (TMcj698_spi *)os_GethApp();
uint8 *p = (uint8 *)pDat;
uint8 Stat;
uint8 choice;
uint32 OAD;
uint32 num;
uint64 nOccTime;
uint64 nRecTime;
DATETIME tDateTime;
TTime tTime;

	if(*p++ != GET_Response)
		return len;
	
	if(*p++ != 1)
		return len;
	
	p += 1;																//PIID
	p += gdw698buf_OAD(p, &OAD, TD12);
	choice = *p++;
	if(choice == 1)
	{
		if (*p++ != dt_structure)
			return len;

		if (*p++ != 4)
			return len;		

		memset(&tDateTime,0,sizeof(DATETIME));
		if (*p == dt_date_time)
		{
			p += sizeof(uint8);
			p += gdw698buf_DATETIME(p,&tDateTime,TD12);
		}
		else if (*p == dt_null)
			p += sizeof(uint8);
		else
			return len;
			
		DATETIME_Time(&tDateTime,&tTime,TD12);
		nOccTime = Time2MSec(&tTime);

		memset(&tDateTime,0,sizeof(DATETIME));
		if (*p == dt_date_time)
		{
			p += sizeof(uint8);
			p += gdw698buf_DATETIME(p,&tDateTime,TD12);
		}
		else if (*p == dt_null)
			p += sizeof(uint8);
		else
			return len;

		DATETIME_Time(&tDateTime,&tTime,TD12);
		nRecTime = Time2MSec(&tTime);

		if(*p++ != dt_unsigned)
			return len;
		p += gdw698Buf_unsigned(p,&Stat,TD12);

		if(*p++ != dt_octet_str)
			return len;

		p += gdw698Buf_Num(p,&num,TD12);
		
		UpDateWave(nOccTime,num,p);
		
		p += num;
		
		if (Stat == 0x5A)
			pApp->byWaveInd += 1;
		else
		{
//			app_Trace("Get Wave Over");
			ClearDot(pApp->Flag,pApp->DotNo,JC_FLAG_MAX);
			pApp->byWaveInd = 0;
			if (nRecTime)
				StartMakeFile(nOccTime,nRecTime,1);			
		}

		return (uint16)(p - (uint8 *)pDat);
	}
	else
		return len;
}
/*
	获取瞬时量
*/
static uint16 _make_698_down_apdu_get_mmxu(HPARA pDat)
{
const uint32 OAD_list[]={OAD_G_VOL,OAD_USR_U_SEQ,OAD_USR_LINE_VOL,OAD_G_CUR,OAD_USR_I_SEQ,OAD_G_CUR_IN,OAD_G_CUR_ZERO,OAD_G_AngU,OAD_G_AngI,
	                     OAD_G_AngUI,OAD_G_HZ,OAD_G_TEMP,OAD_G_METERWORD,OAD_G_U_UNBALANCE,OAD_G_I_UNBALANCE,OAD_G_LOADRATIO,
	                     OAD_G_AHOUR,OAD_G_COS,OAD_G_P,OAD_G_Q,OAD_G_S,OAD_G_BATV,OAD_G_LOOP_Status,OAD_USR_UNBALANCE_ZERO,
						OAD_USR_U_DIFF,OAD_USR_Hz_DIFF,OAD_G_P_PERMIN,OAD_USR_U_AUX};
uint8 *p = (uint8 *)pDat;
uint8 i;
uint8 num;
uint32 *pOads;

	*p++ = GET_Request;
	*p++ = 2;				//设置多个对象
	*p++ = 0; //PIID
	pOads	= (uint32*)OAD_list;
	num = ArraySize(OAD_list);
	*p++ = num;
	for(i=0;i<num;i++)
	{
		p += gdw698buf_OAD(p, (uint32 *)&pOads[i] , TD21);
	}
	return (uint16)(p - (uint8 *)pDat);
}

static uint16 _recv_698_up_apdu_get_mmxu(HPARA pDat, uint16 len)
{
uint8 *p = (uint8 *)pDat;
uint8 choice;
uint32 OAD;
uint32 i, num;

	if(*p++ != GET_Response)
	{
		return len;
	}
	choice = *p++;
	if(choice == 1)
	{
		Trace("ASSERT : choice error!");
		return len;
	}
	else
	{
		p += 1;		//PIID
		p += gdw698Buf_Num(p, &num, TD12);
		for(i=0;i<num;i++)
		{
			p += gdw698buf_OAD(p, &OAD, TD12);
			choice = *p++;
			if(choice == 1)
			{	/* 有数据 */
				switch (OAD)
				{
				case OAD_G_VOL:		_recv_rn2026_vol_data(p);	break;
				case OAD_USR_U_SEQ: _recv_rn2026_vol_seq_data(p);	break;
				case OAD_USR_LINE_VOL:_recv_rn2026_vol_line_data(p);	break;
				case OAD_G_CUR:		_recv_rn2026_cur_data(p);	break;
				case OAD_USR_I_SEQ:	_recv_rn2026_cur_seq_data(p);	break;
				case OAD_G_CUR_IN:	_recv_rn2026_cur_IN_data(p);break;
				case OAD_G_CUR_ZERO: _recv_rn2026_cur_ZERO_data(p);break;
				case OAD_G_AngU:	_recv_rn2026_AngU_data(p);	break;
				case OAD_G_AngI:	_recv_rn2026_AngI_data(p);	break;
				case OAD_G_AngUI:	_recv_rn2026_AngUI_data(p);	break;
				case OAD_G_COS:		_recv_rn2026_Cos_data(p);	break;
				case OAD_G_P:		_recv_rn2026_P_data(p);		break;
				case OAD_G_Q:		_recv_rn2026_Q_data(p);		break;
				case OAD_G_S:		_recv_rn2026_S_data(p);		break;
				case OAD_G_HZ:		_recv_rn2026_Hz_data(p);	break;
				case OAD_G_TEMP:	_recv_rn2026_temperture_data(p);	break;
				case OAD_G_BATV:	_recv_rn2026_Batv_data(p);			break;
				case OAD_G_METERWORD:_recv_rn2026_MeterWord_data(p);	break;
				case OAD_G_U_UNBALANCE:	_recv_rn2026_U_unbalance_data(p);break;
				case OAD_G_I_UNBALANCE:	_recv_rn2026_I_unbalance_data(p);break;
				case OAD_G_LOADRATIO:recv_rn2026_LoadRatio_data(p);	break;
				case OAD_G_AHOUR:	recv_rn2026_Ahour_data(p);	break;
				case OAD_G_LOOP_Status: recv_rn2026_Loop_status(p);	break;
				case OAD_USR_UNBALANCE_ZERO : recv_rn2026_Unbalance_Zero(p);	break;
				case OAD_USR_U_DIFF:_recv_rn2026_U_Diff_data(p);break;
				case OAD_USR_Hz_DIFF:_recv_rn2026_F_Diff_data(p);break;
				case OAD_G_P_PERMIN:_recv_rn2026_P_Permin_data(p);break;
				case OAD_USR_U_AUX:_recv_rn2026_U_Aux_data(p);break;
				default:		break;
				}
				p += objGetDataLen(p[0], &p[1], MAX_NUM_NEST) + 1;
			}
			else//跳过错误码
				p++;
		}
		return (uint16)(p - (uint8 *)pDat);
	}
}

/*	获取谐波电压类数据 */
static uint16 _make_698_down_apdu_get_harmU(HPARA pDat)
{
const uint32 OAD_list[]={OAD_G_HARM_UA, OAD_G_HARM_UB, OAD_G_HARM_UC,OAD_USR_THD_U,OAD_USR_UBASEWAVE,OAD_USR_U_ANG_BY_UA,OAD_USR_QBASEWAVE};
uint8 *p = (uint8 *)pDat;
uint8 i;
uint8 num;

	*p++ = GET_Request;
	*p++ = 2;				//设置多个对象
	*p++ = 0; //PIID
	num = ArraySize(OAD_list);
	*p++ = num;
	for(i=0;i<num;i++)
	{
		p += gdw698buf_OAD(p, (uint32 *)&OAD_list[i] , TD21);
	}
	return (uint16)(p - (uint8 *)pDat);
}

static uint16 _recv_698_up_apdu_get_harmU(HPARA pDat, uint16 len)
{
uint8 *p = (uint8 *)pDat;
uint8 choice;
uint32 OAD;
uint32 i, num;

	if(*p++ != GET_Response)
	{
		return len;
	}
	choice = *p++;
	if(choice == 1)
	{
		Trace("_recv_698_up_apdu_get_harmU : choice error!");
		return len;
	}
	else
	{
		p += 1;		//PIID
		p += gdw698Buf_Num(p, &num, TD12);
		for(i=0;i<num;i++)
		{
			p += gdw698buf_OAD(p, &OAD, TD12);
			choice = *p++;
			if(choice == 1)
			{	/* 有数据 */
				switch (OAD)
				{
				case OAD_G_HARM_UA:
					recv_rn2026_harmUA_Ratio_data(p);
					break;
				case OAD_G_HARM_UB:
					recv_rn2026_harmUB_Ratio_data(p);
					break;
				case OAD_G_HARM_UC:
					recv_rn2026_harmUC_Ratio_data(p);
					break;
				case OAD_USR_UBASEWAVE:
					recv_rn2026_base_wave_U_Val_data(p);
					break;
				case OAD_USR_U_ANG_BY_UA:
					recv_rn2026_base_wave_U_Ang_data(p);
					break;
				case OAD_USR_QBASEWAVE:
					recv_rn2026_QBaseWave_Ratio_data(p);
					break;
				case OAD_USR_THD_U:
					recv_rn2026_THD_U_Ratio_data(p);
					break;
				default:
					break;
				}
				p += objGetDataLen(p[0], &p[1], MAX_NUM_NEST) + 1;
			}
			else//跳过错误码
				p++;
		}
		return (uint16)(p - (uint8 *)pDat);
	}
}

/*	获取谐波电流类数据 */
static uint16 _make_698_down_apdu_get_harmI1(HPARA pDat)
{
const uint32 OAD_list[]={OAD_G_HARM_IA, OAD_G_HARM_IB, OAD_G_HARM_IC,\
					OAD_USR_IBASEWAVE,OAD_USR_I_ANG_BY_UA};
uint8 *p = (uint8 *)pDat;
uint8 i;
uint8 num;

	*p++ = GET_Request;
	*p++ = 2;				//设置多个对象
	*p++ = 0; //PIID
	num = ArraySize(OAD_list);
	*p++ = num;
	for(i=0;i<num;i++)
	{
		p += gdw698buf_OAD(p, (uint32 *)&OAD_list[i] , TD21);
	}
	return (uint16)(p - (uint8 *)pDat);
}

static uint16 _recv_698_up_apdu_get_harmI1(HPARA pDat, uint16 len)
{
uint8 *p = (uint8 *)pDat;
uint8 choice;
uint32 OAD;
uint32 i, num;

	if(*p++ != GET_Response)
	{
		return len;
	}
	choice = *p++;
	if(choice == 1)
	{
		Trace("ASSERT : choice error!");
		return len;
	}
	else
	{
		p += 1;		//PIID
		p += gdw698Buf_Num(p, &num, TD12);
		for(i=0;i<num;i++)
		{
			p += gdw698buf_OAD(p, &OAD, TD12);
			choice = *p++;
			if(choice == 1)
			{	/* 有数据 */
				switch (OAD)
				{
				case OAD_G_HARM_IA:	recv_rn2026_harmIA_Ratio_data(p);		break;
				case OAD_G_HARM_IB:	recv_rn2026_harmIB_Ratio_data(p);		break;
				case OAD_G_HARM_IC:	recv_rn2026_harmIC_Ratio_data(p);		break;
				case OAD_USR_IBASEWAVE:	recv_rn2026_base_wave_I_Val_data(p);break;
				case OAD_USR_I_ANG_BY_UA:recv_rn2026_base_wave_I_Ang_data(p);break;
				default:	break;
				}
				p += objGetDataLen(p[0], &p[1], MAX_NUM_NEST) + 1;
			}
			else//跳过错误码
				p++;
		}
		return (uint16)(p - (uint8 *)pDat);
	}
}


/*	获取谐波电流类数据 */
static uint16 _make_698_down_apdu_get_harmI2(HPARA pDat)
{
#if(TRUE) //TODO
const uint32 OAD_list[]={OAD_USR_THD_I};
#else
const uint32 OAD_list[]={OAD_G_HARM_curA,OAD_G_HARM_curB,OAD_G_HARM_curC,OAD_USR_THD_I};
#endif
uint8 *p = (uint8 *)pDat;
uint8 i;
uint8 num;
	*p++ = GET_Request;
	*p++ = 2;				//设置多个对象
	*p++ = 0; //PIID
	num = ArraySize(OAD_list);
	*p++ = num;
	for(i=0;i<num;i++)
	{
		p += gdw698buf_OAD(p, (uint32 *)&OAD_list[i] , TD21);
	}
	return (uint16)(p - (uint8 *)pDat);
}

static uint16 _recv_698_up_apdu_get_harmI2(HPARA pDat, uint16 len)
{
uint8 *p = (uint8 *)pDat;
uint8 choice;
uint32 OAD;
uint32 i, num;

	if(*p++ != GET_Response)
	{
		return len;
	}
	choice = *p++;
	if(choice == 1)
	{
		Trace("ASSERT : choice error!");
		return len;
	}
	else
	{
		p += 1;		//PIID
		p += gdw698Buf_Num(p, &num, TD12);
		for(i=0;i<num;i++)
		{
			p += gdw698buf_OAD(p, &OAD, TD12);
			choice = *p++;
			if(choice == 1)
			{	/* 有数据 */
				switch (OAD)
				{
				case OAD_G_HARM_curA:	recv_rn2026_harmcurA_Ratio_data(p);		break;
				case OAD_G_HARM_curB:	recv_rn2026_harmcurB_Ratio_data(p);		break;
				case OAD_G_HARM_curC:	recv_rn2026_harmcurC_Ratio_data(p);		break;
				case OAD_USR_THD_I:     recv_rn2026_THD_I_Ratio_data(p);        break;
				default:	break;
				}
				p += objGetDataLen(p[0], &p[1], MAX_NUM_NEST) + 1;
			}
			else//跳过错误码
				p++;
		}
		return (uint16)(p - (uint8 *)pDat);
	}
}

/*	获取谐波电压电流相角数据 */
static uint16 _make_698_down_apdu_get_harm_ang(HPARA pDat)
{
const uint32 OAD_list[]={OAD_USR_HARM_ANGA,OAD_USR_HARM_ANGB,OAD_USR_HARM_ANGC};
uint8 *p = (uint8 *)pDat;
uint8 i;
uint8 num;

	*p++ = GET_Request;
	*p++ = 2;				//设置多个对象
	*p++ = 0; //PIID
	num = ArraySize(OAD_list);
	*p++ = num;
	for(i=0;i<num;i++)
	{
		p += gdw698buf_OAD(p, (uint32 *)&OAD_list[i] , TD21);
	}
	return (uint16)(p - (uint8 *)pDat);
}

static uint16 _recv_698_up_apdu_get_harm_ang(HPARA pDat, uint16 len)
{
uint8 *p = (uint8 *)pDat;
uint8 choice;
uint32 OAD;
uint32 i, num;

	if(*p++ != GET_Response)
	{
		return len;
	}
	choice = *p++;
	if(choice == 1)
	{
		Trace("ASSERT : choice error!");
		return len;
	}
	else
	{
		p += 1;		//PIID
		p += gdw698Buf_Num(p, &num, TD12);
		for(i=0;i<num;i++)
		{
			p += gdw698buf_OAD(p, &OAD, TD12);
			choice = *p++;
			if(choice == 1)
			{	/* 有数据 */
				switch (OAD)
				{
				case OAD_USR_HARM_ANGA:
				case OAD_USR_HARM_ANGB:
				case OAD_USR_HARM_ANGC:
					recv_rn2026_harmAng_data(LHBYTE(OAD),p);		
					break;
				default:	
					break;
				}
				p += objGetDataLen(p[0], &p[1], MAX_NUM_NEST) + 1;
			}
			else//跳过错误码
				p++;
		}
		return (uint16)(p - (uint8 *)pDat);
	}
}

/*	获取谐波有功功率类数据 */
static uint16 _make_698_down_apdu_get_harmP(HPARA pDat)
{
const uint32 OAD_list[]={OAD_G_HARM_PA,OAD_G_HARM_PB,OAD_G_HARM_PC};
uint8 *p = (uint8 *)pDat;
uint8 i;
uint8 num;

	*p++ = GET_Request;
	*p++ = 2;				//设置多个对象
	*p++ = 0; //PIID
	num = ArraySize(OAD_list);
	*p++ = num;
	for(i=0;i<num;i++)
	{
		p += gdw698buf_OAD(p, (uint32 *)&OAD_list[i] , TD21);
	}
	return (uint16)(p - (uint8 *)pDat);
}

static uint16 _recv_698_up_apdu_get_harmP(HPARA pDat, uint16 len)
{
uint8 *p = (uint8 *)pDat;
uint8 choice;
uint32 OAD;
uint32 i, num;

	if(*p++ != GET_Response)
	{
		return len;
	}
	choice = *p++;
	if(choice == 1)
	{
		Trace("ASSERT : choice error!");
		return len;
	}
	else
	{
		p += 1;		//PIID
		p += gdw698Buf_Num(p, &num, TD12);
		for(i=0;i<num;i++)
		{
			p += gdw698buf_OAD(p, &OAD, TD12);
			choice = *p++;
			if(choice == 1)
			{	/* 有数据 */
				switch (OAD)
				{
				case OAD_G_HARM_PA:
				case OAD_G_HARM_PB:
				case OAD_G_HARM_PC:
					recv_rn2026_harmP_data(LHBYTE(OAD),p);		
					break;
				default:	
					break;
				}
				p += objGetDataLen(p[0], &p[1], MAX_NUM_NEST) + 1;
			}
			else//跳过错误码
				p++;
		}
		return (uint16)(p - (uint8 *)pDat);
	}
}

/*	获取电压闪变数据 */
static uint16 _make_698_down_apdu_get_Flicker(HPARA pDat)
{
const uint32 OAD_list[]={OAD_G_Flicker_Short};

uint8 *p = (uint8 *)pDat;
uint8 i;
uint8 num;

	*p++ = GET_Request;
	*p++ = 2;															//获取多个对象
	*p++ = 0;															//PIID
	num = ArraySize(OAD_list);
	*p++ = num;
	for(i=0;i<num;i++)
	{
		p += gdw698buf_OAD(p, (uint32 *)&OAD_list[i] , TD21);
	}
	return (uint16)(p - (uint8 *)pDat);
}

static void _recv_rn2026_Flicker_Short(uint8 *data)
{
uint8 *p = data;
uint8 i;
uint32 dwVal[PH_NUM];

	if(*p++ != dt_array)
		return ;
	if(*p++ != PH_NUM)
		return ;
	for(i=0;i<PH_NUM;i++)
	{
		if(*p++ != dt_double_long_unsigned)
			return ;
		p += gdw698Buf_double_long_unsigned(p, &dwVal[i], TD12);
	}
	Set_Data_To_JC_Dbase(JC_DBASE_FILCKER_SHORT, (void *)dwVal, sizeof(dwVal));
}

static void _recv_rn2026_Flicker_Long(uint8 *data)
{
uint8 *p = data;
uint8 i;
uint32 dwVal[PH_NUM];

	if(*p++ != dt_array)
		return ;
	if(*p++ != PH_NUM)
		return ;
	for(i=0;i<PH_NUM;i++)
	{
		if(*p++ != dt_double_long_unsigned)
			return ;
		p += gdw698Buf_double_long_unsigned(p, &dwVal[i], TD12);
	}
	Set_Data_To_JC_Dbase(JC_DBASE_FILCKER_LONG, (void *)dwVal, sizeof(dwVal));
}

static uint16 _recv_698_up_apdu_get_Flicker(HPARA pDat, uint16 len)
{
uint8 *p = (uint8 *)pDat;
uint8 choice;
uint32 OAD;
uint32 i, num;

	if(*p++ != GET_Response)
	{
		return len;
	}
	choice = *p++;
	if(choice == 1)
	{
		Trace("ASSERT : choice error!");
		return len;
	}
	else
	{
		p += 1;															//PIID
		p += gdw698Buf_Num(p, &num, TD12);
		for(i=0;i<num;i++)
		{
			p += gdw698buf_OAD(p, &OAD, TD12);
			choice = *p++;
			if(choice == 1)												//有数据
			{
				switch (OAD)
				{
				case OAD_G_Flicker_Short:
					_recv_rn2026_Flicker_Short(p);						//电压短时闪变
					break;
				case OAD_G_Flicker_Long:
					_recv_rn2026_Flicker_Long(p);						//电压长时闪变
					break;
				default:
					break;
				}
				p += objGetDataLen(p[0], &p[1], MAX_NUM_NEST) + 1;
			}
			else														//跳过错误码
				p++;
		}
		return (uint16)(p - (uint8 *)pDat);
	}
}

/*	获取电能质量相关数据 */
static uint16 _make_698_down_apdu_get_Quality(HPARA pDat)
{
const uint32 OAD_list[]={OAD_G_EVT_U_DOWN,OAD_G_EVT_U_UP,OAD_G_EVT_U_BREAK};

uint8 *p = (uint8 *)pDat;
uint8 i;
uint8 num;

	*p++ = GET_Request;
	*p++ = 2;															//获取多个对象
	*p++ = 0;															//PIID
	num = ArraySize(OAD_list);
	*p++ = num;
	for(i=0;i<num;i++)
	{
		p += gdw698buf_OAD(p, (uint32 *)&OAD_list[i] , TD21);
	}
	return (uint16)(p - (uint8 *)pDat);
}
/*	向队列更新接收数据 */
static void UpDateQualityData(uint32 dwOAD,uint8 *pData)
{
	TQualityEve *pQualityEve;
	TQuality *pQuality;
	DATETIME tDateTime; 
	TTime tTime;
	uint8 *pBuf;
	uint8 Ph;
	uint8 byI;

	pQuality = &gVars.Quality;
	pQualityEve = &pQuality->QualityEve[pQuality->byWptr%ArraySize(pQuality->QualityEve)];
	memset(pQualityEve,0,sizeof(TQualityEve));

	pBuf = pData;
	if (*pBuf++ != dt_structure)
		return;
	if (*pBuf++ != 9)
		return;	

	if (*pBuf++ != dt_unsigned)										//相位
		return;
	pBuf += gdw698Buf_unsigned(pBuf,&pQualityEve->byPh,TD12);

	if (*pBuf++ != dt_long_unsigned)								//持续时间
		return;
	pBuf += gdw698Buf_long_unsigned(pBuf,&pQualityEve->wDuration,TD12);

	if (*pBuf++ != dt_long_unsigned)								//电压极值
		return;
	pBuf += gdw698Buf_long_unsigned(pBuf,&pQualityEve->wValue,TD12);

	if (*pBuf++ != dt_date_time)									//故障发生时间
		return;
	pBuf += gdw698buf_DATETIME(pBuf,&tDateTime,TD12);
	DATETIME_Time(&tDateTime,&tTime,TD12);
	pQualityEve->nTimeMs = Time2MSec(&tTime);

	if (*pBuf++ != dt_long_unsigned)								//预留字段
		return;
	pBuf += gdw698Buf_long_unsigned(pBuf,&pQualityEve->wBack,TD12);

	if (*pBuf++ != dt_structure)									//事件发生时刻后5秒有效值数据块
		return;
	if (*pBuf++ != 3)
		return;

	if (*pBuf++ != dt_array)										//A/B/C相电压
		return;
	if (*pBuf++ != PH_NUM)
		return;
	for (Ph=0;Ph<PH_NUM;Ph++)
	{
		if (*pBuf++ != dt_long_unsigned)
			return;
		pBuf += gdw698Buf_long_unsigned(pBuf,&pQualityEve->OccData.U[Ph],TD12);
	}

	if (*pBuf++ != dt_array)										//A/B/C相电流
		return;
	if (*pBuf++ != PH_NUM)
		return;
	for (Ph=0;Ph<PH_NUM;Ph++)
	{
		if (*pBuf++ != dt_double_long)
			return;
		pBuf += gdw698Buf_double_long(pBuf,&pQualityEve->OccData.I[Ph],TD12);
	}

	if (*pBuf++ != dt_double_long)									//总有功功率
		return;
	pBuf += gdw698Buf_double_long(pBuf,&pQualityEve->OccData.P,TD12);
	
	if (*pBuf++ != dt_structure)									//事件结束时刻后5秒有效值数据块
		return;
	if (*pBuf++ != 3)
		return;
	
	if (*pBuf++ != dt_array)										//A/B/C相电压
		return;
	if (*pBuf++ != PH_NUM)
		return;
	for (Ph=0;Ph<PH_NUM;Ph++)
	{
		if (*pBuf++ != dt_long_unsigned)
			return;
		pBuf += gdw698Buf_long_unsigned(pBuf,&pQualityEve->RecData.U[Ph],TD12);
	}
	
	if (*pBuf++ != dt_array)										//A/B/C相电流
		return;
	if (*pBuf++ != PH_NUM)
		return;
	for (Ph=0;Ph<PH_NUM;Ph++)
	{
		if (*pBuf++ != dt_double_long)
			return;
		pBuf += gdw698Buf_double_long(pBuf,&pQualityEve->RecData.I[Ph],TD12);
	}
	
	if (*pBuf++ != dt_double_long)									//总有功功率
		return;
	pBuf += gdw698Buf_double_long(pBuf,&pQualityEve->RecData.P,TD12);

	if (*pBuf++ != dt_array)
		return;
	if (*pBuf++ != 20)
		return;
	for (byI=0;byI<20;byI++)										//事件发生时刻前、后各5个周波有效值
	{
		if (*pBuf++ != dt_structure)
			return;

		if (*pBuf++ != 3)
			return;
		
		if (*pBuf++ != dt_array)									//A/B/C相电压
			return;
		if (*pBuf++ != PH_NUM)
			return;
		for (Ph=0;Ph<PH_NUM;Ph++)
		{
			if (*pBuf++ != dt_long_unsigned)
				return;
			pBuf += gdw698Buf_long_unsigned(pBuf,&pQualityEve->OccWave[byI].U[Ph],TD12);
		}	
		
		if (*pBuf++ != dt_array)									//A/B/C相电流
			return;
		if (*pBuf++ != PH_NUM)
			return;
		for (Ph=0;Ph<PH_NUM;Ph++)
		{
			if (*pBuf++ != dt_double_long)
				return;
			pBuf += gdw698Buf_double_long(pBuf,&pQualityEve->OccWave[byI].I[Ph],TD12);
		}
		
		if (*pBuf++ != dt_double_long)								//总有功功率
			return;
		pBuf += gdw698Buf_double_long(pBuf,&pQualityEve->OccWave[byI].P,TD12);
	}

	if (*pBuf++ != dt_array)
		return;
	if (*pBuf++ != 20)
		return;
	for (byI=0;byI<20;byI++)										//事件结束时刻前、后各5个周波有效值
	{
		if (*pBuf++ != dt_structure)
			return;
		if (*pBuf++ != 3)
			return;
		
		if (*pBuf++ != dt_array)									//A/B/C相电压
			return;
		if (*pBuf++ != PH_NUM)
			return;
		for (Ph=0;Ph<PH_NUM;Ph++)
		{
			if (*pBuf++ != dt_long_unsigned)
				return;
			pBuf += gdw698Buf_long_unsigned(pBuf,&pQualityEve->RecWave[byI].U[Ph],TD12);
		}
		
		if (*pBuf++ != dt_array)									//A/B/C相电流
			return;
		if (*pBuf++ != PH_NUM)
			return;
		for (Ph=0;Ph<PH_NUM;Ph++)
		{
			if (*pBuf++ != dt_double_long)
				return;
			pBuf += gdw698Buf_double_long(pBuf,&pQualityEve->RecWave[byI].I[Ph],TD12);
		}
		
		if (*pBuf++ != dt_double_long)								//总有功功率
			return;
		pBuf += gdw698Buf_double_long(pBuf,&pQualityEve->RecWave[byI].P,TD12);
	}

	pQualityEve->dwOAD = dwOAD;
//	app_Trace("Rec Quality Alarm:%08X-%u-%llX",dwOAD,pQualityEve->byPh,pQualityEve->nTimeMs);
	pQuality->byWptr ++;
}
/*	接收电能质量相关数据 */
static uint16 _recv_698_up_apdu_get_Quality(HPARA pDat, uint16 len)
{
uint8 *p = (uint8 *)pDat;
uint8 choice;
uint32 OAD;
uint32 i, num;

	if(*p++ != GET_Response)
	{
		return len;
	}
	choice = *p++;
	if(choice == 1)
	{
		Trace("ASSERT : choice error!");
		return len;
	}
	else
	{
		p += 1;															//PIID
		p += gdw698Buf_Num(p, &num, TD12);
		for(i=0;i<num;i++)
		{
			p += gdw698buf_OAD(p, &OAD, TD12);
			choice = *p++;
			if(choice == 1)												//有数据
			{
				switch (OAD)
				{
				case OAD_G_EVT_U_DOWN:									//电压暂降
				case OAD_G_EVT_U_UP:									//电压暂升
				case OAD_G_EVT_U_BREAK:									//电压中断
					UpDateQualityData(OAD,p);
					break;
				default:
					break;
				}
				p += objGetDataLen(p[0], &p[1], MAX_NUM_NEST) + 1;
			}
			else														//跳过错误码
				p++;
		}
		return (uint16)(p - (uint8 *)pDat);
	}
}

static uint16 _make_698_down_apdu_clr_eng(HPARA pDat)
{
uint8 *p = (uint8 *)pDat;
uint32 oad = MDW2(OI_USR_CLR_ENG, MW(0x02, 0x00));

	*p++ = ACTION_Request;
	*p++ = 1;
	*p++ = 0; //PIID
	p += gdw698buf_OAD(p, &oad , TD21);
	*p++ = 0;
	return (uint16)(p - (uint8 *)pDat);
}

static uint16 _recv_698_up_apdu_clr_eng(HPARA pDat, uint16 len)
{
uint8 *p = (uint8 *)pDat;
uint8 choice;
uint32 oad;

	if(*p++ != ACTION_Response)
	{
		return len;
	}
	choice = *p++;
	if(choice != 1)
	{
		Trace("_recv_698_up_apdu_clr_eng : choice error!");
		return len;
	}
	else
	{
		p += 1;		//PIID
		p += gdw698buf_OAD(p, &oad, TD12);
		if(oad != MDW2(OI_USR_CLR_ENG, MW(0x02, 0x00)))
		{
			return len;
		}
		if(*p++ != dar_success)
			return len;
		return (uint16)(p - (uint8 *)pDat);;
	}
}

/*	获取电能量数据(正有/反有) */
static uint16 _make_698_down_apdu_get_eng_normal_1(HPARA pDat)
{
const uint32 OAD_list[]={
	OAD_G_H_ACTIVE_POS		,
	OAD_G_H_ACTIVE_POS_A	,
	OAD_G_H_ACTIVE_POS_B	,
	OAD_G_H_ACTIVE_POS_C	,
	OAD_G_H_ACTIVE_NEG		,
	OAD_G_H_ACTIVE_NEG_A	,
	OAD_G_H_ACTIVE_NEG_B	,
	OAD_G_H_ACTIVE_NEG_C	,
	};
uint8 *p = (uint8 *)pDat;
uint8 i;
uint8 num;

	*p++ = GET_Request;
	*p++ = 2;				//设置多个对象
	*p++ = 0; //PIID
	num = ArraySize(OAD_list);
	*p++ = num;
	for(i=0;i<num;i++)
	{
		p += gdw698buf_OAD(p, (uint32 *)&OAD_list[i] , TD21);
	}

	return (uint16)(p - (uint8 *)pDat);
}

static uint16 _make_698_down_apdu_get_eng_normal_2(HPARA pDat)
{
const uint32 OAD_list[]={
	OAD_G_H_REACTIVE_I		,
	OAD_G_H_REACTIVE_I_A	,
	OAD_G_H_REACTIVE_I_B	,
	OAD_G_H_REACTIVE_I_C	,
	OAD_G_H_REACTIVE_II		,
	OAD_G_H_REACTIVE_II_A 	,
	OAD_G_H_REACTIVE_II_B 	,
	OAD_G_H_REACTIVE_II_C 	,
	};
uint8 *p = (uint8 *)pDat;
uint8 i;
uint8 num;

	*p++ = GET_Request;
	*p++ = 2;				//设置多个对象
	*p++ = 0; //PIID
	num = ArraySize(OAD_list);
	*p++ = num;
	for(i=0;i<num;i++)
	{
		p += gdw698buf_OAD(p, (uint32 *)&OAD_list[i] , TD21);
	}
	return (uint16)(p - (uint8 *)pDat);
}

static uint16 _make_698_down_apdu_get_eng_normal_3(HPARA pDat)
{
const uint32 OAD_list[]={
	OAD_G_H_REACTIVE_III	,
	OAD_G_H_REACTIVE_III_A	,
	OAD_G_H_REACTIVE_III_B	,
	OAD_G_H_REACTIVE_III_C	,
	OAD_G_H_REACTIVE_IV		,
	OAD_G_H_REACTIVE_IV_A 	,
	OAD_G_H_REACTIVE_IV_B 	,
	OAD_G_H_REACTIVE_IV_C 	,
	};
uint8 *p = (uint8 *)pDat;
uint8 i;
uint8 num;

	*p++ = GET_Request;
	*p++ = 2;				//设置多个对象
	*p++ = 0; //PIID
	num = ArraySize(OAD_list);
	*p++ = num;
	for(i=0;i<num;i++)
	{
		p += gdw698buf_OAD(p, (uint32 *)&OAD_list[i] , TD21);
	}
	return (uint16)(p - (uint8 *)pDat);
}

static uint16 _recv_698_up_apdu_get_eng_normal(HPARA pDat, uint16 len)
{
uint8 *p = (uint8 *)pDat;
uint8 choice;
uint32 OAD;
uint32 i, num;

	if(*p++ != GET_Response)
	{
		return len;
	}
	choice = *p++;
	if(choice == 1)
	{
		Trace("_recv_698_up_apdu_get_eng_normal choice error!");
		return len;
	}
	else
	{
		p += 1;		//PIID
		p += gdw698Buf_Num(p, &num, TD12);
		for(i=0;i<num;i++)
		{
			p += gdw698buf_OAD(p, &OAD, TD12);
			choice = *p++;
			if(choice == 1)
			{	/* 有数据 */
				recv_rn2026_normal_eng_data(OAD, p);
				p += objGetDataLen(p[0], &p[1], MAX_NUM_NEST) + 1;
			}
			else//跳过错误码
				p++;
		}
		return (uint16)(p - (uint8 *)pDat);
	}
}

/*	获取电能量数据(组合) */
static uint16 _make_698_down_apdu_get_eng_comb(HPARA pDat)
{
const uint32 OAD_list[]={
	OAD_G_H_ACTIVE_COMB			,
	OAD_G_H_REACTIVE_COMB1		,
	OAD_G_H_REACTIVE_COMB1_A	,
	OAD_G_H_REACTIVE_COMB1_B	,
	OAD_G_H_REACTIVE_COMB1_C	,
	OAD_G_H_REACTIVE_COMB2		,
	OAD_G_H_REACTIVE_COMB2_A	,
	OAD_G_H_REACTIVE_COMB2_B	,
	OAD_G_H_REACTIVE_COMB2_C	,
	};
uint8 *p = (uint8 *)pDat;
uint8 i;
uint8 num;

	*p++ = GET_Request;
	*p++ = 2;				//设置多个对象
	*p++ = 0; //PIID
	num = ArraySize(OAD_list);
	*p++ = num;
	for(i=0;i<num;i++)
	{
		p += gdw698buf_OAD(p, (uint32 *)&OAD_list[i] , TD21);
	}
	return (uint16)(p - (uint8 *)pDat);
}

static uint16 _recv_698_up_apdu_get_eng_comb(HPARA pDat, uint16 len)
{
uint8 *p = (uint8 *)pDat;
uint8 choice;
uint32 OAD;
uint32 i, num;

	if(*p++ != GET_Response)
	{
		return len;
	}
	choice = *p++;
	if(choice == 1)
	{
		Trace("_recv_698_up_apdu_get_eng_comb : choice error!");
		return len;
	}
	else
	{
		p += 1;		//PIID
		p += gdw698Buf_Num(p, &num, TD12);
		for(i=0;i<num;i++)
		{
			p += gdw698buf_OAD(p, &OAD, TD12);
			choice = *p++;
			if(choice == 1)
			{	/* 有数据 */
				recv_rn2026_comb_eng_data(OAD, p);
				p += objGetDataLen(p[0], &p[1], MAX_NUM_NEST) + 1;
			}
			else//跳过错误码
				p++;
		}
		return (uint16)(p - (uint8 *)pDat);
	}
}

/*	获取电能量数据(扩展) */
static uint16 _make_698_down_apdu_get_eng_extend_1(HPARA pDat)
{
const uint32 OAD_list[]={
	OAD_G_H_APPARENT_POS		,
	OAD_G_H_APPARENT_POS_A		,
	OAD_G_H_APPARENT_POS_B		,
	OAD_G_H_APPARENT_POS_C		,
	OAD_G_H_APPARENT_NEG		,
	OAD_G_H_APPARENT_NEG_A		,
	OAD_G_H_APPARENT_NEG_B		,
	OAD_G_H_APPARENT_NEG_C		,
	};
uint8 *p = (uint8 *)pDat;
uint8 i;
uint8 num;

	*p++ = GET_Request;
	*p++ = 2;				//设置多个对象
	*p++ = 0; //PIID
	num = ArraySize(OAD_list);
	*p++ = num;
	for(i=0;i<num;i++)
	{
		p += gdw698buf_OAD(p, (uint32 *)&OAD_list[i] , TD21);
	}
	return (uint16)(p - (uint8 *)pDat);
}

static uint16 _make_698_down_apdu_get_eng_extend_2(HPARA pDat)
{
const uint32 OAD_list[]={
	OAD_G_H_BASE_ACTIVE_POS		,
	OAD_G_H_BASE_ACTIVE_POS_A 	,
	OAD_G_H_BASE_ACTIVE_POS_B 	,
	OAD_G_H_BASE_ACTIVE_POS_C 	,
	OAD_G_H_BASE_ACTIVE_NEG		,
	OAD_G_H_BASE_ACTIVE_NEG_A 	,
	OAD_G_H_BASE_ACTIVE_NEG_B 	,
	OAD_G_H_BASE_ACTIVE_NEG_C 	,
	};
uint8 *p = (uint8 *)pDat;
uint8 i;
uint8 num;

	*p++ = GET_Request;
	*p++ = 2;				//设置多个对象
	*p++ = 0; //PIID
	num = ArraySize(OAD_list);
	*p++ = num;
	for(i=0;i<num;i++)
	{
		p += gdw698buf_OAD(p, (uint32 *)&OAD_list[i] , TD21);
	}
	return (uint16)(p - (uint8 *)pDat);
}

static uint16 _make_698_down_apdu_get_eng_extend_3(HPARA pDat)
{
const uint32 OAD_list[]={
	OAD_G_H_HARM_ACTIVE_POS		,
	OAD_G_H_HARM_ACTIVE_POS_A 	,
	OAD_G_H_HARM_ACTIVE_POS_B 	,
	OAD_G_H_HARM_ACTIVE_POS_C 	,
	OAD_G_H_HARM_ACTIVE_NEG		,
	OAD_G_H_HARM_ACTIVE_NEG_A 	,
	OAD_G_H_HARM_ACTIVE_NEG_B 	,
	OAD_G_H_HARM_ACTIVE_NEG_C 	,
	};
uint8 *p = (uint8 *)pDat;
uint8 i;
uint8 num;

	*p++ = GET_Request;
	*p++ = 2;				//设置多个对象
	*p++ = 0; //PIID
	num = ArraySize(OAD_list);
	*p++ = num;
	for(i=0;i<num;i++)
	{
		p += gdw698buf_OAD(p, (uint32 *)&OAD_list[i] , TD21);
	}
	return (uint16)(p - (uint8 *)pDat);
}

static uint16 _recv_698_up_apdu_get_eng_extend(HPARA pDat, uint16 len)
{
uint8 *p = (uint8 *)pDat;
uint8 choice;
uint32 OAD;
uint32 i, num;

	if(*p++ != GET_Response)
	{
		return len;
	}
	choice = *p++;
	if(choice == 1)
	{
		Trace("_recv_698_up_apdu_get_eng_extend : choice error!");
		return len;
	}
	else
	{
		p += 1;		//PIID
		p += gdw698Buf_Num(p, &num, TD12);
		for(i=0;i<num;i++)
		{
			p += gdw698buf_OAD(p, &OAD, TD12);
			choice = *p++;
			if(choice == 1)
			{	/* 有数据 */
				recv_rn2026_extend_eng_data(OAD, p);
				p += objGetDataLen(p[0], &p[1], MAX_NUM_NEST) + 1;
			}
			else//跳过错误码
				p++;
		}
		return (uint16)(p - (uint8 *)pDat);
	}
}

//同步计量参数,只有stAmr/puAmr设置时才同步,开机不同步
static uint16 _make_698_down_apdu_set_para_measure(HPARA pDat)
{
uint8 *p = (uint8 *)pDat;
uint8 *pBuf=p;
uint8 i,j;
uint8 oadNum=0;
uint16 OI;
uint32 oadd,tmpOAD;
TMeterPara *pPara=pGetPara();

	*p++ = SET_Request;
	*p++ = 2;
	*p++ = 0;
	*p++ = 0;

	for(j=0;j<ArraySize(sync_oadArray);j++)
	{//先同步400C, 包括了时区时段,必须在4017前面,不可颠倒
		if((pPara->dwSyncFlag&(1<<j)) && (sync_oadArray[j]==OI_G_TIMEZONE_NUM))
		{
			pPara->dwSyncFlag &= ~(1<<j);
			oadd = MAKE_OAD(sync_oadArray[j],0x02,0x00);
			p += gdw698buf_OAD(p,&oadd,TD21);
			oadNum++;
			*p++= dt_structure;
			*p++= 5;
			*p++= dt_unsigned;
			*p++= pPara->periodPara.yPeriod;
			*p++= dt_unsigned;
			*p++= pPara->periodPara.dPeriodMet;
			*p++= dt_unsigned;
			*p++= pPara->periodPara.dPeriod;
			*p++= dt_unsigned;
			*p++= pPara->periodPara.rate;
			*p++= dt_unsigned;
			*p++= pPara->periodPara.pubHoliday;

		}
	}
	for(j=0;(j<8)&&(j<pPara->dayPeriodCfg_back.nNum);j++)
	{
		if(pPara->dwSyncFlag2&(1<<j))
		{
			pPara->dwSyncFlag2 &= ~(1<<j);
			if(pPara->dayPeriodCfg_back.dPeriod[j].nNum)
			{
				tmpOAD = (OAD_G_DAYTI_LIST_RES+j+1);
				p += gdw698buf_OAD(p,&tmpOAD,TD21);
				*p++ = dt_array;
				*p++ = (uint8)pPara->dayPeriodCfg_back.dPeriod[j].nNum;
				for(i=0;(i<(uint8)(pPara->dayPeriodCfg_back.dPeriod[j].nNum)) && (i < ArraySize(pPara->dayPeriodCfg_back.dPeriod[j].period));i++)
				{
					*p++ = dt_structure;
					*p++ = 3;
					*p++= dt_unsigned;
					*p++= pPara->dayPeriodCfg_back.dPeriod[j].period[i].hour;
					*p++= dt_unsigned;
					*p++= pPara->dayPeriodCfg_back.dPeriod[j].period[i].min;
					*p++= dt_unsigned;
					*p++= pPara->dayPeriodCfg_back.dPeriod[j].period[i].rateNO;
				}
				oadNum++;
				if(oadNum >= 5)
					break;
			}
		}
	}
	if(oadNum==0)
	{
		for(j=0;j<ArraySize(sync_oadArray);j++)
		{
			if(pPara->dwSyncFlag&(1<<j))
			{
				pPara->dwSyncFlag &= ~(1<<j);
				OI = sync_oadArray[j];
				if (OI == OI_G_EVT_U_DOWN)
					oadd = MAKE_OAD(OI,0x05,0x00);
				else if (OI == OI_G_EVT_U_UP)
					oadd = MAKE_OAD(OI,0x05,0x00);
				else if (OI == OI_G_EVT_U_BREAK)
					oadd = MAKE_OAD(OI,0x05,0x00);
				else if (OI == OI_USR_U_LAG)
					oadd = MAKE_OAD(OI,0x05,0x00);
				else
					oadd = MAKE_OAD(OI,0x02,0x00);
				if((oadd!=OAD_G_DAYTI_LIST_RES)&&(oadd != OAD_G_TIMEZONE_NUM))
				{
					p += gdw698buf_OAD(p,&oadd,TD21);
					oadNum++;
				}
				switch(OI)
				{
				case OI_G_DEMAND_PERIOD:
					*p++ = dt_unsigned;
					p += gdw698Buf_unsigned(p,&pPara->DemandPeriod,TD21);
					break;
				case OI_G_DEMAND_SLIP_MINUTEs:
					*p++ = dt_unsigned;
					p += gdw698Buf_unsigned(p,&pPara->DemandControl,TD21);
					break;
				case OI_G_TWO_DAYTI_SW_TIM:
					*p++ = dt_datetime_s;
					p += (uint8)gdw698buf_DATETIME_S(p,&pPara->TwoDayTimSegSwTimeBak,TD21);
					memset(&pPara->TwoDayTimSegSwTimeBak,0,sizeof(OOP_DATETIME_S_T));
					break;
				case OI_G_TWO_TIMEZONE_SW_TIM:
					*p++ = dt_datetime_s;
					p += (uint8)gdw698buf_DATETIME_S(p,&pPara->TwoTimeAreaSwTimeBak,TD21);
					memset(&pPara->TwoTimeAreaSwTimeBak,0,sizeof(OOP_DATETIME_S_T));
					break;
				case OI_G_TIMEZONE_LIST_RES:
					*p++ = dt_array;
					*p++ = (int8)pPara->zoneCfg_back.nNum;
					for(i=0;(i<(uint8)(pPara->zoneCfg_back.nNum)) && (i < ArraySize(pPara->zoneCfg_back.period));i++)
					{
						*p++ = dt_structure;
						*p++ = 3;
						*p++ = dt_unsigned;
						*p++ = pPara->zoneCfg_back.period[i].mon;
						*p++ = dt_unsigned;
						*p++ = pPara->zoneCfg_back.period[i].day;
						*p++ = dt_unsigned;
						*p++ = pPara->zoneCfg_back.period[i].meterNum;
					}
					break;
				case OI_G_P_CTRL_WORD:
					*p++= dt_bit_string;
					*p++= 8;
					p	+= gdw698buf_Bit8Str(p,&pPara->PControl,TD21);
					break;
				case OI_G_Q_CTRL_WORD_1:
					*p++= dt_bit_string;
					*p++= 8;
					p	+= gdw698buf_Bit8Str(p,&pPara->QControl[0],TD21);
					break;
				case OI_G_Q_CTRL_WORD_2:
					*p++= dt_bit_string;
					*p++= 8;
					p += gdw698buf_Bit8Str(p,&pPara->QControl[1],TD21);
					break;
				case OI_G_WEEKHOLIDAY_SPWORD:
					*p++ = dt_bit_string;
					*p++ = 8;
					p+= gdw698buf_Bit8Str(p,&pPara->sunny,TD21);
					break;
				case OI_G_EVT_U_DOWN:
					*p++ = dt_structure;
					*p++ = 2;
					*p++ = dt_long_unsigned;
					p += gdw698Buf_long_unsigned(p,&pPara->VolDownPara.Value,TD21);
					*p++ = dt_long_unsigned;
					p += gdw698Buf_long_unsigned(p,&pPara->VolDownPara.Dealy,TD21);
					break;
				case OI_G_EVT_U_UP:
					*p++ = dt_structure;
					*p++ = 2;
					*p++ = dt_long_unsigned;
					p += gdw698Buf_long_unsigned(p,&pPara->VolUpPara.Value,TD21);
					*p++ = dt_long_unsigned;
					p += gdw698Buf_long_unsigned(p,&pPara->VolUpPara.Dealy,TD21);
					break;
				case OI_G_EVT_U_BREAK:
					*p++ = dt_structure;
					*p++ = 2;
					*p++ = dt_long_unsigned;
					p += gdw698Buf_long_unsigned(p,&pPara->VolBreakPara.Value,TD21);
					*p++ = dt_long_unsigned;
					p += gdw698Buf_long_unsigned(p,&pPara->VolBreakPara.Dealy,TD21);
					break;
				case OI_USR_U_LAG:
					*p++ = dt_structure;
					*p++ = 2;
					*p++ = dt_long_unsigned;
					p += gdw698Buf_long_unsigned(p,&pPara->VolLagPara.Value,TD21);
					*p++ = dt_long_unsigned;
					p += gdw698Buf_long_unsigned(p,&pPara->VolLagPara.Dealy,TD21);
					break;
				case OI_USR_FAULT_DT:
					*p++ = dt_unsigned;
					p += gdw698Buf_unsigned(p,&pPara->FaultRecPara.DealyTime,TD21);
					break;
				case OI_USR_FAULT_OWT:
					*p++ = dt_unsigned;
					p += gdw698Buf_unsigned(p,&pPara->FaultRecPara.OccWaveTime,TD21);
					break;
				case OI_USR_FAULT_RWT:
					*p++ = dt_unsigned;
					p += gdw698Buf_unsigned(p,&pPara->FaultRecPara.RecWaveTime,TD21);
					break;
				case OI_USR_FAULT_OVT:
					*p++ = dt_unsigned;
					p += gdw698Buf_unsigned(p,&pPara->FaultRecPara.OccValidTime,TD21);
					break;
				case OI_USR_FAULT_RVT:
					*p++ = dt_unsigned;
					p += gdw698Buf_unsigned(p,&pPara->FaultRecPara.RecValidTime,TD21);
					break;
				default:
					break;
				}
			}
			//1次最多5个
			if(oadNum >= 5)
				break;
		}
	}
	if(oadNum == 0)
	{
		pPara->dwSyncFlag	= 0;
		pPara->dwSyncFlag2	= 0;
		return 0;
	}
	pBuf[3] = oadNum;

	return (uint16)(p - (uint8 *)pDat);
}

//同步计量参数,只有stAmr/puAmr设置时才同步,开机不同步
static uint16 _make_698_down_apdu_set_para_measure2026(HPARA pDat)
{
uint8 *p = (uint8 *)pDat;
uint8 *pBuf=p;
uint8 i,j;
uint8 oadNum=0;
uint32 tmpOAD;
TMeterPara *pPara=pGetPara();

	*p++ = SET_Request;
	*p++ = 2;
	*p++ = 0;
	*p++ = 0;
	if(pPara->dwSyncFlag3)
	{
		pPara->dwSyncFlag3 = 0;
		j	= 0;
		if(pPara->dayPeriodCfg.dPeriod[0].nNum)
		{
			tmpOAD = OAD_G_DAYTI_LIST_NOW;
			p += gdw698buf_OAD(p,&tmpOAD,TD21);
			*p++ = dt_array;
			*p++ = 1;
			*p++ = dt_array;
			*p++ = (uint8)pPara->dayPeriodCfg.dPeriod[j].nNum;
			for(i=0;(i<(uint8)(pPara->dayPeriodCfg.dPeriod[j].nNum)) && (i < ArraySize(pPara->dayPeriodCfg.dPeriod[j].period));i++)
			{
				*p++ = dt_structure;
				*p++ = 3;
				*p++= dt_unsigned;
				*p++= pPara->dayPeriodCfg.dPeriod[j].period[i].hour;
				*p++= dt_unsigned;
				*p++= pPara->dayPeriodCfg.dPeriod[j].period[i].min;
				*p++= dt_unsigned;
				*p++= pPara->dayPeriodCfg.dPeriod[j].period[i].rateNO;
			}
			oadNum++;
		}
	}
	if(oadNum == 0)
	{
		pPara->dwSyncFlag3	= 0;
		return 0;
	}
	pBuf[3] = oadNum;
	return (uint16)(p - (uint8 *)pDat);
}

static uint16 _recv_698_up_apdu_set_para_measure(HPARA pDat, uint16 len)
{
uint8 *p = (uint8 *)pDat;
uint32 OAD;
uint8 i, num;

	if(*p++ != SET_Response)
	{
		return len;
	}
	if(*p++ == 1)
	{
		p += 1;
		p += gdw698buf_OAD(p, &OAD, TD12);
		if(*p == dar_success)
			Trace("set_para_measure [%08x] OK!", OAD);
		else
			Trace("set_para_measure failed! [%08x] dar = %d", OAD, *p);
	}
	else
	{
		p += 1;
		num = *p++;
		for(i=0;i<num;i++)
		{
			p += gdw698buf_OAD(p, &OAD, TD12);
			if(*p == dar_success)
				Trace("set_para_measure [%08x] OK!", OAD);
			else
				Trace("set_para_measure failed! [%08x] dar = %d", OAD, *p);
			p++;
		}
	}
	return (uint16)(p - (uint8 *)pDat);
}

static uint16 _make_698_down_apdu_set_para_topo(HPARA pDat)
{
	uint8 *p = (uint8 *)pDat;
	uint32 OAD = 0x4E060400;
	TMeterPara *pPara=pGetPara();

	*p++ = SET_Request;
	*p++ = 1;
	*p++ = 0; //PIID
	p += gdw698buf_OAD(p, &OAD, TD21);
	*p++ = dt_structure;
	*p++ = 6;
	*p++ = dt_long_unsigned;
	p += gdw698Buf_long_unsigned(p,&pPara->TopoFeaturePara.bitWidth,TD21);
	*p++ = dt_long_unsigned;
	p += gdw698Buf_long_unsigned(p,&pPara->TopoFeaturePara.pulseWidth_H,TD21);
	*p++ = dt_long_unsigned;
	p += gdw698Buf_long_unsigned(p,&pPara->TopoFeaturePara.pulseWidth_L,TD21);

	*p++ = dt_bit_string;
	*p++ = pPara->TopoFeaturePara.dataInfo.nNum*8;
	memcpy(p,pPara->TopoFeaturePara.dataInfo.nValue,pPara->TopoFeaturePara.dataInfo.nNum);
	p += pPara->TopoFeaturePara.dataInfo.nNum;

	*p++ = dt_double_long_unsigned;
	p += gdw698Buf_double_long_unsigned(p,&pPara->TopoFeaturePara.freq,TD21);

	*p++ = dt_octet_str;
	p += (WORD)gdw698Buf_Num(p,&pPara->TopoFeaturePara.infoEx.nNum,TD21);
	memcpy(p,pPara->TopoFeaturePara.infoEx.value,pPara->TopoFeaturePara.infoEx.nNum);
	p += pPara->TopoFeaturePara.infoEx.nNum;

	return (uint16)(p - (uint8 *)pDat);
}

static uint16 _recv_698_up_apdu_set_para_topo(HPARA pDat, uint16 len)
{
	uint8 *p = (uint8 *)pDat;
	uint32 oad;

	if(*p++ != SET_Response)
	{
		return len;
	}
	if(*p++ == 1)
	{
		p += 1;
		p += gdw698buf_OAD(p, &oad, TD12);
		if(*p == dar_success)
		{
			printf("set topo para ok\n");
			Trace("set_para_topo [%08x] OK!", oad);
		}
		else
		{
			Trace("set_para_topo failed! [%08x] dar = %d", oad, *p);
		}
		return (uint16)(p - (uint8 *)pDat);
	}
	else
		return len;
}

static uint16 _make_698_down_apdu_clr_topo_info(HPARA pDat)
{
	uint8 *p = (uint8 *)pDat;
	uint32 OAD = 0x4E078100;

	*p++ = ACTION_Request;
	*p++ = 1;
	*p++ = 0; //PIID
	p += gdw698buf_OAD(p, &OAD , TD21);
	*p++ = 0;

	return (uint16)(p - (uint8 *)pDat);
}

static uint16 _recv_698_up_apdu_clr_topo_info(HPARA pDat, uint16 len)
{
	uint8 *p = (uint8 *)pDat;
	uint32 oad;
	uint8 choice;

	if(*p++ != ACTION_Response)
	{
		return len;
	}
	choice = *p++;
	if(choice != 1)
	{
		Trace("_recv_698_up_apdu_clr_topo_info : choice error!");
		return len;
	}
	else
	{
		p += 1;		//PIID
		p += gdw698buf_OAD(p, &oad, TD12);
		if(oad != 0x4E078100)
		{
			return len;
		}
		if(*p++ != dar_success)
			return len;
		printf("clear topo info ok\n");
		return (uint16)(p - (uint8 *)pDat);;
	}
}

static uint16 _make_698_down_apdu_get_topo_info(HPARA pDat)
{
	uint32 OAD=0x4E080200;
	uint8 *p = (uint8 *)pDat;

	*p++ = GET_Request;
	*p++ = 1;
	*p++ = 0; //PIID
	p += gdw698buf_OAD(p, &OAD , TD21);
	return (uint16)(p - (uint8 *)pDat);
}

static uint16 _recv_698_up_apdu_get_topo_info(HPARA pDat, uint16 len)
{
	uint8 *p = (uint8 *)pDat,*pTmp;
	uint8 choice,byLen=0;
	uint32 OAD,num;
	OOP_TOPO_INFO_T para;
	OOP_EVENT_T Event698={0};

	if(*p++ != GET_Response)
	{
		return len;
	}
	if(*p++ != 1)
	{//是否有数据
		return len;
	}
	p += 1;		//PIID
	p += gdw698buf_OAD(p, &OAD, TD12);
	if(OAD != 0x4E080200)
		return len;

	choice = *p++;
	if(choice == 1)
	{
		pTmp = p;	//记录识别结果位置，方便事件写入
		if((p[0] != dt_structure)|| (p[1] != 7))
			return len;
		p += 2;
		if(*p++ != dt_datetime_s)
			return len;
		p += gdw698buf_DATETIME_S(p,&para.succTime,TD12);
		if(*p++ != dt_enum)
			return len;
		para.phase = *p++;

		if(*p++ != dt_double_long)
			return len;
		p += gdw698Buf_double_long(p,&para.signalDBM_1,TD12);
		if(*p++ != dt_double_long)
			return len;
		p += gdw698Buf_double_long(p,&para.signalDBM_2,TD12);
		if(*p++ != dt_double_long)
			return len;
		p += gdw698Buf_double_long(p,&para.noise,TD12);

		if(*p++ != dt_bit_string)
			return len;
		para.dataInfo.nNum = *p++;
		memcpy(para.dataInfo.nValue,p,(para.dataInfo.nNum+7)/8);
		p += (para.dataInfo.nNum+7)/8;

		if(*p++ != dt_octet_str)
			return len;
		para.infoEx.nNum = *p++;
		memcpy(para.infoEx.value,p,para.infoEx.nNum);
		p += para.infoEx.nNum;

		num = gdw698_get_storage_num(0x4e080200)+1;	//获取当前的条数

		Trace("record 4E08=%d\n",num);

		////Dbase_WriteNormal(0,num,0x4e080200,&para,sizeof(OOP_TOPO_INFO_T));

		//写事件

		memcpy(&Event698.tmStart,&para.succTime,sizeof(OOP_DATETIME_S_T));
		memcpy(&Event698.tmEnd,&para.succTime,sizeof(OOP_DATETIME_S_T));

		Event698.data.cols.nNum = 1;
		Event698.data.cols.oad[0].value = 0x3E830206;
		Event698.data.buf[byLen++] = dt_array;
		Event698.data.buf[byLen++] = 1;
		memcpy(&Event698.data.buf[byLen],pTmp,(uint8)(p-pTmp));
		byLen += (uint8)(p-pTmp);
		Event698.data.idLen[0] = byLen;
		Event698.data.len	   = byLen;

		//GetSysCfgTSA(&Event698.source.add);	//暂时填NULL

		//WriteEvent(0,0x3E030200,&Event698); //生产特征电流识别事件
		return (uint16)(p - (uint8 *)pDat);
	}
	else
		return len;
}

/*	打包头尾(JC 698规约) */
static BOOL PackHeadAndTail_jc698(uint8 *apdu, uint16 apdulen, uint8 *out, uint16 *outlen)
{
	uint8 *p = out;
	uint16 length;
	uint16 fcs;
	const uint8 My698addr[7] = {0x45, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA};
	if((apdu == NULL)||(apdulen == 0)||(out == NULL)||(outlen == NULL))
	{
		return FALSE;
	}
	/* 起始字节 */
	*p++ = 0x68;
	/* 长度域 */
	length = apdulen + 9 + sizeof(My698addr);
	*p++ = LOBYTE(length);
	*p++ = HIBYTE(length);
	*p++ = 0x43;	/* 来自主站不分帧 */
	memcpy(p, My698addr, sizeof(My698addr));
	p += sizeof(My698addr);
	*p++ = 0x00;	/* 客户机地址CA=0x00 */
	fcs = fcs16((out + 1), (uint16)((p - out) - 1));
	*p++ = LOBYTE(fcs);
	*p++ = HIBYTE(fcs);
	memcpy(p, apdu, apdulen);
	p+= apdulen;
	*p++ = 0x00;		/* 无时间标签 */
	fcs = fcs16(out + 1, (uint16)((p - out) - 1));
	*p++ = LOBYTE(fcs);
	*p++ = HIBYTE(fcs);
	*p++ = 0x16;

	*outlen = (uint16)(p - out);
	return TRUE;
}

/*
	检索出一帧合法的交采规约帧
*/
static BOOL SearchOneVaildFrame_jc698(uint8 *pDat, uint16 datalen, uint16 *frame_offset, uint16 *frame_max, uint16 *apdu_offset, uint16 *apdu_len)
{
	uint8 *end = pDat + datalen;
	uint8 *p = pDat;
	uint8 *apdu;
	uint8 *pFcs;
	uint16 left = (uint16)(end - p);
	uint16 length;
	uint8 addrlen;
	uint32 index;

	if(p == NULL)
	{
		return FALSE;
	}
	while(1)
	{
		//找0x68报文头
		index =  SearchHead1(p, left,0,0x68);
		//判断报文头加上长度的两个字节是否越限
		if(((uint32)p + index + 2)>= (uint32)end)
		{
			return FALSE;
		}
		p += index;
		left = (uint16)(end - p);
		length = MW(p[G698_INDEX_LEN_H], p[G698_INDEX_LEN_L]);
		/* 判断长度是否超过缓冲区结尾 */
// 		if(length>1000)
// 			return FALSE;
		if((uint32)p + length + 2 >= (uint32)end)
		{
			p += 1;
			left--;
			continue;
		}
		/* 判0x16 */
		if(p[length + 1] != 0x16)
		{
			p += 1;
			left--;
			continue;
		}
		addrlen = (p[G698_INDEX_ADDRINFO] & 0xF) + 1;
		/* 判第1个FCS */
		pFcs = &p[G698_INDEX_ADDR_START + addrlen + 1];
		if(fcs16(&p[1], (uint16)(addrlen + 5)) != MW(pFcs[1], pFcs[0]))
		{
			p += 1;
			left--;
			continue;
		}
		/* 判第2个FCS */
		pFcs = &p[length - 1];
		if(fcs16(&p[1], (uint16)(length - 2)) != MW(pFcs[1], pFcs[0]))
		{
			p += 1;
			left--;
			continue;
		}

		apdu = &p[G698_INDEX_ADDR_START + addrlen + 3];
		*frame_offset = (uint16)(p - pDat);
		*frame_max = length + 2;
		*apdu_offset = (uint16)(apdu - pDat);
		*apdu_len = (uint16)(pFcs - apdu);
		return TRUE;
	}
}

//存储谐波数据
static uint32 harm_data[FFT_LEN][Channel_MAX+1]={0};
static uint8 spi_rx[8*1024];
static void _double_chip_comm(void)
{//双芯通信
TMcj698_spi *pApp=(TMcj698_spi *)os_GethApp();
uint16 apdu_len,spi_tx_len,frame_offset,frame_max,apdu_offset,wMaxRxLen;
uint8 apdu[800],spi_tx[1024];
static uint8 read_num = 0;
static uint32 readOK=0;
//谐波缓存长度
uint32 harm_len;
uint8 harm_read_ok=TRUE;
uint8 meg645=TRUE;

	switch(pApp->byStep)
	{
	default:	pApp->byStep	 = 0;
	case 0:
		pApp->jc_tr.comwaitms = pApp->wFrameDelay_rated;
		if(GetDot(pApp->Flag,pApp->DotNo,JC_FLAG_MAX))
		{//重发检测
			if(pApp->byRetryCount >= pApp->byMaxRetryNum)
			{
				if(pApp->byInitTimeFromMCU || (pApp->DotNo != JC_FLAG_GET_TIME))//没有初始化时间时不能清时间点!!!
					ClearDot(pApp->Flag,pApp->DotNo,JC_FLAG_MAX);
				pApp->byRetryCount	= 0;
			}
			pApp->byRetryCount++;
		}
		pApp->byMaxRetryNum	= 1;
		//透传
		if(gSpiPassThrough->bDownFlag)
		{//有直接透传底层MCU的数据
			//判断是否为打开厂内模式
			uint16 index = (int16)SearchHead1(gSpiPassThrough->pDownBuffer,sizeof(gSpiPassThrough->pDownBuffer),0,0x68);
		#if(JC_TYPE == 0x6025)
			{
				if((index + 13) < sizeof(spi_rx))
				{//22规范终端(集中器\专变)打开厂内模式
					if((gSpiPassThrough->pDownBuffer[index + 9] == 0x15) && (gSpiPassThrough->pDownBuffer[index + 10] == 0x0E)
						&& (gSpiPassThrough->pDownBuffer[index + 11] == 0x12) && (gSpiPassThrough->pDownBuffer[index + 12] == 0x12))
						gSpiPassThrough->bInFactory = TRUE;
				}
			}
		#else
			if((index + 19) < sizeof(spi_rx))
			{//能源控制器
				if((gSpiPassThrough->pDownBuffer[index + 17] == 0xdf) && (gSpiPassThrough->pDownBuffer[index + 18] == 0x05))
					gSpiPassThrough->bInFactory = TRUE;
			}
		#endif
			if(IsInWatching(PORT_MCJ))
				WriteTxWatch(gSpiPassThrough->pDownBuffer,gSpiPassThrough->wDownLen,"tc");
//			TraceHex("tctx:",gSpiPassThrough->pDownBuffer,gSpiPassThrough->wDownLen);
			//透传报文
			if(jcSpiBus_Tx(gSpiPassThrough->pDownBuffer, gSpiPassThrough->wDownLen))
			{
				pApp->dwOldTxTime	= pApp->dwRunCount;
				pApp->byStep++;
				gSpiPassThrough->bDownFlag	= FALSE;
				gSpiPassThrough->bUpFlag	= TRUE;
				break;
			}
			else
			{
				gSpiPassThrough->bDownFlag	= FALSE;
				gSpiPassThrough->bUpFlag	= FALSE;
				gSpiPassThrough->wDownLen	= 0;
				gSpiPassThrough->byTranStep	= 2;
			}
		}
		if(GetDot(pApp->Flag,JC_FLAG_SET_TIME,JC_FLAG_MAX))
		{//30分钟执行一次的
			pApp->DotNo	= JC_FLAG_SET_TIME;
			pApp->jc_tr.pMakeApduDown = _make_698_down_apdu_set_time;
			pApp->jc_tr.comwaitms	+= 60;
			pApp->jc_tr.pProApduUp	= _recv_698_up_apdu_set_time;
			pApp->byMaxRetryNum		= 2;
		}
		else if(GetDot(pApp->Flag,JC_FLAG_GET_TIME,JC_FLAG_MAX))
		{//读取时间
			pApp->DotNo	= JC_FLAG_GET_TIME;
			pApp->jc_tr.pMakeApduDown = _make_698_down_apdu_get_time;
			pApp->jc_tr.pProApduUp	= _recv_698_up_apdu_get_time;
		}
		else if(GetDot(pApp->Flag,JC_FLAG_SET_PLUSE,JC_FLAG_MAX))
		{//南网脉冲模式
			pApp->DotNo	= JC_FLAG_SET_PLUSE;
			pApp->jc_tr.pMakeApduDown = _make_698_down_apdu_set_pluse;
			pApp->jc_tr.pProApduUp	= _recv_698_up_apdu_set_pluse;
		}
		else if(GetDot(pApp->Flag,JC_FLAG_GET_METER_MODE,JC_FLAG_MAX))
		{//30分钟执行一次的
			pApp->DotNo	= JC_FLAG_GET_METER_MODE;
			pApp->jc_tr.pMakeApduDown = _make_698_down_apdu_get_MeterMode;
			pApp->jc_tr.pProApduUp	= _recv_698_up_apdu_get_MeterMode;
		}
		else if(GetDot(pApp->Flag,JC_FLAG_CLR_ENERGY,JC_FLAG_MAX))
		{//清电能
			pApp->DotNo	= JC_FLAG_CLR_ENERGY;
			pApp->jc_tr.pMakeApduDown = _make_698_down_apdu_clr_eng;
			pApp->jc_tr.pProApduUp = _recv_698_up_apdu_clr_eng;
		}
		else if(GetDot(pApp->Flag,JC_FLAG_GET_PARA_BASE,JC_FLAG_MAX))
		{//开机读取的参数
			pApp->DotNo	= JC_FLAG_GET_PARA_BASE;
			pApp->jc_tr.pMakeApduDown = _make_698_down_apdu_get_base_para;
			pApp->jc_tr.comwaitms	+= 60;
			pApp->jc_tr.pProApduUp	= _recv_698_up_apdu_get_base_para;
			pApp->byMaxRetryNum		= 9;
		}
		else if(GetDot(pApp->Flag,JC_FLAG_SET_PARA_MEASURE,JC_FLAG_MAX))
		{//同步计量参数
			pApp->DotNo	= JC_FLAG_SET_PARA_MEASURE;
			pApp->jc_tr.pMakeApduDown = _make_698_down_apdu_set_para_measure;
			pApp->jc_tr.comwaitms	+= 60;
		#if(JC_TYPE == 0x6025)
			{
				pApp->jc_tr.comwaitms	+= 2000;
			}
		#endif
			pApp->jc_tr.pProApduUp	= _recv_698_up_apdu_set_para_measure;
			pApp->byMaxRetryNum		= 9;
		}
		else if(GetDot(pApp->Flag,JC_FLAG_SET_PARA_MEASURE2026,JC_FLAG_MAX))
		{//同步计量参数2026只能设置当前套
			pApp->DotNo	= JC_FLAG_SET_PARA_MEASURE2026;
			pApp->jc_tr.pMakeApduDown = _make_698_down_apdu_set_para_measure2026;
			pApp->jc_tr.comwaitms	+= 80;
			pApp->jc_tr.pProApduUp	= _recv_698_up_apdu_set_para_measure;
			pApp->byMaxRetryNum		= 3;
		}
		else if(GetDot(pApp->Flag,JC_FLAG_SET_PARA_TOPO,JC_FLAG_MAX))
		{//同步特征电流发送参数
			pApp->DotNo	= JC_FLAG_SET_PARA_TOPO;
			pApp->jc_tr.pMakeApduDown = _make_698_down_apdu_set_para_topo;
			pApp->jc_tr.comwaitms	+= 60;
			pApp->jc_tr.pProApduUp	= _recv_698_up_apdu_set_para_topo;
			pApp->byMaxRetryNum		= 3;
		}
		else if(GetDot(pApp->Flag,JC_FLAG_CLR_TOPO_INFO,JC_FLAG_MAX))
		{//清空特征电流识别结果
			pApp->DotNo	= JC_FLAG_CLR_TOPO_INFO;
			pApp->jc_tr.pMakeApduDown = _make_698_down_apdu_clr_topo_info;
			pApp->jc_tr.comwaitms	+= 60;
			pApp->jc_tr.pProApduUp	= _recv_698_up_apdu_clr_topo_info;
			pApp->byMaxRetryNum		= 3;
		}
		else if (GetDot(pApp->Flag,JC_FLAG_GET_SAMPLE_RATES,JC_FLAG_MAX))
		{
			pApp->DotNo	= JC_FLAG_GET_SAMPLE_RATES;
			pApp->jc_tr.pMakeApduDown = _make_698_down_apdu_get_SampleRates;
			pApp->jc_tr.pProApduUp	= _recv_698_up_apdu_get_SampleRates;
		}
		else if(GetDot(pApp->Flag,JC_FLAG_GET_TOPO_INFO,JC_FLAG_MAX))
		{//获取特征电流识别结果
			pApp->DotNo	= JC_FLAG_GET_TOPO_INFO;
			pApp->jc_tr.pMakeApduDown = _make_698_down_apdu_get_topo_info;
			pApp->jc_tr.pProApduUp	= _recv_698_up_apdu_get_topo_info;
		}
		else if(GetDot(pApp->Flag,JC_FLAG_GET_MMXU,JC_FLAG_MAX))
		{
			pApp->DotNo	= JC_FLAG_GET_MMXU;
			pApp->jc_tr.pMakeApduDown = _make_698_down_apdu_get_mmxu;
			pApp->jc_tr.pProApduUp	= _recv_698_up_apdu_get_mmxu;
		}
		else if(GetDot(pApp->Flag,JC_FLAG_GET_ENG_NORMAL1,JC_FLAG_MAX))
		{
			pApp->DotNo	= JC_FLAG_GET_ENG_NORMAL1;
			pApp->jc_tr.pMakeApduDown = _make_698_down_apdu_get_eng_normal_1;
			pApp->jc_tr.pProApduUp = _recv_698_up_apdu_get_eng_normal;
		}
		else if(GetDot(pApp->Flag,JC_FLAG_GET_ENG_NORMAL2,JC_FLAG_MAX))
		{
			pApp->DotNo	= JC_FLAG_GET_ENG_NORMAL2;
			pApp->jc_tr.pMakeApduDown = _make_698_down_apdu_get_eng_normal_2;
			pApp->jc_tr.pProApduUp = _recv_698_up_apdu_get_eng_normal;
		}
		else if(GetDot(pApp->Flag,JC_FLAG_GET_ENG_NORMAL3,JC_FLAG_MAX))
		{
			pApp->DotNo	= JC_FLAG_GET_ENG_NORMAL3;
			pApp->jc_tr.pMakeApduDown = _make_698_down_apdu_get_eng_normal_3;
			pApp->jc_tr.pProApduUp = _recv_698_up_apdu_get_eng_normal;
		}
		else if(GetDot(pApp->Flag,JC_FLAG_GET_ENG_COMB,JC_FLAG_MAX))
		{
			pApp->DotNo	= JC_FLAG_GET_ENG_COMB;
			pApp->jc_tr.pMakeApduDown = _make_698_down_apdu_get_eng_comb;
			pApp->jc_tr.pProApduUp = _recv_698_up_apdu_get_eng_comb;
		}
		else if(GetDot(pApp->Flag,JC_FLAG_GET_ENG_EXTEND1,JC_FLAG_MAX))
		{
			pApp->DotNo	= JC_FLAG_GET_ENG_EXTEND1;
			pApp->jc_tr.pMakeApduDown = _make_698_down_apdu_get_eng_extend_1;
			pApp->jc_tr.pProApduUp = _recv_698_up_apdu_get_eng_extend;
		}
		else if(GetDot(pApp->Flag,JC_FLAG_GET_ENG_EXTEND2,JC_FLAG_MAX))
		{
			pApp->DotNo	= JC_FLAG_GET_ENG_EXTEND2;
			pApp->jc_tr.pMakeApduDown = _make_698_down_apdu_get_eng_extend_2;
			pApp->jc_tr.pProApduUp = _recv_698_up_apdu_get_eng_extend;
		}
		else if(GetDot(pApp->Flag,JC_FLAG_GET_ENG_EXTEND3,JC_FLAG_MAX))
		{
			pApp->DotNo	= JC_FLAG_GET_ENG_EXTEND3;
			pApp->jc_tr.pMakeApduDown = _make_698_down_apdu_get_eng_extend_3;
			pApp->jc_tr.pProApduUp = _recv_698_up_apdu_get_eng_extend;
		}
		else if( (gVars.byUser == MAR_FU_JIAN)&&(harm_new==TRUE) )
		{//福建添加谐波
			if(GetDot(pApp->Flag,JC_FLAG_GET_HARMWAVE,JC_FLAG_MAX))
			{//读谐波量
				pApp->DotNo = JC_FLAG_GET_HARMWAVE;
				pApp->jc_tr.pMakeApduDown = _make_645_down_apdu_get_harmwave;
			}
			else
			{
				SetDot(pApp->Flag, JC_FLAG_GET_HARMWAVE, JC_FLAG_MAX);
				break;
			}
		}
		else
		{
			if(GetDot(pApp->Flag,JC_FLAG_GET_HARMU,JC_FLAG_MAX))
			{
				pApp->DotNo	= JC_FLAG_GET_HARMU;
				pApp->jc_tr.pMakeApduDown = _make_698_down_apdu_get_harmU;
				pApp->jc_tr.pProApduUp = _recv_698_up_apdu_get_harmU;
			}
			else if(GetDot(pApp->Flag,JC_FLAG_GET_HARMI1,JC_FLAG_MAX))
			{
				pApp->DotNo	= JC_FLAG_GET_HARMI1;
				pApp->jc_tr.pMakeApduDown = _make_698_down_apdu_get_harmI1;
				pApp->jc_tr.pProApduUp = _recv_698_up_apdu_get_harmI1;
			}
			else if(GetDot(pApp->Flag,JC_FLAG_GET_HARMI2,JC_FLAG_MAX))
			{
				pApp->DotNo	= JC_FLAG_GET_HARMI2;
				pApp->jc_tr.pMakeApduDown = _make_698_down_apdu_get_harmI2;
				pApp->jc_tr.pProApduUp = _recv_698_up_apdu_get_harmI2;
			}
			else if(GetDot(pApp->Flag,JC_FLAG_GET_HARMP,JC_FLAG_MAX))
			{
				pApp->DotNo	= JC_FLAG_GET_HARMP;
				pApp->jc_tr.pMakeApduDown = _make_698_down_apdu_get_harmP;
				pApp->jc_tr.pProApduUp = _recv_698_up_apdu_get_harmP;
			}
			else if(GetDot(pApp->Flag,JC_FLAG_GET_HARM_ANG,JC_FLAG_MAX))
			{
				pApp->DotNo	= JC_FLAG_GET_HARM_ANG;
				pApp->jc_tr.pMakeApduDown = _make_698_down_apdu_get_harm_ang;
				pApp->jc_tr.pProApduUp = _recv_698_up_apdu_get_harm_ang;
			}
			else if (GetDot(pApp->Flag,JC_FLAG_GET_FLICKER,JC_FLAG_MAX))
			{
				pApp->DotNo	= JC_FLAG_GET_FLICKER;
				pApp->jc_tr.pMakeApduDown = _make_698_down_apdu_get_Flicker;
				pApp->jc_tr.pProApduUp = _recv_698_up_apdu_get_Flicker;
			}
			else if (GetDot(pApp->Flag,JC_FLAG_GET_QUALITY,JC_FLAG_MAX))
			{
				pApp->DotNo	= JC_FLAG_GET_QUALITY;
				pApp->jc_tr.pMakeApduDown = _make_698_down_apdu_get_Quality;
				pApp->jc_tr.pProApduUp = _recv_698_up_apdu_get_Quality;
			}
			else
			{
				if(gVars.jcInitOK)
				{//只有初始化后才可以抄读
					SetDot(pApp->Flag, JC_FLAG_GET_HARMU, JC_FLAG_MAX);
					SetDot(pApp->Flag, JC_FLAG_GET_HARMI1, JC_FLAG_MAX);
					SetDot(pApp->Flag, JC_FLAG_GET_HARMI2, JC_FLAG_MAX);
					SetDot(pApp->Flag, JC_FLAG_GET_HARMP, JC_FLAG_MAX);
					SetDot(pApp->Flag, JC_FLAG_GET_HARM_ANG, JC_FLAG_MAX);
					SetDot(pApp->Flag, JC_FLAG_GET_ENG_NORMAL1, JC_FLAG_MAX);
					SetDot(pApp->Flag, JC_FLAG_GET_ENG_NORMAL2, JC_FLAG_MAX);
					SetDot(pApp->Flag, JC_FLAG_GET_ENG_NORMAL3, JC_FLAG_MAX);
					SetDot(pApp->Flag, JC_FLAG_GET_ENG_COMB, JC_FLAG_MAX);
					SetDot(pApp->Flag, JC_FLAG_GET_ENG_EXTEND1, JC_FLAG_MAX);
					SetDot(pApp->Flag, JC_FLAG_GET_ENG_EXTEND2, JC_FLAG_MAX);
					SetDot(pApp->Flag, JC_FLAG_GET_ENG_EXTEND3, JC_FLAG_MAX);
					SetDot(pApp->Flag, JC_FLAG_GET_FLICKER, JC_FLAG_MAX);
					SetDot(pApp->Flag, JC_FLAG_GET_QUALITY, JC_FLAG_MAX);
				}
				break;
			}
		}
		apdu_len = pApp->jc_tr.pMakeApduDown(apdu);
		if(apdu_len)
		{
			spi_tx_len	= 0;
			if(PackHeadAndTail_jc698(apdu, apdu_len, spi_tx, &spi_tx_len))
			{
				if( (harm_new==TRUE)&&(gVars.byUser == MAR_FU_JIAN) && (pApp->DotNo == JC_FLAG_GET_HARMWAVE) )
				{//谐波645报文
					spi_tx_len=pApp->jc_tr.pMakeApduDown(spi_tx);
					pApp->jc_tr.comwaitms = 100;
				}
				if(IsInWatching(PORT_MCJ))
					WriteTxWatch(spi_tx,spi_tx_len,"ok");
//				TraceHex("spitx",spi_tx,spi_tx_len);
				if(jcSpiBus_Tx(spi_tx, spi_tx_len))
				{
					if(gVars.jcCOMMErrStatus == 0)
					{
						if((uint32)(pApp->dwRunCount-pApp->dwRxOKTime) > 180000/20)
						{//3分钟没有通信则认为通信异常
							gVars.jcCOMMErrStatus= 1;
							app_Trace("jc spi err !!!");
						#if((SCU == NO)&&(VER_2022 == NO))
							//2019规范终端会出现液晶和交采共用的SPI总线异常,需要重启整个终端才可能恢复
							sysMsg_Reboot(NAME_APP);
						#endif
						}
					}
					pApp->dwOldTxTime	= pApp->dwRunCount;
					pApp->byStep++;
				}
			}
		}
		break;
	case 1: //延时
		if((uint32)(pApp->dwRunCount-pApp->dwOldTxTime) >= (uint32)(pApp->jc_tr.comwaitms/20))
		{
			read_num++;
			pApp->dwOldTxTime	= pApp->dwRunCount;
			pApp->wFrameDelay	= 20;			
			
			if (pApp->DotNo == JC_FLAG_GET_QUALITY)
				wMaxRxLen = (uint16)(2*1024);
			else
				wMaxRxLen = 1024;
			if (wMaxRxLen > sizeof(spi_rx))
				wMaxRxLen	= sizeof(spi_rx);

			if(jcSpiBus_Rx(spi_rx, wMaxRxLen))
			{
//				TraceHex("spirx",spi_rx,wMaxRxLen);
				//透传
				if(gSpiPassThrough->bUpFlag)
				{
					uint16 index =  (uint16)SearchHead1(spi_rx, wMaxRxLen,0,0x68);
					uint16 len = MW(spi_rx[index+2],spi_rx[index+1]);

					if(IsInWatching(PORT_MCJ))
						WriteRxWatch(spi_rx,wMaxRxLen,"CK");
					
					if (spi_rx[index+len+1] == 0x16)
						len += 2;					
					else
						len = 0;

					if(len > sizeof(gSpiPassThrough->pDownBuffer))
						len = sizeof(gSpiPassThrough->pDownBuffer);
					memcpy(gSpiPassThrough->pDownBuffer,&spi_rx[index],len);
					gSpiPassThrough->wDownLen	= len;
					gSpiPassThrough->bUpFlag	= FALSE;
					read_num	= 0;
					pApp->dwOldTxTime	= pApp->dwRunCount;
					pApp->dwRxOKTime	= pApp->dwRunCount;
					pApp->byStep	= 2;
				#if(JC_TYPE == 0x2026)
					if(SearchOneVaildFrame_jc698(spi_rx, wMaxRxLen, &frame_offset, &frame_max, &apdu_offset, &apdu_len))
					{//2026的缓冲区一直保留的是上一包数据，所以需要和上一包比较一下
						//A—B、和上包数据比较
						if(memcmp(&spi_rx[apdu_offset],gSpiPassThrough->old2026Rx,apdu_len) == 0)
						{
							gSpiPassThrough->wDownLen	= 0;
						}
					}
					else
						gSpiPassThrough->wDownLen	= 0;
				#endif
					gSpiPassThrough->byTranStep	= 2;
					break;
				}
				else if(SearchOneVaildFrame_jc698(spi_rx, wMaxRxLen, &frame_offset, &frame_max, &apdu_offset, &apdu_len))
				{
					TMeterPara *pPara=pGetPara();
					uint16 len;
					if(IsInWatching(PORT_MCJ))
						WriteRxWatch(&spi_rx[apdu_offset],apdu_len,"ok");
				#if(JC_TYPE == 0x2026)
					//A—A、保留本包数据
					memcpy(gSpiPassThrough->old2026Rx,&spi_rx[apdu_offset],apdu_len);
				#endif
					len = pApp->jc_tr.pProApduUp(spi_rx + apdu_offset, apdu_len);
					if (len < apdu_len)
					{
						apdu_offset += len;
						if (spi_rx[apdu_offset ++] == 1)
						{
							uint8 byRes;
							uint8 byNum;
							uint32 dwOAD;

							apdu_offset += gdw698Buf_unsigned(&spi_rx[apdu_offset],&byRes,TD12);	//若干个对象属性及数据
							if (byRes == 1)															
							{
								apdu_offset += gdw698Buf_unsigned(&spi_rx[apdu_offset],&byNum,TD12);//SEQUENCE OF A-ResultNormal
								if (byNum == 1)
								{
									apdu_offset += gdw698buf_OAD(&spi_rx[apdu_offset],&dwOAD,TD12);
									if (dwOAD == 0xDF530200)
									{
										SetDot(pApp->Flag,JC_FLAG_GET_WAVE, JC_FLAG_MAX);
										pApp->byWaveInd += 1;
										pApp->jc_tr.comwaitms = 20;
										pApp->byMaxRetryNum = 2;
										pApp->byStep = 0xFF;
										pApp->dwWaveCnt = pApp->dwRunCount;
//										app_Trace("Start Get Wave");
									}
								}
							}
						}
					}
					if(JC_FLAG_SET_PARA_MEASURE == pApp->DotNo)
					{
						if((pPara->dwSyncFlag == 0) && (pPara->dwSyncFlag2 == 0))
							ClearDot(pApp->Flag,pApp->DotNo,JC_FLAG_MAX);
					}
					else if(JC_FLAG_SET_PARA_MEASURE2026 == pApp->DotNo)
					{
						if(pPara->dwSyncFlag3 == 0)
							ClearDot(pApp->Flag,pApp->DotNo,JC_FLAG_MAX);
					}
					else
						ClearDot(pApp->Flag,pApp->DotNo,JC_FLAG_MAX);
					pApp->byRetryCount	= 0;
					gVars.jcFailCount	= 0;
					pApp->byStep++;
					pApp->dwOldTxTime	= pApp->dwRunCount;
					pApp->dwRxOKTime	= pApp->dwRunCount;
					if(gVars.jcCOMMErrStatus)
					{
						readOK++;
						if(readOK > 10)
						{//通信失败后,所有数据无效,须读20次保证所有数据都更新了
							readOK	= 0;
							gVars.jcCOMMErrStatus	= 0;
						}
					}
					else
					{
						readOK	= 0;
					}
					read_num =0;
				}
				else if(pApp->DotNo==JC_FLAG_GET_HARMWAVE)
				{
					meg645=SearchOneVaildFrame_jc645(spi_rx, wMaxRxLen, &apdu_offset, &apdu_len);
					if((meg645==TRUE)&&(meg_harmwave_ctl[step_meg_harm]==spi_rx[apdu_offset+1]))
					{
						if(IsInWatching(PORT_MCJ))
							WriteRxWatch(&spi_rx[apdu_offset],apdu_len,"ok");

						if(step_meg_harm==3)
						{//读取缓冲取长度
							harm_read_ok=FALSE;
							harm_len=_recv_645_up_apdu_get_harmwave(spi_rx+apdu_offset,apdu_len);
							if(harm_len==0x3FE)
							{
								harm_read_ok=TRUE;
							}
						}
						else if(step_meg_harm==4)
						{//读取谐波数据
							harm_data[harm_read_count/(Channel_MAX+1)][harm_read_count%(Channel_MAX+1)]=_recv_645_up_apdu_get_harmwave(spi_rx+apdu_offset,apdu_len);
							harm_read_count++;
							if(harm_read_count>=(FFT_LEN*(Channel_MAX+1)))
							{//抄够所有点后重置计数
								harm_read_count=0;
								Sampling_get_data(harm_data);
							}
						}
						else if(step_meg_harm==5)
						{
							step_meg_harm=3;
						}
					}
					else
					{
						exception_handing(harm_data);
					}

					if((step_meg_harm<3)||(harm_read_ok==TRUE)||(step_meg_harm>3))
					{
						ClearDot(pApp->Flag,pApp->DotNo,JC_FLAG_MAX);
						pApp->byRetryCount	= 0;
						gVars.jcFailCount	= 0;
						pApp->byStep++;
						pApp->dwOldTxTime	= pApp->dwRunCount;
						pApp->dwRxOKTime	= pApp->dwRunCount;

						if(step_meg_harm!=5)
						{
							if((step_meg_harm<=3)||(harm_read_count==0))
							{//对于step_meg_harm==4抄读谐波数据，只有抄读完所有数据才+1
								step_meg_harm++;
							}
							if(step_meg_harm>=5)
								step_meg_harm=0;
						}
						if(gVars.jcCOMMErrStatus)
						{
							readOK++;
							if(readOK > 10)
							{//通信失败后,所有数据无效,须读20次保证所有数据都更新了
								readOK	= 0;
								gVars.jcCOMMErrStatus	= 0;
							}
						}
						else
						{
							readOK	= 0;
						}
						read_num =0;
					}
				}
				else
				{
					if(IsInWatching(PORT_MCJ))
						WriteRxWatch(spi_rx,20,"??");
					gVars.jcFailCount++;
					if(pApp->DotNo==JC_FLAG_GET_HARMWAVE)
					{//报文错误
						exception_handing(harm_data);
						ClearDot(pApp->Flag,pApp->DotNo,JC_FLAG_MAX);
					}
				}
			}
			else
			{
				pApp->wFrameDelay+= 200;//等待200毫秒 spi总线自动复位
				app_Trace("SPI rx data error!!!");
				if(pApp->DotNo==JC_FLAG_GET_HARMWAVE)
				{//没收到报文
					exception_handing(harm_data);
					ClearDot(pApp->Flag,pApp->DotNo,JC_FLAG_MAX);
				}
			}
            if(read_num >=pApp->SpiMaxRetryNum)
            {
                pApp->byStep++;
				pApp->dwOldTxTime	= pApp->dwRunCount;
                read_num =0;
				pApp->wFrameDelay+= 1000;//6025 800ms 无数据加延时自动复归6025接收缓冲区
                app_Trace("SPI rx[%d] data check error!!!",pApp->DotNo);
            }
		}
		break;
	case 2: //接收后帧等待
		if((uint32)(pApp->dwRunCount-pApp->dwOldTxTime) >= (uint32)(pApp->wFrameDelay/20))
		{
			pApp->byStep	= 0;
		}
		if(gSpiPassThrough->bInFactory)
		{//厂内调试时闪灯
			gSpiPassThrough->bInFactory = FALSE;
		}
		break;
	}
}

static BOOL WaveDataRead(void)
{
	TMcj698_spi *pApp = (TMcj698_spi *)os_GethApp();

	uint8 apdu[800];
	uint8 spi_tx[1024];
	uint16 apdu_len;
	uint16 spi_tx_len;
	uint16 frame_offset;
	uint16 frame_max;
	uint16 apdu_offset;
	uint16 wMaxRxLen;
	uint16 rec_len;

	if ((uint32)(pApp->dwRunCount-pApp->dwWaveCnt) > (uint32)(MAX_SAMPALE_TIME*1000/20))
	{
		if (GetDot(pApp->Flag,JC_FLAG_GET_WAVE,JC_FLAG_MAX))
		{
			ClearDot(pApp->Flag,JC_FLAG_GET_WAVE,JC_FLAG_MAX);
			pApp->byWaveInd = 0;
		}		
		return FALSE;
	}
	else if (GetDot(pApp->Flag,JC_FLAG_GET_WAVE,JC_FLAG_MAX))
	{
		pApp->DotNo	= JC_FLAG_GET_WAVE;
		pApp->jc_tr.pMakeApduDown = _make_698_down_apdu_get_wave;
		pApp->jc_tr.pProApduUp = _recv_698_up_apdu_get_wave;		
		
		switch(pApp->byStep)
		{
		default:	
			pApp->byStep = 0;
		case 0:
			if(pApp->byRetryCount >= pApp->byMaxRetryNum)
			{
				pApp->byRetryCount = 0;
				pApp->byWaveInd += 1;
			}
			else
			{
				apdu_len = pApp->jc_tr.pMakeApduDown(apdu);
				if(apdu_len)
				{
					spi_tx_len	= 0;
					if(PackHeadAndTail_jc698(apdu,apdu_len,spi_tx,&spi_tx_len))
					{
						if(IsInWatching(PORT_MCJ))
							WriteTxWatch(spi_tx,spi_tx_len,"OK");
//						TraceHex("Wave Tx",spi_tx,spi_tx_len);
						if(jcSpiBus_Tx(spi_tx,spi_tx_len))
						{
							pApp->dwOldTxTime = pApp->dwRunCount;
							pApp->byStep = 1;
							pApp->byRetryCount += 1;
						}						
					}
				}
			}
			break;
		case 1:
			if((uint32)(pApp->dwRunCount-pApp->dwOldTxTime) >= (uint32)(pApp->jc_tr.comwaitms/20))
			{
				pApp->dwOldTxTime = pApp->dwRunCount;
				wMaxRxLen = sizeof(spi_rx);
				if(jcSpiBus_Rx(spi_rx, wMaxRxLen))
				{
					if(IsInWatching(PORT_MCJ))
						WriteRxWatch(spi_rx,wMaxRxLen,"OK");
//					TraceHex("spirx",spi_rx,wMaxRxLen);
					if(SearchOneVaildFrame_jc698(spi_rx, wMaxRxLen, &frame_offset, &frame_max, &apdu_offset, &apdu_len))
					{
						pApp->dwRxOKTime = pApp->dwRunCount;
						rec_len = pApp->jc_tr.pProApduUp(spi_rx + apdu_offset, apdu_len);
						if (rec_len < apdu_len)
							pApp->byRetryCount = 0;						
					}
				}
				pApp->byStep = 0;
			}
			break;
		}
		return TRUE;
	}
	else
		return FALSE;
}

static void _OnTimeOut(uint32 dwTimerID)
{/*	交采APP定时器  */
TMcj698_spi *pApp=(TMcj698_spi *)os_GethApp();
BOOL bRc;

	pApp->msCount++;
	pApp->dwRunCount++;
	pApp->dwGetTimeCount++;

	if (WaveDataRead())
		bRc = FALSE;
	else
		bRc = TRUE;
	if (bRc)
		_double_chip_comm();

	if(gVars.jcInitOK)
	{
		if((pApp->msCount%100) == 0)
		{//实时数据2秒一次,和有没有抄完没关系
			SetDot(pApp->Flag, JC_FLAG_GET_MMXU, JC_FLAG_MAX);
		}
	}
	if((1 == pApp->TimeFromMCU) && (0 == pApp->byInitTimeFromMCU))
	{//集中器和专变运行一段时间后，从MCU更新时间
		if(0 == pApp->byStep)
		{
			TTime tTime;
			GetTime(&tTime);
			if(((tTime.wMSec / 100) == pApp->spiInitTime.nGetTimeIndex) && ((tTime.wMSec % 100) < 30))
				SetDot(pApp->Flag, JC_FLAG_GET_TIME, JC_FLAG_MAX);
		}
	}
	if(pApp->dwGetTimeCount >= 180000)
	{//硬时间来自计量MCU时每隔60分钟从底层更新一下
		pApp->dwGetTimeCount	= 0;
		if(pApp->TimeFromMCU)
			pApp->byInitTimeFromMCU = 0;
		else
			SetDot(pApp->Flag, JC_FLAG_SET_TIME, JC_FLAG_MAX);
	}

	if(gVars.jcInitOK)
	{//交采已经初始化结束
		if(gVars.clrEnergyFlag != clrEnergyFlag)
		{
			gVars.clrEnergyFlag = clrEnergyFlag;
			SetDot(pApp->Flag, JC_FLAG_CLR_ENERGY, JC_FLAG_MAX);
		}
		if(Flag_Measure)
		{
			Flag_Measure = FALSE;
			SetDot(pApp->Flag,JC_FLAG_SET_PARA_MEASURE,JC_FLAG_MAX);
		}
		if(Flag_Measure2026 || (pApp->CurrSegTable != CurrSegTable))
		{//时段发生变化
			pApp->CurrSegTable = CurrSegTable;
			Flag_Measure2026 = FALSE;
			SetDot(pApp->Flag,JC_FLAG_SET_PARA_MEASURE2026,JC_FLAG_MAX);
		}
	}
}

static void _Init_JC_App_Folder(void)
{//检查交采APP占用的文件夹是否存在
DIR *dir;

	dir = opendir(FOLDER_DATA_PATH);
	if (NULL == dir)
	{
	    mkdirs(FOLDER_DATA_PATH,0777);
	}
	else
		closedir(dir);

	dir = opendir(FOLDER_DAY_FRZ_PATH);
	if (NULL == dir)
	{
	    mkdirs(FOLDER_DAY_FRZ_PATH,0777);
	}
	else
		closedir(dir);

	dir = opendir(FOLDER_MON_FRZ_PATH);
	if (NULL == dir)
	{
	    mkdirs(FOLDER_MON_FRZ_PATH,0777);
	}
	else
		closedir(dir);

	dir = opendir(FOLDER_LOG_PATH);
	if (NULL == dir)
	{
		mkdirs(FOLDER_LOG_PATH,0777);
	}
	else
		closedir(dir);

	dir = opendir(FOLDER_CFG_PATH_MAIN);
	if (NULL == dir)
	{
		mkdirs(FOLDER_CFG_PATH_MAIN,0777);
	}
	else
		closedir(dir);

	dir = opendir(FOLDER_CFG_PATH_BAK);
	if (NULL == dir)
	{
		mkdirs(FOLDER_CFG_PATH_BAK,0777);
	}
	else
		closedir(dir);
}

/*获取软件版本号*/
//#if(JZQ_2022 == NO)
static void _recv_698_up_apdu_get_Version(HPARA pDat, uint16 len,char *ver ,char *hardVer)
{
uint8 *p = (uint8 *)pDat;
uint8 choice;
uint32 OAD;
uint32 num,c_len;
uint8 i;
char sz[60]={0};
char hardVerd[60]={0};

	if(*p++ != GET_Response)
	{
		return ;
	}
	if(*p++ != 1)
	{//是否有数据
		return;
	}
	p += 1;		//PIID
	p += gdw698buf_OAD(p, &OAD, TD12);
	choice = *p++;
	if(choice == 1)
	{
		p += 1;
		p += gdw698Buf_Num(p, &num, TD12);
		for(i=0;i<num;i++)
		{
			if(*p++ != dt_visible_string)
				return ;
			p += gdw698Buf_Num(p, &c_len, TD12);
			if(i == 1)
				memcpy(&sz[0], p, min(c_len,sizeof(sz)-1));
			else if(i == 3)
				memcpy(&hardVerd[0], p, min(c_len,sizeof(hardVerd)-1));
			p += c_len;
		}
		strcpy(ver, sz);
		strcpy(hardVer, hardVerd);
	}
}

static void _GetVersion(char *version,char *hardVer)
{
	uint16 apdu_len,frame_offset,frame_max,apdu_offset;
	uint8 Tx_buf[]={0x68,0x17,0x00,0x43,0x55,0xAA,0xAA,0xAA,0xAA,0xAA,0xAA,0x00,0x23,0x14,0x05,0x01,0x00,0x43,0x00,0x03,0x00,0x00,0x46,0x58,0x16};
	uint8 Rx_buf[128];

	jcSpiBus_Tx(Tx_buf,sizeof(Tx_buf));
	os_Sleep(150);
	if(jcSpiBus_Rx(Rx_buf,sizeof(Rx_buf)))
	{
		if(SearchOneVaildFrame_jc698(Rx_buf, sizeof(Rx_buf), &frame_offset, &frame_max, &apdu_offset, &apdu_len))
		{
			_recv_698_up_apdu_get_Version(Rx_buf + apdu_offset, apdu_len,version,hardVer);
		}
	}
}
//#endif

static void _OnMessge(void)
{
TMcj698_spi *pApp=(TMcj698_spi *)os_GethApp();
TMsg msg;

	while(os_msgRec(&msg))
	{
		switch(msg.dwMsgID)
		{
		case MMSG_URGENTEVENT:
			//1、紧急停电；2、系统停电；3、复位; 5、对时(msg.adwArgs[0])
			if(msg.adwArgs[0] == 3)
			{
				Hook_Save_XL_File();		//转存需量文件
				Hook_Save_Evt_File();		//转存事件文件
				Hook_Save_Stat_Dat();		//转存统计文件
				Hook_Save_FreezeVar_Dat();	//转存冻结相关变量文件
//				PowerOff_delay_Save_YC();
				Hook_Save_Alarm_File();		//转存告警文件
#if(MOS_LINUX)
				sync();
#endif
			}
			else if(msg.adwArgs[0] == 5)
			{
				SetDot(pApp->Flag, JC_FLAG_SET_TIME, JC_FLAG_MAX);
				ClearDot(pApp->Flag,JC_FLAG_GET_TIME,JC_FLAG_MAX);
				pApp->dwGetTimeCount	= 0;
				if(pApp->TimeFromMCU)
					pApp->byInitTimeFromMCU = 1;
				memset(&(pApp->spiInitTime), 0, sizeof(pApp->spiInitTime));

				ReCalcDemand();
			}
			break;
		}
	}
}

static void _InitTime(void)
{//初始化系统时间，后面HAL层变更后去了
uint16 apdu_len,frame_offset,frame_max,apdu_offset,txLen,spi_tx_len;
uint8 Tx_buf[60],spi_tx[100],Rx_buf[200];
TTime tTime = { 0 };
uint32 wInterval = 0;
TMcj698_spi* pApp = (TMcj698_spi*)os_GethApp();
uint16 wExecTime = 0;

	pApp->jc_tr.comwaitms = pApp->wFrameDelay_rated + 60;
	//最多读取50次，防止死循环
	while((0 == pApp->byInitTimeFromMCU) && (wExecTime < 50))
	{
		GetTime(&tTime);
		wInterval = (((100 * pApp->spiInitTime.nGetTimeIndex) < tTime.wMSec) ? 1000 : 0) + 100 * pApp->spiInitTime.nGetTimeIndex - tTime.wMSec;
		os_Sleep(wInterval);
		txLen	= _make_698_down_apdu_get_time(Tx_buf);
		PackHeadAndTail_jc698(Tx_buf, txLen, spi_tx, &spi_tx_len);
		jcSpiBus_Tx(spi_tx,spi_tx_len);
		os_Sleep(GET_TIME_WAIT_INTERVAL);
		if(jcSpiBus_Rx(Rx_buf,sizeof(Rx_buf)))
		{
			if(SearchOneVaildFrame_jc698(Rx_buf, sizeof(Rx_buf), &frame_offset, &frame_max, &apdu_offset, &apdu_len))
			{
				_recv_698_up_apdu_get_time(Rx_buf + apdu_offset, apdu_len);
			}
		}
		wExecTime++;
	}
	if(wExecTime >= 50)
		Trace("Init time failed");
	else
		Trace("Init time sucess %d",wExecTime);
}

static BOOL _spiTaskInit(HPARA hPara)
{/*	交采APP线程初始化 */
TMcj698_spi *pApp=(TMcj698_spi *)os_GethApp();
char ver[61]={0};
char hardVer[61]={0};

	/* 初始化SPI总线 */
	if(!Init_SpiBus_For_JC())
	{
#if(MOS_LINUX)
		app_Trace("Init Spi Bus for JC Failed!");
		return FALSE;
#endif
	}
	pApp->DotNo = JC_FLAG_MAX;
	/* 交采APP启动以后首先获取时间+参数同步 */
	SetDot(pApp->Flag, JC_FLAG_GET_METER_MODE, JC_FLAG_MAX);
	memset(&(pApp->spiInitTime), 0, sizeof(pApp->spiInitTime));
	//标称电压、额定电流、最大电流、有功准确度等级、无功准确度等级、有功常数、无功常数
	SetDot(pApp->Flag, JC_FLAG_GET_PARA_BASE, JC_FLAG_MAX);
	{// 时钟芯片在2026上
		pApp->byInitTimeFromMCU	= 0;//需要先从2026芯片获取时间
		pApp->CurrSegTable	= CurrSegTable;
		ClearDot(pApp->Flag, JC_FLAG_SET_TIME, JC_FLAG_MAX);
		SetDot(pApp->Flag, JC_FLAG_SET_PARA_MEASURE2026,JC_FLAG_MAX);
		SetDot(pApp->Flag, JC_FLAG_GET_TIME, JC_FLAG_MAX);
		//南网车间生产程序，打开脉冲检定模式，正式程序需要关掉此功能
		SetDot(pApp->Flag,JC_FLAG_SET_PLUSE,JC_FLAG_MAX);
		SetDot(pApp->Flag,JC_FLAG_GET_SAMPLE_RATES,JC_FLAG_MAX);
		pApp->TimeFromMCU	= 1;
		_InitTime();
		pApp->wFrameDelay_rated = 40;
		pApp->SpiMaxRetryNum = 2;
		pApp->byWaveInd = 0;
	}
	_GetVersion(ver,hardVer);
	if(strstr(ver,"V1."))
		pApp->dwOldVer = 1;
	else if (strstr(ver,"V3.5"))
	{
		if (!ReInit_SpiBus_For_JC())
		{
#if(MOS_LINUX)
			app_Trace("ReInit Spi Bus for JC Failed!");
			return FALSE;
#endif
		}
	}
	/* 创建线程定时器 */
	os_OnCommand(MCMD_ONTIMEOUT, _OnTimeOut);
	os_OnCommand(MCMD_ONMESSAGE, _OnMessge);
	os_SetTimer(TIMER_20MS,20);
	//需要紧急事件消息
//	sysMsg_startUrgentMsg();
	sysmsgex_startUrgentMsg();
	Trace("spi init end");
	return TRUE;
}

static void _cj_spiTask(HPARA hPara)
{/*	交采APP线程 */
	StdTaskEntry(_spiTaskInit,hPara,sizeof(TMcj698_spi));
}

void initCJ_Meter(void)
{/*	创建一个ECU 交采APP线程 */
TTKI tki={0};
uint32 dwCount=0;

	//1、检查文件夹是否存在,若不存在,则创建
	_Init_JC_App_Folder();

	//2、初始化默认参数
	defautParaInit();

	//3、初始化谐波
	Init_Harm();

	//4、分配SPI透传用空间
	gSpiPassThrough = (TSpiPassThrough*)MemAlloc(sizeof(TSpiPassThrough));
	if(NULL == gSpiPassThrough)
		Trace("Spi_pass_through buffer malloc failed!");

	//5、启动任务，并加入任务异常监控
	tki.bNoDetached	= YES;
	tki.ifTaskEntry	= (FV_H)_cj_spiTask;
	tki.iPri		= TP_NORMAL;
	tki.idwStackSize= 0x20000;
	tki.iszName		= "cj_Meter";
	os_tkInstall(&tki);

	//6、等待底层通信参数初始化正常、获取时间正常
#if(MOS_LINUX)
	while(dwCount < 120000)//2分钟内必须初始化好
	{
		if(gVars.mcuParaInitOK)
			break;
		os_Sleep(500);
		dwCount	+= 500;
	}
	if(gVars.mcuParaInitOK)
		fresh_terCfg();
#endif

	//7、从数据库中更新参数
	paraInit();

	//8、初始化交采本地数据库
	JC_Local_Dbase_Init();

	//9、初始化交采掉电检测
	Init_Power_Detect();

	//10、交采作为自己的电能表
	Init_My_Meter();

	//11、通知下行采集可以进行自动数据采集
	gVars.clrEnergyFlag = clrEnergyFlag;
	gVars.jcInitOK	= 0xAA;
}

BOOL api_ClrEnergy(void)
{
	clrEnergyFlag++;
	Trace("clear energy!!!");
	os_Sleep(1000);
	WriteEventRecord(GetSec(),0xE201000F,1);
	ClearFrzFile();
	return TRUE;
}

BOOL api_PassThrough(uint8* pBuf, uint16 len)
{
	if(NULL == gSpiPassThrough)
		return FALSE;

	if(len > sizeof(gSpiPassThrough->pDownBuffer))
		return FALSE;

	gSpiPassThrough->bUpFlag = FALSE;
	memcpy(gSpiPassThrough->pDownBuffer, pBuf, len);
	gSpiPassThrough->wDownLen	= len;
	gSpiPassThrough->bDownFlag	= TRUE;
	gSpiPassThrough->byTranStep	= 1;
	gSpiPassThrough->bInFactory	= 0;
	return TRUE;
}

/*	清空 特征电流信号识别结果.外部调用函数 */
void api_ClrTopoInfo(void)
{
	gVars.byClearTopoFlag	= 1;
	//Trace("rx cmd [clear topo info]!!!");
	printf("rx cmd [clear topo info]!!!");
}
