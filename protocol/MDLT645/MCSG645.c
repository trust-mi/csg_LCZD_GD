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
extern void  WriteOpen(uint16 wMPNo,uint32 dwNo,uint8 byNo,uint32 *pdwData,uint32 *pPara);
extern void AddReUpList(uint16 wTaskNo,uint16 wMPNo,uint32 dwDI,uint32 dwSaveTime);
//#ifdef MD_MDLT645
void mpComResume(uint16 wMPNo);
extern void fresh_task_fail(uint16 wMPNo,uint16 wTaskNo,uint32 dwTaskTime,uint32 dwID);
typedef struct _T645DI2FLAG {
	uint16 flag;        //flag
	uint16 block_flag;  //块flag
	uint32 id;         //数据标识
}T645DI2FLAG;

enum DIMSF_FLAG{
		MSF_DATE=0,			//日期
		MSF_TIME,			//时间--yymmdd
		MSF_DATE_TIME,		//时间--yymmddhhmmss
		MSF_AUTODAY1,		//第1结算日
		MSF_AUTODAY2,		//第2结算日
		MSF_AUTODAY3,		//第3结算日

		//块在前，每组数据项不允许中间插入
		MSF_ARP0,
		MSF_ARP1,
		MSF_ARP2,
		MSF_ARP3,
		MSF_ARP4,
		MSF_ARP,			//组合有功

		MSF_AP0,
		MSF_AP1,
		MSF_AP2,
		MSF_AP3,
		MSF_AP4,
		MSF_AP,				//正向有功总电能

		MSF_AR0,
		MSF_AR1,
		MSF_AR2,
		MSF_AR3,
		MSF_AR4,
		MSF_AR,				//反向有功总电能

		MSF_RP0,
		MSF_RP1,
		MSF_RP2,
		MSF_RP3,
		MSF_RP4,
		MSF_RP,				//正向无功总电能

		MSF_RR0,
		MSF_RR1,
		MSF_RR2,
		MSF_RR3,
		MSF_RR4,
		MSF_RR,				//反向无功总电能

		MSF_R1,				//第1~4象限无功总电能
		MSF_R2,
		MSF_R3,
		MSF_R4,
		MSF_SZ_PDD,			//正向视在总电能
		MSF_SZ_RDD,			//反向视在总电能
		MSF_A_AP,			//A相正向有功
		MSF_A_AR,			//A相反向有功
		MSF_A_RP,			//A相正向无功
		MSF_A_RR,			//A相反向无功
		MSF_B_AP,
		MSF_B_AR,
		MSF_B_RP,
		MSF_B_RR,
		MSF_C_AP,
		MSF_C_AR,
		MSF_C_RP,
		MSF_C_RR,
		//精准电能
		MSF_HP_AP,
		MSF_HP_AR,
		MSF_HP_RP,
		MSF_HP_RR,
		MSF_HP_R1,
		MSF_HP_R2,
		MSF_HP_R3,
		MSF_HP_R4,
		MSF_HP_ARP,
		MSF_HP_AP0,
		MSF_HP_AR0,
		MSF_HP_R10,
		MSF_HP_R20,
		MSF_HP_R30,
		MSF_HP_R40,
		MSF_HP_ARP0,
		//瞬时量
		MSF_VA,
		MSF_VB,
		MSF_VC,
		MSF_VT,				//电压数据块

		MSF_CA,
		MSF_CB,
		MSF_CC,
		MSF_CT,				//电流数据块

		MSF_I0,				//零线电流
		MSF_FREQ,			//电网频率

		MSF_PA0,
		MSF_PAA,
		MSF_PAB,
		MSF_PAC,
		MSF_PA,				//有功功率数据块

		MSF_PR0,
		MSF_PRA,
		MSF_PRB,
		MSF_PRC,
		MSF_PR,				//无功功率数据块

		MSF_PE0,
		MSF_PEA,
		MSF_PEB,
		MSF_PEC,
		MSF_PE,				//功率因数数据块

		MSF_SPALL,          //视在功率
		MSF_SP0,
		MSF_PHASE_ANGLE,    //相位角
		MSF_METSTS,			//状态字
		MSF_METSTS01,
		MSF_METSTS02,
		MSF_METSTS03,
		MSF_METSTS04,
		MSF_METSTS05,
		MSF_METSTS06,
		MSF_METSTS07,
		MSF_RESTSTS,
		MSF_APXL,			//正向有功最大需量及发生时间
		MSF_ARXL,			//反向有功最大需量及发生时间
		MSF_RPXL,			//组合无功1最大需量及发生时间
		MSF_RRXL,			//组合无功2最大需量及发生时间
		MSF_R1XL,			//第1~4象限无功最大需量及发生时间
		MSF_R2XL,
		MSF_R3XL,
		MSF_R4XL,
		MSF_APXL_LAST01,	//正向有功总最大需量及发生时间
		MSF_ARXL_LAST01,	//反向有功总最大需量及发生时间
		MSF_RPXL_LAST01,	//组合无功1总最大需量及发生时间
		MSF_RRXL_LAST01,	//组合无功2总最大需量及发生时间
		MSF_R1XL_LAST01,	//第1~4象限无功总最大需量及发生时间
		MSF_R2XL_LAST01,
		MSF_R3XL_LAST01,
		MSF_R4XL_LAST01,
		MSF_SZPXL_LAST01,
		MSF_SZRXL_LAST01,	
		MSF_DAY_TM,			//上次日冻结时间
		MSF_DAY_FLAG_START,	//日冻结启动
		MSF_DAY_ARP,
		MSF_DAY_AP,
		MSF_DAY_AR,
		MSF_DAY_RP,
		MSF_DAY_RR,
		MSF_DAY_R1,
		MSF_DAY_R2,
		MSF_DAY_R3,
		MSF_DAY_R4,
		MSF_DAY_APXL,
		MSF_DAY_ARXL,
		MSF_DAY_RPXL,
		MSF_DAY_RRXL,
		MSF_DAY_APXLEX,		//正向有功日最大需量及发生时间数据块
		MSF_DAY_ARXLEX,		//反向有功日最大需量及发生时间数据块
		MSF_DAY_VOLSTA,     //电压合格率统计
		MSF_DAY_VOLSTA_A,
		MSF_DAY_VOLSTA_B,
		MSF_DAY_VOLSTA_C,
		MSF_DAY_FLAG_END,	//日冻结结束
		MSF_MON_ARP,		//月冻结组合
		MSF_MON_AP,
		MSF_MON_AR,
		MSF_MON_RP,
		MSF_MON_RR,
		MSF_MON_R1,
		MSF_MON_R2,
		MSF_MON_R3,
		MSF_MON_R4,
		MSF_MON_SZ_PDD,
		MSF_MON_SZ_RDD,
		MSF_MON_AP_A,
		MSF_MON_AR_A,
		MSF_MON_RP_A,
		MSF_MON_RR_A,
		MSF_MON_R1_A,
		MSF_MON_R2_A,
		MSF_MON_R3_A,
		MSF_MON_R4_A,
		MSF_MON_AP_B,
		MSF_MON_AR_B,
		MSF_MON_RP_B,
		MSF_MON_RR_B,
		MSF_MON_R1_B,
		MSF_MON_R2_B,
		MSF_MON_R3_B,
		MSF_MON_R4_B,
		MSF_MON_AP_C,
		MSF_MON_AR_C,
		MSF_MON_RP_C,
		MSF_MON_RR_C,
		MSF_MON_R1_C,
		MSF_MON_R2_C,
		MSF_MON_R3_C,
		MSF_MON_R4_C,
		//云南精确电能
		MSF_HP_DAY_ARP,
		MSF_HP_DAY_AP,
		MSF_HP_DAY_AR,
		MSF_HP_DAY_RP,
		MSF_HP_DAY_RR,
		MSF_HP_DAY_R1,
		MSF_HP_DAY_R2,
		MSF_HP_DAY_R3,
		MSF_HP_DAY_R4,
        MSF_HP_MON_ARP,		//月冻结组合
		MSF_HP_MON_AP,
		MSF_HP_MON_AR,
		MSF_HP_MON_RP,
		MSF_HP_MON_RR,
		MSF_HP_MON_R1,
		MSF_HP_MON_R2,
		MSF_HP_MON_R3,
		MSF_HP_MON_R4,
		//负荷记录
		MSF_LOAD_START,
		MSF_LOAD_VA,
		MSF_LOAD_CA,
		MSF_LOAD_PA0,
		MSF_LOAD_PE0,
		MSF_LOAD_DD_AP,
		MSF_LOAD_DD_AR,

		MSF_LOAD_VT,
		MSF_LOAD_CT,
		MSF_LOAD_PA,
		MSF_LOAD_PR,
		MSF_LOAD_PE,
		MSF_LOAD_DD,
		MSF_LOAD_DD_R,
		MSF_LOAD_XL,

		MSF_LOAD_VT_EX,		//0611
		MSF_LOAD_CT_EX,
		MSF_LOAD_PA_EX,
		MSF_LOAD_PR_EX,
		MSF_LOAD_PE_EX,

		MSF_LOAD_HARP_4,	//高精度
		MSF_LOAD_HARP_8,
		MSF_LOAD_HARP_12,
		MSF_LOAD_HARP_R,
		MSF_LOAD_HDD,
		MSF_LOAD_HDD_R,
		MSF_LOAD_HXB,
		MSF_LOAD_HJB,
		MSF_LOAD_HARP_4_EX,	//高精度
		MSF_LOAD_HARP_8_EX,
		MSF_LOAD_HARP_12_EX,
		MSF_LOAD_USER,
		MSF_LOAD_HA_HR,
		MSF_LOAD_END,
		MSF_HOUR_DD,		//整点冻结数据
		//CCO负荷记录
		MSF_CCO_START,
		MSF_CCO_VT,
		MSF_CCO_CT,
		MSF_CCO_PA,
		MSF_CCO_PR,
		MSF_CCO_PE,
		MSF_CCO_DD,
		MSF_CCO_DD_R,
		MSF_CCO_XL,
		MSF_CCO_I0,
		MSF_CCO_END,

		//事件相关标识-----------------------------
		MSF_PROGNUM,		//编程总次数
		MSF_PROGTIME,		//编程记录内容
		MSF_LEFTMONEY,		//剩余金额
		MSF_TIMESEG,		//第一套第1日时段表数据

		MSF_OPEN_NUM,		//开表盖
		MSF_OPEN_LAST,		//开表盖记录
		MSF_OPENBOX_NUM,	//开端钮盒
		MSF_OPENBOX_INFO,	//开端钮盒记录
		MSF_XLCLR_NUM,		//需量清零总次数
		MSF_XLCLR_INFO,		//需量清零记录
		MSF_CONSTANTA,		//电表有功常数
		MSF_CLEAR_NUM,		//电表清零总次数
		MSF_CLEAR_INFO,     //电表清零记录
		MSF_PWROFF_COUNT,   //掉电总次数
		MSF_PWROFF_INFO,    //掉电记录

		MSF_TM_PRO,			//时段表编程总次数
		MSF_FL_PRO,			//费率参数编程总次数
		MSF_FL_PROINFO,

		MSF_BROAD_NUM,      //广播校时次数
		MSF_BROAD_INFO,
		MSF_CORTTM_COUNT,   //校时总次数
		MSF_CORTTM_INFO,    //校时记录

		MSF_GL_COUNTA,      //A相过流总次数
		MSF_GL_INFOA,       //A相过流记录
		MSF_GL_COUNTB,
		MSF_GL_INFOB,
		MSF_GL_COUNTC,
		MSF_GL_INFOC,

		MSF_SY_COUNTA,		//A相失压总次数
		MSF_SY_TIMEA,		//A相失压累计时间
		MSF_SY_INFOA,       //A相失压记录
		MSF_SY_COUNTB,
		MSF_SY_TIMEB,
		MSF_SY_INFOB,
		MSF_SY_COUNTC,
		MSF_SY_TIMEC,
		MSF_SY_INFOC,

		MSF_SL_COUNTA,		//A相失流总次数
		MSF_SL_TIMEA,		//A相失流累计时间
		MSF_SL_INFOA,       //A相失流记录
		MSF_SL_COUNTB,
		MSF_SL_TIMEB,
		MSF_SL_INFOB,
		MSF_SL_COUNTC,
		MSF_SL_TIMEC,
		MSF_SL_INFOC,

		MSF_CL_COUNTA,		//A相功率反向总次数
		MSF_CL_TIMEA,		//A相功率反向总累计时间
		MSF_CL_COUNTB,
		MSF_CL_TIMEB,
		MSF_CL_COUNTC,
		MSF_CL_TIMEC,

		MSF_QY_COUNTA,      //A相欠压总次数
		MSF_QY_INFOA,       //A相欠压记录
		MSF_QY_COUNTB,
		MSF_QY_INFOB,
		MSF_QY_COUNTC,
		MSF_QY_INFOC,

		MSF_GY_COUNTA,      //A相过压总次数
		MSF_GY_INFOA,       //A相过压记录
		MSF_GY_COUNTB,
		MSF_GY_INFOB,
		MSF_GY_COUNTC,
		MSF_GY_INFOC,

		MSF_DX_COUNTA,      //A相断相总次数
		MSF_DX_INFOA,       //A相断相记录
		MSF_DX_COUNTB,
		MSF_DX_INFOB,
		MSF_DX_COUNTC,
		MSF_DX_INFOC,

		MSF_VOLUNBAL_NUM,   //电压不平衡总次数
		MSF_VOLUNBAL_INFO,  //电压不平衡记录
		MSF_SYALL_COUNT,    //全失压总次数，总累计时间
		MSF_SYALL_INFO,     //全失压记录

		MSF_ERR_PHASE_COUNT, //电压逆相序总次数
		MSF_ERR_PHASE_INFO,  //电压逆相序记录

		MSF_JLFAIL_NUM,
		MSF_JLFAIL_INFO,	//计量芯故障

		MSF_U_BREAK_NUM,	//电压中断次数
		MSF_U_DOWN_NUMA,	//A相电压暂降次数
		MSF_U_DOWN_NUMB,	//B相电压暂降次数
		MSF_U_DOWN_NUMC,	//C相电压暂降次数
		MSF_U_UP_NUMA,		//A相电压暂升次数
		MSF_U_UP_NUMB,		//B相电压暂升次数
		MSF_U_UP_NUMC,		//C相电压暂升次数

		MSF_U_BREAK_INFO,	//电压中断记录
		MSF_U_DOWN_INFOA,	//A相电压暂降记录
		MSF_U_DOWN_INFOB,	//B相电压暂降记录
		MSF_U_DOWN_INFOC,	//C相电压暂降记录
		MSF_U_UP_INFOA,		//A相电压暂降记录
		MSF_U_UP_INFOB,		//B相电压暂降记录
		MSF_U_UP_INFOC,		//C相电压暂降记录

		MSF_U_FK_NUMA,		//A相电压短时闪变超限总次数
		MSF_U_FK_NUMB,		//B相电压短时闪变超限总次数
		MSF_U_FK_NUMC,		//C相电压短时闪变超限总次数
		MSF_U_FK_INFOA,		//A相电压短时闪变超限信息
		MSF_U_FK_INFOB,		//B相电压短时闪变超限信息
		MSF_U_FK_INFOC,		//C相电压短时闪变超限信息

		//柔控设备
		MSF_FIEXIBLE_RUN,	//开机状态
		MSF_FIEXIBLE_MODEL,	//工作模式
		MSF_FIEXIBLE_COOL,	//空调制冷温度
		MSF_FIEXIBLE_HEAT,	//空调制热温度
		MSF_FIEXIBLE_WATER, //冷冻水供水温度
		MSF_FIEXIBLE_CGQ,	//传感器温度

#ifdef	PV_CTRL
		//云南光伏
		MSF_VT_PV,			//逆变器电压数据块
		MSF_CT_PV,			//逆变器电流数据块
		MSF_PA_PV,			//逆变器有功功率数据块
		MSF_PR_PV,			//逆变器无功功率数据块
		MSF_PE_PV,			//逆变器功率因数数据块
		MSF_YC_PV_1,		//逆变器1变量数据块
		MSF_YC_PV_2,		//逆变器2变量数据块
		MSF_YC_PV_3,		//逆变器3变量数据块
		MSF_YC_PV_4,		//逆变器4变量数据块
		MSF_YC_PV_5,		//逆变器5变量数据块
		MSF_YC_PV_6,		//逆变器6变量数据块
		MSF_YC_PV_7,		//逆变器7变量数据块
		MSF_YC_PV_8,		//逆变器8变量数据块
		MSF_YC_PV_9,		//逆变器9变量数据块
		MSF_YC_PV_A,		//逆变器10变量数据块
		MSF_YC_PV_B,		//逆变器11变量数据块
		MSF_YC_PV_C,		//逆变器12变量数据块
#endif
		//
		MSF_NO_MAX,
};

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
	{MSF_I0,           MSF_I0,           0x02800001},
	{MSF_FREQ,         MSF_FREQ,         0x02800002},
	{MSF_PHASE_ANGLE,  MSF_PHASE_ANGLE,  0x0207FF00},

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
};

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

static void mdlt645_init_flag(uint8 num,uint32 *pDI,uint8 *pOutFlag,uint8 initType)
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
		}
	}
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
					fresh_task_fail(mpno,pFramePara->wTaskNo,pFramePara->dwDataSaveTime,dataid);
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
				if((HIWORD(dataid)==0x0506) || (HIWORD(dataid)==0x0561) || (dataid == 0x0181FF01) || (dataid == 0x0182FF01))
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
					if (iflag != MSF_LOAD_HA_HR)
					{
						Min2Time(pFramePara->dwDataSaveTime,&ttime);
						//					Trace("curve time %d-%d %d:%d",ttime.Mon,ttime.Day,ttime.Hour,ttime.Min);
						databuf[datalen++] = 0x01;
						databuf[datalen++] = Bin2Bcd(ttime.Min);
						databuf[datalen++] = Bin2Bcd(ttime.Hour);
						databuf[datalen++] = Bin2Bcd(ttime.Day);
						databuf[datalen++] = Bin2Bcd(ttime.Mon);
						databuf[datalen++] = Bin2Bcd((uint8)(ttime.wYear-2000));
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
				Min2Time(pFramePara->dwDataSaveTime,&ttime);
				csg_MPAddr2No(pSa->addr,&mpno);
				databuf[0] = 0x02;
				databuf[1] = 0x02;
                databuf[2] = (csg_mp_IsMulti(mpno) == TRUE) ? 1 : 0;
				databuf[3] = Bin2Bcd(ttime.Min);
				databuf[4] = Bin2Bcd(ttime.Hour);
				databuf[5] = Bin2Bcd(ttime.Day);
				databuf[6] = Bin2Bcd(ttime.Mon);
				databuf[7] = Bin2Bcd((uint8)(ttime.wYear-2000));
                databuf[8] = 1; //采集点数量
				databuf[9] = 0x0F;
                databuf[10] = 0; //数据项数量
				datalen = 11;
			}
			if(protocol_645_id2flag(&dataid,&iflag,NULL,TD21))
			{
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

static void _Rx_CurveEx(TMasterFramePara *pPara,uint16 wMPNo,uint8 *pInBuf,uint8 byLen)
{
TMDLT645 *pApp=(TMDLT645 *)pPara->App;
uint8 Data[50]={0},dataLen;
uint16 wTmp,i,Num=3;
uint32 dwType,dwTmp;
uint8 *pBuf=pInBuf,*pBuf2=NULL;
int32 nTmp;
short sTmp;
uint64 ndata64;

	dwType = pPara->dwMainOad;
	pBuf += 5;
	switch(dwType)
	{
	case 0x06100101: //电压
		if(byLen < (2+5))
			return;
		Num = 1;
		Data[0] = dt_array;
		Data[1] = max(3,Num);
		dataLen	= 2;
		for(i=0;i<Num;i++)
		{
			wTmp	= MW(pBuf[i*2+1],pBuf[i*2]);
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
		db_WriteRecordData(wMPNo,pPara->dwMainOad|0x000000FF,pPara->dwDataSaveTime,&Data[0], dataLen);
		break;
	case 0x061001FF:
	case 0x061101FF:
	case 0x06120101:
	case 0x061201FF:
		if(byLen < (2+5))
			return;
		Num = (byLen-5)/2;
		if(Num>3)
			return;
		Data[0] = dt_array;
		Data[1] = max(3,Num);
		dataLen	= 2;
		for(i=0;i<Num;i++)
		{
			wTmp	= MW(pBuf[i*2+1],pBuf[i*2]);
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
		db_WriteRecordData(wMPNo,pPara->dwMainOad,pPara->dwDataSaveTime,&Data[0], dataLen);
		break;
	case 0x06100201: //电流
		if(byLen < (3+5))
			return;
		Num = 1;
		Data[0] = dt_array;
		Data[1] = max(3,Num);
		dataLen = 2;
		for(i=0;i<Num;i++)
		{
			dwTmp	= MDW(0,(uint8)(pBuf[i*3+2]&0x7f),pBuf[i*3+1],pBuf[i*3]);
			if(IsBCD(dwTmp))
			{
				Data[dataLen++] = dt_double_long;
				nTmp = (int32)DWBcd2Bin(dwTmp);
				if((pBuf[i*3+2]&0x80)==0x80)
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
		db_WriteRecordData(wMPNo,pPara->dwMainOad|0x000000FF,pPara->dwDataSaveTime,&Data[0], dataLen);
		break;
	case 0x061002FF:
	case 0x061102FF:
	case 0x06120201:
	case 0x061202FF:
	case 0x06120900:
		if(byLen < (3+5))
			return;
		Num = (byLen-5)/3;
		if(Num>3)
			return;
		Data[0] = dt_array;
		Data[1] = max(3,Num);
		dataLen = 2;
		for(i=0;i<Num;i++)
		{
			dwTmp	= MDW(0,(uint8)(pBuf[i*3+2]&0x7f),pBuf[i*3+1],pBuf[i*3]);
			if(IsBCD(dwTmp))
			{
				Data[dataLen++] = dt_double_long;
				nTmp = (int32)DWBcd2Bin(dwTmp);
				if((pBuf[i*3+2]&0x80)==0x80)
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
		db_WriteRecordData(wMPNo,pPara->dwMainOad,pPara->dwDataSaveTime,&Data[0], dataLen);
		break;
	case 0x06100300: //功率
		if(byLen < (3+5))
			return;
		Data[0] = dt_array;
		Data[1] = 4;
		dataLen = 2;
		dwTmp	= MDW(0,(uint8)(pBuf[2]&0x7f),pBuf[1],pBuf[0]);
		if(IsBCD(dwTmp))
		{
			Data[dataLen++] = dt_double_long;
			nTmp = (int32)DWBcd2Bin(dwTmp);
			if((pBuf[2]&0x80)==0x80)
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
		db_WriteRecordData(wMPNo,pPara->dwMainOad|0x000000FF,pPara->dwDataSaveTime,&Data[0], dataLen);
		break;
	case 0x06100400: //功率
		if(byLen < (3+5))
			return;
		Data[0] = dt_array;
		Data[1] = 4;
		dataLen = 2;
		dwTmp	= MDW(0,(uint8)(pBuf[2]&0x7f),pBuf[1],pBuf[0]);
		if(IsBCD(dwTmp))
		{
			Data[dataLen++] = dt_double_long;
			nTmp = (int32)DWBcd2Bin(dwTmp);
			if((pBuf[2]&0x80)==0x80)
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
		db_WriteRecordData(wMPNo,pPara->dwMainOad,pPara->dwDataSaveTime,&Data[0], dataLen);
		break;
	case 0x061003FF: //有功功率
	case 0x061103FF:
	case 0x061203FF:
		if(byLen < (3*4+5))
			return;
		Num = (byLen-5)/3;
		if(Num>4)
			return;
		Data[0] = dt_array;
		Data[1] = max(4,Num);
		dataLen = 2;
		for(i=0;i<Num;i++)
		{
			dwTmp	= MDW(0,(uint8)(pBuf[3*i+2]&0x7f),pBuf[3*i+1],pBuf[3*i]);
			if(IsBCD(dwTmp))
			{
				Data[dataLen++] = dt_double_long;
				nTmp = (int32)DWBcd2Bin(dwTmp);
				if((pBuf[3*i+2]&0x80)==0x80)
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
		db_WriteRecordData(wMPNo,pPara->dwMainOad,pPara->dwDataSaveTime,&Data[0], dataLen);
		break;
	case 0x061004FF: //无功功率
	case 0x061104FF:
	case 0x061204FF:
		if(byLen < (3*4+5))
			return;
		Num = (byLen-5)/3;
		if(Num>4)
			return;
		Data[0] = dt_array;
		Data[1] = max(4,Num);
		dataLen = 2;
		for(i=0;i<Num;i++)
		{
			dwTmp	= MDW(0,(uint8)(pBuf[3*i+2]&0x7f),pBuf[3*i+1],pBuf[3*i]);
			if(IsBCD(dwTmp))
			{
				Data[dataLen++] = dt_double_long;
				nTmp = (int32)DWBcd2Bin(dwTmp);
				if((pBuf[3*i+2]&0x80)==0x80)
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
		db_WriteRecordData(wMPNo,pPara->dwMainOad,pPara->dwDataSaveTime,&Data[0], dataLen);
		break;
	case 0x06100500: //功率因素
		if(byLen < (2+5))
			return;
		Data[0] = dt_array;
		Data[1] = 4;
		dataLen = 2;
		wTmp = MW((uint8)(pBuf[1]&0x7f),pBuf[0]);
		if(IsBCD(wTmp))
		{
			Data[dataLen++] = dt_long;
			sTmp = (short)WBcd2Bin(wTmp);
			if((pBuf[1]&0x80)==0x80)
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
		db_WriteRecordData(wMPNo,pPara->dwMainOad|0x000000FF,pPara->dwDataSaveTime,&Data[0], dataLen);
		break;
	case 0x061005FF: //功率因素
	case 0x061105FF:
	case 0x061205FF:
		if(byLen < (4*2+5))
			return;
		Num = (byLen-5)/2;
		if(Num>4)
			return;
		Data[0] = dt_array;
		Data[1] = max(4,Num);
		dataLen = 2;
		for(i=0;i<Num;i++)
		{
			wTmp = MW((uint8)(pBuf[2*i+1]&0x7f),pBuf[2*i]);
			if(IsBCD(wTmp))
			{
				Data[dataLen++] = dt_long;
				sTmp = (short)WBcd2Bin(wTmp);
				if((pBuf[2*i+1]&0x80)==0x80)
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
		db_WriteRecordData(wMPNo,pPara->dwMainOad,pPara->dwDataSaveTime,&Data[0], dataLen);
		break;
	case 0x061006FF: //电能
	case 0x061206FF:
		if(byLen < (16+5))
			return;
		Num = (byLen-5)/4;
		if(Num>4)
			return;
		Data[0] = dt_array;
		Data[1] = 4;
		dataLen = 2;
		for(i=0;i<Num;i++)
		{
			if(i < 2)
				dwTmp	= MDW(pBuf[4*i+3],pBuf[4*i+2],pBuf[4*i+1],pBuf[4*i]);
			else
				dwTmp	= MDW(pBuf[4*i+3]&0x7f,pBuf[4*i+2],pBuf[4*i+1],pBuf[4*i]);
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
					if((pBuf[4*i+3]&0x80)==0x80)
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
		db_WriteRecordData(wMPNo,pPara->dwMainOad,pPara->dwDataSaveTime,&Data[0], dataLen);
		break;
	case 0x061007FF: //象限电能
	case 0x061207FF:
		if(byLen < (16+5))
			return;
		Num = (byLen-5)/4;
		if(Num>4)
			return;
		Data[0] = dt_array;
		Data[1] = 4;
		dataLen = 2;
		for(i=0;i<Num;i++)
		{
			dwTmp	= MDW(pBuf[4*i+3],pBuf[4*i+2],pBuf[4*i+1],pBuf[4*i]);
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
		db_WriteRecordData(wMPNo,pPara->dwMainOad,pPara->dwDataSaveTime,&Data[0], dataLen);
		break;
	case 0x061008FF: //有功无功需量块
	case 0x061208FF:
		if(byLen < (3*2+5))
			return;
		Num = (byLen-5)/3;
		if(Num>2)
			return;
		Data[0] = dt_array;
		Data[1] = max(2,Num);
		dataLen = 2;
		for(i=0;i<Num;i++)
		{
			dwTmp	= MDW(0,(uint8)(pBuf[3*i+2]&0x7f),pBuf[3*i+1],pBuf[3*i]);
			if(IsBCD(dwTmp))
			{
				Data[dataLen++] = dt_double_long;
				nTmp = (int32)DWBcd2Bin(dwTmp);
				if((pBuf[3*i+2]&0x80)==0x80)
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
		db_WriteRecordData(wMPNo,pPara->dwMainOad,pPara->dwDataSaveTime,&Data[0], dataLen);
		break;
	case 0x06100CFF:
	case 0x06100DFF:
	case 0x06100EFF:
	case 0x06110CFF:
	case 0x06110DFF:
	case 0x06110EFF:
        if(byLen < (20+5))
			return;
		Num = (byLen-5)/5;
		if(Num>4)
			return;
		Data[0] = dt_array;
		Data[1] = 4;
		dataLen = 2;
		for(i=0;i<Num;i++)
		{
			dwTmp	= MDW(pBuf[5*i+3],pBuf[5*i+2],pBuf[5*i+1],pBuf[5*i+0]);
			if(IsBCD(dwTmp) && (pBuf[5*i+4] < 0xA0))
			{
				Data[dataLen++] = dt_long64;

				ndata64 = dwTmp;
				dwTmp = pBuf[5*i+4];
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
		db_WriteRecordData(wMPNo,pPara->dwMainOad,pPara->dwDataSaveTime,&Data[0], dataLen);
		break;
	case 0x061106FF:
		if(byLen < (10+5))
			return;
		Num = (byLen-5)/5;
		if(Num>2)
			return;
		Data[0] = dt_array;
		Data[1] = 2;
		dataLen = 2;
		for(i=0;i<Num;i++)
		{
			dwTmp	= MDW(pBuf[5*i+3],pBuf[5*i+2],pBuf[5*i+1],pBuf[5*i+0]);
			if(IsBCD(dwTmp) && (pBuf[5*i+4] < 0xA0))
			{
				Data[dataLen++] = dt_long64_unsigned;

				ndata64 = dwTmp;
				dwTmp = pBuf[5*i+4];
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
		db_WriteRecordData(wMPNo,pPara->dwMainOad,pPara->dwDataSaveTime,&Data[0], dataLen);
		break;
	case 0x061107FF:
		if(byLen < (20+5))
			return;
		Num = (byLen-5)/5;
		if(Num>4)
			return;
		Data[0] = dt_array;
		Data[1] = 4;
		dataLen = 2;
		for(i=0;i<Num;i++)
		{
			dwTmp	= MDW(pBuf[5*i+3],pBuf[5*i+2],pBuf[5*i+1],pBuf[5*i+0]);
			if(IsBCD(dwTmp) && (pBuf[5*i+4] < 0xA0))
			{
				Data[dataLen++] = dt_long64_unsigned;

				ndata64 = dwTmp;
				dwTmp = pBuf[5*i+4];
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
		db_WriteRecordData(wMPNo,pPara->dwMainOad,pPara->dwDataSaveTime,&Data[0], dataLen);
		break;
	case 0x061109FF:
	case 0x06110AFF:
		if(byLen < (10+5))
			return;
		Num = (byLen-5)/5;
		if(Num>2)
			return;
		Data[0] = dt_array;
		Data[1] = 2;
		dataLen = 2;
		for(i=0;i<Num;i++)
		{
			dwTmp	= MDW(pBuf[5*i+3],pBuf[5*i+2],pBuf[5*i+1],pBuf[5*i+0]);
			if(IsBCD(dwTmp) && (pBuf[5*i+4] < 0xA0))
			{
				Data[dataLen++] = dt_long64_unsigned;

				ndata64 = dwTmp;
				dwTmp = pBuf[5*i+4];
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
		db_WriteRecordData(wMPNo,pPara->dwMainOad,pPara->dwDataSaveTime,&Data[0], dataLen);
		break;
	case 0x06E00001:
		break;
	case 0x06100601:
		if(byLen < (4+5))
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
	case 0x06100602:
		if(byLen < (4+5))
			return;
		Data[0] = dt_array;
		Data[1] = 4;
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
		if(IsBCD(dwTmp))
		{
			Data[dataLen++] = dt_double_long_unsigned;
			dwTmp = DWBcd2Bin(dwTmp);
			dataLen	+= gdw698Buf_double_long_unsigned(&Data[dataLen],&dwTmp,TD21);
		}
		else
			Data[dataLen++] = dt_null;
		//组合无功1&2
		Data[dataLen++] = dt_null;
		Data[dataLen++] = dt_null;
		db_WriteRecordData(wMPNo,pPara->dwMainOad|0x000000FF,pPara->dwDataSaveTime,&Data[0], dataLen);
		break;
	case 0x06100701:
	case 0x06100702:
	case 0x06100703:
	case 0x06100704:
		if(byLen < (4+5))
			return;
		Data[0] = dt_array;
		Data[1] = 1;
		dataLen = 2;
		dwTmp = MDW(pBuf[3],pBuf[2],pBuf[1],pBuf[0]);
		if(IsBCD(dwTmp))
		{
			Data[dataLen++] = dt_double_long_unsigned;
			dwTmp = DWBcd2Bin(dwTmp);
			dataLen	+= gdw698Buf_double_long_unsigned(&Data[dataLen],&dwTmp,TD21);
		}
		else
			Data[dataLen++] = dt_null;
		db_WriteRecordData(wMPNo,pPara->dwMainOad,pPara->dwDataSaveTime,&Data[0], dataLen);
		break;
	case 0x06100603:
	case 0x06100604:
		if(byLen < (4+5))
			return;
		Data[0] = dt_array;
		Data[1] = 1;
		dataLen = 2;
		dwTmp = MDW(pBuf[3]&0x7F,pBuf[2],pBuf[1],pBuf[0]);
		if(IsBCD(dwTmp))
		{
			Data[dataLen++] = dt_double_long;
			nTmp = DWBcd2Bin(dwTmp);
			if((pBuf[3]&0x80)==0x80)
				nTmp = 0-nTmp;
			dataLen	+= gdw698Buf_double_long(&Data[dataLen],&nTmp,TD21);
		}
		else
			Data[dataLen++] = dt_null;
		db_WriteRecordData(wMPNo,pPara->dwMainOad,pPara->dwDataSaveTime,&Data[0], dataLen);
		break;
	case 0x02800001:
		if(byLen < 3)
			return;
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
		db_WriteRecordData(wMPNo,pPara->dwMainOad,pPara->dwDataSaveTime,&Data[0], dataLen);
		break;
	case 0x061030FF:	//高精度组合无功总电能块
        if(byLen < (10+5)) //长度5是时间戳
			return;
		Num = (byLen-5)/5;
		if(Num>2)
			return;
		Data[0] = dt_array;
		Data[1] = 2;
		dataLen = 2;
		for(i=0;i<Num;i++)
		{
			dwTmp	= MDW(pBuf[5*i+3],pBuf[5*i+2],pBuf[5*i+1],pBuf[5*i+0]);
			if(IsBCD(dwTmp) && (pBuf[5*i+4] < 0xA0))
			{
				Data[dataLen++] = dt_long64;
				
				ndata64 = dwTmp;
				dwTmp = pBuf[5*i+4];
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
		db_WriteRecordData(wMPNo,pPara->dwMainOad,pPara->dwDataSaveTime,&Data[0], dataLen);
		break;
	}
    AddReUpList(pPara->wTaskNo,wMPNo,pPara->dwMainOad,pPara->dwDataSaveTime);
}

static void _Rx_CurveCCO(TMasterFramePara *pPara,uint16 wMPNo,uint8 *pInBuf,uint8 byLen)
{//模块负荷记录
	TCCOLoad *pload = (TCCOLoad*)pInBuf;
	uint32 dataid = pload->firstid;
	uint8 item_num[9] = {3,3,4,4,4,4,4,2,1};
	uint8 item_len[9] = {2,3,3,3,2,4,4,3,3};
	uint8 i,*pbuf=&pload->databuf[0];
	uint8 len=0,tmp_len=0;
	uint8 szBuf[128]={0};
	uint8 idx=0;

	for(i=0; i<pload->id_num; i++)
	{
        if((dataid < 0x06120101) || (dataid > 0x06120900))
			break;
		idx = (uint8)(LHBYTE(dataid) - 1);
		if(LLBYTE(dataid) == 0xFF)
			tmp_len = item_num[idx] * item_len[idx] * pload->point_num;
		else
			tmp_len = item_len[idx] * pload->point_num;
		//按照标准645规约中0610曲线格式组包
		memset(szBuf,0,sizeof(szBuf));
		len = 0;
		memcpy(&szBuf[len],pload->start_time,5);
        len += 5;
		memcpy(&szBuf[len],pbuf,tmp_len);
		len += tmp_len;
        //处理数据
		pPara->dwMainOad = dataid;
		_Rx_CurveEx(pPara,wMPNo,szBuf,len);
		if(!check_dataSame(pbuf,(uint32)tmp_len,0xFF))
		{//数据有效
			fresh_task_fail(wMPNo,pPara->wTaskNo,pPara->dwDataSaveTime,dataid);
		}
		//下一个数据项
		pbuf += tmp_len;
		dataid = MDW(pbuf[3],pbuf[2],pbuf[1],pbuf[0]);
		pbuf += 4;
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

	Trace("data len %d",byLen);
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
	uint16 wTmp;

	if (byLen < 14)
		return;
	tTime.Sec  = Bcd2Bin((uint8)(pBuf[0]&0x7F));
	tTime.Min  = Bcd2Bin((uint8)(pBuf[1]&0x7F));
	tTime.Hour = Bcd2Bin((uint8)(pBuf[2]&0x3F));
	tTime.Day  = Bcd2Bin((uint8)(pBuf[3]&0x3F));
	tTime.Mon  = Bcd2Bin((uint8)(pBuf[4]&0x1F));
	tTime.wYear= (uint16)(Bcd2Bin(pBuf[5]) + 2000);
	wTmp = MW(pBuf[13],pBuf[12]);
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
		else
		{//对正反有无功电能在回应异常的情况下，需要检验是否需要重读
			pApp->byFrameFlag |= BIT1;
			fresh_task_fail(wMPNo,pFramePara->wTaskNo,pFramePara->dwDataSaveTime,pApp->last_cj_dataid);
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
        if((HIWORD(csgId) == 0x0610) && (pRxFm->byDataLen == 4))
		{//负荷记录回复9104
			if(GetMin()/15 != pFramePara->dwDataSaveTime/15)
			{//跨周期的当做采集成功，当前周期的，等待后续补抄
				fresh_task_fail(wMPNo,pFramePara->wTaskNo,pFramePara->dwDataSaveTime,csgId);
			}
		}
		else
			fresh_task_fail(wMPNo,pFramePara->wTaskNo,pFramePara->dwDataSaveTime,csgId);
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
	case 0x02800001: _Rx_VCI(pFramePara,wMPNo,18,pRead,byRLen);	    return;
	case 0x02800002: _Rx_VCV(pFramePara,wMPNo,29,pRead,byRLen);	    return;
	case 0x0207FF00: _Rx_PhAngle(pFramePara,wMPNo,22,pRead,byRLen); return;

	case 0x0101FF00: _Rx_XL07(pFramePara,wMPNo,0,pRead,byRLen);	    return;
	case 0x0102FF00: _Rx_XL07(pFramePara,wMPNo,5,pRead,byRLen);	    return;
	case 0x0103FF00: _Rx_XL07(pFramePara,wMPNo,10,pRead,byRLen);	return;
	case 0x0104FF00: _Rx_XL07(pFramePara,wMPNo,15,pRead,byRLen);	return;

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
	case 0x05600001:	return;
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
