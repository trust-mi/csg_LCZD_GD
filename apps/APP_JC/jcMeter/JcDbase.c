///////////////////////////////////////////////////////////////
//	文 件 名 :JcDbase.c
//	文件功能 :交采实时数据管理
//	作    者 : 孙可、蒋剑跃
//	创建时间 : 2021年7月19日
//	项目名称 ：Protocol
//	操作系统 :
//	备    注 :
//	历史记录： :
///////////////////////////////////////////////////////////////
#include "app_jc.h"
static const char *JcMeterDbaseFile = FOLDER_DATA_PATH"MyJcMeterDbase.dat";
/* 本地交采数据库 */
static tJCDbase_Struct MyJcMeterDbase={0};
/* 申请数据库访问互斥锁 */
static HPARA JcDbaselock = NULL;
const uint8 mmxu1_len[JC_DBASE_HARM_Q_BASE_INTx3 + 1] = {
	sizeof(uint16) * 1,	//JC_DBASE_MMXU_FREQ_WORDx1
	sizeof(uint16) * 3,	//JC_DBASE_MMXU_VOL_WORDx3
	sizeof(uint16) * 3, //JC_DBASE_MMXU_VOL_SEQ_WORDx3
	sizeof(uint16) * 3, //JC_DBASE_MMXU_VOL_LINE_WORDx3
	sizeof(int32) * 3,	//JC_DBASE_MMXU_CUR_INTx3
	sizeof(int32) * 3,	//JC_DBASE_MMXU_CUR_SEQ_INTx3
	sizeof(int32) * 1,	//JC_DBASE_MMXU_CUR_I0_INTx1
	sizeof(int32) * 1,  //JC_DBASE_MMXU_CUR_ZERO_INTx1,
	sizeof(int32) * 4,	//JC_DBASE_MMXU_P_INTx4
	sizeof(int32) * 4,	//JC_DBASE_MMXU_Q_INTx4
	sizeof(int32) * 4,	//JC_DBASE_MMXU_S_INTx4
	sizeof(int16) * 4,	//JC_DBASE_MMXU_PF_SHORTx4
	sizeof(uint16) * 3,	//JC_DBASE_MMXU_ANG_U_WORDx3
	sizeof(uint16) * 3,	//JC_DBASE_MMXU_ANG_I_WORDx3
	sizeof(uint16) * 3,	//JC_DBASE_MMXU_ANG_UI_WORDx3
	sizeof(uint16) * 1,	//JC_DBASE_MMXU_U_UNBALANCE_WORDx1
	sizeof(uint16) * 1,	//JC_DBASE_MMXU_I_UNBALANCE_WORDx1
	sizeof(uint16) * 1,	//JC_DBASE_MMXU_LOADRATIO_WORDx1
	sizeof(int16) * 1,	//JC_DBASE_MMXU_TEMP_SHORTx1
	sizeof(uint16) * 1,	//JC_DBASE_MMXU_BATV_SHORTx1
	sizeof(uint16) * 7,	//JC_DBASE_MMXU_METERWORD_WORDx7
	sizeof(uint8) * 3,  //JC_DBASE_MMXU_LOOP_STATUS_BYTEx3
	sizeof(uint16) * 1, //JC_DBASE_MMXU_U_UNBALANCE_ZERO_WORDx1
	sizeof(int16) * 3,  //JC_DBASE_MMXU_U_DIFF_SHORTx3
	sizeof(uint16) * 1, //JC_DBASE_MMXU_F_DIFF_WORDx1,
	sizeof(int32) * 4,  //JC_DBASE_MMXU_P_MIN_INTx4,
	sizeof(uint16) * 3,	//JC_DBASE_HARM_UBASE_WORDx3
	sizeof(int32) * 3,	//JC_DBASE_HARM_IBASE_INTx3
	sizeof(uint16) * 3,	//JC_DBASE_HARM_UBASE_ANG_WORDx3
	sizeof(uint16) * 3,	//JC_DBASE_HARM_IBASE_ANG_WORDx3
	sizeof(int32) * 3,  //JC_DBASE_HARM_Q_BASE_INTx3
};

static int32 _Get_Size_Of_Dbase_Dat(int32 enum_type)
{/*	获取交叉本地数据库中 指定数据项的长度  */
	if(enum_type <= JC_DBASE_HARM_Q_BASE_INTx3)
	{
		return mmxu1_len[enum_type - JC_DBASE_MMXU_FREQ_WORDx1];
	}
	else if (enum_type <= JC_DBASE_HARM_PC_Harm_INTx41)
	{
		return sizeof(int32)*HAMONIC_ANYSIS_NUM;
	}
	else if (enum_type <= JC_DBASE_HARM_IC_Harm_INTx41)
	{
        return sizeof(int32)*HAMONIC_ANYSIS_NUM;
	}
	else if(enum_type <= JC_DBASE_HARM_IC_PERCENT_WORDx41)
	{
		return sizeof(uint16) * HAMONIC_ANYSIS_NUM;
	}
	else if (enum_type <= JC_DBASE_HARM_I_ABERRATION_WORDx3)
	{
        return sizeof(uint16) * 3;
	}
	else if(enum_type <= JC_DBASE_ENERGY_HARM_ACTIVE_NEG_T_DLONGx5)
	{
		return sizeof(uint64) * OOP_FULL_RATES;
	}
	else if(enum_type <= JC_DBASE_EXTEND_AHORT_DWORDx4)
	{
		return sizeof(uint32) * 4;
	}
	else if(enum_type <= JC_DBASE_DEMAND_RT_XL_S_INTx1)
	{
		return sizeof(int32) * 1;
	}
	else if(enum_type <= JC_DBASE_DEMAND_REACTIVE_IV_T_tOneXLDBx5)
	{
		return sizeof(tOneXLDB) * OOP_FULL_RATES;
	}
	else if(enum_type <= JC_DBASE_DEMAND_FREEZE_REACTIVE_IV_T_tOneXLDBx1)
	{
		return sizeof(tOneXLDB) * 1;
	}
	else if(enum_type <= JC_DBASE_VOL_STAT_MON_tVOLSTATINFOx1)
	{
		return sizeof(tVOLSTATINFO) * 1;
	}
	else if(enum_type <= JC_DBASE_CUR_STAT_MON_MMx3)
	{
		return sizeof(tCURSTATINFO) * 1;
	}
	else if(enum_type <= JC_DBASE_RE_POW_STAT_MON_MMx4)
	{
		return sizeof(tPOWSTATINFO) * 1;
	}
	else if(enum_type <= JC_DBASE_PF_STAT_MON_MMx4)
	{
		return sizeof(tPFSTATINFO) * 1;
	}
	else if (enum_type <= JC_DBASE_DIFF_STAT_DAY_AVG)
	{
		return sizeof(tDIFFSTA) * 1;
	}
	else if (enum_type <= JC_DBASE_CUR_IMB_STAT_MON)
	{
		return sizeof(tIMBSTATINFO) * 1;
	}
	else if (enum_type <= JC_DBASE_PF_T_SEC_STAT_MON)
	{
		return sizeof(tSECSTATINFO) * 1;
	}
	else if (enum_type <= JC_DBASE_FILCKER_LONG)
	{
		return sizeof(uint32)*PH_NUM;
	}
	else if (enum_type <= JC_DBASE_VOL_C_FLUC_tVOLFLUCTUATx1)
	{
		return sizeof(tVOLFLUCTUAT) * 1;
	}
	else if (enum_type <= JC_DBASE_VOL_C_FLUC_DAY_tVOLFLUCTUATMMx1)
	{
		return sizeof(tVOLFLUCTUATMM) * 1;
	}
	else if (enum_type <= JC_DBASE_VOL_C_FLUC_MON_tVOLFLUCTUATMMx1)
	{
		return sizeof(tVOLFLUCTUATMM) * 1;
	}
	else if (enum_type == JC_DBASE_MMXU_AUX_WORDx1)
	{
		return sizeof(uint16) * 1;
	}
	else
	{
		return 0;
	}
}

///////////////////////////////////////////////////////////////
//	函 数 名 : JC_Local_Dbase_Init
//	函数功能 : 交采本地实时数据初始化
//	处理过程 : 1)分配数据空间 2)创建一个读写锁
//	备    注 :
//	作    者 : 孙可
//	时    间 : 2021年7月19日
//	返 回 值 : void
//	参数说明 : void
///////////////////////////////////////////////////////////////
void JC_Local_Dbase_Init(void)
{
	/* 数据库清空 */
	memset(&MyJcMeterDbase, 0x00, sizeof(MyJcMeterDbase));
	/* 数据库互斥锁 */
	JcDbaselock	= os_SEMInit();
	if(JcDbaselock == NULL)
	{
		Trace("create PV [JcDbaselock] fail!!!");
	}
}

///////////////////////////////////////////////////////////////
//	函 数 名 : Set_Data_To_JC_Dbase
//	函数功能 : 将数据存入到实时库中
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2021年7月19日
//	返 回 值 : BOOL
//	参数说明 : uint8 enum_type,
//				 void *pDat,
//				 uint8 len
///////////////////////////////////////////////////////////////
BOOL Set_Data_To_JC_Dbase(uint8 enum_type, void *pDat, uint8 len)
{
BOOL result = TRUE;

	if((enum_type >= JC_DBASE_DATA_INDEX_MAX)
		|| (pDat == NULL))
	{
		Trace("Set_Data_To_JC_Dbase para[%d][%p] is not correct!!!",enum_type,pDat);
		return FALSE;
	}
	if(len != _Get_Size_Of_Dbase_Dat(enum_type))
	{
		Trace("type[%d] length[%d] is not same of Memalloc[%d]!!!",enum_type,len,_Get_Size_Of_Dbase_Dat(enum_type));
		return FALSE;
	}
	os_SEM_P(JcDbaselock);
	if(enum_type <= JC_DBASE_MMXU_P_MIN_INTx4)
	{
		switch(enum_type)
		{
		case JC_DBASE_MMXU_FREQ_WORDx1:
			memcpy(&MyJcMeterDbase.Mmxu_dat.Freq, pDat, len);
			break;
		case JC_DBASE_MMXU_VOL_WORDx3:
			memcpy(&MyJcMeterDbase.Mmxu_dat.Vol[0], pDat, len);
			break;
		case JC_DBASE_MMXU_VOL_SEQ_WORDx3:
			memcpy(&MyJcMeterDbase.Mmxu_dat.Vol_Seq[0], pDat, len);
			break;
		case JC_DBASE_MMXU_VOL_LINE_WORDx3:
			memcpy(&MyJcMeterDbase.Mmxu_dat.Vol_Line[0], pDat, len);
			break;
		case JC_DBASE_MMXU_CUR_INTx3:
			memcpy(&MyJcMeterDbase.Mmxu_dat.Cur[0], pDat, len);
			break;
		case JC_DBASE_MMXU_CUR_SEQ_INTx3:
			memcpy(&MyJcMeterDbase.Mmxu_dat.Cur_Seq[0], pDat, len);
			break;
		case JC_DBASE_MMXU_CUR_I0_INTx1:
			memcpy(&MyJcMeterDbase.Mmxu_dat.Cur[PH_N], pDat, len);
			break;
		case JC_DBASE_MMXU_CUR_ZERO_INTx1:
			memcpy(&MyJcMeterDbase.Mmxu_dat.Cur_ZERO, pDat, len);
			break;
		case JC_DBASE_MMXU_P_INTx4:
			memcpy(&MyJcMeterDbase.Mmxu_dat.P[0], pDat, len);
			break;
		case JC_DBASE_MMXU_Q_INTx4:
			memcpy(&MyJcMeterDbase.Mmxu_dat.Q[0], pDat, len);
			break;
		case JC_DBASE_MMXU_S_INTx4:
			memcpy(&MyJcMeterDbase.Mmxu_dat.S[0], pDat, len);
			break;
		case JC_DBASE_MMXU_PF_SHORTx4:
			memcpy(&MyJcMeterDbase.Mmxu_dat.Cos[0], pDat, len);
			break;
		case JC_DBASE_MMXU_ANG_U_WORDx3:
			memcpy(&MyJcMeterDbase.Mmxu_dat.Ang_U[0], pDat, len);
			break;
		case JC_DBASE_MMXU_ANG_I_WORDx3:
			memcpy(&MyJcMeterDbase.Mmxu_dat.Ang_I[0], pDat, len);
			break;
		case JC_DBASE_MMXU_ANG_UI_WORDx3:
			memcpy(&MyJcMeterDbase.Mmxu_dat.Ang_UI[0], pDat, len);
			break;
		case JC_DBASE_MMXU_U_UNBALANCE_WORDx1:
			memcpy(&MyJcMeterDbase.Mmxu_dat.U_unbalance, pDat, len);
			break;
		case JC_DBASE_MMXU_I_UNBALANCE_WORDx1:
			memcpy(&MyJcMeterDbase.Mmxu_dat.I_unbalance, pDat, len);
			break;
		case JC_DBASE_MMXU_LOADRATIO_WORDx1:
			memcpy(&MyJcMeterDbase.Mmxu_dat.LoadRatio, pDat, len);
			break;
		case JC_DBASE_MMXU_TEMP_SHORTx1:
			memcpy(&MyJcMeterDbase.Mmxu_dat.Temperture, pDat, len);
			break;
		case JC_DBASE_MMXU_BATV_SHORTx1:
			memcpy(&MyJcMeterDbase.Mmxu_dat.Batv, pDat, len);
			break;
		case JC_DBASE_MMXU_METERWORD_WORDx7:
			memcpy(&MyJcMeterDbase.Mmxu_dat.MeterWord[0], pDat, len);
			break;
		case JC_DBASE_MMXU_LOOP_STATUS_BYTEx3 :
			memcpy(&MyJcMeterDbase.Mmxu_dat.Loop_Status[0], pDat, len);
			break;
		case JC_DBASE_MMXU_U_UNBALANCE_ZERO_WORDx1:
			memcpy(&MyJcMeterDbase.Mmxu_dat.U_unbalance_zero, pDat, len);
			break;
		case JC_DBASE_MMXU_U_DIFF_SHORTx3:
			memcpy(&MyJcMeterDbase.Mmxu_dat.Diff_Vol, pDat, len);
			break;
		case JC_DBASE_MMXU_F_DIFF_WORDx1:
			memcpy(&MyJcMeterDbase.Mmxu_dat.Diff_Freq, pDat, len);
			break;
		case JC_DBASE_MMXU_P_MIN_INTx4:
			memcpy(&MyJcMeterDbase.Mmxu_dat.P_Min[0], pDat, len);
			break;
		default:
			result = FALSE;
			break;
		}
	}
	else if(enum_type <= JC_DBASE_HARM_I_ABERRATION_WORDx3)
	{
		switch(enum_type)
		{
		case JC_DBASE_HARM_UBASE_WORDx3:
			memcpy(&MyJcMeterDbase.Harm_dat.U_base[0],pDat ,len);
			break;
		case JC_DBASE_HARM_IBASE_INTx3:
			memcpy(&MyJcMeterDbase.Harm_dat.I_base[0],pDat ,len);
			break;
		case JC_DBASE_HARM_UBASE_ANG_WORDx3:
			memcpy(&MyJcMeterDbase.Harm_dat.Base_U_Ang[0],pDat ,len);
			break;
		case JC_DBASE_HARM_IBASE_ANG_WORDx3:
			memcpy(&MyJcMeterDbase.Harm_dat.Base_I_Ang[0],pDat ,len);
			break;
		case JC_DBASE_HARM_Q_BASE_INTx3:
			memcpy(&MyJcMeterDbase.Harm_dat.Q_Base[0],pDat ,len);
			break;
		case JC_DBASE_HARM_PA_Harm_INTx41:
			memcpy(&MyJcMeterDbase.Harm_dat.P_Harm[PH_A][0],pDat ,len);
			break;
		case JC_DBASE_HARM_PB_Harm_INTx41:
			memcpy(&MyJcMeterDbase.Harm_dat.P_Harm[PH_B][0],pDat ,len);
			break;
		case JC_DBASE_HARM_PC_Harm_INTx41:
			memcpy(&MyJcMeterDbase.Harm_dat.P_Harm[PH_C][0],pDat ,len);
			break;
        case JC_DBASE_HARM_IA_Harm_INTx41:
			memcpy(&MyJcMeterDbase.Harm_dat.I_Harm[PH_A][0],pDat ,len);
			break;
		case JC_DBASE_HARM_IB_Harm_INTx41:
			memcpy(&MyJcMeterDbase.Harm_dat.I_Harm[PH_B][0],pDat ,len);
			break;
		case JC_DBASE_HARM_IC_Harm_INTx41:
			memcpy(&MyJcMeterDbase.Harm_dat.I_Harm[PH_C][0],pDat ,len);
			break;
		case JC_DBASE_HARM_UA_Harm_WORDx41:
			memcpy(&MyJcMeterDbase.Harm_dat.U_Harm[PH_A][0],pDat ,len);
			break;
		case JC_DBASE_HARM_UB_Harm_WORDx41:
			memcpy(&MyJcMeterDbase.Harm_dat.U_Harm[PH_B][0],pDat ,len);
			break;
		case JC_DBASE_HARM_UC_Harm_WORDx41:
			memcpy(&MyJcMeterDbase.Harm_dat.U_Harm[PH_C][0],pDat ,len);
			break;
		case JC_DBASE_HARM_UA_PERCENT_WORDx41:
			memcpy(&MyJcMeterDbase.Harm_dat.Harm_U_percent[PH_A][0],pDat ,len);
			break;
		case JC_DBASE_HARM_UB_PERCENT_WORDx41:
			memcpy(&MyJcMeterDbase.Harm_dat.Harm_U_percent[PH_B][0],pDat ,len);
			break;
		case JC_DBASE_HARM_UC_PERCENT_WORDx41:
			memcpy(&MyJcMeterDbase.Harm_dat.Harm_U_percent[PH_C][0],pDat ,len);
			break;
		case JC_DBASE_HARM_IA_PERCENT_WORDx41:
			memcpy(&MyJcMeterDbase.Harm_dat.Harm_I_percent[PH_A][0],pDat ,len);
			break;
		case JC_DBASE_HARM_IB_PERCENT_WORDx41:
			memcpy(&MyJcMeterDbase.Harm_dat.Harm_I_percent[PH_B][0],pDat ,len);
			break;
		case JC_DBASE_HARM_IC_PERCENT_WORDx41:
			memcpy(&MyJcMeterDbase.Harm_dat.Harm_I_percent[PH_C][0],pDat ,len);
			break;
		case JC_DBASE_HARM_U_ABERRATION_WORDx3:
			memcpy(&MyJcMeterDbase.Harm_dat.U_Aberration[0],pDat ,len);
			break;
		case JC_DBASE_HARM_I_ABERRATION_WORDx3:
			memcpy(&MyJcMeterDbase.Harm_dat.I_Aberration[0],pDat ,len);
			break;
		case JC_DBASE_HARM_ANGA_WORDx21:
			memcpy(&MyJcMeterDbase.Harm_dat.Harm_Ang[PH_A][0],pDat ,len);
			break;
		case JC_DBASE_HARM_ANGB_WORDx21:
			memcpy(&MyJcMeterDbase.Harm_dat.Harm_Ang[PH_B][0],pDat ,len);
			break;
		case JC_DBASE_HARM_ANGC_WORDx21:
			memcpy(&MyJcMeterDbase.Harm_dat.Harm_Ang[PH_C][0],pDat ,len);
			break;
		default:
			result = FALSE;
			break;
		}
	}
	else if(enum_type <= JC_DBASE_ENERGY_REACTIVE_IV_T_DLONGx5)
	{
		uint64 dlVal[OOP_FULL_RATES];
		uint8 i;

		switch(enum_type)
		{
		case JC_DBASE_ENERGY_ACTIVE_POS_A_DLONGx5:
		case JC_DBASE_ENERGY_ACTIVE_POS_B_DLONGx5:
		case JC_DBASE_ENERGY_ACTIVE_POS_C_DLONGx5:
		case JC_DBASE_ENERGY_ACTIVE_POS_T_DLONGx5:
			memcpy(dlVal, pDat, len);
			for(i = 0; i < OOP_FULL_RATES; i ++)
				MyJcMeterDbase.Energy_dat.EngNormal[i][enum_type - JC_DBASE_ENERGY_ACTIVE_POS_A_DLONGx5].Eng_ACTIVE_POS = dlVal[i];
			break;
		case JC_DBASE_ENERGY_ACTIVE_NEG_A_DLONGx5:
		case JC_DBASE_ENERGY_ACTIVE_NEG_B_DLONGx5:
		case JC_DBASE_ENERGY_ACTIVE_NEG_C_DLONGx5:
		case JC_DBASE_ENERGY_ACTIVE_NEG_T_DLONGx5:
			memcpy(dlVal, pDat, len);
			for(i = 0; i < OOP_FULL_RATES; i ++)
				MyJcMeterDbase.Energy_dat.EngNormal[i][enum_type - JC_DBASE_ENERGY_ACTIVE_NEG_A_DLONGx5].Eng_ACTIVE_NEG = dlVal[i];
			break;
		case JC_DBASE_ENERGY_REACTIVE_I_A_DLONGx5:
		case JC_DBASE_ENERGY_REACTIVE_I_B_DLONGx5:
		case JC_DBASE_ENERGY_REACTIVE_I_C_DLONGx5:
		case JC_DBASE_ENERGY_REACTIVE_I_T_DLONGx5:
			memcpy(dlVal, pDat, len);
			for(i = 0; i < OOP_FULL_RATES; i ++)
				MyJcMeterDbase.Energy_dat.EngNormal[i][enum_type - JC_DBASE_ENERGY_REACTIVE_I_A_DLONGx5].Eng_REACTIVE_I = dlVal[i];
			break;
		case JC_DBASE_ENERGY_REACTIVE_II_A_DLONGx5:
		case JC_DBASE_ENERGY_REACTIVE_II_B_DLONGx5:
		case JC_DBASE_ENERGY_REACTIVE_II_C_DLONGx5:
		case JC_DBASE_ENERGY_REACTIVE_II_T_DLONGx5:
			memcpy(dlVal, pDat, len);
			for(i = 0; i < OOP_FULL_RATES; i ++)
				MyJcMeterDbase.Energy_dat.EngNormal[i][enum_type - JC_DBASE_ENERGY_REACTIVE_II_A_DLONGx5].Eng_REACTIVE_II = dlVal[i];
			break;
		case JC_DBASE_ENERGY_REACTIVE_III_A_DLONGx5:
		case JC_DBASE_ENERGY_REACTIVE_III_B_DLONGx5:
		case JC_DBASE_ENERGY_REACTIVE_III_C_DLONGx5:
		case JC_DBASE_ENERGY_REACTIVE_III_T_DLONGx5:
			memcpy(dlVal, pDat, len);
			for(i = 0; i < OOP_FULL_RATES; i ++)
				MyJcMeterDbase.Energy_dat.EngNormal[i][enum_type - JC_DBASE_ENERGY_REACTIVE_III_A_DLONGx5].Eng_REACTIVE_III = dlVal[i];
			break;
		case JC_DBASE_ENERGY_REACTIVE_IV_A_DLONGx5:
		case JC_DBASE_ENERGY_REACTIVE_IV_B_DLONGx5:
		case JC_DBASE_ENERGY_REACTIVE_IV_C_DLONGx5:
		case JC_DBASE_ENERGY_REACTIVE_IV_T_DLONGx5:
			memcpy(dlVal, pDat, len);
			for(i = 0; i < OOP_FULL_RATES; i ++)
				MyJcMeterDbase.Energy_dat.EngNormal[i][enum_type - JC_DBASE_ENERGY_REACTIVE_IV_A_DLONGx5].Eng_REACTIVE_IV = dlVal[i];
			break;
		default:
			result = FALSE;
			break;
		}
	}
	else if(enum_type <= JC_DBASE_ENERGY_APPARENT_NEG_T_DLONGx5)
	{
		uint64 dlVal[OOP_FULL_RATES];
		uint8 i;

		switch(enum_type)
		{
		case JC_DBASE_ENERGY_ACTIVE_COMB_A_DLONGx5:
		case JC_DBASE_ENERGY_ACTIVE_COMB_B_DLONGx5:
		case JC_DBASE_ENERGY_ACTIVE_COMB_C_DLONGx5:
		case JC_DBASE_ENERGY_ACTIVE_COMB_T_DLONGx5:
			memcpy(dlVal, pDat, len);
			for(i = 0; i < OOP_FULL_RATES; i ++)
				MyJcMeterDbase.Energy_dat.EngComb[i][enum_type - JC_DBASE_ENERGY_ACTIVE_COMB_A_DLONGx5].Eng_ACTIVE_COMB = dlVal[i];
			break;
		case JC_DBASE_ENERGY_REACTIVE_COMB1_A_DLONGx5:
		case JC_DBASE_ENERGY_REACTIVE_COMB1_B_DLONGx5:
		case JC_DBASE_ENERGY_REACTIVE_COMB1_C_DLONGx5:
		case JC_DBASE_ENERGY_REACTIVE_COMB1_T_DLONGx5:
			memcpy(dlVal, pDat, len);
			for(i = 0; i < OOP_FULL_RATES; i ++)
				MyJcMeterDbase.Energy_dat.EngComb[i][enum_type - JC_DBASE_ENERGY_REACTIVE_COMB1_A_DLONGx5].Eng_REACTIVE_COMB1 = dlVal[i];
			break;
		case JC_DBASE_ENERGY_REACTIVE_COMB2_A_DLONGx5:
		case JC_DBASE_ENERGY_REACTIVE_COMB2_B_DLONGx5:
		case JC_DBASE_ENERGY_REACTIVE_COMB2_C_DLONGx5:
		case JC_DBASE_ENERGY_REACTIVE_COMB2_T_DLONGx5:
			memcpy(dlVal, pDat, len);
			for(i = 0; i < OOP_FULL_RATES; i ++)
				MyJcMeterDbase.Energy_dat.EngComb[i][enum_type - JC_DBASE_ENERGY_REACTIVE_COMB2_A_DLONGx5].Eng_REACTIVE_COMB2 = dlVal[i];
			break;
		case JC_DBASE_ENERGY_APPARENT_POS_A_DLONGx5:
		case JC_DBASE_ENERGY_APPARENT_POS_B_DLONGx5:
		case JC_DBASE_ENERGY_APPARENT_POS_C_DLONGx5:
		case JC_DBASE_ENERGY_APPARENT_POS_T_DLONGx5:
			memcpy(dlVal, pDat, len);
			for(i = 0; i < OOP_FULL_RATES; i ++)
				MyJcMeterDbase.Energy_dat.EngExt[i][enum_type - JC_DBASE_ENERGY_APPARENT_POS_A_DLONGx5].Eng_APPARENT_POS = dlVal[i];
			break;
		case JC_DBASE_ENERGY_APPARENT_NEG_A_DLONGx5:
		case JC_DBASE_ENERGY_APPARENT_NEG_B_DLONGx5:
		case JC_DBASE_ENERGY_APPARENT_NEG_C_DLONGx5:
		case JC_DBASE_ENERGY_APPARENT_NEG_T_DLONGx5:
			memcpy(dlVal, pDat, len);
			for(i = 0; i < OOP_FULL_RATES; i ++)
				MyJcMeterDbase.Energy_dat.EngExt[i][enum_type - JC_DBASE_ENERGY_APPARENT_NEG_A_DLONGx5].Eng_APPARENT_NEG = dlVal[i];
			break;
		default:
			result = FALSE;
			break;
		}
	}
	else if(enum_type <= JC_DBASE_EXTEND_AHORT_DWORDx4)
	{
		uint64 dlVal[OOP_FULL_RATES];
		uint8 i;

		switch(enum_type)
		{
		case JC_DBASE_ENERGY_BASE_ACTIVE_POS_A_DLONGx5:
		case JC_DBASE_ENERGY_BASE_ACTIVE_POS_B_DLONGx5:
		case JC_DBASE_ENERGY_BASE_ACTIVE_POS_C_DLONGx5:
		case JC_DBASE_ENERGY_BASE_ACTIVE_POS_T_DLONGx5:
			memcpy(dlVal, pDat, len);
			for(i = 0; i < OOP_FULL_RATES; i ++)
				MyJcMeterDbase.Energy_dat.EngExt[i][enum_type - JC_DBASE_ENERGY_BASE_ACTIVE_POS_A_DLONGx5].Eng_BASE_ACTIVE_POS = dlVal[i];
			break;
		case JC_DBASE_ENERGY_BASE_ACTIVE_NEG_A_DLONGx5:
		case JC_DBASE_ENERGY_BASE_ACTIVE_NEG_B_DLONGx5:
		case JC_DBASE_ENERGY_BASE_ACTIVE_NEG_C_DLONGx5:
		case JC_DBASE_ENERGY_BASE_ACTIVE_NEG_T_DLONGx5:
			memcpy(dlVal, pDat, len);
			for(i = 0; i < OOP_FULL_RATES; i ++)
				MyJcMeterDbase.Energy_dat.EngExt[i][enum_type - JC_DBASE_ENERGY_BASE_ACTIVE_NEG_A_DLONGx5].Eng_BASE_ACTIVE_NEG = dlVal[i];
			break;
		case JC_DBASE_ENERGY_HARM_ACTIVE_POS_A_DLONGx5:
		case JC_DBASE_ENERGY_HARM_ACTIVE_POS_B_DLONGx5:
		case JC_DBASE_ENERGY_HARM_ACTIVE_POS_C_DLONGx5:
		case JC_DBASE_ENERGY_HARM_ACTIVE_POS_T_DLONGx5:
			memcpy(dlVal, pDat, len);
			for(i = 0; i < OOP_FULL_RATES; i ++)
				MyJcMeterDbase.Energy_dat.EngExt[i][enum_type - JC_DBASE_ENERGY_HARM_ACTIVE_POS_A_DLONGx5].Eng_HARM_ACTIVE_POS = dlVal[i];
			break;
		case JC_DBASE_ENERGY_HARM_ACTIVE_NEG_A_DLONGx5:
		case JC_DBASE_ENERGY_HARM_ACTIVE_NEG_B_DLONGx5:
		case JC_DBASE_ENERGY_HARM_ACTIVE_NEG_C_DLONGx5:
		case JC_DBASE_ENERGY_HARM_ACTIVE_NEG_T_DLONGx5:
			memcpy(dlVal, pDat, len);
			for(i = 0; i < OOP_FULL_RATES; i ++)
				MyJcMeterDbase.Energy_dat.EngExt[i][enum_type - JC_DBASE_ENERGY_HARM_ACTIVE_NEG_A_DLONGx5].Eng_HARM_ACTIVE_NEG = dlVal[i];
			break;
		case JC_DBASE_EXTEND_AHORT_DWORDx4:
			memcpy(MyJcMeterDbase.Extend_dat.Ahour, pDat, len);
			break;
		default:
			result = FALSE;
			break;
		}
	}
	else if(enum_type <= JC_DBASE_DEMAND_REACTIVE_IV_T_tOneXLDBx5)
	{
		switch(enum_type)
		{
		case JC_DBASE_DEMAND_RT_XL_P_INTx1:
		case JC_DBASE_DEMAND_RT_XL_Q_INTx1:
		case JC_DBASE_DEMAND_RT_XL_S_INTx1:
			memcpy(&MyJcMeterDbase.Demand_dat.RT_Demand[enum_type - JC_DBASE_DEMAND_RT_XL_P_INTx1], pDat, len);
			break;
		case JC_DBASE_DEMAND_ACTIVE_POS_T_tOneXLDBx5:
        case JC_DBASE_DEMAND_ACTIVE_POS_A_tOneXLDBx5:
		case JC_DBASE_DEMAND_ACTIVE_POS_B_tOneXLDBx5:
		case JC_DBASE_DEMAND_ACTIVE_POS_C_tOneXLDBx5:
            memcpy(&MyJcMeterDbase.Demand_dat.MaxXL[enum_type-JC_DBASE_DEMAND_ACTIVE_POS_A_tOneXLDBx5][XL_TYPE_P_POS][0], pDat, len);
		    break;
		case JC_DBASE_DEMAND_ACTIVE_NEG_T_tOneXLDBx5:
        case JC_DBASE_DEMAND_ACTIVE_NEG_A_tOneXLDBx5:
		case JC_DBASE_DEMAND_ACTIVE_NEG_B_tOneXLDBx5:
		case JC_DBASE_DEMAND_ACTIVE_NEG_C_tOneXLDBx5:
            memcpy(&MyJcMeterDbase.Demand_dat.MaxXL[enum_type-JC_DBASE_DEMAND_ACTIVE_NEG_A_tOneXLDBx5][XL_TYPE_P_NEG][0], pDat, len);
		    break;
		case JC_DBASE_DEMAND_REACTIVE_POS_T_tOneXLDBx5:
        case JC_DBASE_DEMAND_REACTIVE_POS_A_tOneXLDBx5:
		case JC_DBASE_DEMAND_REACTIVE_POS_B_tOneXLDBx5:
		case JC_DBASE_DEMAND_REACTIVE_POS_C_tOneXLDBx5:
            memcpy(&MyJcMeterDbase.Demand_dat.MaxXL[enum_type-JC_DBASE_DEMAND_REACTIVE_POS_A_tOneXLDBx5][XL_TYPE_Q_POS][0], pDat, len);
		    break;
		case JC_DBASE_DEMAND_REACTIVE_NEG_T_tOneXLDBx5:
        case JC_DBASE_DEMAND_REACTIVE_NEG_A_tOneXLDBx5:
		case JC_DBASE_DEMAND_REACTIVE_NEG_B_tOneXLDBx5:
		case JC_DBASE_DEMAND_REACTIVE_NEG_C_tOneXLDBx5:
            memcpy(&MyJcMeterDbase.Demand_dat.MaxXL[enum_type-JC_DBASE_DEMAND_REACTIVE_NEG_A_tOneXLDBx5][XL_TYPE_Q_NEG][0], pDat, len);
		    break;
		case JC_DBASE_DEMAND_APPARENT_POS_T_tOneXLDBx5:
        case JC_DBASE_DEMAND_APPARENT_POS_A_tOneXLDBx5:
		case JC_DBASE_DEMAND_APPARENT_POS_B_tOneXLDBx5:
		case JC_DBASE_DEMAND_APPARENT_POS_C_tOneXLDBx5:
            memcpy(&MyJcMeterDbase.Demand_dat.MaxXL[enum_type-JC_DBASE_DEMAND_APPARENT_POS_A_tOneXLDBx5][XL_TYPE_S_POS][0], pDat, len);
		    break;
        case JC_DBASE_DEMAND_APPARENT_NEG_T_tOneXLDBx5:
        case JC_DBASE_DEMAND_APPARENT_NEG_A_tOneXLDBx5:
		case JC_DBASE_DEMAND_APPARENT_NEG_B_tOneXLDBx5:
		case JC_DBASE_DEMAND_APPARENT_NEG_C_tOneXLDBx5:
            memcpy(&MyJcMeterDbase.Demand_dat.MaxXL[enum_type-JC_DBASE_DEMAND_APPARENT_NEG_A_tOneXLDBx5][XL_TYPE_S_NEG][0], pDat, len);
		    break;
		case JC_DBASE_DEMAND_REACTIVE_I_T_tOneXLDBx5:
        case JC_DBASE_DEMAND_REACTIVE_I_A_tOneXLDBx5:
		case JC_DBASE_DEMAND_REACTIVE_I_B_tOneXLDBx5:
		case JC_DBASE_DEMAND_REACTIVE_I_C_tOneXLDBx5:
            memcpy(&MyJcMeterDbase.Demand_dat.MaxXL[enum_type-JC_DBASE_DEMAND_REACTIVE_I_A_tOneXLDBx5][XL_TYPE_Q_I][0], pDat, len);
		    break;
		case JC_DBASE_DEMAND_REACTIVE_II_T_tOneXLDBx5:
        case JC_DBASE_DEMAND_REACTIVE_II_A_tOneXLDBx5:
		case JC_DBASE_DEMAND_REACTIVE_II_B_tOneXLDBx5:
		case JC_DBASE_DEMAND_REACTIVE_II_C_tOneXLDBx5:
            memcpy(&MyJcMeterDbase.Demand_dat.MaxXL[enum_type-JC_DBASE_DEMAND_REACTIVE_II_A_tOneXLDBx5][XL_TYPE_Q_II][0], pDat, len);
		    break;
		case JC_DBASE_DEMAND_REACTIVE_III_T_tOneXLDBx5:
        case JC_DBASE_DEMAND_REACTIVE_III_A_tOneXLDBx5:
		case JC_DBASE_DEMAND_REACTIVE_III_B_tOneXLDBx5:
		case JC_DBASE_DEMAND_REACTIVE_III_C_tOneXLDBx5:
            memcpy(&MyJcMeterDbase.Demand_dat.MaxXL[enum_type-JC_DBASE_DEMAND_REACTIVE_III_A_tOneXLDBx5][XL_TYPE_Q_III][0], pDat, len);
		    break;
		case JC_DBASE_DEMAND_REACTIVE_IV_T_tOneXLDBx5:
        case JC_DBASE_DEMAND_REACTIVE_IV_A_tOneXLDBx5:
		case JC_DBASE_DEMAND_REACTIVE_IV_B_tOneXLDBx5:
		case JC_DBASE_DEMAND_REACTIVE_IV_C_tOneXLDBx5:
            memcpy(&MyJcMeterDbase.Demand_dat.MaxXL[enum_type-JC_DBASE_DEMAND_REACTIVE_IV_A_tOneXLDBx5][XL_TYPE_Q_IV][0], pDat, len);
		    break;
		default:
			result = FALSE;
			break;
		}
	}
	else if(enum_type <= JC_DBASE_DEMAND_FREEZE_REACTIVE_IV_T_tOneXLDBx1)
	{
		switch(enum_type)
		{
		case JC_DBASE_DEMAND_FREEZE_ACTIVE_POS_T_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_ACTIVE_POS_A_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_ACTIVE_POS_B_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_ACTIVE_POS_C_tOneXLDBx1:
			memcpy(&MyJcMeterDbase.Demand_dat.FreezeXL[enum_type - JC_DBASE_DEMAND_FREEZE_ACTIVE_POS_A_tOneXLDBx1][XL_TYPE_P_POS], pDat, len);
			break;
		case JC_DBASE_DEMAND_FREEZE_ACTIVE_NEG_T_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_ACTIVE_NEG_A_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_ACTIVE_NEG_B_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_ACTIVE_NEG_C_tOneXLDBx1:
			memcpy(&MyJcMeterDbase.Demand_dat.FreezeXL[enum_type - JC_DBASE_DEMAND_FREEZE_ACTIVE_NEG_A_tOneXLDBx1][XL_TYPE_P_NEG], pDat, len);
			break;
        case JC_DBASE_DEMAND_FREEZE_REACTIVE_POS_T_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_REACTIVE_POS_A_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_REACTIVE_POS_B_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_REACTIVE_POS_C_tOneXLDBx1:
			memcpy(&MyJcMeterDbase.Demand_dat.FreezeXL[enum_type - JC_DBASE_DEMAND_FREEZE_REACTIVE_POS_A_tOneXLDBx1][XL_TYPE_Q_POS], pDat, len);
			break;
		case JC_DBASE_DEMAND_FREEZE_REACTIVE_NEG_T_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_REACTIVE_NEG_A_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_REACTIVE_NEG_B_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_REACTIVE_NEG_C_tOneXLDBx1:
			memcpy(&MyJcMeterDbase.Demand_dat.FreezeXL[enum_type - JC_DBASE_DEMAND_FREEZE_REACTIVE_NEG_A_tOneXLDBx1][XL_TYPE_Q_NEG], pDat, len);
			break;
		case JC_DBASE_DEMAND_FREEZE_APPARENT_POS_T_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_APPARENT_POS_A_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_APPARENT_POS_B_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_APPARENT_POS_C_tOneXLDBx1:
			memcpy(&MyJcMeterDbase.Demand_dat.FreezeXL[enum_type - JC_DBASE_DEMAND_FREEZE_APPARENT_POS_A_tOneXLDBx1][XL_TYPE_S_POS], pDat, len);
			break;
		case JC_DBASE_DEMAND_FREEZE_APPARENT_NEG_T_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_APPARENT_NEG_A_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_APPARENT_NEG_B_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_APPARENT_NEG_C_tOneXLDBx1:
			memcpy(&MyJcMeterDbase.Demand_dat.FreezeXL[enum_type - JC_DBASE_DEMAND_FREEZE_APPARENT_NEG_A_tOneXLDBx1][XL_TYPE_S_NEG], pDat, len);
			break;
		case JC_DBASE_DEMAND_FREEZE_REACTIVE_I_T_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_REACTIVE_I_A_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_REACTIVE_I_B_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_REACTIVE_I_C_tOneXLDBx1:
			memcpy(&MyJcMeterDbase.Demand_dat.FreezeXL[enum_type - JC_DBASE_DEMAND_FREEZE_REACTIVE_I_A_tOneXLDBx1][XL_TYPE_Q_I], pDat, len);
			break;
		case JC_DBASE_DEMAND_FREEZE_REACTIVE_II_T_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_REACTIVE_II_A_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_REACTIVE_II_B_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_REACTIVE_II_C_tOneXLDBx1:
			memcpy(&MyJcMeterDbase.Demand_dat.FreezeXL[enum_type - JC_DBASE_DEMAND_FREEZE_REACTIVE_II_A_tOneXLDBx1][XL_TYPE_Q_II], pDat, len);
			break;
		case JC_DBASE_DEMAND_FREEZE_REACTIVE_III_T_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_REACTIVE_III_A_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_REACTIVE_III_B_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_REACTIVE_III_C_tOneXLDBx1:
			memcpy(&MyJcMeterDbase.Demand_dat.FreezeXL[enum_type - JC_DBASE_DEMAND_FREEZE_REACTIVE_III_A_tOneXLDBx1][XL_TYPE_Q_III], pDat, len);
			break;
		case JC_DBASE_DEMAND_FREEZE_REACTIVE_IV_T_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_REACTIVE_IV_A_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_REACTIVE_IV_B_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_REACTIVE_IV_C_tOneXLDBx1:
			memcpy(&MyJcMeterDbase.Demand_dat.FreezeXL[enum_type - JC_DBASE_DEMAND_FREEZE_REACTIVE_IV_A_tOneXLDBx1][XL_TYPE_Q_IV], pDat, len);
			break;

		default:
			result = FALSE;
			break;
		}
	}
	else if(enum_type <= JC_DBASE_VOL_STAT_MON_tVOLSTATINFOx1)
	{
		switch(enum_type)
		{
		case JC_DBASE_VOL_A_STAT_DAY_tVOLSTATINFOx1:
		case JC_DBASE_VOL_B_STAT_DAY_tVOLSTATINFOx1:
		case JC_DBASE_VOL_C_STAT_DAY_tVOLSTATINFOx1:
		case JC_DBASE_VOL_STAT_DAY_tVOLSTATINFOx1:
			memcpy(&MyJcMeterDbase.VolStat_dat.UStat_Mday[enum_type - JC_DBASE_VOL_A_STAT_DAY_tVOLSTATINFOx1], pDat, len);
			break;
		case JC_DBASE_VOL_A_STAT_MON_tVOLSTATINFOx1:
		case JC_DBASE_VOL_B_STAT_MON_tVOLSTATINFOx1:
		case JC_DBASE_VOL_C_STAT_MON_tVOLSTATINFOx1:
		case JC_DBASE_VOL_STAT_MON_tVOLSTATINFOx1:
			memcpy(&MyJcMeterDbase.VolStat_dat.UStat_Mon[enum_type - JC_DBASE_VOL_A_STAT_MON_tVOLSTATINFOx1], pDat, len);
			break;
		default:
			result = FALSE;
			break;
		}
	}
	else if (enum_type <= JC_DBASE_CUR_STAT_MON_MMx3)
	{
		switch(enum_type)
		{
		case JC_DBASE_CUR_STAT_DAY_MMx3:
			memcpy(&MyJcMeterDbase.CurStat_dat.Imm_Mday, pDat, len);
			break;
		case JC_DBASE_CUR_STAT_MON_MMx3:
			memcpy(&MyJcMeterDbase.CurStat_dat.Imm_Mon, pDat, len);
			break;
		default:
			result = FALSE;
			break;
		}
	}
	else if (enum_type <= JC_DBASE_RE_POW_STAT_MON_MMx4)
	{
		switch(enum_type)
		{
		case JC_DBASE_AC_POW_STAT_DAY_MMx4:
			memcpy(&MyJcMeterDbase.PowStat_dat.APmm_Mday, pDat, len);
			break;
		case JC_DBASE_AC_POW_STAT_MON_MMx4:
			memcpy(&MyJcMeterDbase.PowStat_dat.APmm_Mon, pDat, len);
			break;
		case JC_DBASE_RE_POW_STAT_DAY_MMx4:
			memcpy(&MyJcMeterDbase.PowStat_dat.RPmm_Mday, pDat, len);
			break;
		case JC_DBASE_RE_POW_STAT_MON_MMx4:
			memcpy(&MyJcMeterDbase.PowStat_dat.RPmm_Mon, pDat, len);
			break;
		default:
			result = FALSE;
			break;
		}
	}
	else if (enum_type <= JC_DBASE_PF_STAT_MON_MMx4)
	{
		switch(enum_type)
		{
		case JC_DBASE_PF_STAT_DAY_MMx4:
			memcpy(&MyJcMeterDbase.PfStat_dat.PFmm_Mday, pDat, len);
			break;
		case JC_DBASE_PF_STAT_MON_MMx4:
			memcpy(&MyJcMeterDbase.PfStat_dat.PFmm_Mon, pDat, len);
			break;
		default:
			result = FALSE;
			break;
		}
	}
	else if (enum_type <= JC_DBASE_DIFF_STAT_DAY_AVG)
	{
		switch(enum_type)
		{
		case JC_DBASE_DIFF_STAT_DAY_MAX:
			memcpy(&MyJcMeterDbase.DiffSta_dat.tMaxSta, pDat, len);
			break;
		case JC_DBASE_DIFF_STAT_DAY_MIN:
			memcpy(&MyJcMeterDbase.DiffSta_dat.tMinSta, pDat, len);
			break;
		case JC_DBASE_DIFF_STAT_DAY_AVG:
			memcpy(&MyJcMeterDbase.DiffSta_dat.tAvgSta, pDat, len);
			break;
		default:
			result = FALSE;
			break;
		}
	}
	else if (enum_type <= JC_DBASE_CUR_IMB_STAT_MON)
	{
		switch(enum_type)
		{
		case JC_DBASE_VOL_IMB_STAT_DAY:
			memcpy(&MyJcMeterDbase.Imb_dat.tVolImbDaySta, pDat, len);
			break;
		case JC_DBASE_VOL_IMB_STAT_MON:
			memcpy(&MyJcMeterDbase.Imb_dat.tVolImbMonSta, pDat, len);
			break;
		case JC_DBASE_CUR_IMB_STAT_DAY:
			memcpy(&MyJcMeterDbase.Imb_dat.tCurImbDaySta, pDat, len);
			break;
		case JC_DBASE_CUR_IMB_STAT_MON:
			memcpy(&MyJcMeterDbase.Imb_dat.tCurImbMonSta, pDat, len);
			break;
		default:
			result = FALSE;
			break;
		}
	}
	else if (enum_type <= JC_DBASE_PF_T_SEC_STAT_MON)
	{
		switch(enum_type)
		{
		case JC_DBASE_PF_A_SEC_STAT_DAY:
		case JC_DBASE_PF_B_SEC_STAT_DAY:
		case JC_DBASE_PF_C_SEC_STAT_DAY:
		case JC_DBASE_PF_T_SEC_STAT_DAY:
			memcpy(&MyJcMeterDbase.PfSec_dat.tDaySecSta[enum_type-JC_DBASE_PF_A_SEC_STAT_DAY], pDat, len);
			break;
		case JC_DBASE_PF_A_SEC_STAT_MON:
		case JC_DBASE_PF_B_SEC_STAT_MON:
		case JC_DBASE_PF_C_SEC_STAT_MON:
		case JC_DBASE_PF_T_SEC_STAT_MON:
			memcpy(&MyJcMeterDbase.PfSec_dat.tMonSecSta[enum_type-JC_DBASE_PF_A_SEC_STAT_MON], pDat, len);
			break;
		default:
			result = FALSE;
			break;
		}
	}
	else if (enum_type <= JC_DBASE_FILCKER_LONG)
	{
		switch(enum_type)
		{
		case JC_DBASE_FILCKER_SHORT:
			memcpy(MyJcMeterDbase.Flicker_dat.Short, pDat, len);
			break;
		case JC_DBASE_FILCKER_LONG:
			memcpy(MyJcMeterDbase.Flicker_dat.Long, pDat, len);
			break;
		default:
			result = FALSE;
			break;
		}
	}
	else if (enum_type <= JC_DBASE_VOL_C_FLUC_tVOLFLUCTUATx1)
	{
		switch(enum_type)
		{
		case JC_DBASE_VOL_A_FLUC_tVOLFLUCTUATx1:
			memcpy(&MyJcMeterDbase.Fluctuation_dat.tFluctuat[PH_A], pDat, len);
			break;
		case JC_DBASE_VOL_B_FLUC_tVOLFLUCTUATx1:
			memcpy(&MyJcMeterDbase.Fluctuation_dat.tFluctuat[PH_B], pDat, len);
			break;
		case JC_DBASE_VOL_C_FLUC_tVOLFLUCTUATx1:
			memcpy(&MyJcMeterDbase.Fluctuation_dat.tFluctuat[PH_C], pDat, len);
			break;
		default:
			result = FALSE;
			break;
		}
	}
	else if (enum_type <= JC_DBASE_VOL_C_FLUC_DAY_tVOLFLUCTUATMMx1)
	{
		switch(enum_type)
		{
		case JC_DBASE_VOL_A_FLUC_DAY_tVOLFLUCTUATMMx1:
			memcpy(&MyJcMeterDbase.Fluctuation_dat.tFluctuatDay[PH_A], pDat, len);
			break;
		case JC_DBASE_VOL_B_FLUC_DAY_tVOLFLUCTUATMMx1:
			memcpy(&MyJcMeterDbase.Fluctuation_dat.tFluctuatDay[PH_B], pDat, len);
			break;
		case JC_DBASE_VOL_C_FLUC_DAY_tVOLFLUCTUATMMx1:
			memcpy(&MyJcMeterDbase.Fluctuation_dat.tFluctuatDay[PH_C], pDat, len);
			break;
		default:
			result = FALSE;
			break;
		}
	}
	else if (enum_type <= JC_DBASE_VOL_C_FLUC_MON_tVOLFLUCTUATMMx1)
	{
		switch(enum_type)
		{
		case JC_DBASE_VOL_A_FLUC_MON_tVOLFLUCTUATMMx1:
			memcpy(&MyJcMeterDbase.Fluctuation_dat.tFluctuatMon[PH_A], pDat, len);
			break;
		case JC_DBASE_VOL_B_FLUC_MON_tVOLFLUCTUATMMx1:
			memcpy(&MyJcMeterDbase.Fluctuation_dat.tFluctuatMon[PH_B], pDat, len);
			break;
		case JC_DBASE_VOL_C_FLUC_MON_tVOLFLUCTUATMMx1:
			memcpy(&MyJcMeterDbase.Fluctuation_dat.tFluctuatMon[PH_C], pDat, len);
			break;
		default:
			result = FALSE;
			break;
		}
	}
	else if (enum_type == JC_DBASE_MMXU_AUX_WORDx1)
		memcpy(&MyJcMeterDbase.Mmxu_dat.Aux, pDat, len);
	os_SEM_V(JcDbaselock);
	if(!result)
		Trace("Set_Data_To_JC_Dbase [%d] error!!!",enum_type);
	return result;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : Get_Data_From_JC_Dbase
//	函数功能 : 从交采数据库中读取数据
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2021年7月19日
//	返 回 值 : BOOL
//	参数说明 : uint8 enum_type,
//				 void *pDat,
//				 uint8 *len
///////////////////////////////////////////////////////////////
BOOL Get_Data_From_JC_Dbase(uint8 enum_type, void *pDat, uint8 *len)
{
BOOL result = TRUE;
uint8 length;

	if((enum_type >= JC_DBASE_DATA_INDEX_MAX) || (pDat == NULL))
	{
		Trace("Get_Data_From_JC_Dbase para[%d][%p] is not correct!!!",enum_type,pDat);
		return FALSE;
	}
	length = _Get_Size_Of_Dbase_Dat(enum_type);
	os_SEM_P(JcDbaselock);
	if(enum_type <= JC_DBASE_MMXU_P_MIN_INTx4)
	{
		switch(enum_type)
		{
		case JC_DBASE_MMXU_FREQ_WORDx1:
			memcpy(pDat, &MyJcMeterDbase.Mmxu_dat.Freq, length);
			break;
		case JC_DBASE_MMXU_VOL_WORDx3:
			memcpy(pDat, &MyJcMeterDbase.Mmxu_dat.Vol[0], length);
			break;
		case JC_DBASE_MMXU_VOL_SEQ_WORDx3:
			memcpy(pDat, &MyJcMeterDbase.Mmxu_dat.Vol_Seq[0], length);
			break;
		case JC_DBASE_MMXU_VOL_LINE_WORDx3:
			memcpy(pDat, &MyJcMeterDbase.Mmxu_dat.Vol_Line[0], length);
			break;
		case JC_DBASE_MMXU_CUR_INTx3:
			memcpy(pDat, &MyJcMeterDbase.Mmxu_dat.Cur[0], length);
			break;
		case JC_DBASE_MMXU_CUR_SEQ_INTx3:
			memcpy(pDat, &MyJcMeterDbase.Mmxu_dat.Cur_Seq[0], length);
			break;
		case JC_DBASE_MMXU_CUR_I0_INTx1:
			memcpy(pDat, &MyJcMeterDbase.Mmxu_dat.Cur[PH_N], length);
			break;
		case JC_DBASE_MMXU_CUR_ZERO_INTx1:
			memcpy(pDat, &MyJcMeterDbase.Mmxu_dat.Cur_ZERO, length);
			break;
		case JC_DBASE_MMXU_P_INTx4:
			memcpy(pDat, &MyJcMeterDbase.Mmxu_dat.P[0], length);
			break;
		case JC_DBASE_MMXU_Q_INTx4:
			memcpy(pDat, &MyJcMeterDbase.Mmxu_dat.Q[0], length);
			break;
		case JC_DBASE_MMXU_S_INTx4:
			memcpy(pDat, &MyJcMeterDbase.Mmxu_dat.S[0], length);
			break;
		case JC_DBASE_MMXU_PF_SHORTx4:
			memcpy(pDat, &MyJcMeterDbase.Mmxu_dat.Cos[0], length);
			break;
		case JC_DBASE_MMXU_ANG_U_WORDx3:
			memcpy(pDat, &MyJcMeterDbase.Mmxu_dat.Ang_U[0], length);
			break;
		case JC_DBASE_MMXU_ANG_I_WORDx3:
			memcpy(pDat, &MyJcMeterDbase.Mmxu_dat.Ang_I[0], length);
			break;
		case JC_DBASE_MMXU_ANG_UI_WORDx3:
			memcpy(pDat, &MyJcMeterDbase.Mmxu_dat.Ang_UI[0], length);
			break;
		case JC_DBASE_MMXU_U_UNBALANCE_WORDx1:
			memcpy(pDat, &MyJcMeterDbase.Mmxu_dat.U_unbalance, length);
			break;
		case JC_DBASE_MMXU_I_UNBALANCE_WORDx1:
			memcpy(pDat, &MyJcMeterDbase.Mmxu_dat.I_unbalance, length);
			break;
		case JC_DBASE_MMXU_LOADRATIO_WORDx1:
			memcpy(pDat, &MyJcMeterDbase.Mmxu_dat.LoadRatio, length);
			break;
		case JC_DBASE_MMXU_TEMP_SHORTx1:
			memcpy(pDat, &MyJcMeterDbase.Mmxu_dat.Temperture, length);
			break;
		case JC_DBASE_MMXU_BATV_SHORTx1:
			memcpy(pDat, &MyJcMeterDbase.Mmxu_dat.Batv, length);
			break;
		case JC_DBASE_MMXU_METERWORD_WORDx7:
			memcpy(pDat, &MyJcMeterDbase.Mmxu_dat.MeterWord[0], length);
			break;
		case JC_DBASE_MMXU_LOOP_STATUS_BYTEx3:
			memcpy(pDat, &MyJcMeterDbase.Mmxu_dat.Loop_Status[0], length);
			break;
		case JC_DBASE_MMXU_U_UNBALANCE_ZERO_WORDx1:
			memcpy(pDat, &MyJcMeterDbase.Mmxu_dat.U_unbalance_zero, length);
			break;
		case JC_DBASE_MMXU_U_DIFF_SHORTx3:
			memcpy(pDat, &MyJcMeterDbase.Mmxu_dat.Diff_Vol, length);
			break;
		case JC_DBASE_MMXU_F_DIFF_WORDx1:
			memcpy(pDat, &MyJcMeterDbase.Mmxu_dat.Diff_Freq, length);
			break;
		case JC_DBASE_MMXU_P_MIN_INTx4:
			memcpy(pDat, &MyJcMeterDbase.Mmxu_dat.P_Min[0], length);
			break;
		default:
			result = FALSE;
			break;
		}
	}
	else if(enum_type <= JC_DBASE_HARM_I_ABERRATION_WORDx3)
	{
		switch(enum_type)
		{
		case JC_DBASE_HARM_UBASE_WORDx3:
			memcpy(pDat, &MyJcMeterDbase.Harm_dat.U_base[0], length);
			break;
		case JC_DBASE_HARM_IBASE_INTx3:
			memcpy(pDat, &MyJcMeterDbase.Harm_dat.I_base[0], length);
			break;
		case JC_DBASE_HARM_UBASE_ANG_WORDx3:
			memcpy(pDat, &MyJcMeterDbase.Harm_dat.Base_U_Ang[0], length);
			break;
		case JC_DBASE_HARM_IBASE_ANG_WORDx3:
			memcpy(pDat, &MyJcMeterDbase.Harm_dat.Base_I_Ang[0], length);
			break;
		case JC_DBASE_HARM_Q_BASE_INTx3:
			memcpy(pDat, &MyJcMeterDbase.Harm_dat.Q_Base[0], length);
			break;
		case JC_DBASE_HARM_IA_Harm_INTx41:
			memcpy(pDat, &MyJcMeterDbase.Harm_dat.I_Harm[PH_A][0], length);
			break;
		case JC_DBASE_HARM_IB_Harm_INTx41:
			memcpy(pDat, &MyJcMeterDbase.Harm_dat.I_Harm[PH_B][0], length);
			break;
		case JC_DBASE_HARM_IC_Harm_INTx41:
			memcpy(pDat, &MyJcMeterDbase.Harm_dat.I_Harm[PH_C][0], length);
			break;			
		case JC_DBASE_HARM_PA_Harm_INTx41:
			memcpy(pDat, &MyJcMeterDbase.Harm_dat.P_Harm[PH_A][0], length);
			break;
		case JC_DBASE_HARM_PB_Harm_INTx41:
			memcpy(pDat, &MyJcMeterDbase.Harm_dat.P_Harm[PH_B][0], length);
			break;
		case JC_DBASE_HARM_PC_Harm_INTx41:
			memcpy(pDat, &MyJcMeterDbase.Harm_dat.P_Harm[PH_C][0], length);
			break;
		case JC_DBASE_HARM_UA_Harm_WORDx41:
			memcpy(pDat, &MyJcMeterDbase.Harm_dat.U_Harm[PH_A][0], length);
			break;
		case JC_DBASE_HARM_UB_Harm_WORDx41:
			memcpy(pDat, &MyJcMeterDbase.Harm_dat.U_Harm[PH_B][0], length);
			break;
		case JC_DBASE_HARM_UC_Harm_WORDx41:
			memcpy(pDat, &MyJcMeterDbase.Harm_dat.U_Harm[PH_C][0], length);
			break;
		case JC_DBASE_HARM_UA_PERCENT_WORDx41:
			memcpy(pDat, &MyJcMeterDbase.Harm_dat.Harm_U_percent[PH_A][0], length);
			break;
		case JC_DBASE_HARM_UB_PERCENT_WORDx41:
			memcpy(pDat, &MyJcMeterDbase.Harm_dat.Harm_U_percent[PH_B][0], length);
			break;
		case JC_DBASE_HARM_UC_PERCENT_WORDx41:
			memcpy(pDat, &MyJcMeterDbase.Harm_dat.Harm_U_percent[PH_C][0], length);
			break;
		case JC_DBASE_HARM_IA_PERCENT_WORDx41:
			memcpy(pDat, &MyJcMeterDbase.Harm_dat.Harm_I_percent[PH_A][0], length);
			break;
		case JC_DBASE_HARM_IB_PERCENT_WORDx41:
			memcpy(pDat, &MyJcMeterDbase.Harm_dat.Harm_I_percent[PH_B][0], length);
			break;
		case JC_DBASE_HARM_IC_PERCENT_WORDx41:
			memcpy(pDat, &MyJcMeterDbase.Harm_dat.Harm_I_percent[PH_C][0], length);
			break;
		case JC_DBASE_HARM_U_ABERRATION_WORDx3:
			memcpy(pDat, &MyJcMeterDbase.Harm_dat.U_Aberration[0], length);
			break;
		case JC_DBASE_HARM_I_ABERRATION_WORDx3:
			memcpy(pDat, &MyJcMeterDbase.Harm_dat.I_Aberration[0], length);
			break;
		case JC_DBASE_HARM_ANGA_WORDx21:
			memcpy(pDat, &MyJcMeterDbase.Harm_dat.Harm_Ang[PH_A][0], length);
			break;
		case JC_DBASE_HARM_ANGB_WORDx21:
			memcpy(pDat, &MyJcMeterDbase.Harm_dat.Harm_Ang[PH_B][0], length);
			break;
		case JC_DBASE_HARM_ANGC_WORDx21:
			memcpy(pDat, &MyJcMeterDbase.Harm_dat.Harm_Ang[PH_C][0], length);
			break;
		default:
			result = FALSE;
			break;
		}
	}
	else if(enum_type <= JC_DBASE_ENERGY_REACTIVE_IV_T_DLONGx5)
	{
		uint64 dlVal[OOP_FULL_RATES];
		uint8 i;

		switch(enum_type)
		{
		case JC_DBASE_ENERGY_ACTIVE_POS_A_DLONGx5:
		case JC_DBASE_ENERGY_ACTIVE_POS_B_DLONGx5:
		case JC_DBASE_ENERGY_ACTIVE_POS_C_DLONGx5:
		case JC_DBASE_ENERGY_ACTIVE_POS_T_DLONGx5:
			for(i = 0; i < OOP_FULL_RATES; i ++)
				dlVal[i] = MyJcMeterDbase.Energy_dat.EngNormal[i][enum_type - JC_DBASE_ENERGY_ACTIVE_POS_A_DLONGx5].Eng_ACTIVE_POS;
			memcpy(pDat, dlVal, length);
			break;
		case JC_DBASE_ENERGY_ACTIVE_NEG_A_DLONGx5:
		case JC_DBASE_ENERGY_ACTIVE_NEG_B_DLONGx5:
		case JC_DBASE_ENERGY_ACTIVE_NEG_C_DLONGx5:
		case JC_DBASE_ENERGY_ACTIVE_NEG_T_DLONGx5:
			for(i = 0; i < OOP_FULL_RATES; i ++)
				dlVal[i] = MyJcMeterDbase.Energy_dat.EngNormal[i][enum_type - JC_DBASE_ENERGY_ACTIVE_NEG_A_DLONGx5].Eng_ACTIVE_NEG;
			memcpy(pDat, dlVal, length);
			break;
		case JC_DBASE_ENERGY_REACTIVE_I_A_DLONGx5:
		case JC_DBASE_ENERGY_REACTIVE_I_B_DLONGx5:
		case JC_DBASE_ENERGY_REACTIVE_I_C_DLONGx5:
		case JC_DBASE_ENERGY_REACTIVE_I_T_DLONGx5:
			for(i = 0; i < OOP_FULL_RATES; i ++)
				dlVal[i] = MyJcMeterDbase.Energy_dat.EngNormal[i][enum_type - JC_DBASE_ENERGY_REACTIVE_I_A_DLONGx5].Eng_REACTIVE_I;
			memcpy(pDat, dlVal, length);
			break;
		case JC_DBASE_ENERGY_REACTIVE_II_A_DLONGx5:
		case JC_DBASE_ENERGY_REACTIVE_II_B_DLONGx5:
		case JC_DBASE_ENERGY_REACTIVE_II_C_DLONGx5:
		case JC_DBASE_ENERGY_REACTIVE_II_T_DLONGx5:
			for(i = 0; i < OOP_FULL_RATES; i ++)
				dlVal[i] = MyJcMeterDbase.Energy_dat.EngNormal[i][enum_type - JC_DBASE_ENERGY_REACTIVE_II_A_DLONGx5].Eng_REACTIVE_II;
			memcpy(pDat, dlVal, length);
			break;
		case JC_DBASE_ENERGY_REACTIVE_III_A_DLONGx5:
		case JC_DBASE_ENERGY_REACTIVE_III_B_DLONGx5:
		case JC_DBASE_ENERGY_REACTIVE_III_C_DLONGx5:
		case JC_DBASE_ENERGY_REACTIVE_III_T_DLONGx5:
			for(i = 0; i < OOP_FULL_RATES; i ++)
				dlVal[i] = MyJcMeterDbase.Energy_dat.EngNormal[i][enum_type - JC_DBASE_ENERGY_REACTIVE_III_A_DLONGx5].Eng_REACTIVE_III;
			memcpy(pDat, dlVal, length);
			break;
		case JC_DBASE_ENERGY_REACTIVE_IV_A_DLONGx5:
		case JC_DBASE_ENERGY_REACTIVE_IV_B_DLONGx5:
		case JC_DBASE_ENERGY_REACTIVE_IV_C_DLONGx5:
		case JC_DBASE_ENERGY_REACTIVE_IV_T_DLONGx5:
			for(i = 0; i < OOP_FULL_RATES; i ++)
				dlVal[i] = MyJcMeterDbase.Energy_dat.EngNormal[i][enum_type - JC_DBASE_ENERGY_REACTIVE_IV_A_DLONGx5].Eng_REACTIVE_IV;
			memcpy(pDat, dlVal, length);
			break;
		default:
			result = FALSE;
			break;
		}
	}
	else if(enum_type <= JC_DBASE_ENERGY_APPARENT_NEG_T_DLONGx5)
	{
		uint64 dlVal[OOP_FULL_RATES];
		uint8 i;

		switch(enum_type)
		{
		case JC_DBASE_ENERGY_ACTIVE_COMB_A_DLONGx5:
		case JC_DBASE_ENERGY_ACTIVE_COMB_B_DLONGx5:
		case JC_DBASE_ENERGY_ACTIVE_COMB_C_DLONGx5:
		case JC_DBASE_ENERGY_ACTIVE_COMB_T_DLONGx5:
			for(i = 0; i < OOP_FULL_RATES; i ++)
				dlVal[i] = MyJcMeterDbase.Energy_dat.EngComb[i][enum_type - JC_DBASE_ENERGY_ACTIVE_COMB_A_DLONGx5].Eng_ACTIVE_COMB;
			memcpy(pDat, dlVal, length);
			break;
		case JC_DBASE_ENERGY_REACTIVE_COMB1_A_DLONGx5:
		case JC_DBASE_ENERGY_REACTIVE_COMB1_B_DLONGx5:
		case JC_DBASE_ENERGY_REACTIVE_COMB1_C_DLONGx5:
		case JC_DBASE_ENERGY_REACTIVE_COMB1_T_DLONGx5:
			for(i = 0; i < OOP_FULL_RATES; i ++)
				dlVal[i] = MyJcMeterDbase.Energy_dat.EngComb[i][enum_type - JC_DBASE_ENERGY_REACTIVE_COMB1_A_DLONGx5].Eng_REACTIVE_COMB1;
			memcpy(pDat, dlVal, length);
			break;
		case JC_DBASE_ENERGY_REACTIVE_COMB2_A_DLONGx5:
		case JC_DBASE_ENERGY_REACTIVE_COMB2_B_DLONGx5:
		case JC_DBASE_ENERGY_REACTIVE_COMB2_C_DLONGx5:
		case JC_DBASE_ENERGY_REACTIVE_COMB2_T_DLONGx5:
			for(i = 0; i < OOP_FULL_RATES; i ++)
				dlVal[i] = MyJcMeterDbase.Energy_dat.EngComb[i][enum_type - JC_DBASE_ENERGY_REACTIVE_COMB2_A_DLONGx5].Eng_REACTIVE_COMB2;
			memcpy(pDat, dlVal, length);
			break;
		case JC_DBASE_ENERGY_APPARENT_POS_A_DLONGx5:
		case JC_DBASE_ENERGY_APPARENT_POS_B_DLONGx5:
		case JC_DBASE_ENERGY_APPARENT_POS_C_DLONGx5:
		case JC_DBASE_ENERGY_APPARENT_POS_T_DLONGx5:
			for(i = 0; i < OOP_FULL_RATES; i ++)
				dlVal[i] = MyJcMeterDbase.Energy_dat.EngExt[i][enum_type - JC_DBASE_ENERGY_APPARENT_POS_A_DLONGx5].Eng_APPARENT_POS;
			memcpy(pDat, dlVal, length);
			break;
		case JC_DBASE_ENERGY_APPARENT_NEG_A_DLONGx5:
		case JC_DBASE_ENERGY_APPARENT_NEG_B_DLONGx5:
		case JC_DBASE_ENERGY_APPARENT_NEG_C_DLONGx5:
		case JC_DBASE_ENERGY_APPARENT_NEG_T_DLONGx5:
			for(i = 0; i < OOP_FULL_RATES; i ++)
				dlVal[i] = MyJcMeterDbase.Energy_dat.EngExt[i][enum_type - JC_DBASE_ENERGY_APPARENT_NEG_A_DLONGx5].Eng_APPARENT_NEG;
			memcpy(pDat, dlVal, length);
			break;
		default:
			result = FALSE;
			break;
		}
	}
	else if(enum_type <= JC_DBASE_EXTEND_AHORT_DWORDx4)
	{
		uint64 dlVal[OOP_FULL_RATES];
		uint8 i;

		switch(enum_type)
		{
		case JC_DBASE_ENERGY_BASE_ACTIVE_POS_A_DLONGx5:
		case JC_DBASE_ENERGY_BASE_ACTIVE_POS_B_DLONGx5:
		case JC_DBASE_ENERGY_BASE_ACTIVE_POS_C_DLONGx5:
		case JC_DBASE_ENERGY_BASE_ACTIVE_POS_T_DLONGx5:
			for(i = 0; i < OOP_FULL_RATES; i ++)
				dlVal[i] = MyJcMeterDbase.Energy_dat.EngExt[i][enum_type - JC_DBASE_ENERGY_BASE_ACTIVE_POS_A_DLONGx5].Eng_BASE_ACTIVE_POS;
			memcpy(pDat, dlVal, length);
			break;
		case JC_DBASE_ENERGY_BASE_ACTIVE_NEG_A_DLONGx5:
		case JC_DBASE_ENERGY_BASE_ACTIVE_NEG_B_DLONGx5:
		case JC_DBASE_ENERGY_BASE_ACTIVE_NEG_C_DLONGx5:
		case JC_DBASE_ENERGY_BASE_ACTIVE_NEG_T_DLONGx5:
			for(i = 0; i < OOP_FULL_RATES; i ++)
				dlVal[i] = MyJcMeterDbase.Energy_dat.EngExt[i][enum_type - JC_DBASE_ENERGY_BASE_ACTIVE_NEG_A_DLONGx5].Eng_BASE_ACTIVE_NEG;
			memcpy(pDat, dlVal, length);
			break;
		case JC_DBASE_ENERGY_HARM_ACTIVE_POS_A_DLONGx5:
		case JC_DBASE_ENERGY_HARM_ACTIVE_POS_B_DLONGx5:
		case JC_DBASE_ENERGY_HARM_ACTIVE_POS_C_DLONGx5:
		case JC_DBASE_ENERGY_HARM_ACTIVE_POS_T_DLONGx5:
			for(i = 0; i < OOP_FULL_RATES; i ++)
				dlVal[i] = MyJcMeterDbase.Energy_dat.EngExt[i][enum_type - JC_DBASE_ENERGY_HARM_ACTIVE_POS_A_DLONGx5].Eng_HARM_ACTIVE_POS;
			memcpy(pDat, dlVal, length);
			break;
		case JC_DBASE_ENERGY_HARM_ACTIVE_NEG_A_DLONGx5:
		case JC_DBASE_ENERGY_HARM_ACTIVE_NEG_B_DLONGx5:
		case JC_DBASE_ENERGY_HARM_ACTIVE_NEG_C_DLONGx5:
		case JC_DBASE_ENERGY_HARM_ACTIVE_NEG_T_DLONGx5:
			for(i = 0; i < OOP_FULL_RATES; i ++)
				dlVal[i] = MyJcMeterDbase.Energy_dat.EngExt[i][enum_type - JC_DBASE_ENERGY_HARM_ACTIVE_NEG_A_DLONGx5].Eng_HARM_ACTIVE_NEG;
			memcpy(pDat, dlVal, length);
			break;
		case JC_DBASE_EXTEND_AHORT_DWORDx4:
			memcpy(pDat, MyJcMeterDbase.Extend_dat.Ahour, length);
			break;
		default:
			result = FALSE;
			break;
		}
	}
	else if(enum_type <= JC_DBASE_DEMAND_REACTIVE_IV_T_tOneXLDBx5)
	{
		switch(enum_type)
		{
		case JC_DBASE_DEMAND_RT_XL_P_INTx1:
		case JC_DBASE_DEMAND_RT_XL_Q_INTx1:
		case JC_DBASE_DEMAND_RT_XL_S_INTx1:
			memcpy(pDat, &MyJcMeterDbase.Demand_dat.RT_Demand[enum_type - JC_DBASE_DEMAND_RT_XL_P_INTx1], length);
			break;
		case JC_DBASE_DEMAND_ACTIVE_POS_T_tOneXLDBx5:
        case JC_DBASE_DEMAND_ACTIVE_POS_A_tOneXLDBx5:
		case JC_DBASE_DEMAND_ACTIVE_POS_B_tOneXLDBx5:
		case JC_DBASE_DEMAND_ACTIVE_POS_C_tOneXLDBx5:
			memcpy(pDat, &MyJcMeterDbase.Demand_dat.MaxXL[enum_type-JC_DBASE_DEMAND_ACTIVE_POS_A_tOneXLDBx5][XL_TYPE_P_POS][0], length);
		    break;
		case JC_DBASE_DEMAND_ACTIVE_NEG_T_tOneXLDBx5:
        case JC_DBASE_DEMAND_ACTIVE_NEG_A_tOneXLDBx5:
		case JC_DBASE_DEMAND_ACTIVE_NEG_B_tOneXLDBx5:
		case JC_DBASE_DEMAND_ACTIVE_NEG_C_tOneXLDBx5:
			memcpy(pDat, &MyJcMeterDbase.Demand_dat.MaxXL[enum_type-JC_DBASE_DEMAND_ACTIVE_NEG_A_tOneXLDBx5][XL_TYPE_P_NEG][0], length);
		    break;
		case JC_DBASE_DEMAND_REACTIVE_POS_T_tOneXLDBx5:
        case JC_DBASE_DEMAND_REACTIVE_POS_A_tOneXLDBx5:
		case JC_DBASE_DEMAND_REACTIVE_POS_B_tOneXLDBx5:
		case JC_DBASE_DEMAND_REACTIVE_POS_C_tOneXLDBx5:
			memcpy(pDat,&MyJcMeterDbase.Demand_dat.MaxXL[enum_type-JC_DBASE_DEMAND_REACTIVE_POS_A_tOneXLDBx5][XL_TYPE_Q_POS][0], length);
		    break;
		case JC_DBASE_DEMAND_REACTIVE_NEG_T_tOneXLDBx5:
        case JC_DBASE_DEMAND_REACTIVE_NEG_A_tOneXLDBx5:
		case JC_DBASE_DEMAND_REACTIVE_NEG_B_tOneXLDBx5:
		case JC_DBASE_DEMAND_REACTIVE_NEG_C_tOneXLDBx5:
			memcpy(pDat,&MyJcMeterDbase.Demand_dat.MaxXL[enum_type-JC_DBASE_DEMAND_REACTIVE_NEG_A_tOneXLDBx5][XL_TYPE_Q_NEG][0], length);
		    break;
		case JC_DBASE_DEMAND_APPARENT_POS_T_tOneXLDBx5:
        case JC_DBASE_DEMAND_APPARENT_POS_A_tOneXLDBx5:
		case JC_DBASE_DEMAND_APPARENT_POS_B_tOneXLDBx5:
		case JC_DBASE_DEMAND_APPARENT_POS_C_tOneXLDBx5:
			memcpy(pDat,&MyJcMeterDbase.Demand_dat.MaxXL[enum_type-JC_DBASE_DEMAND_APPARENT_POS_A_tOneXLDBx5][XL_TYPE_S_POS][0], length);
		    break;
        case JC_DBASE_DEMAND_APPARENT_NEG_T_tOneXLDBx5:
        case JC_DBASE_DEMAND_APPARENT_NEG_A_tOneXLDBx5:
		case JC_DBASE_DEMAND_APPARENT_NEG_B_tOneXLDBx5:
		case JC_DBASE_DEMAND_APPARENT_NEG_C_tOneXLDBx5:
			memcpy(pDat, &MyJcMeterDbase.Demand_dat.MaxXL[enum_type-JC_DBASE_DEMAND_APPARENT_NEG_A_tOneXLDBx5][XL_TYPE_S_NEG][0], length);
		    break;
		case JC_DBASE_DEMAND_REACTIVE_I_T_tOneXLDBx5:
        case JC_DBASE_DEMAND_REACTIVE_I_A_tOneXLDBx5:
		case JC_DBASE_DEMAND_REACTIVE_I_B_tOneXLDBx5:
		case JC_DBASE_DEMAND_REACTIVE_I_C_tOneXLDBx5:
			memcpy(pDat, &MyJcMeterDbase.Demand_dat.MaxXL[enum_type-JC_DBASE_DEMAND_REACTIVE_I_A_tOneXLDBx5][XL_TYPE_Q_I][0], length);
		    break;
		case JC_DBASE_DEMAND_REACTIVE_II_T_tOneXLDBx5:
        case JC_DBASE_DEMAND_REACTIVE_II_A_tOneXLDBx5:
		case JC_DBASE_DEMAND_REACTIVE_II_B_tOneXLDBx5:
		case JC_DBASE_DEMAND_REACTIVE_II_C_tOneXLDBx5:
			memcpy(pDat, &MyJcMeterDbase.Demand_dat.MaxXL[enum_type-JC_DBASE_DEMAND_REACTIVE_II_A_tOneXLDBx5][XL_TYPE_Q_II][0], length);
		    break;
		case JC_DBASE_DEMAND_REACTIVE_III_T_tOneXLDBx5:
        case JC_DBASE_DEMAND_REACTIVE_III_A_tOneXLDBx5:
		case JC_DBASE_DEMAND_REACTIVE_III_B_tOneXLDBx5:
		case JC_DBASE_DEMAND_REACTIVE_III_C_tOneXLDBx5:
			memcpy(pDat, &MyJcMeterDbase.Demand_dat.MaxXL[enum_type-JC_DBASE_DEMAND_REACTIVE_III_A_tOneXLDBx5][XL_TYPE_Q_III][0], length);
		    break;
		case JC_DBASE_DEMAND_REACTIVE_IV_T_tOneXLDBx5:
        case JC_DBASE_DEMAND_REACTIVE_IV_A_tOneXLDBx5:
		case JC_DBASE_DEMAND_REACTIVE_IV_B_tOneXLDBx5:
		case JC_DBASE_DEMAND_REACTIVE_IV_C_tOneXLDBx5:
			memcpy(pDat, &MyJcMeterDbase.Demand_dat.MaxXL[enum_type-JC_DBASE_DEMAND_REACTIVE_IV_A_tOneXLDBx5][XL_TYPE_Q_IV][0], length);
		    break;
		default:
			result = FALSE;
			break;
		}
	}
	else if(enum_type <= JC_DBASE_DEMAND_FREEZE_REACTIVE_IV_T_tOneXLDBx1)
	{
		switch(enum_type)
		{
		case JC_DBASE_DEMAND_FREEZE_ACTIVE_POS_T_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_ACTIVE_POS_A_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_ACTIVE_POS_B_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_ACTIVE_POS_C_tOneXLDBx1:
			memcpy(pDat, &MyJcMeterDbase.Demand_dat.FreezeXL[enum_type - JC_DBASE_DEMAND_FREEZE_ACTIVE_POS_A_tOneXLDBx1][XL_TYPE_P_POS], length);
			break;
		case JC_DBASE_DEMAND_FREEZE_ACTIVE_NEG_T_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_ACTIVE_NEG_A_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_ACTIVE_NEG_B_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_ACTIVE_NEG_C_tOneXLDBx1:
			memcpy(pDat, &MyJcMeterDbase.Demand_dat.FreezeXL[enum_type - JC_DBASE_DEMAND_FREEZE_ACTIVE_NEG_A_tOneXLDBx1][XL_TYPE_P_NEG], length);
			break;
        case JC_DBASE_DEMAND_FREEZE_REACTIVE_POS_T_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_REACTIVE_POS_A_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_REACTIVE_POS_B_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_REACTIVE_POS_C_tOneXLDBx1:
			memcpy(pDat, &MyJcMeterDbase.Demand_dat.FreezeXL[enum_type - JC_DBASE_DEMAND_FREEZE_REACTIVE_POS_A_tOneXLDBx1][XL_TYPE_Q_POS], length);
			break;
		case JC_DBASE_DEMAND_FREEZE_REACTIVE_NEG_T_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_REACTIVE_NEG_A_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_REACTIVE_NEG_B_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_REACTIVE_NEG_C_tOneXLDBx1:
			memcpy(pDat,&MyJcMeterDbase.Demand_dat.FreezeXL[enum_type - JC_DBASE_DEMAND_FREEZE_REACTIVE_NEG_A_tOneXLDBx1][XL_TYPE_Q_NEG], length);
			break;
		case JC_DBASE_DEMAND_FREEZE_APPARENT_POS_T_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_APPARENT_POS_A_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_APPARENT_POS_B_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_APPARENT_POS_C_tOneXLDBx1:
			memcpy(pDat, &MyJcMeterDbase.Demand_dat.FreezeXL[enum_type - JC_DBASE_DEMAND_FREEZE_APPARENT_POS_A_tOneXLDBx1][XL_TYPE_S_POS], length);
			break;
		case JC_DBASE_DEMAND_FREEZE_APPARENT_NEG_T_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_APPARENT_NEG_A_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_APPARENT_NEG_B_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_APPARENT_NEG_C_tOneXLDBx1:
			memcpy(pDat, &MyJcMeterDbase.Demand_dat.FreezeXL[enum_type - JC_DBASE_DEMAND_FREEZE_APPARENT_NEG_A_tOneXLDBx1][XL_TYPE_S_NEG], length);
			break;
		case JC_DBASE_DEMAND_FREEZE_REACTIVE_I_T_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_REACTIVE_I_A_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_REACTIVE_I_B_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_REACTIVE_I_C_tOneXLDBx1:
			memcpy(pDat, &MyJcMeterDbase.Demand_dat.FreezeXL[enum_type - JC_DBASE_DEMAND_FREEZE_REACTIVE_I_A_tOneXLDBx1][XL_TYPE_Q_I], length);
			break;
		case JC_DBASE_DEMAND_FREEZE_REACTIVE_II_T_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_REACTIVE_II_A_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_REACTIVE_II_B_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_REACTIVE_II_C_tOneXLDBx1:
			memcpy(pDat,&MyJcMeterDbase.Demand_dat.FreezeXL[enum_type - JC_DBASE_DEMAND_FREEZE_REACTIVE_II_A_tOneXLDBx1][XL_TYPE_Q_II], length);
			break;
		case JC_DBASE_DEMAND_FREEZE_REACTIVE_III_T_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_REACTIVE_III_A_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_REACTIVE_III_B_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_REACTIVE_III_C_tOneXLDBx1:
			memcpy(pDat, &MyJcMeterDbase.Demand_dat.FreezeXL[enum_type - JC_DBASE_DEMAND_FREEZE_REACTIVE_III_A_tOneXLDBx1][XL_TYPE_Q_III], length);
			break;
		case JC_DBASE_DEMAND_FREEZE_REACTIVE_IV_T_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_REACTIVE_IV_A_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_REACTIVE_IV_B_tOneXLDBx1:
		case JC_DBASE_DEMAND_FREEZE_REACTIVE_IV_C_tOneXLDBx1:
			memcpy(pDat, &MyJcMeterDbase.Demand_dat.FreezeXL[enum_type - JC_DBASE_DEMAND_FREEZE_REACTIVE_IV_A_tOneXLDBx1][XL_TYPE_Q_IV], length);
			break;
		default:
			result = FALSE;
			break;
		}
	}
	else if(enum_type <= JC_DBASE_VOL_STAT_MON_tVOLSTATINFOx1)
	{
		switch(enum_type)
		{
		case JC_DBASE_VOL_A_STAT_DAY_tVOLSTATINFOx1:
		case JC_DBASE_VOL_B_STAT_DAY_tVOLSTATINFOx1:
		case JC_DBASE_VOL_C_STAT_DAY_tVOLSTATINFOx1:
		case JC_DBASE_VOL_STAT_DAY_tVOLSTATINFOx1:
			memcpy(pDat, &MyJcMeterDbase.VolStat_dat.UStat_Mday[enum_type - JC_DBASE_VOL_A_STAT_DAY_tVOLSTATINFOx1], length);
			break;
		case JC_DBASE_VOL_A_STAT_MON_tVOLSTATINFOx1:
		case JC_DBASE_VOL_B_STAT_MON_tVOLSTATINFOx1:
		case JC_DBASE_VOL_C_STAT_MON_tVOLSTATINFOx1:
		case JC_DBASE_VOL_STAT_MON_tVOLSTATINFOx1:
			memcpy(pDat, &MyJcMeterDbase.VolStat_dat.UStat_Mon[enum_type - JC_DBASE_VOL_A_STAT_MON_tVOLSTATINFOx1], length);
			break;
		default:
			result = FALSE;
			break;
		}
	}
	else if (enum_type <= JC_DBASE_CUR_STAT_MON_MMx3)
	{
		switch(enum_type)
		{
		case JC_DBASE_CUR_STAT_DAY_MMx3:
			memcpy(pDat, &MyJcMeterDbase.CurStat_dat.Imm_Mday, length);
			break;
		case JC_DBASE_CUR_STAT_MON_MMx3:
			memcpy(pDat, &MyJcMeterDbase.CurStat_dat.Imm_Mon, length);
			break;
		default:
			result = FALSE;
			break;
		}
	}
	else if (enum_type <= JC_DBASE_RE_POW_STAT_MON_MMx4)
	{
		switch(enum_type)
		{
		case JC_DBASE_AC_POW_STAT_DAY_MMx4:
			memcpy(pDat, &MyJcMeterDbase.PowStat_dat.APmm_Mday, length);
			break;
		case JC_DBASE_AC_POW_STAT_MON_MMx4:
			memcpy(pDat, &MyJcMeterDbase.PowStat_dat.APmm_Mon, length);
			break;
		case JC_DBASE_RE_POW_STAT_DAY_MMx4:
			memcpy(pDat, &MyJcMeterDbase.PowStat_dat.RPmm_Mday, length);
			break;
		case JC_DBASE_RE_POW_STAT_MON_MMx4:
			memcpy(pDat, &MyJcMeterDbase.PowStat_dat.RPmm_Mon, length);
			break;
		default:
			result = FALSE;
			break;
		}
	}
	else if (enum_type <= JC_DBASE_PF_STAT_MON_MMx4)
	{
		switch(enum_type)
		{
		case JC_DBASE_PF_STAT_DAY_MMx4:
			memcpy(pDat, &MyJcMeterDbase.PfStat_dat.PFmm_Mday, length);
			break;
		case JC_DBASE_PF_STAT_MON_MMx4:
			memcpy(pDat, &MyJcMeterDbase.PfStat_dat.PFmm_Mon, length);
			break;
		default:
			result = FALSE;
			break;
		}
	}
	else if (enum_type <= JC_DBASE_DIFF_STAT_DAY_AVG)
	{
		switch(enum_type)
		{
		case JC_DBASE_DIFF_STAT_DAY_MAX:
			memcpy(pDat, &MyJcMeterDbase.DiffSta_dat.tMaxSta, length);
			break;
		case JC_DBASE_DIFF_STAT_DAY_MIN:
			memcpy(pDat, &MyJcMeterDbase.DiffSta_dat.tMinSta, length);
			break;
		case JC_DBASE_DIFF_STAT_DAY_AVG:
			memcpy(pDat, &MyJcMeterDbase.DiffSta_dat.tAvgSta, length);
		    break;
		default:
			result = FALSE;
		    break;
		}
	}
	else if (enum_type <= JC_DBASE_CUR_IMB_STAT_MON)
	{
		switch(enum_type)
		{
		case JC_DBASE_VOL_IMB_STAT_DAY:
			memcpy(pDat, &MyJcMeterDbase.Imb_dat.tVolImbDaySta,length);
			break;
		case JC_DBASE_VOL_IMB_STAT_MON:
			memcpy(pDat, &MyJcMeterDbase.Imb_dat.tVolImbMonSta,length);
			break;
		case JC_DBASE_CUR_IMB_STAT_DAY:
			memcpy(pDat, &MyJcMeterDbase.Imb_dat.tCurImbDaySta, length);
			break;
		case JC_DBASE_CUR_IMB_STAT_MON:
			memcpy(pDat, &MyJcMeterDbase.Imb_dat.tCurImbMonSta, length);
			break;
		default:
			result = FALSE;
			break;
		}
	}
	else if (enum_type <= JC_DBASE_PF_T_SEC_STAT_MON)
	{
		switch(enum_type)
		{
		case JC_DBASE_PF_A_SEC_STAT_DAY:
		case JC_DBASE_PF_B_SEC_STAT_DAY:
		case JC_DBASE_PF_C_SEC_STAT_DAY:
		case JC_DBASE_PF_T_SEC_STAT_DAY:
			memcpy(pDat, &MyJcMeterDbase.PfSec_dat.tDaySecSta[enum_type-JC_DBASE_PF_A_SEC_STAT_DAY], length);
			break;
		case JC_DBASE_PF_A_SEC_STAT_MON:
		case JC_DBASE_PF_B_SEC_STAT_MON:
		case JC_DBASE_PF_C_SEC_STAT_MON:
		case JC_DBASE_PF_T_SEC_STAT_MON:
			memcpy(pDat, &MyJcMeterDbase.PfSec_dat.tMonSecSta[enum_type-JC_DBASE_PF_A_SEC_STAT_MON], length);
			break;
		default:
			result = FALSE;
			break;
		}
	}
	else if (enum_type <= JC_DBASE_FILCKER_LONG)
	{
		switch(enum_type)
		{
		case JC_DBASE_FILCKER_SHORT:
			memcpy(pDat, MyJcMeterDbase.Flicker_dat.Short, length);
			break;
		case JC_DBASE_FILCKER_LONG:
			memcpy(pDat, MyJcMeterDbase.Flicker_dat.Long, length);
			break;
		default:
			result = FALSE;
			break;
		}
	}
	else if (enum_type <= JC_DBASE_VOL_C_FLUC_tVOLFLUCTUATx1)
	{
		switch(enum_type)
		{
		case JC_DBASE_VOL_A_FLUC_tVOLFLUCTUATx1:
			memcpy(pDat,&MyJcMeterDbase.Fluctuation_dat.tFluctuat[PH_A], length);
			break;
		case JC_DBASE_VOL_B_FLUC_tVOLFLUCTUATx1:
			memcpy(pDat,&MyJcMeterDbase.Fluctuation_dat.tFluctuat[PH_B], length);
			break;
		case JC_DBASE_VOL_C_FLUC_tVOLFLUCTUATx1:
			memcpy(pDat,&MyJcMeterDbase.Fluctuation_dat.tFluctuat[PH_C], length);
			break;
		default:
			result = FALSE;
			break;
		}
	}
	else if (enum_type <= JC_DBASE_VOL_C_FLUC_DAY_tVOLFLUCTUATMMx1)
	{
		switch(enum_type)
		{
		case JC_DBASE_VOL_A_FLUC_DAY_tVOLFLUCTUATMMx1:
			memcpy(pDat, &MyJcMeterDbase.Fluctuation_dat.tFluctuatDay[PH_A], length);
			break;
		case JC_DBASE_VOL_B_FLUC_DAY_tVOLFLUCTUATMMx1:
			memcpy(pDat, &MyJcMeterDbase.Fluctuation_dat.tFluctuatDay[PH_B], length);
			break;
		case JC_DBASE_VOL_C_FLUC_DAY_tVOLFLUCTUATMMx1:
			memcpy(pDat, &MyJcMeterDbase.Fluctuation_dat.tFluctuatDay[PH_C], length);
			break;
		default:
			result = FALSE;
			break;
		}
	}
	else if (enum_type <= JC_DBASE_VOL_C_FLUC_MON_tVOLFLUCTUATMMx1)
	{
		switch(enum_type)
		{
		case JC_DBASE_VOL_A_FLUC_MON_tVOLFLUCTUATMMx1:
			memcpy(pDat, &MyJcMeterDbase.Fluctuation_dat.tFluctuatMon[PH_A], length);
			break;
		case JC_DBASE_VOL_B_FLUC_MON_tVOLFLUCTUATMMx1:
			memcpy(pDat, &MyJcMeterDbase.Fluctuation_dat.tFluctuatMon[PH_B], length);
			break;
		case JC_DBASE_VOL_C_FLUC_MON_tVOLFLUCTUATMMx1:
			memcpy(pDat, &MyJcMeterDbase.Fluctuation_dat.tFluctuatMon[PH_C], length);
			break;
		default:
			result = FALSE;
			break;
		}
	}
	else if (enum_type == JC_DBASE_MMXU_AUX_WORDx1)
		memcpy(pDat, &MyJcMeterDbase.Mmxu_dat.Aux, length);
	os_SEM_V(JcDbaselock);
	if(!result)
		Trace("Get_Data_From_JC_Dbase[%d] fail!!!",enum_type);
	if(len != NULL)
	{
		*len = length;
	}
	return result;
}

/*	获取当前无功工作象限(返回值为枚举) */
uint8 Get_Quadrant(uint8 ph)
{
BOOL P_sign;
BOOL Q_sign;
uint16 MeterWord[7];
uint8 len;

	if((!Get_Data_From_JC_Dbase(JC_DBASE_MMXU_METERWORD_WORDx7, (void *)MeterWord, &len))
		||(len != sizeof(MeterWord)))
	{
		Trace("Get_Quadrant -> Read JC Dbase Failed!");
	}
	if(ph == PH_T)
	{	/* 合相 */
		P_sign = MeterWord[1-1] & (1 << METER_RUN_STATUS1_P_SIGN) ? TRUE : FALSE;
		Q_sign = MeterWord[1-1] & (1 << METER_RUN_STATUS1_Q_SIGN) ? TRUE : FALSE;
	}
	else
	{	/* 分相 */
		P_sign = MeterWord[2-1] & (1 << (METER_RUN_STATUS2_PA_SIGN + ph)) ? TRUE : FALSE;
		Q_sign = MeterWord[2-1] & (1 << (METER_RUN_STATUS2_QA_SIGN + ph)) ? TRUE : FALSE;
	}

	if(P_sign == FALSE)
	{
		if(Q_sign == FALSE)
		{
			return QUADRANT_I;
		}
		else
		{
			return QUADRANT_IV;
		}
	}
	else
	{
		if(Q_sign == FALSE)
		{
			return QUADRANT_II;
		}
		else
		{
			return QUADRANT_III;
		}
	}
}

BOOL GetCogNateCycle(uint8 byType,uint32 dwOAD,uint16 *pData)
{
	BOOL bRc;
	uint16 wI;
	uint16 wNum;
	TMeterPara *pPara=pGetPara();

	CHECKPTR(pPara,FALSE);
	if (byType == 0x22)
	{
		wNum = min(pPara->COGNATES_MM_Day.nNum,OOP_COGNATE_OBJS);
		for (wI=0;wI<wNum;wI++)
		{
			if (pPara->COGNATES_MM_Day.objs[wI].obj.value == dwOAD)
				break;
		}

		bRc = FALSE;
		if (wI < wNum)
		{
			*pData = (uint16)TI2Secs(&pPara->COGNATES_MM_Day.objs[wI].freq);
			bRc = TRUE;
		}
	}
	else if (byType == 0x23)
	{
		wNum = min(pPara->COGNATES_MM_Mon.nNum,OOP_COGNATE_OBJS);
		for (wI=0;wI<wNum;wI++)
		{
			if (pPara->COGNATES_MM_Mon.objs[wI].obj.value == dwOAD)
				break;
		}

		bRc = FALSE;
		if (wI < wNum)
		{
			*pData = (uint16)TI2Secs(&pPara->COGNATES_MM_Mon.objs[wI].freq);
			bRc = TRUE;
		}
	}
	else
		bRc = FALSE;

	return bRc;
}

void Hook_Save_MeterDbase_Dat(void)
{
	Safe_Write_Stat_Dat_To_FS(JcMeterDbaseFile, (uint8 *)&MyJcMeterDbase, sizeof(tJCDbase_Struct));
}

void PowerUp_MeterDbase_Dat(void)
{
	if(Safe_Read_Stat_Dat_From_FS(JcMeterDbaseFile, (uint8 *)&MyJcMeterDbase, sizeof(tJCDbase_Struct)) == FALSE)
	{
		memset(&MyJcMeterDbase, 0x00, sizeof(tJCDbase_Struct));
		Trace("Read File %s Fail",JcMeterDbaseFile);
	}
}