///////////////////////////////////////////////////////////////
//	文 件 名 :MDLT645.c
//	文件功能 :645规约实现
//	作    者 : 蒋剑跃
//	创建时间 : 2021年8月2日
//	项目名称 ：Apps
//	操作系统 :
//	备    注 :
///////////////////////////////////////////////////////////////
#include "../../APP_Base/include/app_base.h"
#include "MCSG645.h"
#include "MCSG645_code.h"
#include "SdataCenter.h"
#include <stdlib.h>
typedef char M645_PrivateSpaceFits[(sizeof(TMDLT645)<=sizeof(((TMasterFramePara *)0)->App)) ? 1 : -1];
extern void  WriteOpen(uint16 wMPNo,uint32 dwNo,uint8 byNo,uint32 *pdwData,uint32 *pPara);
extern void AddReUpList(uint16 wTaskNo,uint16 wMPNo,uint32 dwDI,uint32 dwSaveTime);
extern uint16 sys_afn0d_GetDataIdSize(uint32 dataid);
extern uint8 LoadGapClassOf(uint32 dwDltid);
//#ifdef MD_MDLT645
extern void mpComResume(uint16 wMPNo);
extern void fresh_task_fail(uint16 wMPNo,uint16 wTaskNo,uint32 dwTaskTime,uint32 dwID);
static uint8 _GetCurveDataSize(uint32 dwType);
typedef struct _T645DI2FLAG {
	uint16 flag;        //flag
	uint16 block_flag;  //块flag
	uint32 id;         //数据标识
}T645DI2FLAG;

const T645DI2FLAG _DI645FlagTable[] =
{
	{MSF_DATE,         MSF_DATE,         0x04000101},
	{MSF_TIME,         MSF_TIME,         0x04000102},
	{MSF_DATE_TIME,    MSF_DATE_TIME,    0x0400010C},
	{MSF_AUTODAY1,     MSF_AUTODAY1,     0x04000B01},
	{MSF_AUTODAY2,     MSF_AUTODAY2,     0x04000B02},
	{MSF_AUTODAY3,     MSF_AUTODAY3,     0x04000B03},

	{MSF_MON_ARP,      MSF_MON_ARP,      0x0000FF01},
	{MSF_MON_AP,       MSF_MON_AP,       0x0001FF01},
	{MSF_MON_AR,       MSF_MON_AR,       0x0002FF01},
	{MSF_MON_RP,       MSF_MON_RP,       0x0003FF01},
	{MSF_MON_RR,       MSF_MON_RR,       0x0004FF01},
	{MSF_MON_R1,       MSF_MON_R1,       0x0005FF01},
	{MSF_MON_R2,       MSF_MON_R2,       0x0006FF01},
	{MSF_MON_R3,       MSF_MON_R3,       0x0007FF01},
	{MSF_MON_R4,       MSF_MON_R4,       0x0008FF01},
	{MSF_MON_SZ_PDD,   MSF_MON_SZ_PDD,   0x0009FF01},
	{MSF_MON_SZ_RDD,   MSF_MON_SZ_RDD,   0x000AFF01},
	{MSF_MON_AP_A,     MSF_MON_AP_A,     0x00150001},
	{MSF_MON_AR_A,     MSF_MON_AR_A,     0x00160001},
	{MSF_MON_RP_A,     MSF_MON_RP_A,     0x00170001},
	{MSF_MON_RR_A,     MSF_MON_RR_A,     0x00180001},
	{MSF_MON_R1_A,     MSF_MON_R1_A,     0x00190001},
	{MSF_MON_R2_A,     MSF_MON_R2_A,     0x001A0001},
	{MSF_MON_R3_A,     MSF_MON_R3_A,     0x001B0001},
	{MSF_MON_R4_A,     MSF_MON_R4_A,     0x001C0001},
	{MSF_MON_AP_B,     MSF_MON_AP_B,     0x00290001},
	{MSF_MON_AR_B,     MSF_MON_AR_B,     0x002A0001},
	{MSF_MON_RP_B,     MSF_MON_RP_B,     0x002B0001},
	{MSF_MON_RR_B,     MSF_MON_RR_B,     0x002C0001},
	{MSF_MON_R1_B,     MSF_MON_R1_B,     0x002D0001},
	{MSF_MON_R2_B,     MSF_MON_R2_B,     0x002E0001},
	{MSF_MON_R3_B,     MSF_MON_R3_B,     0x002F0001},
	{MSF_MON_R4_B,     MSF_MON_R4_B,     0x00300001},
	{MSF_MON_AP_C,     MSF_MON_AP_C,     0x003D0001},
	{MSF_MON_AR_C,     MSF_MON_AR_C,     0x003E0001},
	{MSF_MON_RP_C,     MSF_MON_RP_C,     0x003F0001},
	{MSF_MON_RR_C,     MSF_MON_RR_C,     0x00400001},
	{MSF_MON_R1_C,     MSF_MON_R1_C,     0x00410001},
	{MSF_MON_R2_C,     MSF_MON_R2_C,     0x00420001},
	{MSF_MON_R3_C,     MSF_MON_R3_C,     0x00430001},
	{MSF_MON_R4_C,     MSF_MON_R4_C,     0x00440001},

	{MSF_HP_MON_ARP,   MSF_HP_MON_ARP,   0x0068FF01},
	{MSF_HP_MON_AP,    MSF_HP_MON_AP,    0x0060FF01},
	{MSF_HP_MON_AR,    MSF_HP_MON_AR,    0x0061FF01},
	{MSF_HP_MON_RP,    MSF_HP_MON_RP,    0x0062FF01},
	{MSF_HP_MON_RR,    MSF_HP_MON_RR,    0x0063FF01},
	{MSF_HP_MON_R1,    MSF_HP_MON_R1,    0x0064FF01},
	{MSF_HP_MON_R2,    MSF_HP_MON_R2,    0x0065FF01},
	{MSF_HP_MON_R3,    MSF_HP_MON_R3,    0x0066FF01},
	{MSF_HP_MON_R4,    MSF_HP_MON_R4,    0x0067FF01},

	{MSF_HOUR_DD,	   MSF_HOUR_DD,      0x0504FF01},

    {MSF_DAY_TM,       MSF_DAY_TM,       0x05060001},
	{MSF_DAY_ARP,      MSF_DAY_ARP,      0x05061301},
	{MSF_DAY_AP,       MSF_DAY_AP,       0x05060101},
	{MSF_DAY_AR,       MSF_DAY_AR,       0x05060201},
	{MSF_DAY_RP,       MSF_DAY_RP,       0x05060301},
	{MSF_DAY_RR,       MSF_DAY_RR,       0x05060401},
	{MSF_DAY_R1,       MSF_DAY_R1,       0x05060501},
	{MSF_DAY_R2,       MSF_DAY_R2,       0x05060601},
	{MSF_DAY_R3,       MSF_DAY_R3,       0x05060701},
	{MSF_DAY_R4,       MSF_DAY_R4,       0x05060801},
	{MSF_DAY_APXL,     MSF_DAY_APXL,     0x05060901},
	{MSF_DAY_ARXL,     MSF_DAY_ARXL,     0x05060A01},
	{MSF_DAY_RPXL,     MSF_DAY_RPXL,     0x05060B01},
	{MSF_DAY_RRXL,     MSF_DAY_RRXL,     0x05060C01},

	{MSF_DAY_APXLEX,	MSF_DAY_APXLEX,  0x0181FF01},
	{MSF_DAY_ARXLEX,	MSF_DAY_ARXLEX,  0x0182FF01},

	{MSF_DAY_EC_DD,		MSF_DAY_EC_DD,	 0x03E00401},
	{MSF_DAY_EC_DD_GD,	MSF_DAY_EC_DD_GD,0x05E10401},
	{MSF_DAY_LOAD_IDF,MSF_DAY_LOAD_IDF,	 0x05E80001},
	{MSF_DAY_VOLSTA,   MSF_DAY_VOLSTA,   0x03700001},
	{MSF_DAY_VOLSTA_A, MSF_DAY_VOLSTA_A, 0x03700101},
	{MSF_DAY_VOLSTA_B, MSF_DAY_VOLSTA_B, 0x03700201},
	{MSF_DAY_VOLSTA_C, MSF_DAY_VOLSTA_C, 0x03700301},

	{MSF_HP_DAY_AP,    MSF_HP_DAY_AP,    0x05610101},
	{MSF_HP_DAY_AR,    MSF_HP_DAY_AR,    0x05610201},
	{MSF_HP_DAY_RP,    MSF_HP_DAY_RP,    0x05610301},
	{MSF_HP_DAY_RR,    MSF_HP_DAY_RR,    0x05610401},
	{MSF_HP_DAY_R1,    MSF_HP_DAY_R1,    0x05610501},
	{MSF_HP_DAY_R2,    MSF_HP_DAY_R2,    0x05610601},
	{MSF_HP_DAY_R3,    MSF_HP_DAY_R3,    0x05610701},
	{MSF_HP_DAY_R4,    MSF_HP_DAY_R4,    0x05610801},

	{MSF_ARP,          MSF_ARP,          0x0000FF00},
    {MSF_ARP0,         MSF_ARP,          0x00000000},
    {MSF_ARP1,         MSF_ARP,          0x00000100},
    {MSF_ARP2,         MSF_ARP,          0x00000200},
    {MSF_ARP3,         MSF_ARP,          0x00000300},
    {MSF_ARP4,         MSF_ARP,          0x00000400},
	{MSF_AP,           MSF_AP,           0x0001FF00},
    {MSF_AP0,          MSF_AP0,          0x00010000},
    {MSF_AP1,          MSF_AP,           0x00010100},
    {MSF_AP2,          MSF_AP,           0x00010200},
    {MSF_AP3,          MSF_AP,           0x00010300},
    {MSF_AP4,          MSF_AP,           0x00010400},
	{MSF_AR,           MSF_AR,           0x0002FF00},
    {MSF_AR0,          MSF_AR0,          0x00020000},
    {MSF_AR1,          MSF_AR,           0x00020100},
    {MSF_AR2,          MSF_AR,           0x00020200},
    {MSF_AR3,          MSF_AR,           0x00020300},
    {MSF_AR4,          MSF_AR,           0x00020400},
	{MSF_RP,           MSF_RP,           0x0003FF00},
	{MSF_RP0,          MSF_RP,           0x00030000},
	{MSF_RP1,          MSF_RP,           0x00030100},
	{MSF_RP2,          MSF_RP,           0x00030200},
	{MSF_RP3,          MSF_RP,           0x00030300},
	{MSF_RP4,          MSF_RP,           0x00030400},
	{MSF_RR,           MSF_RR,           0x0004FF00},
	{MSF_RR0,          MSF_RR,           0x00040000},
	{MSF_RR1,          MSF_RR,           0x00040100},
	{MSF_RR2,          MSF_RR,           0x00040200},
	{MSF_RR3,          MSF_RR,           0x00040300},
	{MSF_RR4,          MSF_RR,           0x00040400},
	{MSF_R1,           MSF_R1,           0x0005FF00},
	{MSF_R2,           MSF_R2,           0x0006FF00},
	{MSF_R3,           MSF_R3,           0x0007FF00},
	{MSF_R4,           MSF_R4,           0x0008FF00},
	{MSF_SZ_PDD,       MSF_SZ_PDD,       0x0009FF00},
	{MSF_SZ_RDD,       MSF_SZ_RDD,       0x000AFF00},

	{MSF_HP_AP,        MSF_HP_AP,        0x0060FF00},
	{MSF_HP_AR,        MSF_HP_AR,        0x0061FF00},
	{MSF_HP_RP,        MSF_HP_RP,        0x0062FF00},
	{MSF_HP_RR,        MSF_HP_RR,        0x0063FF00},
	{MSF_HP_R1,        MSF_HP_R1,        0x0064FF00},
	{MSF_HP_R2,        MSF_HP_R2,        0x0065FF00},
	{MSF_HP_R3,        MSF_HP_R3,        0x0066FF00},
	{MSF_HP_R4,        MSF_HP_R4,        0x0067FF00},
	{MSF_HP_ARP,       MSF_HP_ARP,       0x0068FF00},
	{MSF_HP_AP0,       MSF_HP_AP0,       0x00710000},
	{MSF_HP_AR0,       MSF_HP_AR0,       0x00720000},
	{MSF_HP_R10,       MSF_HP_R10,       0x00750000},
	{MSF_HP_R20,       MSF_HP_R20,       0x00760000},
	{MSF_HP_R30,       MSF_HP_R30,       0x00770000},
	{MSF_HP_R40,       MSF_HP_R40,       0x00780000},
	{MSF_HP_ARP0,      MSF_HP_ARP0,      0x00500000},

	{MSF_VT,           MSF_VT,           0x0201FF00},
	{MSF_VA,           MSF_VA,           0x02010100},
	{MSF_VB,           MSF_VT,           0x02010200},
	{MSF_VC,           MSF_VT,           0x02010300},

	{MSF_CT,           MSF_CT,           0x0202FF00},
	{MSF_CA,           MSF_CA,           0x02020100},
	{MSF_CB,           MSF_CT,           0x02020200},
	{MSF_CC,           MSF_CT,           0x02020300},

	{MSF_PA,           MSF_PA,           0x0203FF00},
	{MSF_PA0,          MSF_PA0,          0x02030000},
	{MSF_PAA,          MSF_PA,           0x02030100},
	{MSF_PAB,          MSF_PA,           0x02030200},
	{MSF_PAC,          MSF_PA,           0x02030300},
	{MSF_PR,           MSF_PR,           0x0204FF00},
	{MSF_PR0,          MSF_PR,           0x02040000},
	{MSF_PRA,          MSF_PR,           0x02040100},
	{MSF_PRB,          MSF_PR,           0x02040200},
	{MSF_PRC,          MSF_PR,           0x02040300},

	{MSF_SPALL,        MSF_SPALL,        0x0205FF00},
	{MSF_SP0,          MSF_SPALL,        0x02050000},

	{MSF_PE,           MSF_PE,           0x0206FF00},
	{MSF_PE0,          MSF_PE0,          0x02060000},
	{MSF_PEA,          MSF_PE,           0x02060100},
	{MSF_PEB,          MSF_PE,           0x02060200},
	{MSF_PEC,          MSF_PE,           0x02060300},
	{MSF_IN,           MSF_IN,           0x02800001},
	{MSF_FREQ,         MSF_FREQ,         0x02800002},
	{MSF_TEMP,         MSF_TEMP,         0x02800007},
	{MSF_PHASE_ANGLE,  MSF_PHASE_ANGLE,  0x0207FF00},
	{MSF_I0,           MSF_I0,           0x0220000D},
	{MSF_EBIKE_CHARG,  MSF_EBIKE_CHARG,  0x02E00002},
	{MSF_EBIKE_CHARG_GD,MSF_EBIKE_CHARG_GD,0x02E80002},

	{MSF_METSTS,       MSF_METSTS,       0x040005FF},
	{MSF_METSTS01,     MSF_METSTS,       0x04000501},
	{MSF_METSTS03,     MSF_METSTS,       0x04000503},
	{MSF_METSTS04,     MSF_METSTS,       0x04000504},
	{MSF_METSTS05,     MSF_METSTS,       0x04000505},
	{MSF_METSTS06,     MSF_METSTS,       0x04000506},
	{MSF_RESTSTS,      MSF_RESTSTS,      0x04000801},

	{MSF_APXL,         MSF_APXL,         0x0101FF00},
	{MSF_ARXL,         MSF_ARXL,         0x0102FF00},
	{MSF_RPXL,         MSF_RPXL,         0x0103FF00},
	{MSF_RRXL,         MSF_RRXL,         0x0104FF00},
	{MSF_R1XL,         MSF_R1XL,         0x0105FF00},
	{MSF_R2XL,         MSF_R2XL,         0x0106FF00},
	{MSF_R3XL,         MSF_R3XL,         0x0107FF00},
	{MSF_R4XL,         MSF_R4XL,         0x0108FF00},

	{MSF_APXL_LAST01,  MSF_APXL_LAST01,  0x0101FF01},
	{MSF_ARXL_LAST01,  MSF_ARXL_LAST01,  0x0102FF01},
	{MSF_RPXL_LAST01,  MSF_RPXL_LAST01,  0x0103FF01},
	{MSF_RRXL_LAST01,  MSF_RRXL_LAST01,  0x0104FF01},
	{MSF_R1XL_LAST01,  MSF_R1XL_LAST01,  0x0105FF01},
	{MSF_R2XL_LAST01,  MSF_R2XL_LAST01,  0x0106FF01},
	{MSF_R3XL_LAST01,  MSF_R3XL_LAST01,  0x0107FF01},
	{MSF_R4XL_LAST01,  MSF_R4XL_LAST01,  0x0108FF01},
	{MSF_SZPXL_LAST01, MSF_SZPXL_LAST01, 0x0109FF01},
	{MSF_SZRXL_LAST01, MSF_SZRXL_LAST01, 0x010AFF01},

	{MSF_A_AP,         MSF_A_AP,         0x00150000},
	{MSF_A_AR,         MSF_A_AR,         0x00160000},
	{MSF_A_RP,         MSF_A_RP,         0x00170000},
	{MSF_A_RR,         MSF_A_RR,         0x00180000},
	{MSF_B_AP,         MSF_B_AP,         0x00290000},
	{MSF_B_AR,         MSF_B_AR,         0x002A0000},
	{MSF_B_RP,         MSF_B_RP,         0x002B0000},
	{MSF_B_RR,         MSF_B_RR,         0x002C0000},
	{MSF_C_AP,         MSF_C_AP,         0x003D0000},
	{MSF_C_AR,         MSF_C_AR,         0x003E0000},
	{MSF_C_RP,         MSF_C_RP,         0x003F0000},
	{MSF_C_RR,         MSF_C_RR,         0x00400000},
	//电表负荷记录
	{MSF_LOAD_MODE,		MSF_LOAD_MODE,		0x04000901},	//负荷记录模式字
	{MSF_LOAD_GAP_1,	MSF_LOAD_GAP_1,		0x04000A02},	//第1类负荷记录间隔时间
	{MSF_LOAD_GAP_2,	MSF_LOAD_GAP_2,		0x04000A03},	//第2类负荷记录间隔时间
	{MSF_LOAD_GAP_3,	MSF_LOAD_GAP_3,		0x04000A04},	//第3类负荷记录间隔时间
	{MSF_LOAD_GAP_4,	MSF_LOAD_GAP_4,		0x04000A05},	//第4类负荷记录间隔时间
	{MSF_LOAD_GAP_5,	MSF_LOAD_GAP_5,		0x04000A06},	//第5类负荷记录间隔时间
	{MSF_LOAD_GAP_6,	MSF_LOAD_GAP_6,		0x04000A07},	//第6类负荷记录间隔时间
	{MSF_LOAD_GAP_7,	MSF_LOAD_GAP_7,		0x04000A08},	//第7类负荷记录间隔时间
	{MSF_LOAD_GAP_8,	MSF_LOAD_GAP_8,		0x04000A09},	//第8类负荷记录间隔时间
	{MSF_LOAD_GAP_10,	MSF_LOAD_GAP_10,	0x04000A11},	//组合有功费率1-4负荷记录间隔时间
	{MSF_LOAD_GAP_11,	MSF_LOAD_GAP_11,	0x04000A12},	//组合有功费率5-8负荷记录间隔时间
	{MSF_LOAD_GAP_12,	MSF_LOAD_GAP_12,	0x04000A13},	//组合有功费率9-12负荷记录间隔时间

	{MSF_LOAD_VA,      MSF_LOAD_VA,      0x06100101},
	{MSF_LOAD_CA,      MSF_LOAD_CA,      0x06100201},
    {MSF_LOAD_PA0,     MSF_LOAD_PA0,     0x06100300},
    {MSF_LOAD_PE0,     MSF_LOAD_PE0,     0x06100500},
	{MSF_LOAD_DD_AP,   MSF_LOAD_DD_AP,   0x06100601},
	{MSF_LOAD_DD_AR,   MSF_LOAD_DD_AR,   0x06100602},

    {MSF_LOAD_VT,      MSF_LOAD_VT,      0x061001FF},
	{MSF_LOAD_CT,      MSF_LOAD_CT,      0x061002FF},
	{MSF_LOAD_PA,      MSF_LOAD_PA,      0x061003FF},
	{MSF_LOAD_PR,      MSF_LOAD_PR,      0x061004FF},
	{MSF_LOAD_PE,      MSF_LOAD_PE,      0x061005FF},
	{MSF_LOAD_DD,      MSF_LOAD_DD,      0x061006FF},
	{MSF_LOAD_DD_R,    MSF_LOAD_DD_R,    0x061007FF},
	{MSF_LOAD_XL,      MSF_LOAD_XL,      0x061008FF},
	{MSF_LOAD_HARP_4,  MSF_LOAD_HARP_4,  0x06100CFF},
	{MSF_LOAD_HARP_8,  MSF_LOAD_HARP_8,  0x06100DFF},
	{MSF_LOAD_HARP_12, MSF_LOAD_HARP_12, 0x06100EFF},
	{MSF_LOAD_HARP_R,  MSF_LOAD_HARP_R,  0x061030FF},//高精度组合无功电能记录
	{MSF_LOAD_VT_EX,   MSF_LOAD_VT_EX,   0x061101FF},
	{MSF_LOAD_CT_EX,   MSF_LOAD_CT_EX,   0x061102FF},
	{MSF_LOAD_PA_EX,   MSF_LOAD_PA_EX,   0x061103FF},
	{MSF_LOAD_PR_EX,   MSF_LOAD_PR_EX,   0x061104FF},
	{MSF_LOAD_PE_EX,   MSF_LOAD_PE_EX,   0x061105FF},
	{MSF_LOAD_HDD,     MSF_LOAD_HDD,     0x061106FF},
	{MSF_LOAD_HDD_R,   MSF_LOAD_HDD_R,   0x061107FF},
	{MSF_LOAD_HXB,     MSF_LOAD_HXB,     0x061109FF},
	{MSF_LOAD_HJB,     MSF_LOAD_HJB,     0x06110AFF},
	{MSF_LOAD_HARP_4_EX,  MSF_LOAD_HARP_4_EX,  0x06110CFF},
	{MSF_LOAD_HARP_8_EX,  MSF_LOAD_HARP_8_EX,  0x06110DFF},
	{MSF_LOAD_HARP_12_EX, MSF_LOAD_HARP_12_EX, 0x06110EFF},
	{MSF_LOAD_USER,    MSF_LOAD_USER,    0x06E00001},
	{MSF_LOAD_HA_HR,   MSF_LOAD_HA_HR,   0x05600001},
	{MSF_HOUR_LOAD_IDF,MSF_HOUR_LOAD_IDF,0x06E80101},
	{MSF_CUR_LOAD_IDF, MSF_CUR_LOAD_IDF, 0x06E80001},
	//CCO负荷纪录       CCO负荷纪录
	{MSF_CCO_VT,       MSF_CCO_VT,       0x061201FF},
	{MSF_CCO_CT,       MSF_CCO_CT,       0x061202FF},
	{MSF_CCO_PA,       MSF_CCO_PA,       0x061203FF},
	{MSF_CCO_PR,       MSF_CCO_PR,       0x061204FF},
	{MSF_CCO_PE,       MSF_CCO_PE,       0x061205FF},
	{MSF_CCO_DD,       MSF_CCO_DD,       0x061206FF},
	{MSF_CCO_DD_R,     MSF_CCO_DD_R,     0x061207FF},
	{MSF_CCO_XL,       MSF_CCO_XL,       0x061208FF},
	{MSF_CCO_I0,       MSF_CCO_I0,       0x06120900},
	//事件标识（把同一事件的次数及记录放在一起）
	{MSF_PROGNUM,      MSF_PROGNUM,      0x03300000},
	{MSF_PROGTIME,     MSF_PROGTIME,     0x03300001},
	{MSF_LEFTMONEY,    MSF_LEFTMONEY,    0x00900200},
	{MSF_TIMESEG,      MSF_TIMESEG,      0x04010001},

	{MSF_SY_COUNTA,    MSF_SY_COUNTA,    0x10010001},
	{MSF_SY_TIMEA,     MSF_SY_TIMEA,     0x10010002},
	{MSF_SY_INFOA,     MSF_SY_INFOA,     0x1001FF01},
	{MSF_SY_COUNTB,    MSF_SY_COUNTB,    0x10020001},
	{MSF_SY_TIMEB,     MSF_SY_TIMEB,     0x10020002},
	{MSF_SY_INFOB,     MSF_SY_INFOB,     0x1002FF01},
	{MSF_SY_COUNTC,    MSF_SY_COUNTC,    0x10030001},
	{MSF_SY_TIMEC,     MSF_SY_TIMEC,     0x10030002},
	{MSF_SY_INFOC,     MSF_SY_INFOC,     0x1003FF01},
	{MSF_SL_COUNTA,    MSF_SL_COUNTA,    0x18010001},
	{MSF_SL_TIMEA,     MSF_SL_TIMEA,     0x18010002},
    {MSF_SL_INFOA,     MSF_SL_INFOA,     0x1801FF01},
	{MSF_SL_COUNTB,    MSF_SL_COUNTB,    0x18020001},
	{MSF_SL_TIMEB,     MSF_SL_TIMEB,     0x18020002},
	{MSF_SL_INFOB,     MSF_SL_INFOB,     0x1802FF01},
	{MSF_SL_COUNTC,    MSF_SL_COUNTC,    0x18030001},
	{MSF_SL_TIMEC,     MSF_SL_TIMEC,     0x18030002},
	{MSF_SL_INFOC,     MSF_SL_INFOC,     0x1803FF01},
	{MSF_CL_COUNTA,    MSF_CL_COUNTA,    0x1B010001},
	{MSF_CL_TIMEA,     MSF_CL_TIMEA,     0x1B010002},
	{MSF_CL_COUNTB,    MSF_CL_COUNTB,    0x1B020001},
	{MSF_CL_TIMEB,     MSF_CL_TIMEB,     0x1B020002},
	{MSF_CL_COUNTC,    MSF_CL_COUNTC,    0x1B030001},
	{MSF_CL_TIMEC,     MSF_CL_TIMEC,     0x1B030002},
	{MSF_GL_COUNTA,    MSF_GL_COUNTA,    0x19010001},
	{MSF_GL_INFOA,     MSF_GL_INFOA,     0x19010101},
	{MSF_GL_COUNTB,    MSF_GL_COUNTB,    0x19020001},
	{MSF_GL_INFOB,     MSF_GL_INFOB,     0x19020101},
	{MSF_GL_COUNTC,    MSF_GL_COUNTC,    0x19030001},
	{MSF_GL_INFOC,     MSF_GL_INFOC,     0x19030101},
	{MSF_GY_COUNTA,    MSF_GY_COUNTA,    0x12010001},
	{MSF_GY_INFOA,     MSF_GY_INFOA,     0x12010101},
	{MSF_GY_COUNTB,    MSF_GY_COUNTB,    0x12020001},
	{MSF_GY_INFOB,     MSF_GY_INFOB,     0x12020101},
	{MSF_GY_COUNTC,    MSF_GY_COUNTC,    0x12030001},
	{MSF_GY_INFOC,     MSF_GY_INFOC,     0x12030101},
	{MSF_QY_COUNTA,    MSF_QY_COUNTA,    0x11010001},
	{MSF_QY_INFOA,     MSF_QY_INFOA,     0x11010101},
	{MSF_QY_COUNTB,    MSF_QY_COUNTB,    0x11020001},
	{MSF_QY_INFOB,     MSF_QY_INFOB,     0x11020101},
	{MSF_QY_COUNTC,    MSF_QY_COUNTC,    0x11030001},
	{MSF_QY_INFOC,     MSF_QY_INFOC,     0x11030101},
	{MSF_DX_COUNTA,    MSF_DX_COUNTA,    0x13010001},
	{MSF_DX_INFOA,     MSF_DX_INFOA,     0x1301FF01},
	{MSF_DX_COUNTB,    MSF_DX_COUNTB,    0x13020001},
	{MSF_DX_INFOB,     MSF_DX_INFOB,     0x1302FF01},
	{MSF_DX_COUNTC,    MSF_DX_COUNTC,    0x13030001},
	{MSF_DX_INFOC,     MSF_DX_INFOC,     0x1303FF01},

	{MSF_CLEAR_NUM,    MSF_CLEAR_NUM,    0x03300100},
	{MSF_CLEAR_INFO,   MSF_CLEAR_INFO,   0x03300101},
	{MSF_XLCLR_NUM,    MSF_XLCLR_NUM,    0x03300200},
	{MSF_XLCLR_INFO,   MSF_XLCLR_INFO,   0x03300201},
	{MSF_PWROFF_COUNT, MSF_PWROFF_COUNT, 0x03110000},
    {MSF_PWROFF_INFO,  MSF_PWROFF_INFO , 0x0311FF01},
	{MSF_OPEN_NUM,     MSF_OPEN_NUM,     0x03300D00},
	{MSF_OPEN_LAST,    MSF_OPEN_LAST,    0x03300D01},
	{MSF_OPENBOX_NUM,  MSF_OPENBOX_NUM,  0x03300E00},
	{MSF_OPENBOX_INFO, MSF_OPENBOX_INFO, 0x03300E01},

	{MSF_CORTTM_COUNT, MSF_CORTTM_COUNT, 0x03300400},
	{MSF_CORTTM_INFO,  MSF_CORTTM_INFO,  0x03300401},
	{MSF_SYALL_COUNT,  MSF_SYALL_COUNT,  0x03050000},
	{MSF_SYALL_INFO,   MSF_SYALL_INFO,   0x03050001},
	{MSF_VOLUNBAL_NUM, MSF_VOLUNBAL_NUM, 0x16000001},
	{MSF_VOLUNBAL_INFO,MSF_VOLUNBAL_INFO,0x1600FF01},

	{MSF_ERR_PHASE_COUNT,MSF_ERR_PHASE_COUNT, 0x14000001},
	{MSF_ERR_PHASE_INFO, MSF_ERR_PHASE_INFO,  0x1400FF01},

	{MSF_CONSTANTA,    MSF_CONSTANTA,    0x04000409},
	{MSF_TM_PRO,       MSF_TM_PRO,       0x03300500},
	{MSF_FL_PRO,       MSF_FL_PRO,       0x03300F00},

	{MSF_BROAD_NUM,	   MSF_BROAD_NUM,    0x03305100},	//广播校时次数
	{MSF_BROAD_INFO,   MSF_BROAD_INFO,   0x03305101},	//上次广播校时信息
	{MSF_JLFAIL_NUM,   MSF_JLFAIL_NUM,	 0x034E0000},
	{MSF_JLFAIL_INFO,  MSF_JLFAIL_INFO,	 0x034E0001},
	//柔控
	{MSF_FIEXIBLE_RUN,   MSF_FIEXIBLE_RUN,   0x08000201},
	{MSF_FIEXIBLE_MODEL, MSF_FIEXIBLE_MODEL, 0x08000301},
	{MSF_FIEXIBLE_COOL,  MSF_FIEXIBLE_COOL,  0x08000401},
	{MSF_FIEXIBLE_HEAT,  MSF_FIEXIBLE_HEAT,  0x08000402},
	{MSF_FIEXIBLE_ZFJ,   MSF_FIEXIBLE_ZFJ,   0x08000403},
	{MSF_FIEXIBLE_ZFC,   MSF_FIEXIBLE_ZFC,   0x08000404},
	{MSF_FIEXIBLE_LNJ,   MSF_FIEXIBLE_LNJ,   0x08000405},
	{MSF_FIEXIBLE_LNC,   MSF_FIEXIBLE_LNC,   0x08000406},
	{MSF_FIEXIBLE_WATER, MSF_FIEXIBLE_WATER, 0x08000407},
	{MSF_FIEXIBLE_CGQ,   MSF_FIEXIBLE_CGQ,   0x08000505},

	{MSF_U_BREAK_NUM,   MSF_U_BREAK_NUM,	0x03B00000},//电压中断次数
	{MSF_U_BREAK_INFO,  MSF_U_BREAK_INFO,	0x03B00001},//上1次 电压中断记录

	{MSF_U_DOWN_NUMA,   MSF_U_DOWN_NUMA,	0x03B10100},//A相电压暂降次数
	{MSF_U_DOWN_INFOA,  MSF_U_DOWN_INFOA,	0x03B10101},//上1次 A相电压暂降记录
	{MSF_U_DOWN_NUMB,   MSF_U_DOWN_NUMB,	0x03B10200},//B相电压暂降次数
	{MSF_U_DOWN_INFOB,  MSF_U_DOWN_INFOB,	0x03B10201},//上1次 B相电压暂降记录
	{MSF_U_DOWN_NUMC,   MSF_U_DOWN_NUMC,	0x03B10300},//C相电压暂降次数
	{MSF_U_DOWN_INFOC,  MSF_U_DOWN_INFOC,	0x03B10301},//上1次 C相电压暂降记录
	{MSF_U_UP_NUMA,		MSF_U_UP_NUMA,		0x03B20100},//A相电压暂升次数
	{MSF_U_UP_INFOA,	MSF_U_UP_INFOA,		0x03B20101},//上1次 A相电压暂升记录
	{MSF_U_UP_NUMB,		MSF_U_UP_NUMB,		0x03B20200},//B相电压暂升次数
	{MSF_U_UP_INFOB,	MSF_U_UP_INFOB,		0x03B20201},//上1次 B相电压暂升记录
	{MSF_U_UP_NUMC,		MSF_U_UP_NUMC,		0x03B20300},//C相电压暂升次数
	{MSF_U_UP_INFOC,	MSF_U_UP_INFOC,		0x03B20301},//上1次 C相电压暂升记录

	{MSF_U_FK_NUMA,		MSF_U_FK_NUMA,		0x03BB0100},
	{MSF_U_FK_INFOA,	MSF_U_FK_INFOA,		0x03BB0101},
	{MSF_U_FK_NUMB,		MSF_U_FK_NUMB,		0x03BB0200},
	{MSF_U_FK_INFOB,	MSF_U_FK_INFOB,		0x03BB0201},
	{MSF_U_FK_NUMC,		MSF_U_FK_NUMC,		0x03BB0300},
	{MSF_U_FK_INFOC,	MSF_U_FK_INFOC,		0x03BB0301},

#ifdef	PV_CTRL
	//云南光伏
	{MSF_VT_PV,         MSF_VT_PV,           0x02E601FF},
	{MSF_CT_PV,         MSF_CT_PV,           0x02E602FF},
	{MSF_PA_PV,         MSF_PA_PV,           0x02E603FF},
	{MSF_PR_PV,         MSF_PR_PV,           0x02E604FF},
	{MSF_PE_PV,         MSF_PE_PV,           0x02E605FF},
	{MSF_YC_PV_1,       MSF_YC_PV_1,         0x02E60F01},
	{MSF_YC_PV_2,       MSF_YC_PV_2,         0x02E60F02},
	{MSF_YC_PV_3,       MSF_YC_PV_3,         0x02E60F03},
	{MSF_YC_PV_4,       MSF_YC_PV_4,         0x02E60F04},
	{MSF_YC_PV_5,       MSF_YC_PV_5,         0x02E60F05},
	{MSF_YC_PV_6,       MSF_YC_PV_6,         0x02E60F06},
	{MSF_YC_PV_7,       MSF_YC_PV_7,         0x02E60F07},
	{MSF_YC_PV_8,       MSF_YC_PV_8,         0x02E60F08},
	{MSF_YC_PV_9,       MSF_YC_PV_9,         0x02E60F09},
	{MSF_YC_PV_A,       MSF_YC_PV_A,         0x02E60F0A},
	{MSF_YC_PV_B,       MSF_YC_PV_B,         0x02E60F0B},
	{MSF_YC_PV_C,       MSF_YC_PV_C,         0x02E60F0C},
#endif
	{MSF_FIEXIBLE_CNCTRL,	MSF_FIEXIBLE_CNCTRL,	0x00E00001},
	{MSF_FIEXIBLE_CNRUN,	MSF_FIEXIBLE_CNRUN,		0x00E00002},
	{MSF_FIEXIBLE_CNSOC,	MSF_FIEXIBLE_CNSOC,		0x00E00003},
	{MSF_FIEXIBLE_CNSOH,	MSF_FIEXIBLE_CNSOH,		0x00E00004},
	{MSF_FIEXIBLE_CNPWR,	MSF_FIEXIBLE_CNPWR,		0x00E00201},
	{MSF_FIEXIBLE_CNINPWR,	MSF_FIEXIBLE_CNINPWR,   0x00E00202},
	{MSF_FIEXIBLE_CNJLP,	MSF_FIEXIBLE_CNJLP,		0x00E00205},
	{MSF_FIEXIBLE_CNJLQ,	MSF_FIEXIBLE_CNJLQ,		0x00E00206},
	{MSF_FIEXIBLE_CNJLCOS,	MSF_FIEXIBLE_CNJLCOS,	0x00E00207},
	{MSF_FIEXIBLE_CNCDDD,	MSF_FIEXIBLE_CNCDDD,	0x00E00102},
	{MSF_FIEXIBLE_CNFDDD,	MSF_FIEXIBLE_CNFDDD,	0x00E00104},
};

static const TLoadGapMap g_LoadGapMap[] = {
	{0x061001FF, 0x04000A02, 1},
	{0x061002FF, 0x04000A02, 1},
	{0x061003FF, 0x04000A03, 2},
	{0x061004FF, 0x04000A03, 2},
	{0x061005FF, 0x04000A04, 3},
	{0x061006FF, 0x04000A05, 4},
	{0x061007FF, 0x04000A06, 5},
	{0x061008FF, 0x04000A07, 6},
	{0x06100CFF, 0x04000A11, 10},
	{0x06100DFF, 0x04000A12, 11}
};

static uint16 g_loadGapMin[CSG_MAX_MP_NUM][LOAD_GAP_CLASS_MAX+1];		//负荷记录最小间隔时间，单位：分钟
static uint16 g_loadGapValid[CSG_MAX_MP_NUM];							//负荷记录间隔时间有效标志，0-无效，1-有效
static uint32 g_lastGapTryTime[CSG_MAX_MP_NUM][LOAD_GAP_CLASS_MAX+1];	//最近一次尝试抄读的时间
static uint16 g_loadGapUpdateYM[CSG_MAX_MP_NUM][LOAD_GAP_CLASS_MAX+1];	//最近一次更新负荷记录间隔时间的年月
static uint16 g_loadGapDbInvalid[CSG_MAX_MP_NUM];

BOOL protocol_645_id2flag(uint32 *pId,uint16 *pflag,uint16 *pblockflag,TRANS_DIR td)
{
	uint16 i;

	switch(td)
	{
	case TD12:
		for(i=0; i<ArraySize(_DI645FlagTable); i++)
		{
			if(*pId == _DI645FlagTable[i].id)
			{
				*pflag = _DI645FlagTable[i].flag;
				if(pblockflag)
					*pblockflag = _DI645FlagTable[i].block_flag;
				return TRUE;
			}
		}
		break;
	case TD21:
		for(i=0; i<ArraySize(_DI645FlagTable); i++)
		{
			if(*pflag == _DI645FlagTable[i].flag)
			{
				*pId = _DI645FlagTable[i].id;
				return TRUE;
			}
		}
		break;
	}
	return FALSE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : protocol_CsgId2Dlt645Id
//	函数功能 : 计量自动化规约上行标识 -> DLT645下行标识
//	处理过程 :
//	备    注 :
//	作    者 : WANG.KC
//	时    间 : 2024年8月1日
//	返 回 值 : BOOL
//	参数说明 : dataid 数据id
///////////////////////////////////////////////////////////////
uint32 protocol_CsgId2Dlt645Id(uint32 dwID,TRANS_DIR td)
{
	uint32 dltid = dwID;

	if(td == TD12)
	{//CSG->645
		//日冻结
		if((dwID>=0x05060100 && dwID<=0x0506013F) || (dwID==0x050601FF))
			dltid = 0x05060101;
		else if((dwID>=0x05060200 && dwID<=0x0506023F) || (dwID==0x050602FF))
			dltid = 0x05060201;
		else if((dwID>=0x05060300 && dwID<=0x0506033F) || (dwID==0x050603FF))
			dltid = 0x05060301;
		else if((dwID>=0x05060400 && dwID<=0x0506043F) || (dwID==0x050604FF))
			dltid = 0x05060401;
		else if((dwID>=0x05060500 && dwID<=0x0506053F) || (dwID==0x050605FF))
			dltid = 0x05060501;
		else if((dwID>=0x05060600 && dwID<=0x0506063F) || (dwID==0x050606FF))
			dltid = 0x05060601;
		else if((dwID>=0x05060700 && dwID<=0x0506073F) || (dwID==0x050607FF))
			dltid = 0x05060701;
		else if((dwID>=0x05060800 && dwID<=0x0506083F) || (dwID==0x050608FF))
			dltid = 0x05060801;
		else if((dwID>=0x05060900 && dwID<=0x0506093F) || (dwID==0x050609FF))
			dltid = 0x05060901;
		else if((dwID>=0x05060A00 && dwID<=0x05060A3F) || (dwID==0x05060AFF))
			dltid = 0x05060A01;
		else if((dwID>=0x05060B00 && dwID<=0x05060B3F) || (dwID==0x05060BFF))
			dltid = 0x05060B01;
		else if((dwID>=0x05060C00 && dwID<=0x05060C3F) || (dwID==0x05060CFF))
			dltid = 0x05060C01;
		else if((dwID>=0x01810001 && dwID<=0x01813F01) || (dwID==0x0181FF01))
			dltid = 0x0181FF01;
		else if((dwID>=0x01820001 && dwID<=0x01823F01) || (dwID==0x0182FF01))
			dltid = 0x0182FF01;
		else if((dwID>=0x05060000 && dwID<=0x0506003F) || (dwID==0x050600FF))
			dltid = 0x05061301;
		else if(dwID>=0xE1008010 && dwID<=0xE1008013)
			dltid = 0x03700001 + (dwID-0xE1008010)*0x100;
		else if(dwID>=0xE1008060 && dwID<=0xE1008063)
			dltid = 0x03700001 + (dwID-0xE1008060)*0x100;
		else if(dwID == 0xE100806C)
			dltid = 0x05060001;
		else if (dwID == 0xE1008080)
			dltid = 0x03E00401;
		else if (dwID == 0xE000036F)
			dltid = 0x05E80001;

		//云南扩展
		if((dwID>=0x05610100 && dwID<=0x0561013F) || (dwID==0x056101FF))
			dltid = 0x05610101;
		else if((dwID>=0x05610200 && dwID<=0x0561023F) || (dwID==0x056102FF))
			dltid = 0x05610201;
		else if((dwID>=0x05610300 && dwID<=0x0561033F) || (dwID==0x056103FF))
			dltid = 0x05610301;
		else if((dwID>=0x05610400 && dwID<=0x0561043F) || (dwID==0x056104FF))
			dltid = 0x05610401;
		else if((dwID>=0x05610500 && dwID<=0x0561053F) || (dwID==0x056105FF))
			dltid = 0x05610501;
		else if((dwID>=0x05610600 && dwID<=0x0561063F) || (dwID==0x056106FF))
			dltid = 0x05610601;
		else if((dwID>=0x05610700 && dwID<=0x0561073F) || (dwID==0x056107FF))
			dltid = 0x05610701;
		else if((dwID>=0x05610800 && dwID<=0x0561083F) || (dwID==0x056108FF))
			dltid = 0x05610801;

		//月冻结（先采集电表结算日数据，后续是否采集月冻结数据再讨论（电表21规范后增加）
		if((dwID & 0xFFFF00FF) == 0x00000001)
			dltid = 0x0000FF01;
		else if((dwID & 0xFFFF00FF) == 0x00010001)
			dltid = 0x0001FF01;
		else if((dwID & 0xFFFF00FF) == 0x00020001)
			dltid = 0x0002FF01;
		else if((dwID & 0xFFFF00FF) == 0x00030001)
			dltid = 0x0003FF01;
		else if((dwID & 0xFFFF00FF) == 0x00040001)
			dltid = 0x0004FF01;
		else if((dwID & 0xFFFF00FF) == 0x00050001)
			dltid = 0x0005FF01;
		else if((dwID & 0xFFFF00FF) == 0x00060001)
			dltid = 0x0006FF01;
		else if((dwID & 0xFFFF00FF) == 0x00070001)
			dltid = 0x0007FF01;
		else if((dwID & 0xFFFF00FF) == 0x00080001)
			dltid = 0x0008FF01;
		else if((dwID & 0xFFFF00FF) == 0x00090001)
			dltid = 0x0009FF01;
		else if((dwID & 0xFFFF00FF) == 0x000A0001)
			dltid = 0x000AFF01;

		if((dwID & 0xFFFF00FF) == 0x01010001)
			dltid = 0x0101FF01;
		else if((dwID & 0xFFFF00FF) == 0x01020001)
			dltid = 0x0102FF01;
		else if((dwID & 0xFFFF00FF) == 0x01030001)
			dltid = 0x0103FF01;
		else if((dwID & 0xFFFF00FF) == 0x01040001)
			dltid = 0x0104FF01;
		else if((dwID & 0xFFFF00FF) == 0x01050001)
			dltid = 0x0105FF01;
		else if((dwID & 0xFFFF00FF) == 0x01060001)
			dltid = 0x0106FF01;
		else if((dwID & 0xFFFF00FF) == 0x01070001)
			dltid = 0x0107FF01;
		else if((dwID & 0xFFFF00FF) == 0x01080001)
			dltid = 0x0108FF01;
		else if((dwID & 0xFFFF00FF) == 0x01090001)
			dltid = 0x0109FF01;
		else if((dwID & 0xFFFF00FF) == 0x010A0001)
			dltid = 0x010AFF01;

		//云南扩展
        if((dwID & 0xFFFF00FF) == 0x00680001)
			dltid = 0x0068FF01;
		else if((dwID & 0xFFFF00FF) == 0x00600001)
			dltid = 0x0060FF01;
		else if((dwID & 0xFFFF00FF) == 0x00610001)
			dltid = 0x0061FF01;
		else if((dwID & 0xFFFF00FF) == 0x00620001)
			dltid = 0x0062FF01;
		else if((dwID & 0xFFFF00FF) == 0x00630001)
			dltid = 0x0063FF01;
		else if((dwID & 0xFFFF00FF) == 0x00640001)
			dltid = 0x0064FF01;
		else if((dwID & 0xFFFF00FF) == 0x00650001)
			dltid = 0x0065FF01;
		else if((dwID & 0xFFFF00FF) == 0x00660001)
			dltid = 0x0066FF01;
		else if((dwID & 0xFFFF00FF) == 0x00670001)
			dltid = 0x0067FF01;

		//负荷曲线
		if((dwID>0x06100101) && (dwID<=0x06100103))
			dltid = 0x061001FF;
		else if((dwID>0x06100201) && (dwID<=0x06100203))
			dltid = 0x061002FF;
		else if((dwID>0x06100300) && (dwID<=0x06100303))
			dltid = 0x061003FF;
		else if((dwID>=0x06100400) && (dwID<=0x06100403))
			dltid = 0x061004FF;
		else if((dwID>0x06100500) && (dwID<=0x06100503))
			dltid = 0x061005FF;
		else if((dwID>=0x06100603) && (dwID<=0x06100604))
			dltid = 0x061006FF;
		else if((dwID>=0x06100701) && (dwID<=0x06100704))
			dltid = 0x061007FF;
		else if((dwID>=0x06100801) && (dwID<=0x06100802))
			dltid = 0x061008FF;
		else if((dwID>=0x06100C01) && (dwID<=0x06100C04))
			dltid = 0x06100CFF;
		else if((dwID>=0x06100D01) && (dwID<=0x06100D04))
			dltid = 0x06100DFF;
		else if((dwID>=0x06100E01) && (dwID<=0x06100E04))
			dltid = 0x06100EFF;
		else if((dwID>=0x06103001) && (dwID<=0x06103002))
			dltid = 0x061030FF;
		else if((dwID>0x06110101) && (dwID<=0x06110103))
			dltid = 0x061101FF;
		else if((dwID>0x06110201) && (dwID<=0x06110203))
			dltid = 0x061102FF;
		else if((dwID>0x06110300) && (dwID<=0x06110303))
			dltid = 0x061103FF;
		else if((dwID>=0x06110400) && (dwID<=0x06110403))
			dltid = 0x061104FF;
		else if((dwID>0x06110500) && (dwID<=0x06110503))
			dltid = 0x061105FF;
		else if((dwID>=0x06110601) && (dwID<=0x06110602))
			dltid = 0x061106FF;
		else if((dwID>=0x06110701) && (dwID<=0x06110704))
			dltid = 0x061107FF;
		else if((dwID>=0x06110901) && (dwID<=0x06110902))
			dltid = 0x061109FF;
		else if((dwID>=0x06110A01) && (dwID<=0x06110A02))
			dltid = 0x06110AFF;
		else if((dwID>=0x06110C01) && (dwID<=0x06110C04))
			dltid = 0x06110CFF;
		else if((dwID>=0x06110D01) && (dwID<=0x06110D04))
			dltid = 0x06110DFF;
		else if((dwID>=0x06110E01) && (dwID<=0x06110E04))
			dltid = 0x06110EFF;
		else if((dwID==0x06E80102) || (dwID==0x06E80101)||(dwID == 0xE0000367))
			dltid = 0x06E80101;//负荷辨识曲线都按照0x06E80101处理
		else if ((dwID == 0x06E80002) || (dwID == 0x06E80001))
			dltid = 0x06E80001;//负荷辨识曲线都按照0x06E80001处理

		//实时数据
        if((dwID & 0xFFFF00FF) == 0x00050000)
			dltid = 0x0005FF00;
		else if((dwID & 0xFFFF00FF) == 0x00060000)
			dltid = 0x0006FF00;
		else if((dwID & 0xFFFF00FF) == 0x00070000)
			dltid = 0x0007FF00;
		else if((dwID & 0xFFFF00FF) == 0x00080000)
			dltid = 0x0008FF00;
		else if((dwID & 0xFFFF00FF) == 0x00090000)
			dltid = 0x0009FF00;
		else if((dwID & 0xFFFF00FF) == 0x000A0000)
			dltid = 0x000AFF00;

        if((dwID & 0xFFFF00FF) == 0x00600000)
			dltid = 0x0060FF00;
		else if((dwID & 0xFFFF00FF) == 0x00610000)
			dltid = 0x0061FF00;
		else if((dwID & 0xFFFF00FF) == 0x00620000)
			dltid = 0x0062FF00;
		else if((dwID & 0xFFFF00FF) == 0x00630000)
			dltid = 0x0063FF00;
		else if((dwID & 0xFFFF00FF) == 0x00640000)
			dltid = 0x0064FF00;
		else if((dwID & 0xFFFF00FF) == 0x00650000)
			dltid = 0x0065FF00;
		else if((dwID & 0xFFFF00FF) == 0x00660000)
			dltid = 0x0066FF00;
		else if((dwID & 0xFFFF00FF) == 0x00670000)
			dltid = 0x0067FF00;
		else if((dwID & 0xFFFF00FF) == 0x00680000)
			dltid = 0x0068FF00;

		if((dwID & 0xFFFF00FF) == 0x01010000)
			dltid = 0x0101FF00;
		else if((dwID & 0xFFFF00FF) == 0x01020000)
			dltid = 0x0102FF00;
		else if((dwID & 0xFFFF00FF) == 0x01030000)
			dltid = 0x0103FF00;
		else if((dwID & 0xFFFF00FF) == 0x01040000)
			dltid = 0x0104FF00;
		else if((dwID & 0xFFFF00FF) == 0x01050000)
			dltid = 0x0105FF00;
		else if((dwID & 0xFFFF00FF) == 0x01060000)
			dltid = 0x0106FF00;
		else if((dwID & 0xFFFF00FF) == 0x01070000)
			dltid = 0x0107FF00;
		else if((dwID & 0xFFFF00FF) == 0x01080000)
			dltid = 0x0108FF00;

		else if(dwID == 0xE1009D00)
			dltid = 0x0400010C;
		//相位角
		else if((dwID>=0x02070100) && (dwID<=0x02070600))
			dltid = 0x0207FF00;
		else if((dwID&0xFFFF00FF) == 0x05040001)
		{
			if((dwID>=0x05040101) && (dwID <= 0x05040201))
			{
				dwID = 0x0504FF01;
			}
		}
#ifdef	PV_CTRL
		//云南光伏
        if((dwID&0xFFFFFF00) == 0x02E60100)
			dltid = 0x02E601FF;
		else if((dwID&0xFFFFFF00) == 0x02E60200)
			dltid = 0x02E602FF;
		else if((dwID&0xFFFFFF00) == 0x02E60300)
			dltid = 0x02E603FF;
		else if((dwID&0xFFFFFF00) == 0x02E60400)
			dltid = 0x02E604FF;
		else if((dwID&0xFFFFFF00) == 0x02E60500)
			dltid = 0x02E605FF;
#endif
	}
	else
	{//645->CSG
		//日冻结
		if((dwID>=0x05060101) && (dwID<=0x050601FE))
			dltid = 0x050601FF;
		else if((dwID>=0x05060201) && (dwID<=0x050602FE))
			dltid = 0x050602FF;
		else if((dwID>=0x05060301) && (dwID<=0x050603FE))
			dltid = 0x050603FF;
		else if((dwID>=0x05060401) && (dwID<=0x050604FE))
			dltid = 0x050604FF;
		else if((dwID>=0x05060501) && (dwID<=0x050605FE))
			dltid = 0x050605FF;
		else if((dwID>=0x05060601) && (dwID<=0x050606FE))
			dltid = 0x050606FF;
		else if((dwID>=0x05060701) && (dwID<=0x050607FE))
			dltid = 0x050607FF;
		else if((dwID>=0x05060801) && (dwID<=0x050608FE))
			dltid = 0x050608FF;
		else if((dwID>=0x05060901) && (dwID<=0x050609FE))
			dltid = 0x050609FF;
		else if((dwID>=0x05060A01) && (dwID<=0x05060AFE))
			dltid = 0x05060AFF;

		else if((dwID>=0x0181FF01) && (dwID<=0x0181FF3F))
			dltid = 0x0181FF01;
		else if((dwID>=0x0182FF01) && (dwID<=0x0182FF3F))
			dltid = 0x0182FF01;

		else if ((dwID>=0x03E00401) && (dwID<=0x03E004FE))
			dltid = 0xE1008080;
		else if ((dwID >= 0x05E80001) && (dwID <= 0x05E8001E))
			dltid = 0x05E80001;
		else if ((dwID >= 0x05E10401) && (dwID <= 0x05E104FE))
			dltid = 0x05E10401;
		//云南
        if((dwID>=0x05610101) && (dwID<=0x0561013E))
			dltid = 0x056101FF;
		else if((dwID>=0x05610201) && (dwID<=0x0561023E))
			dltid = 0x056102FF;
		else if((dwID>=0x05610301) && (dwID<=0x0561033E))
			dltid = 0x056103FF;
		else if((dwID>=0x05610401) && (dwID<=0x0561043E))
			dltid = 0x056104FF;
		else if((dwID>=0x05610501) && (dwID<=0x0561053E))
			dltid = 0x056105FF;
		else if((dwID>=0x05610601) && (dwID<=0x0561063E))
			dltid = 0x056106FF;
		else if((dwID>=0x05610701) && (dwID<=0x0561073E))
			dltid = 0x056107FF;
		else if((dwID>=0x05610801) && (dwID<=0x0561083E))
			dltid = 0x056108FF;

		//月冻结
        if((dwID>=0x0000FF01) && (dwID<=0x0000FF18))
			dltid = 0x0000FF01;
		else if((dwID>=0x0001FF01) && (dwID<=0x0001FF18))
			dltid = 0x0001FF01;
		else if((dwID>=0x0002FF01) && (dwID<=0x0002FF18))
			dltid = 0x0002FF01;
		else if((dwID>=0x0003FF01) && (dwID<=0x0003FF18))
			dltid = 0x0003FF01;
		else if((dwID>=0x0004FF01) && (dwID<=0x0004FF18))
			dltid = 0x0004FF01;
		else if((dwID>=0x0005FF01) && (dwID<=0x0005FF18))
			dltid = 0x0005FF01;
		else if((dwID>=0x0006FF01) && (dwID<=0x0006FF18))
			dltid = 0x0006FF01;
		else if((dwID>=0x0007FF01) && (dwID<=0x0007FF18))
			dltid = 0x0007FF01;
		else if((dwID>=0x0008FF01) && (dwID<=0x0008FF18))
			dltid = 0x0008FF01;
		else if((dwID>=0x0009FF01) && (dwID<=0x0009FF18))
			dltid = 0x0009FF01;
		else if((dwID>=0x000AFF01) && (dwID<=0x000AFF18))
			dltid = 0x000AFF01;

		if((dwID>=0x0101FF01) && (dwID<=0x0101FF18))
			dltid = 0x0101FF01;
		else if((dwID>=0x0102FF01) && (dwID<=0x0102FF18))
			dltid = 0x0102FF01;
		else if((dwID>=0x0103FF01) && (dwID<=0x0103FF18))
			dltid = 0x0103FF01;
		else if((dwID>=0x0104FF01) && (dwID<=0x0104FF18))
			dltid = 0x0104FF01;
		else if((dwID>=0x0105FF01) && (dwID<=0x0105FF18))
			dltid = 0x0105FF01;
		else if((dwID>=0x0106FF01) && (dwID<=0x0106FF18))
			dltid = 0x0106FF01;
		else if((dwID>=0x0107FF01) && (dwID<=0x0107FF18))
			dltid = 0x0107FF01;
		else if((dwID>=0x0108FF01) && (dwID<=0x0108FF18))
			dltid = 0x0108FF01;
		else if((dwID>=0x0109FF01) && (dwID<=0x0109FF18))
			dltid = 0x0109FF01;
		else if((dwID>=0x010AFF01) && (dwID<=0x010AFF18))
			dltid = 0x010AFF01;

		//云南
		if((dwID>=0x0068FF01) && (dwID<=0x0068FF0C))
			dltid = 0x0068FF01;
		else if((dwID>=0x0060FF01) && (dwID<=0x0060FF0C))
			dltid = 0x0060FF01;
		else if((dwID>=0x0061FF01) && (dwID<=0x0061FF0C))
			dltid = 0x0061FF01;
		else if((dwID>=0x0062FF01) && (dwID<=0x0062FF0C))
			dltid = 0x0062FF01;
		else if((dwID>=0x0063FF01) && (dwID<=0x0063FF0C))
			dltid = 0x0063FF01;
		else if((dwID>=0x0064FF01) && (dwID<=0x0064FF0C))
			dltid = 0x0064FF01;
		else if((dwID>=0x0065FF01) && (dwID<=0x0065FF0C))
			dltid = 0x0065FF01;
		else if((dwID>=0x0066FF01) && (dwID<=0x0066FF0C))
			dltid = 0x0066FF01;
		else if((dwID>=0x0067FF01) && (dwID<=0x0067FF0C))
			dltid = 0x0067FF01;
		else if(dwID == 0x0400010C)
			dltid = 0xE1009D00;

	}
//	Trace("id %08x %08x",dwID,dltid);
    return dltid;
}
void M645_ResetLoadGap(uint16 wMPNo)
{
    if(wMPNo >= CSG_MAX_MP_NUM)
        return;
    g_loadGapValid[wMPNo]     = 0;
    g_loadGapDbInvalid[wMPNo] = 0xFFFF;
    memset(g_lastGapTryTime[wMPNo], 0, sizeof(g_lastGapTryTime[wMPNo]));
    memset(g_loadGapUpdateYM[wMPNo], 0, sizeof(g_loadGapUpdateYM[wMPNo]));
    memset(g_loadGapMin[wMPNo], 0, sizeof(g_loadGapMin[wMPNo]));
}
void M645_ResetAllLoadGap(void)
{
    uint16 i;
    for(i=0; i<CSG_MAX_MP_NUM; i++)
        M645_ResetLoadGap(i);
}
uint8 LoadGapClassOf(uint32 dwDltid)
{
	uint16 i;
	/* 只处理 0610 负荷记录 */
	if(HIWORD(dwDltid) != 0x0610)
		return 0;

	for(i=0; i<ArraySize(g_LoadGapMap); i++)
	{
		if(LHBYTE(g_LoadGapMap[i].dwCurveDI) == LHBYTE(dwDltid))
			return g_LoadGapMap[i].byGapClass;
	}
	return 0;
}

static uint8 LoadGapClassOfDI(uint32 dwGapDI)
{
	uint16 i;

	for(i=0; i<ArraySize(g_LoadGapMap); i++)
	{
		if(g_LoadGapMap[i].dwGapDI == dwGapDI)
			return g_LoadGapMap[i].byGapClass;
	}
	return 0;
}

static uint16 LoadGapFlagOf(uint8 byclass)
{
	switch(byclass)
	{
	case 1:  return MSF_LOAD_GAP_1;
	case 2:  return MSF_LOAD_GAP_2;
	case 3:  return MSF_LOAD_GAP_3;
	case 4:  return MSF_LOAD_GAP_4;
	case 5:  return MSF_LOAD_GAP_5;
	case 6:  return MSF_LOAD_GAP_6;
	case 7:  return MSF_LOAD_GAP_7;
	case 8:  return MSF_LOAD_GAP_8;
	case 10: return MSF_LOAD_GAP_10;
	case 11: return MSF_LOAD_GAP_11;
	case 12: return MSF_LOAD_GAP_12;
	}
	return 0xFFFF;
}
static uint16 LoadGapMonthOf(uint32 dwSec)
{
	TTime t;
	Sec2Time(dwSec,&t);
	return (uint16)(t.wYear*12 + t.Mon);
}

static BOOL _ReadLatestGapData(uint16 wMPNo, uint32 dwGapDI, uint16 *pwGapMin, uint32 *pdwFrozenTime)
{
	DBC_READRECORDBEGIN_T dbRd;
	DBC_READRECORDBEGIN_RESP_T *pResp;
	DBC_RECORD_RESP_T *pItem;
	uint8 Buf[1024];
	uint16 len = sizeof(Buf);
	uint8 iRc;

	if((wMPNo >= CSG_MAX_MP_NUM) || (dwGapDI == 0) || !pwGapMin || !pdwFrozenTime)
		return FALSE;

	memset(Buf,0,sizeof(Buf));
	SET_DBC_ReadRecord_T(&dbRd,wMPNo,0x0D,2,0,GetSec(),1,dwGapDI);
	iRc = dataCenter_ReadRecordBegin(&dbRd,Buf,&len);
	if((iRc != DBC_ERR_SUCCESS) && (iRc != DBC_ERR_BREAK))
		return FALSE;

	pResp = (DBC_READRECORDBEGIN_RESP_T *)Buf;
	if((pResp->recordcount == 0) || (pResp->arrynum == 0))
	{
		dataCenter_ReadRecordEnd(pResp->dbhandle,NULL,0);
		return FALSE;
	}

	pItem = &pResp->dataitem;
	if((pItem->datalen < 2) || (pItem->databuf[0] != dt_long_unsigned))
	{
		dataCenter_ReadRecordEnd(pResp->dbhandle,NULL,0);
		return FALSE;
	}

	*pwGapMin = 0;
	gdw698Buf_long_unsigned(&pItem->databuf[1], pwGapMin, TD21);
	*pdwFrozenTime = pItem->frozentime;
	dataCenter_ReadRecordEnd(pResp->dbhandle,NULL,0);
	return TRUE;
}

BOOL M645_LoadLoadGapFromDb(uint16 wMPNo, uint8 byClass)
{
	uint16 wGapMin = 0;
	uint32 dwFrozenTime = 0;
	uint32 dwGapDI = 0;
	uint16 i;

	if((wMPNo >= CSG_MAX_MP_NUM) || (byClass == 0) || (byClass > LOAD_GAP_CLASS_MAX))
		return FALSE;
	if(g_loadGapDbInvalid[wMPNo] & (1<<byClass))
		return FALSE;
	if(g_loadGapValid[wMPNo] & (1<<byClass))
		return TRUE;

	for(i=0; i<ArraySize(g_LoadGapMap); i++)
	{
		if(g_LoadGapMap[i].byGapClass == byClass)
		{
			dwGapDI = g_LoadGapMap[i].dwGapDI;
			break;
		}
	}
	if(dwGapDI == 0)
		return FALSE;

	if(!_ReadLatestGapData(wMPNo,dwGapDI,&wGapMin,&dwFrozenTime))
		return FALSE;
	if(wGapMin == 0)
		return FALSE;

	g_loadGapMin[wMPNo][byClass] = wGapMin;
	g_loadGapValid[wMPNo] |= (1<<byClass);
	g_loadGapUpdateYM[wMPNo][byClass] = LoadGapMonthOf(dwFrozenTime);
	Trace("GAPDB mp=%d class=%d min=%u",wMPNo,byClass,wGapMin);
	return TRUE;
}
/*static */void mdlt645_init_flag(uint8 num,uint32 *pDI,uint8 *pOutFlag,uint8 initType)
{//根据传入数据项设置采集标识(initType:0-增加 1-删除)
	uint16 i,flag,block_flag;
	uint32 dltid;

	CHECKPTR0(pOutFlag);
	for(i=0; i<num; i++)
	{
		dltid = protocol_CsgId2Dlt645Id(pDI[i],TD12);
		if(protocol_645_id2flag(&dltid,&flag,&block_flag,TD12))
		{
#if (TRUE)
			if(initType == 0)
				SetFlagEx((uint32)block_flag,pOutFlag);
			else
				ClearFlagEx((uint32)block_flag,pOutFlag);
#else
			if(initType == 0)
				SetFlagEx((uint32)flag,pOutFlag);
			else
				ClearFlagEx((uint32)flag,pOutFlag);
#endif
			if((flag > MSF_DAY_FLAG_START) && (flag < MSF_DAY_FLAG_END))
			{
				if(initType == 0)
					SetFlagEx(MSF_DAY_TM,pOutFlag);
			}
			if(flag == MSF_LOAD_DD_AP)
			{
				if(initType == 0)
					SetFlagEx(MSF_LOAD_DD_AR,pOutFlag);
			}
			if((flag > MSF_LOAD_START) && (flag < MSF_LOAD_END))
			{
				uint8 class;
				class = LoadGapClassOf(dltid);
				if(class)
				{
					SetFlagEx(LoadGapFlagOf(class), pOutFlag);
				}
			}
		}
		else
		{
			if(dltid == 0x02ED0B04)
			{//网关表上报事件状态统计，没有对应的645标识
				SetFlagEx(MSF_MU_EVENT_STA,pOutFlag);
			}
		}
	}
	//增加采集项时正反向成对；删除成功项时不重新置位
	if(initType != 0)
		return;

	//确保数据06100601与06100602成对存在
	if(GetFlagEx(MSF_LOAD_DD_AP,pOutFlag))
		SetFlagEx(MSF_LOAD_DD_AR,pOutFlag);
	else if(GetFlagEx(MSF_LOAD_DD_AR,pOutFlag))
		SetFlagEx(MSF_LOAD_DD_AP,pOutFlag);
}

static BOOL mdlt645_GetGyCfg(TGyCfg *pCfg)
{
	pCfg->wTxdIdleTime	= 200;	//接收帧与发送帧间隔
	pCfg->wCommIdleTime	= 500;	//字符最大间隔
	pCfg->dwRxDelayMax	= 5000; //最长等待时间
	pCfg->dwAPPSize		= sizeof(TMDLT645);
	return TRUE;
}
#if 0
static void _InversionBuf(uint32 BufLen, uint8 *pBuf)
{//对缓冲中数据倒位
uint32 i, j;
uint8 b;

	j = BufLen / 2;
	for(i=0; i<j; i++)
	{
		b = pBuf[i];
		pBuf[i] = pBuf[BufLen-i-1];
		pBuf[BufLen-i-1] = b;
	}
}

static uint8 _invertBit(uint8 data)
{
	int i =0;
	char byTmp = 0, byVal= 0;
	for(i=0;i<8;i++)
	{
		byTmp = (data&(1<<i))?1:0;
		byVal |= (byTmp <<(7-i) );
	}
	return byVal;
}
#endif // 0



static uint8 Tx_645CtrlFrame(uint16 wMPNo,uint8 byCtrl,uint8 *pBuf)
{//南网规约控制帧
	TMDlt645Fm *pTxFm=(TMDlt645Fm *)pBuf;
	uint8 *pData=&pTxFm->byDataLen;
	uint16 wI=0;
	uint32 dwPass,dwOpcode,dwTime;
	uint8 byValidMin;
	TTime Time;

	pTxFm->byS68	= 0x68;
	csg_mp_info(wMPNo,pTxFm->Addr,NULL,NULL);
	pTxFm->byE68	= 0x68;
	pTxFm->byCtrl	= 0x1C;
	pTxFm->byDataLen= 16;
	pData++;
	//mp_CSGGetCtrlPara(wMPNo,&dwPass,&dwOpcode,&byValidMin);
	dwPass = gVars.csg_ctrl_pwd;
	dwOpcode = gVars.csg_ctrl_code;
	byValidMin = gVars.csg_ctrl_validmin;
	pData[wI++]		= LLBYTE(dwPass)+0x33;
	pData[wI++]		= LHBYTE(dwPass)+0x33;
	pData[wI++]		= HLBYTE(dwPass)+0x33;
	pData[wI++]		= HHBYTE(dwPass)+0x33;
	pData[wI++]		= LLBYTE(dwOpcode)+0x33;
	pData[wI++]		= LHBYTE(dwOpcode)+0x33;
	pData[wI++]		= HLBYTE(dwOpcode)+0x33;
	pData[wI++]		= HHBYTE(dwOpcode)+0x33;
	dwTime	= GetSec()+byValidMin*60;
	if(byCtrl == 0)
		byCtrl	= 0x1A;
	else if(byCtrl == 1)
		byCtrl	= 0x1B;
	else if(byCtrl == 9)
		byCtrl	= 0x1C;
	else if(byCtrl == 2)
		byCtrl	= 0x3A;
	else if(byCtrl == 3)
		byCtrl	= 0x3B;
	else return 0;
	pData[wI++]		= byCtrl	+ 0x33;
	pData[wI++]		= 0x33;
	Sec2Time(dwTime,&Time);
	pData[wI++]		= Bin2Bcd(Time.Sec)	+ 0x33;
	pData[wI++]		= Bin2Bcd(Time.Min)	+ 0x33;
	pData[wI++]		= Bin2Bcd(Time.Hour)+ 0x33;
	pData[wI++]		= Bin2Bcd(Time.Day)	+ 0x33;
	pData[wI++]		= Bin2Bcd(Time.Mon)	+ 0x33;
	pData[wI++]		= Bin2Bcd((uint8)(Time.wYear%100)) + 0x33;
	pData[wI++] 	= CheckSum(&pTxFm->byS68,26);
	pData[wI++]		= 0x16;
	return (uint8)(sizeof(TMDlt645Fm)+wI);
}

static BOOL CSG645CtrlDaemon(TSA *pSa,uint8 *pBuf,uint16 *pwFrameLen)
{
	uint16 wMPNo=0;
	uint32 dwStatus;

	if(gVars.csg_ctrl_valid)
	{
		if(!csg_MPAddr2No(pSa->addr,&wMPNo))
			return FALSE;
		if(wMPNo != gVars.csg_ctrl_mpno)
			return FALSE;
		if(gVars.csg_ctrl_step == 0)
		{
			*pwFrameLen = (uint16)Tx_645CtrlFrame(wMPNo,gVars.csg_ctrl_type,pBuf);
			if(gVars.csg_ctrl_type==0 || gVars.csg_ctrl_type==9)
			{
				TCsgAlm Alm;
				memset(&Alm,0,sizeof(Alm));
				Alm.Head.byStatus	= 1;
				Alm.Head.dwTime		= GetSec();
				Alm.Head.wMPNo		= wMPNo;
				Alm.Head.byType		= 12;
				Alm.Head.byAlmNo	= 0x3C;
				Alm.Ard.Ard12.wStatus	= 0;
				csgWriteAlm(wMPNo,&Alm);
			}
			gVars.csg_ctrl_step = 1;
		}
		else if(gVars.csg_ctrl_step == 1)
		{
             *pwFrameLen = (uint16)Tx_M645_07_Read(FALSE,0x040005FF,NULL,0,pSa->addr,pBuf);
			 gVars.csg_ctrl_step = 2;
		}
		else if(gVars.csg_ctrl_step == 2)
		{
            mpReadMeterData(wMPNo,12,&dwStatus);
			if(((gVars.csg_ctrl_type & 0x0F)&&(dwStatus & BIT4))
				||(((gVars.csg_ctrl_type & 0x0F) == 0)&&((dwStatus & BIT4) == 0)))
			{
				TCsgAlm Alm;
				memset(&Alm,0,sizeof(Alm));
				Alm.Head.byStatus	= 1;
				Alm.Head.dwTime		= GetSec();
				Alm.Head.wMPNo		= wMPNo;
				Alm.Head.byType		= 12;
				Alm.Head.byAlmNo	= 0x3C;
				Alm.Ard.Ard12.wStatus	= (uint16)dwStatus;
				csgWriteAlm(wMPNo,&Alm);
			}
			//else
			{
				mpCSGWriteCtrlEvent(wMPNo,(uint8)(gVars.csg_ctrl_type&0x0F));
			}
			gVars.csg_ctrl_valid = 0;
		}
		return TRUE;
	}
    return FALSE;
}

BOOL TxProgCall(TMasterFramePara *pPara,TSA *pSa,uint8 *pBuf,uint16 *pwFrameLen)
{
	TMDLT645 *p=(TMDLT645 *)pPara->App;
	uint32 dwDataType;
	uint16 wMPNo=0;

	csg_MPAddr2No(pSa->addr,&wMPNo);
	if(p->LastProgInfo.byLastIndex == p->LastProgInfo.byIndex)
	{
		p->LastProgInfo.byJuge += 1;
	}
	if((p->LastProgInfo.byIndex == 0)
		||(wMPNo != p->LastProgInfo.wMPNo))
	{//当前非测量点或并未抄读数据
		p->LastProgInfo.byJuge = 0x00;
		p->LastProgInfo.byLastIndex = 0x00;
		return FALSE;
	}
	dwDataType = p->LastProgInfo.DISets[p->LastProgInfo.byIndex -1];
	p->LastProgInfo.byLastIndex = p->LastProgInfo.byIndex;
	if(p->LastProgInfo.byJuge > 5)
	{//已经当前数据标志发送5次没回复
		p->LastProgInfo.byJuge = 0x00;
		p->LastProgInfo.byLastIndex = 0x00;
		p->LastProgInfo.byIndex--;
	}
	*pwFrameLen = (uint16)Tx_M645_07_Read(FALSE,dwDataType,NULL,0,pSa->addr,pBuf);
	return TRUE;
}


static BOOL mdlt645_TxMonitor(HPARA pPara,TSA *pSa,uint8 *pBuf,uint16 *pwFrameLen,uint32 *fNext)
{
	TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
	TMDLT645 *pApp=(TMDLT645 *)pFramePara->App;
	uint16 iflag;
	uint32 dataid;
	TTime ttime,ttime2;
	uint32 dwTime = 0;
	uint32 reqSaveTime = 0;
	uint16 mpno = 0;
	uint8 offset = 0;
	uint8 databuf[50];
	uint8 datalen = 0;

	//---------------------------
	uint16 pno = GetPortNo();
	if(pno == 8)
		pno = 0x1F;
	else
		pno --;
	//---------------------------
	pFramePara->dwDataReqTime = GetSec();
	if(CSG645CtrlDaemon(pSa,pBuf,pwFrameLen))
		return TRUE;
	if (TxProgCall(pFramePara,pSa,pBuf,pwFrameLen))
	{
		return TRUE;
	}
	if(pno != 0x1F)
	{//对于非载波端口，无需采集0612曲线，直接清除标识
		for(iflag=MSF_CCO_START+1; iflag < MSF_CCO_END; iflag++)
		{
			if(CheckClearFlagEx(iflag,pFramePara->cj_Flags))
			{
				if(!csg_MPAddr2No(pSa->addr,&mpno))
					continue;
				if(protocol_645_id2flag(&dataid,&iflag,NULL,TD21))
				{
					fresh_task_fail(mpno,pFramePara->wTaskNo,pFramePara->dwTaskTime,dataid);
				}
			}
		}
	}
	pApp->last_cj_dataid = 0x88888888; //赋无效值
	for(iflag=0; iflag<MSF_NO_MAX; iflag++)
	{
		if((iflag > MSF_CCO_START) && (iflag < MSF_CCO_END))
			continue;
		if(CheckClearFlagEx(iflag,pFramePara->cj_Flags))
		{
			if(protocol_645_id2flag(&dataid,&iflag,NULL,TD21))
			{
				if(pFramePara->wTaskType == TT_EVENT_CJ)
				{
					if(_IsEventID(0,dataid))
						_SetEventIncInfo(pFramePara,0,0);
					else
						dataid = _EventProcess(pFramePara,iflag,dataid);
				}
				//1.1、日冻结时间
				if(iflag == MSF_DAY_TM)
					pApp->isReceveDayTime = 0;
				else if((iflag > MSF_DAY_FLAG_START) && (iflag < MSF_DAY_FLAG_END))
				{
					if(pApp->isReceveDayTime == 0)
						continue;
				}
                //1.2、日冻结
				if((HIWORD(dataid)==0x0506) ||(HIWORD(dataid)==0x0561) || (dataid == 0x0181FF01) || (dataid == 0x0182FF01) 
					|| (dataid == 0x03E00401) || (dataid == 0x05E80001) || (dataid == 0x05E10401))
				{
					GetTime(&ttime);
					dwTime = Time2Min(&ttime);
					if(dwTime > pFramePara->dwDataSaveTime)
					{
						offset = (dwTime - pFramePara->dwDataSaveTime)/1440;
						dataid += offset;
					}
				}
				//1.3、月冻结
				if(((iflag>=MSF_MON_ARP)&&(iflag<=MSF_MON_R4_C)) || ((iflag>=MSF_HP_MON_ARP)&&(iflag<=MSF_HP_MON_R4)) 
					|| (((iflag>=MSF_APXL_LAST01)&&(iflag<=MSF_SZRXL_LAST01))))
				{
					GetTime(&ttime);
					dwTime = Time2Min(&ttime);
					Min2Time(pFramePara->dwDataSaveTime,&ttime2);
					if(dwTime > pFramePara->dwDataSaveTime)
					{
						offset = (uint8)(ttime.wYear-ttime2.wYear)*12;
						offset = (offset + ttime.Mon - ttime2.Mon);
						dataid += offset;
					}
				}
				//1.4、曲线
				if((iflag > MSF_LOAD_START) && (iflag < MSF_LOAD_END))
				{
					uint8 GapClass = LoadGapClassOf(dataid);
					if(!csg_MPAddr2No(pSa->addr,&mpno))
						continue;
					reqSaveTime = pFramePara->dwDataSaveTime;
					if(GapClass && !(g_loadGapValid[mpno] & (1<<GapClass)))
					{//间隔未读到：先查数据中心，查不到不允许抄0610
						if(!M645_LoadLoadGapFromDb(mpno, GapClass))
						{
							ClearFlagEx(iflag, pFramePara->cj_Flags);
							continue;
						}
					}
					if (GapClass && (iflag <= MSF_LOAD_XL))
					{
						uint16 meterGapMin = g_loadGapMin[mpno][GapClass];
						uint16 taskGapMin  = (uint16)(pFramePara->dwMpCjInterval/60);
						uint32 upInterv    = (uint32)taskGapMin * pFramePara->byMpPointNum;
						uint16 wN;
						if(pFramePara->byMpPointNum <= 1)
						{// 补采/单点任务：保持原有点数，不重算间隔
							wN = pFramePara->byMpPointNum;
						}
						else if(meterGapMin < taskGapMin)
						{/* 表计冻结间隔更小：按任务间隔拆为单点帧。 */
							if((pApp->curveSplitMode != 1)
								|| (pApp->curveSplitTaskTime != pFramePara->dwTaskTime)
								|| (pApp->curveSplitDataId != dataid)
								|| (pApp->curveSplitMpNo != mpno))
							{
								pApp->curveSplitMode = 1;
								pApp->curveSplitIndex = 0;
								pApp->curveSplitValid = 0;
                                pApp->curveSplitEnergyValid = TRUE;
								pApp->curveSplitTotal = pFramePara->byMpPointNum;
								pApp->curveSplitFlag = iflag;
								pApp->curveSplitMpNo = mpno;
								pApp->curveSplitTaskTime = pFramePara->dwTaskTime;
								pApp->curveSplitDataId = dataid;
								pApp->curveSplitBaseTime = pFramePara->dwDataSaveTime;
							}
							wN = 1;
							reqSaveTime = pApp->curveSplitBaseTime + (uint32)pApp->curveSplitIndex * taskGapMin;
							pFramePara->dwDataSaveTime = reqSaveTime;
						}
						else if(meterGapMin == taskGapMin)
						{// 表计间隔等于任务要求：保持多点采集
							wN = pFramePara->byMpPointNum;
						}
						else
						{// 表计间隔大于任务要求：按表计冻结间隔计算
							if(meterGapMin && upInterv)
							{
								wN = upInterv / meterGapMin;
								/* 上报时间窗口不足一个冻结间隔时，仍请求一条记录。 */
								if(wN == 0)
									wN = 1;
							}
							else
							{
								wN = pFramePara->byMpPointNum;
							}
						}
						pApp->curveRequestNum = (uint8)wN;
						databuf[datalen++] = (uint8)wN;
					}
					else
					{
						pApp->curveRequestNum = 1;
						databuf[datalen++] = 0x01;//采集周期冻结个数
					}
					Min2Time(reqSaveTime,&ttime);
					databuf[datalen++] = Bin2Bcd(ttime.Min);
					databuf[datalen++] = Bin2Bcd(ttime.Hour);
					databuf[datalen++] = Bin2Bcd(ttime.Day);
					databuf[datalen++] = Bin2Bcd(ttime.Mon);
					databuf[datalen++] = Bin2Bcd((uint8)(ttime.wYear-2000));
				}
				if((iflag >= MSF_LOAD_GAP_1) && (iflag <= MSF_LOAD_GAP_12))
				{
					uint8 GapClass = LoadGapClassOfDI(dataid);
					if(!csg_MPAddr2No(pSa->addr,&mpno))
						continue;
					if(GapClass && (g_loadGapValid[mpno] & (1<<GapClass))
						&& (LoadGapMonthOf(GetSec()) == g_loadGapUpdateYM[mpno][GapClass]))
					{//保证每个月更新一次
						ClearFlagEx(iflag, pFramePara->cj_Flags);
						continue;
					}
					if(GapClass && ((uint32)(GetSec() - g_lastGapTryTime[mpno][GapClass]) < LOAD_GAP_RETRY_SEC))
					{//每4小时重试一次
						continue;
					}
					if(GapClass)
					{
						g_lastGapTryTime[mpno][GapClass] = GetSec();
					}
				}
				pApp->last_cj_dataid = dataid;
				*pwFrameLen = (uint16)Tx_M645_07_Read(FALSE,(uint32)dataid,databuf,datalen,pSa->addr,pBuf);
				return TRUE;
			}
		}
	}
	datalen = 0;
	memset(databuf,0,sizeof(databuf));
	for(iflag=MSF_CCO_START+1; iflag < MSF_CCO_END; iflag++)
	{//CCO负荷记录，单独处理组帧
		if(CheckClearFlagEx(iflag,pFramePara->cj_Flags))
		{
			if(datalen == 0)
			{
				uint8 ccoPointNum = 1;
				uint8 remain = 0;
				uint16 ccoGapMin = (uint16)(pFramePara->dwMpCjInterval/60);
				csg_MPAddr2No(pSa->addr,&mpno);
                /* 新请求或分段所属任务、表计变化时，只重置一次接收结果。 */
                if(pApp->curveSplitMode != 2 ||
                    (pFramePara->byMpPointNum > 1 && ccoGapMin &&
                     (pApp->curveSplitTaskTime != pFramePara->dwTaskTime ||
                      pApp->curveSplitMpNo != mpno)))
                {
                    pApp->ccoRequestNum = 0;
                    memset(pApp->ccoValidPrefix,0,sizeof(pApp->ccoValidPrefix));
                }
				reqSaveTime = pFramePara->dwDataSaveTime;
				if((pFramePara->byMpPointNum > 1) && ccoGapMin)
				{
					if((pApp->curveSplitMode != 2)
						|| (pApp->curveSplitTaskTime != pFramePara->dwTaskTime)
						|| (pApp->curveSplitMpNo != mpno))
					{
						pApp->curveSplitMode = 2;
						pApp->curveSplitIndex = 0;
						pApp->curveSplitMpNo = mpno;
						pApp->curveSplitTaskTime = pFramePara->dwTaskTime;
						pApp->curveSplitDataId = 0x0612FFFF;
						pApp->curveSplitBaseTime = pFramePara->dwDataSaveTime;
					}
					remain = (uint8)(pFramePara->byMpPointNum
						- pApp->curveSplitIndex * CCO_CURVE_POINTS_PER_FRAME);
					ccoPointNum = (remain >= CCO_CURVE_POINTS_PER_FRAME)
						? CCO_CURVE_POINTS_PER_FRAME : remain;
					reqSaveTime = pApp->curveSplitBaseTime
						+ (uint32)pApp->curveSplitIndex
						* CCO_CURVE_POINTS_PER_FRAME * ccoGapMin;
					pFramePara->dwDataSaveTime = reqSaveTime;
				}
				Min2Time(reqSaveTime,&ttime);
				databuf[0] = 0x02;
				databuf[1] = 0x02;
                databuf[2] = (csg_mp_IsMulti(mpno) == TRUE) ? 1 : 0;
				databuf[3] = Bin2Bcd(ttime.Min);
				databuf[4] = Bin2Bcd(ttime.Hour);
				databuf[5] = Bin2Bcd(ttime.Day);
				databuf[6] = Bin2Bcd(ttime.Mon);
				databuf[7] = Bin2Bcd((uint8)(ttime.wYear-2000));
				databuf[8] = ccoPointNum;
				databuf[9] = (uint8)(ccoGapMin ? ccoGapMin : 15);
                databuf[10] = 0; //数据项数量
				datalen = 11;
			}
			if(protocol_645_id2flag(&dataid,&iflag,NULL,TD21))
			{
				if((pApp->curveSplitMode != 2) || (pApp->curveSplitIndex == 0))
				{
					if(pApp->ccoRequestNum < ArraySize(pApp->ccoRequestIds))
						pApp->ccoRequestIds[pApp->ccoRequestNum++] = dataid;
				}
				databuf[10]++;
				databuf[datalen++] = LLBYTE(dataid);
				databuf[datalen++] = LHBYTE(dataid);
				databuf[datalen++] = HLBYTE(dataid);
				databuf[datalen++] = HHBYTE(dataid);
			}
		}
	}
	if(datalen > 11)
	{
		pApp->last_cj_dataid = 0x061201FF;
		memcpy(pBuf,databuf,datalen);
		*pwFrameLen = datalen;
		pFramePara->patternword = 0xC2;
		return TRUE;
	}
	return FALSE;
}

#if((MUSER == MAR_YUN_NAN) && (APP_SEL == APP_FK))
static void Write_MeterEventERD3_yunnan(uint16 mpno,uint8 id)
{
	uint32 attr[7];
	uint32 nowtime;
	
	nowtime = GetSec();
	memset(attr,0,sizeof(attr));
	attr[0] = nowtime;
	attr[1] = 0;
	mpCSGWriteERD3(id,mpno,attr);
}
#endif

static void _Rx_Date(TMasterFramePara *pPara,uint16 wMPNo,uint8 *pBuf,uint8 byLen)
{
	TMDLT645 *p=(TMDLT645*)pPara->App;

	if(byLen==4)
	{
		p->meterTime.wYear = 2000+Bcd2Bin(pBuf[3]);
		p->meterTime.Mon   = Bcd2Bin(pBuf[2]);
		p->meterTime.Day   = Bcd2Bin(pBuf[1]);
	}
}

static void _Rx_Time(TMasterFramePara *pPara,uint16 wMPNo,uint8 *pBuf,uint8 byLen)
{
	TMDLT645 *p=(TMDLT645*)pPara->App;
	DATETIME_S dtime;
	uint8 data[32] = {0};
	uint8 len = 0;
	//.uint32 dwTimeSucSec,dwTimeSaveSecs;

	if(byLen == 3)
	{
		p->meterTime.Hour = Bcd2Bin(pBuf[2]);
		p->meterTime.Min  = Bcd2Bin(pBuf[1]);
		p->meterTime.Sec  = Bcd2Bin(pBuf[0]);
		p->meterTime.wMSec = 0;
		if(TimeIsValid(&p->meterTime))
		{
			data[len++] = dt_datetime_s;
			dtime.year  = p->meterTime.wYear;
			dtime.month = p->meterTime.Mon;
			dtime.day   = p->meterTime.Day;
			dtime.hour  = p->meterTime.Hour;
			dtime.minute = p->meterTime.Min;
			dtime.second = p->meterTime.Sec;
			len	+= gdw698buf_DATETIME_S(&data[len],&dtime,TD21);
			WriteMeterData(wMPNo,6,Time2Sec(&p->meterTime));
			if(pPara->byReal_Frz)
				db_WriteRecordData(wMPNo,pPara->dwMainOad,pPara->dwDataSaveTime,data,(uint16)len);
			dealInfo(wMPNo,1,Time2Sec(&p->meterTime));
		}
		else
		{
			len = 0;
			data[len++] = dt_datetime_s;
			dtime.hour  = p->meterTime.Hour;
			dtime.minute = p->meterTime.Min;
			dtime.second = p->meterTime.Sec;
			len	+= gdw698buf_DATETIME_S(&data[len],&dtime,TD21);
			if(pPara->byReal_Frz)
				db_WriteRecordData(wMPNo,pPara->dwMainOad,pPara->dwDataSaveTime,data,(uint16)len);
		}
	}
	else
		Trace("frame length[%d]error!!!",byLen);
}

static void _Rx_DateTime(TMasterFramePara *pPara,uint16 wMPNo,uint8 *pBuf,uint8 byLen)
{
	DATETIME_S dtime;
	TTime ttime;
	uint8 data[32] = {0};
	uint8 len = 0;

	if(byLen == 7)
	{
		ttime.wYear = 2000+Bcd2Bin(pBuf[6]);
		ttime.Mon   = Bcd2Bin(pBuf[5]);
		ttime.Day   = Bcd2Bin(pBuf[4]);
		ttime.Hour  = Bcd2Bin(pBuf[2]);
		ttime.Min   = Bcd2Bin(pBuf[1]);
		ttime.Sec   = Bcd2Bin(pBuf[0]);
		ttime.wMSec = 0;
		if(TimeIsValid(&ttime))
		{
			data[len++] = dt_datetime_s;
			dtime.year  = ttime.wYear;
			dtime.month = ttime.Mon;
			dtime.day   = ttime.Day;
			dtime.week = Bcd2Bin(pBuf[3]);
			dtime.hour  = ttime.Hour;
			dtime.minute = ttime.Min;
			dtime.second = ttime.Sec;
			len	+= gdw698buf_DATETIME_S(&data[len],&dtime,TD21);
			WriteMeterData(wMPNo,6,Time2Sec(&ttime));
			if(pPara->byReal_Frz)
			{
				db_WriteRecordData(wMPNo,pPara->dwMainOad,pPara->dwDataSaveTime,data,(uint16)len);
				WriteMeterData(wMPNo,29,pPara->dwDataReqTime);
				WriteMeterData(wMPNo,30,GetSec());
				WriteMeterData(wMPNo,31,pPara->dwDataSaveTime);
			}
		}
	}
}

static void _Rx_DD(TMasterFramePara *pPara,uint16 wMPNo,uint16 wNo,uint8 *pBuf,uint8 byLen)
{
	uint8 byNo;
	uint32 dwDD,len=0;
	uint8 data[50] = {0};
	uint32 Mask = 0;

	data[len++] = dt_array;
	data[len++] = min((byLen/4),5);
	for(byNo=0;(byNo<(byLen/4))&&(byNo<5);byNo++)
	{
		//将BCD转化为二进制
		dwDD = MDW(pBuf[3],pBuf[2],pBuf[1],pBuf[0]);
		if((wNo == 55) ||  (wNo == 10) || (wNo == 15))
		{
			if (pBuf[3]&BIT7)
				dwDD = MDW((uint8)(pBuf[3]&0x7F),pBuf[2],pBuf[1],pBuf[0]);
		}
		if(IsBCD(dwDD))
		{
			dwDD = DWBcd2Bin(dwDD);
			if((wNo == 55) ||  (wNo == 10) || (wNo == 15))
			{
				int32 ltmp = 0;

				if (pBuf[3]&BIT7)
					ltmp	= (int32)(0-dwDD);
				else
					ltmp	= (int32)dwDD;
				dwDD = (uint32)ltmp;
				data[len++] = dt_double_long;
				len	+= gdw698Buf_double_long(&data[len],&ltmp,TD21);
			}
			else
			{
				data[len++] = dt_double_long_unsigned;
				len	+= gdw698Buf_double_long_unsigned(&data[len],&dwDD,TD21);
			}
			WriteDD(wMPNo,byNo+wNo,dwDD);
		}
		else
			data[len++] = dt_null;
		//指向下一数据块
		pBuf += 4;
	}

	if(wNo==0 || wNo==5)
	{
		Mask = 0x0000FF00;
	}

	if(pPara->byReal_Frz)
		db_WriteRecordData(wMPNo,pPara->dwMainOad|Mask,pPara->dwDataSaveTime,data,(uint16)len);
	else
		db_WriteNormalData(wMPNo,0x0C,pPara->dwMainOad|Mask,data,(uint16)len);
}

static void _Rx_HP_DD(TMasterFramePara *pPara,uint16 wMPNo,uint16 wNo,uint8 *pBuf,uint8 byLen)
{//写精准电能（wNo==1代表有符号）
uint8 byNo;
uint32 dwDD,len=0;
uint8 data[100] = {0};
uint64 ndata64;
int64 ldata64;
BOOL bSignbit = FALSE;

	data[len++] = dt_array;
	data[len++] = min((byLen/5),5);
	for(byNo=0;(byNo<(byLen/5))&&(byNo<5);byNo++)
	{
		//将BCD转化为二进制
		dwDD = MDW(pBuf[3],pBuf[2],pBuf[1],pBuf[0]);
		if(wNo)
		{
			if(pBuf[4] & BIT7)
			{
				pBuf[4] &= ~BIT7;
				bSignbit = TRUE;
			}
			else
				bSignbit = FALSE;
		}
		else
			bSignbit = FALSE;
		if(IsBCD(dwDD) && (pBuf[4] < 0xA0))
		{
			ndata64 = dwDD;
			dwDD = pBuf[4];
			ndata64 |= (uint64)dwDD << 32;
			ndata64 = DL64Bcd2Bin(ndata64);
			if(wNo)
			{
				ldata64 = bSignbit ? ((int64)(0-ndata64)) : ndata64;
				data[len++] = dt_long64;
				len	+= gdw698Buf_long64(&data[len],(DLONG*)&ldata64,TD21);
			}
			else
			{
				data[len++] = dt_long64_unsigned;
				len	+= gdw698Buf_long64_unsigned(&data[len],&ndata64,TD21);
			}
		}
		else
			data[len++] = dt_null;
		//指向下一数据块
		pBuf += 5;
	}
	if(pPara->byReal_Frz)
		db_WriteRecordData(wMPNo,pPara->dwMainOad,pPara->dwDataSaveTime,data,(uint16)len);
	db_WriteNormalData(wMPNo,0x0C,pPara->dwMainOad,data,(uint16)len);
}

static void _Rx_PhAngle(TMasterFramePara *pPara,uint16 wMPNo,uint16 wNo,uint8 *pBuf,uint8 byLen)
{//相位角（必须进行块抄，单相表会回复D1）
	uint16 wAngle;
	uint8 byNo,len = 0;
	uint8 data[50] = {0};
	uint16 vol_angle[3] = {0};
	CSG_METER_T *p_mp = pGetMeter(wMPNo);

	if(p_mp && (p_mp->cfg.extend.linetype == 3))
	{//三相三线
        vol_angle[0] = 0;
		vol_angle[1] = 0;
		vol_angle[2] = 3000;
	}
	else
	{//默认三相四线
		vol_angle[0] = 0;
		vol_angle[1] = 2400;
		vol_angle[2] = 1200;
	}

	if(byLen != 6)
		return;
	data[len++] = dt_array;
	data[len++] = 6;

	for(byNo=0; byNo<3; byNo++)
	{
		data[len++] = dt_long_unsigned;
		len	+= gdw698Buf_long_unsigned(&data[len],&vol_angle[byNo],TD21);
		WriteYC(wMPNo,19+byNo,vol_angle[byNo]);
	}
	for(byNo=0;byNo<3;byNo++)
	{//将BCD转化为二进制
		wAngle = MW(pBuf[1],pBuf[0]);
		if(IsBCD(wAngle))
		{
			wAngle = WBcd2Bin(wAngle);
			wAngle += vol_angle[byNo];
			wAngle = (wAngle >= 3600) ? (wAngle-3600) : wAngle;
            WriteYC(wMPNo,wNo+byNo,wAngle);

			data[len++] = dt_long_unsigned;
			len	+= gdw698Buf_long_unsigned(&data[len],&wAngle,TD21);
		}
		else
			data[len++] = dt_null;
		pBuf += 2;
	}
	if(pPara->byReal_Frz)
		db_WriteRecordData(wMPNo,pPara->dwMainOad,pPara->dwDataSaveTime,data,(uint16)len);
	else
		db_WriteNormalData(wMPNo,0x0C,pPara->dwMainOad,data,(uint16)len);
}

static void _Rx_EBike_Charg(TMasterFramePara* pPara, uint16 wMPNo, uint8* pBuf, uint8 byLen)
{//接收电瓶车充电标识
	uint8 len = 0;
	uint8 data[10] = { 0 };
	uint8 almNo = 0xA1;
	uint32 dwTime = 0;

	if (byLen != 1)
		return;
#ifdef FUNC_TWOWAY_INTERACTION
	if (pBuf[0] != ((gVars.EBikeStatus[wMPNo / 8] >> (wMPNo % 8)) & BIT0))
	{//电瓶车充电告警发生或恢复
		dwTime = GetSec();
		mpCSGWriteAlmARD2(wMPNo, almNo, dwTime, (pBuf[0] == 1) ? 1 : 0);
		if (pBuf[0])
			gVars.EBikeStatus[wMPNo / 8] |= (1 << (wMPNo % 8));
		else
			gVars.EBikeStatus[wMPNo / 8] &= ~(1 << (wMPNo % 8));
	}
#endif
	data[len++] = dt_octet_str;
	data[len++] = 1;
	data[len++] = pBuf[0];
	if (pPara->byReal_Frz)
		db_WriteRecordData(wMPNo, pPara->dwMainOad, pPara->dwDataSaveTime, data, (uint16)len);
	else
		db_WriteNormalData(wMPNo, 0x0C, pPara->dwMainOad, data, (uint16)len);
}
static void _Rx_Temp(TMasterFramePara* pPara, uint16 wMPNo, uint8* pBuf, uint8 byLen)
{//接收电表温度
	uint8 len = 0;
	uint8 data[30] = { 0 };
	if (byLen != 2)
		return;
	data[len++] = dt_octet_str;
	data[len++] = 2;
	memcpy(&data[len], pBuf, 2);
	len += 2;
	if (pPara->byReal_Frz)
		db_WriteRecordData(wMPNo, pPara->dwMainOad, pPara->dwDataSaveTime, data, (uint16)len);
	else
		db_WriteNormalData(wMPNo, 0x0C, pPara->dwMainOad, data, (uint16)len);
}
static void _Rx_VCV(TMasterFramePara *pPara,uint16 wMPNo,uint16 wNo,uint8 *pBuf,uint8 byLen)
{
	uint16 wVCV;
	uint8 byNo,len = 0;
	uint8 data[30] = {0};
	uint32 Mask = 0;

	data[len++] = dt_array;
	data[len++] = min((byLen/2),3);
	for(byNo=0;(byNo<(byLen/2))&&(byNo<3);byNo++)
	{//将BCD转化为二进制
		wVCV = MW(pBuf[1],pBuf[0]);
		if(IsBCD(wVCV))
		{
			wVCV = WBcd2Bin(wVCV);
            WriteYC(wMPNo,wNo+byNo,wVCV);

			data[len++] = dt_long_unsigned;
			len	+= gdw698Buf_long_unsigned(&data[len],&wVCV,TD21);
		}
		else
			data[len++] = dt_null;
		pBuf += 2;
	}
	if(wNo == 0)
		Mask = 0x0000FF00;
	if(pPara->byReal_Frz)
		db_WriteRecordData(wMPNo,pPara->dwMainOad|Mask,pPara->dwDataSaveTime,data,(uint16)len);
	else
		db_WriteNormalData(wMPNo,0x0C,pPara->dwMainOad|Mask,data,(uint16)len);
}

#ifdef	PV_CTRL
//云南光伏
static void _Rx_VCV_PV(TMasterFramePara *pPara,uint16 wMPNo,uint8 *pBuf,uint8 byLen)
{
	uint16 wVCV;
	uint8 byNo,len = 0;
	uint8 data[200] = {0};
	
	data[len++] = dt_array;
	data[len++] = min((byLen/2),36);//12路逆变器
	for(byNo=0;(byNo<(byLen/2))&&(byNo<36);byNo++)
	{//将BCD转化为二进制
		wVCV = MW(pBuf[1],pBuf[0]);
		if(IsBCD(wVCV))
		{
			wVCV = WBcd2Bin(wVCV);
			
			data[len++] = dt_long_unsigned;
			len	+= gdw698Buf_long_unsigned(&data[len],&wVCV,TD21);
		}
		else
		{//需要补齐空位，不然招某一个出不来
			data[len++] = dt_long_unsigned;
			memset(&data[len],0xFF,2);
			len += 2;
		}
		pBuf += 2;
	}

	if(pPara->byReal_Frz)
		db_WriteRecordData(wMPNo,pPara->dwMainOad,pPara->dwDataSaveTime,data,(uint16)len);
	else
		db_WriteNormalData(wMPNo,0x0C,pPara->dwMainOad,data,(uint16)len);
}

static void _Rx_VCI_PV(TMasterFramePara *pPara,uint16 wMPNo,uint8 *pBuf,uint8 byLen)
{
	uint32 dwVCI;
	int32 dwValue = 0;
	uint8 byNo,len = 0;
	uint8 data[200] = {0};
	
	data[len++] = dt_array;
	data[len++] = min((byLen/3),36);
	for(byNo=0;(byNo<(byLen/3))&&(byNo<36);byNo++)
	{
		//将BCD转化为二进制
		dwVCI = MDW(0,(uint8)(pBuf[2]&0x7f),pBuf[1],pBuf[0]);
		if(IsBCD(dwVCI))
		{
			dwVCI = DWBcd2Bin(dwVCI);
			
			if(pBuf[2]&0x80)
			{//取符号
				dwValue = (0-dwVCI);
			}
			else
				dwValue = dwVCI;
			
			data[len++] = dt_double_long;
			len	+= gdw698Buf_double_long(&data[len],(int32*)&dwValue,TD21);
		}
		else
		{
			data[len++] = dt_double_long;
			memset(&data[len],0xFF,4);
			len += 4;
		}
		//指向下一数据块
		pBuf += 3;
	}

	if(pPara->byReal_Frz)
		db_WriteRecordData(wMPNo,pPara->dwMainOad,pPara->dwDataSaveTime,data,(uint16)len);
	else
		db_WriteNormalData(wMPNo,0x0C,pPara->dwMainOad,data,(uint16)len);
}

static void _Rx_P07_PV(TMasterFramePara *pPara,uint16 wMPNo,uint8 *pBuf,uint8 byLen)
{
	uint32 dwData;
	int32 dwValue = 0;
	uint8 byNo,len = 0;
	uint8 data[300] = {0};
	
	data[len++] = dt_array;
	data[len++] = min((byLen/4),48);
	for(byNo=0;(byNo<(byLen/4))&&(byNo<48);byNo++)
	{
		//将BCD转化为二进制
		dwData		= MDW((uint8)(pBuf[3]&0x7f),pBuf[2],pBuf[1],pBuf[0]);
		if(IsBCD(dwData))
		{
			dwData		= DWBcd2Bin(dwData);
			if(pBuf[3]&0x80)
			{//取符号
				dwValue = (0-dwData);
			}
			else
				dwValue = dwData;
			
			data[len++] = dt_double_long;
			len	+= gdw698Buf_double_long(&data[len],(int32*)&dwValue,TD21);
		}
		else
		{
			data[len++] = dt_double_long;
			memset(&data[len],0xFF,4);
			len += 4;
		}
		//指向下一数据块
		pBuf += 4;
	}
	if(pPara->byReal_Frz)
		db_WriteRecordData(wMPNo,pPara->dwMainOad,pPara->dwDataSaveTime,data,(uint16)len);
	else
		db_WriteNormalData(wMPNo,0x0C,pPara->dwMainOad,data,(uint16)len);
}

static void _Rx_PE07_PV(TMasterFramePara *pPara,uint16 wMPNo,uint8 *pBuf,uint8 byLen)
{
	uint16 wData;
	int32 dwValue = 0;
	uint8 byNo,len = 0;
	uint8 data[200] = {0};
	
	data[len++] = dt_array;
	data[len++] = min((byLen/2),48);
	for(byNo=0;(byNo<(byLen/2))&&(byNo<48);byNo++)
	{
		//将BCD转化为二进制
		wData = MW((uint8)(pBuf[1]&0x7f),pBuf[0]);
		if(IsBCD(wData))
		{
			wData		= WBcd2Bin(wData);
			if(pBuf[1]&0x80)
			{//取符号
				dwValue = (0-wData);
			}
			else
				dwValue = wData;
			
			data[len++] = dt_long;
			len	+= gdw698Buf_long(&data[len],(short*)&dwValue,TD21);
		}
		else
		{
			data[len++] = dt_long;
			memset(&data[len],0xFF,2);
			len += 2;
		}
		//指向下一数据块
		pBuf += 2;
	}
	if(pPara->byReal_Frz)
		db_WriteRecordData(wMPNo,pPara->dwMainOad,pPara->dwDataSaveTime,data,(uint16)len);
	else
		db_WriteNormalData(wMPNo,0x0C,pPara->dwMainOad,data,(uint16)len);
}

#endif

static void _Rx_VCI(TMasterFramePara *pPara,uint16 wMPNo,uint16 wNo,uint8 *pBuf,uint8 byLen)
{
	uint32 dwVCI;
	int32 dwValue = 0;
	uint8 byNo,len = 0;
	uint8 data[30] = {0};
	uint32 Mask = 0;

	data[len++] = dt_array;
	data[len++] = min((byLen/3),3);
	for(byNo=0;(byNo<(byLen/3))&&(byNo<3);byNo++)
	{
		//将BCD转化为二进制
		dwVCI = MDW(0,(uint8)(pBuf[2]&0x7f),pBuf[1],pBuf[0]);
		if(IsBCD(dwVCI))
		{
			dwVCI = DWBcd2Bin(dwVCI);

			if(pBuf[2]&0x80)
			{//取符号
				dwValue = (0-dwVCI);
			}
			else
				dwValue = dwVCI;
			WriteYC(wMPNo,byNo+wNo,dwValue);

			data[len++] = dt_double_long;
			len	+= gdw698Buf_double_long(&data[len],(int32*)&dwValue,TD21);
		}
		else
			data[len++] = dt_null;
		//指向下一数据块
		pBuf += 3;
	}
	if(wNo == 3)
		Mask = 0x0000FF00;
	if(pPara->byReal_Frz)
		db_WriteRecordData(wMPNo,pPara->dwMainOad|Mask,pPara->dwDataSaveTime,data,(uint16)len);
	else
		db_WriteNormalData(wMPNo,0x0C,pPara->dwMainOad|Mask,data,(uint16)len);
}

static void _Rx_P07(TMasterFramePara *pPara,uint16 wMPNo,uint16 wNo,uint8 *pBuf,uint8 byLen)
{
	uint32 dwData;
	int32 dwValue = 0;
	uint8 byNo,len = 0;
	uint8 data[30] = {0};
	uint32 Mask = 0;

	data[len++] = dt_array;
	data[len++] = min((byLen/3),4);
	for(byNo=0;(byNo<(byLen/3))&&(byNo<4);byNo++)
	{
		//将BCD转化为二进制
		dwData		= MDW(0,(uint8)(pBuf[2]&0x7f),pBuf[1],pBuf[0]);
		if(IsBCD(dwData))
		{
			dwData		= DWBcd2Bin(dwData);
			if(pBuf[2]&0x80)
			{//取符号
				dwValue = (0-dwData);
			}
			else
				dwValue = dwData;
			WriteYC(wMPNo,byNo+wNo,dwValue);

			data[len++] = dt_double_long;
			len	+= gdw698Buf_double_long(&data[len],(int32*)&dwValue,TD21);
		}
		else
			data[len++] = dt_null;
		//指向下一数据块
		pBuf += 3;
	}
	if(wNo == 6)
		Mask = 0x0000FF00;
	if(pPara->byReal_Frz)
		db_WriteRecordData(wMPNo,pPara->dwMainOad|Mask,pPara->dwDataSaveTime,data,(uint16)len);
	else
		db_WriteNormalData(wMPNo,0x0C,pPara->dwMainOad|Mask,data,(uint16)len);
}

static void _Rx_PE07(TMasterFramePara *pPara,uint16 wMPNo,uint16 wNo,uint8 *pBuf,uint8 byLen)
{
	uint16 wData;
	int32 dwValue = 0;
	uint8 byNo,len = 0;
	uint8 data[30] = {0};
	uint32 Mask = 0;

	data[len++] = dt_array;
	data[len++] = min((byLen/2),4);
	for(byNo=0;(byNo<(byLen/2))&&(byNo<4);byNo++)
	{
		//将BCD转化为二进制
		wData = MW((uint8)(pBuf[1]&0x7f),pBuf[0]);
		if(IsBCD(wData))
		{
			wData		= WBcd2Bin(wData);
			if(pBuf[1]&0x80)
			{//取符号
				dwValue = (0-wData);
			}
			else
				dwValue = wData;
			WriteYC(wMPNo,byNo+wNo,dwValue);

			data[len++] = dt_long;
			len	+= gdw698Buf_long(&data[len],(short*)&dwValue,TD21);
		}
		else
			data[len++] = dt_null;
		//指向下一数据块
		pBuf += 2;
	}
	if(wNo == 14)
		Mask = 0x0000FF00;
	if(pPara->byReal_Frz)
		db_WriteRecordData(wMPNo,pPara->dwMainOad|Mask,pPara->dwDataSaveTime,data,(uint16)len);
	else
		db_WriteNormalData(wMPNo,0x0C,pPara->dwMainOad|Mask,data,(uint16)len);
}

static void _Rx_XL07(TMasterFramePara *pPara,uint16 wMPNo,uint16 wNo,uint8 *pBuf,uint8 byLen)
{
	uint8 byNo;
	uint32 dwValue = 0,len=0;
	uint8 data[100] = {0};
	DATETIME_S dtime;
	int32 ldata=0;
	TXL XL;
    BOOL bSignbit = FALSE;

	data[len++] = dt_array;
	data[len++] = min((byLen/8),5);
	for(byNo=0;(byNo<(byLen/8))&&(byNo<5);byNo++) //OOP_FULL_RATES
	{
		data[len++] = dt_structure;
		data[len++] = 2;
		if((wNo == 10) || (wNo == 15))//只有无功有符号
		{
			if((pBuf[2]&0x80)==0x80)//1: 组合无功最大需量的最高位是符号位，0正1负。取值范围：0.0000～79.0000。
			{
				bSignbit = TRUE;
				pBuf[2]&=0x7F;
				dwValue = MDW(0,pBuf[2],pBuf[1],pBuf[0]);
			}
			else
			{
				bSignbit = FALSE;
				dwValue = MDW(0,pBuf[2],pBuf[1],pBuf[0]);
			}
		}
		else
		{
			bSignbit = FALSE;
			dwValue = MDW(0,pBuf[2],pBuf[1],pBuf[0]);
		}
        if(IsBCD(dwValue))
		{
			dwValue = DWBcd2Bin(dwValue);
			if(bSignbit)
			{
				ldata = (int32)(0-dwValue);
				dwValue = (uint32)ldata;
			}
			XL.Time.wYear= Bcd2Bin((uint8)(pBuf[7]))+2000;
			XL.Time.Mon = Bcd2Bin((uint8)(pBuf[6]));
			XL.Time.Day = Bcd2Bin((uint8)(pBuf[5]));
			XL.Time.Hour= Bcd2Bin((uint8)(pBuf[4]));
			XL.Time.Min = Bcd2Bin((uint8)(pBuf[3]));
			XL.Time.Sec = 0;
			XL.Time.wMSec = 0;
			XL.dwValue=dwValue;
			WriteXL(wMPNo,(byNo+wNo),&XL);

			if((wNo == 10) || (wNo == 15))
			{
				data[len++] = dt_double_long;
				len	+= gdw698Buf_double_long(&data[len],(int32*)&dwValue,TD21);
			}
			else
			{
				data[len++] = dt_double_long_unsigned;
				len	+= gdw698Buf_double_long_unsigned(&data[len],&dwValue,TD21);
			}
			data[len++] =  dt_datetime_s;
			dtime.year  =  XL.Time.wYear;
			dtime.month =  XL.Time.Mon;
			dtime.day   =  XL.Time.Day;
			dtime.hour  =  XL.Time.Hour;
			dtime.minute = XL.Time.Min;
			dtime.second = 0;
			len	+= gdw698buf_DATETIME_S(&data[len],&dtime,TD21);
		}
		else
		{
			data[len++] = dt_null;
			data[len++] = dt_null;
		}
		//指向下一数据块
		pBuf += 8;
	}
	if(pPara->byReal_Frz)
		db_WriteRecordData(wMPNo,pPara->dwMainOad,pPara->dwDataSaveTime,data,(uint16)len);
	else
		db_WriteNormalData(wMPNo,0x0C,pPara->dwMainOad,data,(uint16)len);
}

static void _Rx_DayTM(TMasterFramePara *pPara,uint16 wMPNo,uint16 wNo,uint8 *pBuf,uint8 byLen)
{
	TMDLT645 *pApp=(TMDLT645 *)pPara->App;
	TTime tTime={0};
    TTime tNowTime={0};

	tTime.wYear = (uint16)(Bcd2Bin(pBuf[4])+2000);
	tTime.Mon	= Bcd2Bin(pBuf[3]);
	tTime.Day	= Bcd2Bin(pBuf[2]);
	tTime.Hour	= Bcd2Bin(pBuf[1]);
	tTime.Min	= Bcd2Bin(pBuf[0]);
	{
		uint8 data[50] = {0};
		uint16 len = 0;
		DATETIME_S dtime;

		dtime.year  =  tTime.wYear;
		dtime.month =  tTime.Mon;
		dtime.day   =  tTime.Day;
		dtime.hour  =  tTime.Hour;
		dtime.minute = tTime.Min;
		dtime.second = 0;
		data[len++] =  dt_datetime_s;
		len	+= gdw698buf_DATETIME_S(&data[len],&dtime,TD21);
		db_WriteRecordData(wMPNo,pPara->dwMainOad,pPara->dwDataSaveTime,data,len);
	}
	GetTime(&tNowTime);
	if((tNowTime.wYear != tTime.wYear)
		|| (tNowTime.Mon != tTime.Mon)
		|| (tNowTime.Day != tTime.Day))
	{
	    //uint32 i;
		//for(i=MSF_DAY_FLAG_START; i<MSF_DAY_FLAG_END; i++)
		//	ClearFlagEx(i,pPara->cj_Flags);
#if((MUSER == MAR_GUANG_DONG)||(MUSER == MAR_GUANG_ZHOU))
		if((pPara->dwMainOad&0x000000FF) == 0x01)
		{//只处理上一次
			if(dealInfo(wMPNo,0,1))
			{
				SetFlagEx(MSF_DATE,pPara->cj_Flags);
				SetFlagEx(MSF_TIME,pPara->cj_Flags);
			}
		}

#endif
	}
	else
	{
#if((MUSER == MAR_GUANG_DONG)||(MUSER == MAR_GUANG_ZHOU))
		if((pPara->dwMainOad&0x000000FF) == 1)
			dealInfo(wMPNo,0,0);
#endif
	}
	pApp->isReceveDayTime = 1;
}

static void _Rx_DayDD(TMasterFramePara *pPara,uint16 wMPNo,uint16 wNo,uint8 *pBuf,uint8 byLen)
{
	uint8 byNo;
	uint32 dwDD,len=0;
	uint8 data[50] = {0};

	data[len++] = dt_array;
	data[len++] = min((byLen/4),5);
	for(byNo=0;(byNo<(byLen/4))&&(byNo<5);byNo++)
	{
		//将BCD转化为二进制
		dwDD = MDW(pBuf[3],pBuf[2],pBuf[1],pBuf[0]);
		if((wNo == 55) ||  (wNo == 10) || (wNo == 15))
		{
			if (pBuf[3]&BIT7)
				dwDD = MDW((uint8)(pBuf[3]&0x7F),pBuf[2],pBuf[1],pBuf[0]);
		}
		if(IsBCD(dwDD))
		{
			dwDD = DWBcd2Bin(dwDD);
			if((wNo == 55) ||  (wNo == 10) || (wNo == 15))
			{
				int32 ltmp = 0;
				if (pBuf[3]&BIT7)
					ltmp	= (int32)(0-dwDD);
				else
					ltmp	= (int32)dwDD;
				dwDD = (uint32)ltmp;
				data[len++] = dt_double_long;
				len	+= gdw698Buf_double_long(&data[len],&ltmp,TD21);
			}
			else
			{
				data[len++] = dt_double_long_unsigned;
				len	+= gdw698Buf_double_long_unsigned(&data[len],&dwDD,TD21);
			}
			WriteDayDD(LLBYTE(pPara->dwMainOad),wMPNo,byNo+wNo,dwDD);
		}
		else
			data[len++] = dt_null;
		//指向下一数据块
		pBuf += 4;
	}
	db_WriteRecordData(wMPNo,pPara->dwMainOad|0x000000FF,pPara->dwDataSaveTime,data,(uint16)len);
}

static void _Rx_MonDD(TMasterFramePara *pPara,uint16 wMPNo,uint16 wNo,uint8 *pBuf,uint8 byLen)
{
	uint8 byNo;
	uint32 dwDD,len=0;
	uint8 data[50] = {0};
	uint32 dataid;

	data[len++] = dt_array;
	data[len++] = min((byLen/4),5);
	for(byNo=0;(byNo<(byLen/4))&&(byNo<5);byNo++)
	{
		//将BCD转化为二进制
		dwDD = MDW(pBuf[3],pBuf[2],pBuf[1],pBuf[0]);
		if((wNo == 55) ||  (wNo == 10) || (wNo == 15))
		{
			if (pBuf[3]&BIT7)
				dwDD = MDW((uint8)(pBuf[3]&0x7F),pBuf[2],pBuf[1],pBuf[0]);
		}
		if(IsBCD(dwDD))
		{
			dwDD = DWBcd2Bin(dwDD);
			if((wNo == 55) ||  (wNo == 10) || (wNo == 15))
			{
				int32 ltmp = 0;
				if (pBuf[3]&BIT7)
					ltmp	= (int32)(0-dwDD);
				else
					ltmp	= (int32)dwDD;
				dwDD = (uint32)ltmp;
				data[len++] = dt_double_long;
				len	+= gdw698Buf_double_long(&data[len],&ltmp,TD21);
			}
			else
			{
				data[len++] = dt_double_long_unsigned;
				len	+= gdw698Buf_double_long_unsigned(&data[len],&dwDD,TD21);
			}
			WriteMonDD(wMPNo,byNo+wNo,dwDD);
		}
		else
			data[len++] = dt_null;
		//指向下一数据块
		pBuf += 4;
	}
	dataid = pPara->dwMainOad & 0xFFFFFF00;
	dataid |= 0x00000001;
	db_WriteRecordData(wMPNo,dataid,pPara->dwDataSaveTime,data,(uint16)len);
}

static void _Rx_HP_DayDD(TMasterFramePara *pPara,uint16 wMPNo,uint16 wNo,uint8 *pBuf,uint8 byLen)
{//写日精准电能（wNo==1代表有符号）
uint8 byNo;
uint32 dwDD,len=0;
uint8 data[100] = {0};
uint64 ndata64;
int64 ldata64;
BOOL bSignbit = FALSE;

	data[len++] = dt_array;
	data[len++] = min((byLen/5),5);
	for(byNo=0;(byNo<(byLen/5))&&(byNo<5);byNo++)
	{
		//将BCD转化为二进制
		dwDD = MDW(pBuf[3],pBuf[2],pBuf[1],pBuf[0]);
		if(wNo)
		{
			if(pBuf[4] & BIT7)
			{
				pBuf[4] &= ~BIT7;
				bSignbit = TRUE;
			}
			else
				bSignbit = FALSE;
		}
		else
			bSignbit = FALSE;
		if(IsBCD(dwDD) && (pBuf[4] < 0xA0))
		{
			ndata64 = dwDD;
			dwDD = pBuf[4];
			ndata64 |= (uint64)dwDD << 32;
			ndata64 = DL64Bcd2Bin(ndata64);
			if(wNo)
			{
				ldata64 = bSignbit ? ((int64)(0-ndata64)) : ndata64;
				data[len++] = dt_long64;
				len	+= gdw698Buf_long64(&data[len],(DLONG*)&ldata64,TD21);
			}
			else
			{
				data[len++] = dt_long64_unsigned;
				len	+= gdw698Buf_long64_unsigned(&data[len],&ndata64,TD21);
			}
		}
		else
			data[len++] = dt_null;
		//指向下一数据块
		pBuf += 5;
	}
	db_WriteRecordData(wMPNo,pPara->dwMainOad|0x000000FF,pPara->dwDataSaveTime,data,(uint16)len);
}

static void _Rx_HP_MonDD(TMasterFramePara *pPara,uint16 wMPNo,uint16 wNo,uint8 *pBuf,uint8 byLen)
{//写月精准电能（wNo==1代表有符号）
uint8 byNo;
uint32 dwDD,len=0;
uint8 data[100] = {0};
uint32 dataid;
uint64 ndata64;
int64 ldata64;
BOOL bSignbit = FALSE;

	data[len++] = dt_array;
	data[len++] = min((byLen/5),5);
	for(byNo=0;(byNo<(byLen/5))&&(byNo<5);byNo++)
	{
		//将BCD转化为二进制
		dwDD = MDW(pBuf[3],pBuf[2],pBuf[1],pBuf[0]);
		if(wNo)
		{
			if(pBuf[4] & BIT7)
			{
				pBuf[4] &= ~BIT7;
				bSignbit = TRUE;
			}
			else
				bSignbit = FALSE;
		}
		else
			bSignbit = FALSE;
		if(IsBCD(dwDD) && (pBuf[4] < 0xA0))
		{
			ndata64 = dwDD;
			dwDD = pBuf[4];
			ndata64 |= (uint64)dwDD << 32;
			ndata64 = DL64Bcd2Bin(ndata64);
			if(wNo)
			{
				ldata64 = bSignbit ? ((int64)(0-ndata64)) : ndata64;
				data[len++] = dt_long64;
				len	+= gdw698Buf_long64(&data[len],(DLONG*)&ldata64,TD21);
			}
			else
			{
				data[len++] = dt_long64_unsigned;
				len	+= gdw698Buf_long64_unsigned(&data[len],&ndata64,TD21);
			}
		}
		else
			data[len++] = dt_null;
		//指向下一数据块
		pBuf += 5;
	}
	dataid = pPara->dwMainOad & 0xFFFFFF00;
	dataid |= 0x00000001;
	db_WriteRecordData(wMPNo,dataid,pPara->dwDataSaveTime,data,(uint16)len);
}

static void _Rx_DayXL07(TMasterFramePara *pPara,uint16 wMPNo,uint16 wNo,uint8 *pBuf,uint8 byLen)
{
	uint8 byNo;
	uint32 dwValue = 0,len=0;
	uint8 data[100] = {0};
	DATETIME_S dtime;
	int32 ldata=0;
	TXL XL;
	BOOL bSignbit = FALSE;

	data[len++] = dt_array;
	data[len++] = min((byLen/8),5);
	for(byNo=0;(byNo<(byLen/8))&&(byNo<5);byNo++)
	{
		data[len++] = dt_structure;
		data[len++] = 2;
		if((wNo == 10) || (wNo == 15))//只有无功有符号
		{
			if((pBuf[2]&0x80)==0x80)//1: 组合无功最大需量的最高位是符号位，0正1负。取值范围：0.0000～79.0000。
			{
				bSignbit = TRUE;
				pBuf[2]&=0x7F;
				dwValue = MDW(0,pBuf[2],pBuf[1],pBuf[0]);
			}
			else
			{
				bSignbit = FALSE;
				dwValue = MDW(0,pBuf[2],pBuf[1],pBuf[0]);
			}
		}
		else
		{
			bSignbit = FALSE;
			dwValue = MDW(0,pBuf[2],pBuf[1],pBuf[0]);
		}
		if(IsBCD(dwValue))
		{
			dwValue = DWBcd2Bin(dwValue);
			if(bSignbit)
			{
				ldata = (int32)(0-dwValue);
				dwValue = (uint32)ldata;
			}
			XL.Time.wYear= Bcd2Bin((uint8)(pBuf[7]))+2000;
			XL.Time.Mon = Bcd2Bin((uint8)(pBuf[6]));
			XL.Time.Day = Bcd2Bin((uint8)(pBuf[5]));
			XL.Time.Hour= Bcd2Bin((uint8)(pBuf[4]));
			XL.Time.Min = Bcd2Bin((uint8)(pBuf[3]));
			XL.Time.Sec = 0;
			XL.Time.wMSec = 0;
			XL.dwValue=dwValue;
			WriteDayXL(wMPNo,(byNo+wNo),&XL);

			if((wNo == 10) || (wNo == 15))
			{
				data[len++] = dt_double_long;
				len	+= gdw698Buf_double_long(&data[len],(int32*)&dwValue,TD21);
			}
			else
			{
				data[len++] = dt_double_long_unsigned;
				len	+= gdw698Buf_double_long_unsigned(&data[len],&dwValue,TD21);
			}
			data[len++] =  dt_datetime_s;
			dtime.year  =  XL.Time.wYear;
			dtime.month =  XL.Time.Mon;
			dtime.day   =  XL.Time.Day;
			dtime.hour  =  XL.Time.Hour;
			dtime.minute = XL.Time.Min;
			dtime.second = 0;
		    len	+= gdw698buf_DATETIME_S(&data[len],&dtime,TD21);
		}
		else
		{
			data[len++] = dt_null;
			data[len++] = dt_null;
		}
		//指向下一数据块
		pBuf += 8;
	}
	if(((pPara->dwMainOad&0xFFFFFF00) == 0x0181FF00) || ((pPara->dwMainOad&0xFFFFFF00) == 0x0182FF00))//0181FF01 0182FF01特殊处理
		db_WriteRecordData(wMPNo, (pPara->dwMainOad & 0xFFFFFF00) | 0x00000001, pPara->dwDataSaveTime, data, (uint16)len);
	else
		db_WriteRecordData(wMPNo,pPara->dwMainOad|0x000000FF,pPara->dwDataSaveTime,data,(uint16)len);
}

static void _Rx_DayVolRateSta(TMasterFramePara *pPara,uint16 wMPNo,uint16 wNo,uint8 *pBuf,uint8 byLen)
{//日电压合格率统计
	uint32 dwValue = 0,len=0;
	uint8 data[100] = {0};
	uint8 byNo,*pData=pBuf;
	TTime ttime;

	if(byLen != 29)
		return;
	data[len++] = dt_structure;
	data[len++] = 9;
	for(byNo=0; byNo<5; byNo++)
	{
		dwValue = MDW(0,pData[2],pData[1],pData[0]);
		if(IsBCD(dwValue))
		{
			dwValue = DWBcd2Bin(dwValue);
			//data[len++] = dt_double_long_unsigned;
			//len	+= gdw698Buf_double_long_unsigned(&data[len],&dwValue,TD21);
			data[len++] = dt_long_unsigned;
			len	+= gdw698Buf_long_unsigned(&data[len],(uint16*)&dwValue,TD21);
		}
		else
			data[len++] = dt_null;
		pData += 3;
	}
	for(byNo=0; byNo<2; byNo++)
	{
		dwValue = MW(pData[1],pData[0]);
		if(IsBCD(dwValue))
		{
			dwValue = WBcd2Bin((uint16)dwValue);
			data[len++] = dt_long_unsigned;
			len	+= gdw698Buf_long_unsigned(&data[len],(uint16*)&dwValue,TD21);
		}
		else
			data[len++] = dt_null;
		pData += 2;
		dwValue = MDW(pData[3],pData[2],pData[1],pData[0]);
		if(IsBCD(dwValue))
		{
            ttime.wYear = 2025;
			ttime.Mon	= Bcd2Bin(pData[3]);
			ttime.Day	= Bcd2Bin(pData[2]);
			ttime.Hour	= Bcd2Bin(pData[1]);
			ttime.Min	= Bcd2Bin(pData[0]);
			ttime.Sec	= 0;
			dwValue = Time2Sec(&ttime);
			data[len++] = dt_double_long_unsigned;
			len	+= gdw698Buf_double_long_unsigned(&data[len],&dwValue,TD21);
		}
		else
			data[len++] = dt_null;
		pData += 4;
	}
	db_WriteRecordData(wMPNo,pPara->dwMainOad,pPara->dwDataSaveTime,data,(uint16)len);
}

static void _Rx_EC_DayDD(TMasterFramePara* pPara, uint16 wMPNo, uint16 wNo, uint8* pBuf, uint8 byLen)
{//写日冻结电碳增量数据
	uint32 dwDD, len = 0,dwDataId=0;
	uint8 data[100] = { 0 };
	uint64 ndata64;
	uint32 dwTime = 0;
	DATETIME_S dtime = { 0 };
	TTime tTime = { 0 };

	if (byLen != 19)
		return;
	if (pBuf[0] != 0x19)//BCD
		return;
	data[len++] = dt_structure;
	data[len++] = 5;
	data[len++] = dt_unsigned;
	data[len++] = Bcd2Bin((uint8)(pBuf[0]));
	data[len++] = dt_datetime_s;
	dtime.year = Bcd2Bin((uint8)(pBuf[5])) + 2000;
	dtime.month = Bcd2Bin((uint8)(pBuf[4]));
	dtime.day = Bcd2Bin((uint8)(pBuf[3]));
	dtime.hour = Bcd2Bin((uint8)(pBuf[2]));
	dtime.minute = Bcd2Bin((uint8)(pBuf[1]));
	dtime.second = 0;
	DATETIME_S_Time(&dtime, &tTime,TD12);
	dwTime = Time2Min(&tTime);
	len += gdw698buf_DATETIME_S(&data[len], &dtime, TD21);
	dwTime /= 1440;
	dwTime *= 1440;
	if (dwTime != pPara->dwDataSaveTime)
	{
		Trace("EC_DayDD time error %d %d", dwTime, pPara->dwDataSaveTime);
		return;
	}
	dwDD = MDW(pBuf[9], pBuf[8], pBuf[7], pBuf[6]);
	ndata64 = dwDD;
	dwDD = pBuf[10];
	ndata64 |= (uint64)dwDD << 32;
	ndata64 = DL64Bcd2Bin(ndata64);
	data[len++] = dt_long64_unsigned;
	len += gdw698Buf_long64_unsigned(&data[len], &ndata64, TD21);
	data[len++] = dt_double_long_unsigned;
	dwDD = MDW(0, pBuf[13], pBuf[12], pBuf[11]);
	dwDD = DWBcd2Bin(dwDD);
	len += gdw698Buf_double_long_unsigned(&data[len], &dwDD, TD21);
	dwDD = MDW(pBuf[17], pBuf[16], pBuf[15], pBuf[14]);
	ndata64 = dwDD;
	dwDD = pBuf[18];
	ndata64 |= (uint64)dwDD << 32;
	ndata64 = DL64Bcd2Bin(ndata64);
	data[len++] = dt_long64_unsigned;
	len += gdw698Buf_long64(&data[len], (DLONG*)&ndata64, TD21);
	if (wNo == 0)
		dwDataId = 0xE1008080;
	else if(wNo == 1)
		dwDataId = 0x05E10401;
	db_WriteRecordData(wMPNo, dwDataId, pPara->dwDataSaveTime, data, (uint16)len);
}
static void _Rx_LoadIdentification(TMasterFramePara* pPara, uint16 wMPNo, uint16 wNo, uint8* pBuf, uint8 byLen)
{//接收负荷辨识数据 wNo：0 曲线 1 日冻结
	uint32 dwDD, len = 0;
	uint8 data[100] = { 0 };
	uint8 byI = 0, byTemp = 0, byStart = 0;
	uint16 wMinute = 0;
	uint32 dwTime = 0;
	uint32 dataid = 0;
	DATETIME_S dtime = { 0 }, frzTime = { 0 };
	TTime tTime = { 0 };

	if (wNo == 0)
	{//06E80101
		if (byLen != 53)
			return;
		frzTime.year = Bcd2Bin((uint8)(pBuf[4])) + 2000;
		frzTime.month = Bcd2Bin((uint8)(pBuf[3]));
		frzTime.day = Bcd2Bin((uint8)(pBuf[2]));
		frzTime.hour = Bcd2Bin((uint8)(pBuf[1]));
		frzTime.minute = Bcd2Bin((uint8)(pBuf[0]));
		frzTime.second = 0;
		DATETIME_S_Time(&frzTime, &tTime, TD12);
		dwTime = Time2Min(&tTime);
		//len += gdw698buf_DATETIME_S(&data[len], &dtime, TD21);
		dwTime /= (wNo == 0) ? 60 : 1440;
		dwTime *= (wNo == 0) ? 60 : 1440;
		if (dwTime != pPara->dwDataSaveTime)
		{
			Trace("_Rx_LoadIdentification time1 error %d %d", dwTime, pPara->dwDataSaveTime);
			return;
		}
		byStart = 5;
	}
	else
	{//05E80001
		if (byLen != 48)
			return;
		byStart = 0;
	}
	if (pBuf[0 + byStart] != 0x2F)
		return;
	data[len++] = dt_structure;
	data[len++] = 3;
	data[len++] = dt_unsigned;
	data[len++] = pBuf[0 + byStart];
	data[len++] = dt_datetime_s;
	dtime.year = Bcd2Bin((uint8)(pBuf[5 + byStart])) + 2000;
	dtime.month = Bcd2Bin((uint8)(pBuf[4 + byStart]));
	dtime.day = Bcd2Bin((uint8)(pBuf[3 + byStart]));
	dtime.hour = Bcd2Bin((uint8)(pBuf[2 + byStart]));
	dtime.minute = Bcd2Bin((uint8)(pBuf[1 + byStart]));
	dtime.second = 0;
	DATETIME_S_Time(&dtime, &tTime, TD12);
	dwTime = Time2Min(&tTime);
	len += gdw698buf_DATETIME_S(&data[len], &dtime, TD21);
	dwTime /= (wNo == 0) ? 60 : 1440;
	dwTime *= (wNo == 0) ? 60 : 1440;
	if (dwTime != pPara->dwDataSaveTime)
	{
		Trace("_Rx_LoadIdentification time error %d %d", dwTime, pPara->dwDataSaveTime);
		return;
	}
	data[len++] = dt_array;
	data[len++] = 6;
	for (byI = 0; byI < 6; byI++)
	{
		byTemp = 6 + byStart + byI * 7;
		data[len++] = dt_structure;
		data[len++] = 3;
		data[len++] = dt_unsigned;
		data[len++] = pBuf[byTemp];
		data[len++] = dt_double_long_unsigned;
		dwDD = MDW(pBuf[byTemp + 4], pBuf[byTemp + 3], pBuf[byTemp + 2], pBuf[byTemp + 1]);
		dwDD = DWBcd2Bin(dwDD);
		len += gdw698Buf_double_long_unsigned(&data[len], &dwDD, TD21);
		data[len++] = dt_long_unsigned;
		wMinute = MW(pBuf[byTemp + 6], pBuf[byTemp + 5]);
		wMinute = WBcd2Bin(wMinute);
		len += gdw698Buf_long_unsigned(&data[len], (uint16*)&wMinute, TD21);
	}
	if (wNo == 0)
		dataid = 0x06E80101;
	else
		dataid = 0x05E80001;
	db_WriteRecordData(wMPNo, dataid, pPara->dwDataSaveTime, data, (uint16)len);
}

static void _Rx_LoadIdentification_Ex(TMasterFramePara* pPara, uint16 wMPNo, uint8* pBuf, uint8 byLen)
{//分钟冻结负荷辨识数据接收
	uint8 byI, byCheckSum = 0;
	uint8 data[256] = { 0 };
	uint32 len = 0, dwCurvLen = 0;

	//1、开始标识判断
	if ((pBuf[0] != 0xA0) || (pBuf[1] != 0xA0))
		return;
	dwCurvLen = pBuf[2];
	if (dwCurvLen > byLen)
		return;
	//2、计算校验
	for (byI = 0; byI < (BYTE)(dwCurvLen + 3); byI++)
	{
		byCheckSum += pBuf[byI];
	}
	if (byCheckSum != pBuf[byI])
		return;
	//3、结束符
	if (pBuf[byI + 1] != 0xE5)
		return;

	data[len++] = dt_octet_str;
	len += gdw698Buf_Num(&data[len], &dwCurvLen, TD21);
	memcpy(&data[len], &pBuf[3], dwCurvLen);//包含数据长度
	len += dwCurvLen;
	db_WriteRecordData(wMPNo, pPara->dwMainOad, pPara->dwDataSaveTime, data, (uint16)len);
}

static void _Rx_MonXL07(TMasterFramePara *pPara,uint16 wMPNo,uint16 wNo,uint8 *pBuf,uint8 byLen)
{
	uint8 byNo;
	uint32 len = 0,dwValue = 0;
	uint8 data[100] = {0};
	DATETIME_S dtime;
	int32 ldata=0;
	TXL XL;
	BOOL bSignbit = FALSE;

	data[len++] = dt_array;
	data[len++] = min((byLen/8),5);
	for(byNo=0;(byNo<(byLen/8))&&(byNo<5);byNo++)
	{
		data[len++] = dt_structure;
		data[len++] = 2;
		if((wNo == 10) || (wNo == 15))//只有无功有符号
		{
			if((pBuf[2]&0x80)==0x80)//1: 组合无功最大需量的最高位是符号位，0正1负。取值范围：0.0000～79.0000。
			{
				bSignbit = TRUE;
				pBuf[2]&=0x7F;
				dwValue = MDW(0,pBuf[2],pBuf[1],pBuf[0]);
			}
			else
			{
				bSignbit = FALSE;
				dwValue = MDW(0,pBuf[2],pBuf[1],pBuf[0]);
			}
		}
		else
		{
			bSignbit = FALSE;
			dwValue = MDW(0,pBuf[2],pBuf[1],pBuf[0]);
		}
		if(IsBCD(dwValue))
		{
			dwValue = DWBcd2Bin(dwValue);
			if(bSignbit)
			{
				ldata = (int32)(0-dwValue);
				dwValue = (uint32)ldata;
			}
			XL.Time.wYear= Bcd2Bin((uint8)(pBuf[7]))+2000;
			XL.Time.Mon = Bcd2Bin((uint8)(pBuf[6]));
			XL.Time.Day = Bcd2Bin((uint8)(pBuf[5]));
			XL.Time.Hour= Bcd2Bin((uint8)(pBuf[4]));
			XL.Time.Min = Bcd2Bin((uint8)(pBuf[3]));
			XL.Time.Sec = 0;
			XL.Time.wMSec = 0;
			XL.dwValue=dwValue;
			WriteMonXL((byNo+wNo),&XL);

			if((wNo == 10) || (wNo == 15))
			{
				data[len++] = dt_double_long;
				len	+= gdw698Buf_double_long(&data[len],(int32*)&dwValue,TD21);
			}
			else
			{
				data[len++] = dt_double_long_unsigned;
				len	+= gdw698Buf_double_long_unsigned(&data[len],&dwValue,TD21);
			}
			data[len++] =  dt_datetime_s;
			dtime.year  =  XL.Time.wYear;
			dtime.month =  XL.Time.Mon;
			dtime.day   =  XL.Time.Day;
			dtime.hour  =  XL.Time.Hour;
			dtime.minute = XL.Time.Min;
			dtime.second = 0;
		    len	+= gdw698buf_DATETIME_S(&data[len],&dtime,TD21);
		}
		else
		{
			data[len++] = dt_null;
			data[len++] = dt_null;
		}
		//指向下一数据块
		pBuf += 8;
	}
	db_WriteRecordData(wMPNo,(pPara->dwMainOad&0xFFFFFF00)+1,pPara->dwDataSaveTime,data,(uint16)len);
}

static void _Rx_CurveGap(TMasterFramePara *pPara,uint16 wMPNo,uint8 *pBuf,uint8 byLen)
{
	uint32 dwGap;
	uint16 wGapMin;
	uint8  byClass,i;
	uint8  Data[8];
	uint8  dataLen=0;

	if(byLen != 2)
		return;
	if(wMPNo >= CSG_MAX_MP_NUM)
		return;

	dwGap = MDW(0,0,pBuf[1],pBuf[0]);
	dwGap = DWBcd2Bin(dwGap);
	wGapMin = (uint16)dwGap;
	if(wGapMin == 0)
		return;

	byClass = 0;
	for(i=0; i<ArraySize(g_LoadGapMap); i++)
	{
		if(g_LoadGapMap[i].dwGapDI == pPara->dwMainOad)
		{
			byClass = g_LoadGapMap[i].byGapClass;
			break;
		}
	}
	if(byClass == 0)
		return;

	g_loadGapMin[wMPNo][byClass]   	= wGapMin;
	g_loadGapValid[wMPNo]         	|= (1<<byClass);
	g_loadGapUpdateYM[wMPNo][byClass] = LoadGapMonthOf(GetSec());
	g_loadGapDbInvalid[wMPNo] &= (uint16)~(1<<byClass);
	//Trace("GAPUPD mp=%d class=%d min=%u",wMPNo,byClass,wGapMin);
	ClearFlagEx(LoadGapFlagOf(byClass), pPara->cj_Flags);

	Data[dataLen++] = dt_long_unsigned;
	dataLen += gdw698Buf_long_unsigned(&Data[dataLen],&wGapMin,TD21);
	db_WriteRecordData(wMPNo,pPara->dwMainOad,pPara->dwDataSaveTime,Data,dataLen);
}

// 获取0x610曲线数据单个时间点的数据字节数
static uint8 _GetCurveDataSize(uint32 dwType)
{
	uint16 size = sys_afn0d_GetDataIdSize(dwType);
	if(size == 0 || size > 100)
		return 0;
	return (uint8)size;
}

// 曲线记录中数值元素的编码长度
static uint16 _CurveValueLen(uint8 *buf,uint16 len)
{
	uint16 size;

	if(!len)
		return 0;
	switch(buf[0])
	{
	case dt_null: size = 1; break;
	case dt_double_long: case dt_double_long_unsigned: size = 5; break;
	case dt_long: case dt_long_unsigned: size = 3; break;
	case dt_Integer: case dt_unsigned: size = 2; break;
	case dt_long64: case dt_long64_unsigned: size = 9; break;
	default: return 0;
	}
	return size<=len ? size : 0;
}

/* 任务DI映射到完整记录的存储DI；是否有效由请求字段和表类型共同决定。
 * CCO仅支持现有的块请求及零线电流请求。 */
typedef struct {
    uint32 storageId;        /* 完整记录使用的存储DI */
    uint32 firstSubId;       /* 首个子项DI，后续子项连续编号；为0表示不匹配子项 */
    uint8 elementCount;     /* 存储记录的元素总数，包含空值占位 */
} TCurveFieldRule;

typedef struct {
    uint32 storageId;        /* 本次校验对应的存储DI */
    uint8 elementCount;     /* 完整记录应包含的元素总数 */
    uint16 requiredMask;    /* 请求子项对应的必需字段；块请求默认全部必需 */
} TCurveCheckInfo;

static const TCurveFieldRule g_curveFieldRules[] = {
    {0x061001FF,0x06100101,3}, /* 电压：A相、B相、C相。 */
    {0x061002FF,0x06100201,3}, /* 电流：A相、B相、C相。 */
    {0x061003FF,0x06100300,4}, /* 有功功率：总、A相、B相、C相。 */
    {0x061004FF,0x06100400,4}, /* 无功功率：总、A相、B相、C相。 */
    {0x061005FF,0x06100500,4}, /* 功率因数：总、A相、B相、C相。 */
    {0x061006FF,0x06100601,4}, /* 正向有功、反向有功、正向无功、反向无功电能。 */
    {0x061007FF,0x06100701,4}, /* 四个象限的无功电能。 */
    {0x061008FF,0x06100801,2}, /* 有功需量、无功需量。 */
    {0x06100CFF,0x06100C01,4},
    {0x06100DFF,0x06100D01,4},
    {0x06100EFF,0x06100E01,4},
    {0x061030FF,0x06103001,2},
    {0x061201FF,0,3},
    {0x061202FF,0,3},
    {0x061203FF,0,4},
    {0x061204FF,0,4},
    {0x061205FF,0,4},
    {0x061206FF,0,4},
    {0x061207FF,0,4},
    {0x061208FF,0,2},
    {0x06120900,0,3} /* 解析后存储零线电流及两个空值占位。 */
};

static BOOL _GetCurveCheckInfo(uint32 originalId,TCurveCheckInfo *info)
{
    uint8 i;
    const TCurveFieldRule *rule;

    for(i=0; i<ArraySize(g_curveFieldRules); i++)
    {
        rule = &g_curveFieldRules[i];
        if(originalId != rule->storageId &&
            !(rule->firstSubId && originalId>=rule->firstSubId
              && originalId-rule->firstSubId<rule->elementCount))
            continue;
        info->storageId = rule->storageId;
        info->elementCount = rule->elementCount;
        info->requiredMask = originalId==rule->storageId ?
            (uint16)((1U<<rule->elementCount)-1) :
            (uint16)(1U<<(originalId-rule->firstSubId));
        return TRUE;
    }
    return FALSE;
}

BOOL M645_IsCurveCheckSupported(uint32 originalId)
{
    TCurveCheckInfo info;

    return _GetCurveCheckInfo(originalId,&info);
}

/* 检查编码及请求字段；单相块只豁免B、C相，零线记录尾部为存储占位。 */
static BOOL _CurveDataValid(uint16 mpno,uint32 id,uint8 *buf,uint16 len)
{
    uint16 offset,size,requiredMask;
    uint8 i,n;
    TCurveCheckInfo info;
    CSG_METER_T *meter = pGetMeter(mpno);
    BOOL supported;

    if(!len || !meter)
        return FALSE;
    supported = _GetCurveCheckInfo(id,&info);
    if(buf[0]!=dt_array && buf[0]!=dt_structure)
        return !supported && _CurveValueLen(buf,len)==len && buf[0]!=dt_null;
    if(len<2 || !buf[1] || buf[1]>16)
        return FALSE;
    n = buf[1];
    if(supported)
    {
        if(n != info.elementCount)
            return FALSE;
        requiredMask = info.requiredMask;
        if(id==0x06120900)
            requiredMask = 1; /* 零线电流及两个空占位。 */
        else if(meter->cfg.basic.ntype==1 && (id&0xFF)==0xFF)
        {
            switch(id)
            {
            case 0x061001FF: case 0x061002FF:
            case 0x061201FF: case 0x061202FF:
                requiredMask = 1; /* A相必须有效。 */
                break;
            case 0x061003FF: case 0x061004FF: case 0x061005FF:
            case 0x061203FF: case 0x061204FF: case 0x061205FF:
                requiredMask = 3; /* 总值和A相必须有效。 */
                break;
            default:
                break; /* 电能方向、象限和需量不属于相别豁免。 */
            }
        }
    }
    else
    {
        /* 对规则表未覆盖的其他既有曲线格式，保留原有校验方式。 */
        requiredMask = (id&0xFF)==0xFF ? (uint16)((1UL<<n)-1) : 1;
    }
    offset = 2;
    for(i=0; i<n; i++)
    {
        size = _CurveValueLen(buf+offset,(uint16)(len-offset));
        if(!size)
            return FALSE;
        if((requiredMask & (1U<<i)) && buf[offset]==dt_null)
            return FALSE;
        offset += size;
    }
    return offset==len;
}

// 每次只检索一个冻结时间点，核对表号、地址、DI和冻结时间
static BOOL _ReadCurvePoint(uint16 mpno,uint32 id,uint32 time,uint8 *out,uint16 *outLen)
{
	DBC_READRECORDBEGIN_T req;
	DBC_READRECORDBEGIN_RESP_T *begin;
	DBC_READRECORDSTEP_T *step;
	DBC_RECORD_RESP_T *record;
	CSG_METER_T *meter = pGetMeter(mpno);
	uint8 buf[2048],rc;
	uint16 len = sizeof(buf),offset,n,i,size,total,count;
	char handle[20] = {0};
	BOOL found = FALSE;

	if(!meter)
	{
		return FALSE;
	}
	memset(&req,0,sizeof(req));
	req.metid = mpno;
	req.afn = 0x0D;
	req.choice = 2;
	req.order = 0;
	req.tm_from = time*60;
	req.tm_to = (time+1)*60;
	req.idnum = 1;
	req.dataids[0] = id;
	rc = dataCenter_ReadRecordBegin(&req,buf,&len);
	if(rc!=DBC_ERR_SUCCESS && rc!=DBC_ERR_BREAK)
	{
		return FALSE;
	}
	offset = sizeof(DBC_READRECORDBEGIN_RESP_T)-sizeof(DBC_RECORD_RESP_T);
	if(len<offset)
	{
		return FALSE;
	}
	begin = (DBC_READRECORDBEGIN_RESP_T *)buf;
	memcpy(handle,begin->dbhandle,sizeof(handle));
	handle[sizeof(handle)-1] = 0;
	total = begin->recordcount;
	count = begin->currentnum;
	n = begin->arrynum;
	if(rc!=DBC_ERR_SUCCESS || count>total || n>count)
	{
		goto done;
	}
	for(; ; )
	{
		for(i = 0; i<n; i++)
		{
			if((uint32)offset+sizeof(DBC_RECORD_RESP_T)-1>len)
			{
				goto done;
			}
			record = (DBC_RECORD_RESP_T *)(buf+offset);
			size = record->datalen ? record->datalen : 1;
			if((uint32)offset+sizeof(DBC_RECORD_RESP_T)-1+size>len)
			{
				goto done;
			}
			if(record->metid==mpno && record->dataid==id && record->frozentime==time*60 && memcmp(record->crcaux,meter->cfg.basic.addr.szaddr,6)==0 && record->datalen && record->datalen<=*outLen)
			{
				memcpy(out,record->databuf,record->datalen);
				*outLen = record->datalen;
				found = TRUE;
				goto done;
			}
			offset+=(uint16)(sizeof(DBC_RECORD_RESP_T)-1+size);
		}
		if(count>=total || !handle[0])
		{
			break;
		}
		len = sizeof(buf);
		rc = dataCenter_ReadRecordStep(handle,buf,&len);
		if(rc!=DBC_ERR_SUCCESS || len<sizeof(uint16))
		{
			goto done;
		}
		step = (DBC_READRECORDSTEP_T *)buf;
		n = step->arrynum;
		if(!n || n>total-count)
		{
			goto done;
		}
		count+=n;
		offset = sizeof(uint16);
	}
done:
	if(handle[0])
		dataCenter_ReadRecordEnd(handle,NULL,0);
	return found;
}
/* 每个存储DI只打开一次范围查询，分页检查所需采样点。
 * 返回值表示时间点是否齐全；各请求DI的字段有效性通过valid数组返回。
 * 调用方已校验时间范围、点数、间隔和表计档案。 */
static BOOL _CheckCurveStoredRange(uint16 mpno,uint32 storageId,
    const uint32 *ids,uint8 num,const TCurveCheckRange *range,uint8 *valid)
{
    DBC_READRECORDBEGIN_T request;
    DBC_READRECORDBEGIN_RESP_T *firstPage;
    DBC_RECORD_RESP_T *record;
    CSG_METER_T *meter = pGetMeter(mpno);
    TCurveCheckInfo checkInfo;
    uint8 buffer[2048],readResult,*seenPoints;
    uint8 idIndex;
    uint16 bufferLength,recordOffset,payloadSize;
    uint16 pageRecordCount,recordIndex,totalRecordCount,readRecordCount;
    uint16 matchedPointCount = 0;
    uint32 timeOffset,pointIndex;
    char queryHandle[20] = {0};
    BOOL complete = FALSE;

    /* 1、分配本次查询的去重位图，并设置查询范围。
     * 位图只在本函数内使用，不保存跨轮次的采集状态。 */
    seenPoints = (uint8*)malloc((range->pointCount + 7U) / 8);
    if(!seenPoints)
    {
        return FALSE;
    }
    memset(seenPoints,0,(range->pointCount + 7U) / 8);
    memset(&request,0,sizeof(request));
    request.metid = mpno;
    request.afn = 0x0D;
    request.choice = 2;
    request.tm_from = range->startTimeMin * 60;
    request.tm_to = (range->startTimeMin + (uint32)(range->pointCount-1) * range->intervalMin) * 60 + 1;
    request.idnum = 1;
    request.dataids[0] = storageId;

    /* 2、打开查询，读取第一页的句柄和记录数量。 */
    bufferLength = sizeof(buffer);
    readResult = dataCenter_ReadRecordBegin(&request,buffer,&bufferLength);
    recordOffset = sizeof(DBC_READRECORDBEGIN_RESP_T)-sizeof(DBC_RECORD_RESP_T);
    if((readResult!=DBC_ERR_SUCCESS && readResult!=DBC_ERR_BREAK) || bufferLength<recordOffset)
    {
        goto cleanup;
    }
    firstPage = (DBC_READRECORDBEGIN_RESP_T *)buffer;
    memcpy(queryHandle,firstPage->dbhandle,sizeof(queryHandle));
    queryHandle[sizeof(queryHandle)-1] = 0;
    totalRecordCount = firstPage->recordcount;
    readRecordCount = firstPage->currentnum;
    pageRecordCount = firstPage->arrynum;
    /* 即使返回BREAK，已取得的句柄也必须在退出时关闭。 */
    if(readResult!=DBC_ERR_SUCCESS || readRecordCount>totalRecordCount || pageRecordCount>readRecordCount)
    {
        goto cleanup;
    }

    for(;;)
    {
        /* 3、遍历当前页：先检查记录边界，再筛选本表、本DI的数据。 */
        for(recordIndex=0; recordIndex<pageRecordCount; recordIndex++)
        {
            if((uint32)recordOffset+sizeof(DBC_RECORD_RESP_T)-1>bufferLength)
            {
                goto cleanup;
            }
            record = (DBC_RECORD_RESP_T *)(buffer+recordOffset);
            payloadSize = record->datalen ? record->datalen : 1;
            if((uint32)recordOffset+sizeof(DBC_RECORD_RESP_T)-1+payloadSize>bufferLength)
            {
                goto cleanup;
            }
            recordOffset += (uint16)(sizeof(DBC_RECORD_RESP_T)-1+payloadSize);

            if(record->metid!=mpno || record->dataid!=storageId ||
                memcmp(record->crcaux,meter->cfg.basic.addr.szaddr,6)!=0)
            {
                continue;
            }
            if(!record->datalen || record->datalen>50 ||
                record->frozentime<request.tm_from || record->frozentime>=request.tm_to)
            {
                continue;
            }

            /* 4、定位要求的采样点；非采样时刻跳过，重复记录只检查第一次。 */
            timeOffset = record->frozentime - request.tm_from;
            pointIndex = 0;
            if(range->pointCount>1)
            {
                if(timeOffset % (range->intervalMin * 60))
                {
                    continue;
                }
                pointIndex = timeOffset / (range->intervalMin * 60);
            }
            if(seenPoints[pointIndex >> 3] & (1 << (pointIndex & 7)))
            {
                continue;
            }
            seenPoints[pointIndex >> 3] |= (uint8)(1 << (pointIndex & 7));
            matchedPointCount++;

            /* 5、同一存储记录可对应多个请求子项，分别检查其必需字段。
             * 字段无效只清除对应DI的valid，不改变已找到的时间点数量。 */
            for(idIndex=0; idIndex<num; idIndex++)
            {
                if(!valid[idIndex])
                {
                    continue;
                }
                if(!_GetCurveCheckInfo(ids[idIndex],&checkInfo) || checkInfo.storageId!=storageId)
                {
                    continue;
                }
                if(!_CurveDataValid(mpno,ids[idIndex],record->databuf,record->datalen))
                {
                    valid[idIndex] = FALSE;
                }
            }
        }

        /* 6、当前页处理完毕：点数齐全则结束，否则继续读取下一页。 */
        if(matchedPointCount==range->pointCount)
        {
            complete = TRUE;
            break;
        }
        if(readRecordCount>=totalRecordCount || !queryHandle[0])
        {
            break;
        }
        bufferLength = sizeof(buffer);
        readResult = dataCenter_ReadRecordStep(queryHandle,buffer,&bufferLength);
        if(readResult!=DBC_ERR_SUCCESS || bufferLength<sizeof(uint16))
        {
            goto cleanup;
        }
        pageRecordCount = ((DBC_READRECORDSTEP_T *)buffer)->arrynum;
        if(!pageRecordCount || pageRecordCount>totalRecordCount-readRecordCount)
        {
            goto cleanup;
        }
        readRecordCount += pageRecordCount;
        recordOffset = sizeof(uint16);
    }

cleanup:
    /* 所有打开查询后的退出路径，都在这里关闭句柄并释放位图。 */
    if(queryHandle[0])
    {
        dataCenter_ReadRecordEnd(queryHandle,NULL,0);
    }
    free(seenPoints);
    return complete;
}

void M645_CheckCurveRange(uint16 mpno,const uint32 *originalIds,uint8 num,
    const TCurveCheckRange *range,uint8 *valid)
{
    uint8 i,j;
    uint64 lastTime;
    TCurveCheckInfo info,other;
    CSG_METER_T *meter;

    if(!valid)
        return;
    memset(valid,0,num);
    if(!originalIds || !range || !range->pointCount)
        return;
    if(range->pointCount>1 && !range->intervalMin)
        return;
    lastTime = (uint64)range->startTimeMin
        + (uint64)(range->pointCount-1)*range->intervalMin;
    if(lastTime > 0xFFFFFFFFUL/60)
        return;
    meter = pGetMeter(mpno);
    if(!meter)
        return;
    for(i=0; i<num; i++)
        valid[i] = (uint8)_GetCurveCheckInfo(originalIds[i],&info);

    /* 相别、方向等子项共用存储DI，一次读取后校验记录结构及时间点是否齐全。 */
    for(i=0; i<num; i++)
    {
        if(!_GetCurveCheckInfo(originalIds[i],&info))
            continue;
        for(j=0; j<i; j++)
            if(_GetCurveCheckInfo(originalIds[j],&other)
                && other.storageId==info.storageId)
                break;
        if(j<i)
            continue;
        if(!_CheckCurveStoredRange(mpno,info.storageId,originalIds,num,range,valid))
        {
            /* 缺点、查询失败或分页异常时，同一存储DI的各子项均不能判为齐全。 */
            for(j=i; j<num; j++)
                if(_GetCurveCheckInfo(originalIds[j],&other) && other.storageId==info.storageId)
                    valid[j] = FALSE;
        }
    }
}

static void _SaveCurveRecord(uint16 mpno,uint32 requestId,uint32 storageId,uint32 time,uint8 *buf,uint16 len,BOOL *valid)
{
	BOOL saved = db_WriteRecordData(mpno,storageId,time,buf,len);
	if(!saved || !_CurveDataValid(mpno,requestId,buf,len))
		*valid = FALSE;
}

// 正反向按同一冻结时间合并，保留另一方向已有有效值
static BOOL _SaveCurveEnergy(uint16 mpno,uint32 id,uint32 time,uint8 *value,uint16 valueLen,BOOL *valid)
{
	uint8 old[50],data[50],i,direction = (uint8)(id&0xFF);
	uint16 oldLen = sizeof(old),oldOffset = 2,size,len = 2;
	BOOL haveOld = _ReadCurvePoint(mpno,0x061006FF,time,old,&oldLen);
	BOOL saved;

	if(!haveOld || oldLen<2 || old[0]!=dt_array || old[1]!=4)
		haveOld = FALSE;
	data[0] = dt_array;
	data[1] = 4;
	for(i = 1; i<=4; i++)
	{
		size = haveOld ? _CurveValueLen(old+oldOffset,(uint16)(oldLen-oldOffset)) : 0;
		if(!size)
			haveOld = FALSE;
		if(i==direction && valueLen && value[0]!=dt_null)
		{
			memcpy(data+len,value,valueLen);
			len+=valueLen;
		}
		else if(haveOld)
		{
			memcpy(data+len,old+oldOffset,size);
			len+=size;
		}
		else
			data[len++] = dt_null;
		if(haveOld)
			oldOffset+=size;
	}
	saved = db_WriteRecordData(mpno,0x061006FF,time,data,len);
	if(!saved || !valueLen || value[0]==dt_null ||
        !_CurveDataValid(mpno,id,data,len))
		*valid = FALSE;
	return saved && _CurveDataValid(mpno,0x061006FF,data,len);
}

/* 校验负荷曲线响应的起始时间、返回点数及允许偏移时的时间范围。 */
static BOOL _CurveTimeValid(uint32 reqTime,uint16 taskGapMin,uint8 taskPointNum,uint32 dataTime,uint16 meterGapMin,uint8 rxPointNum)
{
	uint64 reqEnd, dataEnd;
	uint32 reqPointNum;

	if(rxPointNum == 0)
		return FALSE;

	/* 补采或单点任务可能未设置间隔；起始时间一致时按以下条件校验点数。 */
	if(dataTime == reqTime)
	{
		if((taskGapMin == 0) || (taskPointNum == 0))
			return TRUE;

		if(meterGapMin > taskGapMin)
		{
			reqPointNum = ((uint32)taskGapMin * taskPointNum) / meterGapMin;
			if(reqPointNum == 0)
				reqPointNum = 1;
			return rxPointNum <= reqPointNum;
		}
		return rxPointNum <= taskPointNum;
	}

	/* 仅在任务间隔有效、任务为多点且表计间隔大于任务间隔时，允许起始时间偏移。 */
	if((taskGapMin == 0) || (taskPointNum <= 1) ||
		(meterGapMin <= taskGapMin))
		return FALSE;

	reqPointNum = ((uint32)taskGapMin * taskPointNum) / meterGapMin;
	/* 与发送端至少请求一个点的处理保持一致，仍需校验返回数据是否位于任务时间窗口内。 */
	if(reqPointNum == 0)
		reqPointNum = 1;
	if(rxPointNum > reqPointNum)
		return FALSE;

	reqEnd = (uint64)reqTime + (uint64)taskGapMin * taskPointNum;
	dataEnd = (uint64)dataTime + (uint64)(rxPointNum - 1) * meterGapMin;

	return ((uint64)dataTime >= reqTime) && (dataEnd < reqEnd);
}

/* 推进0610单点拆帧：未结束时重新置位采集标志，结束时恢复窗口起始时间并清除拆帧状态。 */
static void _CurveSplit0610Next(TMasterFramePara *pPara)
{
	TMDLT645 *pApp=(TMDLT645 *)pPara->App;

	if(pApp->curveSplitMode != 1)
		return;
	if((uint8)(pApp->curveSplitIndex + 1) < pApp->curveSplitTotal)
	{
		pApp->curveSplitIndex++;
		SetFlagEx(pApp->curveSplitFlag,pPara->cj_Flags);
	}
	else
	{
		pPara->dwDataSaveTime = pApp->curveSplitBaseTime;
		pApp->curveSplitMode = 0;
		pApp->curveSplitIndex = 0;
	}
}

static uint8 _DecodeCurvePoints(TMasterFramePara *pPara,uint16 wMPNo,uint8 *pInBuf,uint8 byLen,BOOL *segmentValid)
{
uint8 pointSize = 0, totalPoints = 0, pt = 0;
uint8 *pData = NULL, *pCur = NULL;
TMDLT645 *pApp=(TMDLT645 *)pPara->App;
uint8 Data[50]={0},dataLen;
uint16 wTmp,i,Num=3;
uint32 dwType,dwTmp,data_time;
uint8 *pBuf=pInBuf,*pBuf2=NULL;
int32 nTmp;
short sTmp;
uint64 ndata64;
TTime tTime;
uint16 gapMin = 15;
uint16 taskGapMin;
uint8  gapClass;
BOOL pointValid=TRUE, allPointsValid=TRUE, energyValid=TRUE;

    if(segmentValid)
        *segmentValid = FALSE;
	dwType = pPara->dwMainOad;
	if(byLen < 5)
	{
		return 0;
	}
	tTime.wYear = (uint16)(2000+Bcd2Bin(pBuf[4]));
	tTime.Mon = Bcd2Bin(pBuf[3]);
	tTime.Day = Bcd2Bin(pBuf[2]);
	tTime.Hour= Bcd2Bin(pBuf[1]);
	tTime.Min = Bcd2Bin(pBuf[0]);
	tTime.Sec = 0;
	tTime.wMSec = 0;
	data_time = Time2Min(&tTime);
	if (HIWORD(dwType) == 0x0610)
	{
		gapClass  = LoadGapClassOf(dwType);
		if(gapClass && (g_loadGapValid[wMPNo] & (1<<gapClass)) && g_loadGapMin[wMPNo][gapClass])
		{
			gapMin = g_loadGapMin[wMPNo][gapClass];
		}
	}
	else if((HIWORD(dwType) == 0x0612) && pPara->dwMpCjInterval)
	{
		gapMin = (uint16)(pPara->dwMpCjInterval/60);
	}

	pointSize = _GetCurveDataSize(pPara->dwMainOad);
	if(pointSize == 0)
	{
		return 0;
	}
	if((byLen - 5) % pointSize)
	{
		return 0;
	}
	totalPoints = (byLen - 5) / pointSize;
	if(totalPoints == 0)
	{
		return 0;
	}

	taskGapMin = (uint16)(pPara->dwMpCjInterval/60);
	if(pApp->curveSplitMode==1)
	{
		if(HIWORD(dwType)!=0x0610 || pApp->curveSplitDataId!=dwType ||
			pApp->curveSplitMpNo!=wMPNo || pApp->curveSplitTaskTime!=pPara->dwTaskTime ||
			pApp->curveSplitIndex>=pApp->curveSplitTotal || totalPoints!=1 ||
			data_time!=pApp->curveSplitBaseTime+(uint32)pApp->curveSplitIndex*taskGapMin)
			return 0;
	}
	if(!_CurveTimeValid(pPara->dwDataSaveTime,taskGapMin,pPara->byMpPointNum,data_time,gapMin,totalPoints))
	{
		return 0;
	}

	pBuf += 5;
	pData = pBuf;

	for(pt = 0; pt < totalPoints; pt++)
	{
		pCur = pData + pt * pointSize;
        pointValid = TRUE;

		switch(dwType)
		{
		case 0x06100101: //电压
			Num = 1;
			Data[0] = dt_array;
			Data[1] = max(3,Num);
			dataLen	= 2;
			for(i=0;i<Num;i++)
			{
				wTmp	= MW(pCur[i*2+1],pCur[i*2]);
				if(IsBCD(wTmp))
				{
					Data[dataLen++] = dt_long_unsigned;
					wTmp	= (WBcd2Bin(wTmp));
					dataLen	+= gdw698Buf_long_unsigned(&Data[dataLen],&wTmp,TD21);
				}
				else
					Data[dataLen++] = dt_null;
			}
			for(i=Num;i<3;i++)
				Data[dataLen++] = dt_null;
			_SaveCurveRecord(wMPNo,dwType,pPara->dwMainOad|0x000000FF,data_time+pt*gapMin,&Data[0], dataLen,&pointValid);
			break;
		case 0x061001FF:
		case 0x061101FF:
		case 0x06120101:
		case 0x061201FF:
			Num = pointSize/2;
			if(Num>3)
				return 0;
			Data[0] = dt_array;
			Data[1] = max(3,Num);
			dataLen	= 2;
			for(i=0;i<Num;i++)
			{
				wTmp	= MW(pCur[i*2+1],pCur[i*2]);
				if(IsBCD(wTmp))
				{
					Data[dataLen++] = dt_long_unsigned;
					wTmp	= (WBcd2Bin(wTmp));
					dataLen	+= gdw698Buf_long_unsigned(&Data[dataLen],&wTmp,TD21);
				}
				else
					Data[dataLen++] = dt_null;
			}
			for(i=Num;i<3;i++)
				Data[dataLen++] = dt_null;
			_SaveCurveRecord(wMPNo,dwType,pPara->dwMainOad,data_time+pt*gapMin,&Data[0], dataLen,&pointValid);
			break;
		case 0x06100201: //电流
			Num = 1;
			Data[0] = dt_array;
			Data[1] = max(3,Num);
			dataLen = 2;
			for(i=0;i<Num;i++)
			{
				dwTmp	= MDW(0,(uint8)(pCur[i*3+2]&0x7f),pCur[i*3+1],pCur[i*3]);
				if(IsBCD(dwTmp))
				{
					Data[dataLen++] = dt_double_long;
					nTmp = (int32)DWBcd2Bin(dwTmp);
					if((pCur[i*3+2]&0x80)==0x80)
					{
						nTmp = 0-nTmp;
					}
					dataLen	+= (uint8)gdw698Buf_double_long(&Data[dataLen],(int32*)&nTmp,TD21);
				}
				else
					Data[dataLen++] = dt_null;
			}
			for(i=Num;i<3;i++)
				Data[dataLen++] = dt_null;
			_SaveCurveRecord(wMPNo,dwType,pPara->dwMainOad|0x000000FF,data_time+pt*gapMin,&Data[0], dataLen,&pointValid);
			break;
		case 0x061002FF:
		case 0x061102FF:
		case 0x06120201:
		case 0x061202FF:
		case 0x06120900:
			Num = pointSize/3;
			if(Num>3)
				return 0;
			Data[0] = dt_array;
			Data[1] = max(3,Num);
			dataLen = 2;
			for(i=0;i<Num;i++)
			{
				dwTmp	= MDW(0,(uint8)(pCur[i*3+2]&0x7f),pCur[i*3+1],pCur[i*3]);
				if(IsBCD(dwTmp))
				{
					Data[dataLen++] = dt_double_long;
					nTmp = (int32)DWBcd2Bin(dwTmp);
					if((pCur[i*3+2]&0x80)==0x80)
					{
						nTmp = 0-nTmp;
					}
					dataLen	+= (uint8)gdw698Buf_double_long(&Data[dataLen],(int32*)&nTmp,TD21);
				}
				else
					Data[dataLen++] = dt_null;
			}
			for(i=Num;i<3;i++)
				Data[dataLen++] = dt_null;
			_SaveCurveRecord(wMPNo,dwType,pPara->dwMainOad,data_time+pt*gapMin,&Data[0], dataLen,&pointValid);
			break;
		case 0x06100300: //功率
			Data[0] = dt_array;
			Data[1] = 4;
			dataLen = 2;
			dwTmp	= MDW(0,(uint8)(pCur[2]&0x7f),pCur[1],pCur[0]);
			if(IsBCD(dwTmp))
			{
				Data[dataLen++] = dt_double_long;
				nTmp = (int32)DWBcd2Bin(dwTmp);
				if((pCur[2]&0x80)==0x80)
				{
					nTmp = 0-nTmp;
				}
				dataLen	+= gdw698Buf_double_long(&Data[dataLen],(int32*)&nTmp,TD21);
				Data[dataLen++] = dt_double_long;
				dataLen	+= gdw698Buf_double_long(&Data[dataLen],(int32*)&nTmp,TD21);
			}
			else
			{
				Data[dataLen++] = dt_null;
				Data[dataLen++] = dt_null;
			}
			Data[dataLen++] = dt_null;
			Data[dataLen++] = dt_null;
			_SaveCurveRecord(wMPNo,dwType,pPara->dwMainOad|0x000000FF,data_time+pt*gapMin,&Data[0], dataLen,&pointValid);
			break;
		case 0x06100400: //功率
			Data[0] = dt_array;
			Data[1] = 4;
			dataLen = 2;
			dwTmp	= MDW(0,(uint8)(pCur[2]&0x7f),pCur[1],pCur[0]);
			if(IsBCD(dwTmp))
			{
				Data[dataLen++] = dt_double_long;
				nTmp = (int32)DWBcd2Bin(dwTmp);
				if((pCur[2]&0x80)==0x80)
				{
					nTmp = 0-nTmp;
				}
				dataLen	+= gdw698Buf_double_long(&Data[dataLen],(int32*)&nTmp,TD21);
				Data[dataLen++] = dt_double_long;
				dataLen	+= gdw698Buf_double_long(&Data[dataLen],(int32*)&nTmp,TD21);
			}
			else
			{
				Data[dataLen++] = dt_null;
				Data[dataLen++] = dt_null;
			}
			Data[dataLen++] = dt_null;
			Data[dataLen++] = dt_null;
			_SaveCurveRecord(wMPNo,dwType,pPara->dwMainOad,data_time+pt*gapMin,&Data[0], dataLen,&pointValid);
			break;
		case 0x061003FF: //有功功率
		case 0x061103FF:
		case 0x061203FF:
			Num = pointSize/3;
			if(Num>4)
				return 0;
			Data[0] = dt_array;
			Data[1] = max(4,Num);
			dataLen = 2;
			for(i=0;i<Num;i++)
			{
				dwTmp	= MDW(0,(uint8)(pCur[3*i+2]&0x7f),pCur[3*i+1],pCur[3*i]);
				if(IsBCD(dwTmp))
				{
					Data[dataLen++] = dt_double_long;
					nTmp = (int32)DWBcd2Bin(dwTmp);
					if((pCur[3*i+2]&0x80)==0x80)
					{
						nTmp = 0-nTmp;
					}
					dataLen	+= gdw698Buf_double_long(&Data[dataLen],(int32*)&nTmp,TD21);
				}
				else
				{
					Data[dataLen++] = dt_null;
				}
			}
			for(i=Num;i<4;i++)
				Data[dataLen++] = dt_null;
			_SaveCurveRecord(wMPNo,dwType,pPara->dwMainOad,data_time+pt*gapMin,&Data[0], dataLen,&pointValid);
			break;
		case 0x061004FF: //无功功率
		case 0x061104FF:
		case 0x061204FF:
			Num = pointSize/3;
			if(Num>4)
				return 0;
			Data[0] = dt_array;
			Data[1] = max(4,Num);
			dataLen = 2;
			for(i=0;i<Num;i++)
			{
				dwTmp	= MDW(0,(uint8)(pCur[3*i+2]&0x7f),pCur[3*i+1],pCur[3*i]);
				if(IsBCD(dwTmp))
				{
					Data[dataLen++] = dt_double_long;
					nTmp = (int32)DWBcd2Bin(dwTmp);
					if((pCur[3*i+2]&0x80)==0x80)
					{
						nTmp = 0-nTmp;
					}
					dataLen	+= gdw698Buf_double_long(&Data[dataLen],(int32*)&nTmp,TD21);
				}
				else
				{
					Data[dataLen++] = dt_null;
				}
			}
			for(i=Num;i<4;i++)
				Data[dataLen++] = dt_null;
			_SaveCurveRecord(wMPNo,dwType,pPara->dwMainOad,data_time+pt*gapMin,&Data[0], dataLen,&pointValid);
			break;
		case 0x06100500: //功率因素
			Data[0] = dt_array;
			Data[1] = 4;
			dataLen = 2;
			wTmp = MW((uint8)(pCur[1]&0x7f),pCur[0]);
			if(IsBCD(wTmp))
			{
				Data[dataLen++] = dt_long;
				sTmp = (short)WBcd2Bin(wTmp);
				if((pCur[1]&0x80)==0x80)
				{
					sTmp = 0-sTmp;
				}
				dataLen	+= gdw698Buf_long(&Data[dataLen],&sTmp,TD21);
				Data[dataLen++] = dt_long;
				dataLen	+= gdw698Buf_long(&Data[dataLen],&sTmp,TD21);
			}
			else
			{
				Data[dataLen++] = dt_null;
				Data[dataLen++] = dt_null;
			}
			Data[dataLen++] = dt_null;
			Data[dataLen++] = dt_null;
			_SaveCurveRecord(wMPNo,dwType,pPara->dwMainOad|0x000000FF,data_time+pt*gapMin,&Data[0], dataLen,&pointValid);
			break;
		case 0x061005FF: //功率因素
		case 0x061105FF:
		case 0x061205FF:
			Num = pointSize/2;
			if(Num>4)
				return 0;
			Data[0] = dt_array;
			Data[1] = max(4,Num);
			dataLen = 2;
			for(i=0;i<Num;i++)
			{
				wTmp = MW((uint8)(pCur[2*i+1]&0x7f),pCur[2*i]);
				if(IsBCD(wTmp))
				{
					Data[dataLen++] = dt_long;
					sTmp = (short)WBcd2Bin(wTmp);
					if((pCur[2*i+1]&0x80)==0x80)
					{
						sTmp = 0-sTmp;
					}
					dataLen	+= gdw698Buf_long(&Data[dataLen],&sTmp,TD21);
				}
				else
				{
					Data[dataLen++] = dt_null;
				}
			}
			for(i=Num;i<4;i++)
				Data[dataLen++] = dt_null;
			_SaveCurveRecord(wMPNo,dwType,pPara->dwMainOad,data_time+pt*gapMin,&Data[0], dataLen,&pointValid);
			break;
		case 0x061006FF: //电能
		case 0x061206FF:
			Num = pointSize/4;
			if(Num>4)
				return 0;
			Data[0] = dt_array;
			Data[1] = 4;
			dataLen = 2;
			for(i=0;i<Num;i++)
			{
				if(i < 2)
					dwTmp	= MDW(pCur[4*i+3],pCur[4*i+2],pCur[4*i+1],pCur[4*i]);
				else
					dwTmp	= MDW(pCur[4*i+3]&0x7f,pCur[4*i+2],pCur[4*i+1],pCur[4*i]);
				if(IsBCD(dwTmp))
				{
					if(i < 2)
					{
						Data[dataLen++] = dt_double_long_unsigned;
						dwTmp = DWBcd2Bin(dwTmp);
						dataLen	+= gdw698Buf_double_long_unsigned(&Data[dataLen],&dwTmp,TD21);
					}
					else
					{
						Data[dataLen++] = dt_double_long;
						nTmp = (int32)DWBcd2Bin(dwTmp);
						if((pCur[4*i+3]&0x80)==0x80)
						{
							nTmp = 0-nTmp;
						}
						dataLen	+= gdw698Buf_double_long(&Data[dataLen],(int32*)&nTmp,TD21);
					}
				}
				else
				{
					Data[dataLen++] = dt_null;
				}
			}
			for(i=Num;i<4;i++)
				Data[dataLen++] = dt_null;
			_SaveCurveRecord(wMPNo,dwType,pPara->dwMainOad,data_time+pt*gapMin,&Data[0], dataLen,&pointValid);
			break;
		case 0x061007FF: //象限电能
		case 0x061207FF:
			Num = pointSize/4;
			if(Num>4)
				return 0;
			Data[0] = dt_array;
			Data[1] = 4;
			dataLen = 2;
			for(i=0;i<Num;i++)
			{
				dwTmp	= MDW(pCur[4*i+3],pCur[4*i+2],pCur[4*i+1],pCur[4*i]);
				if(IsBCD(dwTmp))
				{
					Data[dataLen++] = dt_double_long_unsigned;
					dwTmp = DWBcd2Bin(dwTmp);
					dataLen	+= gdw698Buf_double_long_unsigned(&Data[dataLen],&dwTmp,TD21);
				}
				else
				{
					Data[dataLen++] = dt_null;
				}
			}
			for(i=Num;i<4;i++)
				Data[dataLen++] = dt_null;
			_SaveCurveRecord(wMPNo,dwType,pPara->dwMainOad,data_time+pt*gapMin,&Data[0], dataLen,&pointValid);
			break;
		case 0x061008FF: //有功无功需量块
		case 0x061208FF:
			Num = pointSize/3;
			if(Num>2)
				return 0;
			Data[0] = dt_array;
			Data[1] = max(2,Num);
			dataLen = 2;
			for(i=0;i<Num;i++)
			{
				dwTmp	= MDW(0,(uint8)(pCur[3*i+2]&0x7f),pCur[3*i+1],pCur[3*i]);
				if(IsBCD(dwTmp))
				{
					Data[dataLen++] = dt_double_long;
					nTmp = (int32)DWBcd2Bin(dwTmp);
					if((pCur[3*i+2]&0x80)==0x80)
					{
						nTmp = 0-nTmp;
					}
					dataLen	+= gdw698Buf_double_long(&Data[dataLen],(int32*)&nTmp,TD21);
				}
				else
				{
					Data[dataLen++] = dt_null;
				}
			}
			for(i=Num;i<2;i++)
				Data[dataLen++] = dt_null;
			_SaveCurveRecord(wMPNo,dwType,pPara->dwMainOad,data_time+pt*gapMin,&Data[0], dataLen,&pointValid);
			break;
		case 0x06100CFF:
		case 0x06100DFF:
		case 0x06100EFF:
		case 0x06110CFF:
		case 0x06110DFF:
		case 0x06110EFF:
			Num = pointSize/5;
			if(Num>4)
				return 0;
			Data[0] = dt_array;
			Data[1] = 4;
			dataLen = 2;
			for(i=0;i<Num;i++)
			{
				dwTmp	= MDW(pCur[5*i+3],pCur[5*i+2],pCur[5*i+1],pCur[5*i+0]);
				if(IsBCD(dwTmp) && (pCur[5*i+4] < 0xA0))
				{
					Data[dataLen++] = dt_long64;

					ndata64 = dwTmp;
					dwTmp = pCur[5*i+4];
					ndata64 |= (uint64)dwTmp << 32;
					ndata64 = DL64Bcd2Bin(ndata64);
					dataLen	+= gdw698Buf_long64(&Data[dataLen],(DLONG*)&ndata64,TD21);
				}
				else
				{
					Data[dataLen++] = dt_null;
				}
			}
			for(i=Num;i<4;i++)
				Data[dataLen++] = dt_null;
			_SaveCurveRecord(wMPNo,dwType,pPara->dwMainOad,data_time+pt*gapMin,&Data[0], dataLen,&pointValid);
			break;
		case 0x061106FF:
			Num = pointSize/5;
			if(Num>2)
				return 0;
			Data[0] = dt_array;
			Data[1] = 2;
			dataLen = 2;
			for(i=0;i<Num;i++)
			{
				dwTmp	= MDW(pCur[5*i+3],pCur[5*i+2],pCur[5*i+1],pCur[5*i+0]);
				if(IsBCD(dwTmp) && (pCur[5*i+4] < 0xA0))
				{
					Data[dataLen++] = dt_long64_unsigned;

					ndata64 = dwTmp;
					dwTmp = pCur[5*i+4];
					ndata64 |= (uint64)dwTmp << 32;
					ndata64 = DL64Bcd2Bin(ndata64);
					dataLen	+= gdw698Buf_long64_unsigned(&Data[dataLen],&ndata64,TD21);
				}
				else
				{
					Data[dataLen++] = dt_null;
				}
			}
			for(i=Num;i<2;i++)
				Data[dataLen++] = dt_null;
			_SaveCurveRecord(wMPNo,dwType,pPara->dwMainOad,data_time+pt*gapMin,&Data[0], dataLen,&pointValid);
			break;
		case 0x061107FF:
			Num = pointSize/5;
			if(Num>4)
				return 0;
			Data[0] = dt_array;
			Data[1] = 4;
			dataLen = 2;
			for(i=0;i<Num;i++)
			{
				dwTmp	= MDW(pCur[5*i+3],pCur[5*i+2],pCur[5*i+1],pCur[5*i+0]);
				if(IsBCD(dwTmp) && (pCur[5*i+4] < 0xA0))
				{
					Data[dataLen++] = dt_long64_unsigned;

					ndata64 = dwTmp;
					dwTmp = pCur[5*i+4];
					ndata64 |= (uint64)dwTmp << 32;
					ndata64 = DL64Bcd2Bin(ndata64);
					dataLen	+= gdw698Buf_long64_unsigned(&Data[dataLen],&ndata64,TD21);
				}
				else
				{
					Data[dataLen++] = dt_null;
				}
			}
			for(i=Num;i<4;i++)
				Data[dataLen++] = dt_null;
			_SaveCurveRecord(wMPNo,dwType,pPara->dwMainOad,data_time+pt*gapMin,&Data[0], dataLen,&pointValid);
			break;
		case 0x061109FF:
		case 0x06110AFF:
			Num = pointSize/5;
			if(Num>2)
				return 0;
			Data[0] = dt_array;
			Data[1] = 2;
			dataLen = 2;
			for(i=0;i<Num;i++)
			{
				dwTmp	= MDW(pCur[5*i+3],pCur[5*i+2],pCur[5*i+1],pCur[5*i+0]);
				if(IsBCD(dwTmp) && (pCur[5*i+4] < 0xA0))
				{
					Data[dataLen++] = dt_long64_unsigned;

					ndata64 = dwTmp;
					dwTmp = pCur[5*i+4];
					ndata64 |= (uint64)dwTmp << 32;
					ndata64 = DL64Bcd2Bin(ndata64);
					dataLen	+= gdw698Buf_long64_unsigned(&Data[dataLen],&ndata64,TD21);
				}
				else
				{
					Data[dataLen++] = dt_null;
				}
			}
			for(i=Num;i<2;i++)
				Data[dataLen++] = dt_null;
			_SaveCurveRecord(wMPNo,dwType,pPara->dwMainOad,data_time+pt*gapMin,&Data[0], dataLen,&pointValid);
			break;
		case 0x06E00001:
			break;
		case 0x06100601:
		case 0x06100602:
			Data[0] = dt_null;
			dataLen = 1;
			dwTmp = MDW(pCur[3],pCur[2],pCur[1],pCur[0]);
			if(IsBCD(dwTmp))
			{
				dwTmp = DWBcd2Bin(dwTmp);
				Data[0] = dt_double_long_unsigned;
				dataLen = 1+gdw698Buf_double_long_unsigned(Data+1,&dwTmp,TD21);
			}
			else
				pointValid = FALSE;
			if(!_SaveCurveEnergy(wMPNo,dwType,data_time+pt*gapMin,Data,dataLen,&pointValid))
				energyValid = FALSE;
			break;
		case 0x06100701:
		case 0x06100702:
		case 0x06100703:
		case 0x06100704:
			Data[0] = dt_array;
			Data[1] = 1;
			dataLen = 2;
			dwTmp = MDW(pCur[3],pCur[2],pCur[1],pCur[0]);
			if(IsBCD(dwTmp))
			{
				Data[dataLen++] = dt_double_long_unsigned;
				dwTmp = DWBcd2Bin(dwTmp);
				dataLen	+= gdw698Buf_double_long_unsigned(&Data[dataLen],&dwTmp,TD21);
			}
			else
				Data[dataLen++] = dt_null;
			_SaveCurveRecord(wMPNo,dwType,pPara->dwMainOad,data_time+pt*gapMin,&Data[0], dataLen,&pointValid);
			break;
		case 0x06100603:
		case 0x06100604:
			Data[0] = dt_array;
			Data[1] = 1;
			dataLen = 2;
			dwTmp = MDW(pCur[3]&0x7F,pCur[2],pCur[1],pCur[0]);
			if(IsBCD(dwTmp))
			{
				Data[dataLen++] = dt_double_long;
				nTmp = DWBcd2Bin(dwTmp);
				if((pCur[3]&0x80)==0x80)
					nTmp = 0-nTmp;
				dataLen	+= gdw698Buf_double_long(&Data[dataLen],&nTmp,TD21);
			}
			else
				Data[dataLen++] = dt_null;
			_SaveCurveRecord(wMPNo,dwType,pPara->dwMainOad,data_time+pt*gapMin,&Data[0], dataLen,&pointValid);
			break;
		case 0x02800001://零线电流
			if(byLen < 3)
				return 0;
			dataLen = 0;
			dwTmp	= MDW(0,(uint8)(pBuf2[2]&0x7f),pBuf2[1],pBuf2[0]);
			if(IsBCD(dwTmp))
			{
				Data[dataLen++] = dt_double_long;
				nTmp = (int32)DWBcd2Bin(dwTmp);
				if((pBuf2[2]&0x80)==0x80)
				{
					nTmp = 0-nTmp;
				}
				dataLen	+= gdw698Buf_double_long(&Data[dataLen],(int32*)&nTmp,TD21);
			}
			else
			{
				Data[dataLen++] = dt_null;
			}
			_SaveCurveRecord(wMPNo,dwType,pPara->dwMainOad,data_time+pt*gapMin,&Data[0], dataLen,&pointValid);
			break;
		case 0x0220000D://零序电流
			if(byLen < 3)
				return 0;
			dataLen = 0;
			dwTmp	= MDW(0,(uint8)(pBuf2[2]&0x7f),pBuf2[1],pBuf2[0]);
			if(IsBCD(dwTmp))
			{
				Data[dataLen++] = dt_double_long;
				nTmp = (int32)DWBcd2Bin(dwTmp);
				if((pBuf2[2]&0x80)==0x80)
				{
					nTmp = 0-nTmp;
				}
				dataLen	+= gdw698Buf_double_long(&Data[dataLen],(int32*)&nTmp,TD21);
			}
			else
			{
				Data[dataLen++] = dt_null;
			}
			_SaveCurveRecord(wMPNo,dwType,pPara->dwMainOad,data_time+pt*gapMin,&Data[0], dataLen,&pointValid);
			break;
		case 0x061030FF:	//高精度组合无功总电能块
			Num = pointSize/5;
			if(Num>2)
				return 0;
			Data[0] = dt_array;
			Data[1] = 2;
			dataLen = 2;
			for(i=0;i<Num;i++)
			{
				dwTmp	= MDW(pCur[5*i+3],pCur[5*i+2],pCur[5*i+1],pCur[5*i+0]);
				if(IsBCD(dwTmp) && (pCur[5*i+4] < 0xA0))
				{
					Data[dataLen++] = dt_long64;
					
					ndata64 = dwTmp;
					dwTmp = pCur[5*i+4];
					ndata64 |= (uint64)dwTmp << 32;
					ndata64 = DL64Bcd2Bin(ndata64);
					dataLen	+= gdw698Buf_long64(&Data[dataLen],(DLONG*)&ndata64,TD21);
				}
				else
				{
					Data[dataLen++] = dt_null;
				}
			}
			for(i=Num;i<2;i++)
				Data[dataLen++] = dt_null;
			_SaveCurveRecord(wMPNo,dwType,pPara->dwMainOad,data_time+pt*gapMin,&Data[0], dataLen,&pointValid);
			break;
        default:
            pointValid = FALSE;
            break;
		}
        if(!pointValid)
            allPointsValid = FALSE;
	}
	if(HIWORD(dwType)==0x0610)
	{
		BOOL complete = allPointsValid && totalPoints==pApp->curveRequestNum;
		if(pApp->curveSplitMode==1)
		{
            /* 电能块完成条件也要累计整段，不能只看最后一帧的合并结果。 */
            if(pApp->curveSplitIndex==0)
                pApp->curveSplitEnergyValid = TRUE;
            if(!energyValid)
                pApp->curveSplitEnergyValid = FALSE;
            energyValid = pApp->curveSplitEnergyValid;
			if(complete)
				pApp->curveSplitValid++;
			complete = complete && (uint8)(pApp->curveSplitIndex+1)==pApp->curveSplitTotal && pApp->curveSplitValid==pApp->curveSplitTotal;
		}
		if(complete)
		{
			fresh_task_fail(wMPNo,pPara->wTaskNo,pPara->dwTaskTime,protocol_CsgId2Dlt645Id(dwType,TD21));
			if((dwType==0x06100601 || dwType==0x06100602) && energyValid)
				fresh_task_fail(wMPNo,pPara->wTaskNo,pPara->dwTaskTime,0x061006FF);
		}
	}
	/* 登记收到的所有数据点，包括 CCO 帧中的第二个数据点。 */
	for(pt=0; pt<totalPoints; pt++)
	    AddReUpList(pPara->wTaskNo,wMPNo,pPara->dwMainOad,data_time+(uint32)pt*gapMin);
	_CurveSplit0610Next(pPara);
    if(segmentValid)
        *segmentValid = allPointsValid;
    return totalPoints;
}

static void _Rx_CurveEx(TMasterFramePara *pPara,uint16 wMPNo,uint8 *pInBuf,uint8 byLen)
{
    _DecodeCurvePoints(pPara,wMPNo,pInBuf,byLen,NULL);
}

static void _Rx_CurveCycleFrz(TMasterFramePara* pPara, uint16 wMPNo, uint8* pInBuf, uint8 byLen)
{
	uint8 Data[50] = { 0 }, dataLen;
	uint16 i, Num = 3;
	uint32 dwTmp; 
	uint32 dataid;
	uint8* pBuf = pInBuf;
	uint64 ndata64;
	/*uint32 data_time;
	TTime tTime;

	tTime.wYear = (uint16)(2000 + Bcd2Bin(pBuf[4]));
	tTime.Mon = Bcd2Bin(pBuf[3]);
	tTime.Day = Bcd2Bin(pBuf[2]);
	tTime.Hour = Bcd2Bin(pBuf[1]);
	tTime.Min = Bcd2Bin(pBuf[0]);
	tTime.Sec = 0;
	tTime.wMSec = 0;
	data_time = Time2Min(&tTime);
	if (data_time != pPara->dwDataSaveTime)
	{
		return;
	}*/
	pBuf += 5;
	if (byLen < (23 + 5))
		return;
	Num = (byLen - 5 - 3) / 5;
	if (Num > 4)
		return;
	pBuf += 3;//跳过总有功功率
	Data[0] = dt_array;
	Data[1] = 4;
	dataLen = 2;
	for (i = 0; i < Num; i++)
	{
		dwTmp = MDW(pBuf[5 * i + 3], pBuf[5 * i + 2], pBuf[5 * i + 1], pBuf[5 * i + 0]);
		if (IsBCD(dwTmp) && (pBuf[5 * i + 4] < 0xA0))
		{
			Data[dataLen++] = dt_long64_unsigned;

			ndata64 = dwTmp;
			dwTmp = pBuf[5 * i + 4];
			ndata64 |= (uint64)dwTmp << 32;
			ndata64 = DL64Bcd2Bin(ndata64);
			dataLen += gdw698Buf_long64_unsigned(&Data[dataLen], &ndata64, TD21);
		}
		else
		{
			Data[dataLen++] = dt_null;
		}
	}
	for (i = Num; i < 4; i++)
		Data[dataLen++] = dt_null;
	dataid = pPara->dwMainOad & 0xFFFFFF00;
	dataid |= 0x00000001;
	db_WriteRecordData(wMPNo, dataid, pPara->dwDataSaveTime, &Data[0], dataLen);
}

static void _Rx_CurveCCO(TMasterFramePara *pPara,uint16 wMPNo,uint8 *pInBuf,uint8 byLen)
{
    TCCOLoad *load = (TCCOLoad *)pInBuf;
    TMDLT645 *app = (TMDLT645 *)pPara->App;
    uint8 i,j,expectedPoints=1,expectedGap=15;
    uint8 decodedPoints,curveBuf[128],timeBuf[5];
    uint16 offset,size,seen=0,pointOffset=0,totalPoints=1;
    uint32 dataid,requestTime=pPara->dwDataSaveTime;
    TTime expectedTime;
    BOOL needNext=FALSE,segmentValid;

    if(byLen<11 || !app->ccoRequestNum
        || app->ccoRequestNum>ArraySize(app->ccoRequestIds)
        || load->id_num!=app->ccoRequestNum)
        return;
    if(pPara->dwMpCjInterval)
    {
        if(pPara->dwMpCjInterval/60>255 || pPara->dwMpCjInterval/60==0)
            return;
        expectedGap = (uint8)(pPara->dwMpCjInterval/60);
    }
    if(app->curveSplitMode==2)
    {
        totalPoints = pPara->byMpPointNum;
        pointOffset = (uint16)app->curveSplitIndex*CCO_CURVE_POINTS_PER_FRAME;
        if(pointOffset>=totalPoints)
            return;
        expectedPoints = (uint8)min(CCO_CURVE_POINTS_PER_FRAME,totalPoints-pointOffset);
        requestTime = app->curveSplitBaseTime + (uint32)pointOffset*expectedGap;
        needNext = pointOffset+expectedPoints<totalPoints;
    }

    /* 根据分段索引计算时间，避免下一帧尚未发送时，上一段的重复响应被再次计入。 */
    Min2Time(requestTime,&expectedTime);
    timeBuf[0] = Bin2Bcd(expectedTime.Min);
    timeBuf[1] = Bin2Bcd(expectedTime.Hour);
    timeBuf[2] = Bin2Bcd(expectedTime.Day);
    timeBuf[3] = Bin2Bcd(expectedTime.Mon);
    timeBuf[4] = Bin2Bcd((uint8)(expectedTime.wYear-2000));
    if(load->point_num!=expectedPoints || load->interv!=expectedGap
        || memcmp(load->start_time,timeBuf,5))
        return;

    /* 写入本帧的任何数据项之前，先校验所有数据标识及数据长度。 */
    offset = 11;
    for(i=0; i<load->id_num; i++)
    {
        if(offset+4>byLen)
            return;
        dataid = MDW(pInBuf[offset+3],pInBuf[offset+2],pInBuf[offset+1],pInBuf[offset]);
        offset += 4;
        for(j=0; j<app->ccoRequestNum; j++)
            if(app->ccoRequestIds[j]==dataid)
                break;
        if(j==app->ccoRequestNum || (seen & (1U<<j))
            || HIWORD(dataid)!=0x0612 || !M645_IsCurveCheckSupported(dataid))
            return;
        seen |= (uint16)(1U<<j);
        size = _GetCurveDataSize(dataid)*expectedPoints;
        if(!size || offset+size>byLen || size+5>sizeof(curveBuf))
            return;
        offset += size;
    }
    if(offset!=byLen)
        return;

    offset = 11;
    for(i=0; i<load->id_num; i++)
    {
        dataid = MDW(pInBuf[offset+3],pInBuf[offset+2],pInBuf[offset+1],pInBuf[offset]);
        offset += 4;
        size = _GetCurveDataSize(dataid)*expectedPoints;
        memcpy(curveBuf,load->start_time,5);
        memcpy(curveBuf+5,pInBuf+offset,size);
        pPara->dwMainOad = dataid;
        decodedPoints = _DecodeCurvePoints(pPara,wMPNo,curveBuf,(uint8)(size+5),
            &segmentValid);
        segmentValid = segmentValid && decodedPoints==expectedPoints;
        for(j=0; j<app->ccoRequestNum; j++)
            if(app->ccoRequestIds[j]==dataid)
                break;

         /* 如果前面的分段无效或缺失，则连续有效数据前缀保持不完整。
         * 重复分段不会被重复计入。 */
        if(segmentValid && app->ccoValidPrefix[j]==pointOffset)
            app->ccoValidPrefix[j] = (uint8)(pointOffset+expectedPoints);
        if(!needNext && app->ccoValidPrefix[j]==totalPoints)
            fresh_task_fail(wMPNo,pPara->wTaskNo,pPara->dwTaskTime,dataid);
        if(needNext)
        {
            uint16 flag,blockFlag;
            uint32 nextId = dataid;
            if(protocol_645_id2flag(&nextId,&flag,&blockFlag,TD12))
                SetFlagEx(blockFlag,pPara->cj_Flags);
        }
        offset += size;
    }
    if(app->curveSplitMode==2)
    {
        if(needNext)
            app->curveSplitIndex++;
        else
        {
            pPara->dwDataSaveTime = app->curveSplitBaseTime;
            app->curveSplitMode = 0;
            app->curveSplitIndex = 0;
        }
    }
}

//整点冻结
static void _Rx_hour_dd(TMasterFramePara *pPara,uint16 wMPNo,uint8 *pInBuf,uint8 byLen)
{
	TMDLT645 *pApp=(TMDLT645 *)pPara->App;
	uint8 Data[50]={0},dataLen;
	uint32 dwType,dwTmp;
	uint8 *pBuf=pInBuf;

	dwType = pPara->dwMainOad;
	switch(dwType)
	{
	case 0x0504FF01: //整点冻结数据块
		if(byLen < 8)
			return;
		pBuf += 5;
		pBuf ++; //分割符
		Data[0] = dt_array;
		Data[1] = 2;
		dataLen = 2;
		if(pBuf[0] != 0xAA)
		{
			//正有
			dwTmp = MDW(pBuf[3],pBuf[2],pBuf[1],pBuf[0]);
			if(IsBCD(dwTmp))
			{
				Data[dataLen++] = dt_double_long_unsigned;
				dwTmp = DWBcd2Bin(dwTmp);
				dataLen	+= gdw698Buf_double_long_unsigned(&Data[dataLen],&dwTmp,TD21);
			}
			else
				Data[dataLen++] = dt_null;
			pBuf += 4;
		}
		else
			Data[dataLen++] = dt_null;
		pBuf++; //分割符
		if(pBuf[0] != 0xAA)
		{
			//反有
			dwTmp = MDW(pBuf[3],pBuf[2],pBuf[1],pBuf[0]);
			if(IsBCD(dwTmp))
			{
				Data[dataLen++] = dt_double_long_unsigned;
				dwTmp = DWBcd2Bin(dwTmp);
				dataLen	+= gdw698Buf_double_long_unsigned(&Data[dataLen],&dwTmp,TD21);
			}
			else
				Data[dataLen++] = dt_null;
			pBuf += 4;
		}
		else
			Data[dataLen++] = dt_null;
		pBuf++; //分割符
		db_WriteRecordData(wMPNo,pPara->dwMainOad|0x0000FF00,pPara->dwDataSaveTime,&Data[0], dataLen);
		break;
	case 0x05040101:
		if(byLen < 4)
			return;
		dwTmp = MDW(pBuf[3],pBuf[2],pBuf[1],pBuf[0]);
		if(IsBCD(dwTmp))
		{
			dwTmp = DWBcd2Bin(dwTmp);
			pApp->ddInfo.apdd = dwTmp;
			pApp->ddInfo.validflag = 1;
		}
		else
			pApp->ddInfo.validflag = 0;
		pApp->ddInfo.mpno = wMPNo;
		pApp->ddInfo.frztime = pPara->dwDataSaveTime;
		break;
	case 0x05040201:
		if(byLen < 4)
			return;
		Data[0] = dt_array;
		Data[1] = 2;
		dataLen = 2;
		//正有
		if((pApp->ddInfo.mpno==wMPNo) && (pApp->ddInfo.frztime == pPara->dwDataSaveTime))
		{
			if(pApp->ddInfo.validflag)
			{
				Data[dataLen++] = dt_double_long_unsigned;
				dataLen	+= gdw698Buf_double_long_unsigned(&Data[dataLen],&pApp->ddInfo.apdd,TD21);
			}
			else
				Data[dataLen++] = dt_null;
		}
		else
			Data[dataLen++] = dt_null;
        //反有
		dwTmp = MDW(pBuf[3],pBuf[2],pBuf[1],pBuf[0]);
		Data[dataLen++] = dt_double_long_unsigned;
		if(IsBCD(dwTmp))
		{
			dwTmp = DWBcd2Bin(dwTmp);
			dataLen	+= gdw698Buf_double_long_unsigned(&Data[dataLen],&dwTmp,TD21);
		}
		else
			Data[dataLen++] = dt_null;
		db_WriteRecordData(wMPNo,pPara->dwMainOad|0x000000FF,pPara->dwDataSaveTime,&Data[0], dataLen);
		break;
	}
}

static void _Rx_ProNum(TMasterFramePara *pPara,uint16 wMPNo,uint8 *pBuf,uint8 byLen)
{
	uint32 dwCount=0;

	if(byLen != 3)
		return;
	//将BCD转化为二进制
	dwCount = MDW(0,pBuf[2],pBuf[1],pBuf[0]);
	dwCount = DWBcd2Bin(dwCount);
//	SetFlag(MSF_PROGTIME);
	SetFlagEx(MSF_PROGTIME,pPara->cj_Flags);
//	p->dwProgNum	= dwCount;
//	p->dwProgFlag	= BIT0;
	WriteMeterData(wMPNo,1,dwCount);
}

static void _Rx_ProTime(TMasterFramePara *pPara,uint16 wMPNo,uint8 *pBuf,uint8 byLen)
{
TMDLT645 *p=(TMDLT645 *)pPara->App;
TTime Time;
uint32 dwTSecs,dwRecSecs;
uint8 byI;
BOOL bRc;

	if (byLen < 6)
		return;
	Time.Sec  = Bcd2Bin((uint8)((pBuf[0])&0x7f));
	Time.Min  = Bcd2Bin((uint8)((pBuf[1])&0x7f));
	Time.Hour = Bcd2Bin((uint8)((pBuf[2])&0x3f));
	Time.Day  = Bcd2Bin((uint8)((pBuf[3])&0x3f));
	Time.Mon  = Bcd2Bin((uint8)((pBuf[4])&0x1f));
	Time.wYear= Bcd2Bin(pBuf[5]) + 2000;
	Time.wMSec= 0;
	dwRecSecs = Time2Sec(&Time);

	byLen -= 6;
	pBuf += 6;
	p->dwProgFlag |= BIT1;

	if(mpReadMeterData(wMPNo,0,&dwTSecs))
	{
		bRc = TRUE;
		if ((dwTSecs == dwRecSecs))
			bRc = FALSE;
		if (bRc && (0==p->LastProgInfo.byIndex))
		{
			WriteMeterData(wMPNo,0,dwRecSecs);

			p->LastProgInfo.dwTime = dwRecSecs;

			if (byLen < 4)
				return;

			pBuf += 4;
			byLen -= 4;

			if (byLen < 10*sizeof(uint32))
			{
				for(byI=0;byI<10;byI++)
					p->LastProgInfo.DISets[byI] = 0xFFFFFFFF;
			}
			else
			{
				for(byI=0;byI<10;byI++)
				{
					p->LastProgInfo.DISets[byI] = MDW((uint8)(pBuf[3]),(uint8)(pBuf[2]),(uint8)(pBuf[1]),(uint8)(pBuf[0]));
					pBuf += 4;
				}
			}

			pBuf += (uint32)(10*sizeof(uint32));
			byLen -= (uint8)(10*sizeof(uint32));


			for(byI=0;byI<10;byI++)
			{
				if ((p->LastProgInfo.DISets[byI] == 0xFFFFFFFF)
					||(p->LastProgInfo.DISets[byI] == 0xCCCCCCCC))//CC=FF-33
					continue;
				else
					p->LastProgInfo.byIndex ++;
			}

			p->LastProgInfo.byDICount = p->LastProgInfo.byIndex;

			p->LastProgInfo.wMPNo = wMPNo;

// 			{//TODO
 				mpCSGWriteERD1(&p->LastProgInfo);
 				p->LastProgInfo.byIndex = 0;
// 			}
		}
	}
	else
		WriteMeterData(wMPNo,0,dwRecSecs);
}

static void _Rx_Pre(TMasterFramePara *pPara,uint16 wMPNo,uint16 wNo,uint8 *pBuf,uint8 byLen)
{
	uint32 dwDD;
	uint8 byNo;

	for(byNo=0;byNo<1;byNo++)
	{
		//将BCD转化为二进制
		dwDD = MDW(pBuf[3],pBuf[2],pBuf[1],pBuf[0]);
		if(IsBCD(dwDD))
		{
			dwDD = DWBcd2Bin(dwDD);
			//保存电度
			WritePre(wMPNo,byNo+wNo,dwDD);
		}
		//指向下一数据块
		//pBuf += 4;
	}
}

static void _Rx_TimeSeg(TMasterFramePara *pPara,uint16 wMPNo,uint8 *pBuf,uint8 byLen)
{
	uint8 byI,byNum=(uint8)(byLen/3);
	uint32 dwData,i;
	uint32 Seg[14];

	for(byI=0;((byI<14) && (byI<byNum));byI++)
	{
		//p->dwProgFlag	|= 1<<(byI+6);
		dwData	= MDW(0,pBuf[2],pBuf[1],pBuf[0]);
		dwData	= DWBcd2Bin(dwData);
		//p->Seg[byI] = dwData;
		Seg[byI] = dwData;
		pBuf	+= 3;
	}
	//645_2007
	if (byNum < 14)
	{
		for(;byI<14;byI++)
		{
			//p->dwProgFlag	|= 1<<(byI+6);
			//p->Seg[byI] = 0;
			Seg[byI] = 0;
		}
	}
	//dwFlag	= (p->dwProgFlag>>6)&0xFF;
	//if(dwFlag == 0xFF)
	{
		for(i=0;i<8;i++)
			WriteMeterCfg(wMPNo,i+3,Seg[i]); //p->Seg[i]
		for(i=0;i<6;i++)
			WriteMeterCfg(wMPNo,i+17,Seg[i+8]);
	}
}

///////////////////////////////////////////////////////////////
//	函 数 名 : Rx_SYTime2
//	函数功能 : 接收失压时间 (645 2次备案)
//	处理过程 :
//	备    注 :
//	作    者 : jjy
//	时    间 : 2009年3月25日
//	返 回 值 : void
//	参数说明 : void
///////////////////////////////////////////////////////////////
static void _Rx_SYTime2(TMasterFramePara *pPara,uint16 wMPNo,uint8 byPhase,uint8 *pBuf,uint8 byLen)
{
uint32 dwTmp;

	//失压时间
	dwTmp	= MDW(0,pBuf[2],pBuf[1],pBuf[0]);
	dwTmp	= DWBcd2Bin(dwTmp);
	WriteAIEx(wMPNo,(byPhase-1)*2+1,dwTmp);
}

static void _Rx_SLTime(TMasterFramePara *pPara,uint16 wMPNo,uint8 byPhase,uint8 *pBuf,uint8 byLen)
{
uint32 dwTmp;

	//失流时间
	dwTmp	= MDW(0,pBuf[2],pBuf[1],pBuf[0]);
	dwTmp	= DWBcd2Bin(dwTmp);
	WriteAIEx(wMPNo,(byPhase-1)*2+7,dwTmp);
}

static void _Rx_CLTime(TMasterFramePara *pPara,uint16 wMPNo,uint8 byPhase,uint8 *pBuf,uint8 byLen)
{
uint32 dwTmp;

	//潮流反向时间
	dwTmp	= MDW(0,pBuf[2],pBuf[1],pBuf[0]);
	dwTmp	= DWBcd2Bin(dwTmp);
	WriteAIEx(wMPNo,(byPhase-1)*2+13,dwTmp);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : Rx_SYCount2
//	函数功能 : 接收失压次数 (645 2次备案)
//	处理过程 :
//	备    注 :
//	作    者 : zd
//	时    间 : 2014年3月6日
//	返 回 值 : void
//	参数说明 : void
///////////////////////////////////////////////////////////////
static void _Rx_SYCount2(TMasterFramePara *pPara,uint16 wMPNo,uint8 byPhase,uint8 *pBuf,uint8 byLen)
{
uint32 dwTmp,dwOldTmp=0;
uint32 offset = (uint32)((byPhase-1)*2);
uint32 flag = 0;
uint8 num = 0;
BOOL bValid = FALSE;

	//失压次数
	dwTmp	= MDW(0,pBuf[2],pBuf[1],pBuf[0]);
	dwTmp	= DWBcd2Bin(dwTmp);
    if(dwTmp)
	{
		if(mpReadAIEx(wMPNo,offset,&dwOldTmp))
		{
			bValid = TRUE;
			if(dwTmp >= dwOldTmp)  //有新增，最多抄读最近10次
				num = min(dwTmp-dwOldTmp,10);
			else
				num = 1; //表计更换或被初始化过，抄读最近1次
		}
		else
			num = 1; //第一次采集，抄读最近1次
		if(num)
		{
			switch(byPhase)
			{
			case 1: flag = MSF_SY_INFOA; break;
			case 2: flag = MSF_SY_INFOB; break;
			case 3: flag = MSF_SY_INFOC; break;
			}
			if(pPara->wTaskType == TT_EVENT_CJ)
			{
				SetFlagEx(flag,pPara->cj_Flags);
				_SetEventIncInfo(pPara,flag,num);
			}
			else
			{
				if(bValid)
					SetFlagEx(flag,pPara->cj_Flags);
			}
		}
	}
	WriteAIEx(wMPNo,offset,dwTmp);
}

static void _Rx_SLCount(TMasterFramePara *pPara,uint16 wMPNo,uint8 byPhase,uint8 *pBuf,uint8 byLen)
{
uint32 dwTmp,dwOldTmp=0;
uint32 offset = (uint32)((byPhase-1)*2+6);
uint32 flag = 0;
uint8 num = 0;
BOOL bValid = FALSE;

	//失流次数
	dwTmp	= MDW(0,pBuf[2],pBuf[1],pBuf[0]);
	dwTmp	= DWBcd2Bin(dwTmp);
	if(dwTmp)
	{
		if(mpReadAIEx(wMPNo,offset,&dwOldTmp))
		{
			bValid = TRUE;
			if(dwTmp >= dwOldTmp)  //有新增，最多抄读最近10次
				num = min(dwTmp-dwOldTmp,10);
			else
				num = 1; //表计更换或被初始化过，抄读最近1次
		}
		else
			num = 1; //第一次采集，抄读最近1次
		if(num)
		{
			switch(byPhase)
			{
			case 1: flag = MSF_SL_INFOA; break;
			case 2: flag = MSF_SL_INFOB; break;
			case 3: flag = MSF_SL_INFOC; break;
			}
			if(pPara->wTaskType == TT_EVENT_CJ)
			{
				SetFlagEx(flag,pPara->cj_Flags);
				_SetEventIncInfo(pPara,flag,num);
			}
			else
			{
				if(bValid)
					SetFlagEx(flag,pPara->cj_Flags);
			}

			//云南台体模拟表不回失流记录
#if((MUSER == MAR_YUN_NAN) && (APP_SEL == APP_FK))
			Write_MeterEventERD3_yunnan(wMPNo, 6 + byPhase);//7、8、9，失流事件号
#endif
		}
	}
	WriteAIEx(wMPNo,offset,dwTmp);
}

static void _Rx_QYCount(TMasterFramePara *pPara,uint16 wMPNo,uint8 byPhase,uint8 *pBuf,uint8 byLen)
{
	uint32 dwTmp,dwOldTmp=0;
	uint32 offset = (uint32)((byPhase-1)+24);
	uint32 flag = 0;
	uint8 num = 0;
	BOOL bValid = FALSE;

	//欠压次数
	dwTmp	= MDW(0,pBuf[2],pBuf[1],pBuf[0]);
	dwTmp	= DWBcd2Bin(dwTmp);
	if(dwTmp)
	{
		if(mpReadAIEx(wMPNo,offset,&dwOldTmp))
		{
			bValid = TRUE;
			if(dwTmp >= dwOldTmp)  //有新增，最多抄读最近10次
				num = min(dwTmp-dwOldTmp,10);
			else
				num = 1; //表计更换或被初始化过，抄读最近1次
		}
		else
			num = 1; //第一次采集，抄读最近1次
		if(num)
		{
			switch(byPhase)
			{
			case 1: flag = MSF_QY_INFOA; break;
			case 2: flag = MSF_QY_INFOB; break;
			case 3: flag = MSF_QY_INFOC; break;
			}
			if(pPara->wTaskType == TT_EVENT_CJ)
			{
				SetFlagEx(flag,pPara->cj_Flags);
				_SetEventIncInfo(pPara,flag,num);
			}
			else
			{
				if(bValid)
					SetFlagEx(flag,pPara->cj_Flags);
			}
		}
	}
	WriteAIEx(wMPNo,offset,dwTmp);
}

static void _Rx_GYCount(TMasterFramePara *pPara,uint16 wMPNo,uint8 byPhase,uint8 *pBuf,uint8 byLen)
{
	uint32 dwTmp,dwOldTmp=0;
	uint32 offset = (uint32)((byPhase-1)+27);
	uint32 flag = 0;
	uint8 num = 0;
	BOOL bValid = FALSE;

	//过压次数
	dwTmp	= MDW(0,pBuf[2],pBuf[1],pBuf[0]);
	dwTmp	= DWBcd2Bin(dwTmp);
	if(dwTmp)
	{
		if(mpReadAIEx(wMPNo,offset,&dwOldTmp))
		{
			bValid = TRUE;
			if(dwTmp >= dwOldTmp)  //有新增，最多抄读最近10次
				num = min(dwTmp-dwOldTmp,10);
			else
				num = 1; //表计更换或被初始化过，抄读最近1次
		}
		else
			num = 1; //第一次采集，抄读最近1次
		if(num)
		{
			switch(byPhase)
			{
			case 1: flag = MSF_GY_INFOA; break;
			case 2: flag = MSF_GY_INFOB; break;
			case 3: flag = MSF_GY_INFOC; break;
			}
			if(pPara->wTaskType == TT_EVENT_CJ)
			{
				SetFlagEx(flag,pPara->cj_Flags);
				_SetEventIncInfo(pPara,flag,num);
			}
			else
			{
				if(bValid)
					SetFlagEx(flag,pPara->cj_Flags);
			}
		}
	}
	WriteAIEx(wMPNo,offset,dwTmp);
}

static void _Rx_DXCount(TMasterFramePara *pPara,uint16 wMPNo,uint8 byPhase,uint8 *pBuf,uint8 byLen)
{
uint32 dwTmp,dwOldTmp=0;
uint32 offset = (uint32)((byPhase-1)+30);
uint32 flag = 0;
uint8 num = 0;
BOOL bValid = FALSE;

	//断相次数
	dwTmp	= MDW(0,pBuf[2],pBuf[1],pBuf[0]);
	dwTmp	= DWBcd2Bin(dwTmp);
	if(dwTmp)
	{
		if(mpReadAIEx(wMPNo,offset,&dwOldTmp))
		{
			bValid = TRUE;
			if(dwTmp >= dwOldTmp)  //有新增，最多抄读最近10次
				num = min(dwTmp-dwOldTmp,10);
			else
				num = 1; //表计更换或被初始化过，抄读最近1次
		}
		else
			num = 1; //第一次采集，抄读最近1次
		if(num)
		{
			switch(byPhase)
			{
			case 1: flag = MSF_DX_INFOA; break;
			case 2: flag = MSF_DX_INFOB; break;
			case 3: flag = MSF_DX_INFOC; break;
			}
			if(pPara->wTaskType == TT_EVENT_CJ)
			{
				SetFlagEx(flag,pPara->cj_Flags);
				_SetEventIncInfo(pPara,flag,num);
			}
			else
			{
				if(bValid)
					SetFlagEx(flag,pPara->cj_Flags);
			}

			//云南台体模拟表不回断相记录
#if((MUSER == MAR_YUN_NAN) && (APP_SEL == APP_FK))
			Write_MeterEventERD3_yunnan(wMPNo, 10 + byPhase);//11、12、13，断相事件号
#endif
		}
	}
	WriteAIEx(wMPNo,offset,dwTmp);
}

static void _Rx_VolErrCount(TMasterFramePara *pPara,uint16 wMPNo,uint8 byPhase,uint8 *pBuf,uint8 byLen)
{
uint32 dwTmp,dwOldTmp=0;
uint32 offset = (uint32)((byPhase-1)+33);
uint32 flag = 0;
uint8 num = 0;
BOOL bValid = FALSE;

	//次数
	dwTmp	= MDW(0,pBuf[2],pBuf[1],pBuf[0]);
	dwTmp	= DWBcd2Bin(dwTmp);
	if(dwTmp)
	{
		if(ReadAIEx(wMPNo,offset,&dwOldTmp))
		{
			bValid = TRUE;
			if(dwTmp >= dwOldTmp)  //有新增，最多抄读最近10次
				num = min(dwTmp-dwOldTmp,10);
			else
				num = 1; //表计更换或被初始化过，抄读最近1次
		}
		else
			num = 1; //第一次采集，抄读最近1次
		if(num)
		{
			switch(byPhase)
			{
			case 1: flag = MSF_ERR_PHASE_INFO; break;
			case 2: flag = MSF_VOLUNBAL_INFO;  break;
			case 3: flag = MSF_SYALL_INFO;     break;
			}
			if(pPara->wTaskType == TT_EVENT_CJ)
			{
				SetFlagEx(flag,pPara->cj_Flags);
				_SetEventIncInfo(pPara,flag,num);
			}
			else
			{
				if(bValid)
					SetFlagEx(flag,pPara->cj_Flags);
			}
		}
	}
	WriteAIEx(wMPNo,offset,dwTmp);
	if(byPhase==3)
	{
		//失压时间
		dwTmp	= MDW(0,pBuf[5],pBuf[4],pBuf[3]);
		dwTmp	= DWBcd2Bin(dwTmp);
		WriteAIEx(wMPNo,36,dwTmp);
	}
}

static void _Rx_CLCount(TMasterFramePara *pPara,uint16 wMPNo,uint8 byPhase,uint8 *pBuf,uint8 byLen)
{
	uint32 dwTmp;

	//潮流反向次数
	dwTmp	= MDW(0,pBuf[2],pBuf[1],pBuf[0]);
	dwTmp	= DWBcd2Bin(dwTmp);
	WriteAIEx(wMPNo,(byPhase-1)*2+12,dwTmp);
}

static void _Rx_GLCount(TMasterFramePara *pPara,uint16 wMPNo,uint8 byPhase,uint8 *pBuf,uint8 byLen)
{
uint32 dwTmp,dwOldTmp=0;
uint32 offset = (uint32)((byPhase-1)*2+18);
uint32 flag = 0;
uint8 num = 0;
BOOL bValid = FALSE;

	//过流次数
	dwTmp	= MDW(0,pBuf[2],pBuf[1],pBuf[0]);
	dwTmp	= DWBcd2Bin(dwTmp);
	if(dwTmp)
	{
		if(ReadAIEx(wMPNo,offset,&dwOldTmp))
		{
			bValid = TRUE;
			if(dwTmp >= dwOldTmp)  //有新增，最多抄读最近10次
				num = min(dwTmp-dwOldTmp,10);
			else
				num = 1; //表计更换或被初始化过，抄读最近1次
		}
		else
			num = 1; //第一次采集，抄读最近1次
		if(num)
		{
			switch(byPhase)
			{
			case 1: flag = MSF_GL_INFOA; break;
			case 2: flag = MSF_GL_INFOB; break;
			case 3: flag = MSF_GL_INFOC; break;
			}
			if(pPara->wTaskType == TT_EVENT_CJ)
			{
				SetFlagEx(flag,pPara->cj_Flags);
				_SetEventIncInfo(pPara,flag,num);
			}
			else
			{
				if(bValid)
					SetFlagEx(flag,pPara->cj_Flags);
			}
		}
	}
	WriteAIEx(wMPNo,offset,dwTmp);
}

static void _Rx_MetStatus(TMasterFramePara *pPara,uint16 wMPNo,uint8 *pBuf,uint8 byLen)
{
	uint16 wTmp;
	uint32 dwOldTmp;
	uint8 byNo;
	uint8 len=0,num=byLen/2;
	uint8 data[60] = {0};

	data[len++] = dt_array;
	data[len++] = num;
	for(byNo=0;byNo<num;byNo++)
	{
		wTmp	= MW(pBuf[1],pBuf[0]);
		data[len++] = dt_long_unsigned;
		len	+= gdw698Buf_long_unsigned(&data[len],&wTmp,TD21);

		if((byNo>=3)&&(byNo<=6))
		{
			if(mpReadMeterData(wMPNo,10+byNo,&dwOldTmp))
			{
				if((uint16)dwOldTmp != wTmp)
				{
					if (byNo == 6)
						continue;
						/*
						if((dwOldTmp&BIT0)&&((wTmp&BIT0) == 0))
						SetFlag(MSFTMP_SYINFOA+byNo-3);//失压恢复
						if((dwOldTmp&BIT3)&&((wTmp&BIT3) == 0))
						SetFlag(MSFTMP_SLINFOA+byNo-3);//失流恢复
						if((dwOldTmp&BIT7)&&(!(wTmp&BIT7)))
						SetFlag(MSFTMP_DXINFOA+byNo-3);//断相恢复
					*/
				}
			}
		}
		if(byNo < 7)
			WriteMeterData(wMPNo,10+byNo,wTmp);
		pBuf += 2;
	}
	db_WriteRecordData(wMPNo,pPara->dwMainOad|0x000000FF,pPara->dwDataSaveTime,data,len);
}

static void _Rx_OpenBox(TMasterFramePara *pPara,uint16 wMPNo,uint8 byNo,uint8 *pBuf,uint8 byLen)
{//开端钮盖
	TMDLT645 *p=(TMDLT645 *)pPara->App;
	uint8 byI;
	TTime Time,ETime;
	uint32 dwTmp,Array[17],Data[3];

    if(byNo == 0)
	{
		dwTmp = DWBcd2Bin(MDW(0,pBuf[2],pBuf[1],pBuf[0]));
		if(pPara->wTaskType == TT_EVENT_CJ)
		{
			if(dwTmp)
			{
				uint32 dwOldTmp=0;
				uint8 num = 0;
				if(ReadPre(wMPNo,25,&dwOldTmp)) //TODO 后面统一整理事件数据的存放
				{
					if(dwTmp >= dwOldTmp)
						num = min(dwTmp-dwOldTmp,10);
					else
						num = 1;
				}
				else
					num = 1;
				if(num)
				{
					SetFlagEx(MSF_OPENBOX_INFO,pPara->cj_Flags);
					_SetEventIncInfo(pPara,MSF_OPENBOX_INFO,num);
				}
			}
			WritePre(wMPNo,25,dwTmp);
		}
		else
		{
			p->dwOpenNum1 = dwTmp;
			SetFlagEx(MSF_OPENBOX_INFO,pPara->cj_Flags);
		}
	}
	if(byNo == 1)
	{
		Time.wMSec = 0;
		Time.Sec  = Bcd2Bin((uint8)(pBuf[0]&0x7F));
		Time.Min  = Bcd2Bin((uint8)(pBuf[1]&0x7F));
		Time.Day  = Bcd2Bin((uint8)(pBuf[3]&0x3F));
		Time.Hour = Bcd2Bin((uint8)(pBuf[2]&0x3F));
		Time.Mon  = Bcd2Bin((uint8)(pBuf[4]&0x1F));
		Time.wYear= (uint16)(Bcd2Bin(pBuf[5]) + 2000);
        pBuf += 6;
		Data[0]	 = p->dwOpenNum1;
		Data[1] = Time2Sec(&Time);

		ETime.wMSec = 0;
		ETime.Sec  = Bcd2Bin((uint8)(pBuf[0]&0x7F));
		ETime.Min  = Bcd2Bin((uint8)(pBuf[1]&0x7F));
		ETime.Hour = Bcd2Bin((uint8)(pBuf[2]&0x3F));
		ETime.Day  = Bcd2Bin((uint8)(pBuf[3]&0x3F));
		ETime.Mon  = Bcd2Bin((uint8)(pBuf[4]&0x1F));
		ETime.wYear= (uint16)(Bcd2Bin(pBuf[5]) + 2000);
		pBuf += 6;

		Data[2] = Time2Sec(&ETime);
		for(byI=0;byI<12;byI++)
		{
			Array[byI] = 10*DWBcd2Bin(MDW(pBuf[3],pBuf[2],pBuf[1],pBuf[0]));
			pBuf += 4;
		}

		//该数据无上行要求,不写库 直接生成事件
		WriteOpen(wMPNo,0,BIT1,Data,Array);
	}
}

static void _Rx_Open(TMasterFramePara *pPara,uint16 wMPNo,uint8 byNo,uint8 *pBuf,uint8 byLen)
{//开表盖
	TMDLT645 *p=(TMDLT645 *)pPara->App;
	uint8 byI;
	TTime Time,ETime;
	uint32 dwTmp,Array[17],Data[3];

    if(byNo == 0)
	{
		dwTmp = DWBcd2Bin(MDW(0,pBuf[2],pBuf[1],pBuf[0]));
		if(pPara->wTaskType == TT_EVENT_CJ)
		{
			if(dwTmp)
			{
				uint32 dwOldTmp=0;
				uint8 num = 0;
				if(ReadPre(wMPNo,8,&dwOldTmp))
				{
					if(dwTmp >= dwOldTmp)
						num = min(dwTmp-dwOldTmp,10);
					else
						num = 1;
				}
				else
					num = 1;
				if(num)
				{
					SetFlagEx(MSF_OPEN_LAST,pPara->cj_Flags);
					_SetEventIncInfo(pPara,MSF_OPEN_LAST,num);
				}
			}
			WritePre(wMPNo,8,dwTmp);
		}
		else
		{
			p->dwOpenNum = dwTmp;
			SetFlagEx(MSF_OPEN_LAST,pPara->cj_Flags);
		}
	}
	if(byNo == 1)
	{
		Time.wMSec = 0;
		Time.Sec  = Bcd2Bin((uint8)(pBuf[0]&0x7F));
		Time.Min  = Bcd2Bin((uint8)(pBuf[1]&0x7F));
		Time.Hour = Bcd2Bin((uint8)(pBuf[2]&0x3F));
		Time.Day  = Bcd2Bin((uint8)(pBuf[3]&0x3F));
		Time.Mon  = Bcd2Bin((uint8)(pBuf[4]&0x1F));
		Time.wYear= (uint16)(Bcd2Bin(pBuf[5]) + 2000);
        pBuf += 6;
		Data[0]  = p->dwOpenNum;
		Data[1]  = Time2Sec(&Time);

		ETime.wMSec = 0;
		ETime.Sec  = Bcd2Bin((uint8)(pBuf[0]&0x7F));
		ETime.Min  = Bcd2Bin((uint8)(pBuf[1]&0x7F));
		ETime.Hour = Bcd2Bin((uint8)(pBuf[2]&0x3F));
		ETime.Day  = Bcd2Bin((uint8)(pBuf[3]&0x3F));
		ETime.Mon  = Bcd2Bin((uint8)(pBuf[4]&0x1F));
		ETime.wYear= (uint16)(Bcd2Bin(pBuf[5]) + 2000);
		pBuf += 6;

		Data[2] = Time2Sec(&ETime);
		//开表盖前正向有功总电能
		for(byI=0;byI<12;byI++)
		{
			Array[byI] = 10*DWBcd2Bin(MDW(pBuf[3],pBuf[2],pBuf[1],pBuf[0]));
			pBuf += 4;
		}
		//该数据无上行要求,不写库 直接生成事件
		WriteOpen(wMPNo,1,BIT1,Data,Array);
	}
}

static void WriteSY_SL_DX(uint16 mpno,uint8 id,uint32 *base,uint32 *data)
{
	uint32 attr[7];

	if(base[0])
	{
		memset(attr,0,sizeof(attr));
		attr[0] = base[1];
		attr[1] = base[2];
		attr[2] = (uint32)(data[4]-data[0]);
		attr[3] = (uint32)(data[5]-data[1]);
		attr[4] = (uint32)(data[6]-data[2]);
		attr[5] = (uint32)(data[7]-data[3]);
		mpCSGWriteERD3(id,mpno,attr);
	}
}

static void _Rx_SY_DX_Event(TMasterFramePara *pPara,uint16 wMPNo,uint8 byNo,uint8 *pBuf,uint8 byLen)
{//失压、断相记录
//	TMDLT645 *p=(TMDLT645 *)pPara->App;
	uint8 byI;
	TTime Time,ETime;
	uint32 Array[8],Data[3];


	if((byNo == 4)||(byNo == 5)||(byNo == 6)||(byNo == 11)||(byNo == 12)||(byNo == 13))
	{
		//发生时间
		Time.wMSec = 0;
		Time.Sec  = Bcd2Bin((uint8)(pBuf[0]&0x7F));
		Time.Min  = Bcd2Bin((uint8)(pBuf[1]&0x7F));
		Time.Hour = Bcd2Bin((uint8)(pBuf[2]&0x3F));
		Time.Day  = Bcd2Bin((uint8)(pBuf[3]&0x3F));
		Time.Mon  = Bcd2Bin((uint8)(pBuf[4]&0x1F));
		Time.wYear= (uint16)(Bcd2Bin(pBuf[5]) + 2000);
		pBuf += 6;

		//发生前电能
		for(byI=0;byI<4;byI++)
		{
			Array[byI] = 10*DWBcd2Bin(MDW(pBuf[3],pBuf[2],pBuf[1],pBuf[0]));
			pBuf += 4;
		}
	//	Data[0]	 = p->dwOpenNum1;
		Data[0] =1;
		Data[1]  = Time2Sec(&Time);

        pBuf += (119 - 16);
		//结束时间
		ETime.wMSec = 0;
		ETime.Sec  = Bcd2Bin((uint8)(pBuf[0]&0x7F));
		ETime.Min  = Bcd2Bin((uint8)(pBuf[1]&0x7F));
		ETime.Hour = Bcd2Bin((uint8)(pBuf[2]&0x3F));
		ETime.Day  = Bcd2Bin((uint8)(pBuf[3]&0x3F));
		ETime.Mon  = Bcd2Bin((uint8)(pBuf[4]&0x1F));
		ETime.wYear= (uint16)(Bcd2Bin(pBuf[5]) + 2000);
		pBuf += 6;
		Data[2] = Time2Sec(&ETime);

		//发生后电能
		for(byI=0;byI<4;byI++)
		{
			Array[4+byI] = 10*DWBcd2Bin(MDW(pBuf[3],pBuf[2],pBuf[1],pBuf[0]));
			pBuf += 4;
		}
		WriteSY_SL_DX(wMPNo,byNo,Data,Array);
	}
}

static void _Rx_SL_Event(TMasterFramePara *pPara,uint16 wMPNo,uint8 byNo,uint8 *pBuf,uint8 byLen)
{//失流记录
//	TMDLT645 *p=(TMDLT645 *)pPara->App;
	uint8 byI;
	TTime Time,ETime;
	uint32 Array[8],Data[3];

	if((byNo == 7)||(byNo == 8)||(byNo == 9))
	{
		//发生时间
		Time.wMSec = 0;
		Time.Sec  = Bcd2Bin((uint8)(pBuf[0]&0x7F));
		Time.Min  = Bcd2Bin((uint8)(pBuf[1]&0x7F));
		Time.Hour = Bcd2Bin((uint8)(pBuf[2]&0x3F));
		Time.Day  = Bcd2Bin((uint8)(pBuf[3]&0x3F));
		Time.Mon  = Bcd2Bin((uint8)(pBuf[4]&0x1F));
		Time.wYear= (uint16)(Bcd2Bin(pBuf[5]) + 2000);
		pBuf += 6;

		//发生前电能
		for(byI=0;byI<4;byI++)
		{
			Array[byI] = 10*DWBcd2Bin(MDW(pBuf[3],pBuf[2],pBuf[1],pBuf[0]));
			pBuf += 4;
		}
		//	Data[0]	 = p->dwOpenNum1;
		Data[0] =1;
		Data[1]  = Time2Sec(&Time);

        pBuf += (103 - 16);
		//结束时间
		ETime.wMSec = 0;
		ETime.Sec  = Bcd2Bin((uint8)(pBuf[0]&0x7F));
		ETime.Min  = Bcd2Bin((uint8)(pBuf[1]&0x7F));
		ETime.Hour = Bcd2Bin((uint8)(pBuf[2]&0x3F));
		ETime.Day  = Bcd2Bin((uint8)(pBuf[3]&0x3F));
		ETime.Mon  = Bcd2Bin((uint8)(pBuf[4]&0x1F));
		ETime.wYear= (uint16)(Bcd2Bin(pBuf[5]) + 2000);
		pBuf += 6;
		Data[2] = Time2Sec(&ETime);

		//发生后电能
		for(byI=0;byI<4;byI++)
		{
			Array[4+byI] = 10*DWBcd2Bin(MDW(pBuf[3],pBuf[2],pBuf[1],pBuf[0]));
			pBuf += 4;
		}
		WriteSY_SL_DX(wMPNo,byNo,Data,Array);
	}
}

void _Rx_Vol_Cur_Err_Event(TMasterFramePara* pPara, uint16 wMPNo, uint8 byNo, uint8* pBuf, uint8 byLen)
{
	TTime STime, ETime;
	uint8 byI = 0;
	uint8 almNo=0xFF;
	uint32 dwData[23];
	uint32 dwBeginDD[16], dwEndDD[16];
	BOOL bIsBegin = TRUE;
	if ((byNo == 1)||(byNo == 4))
	{//电压逆相序 电流逆相序
		STime.wMSec = 0;
		STime.Sec = Bcd2Bin((uint8)(pBuf[0] & 0x7F));
		STime.Min = Bcd2Bin((uint8)(pBuf[1] & 0x7F));
		STime.Hour = Bcd2Bin((uint8)(pBuf[2] & 0x3F));
		STime.Day = Bcd2Bin((uint8)(pBuf[3] & 0x3F));
		STime.Mon = Bcd2Bin((uint8)(pBuf[4] & 0x1F));
		STime.wYear = (uint16)(Bcd2Bin(pBuf[5]) + 2000);
		pBuf += 6;
		for (byI = 0; byI < 16; byI++)
		{
			dwBeginDD[byI] = 10 * DWBcd2Bin(MDW(pBuf[3], pBuf[2], pBuf[1], pBuf[0]));
			pBuf += 4;
		}
		if (bIsBcdBuf(pBuf, 6))
		{//恢复
			bIsBegin = FALSE;
			ETime.wMSec = 0;
			ETime.Sec = Bcd2Bin((uint8)(pBuf[0] & 0x7F));
			ETime.Min = Bcd2Bin((uint8)(pBuf[1] & 0x7F));
			ETime.Hour = Bcd2Bin((uint8)(pBuf[2] & 0x3F));
			ETime.Day = Bcd2Bin((uint8)(pBuf[3] & 0x3F));
			ETime.Mon = Bcd2Bin((uint8)(pBuf[4] & 0x1F));
			ETime.wYear = (uint16)(Bcd2Bin(pBuf[5]) + 2000);
			pBuf += 6;
			for (byI = 0; byI < 16; byI++)
			{
				dwEndDD[byI] = 10 * DWBcd2Bin(MDW(pBuf[3], pBuf[2], pBuf[1], pBuf[0]));
				pBuf += 4;
			}
		}
		memset(dwData, 0xFF, sizeof(dwData));
		if (bIsBegin)
		{
			dwData[0] = Time2Sec(&STime);
			for (byI = 0; byI < 4; byI++)
			{
				dwData[byI + 1] = dwBeginDD[byI];
			}
		}
		else
		{
			dwData[0] = Time2Sec(&ETime);
			for (byI = 0; byI < 4; byI++)
			{
				dwData[byI + 1] = dwEndDD[byI];
			}
		}
		if (byNo == 1)
			almNo = 3;
		else if(byNo == 4)
			almNo = 0x7A;
		mpCSGWriteAlmARD2EX(wMPNo, almNo, dwData, (bIsBegin==TRUE)?1:0);
	}
}
void _Rx_ZeroLine_Err_Event(TMasterFramePara* pPara, uint16 wMPNo, uint8 byNo, uint8* pBuf, uint8 byLen)
{//零线电流异常事件
	TTime STime, ETime;
	uint8 byI = 0;
	uint8 almNo = 0x7B;
	uint32 dwData[23];
	BOOL bIsBegin = TRUE;
	memset(dwData, 0xFF, sizeof(dwData));
	STime.wMSec = 0;
	STime.Sec = Bcd2Bin((uint8)(pBuf[0] & 0x7F));
	STime.Min = Bcd2Bin((uint8)(pBuf[1] & 0x7F));
	STime.Hour = Bcd2Bin((uint8)(pBuf[2] & 0x3F));
	STime.Day = Bcd2Bin((uint8)(pBuf[3] & 0x3F));
	STime.Mon = Bcd2Bin((uint8)(pBuf[4] & 0x1F));
	STime.wYear = (uint16)(Bcd2Bin(pBuf[5]) + 2000);
	dwData[0] = Time2Sec(&STime);
	pBuf += 6;
	if (bIsBcdBuf(pBuf, 6))
	{//恢复
		bIsBegin = FALSE;
		ETime.wMSec = 0;
		ETime.Sec = Bcd2Bin((uint8)(pBuf[0] & 0x7F));
		ETime.Min = Bcd2Bin((uint8)(pBuf[1] & 0x7F));
		ETime.Hour = Bcd2Bin((uint8)(pBuf[2] & 0x3F));
		ETime.Day = Bcd2Bin((uint8)(pBuf[3] & 0x3F));
		ETime.Mon = Bcd2Bin((uint8)(pBuf[4] & 0x1F));
		ETime.wYear = (uint16)(Bcd2Bin(pBuf[5]) + 2000);
		dwData[0] = Time2Sec(&ETime);
		pBuf += 6;
		pBuf += 4*4;//跳过无功电能
	}
	for (byI = 0; byI < 2; byI++)
	{
		dwData[byI + 1] = 10 * DWBcd2Bin(MDW(pBuf[3], pBuf[2], pBuf[1], pBuf[0]));
		pBuf += 4;
	}
	mpCSGWriteAlmARD2EX(wMPNo, almNo, dwData, (bIsBegin == TRUE) ? 1 : 0);
}
static void _Rx_PwrOffEvent(TMasterFramePara *pPara,uint16 wMPNo,uint8 *pBuf,uint8 byLen)
{//电表停电记录
//	TMDLT645 *p=(TMDLT645 *)pPara->App;
	TTime STime,ETime;
	uint32 dwStime,dwEtime;

	//发生时间
	STime.wMSec = 0;
	STime.Sec  = Bcd2Bin((uint8)(pBuf[0]&0x7F));
	STime.Min  = Bcd2Bin((uint8)(pBuf[1]&0x7F));
	STime.Hour = Bcd2Bin((uint8)(pBuf[2]&0x7F));
	STime.Day  = Bcd2Bin((uint8)(pBuf[3]&0x7F));
	STime.Mon  = Bcd2Bin((uint8)(pBuf[4]&0x7F));
	STime.wYear= (uint16)(Bcd2Bin(pBuf[5]) + 2000);
	dwStime = Time2Sec(&STime);
	pBuf += 70;//时间6个字节，电能64个字节

	//结束时间
	ETime.wMSec = 0;
	ETime.Sec  = Bcd2Bin((uint8)(pBuf[0]&0x7F));
	ETime.Min  = Bcd2Bin((uint8)(pBuf[1]&0x7F));
	ETime.Hour = Bcd2Bin((uint8)(pBuf[2]&0x7F));
	ETime.Day  = Bcd2Bin((uint8)(pBuf[3]&0x7F));
	ETime.Mon  = Bcd2Bin((uint8)(pBuf[4]&0x7F));
	ETime.wYear= (uint16)(Bcd2Bin(pBuf[5]) + 2000);
	dwEtime = Time2Sec(&ETime);

	mpCSGWriteERD4(0x0A, wMPNo, dwStime, dwEtime);
}

static void _Rx_JlChipFail(TMasterFramePara *pPara,uint16 wMPNo,uint8 byNo,uint8 *pBuf,uint8 byLen)
{
	TMDLT645 *p=(TMDLT645 *)pPara->App;
	uint8 byI;
	TTime Time,ETime;
	uint32 dwTmp,Array[17],Data[3];

    if(byNo == 0)
	{
		dwTmp = DWBcd2Bin(MDW(0,pBuf[2],pBuf[1],pBuf[0]));
		p->dwJLFailNum = dwTmp;
		SetFlagEx(MSF_JLFAIL_INFO,pPara->cj_Flags);
		return;
	}
	if(byNo == 1)
	{
		Time.wMSec = 0;
		Time.Sec  = Bcd2Bin((uint8)(pBuf[0]&0x7F));
		Time.Min  = Bcd2Bin((uint8)(pBuf[1]&0x7F));
		Time.Day  = Bcd2Bin((uint8)(pBuf[3]&0x3F));
		Time.Hour = Bcd2Bin((uint8)(pBuf[2]&0x3F));
		Time.Mon  = Bcd2Bin((uint8)(pBuf[4]&0x1F));
		Time.wYear= (uint16)(Bcd2Bin(pBuf[5]) + 2000);
        pBuf += 6;
		Data[0]	 = p->dwJLFailNum;
		Data[1] = Time2Sec(&Time);

		ETime.wMSec = 0;
		ETime.Sec  = Bcd2Bin((uint8)(pBuf[0]&0x7F));
		ETime.Min  = Bcd2Bin((uint8)(pBuf[1]&0x7F));
		ETime.Hour = Bcd2Bin((uint8)(pBuf[2]&0x3F));
		ETime.Day  = Bcd2Bin((uint8)(pBuf[3]&0x3F));
		ETime.Mon  = Bcd2Bin((uint8)(pBuf[4]&0x1F));
		ETime.wYear= (uint16)(Bcd2Bin(pBuf[5]) + 2000);
		pBuf += 6;

		Data[2] = Time2Sec(&ETime);
		for(byI=0;byI<4;byI++)
		{
			Array[byI] = 10*DWBcd2Bin(MDW(pBuf[3],pBuf[2],pBuf[1],pBuf[0]));
			pBuf += 4;
		}

		//该数据无上行要求,不写库 直接生成事件
		WriteOpen(wMPNo,3,BIT1,Data,Array);
	}
}

static void _Rx_PwrOffNum(TMasterFramePara *pPara,uint16 wMPNo,uint8 *pBuf,uint8 byLen)
{//掉电总次数
	uint32 dwCount;

	//将BCD转化为二进制
	dwCount	= MDW(0, pBuf[2],pBuf[1],pBuf[0]);
	dwCount	= DWBcd2Bin(dwCount);
//	if(pPara->wTaskType == TT_EVENT_CJ)
	{
		if(dwCount)
		{
			uint32 dwOldTmp=0;
			uint8 num = 0;
			if(ReadPre(wMPNo,28,&dwOldTmp))
			{
				if(dwCount >= dwOldTmp)
					num = min(dwCount-dwOldTmp,10);
				else
					num = 1;
			}
			else
				num = 1;
			if(num)
			{
				SetFlagEx(MSF_PWROFF_INFO,pPara->cj_Flags);
				_SetEventIncInfo(pPara,MSF_PWROFF_INFO,num);
			}
		}
	}
	WritePre(wMPNo,28,dwCount);
}

static void _Rx_CortTime(TMasterFramePara *pPara,uint16 wMPNo,uint8 *pBuf,uint8 byLen)
{//校时
	uint32 dwCount;

	//将BCD转化为二进制
	dwCount	= MDW(0, pBuf[2],pBuf[1],pBuf[0]);
	dwCount	= DWBcd2Bin(dwCount);
	if(pPara->wTaskType == TT_EVENT_CJ)
	{
		if(dwCount)
		{
			uint32 dwOldTmp=0;
			uint8 num = 0;
			if(ReadPre(wMPNo,21,&dwOldTmp))
			{
				if(dwCount >= dwOldTmp)
					num = min(dwCount-dwOldTmp,10);
				else
					num = 1;
			}
			else
				num = 1;
			if(num)
			{
				SetFlagEx(MSF_CORTTM_INFO,pPara->cj_Flags);
				_SetEventIncInfo(pPara,MSF_CORTTM_INFO,num);
			}
		}
	}
	WritePre(wMPNo,21,dwCount);
}

static void _Rx_ClrXLNum(TMasterFramePara *pPara,uint16 wMPNo,uint8 *pBuf,uint8 byLen)
{
	TMDLT645 *p=(TMDLT645 *)pPara->App;
	uint32 dwCount;

	//将BCD转化为二进制
	dwCount	= MDW(0, pBuf[2],pBuf[1],pBuf[0]);
	dwCount	= DWBcd2Bin(dwCount);
	p->dwXLClrNum	= dwCount;
	WriteMeterData(wMPNo,3,p->dwXLClrNum);
	SetFlagEx(MSF_XLCLR_INFO,pPara->cj_Flags);
}

static void _Rx_clearNum(TMasterFramePara *pPara,uint16 wMPNo,uint8 *pBuf,uint8 byLen)
{//电表清零总次数
	TMDLT645 *p=(TMDLT645 *)pPara->App;
	uint32 dwCount;

	//将BCD转化为二进制
	dwCount	= MDW(0, pBuf[2],pBuf[1],pBuf[0]);
	dwCount	= DWBcd2Bin(dwCount);
	p->dwXLClrNum	= dwCount;
	if(pPara->wTaskType == TT_EVENT_CJ)
	{
		if(dwCount)
		{
			uint32 dwOldTmp=0;
			uint8 num = 0;
			if(mpReadMeterData(wMPNo,18,&dwOldTmp))
			{
				if(dwCount >= dwOldTmp)
					num = min(dwCount-dwOldTmp,10);
				else
					num = 1;
			}
			else
				num = 1;
			if(num)
			{
				SetFlagEx(MSF_CLEAR_INFO,pPara->cj_Flags);
				_SetEventIncInfo(pPara,MSF_CLEAR_INFO,num);
			}
		}
	}
	WriteMeterData(wMPNo,18,p->dwXLClrNum);
}


static void _Rx_XLXlrTm(TMasterFramePara *pPara,uint16 wMPNo,uint8 *pBuf,uint8 byLen)
{
	TTime Time;

	//将BCD转化为二进制
	Time.Sec  = Bcd2Bin((uint8)(pBuf[0]&0x7f));
	Time.Min  = Bcd2Bin((uint8)(pBuf[1]&0x7f));
	Time.Hour = Bcd2Bin((uint8)(pBuf[2]&0x3f));
	Time.Day  = Bcd2Bin((uint8)(pBuf[3]&0x3f));
	Time.Mon  = Bcd2Bin((uint8)(pBuf[4]&0x1f));
	Time.wYear=(uint16)(Bcd2Bin(pBuf[5]) + 2000);
	Time.wMSec= 0;
	if(TimeIsValid(&Time))
	{
		WriteMeterData(wMPNo,2,Time2Sec(&Time));
	}
}

static void _Rx_Constant(TMasterFramePara *pPara,uint16 wMPNo,uint8 byNo,uint8 *pBuf,uint8 byLen)
{
	TMDLT645 *p=(TMDLT645 *)pPara->App;
	uint8 byI,byNum=(uint8)(byLen/3);
	uint32 dwDD;

	for(byI=0;((byI<2)&&(byI<byNum));byI++)
	{
		p->dwProgFlag	|= 1<<(byNo+4);
		//将BCD转化为二进制
		dwDD = MDW(0,pBuf[2],pBuf[1],pBuf[0]);
		dwDD = DWBcd2Bin(dwDD);
		WriteMeterCfg(wMPNo,(uint32)(1+byNo),dwDD);

		byNo++;
		pBuf	+= 3;
	}
}

static void _Rx_tmProNum(TMasterFramePara *pPara,uint16 wMPNo,uint8 *pBuf,uint8 byLen)
{
	uint32 dwCount;

	//将BCD转化为二进制
	dwCount	= MDW(0, pBuf[2],pBuf[1],pBuf[0]);
	dwCount	= DWBcd2Bin(dwCount);
	WriteMeterData(wMPNo,24,dwCount);
}

static void _Rx_flProNum(TMasterFramePara *pPara,uint16 wMPNo,uint8 *pBuf,uint8 byLen)
{
	uint32 dwCount;
	uint32 last;

	//将BCD转化为二进制
	dwCount	= MDW(0, pBuf[2],pBuf[1],pBuf[0]);
	dwCount	= DWBcd2Bin(dwCount);
	if(mpReadMeterData(wMPNo,32,&last))
	{
		if(last != dwCount)
		{
			SetFlagEx(MSF_FL_PROINFO,pPara->cj_Flags);
		}
	}
	WriteMeterData(wMPNo,32,dwCount);
}

static void _Rx_flProInfo(TMasterFramePara *pPara,uint16 wMPNo,uint8 *pBuf,uint8 byLen)
{
	TTime tTime;
	uint32 revRime,lastTime;

	if (byLen < 6)
		return;
	tTime.Sec  = Bcd2Bin((uint8)((pBuf[0])&0x7f));
	tTime.Min  = Bcd2Bin((uint8)((pBuf[1])&0x7f));
	tTime.Hour = Bcd2Bin((uint8)((pBuf[2])&0x3f));
	tTime.Day  = Bcd2Bin((uint8)((pBuf[3])&0x3f));
	tTime.Mon  = Bcd2Bin((uint8)((pBuf[4])&0x1f));
	tTime.wYear= Bcd2Bin(pBuf[5]) + 2000;
	tTime.wMSec= 0;
	revRime = Time2Sec(&tTime);

	byLen -= 6;
	pBuf += 6;

	if(mpReadMeterData(wMPNo,33,&lastTime))
	{
		if(lastTime != revRime)
			mpCSGWriteAlmARD23(wMPNo,0x4F,pBuf,byLen);
	}
	WriteMeterData(wMPNo,32,revRime);
}

static void _Rx_broadcastNum(TMasterFramePara *pPara,uint16 wMPNo,uint8 *pBuf,uint8 byLen)
{
	uint32 dwCount;
	uint32 last=0,tTime;

	//将BCD转化为二进制
	dwCount	= MDW(0, pBuf[2],pBuf[1],pBuf[0]);
	dwCount	= DWBcd2Bin(dwCount);
	if(!mpReadMeterData(wMPNo,35,&last))
		last = 0;
	if(dwCount != 0)
	{//本次次数不为0
		if((last != dwCount)||(!mpReadMeterData(wMPNo,36,&tTime)))
		{//次数变化，或者第一次
//			printf("MP %d last %d now %d \n",wMPNo,last,dwCount);
			SetFlagEx(MSF_BROAD_INFO,pPara->cj_Flags);
		}
	}
	else if(!mpReadMeterData(wMPNo,36,&tTime))
	{//次数为0,且无数据时，广播时间默认为0
//		app_Trace("broad time set 0");
		WriteMeterData(wMPNo,36,0);
	}
	WriteMeterData(wMPNo,35,dwCount);
}

static void _Rx_broadcastInfo(TMasterFramePara *pPara,uint16 wMPNo,uint8 *pBuf,uint8 byLen)
{
	TTime tTime;
	uint32 revRime;

	if (byLen < 6)
		return;
	tTime.Sec  = Bcd2Bin((uint8)((pBuf[0])&0x7f));
	tTime.Min  = Bcd2Bin((uint8)((pBuf[1])&0x7f));
	tTime.Hour = Bcd2Bin((uint8)((pBuf[2])&0x3f));
	tTime.Day  = Bcd2Bin((uint8)((pBuf[3])&0x3f));
	tTime.Mon  = Bcd2Bin((uint8)((pBuf[4])&0x1f));
	tTime.wYear= Bcd2Bin(pBuf[5]) + 2000;
	tTime.wMSec= 0;
	revRime = Time2Sec(&tTime);
	WriteMeterData(wMPNo,36,revRime);
}

//招当前ERD1的事件内容
#define DI_SIZE	  4
void RX_ProgRet(TMasterFramePara *pPara,uint16 wMPNo,uint32 dwDataType,uint8 *pBuf,uint8 byLen)
{
	TMDLT645 *p=(TMDLT645 *)pPara->App;
	uint8 byI,*pByte;

	if((p->LastProgInfo.byIndex == 0)
		||(wMPNo != p->LastProgInfo.wMPNo))
	{//当前非测量点或并未抄读数据
		return;
	}
	if (p->LastProgInfo.byCurSize >= MAX_ERD1_BUF_SIZE)
	{//数据标志写满了
		mpCSGWriteERD1(&p->LastProgInfo);
		memset(&p->LastProgInfo,0,sizeof(TLastProgInfo));
		return;
	}
	if(p->LastProgInfo.DISets[p->LastProgInfo.byIndex -1] == dwDataType)
	{//说明是需要招的数据
		memcpy(p->LastProgInfo.buf+p->LastProgInfo.byCurSize,&dwDataType,sizeof(uint32));
		pByte = p->LastProgInfo.buf+p->LastProgInfo.byCurSize+4;
		for (byI = 0; byI < byLen ; byI++)
		{//这里测试的时候注意是否需要逆序数据
			pByte[byI] = pBuf[byI];
		}
		p->LastProgInfo.byCurSize += (byLen+4);
		p->LastProgInfo.byIndex -- ;
		if (0 == p->LastProgInfo.byIndex )
		{//数据已经全部抄读回来
			mpCSGWriteERD1(&p->LastProgInfo);
			memset(&p->LastProgInfo,0,sizeof(TLastProgInfo));
		}
	}
}

//柔控开关机状态
static void _Rx_flexible_uint8(TMasterFramePara *pPara,uint16 wMPNo,uint8 *pBuf,uint8 byLen)
{
	uint8 len = 0;
	uint8 data[4] = {0};

	data[len++] = dt_octet_str;
	data[len++] = 1;
	data[len++] = pBuf[0];
	db_WriteRecordData(wMPNo,pPara->dwMainOad,pPara->dwDataSaveTime,data,(uint16)len);
}

//柔控工作模式
static void _Rx_flexible_uint16(TMasterFramePara *pPara,uint16 wMPNo,uint8 *pBuf,uint8 byLen)
{
	uint8 len = 0;
	uint8 data[4] = {0};

	data[len++] = dt_octet_str;
	data[len++] = 2;
	memcpy(&data[len],pBuf,2);
	len+=2;
	db_WriteRecordData(wMPNo,pPara->dwMainOad,pPara->dwDataSaveTime,data,(uint16)len);
}

static void _Rx_flexible_octstr(TMasterFramePara *pPara,uint16 wMPNo,uint8 *pBuf,uint8 byLen)
{
	uint32 datalen;
	uint8 len = 0;
	uint8 data[256] = {0};

//	Trace("data %08X len %d",pPara->dwMainOad,byLen);
	data[len++] = dt_octet_str;
	datalen = byLen;
	len+=gdw698Buf_Num(&data[len],&datalen,TD21);
	memcpy(&data[len],pBuf,byLen);
	len+=byLen;
	db_WriteRecordData(wMPNo,pPara->dwMainOad,pPara->dwDataSaveTime,data,(uint16)len);
}

static void _Rx_AC_QulityNum(TMasterFramePara *pPara,uint16 wMPNo,uint8 byNo,uint8 *pBuf,uint8 byLen)
{
	uint32 dwCount;
	uint32 dwTmp;
	uint32 dwNo;

	//将BCD转化为二进制
	dwCount	= MDW(0, pBuf[2],pBuf[1],pBuf[0]);
	dwCount	= DWBcd2Bin(dwCount);

	dwNo = (uint32)(32+byNo);

	if(dwCount)
	{
		if(ReadPre(wMPNo,dwNo,&dwTmp))
		{
			if (dwCount != dwTmp)
				SetFlagEx((uint32)(MSF_U_BREAK_INFO+byNo),pPara->cj_Flags);
		}
	}

	WritePre(wMPNo,dwNo,dwCount);
}

static void _Rx_AC_QulityInfo(TMasterFramePara *pPara,uint16 wMPNo,uint8 byType,uint8 byNo,uint8 *pBuf,uint8 byLen)
{
	uint32 dwTmp;
	uint16 wTmp;
	TTime tTime;
	TCsgAlm tCsgAlm;

	if (byLen < 14)
		return;

	wTmp = MW(pBuf[1]&0x0F,pBuf[0]);
	tTime.wMSec= WBcd2Bin(wTmp);
	tTime.Sec  = Bcd2Bin((uint8)(pBuf[2]&0x7F));
	tTime.Min  = Bcd2Bin((uint8)(pBuf[3]&0x7F));
	tTime.Hour = Bcd2Bin((uint8)(pBuf[4]&0x3F));
	tTime.Day  = Bcd2Bin((uint8)(pBuf[5]&0x3F));
	tTime.Mon  = Bcd2Bin((uint8)(pBuf[6]&0x1F));
	tTime.wYear= (uint16)(Bcd2Bin(pBuf[7]) + 2000);
	memset(&tCsgAlm,0,sizeof(TCsgAlm));
	tCsgAlm.Head.byStatus = 1;
	tCsgAlm.Head.byType = 20;
	tCsgAlm.Head.byAlmNo = (uint8)(0x80+byNo);
	tCsgAlm.Head.wMPNo = wMPNo;
	tCsgAlm.Head.nTimeMs = Time2MSec(&tTime);
	tCsgAlm.Ard.Ard20.byType = byType;

	dwTmp = MDW(0,pBuf[10],pBuf[9],pBuf[8]);
	dwTmp = DWBcd2Bin(dwTmp);
	wTmp = (uint16)(dwTmp/10);
	tCsgAlm.Ard.Ard20.wVol = wTmp;

	dwTmp = MDW(0,pBuf[13],pBuf[12],pBuf[11]);
	dwTmp = DWBcd2Bin(dwTmp);
	tCsgAlm.Ard.Ard20.wDurationpe = (uint16)dwTmp;
	csgWriteAlm(wMPNo,&tCsgAlm);
}

static void _Rx_FK_Num(TMasterFramePara *pPara,uint16 wMPNo,uint8 id,uint8 *pBuf,uint8 byLen)
{
	uint32 dwCount;
	uint32 dwTmp;
	uint32 dwNo;

	//将BCD转化为二进制
	dwCount	= MDW(0, pBuf[2],pBuf[1],pBuf[0]);
	dwCount	= DWBcd2Bin(dwCount);

	dwNo = (uint32)id;

//	app_Trace("fk %c count %d",id+'A',dwCount);
	if(dwCount)
	{
		if(mpReadOtherData(wMPNo,dwNo,&dwTmp))
		{
//			app_Trace("fk %c old count %d",id+'A',dwTmp);
			if (dwCount != dwTmp)
				SetFlagEx((uint32)(MSF_U_FK_INFOA+id),pPara->cj_Flags);
		}
	}
	WriteOtherData(wMPNo,dwNo,dwCount);
}

static void _Rx_FK_Info(TMasterFramePara *pPara,uint16 wMPNo,uint8 id,uint8 *pBuf,uint8 byLen)
{
	TCsgAlm tCsgAlm;
	TTime tTime;

	if (byLen < 14)
		return;
	tTime.Sec  = Bcd2Bin((uint8)(pBuf[0]&0x7F));
	tTime.Min  = Bcd2Bin((uint8)(pBuf[1]&0x7F));
	tTime.Hour = Bcd2Bin((uint8)(pBuf[2]&0x3F));
	tTime.Day  = Bcd2Bin((uint8)(pBuf[3]&0x3F));
	tTime.Mon  = Bcd2Bin((uint8)(pBuf[4]&0x1F));
	tTime.wYear= (uint16)(Bcd2Bin(pBuf[5]) + 2000);

	memset(&tCsgAlm,0,sizeof(TCsgAlm));
	tCsgAlm.Head.byStatus = 1;
	tCsgAlm.Head.byType = 14;
	tCsgAlm.Head.byAlmNo = (uint8)(0x48+id);
	tCsgAlm.Head.wMPNo = wMPNo;
	tCsgAlm.Head.nTimeMs = Time2Sec(&tTime);
//	app_Trace("write fk %c alm ",id+'A');
	csgWriteAlm(wMPNo,&tCsgAlm);
}

uint32 _EventProcess(TMasterFramePara *pPara,uint32 dataFlag,uint32 dataId)
{//全事件采集过程处理，返回应该采集的上X次事件标识
	TMDLT645 *pApp=(TMDLT645 *)pPara->App;
	uint32 OutId = dataId;

	if(dataFlag == pApp->event_flag)
	{
		if(pApp->event_cur_idx < pApp->event_inc_num)
		{
			OutId = dataId+pApp->event_cur_idx;
			pApp->event_cur_idx++;
			if(pApp->event_cur_idx < pApp->event_inc_num)
			{//还有后续事件要采集
                SetFlagEx(dataFlag,pPara->cj_Flags);
			}
		}
	}
	else
	{
		pApp->event_cur_idx = pApp->event_inc_num = 0;
	}
	return OutId;
}

void _SetEventIncInfo(TMasterFramePara *pPara,uint32 dataflag,uint8 incNum)
{//设置事件新增次数
	TMDLT645 *pApp=(TMDLT645 *)pPara->App;

	pApp->event_inc_num = incNum;
	pApp->event_cur_idx = 0;
	pApp->event_flag    = dataflag;
}

BOOL _IsEventID(uint8 type,uint32 dataId)
{//是否为事件标识（type 0-次数 1-记录）
	uint16 oi = HIWORD(dataId);
	BOOL bRc = FALSE;

	switch(oi)
	{
	case 0x1001: //A相失压
	case 0x1002: //B相失压
	case 0x1003: //C相失压
	case 0x1101: //A相欠压
	case 0x1102: //B相欠压
	case 0x1103: //C相欠压
	case 0x1201: //A相过压
	case 0x1202: //B相过压
	case 0x1203: //C相过压
	case 0x1301: //A相断相
	case 0x1302: //B相断相
	case 0x1303: //C相断相
	case 0x1400: //电压逆相序
    case 0x1500: //电流逆相序
	case 0x1600: //电压不平衡
	case 0x1700: //电流不平衡
    case 0x1801: //A相失流
	case 0x1802: //B相失流
	case 0x1803: //C相失流
	case 0x1901: //A相过流
	case 0x1902: //B相过流
	case 0x1903: //C相过流
	case 0x1A01: //A相断流
	case 0x1A02: //B相断流
	case 0x1A03: //C相断流
	case 0x1B01: //A相功率反向
	case 0x1B02: //B相功率反向
	case 0x1B03: //C相功率反向
    case 0x1C01: //A相过载
	case 0x1C02: //B相过载
	case 0x1C03: //C相过载
    case 0x1D00: //跳闸记录
	case 0x1E00: //合闸记录
	case 0x1F00: //总功率因数超下限
	case 0x1F01: //A相功率因数超下限
	case 0x1F02: //B相功率因数超下限
	case 0x1F03: //C相功率因数超下限
	case 0x2000: //电流严重不平衡
	case 0x2300: //停电抄表电池欠压
		if(type == 0)
		{
			if(LOWORD(dataId) == 0x0001)
				bRc = TRUE;
		}
		else
		{
			if(LHBYTE(dataId) > 0)
				bRc = TRUE;
		}
		break;
	case 0x2100: //潮流反向0000
	case 0x2200: //时钟电池欠压0000
	case 0x0305: //全失压记录
	case 0x0306: //辅助电源失电记录
		if(type == 0)
		{
			if(LOWORD(dataId) == 0x0000)
				bRc = TRUE;
		}
		else
		{
			if(LLBYTE(dataId) > 0)
				bRc = TRUE;
		}
		break;
	case 0x0311: //停电记录
		if(type == 0)
		{
			if(LOWORD(dataId) == 0x0000)
				bRc = TRUE;
		}
		else
		{
			if(LHBYTE(dataId) > 0)
				bRc = TRUE;
		}
		break;
	case 0x0330: //编程记录,电表清零，需量清零，事件清零，校时记录......开表盖...
		if(type == 0)
		{
			if(LLBYTE(dataId) == 0x00)
				bRc = TRUE;
		}
		else
		{
			if(LLBYTE(dataId) > 0)
				bRc = TRUE;
		}
		break;
	}
	return bRc;
}

static BOOL _event_RxMonitor(uint16 mpno,uint32 dataId,uint8 *pBuf)
{//事件记录接收
	TMDlt645Fm *pRxFm=(TMDlt645Fm *)pBuf;
	BOOL bRc = _IsEventID(1,dataId);
	uint8 len = 0;

	if(bRc)
	{
		len = (uint8)(pRxFm->byDataLen + 12);
		WriteMetEveBuf(mpno,pBuf,len);
	}
	return bRc;
}

static BOOL _IsSinglemp0610Block(uint16 wMPNo,uint32 dwID)
{
	CSG_METER_T *p_mp = pGetMeter(wMPNo);
	
	CHECKPTR(p_mp,FALSE);
	return ((p_mp->cfg.basic.ntype == 1) && ((dwID & 0xFFFF00FF) == 0x061000FF));
}

static uint8 _MapBlockToSingleDi(uint32 blockDi, uint32 *outDi)
{
    uint8 count = 0;
    switch(blockDi)
    {
    case 0x061001FF:
        outDi[count++] = 0x06100101;
        break;
    case 0x061002FF:
        outDi[count++] = 0x06100201;
        break;
    case 0x061003FF:
        outDi[count++] = 0x06100300;
        break;
    case 0x061005FF:
        outDi[count++] = 0x06100500;
        break;
    case 0x061006FF:
        outDi[count++] = 0x06100601;  // 正向有功
        outDi[count++] = 0x06100602;  // 反向有功
        break;
    }
    return count;
}

static void mdlt645_2007_RxMonitor(HPARA pPara,uint8 *pAddr,uint8 *pBuf)
{
	TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
	TMDLT645 *pApp=(TMDLT645 *)pFramePara->App;
	uint32 dwDI;
	uint8 byRLen,byErr;
	TMDlt645Fm *pRxFm=(TMDlt645Fm *)pBuf;
	uint8 *pRxData=(uint8 *)&pRxFm[1];
	uint8 *pRead=&pRxData[4];
	uint8 FrameBuf[256]={0}; //保存原始报文
	uint16 wMPNo;

	memcpy(FrameBuf,pBuf,min(pRxFm->byDataLen+12,256));
	pFramePara->rxValid	= 1;
	byRLen	= MDlt645_07_RxDeal(pBuf,&dwDI,&byErr);

	if(!csg_MPAddr2No(pRxFm->Addr,&wMPNo))
		return;
	//if(byErr == 0)
	{
		mpComResume(wMPNo);
	}
	if (byErr != 0)
	{
		if(byErr != 1)
			Trace("645 recv length[%d]err DI[%x]!!!",pBuf[9],dwDI);
		else if(byErr == 1)
		{
			if(HIWORD(pApp->last_cj_dataid)!=0x0610 && HIWORD(pApp->last_cj_dataid)!=0x0612)
				fresh_task_fail(wMPNo,pFramePara->wTaskNo,pFramePara->dwTaskTime,pApp->last_cj_dataid);
			if(_IsSinglemp0610Block(wMPNo,pApp->last_cj_dataid))
			{
				uint32 singleDi[4];
				uint16 flag, block_flag;
				uint8 i;
				uint8 cnt = _MapBlockToSingleDi(pApp->last_cj_dataid, singleDi);
				if(cnt)
				{
					//清除数据块标志位
					if(protocol_645_id2flag(&pApp->last_cj_dataid, &flag, &block_flag, TD12))
					{
						ClearFlagEx((uint32)block_flag, pFramePara->cj_Flags);
					}
					//设置单相表DI
					for(i = 0; i < cnt; i++)
					{
						if(protocol_645_id2flag(&singleDi[i], &flag, &block_flag, TD12))
						{
							SetFlagEx((uint32)block_flag, pFramePara->cj_Flags);
						}
					}
				}
			}
		}
		else
		{//对正反有无功电能在回应异常的情况下，需要检验是否需要重读
			if(HIWORD(pApp->last_cj_dataid)!=0x0610 && HIWORD(pApp->last_cj_dataid)!=0x0612)
				fresh_task_fail(wMPNo,pFramePara->wTaskNo,pFramePara->dwTaskTime,pApp->last_cj_dataid);
		}
		return;
	}
	pFramePara->dwMainOad = dwDI;
	if(pFramePara->wTaskType == TT_EVENT_CJ)
	{//全事件采集，如果为记录数据，直接写中继缓冲区
		if(_event_RxMonitor(wMPNo,dwDI,FrameBuf))
		{
			return;
		}
	}
	switch(dwDI)//TODO 临时
	{
	case 0x03700001: pFramePara->dwMainOad = 0xE1008010; break;
	case 0x03700101: pFramePara->dwMainOad = 0xE1008011; break;
	case 0x03700201: pFramePara->dwMainOad = 0xE1008012; break;
	case 0x03700301: pFramePara->dwMainOad = 0xE1008013; break;

	case 0x04000101:
	case 0x04000102: pFramePara->dwMainOad = 0x0400010C; break;
	}
	if(dwDI != 0x05060001)
	{
		uint32 csgId = protocol_CsgId2Dlt645Id(dwDI,TD21);
		/* 曲线仅在完整解码并保存后登记成功，空响应不能置位。 */
		if(HIWORD(csgId)!=0x0610 && HIWORD(csgId)!=0x0612)
			fresh_task_fail(wMPNo,pFramePara->wTaskNo,pFramePara->dwTaskTime,csgId);
	}
#if(1)
	RX_ProgRet(pFramePara,wMPNo,dwDI,pRead,byRLen);
#endif
	switch(dwDI)
	{
	case 0x04000101: _Rx_Date(pFramePara,wMPNo,pRead,byRLen);	return;//日期
	case 0x04000102: _Rx_Time(pFramePara,wMPNo,pRead,byRLen);	return;//时间
	case 0x0400010C: _Rx_DateTime(pFramePara,wMPNo,pRead,byRLen); return;

 /*  	case 0x0000FF01: _Rx_MonDD(pFramePara,wMPNo,55,pRead,byRLen);	return;
	case 0x0001FF01: _Rx_MonDD(pFramePara,wMPNo,0,pRead,byRLen);	return;
	case 0x0002FF01: _Rx_MonDD(pFramePara,wMPNo,5,pRead,byRLen);	return;
	case 0x0003FF01: _Rx_MonDD(pFramePara,wMPNo,10,pRead,byRLen);	return;
    case 0x0004FF01: _Rx_MonDD(pFramePara,wMPNo,15,pRead,byRLen);	return;
	case 0x0005FF01: _Rx_MonDD(pFramePara,wMPNo,20,pRead,byRLen);	return;
	case 0x0006FF01: _Rx_MonDD(pFramePara,wMPNo,25,pRead,byRLen);	return;
	case 0x0007FF01: _Rx_MonDD(pFramePara,wMPNo,30,pRead,byRLen);	return;
	case 0x0008FF01: _Rx_MonDD(pFramePara,wMPNo,35,pRead,byRLen);	return; */
		//分相计量数据
	case 0x00150001: _Rx_MonDD(pFramePara,wMPNo,40,pRead,byRLen);	return;
	case 0x00160001: _Rx_MonDD(pFramePara,wMPNo,43,pRead,byRLen);	return;
	case 0x00170001: _Rx_MonDD(pFramePara,wMPNo,46,pRead,byRLen);	return;
	case 0x00180001: _Rx_MonDD(pFramePara,wMPNo,49,pRead,byRLen);	return;
	case 0x00190001: _Rx_MonDD(pFramePara,wMPNo,MAX_DD_NUM,pRead,byRLen);	return;
	case 0x001A0001: _Rx_MonDD(pFramePara,wMPNo,MAX_DD_NUM,pRead,byRLen);	return;
	case 0x001B0001: _Rx_MonDD(pFramePara,wMPNo,MAX_DD_NUM,pRead,byRLen);	return;
	case 0x001C0001: _Rx_MonDD(pFramePara,wMPNo,MAX_DD_NUM,pRead,byRLen);	return;
	case 0x00290001: _Rx_MonDD(pFramePara,wMPNo,41,pRead,byRLen);	return;
	case 0x002A0001: _Rx_MonDD(pFramePara,wMPNo,44,pRead,byRLen);	return;
	case 0x002B0001: _Rx_MonDD(pFramePara,wMPNo,47,pRead,byRLen);	return;
	case 0x002C0001: _Rx_MonDD(pFramePara,wMPNo,50,pRead,byRLen);	return;
	case 0x002D0001: _Rx_MonDD(pFramePara,wMPNo,MAX_DD_NUM,pRead,byRLen);	return;
	case 0x002E0001: _Rx_MonDD(pFramePara,wMPNo,MAX_DD_NUM,pRead,byRLen);	return;
	case 0x002F0001: _Rx_MonDD(pFramePara,wMPNo,MAX_DD_NUM,pRead,byRLen);	return;
	case 0x00300001: _Rx_MonDD(pFramePara,wMPNo,MAX_DD_NUM,pRead,byRLen);	return;
	case 0x003D0001: _Rx_MonDD(pFramePara,wMPNo,42,pRead,byRLen);	return;
	case 0x003E0001: _Rx_MonDD(pFramePara,wMPNo,45,pRead,byRLen);	return;
	case 0x003F0001: _Rx_MonDD(pFramePara,wMPNo,48,pRead,byRLen);	return;
	case 0x00400001: _Rx_MonDD(pFramePara,wMPNo,51,pRead,byRLen);	return;
	case 0x00410001: _Rx_MonDD(pFramePara,wMPNo,MAX_DD_NUM,pRead,byRLen);	return;
	case 0x00420001: _Rx_MonDD(pFramePara,wMPNo,MAX_DD_NUM,pRead,byRLen);	return;
	case 0x00430001: _Rx_MonDD(pFramePara,wMPNo,MAX_DD_NUM,pRead,byRLen);	return;
	case 0x00440001: _Rx_MonDD(pFramePara,wMPNo,MAX_DD_NUM,pRead,byRLen);	return;
/*
	case 0x0101FF01: _Rx_MonXL07(pFramePara,wMPNo,0,pRead,byRLen);	return;
	case 0x0102FF01: _Rx_MonXL07(pFramePara,wMPNo,5,pRead,byRLen);	return;
	case 0x0103FF01: _Rx_MonXL07(pFramePara,wMPNo,10,pRead,byRLen);	return;
	case 0x0104FF01: _Rx_MonXL07(pFramePara,wMPNo,15,pRead,byRLen);	return;
	case 0x0105FF01: _Rx_MonXL07(pFramePara,wMPNo,20,pRead,byRLen);	return;
	case 0x0106FF01: _Rx_MonXL07(pFramePara,wMPNo,25,pRead,byRLen);	return;
	case 0x0107FF01: _Rx_MonXL07(pFramePara,wMPNo,30,pRead,byRLen);	return;
	case 0x0108FF01: _Rx_MonXL07(pFramePara,wMPNo,35,pRead,byRLen);	return;
	case 0x0109FF01: _Rx_MonXL07(pFramePara,wMPNo,40,pRead,byRLen);	return;
	case 0x010AFF01: _Rx_MonXL07(pFramePara,wMPNo,45,pRead,byRLen);	return;
*/

	case 0x0000ff00: _Rx_DD(pFramePara,wMPNo,55,pRead,byRLen);	return;
	case 0x00000000: _Rx_DD(pFramePara,wMPNo,55,pRead,byRLen);	return;
	case 0x00000100: _Rx_DD(pFramePara,wMPNo,56,pRead,byRLen);	return;
	case 0x00000200: _Rx_DD(pFramePara,wMPNo,57,pRead,byRLen);	return;
	case 0x00000300: _Rx_DD(pFramePara,wMPNo,58,pRead,byRLen);	return;
	case 0x00000400: _Rx_DD(pFramePara,wMPNo,59,pRead,byRLen);	return;

	case 0x0001ff00: _Rx_DD(pFramePara,wMPNo,0,pRead,byRLen);	return;
	case 0x00010000: _Rx_DD(pFramePara,wMPNo,0,pRead,byRLen);	return;
	case 0x00010100: _Rx_DD(pFramePara,wMPNo,1,pRead,byRLen);	return;
	case 0x00010200: _Rx_DD(pFramePara,wMPNo,2,pRead,byRLen);	return;
	case 0x00010300: _Rx_DD(pFramePara,wMPNo,3,pRead,byRLen);	return;
	case 0x00010400: _Rx_DD(pFramePara,wMPNo,4,pRead,byRLen);	return;

	case 0x0002ff00: _Rx_DD(pFramePara,wMPNo,5,pRead,byRLen);	return;
	case 0x00020000: _Rx_DD(pFramePara,wMPNo,5,pRead,byRLen);	return;
	case 0x00020100: _Rx_DD(pFramePara,wMPNo,6,pRead,byRLen);	return;
	case 0x00020200: _Rx_DD(pFramePara,wMPNo,7,pRead,byRLen);	return;
	case 0x00020300: _Rx_DD(pFramePara,wMPNo,8,pRead,byRLen);	return;
	case 0x00020400: _Rx_DD(pFramePara,wMPNo,9,pRead,byRLen);	return;

	case 0x0003ff00: _Rx_DD(pFramePara,wMPNo,10,pRead,byRLen);	return;
	case 0x00030000: _Rx_DD(pFramePara,wMPNo,10,pRead,byRLen);	return;
	case 0x00030100: _Rx_DD(pFramePara,wMPNo,11,pRead,byRLen);	return;
	case 0x00030200: _Rx_DD(pFramePara,wMPNo,12,pRead,byRLen);	return;
	case 0x00030300: _Rx_DD(pFramePara,wMPNo,13,pRead,byRLen);	return;
	case 0x00030400: _Rx_DD(pFramePara,wMPNo,14,pRead,byRLen);	return;

	case 0x0004ff00: _Rx_DD(pFramePara,wMPNo,15,pRead,byRLen);	return;
	case 0x00040000: _Rx_DD(pFramePara,wMPNo,15,pRead,byRLen);	return;
	case 0x00040100: _Rx_DD(pFramePara,wMPNo,16,pRead,byRLen);	return;
	case 0x00040200: _Rx_DD(pFramePara,wMPNo,17,pRead,byRLen);	return;
	case 0x00040300: _Rx_DD(pFramePara,wMPNo,18,pRead,byRLen);	return;
	case 0x00040400: _Rx_DD(pFramePara,wMPNo,19,pRead,byRLen);	return;

	case 0x0005ff00: _Rx_DD(pFramePara,wMPNo,20,pRead,byRLen);	return;
	case 0x00050000: _Rx_DD(pFramePara,wMPNo,20,pRead,byRLen);	return;
	case 0x00050100: _Rx_DD(pFramePara,wMPNo,21,pRead,byRLen);	return;
	case 0x00050200: _Rx_DD(pFramePara,wMPNo,22,pRead,byRLen);	return;
	case 0x00050300: _Rx_DD(pFramePara,wMPNo,23,pRead,byRLen);	return;
	case 0x00050400: _Rx_DD(pFramePara,wMPNo,24,pRead,byRLen);	return;

	case 0x0006ff00: _Rx_DD(pFramePara,wMPNo,25,pRead,byRLen);	return;
	case 0x00060000: _Rx_DD(pFramePara,wMPNo,25,pRead,byRLen);	return;
	case 0x00060100: _Rx_DD(pFramePara,wMPNo,26,pRead,byRLen);	return;
	case 0x00060200: _Rx_DD(pFramePara,wMPNo,27,pRead,byRLen);	return;
	case 0x00060300: _Rx_DD(pFramePara,wMPNo,28,pRead,byRLen);	return;
	case 0x00060400: _Rx_DD(pFramePara,wMPNo,29,pRead,byRLen);	return;

	case 0x0007ff00: _Rx_DD(pFramePara,wMPNo,30,pRead,byRLen);	return;
	case 0x00070000: _Rx_DD(pFramePara,wMPNo,30,pRead,byRLen);	return;
	case 0x00070100: _Rx_DD(pFramePara,wMPNo,31,pRead,byRLen);	return;
	case 0x00070200: _Rx_DD(pFramePara,wMPNo,32,pRead,byRLen);	return;
	case 0x00070300: _Rx_DD(pFramePara,wMPNo,33,pRead,byRLen);	return;
	case 0x00070400: _Rx_DD(pFramePara,wMPNo,34,pRead,byRLen);	return;

	case 0x0008ff00: _Rx_DD(pFramePara,wMPNo,35,pRead,byRLen);	return;
	case 0x00080000: _Rx_DD(pFramePara,wMPNo,35,pRead,byRLen);	return;
	case 0x00080100: _Rx_DD(pFramePara,wMPNo,36,pRead,byRLen);	return;
	case 0x00080200: _Rx_DD(pFramePara,wMPNo,37,pRead,byRLen);	return;
	case 0x00080300: _Rx_DD(pFramePara,wMPNo,38,pRead,byRLen);	return;
	case 0x00080400: _Rx_DD(pFramePara,wMPNo,39,pRead,byRLen);	return;

	case 0x0009ff00: _Rx_DD(pFramePara,wMPNo,60,pRead,byRLen);	return;
	case 0x00090000: _Rx_DD(pFramePara,wMPNo,60,pRead,byRLen);	return;
	case 0x00090100: _Rx_DD(pFramePara,wMPNo,61,pRead,byRLen);	return;
	case 0x00090200: _Rx_DD(pFramePara,wMPNo,62,pRead,byRLen);	return;
	case 0x00090300: _Rx_DD(pFramePara,wMPNo,63,pRead,byRLen);	return;
	case 0x00090400: _Rx_DD(pFramePara,wMPNo,64,pRead,byRLen);	return;

	case 0x000Aff00: _Rx_DD(pFramePara,wMPNo,65,pRead,byRLen);	return;
	case 0x000A0000: _Rx_DD(pFramePara,wMPNo,65,pRead,byRLen);	return;
	case 0x000A0100: _Rx_DD(pFramePara,wMPNo,66,pRead,byRLen);	return;
	case 0x000A0200: _Rx_DD(pFramePara,wMPNo,67,pRead,byRLen);	return;
	case 0x000A0300: _Rx_DD(pFramePara,wMPNo,68,pRead,byRLen);	return;
	case 0x000A0400: _Rx_DD(pFramePara,wMPNo,69,pRead,byRLen);	return;
		//分相计量数据
	case 0x00150000: _Rx_DD(pFramePara,wMPNo,40,pRead,byRLen);	return;
	case 0x00160000: _Rx_DD(pFramePara,wMPNo,43,pRead,byRLen);	return;
	case 0x00170000: _Rx_DD(pFramePara,wMPNo,46,pRead,byRLen);	return;
	case 0x00180000: _Rx_DD(pFramePara,wMPNo,49,pRead,byRLen);	return;
	case 0x00290000: _Rx_DD(pFramePara,wMPNo,41,pRead,byRLen);	return;
	case 0x002A0000: _Rx_DD(pFramePara,wMPNo,44,pRead,byRLen);	return;
	case 0x002B0000: _Rx_DD(pFramePara,wMPNo,47,pRead,byRLen);	return;
	case 0x002C0000: _Rx_DD(pFramePara,wMPNo,50,pRead,byRLen);	return;
	case 0x003D0000: _Rx_DD(pFramePara,wMPNo,42,pRead,byRLen);	return;
	case 0x003E0000: _Rx_DD(pFramePara,wMPNo,45,pRead,byRLen);	return;
	case 0x003F0000: _Rx_DD(pFramePara,wMPNo,48,pRead,byRLen);	return;
	case 0x00400000: _Rx_DD(pFramePara,wMPNo,51,pRead,byRLen);	return;
		//精确电能
    case 0x0060FF00: _Rx_HP_DD(pFramePara,wMPNo,0,pRead,byRLen);   return;
	case 0x0061FF00: _Rx_HP_DD(pFramePara,wMPNo,0,pRead,byRLen);   return;
	case 0x0062FF00: _Rx_HP_DD(pFramePara,wMPNo,1,pRead,byRLen);   return;
	case 0x0063FF00: _Rx_HP_DD(pFramePara,wMPNo,1,pRead,byRLen);   return;
	case 0x0064FF00: _Rx_HP_DD(pFramePara,wMPNo,0,pRead,byRLen);   return;
	case 0x0065FF00: _Rx_HP_DD(pFramePara,wMPNo,0,pRead,byRLen);   return;
	case 0x0066FF00: _Rx_HP_DD(pFramePara,wMPNo,0,pRead,byRLen);   return;
	case 0x0067FF00: _Rx_HP_DD(pFramePara,wMPNo,0,pRead,byRLen);   return;
	case 0x0068FF00: _Rx_HP_DD(pFramePara,wMPNo,1,pRead,byRLen);   return;
	case 0x00710000: _Rx_HP_DD(pFramePara,wMPNo,0,pRead,byRLen);   return;
	case 0x00720000: _Rx_HP_DD(pFramePara,wMPNo,0,pRead,byRLen);   return;
	case 0x00750000: _Rx_HP_DD(pFramePara,wMPNo,0,pRead,byRLen);   return;
	case 0x00760000: _Rx_HP_DD(pFramePara,wMPNo,0,pRead,byRLen);   return;
	case 0x00770000: _Rx_HP_DD(pFramePara,wMPNo,0,pRead,byRLen);   return;
	case 0x00780000: _Rx_HP_DD(pFramePara,wMPNo,0,pRead,byRLen);   return;
	case 0x00500000: _Rx_HP_DD(pFramePara,wMPNo,0,pRead,byRLen);   return;

	case 0x0201ff00: _Rx_VCV(pFramePara,wMPNo,0,pRead,byRLen);	return;
	case 0x02010100: _Rx_VCV(pFramePara,wMPNo,0,pRead,byRLen);	return;
	case 0x02010200: _Rx_VCV(pFramePara,wMPNo,1,pRead,byRLen);	return;
	case 0x02010300: _Rx_VCV(pFramePara,wMPNo,2,pRead,byRLen);	return;

	case 0x0202ff00: _Rx_VCI(pFramePara,wMPNo,3,pRead,byRLen);	return;
	case 0x02020100: _Rx_VCI(pFramePara,wMPNo,3,pRead,byRLen);	return;
	case 0x02020200: _Rx_VCI(pFramePara,wMPNo,4,pRead,byRLen);	return;
	case 0x02020300: _Rx_VCI(pFramePara,wMPNo,5,pRead,byRLen);	return;

	case 0x0203ff00: _Rx_P07(pFramePara,wMPNo,6,pRead,byRLen);	return;
	case 0x02030000: _Rx_P07(pFramePara,wMPNo,6,pRead,byRLen);	return;
	case 0x02030100: _Rx_P07(pFramePara,wMPNo,7,pRead,byRLen);	return;
	case 0x02030200: _Rx_P07(pFramePara,wMPNo,8,pRead,byRLen);	return;
	case 0x02030300: _Rx_P07(pFramePara,wMPNo,9,pRead,byRLen);	return;

	case 0x0204ff00: _Rx_P07(pFramePara,wMPNo,10,pRead,byRLen);	return;
	case 0x02040000: _Rx_P07(pFramePara,wMPNo,10,pRead,byRLen);	return;
	case 0x02040100: _Rx_P07(pFramePara,wMPNo,11,pRead,byRLen);	return;
	case 0x02040200: _Rx_P07(pFramePara,wMPNo,12,pRead,byRLen);	return;
	case 0x02040300: _Rx_P07(pFramePara,wMPNo,13,pRead,byRLen);	return;

	case 0x0205ff00: _Rx_P07(pFramePara,wMPNo,25,pRead,byRLen);	return;
	case 0x02050000: _Rx_P07(pFramePara,wMPNo,25,pRead,byRLen);	return;
	case 0x02050100: _Rx_P07(pFramePara,wMPNo,26,pRead,byRLen);	return;
	case 0x02050200: _Rx_P07(pFramePara,wMPNo,27,pRead,byRLen);	return;
	case 0x02050300: _Rx_P07(pFramePara,wMPNo,28,pRead,byRLen);	return;

	case 0x0206ff00: _Rx_PE07(pFramePara,wMPNo,14,pRead,byRLen);	return;
	case 0x02060000: _Rx_PE07(pFramePara,wMPNo,14,pRead,byRLen);	return;
	case 0x02060100: _Rx_PE07(pFramePara,wMPNo,15,pRead,byRLen);	return;
	case 0x02060200: _Rx_PE07(pFramePara,wMPNo,16,pRead,byRLen);	return;
	case 0x02060300: _Rx_PE07(pFramePara,wMPNo,17,pRead,byRLen);	return;
	case 0x02800001: _Rx_VCI(pFramePara,wMPNo,30,pRead,byRLen);	    return;
	case 0x0220000D: _Rx_VCI(pFramePara,wMPNo,18,pRead,byRLen);	    return;
	case 0x02800002: _Rx_VCV(pFramePara,wMPNo,29,pRead,byRLen);	    return;
	case 0x02800007: _Rx_Temp(pFramePara,wMPNo,pRead,byRLen);	    return;
	case 0x0207FF00: _Rx_PhAngle(pFramePara,wMPNo,22,pRead,byRLen); return;

	case 0x0101FF00: _Rx_XL07(pFramePara,wMPNo,0,pRead,byRLen);	    return;
	case 0x0102FF00: _Rx_XL07(pFramePara,wMPNo,5,pRead,byRLen);	    return;
	case 0x0103FF00: _Rx_XL07(pFramePara,wMPNo,10,pRead,byRLen);	return;
	case 0x0104FF00: _Rx_XL07(pFramePara,wMPNo,15,pRead,byRLen);	return;

	case 0x04000A02:
	case 0x04000A03:
	case 0x04000A04:
	case 0x04000A05:
	case 0x04000A06:
	case 0x04000A07:
	case 0x04000A08:
	case 0x04000A09:
	case 0x04000A11:
	case 0x04000A12:
	case 0x04000A13: _Rx_CurveGap(pFramePara,wMPNo,pRead,byRLen); return;

	case 0x06100101:
	case 0x061001FF: _Rx_CurveEx(pFramePara,wMPNo,pRead,byRLen);    return;
	case 0x06100201:
	case 0x061002FF: _Rx_CurveEx(pFramePara,wMPNo,pRead,byRLen);    return;
	case 0x06100300:
	case 0x061003FF: _Rx_CurveEx(pFramePara,wMPNo,pRead,byRLen);    return;
	case 0x061004FF: _Rx_CurveEx(pFramePara,wMPNo,pRead,byRLen);    return;
	case 0x06100500:
	case 0x061005FF: _Rx_CurveEx(pFramePara,wMPNo,pRead,byRLen);    return;
	case 0x06100601:
	case 0x06100602:
	case 0x061006FF: _Rx_CurveEx(pFramePara,wMPNo,pRead,byRLen);    return;
	case 0x061007FF: _Rx_CurveEx(pFramePara,wMPNo,pRead,byRLen);    return;
	case 0x061008FF: _Rx_CurveEx(pFramePara,wMPNo,pRead,byRLen);    return;
	case 0x06100CFF: _Rx_CurveEx(pFramePara,wMPNo,pRead,byRLen);    return;
	case 0x06100DFF: _Rx_CurveEx(pFramePara,wMPNo,pRead,byRLen);    return;
	case 0x06100EFF: _Rx_CurveEx(pFramePara,wMPNo,pRead,byRLen);    return;

	case 0x061101FF: _Rx_CurveEx(pFramePara,wMPNo,pRead,byRLen);    return;
	case 0x061102FF: _Rx_CurveEx(pFramePara,wMPNo,pRead,byRLen);    return;
	case 0x061103FF: _Rx_CurveEx(pFramePara,wMPNo,pRead,byRLen);    return;
	case 0x061104FF: _Rx_CurveEx(pFramePara,wMPNo,pRead,byRLen);    return;
	case 0x061105FF: _Rx_CurveEx(pFramePara,wMPNo,pRead,byRLen);    return;
	case 0x061106FF: _Rx_CurveEx(pFramePara,wMPNo,pRead,byRLen);    return;
	case 0x061107FF: _Rx_CurveEx(pFramePara,wMPNo,pRead,byRLen);    return;
	case 0x061109FF: _Rx_CurveEx(pFramePara,wMPNo,pRead,byRLen);    return;
	case 0x06110AFF: _Rx_CurveEx(pFramePara,wMPNo,pRead,byRLen);    return;
	case 0x06110CFF: _Rx_CurveEx(pFramePara,wMPNo,pRead,byRLen);    return;
	case 0x06110DFF: _Rx_CurveEx(pFramePara,wMPNo,pRead,byRLen);    return;
	case 0x06110EFF: _Rx_CurveEx(pFramePara,wMPNo,pRead,byRLen);    return;

	case 0x0612FFFF: _Rx_CurveCCO(pFramePara,wMPNo,pRead,byRLen);   return;
	case 0x05040101:
	case 0x05040201:
	case 0x0504FF01: _Rx_hour_dd(pFramePara,wMPNo,pRead,byRLen);	return;

	case 0x06E80101: _Rx_LoadIdentification(pFramePara, wMPNo, 0, pRead, byRLen); return;//小时冻结负荷辨识数据
	case 0x06E80001: _Rx_LoadIdentification_Ex(pFramePara, wMPNo, pRead, byRLen); return;//分钟冻结负荷辨识数据

	case 0x040005FF: _Rx_MetStatus(pFramePara,wMPNo,pRead,byRLen);  return;
	case 0x03300000: _Rx_ProNum(pFramePara,wMPNo,pRead,byRLen);     return;
	case 0x03300001: _Rx_ProTime(pFramePara,wMPNo,pRead,byRLen);    return;
	case 0x00900200: _Rx_Pre(pFramePara,wMPNo,4,pRead,byRLen);      return;
	case 0x04010001: _Rx_TimeSeg(pFramePara,wMPNo,pRead,byRLen);    return;
	case 0x10010001: _Rx_SYCount2(pFramePara,wMPNo,1,pRead,byRLen); return;
	case 0x10020001: _Rx_SYCount2(pFramePara,wMPNo,2,pRead,byRLen); return;
	case 0x10030001: _Rx_SYCount2(pFramePara,wMPNo,3,pRead,byRLen); return;
    case 0x10010002: _Rx_SYTime2(pFramePara,wMPNo,1,pRead,byRLen);  return;
	case 0x10020002: _Rx_SYTime2(pFramePara,wMPNo,2,pRead,byRLen);  return;
	case 0x10030002: _Rx_SYTime2(pFramePara,wMPNo,3,pRead,byRLen);  return;
	case 0x1001ff01: _Rx_SY_DX_Event(pFramePara,wMPNo,4,pRead,byRLen);	return;//上一次A相失压记录
	case 0x1002ff01: _Rx_SY_DX_Event(pFramePara,wMPNo,5,pRead,byRLen);	return;//B相失压记录
	case 0x1003ff01: _Rx_SY_DX_Event(pFramePara,wMPNo,6,pRead,byRLen);	return;//C相失压记录
	case 0x11010001: _Rx_QYCount(pFramePara,wMPNo,1,pRead,byRLen);  return;
	case 0x11020001: _Rx_QYCount(pFramePara,wMPNo,2,pRead,byRLen);  return;
	case 0x11030001: _Rx_QYCount(pFramePara,wMPNo,3,pRead,byRLen);  return;
	case 0x12010001: _Rx_GYCount(pFramePara,wMPNo,1,pRead,byRLen);  return;
	case 0x12020001: _Rx_GYCount(pFramePara,wMPNo,2,pRead,byRLen);  return;
	case 0x12030001: _Rx_GYCount(pFramePara,wMPNo,3,pRead,byRLen);  return;
	case 0x13010001: _Rx_DXCount(pFramePara,wMPNo,1,pRead,byRLen);  return;
	case 0x13020001: _Rx_DXCount(pFramePara,wMPNo,2,pRead,byRLen);  return;
	case 0x13030001: _Rx_DXCount(pFramePara,wMPNo,3,pRead,byRLen);  return;
	case 0x1301ff01: _Rx_SY_DX_Event(pFramePara,wMPNo,11,pRead,byRLen);	return;//上一次A相断相记录
	case 0x1302ff01: _Rx_SY_DX_Event(pFramePara,wMPNo,12,pRead,byRLen);	return;//B相断相记录
	case 0x1303ff01: _Rx_SY_DX_Event(pFramePara,wMPNo,13,pRead,byRLen);	return;//C相断相记录
	case 0x14000001: _Rx_VolErrCount(pFramePara,wMPNo,1,pRead,byRLen);  return;
	case 0x16000001: _Rx_VolErrCount(pFramePara,wMPNo,2,pRead,byRLen);  return;
	case 0x03050000: _Rx_VolErrCount(pFramePara,wMPNo,3,pRead,byRLen);  return;
	case 0x1400FF01: _Rx_Vol_Cur_Err_Event(pFramePara, wMPNo, 1, pRead, byRLen);	return;//上一次电压逆相序记录
	case 0x1500FF01: _Rx_Vol_Cur_Err_Event(pFramePara, wMPNo, 4, pRead, byRLen);	return;//上一次电流逆相序记录
	case 0x18010001: _Rx_SLCount(pFramePara,wMPNo,1,pRead,byRLen);  return;
    case 0x18020001: _Rx_SLCount(pFramePara,wMPNo,2,pRead,byRLen);  return;
	case 0x18030001: _Rx_SLCount(pFramePara,wMPNo,3,pRead,byRLen);  return;
	case 0x18010002: _Rx_SLTime(pFramePara,wMPNo,1,pRead,byRLen);   return;
    case 0x18020002: _Rx_SLTime(pFramePara,wMPNo,2,pRead,byRLen);   return;
	case 0x18030002: _Rx_SLTime(pFramePara,wMPNo,3,pRead,byRLen);   return;
	case 0x1801ff01: _Rx_SL_Event(pFramePara,wMPNo,7,pRead,byRLen);	return;//上一次A相失流记录
	case 0x1802ff01: _Rx_SL_Event(pFramePara,wMPNo,8,pRead,byRLen);	return;//B相失流记录
	case 0x1803ff01: _Rx_SL_Event(pFramePara,wMPNo,9,pRead,byRLen);	return;//C相失流记录
	case 0x19010001: _Rx_GLCount(pFramePara,wMPNo,1,pRead,byRLen);  return;
	case 0x19020001: _Rx_GLCount(pFramePara,wMPNo,2,pRead,byRLen);  return;
	case 0x19030001: _Rx_GLCount(pFramePara,wMPNo,3,pRead,byRLen);  return;
    case 0x1B010001: _Rx_CLCount(pFramePara,wMPNo,1,pRead,byRLen);  return;
	case 0x1B020001: _Rx_CLCount(pFramePara,wMPNo,2,pRead,byRLen);  return;
	case 0x1B030001: _Rx_CLCount(pFramePara,wMPNo,3,pRead,byRLen);  return;
    case 0x1B010002: _Rx_CLTime(pFramePara,wMPNo,1,pRead,byRLen);   return;
	case 0x1B020002: _Rx_CLTime(pFramePara,wMPNo,2,pRead,byRLen);   return;
	case 0x1B030002: _Rx_CLTime(pFramePara,wMPNo,3,pRead,byRLen);   return;
	case 0x03300400: _Rx_CortTime(pFramePara,wMPNo,pRead,byRLen);   return;
	case 0x03300D00: _Rx_Open(pFramePara,wMPNo,0,pRead,byRLen);     return;
	case 0x03300D01: _Rx_Open(pFramePara,wMPNo,1,pRead,byRLen);     return;
	case 0x03300E00: _Rx_OpenBox(pFramePara,wMPNo,0,pRead,byRLen);  return;
	case 0x03300E01: _Rx_OpenBox(pFramePara,wMPNo,1,pRead,byRLen);  return;
	case 0x03300200: _Rx_ClrXLNum(pFramePara,wMPNo,pRead,byRLen);   return;
	case 0x03300201: _Rx_XLXlrTm(pFramePara,wMPNo,pRead,byRLen);    return;
	case 0x04000409: _Rx_Constant(pFramePara,wMPNo,0,pRead,byRLen); return;
	case 0x03300100: _Rx_clearNum(pFramePara,wMPNo,pRead,byRLen);   return;
	case 0x03110000: _Rx_PwrOffNum(pFramePara,wMPNo,pRead,byRLen);  return;
	case 0x0311ff01: _Rx_PwrOffEvent(pFramePara,wMPNo,pRead,byRLen);  return;//上一次掉电记录

	case 0x03300500: _Rx_tmProNum(pFramePara,wMPNo,pRead,byRLen);   return;
	case 0x03300F00: _Rx_flProNum(pFramePara,wMPNo,pRead,byRLen);   return;

	case 0x03300F01: _Rx_flProInfo(pFramePara,wMPNo,pRead,byRLen);   return;

	case 0x03305100: _Rx_broadcastNum(pFramePara,wMPNo,pRead,byRLen);   return;
	case 0x03305101: _Rx_broadcastInfo(pFramePara,wMPNo,pRead,byRLen);   return;

	case 0x08000201:
	case 0x08000301: _Rx_flexible_uint8(pFramePara,wMPNo,pRead,byRLen);return;
	case 0x08000401:
	case 0x08000402:
	case 0x08000403:
	case 0x08000404:
	case 0x08000405:
	case 0x08000406:
	case 0x08000407: _Rx_flexible_uint16(pFramePara,wMPNo,pRead,byRLen); return;
	case 0x08000505: _Rx_flexible_octstr(pFramePara,wMPNo,pRead,byRLen); return;
	case 0x034E0000: _Rx_JlChipFail(pFramePara,wMPNo,0,pRead,byRLen);  return;
	case 0x034E0001: _Rx_JlChipFail(pFramePara,wMPNo,1,pRead,byRLen);  return;
	case 0x03B00000: _Rx_AC_QulityNum(pFramePara,wMPNo,0,pRead,byRLen);  return;
	case 0x03B10100:
	case 0x03B10200:
	case 0x03B10300:
	case 0x03B20100:
	case 0x03B20200:
	case 0x03B20300: _Rx_AC_QulityNum(pFramePara,wMPNo,(uint8)((HLBYTE(dwDI)-0xB1)*3+(LHBYTE(dwDI)&0x03)),pRead,byRLen);  return;
	case 0x03B00001: _Rx_AC_QulityInfo(pFramePara,wMPNo,0x03,0x01,pRead,byRLen);  return;
	case 0x03B10101:
	case 0x03B10201:
	case 0x03B10301:
	case 0x03B20101:
	case 0x03B20201:
	case 0x03B20301: _Rx_AC_QulityInfo(pFramePara,wMPNo,(uint8)(HLBYTE(dwDI)&0x03),(uint8)(LHBYTE(dwDI)&0x03),pRead,byRLen);  return;

	case 0x03BB0100:
	case 0x03BB0200:
	case 0x03BB0300: _Rx_FK_Num(pFramePara,wMPNo,(uint8)(LHBYTE(dwDI)-1),pRead,byRLen);  return;

	case 0x03BB0101:
	case 0x03BB0201:
	case 0x03BB0301: _Rx_FK_Info(pFramePara,wMPNo,(uint8)(LHBYTE(dwDI)-1),pRead,byRLen);return;

#ifdef	PV_CTRL
	//云南光伏
	case 0x02E601FF: _Rx_VCV_PV(pFramePara,wMPNo,pRead,byRLen);	return;//逆变器1电压数据块
 	case 0x02E602FF: _Rx_VCI_PV(pFramePara,wMPNo,pRead,byRLen);	return;//逆变器1电流数据块
	case 0x02E603FF: _Rx_P07_PV(pFramePara,wMPNo,pRead,byRLen);	return;//逆变器1瞬时有功数据块
	case 0x02E604FF: _Rx_P07_PV(pFramePara,wMPNo,pRead,byRLen);	return;//逆变器1瞬时无功数据块
	case 0x02E605FF: _Rx_PE07_PV(pFramePara,wMPNo,pRead,byRLen); return;//逆变器1瞬时功率因数块
	case 0x02E60F01:
	case 0x02E60F02:
	case 0x02E60F03:
	case 0x02E60F04:
	case 0x02E60F05:
	case 0x02E60F06:
	case 0x02E60F07:
	case 0x02E60F08:
	case 0x02E60F09:
	case 0x02E60F0A:
	case 0x02E60F0B:
	case 0x02E60F0C: _Rx_flexible_octstr(pFramePara,wMPNo,pRead,byRLen); return;//逆变器变量数据块

//	case 0x03700800: 
//	case 0x03700900: 
//	case 0x03700A00: _Rx_flexible_octstr(pFramePara,wMPNo,pRead,byRLen); return;//电压总谐波群（2-41次）畸变率统计
#endif
	case 0x00E00001:
	case 0x00E00002:
	case 0x00E00003:
	case 0x00E00004:
	case 0x00E00201:
	case 0x00E00202:
	case 0x00E00205:
	case 0x00E00206:
	case 0x00E00207:
	case 0x00E00102:
	case 0x00E00104: _Rx_flexible_octstr(pFramePara,wMPNo,pRead,byRLen); return;
	case 0x02E00002: _Rx_EBike_Charg(pFramePara, wMPNo, pRead, byRLen);	    return;//电瓶车充电标识
	case 0x02E80002: _Rx_EBike_Charg(pFramePara, wMPNo, pRead, byRLen);	    return;//电瓶车充电标识-GD
	default:
		//Trace("%x_DLT645 [%04x] no deal!!!",pFramePara->dwMainOad,dwDI);
		break;
	}

	switch((dwDI&0xFFFFFF00)+1)
	{
    case 0x05060001:	_Rx_DayTM(pFramePara,wMPNo,0,pRead,byRLen);	return;//上一次日冻结时间
	case 0x05060101:	_Rx_DayDD(pFramePara,wMPNo,0,pRead,byRLen);	return;//上1次日冻结正向有功
	case 0x05060201:	_Rx_DayDD(pFramePara,wMPNo,5,pRead,byRLen);	return;//上1次日冻结反向有功
	case 0x05060301:	_Rx_DayDD(pFramePara,wMPNo,10,pRead,byRLen);	return;//上1次日冻结组合无功1
	case 0x05060401:	_Rx_DayDD(pFramePara,wMPNo,15,pRead,byRLen);	return;//上1次日冻结组合无功2
	case 0x05060501:	_Rx_DayDD(pFramePara,wMPNo,20,pRead,byRLen);	return;//上1次日冻结1无功
	case 0x05060601:	_Rx_DayDD(pFramePara,wMPNo,25,pRead,byRLen);	return;//上1次日冻结2无功
	case 0x05060701:	_Rx_DayDD(pFramePara,wMPNo,30,pRead,byRLen);	return;//上1次日冻结3无功
	case 0x05060801:	_Rx_DayDD(pFramePara,wMPNo,35,pRead,byRLen);	return;//上1次日冻结4无功
	case 0x05061301:
		pFramePara->dwMainOad &= 0xFFFF00FF;
		_Rx_DayDD(pFramePara,wMPNo,55,pRead,byRLen);
		return;																   //上一次日冻结组合有功

	case 0x0181FF01:
	case 0x05060901:	_Rx_DayXL07(pFramePara,wMPNo,0,pRead,byRLen);	return;//上1次日冻结正有需量
	case 0x0182FF01:
	case 0x05060A01:	_Rx_DayXL07(pFramePara,wMPNo,5,pRead,byRLen);	return;//上1次日冻结反有需量
	case 0x05060B01:	_Rx_DayXL07(pFramePara,wMPNo,10,pRead,byRLen);	return;//上1次日冻结正无需量
	case 0x05060C01:	_Rx_DayXL07(pFramePara,wMPNo,15,pRead,byRLen);	return;//上1次日冻结反无需量

		//云南扩展精确日冻结
	case 0x05610101:    _Rx_HP_DayDD(pFramePara,wMPNo,0,pRead,byRLen);  return;//上1次日冻结正向有功
	case 0x05610201:    _Rx_HP_DayDD(pFramePara,wMPNo,0,pRead,byRLen);  return;//上1次日冻结反向有功
	case 0x05610301:    _Rx_HP_DayDD(pFramePara,wMPNo,1,pRead,byRLen);  return;//上1次日冻结组合无功1
	case 0x05610401:    _Rx_HP_DayDD(pFramePara,wMPNo,1,pRead,byRLen);  return;//上1次日冻结组合无功2
	case 0x05610501:    _Rx_HP_DayDD(pFramePara,wMPNo,0,pRead,byRLen);  return;//上1次日冻结1无功
	case 0x05610601:    _Rx_HP_DayDD(pFramePara,wMPNo,0,pRead,byRLen);  return;//上1次日冻结2无功
	case 0x05610701:    _Rx_HP_DayDD(pFramePara,wMPNo,0,pRead,byRLen);  return;//上1次日冻结3无功
	case 0x05610801:    _Rx_HP_DayDD(pFramePara,wMPNo,0,pRead,byRLen);  return;//上1次日冻结4无功

	case 0x03700001:
	case 0x03700101:
	case 0x03700201:
	case 0x03700301:    _Rx_DayVolRateSta(pFramePara,wMPNo,0,pRead,byRLen); return;//上1次日冻结电压合格率统计
	case 0x03E00401:	_Rx_EC_DayDD(pFramePara, wMPNo, 0, pRead, byRLen); return;//(上1次)日电碳增量
	case 0x05E10401:	_Rx_EC_DayDD(pFramePara, wMPNo, 1, pRead, byRLen); return;//(上1次)日电碳增量
	case 0x05E80001:	_Rx_LoadIdentification(pFramePara,wMPNo,1,pRead,byRLen); return;//上1次日冻结负荷辨识数据

	case 0x0000FF01:    _Rx_MonDD(pFramePara,wMPNo,55,pRead,byRLen);	return;
	case 0x0001FF01:    _Rx_MonDD(pFramePara,wMPNo,0,pRead,byRLen);	    return;
	case 0x0002FF01:    _Rx_MonDD(pFramePara,wMPNo,5,pRead,byRLen);	    return;
	case 0x0003FF01:    _Rx_MonDD(pFramePara,wMPNo,10,pRead,byRLen);	return;
    case 0x0004FF01:    _Rx_MonDD(pFramePara,wMPNo,15,pRead,byRLen);	return;
	case 0x0005FF01:    _Rx_MonDD(pFramePara,wMPNo,20,pRead,byRLen);	return;
	case 0x0006FF01:    _Rx_MonDD(pFramePara,wMPNo,25,pRead,byRLen);	return;
	case 0x0007FF01:    _Rx_MonDD(pFramePara,wMPNo,30,pRead,byRLen);	return;
	case 0x0008FF01:    _Rx_MonDD(pFramePara,wMPNo,35,pRead,byRLen);	return;
	case 0x0009FF01:    _Rx_MonDD(pFramePara,wMPNo,40,pRead,byRLen);	return;
	case 0x000AFF01:    _Rx_MonDD(pFramePara,wMPNo,45,pRead,byRLen);	return;

	case 0x0101FF01:	_Rx_MonXL07(pFramePara,wMPNo,0,pRead,byRLen);	return;
	case 0x0102FF01:	_Rx_MonXL07(pFramePara,wMPNo,5,pRead,byRLen);	return;
	case 0x0103FF01:	_Rx_MonXL07(pFramePara,wMPNo,10,pRead,byRLen);	return;
	case 0x0104FF01:	_Rx_MonXL07(pFramePara,wMPNo,15,pRead,byRLen);	return;
	case 0x0105FF01:	_Rx_MonXL07(pFramePara,wMPNo,20,pRead,byRLen);	return;
	case 0x0106FF01:	_Rx_MonXL07(pFramePara,wMPNo,25,pRead,byRLen);	return;
	case 0x0107FF01:	_Rx_MonXL07(pFramePara,wMPNo,30,pRead,byRLen);	return;
	case 0x0108FF01:	_Rx_MonXL07(pFramePara,wMPNo,35,pRead,byRLen);	return;
	case 0x0109FF01:	_Rx_MonXL07(pFramePara,wMPNo,40,pRead,byRLen);	return;
	case 0x010AFF01:	_Rx_MonXL07(pFramePara,wMPNo,45,pRead,byRLen);	return;

		//云南扩展
	case 0x0068FF01:    _Rx_HP_MonDD(pFramePara,wMPNo,1,pRead,byRLen);	return;
    case 0x0060FF01:    _Rx_HP_MonDD(pFramePara,wMPNo,0,pRead,byRLen);	return;
	case 0x0061FF01:    _Rx_HP_MonDD(pFramePara,wMPNo,0,pRead,byRLen);	return;
	case 0x0062FF01:    _Rx_HP_MonDD(pFramePara,wMPNo,1,pRead,byRLen);	return;
	case 0x0063FF01:    _Rx_HP_MonDD(pFramePara,wMPNo,1,pRead,byRLen);	return;
	case 0x0064FF01:    _Rx_HP_MonDD(pFramePara,wMPNo,0,pRead,byRLen);	return;
	case 0x0065FF01:    _Rx_HP_MonDD(pFramePara,wMPNo,0,pRead,byRLen);	return;
	case 0x0066FF01:    _Rx_HP_MonDD(pFramePara,wMPNo,0,pRead,byRLen);	return;
	case 0x0067FF01:    _Rx_HP_MonDD(pFramePara,wMPNo,0,pRead,byRLen);	return;

		//云南扩展组合无功负荷记录
	case 0x06103001:    _Rx_CurveEx(pFramePara,wMPNo,pRead,byRLen);     return;
		//贵州扩展
	case 0x05600001:	_Rx_CurveCycleFrz(pFramePara, wMPNo, pRead, byRLen); return;
	}
}

void gy_MDLT645(HPARA hPara)
{
TMGyInfo *pGyInfo=(TMGyInfo *)hPara;

	pGyInfo->fGetCfg	= (FB_H)mdlt645_GetGyCfg;
	pGyInfo->fRxMonitor	= (FV_HHH)mdlt645_2007_RxMonitor;
	pGyInfo->fSearchOneFrame = (FD_DBHDH)Search645_07Frame;
	pGyInfo->fTxMonitor	= (FB_HHHHH)mdlt645_TxMonitor;
    pGyInfo->fInitCJFlag = (FV_BHHB)mdlt645_init_flag;
}
//#endif
