///////////////////////////////////////////////////////////////
//	文 件 名 : m645_2007code.h
//	文件功能 : 
//	作    者 : 
//	创建时间 : 2009年3月13日
//	项目名称 ：版本管理
//	操作系统 : 
//	备    注 : 
//	历史记录 : 
///////////////////////////////////////////////////////////////
#ifndef __MCSG645_2007CODE_H__
#define __MCSG645_2007CODE_H__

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

		MSF_IN,				//零线电流
		MSF_I0,				//零序电流
		MSF_FREQ,			//电网频率

		MSF_TEMP,			//电表温度
		MSF_EBIKE_CHARG,	//电瓶车充电标识
		MSF_EBIKE_CHARG_GD,	//电瓶车充电标识-GD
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
		MSF_DAY_EC_DD,		//日电碳计量统计数据
		MSF_DAY_EC_DD_GD,	//GD日电碳计量统计数据
		MSF_DAY_LOAD_IDF,	//日冻结负荷辨识数据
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
		MSF_LOAD_MODE,		//负荷记录模式字
		MSF_LOAD_GAP_1,		//第1类负荷记录间隔时间
		MSF_LOAD_GAP_2,		//第2类负荷记录间隔时间
		MSF_LOAD_GAP_3,		//第3类负荷记录间隔时间
		MSF_LOAD_GAP_4,		//第4类负荷记录间隔时间
		MSF_LOAD_GAP_5,		//第5类负荷记录间隔时间
		MSF_LOAD_GAP_6,		//第6类负荷记录间隔时间
		MSF_LOAD_GAP_7,		//第7类负荷记录间隔时间
		MSF_LOAD_GAP_8,		//第8类负荷记录间隔时间
		MSF_LOAD_GAP_10,	//组合有功费率1-4负荷记录间隔时间
		MSF_LOAD_GAP_11,	//组合有功费率5-8负荷记录间隔时间
		MSF_LOAD_GAP_12,	//组合有功费率9-12负荷记录间隔时间
		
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
		MSF_CUR_LOAD_IDF,	//15分钟负荷辨识数据
		MSF_HOUR_LOAD_IDF,	//小时冻结负荷辨识数据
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
		MSF_FIEXIBLE_ZFJ,	//蒸发器进水温度
		MSF_FIEXIBLE_ZFC,	//蒸发器出水温度
		MSF_FIEXIBLE_LNJ,	//冷凝进水
		MSF_FIEXIBLE_LNC,	//冷凝出水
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
        //网关表管理单元
		MSF_MU_EVENT_STA,   //管理单元状态
		MSF_MU_VOLDIP_A,    //电压暂降事件 A相
		MSF_MU_VOLDIP_B,    //电压暂降事件 B相
		MSF_MU_VOLDIP_C,    //电压暂降事件 C相
		//
		MSF_FIEXIBLE_CNCTRL,//储能系统当前控制状态
		MSF_FIEXIBLE_CNRUN,	//储能装置运行状态
		MSF_FIEXIBLE_CNSOC,	//储能总SOC：百分比
		MSF_FIEXIBLE_CNSOH,	//储能总SOH：百分比
		MSF_FIEXIBLE_CNPWR,	//储能总直流功率
		MSF_FIEXIBLE_CNINPWR,	//高压进线总功率
		MSF_FIEXIBLE_CNJLP,	//高压进线计量总功率
		MSF_FIEXIBLE_CNJLQ,	//高压进线计量总无功功率
		MSF_FIEXIBLE_CNJLCOS, //高压进线计量总功率因数
		MSF_FIEXIBLE_CNCDDD,	//充电累电量
		MSF_FIEXIBLE_CNFDDD,	//放电累电量
		MSF_NO_MAX,
};

#endif
