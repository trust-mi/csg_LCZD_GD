///////////////////////////////////////////////////////////////
//	文 件 名 :s698up.c
//	文件功能 :能源管理路由器提供其他APP访问的接口
//	作    者 : 蒋剑跃
//	创建时间 : 2020年4月30日
//	项目名称 ：Apps
//	操作系统 :
//	备    注 : 电科院设计要求: 为实现交采数据访问的一致性以及效率，
//  各终端厂商实现的交采应用程序，需提供UDP访问端口，采用PF_UNIX域协议，
//  文件路径“tmp/dev/acmeter”，UDP接口传输协议遵循DL/T 698.45的APDU部分，
//  APDU最大长度支持不小于4K。
//	历史记录： :
///////////////////////////////////////////////////////////////
#include "app_jc.h"
#include "alarm.h"
#include "gy.h"
#include "almStat.h"
#include <stdio.h>
#if(MOS_LINUX)
#include <sys/socket.h>
#include <sys/un.h>
#endif
#include "gdw698base.h"

extern void get_meterWord(uint16 *word);

#define SOCKET_PATH	 "/tmp/dev/"
#define UNIX_DOMAIN  SOCKET_PATH"acmeter"

#define PORT_UDP_UP			((PORT_ETNERNETA<<16)+1)
extern TSpiPassThrough* gSpiPassThrough;
static HPARA _PV_jc_UDP=NULL;
/* S698_APDU长度限制 */
#define	UDP_S698_APDU_SIZE_MAX								4096
#define MAX_RX_S698_APDU_NUM			16
typedef struct _TJCRxBuf{
#if(MOS_LINUX)
	struct sockaddr_un clientaddr;
#endif
	uint16	wWPtr;
	uint8	RxBuf[UDP_S698_APDU_SIZE_MAX];
}TJCRxBuf;
typedef struct _TJCRxBufCtrl{
	uint8	byRPtr;
	uint8	byWPtr;
	TJCRxBuf	JCRxBuf[MAX_RX_S698_APDU_NUM];
}TJCRxBufCtrl;
static TJCRxBufCtrl JCRxBufCtrl={0};
static int jc_socket_fd = -1;
/* 获取对象失败 */
static uint16 _Get_oad_data_undefined(uint32 dwOAD, uint8 *pTx)
{
uint8 *p = pTx;

	*p++ = 0;		//choice
	*p++ = dar_object_unavailable;
	return (uint16)(p - pTx);	
}

/* 操作对象失败 */
static uint16 _Act_oad_data_undefined(uint32 dwOAD, uint8 *pRx, uint8 *pTx)
{
uint8 *p = pTx;

	*p++ = dar_object_undefined;
	*p++ = 0;
	return (uint16)(p - pTx);	
}

/* S698 APDU 获取扩展电量数据 */
static uint16 _Get_oad_data_eng_extend(uint32 dwOAD, uint8 *pTx)
{
uint8 *p = pTx + 1;
uint8 ph;
uint8 db_type;
uint16 i;
uint16 wOI = HIWORD(dwOAD);
uint8 attr = LHBYTE(dwOAD);
uint8 index = LLBYTE(dwOAD);
int64 dlVal[OOP_FULL_RATES];
int64 ddwVal;
uint32 dwVal;
uint8 len,fvNum=OOP_FULL_RATES;
	
	switch(wOI & (~0x000F))
	{
	case OI_G_APPARENT_POS:	db_type = JC_DBASE_ENERGY_APPARENT_POS_A_DLONGx5;	break;
	case OI_G_APPARENT_NEG:	db_type = JC_DBASE_ENERGY_APPARENT_NEG_A_DLONGx5;	break;
	case OI_G_BASE_ACTIVE_POS:db_type = JC_DBASE_ENERGY_BASE_ACTIVE_POS_A_DLONGx5;break;
	case OI_G_BASE_ACTIVE_NEG:db_type = JC_DBASE_ENERGY_BASE_ACTIVE_NEG_A_DLONGx5;break;
	case OI_G_HARM_ACTIVE_POS:db_type = JC_DBASE_ENERGY_HARM_ACTIVE_POS_A_DLONGx5;break;
	case OI_G_HARM_ACTIVE_NEG:db_type = JC_DBASE_ENERGY_HARM_ACTIVE_NEG_A_DLONGx5;break;
	default:	return _Get_oad_data_undefined(dwOAD, pTx);	
	}

	/* 相别 */
	switch (wOI & 0x000F)
	{
	case 0:	ph = PH_T;		break;
	case 1:	ph = PH_A;		break;
	case 2:	ph = PH_B;		break;
	case 3:	ph = PH_C;		break;
	default:	return _Get_oad_data_undefined(dwOAD, pTx);
	}

	/* 从交采本地数据库读取数据 */
	Get_Data_From_JC_Dbase((uint8)(db_type + ph), (void *)dlVal, &len);
	
	/* 属性 */
	switch(attr)
	{
	case 0x02:	/* 普通电能 */
		switch (index)
		{
		case 0: //总及费率
			*p++ = dt_array;
			if((ph>=PH_A) && (ph<=PH_C))
				fvNum = 1;
			*p++ = fvNum;
			for(i = 0; i < fvNum; i++)
			{
				*p++ = dt_double_long_unsigned;
				dwVal = (uint32)(dlVal[i] / 100);
				p += gdw698Buf_double_long_unsigned(p, (uint32*)&dwVal, TD21);
			}
			break;
		case 1: //费率总
		case 2: //费率1
		case 3: //费率2
		case 4: //费率3
		case 5: //费率4
			*p++  = dt_double_long_unsigned;
			dwVal = (uint32)(dlVal[index-1] / 100);
			p += gdw698Buf_double_long_unsigned(p, (uint32*)&dwVal, TD21);
			break;
		default:
			return _Get_oad_data_undefined(dwOAD, pTx);
		}
		break;
	case 0x04:	/* 高精度电能 */
		switch (index)
		{
		case 0: //总及费率
			*p++ = dt_array;
			if((ph>=PH_A) && (ph<=PH_C))
				fvNum = 1;
			*p++ = fvNum;
			for(i = 0; i < fvNum; i++)
			{
				*p++ = dt_long64_unsigned;
				memcpy(&ddwVal, &dlVal[i], sizeof(int64));
				p += gdw698Buf_long64_unsigned(p, (uint64 *)&ddwVal, TD21);
			}
			break;
		case 1: //费率总
		case 2: //费率1
		case 3: //费率2
		case 4: //费率3
		case 5: //费率4
			*p++ = dt_long64_unsigned;
			memcpy(&ddwVal, &dlVal[index-1], sizeof(int64));
			p += gdw698Buf_long64_unsigned(p, (uint64 *)&ddwVal, TD21);
			break;
		default:
			return _Get_oad_data_undefined(dwOAD, pTx);
		}
		break;
	default:
		return _Get_oad_data_undefined(dwOAD, pTx);
	}
	*pTx = 1; //choice
	return (uint16)(p - pTx);
}

/* S698 APDU 获取常规电量数据 */
static uint16 _Get_oad_data_eng_normal(uint32 dwOAD, uint8 *pTx)
{
uint8 *p = pTx + 1;
uint8 ph;
uint8 db_type;
uint16 i;
uint16 wOI = HIWORD(dwOAD);
uint8 attr = LHBYTE(dwOAD);
uint8 index = LLBYTE(dwOAD);
int64 dlVal[OOP_FULL_RATES];
int64 ddwVal;
uint32 dwVal;
uint8 len,fvNum=OOP_FULL_RATES;
	
	switch(wOI & (~0x000F))
	{
	case OI_G_ACTIVE_POS: db_type = JC_DBASE_ENERGY_ACTIVE_POS_A_DLONGx5;	break;
	case OI_G_ACTIVE_NEG: db_type = JC_DBASE_ENERGY_ACTIVE_NEG_A_DLONGx5;	break;
	case OI_G_REACTIVE_I: db_type = JC_DBASE_ENERGY_REACTIVE_I_A_DLONGx5;	break;
	case OI_G_REACTIVE_II:db_type = JC_DBASE_ENERGY_REACTIVE_II_A_DLONGx5;	break;
	case OI_G_REACTIVE_III:db_type = JC_DBASE_ENERGY_REACTIVE_III_A_DLONGx5;break;
	case OI_G_REACTIVE_IV:db_type = JC_DBASE_ENERGY_REACTIVE_IV_A_DLONGx5;	break;
	default:	return _Get_oad_data_undefined(dwOAD, pTx);	
	}

	/* 相别 */
	switch (wOI & 0x000F)
	{
	case 0:	ph = PH_T;	break;
	case 1:	ph = PH_A;	break;
	case 2:	ph = PH_B;	break;
	case 3:	ph = PH_C;	break;
	default:	return _Get_oad_data_undefined(dwOAD, pTx);
	}

	/* 从交采本地数据库读取数据 */
	Get_Data_From_JC_Dbase((uint8)(db_type + ph), (void *)dlVal, &len);
	
	/* 属性 */
	switch(attr)
	{
	case 0x02:	/* 普通电能 */
		switch (index)
		{
		case 0: //总及费率
			*p++ = dt_array;
			if((ph>=PH_A) && (ph<=PH_C))
				fvNum = 1;
			*p++ = fvNum;
			for(i = 0; i < fvNum; i++)
			{
				*p++ = dt_double_long_unsigned;
				dwVal = (uint32)(dlVal[i] / 100);
				p += gdw698Buf_double_long_unsigned(p, (uint32*)&dwVal, TD21);
			}
			break;
		case 1: //费率总
		case 2: //费率1
		case 3: //费率2
		case 4: //费率3
		case 5: //费率4
			*p++ = dt_double_long_unsigned;
			dwVal = (uint32)(dlVal[index-1] / 100);
			p += gdw698Buf_double_long_unsigned(p, (uint32*)&dwVal, TD21);
			break;
		default:
			return _Get_oad_data_undefined(dwOAD, pTx);
		}
		break;
	case 0x04:	/* 高精度电能 */
		switch (index)
		{
		case 0: //总及费率
			*p++ = dt_array;
			if((ph>=PH_A) && (ph<=PH_C))
				fvNum = 1;
			*p++ = fvNum;
			for(i = 0; i < fvNum; i++)
			{
				*p++ = dt_long64_unsigned;
				memcpy(&ddwVal, &dlVal[i], sizeof(int64));
				p += gdw698Buf_long64_unsigned(p, (uint64 *)&ddwVal, TD21);
			}
			break;
		case 1: //费率总
		case 2: //费率1
		case 3: //费率2
		case 4: //费率3
		case 5: //费率4
			*p++ = dt_long64_unsigned;
			memcpy(&ddwVal, &dlVal[index-1], sizeof(int64));
			p += gdw698Buf_long64_unsigned(p, (uint64 *)&ddwVal, TD21);
			break;
		default:
			return _Get_oad_data_undefined(dwOAD, pTx);
		}
		break;
	default:
		return _Get_oad_data_undefined(dwOAD, pTx);
	}
	*pTx = 1; //choice
	return (uint16)(p - pTx);
}

/* S698 APDU 获取组合电量数据 */
static uint16 _Get_oad_data_eng_comb(uint32 dwOAD, uint8 *pTx)
{
uint8 *p = pTx + 1;
uint8 ph;
uint8 db_type;
uint16 i;
uint16 wOI = HIWORD(dwOAD);
uint8 attr = LHBYTE(dwOAD);
uint8 index = LLBYTE(dwOAD);
int64 dlVal[OOP_FULL_RATES];
int64 ddwVal;
int lVal;
uint8 len,fvNum=OOP_FULL_RATES;
	
	switch(wOI & (~0x000F))
	{
	case OI_G_ACTIVE_COMB:	db_type = JC_DBASE_ENERGY_ACTIVE_COMB_A_DLONGx5;	break;
	case OI_G_REACTIVE_COMB1:db_type = JC_DBASE_ENERGY_REACTIVE_COMB1_A_DLONGx5;break;
	case OI_G_REACTIVE_COMB2:db_type = JC_DBASE_ENERGY_REACTIVE_COMB2_A_DLONGx5;break;
	default:	return _Get_oad_data_undefined(dwOAD, pTx);	
	}

	/* 相别 */
	switch (wOI & 0x000F)
	{
	case 0:	ph = PH_T;		break;
	case 1:	ph = PH_A;		break;
	case 2:	ph = PH_B;		break;
	case 3:	ph = PH_C;		break;
	default: return _Get_oad_data_undefined(dwOAD, pTx);
	}

	/* 从交采本地数据库读取数据 */
	Get_Data_From_JC_Dbase((uint8)(db_type + ph), (void *)dlVal, &len);
	
	/* 属性 */
	switch(attr)
	{
	case 0x02:	/* 普通电能 */
		switch (index)
		{
		case 0: //总及费率
			*p++ = dt_array;
			if((ph>=PH_A) && (ph<=PH_C))
				fvNum = 1;
			*p++ = fvNum;
			for(i = 0; i < fvNum; i++)
			{
				*p++ = dt_double_long;
				lVal = (int32)(dlVal[i] / 100);
				p += gdw698Buf_double_long(p, (int32 *)&lVal, TD21);
			}
			break;
		case 1: //费率总
		case 2: //费率1
		case 3: //费率2
		case 4: //费率3
		case 5: //费率4
			*p++ = dt_double_long;
			lVal = (int32)(dlVal[index-1] /100);
			p += gdw698Buf_double_long(p, (int32 *)&lVal, TD21);
			break;
		default:
			return _Get_oad_data_undefined(dwOAD, pTx);
		}
		break;
	case 0x04:	/* 高精度电能 */
		switch (index)
		{
		case 0: //总及费率
			*p++ = dt_array;
			if((ph>=PH_A) && (ph<=PH_C))
				fvNum = 1;
			*p++ = fvNum;
			for(i = 0; i < fvNum; i++)
			{
				*p++ = dt_long64;
				memcpy(&ddwVal, &dlVal[i], sizeof(int64));
				p += gdw698Buf_long64(p, &ddwVal, TD21);
			}
			break;
		case 1: //费率总
		case 2: //费率1
		case 3: //费率2
		case 4: //费率3
		case 5: //费率4
			*p++ = dt_long64;
			memcpy(&ddwVal, &dlVal[index-1], sizeof(int64));
			p += gdw698Buf_long64(p, &ddwVal, TD21);
			break;
		default:
			return _Get_oad_data_undefined(dwOAD, pTx);
		}
		break;
	default:
		return _Get_oad_data_undefined(dwOAD, pTx);
	}
	*pTx = 1; //choice
	return (uint16)(p - pTx);
}

/*	S698 APDU 获取常规需量数据 */
static uint16 _Get_oad_data_Normal_Xl(uint32 dwOAD, uint8 *pTx)
{
uint8 *p = pTx + 1;
uint8 db_type;
uint16 i;
uint16 oi = HIWORD(dwOAD);
uint8 attr = LHBYTE(dwOAD);
uint8 index = LLBYTE(dwOAD);
uint32 dwVal;
tOneXLDB TmpDemand[OOP_FULL_RATES];
TTime ttim;
DATETIME_S datetims;

	/* 类型 */
	switch (oi & 0xFFF0)
	{
	case OI_G_ACTIVE_POS_DEMAND:	db_type = JC_DBASE_DEMAND_ACTIVE_POS_T_tOneXLDBx5;		break;
	case OI_G_ACTIVE_NEG_DEMAND:	db_type = JC_DBASE_DEMAND_ACTIVE_NEG_T_tOneXLDBx5;		break;
	case OI_G_REACTIVE_COMB1_DEMAND:db_type = JC_DBASE_DEMAND_REACTIVE_POS_T_tOneXLDBx5;	break;
	case OI_G_REACTIVE_COMB2_DEMAND:db_type = JC_DBASE_DEMAND_REACTIVE_NEG_T_tOneXLDBx5;	break;
	case OI_G_REACTIVE_I_DEMAND:	db_type = JC_DBASE_DEMAND_REACTIVE_I_T_tOneXLDBx5;		break;
	case OI_G_REACTIVE_II_DEMAND:	db_type = JC_DBASE_DEMAND_REACTIVE_II_T_tOneXLDBx5;		break;
	case OI_G_REACTIVE_III_DEMAND:	db_type = JC_DBASE_DEMAND_REACTIVE_III_T_tOneXLDBx5;	break;
	case OI_G_REACTIVE_IV_DEMAND:	db_type = JC_DBASE_DEMAND_REACTIVE_IV_T_tOneXLDBx5;		break;
	case OI_G_APPARENT_POS_DEMAND:	db_type = JC_DBASE_DEMAND_APPARENT_POS_T_tOneXLDBx5;	break;
	case OI_G_APPARENT_NEG_DEMAND:	db_type = JC_DBASE_DEMAND_APPARENT_NEG_T_tOneXLDBx5;	break;	
	default:	return _Get_oad_data_undefined(dwOAD, pTx);
	}

	/* 相别 */
	if((oi & 0x000F) != 0x00)
	{
		return _Get_oad_data_undefined(dwOAD, pTx);
	}
	
	/* 索引+属性 */
	switch (attr)
	{
	case 0x02:	/* 最大需量及发生时刻 */
		switch (index)
		{
		case 0:	//总及费率
			*p++ = dt_array;
			*p++ = OOP_FULL_RATES;

			Get_Data_From_JC_Dbase(db_type, (void *)TmpDemand, NULL);
			for(i=0;i<OOP_FULL_RATES;i++)
			{
				*p++ = dt_structure;
				*p++ = 2;

				/* 最大需量值 */
				dwVal = (uint32)(TmpDemand[i].XL_max);
				if((db_type ==JC_DBASE_DEMAND_REACTIVE_POS_T_tOneXLDBx5) || (db_type == JC_DBASE_DEMAND_REACTIVE_NEG_T_tOneXLDBx5))
				{
					*p++ = dt_double_long;
					p += gdw698Buf_double_long(p, (int32 *)&dwVal, TD21);					
				}
				else
				{
					*p++ = dt_double_long_unsigned;
					p += gdw698Buf_double_long_unsigned(p, (uint32*)&dwVal, TD21);
				}

				/* 最大需量发生时刻 */
				*p++ = dt_datetime_s;
				if(TmpDemand[i].tim_sec==0)
				{
					memset(&datetims,0,sizeof(DATETIME_S));
				}
				else
				{
					Sec2Time(TmpDemand[i].tim_sec, &ttim);
					datetims.year = ttim.wYear;
					datetims.month = ttim.Mon;
					datetims.day = ttim.Day;
					datetims.hour = ttim.Hour;
					datetims.minute = ttim.Min;
					datetims.second = ttim.Sec;
				}
				p += gdw698buf_DATETIME_S(p, &datetims, TD21);
			}
			break;
		case 1: //费率总
		case 2: //费率1
		case 3: //费率2
		case 4: //费率3
		case 5: //费率4
			*p++ = dt_structure;
			*p++ = 2;

			Get_Data_From_JC_Dbase(db_type, (void *)TmpDemand, NULL);
			/* 最大需量值 */
			dwVal = (uint32)(TmpDemand[index-1].XL_max);
			if((db_type ==JC_DBASE_DEMAND_REACTIVE_POS_T_tOneXLDBx5) || (db_type == JC_DBASE_DEMAND_REACTIVE_NEG_T_tOneXLDBx5))
			{
				*p++ = dt_double_long;
				p += gdw698Buf_double_long(p, (int32 *)&dwVal, TD21);
			}
			else
			{
				*p++ = dt_double_long_unsigned;
				p += gdw698Buf_double_long_unsigned(p, (uint32*)&dwVal, TD21);
			}

			/* 最大需量发生时刻 */
			*p++ = dt_datetime_s;
			if(TmpDemand[index-1].tim_sec==0)
			{
				memset(&datetims,0,sizeof(DATETIME_S));
			}
			else
			{
				Sec2Time(TmpDemand[index-1].tim_sec, &ttim);
				datetims.year = ttim.wYear;
				datetims.month = ttim.Mon;
				datetims.day = ttim.Day;
				datetims.hour = ttim.Hour;
				datetims.minute = ttim.Min;
				datetims.second = ttim.Sec;
			}
			p += gdw698buf_DATETIME_S(p, &datetims, TD21);
			break;
		default:
			return _Get_oad_data_undefined(dwOAD, pTx);
		}
		break;
	default:
		return _Get_oad_data_undefined(dwOAD, pTx);
	}

	*pTx = 1; //choice
	return (uint16)(p - pTx);		
}

/*	S698 APDU 获取冻结类需量数据 */
static uint16 _Get_oad_data_Freeze_Xl(uint32 dwOAD, uint8 *pTx)
{
uint8 *p = pTx + 1;
uint8 db_type;
uint16 oi = HIWORD(dwOAD);
uint8 attr = LHBYTE(dwOAD);
uint8 index = LLBYTE(dwOAD);
uint32 dwVal;
tOneXLDB TmpDemand;
TTime ttim;
DATETIME_S datetims;

	/* 类型 */
	switch (oi & 0xFFF0)
	{
	case OI_G_ACTIVE_POS_FREEZE_DEMAND:
		db_type = JC_DBASE_DEMAND_FREEZE_ACTIVE_POS_T_tOneXLDBx1;
		break;
	case OI_G_ACTIVE_NEG_FREEZE_DEMAND:
		db_type = JC_DBASE_DEMAND_FREEZE_ACTIVE_NEG_T_tOneXLDBx1;
		break;
	case OI_G_REACTIVE_COMB1_FREEZE_DEMAND:
		db_type = JC_DBASE_DEMAND_FREEZE_REACTIVE_POS_T_tOneXLDBx1;
		break;
	case OI_G_REACTIVE_COMB2_FREEZE_DEMAND:
		db_type = JC_DBASE_DEMAND_FREEZE_REACTIVE_NEG_T_tOneXLDBx1;
		break;
	case OI_G_REACTIVE_I_FREEZE_DEMAND:
		db_type = JC_DBASE_DEMAND_FREEZE_REACTIVE_I_T_tOneXLDBx1;
		break;
	case OI_G_REACTIVE_II_FREEZE_DEMAND:
		db_type = JC_DBASE_DEMAND_FREEZE_REACTIVE_II_T_tOneXLDBx1;
		break;
	case OI_G_REACTIVE_III_FREEZE_DEMAND:
		db_type = JC_DBASE_DEMAND_FREEZE_REACTIVE_III_T_tOneXLDBx1;
		break;
	case OI_G_REACTIVE_IV_FREEZE_DEMAND:
		db_type = JC_DBASE_DEMAND_FREEZE_REACTIVE_IV_T_tOneXLDBx1;
		break;
	case OI_G_APPARENT_POS_FREEZE_DEMAND:
		db_type = JC_DBASE_DEMAND_FREEZE_APPARENT_POS_T_tOneXLDBx1;
		break;
	case OI_G_APPARENT_NEG_FREEZE_DEMAND:
		db_type = JC_DBASE_DEMAND_FREEZE_APPARENT_NEG_T_tOneXLDBx1;
		break;	
	default:
		return _Get_oad_data_undefined(dwOAD, pTx);
	}

	/* 相别 */
	if((oi & 0x000F) != 0x00)
	{
		return _Get_oad_data_undefined(dwOAD, pTx);
	}
	
	/* 索引+属性 */
	switch (attr)
	{
	case 0x02:	/* 最大需量及发生时刻 */
		switch (index)
		{
		case 0:	//总及费率
			*p++ = dt_array;
			*p++ = 1;

			Get_Data_From_JC_Dbase(db_type, (void *)&TmpDemand, NULL);
			*p++ = dt_structure;
			*p++ = 2;
			
			/* 最大需量值 */
			dwVal = (uint32)(TmpDemand.XL_max);
			if((db_type ==JC_DBASE_DEMAND_FREEZE_REACTIVE_POS_T_tOneXLDBx1) || (db_type == JC_DBASE_DEMAND_FREEZE_REACTIVE_NEG_T_tOneXLDBx1))
			{
				*p++ = dt_double_long;
				p += gdw698Buf_double_long(p, (int32 *)&dwVal, TD21);					
			}
			else
			{
				*p++ = dt_double_long_unsigned;
				p += gdw698Buf_double_long_unsigned(p, (uint32*)&dwVal, TD21);
			}
			
			/* 最大需量发生时刻 */
			*p++ = dt_datetime_s;
			if(TmpDemand.tim_sec==0)
			{
				memset(&datetims,0,sizeof(DATETIME_S));
			}
			else
			{
				Sec2Time(TmpDemand.tim_sec, &ttim);
				datetims.year = ttim.wYear;
				datetims.month = ttim.Mon;
				datetims.day = ttim.Day;
				datetims.hour = ttim.Hour;
				datetims.minute = ttim.Min;
				datetims.second = ttim.Sec;
			}
			p += gdw698buf_DATETIME_S(p, &datetims, TD21);

			break;
		default:
			return _Get_oad_data_undefined(dwOAD, pTx);
		}
		break;
	default:
		return _Get_oad_data_undefined(dwOAD, pTx);
	}

	*pTx = 1; //choice
	return (uint16)(p - pTx);		
}

/*	获取OI-2000 电压数据 */
static uint16 _Get_oad_data_var_VOL(uint32 dwOAD, uint8 *pTx)
{
uint8 *p = pTx + 1;
uint8 attr = LHBYTE(dwOAD);
uint8 index = LLBYTE(dwOAD);
uint8 i;
uint16 wVal;
uint16 Vol[PH_NUM];

	Get_Data_From_JC_Dbase(JC_DBASE_MMXU_VOL_WORDx3, (void *)Vol, NULL);
	switch (attr)
	{
	case 0x02:
		switch (index)
		{
		case 0:
			*p++ = dt_array;
			*p++ = PH_NUM;
			for(i = 0 ; i < PH_NUM ; i++)
			{
				*p++ = dt_long_unsigned;
				wVal = Vol[i] ;
				p+= gdw698Buf_long_unsigned(p, &wVal, TD21);
			}
			break;
		case 1:
		case 2:
		case 3:
			*p++ = dt_long_unsigned;
			wVal = Vol[index-1] ;
			p+= gdw698Buf_long_unsigned(p, &wVal, TD21);
			break;
		default:
			return _Get_oad_data_undefined(dwOAD, pTx);
		}
		break;
	default:
		return _Get_oad_data_undefined(dwOAD, pTx);
	}
	*pTx = 1; //choice
	return (uint16)(p - pTx);
}

/*	获取OI 2001 电流数据 */
static uint16 _Get_oad_data_var_CUR(uint32 dwOAD, uint8 *pTx)
{
uint8 *p = pTx + 1;
uint8 attr = LHBYTE(dwOAD);
uint8 index = LLBYTE(dwOAD);
uint8 i;
int lVal;
int Cur[PH_NUM + 1];

	Get_Data_From_JC_Dbase(JC_DBASE_MMXU_CUR_INTx3, (void *)Cur, NULL);
	Get_Data_From_JC_Dbase(JC_DBASE_MMXU_CUR_I0_INTx1, (void *)&Cur[PH_N], NULL);

	switch (attr)
	{
	case 0x02:
		switch (index)
		{
		case 0:
			*p++ = dt_array;
			*p++ = PH_NUM;
			for(i=0;i<PH_NUM;i++)
			{
				*p++ = dt_double_long;
				lVal = Cur[i];
				p+= gdw698Buf_double_long(p, (int32 *)&lVal, TD21);
			}
			break;
		case 1:
		case 2:
		case 3:
			*p++ = dt_double_long;
			lVal = Cur[index - 1];
			p+= gdw698Buf_double_long(p, (int32 *)&lVal, TD21);
			break;
		default:
			return _Get_oad_data_undefined(dwOAD, pTx);
		}
		break;
	case 0x04:
		*p++ = dt_double_long;
		lVal = Cur[PH_N];
		p+= gdw698Buf_double_long(p, (int32 *)&lVal, TD21);
		break;
	case 0x06:
		Get_Data_From_JC_Dbase(JC_DBASE_MMXU_CUR_ZERO_INTx1, (void *)&Cur[PH_N], NULL);
		*p++ = dt_double_long;
		lVal = Cur[PH_N];
		p+= gdw698Buf_double_long(p, (int32 *)&lVal, TD21);
		break;
	default:
		return _Get_oad_data_undefined(dwOAD, pTx);
	}
	*pTx = 1; //choice
	return (uint16)(p - pTx);
}

/*	获取电压相角数据 */
static uint16 _Get_oad_data_var_AngU(uint32 dwOAD, uint8 *pTx)
{
uint8 *p = pTx + 1;
uint8 attr = LHBYTE(dwOAD);
uint8 index = LLBYTE(dwOAD);
uint8 i;
uint16 wVal;
uint16 Ang_U[PH_NUM];

	Get_Data_From_JC_Dbase(JC_DBASE_MMXU_ANG_U_WORDx3, (void *)Ang_U, NULL);
	
	switch (attr)
	{
	case 0x02:
		switch (index)
		{
		case 0:
			*p++ = dt_array;
			*p++ = PH_NUM;
			for(i=0;i<PH_NUM;i++)
			{
				*p++ = dt_long_unsigned;
				wVal = Ang_U[i];
				p+= gdw698Buf_long_unsigned(p, &wVal, TD21);
			}
			break;
		case 1:
		case 2:
		case 3:
			*p++ = dt_long_unsigned;
			wVal = Ang_U[index - 1];
			p+= gdw698Buf_long_unsigned(p, &wVal, TD21);
			break;
		default:
			return _Get_oad_data_undefined(dwOAD, pTx);
		}
		break;
	default:
		return _Get_oad_data_undefined(dwOAD, pTx);
	}
	*pTx = 1; //choice
	return (uint16)(p - pTx);
}

/*	获取电流相角数据 */
static uint16 _Get_oad_data_var_AngI(uint32 dwOAD, uint8 *pTx)
{
uint8 *p = pTx + 1;
uint8 attr = LHBYTE(dwOAD);
uint8 index = LLBYTE(dwOAD);
uint8 i;
uint16 wVal;
uint16 Ang_I[PH_NUM];

	Get_Data_From_JC_Dbase(JC_DBASE_MMXU_ANG_I_WORDx3, (void *)Ang_I, NULL);

	switch (attr)
	{
	case 0x02:		//电流相角
		switch (index)
		{
		case 0:
			*p++ = dt_array;
			*p++ = PH_NUM;
			for(i=0;i<PH_NUM;i++)
			{
				*p++ = dt_long_unsigned;
				wVal = Ang_I[i];
				p+= gdw698Buf_long_unsigned(p, &wVal, TD21);
			}
			break;
		case 1:
		case 2:
		case 3:
			*p++ = dt_long_unsigned;
			wVal = Ang_I[index - 1];
			p+= gdw698Buf_long_unsigned(p, &wVal, TD21);
			break;
		default:
			return _Get_oad_data_undefined(dwOAD, pTx);
		}
		break;
	default:
		return _Get_oad_data_undefined(dwOAD, pTx);
	}
	*pTx = 1; //choice
	return (uint16)(p - pTx);
}

/*	获取辅助电源电压数据 */
static uint16 _Get_oad_data_var_aux(uint32 dwOAD, uint8 *pTx)
{
uint8 *p = pTx + 1;
uint8 attr = LHBYTE(dwOAD);
uint16 wVal;
BOOL bRc;

	switch (attr)
	{
	case 0x02:
		bRc = Get_Data_From_JC_Dbase(JC_DBASE_MMXU_AUX_WORDx1, (void *)&wVal, NULL);		
		break;
	default:
		return _Get_oad_data_undefined(dwOAD, pTx);
	}
	if (bRc)
	{
		*p++ = dt_long_unsigned;
		p += gdw698Buf_long_unsigned(p,&wVal,TD21);	
		*pTx = 1; //choice
	}
	else
		*pTx = 0; //choice
	return (uint16)(p - pTx);
}

/*	获取电压电流相角数据 */
static uint16 _Get_oad_data_var_AngUI(uint32 dwOAD, uint8 *pTx)
{
uint8 *p = pTx + 1;
uint8 attr = LHBYTE(dwOAD);
uint8 index = LLBYTE(dwOAD);
uint8 i;
uint16 wVal;
uint16 Ang_UI[PH_NUM];

	Get_Data_From_JC_Dbase(JC_DBASE_MMXU_ANG_UI_WORDx3, (void *)Ang_UI, NULL);

	switch (attr)
	{
	case 0x02:		//电压电流相角
		switch (index)
		{
		case 0:
			*p++ = dt_array;
			*p++ = PH_NUM;
			for(i=0;i<PH_NUM;i++)
			{
				*p++ = dt_long_unsigned;
				wVal = Ang_UI[i];
				p+= gdw698Buf_long_unsigned(p, &wVal, TD21);
			}
			break;
		case 1:
		case 2:
		case 3:
			*p++ = dt_long_unsigned;
			wVal = Ang_UI[index - 1];
			p+= gdw698Buf_long_unsigned(p, &wVal, TD21);
			break;
		default:
			return _Get_oad_data_undefined(dwOAD, pTx);
		}
		break;
	default:
		return _Get_oad_data_undefined(dwOAD, pTx);
	}
	*pTx = 1; //choice
	return (uint16)(p - pTx);
}

/*	获取有功功率数据 */
static uint16 _Get_oad_data_var_P(uint32 dwOAD, uint8 *pTx)
{
uint8 *p = pTx + 1;
uint8 attr = LHBYTE(dwOAD);
uint8 index = LLBYTE(dwOAD);
uint8 i;
int lVal;
int PQS[PH_NUM + 1];

	Get_Data_From_JC_Dbase(JC_DBASE_MMXU_P_INTx4, (void *)PQS, NULL);

	switch(attr)
	{
	case 0x02:
		switch (index)
		{
		case 0:
			*p++ = dt_array;
			*p++ = PH_NUM+1;
			for(i=0;i<(PH_NUM+1);i++)
			{
				*p++ = dt_double_long;
				lVal = PQS[ph_remap[i]];
				p+= gdw698Buf_double_long(p, (int32 *)&lVal, TD21);
			}
			break;
		case 1:
		case 2:
		case 3:
		case 4:
			*p++ = dt_double_long;
			lVal = PQS[ph_remap[index - 1]];
			p+= gdw698Buf_double_long(p, (int32 *)&lVal, TD21);
			break;
		default:
			return _Get_oad_data_undefined(dwOAD, pTx);
		}
		break;
	default:
		return _Get_oad_data_undefined(dwOAD, pTx);
	}
	*pTx = 1; //choice
	return (uint16)(p - pTx);
}

/*	获取无功功率数据 */
static uint16 _Get_oad_data_var_Q(uint32 dwOAD, uint8 *pTx)
{
uint8 *p = pTx + 1;
uint8 attr = LHBYTE(dwOAD);
uint8 index = LLBYTE(dwOAD);
uint8 i;
int lVal;
int PQS[PH_NUM + 1];

	Get_Data_From_JC_Dbase(JC_DBASE_MMXU_Q_INTx4, (void *)PQS, NULL);

	switch(attr)
	{
	case 0x02:
		switch (index)
		{
		case 0:
			*p++ = dt_array;
			*p++ = PH_NUM+1;
			for(i=0;i<(PH_NUM+1);i++)
			{
				*p++ = dt_double_long;
				lVal = PQS[ph_remap[i]];
				p+= gdw698Buf_double_long(p, (int32 *)&lVal, TD21);
			}
			break;
		case 1:
		case 2:
		case 3:
		case 4:
			*p++ = dt_double_long;
			lVal = PQS[ph_remap[index - 1]];
			p+= gdw698Buf_double_long(p, (int32 *)&lVal, TD21);
			break;
		default:
			return _Get_oad_data_undefined(dwOAD, pTx);
		}
		break;
	default:
		return _Get_oad_data_undefined(dwOAD, pTx);
	}
	*pTx = 1; //choice
	return (uint16)(p - pTx);
}

/*	获取视在功率数据 */
static uint16 _Get_oad_data_var_S(uint32 dwOAD, uint8 *pTx)
{
uint8 *p = pTx + 1;
uint8 attr = LHBYTE(dwOAD);
uint8 index = LLBYTE(dwOAD);
uint8 i;
int lVal;
int PQS[PH_NUM + 1];

	Get_Data_From_JC_Dbase(JC_DBASE_MMXU_S_INTx4, (void *)PQS, NULL);

	switch(attr)
	{
	case 0x02:
		switch (index)
		{
		case 0:
			*p++ = dt_array;
			*p++ = PH_NUM+1;
			for(i=0;i<(PH_NUM+1);i++)
			{
				*p++ = dt_double_long;
				lVal = PQS[ph_remap[i]];
				p+= gdw698Buf_double_long(p, (int32 *)&lVal, TD21);
			}
			break;
		case 1:
		case 2:
		case 3:
		case 4:
			*p++ = dt_double_long;
			lVal = PQS[ph_remap[index - 1]];
			p+= gdw698Buf_double_long(p, (int32 *)&lVal, TD21);
			break;
		default:
			return _Get_oad_data_undefined(dwOAD, pTx);
		}
		break;
	default:
		return _Get_oad_data_undefined(dwOAD, pTx);
	}
	*pTx = 1; //choice
	return (uint16)(p - pTx);
}

/*	获取1分钟平均功率 */
static uint16 _Get_oad_data_var_P_Permin(uint32 dwOAD, uint8 *pTx)
{
uint8 *p = pTx + 1;
uint8 attr = LHBYTE(dwOAD);
uint8 index = LLBYTE(dwOAD);
uint8 i;
int lVal;
int PQS[PH_NUM + 1];

	Get_Data_From_JC_Dbase(JC_DBASE_MMXU_P_MIN_INTx4, (void *)PQS, NULL);

	switch(attr)
	{
	case 0x02:
		switch (index)
		{
		case 0:
			*p++ = dt_array;
			*p++ = PH_NUM+1;
			for(i=0;i<(PH_NUM+1);i++)
			{
				*p++ = dt_double_long;
				lVal = PQS[ph_remap[i]];
				p+= gdw698Buf_double_long(p, (int32 *)&lVal, TD21);
			}
			break;
		case 1:
		case 2:
		case 3:
		case 4:
			*p++ = dt_double_long;
			lVal = PQS[ph_remap[index - 1]];
			p+= gdw698Buf_double_long(p, (int32 *)&lVal, TD21);
			break;
		default:
			return _Get_oad_data_undefined(dwOAD, pTx);
		}
		break;
	default:
		return _Get_oad_data_undefined(dwOAD, pTx);
	}
	*pTx = 1; //choice
	return (uint16)(p - pTx);
}

/*	获取功率因数数据 */
static uint16 _Get_oad_data_var_COS(uint32 dwOAD, uint8 *pTx)
{
uint8 *p = pTx + 1;
uint8 attr = LHBYTE(dwOAD);
uint8 index = LLBYTE(dwOAD);
uint8 i;
int16 sVal;
int16 Cos[PH_NUM + 1];

	Get_Data_From_JC_Dbase(JC_DBASE_MMXU_PF_SHORTx4, (void *)Cos, NULL);

	switch (attr)
	{
	case 0x02:
		switch (index)
		{
		case 0:
			*p++ = dt_array;
			*p++ = PH_NUM+1;
			for(i=0;i<(PH_NUM+1);i++)
			{
				*p++ = dt_long;
				sVal = Cos[ph_remap[i]];
				p+= gdw698Buf_long(p, &sVal, TD21);
			}
			break;
		case 1:
		case 2:
		case 3:
		case 4:
			*p++ = dt_long;
			sVal = Cos[ph_remap[index - 1]];
			p+= gdw698Buf_long(p, &sVal, TD21);
			break;
		default:
			return _Get_oad_data_undefined(dwOAD, pTx);
		}
		break;
	default:
		return _Get_oad_data_undefined(dwOAD, pTx);
	}
	*pTx = 1; //choice
	return (uint16)(p - pTx);
}

/*	获取频率数据 */
static uint16 _Get_oad_data_var_Freq(uint32 dwOAD, uint8 *pTx)
{
uint8 *p = pTx + 1;
uint8 attr = LHBYTE(dwOAD);
uint16 freq;
	
	Get_Data_From_JC_Dbase(JC_DBASE_MMXU_FREQ_WORDx1, (void *)&freq, NULL);

	switch(attr)
	{
	case 0x02:
		*p++ = dt_long_unsigned;
		p+= gdw698Buf_long_unsigned(p, &freq, TD21);
		break;
	default:
		return _Get_oad_data_undefined(dwOAD, pTx);
	}
	*pTx = 1; //choice
	return (uint16)(p - pTx);
}

/*	获取温度数据 */
static uint16 _Get_oad_data_var_Temp(uint32 dwOAD, uint8 *pTx)
{
uint8 *p = pTx + 1;
uint8 attr = LHBYTE(dwOAD);
int16 temp;
	
	Get_Data_From_JC_Dbase(JC_DBASE_MMXU_TEMP_SHORTx1, (void *)&temp, NULL);
	
	switch (attr)
	{
	case 0x02:
		*p++ = dt_long;
		p+= gdw698Buf_long(p, &temp, TD21);
		break;
	default:
		return _Get_oad_data_undefined(dwOAD, pTx);
	}
	*pTx = 1; //choice
	return (uint16)(p - pTx);
}

/*	获取时钟电池电压数据 */
static uint16 _Get_oad_data_var_Batv(uint32 dwOAD, uint8 *pTx)
{
uint8 *p = pTx + 1;
uint8 attr = LHBYTE(dwOAD);
int16 batv;
	
	Get_Data_From_JC_Dbase(JC_DBASE_MMXU_BATV_SHORTx1, (void *)&batv, NULL);
	
	switch (attr)
	{
	case 0x02:
		*p++ = dt_long_unsigned;
		p+= gdw698Buf_long_unsigned(p, (uint16*)&batv, TD21);
		break;
	default:
		return _Get_oad_data_undefined(dwOAD, pTx);
	}
	*pTx = 1; //choice
	return (uint16)(p - pTx);
}

/*	获取电表运行状态字数据 */
static uint16 _Get_oad_data_var_MeterWord(uint32 dwOAD, uint8 *pTx)
{
uint8 *p = pTx + 1;
uint8 attr = LHBYTE(dwOAD);
uint8 index = LLBYTE(dwOAD);
uint8 i,Tmp[2];
uint32 len;
uint16 MeterWord[7];
uint16 wVal;

	if (FALSE == GetNormalData(0,0x0C,0x040005FF,(uint8 *)MeterWord,sizeof(MeterWord)))
		Get_MetStat(MeterWord);
	switch (attr)
	{
	case 0x02:
		switch (index)
		{
		case 0:
			*p++ = dt_array;
			len = 7;
			p += gdw698Buf_Num(p, &len,TD21);

			for(i=0;i<7;i++)
			{
				*p++ = dt_bit_string;
				wVal = MeterWord[i];
				len = sizeof(uint16) * 8;
				p += gdw698Buf_Num(p, &len,TD21);
				Tmp[0]	= LOBYTE(wVal);
				Tmp[1]	= HIBYTE(wVal);
				gdw698buf_Bit8Str(p,&Tmp[0],TD21);
				p++;
				gdw698buf_Bit8Str(p,&Tmp[1],TD21);
				p++;
			}
			break;
		case 1:
		case 2:
		case 3:
		case 4:
		case 5:
		case 6:
		case 7:
			*p++ = dt_bit_string;
			wVal = MeterWord[index - 1];
			len = sizeof(uint16) * 8;
			p += gdw698Buf_Num(p, &len,TD21);
			Tmp[0]	= LOBYTE(wVal);
			Tmp[1]	= HIBYTE(wVal);
			gdw698buf_Bit8Str(p,&Tmp[0],TD21);
			p++;
			gdw698buf_Bit8Str(p,&Tmp[1],TD21);
			p++;			
			break;
		default:
			return _Get_oad_data_undefined(dwOAD, pTx);
		}
		break;
	default:
		return _Get_oad_data_undefined(dwOAD, pTx);
	}
	*pTx = 1; //choice
	return (uint16)(p - pTx);
}

/*	获取当前有功需量 */
static uint16 _Get_oad_data_var_P_Demand(uint32 dwOAD, uint8 *pTx)
{
uint8 *p = pTx + 1;
uint8 attr = LHBYTE(dwOAD);
int lVal;

	switch (attr)
	{
	case 0x02:
		*p++ = dt_double_long;
		Get_Data_From_JC_Dbase(JC_DBASE_DEMAND_RT_XL_P_INTx1, (void *)&lVal, NULL);
		p += gdw698Buf_double_long(p, (int32 *)&lVal, TD21);
		break;
	default:
		return _Get_oad_data_undefined(dwOAD, pTx);
	}
	*pTx = 1; //choice
	return (uint16)(p - pTx);
}

/*	获取当前无功需量 */
static uint16 _Get_oad_data_var_Q_Demand(uint32 dwOAD, uint8 *pTx)
{
uint8 *p = pTx + 1;
uint8 attr = LHBYTE(dwOAD);
int lVal;

	switch (attr)
	{
	case 0x02:
		*p++ = dt_double_long;
		Get_Data_From_JC_Dbase(JC_DBASE_DEMAND_RT_XL_Q_INTx1, (void *)&lVal, NULL);
		p += gdw698Buf_double_long(p, (int32 *)&lVal, TD21);
		break;
	default:
		return _Get_oad_data_undefined(dwOAD, pTx);
	}
	*pTx = 1; //choice
	return (uint16)(p - pTx);
}

/*	获取当前视在需量 */
static uint16 _Get_oad_data_var_S_Demand(uint32 dwOAD, uint8 *pTx)
{
uint8 *p = pTx + 1;
uint8 attr = LHBYTE(dwOAD);
int lVal;

	switch (attr)
	{
	case 0x02:
		*p++ = dt_double_long;
		Get_Data_From_JC_Dbase(JC_DBASE_DEMAND_RT_XL_S_INTx1, (void *)&lVal, NULL);
		p += gdw698Buf_double_long(p, (int32 *)&lVal, TD21);
		break;
	default:
		return _Get_oad_data_undefined(dwOAD, pTx);
	}
	*pTx = 1; //choice
	return (uint16)(p - pTx);
}

/*	获取电压不平衡 */
static uint16 _Get_oad_data_var_U_UNBALANCE(uint32 dwOAD, uint8 *pTx)
{
uint8 *p = pTx + 1;
uint8 attr = LHBYTE(dwOAD);
uint16 wVal;
	
	Get_Data_From_JC_Dbase(JC_DBASE_MMXU_U_UNBALANCE_WORDx1, (void *)&wVal, NULL);

	switch (attr)
	{
	case 0x02:
		*p++ = dt_long_unsigned;
		p+= gdw698Buf_long_unsigned(p, &wVal, TD21);
		break;
	default:
		return _Get_oad_data_undefined(dwOAD, pTx);
	}
	*pTx = 1; //choice
	return (uint16)(p - pTx);
}

/*	获取电流不平衡 */
static uint16 _Get_oad_data_var_I_UNBALANCE(uint32 dwOAD, uint8 *pTx)
{
uint8 *p = pTx + 1;
uint8 attr = LHBYTE(dwOAD);
uint16 wVal;
	
	Get_Data_From_JC_Dbase(JC_DBASE_MMXU_I_UNBALANCE_WORDx1, (void *)&wVal, NULL);

	switch (attr)
	{
	case 0x02:
		*p++ = dt_long_unsigned;
		p+= gdw698Buf_long_unsigned(p, &wVal, TD21);
		break;
	default:
		return _Get_oad_data_undefined(dwOAD, pTx);
	}
	*pTx = 1; //choice
	return (uint16)(p - pTx);
}

/*	获取负载率 */
static uint16 _Get_oad_data_var_LoadRatio(uint32 dwOAD, uint8 *pTx)
{
uint8 *p = pTx + 1;
uint8 attr = LHBYTE(dwOAD);
uint16 wVal;
	
	Get_Data_From_JC_Dbase(JC_DBASE_MMXU_LOADRATIO_WORDx1, (void *)&wVal, NULL);

	switch (attr)
	{
	case 0x02:
		*p++ = dt_long_unsigned;
		p+= gdw698Buf_long_unsigned(p, &wVal, TD21);
		break;
	default:
		return _Get_oad_data_undefined(dwOAD, pTx);
	}
	*pTx = 1; //choice
	return (uint16)(p - pTx);
}

/*	获取谐波电压数据 */
static uint16 _Get_oad_data_var_HarmU(uint32 dwOAD, uint8 *pTx)
{
uint8 *p = pTx + 1;
uint8 attr = LHBYTE(dwOAD);
uint8 index = LLBYTE(dwOAD);
uint8 i;
uint32 num;
uint16 harmVal[HAMONIC_ANYSIS_NUM];
int16 sVal;

	switch (attr)
	{
	case 0x02:
	case 0x03:
	case 0x04:
		Get_Data_From_JC_Dbase((uint8)(JC_DBASE_HARM_UA_PERCENT_WORDx41 + attr - 0x02), (void *)harmVal, NULL);
		if(index == 0)
		{
			*p++ = dt_array;
			num = HAMONIC_ANYSIS_NUM;
			p += gdw698Buf_Num(p, &num, TD21);
			for(i=0;i<num;i++)
			{
				*p++ = dt_long;
				sVal = (int16)(harmVal[i]);
				p += gdw698Buf_long(p, &sVal, TD21);
			}
		}
		else if(index > HAMONIC_ANYSIS_NUM)
		{
			return _Get_oad_data_undefined(dwOAD, pTx);
		}
		else
		{
			*p++ = dt_long;
			sVal = (int16)(harmVal[index - 1]);
			p += gdw698Buf_long(p, &sVal, TD21);
		}
		break;
	case 0x05:
		*p++ = dt_unsigned;
		*p++ = HAMONIC_ANYSIS_NUM;
		break;
	default:
		return _Get_oad_data_undefined(dwOAD, pTx);
	}
	*pTx = 1; //choice
	return (uint16)(p - pTx);
}

/*	获取谐波电流数据 */
static uint16 _Get_oad_data_var_HarmI(uint32 dwOAD, uint8 *pTx)
{
uint8 *p = pTx + 1;
uint8 attr = LHBYTE(dwOAD);
uint8 index = LLBYTE(dwOAD);
uint8 i;
uint32 num;
uint16 harmVal[HAMONIC_ANYSIS_NUM];
int16 sVal;

	switch (attr)
	{
	case 0x02:
	case 0x03:
	case 0x04:
		Get_Data_From_JC_Dbase((uint8)(JC_DBASE_HARM_IA_PERCENT_WORDx41 + attr - 0x02), (void *)harmVal, NULL);	
		if(index == 0)
		{
			*p++ = dt_array;
			num = HAMONIC_ANYSIS_NUM;
			p += gdw698Buf_Num(p, &num, TD21);
			for(i=0;i<num;i++)
			{
				*p++ = dt_long;
				sVal = (int16)(harmVal[i]);
				p += gdw698Buf_long(p, &sVal, TD21);
			}
		}
		else if(index > HAMONIC_ANYSIS_NUM)
		{
			return _Get_oad_data_undefined(dwOAD, pTx);
		}
		else
		{
			*p++ = dt_long;
			sVal = (int16)(harmVal[index - 1]);
			p += gdw698Buf_long(p, &sVal, TD21);
		}
		break;
	case 0x05:
		*p++ = dt_unsigned;
		*p++ = HAMONIC_ANYSIS_NUM;
		break;
	default:
		return _Get_oad_data_undefined(dwOAD, pTx);
	}
	*pTx = 1; //choice
	return (uint16)(p - pTx);
}



/*	获取谐波电压数据 */
static uint16 _Get_oad_data_var_HarmV(uint32 dwOAD, uint8 *pTx)
{
uint8 *p = pTx + 1;
uint8 attr = LHBYTE(dwOAD);
uint8 index = LLBYTE(dwOAD);
uint8 i;
uint32 num;
uint16 harmVal[HAMONIC_ANYSIS_NUM];
uint16 sVal;

	switch (attr)
	{
	case 0x02:
	case 0x03:
	case 0x04:
		Get_Data_From_JC_Dbase((uint8)(JC_DBASE_HARM_UA_Harm_WORDx41 + attr - 0x02), (void *)harmVal, NULL);
		if(index == 0)
		{
			*p++ = dt_array;
			num = HAMONIC_ANYSIS_NUM;
			p += gdw698Buf_Num(p, &num, TD21);
			for(i=0;i<num;i++)
			{
				*p++ = dt_long_unsigned;
				sVal = (WORD)(harmVal[i]);
				p += gdw698Buf_long_unsigned(p, &sVal, TD21);
			}
		}
		else if(index > HAMONIC_ANYSIS_NUM)
		{
			return _Get_oad_data_undefined(dwOAD, pTx);
		}
		else
		{
			*p++ = dt_long_unsigned;
			sVal = (WORD)(harmVal[index - 1]);
			p += gdw698Buf_long_unsigned(p, &sVal, TD21);
		}
		break;
	case 0x05:
		*p++ = dt_unsigned;
		*p++ = HAMONIC_ANYSIS_NUM;
		break;
	default:
		return _Get_oad_data_undefined(dwOAD, pTx);
	}
	*pTx = 1; //choice
	return (uint16)(p - pTx);
}


/*	获取谐波电流数据 */
static uint16 _Get_oad_data_var_HarmC(uint32 dwOAD, uint8 *pTx)
{
uint8 *p = pTx + 1;
uint8 attr = LHBYTE(dwOAD);
uint8 index = LLBYTE(dwOAD);
uint8 i;
uint32 num;
int harmVal[HAMONIC_ANYSIS_NUM];
int32 sVal;

	switch (attr)
	{
	case 0x02:
	case 0x03:
	case 0x04:
		Get_Data_From_JC_Dbase((uint8)(JC_DBASE_HARM_IA_Harm_INTx41 + attr - 0x02), (void *)harmVal, NULL);	
		if(index == 0)
		{
			*p++ = dt_array;
			num = HAMONIC_ANYSIS_NUM;
			p += gdw698Buf_Num(p, &num, TD21);
			for(i=0;i<num;i++)
			{
				*p++ = dt_double_long;
				sVal = (int)(harmVal[i]);
				p += gdw698Buf_double_long(p, &sVal, TD21);
			}
		}
		else if(index > HAMONIC_ANYSIS_NUM)
		{
			return _Get_oad_data_undefined(dwOAD, pTx);
		}
		else
		{
			*p++ = dt_double_long;
			sVal = (int)(harmVal[index - 1]);
			p += gdw698Buf_double_long(p, &sVal, TD21);
		}
		break;
	case 0x05:
		*p++ = dt_unsigned;
		*p++ = HAMONIC_ANYSIS_NUM;
		break;
	default:
		return _Get_oad_data_undefined(dwOAD, pTx);
	}
	*pTx = 1;
	return (uint16)(p - pTx);
}

/*	获取谐波有功功率数据 */
static uint16 _Get_oad_data_var_HarmP(uint32 dwOAD, uint8 *pTx)
{
uint8 *p = pTx + 1;
uint8 attr = LHBYTE(dwOAD);
uint8 index = LLBYTE(dwOAD);
uint8 i;
uint8 j;
uint32 num;
int32 harmVal[HAMONIC_ANYSIS_NUM];
int32 sVal;

	switch (attr)
	{
	case 0x02:
	case 0x03:
	case 0x04:
		memset(harmVal,0,sizeof(harmVal));
		Get_Data_From_JC_Dbase((uint8)(JC_DBASE_HARM_PA_Harm_INTx41 + attr - 0x02), (void *)harmVal, NULL);
		if(index == 0)
		{
			*p++ = dt_array;
			num = HAMONIC_ANYSIS_NUM;
			p += gdw698Buf_Num(p, &num, TD21);
			for(i=0;i<num;i++)
			{
				*p++ = dt_double_long;
				sVal = harmVal[i];
				p += gdw698Buf_double_long(p, &sVal, TD21);
			}
		}
		else if (index <= HAMONIC_ANYSIS_NUM)
		{
			*p++ = dt_double_long;
			sVal = (int)(harmVal[index - 1]);
			p += gdw698Buf_double_long(p, &sVal, TD21);
		}
		else
			return _Get_oad_data_undefined(dwOAD, pTx);
		break;
	case 0x05:
		*p++ = dt_unsigned;
		*p++ = HAMONIC_ANYSIS_NUM;
		break;
	case 0x07:
		{
			int32 HarmPT[HAMONIC_ANYSIS_NUM];

			memset(HarmPT,0,sizeof(HarmPT));
			for(i=0;i<PH_NUM;i++)
			{
				memset(harmVal,0,sizeof(harmVal));
				Get_Data_From_JC_Dbase((uint8)(JC_DBASE_HARM_PA_Harm_INTx41 + i), (void *)harmVal, NULL);
				for(j=0;j<HAMONIC_ANYSIS_NUM;j++)
					HarmPT[j] += harmVal[j];			
			}

			if(index == 0)
			{
				*p++ = dt_array;
				num = HAMONIC_ANYSIS_NUM;
				p += gdw698Buf_Num(p, &num, TD21);
				for(i=0;i<num;i++)
				{
					*p++ = dt_double_long;
					sVal = HarmPT[i];
					p += gdw698Buf_double_long(p, &sVal, TD21);
				}
			}
			else if (index <= HAMONIC_ANYSIS_NUM)
			{
				*p++ = dt_double_long;
				sVal = (int)(HarmPT[index - 1]);
				p += gdw698Buf_double_long(p, &sVal, TD21);
			}
			else
				return _Get_oad_data_undefined(dwOAD, pTx);

		}
		break;
	default:
		return _Get_oad_data_undefined(dwOAD, pTx);
	}
	*pTx = 1;
	return (uint16)(p - pTx);
}

/*	获取谐波电压电流相角 */
static uint16 _Get_oad_data_var_HarmAng(uint32 dwOAD, uint8 *pTx)
{
uint8 *p = pTx + 1;
uint8 attr = LHBYTE(dwOAD);
uint8 index = LLBYTE(dwOAD);
uint8 i;
uint32 num;
uint16 harmAng_Val[HAMONIC_ANYSIS_NUM];
uint16 wVal;
	
	switch (attr)
	{
	case 0x02:
	case 0x03:
	case 0x04:
		memset(harmAng_Val,0,sizeof(harmAng_Val));
		Get_Data_From_JC_Dbase((uint8)(JC_DBASE_HARM_ANGA_WORDx21+attr-2), (void *)harmAng_Val, NULL);
		if(index == 0)
		{
			*p++ = dt_array;
			num = HAMONIC_ANYSIS_NUM;
			p += gdw698Buf_Num(p, &num, TD21);
			for(i=0;i<num;i++)
			{
				*p++ = dt_long_unsigned;
				wVal = harmAng_Val[i];
				p += gdw698Buf_long_unsigned(p, &wVal, TD21);
			}
		}
		else if(index <= HAMONIC_ANYSIS_NUM)
		{
			*p++ = dt_long_unsigned;
			wVal = harmAng_Val[index - 1];
			p += gdw698Buf_long_unsigned(p, &wVal, TD21);
		}
		else
			return _Get_oad_data_undefined(dwOAD, pTx);
		break;
	default:
		return _Get_oad_data_undefined(dwOAD, pTx);
	}
	*pTx = 1;
	return (uint16)(p - pTx);
}

/*	获取电压合格率统计数据 */
static uint16 _Get_oad_data_vol_Static(uint32 dwMain,uint32 dwOAD, uint8 *pTx)
{
uint8 *p = pTx + 1;
uint8 attr = LHBYTE(dwOAD);
tVOLSTATINFO tStaInfo;
BOOL bRc;
uint16 wPassRate;
uint16 wOverRate;

	switch (attr)
	{
	case 0x02:
		if (HIWORD(dwOAD) == 0x2130)
			bRc = Get_Data_From_JC_Dbase((uint8)(PH_NUM+JC_DBASE_VOL_A_STAT_DAY_tVOLSTATINFOx1), (void *)&tStaInfo, NULL);
		else
			bRc = Get_Data_From_JC_Dbase((uint8)(HIWORD(dwOAD)-0x2131+JC_DBASE_VOL_A_STAT_DAY_tVOLSTATINFOx1), (void *)&tStaInfo, NULL);
		break;
	case 0x03:
		if (HIWORD(dwOAD) == 0x2130)
			bRc = Get_Data_From_JC_Dbase((uint8)(PH_NUM+JC_DBASE_VOL_A_STAT_MON_tVOLSTATINFOx1), (void *)&tStaInfo, NULL);
		else
			bRc = Get_Data_From_JC_Dbase((uint8)(HIWORD(dwOAD)-0x2131+JC_DBASE_VOL_A_STAT_MON_tVOLSTATINFOx1), (void *)&tStaInfo, NULL);
		break;
	default :
		bRc = FALSE;
		break;
	}

	if (bRc)
	{
		*p++	= dt_structure;
		*p++	= 9;
		
		*p++	= dt_long_unsigned;
		p	+= gdw698Buf_long_unsigned(p,&tStaInfo.run_mins,TD21);			//电压监测时间

		*p++	= dt_long_unsigned;
		if (tStaInfo.run_mins)
			wPassRate = (uint16)((tStaInfo.pass_mins*10000)/tStaInfo.run_mins);
		else
			wPassRate = 10000;												//监测时间为0时认为电压合格		
		p	+= gdw698Buf_long_unsigned(p,&wPassRate,TD21);					//电压合格率

		*p++	= dt_long_unsigned;
		wOverRate = (uint16)(10000-wPassRate);
		p	+= gdw698Buf_long_unsigned(p,&wOverRate,TD21);					//电压超限率
		
		*p++	= dt_long_unsigned;
		p	+= gdw698Buf_long_unsigned(p,&tStaInfo.overup_mins,TD21);		//电压超上限时间
		
		*p++	= dt_long_unsigned;
		p	+= gdw698Buf_long_unsigned(p,&tStaInfo.overdown_mins,TD21);		//电压超下限时间
		
		*p++	= dt_long_unsigned;
		p	+= gdw698Buf_long_unsigned(p,&tStaInfo.maxVal,TD21);			//最高电压
		
		*p++	= dt_double_long_unsigned;
		p	+= gdw698Buf_double_long_unsigned(p,&tStaInfo.maxValTime,TD21);	//最高电压出现时间
		
		*p++	= dt_long_unsigned;
		p	+= gdw698Buf_long_unsigned(p,&tStaInfo.minVal,TD21);			//最低电压
		
		*p++	= dt_double_long_unsigned;
		p	+= gdw698Buf_double_long_unsigned(p,&tStaInfo.minValTime,TD21);	//最低电压出现时间

		*pTx = 1;
		return (uint16)(p - pTx);
	}
	else
		return _Get_oad_data_undefined(dwOAD, pTx);	
}

/*	获取电压合格率统计数据 */
static uint16 _Get_oad_data_vol_Static_Ex(uint32 dwOAD, uint8 *pTx)
{
uint8 *p = pTx + 1;
uint8 attr = LHBYTE(dwOAD);
tVOLSTATINFO tStaInfo;
BOOL bRc;
uint16 wPassRate;
uint16 wOverRate;

	switch (attr)
	{
	case 0x02:
		if (HIWORD(dwOAD) == 0x2160)
			bRc = Get_Data_From_JC_Dbase((uint8)(PH_NUM+JC_DBASE_VOL_A_STAT_DAY_tVOLSTATINFOx1), (void *)&tStaInfo, NULL);
		else
			bRc = Get_Data_From_JC_Dbase((uint8)(HIWORD(dwOAD)-0x2161+JC_DBASE_VOL_A_STAT_DAY_tVOLSTATINFOx1), (void *)&tStaInfo, NULL);
		break;
	default :
		bRc = FALSE;
		break;
	}

	if (bRc)
	{
		*p++	= dt_structure;
		*p++	= 10;
		
		*p++	= dt_long_unsigned;
		p	+= gdw698Buf_long_unsigned(p,&tStaInfo.run_mins,TD21);			//电压监测时间

		*p++	= dt_long_unsigned;
		if (tStaInfo.run_mins)
			wPassRate = (uint16)((tStaInfo.pass_mins*10000)/tStaInfo.run_mins);
		else
			wPassRate = 10000;												//监测时间为0时认为电压合格		
		p	+= gdw698Buf_long_unsigned(p,&wPassRate,TD21);					//电压合格率

		*p++	= dt_long_unsigned;
		wOverRate = (uint16)(10000-wPassRate);
		p	+= gdw698Buf_long_unsigned(p,&wOverRate,TD21);					//电压超限率
		
		*p++	= dt_long_unsigned;
		p	+= gdw698Buf_long_unsigned(p,&tStaInfo.overup_mins,TD21);		//电压超上限时间
		
		*p++	= dt_long_unsigned;
		p	+= gdw698Buf_long_unsigned(p,&tStaInfo.overdown_mins,TD21);		//电压超下限时间
		
		*p++	= dt_long_unsigned;
		p	+= gdw698Buf_long_unsigned(p,&tStaInfo.maxVal,TD21);			//最高电压
		
		*p++	= dt_double_long_unsigned;
		p	+= gdw698Buf_double_long_unsigned(p,&tStaInfo.maxValTime,TD21);	//最高电压出现时间
		
		*p++	= dt_long_unsigned;
		p	+= gdw698Buf_long_unsigned(p,&tStaInfo.minVal,TD21);			//最低电压
		
		*p++	= dt_double_long_unsigned;
		p	+= gdw698Buf_double_long_unsigned(p,&tStaInfo.minValTime,TD21);	//最低电压出现时间

		*p++	= dt_long_unsigned;
		p	+= gdw698Buf_long_unsigned(p,&tStaInfo.avgVal,TD21);			//平均电压

		*pTx = 1;
		return (uint16)(p - pTx);
	}
	else
		return _Get_oad_data_undefined(dwOAD, pTx);	
}

/*	获取电流极值统计数据 */
static uint16 _Get_oad_data_cur_Static(uint32 dwMain,uint32 dwOAD, uint8 *pTx)
{
uint8 *p = pTx + 1;
uint8 attr = LHBYTE(dwOAD);
tCURSTATINFO tStaInfo;
BOOL bRc;
uint8 byPhase;

	switch (attr)
	{
	case 0x02:
		bRc = Get_Data_From_JC_Dbase(JC_DBASE_CUR_STAT_DAY_MMx3, (void *)&tStaInfo, NULL);
		break;
	case 0x03:
		bRc = Get_Data_From_JC_Dbase(JC_DBASE_CUR_STAT_MON_MMx3, (void *)&tStaInfo, NULL);
		break;
	default:
		bRc = FALSE;
		break;
	}

	if (bRc)
	{
		byPhase = (uint8)(HIWORD(dwOAD)-0x2134);
	
		if (LHBYTE(dwMain) == 0x03)
		{
			*p++	= dt_structure;
			*p++	= 5;
		}
		else
		{
			*p++	= dt_structure;
			*p++	= 4;			
		}
		
		
		*p++	= dt_double_long;
		p	+= gdw698Buf_double_long(p,&tStaInfo.maxVal[byPhase],TD21);				//最高电流
		
		*p++	= dt_double_long_unsigned;
		p	+= gdw698Buf_double_long_unsigned(p,&tStaInfo.maxValTime[byPhase],TD21);//最高电流出现时间
		
		*p++	= dt_double_long;
		p	+= gdw698Buf_double_long(p,&tStaInfo.minVal[byPhase],TD21);				//最低电流
		
		*p++	= dt_double_long_unsigned;
		p	+= gdw698Buf_double_long_unsigned(p,&tStaInfo.minValTime[byPhase],TD21);//最低电流出现时间

		if (LHBYTE(dwMain) == 0x03)
		{
			*p++	= dt_double_long_unsigned;
			p	+= gdw698Buf_double_long_unsigned(p,&tStaInfo.avgVal[byPhase],TD21);//平均电流值
			
		}
		
		*pTx = 1;
		return (uint16)(p - pTx);
	}
	else
		return _Get_oad_data_undefined(dwOAD, pTx);
}

/*	获取功率极值统计数据 */
static uint16 _Get_oad_data_Pow_Static(uint32 dwOAD, uint8 *pTx)
{
uint8 *p = pTx + 1;
uint8 attr = LHBYTE(dwOAD);
tPOWSTATINFO tStaInfo;
BOOL bRc;

	if (attr == 0x02)													//日极值
	{
		switch(HIWORD(dwOAD))
		{
		case 0x2138:
			bRc = Get_Data_From_JC_Dbase(JC_DBASE_AC_POW_STAT_DAY_MMx4, (void *)&tStaInfo, NULL);
			break;
		case 0x2139:
			bRc = Get_Data_From_JC_Dbase(JC_DBASE_RE_POW_STAT_DAY_MMx4, (void *)&tStaInfo, NULL);
			break;
		default:
			bRc = FALSE;
			break;
		}
	}
	else if (attr == 0x03)												//月极值
	{
		switch(HIWORD(dwOAD))
		{
		case 0x2138:
			bRc = Get_Data_From_JC_Dbase(JC_DBASE_AC_POW_STAT_MON_MMx4, (void *)&tStaInfo, NULL);
			break;
		case 0x2139:
			bRc = Get_Data_From_JC_Dbase(JC_DBASE_RE_POW_STAT_MON_MMx4, (void *)&tStaInfo, NULL);
			break;
		default:
			bRc = FALSE;
			break;
		}
	}
	else
		bRc = FALSE;

	if (bRc)
	{		
		*p++	= dt_structure;
		*p++	= 4;
		
		*p++	= dt_double_long;
		p	+= gdw698Buf_double_long(p,&tStaInfo.maxVal[PH_NUM],TD21);				//最高功率
		
		*p++	= dt_double_long_unsigned;
		p	+= gdw698Buf_double_long_unsigned(p,&tStaInfo.maxValTime[PH_NUM],TD21);//最高功率出现时间
		
		*p++	= dt_double_long;
		p	+= gdw698Buf_double_long(p,&tStaInfo.minVal[PH_NUM],TD21);				//最低功率
		
		*p++	= dt_double_long_unsigned;
		p	+= gdw698Buf_double_long_unsigned(p,&tStaInfo.minValTime[PH_NUM],TD21);//最低功率出现时间
		
		*pTx = 1;
		return (uint16)(p - pTx);
	}
	else
		return _Get_oad_data_undefined(dwOAD, pTx);
}

/*	获取功率因数极值统计数据 */
static uint16 _Get_oad_data_PF_Static(uint32 dwOAD, uint8 *pTx)
{
uint8 *p = pTx + 1;
uint8 attr = LHBYTE(dwOAD);
tPFSTATINFO tStaInfo;
BOOL bRc;
	
	switch (attr)
	{
	case 0x02:
		bRc = Get_Data_From_JC_Dbase(JC_DBASE_PF_STAT_DAY_MMx4, (void *)&tStaInfo, NULL);
		break;
	case 0x03:
		bRc = Get_Data_From_JC_Dbase(JC_DBASE_PF_STAT_MON_MMx4, (void *)&tStaInfo, NULL);
		break;
	default:
		bRc = FALSE;
		break;
	}

	if (bRc)
	{
		*p++	= dt_structure;
		*p++	= 4;
		
		*p++	= dt_long;
		p	+= gdw698Buf_long(p,&tStaInfo.maxVal[PH_NUM],TD21);						//最高功率因数
		
		*p++	= dt_double_long_unsigned;
		p	+= gdw698Buf_double_long_unsigned(p,&tStaInfo.maxValTime[PH_NUM],TD21);	//最高功率因数出现时间
		
		*p++	= dt_long;
		p	+= gdw698Buf_long(p,&tStaInfo.minVal[PH_NUM],TD21);						//最低功率因数
		
		*p++	= dt_double_long_unsigned;
		p	+= gdw698Buf_double_long_unsigned(p,&tStaInfo.minValTime[PH_NUM],TD21);	//最低功率因数出现时间
		
		*pTx = 1;
		return (uint16)(p - pTx);
	}
	else
		return _Get_oad_data_undefined(dwOAD, pTx);	
}

/*	获取不平衡度越限统计数据 */
static uint16 _Get_oad_data_Imb_Static(uint32 dwMain,uint32 dwOAD, uint8 *pTx)
{
uint8 *p = pTx + 1;
uint8 attr = LHBYTE(dwOAD);
tIMBSTATINFO tStaInfo;
BOOL bRc;
uint16 wTmp;
uint16 wRate;
	
	switch (attr)
	{
	case 0x02:
		if (HLBYTE(dwOAD) == 0x3B)
			bRc = Get_Data_From_JC_Dbase(JC_DBASE_CUR_IMB_STAT_DAY, (void *)&tStaInfo, NULL);
		else if (HLBYTE(dwOAD) == 0x3C)
			bRc = Get_Data_From_JC_Dbase(JC_DBASE_VOL_IMB_STAT_DAY, (void *)&tStaInfo, NULL);
		else
			bRc = FALSE;
		break;
	case 0x03:
		if (HLBYTE(dwOAD) == 0x3B)
			bRc = Get_Data_From_JC_Dbase(JC_DBASE_CUR_IMB_STAT_MON, (void *)&tStaInfo, NULL);
		else if (HLBYTE(dwOAD) == 0x3C)
			bRc = Get_Data_From_JC_Dbase(JC_DBASE_VOL_IMB_STAT_MON, (void *)&tStaInfo, NULL);
		else
			bRc = FALSE;
		break;
	default:
		bRc = FALSE;
		break;
	}

	if (bRc)
	{
		*p++	= dt_structure;
		if (dwMain)
		{
			if (HLBYTE(dwOAD) == 0x3C)
			{
				*p++	= 10;

				*p++	= dt_long_unsigned;
				p	+= gdw698Buf_long_unsigned(p,&tStaInfo.runMins,TD21);				//电压不平衡度监测时间

				if (tStaInfo.runMins)
				{
					wTmp = (uint16)(tStaInfo.runMins-tStaInfo.upMins);
					wRate = (uint16)((wTmp*10000)/tStaInfo.runMins);
				}
				else
					wRate = 10000;				
				*p++	= dt_long_unsigned;
				p	+= gdw698Buf_long_unsigned(p,&wRate,TD21);							//电压不平衡度合格率
				
				if (tStaInfo.runMins)
					wRate = (uint16)((tStaInfo.upMins*10000)/tStaInfo.runMins);
				else
					wRate = 0;
				*p++	= dt_long_unsigned;
				p	+= gdw698Buf_long_unsigned(p,&wRate,TD21);							//电压不平衡度超限率

				*p++	= dt_long_unsigned;
				p	+= gdw698Buf_long_unsigned(p,&tStaInfo.upMins,TD21);				//电压不平衡度超上限时间
				
				*p++	= dt_long_unsigned;
				p	+= gdw698Buf_long_unsigned(p,&tStaInfo.maxVal,TD21);				//最高不平衡度
				
				*p++	= dt_double_long_unsigned;
				p	+= gdw698Buf_double_long_unsigned(p,&tStaInfo.maxValTime,TD21);		//最高不平衡度出现时间

				*p++	= dt_long_unsigned;
				p	+= gdw698Buf_long_unsigned(p,&tStaInfo.minVal,TD21);				//最低不平衡度
				
				*p++	= dt_double_long_unsigned;
				p	+= gdw698Buf_double_long_unsigned(p,&tStaInfo.minValTime,TD21);		//最低不平衡度出现时间
				
				*p++	= dt_long_unsigned;
				p	+= gdw698Buf_long_unsigned(p,&tStaInfo.avgVal,TD21);				//电压不平衡度平均值
				
				*p++	= dt_long_unsigned;
				p	+= gdw698Buf_long_unsigned(p,&tStaInfo.avgVal,TD21);				//电压不平衡度 95%值
			}
			else
			{
				if (LHBYTE(dwMain) == 0x02)
				{
					*p++	= 6;
					
					*p++	= dt_long_unsigned;
					p	+= gdw698Buf_long_unsigned(p,&tStaInfo.maxVal,TD21);				//最高不平衡度
					
					*p++	= dt_double_long_unsigned;
					p	+= gdw698Buf_double_long_unsigned(p,&tStaInfo.maxValTime,TD21);		//最高不平衡度出现时间
					
					*p++	= dt_long_unsigned;
					p	+= gdw698Buf_long_unsigned(p,&tStaInfo.minVal,TD21);				//最低电不平衡度
					
					*p++	= dt_double_long_unsigned;
					p	+= gdw698Buf_double_long_unsigned(p,&tStaInfo.minValTime,TD21);		//最低电不平衡度出现时间
					
					*p++	= dt_long_unsigned;
					p	+= gdw698Buf_long_unsigned(p,&tStaInfo.avgVal,TD21);				//电流不平衡度平均值
					
					*p++	= dt_long_unsigned;
					p	+= gdw698Buf_long_unsigned(p,&tStaInfo.avgVal,TD21);				//电流不平衡度 95%值	
				}
				else if (LHBYTE(dwMain) == 0x03)
				{
					*p++	= 4;
					
					*p++	= dt_long_unsigned;
					p	+= gdw698Buf_long_unsigned(p,&tStaInfo.maxVal,TD21);				//最高不平衡度
					
					*p++	= dt_double_long_unsigned;
					p	+= gdw698Buf_double_long_unsigned(p,&tStaInfo.maxValTime,TD21);		//最高不平衡度出现时间
					
					*p++	= dt_long_unsigned;
					p	+= gdw698Buf_long_unsigned(p,&tStaInfo.minVal,TD21);				//最低电不平衡度
					
					*p++	= dt_double_long_unsigned;
					p	+= gdw698Buf_double_long_unsigned(p,&tStaInfo.minValTime,TD21);		//最低电不平衡度出现时间
				}
			}
		}
		else
		{
			*p++	= 3;
			
			*p++	= dt_long_unsigned;
			p	+= gdw698Buf_long_unsigned(p,&tStaInfo.maxVal,TD21);						//最高不平衡度
			
			*p++	= dt_double_long_unsigned;
			p	+= gdw698Buf_double_long_unsigned(p,&tStaInfo.maxValTime,TD21);				//最高不平衡度出现时间
			
			*p++	= dt_long_unsigned;
			p	+= gdw698Buf_long_unsigned(p,&tStaInfo.upMins,TD21);						//越限累计时间			
		}		
		
		*pTx = 1;
		return (uint16)(p - pTx);
	}
	else
		return _Get_oad_data_undefined(dwOAD, pTx);	
}
///
/*	获取功率因数区段统计数据 */
static uint16 _Get_oad_data_Pf_Sec_Static(uint32 dwOAD, uint8 *pTx)
{
uint8 *p = pTx + 1;
uint8 attr = LHBYTE(dwOAD);
uint8 ph = HLBYTE(dwOAD);
uint8 nI;
tSECSTATINFO tStaInfo;
BOOL bRc;

	switch (attr)
	{
	case 0x02:
		if (ph == 0x50)
			bRc = Get_Data_From_JC_Dbase(JC_DBASE_PF_T_SEC_STAT_DAY, (void *)&tStaInfo, NULL);
		else if (ph <= 0x53)
		{
			ph -= 0x51;
			bRc = Get_Data_From_JC_Dbase((uint8)(JC_DBASE_PF_A_SEC_STAT_DAY+ph), (void *)&tStaInfo, NULL);
		}
		else
			bRc = FALSE;
		break;
	case 0x03:
		if (ph == 0x50)
			bRc = Get_Data_From_JC_Dbase(JC_DBASE_PF_T_SEC_STAT_MON, (void *)&tStaInfo, NULL);
		else if (ph <= 0x53)
		{
			ph -= 0x51;
			bRc = Get_Data_From_JC_Dbase((uint8)(JC_DBASE_PF_A_SEC_STAT_MON+ph), (void *)&tStaInfo, NULL);
		}
		else
			bRc = FALSE;
		break;
	default:
		bRc = FALSE;
		break;
	}

	if (bRc)
	{
		*p++	= dt_structure;
		*p++	= 2;

		*p++	= dt_long_unsigned;
		p	+= gdw698Buf_long_unsigned(p,&tStaInfo.runMins,TD21);					//监测时间

		*p++	= dt_array;
		*p++	= ArraySize(tStaInfo.Mins);
		
		for (nI=0;nI<ArraySize(tStaInfo.Mins);nI++)
		{
			*p++	= dt_long_unsigned;
			p	+= gdw698Buf_long_unsigned(p,&tStaInfo.Mins[nI],TD21);				//区段数据
		}
		
		*pTx = 1;
		return (uint16)(p - pTx);
	}
	else
		return _Get_oad_data_undefined(dwOAD, pTx);	
}

/*	获取偏差统计数据块 */
static uint16 _Get_oad_data_Diff_Static(uint32 dwOAD, uint8 *pTx)
{
uint8 *p = pTx + 1;
uint8 attr = LHBYTE(dwOAD);
uint8 nI;
uint16 wTmp;
tDIFFSTA tDiffSta;
BOOL bRc;

	switch (attr)
	{
	case 0x02:
		if (HLBYTE(dwOAD) == 0x71)
			bRc = Get_Data_From_JC_Dbase((uint8)(JC_DBASE_DIFF_STAT_DAY_MAX), (void *)&tDiffSta, NULL);
		else if (HLBYTE(dwOAD) == 0x72)
			bRc = Get_Data_From_JC_Dbase((uint8)(JC_DBASE_DIFF_STAT_DAY_MIN), (void *)&tDiffSta, NULL);
		else if (HLBYTE(dwOAD) == 0x73)
			bRc = Get_Data_From_JC_Dbase((uint8)(JC_DBASE_DIFF_STAT_DAY_AVG), (void *)&tDiffSta, NULL);
		else
			bRc = FALSE;
		break;
	default:
		bRc = FALSE;
		break;
	}

	if (bRc)
	{
		*p++	= dt_structure;
		*p++	= 0x14;

		for (nI=0;nI<PH_NUM;nI++)
		{
			*p++	= dt_long;
			p	+= gdw698Buf_long(p,&tDiffSta.Vol_Diff[nI],TD21);				//电压偏差
		}
		
		*p++	= dt_long_unsigned;
		p	+= gdw698Buf_long_unsigned(p,&tDiffSta.Freq_Diff,TD21);				//频率偏差

		*p++	= dt_long_unsigned;
		p	+= gdw698Buf_long_unsigned(p,&tDiffSta.U_Unbalance,TD21);			//电压不平衡度

		*p++	= dt_long_unsigned;
		p	+= gdw698Buf_long_unsigned(p,&tDiffSta.U_Seq[0],TD21);				//正序电压

		*p++	= dt_long_unsigned;
		p	+= gdw698Buf_long_unsigned(p,&tDiffSta.U_Seq[1],TD21);				//负序电压

		*p++	= dt_long_unsigned;
		p	+= gdw698Buf_long_unsigned(p,&tDiffSta.U_Seq[2],TD21);				//零序电压

		*p++	= dt_long_unsigned;
		p	+= gdw698Buf_long_unsigned(p,&tDiffSta.I_Unbalance,TD21);			//电流不平衡度

		*p++	= dt_long_unsigned;
		wTmp = abs((tDiffSta.I_Seq[0]/10));
		p	+= gdw698Buf_long_unsigned(p,&wTmp,TD21);							//正序电流

		*p++	= dt_long_unsigned;
		wTmp = abs((tDiffSta.I_Seq[1]/10));
		p	+= gdw698Buf_long_unsigned(p,&wTmp,TD21);							//负序电流

		*p++	= dt_long_unsigned;
		wTmp = abs((tDiffSta.I_Seq[2]/10));
		p	+= gdw698Buf_long_unsigned(p,&wTmp,TD21);							//零序电流

		*p++	= dt_double_long_unsigned;
		p	+= gdw698Buf_double_long_unsigned(p,&tDiffSta.Flicker_Short,TD21);	//短时闪变

		*p++	= dt_double_long_unsigned;
		p	+= gdw698Buf_double_long_unsigned(p,&tDiffSta.Flicker_Long,TD21);	//长时闪变

		for (nI=0;nI<PH_NUM;nI++)
		{
			*p++	= dt_long_unsigned;
			p	+= gdw698Buf_long_unsigned(p,&tDiffSta.Vol_Aber[nI],TD21);		//电压总畸变率
		}
		
		for (nI=0;nI<PH_NUM;nI++)
		{
			*p++	= dt_long_unsigned;
			p	+= gdw698Buf_long_unsigned(p,&tDiffSta.Cur_Aber[nI],TD21);		//电流总畸变率
		}		
		
		*pTx = 1;
		return (uint16)(p - pTx);
	}
	else
		return _Get_oad_data_undefined(dwOAD, pTx);	
}

/*	获取电压波动数据 */
static uint16 _Get_oad_data_U_Fluctation(uint32 dwOAD,uint8 *pTx)
{
uint8 *p = pTx + 1;
uint8 attr = LHBYTE(dwOAD);
uint8 ph = LLBYTE(dwOAD);
uint8 byI;
tVOLFLUCTUAT tVolFluctat[PH_NUM];
	
	switch (attr)
	{
	case 0x02:
		if (ph == 0)
		{
			*p++	= dt_array;
			*p++	= PH_NUM;
			
			for (byI=0;byI<PH_NUM;byI++)
			{
				if (Get_Data_From_JC_Dbase((uint8)(JC_DBASE_VOL_A_FLUC_tVOLFLUCTUATx1+byI), (void *)&tVolFluctat[byI], NULL))
				{					
					*p++	= dt_double_long_unsigned;
					p	+= gdw698Buf_double_long_unsigned(p,&tVolFluctat[byI].Fluctuat,TD21);	//电压波动
				}
			}
		}
		else
		{
			ph -= 1;
			if (Get_Data_From_JC_Dbase((uint8)(JC_DBASE_VOL_A_FLUC_tVOLFLUCTUATx1+ph), (void *)&tVolFluctat[ph], NULL))
			{				
				*p++	= dt_double_long_unsigned;
				p	+= gdw698Buf_double_long_unsigned(p,&tVolFluctat[ph].Fluctuat,TD21);		//电压波动
			}			
		}
		*pTx = 1;
		return (uint16)(p - pTx);		
	default:
		return _Get_oad_data_undefined(dwOAD, pTx);
	}	
}

/*	获取电压波动统计数据 */
static uint16 _Get_oad_data_U_Fluct_Stat(uint32 dwOAD,uint8 *pTx)
{
uint8 *p = pTx + 1;
uint8 attr = LHBYTE(dwOAD);
uint8 ph = LLBYTE(dwOAD);
uint8 byI;
tVOLFLUCTUATMM tVolFluctat[PH_NUM];
	
	switch (attr)
	{
	case 0x02:
		if (ph == 0)
		{
			*p++	= dt_array;
			*p++	= PH_NUM;
			
			for (byI=0;byI<PH_NUM;byI++)
			{
				if (Get_Data_From_JC_Dbase((uint8)(JC_DBASE_VOL_A_FLUC_DAY_tVOLFLUCTUATMMx1+byI), (void *)&tVolFluctat[byI], NULL))
				{	
					*p++	= dt_structure;
					*p++	= 6;

					*p++	= dt_double_long_unsigned;
					p	+= gdw698Buf_double_long_unsigned(p,&tVolFluctat[byI].maxVal,TD21);		//电压波动最大值

					*p++	= dt_double_long_unsigned;
					p	+= gdw698Buf_double_long_unsigned(p,&tVolFluctat[byI].maxValTime,TD21);	//最大值发生时间

					*p++	= dt_double_long_unsigned;
					p	+= gdw698Buf_double_long_unsigned(p,&tVolFluctat[byI].minVal,TD21);		//电压波动最小值

					*p++	= dt_double_long_unsigned;
					p	+= gdw698Buf_double_long_unsigned(p,&tVolFluctat[byI].minValTime,TD21);	//最小值发生时间

					*p++	= dt_double_long_unsigned;
					p	+= gdw698Buf_double_long_unsigned(p,&tVolFluctat[byI].avgVal,TD21);		//电压波动平均值

					*p++	= dt_double_long_unsigned;
					p	+= gdw698Buf_double_long_unsigned(p,&tVolFluctat[byI].rateVal,TD21);	//电压波动 95%值
				}
			}
		}
		else
		{
			ph -= 1;
			if (Get_Data_From_JC_Dbase((uint8)(JC_DBASE_VOL_A_FLUC_DAY_tVOLFLUCTUATMMx1+ph), (void *)&tVolFluctat[ph], NULL))
			{				
				*p++	= dt_structure;
				*p++	= 6;
				
				*p++	= dt_double_long_unsigned;
				p	+= gdw698Buf_double_long_unsigned(p,&tVolFluctat[ph].maxVal,TD21);			//电压波动最大值
				
				*p++	= dt_double_long_unsigned;
				p	+= gdw698Buf_double_long_unsigned(p,&tVolFluctat[ph].maxValTime,TD21);		//最大值发生时间
				
				*p++	= dt_double_long_unsigned;
				p	+= gdw698Buf_double_long_unsigned(p,&tVolFluctat[ph].minVal,TD21);			//电压波动最小值
				
				*p++	= dt_double_long_unsigned;
				p	+= gdw698Buf_double_long_unsigned(p,&tVolFluctat[ph].minValTime,TD21);		//最小值发生时间
				
				*p++	= dt_double_long_unsigned;
				p	+= gdw698Buf_double_long_unsigned(p,&tVolFluctat[ph].avgVal,TD21);			//电压波动平均值
				
				*p++	= dt_double_long_unsigned;
				p	+= gdw698Buf_double_long_unsigned(p,&tVolFluctat[ph].rateVal,TD21);			//电压波动 95%值
			}			
		}		
		*pTx = 1;
		return (uint16)(p - pTx);
	case 0x03:
		if (ph == 0)
		{
			*p++	= dt_array;
			*p++	= PH_NUM;
			
			for (byI=0;byI<PH_NUM;byI++)
			{
				if (Get_Data_From_JC_Dbase((uint8)(JC_DBASE_VOL_A_FLUC_MON_tVOLFLUCTUATMMx1+byI), (void *)&tVolFluctat[byI], NULL))
				{	
					*p++	= dt_structure;
					*p++	= 6;
					
					*p++	= dt_double_long_unsigned;
					p	+= gdw698Buf_double_long_unsigned(p,&tVolFluctat[byI].maxVal,TD21);		//电压波动最大值
					
					*p++	= dt_double_long_unsigned;
					p	+= gdw698Buf_double_long_unsigned(p,&tVolFluctat[byI].maxValTime,TD21);	//最大值发生时间
					
					*p++	= dt_double_long_unsigned;
					p	+= gdw698Buf_double_long_unsigned(p,&tVolFluctat[byI].minVal,TD21);		//电压波动最小值
					
					*p++	= dt_double_long_unsigned;
					p	+= gdw698Buf_double_long_unsigned(p,&tVolFluctat[byI].minValTime,TD21);	//最小值发生时间
					
					*p++	= dt_double_long_unsigned;
					p	+= gdw698Buf_double_long_unsigned(p,&tVolFluctat[byI].avgVal,TD21);		//电压波动平均值
					
					*p++	= dt_double_long_unsigned;
					p	+= gdw698Buf_double_long_unsigned(p,&tVolFluctat[byI].rateVal,TD21);	//电压波动 95%值
				}
			}
		}
		else
		{
			ph -= 1;
			if (Get_Data_From_JC_Dbase((uint8)(JC_DBASE_VOL_A_FLUC_MON_tVOLFLUCTUATMMx1+ph), (void *)&tVolFluctat[ph], NULL))
			{				
				*p++	= dt_structure;
				*p++	= 6;
				
				*p++	= dt_double_long_unsigned;
				p	+= gdw698Buf_double_long_unsigned(p,&tVolFluctat[ph].maxVal,TD21);			//电压波动最大值
				
				*p++	= dt_double_long_unsigned;
				p	+= gdw698Buf_double_long_unsigned(p,&tVolFluctat[ph].maxValTime,TD21);		//最大值发生时间
				
				*p++	= dt_double_long_unsigned;
				p	+= gdw698Buf_double_long_unsigned(p,&tVolFluctat[ph].minVal,TD21);			//电压波动最小值
				
				*p++	= dt_double_long_unsigned;
				p	+= gdw698Buf_double_long_unsigned(p,&tVolFluctat[ph].minValTime,TD21);		//最小值发生时间
				
				*p++	= dt_double_long_unsigned;
				p	+= gdw698Buf_double_long_unsigned(p,&tVolFluctat[ph].avgVal,TD21);			//电压波动平均值
				
				*p++	= dt_double_long_unsigned;
				p	+= gdw698Buf_double_long_unsigned(p,&tVolFluctat[ph].rateVal,TD21);			//电压波动 95%值
			}			
		}		
		*pTx = 1;
		return (uint16)(p - pTx);
	default:
		return _Get_oad_data_undefined(dwOAD, pTx);
	}	
}

/*	获取短时闪变数据 */
static uint16 _Get_oad_data_U_Flicker_Short(uint32 dwOAD,uint8 *pTx)
{
uint8 *p = pTx + 1;
uint8 attr = LHBYTE(dwOAD);
uint8 ph = LLBYTE(dwOAD);
uint8 byI;
uint32 Flicker[PH_NUM];
	
	switch (attr)
	{
	case 0x02:
		if (ph == 0)
		{
			*p++	= dt_array;
			*p++	= PH_NUM;		
			
			if (Get_Data_From_JC_Dbase(JC_DBASE_FILCKER_SHORT, (void *)Flicker, NULL))
			{
				for (byI=0;byI<PH_NUM;byI++)
				{					
					*p++	= dt_double_long_unsigned;
					p	+= gdw698Buf_double_long_unsigned(p,&Flicker[byI],TD21);//短时闪变
				}
			}			
		}
		else
		{			
			if (Get_Data_From_JC_Dbase(JC_DBASE_FILCKER_SHORT, (void *)Flicker, NULL))
			{	
				ph -= 1;
				*p++	= dt_double_long_unsigned;
				p	+= gdw698Buf_double_long_unsigned(p,&Flicker[ph],TD21);		//短时闪变
			}			
		}
		*pTx = 1;
		return (uint16)(p - pTx);		
	default:
		return _Get_oad_data_undefined(dwOAD, pTx);
	}	
}

/*	获取短时闪变数据 */
static uint16 _Get_oad_data_U_Flicker_Long(uint32 dwOAD,uint8 *pTx)
{
uint8 *p = pTx + 1;
uint8 attr = LHBYTE(dwOAD);
uint8 ph = LLBYTE(dwOAD);
uint8 byI;
uint32 Flicker[PH_NUM];
	
	switch (attr)
	{
	case 0x02:
		if (ph == 0)
		{
			*p++	= dt_array;
			*p++	= PH_NUM;		
			
			if (Get_Data_From_JC_Dbase(JC_DBASE_FILCKER_LONG, (void *)Flicker, NULL))
			{
				for (byI=0;byI<PH_NUM;byI++)
				{					
					*p++	= dt_double_long_unsigned;
					p	+= gdw698Buf_double_long_unsigned(p,&Flicker[byI],TD21);//短时闪变
				}
			}			
		}
		else
		{			
			if (Get_Data_From_JC_Dbase(JC_DBASE_FILCKER_LONG, (void *)Flicker, NULL))
			{	
				ph -= 1;
				*p++	= dt_double_long_unsigned;
				p	+= gdw698Buf_double_long_unsigned(p,&Flicker[ph],TD21);		//短时闪变
			}			
		}
		*pTx = 1;
		return (uint16)(p - pTx);		
	default:
		return _Get_oad_data_undefined(dwOAD, pTx);
	}	
}

static uint16 _Get_oad_data_BreakPh_Sta(uint32 dwOAD, uint8* pTx)
{//断相
	uint8* p = pTx + 1;
	uint8 attr = LHBYTE(dwOAD);
	uint8 i;
	TLossPhInfo staData = { 0 };

//	app_Trace("Get BreakPh Sta %x", dwOAD);
	almsta_get(ALMSTAT_LOSSPH,(attr == 0x03),(HPARA)&staData);
	almsta_dealData(ALMSTAT_LOSSPH,GetSec(),(HPARA)&staData);
//	printf("2 stime %d %d %d %d etime %d %d %d %d \n",staData.sTime[0],staData.sTime[1],staData.sTime[2],staData.sTime[3],
//					staData.eTime[0],staData.eTime[1],staData.eTime[2],staData.eTime[3]);
	switch (attr)
	{
	case 0x02:
		*p++ = dt_array;
		*p++ = 0x03;
		for (i = 0; i < 3; i++)
		{
			*p++ = dt_structure;
			*p++ = 0x02;
			*p++ = dt_double_long_unsigned;
			p += gdw698Buf_double_long_unsigned(p, &staData.count[i + 1], TD21);
			*p++ = dt_double_long_unsigned;
			p += gdw698Buf_double_long_unsigned(p, &staData.accTime[i + 1], TD21);
		}
		break;
	case 0x03:
	case 0x04:
		{
			*p++ = dt_structure;
			*p++ = 16;
			for (i = 0; i < 4; i++)
			{
				*p++ = dt_double_long_unsigned;
				p += gdw698Buf_double_long_unsigned(p, &staData.count[i], TD21);
			}
			for (i = 0; i < 4; i++)
			{
				*p++ = dt_double_long_unsigned;
				p += gdw698Buf_double_long_unsigned(p, &staData.accTime[i], TD21);
			}
			for (i = 0; i < 4; i++)
			{
				*p++ = dt_double_long_unsigned;
				p += gdw698Buf_double_long_unsigned(p, &staData.sTime[i], TD21);
			}
			for (i = 0; i < 4; i++)
			{
				*p++ = dt_double_long_unsigned;
				p += gdw698Buf_double_long_unsigned(p, &staData.eTime[i], TD21);
			}
		}
		break;
	default:
		return _Get_oad_data_undefined(dwOAD, pTx);
	}
	*pTx = 1; //choice
	return (uint16)(p - pTx);
}
static uint16 _Get_oad_data_LoseVol_Sta(uint32 dwOAD, uint8* pTx)
{//失压
	uint8* p = pTx + 1;
	uint8 attr = LHBYTE(dwOAD);
	uint8 i;
	TLossValInfo staData = { 0 };

//	app_Trace("Get LoseVol Sta %x", dwOAD);
	almsta_get(ALMSTAT_LOSSVAL,(attr == 0x03),(HPARA)&staData);
	almsta_dealData(ALMSTAT_LOSSVAL,GetSec(),(HPARA)&staData);
	switch (attr)
	{
	case 0x02:
		*p++ = dt_array;
		*p++ = 0x03;
		for (i = 0; i < 3; i++)
		{
			*p++ = dt_structure;
			*p++ = 0x02;
			*p++ = dt_double_long_unsigned;
			p += gdw698Buf_double_long_unsigned(p, &staData.count[i + 1], TD21);
			*p++ = dt_double_long_unsigned;
			p += gdw698Buf_double_long_unsigned(p, &staData.accTime[i + 1], TD21);
		}
		break;
	case 0x03:
	case 0x04:
		*p++ = dt_structure;
		*p++ = 12;
		for (i = 0; i < 4; i++)
		{
			*p++ = dt_double_long_unsigned;
			p += gdw698Buf_double_long_unsigned(p, &staData.count[i], TD21);
		}
		for (i = 0; i < 4; i++)
		{
			*p++ = dt_double_long_unsigned;
			p += gdw698Buf_double_long_unsigned(p, &staData.accTime[i], TD21);
		}
		for (i = 0; i < 4; i++)
		{
			*p++ = dt_double_long_unsigned;
			p += gdw698Buf_double_long_unsigned(p, &staData.accEnergy[i], TD21);
		}
		break;
	default:
		return _Get_oad_data_undefined(dwOAD, pTx);
	}
	*pTx = 1; //choice
	return (uint16)(p - pTx);
}
static uint16 _Get_oad_data_LoseCur_Sta(uint32 dwOAD, uint8* pTx)
{//失流
	uint8* p = pTx + 1;
	uint8 attr = LHBYTE(dwOAD);
	uint8 i;
	TLossCurInfo staData = { 0 };

//	app_Trace("Get LoseCur Sta %x", dwOAD);
	almsta_get(ALMSTAT_LOSSCUR,(attr == 0x03),(HPARA)&staData);
	almsta_dealData(ALMSTAT_LOSSCUR,GetSec(),(HPARA)&staData);
	switch (attr)
	{
	case 0x02:
		*p++ = dt_array;
		*p++ = 0x03;
		for (i = 0; i < 3; i++)
		{
			*p++ = dt_structure;
			*p++ = 0x02;
			*p++ = dt_double_long_unsigned;
			p += gdw698Buf_double_long_unsigned(p, &staData.count[i + 1], TD21);
			*p++ = dt_double_long_unsigned;
			p += gdw698Buf_double_long_unsigned(p, &staData.accTime[i + 1], TD21);
		}
		break;
	case 0x03:
	case 0x04:
		*p++ = dt_structure;
		*p++ = 12;
		for (i = 0; i < 4; i++)
		{
			*p++ = dt_double_long_unsigned;
			p += gdw698Buf_double_long_unsigned(p, &staData.count[i], TD21);
		}
		for (i = 0; i < 4; i++)
		{
			*p++ = dt_double_long_unsigned;
			p += gdw698Buf_double_long_unsigned(p, &staData.accTime[i], TD21);
		}
		for (i = 0; i < 4; i++)
		{
			*p++ = dt_double_long_unsigned;
			p += gdw698Buf_double_long_unsigned(p, &staData.accEnergy[i], TD21);
		}
		break;
	default:
		return _Get_oad_data_undefined(dwOAD, pTx);
	}
	*pTx = 1; //choice
	return (uint16)(p - pTx);
}

/*	S698 APDU 获取电量类数据 */
static uint16 _Get_oad_data_class_energy(uint32 dwOAD, uint8 *pTx)
{
uint16 oi = HIWORD(dwOAD);
	
	switch (oi)
	{
	case OI_G_ACTIVE_COMB		:	//组合有功
	case OI_G_REACTIVE_COMB1	:	//组合无功1
	case OI_G_REACTIVE_COMB1_A	:	//组合无功1A
	case OI_G_REACTIVE_COMB1_B	:	//组合无功1B
	case OI_G_REACTIVE_COMB1_C	:	//组合无功1C
	case OI_G_REACTIVE_COMB2	:	//组合无功2
	case OI_G_REACTIVE_COMB2_A	:	//组合无功2A
	case OI_G_REACTIVE_COMB2_B	:	//组合无功2B
	case OI_G_REACTIVE_COMB2_C	:	//组合无功2C
		/* 获取组合类电能量数据 */
		return _Get_oad_data_eng_comb(dwOAD, pTx);
	case OI_G_ACTIVE_POS		:	//正向有功
	case OI_G_ACTIVE_POS_A		:	//正向有功A
	case OI_G_ACTIVE_POS_B		:	//正向有功B
	case OI_G_ACTIVE_POS_C		:	//正向有功C
	case OI_G_ACTIVE_NEG		:	//反向有功
	case OI_G_ACTIVE_NEG_A		:	//反向有功A
	case OI_G_ACTIVE_NEG_B		:	//反向有功B
	case OI_G_ACTIVE_NEG_C		:	//反向有功C
	case OI_G_REACTIVE_I		:	//第1象限无功
	case OI_G_REACTIVE_I_A		:	//第1象限无功A
	case OI_G_REACTIVE_I_B		:	//第1象限无功B
	case OI_G_REACTIVE_I_C		:	//第1象限无功C
	case OI_G_REACTIVE_II		:	//第2象限无功
	case OI_G_REACTIVE_II_A 	:	//第2象限无功A
	case OI_G_REACTIVE_II_B 	:	//第2象限无功B
	case OI_G_REACTIVE_II_C 	:	//第2象限无功C
	case OI_G_REACTIVE_III		:	//第3象限无功
	case OI_G_REACTIVE_III_A	:	//第3象限无功A
	case OI_G_REACTIVE_III_B	:	//第3象限无功B
	case OI_G_REACTIVE_III_C	:	//第3象限无功C
	case OI_G_REACTIVE_IV		:	//第4象限无功
	case OI_G_REACTIVE_IV_A 	:	//第4象限无功A
	case OI_G_REACTIVE_IV_B 	:	//第4象限无功B
	case OI_G_REACTIVE_IV_C 	:	//第4象限无功C
		/* 获取常规类电能量数据 */
		return _Get_oad_data_eng_normal(dwOAD, pTx);
	case OI_G_APPARENT_POS		:	//正向视在电能
	case OI_G_APPARENT_POS_A	:	//正向视在电能A
	case OI_G_APPARENT_POS_B	:	//正向视在电能B
	case OI_G_APPARENT_POS_C	:	//正向视在电能C
	case OI_G_APPARENT_NEG		:	//反向视在电能
	case OI_G_APPARENT_NEG_A	:	//反向视在电能A
	case OI_G_APPARENT_NEG_B	:	//反向视在电能B
	case OI_G_APPARENT_NEG_C	:	//反向视在电能C
	case OI_G_BASE_ACTIVE_POS	:	//正向有功基波总电能
	case OI_G_BASE_ACTIVE_POS_A :	//正向有功基波总电能A
	case OI_G_BASE_ACTIVE_POS_B :	//正向有功基波总电能B
	case OI_G_BASE_ACTIVE_POS_C :	//正向有功基波总电能C
	case OI_G_BASE_ACTIVE_NEG	:	//反向有功基波总电能
	case OI_G_BASE_ACTIVE_NEG_A :	//反向有功基波总电能A
	case OI_G_BASE_ACTIVE_NEG_B :	//反向有功基波总电能B
	case OI_G_BASE_ACTIVE_NEG_C :	//反向有功基波总电能C
	case OI_G_HARM_ACTIVE_POS	:	//正向有功谐波总电能
	case OI_G_HARM_ACTIVE_POS_A :	//正向有功谐波总电能A
	case OI_G_HARM_ACTIVE_POS_B :	//正向有功谐波总电能B
	case OI_G_HARM_ACTIVE_POS_C :	//正向有功谐波总电能C
	case OI_G_HARM_ACTIVE_NEG	:	//反向有功谐波总电能
	case OI_G_HARM_ACTIVE_NEG_A :	//反向有功谐波总电能A
	case OI_G_HARM_ACTIVE_NEG_B :	//反向有功谐波总电能B
	case OI_G_HARM_ACTIVE_NEG_C :	//反向有功谐波总电能C
		/* 获取扩展类电能量数据 */
		return _Get_oad_data_eng_extend(dwOAD, pTx);
	default:
		return _Get_oad_data_undefined(dwOAD, pTx);
	}
}

/*	S698 APDU 获取需量类数据 */
static uint16 _Get_oad_data_class_demand(uint32 dwOAD, uint8 *pTx)
{
uint16 oi = HIWORD(dwOAD);

	if((oi & 0xFF00) == 0x1000)
	{
		return _Get_oad_data_Normal_Xl(dwOAD, pTx);
	}
	else if((oi & 0xFF00) == 0x1100)
	{
		return _Get_oad_data_Freeze_Xl(dwOAD, pTx);
	}
	else
	{
		return _Get_oad_data_undefined(dwOAD, pTx);
	}
}

/*	S698 APDU 获取变量类数据 */
static uint16 _Get_oad_data_class_variable(uint32 dwMain,uint32 dwOAD, uint8 *pTx)
{
uint16 oi = HIWORD(dwOAD);

	switch (oi)
	{
	/* 电压 */
	case OI_G_VOL:	return _Get_oad_data_var_VOL(dwOAD, pTx);
	/* 电流 */
	case OI_G_CUR:	return _Get_oad_data_var_CUR(dwOAD, pTx);
	/* 电压相角 */
	case OI_G_AngU:	return _Get_oad_data_var_AngU(dwOAD, pTx);
	/* 电压电流相角 */
	case OI_G_AngUI:	return _Get_oad_data_var_AngUI(dwOAD, pTx);
	/* 有功功率 */
	case OI_G_P:	return _Get_oad_data_var_P(dwOAD, pTx);
	/* 无功功率 */
	case OI_G_Q:	return _Get_oad_data_var_Q(dwOAD, pTx);
	/* 视在功率 */
	case OI_G_S:	return _Get_oad_data_var_S(dwOAD, pTx);
	case OI_G_P_PERMIN:	return _Get_oad_data_var_P_Permin(dwOAD, pTx);
	/* 功率因数 */
	case OI_G_COS:	return _Get_oad_data_var_COS(dwOAD, pTx);
	/* 电网频率 */
	case OI_G_HZ:	return _Get_oad_data_var_Freq(dwOAD, pTx);
	/* 表内温度 */
	case OI_G_TEMP:	return _Get_oad_data_var_Temp(dwOAD, pTx);
	/* 时钟电池电压 */
	case OI_G_BATV:	return _Get_oad_data_var_Batv(dwOAD, pTx);	
	/* 电能表运行状态字 */
	case OI_G_METERWORD:return _Get_oad_data_var_MeterWord(dwOAD, pTx);
	/* 当前有功需量 */
	case OI_G_P_DEMAND_NOW:	return _Get_oad_data_var_P_Demand(dwOAD, pTx);
	/* 当前无功需量 */
	case OI_G_Q_DEMAND_NOW:	return _Get_oad_data_var_Q_Demand(dwOAD, pTx);
	/* 当前视在需量 */
	case OI_G_S_DEMAND_NOW:	return _Get_oad_data_var_S_Demand(dwOAD, pTx);
	/* 电压不平衡 */
	case OI_G_U_UNBALANCE:	return _Get_oad_data_var_U_UNBALANCE(dwOAD, pTx);
	/* 电流不平衡 */
	case OI_G_I_UNBALANCE:	return _Get_oad_data_var_I_UNBALANCE(dwOAD, pTx);
	/* 负载率 */
	case OI_G_LOADRATIO:return _Get_oad_data_var_LoadRatio(dwOAD, pTx);
	/* 谐波电压含有率*/
	case OI_G_HARM_U:return _Get_oad_data_var_HarmU(dwOAD, pTx);
	/* 谐波电流含有率*/
	case OI_G_HARM_I:return _Get_oad_data_var_HarmI(dwOAD, pTx);
    /*谐波电压含量*/
	case OI_G_HARM_Vol : return _Get_oad_data_var_HarmV(dwOAD, pTx);
	/*谐波电流含量*/
	case OI_G_HARM_Cur : return _Get_oad_data_var_HarmC(dwOAD, pTx);
	/*谐波功率*/
	case OI_G_HARM_P: return _Get_oad_data_var_HarmP(dwOAD, pTx);
	case OI_G_VOL_STAT_U:
	case OI_G_VOL_STAT_UA:
	case OI_G_VOL_STAT_UB:
	case OI_G_VOL_STAT_UC: return _Get_oad_data_vol_Static(dwMain,dwOAD, pTx);

	case OI_G_VOL_STAT_EX_U:
	case OI_G_VOL_STAT_EX_UA:
	case OI_G_VOL_STAT_EX_UB:
	case OI_G_VOL_STAT_EX_UC: return _Get_oad_data_vol_Static_Ex(dwOAD, pTx);

	case OI_G_CUR_STAT_IA:
	case OI_G_CUR_STAT_IB:
	case OI_G_CUR_STAT_IC:
	case OI_G_CUR_STAT_IZ:return _Get_oad_data_cur_Static(dwMain,dwOAD, pTx);
	case OI_G_AC_POW_STAT:
	case OI_G_RE_POW_STAT:return _Get_oad_data_Pow_Static(dwOAD, pTx);
	case OI_G_PF_STAT:return _Get_oad_data_PF_Static(dwOAD, pTx);
	case OI_G_IMB_STAT_I:
	case OI_G_IMB_STAT_U: return _Get_oad_data_Imb_Static(dwMain,dwOAD,pTx);
	case OI_G_PF_SEC_STAT_T:
	case OI_G_PF_SEC_STAT_A:
	case OI_G_PF_SEC_STAT_B:
	case OI_G_PF_SEC_STAT_C: return _Get_oad_data_Pf_Sec_Static(dwOAD,pTx);
	case OI_G_DIFF_MAX:
	case OI_G_DIFF_MIN:
	case OI_G_DIFF_AVG:return _Get_oad_data_Diff_Static(dwOAD,pTx);
	case OI_G_U_FLUCTATION:return _Get_oad_data_U_Fluctation(dwOAD,pTx);
	case OI_G_U_FLUC_STAT:return _Get_oad_data_U_Fluct_Stat(dwOAD,pTx);
	case OI_G_Flicker_Short:return _Get_oad_data_U_Flicker_Short(dwOAD,pTx);
	case OI_G_Flicker_Long:return _Get_oad_data_U_Flicker_Long(dwOAD,pTx);
	case OI_G_BreakPh:/*断相统计数据*/
		return _Get_oad_data_BreakPh_Sta(dwOAD, pTx);
	case OI_G_LoseVol:/*失压统计数据*/
		return _Get_oad_data_LoseVol_Sta(dwOAD, pTx);
	case OI_G_LoseCur:/*失流统计数据*/
		return _Get_oad_data_LoseCur_Sta(dwOAD, pTx);
	/* 未定义的GET操作 */
	default:	return _Get_oad_data_undefined(dwOAD, pTx);
	}
}

/*	获取OI-4000 当前时间 */
static uint16 _Get_oad_data_para_var_Time(uint32 dwOAD, uint8 *pTx)
{
uint8 *p = pTx + 1;
uint8 attr = LHBYTE(dwOAD);
TTime tTime;
DATETIME_S dtime;
	
	switch (attr)
	{
	case 0x02:
		GetTime(&tTime);
		DATETIME_S_Time(&dtime,&tTime,TD21);
		*p++ = dt_datetime_s;		
		p	+= gdw698buf_DATETIME_S(p,&dtime,TD21);
		break;
	default:
		return _Get_oad_data_undefined(dwOAD, pTx);
	}
	*pTx = 1; //choice
	return (uint16)(p - pTx);
}

static uint16 _Get_oad_data_class_para_variable(uint32 dwOAD, uint8 *pTx)
{
uint16 oi = HIWORD(dwOAD);
	
	switch (oi)
	{
	/* 时间 */
	case OI_G_DATETIME:	return _Get_oad_data_para_var_Time(dwOAD, pTx);
	default:	return _Get_oad_data_undefined(dwOAD, pTx);
	}
}


//by lch harm
static uint16 _Get_oad_data_harm_THD_U(uint32 dwOAD, uint8 *pTx)
{
	uint8 *p = pTx + 1;
	uint8 attr = LHBYTE(dwOAD);
	uint8 index = LLBYTE(dwOAD);
	uint8 i;
	uint32 num;
	uint16 THD[PH_NUM];
	int16 sVal;


	switch (attr)
	{
	case 0x02:
		Get_Data_From_JC_Dbase(JC_DBASE_HARM_U_ABERRATION_WORDx3, (void *)THD, NULL);
		if(index == 0)
		{
			*p++ = dt_array;
			num = PH_NUM;
			p += gdw698Buf_Num(p, &num, TD21);
			for(i=0;i<num;i++)
			{
				*p++ = dt_long;
				sVal = (int16)(THD[i]);
				p += gdw698Buf_long(p, &sVal, TD21);
			}
		}
		else if(index > PH_NUM)
		{
			return _Get_oad_data_undefined(dwOAD, pTx);
		}
		else
		{
			*p++ = dt_long;
			sVal = (int16)(THD[index - 1]);
			p += gdw698Buf_long(p, &sVal, TD21);
		}
		break;
	default:
		return _Get_oad_data_undefined(dwOAD, pTx);
	}
	*pTx = 1; //choice
	return (uint16)(p - pTx);
}

static uint16 _Get_oad_data_harm_THD_I(uint32 dwOAD, uint8 *pTx)
{
	uint8 *p = pTx + 1;
	uint8 attr = LHBYTE(dwOAD);
	uint8 index = LLBYTE(dwOAD);
	uint8 i;
	uint32 num;
	uint16 THD[PH_NUM];
	int16 sVal;


	switch (attr)
	{
	case 0x02:
		Get_Data_From_JC_Dbase(JC_DBASE_HARM_I_ABERRATION_WORDx3, (void *)THD, NULL);
		if(index == 0)
		{
			*p++ = dt_array;
			num = PH_NUM;
			p += gdw698Buf_Num(p, &num, TD21);
			for(i=0;i<num;i++)
			{
				*p++ = dt_long;
				sVal = (int16)(THD[i]);
				p += gdw698Buf_long(p, &sVal, TD21);
			}
		}
		else if(index > PH_NUM)
		{
			return _Get_oad_data_undefined(dwOAD, pTx);
		}
		else
		{
			*p++ = dt_long;
			sVal = (int16)(THD[index - 1]);
			p += gdw698Buf_long(p, &sVal, TD21);
		}
		break;
	default:
		return _Get_oad_data_undefined(dwOAD, pTx);
	}
	*pTx = 1; //choice
	return (uint16)(p - pTx);
}

static uint16 _Get_oad_data_U_ANG_BY_UA(uint32 dwOAD, uint8 *pTx)
{
	uint8 *p = pTx + 1;
	uint8 attr = LHBYTE(dwOAD);
	uint8 index = LLBYTE(dwOAD);
	uint8 i;
	uint32 num;
	uint16 ANG[PH_NUM];
	uint16 sVal;


	switch (attr)
	{
	case 0x02:
		Get_Data_From_JC_Dbase(JC_DBASE_HARM_UBASE_ANG_WORDx3, (void *)ANG, NULL);
		if(index == 0)
		{
			*p++ = dt_array;
			num = PH_NUM;
			p += gdw698Buf_Num(p, &num, TD21);
			for(i=0;i<num;i++)
			{
				*p++ = dt_long_unsigned;
				sVal = (uint16)(ANG[i]);
				p += gdw698Buf_long_unsigned(p, &sVal, TD21);
			}
		}
		else if(index > PH_NUM)
		{
			return _Get_oad_data_undefined(dwOAD, pTx);
		}
		else
		{
			*p++ = dt_long;
			sVal = (int16)(ANG[index - 1]);
			p += gdw698Buf_long_unsigned(p, &sVal, TD21);
		}
		break;
	default:
		return _Get_oad_data_undefined(dwOAD, pTx);
	}
	*pTx = 1; //choice
	return (uint16)(p - pTx);
}

static uint16 _Get_oad_data_I_ANG_BY_UA(uint32 dwOAD, uint8 *pTx)
{
	uint8 *p = pTx + 1;
	uint8 attr = LHBYTE(dwOAD);
	uint8 index = LLBYTE(dwOAD);
	uint8 i;
	uint32 num;
	uint16 ANG[PH_NUM];
	uint16 sVal;


	switch (attr)
	{
	case 0x02:
		Get_Data_From_JC_Dbase(JC_DBASE_HARM_U_ABERRATION_WORDx3, (void *)ANG, NULL);
		if(index == 0)
		{
			*p++ = dt_array;
			num = PH_NUM;
			p += gdw698Buf_Num(p, &num, TD21);
			for(i=0;i<num;i++)
			{
				*p++ = dt_long;
				sVal = (uint16)(ANG[i]);
				p += gdw698Buf_long_unsigned(p, &sVal, TD21);
			}
		}
		else if(index > PH_NUM)
		{
			return _Get_oad_data_undefined(dwOAD, pTx);
		}
		else
		{
			*p++ = dt_long;
			sVal = (int16)(ANG[index - 1]);
			p += gdw698Buf_long_unsigned(p, &sVal, TD21);
		}
		break;
	default:
		return _Get_oad_data_undefined(dwOAD, pTx);
	}
	*pTx = 1; //choice
	return (uint16)(p - pTx);
}

static uint16 _Get_oad_data_class_WSD_DEF(uint32 dwOAD, uint8 *pTx)
{
uint16 oi = HIWORD(dwOAD);

	switch(oi)
	{
		case OI_USR_THD_U:
			return _Get_oad_data_harm_THD_U(dwOAD, pTx);
		case OI_USR_THD_I:
			return _Get_oad_data_harm_THD_I(dwOAD, pTx);
		case OI_USR_U_ANG_BY_UA:
			return _Get_oad_data_U_ANG_BY_UA(dwOAD, pTx);
		case OI_USR_I_ANG_BY_UA:
			return _Get_oad_data_I_ANG_BY_UA(dwOAD, pTx);
		case OI_USR_AngI:	
			return _Get_oad_data_var_AngI(dwOAD, pTx);
		case OI_USR_U_AUX:	
			return _Get_oad_data_var_aux(dwOAD, pTx);
		case OI_USR_HARM_ANG:/*谐波电压电流相角*/
			return _Get_oad_data_var_HarmAng(dwOAD,pTx);
		default:
			return _Get_oad_data_undefined(dwOAD, pTx);
	}
}
//end

/*	操作电气设备类对象 */
static uint16 _Act_oad_data_var_edevice(uint32 dwOAD, uint8 *pRx, uint8 *pTx)
{
uint8 *p = pTx;
uint8 attr = LHBYTE(dwOAD);
uint8 dar = dar_success;

	switch (attr)
	{
	case 0x06:
		/* 需量初始化 */
		api_ClrDemand(DEMAND_CLR_ALL);
		break;
	/* 电能清零 */
	case 0x03:  //11.13 数据初始化
	case 0xDF:
		dar = api_ClrEnergy() == TRUE ? dar_success : dar_other_reason;
		break;
	default:
		return _Act_oad_data_undefined(dwOAD, pRx, pTx);
	}
	*p++ = dar;
	*p++ = 0;	
	return (uint16)(p - pTx);	
}

static uint16 _Act_oad_data_var_topo(uint32 dwOAD, uint8 *pRx, uint8 *pTx)
{
	uint8 *p = pTx;
	uint8 attr = LHBYTE(dwOAD);
	uint8 dar = dar_success;
	
	switch (attr)
	{
	case 129:
		/* 清空特征电流信号识别结果 */
		api_ClrDemand(DEMAND_CLR_ALL);
		break;
	default:
		return _Act_oad_data_undefined(dwOAD, pRx, pTx);
	}
	*p++ = dar;
	*p++ = 0;	
	return (uint16)(p - pTx);	
}

/*	操作变量类对象  */
static uint16 _Act_oad_data_class_variable(uint32 dwOAD, uint8 *pRx, uint8 *pTx)
{
uint16 wOI = HIWORD(dwOAD);
	
	switch (wOI)
	{
	case OI_G_EDEVICE:/* 电气设备类操作 */
		return _Act_oad_data_var_edevice(dwOAD, pRx, pTx);
	case OI_G_TOPO_IDENTIFY_N:/* 特征电流类操作 */
		return _Act_oad_data_var_topo(dwOAD, pRx, pTx);
	default:	/* 未定义的ACT操作 */
		return _Act_oad_data_undefined(dwOAD, pRx, pTx);
	}
}

/*	GDW698从规约，APDU层获取一个OAD数据  */
uint16 S698_Apdu_Get_Oad_Dat(uint32 dwMain,uint32 dwOAD, uint8 *pTx)
{
uint8 class1 = (uint8)(dwOAD >> 28);

	if((gVars.jcFailCount > 30) || gVars.jcCOMMErrStatus)//连续通信失败或者SPI卡死
	{//通信错误时实时均回无效数据
		return _Get_oad_data_undefined(dwOAD, pTx);
	}
	switch (class1)
	{
	case OI_CLASS_ENERGY:			/* 电量类 */
		return _Get_oad_data_class_energy(dwOAD, pTx);
	case OI_CLASS_DEMAND:			/* 需量类 */
		return _Get_oad_data_class_demand(dwOAD, pTx);
	case OI_CLASS_VARIABLE:			/* 变量类 */
		return _Get_oad_data_class_variable(dwMain,dwOAD, pTx);
	case OI_CLASS_PARA_VARIABLE:	/* 参变量类 */
		return _Get_oad_data_class_para_variable(dwOAD, pTx);
	case OI_CLASS_WSD_DEF:			/* 自定义类 */
		return _Get_oad_data_class_WSD_DEF(dwOAD, pTx);
	case OI_CLASS_EVENT:			/* 事件类 */
	case OI_CLASS_FREEZE:			/* 冻结类 */
	case OI_CLASS_CJ_DAEMON:		/* 采集类 */
	case OI_CLASS_CONTROL:			/* 控制类 */
	default:
		return _Get_oad_data_undefined(dwOAD, pTx);
	}	
}

/*	GDW698从规约，APDU层ACTION一个OAD数据 */
uint16 S698_Apdu_Act_Oad_Dat(uint32 dwOAD, uint8 *pRx, uint8 *pTx)
{
uint8 class1 = (uint8)(dwOAD >> 28);

	switch (class1)
	{
	case OI_CLASS_PARA_VARIABLE:	/* 参变量类 */
		return _Act_oad_data_class_variable(dwOAD, pRx, pTx);
	case OI_CLASS_WSD_DEF:			/* 自定义类 */
	case OI_CLASS_FILE_XFER:		/* 文件传输类 */
	case OI_CLASS_ENERGY:			/* 电量类 */
	case OI_CLASS_DEMAND:			/* 需量类 */
	case OI_CLASS_VARIABLE: 		/* 变量类 */
	case OI_CLASS_EVENT:			/* 事件类 */
	case OI_CLASS_FREEZE:			/* 冻结类 */
	case OI_CLASS_CJ_DAEMON:		/* 采集类 */
	case OI_CLASS_CONTROL:			/* 控制类 */
	default:
		return _Act_oad_data_undefined(dwOAD, pRx, pTx);
	}
}

/*	获取一个对象数据  */
static uint16 _Get_One_OAD_Dat(uint8 *pRx, uint8 *pTx)
{
uint32 oad;
uint8 *p = pTx;
	
	pRx += gdw698buf_OAD(pRx ,(uint32*)&oad ,TD12);
	p	+= gdw698buf_OAD(p ,(uint32*)&oad ,TD21);
	p	+= S698_Apdu_Get_Oad_Dat(0,oad, p);

	return (uint16)(p - pTx);
}

/*	获取N个对象数据  */
static uint16 _Get_N_OAD_Dat(uint8 *pRx, uint8 *pTx)
{
uint32 i, num,oad;
uint8 *p = pTx;

	pRx += gdw698Buf_Num(pRx, (uint32*)&num, TD12);
	if(num > 127)
		num = 127;
	p += gdw698Buf_Num(p, (uint32*)&num,TD21);
	for(i = 0; i < num; i ++)
	{
		pRx += gdw698buf_OAD(pRx ,(uint32*)&oad ,TD12);
		p	+= gdw698buf_OAD(p , (uint32*)&oad ,TD21);
		p	+= S698_Apdu_Get_Oad_Dat(0,oad, p);		
	}
	return (uint16)(p-pTx);
}
/*	获取记录型对象数据  */
static uint16 _Get_Record_Dat(uint8 *pRx, uint8 *pTx)
{
uint32 i, num,oad,dwTmp,iii;
uint8 *p = pTx,*pData;
RSD rsd;
OOP_PCSD_T	rcsdd;
DATETIME_S sTime,eTime;
TI ti;
TTime tTime;
uint8 Buf[2048];
uint16 oi,wTmp=0,wOldLen=0,wLen=0,wTmp2=0;

	ti.unit = 1; ti.value = 1;
	pRx += gdw698buf_OAD(pRx ,(uint32*)&oad ,TD12);
	p	+= gdw698buf_OAD(p , (uint32*)&oad ,TD21);
	oi=HIWORD(oad);
	pRx	+= gdw698buf_RSD(pRx , &rsd,TD12);
	pRx	+= gdw698buf_PCSD(pRx, &rcsdd, TD12);
	p	+= gdw698buf_PCSD(p , &rcsdd ,TD21);
	pData = p;
	switch(rsd.choice)
	{
	case 1:
		if((rsd.sel1.value.type == dt_datetime_s)
			&&(rsd.sel1.oad.value == 0x20210200))
		{
			memcpy(&sTime,&rsd.sel1.value.tmVal,sizeof(DATETIME_S));
			memcpy(&eTime,&rsd.sel1.value.tmVal,sizeof(DATETIME_S));
			num = 1;
		}
		break;
	case 2://分钟、时、日、月(指定时间间隔)
		if((rsd.sel2.from.type == dt_datetime_s)
			&&(rsd.sel2.to.type == dt_datetime_s)
			&&((rsd.sel2.span.type == dt_TI)||(rsd.sel2.span.type == dt_null))
			&&(rsd.sel2.oad.value == 0x20210200))
		{
			memcpy(&sTime,&rsd.sel2.from.tmVal,sizeof(DATETIME_S));
			if(rsd.sel2.span.type == dt_null)
				memset(&ti,0,sizeof(TI));
			else
				memcpy(&ti,&rsd.sel2.span.ti,sizeof(TI));
			if(ti.value == 0)
			{
				if((oi == 0x5002)||(oi == 0x5003))
				{
					ti.unit	= 1;
					ti.value	= 15;
				}
				else if(oi == 0x5004 || oi == 0x5005)
				{
					ti.unit	= 3;
					ti.value= 1;
				}
				else if(oi == 0x5006)
				{
					ti.unit	= 4;
					ti.value= 1;
				}
			}
			memcpy(&eTime,&rsd.sel2.to.tmVal,sizeof(DATETIME_S));
			num	= GetTimePointNum(&sTime,&eTime,&ti);
		}
		break;
	case 9:
		GetTime(&tTime);
		if((oi == 0x5002)||(oi == 0x5003))
		{//曲线冻结
			uint16 wInterval = 15;
			dwTmp	= (Time2Min(&tTime)/wInterval)*wInterval;
			Min2Time(dwTmp,&tTime);
		}
		else if((oi == 0x5004) || (oi == 0x5005))
		{//日冻结
			dwTmp	= (Time2Min(&tTime)/1440)*1440;
			if(rsd.sel9.nLast > 1)
				dwTmp	-= (rsd.sel9.nLast-1)*1440;
			Min2Time(dwTmp,&tTime);
		}
		else if(oi == 0x5006)
		{//月冻结
			tTime.Day	= 1;
			tTime.Hour	= 0;
			tTime.Min	= 0;
			tTime.Sec	= 0;
			if(rsd.sel9.nLast > 1)
			{
				for(i=0;i<(uint8)(rsd.sel9.nLast-1);i++)
				{
					tTime.Mon--;
					if(tTime.Mon == 0)
					{
						tTime.Mon	= 12;
						tTime.wYear--;
					}
				}
			}
		}
		DATETIME_S_Time(&sTime,&tTime,TD21);
		memcpy(&eTime,&tTime,TD21);
		num = 1;
		break;//日、月冻结（最近几次）
	default:
		num = 0;
		break;
	}
	pData[wLen++] = 1;
	wOldLen = wLen;
	pData[wOldLen] = 0;	
	wLen++;
	for (i=0;i<num;i++)
	{
		DATETIME_S_Time(&sTime,&tTime,TD12);
		for(iii=0;iii<rcsdd.nNum;iii++)
		{
			if(rcsdd.cols[iii].choice)
				continue;
			wTmp	= sizeof(Buf);
			if((oi == 0x5002)||(oi == 0x5003))
			{//曲线
				if(get_record_data(1,REQ_CURV,0,&tTime,&tTime,rcsdd.cols[iii].oad.value,&Buf[0],&wTmp))
				{
					if(get_data_content(rcsdd.cols[iii].oad.value,&Buf[0],&pData[wLen],&wTmp))
					{
						wLen	+= wTmp;
						wTmp2++;
					}
					else
						pData[wLen++]	= dt_null;
				}
				else
					pData[wLen++]	= dt_null;
			}
			else if(oi == 0x5004 || oi==0x5005)
			{//日冻结数据
				uint8 byClass = 0;
				if( !oi2class( HIWORD(rcsdd.cols[iii].oad.value),&byClass) )
					pData[wLen++]	= dt_null;
				else
				{
					if(get_record_data(1,REQ_DFRZ,0,&tTime,&tTime,rcsdd.cols[iii].oad.value,&Buf[0],&wTmp))
					{
						if(get_data_content(rcsdd.cols[iii].oad.value,&Buf[0],&pData[wLen],&wTmp))
						{
							wLen	+= wTmp;
							wTmp2++;
						}
						else
							pData[wLen++]	= dt_null;
					}
					else
						pData[wLen++]	= dt_null;
				}
			}
			else if(oi == 0x5006)
			{//月冻结数据
				wTmp	= sizeof(Buf);
				if(get_record_data(1,REQ_MFRZ,0,&tTime,&tTime,rcsdd.cols[iii].oad.value,&Buf[0],&wTmp))
				{
					if(get_data_content(rcsdd.cols[iii].oad.value,&Buf[0],&pData[wLen],&wTmp))
					{
						wLen	+= wTmp;
						wTmp2++;
					}
					else
						pData[wLen++]	= dt_null;
				}
				else
					pData[wLen++]	= dt_null;
			}
		}
		AddTime(&sTime,1,&ti,&sTime);
	}
	if(wTmp2)
	{
		pData[wOldLen] = 1;
		p += wLen;
	}
	else
		p += wOldLen;
	
	return (uint16)(p-pTx);
}
/*	操作一个对象  */
static uint16 _Act_One_OAD_Dat(uint8 *pRx, uint8 *pTx)
{
uint32 oad;
uint8 *p = pTx;

	pRx += gdw698buf_OAD(pRx ,(uint32*)&oad ,TD12);
	p	+= gdw698buf_OAD(p ,(uint32*)&oad ,TD21);
	p	+= S698_Apdu_Act_Oad_Dat(oad, pRx, p);

	return (uint16)(p - pTx);	
}

/*	操作N个对象  */
static uint16 _Act_N_OAD_Dat(uint8 *pRx, uint8 *pTx)
{
uint8 *p = pTx;
uint32 i,oad,num;

	pRx += gdw698Buf_Num(pRx, (uint32*)&num, TD12);
	if(num > 127)
		num = 127;	
	p	+= gdw698Buf_Num(p, (uint32*)&num,TD21);
	
	for(i = 0; i < num; i ++)
	{
		pRx += gdw698buf_OAD(pRx ,(uint32*)&oad ,TD12);
		p	+= gdw698buf_OAD(p ,(uint32*)&oad ,TD21);
		p	+= S698_Apdu_Act_Oad_Dat(oad, pRx, p);
		pRx += objGetDataLen((OBJ_DATA_TYPE)pRx[0],&pRx[1], MAX_NUM_NEST) + 1;
	}
	return (uint16)(p-pTx);
}

/*	698-Get 方法  */
static uint16 _Udp_Apdu_Get_Req(uint8 *pRx, uint8 *pTx)
{
uint8 *p = pTx;

	*p++ = GET_Response;
	switch (pRx[0])
	{
	case 1:		//单个操作
		*p++ = *pRx++;
		*p++ = *pRx++;				//PIID
		p += _Get_One_OAD_Dat(pRx, p);
		break;
	case 2:		//多个操作	
		*p++ = *pRx++;
		*p++ = *pRx++;				//PIID
		p += _Get_N_OAD_Dat(pRx, p);
		break;
	case 3:		//记录型操作
		*p++ = *pRx++;
		*p++ = *pRx++;				//PIID
		p += _Get_Record_Dat(pRx, p);
		break;
	default:
		return 0;
	}
	*p++ = 0;		//跟随上报信息域
	*p++ = 0;		//时间标签	
	return (uint16)(p - pTx);
}

/*	698-Action 方法  */
static uint16 _Udp_Apdu_Act_Req(uint8 *pRx, uint8 *pTx)
{
uint8 *p = pTx;

	*p++ = ACTION_Response;
	switch (pRx[0])
	{
	case 1:		//单个操作
		*p++ = *pRx++;
		*p++ = *pRx++;				//PIID
		p += _Act_One_OAD_Dat(pRx, p);
		break;
	case 2:		//多个操作	
		*p++ = *pRx++;
		*p++ = *pRx++;				//PIID
		p += _Act_N_OAD_Dat(pRx, p);
		break;
	default:
		return 0;
	}
	*p++ = 0;		//跟随上报信息域
	*p++ = 0;		//时间标签	
	return (uint16)(p - pTx);
}

/*	GDW698从规约(仅APDU层)处理 */
static BOOL _protocol_S698_Apdu(uint8 *pRx, uint16 Rxlen, uint8 *pTx, uint16 *Txlen)
{
uint8 *p = pRx;
uint8 req;
		
	req = *p++;
	switch(req)
	{
	case GET_Request:	*Txlen = _Udp_Apdu_Get_Req(p, pTx);	break;
	case ACTION_Request:*Txlen = _Udp_Apdu_Act_Req(p, pTx);	break;
	case SET_Request:		/* 暂无 */
	default:
		*Txlen = 0;
		break;
	}
	return (*Txlen == 0) ? FALSE : TRUE;
}

/*	创建UNIX域  */
static int _UDP_UNIX_Open(const char *sun_path)
{
int socket_fd;
#if MOS_LINUX
struct sockaddr_un serveraddr;
socklen_t addrlen = sizeof(serveraddr);
int bReuseAddr=1,nBio=1;

	socket_fd = socket(PF_UNIX, SOCK_DGRAM, 0);
	if(socket_fd < 0)
	{		
		return -1;
	}
	setsockopt(socket_fd, SOL_SOCKET, SO_REUSEADDR, (char*)&bReuseAddr, sizeof(int));//ss=0:success;-1:fail
	//非阻塞模式
	ioctl(socket_fd,FIONBIO ,(char*)&nBio);			
	unlink(sun_path);
	bzero(&serveraddr, sizeof(serveraddr));
	/* 填充服务器本地信息结构体 */
    serveraddr.sun_family = AF_UNIX;
	strncpy(serveraddr.sun_path, sun_path, sizeof(serveraddr.sun_path) - 1);
    //.strcpy(serveraddr.sun_path, sun_path);
	/* 绑定 */	
    if(bind(socket_fd, (struct sockaddr *)&serveraddr, addrlen) < 0)
	{
		close(socket_fd);
		unlink(sun_path);		
		return -1;
    }		
#endif
	return socket_fd;
}

/*	GDW698从规约(UDP通讯方式) */
static void _UDP_Daemon(void)
{
#if MOS_LINUX
TJCRxBuf *pJCRxBuf;
uint8 *p, *pTx, *pRx;
int ret,count=0;
uint16 len;
struct sockaddr_un clientaddr,tranclientaddr;
socklen_t addrlen,addrlen2;
uint32 dwLen;

	if(!FileIsExist(SOCKET_PATH))
		CreatAppDir(SOCKET_PATH);
		
	jc_socket_fd = _UDP_UNIX_Open(UNIX_DOMAIN);
	if(jc_socket_fd < 0)
	{
		Trace("create UDP port fail!!!");
		return ;
	}

	p = MemAlloc(UDP_S698_APDU_SIZE_MAX * 2);
	if(NULL == p)
	{
		Trace("config UDP apdu fail!!!");
		close(jc_socket_fd);
		unlink(UNIX_DOMAIN);		
		return ;
	}
	memset(&clientaddr,0,sizeof(clientaddr));
	addrlen	= sizeof(clientaddr);
	addrlen2= addrlen;
	//等待底层采集任务就绪
	os_Sleep(10000);
	/* 就算是发送报文在组帧的时候超缓冲区长度了,最大的影响也仅仅就是把Rxbuf的数据给冲掉. */
	pTx = &p[UDP_S698_APDU_SIZE_MAX * 0];
	pRx = &p[UDP_S698_APDU_SIZE_MAX * 1];
	while(1)
	{
		if(count >= 120000)	
		{//120秒没有收到数据重新初始化
			count	= 0;
			if(jc_socket_fd >= 0)
				close(jc_socket_fd);
			unlink(UNIX_DOMAIN);					
			os_Sleep(10);
			jc_socket_fd = _UDP_UNIX_Open(UNIX_DOMAIN);	
			if (jc_socket_fd < 0)
				Trace("Reinit UDP server port fail!!!");
			else
				Trace("Reinit UDP server port succ!!!");
		}
		if(jc_socket_fd < 0)
		{				
			count	+= 1000;
			os_Sleep(1000);
			continue;
		}
		if(NULL != gSpiPassThrough)
		{
			if(gSpiPassThrough->byTranStep 
				&& (gSpiPassThrough->byTranStep == 2))
			{//透传有效				
				len	= 0;
				pTx[len++]	= PROXY_Response;
				dwLen		= gSpiPassThrough->wDownLen;
				if(dwLen > (UDP_S698_APDU_SIZE_MAX-100))
					dwLen = (UDP_S698_APDU_SIZE_MAX-100);
				len	+= gdw698Buf_Num(&pTx[len],&dwLen,TD21);
				memcpy(&pTx[len],gSpiPassThrough->pDownBuffer,dwLen);
				len	+= dwLen;				
				addrlen	= addrlen2;
				sendto(jc_socket_fd, pTx, len, 0,(struct sockaddr *)&tranclientaddr, addrlen);
				gSpiPassThrough->byTranStep	= 0;
				gSpiPassThrough->bInFactory	= 0;
				Trace("through %d",dwLen);
			}
		}
		addrlen	= addrlen2;		
		len = ret = recvfrom(jc_socket_fd, pRx, UDP_S698_APDU_SIZE_MAX, 0, (struct sockaddr *)&clientaddr, &addrlen);
		
		if(ret > 0)
		{		
//			Trace("jc socket %d len %d",jc_socket_fd,len);
			if(IsInWatching(PORT_UDP_UP))
				WriteRxWatch(pRx,len,"OK");
			if(pRx[0] == PROXY_Request)
			{				
				if(NULL != gSpiPassThrough)
				{
					if(gSpiPassThrough->byTranStep == 0)
					{						
						memcpy(&tranclientaddr,&clientaddr,sizeof(tranclientaddr));
						len	= 1;
						len	+= gdw698Buf_Num(&pRx[1],&dwLen,TD12);						
						api_PassThrough(&pRx[len],(uint16)dwLen);
					}
				}
			}
			else
			{
				os_SEM_P(_PV_jc_UDP);
				pJCRxBuf	= &JCRxBufCtrl.JCRxBuf[JCRxBufCtrl.byWPtr&(MAX_RX_S698_APDU_NUM-1)];
				memcpy(pJCRxBuf->RxBuf,pRx,len);
				pJCRxBuf->wWPtr	= len;
				memcpy(&pJCRxBuf->clientaddr,&clientaddr,sizeof(clientaddr));
				JCRxBufCtrl.byWPtr++;
				os_SEM_V(_PV_jc_UDP);				
			}
			if((pRx[0] == PROXY_Request) || (pRx[0] == GET_Request) || (pRx[0] == ACTION_Request))
				count	= 0;
		}
		else
		{
			count++;
			os_Sleep(1);
		}
	}
#endif
}

static void _UDP_TxDaemon(void)
{
TJCRxBuf *pJCRxBuf;
uint8 *pTx;
#if(MOS_LINUX)
socklen_t addrlen;
#endif
uint16 len;
uint8 byNum;
	pTx = MemAlloc(UDP_S698_APDU_SIZE_MAX );
	while(1)
	{
		os_SEM_P(_PV_jc_UDP);
		byNum	= (uint8)(JCRxBufCtrl.byWPtr-JCRxBufCtrl.byRPtr);
		if(byNum > MAX_RX_S698_APDU_NUM)
		{
			JCRxBufCtrl.byRPtr	= JCRxBufCtrl.byWPtr-MAX_RX_S698_APDU_NUM;
		}
		if(byNum)
		{
			pJCRxBuf	= &JCRxBufCtrl.JCRxBuf[JCRxBufCtrl.byRPtr&(MAX_RX_S698_APDU_NUM-1)];
			JCRxBufCtrl.byRPtr++;
		}	
		os_SEM_V(_PV_jc_UDP);
		if(byNum && (jc_socket_fd >= 0))
		{
//			TraceHex("UDPRx:",pJCRxBuf->RxBuf,pJCRxBuf->wWPtr);
			if(_protocol_S698_Apdu(pJCRxBuf->RxBuf, pJCRxBuf->wWPtr, pTx, &len) == TRUE)
			{
//				TraceHex("UDPTx:",pTx,len);
			#if(MOS_LINUX)
				addrlen	= sizeof(struct sockaddr_un );
				sendto(jc_socket_fd, pTx, len, 0,(struct sockaddr *)&pJCRxBuf->clientaddr, addrlen);	
				if(IsInWatching(PORT_UDP_UP))
					WriteTxWatch(pTx,len,"OK");
//				Trace("udp tx %d %d",jc_socket_fd,len);
			#endif
			} 			
		}
		if(byNum < 2)
			os_Sleep(1);
	}
}
void init_698UDPUP(void)
{
TTKI tki={0};
char tkName[50]={0};
uint32 i;

	Trace("init_698UDPUP");
	//创建一个信号量,2个发送处理线程
	_PV_jc_UDP		= os_SEMInit();
	for(i=0;i<2;i++)
	{
		DF_sprintf(tkName,"udp698T%d",i);
		tki.ifTaskEntry	= (FV_H)_UDP_TxDaemon;
		tki.iPri		= MTPRI_USER;
		tki.idwStackSize= 0x20000;
		tki.iszName		= tkName;
		os_tkInstall(&tki);
	}
	//接收处理线程
	tki.ifTaskEntry	= (FV_H)_UDP_Daemon;
	tki.iPri		= MTPRI_USER;
	tki.idwStackSize= 0x20000;
	tki.iszName		= "udp_698";
	os_tkInstall(&tki);
}

