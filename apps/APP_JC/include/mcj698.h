/*
	mcj698.h
	能源控制器双芯通信交采APP头文件
*/
#ifndef __mcj698_h
#define __mcj698_h
#include "gdw698base.h"

//仅一个秒和毫秒(相对2000-01-01 00:00:00的秒和毫秒)
typedef struct{
	uint32	sec;
	uint32	ms;
}tSimpleTim;

//简单对齐型日期
typedef struct {
	uint16	year;		// 年
	uint8	month;		// 月
	uint8	day;		// 日
}tSimpleDate;

//谐波最大分析次数
//.#define HAMONIC_ANYSIS_NUM				(41)

/* 常规电能量 */
typedef struct{
	uint64 Eng_ACTIVE_POS;
	uint64 Eng_ACTIVE_NEG;
	uint64 Eng_REACTIVE_I;
	uint64 Eng_REACTIVE_II;
	uint64 Eng_REACTIVE_III;
	uint64 Eng_REACTIVE_IV;
}tOneNormalEng;

/* 常规电能量-精简型/非高精度型 */
typedef struct{
	uint32 Eng_ACTIVE_POS;
	uint32 Eng_ACTIVE_NEG;
	uint32 Eng_REACTIVE_I;
	uint32 Eng_REACTIVE_II;
	uint32 Eng_REACTIVE_III;
	uint32 Eng_REACTIVE_IV;
}tOneNormalEng_Mini;

/* 组合电能量 */
typedef struct{
	uint64 Eng_ACTIVE_COMB;
	uint64 Eng_REACTIVE_COMB1;
	uint64 Eng_REACTIVE_COMB2;
}tOneComBEng;

/* 组合电能量-精简型/非高精度型 */
typedef struct{
	int32 Eng_ACTIVE_COMB;
	int32 Eng_REACTIVE_COMB1;
	int32 Eng_REACTIVE_COMB2;
}tOneComBEng_Mini;

/* 扩展电能量 */
typedef struct{
	uint64 Eng_APPARENT_POS;
	uint64 Eng_APPARENT_NEG;
	uint64 Eng_BASE_ACTIVE_POS;
	uint64 Eng_BASE_ACTIVE_NEG;
	uint64 Eng_HARM_ACTIVE_POS;
	uint64 Eng_HARM_ACTIVE_NEG;
}tOneExtendEng;

enum{
	PH_A	=	0,
	PH_B,
	PH_C,
	PH_NUM,
	PH_N = PH_NUM,
	PH_T = PH_NUM,
};

/* 象限定义 */
enum{
	QUADRANT_I		=	0,
	QUADRANT_II,
	QUADRANT_III,
	QUADRANT_IV,
	QUADRANT_MAX,
};

enum{
	LINE_BA	=	0,
	LINE_CA,
	LINE_NUM_2,
	LINE_CB = LINE_NUM_2,
	LINE_NUM_3,
};

/*	对称分量法(三序分量)  */
enum{
	SEQUENCE_POS		=	0,		//正序
	SEQUENCE_NEG,					//负序
	SEQUENCE_ZERO,					//零序
	SEQUENCE_MAX,
};

/*	不平衡种类  */
enum{
	UNBALANCE_NEG_SEQ	=	0,		//负序不平衡
	UNBALANCE_ZERO_SEQ,				//零序不平衡
	UNBALANCE_TYPE_MAX,
};

#define SCU_MODE  "V2.00"

#define MAKE_OAD(oi,attr,index)					MDW2(oi, MW(attr, index))

/* OI高4bit 大类  */
#define OI_CLASS_ENERGY					0x00
#define OI_CLASS_DEMAND					0x01
#define OI_CLASS_VARIABLE				0x02
#define OI_CLASS_EVENT					0x03
#define OI_CLASS_PARA_VARIABLE			0x04
#define OI_CLASS_FREEZE					0x05
#define OI_CLASS_CJ_DAEMON				0x06
#define OI_CLASS_CONTROL				0x08
#define OI_CLASS_WSD_DEF				0x0D
#define OI_CLASS_FILE_XFER				0x0F
	
/* 电能量类OI */	
#define OI_G_ACTIVE_COMB				0x0000		//组合有功
#define OI_G_ACTIVE_POS					0x0010		//正向有功
#define OI_G_ACTIVE_POS_A				0x0011		//正向有功A
#define OI_G_ACTIVE_POS_B				0x0012		//正向有功B
#define OI_G_ACTIVE_POS_C				0x0013		//正向有功C
#define OI_G_ACTIVE_NEG					0x0020		//反向有功
#define OI_G_ACTIVE_NEG_A				0x0021		//反向有功A
#define OI_G_ACTIVE_NEG_B				0x0022		//反向有功B
#define OI_G_ACTIVE_NEG_C				0x0023		//反向有功C
#define OI_G_REACTIVE_COMB1				0x0030		//组合无功1
#define OI_G_REACTIVE_COMB1_A			0x0031		//组合无功1A
#define OI_G_REACTIVE_COMB1_B			0x0032		//组合无功1B
#define OI_G_REACTIVE_COMB1_C			0x0033		//组合无功1C
#define OI_G_REACTIVE_COMB2				0x0040		//组合无功2
#define OI_G_REACTIVE_COMB2_A			0x0041		//组合无功2A
#define OI_G_REACTIVE_COMB2_B			0x0042		//组合无功2B
#define OI_G_REACTIVE_COMB2_C			0x0043		//组合无功2C
#define OI_G_REACTIVE_I					0x0050		//第1象限无功
#define OI_G_REACTIVE_I_A				0x0051		//第1象限无功A
#define OI_G_REACTIVE_I_B				0x0052		//第1象限无功B
#define OI_G_REACTIVE_I_C				0x0053		//第1象限无功C
#define OI_G_REACTIVE_II				0x0060		//第2象限无功
#define OI_G_REACTIVE_II_A				0x0061		//第2象限无功A
#define OI_G_REACTIVE_II_B				0x0062		//第2象限无功B
#define OI_G_REACTIVE_II_C				0x0063		//第2象限无功C
#define OI_G_REACTIVE_III				0x0070		//第3象限无功
#define OI_G_REACTIVE_III_A				0x0071		//第3象限无功A
#define OI_G_REACTIVE_III_B				0x0072		//第3象限无功B
#define OI_G_REACTIVE_III_C				0x0073		//第3象限无功C
#define OI_G_REACTIVE_IV				0x0080		//第4象限无功
#define OI_G_REACTIVE_IV_A				0x0081		//第4象限无功A
#define OI_G_REACTIVE_IV_B				0x0082		//第4象限无功B
#define OI_G_REACTIVE_IV_C				0x0083		//第4象限无功C
#define OI_G_APPARENT_POS				0x0090		//正向视在电能
#define OI_G_APPARENT_POS_A				0x0091		//正向视在电能A
#define OI_G_APPARENT_POS_B				0x0092		//正向视在电能B
#define OI_G_APPARENT_POS_C				0x0093		//正向视在电能C
#define OI_G_APPARENT_NEG				0x00A0		//反向视在电能
#define OI_G_APPARENT_NEG_A				0x00A1		//反向视在电能A
#define OI_G_APPARENT_NEG_B				0x00A2		//反向视在电能B
#define OI_G_APPARENT_NEG_C				0x00A3		//反向视在电能C
#define OI_G_BASE_ACTIVE_POS			0x0110		//正向有功基波总电能
#define OI_G_BASE_ACTIVE_POS_A			0x0111		//正向有功基波总电能A
#define OI_G_BASE_ACTIVE_POS_B			0x0112		//正向有功基波总电能B
#define OI_G_BASE_ACTIVE_POS_C			0x0113		//正向有功基波总电能C
#define OI_G_BASE_ACTIVE_NEG			0x0120		//反向有功基波总电能
#define OI_G_BASE_ACTIVE_NEG_A			0x0121		//反向有功基波总电能A
#define OI_G_BASE_ACTIVE_NEG_B			0x0122		//反向有功基波总电能B
#define OI_G_BASE_ACTIVE_NEG_C			0x0123		//反向有功基波总电能C
#define OI_G_HARM_ACTIVE_POS			0x0210		//正向有功谐波总电能
#define OI_G_HARM_ACTIVE_POS_A			0x0211		//正向有功谐波总电能A
#define OI_G_HARM_ACTIVE_POS_B			0x0212		//正向有功谐波总电能B
#define OI_G_HARM_ACTIVE_POS_C			0x0213		//正向有功谐波总电能C
#define OI_G_HARM_ACTIVE_NEG			0x0220		//反向有功谐波总电能
#define OI_G_HARM_ACTIVE_NEG_A			0x0221		//反向有功谐波总电能A
#define OI_G_HARM_ACTIVE_NEG_B			0x0222		//反向有功谐波总电能B
#define OI_G_HARM_ACTIVE_NEG_C			0x0223		//反向有功谐波总电能C

/* 需量类OI */
#define OI_G_ACTIVE_POS_DEMAND			0x1010		//正向有功最大需量
#define OI_G_ACTIVE_POS_DEMAND_A		0x1011		//正向有功最大需量A
#define OI_G_ACTIVE_POS_DEMAND_B		0x1012		//正向有功最大需量B
#define OI_G_ACTIVE_POS_DEMAND_C		0x1013		//正向有功最大需量C
#define OI_G_ACTIVE_NEG_DEMAND			0x1020		//反向有功最大需量
#define OI_G_ACTIVE_NEG_DEMAND_A		0x1021		//反向有功最大需量A
#define OI_G_ACTIVE_NEG_DEMAND_B		0x1022		//反向有功最大需量B
#define OI_G_ACTIVE_NEG_DEMAND_C		0x1023		//反向有功最大需量C
#define OI_G_REACTIVE_COMB1_DEMAND		0x1030		//组合无功1最大需量
#define OI_G_REACTIVE_COMB1_DEMAND_A	0x1031		//组合无功1最大需量A
#define OI_G_REACTIVE_COMB1_DEMAND_B	0x1032		//组合无功1最大需量B
#define OI_G_REACTIVE_COMB1_DEMAND_C	0x1033		//组合无功1最大需量C
#define OI_G_REACTIVE_COMB2_DEMAND		0x1040		//组合无功2最大需量
#define OI_G_REACTIVE_COMB2_DEMAND_A	0x1041		//组合无功2最大需量A
#define OI_G_REACTIVE_COMB2_DEMAND_B	0x1042		//组合无功2最大需量B
#define OI_G_REACTIVE_COMB2_DEMAND_C	0x1043		//组合无功2最大需量C
#define OI_G_REACTIVE_I_DEMAND			0x1050		//第1象限最大需量
#define OI_G_REACTIVE_I_DEMAND_A		0x1051		//第1象限最大需量A
#define OI_G_REACTIVE_I_DEMAND_B		0x1052		//第1象限最大需量B
#define OI_G_REACTIVE_I_DEMAND_C		0x1053		//第1象限最大需量C
#define OI_G_REACTIVE_II_DEMAND			0x1060		//第2象限最大需量
#define OI_G_REACTIVE_II_DEMAND_A		0x1061		//第2象限最大需量A
#define OI_G_REACTIVE_II_DEMAND_B		0x1062		//第2象限最大需量B
#define OI_G_REACTIVE_II_DEMAND_C		0x1063		//第2象限最大需量C
#define OI_G_REACTIVE_III_DEMAND		0x1070		//第3象限最大需量
#define OI_G_REACTIVE_III_DEMAND_A		0x1071		//第3象限最大需量A
#define OI_G_REACTIVE_III_DEMAND_B		0x1072		//第3象限最大需量B
#define OI_G_REACTIVE_III_DEMAND_C		0x1073		//第3象限最大需量C
#define OI_G_REACTIVE_IV_DEMAND			0x1080		//第4象限最大需量
#define OI_G_REACTIVE_IV_DEMAND_A		0x1081		//第4象限最大需量A
#define OI_G_REACTIVE_IV_DEMAND_B		0x1082		//第4象限最大需量B
#define OI_G_REACTIVE_IV_DEMAND_C		0x1083		//第4象限最大需量C
#define OI_G_APPARENT_POS_DEMAND		0x1090		//正向视在最大需量
#define OI_G_APPARENT_POS_DEMAND_A		0x1091		//正向视在最大需量A
#define OI_G_APPARENT_POS_DEMAND_B		0x1092		//正向视在最大需量B
#define OI_G_APPARENT_POS_DEMAND_C		0x1093		//正向视在最大需量C
#define OI_G_APPARENT_NEG_DEMAND		0x10A0		//反向视在最大需量
#define OI_G_APPARENT_NEG_DEMAND_A		0x10A1		//反向视在最大需量A
#define OI_G_APPARENT_NEG_DEMAND_B		0x10A2		//反向视在最大需量B
#define OI_G_APPARENT_NEG_DEMAND_C		0x10A3		//反向视在最大需量C
#define OI_G_ACTIVE_POS_FREEZE_DEMAND		0x1110		//冻结->正向有功最大需量
#define OI_G_ACTIVE_POS_FREEZE_DEMAND_A		0x1111		//冻结->正向有功最大需量A
#define OI_G_ACTIVE_POS_FREEZE_DEMAND_B		0x1112		//冻结->正向有功最大需量B
#define OI_G_ACTIVE_POS_FREEZE_DEMAND_C		0x1113		//冻结->正向有功最大需量C
#define OI_G_ACTIVE_NEG_FREEZE_DEMAND		0x1120		//冻结->反向有功最大需量
#define OI_G_ACTIVE_NEG_FREEZE_DEMAND_A		0x1121		//冻结->反向有功最大需量A
#define OI_G_ACTIVE_NEG_FREEZE_DEMAND_B		0x1122		//冻结->反向有功最大需量B
#define OI_G_ACTIVE_NEG_FREEZE_DEMAND_C		0x1123		//冻结->反向有功最大需量C
#define OI_G_REACTIVE_COMB1_FREEZE_DEMAND	0x1130		//冻结->组合无功1最大需量
#define OI_G_REACTIVE_COMB1_FREEZE_DEMAND_A	0x1131		//冻结->组合无功1最大需量A
#define OI_G_REACTIVE_COMB1_FREEZE_DEMAND_B	0x1132		//冻结->组合无功1最大需量B
#define OI_G_REACTIVE_COMB1_FREEZE_DEMAND_C	0x1133		//冻结->组合无功1最大需量C
#define OI_G_REACTIVE_COMB2_FREEZE_DEMAND	0x1140		//冻结->组合无功2最大需量
#define OI_G_REACTIVE_COMB2_FREEZE_DEMAND_A	0x1141		//冻结->组合无功2最大需量A
#define OI_G_REACTIVE_COMB2_FREEZE_DEMAND_B	0x1142		//冻结->组合无功2最大需量B
#define OI_G_REACTIVE_COMB2_FREEZE_DEMAND_C	0x1143		//冻结->组合无功2最大需量C
#define OI_G_REACTIVE_I_FREEZE_DEMAND		0x1150		//冻结->第1象限最大需量
#define OI_G_REACTIVE_I_FREEZE_DEMAND_A		0x1151		//冻结->第1象限最大需量A
#define OI_G_REACTIVE_I_FREEZE_DEMAND_B		0x1152		//冻结->第1象限最大需量B
#define OI_G_REACTIVE_I_FREEZE_DEMAND_C		0x1153		//冻结->第1象限最大需量C
#define OI_G_REACTIVE_II_FREEZE_DEMAND		0x1160		//冻结->第2象限最大需量
#define OI_G_REACTIVE_II_FREEZE_DEMAND_A	0x1161		//冻结->第2象限最大需量A
#define OI_G_REACTIVE_II_FREEZE_DEMAND_B	0x1162		//冻结->第2象限最大需量B
#define OI_G_REACTIVE_II_FREEZE_DEMAND_C	0x1163		//冻结->第2象限最大需量C
#define OI_G_REACTIVE_III_FREEZE_DEMAND		0x1170		//冻结->第3象限最大需量
#define OI_G_REACTIVE_III_FREEZE_DEMAND_A	0x1171		//冻结->第3象限最大需量A
#define OI_G_REACTIVE_III_FREEZE_DEMAND_B	0x1172		//冻结->第3象限最大需量B
#define OI_G_REACTIVE_III_FREEZE_DEMAND_C	0x1173		//冻结->第3象限最大需量C
#define OI_G_REACTIVE_IV_FREEZE_DEMAND		0x1180		//冻结->第4象限最大需量
#define OI_G_REACTIVE_IV_FREEZE_DEMAND_A	0x1181		//冻结->第4象限最大需量A
#define OI_G_REACTIVE_IV_FREEZE_DEMAND_B	0x1182		//冻结->第4象限最大需量B
#define OI_G_REACTIVE_IV_FREEZE_DEMAND_C	0x1183		//冻结->第4象限最大需量C
#define OI_G_APPARENT_POS_FREEZE_DEMAND		0x1190		//冻结->正向视在最大需量
#define OI_G_APPARENT_POS_FREEZE_DEMAND_A	0x1191		//冻结->正向视在最大需量A
#define OI_G_APPARENT_POS_FREEZE_DEMAND_B	0x1192		//冻结->正向视在最大需量B
#define OI_G_APPARENT_POS_FREEZE_DEMAND_C	0x1193		//冻结->正向视在最大需量C
#define OI_G_APPARENT_NEG_FREEZE_DEMAND		0x11A0		//冻结->反向视在最大需量
#define OI_G_APPARENT_NEG_FREEZE_DEMAND_A	0x11A1		//冻结->反向视在最大需量A
#define OI_G_APPARENT_NEG_FREEZE_DEMAND_B	0x11A2		//冻结->反向视在最大需量B
#define OI_G_APPARENT_NEG_FREEZE_DEMAND_C	0x11A3		//冻结->反向视在最大需量C

/* 变量类OI */
#define OI_G_VOL						0x2000		//电压
#define OI_G_CUR						0x2001		//电流
#define OI_G_AngU						0x2002		//电压相角
#define OI_G_AngUI						0x2003		//电流相角
#define OI_G_P							0x2004		//有功功率
#define OI_G_Q							0x2005		//无功功率
#define OI_G_S							0x2006		//视在功率
#define OI_G_P_PERMIN					0x2007		//一分钟平均有功功率
#define OI_G_Q_PERMIN					0x2008		//一分钟平均无功功率
#define OI_G_S_PERMIN					0x2009		//一分钟平均视在功率
#define OI_G_COS						0x200A		//功率因数
#define OI_G_HARM_U						0x200D		//谐波电压含有率
#define OI_G_HARM_I						0x200E		//谐波电流含有率
#define OI_G_HZ							0x200F		//电网频率
#define OI_G_TEMP						0x2010		//表内温度
#define OI_G_BATV						0x2011		//时钟电池电压
#define OI_G_METERWORD					0x2014		//电能表运行状态字
#define OI_G_P_DEMAND_NOW				0x2017		//当前有功需量
#define OI_G_Q_DEMAND_NOW				0x2018		//当前无功需量
#define OI_G_S_DEMAND_NOW				0x2019		//当前视在需量
#define OI_G_U_UNBALANCE				0x2026		//电压不平衡
#define OI_G_I_UNBALANCE				0x2027		//电流不平衡
#define OI_G_LOADRATIO					0x2028		//负载率
#define OI_G_AHOURVALUE					0x2029		//安时值

#define OI_G_HARM_Vol                   0x2033      //谐波电压含有量
#define OI_G_HARM_Cur                   0x2034      //谐波电流含有量

#define OI_G_U_FLUCTATION				0x2035		//电压波动量

#define OI_G_Flicker_Short				0x2037		//电压短时闪变
#define OI_G_Flicker_Long				0x2038		//电压长时闪变

#define OI_G_HARM_P						0x2048      //谐波有功功率

#define OI_G_LOOP_Status				0x2050      //回路状态

#define OI_G_VOL_STAT_U					0x2130		//电压合格率
#define OI_G_VOL_STAT_UA				0x2131		//A相电压合格率
#define OI_G_VOL_STAT_UB				0x2132		//B相电压合格率
#define OI_G_VOL_STAT_UC				0x2133		//C相电压合格率

#define OI_G_CUR_STAT_IA				0x2134		//A相电流极值统计
#define OI_G_CUR_STAT_IB				0x2135		//B相电流极值统计
#define OI_G_CUR_STAT_IC				0x2136		//C相电流极值统计
#define OI_G_CUR_STAT_IZ				0x2137		//零序电流极值统计

#define OI_G_AC_POW_STAT				0x2138		//有功功率极值统计数据
#define OI_G_RE_POW_STAT				0x2139		//无功功率极值统计数据
#define OI_G_PF_STAT					0x213A		//功率因数极值统计数据

#define OI_G_IMB_STAT_I					0x213B		//电流不平衡度越限统计数据
#define OI_G_IMB_STAT_U					0x213C		//电压不平衡度越限统计数据

#define OI_G_PF_SEC_STAT_T				0x2150		//功率因数区段统计数据
#define OI_G_PF_SEC_STAT_A				0x2151		//A相功率因数区段统计数据
#define OI_G_PF_SEC_STAT_B				0x2152		//B相功率因数区段统计数据
#define OI_G_PF_SEC_STAT_C				0x2153		//C相功率因数区段统计数据

#define OI_G_VOL_STAT_EX_U				0x2160		//电压合格率
#define OI_G_VOL_STAT_EX_UA				0x2161		//A相电压合格率
#define OI_G_VOL_STAT_EX_UB				0x2162		//B相电压合格率
#define OI_G_VOL_STAT_EX_UC				0x2163		//C相电压合格率

#define OI_G_DIFF_MAX					0x2171		//最大值数据块
#define OI_G_DIFF_MIN					0x2172		//最小值数据块
#define OI_G_DIFF_AVG					0x2173		//平均值数据块

#define OI_G_U_FLUC_STAT				0x2181		//电压波动统计数据

#define OI_G_BreakPh					0x2191      //断相统计数据 02:总 03：日 04：月
#define OI_G_LoseVol					0x2192      //失压统计数据 02:总 03：日 04：月
#define OI_G_LoseCur					0x2193      //失流统计数据 02:总 03：日 04：月

#define OI_G_POWERON_TIM				0x2203		//供电时间
#define OI_G_RESET_CNT					0x2204		//复位次数
#define OI_G_POWERON_TIM_SUM			0x2504		//累计工作时间

/* 参变量类OI */
#define OI_G_DATETIME					0x4000		//日期时间
#define OI_G_LOGIC_ADDR					0x4001		//通信逻辑地址
#define OI_G_METER_NO					0X4002		//表号
#define OI_G_TWO_TIMEZONE_SW_TIM		0x4008		//两套时区表切换时间
#define OI_G_TWO_DAYTI_SW_TIM			0x4009		//两套日时段切换时间
#define OI_G_TIMEZONE_NUM				0x400C		//时区时段数
#define OI_G_HARM_CALC_MAX				0x400E		//谐波分析次数
#define OI_G_COMMON_HOLIDAY_LIST		0x4011		//公共假日表
#define OI_G_WEEKHOLIDAY_SPWORD			0x4012		//周休日特征字
#define OI_G_WEEKHOLIDAY_DAYTI			0x4013		//周休日釆用的日时段表号
#define OI_G_TIMEZONE_LIST_NOW			0x4014		//当前套时区表
#define OI_G_TIMEZONE_LIST_RES			0x4015		//备用套时区表
#define OI_G_DAYTI_LIST_NOW				0x4016		//当前套日时段表
#define OI_G_DAYTI_LIST_RES				0x4017		//备用套日时段表
#define OI_G_VOL_STAT_PARA				0x4030		//电压合格率参数
#define OI_G_DEMAND_PERIOD				0x4100		//最大需量周期
#define OI_G_DEMAND_SLIP_MINUTEs		0x4101		//滑差时间
#define OI_G_P_CTRL_WORD				0x4112		//有功组合方式特征字
#define OI_G_Q_CTRL_WORD_1				0x4113		//无功组合方式1特征字
#define OI_G_Q_CTRL_WORD_2				0x4114		//无功组合方式2特征字
#define OI_G_EDEVICE					0x4300		//电气设备
#define OI_G_TOPO						0x4E06		//特征电流发送参数						
#define OI_G_TOPO_IDENTIFY_N			0x4E07		//特征电流信息识别				
#define OI_G_TOPO_IDENTIFY_ONE			0x4E08		//一个特征电流信号识别信息				

/* 事件类OI */
#define OI_G_EVT_LOSE_VOL				0x3000		/* 电能表失压事件 */
#define OI_G_EVT_WEAK_VOL				0x3001		/* 电能表欠压事件 */
#define OI_G_EVT_OVER_VOL				0x3002		/* 电能表过压事件 */
#define OI_G_EVT_BREAK_PH				0x3003		/* 电能表断相事件 */
#define OI_G_EVT_LOSE_CUR				0x3004		/* 电能表失流事件 */
#define OI_G_EVT_OVER_CUR				0x3005		/* 电能表过流事件 */
#define OI_G_EVT_BREAK_CUR				0x3006		/* 电能表断流事件 */
#define OI_G_EVT_BACK_PP				0x3007		/* 电能表潮流反向事件 */
#define OI_G_EVT_OVER_LOAD				0x3008		/* 电能表过载事件 */
#define OI_G_EVT_OVER_PXL				0x3009		/* 电能表正向有功需量超限事件 */
#define OI_G_EVT_OVER_NXL				0x300A		/* 电能表反向有功需量超限事件 */
#define OI_G_EVT_OVER_QXL				0x300B		/* 电能表无功需量超限事件 */
#define OI_G_EVT_OVER_PF				0x300C		/* 电能表功率因数超下限事件 */
#define OI_G_EVT_REVERSAL_VOL			0x300F		/* 电能表电压逆相序事件 */
#define OI_G_EVT_REVERSAL_CUR			0x3010		/* 电能表电流逆相序事件 */
#define OI_G_EVT_U_UNBALANCE			0x301D		/* 电能表电压不平衡事件 */
#define OI_G_EVT_I_UNBALANCE			0x301E		/* 电能表电流不平衡事件 */
#define OI_G_EVT_I_HIGH_UNBALANCE		0x302D		/* 电能表电流严重不平衡事件 */
#define OI_G_EVT_METER_CLR				0x3013		/* 电能量清零事件 */
#define OI_G_EVT_DEMAND_CLR				0x3014		/* 需量清零事件 */
#define OI_G_EVT_EVENT_CLR				0x3015		/* 事件清零事件 */
#define OI_G_EVT_U_DOWN					0x3049		/* 电压暂降 */
#define OI_G_EVT_U_UP					0x304A		/* 电压暂升 */
#define OI_G_EVT_U_BREAK				0x304B		/* 电压中断 */
#define OI_G_EVT_NEW_ITEMS				0x3320		/* 查询新增事件单元数 */


/* 冻结类OI */
#define OI_G_FREEZE_RT					0x5000	/* 瞬时冻结 */
#define OI_G_FREEZE_ON_SEC				0x5001	/* 秒冻结 */
#define OI_G_FREEZE_ON_MIN				0x5002	/* 分钟冻结 */
#define OI_G_FREEZE_ON_HOUR				0x5003	/* 小时冻结 */
#define OI_G_FREEZE_ON_MDAY				0x5004	/* 日冻结 */
#define OI_G_FREEZE_ON_COUNTDAY			0x5005	/* 结算日冻结 */
#define OI_G_FREEZE_ON_MON				0x5006	/* 月冻结 */
#define OI_G_FREEZE_ON_YEAR				0x5007	/* 年冻结 */
#define OI_G_FREEZE_ON_TIMEZONE_SW		0x5008	/* 时区表切换冻结 */
#define OI_G_FREEZE_ON_DAYPERIOD_SW		0x5009	/* 日时段表切换冻结 */

/* 用户自定义OI一览 */
#define OI_USR_THD_U					0xDF01		//自定义OI-电压畸变率
#define OI_USR_THD_I					0xDF02		//自定义OI-电流畸变率
#define OI_USR_YX_DATA					0xDF03		//自定义OI-遥信数据
#define OI_USR_YX_PARA					0xDF04		//自定义OI-遥信参数
#define OI_USR_ADJ_CMD					0xDF05		//自定义OI-校表
#define OI_USR_CLR_ENG					0xDF06		//自定义OI-清电能
#define OI_USR_UPDATE					0xDF07		//自定义OI-升级
#define OI_USR_RESET					0xDF08		//自定义OI-复位
#define OI_USR_HFloat_I					0xDF09		//自定义OI-高精度电流
#define OI_USR_HFloat_HZ				0xDF0A		//自定义OI-高精度频率
#define OI_USR_UBASEWAVE				0xDF0B		//自定义OI-基波电压
#define OI_USR_IBASEWAVE				0xDF0C		//自定义OI-基波电流
#define OI_USR_PBASEWAVE				0xDF0D		//自定义OI-基波有功功率
#define OI_USR_QBASEWAVE				0xDF0E		//自定义OI-基波无功功率
#define OI_USR_LINE_VOL					0xDF0F		//自定义OI-线电压
#define OI_USR_U_SEQ					0xDF10		//自定义OI-电压序量
#define OI_USR_I_SEQ					0xDF11		//自定义OI-电流序量
#define OI_USR_U_SOS					0xDF12		//自定义OI-电压SOS不平衡
#define OI_USR_I_SOS					0xDF13		//自定义OI-电流SOS不平衡
#define OI_USR_LOAD_SOS					0xDF14		//自定义OI-负载SOS不平衡
#define OI_USR_U_DIFF					0xDF15		//自定义OI-电压偏差
#define OI_USR_Hz_DIFF					0xDF16		//自定义OI-频率偏差
#define OI_USR_U_ANG_BY_UA				0xDF17		//自定义OI-以UA为参考的电压绝对相角值
#define OI_USR_I_ANG_BY_UA				0xDF18		//自定义OI-以UA为参考的电流绝对相角值
#define OI_USR_U_UNBALANCE_ZERO			0xDF19		//自定义OI-零序电压不平衡
#define OI_USR_AngI                     0xDF28      //自定义OI-电流相角
#define OI_USR_U_AUX					0xDF50		//自定义OI-辅助电源电压
#define OI_USR_FAULT_OWT				0xDF55		//自定义OI-故障发生后录波持续时间
#define OI_USR_FAULT_RWT				0xDF56		//自定义OI-故障恢复后录波持续时间
#define OI_USR_FAULT_OVT				0xDF57		//自定义OI-终端电压暂态异常持续期间有效值记录时刻
#define OI_USR_FAULT_RVT				0xDF58		//自定义OI-终端电压暂态异常恢复后有效值记录时刻
#define OI_USR_FAULT_DT					0xDF59		//自定义OI-电压跌落故障录波持续时间阈值
#define OI_USR_HARM_ANG					0xDF60      //自定义OI-谐波电压电流相角
#define OI_USR_U_LAG					0xDF80		//自定义OI-迟滞电压

/* 文件传输类OI一览 */
#define OI_G_FILE_SPLIT_FRAME			0xF000		//文件分帧传输管理
#define OI_G_FILE_SPLIT_BLOCK			0xF001		//文件分块传输管理
#define OI_G_FILE_EX					0xF002		//文件扩展传输管理


/* 双芯通讯之召测瞬时量OAD */
#define OAD_G_VOL					MAKE_OAD(OI_G_VOL 				, 0x02, 0x00)	//电压
#define OAD_G_VOL_ZERO              MAKE_OAD(OI_G_VOL 				, 0x04, 0x00)	//零序电压
#define OAD_G_CUR					MAKE_OAD(OI_G_CUR 				, 0x02, 0x00)	//电流
#define OAD_G_CUR_IN				MAKE_OAD(OI_G_CUR 				, 0x04, 0x00)	//零线电流
#define OAD_G_CUR_ZERO				MAKE_OAD(OI_G_CUR 				, 0x06, 0x00)	//零序电流
#define OAD_G_AngU					MAKE_OAD(OI_G_AngU 				, 0x02, 0x00)	//电压相角
#define OAD_G_AngI                  MAKE_OAD(OI_USR_AngI 			, 0x02, 0x00)	//电流相角
#define OAD_G_AngUI					MAKE_OAD(OI_G_AngUI 			, 0x02, 0x00)	//电压电流相角
#define OAD_G_P						MAKE_OAD(OI_G_P 				, 0x02, 0x00)	//有功功率
#define OAD_G_Q						MAKE_OAD(OI_G_Q 				, 0x02, 0x00)	//无功功率
#define OAD_G_S						MAKE_OAD(OI_G_S 				, 0x02, 0x00)	//视在功率
#define OAD_G_P_PERMIN				MAKE_OAD(OI_G_P_PERMIN 			, 0x02, 0x00)	//一分钟平均有功功率
#define OAD_G_Q_PERMIN				MAKE_OAD(OI_G_Q_PERMIN 			, 0x02, 0x00)	//一分钟平均无功功率
#define OAD_G_S_PERMIN				MAKE_OAD(OI_G_S_PERMIN 			, 0x02, 0x00)	//一分钟平均视在功率
#define OAD_G_COS					MAKE_OAD(OI_G_COS 				, 0x02, 0x00)	//功率因数
#define OAD_G_HZ					MAKE_OAD(OI_G_HZ 				, 0x02, 0x00)	//电网频率
#define OAD_G_TEMP					MAKE_OAD(OI_G_TEMP 				, 0x02, 0x00)	//表内温度
#define OAD_G_BATV					MAKE_OAD(OI_G_BATV 				, 0x02, 0x00)	//时钟电池电压
#define OAD_G_METERWORD				MAKE_OAD(OI_G_METERWORD 		, 0x02, 0x00)	//电能表运行状态字
#define OAD_G_P_DEMAND_NOW			MAKE_OAD(OI_G_P_DEMAND_NOW 		, 0x02, 0x00)	//当前有功需量
#define OAD_G_Q_DEMAND_NOW			MAKE_OAD(OI_G_Q_DEMAND_NOW 		, 0x02, 0x00)	//当前无功需量
#define OAD_G_S_DEMAND_NOW			MAKE_OAD(OI_G_S_DEMAND_NOW 		, 0x02, 0x00)	//当前视在需量
#define OAD_G_U_UNBALANCE			MAKE_OAD(OI_G_U_UNBALANCE 		, 0x02, 0x00)	//电压不平衡率
#define OAD_G_I_UNBALANCE			MAKE_OAD(OI_G_I_UNBALANCE 		, 0x02, 0x00)	//电流不平衡率
#define OAD_G_LOADRATIO				MAKE_OAD(OI_G_LOADRATIO 		, 0x02, 0x00)	//负载率
#define OAD_G_AHOUR					MAKE_OAD(OI_G_AHOURVALUE 		, 0x02, 0x00)	//安时值
#define OAD_G_U_FLUCTATION			MAKE_OAD(OI_G_U_FLUCTATION 		, 0x02, 0x00)	//电压波动量
#define OAD_G_Flicker_Short			MAKE_OAD(OI_G_Flicker_Short		, 0x02, 0x00)	//电压短时闪变
#define OAD_G_Flicker_Long			MAKE_OAD(OI_G_Flicker_Long 		, 0x02, 0x00)	//电压长时闪变
#define OAD_G_POWERON_TIM			MAKE_OAD(OI_G_POWERON_TIM 		, 0x02, 0x00)	//供电时间
#define OAD_G_RESET_CNT				MAKE_OAD(OI_G_RESET_CNT 		, 0x02, 0x00)	//复位次数
#define OAD_G_POWERON_TIM_SUM		MAKE_OAD(OI_G_POWERON_TIM_SUM 	, 0x02, 0x00)	//累计工作时间
#define OAD_G_HARM_UA				MAKE_OAD(OI_G_HARM_U 			, 0x02, 0x00)	//谐波电压A含有率
#define OAD_G_HARM_UB				MAKE_OAD(OI_G_HARM_U 			, 0x03, 0x00)	//谐波电压B含有率
#define OAD_G_HARM_UC				MAKE_OAD(OI_G_HARM_U 			, 0x04, 0x00)	//谐波电压C含有率
#define OAD_G_HARM_IA				MAKE_OAD(OI_G_HARM_I 			, 0x02, 0x00)	//谐波电流A含有率
#define OAD_G_HARM_IB				MAKE_OAD(OI_G_HARM_I 			, 0x03, 0x00)	//谐波电流B含有率
#define OAD_G_HARM_IC				MAKE_OAD(OI_G_HARM_I 			, 0x04, 0x00)	//谐波电流C含有率
#define OAD_G_VOL_STAT_U			MAKE_OAD(OI_G_VOL_STAT_U 		, 0x02, 0x00)	//A相电压合格率
#define OAD_G_VOL_STAT_UA			MAKE_OAD(OI_G_VOL_STAT_UA 		, 0x02, 0x00)	//A相电压合格率
#define OAD_G_VOL_STAT_UB			MAKE_OAD(OI_G_VOL_STAT_UB 		, 0x02, 0x00)	//B相电压合格率
#define OAD_G_VOL_STAT_UC			MAKE_OAD(OI_G_VOL_STAT_UC 		, 0x02, 0x00)	//C相电压合格率
#define OAD_G_VOL_STAT_EX_U			MAKE_OAD(OI_G_VOL_STAT_EX_U		, 0x02, 0x00)	//A相电压合格率
#define OAD_G_VOL_STAT_EX_UA		MAKE_OAD(OI_G_VOL_STAT_EX_UA 	, 0x02, 0x00)	//A相电压合格率
#define OAD_G_VOL_STAT_EX_UB		MAKE_OAD(OI_G_VOL_STAT_EX_UB 	, 0x02, 0x00)	//B相电压合格率
#define OAD_G_VOL_STAT_EX_UC		MAKE_OAD(OI_G_VOL_STAT_EX_UC 	, 0x02, 0x00)	//C相电压合格率

#define OAD_G_HARM_volA				MAKE_OAD(OI_G_HARM_Vol 			, 0x02, 0x00)	//谐波电压A含有量
#define OAD_G_HARM_volB				MAKE_OAD(OI_G_HARM_Vol 			, 0x03, 0x00)	//谐波电压B含有量
#define OAD_G_HARM_volC				MAKE_OAD(OI_G_HARM_Vol 			, 0x04, 0x00)	//谐波电压C含有量
#define OAD_G_HARM_curA				MAKE_OAD(OI_G_HARM_Cur 			, 0x02, 0x00)	//谐波电流A含有量
#define OAD_G_HARM_curB				MAKE_OAD(OI_G_HARM_Cur 			, 0x03, 0x00)	//谐波电流B含有量
#define OAD_G_HARM_curC				MAKE_OAD(OI_G_HARM_Cur 			, 0x04, 0x00)	//谐波电流C含有量
#define OAD_G_HARM_PA				MAKE_OAD(OI_G_HARM_P 			, 0x02, 0x00)	//谐波A相有功功率
#define OAD_G_HARM_PB				MAKE_OAD(OI_G_HARM_P 			, 0x03, 0x00)	//谐波B相有功功率
#define OAD_G_HARM_PC				MAKE_OAD(OI_G_HARM_P 			, 0x04, 0x00)	//谐波C相有功功率
#define OAD_G_HARM_PT				MAKE_OAD(OI_G_HARM_P 			, 0x07, 0x00)	//谐波合相有功功率
#define OAD_G_LOOP_Status			MAKE_OAD(OI_G_LOOP_Status 		, 0x02, 0x00)	//回路状态


/* 双芯通讯之召测电能量类OAD */
#define OAD_G_ACTIVE_COMB			MAKE_OAD(OI_G_ACTIVE_COMB		, 0x02, 0x00)	//组合有功
#define OAD_G_ACTIVE_POS			MAKE_OAD(OI_G_ACTIVE_POS		, 0x02, 0x00)	//正向有功
#define OAD_G_ACTIVE_POS_A			MAKE_OAD(OI_G_ACTIVE_POS_A		, 0x02, 0x00)	//正向有功A
#define OAD_G_ACTIVE_POS_B			MAKE_OAD(OI_G_ACTIVE_POS_B		, 0x02, 0x00)	//正向有功B
#define OAD_G_ACTIVE_POS_C			MAKE_OAD(OI_G_ACTIVE_POS_C		, 0x02, 0x00)	//正向有功C
#define OAD_G_ACTIVE_NEG			MAKE_OAD(OI_G_ACTIVE_NEG		, 0x02, 0x00)	//反向有功
#define OAD_G_ACTIVE_NEG_A			MAKE_OAD(OI_G_ACTIVE_NEG_A		, 0x02, 0x00)	//反向有功A
#define OAD_G_ACTIVE_NEG_B			MAKE_OAD(OI_G_ACTIVE_NEG_B		, 0x02, 0x00)	//反向有功B
#define OAD_G_ACTIVE_NEG_C			MAKE_OAD(OI_G_ACTIVE_NEG_C		, 0x02, 0x00)	//反向有功C
#define OAD_G_REACTIVE_COMB1		MAKE_OAD(OI_G_REACTIVE_COMB1	, 0x02, 0x00)	//组合无功1
#define OAD_G_REACTIVE_COMB1_A		MAKE_OAD(OI_G_REACTIVE_COMB1_A	, 0x02, 0x00)	//组合无功1A
#define OAD_G_REACTIVE_COMB1_B		MAKE_OAD(OI_G_REACTIVE_COMB1_B	, 0x02, 0x00)	//组合无功1B
#define OAD_G_REACTIVE_COMB1_C		MAKE_OAD(OI_G_REACTIVE_COMB1_C	, 0x02, 0x00)	//组合无功1C
#define OAD_G_REACTIVE_COMB2		MAKE_OAD(OI_G_REACTIVE_COMB2	, 0x02, 0x00)	//组合无功2
#define OAD_G_REACTIVE_COMB2_A		MAKE_OAD(OI_G_REACTIVE_COMB2_A	, 0x02, 0x00)	//组合无功2A
#define OAD_G_REACTIVE_COMB2_B		MAKE_OAD(OI_G_REACTIVE_COMB2_B	, 0x02, 0x00)	//组合无功2B
#define OAD_G_REACTIVE_COMB2_C		MAKE_OAD(OI_G_REACTIVE_COMB2_C	, 0x02, 0x00)	//组合无功2C
#define OAD_G_REACTIVE_I			MAKE_OAD(OI_G_REACTIVE_I		, 0x02, 0x00)	//第1象限无功
#define OAD_G_REACTIVE_I_A			MAKE_OAD(OI_G_REACTIVE_I_A		, 0x02, 0x00)	//第1象限无功A
#define OAD_G_REACTIVE_I_B			MAKE_OAD(OI_G_REACTIVE_I_B		, 0x02, 0x00)	//第1象限无功B
#define OAD_G_REACTIVE_I_C			MAKE_OAD(OI_G_REACTIVE_I_C		, 0x02, 0x00)	//第1象限无功C
#define OAD_G_REACTIVE_II			MAKE_OAD(OI_G_REACTIVE_II		, 0x02, 0x00)	//第2象限无功
#define OAD_G_REACTIVE_II_A			MAKE_OAD(OI_G_REACTIVE_II_A		, 0x02, 0x00)	//第2象限无功A
#define OAD_G_REACTIVE_II_B			MAKE_OAD(OI_G_REACTIVE_II_B		, 0x02, 0x00)	//第2象限无功B
#define OAD_G_REACTIVE_II_C			MAKE_OAD(OI_G_REACTIVE_II_C		, 0x02, 0x00)	//第2象限无功C
#define OAD_G_REACTIVE_III			MAKE_OAD(OI_G_REACTIVE_III		, 0x02, 0x00)	//第3象限无功
#define OAD_G_REACTIVE_III_A		MAKE_OAD(OI_G_REACTIVE_III_A	, 0x02, 0x00)	//第3象限无功A
#define OAD_G_REACTIVE_III_B		MAKE_OAD(OI_G_REACTIVE_III_B	, 0x02, 0x00)	//第3象限无功B
#define OAD_G_REACTIVE_III_C		MAKE_OAD(OI_G_REACTIVE_III_C	, 0x02, 0x00)	//第3象限无功C
#define OAD_G_REACTIVE_IV			MAKE_OAD(OI_G_REACTIVE_IV		, 0x02, 0x00)	//第4象限无功
#define OAD_G_REACTIVE_IV_A			MAKE_OAD(OI_G_REACTIVE_IV_A		, 0x02, 0x00)	//第4象限无功A
#define OAD_G_REACTIVE_IV_B			MAKE_OAD(OI_G_REACTIVE_IV_B		, 0x02, 0x00)	//第4象限无功B
#define OAD_G_REACTIVE_IV_C			MAKE_OAD(OI_G_REACTIVE_IV_C		, 0x02, 0x00)	//第4象限无功C
#define OAD_G_APPARENT_POS			MAKE_OAD(OI_G_APPARENT_POS		, 0x02, 0x00)	//正向视在电能
#define OAD_G_APPARENT_POS_A		MAKE_OAD(OI_G_APPARENT_POS_A	, 0x02, 0x00)	//正向视在电能A
#define OAD_G_APPARENT_POS_B		MAKE_OAD(OI_G_APPARENT_POS_B	, 0x02, 0x00)	//正向视在电能B
#define OAD_G_APPARENT_POS_C		MAKE_OAD(OI_G_APPARENT_POS_C	, 0x02, 0x00)	//正向视在电能C
#define OAD_G_APPARENT_NEG			MAKE_OAD(OI_G_APPARENT_NEG		, 0x02, 0x00)	//反向视在电能
#define OAD_G_APPARENT_NEG_A		MAKE_OAD(OI_G_APPARENT_NEG_A	, 0x02, 0x00)	//反向视在电能A
#define OAD_G_APPARENT_NEG_B		MAKE_OAD(OI_G_APPARENT_NEG_B	, 0x02, 0x00)	//反向视在电能B
#define OAD_G_APPARENT_NEG_C		MAKE_OAD(OI_G_APPARENT_NEG_C	, 0x02, 0x00)	//反向视在电能C
#define OAD_G_BASE_ACTIVE_POS		MAKE_OAD(OI_G_BASE_ACTIVE_POS	, 0x02, 0x00)	//正向有功基波总电能
#define OAD_G_BASE_ACTIVE_POS_A		MAKE_OAD(OI_G_BASE_ACTIVE_POS_A	, 0x02, 0x00)	//正向有功基波总电能A
#define OAD_G_BASE_ACTIVE_POS_B		MAKE_OAD(OI_G_BASE_ACTIVE_POS_B	, 0x02, 0x00)	//正向有功基波总电能B
#define OAD_G_BASE_ACTIVE_POS_C		MAKE_OAD(OI_G_BASE_ACTIVE_POS_C	, 0x02, 0x00)	//正向有功基波总电能C
#define OAD_G_BASE_ACTIVE_NEG		MAKE_OAD(OI_G_BASE_ACTIVE_NEG	, 0x02, 0x00)	//反向有功基波总电能
#define OAD_G_BASE_ACTIVE_NEG_A		MAKE_OAD(OI_G_BASE_ACTIVE_NEG_A	, 0x02, 0x00)	//反向有功基波总电能A
#define OAD_G_BASE_ACTIVE_NEG_B		MAKE_OAD(OI_G_BASE_ACTIVE_NEG_B	, 0x02, 0x00)	//反向有功基波总电能B
#define OAD_G_BASE_ACTIVE_NEG_C		MAKE_OAD(OI_G_BASE_ACTIVE_NEG_C	, 0x02, 0x00)	//反向有功基波总电能C
#define OAD_G_HARM_ACTIVE_POS		MAKE_OAD(OI_G_HARM_ACTIVE_POS	, 0x02, 0x00)	//正向有功谐波总电能
#define OAD_G_HARM_ACTIVE_POS_A		MAKE_OAD(OI_G_HARM_ACTIVE_POS_A	, 0x02, 0x00)	//正向有功谐波总电能A
#define OAD_G_HARM_ACTIVE_POS_B		MAKE_OAD(OI_G_HARM_ACTIVE_POS_B	, 0x02, 0x00)	//正向有功谐波总电能B
#define OAD_G_HARM_ACTIVE_POS_C		MAKE_OAD(OI_G_HARM_ACTIVE_POS_C	, 0x02, 0x00)	//正向有功谐波总电能C
#define OAD_G_HARM_ACTIVE_NEG		MAKE_OAD(OI_G_HARM_ACTIVE_NEG	, 0x02, 0x00)	//反向有功谐波总电能
#define OAD_G_HARM_ACTIVE_NEG_A		MAKE_OAD(OI_G_HARM_ACTIVE_NEG_A	, 0x02, 0x00)	//反向有功谐波总电能A
#define OAD_G_HARM_ACTIVE_NEG_B		MAKE_OAD(OI_G_HARM_ACTIVE_NEG_B	, 0x02, 0x00)	//反向有功谐波总电能B
#define OAD_G_HARM_ACTIVE_NEG_C		MAKE_OAD(OI_G_HARM_ACTIVE_NEG_C	, 0x02, 0x00)	//反向有功谐波总电能C

#define OAD_G_H_ACTIVE_COMB			MAKE_OAD(OI_G_ACTIVE_COMB		, 0x04, 0x00)	//高精度组合有功
#define OAD_G_H_ACTIVE_POS			MAKE_OAD(OI_G_ACTIVE_POS		, 0x04, 0x00)	//高精度正向有功
#define OAD_G_H_ACTIVE_POS_A		MAKE_OAD(OI_G_ACTIVE_POS_A		, 0x04, 0x00)	//高精度正向有功A
#define OAD_G_H_ACTIVE_POS_B		MAKE_OAD(OI_G_ACTIVE_POS_B		, 0x04, 0x00)	//高精度正向有功B
#define OAD_G_H_ACTIVE_POS_C		MAKE_OAD(OI_G_ACTIVE_POS_C		, 0x04, 0x00)	//高精度正向有功C
#define OAD_G_H_ACTIVE_NEG			MAKE_OAD(OI_G_ACTIVE_NEG		, 0x04, 0x00)	//高精度反向有功
#define OAD_G_H_ACTIVE_NEG_A		MAKE_OAD(OI_G_ACTIVE_NEG_A		, 0x04, 0x00)	//高精度反向有功A
#define OAD_G_H_ACTIVE_NEG_B		MAKE_OAD(OI_G_ACTIVE_NEG_B		, 0x04, 0x00)	//高精度反向有功B
#define OAD_G_H_ACTIVE_NEG_C		MAKE_OAD(OI_G_ACTIVE_NEG_C		, 0x04, 0x00)	//高精度反向有功C
#define OAD_G_H_REACTIVE_COMB1		MAKE_OAD(OI_G_REACTIVE_COMB1	, 0x04, 0x00)	//高精度组合无功1
#define OAD_G_H_REACTIVE_COMB1_A	MAKE_OAD(OI_G_REACTIVE_COMB1_A	, 0x04, 0x00)	//高精度组合无功1A
#define OAD_G_H_REACTIVE_COMB1_B	MAKE_OAD(OI_G_REACTIVE_COMB1_B	, 0x04, 0x00)	//高精度组合无功1B
#define OAD_G_H_REACTIVE_COMB1_C	MAKE_OAD(OI_G_REACTIVE_COMB1_C	, 0x04, 0x00)	//高精度组合无功1C
#define OAD_G_H_REACTIVE_COMB2		MAKE_OAD(OI_G_REACTIVE_COMB2	, 0x04, 0x00)	//高精度组合无功2
#define OAD_G_H_REACTIVE_COMB2_A	MAKE_OAD(OI_G_REACTIVE_COMB2_A	, 0x04, 0x00)	//高精度组合无功2A
#define OAD_G_H_REACTIVE_COMB2_B	MAKE_OAD(OI_G_REACTIVE_COMB2_B	, 0x04, 0x00)	//高精度组合无功2B
#define OAD_G_H_REACTIVE_COMB2_C	MAKE_OAD(OI_G_REACTIVE_COMB2_C	, 0x04, 0x00)	//高精度组合无功2C
#define OAD_G_H_REACTIVE_I			MAKE_OAD(OI_G_REACTIVE_I		, 0x04, 0x00)	//高精度第1象限无功
#define OAD_G_H_REACTIVE_I_A		MAKE_OAD(OI_G_REACTIVE_I_A		, 0x04, 0x00)	//高精度第1象限无功A
#define OAD_G_H_REACTIVE_I_B		MAKE_OAD(OI_G_REACTIVE_I_B		, 0x04, 0x00)	//高精度第1象限无功B
#define OAD_G_H_REACTIVE_I_C		MAKE_OAD(OI_G_REACTIVE_I_C		, 0x04, 0x00)	//高精度第1象限无功C
#define OAD_G_H_REACTIVE_II			MAKE_OAD(OI_G_REACTIVE_II		, 0x04, 0x00)	//高精度第2象限无功
#define OAD_G_H_REACTIVE_II_A		MAKE_OAD(OI_G_REACTIVE_II_A		, 0x04, 0x00)	//高精度第2象限无功A
#define OAD_G_H_REACTIVE_II_B		MAKE_OAD(OI_G_REACTIVE_II_B		, 0x04, 0x00)	//高精度第2象限无功B
#define OAD_G_H_REACTIVE_II_C		MAKE_OAD(OI_G_REACTIVE_II_C		, 0x04, 0x00)	//高精度第2象限无功C
#define OAD_G_H_REACTIVE_III		MAKE_OAD(OI_G_REACTIVE_III		, 0x04, 0x00)	//高精度第3象限无功
#define OAD_G_H_REACTIVE_III_A		MAKE_OAD(OI_G_REACTIVE_III_A	, 0x04, 0x00)	//高精度第3象限无功A
#define OAD_G_H_REACTIVE_III_B		MAKE_OAD(OI_G_REACTIVE_III_B	, 0x04, 0x00)	//高精度第3象限无功B
#define OAD_G_H_REACTIVE_III_C		MAKE_OAD(OI_G_REACTIVE_III_C	, 0x04, 0x00)	//高精度第3象限无功C
#define OAD_G_H_REACTIVE_IV			MAKE_OAD(OI_G_REACTIVE_IV		, 0x04, 0x00)	//高精度第4象限无功
#define OAD_G_H_REACTIVE_IV_A		MAKE_OAD(OI_G_REACTIVE_IV_A		, 0x04, 0x00)	//高精度第4象限无功A
#define OAD_G_H_REACTIVE_IV_B		MAKE_OAD(OI_G_REACTIVE_IV_B		, 0x04, 0x00)	//高精度第4象限无功B
#define OAD_G_H_REACTIVE_IV_C		MAKE_OAD(OI_G_REACTIVE_IV_C		, 0x04, 0x00)	//高精度第4象限无功C
#define OAD_G_H_APPARENT_POS		MAKE_OAD(OI_G_APPARENT_POS		, 0x04, 0x00)	//高精度正向视在电能
#define OAD_G_H_APPARENT_POS_A		MAKE_OAD(OI_G_APPARENT_POS_A	, 0x04, 0x00)	//高精度正向视在电能A
#define OAD_G_H_APPARENT_POS_B		MAKE_OAD(OI_G_APPARENT_POS_B	, 0x04, 0x00)	//高精度正向视在电能B
#define OAD_G_H_APPARENT_POS_C		MAKE_OAD(OI_G_APPARENT_POS_C	, 0x04, 0x00)	//高精度正向视在电能C
#define OAD_G_H_APPARENT_NEG		MAKE_OAD(OI_G_APPARENT_NEG		, 0x04, 0x00)	//高精度反向视在电能
#define OAD_G_H_APPARENT_NEG_A		MAKE_OAD(OI_G_APPARENT_NEG_A	, 0x04, 0x00)	//高精度反向视在电能A
#define OAD_G_H_APPARENT_NEG_B		MAKE_OAD(OI_G_APPARENT_NEG_B	, 0x04, 0x00)	//高精度反向视在电能B
#define OAD_G_H_APPARENT_NEG_C		MAKE_OAD(OI_G_APPARENT_NEG_C	, 0x04, 0x00)	//高精度反向视在电能C
#define OAD_G_H_BASE_ACTIVE_POS		MAKE_OAD(OI_G_BASE_ACTIVE_POS	, 0x04, 0x00)	//高精度正向有功基波总电能
#define OAD_G_H_BASE_ACTIVE_POS_A	MAKE_OAD(OI_G_BASE_ACTIVE_POS_A	, 0x04, 0x00)	//高精度正向有功基波总电能A
#define OAD_G_H_BASE_ACTIVE_POS_B	MAKE_OAD(OI_G_BASE_ACTIVE_POS_B	, 0x04, 0x00)	//高精度正向有功基波总电能B
#define OAD_G_H_BASE_ACTIVE_POS_C	MAKE_OAD(OI_G_BASE_ACTIVE_POS_C	, 0x04, 0x00)	//高精度正向有功基波总电能C
#define OAD_G_H_BASE_ACTIVE_NEG		MAKE_OAD(OI_G_BASE_ACTIVE_NEG	, 0x04, 0x00)	//高精度反向有功基波总电能
#define OAD_G_H_BASE_ACTIVE_NEG_A	MAKE_OAD(OI_G_BASE_ACTIVE_NEG_A	, 0x04, 0x00)	//高精度反向有功基波总电能A
#define OAD_G_H_BASE_ACTIVE_NEG_B	MAKE_OAD(OI_G_BASE_ACTIVE_NEG_B	, 0x04, 0x00)	//高精度反向有功基波总电能B
#define OAD_G_H_BASE_ACTIVE_NEG_C	MAKE_OAD(OI_G_BASE_ACTIVE_NEG_C	, 0x04, 0x00)	//高精度反向有功基波总电能C
#define OAD_G_H_HARM_ACTIVE_POS		MAKE_OAD(OI_G_HARM_ACTIVE_POS	, 0x04, 0x00)	//高精度正向有功谐波总电能
#define OAD_G_H_HARM_ACTIVE_POS_A	MAKE_OAD(OI_G_HARM_ACTIVE_POS_A	, 0x04, 0x00)	//高精度正向有功谐波总电能A
#define OAD_G_H_HARM_ACTIVE_POS_B	MAKE_OAD(OI_G_HARM_ACTIVE_POS_B	, 0x04, 0x00)	//高精度正向有功谐波总电能B
#define OAD_G_H_HARM_ACTIVE_POS_C	MAKE_OAD(OI_G_HARM_ACTIVE_POS_C	, 0x04, 0x00)	//高精度正向有功谐波总电能C
#define OAD_G_H_HARM_ACTIVE_NEG		MAKE_OAD(OI_G_HARM_ACTIVE_NEG	, 0x04, 0x00)	//高精度反向有功谐波总电能
#define OAD_G_H_HARM_ACTIVE_NEG_A	MAKE_OAD(OI_G_HARM_ACTIVE_NEG_A	, 0x04, 0x00)	//高精度反向有功谐波总电能A
#define OAD_G_H_HARM_ACTIVE_NEG_B	MAKE_OAD(OI_G_HARM_ACTIVE_NEG_B	, 0x04, 0x00)	//高精度反向有功谐波总电能B
#define OAD_G_H_HARM_ACTIVE_NEG_C	MAKE_OAD(OI_G_HARM_ACTIVE_NEG_C	, 0x04, 0x00)	//高精度反向有功谐波总电能C


/* 双芯通讯之召测需量类OAD */
#define OAD_G_ACTIVE_POS_DEMAND		MAKE_OAD(OI_G_ACTIVE_POS_DEMAND		,0x02 ,0x00)//正向有功最大需量
#define OAD_G_ACTIVE_POS_DEMAND_A	MAKE_OAD(OI_G_ACTIVE_POS_DEMAND_A	,0x02 ,0x00)//正向有功最大需量A
#define OAD_G_ACTIVE_POS_DEMAND_B	MAKE_OAD(OI_G_ACTIVE_POS_DEMAND_B	,0x02 ,0x00)//正向有功最大需量B
#define OAD_G_ACTIVE_POS_DEMAND_C	MAKE_OAD(OI_G_ACTIVE_POS_DEMAND_C	,0x02 ,0x00)//正向有功最大需量C
#define OAD_G_ACTIVE_NEG_DEMAND		MAKE_OAD(OI_G_ACTIVE_NEG_DEMAND		,0x02 ,0x00)//反向有功最大需量
#define OAD_G_ACTIVE_NEG_DEMAND_A	MAKE_OAD(OI_G_ACTIVE_NEG_DEMAND_A	,0x02 ,0x00)//反向有功最大需量A
#define OAD_G_ACTIVE_NEG_DEMAND_B	MAKE_OAD(OI_G_ACTIVE_NEG_DEMAND_B	,0x02 ,0x00)//反向有功最大需量B
#define OAD_G_ACTIVE_NEG_DEMAND_C	MAKE_OAD(OI_G_ACTIVE_NEG_DEMAND_C	,0x02 ,0x00)//反向有功最大需量C
#define OAD_G_REACTIVE_COMB1_DEMAND   MAKE_OAD(OI_G_REACTIVE_COMB1_DEMAND ,0x02 ,0x00)//组合无功1最大需量
#define OAD_G_REACTIVE_COMB1_DEMAND_A MAKE_OAD(OI_G_REACTIVE_COMB1_DEMAND_A ,0x02 ,0x00)//组合无功1最大需量A
#define OAD_G_REACTIVE_COMB1_DEMAND_B MAKE_OAD(OI_G_REACTIVE_COMB1_DEMAND_B ,0x02 ,0x00)//组合无功1最大需量B
#define OAD_G_REACTIVE_COMB1_DEMAND_C MAKE_OAD(OI_G_REACTIVE_COMB1_DEMAND_C ,0x02 ,0x00)//组合无功1最大需量C
#define OAD_G_REACTIVE_COMB2_DEMAND   MAKE_OAD(OI_G_REACTIVE_COMB2_DEMAND ,0x02 ,0x00)//组合无功2最大需量
#define OAD_G_REACTIVE_COMB2_DEMAND_A MAKE_OAD(OI_G_REACTIVE_COMB2_DEMAND_A ,0x02 ,0x00)//组合无功2最大需量A
#define OAD_G_REACTIVE_COMB2_DEMAND_B MAKE_OAD(OI_G_REACTIVE_COMB2_DEMAND_B ,0x02 ,0x00)//组合无功2最大需量B
#define OAD_G_REACTIVE_COMB2_DEMAND_C MAKE_OAD(OI_G_REACTIVE_COMB2_DEMAND_C ,0x02 ,0x00)//组合无功2最大需量C
#define OAD_G_APPARENT_POS_DEMAND		MAKE_OAD(OI_G_APPARENT_POS_DEMAND		,0x02 ,0x00)//正向视在最大需量
#define OAD_G_APPARENT_POS_DEMAND_A		MAKE_OAD(OI_G_APPARENT_POS_DEMAND_A	,0x02 ,0x00)//正向视在最大需量A
#define OAD_G_APPARENT_POS_DEMAND_B		MAKE_OAD(OI_G_APPARENT_POS_DEMAND_B	,0x02 ,0x00)//正向视在最大需量B
#define OAD_G_APPARENT_POS_DEMAND_C		MAKE_OAD(OI_G_APPARENT_POS_DEMAND_C	,0x02 ,0x00)//正向视在最大需量C
#define OAD_G_APPARENT_NEG_DEMAND		MAKE_OAD(OI_G_APPARENT_NEG_DEMAND		,0x02 ,0x00)//反向视在最大需量
#define OAD_G_APPARENT_NEG_DEMAND_A		MAKE_OAD(OI_G_APPARENT_NEG_DEMAND_A	,0x02 ,0x00)//反向视在最大需量A
#define OAD_G_APPARENT_NEG_DEMAND_B		MAKE_OAD(OI_G_APPARENT_NEG_DEMAND_B	,0x02 ,0x00)//反向视在最大需量B
#define OAD_G_APPARENT_NEG_DEMAND_C		MAKE_OAD(OI_G_APPARENT_NEG_DEMAND_C	,0x02 ,0x00)//反向视在最大需量C


#define OAD_G_REACTIVE_I_DEMAND		MAKE_OAD(OI_G_REACTIVE_I_DEMAND		,0x02 ,0x00)//第1象限最大需量
#define OAD_G_REACTIVE_I_DEMAND_A	MAKE_OAD(OI_G_REACTIVE_I_DEMAND_A	,0x02 ,0x00)//第1象限最大需量A
#define OAD_G_REACTIVE_I_DEMAND_B	MAKE_OAD(OI_G_REACTIVE_I_DEMAND_B	,0x02 ,0x00)//第1象限最大需量B
#define OAD_G_REACTIVE_I_DEMAND_C	MAKE_OAD(OI_G_REACTIVE_I_DEMAND_C	,0x02 ,0x00)//第1象限最大需量C
#define OAD_G_REACTIVE_II_DEMAND	MAKE_OAD(OI_G_REACTIVE_II_DEMAND	,0x02 ,0x00)//第2象限最大需量
#define OAD_G_REACTIVE_II_DEMAND_A	MAKE_OAD(OI_G_REACTIVE_II_DEMAND_A	,0x02 ,0x00)//第2象限最大需量A
#define OAD_G_REACTIVE_II_DEMAND_B	MAKE_OAD(OI_G_REACTIVE_II_DEMAND_B	,0x02 ,0x00)//第2象限最大需量B
#define OAD_G_REACTIVE_II_DEMAND_C	MAKE_OAD(OI_G_REACTIVE_II_DEMAND_C	,0x02 ,0x00)//第2象限最大需量C
#define OAD_G_REACTIVE_III_DEMAND	MAKE_OAD(OI_G_REACTIVE_III_DEMAND	,0x02 ,0x00)//第3象限最大需量
#define OAD_G_REACTIVE_III_DEMAND_A	MAKE_OAD(OI_G_REACTIVE_III_DEMAND_A	,0x02 ,0x00)//第3象限最大需量A
#define OAD_G_REACTIVE_III_DEMAND_B	MAKE_OAD(OI_G_REACTIVE_III_DEMAND_B	,0x02 ,0x00)//第3象限最大需量B
#define OAD_G_REACTIVE_III_DEMAND_C	MAKE_OAD(OI_G_REACTIVE_III_DEMAND_C	,0x02 ,0x00)//第3象限最大需量C
#define OAD_G_REACTIVE_IV_DEMAND	MAKE_OAD(OI_G_REACTIVE_IV_DEMAND	,0x02 ,0x00)//第4象限最大需量
#define OAD_G_REACTIVE_IV_DEMAND_A	MAKE_OAD(OI_G_REACTIVE_IV_DEMAND_A	,0x02 ,0x00)//第4象限最大需量A
#define OAD_G_REACTIVE_IV_DEMAND_B	MAKE_OAD(OI_G_REACTIVE_IV_DEMAND_B	,0x02 ,0x00)//第4象限最大需量B
#define OAD_G_REACTIVE_IV_DEMAND_C	MAKE_OAD(OI_G_REACTIVE_IV_DEMAND_C	,0x02 ,0x00)//第4象限最大需量C


/* 双芯通讯之召测事件类OAD */
#define OAD_G_EVT_LOSE_VOL_LINKOAD			MAKE_OAD(OI_G_EVT_LOSE_VOL			,0x02 ,0x00)	/* 电能表失压事件关联对象属性表 */
#define OAD_G_EVT_WEAK_VOL_LINKOAD			MAKE_OAD(OI_G_EVT_WEAK_VOL			,0x02 ,0x00)	/* 电能表欠压事件关联对象属性表 */
#define OAD_G_EVT_OVER_VOL_LINKOAD			MAKE_OAD(OI_G_EVT_OVER_VOL			,0x02 ,0x00)	/* 电能表过压事件关联对象属性表 */
#define OAD_G_EVT_BREAK_PH_LINKOAD			MAKE_OAD(OI_G_EVT_BREAK_PH			,0x02 ,0x00)	/* 电能表断相事件关联对象属性表 */
#define OAD_G_EVT_LOSE_CUR_LINKOAD			MAKE_OAD(OI_G_EVT_LOSE_CUR			,0x02 ,0x00)	/* 电能表失流事件关联对象属性表 */
#define OAD_G_EVT_OVER_CUR_LINKOAD			MAKE_OAD(OI_G_EVT_OVER_CUR			,0x02 ,0x00)	/* 电能表过流事件关联对象属性表 */
#define OAD_G_EVT_BREAK_CUR_LINKOAD			MAKE_OAD(OI_G_EVT_BREAK_CUR			,0x02 ,0x00)	/* 电能表断流事件关联对象属性表 */
#define OAD_G_EVT_BACK_PP_LINKOAD			MAKE_OAD(OI_G_EVT_BACK_PP			,0x02 ,0x00)	/* 电能表潮流反向事件关联对象属性表 */
#define OAD_G_EVT_OVER_LOAD_LINKOAD			MAKE_OAD(OI_G_EVT_OVER_LOAD			,0x02 ,0x00)	/* 电能表过载事件关联对象属性表 */
#define OAD_G_EVT_OVER_QXL_LINKOAD			MAKE_OAD(OI_G_EVT_OVER_QXL			,0x02 ,0x00)	/* 电能表无功需量超限事件关联对象属性表 */
#define OAD_G_EVT_OVER_PXL_LINKOAD			MAKE_OAD(OI_G_EVT_OVER_PXL			,0x03 ,0x00)	/* 电能表正向有功需量超限事件关联对象属性表 */
#define OAD_G_EVT_OVER_NXL_LINKOAD			MAKE_OAD(OI_G_EVT_OVER_NXL			,0x03 ,0x00)	/* 电能表反向有功需量超限事件关联对象属性表 */
#define OAD_G_EVT_OVER_PF_LINKOAD			MAKE_OAD(OI_G_EVT_OVER_PF			,0x03 ,0x00)	/* 电能表功率因数超下限事件关联对象属性表 */
#define OAD_G_EVT_REVERSAL_VOL_LINKOAD		MAKE_OAD(OI_G_EVT_REVERSAL_VOL		,0x03 ,0x00)	/* 电能表电压逆相序事件关联对象属性表 */
#define OAD_G_EVT_REVERSAL_CUR_LINKOAD		MAKE_OAD(OI_G_EVT_REVERSAL_CUR		,0x03 ,0x00)	/* 电能表电流逆相序事件关联对象属性表 */
#define OAD_G_EVT_U_UNBALANCE_LINKOAD		MAKE_OAD(OI_G_EVT_U_UNBALANCE		,0x03 ,0x00)	/* 电能表电压不平衡事件关联对象属性表 */
#define OAD_G_EVT_I_UNBALANCE_LINKOAD		MAKE_OAD(OI_G_EVT_I_UNBALANCE		,0x03 ,0x00)	/* 电能表电流不平衡事件关联对象属性表 */
#define OAD_G_EVT_I_HIGH_UNBALANCE_LINKOAD	MAKE_OAD(OI_G_EVT_I_HIGH_UNBALANCE	,0x03 ,0x00)	/* 电能表电流严重不平衡事件关联对象属性表 */
#define OAD_G_EVT_METER_CLR_LINKOAD			MAKE_OAD(OI_G_EVT_METER_CLR			,0x03 ,0x00)	/* 电能量清零事件关联对象属性表 */
#define OAD_G_EVT_DEMAND_CLR_LINKOAD		MAKE_OAD(OI_G_EVT_DEMAND_CLR		,0x03 ,0x00)	/* 需量清零事件关联对象属性表 */
#define OAD_G_EVT_EVENT_CLR_LINKOAD			MAKE_OAD(OI_G_EVT_EVENT_CLR			,0x03 ,0x00)	/* 事件清零事件关联对象属性表 */
#define OAD_G_EVT_LOSE_VOL_CFG				MAKE_OAD(OI_G_EVT_LOSE_VOL			,0x05 ,0x00)	/* 电能表失压事件配置 */
#define OAD_G_EVT_WEAK_VOL_CFG				MAKE_OAD(OI_G_EVT_WEAK_VOL			,0x05 ,0x00)	/* 电能表欠压事件配置 */
#define OAD_G_EVT_OVER_VOL_CFG				MAKE_OAD(OI_G_EVT_OVER_VOL			,0x05 ,0x00)	/* 电能表过压事件配置 */
#define OAD_G_EVT_BREAK_PH_CFG				MAKE_OAD(OI_G_EVT_BREAK_PH			,0x05 ,0x00)	/* 电能表断相事件配置 */
#define OAD_G_EVT_LOSE_CUR_CFG				MAKE_OAD(OI_G_EVT_LOSE_CUR			,0x05 ,0x00)	/* 电能表失流事件配置 */
#define OAD_G_EVT_OVER_CUR_CFG				MAKE_OAD(OI_G_EVT_OVER_CUR			,0x05 ,0x00)	/* 电能表过流事件配置 */
#define OAD_G_EVT_BREAK_CUR_CFG				MAKE_OAD(OI_G_EVT_BREAK_CUR			,0x05 ,0x00)	/* 电能表断流事件配置 */
#define OAD_G_EVT_BACK_PP_CFG				MAKE_OAD(OI_G_EVT_BACK_PP			,0x05 ,0x00)	/* 电能表潮流反向事件配置 */
#define OAD_G_EVT_OVER_LOAD_CFG				MAKE_OAD(OI_G_EVT_OVER_LOAD			,0x05 ,0x00)	/* 电能表过载事件配置 */
#define OAD_G_EVT_OVER_QXL_CFG				MAKE_OAD(OI_G_EVT_OVER_QXL			,0x05 ,0x00)	/* 电能表无功需量超限事件配置 */
#define OAD_G_EVT_OVER_PXL_CFG				MAKE_OAD(OI_G_EVT_OVER_PXL			,0x06 ,0x00)	/* 电能表正向有功需量超限事件配置 */
#define OAD_G_EVT_OVER_NXL_CFG				MAKE_OAD(OI_G_EVT_OVER_NXL			,0x06 ,0x00)	/* 电能表反向有功需量超限事件配置 */
#define OAD_G_EVT_OVER_PF_CFG				MAKE_OAD(OI_G_EVT_OVER_PF			,0x06 ,0x00)	/* 电能表功率因数超下限事件配置 */
#define OAD_G_EVT_REVERSAL_VOL_CFG			MAKE_OAD(OI_G_EVT_REVERSAL_VOL		,0x06 ,0x00)	/* 电能表电压逆相序事件配置 */
#define OAD_G_EVT_REVERSAL_CUR_CFG			MAKE_OAD(OI_G_EVT_REVERSAL_CUR		,0x06 ,0x00)	/* 电能表电流逆相序事件配置 */
#define OAD_G_EVT_U_UNBALANCE_CFG			MAKE_OAD(OI_G_EVT_U_UNBALANCE		,0x06 ,0x00)	/* 电能表电压不平衡事件配置 */
#define OAD_G_EVT_I_UNBALANCE_CFG			MAKE_OAD(OI_G_EVT_I_UNBALANCE		,0x06 ,0x00)	/* 电能表电流不平衡事件配置 */
#define OAD_G_EVT_I_HIGH_UNBALANCE_CFG		MAKE_OAD(OI_G_EVT_I_HIGH_UNBALANCE	,0x06 ,0x00)	/* 电能表电流严重不平衡事件配置 */
#define OAD_G_EVT_METER_CLR_CFG				MAKE_OAD(OI_G_EVT_METER_CLR			,0x06 ,0x00)	/* 电能量清零事件配置 */
#define OAD_G_EVT_DEMAND_CLR_CFG			MAKE_OAD(OI_G_EVT_DEMAND_CLR		,0x06 ,0x00)	/* 需量清零事件配置 */
#define OAD_G_EVT_EVENT_CLR_CFG				MAKE_OAD(OI_G_EVT_EVENT_CLR			,0x06 ,0x00)	/* 事件清零事件配置 */
#define OAD_G_EVT_NEW_ITEMS					MAKE_OAD(OI_G_EVT_NEW_ITEMS			,0x02 ,0x00) 	/* 查询新增事件单元数 */
#define OAD_G_EVT_U_DOWN					MAKE_OAD(OI_G_EVT_U_DOWN			,0x02 ,0x00) 	/*电压暂降 */
#define OAD_G_EVT_U_UP						MAKE_OAD(OI_G_EVT_U_UP				,0x02 ,0x00) 	/*电压暂升 */
#define OAD_G_EVT_U_BREAK					MAKE_OAD(OI_G_EVT_U_BREAK			,0x02 ,0x00) 	/*电压中断 */

/* 双芯通讯之召测参变量类OAD */
#define OAD_G_DATETIME				MAKE_OAD(OI_G_DATETIME				,0x02 ,0x00) //日期时间
#define OAD_G_LOGIC_ADDR			MAKE_OAD(OI_G_LOGIC_ADDR			,0x02 ,0x00) //通信逻辑地址
#define OAD_G_METER_NO				MAKE_OAD(OI_G_METER_NO			    ,0x02 ,0x00) //表号
#define OAD_G_TWO_TIMEZONE_SW_TIM	MAKE_OAD(OI_G_TWO_TIMEZONE_SW_TIM   ,0x02 ,0x00) //两套时区表切换时间
#define OAD_G_TWO_DAYTI_SW_TIM		MAKE_OAD(OI_G_TWO_DAYTI_SW_TIM	    ,0x02 ,0x00) //两套日时段切换时间
#define OAD_G_TIMEZONE_NUM			MAKE_OAD(OI_G_TIMEZONE_NUM		    ,0x02 ,0x00) //时区时段数
#define OAD_G_HARM_CALC_MAX			MAKE_OAD(OI_G_HARM_CALC_MAX		    ,0x02 ,0x00) //谐波分析次数
#define OAD_G_COMMON_HOLIDAY_LIST	MAKE_OAD(OI_G_COMMON_HOLIDAY_LIST   ,0x02 ,0x00) //公共假日表
#define OAD_G_WEEKHOLIDAY_SPWORD	MAKE_OAD(OI_G_WEEKHOLIDAY_SPWORD	,0x02 ,0x00) //周休日特征字
#define OAD_G_WEEKHOLIDAY_DAYTI		MAKE_OAD(OI_G_WEEKHOLIDAY_DAYTI	    ,0x02 ,0x00) //周休日釆用的日时段表号
#define OAD_G_TIMEZONE_LIST_NOW		MAKE_OAD(OI_G_TIMEZONE_LIST_NOW	    ,0x02 ,0x00) //当前套时区表
#define OAD_G_TIMEZONE_LIST_RES		MAKE_OAD(OI_G_TIMEZONE_LIST_RES	    ,0x02 ,0x00) //备用套时区表
#define OAD_G_DAYTI_LIST_NOW		MAKE_OAD(OI_G_DAYTI_LIST_NOW		,0x02 ,0x00) //当前套日时段表
#define OAD_G_DAYTI_LIST_RES		MAKE_OAD(OI_G_DAYTI_LIST_RES		,0x02 ,0x00) //备用套日时段表
#define OAD_G_VOL_STAT_PARA			MAKE_OAD(OI_G_VOL_STAT_PARA		    ,0x02 ,0x00) //电压合格率参数
#define OAD_G_DEMAND_PERIOD			MAKE_OAD(OI_G_DEMAND_PERIOD		    ,0x02 ,0x00) //最大需量周期
#define OAD_G_DEMAND_SLIP_MINUTEs	MAKE_OAD(OI_G_DEMAND_SLIP_MINUTEs   ,0x02 ,0x00) //滑差时间
#define OAD_G_P_CTRL_WORD			MAKE_OAD(OI_G_P_CTRL_WORD		    ,0x02 ,0x00) //有功组合方式特征字
#define OAD_G_Q_CTRL_WORD_1			MAKE_OAD(OI_G_Q_CTRL_WORD_1		    ,0x02 ,0x00) //无功组合方式1特征字
#define OAD_G_Q_CTRL_WORD_2			MAKE_OAD(OI_G_Q_CTRL_WORD_2		    ,0x02 ,0x00) //无功组合方式2特征字
#define OAD_G_TOPO					MAKE_OAD(OI_G_TOPO					,0x04 ,0x00) //特征电流发送参数


/* 双芯通讯之召测用户自定义OAD */
#define OAD_USR_THD_U				MAKE_OAD(OI_USR_THD_U		,0x02 ,0x00)		//自定义OAD-电压畸变率
#define OAD_USR_THD_I				MAKE_OAD(OI_USR_THD_I		,0x02 ,0x00)		//自定义OAD-电流畸变率
#define OAD_USR_YX_DATA				MAKE_OAD(OI_USR_YX_DATA		,0x02 ,0x00)		//自定义OAD-遥信数据
#define OAD_USR_YX_DATA_ABSTIM		MAKE_OAD(OI_USR_YX_DATA		,0x02 ,0x01)		//自定义OAD-遥信数据-遥信系统当前时间
#define OAD_USR_YX_DATA_PULSECNT	MAKE_OAD(OI_USR_YX_DATA		,0x02 ,0x02)		//自定义OAD-遥信数据-脉冲个数
#define OAD_USR_YX_DATA_EVTBUF		MAKE_OAD(OI_USR_YX_DATA		,0x02 ,0x03)		//自定义OAD-遥信数据-遥信变位事件缓冲池
#define OAD_USR_YX_DATA_EVT_POS		MAKE_OAD(OI_USR_YX_DATA		,0x02 ,0x04)    	//自定义OAD-遥信数据-遥信变位事件当前指针
#define OAD_USR_YX_DATA_INIT_VAL	MAKE_OAD(OI_USR_YX_DATA		,0x02 ,0x05)    	//自定义OAD-遥信数据-遥信初始值
#define OAD_USR_YX_PARA				MAKE_OAD(OI_USR_YX_PARA		,0x02 ,0x00)    	//自定义OAD-遥信参数
#define OAD_USR_ADJ_CMD				MAKE_OAD(OI_USR_ADJ_CMD		,0x02 ,0x00)    	//自定义OAD-校表
#define OAD_USR_CLR_ENG				MAKE_OAD(OI_USR_CLR_ENG		,0x02 ,0x00)    	//自定义OAD-清电能
#define OAD_USR_UPDATE				MAKE_OAD(OI_USR_UPDATE		,0x02 ,0x00)    	//自定义OAD-升级
#define OAD_USR_RESET				MAKE_OAD(OI_USR_RESET		,0x02 ,0x00)    	//自定义OAD-复位
#define OAD_USR_HFloat_I			MAKE_OAD(OI_USR_HFloat_I	,0x02 ,0x00)    	//自定义OAD-高精度电流
#define OAD_USR_HFloat_HZ			MAKE_OAD(OI_USR_HFloat_HZ	,0x02 ,0x00)    	//自定义OAD-高精度频率
#define OAD_USR_UBASEWAVE			MAKE_OAD(OI_USR_UBASEWAVE	,0x02 ,0x00)    	//自定义OAD-基波电压
#define OAD_USR_IBASEWAVE			MAKE_OAD(OI_USR_IBASEWAVE	,0x02 ,0x00)    	//自定义OAD-基波电流
#define OAD_USR_PBASEWAVE			MAKE_OAD(OI_USR_PBASEWAVE	,0x02 ,0x00)    	//自定义OAD-基波有功功率
#define OAD_USR_QBASEWAVE			MAKE_OAD(OI_USR_QBASEWAVE	,0x02 ,0x00)    	//自定义OAD-基波无功功率
#define OAD_USR_LINE_VOL			MAKE_OAD(OI_USR_LINE_VOL	,0x02 ,0x00)    	//自定义OAD-线电压
#define OAD_USR_U_SEQ				MAKE_OAD(OI_USR_U_SEQ		,0x02 ,0x00)    	//自定义OAD-电压序量
#define OAD_USR_I_SEQ				MAKE_OAD(OI_USR_I_SEQ		,0x02 ,0x00)    	//自定义OAD-电流序量
#define OAD_USR_U_SOS				MAKE_OAD(OI_USR_U_SOS		,0x02 ,0x00)    	//自定义OAD-电压SOS不平衡
#define OAD_USR_I_SOS				MAKE_OAD(OI_USR_I_SOS		,0x02 ,0x00)    	//自定义OAD-电流SOS不平衡
#define OAD_USR_LOAD_SOS			MAKE_OAD(OI_USR_LOAD_SOS	,0x02 ,0x00)    	//自定义OAD-负载SOS不平衡
#define OAD_USR_U_DIFF				MAKE_OAD(OI_USR_U_DIFF		,0x02 ,0x00)    	//自定义OAD-电压偏差
#define OAD_USR_Hz_DIFF				MAKE_OAD(OI_USR_Hz_DIFF		,0x02 ,0x00)    	//自定义OAD-频率偏差
#define OAD_USR_U_ANG_BY_UA			MAKE_OAD(OI_USR_U_ANG_BY_UA	,0x02 ,0x00)    	//自定义OAD-以UA为参考的电压绝对相角值
#define OAD_USR_I_ANG_BY_UA			MAKE_OAD(OI_USR_I_ANG_BY_UA	,0x02 ,0x00)    	//自定义OAD-以UA为参考的电流绝对相角值
#define OAD_USR_UNBALANCE_ZERO		MAKE_OAD(OI_USR_U_UNBALANCE_ZERO ,0x02 ,0x00) 	//自定义OAD-零序电压不平衡
#define OAD_USR_U_AUX				MAKE_OAD(OI_USR_U_AUX		,0x02 ,0x00)		//自定义OAD-辅助电源电压
#define OAD_USR_FAULT_OWT			MAKE_OAD(OI_USR_FAULT_OWT	,0x02 ,0x00)		//自定义OAD-故障发生后录波持续时间
#define OAD_USR_FAULT_RWT			MAKE_OAD(OI_USR_FAULT_RWT	,0x02 ,0x00)		//自定义OAD-故障恢复后录波持续时间
#define OAD_USR_FAULT_OVT			MAKE_OAD(OI_USR_FAULT_OVT	,0x02 ,0x00)		//自定义OAD-终端电压暂态异常持续期间有效值记录时刻
#define OAD_USR_FAULT_RVT			MAKE_OAD(OI_USR_FAULT_RVT	,0x02 ,0x00)		//自定义OAD-终端电压暂态异常恢复后有效值记录时刻
#define OAD_USR_FAULT_DT			MAKE_OAD(OI_USR_FAULT_DT	,0x02 ,0x00)		//自定义OAD-电压跌落故障录波持续时间阈值
#define OAD_USR_U_LAG				MAKE_OAD(OI_USR_U_LAG		,0x05 ,0x00)		//自定义OAD-迟滞电压
#define OAD_USR_HARM_ANGA			MAKE_OAD(OI_USR_HARM_ANG 	,0x02, 0x00)		//自定义OAD-谐波A相电压电流相角
#define OAD_USR_HARM_ANGB			MAKE_OAD(OI_USR_HARM_ANG 	,0x03, 0x00)		//自定义OAD-谐波B相电压电流相角
#define OAD_USR_HARM_ANGC			MAKE_OAD(OI_USR_HARM_ANG 	,0x04, 0x00)		//自定义OAD-谐波C相电压电流相角
	
enum{
	G698_INDEX_HEAD		=	0,
	G698_INDEX_LEN_L,
	G698_INDEX_LEN_H,
	G698_INDEX_FUNCODE,
	G698_INDEX_ADDRINFO,
	G698_INDEX_ADDR_START,
};

enum{
	FLAG_CLR	=	0,
	FLAG_SET	=	1,
};

enum{
	JC_FLAG_SET_TIME	=	0,		/* 对钟 */
	JC_FLAG_GET_TIME,				/* 读取时钟 */
	JC_FLAG_SET_PARA_BASE,			/* 设置参数 */
	JC_FLAG_GET_PARA_BASE,			/* 读取参数 */
	JC_FLAG_GET_MMXU,				/* 读取瞬时值 */
	JC_FLAG_GET_HARMU,				/* 读取谐波电压 */
	JC_FLAG_GET_HARMI1,				/* 读取谐波电流-1 */
	JC_FLAG_GET_HARMI2,				/* 读取谐波电流-2 */
	JC_FLAG_GET_HARMP,				/* 读取谐波有功功率 */
	JC_FLAG_GET_HARM_ANG,			/* 读取谐波电压电流相角 */
	JC_FLAG_GET_ENG_NORMAL1,		/* 读取常规电量-1 */
	JC_FLAG_GET_ENG_NORMAL2,		/* 读取常规电量-2 */
	JC_FLAG_GET_ENG_NORMAL3,		/* 读取常规电量-3 */
	JC_FLAG_GET_ENG_COMB,			/* 读取组合电量 */
	JC_FLAG_GET_ENG_EXTEND1,		/* 读取扩展电量-1 */
	JC_FLAG_GET_ENG_EXTEND2,		/* 读取扩展电量-2 */
	JC_FLAG_GET_ENG_EXTEND3,		/* 读取扩展电量-3 */
	JC_FLAG_GET_FLICKER,			/* 读取电压闪变*/
	JC_FLAG_GET_QUALITY,			/* 读取电能质量相关数据*/
	JC_FLAG_GET_WAVE,				/* 读取故障录波数据*/
	JC_FLAG_GET_SAMPLE_RATES,		/* 读取计量芯片采样系数*/
	JC_FLAG_CLR_ENERGY,				/* 清除电能量 */
	JC_FLAG_ADJST,					/* 交采整定 */
	JC_FLAG_GET_METER_MODE,         /* 获取额定电压*/
	JC_FLAG_SET_PARA_MEASURE,       /* 设置计量参数*/
	JC_FLAG_SET_PARA_MEASURE2026,   /* 设置计量参数2026只能设置当前套*/
	JC_FLAG_GET_HARMWAVE,			/* 读取谐波数据 */
	JC_FLAG_SET_PARA_TOPO,			/* 设置特征电流发送参数*/
	JC_FLAG_CLR_TOPO_INFO,			/* 清空特征电流识别结果*/
	JC_FLAG_GET_TOPO_INFO,			/* 获取特征电流识别结果*/
	JC_FLAG_SET_PLUSE,				/* 设置南网脉冲模式*/
	JC_FLAG_MAX,
};

typedef struct{
	FW_H pMakeApduDown;				/* 下行报文制作 */
	uint16 comwaitms;				/* 通讯等待时间 */
	FW_HW pProApduUp;				/* 上行报文解析 */
}tJCTRCtrl;

/* 电能表运行状态字1~7 */
typedef enum
{
	METER_RUN_STATUS1_DEMAND_ARITH			=	1,
	METER_RUN_STATUS1_P_SIGN				=	4,
	METER_RUN_STATUS1_Q_SIGN				=	5,
	METER_RUN_STATUS1_FIRMWARE_ERR			=	12,
	METER_RUN_STATUS1_ROM_ERR				=	13,
}eMETER_RUN_STATUS1;

typedef enum
{
	METER_RUN_STATUS2_PA_SIGN				=	0,
	METER_RUN_STATUS2_PB_SIGN				=	1,
	METER_RUN_STATUS2_PC_SIGN				=	2,
	METER_RUN_STATUS2_QA_SIGN				=	4,
	METER_RUN_STATUS2_QB_SIGN				=	5,
	METER_RUN_STATUS2_QC_SIGN				=	6,
}eMETER_RUN_STATUS2;

typedef enum
{
	METER_RUN_STATUS3_POWER_MODE			=	0,
}eMETER_RUN_STATUS3;

typedef enum
{
	METER_RUN_STATUS4_PHA_LOSE_VOL			=	0,
	METER_RUN_STATUS4_PHA_UNDER_VOL			=	1,
	METER_RUN_STATUS4_PHA_OVER_VOL			=	2,
	METER_RUN_STATUS4_PHA_LOSE_CUR			=	3,
	METER_RUN_STATUS4_PHA_OVER_CUR			=	4,
	METER_RUN_STATUS4_PHA_OVER_LOAD			=	5,
	METER_RUN_STATUS4_PHA_POWER_NEG			=	6,
	METER_RUN_STATUS4_PHA_OFF_PHASE			=	7,
	METER_RUN_STATUS4_PHA_OFF_CUR			=	8,
}eMETER_RUN_STATUS4;

typedef enum
{
	METER_RUN_STATUS5_PHB_LOSE_VOL			=	0,
	METER_RUN_STATUS5_PHB_UNDER_VOL			=	1,
	METER_RUN_STATUS5_PHB_OVER_VOL			=	2,
	METER_RUN_STATUS5_PHB_LOSE_CUR			=	3,
	METER_RUN_STATUS5_PHB_OVER_CUR			=	4,
	METER_RUN_STATUS5_PHB_OVER_LOAD			=	5,
	METER_RUN_STATUS5_PHB_POWER_NEG			=	6,
	METER_RUN_STATUS5_PHB_OFF_PHASE			=	7,
	METER_RUN_STATUS5_PHB_OFF_CUR			=	8,
}eMETER_RUN_STATUS5;

typedef enum
{
	METER_RUN_STATUS6_PHC_LOSE_VOL			=	0,
	METER_RUN_STATUS6_PHC_UNDER_VOL			=	1,
	METER_RUN_STATUS6_PHC_OVER_VOL			=	2,
	METER_RUN_STATUS6_PHC_LOSE_CUR			=	3,
	METER_RUN_STATUS6_PHC_OVER_CUR			=	4,
	METER_RUN_STATUS6_PHC_OVER_LOAD			=	5,
	METER_RUN_STATUS6_PHC_POWER_NEG			=	6,
	METER_RUN_STATUS6_PHC_OFF_PHASE			=	7,
	METER_RUN_STATUS6_PHC_OFF_CUR			=	8,
}eMETER_RUN_STATUS6;

typedef enum
{
	METER_RUN_STATUS7_VOL_REVERSE			=	0,
	METER_RUN_STATUS7_CUR_REVERSE			=	1,
	METER_RUN_STATUS7_VOL_UNBALANCE			=	2,
	METER_RUN_STATUS7_CUR_UNBALANCE			=	3,
	METER_RUN_STATUS7_POWER_OFF				=	5,
	METER_RUN_STATUS7_DEMAND_OVER			=	6,
	METER_RUN_STATUS7_PFALL_OVER_DOWN		=	7,
	METER_RUN_STATUS7_CUR_UNBALANCE_HIGH	=	8,
}eMETER_RUN_STATUS7;


typedef struct{
	//基本变量
	uint16	U[PH_NUM];					//电压xxxxx.xx A B C
	int32		I[PH_NUM+1];				//电流xxxx.xxxx A B C N
	int32		P[PH_NUM+1];				//有功功率xx.xxxxxx T A B C
	int32		Q[PH_NUM+1];				//无功功率xx.xxxxxx
	int32		S[PH_NUM+1];				//视在功率xx.xxxxxx
	int16   Cos[PH_NUM+1];				//功率因数xxxxx.xxx
	uint16	Ang_U[PH_NUM];				//电压相位
	uint16	Ang_UI[PH_NUM];				//电压电流之间的夹角(数值=电流相位-电压相位)
	uint16	Freq;						//电网频率
	uint16	U_unbalance;	//电压不平衡
	uint16	I_unbalance;	//电流不平衡
	uint16	LoadRatio;			//负载率
	uint32 	Ahour[PH_NUM+1];	//安时值
	/* 基波 谐波相关 */
	uint16	U_base[PH_NUM];			//基波电压
	int32		I_base[PH_NUM];			//基波电流
	/* 计量芯温度 */
	int16	temperture;
	/* 电表运行状态字 */
	uint16 MeterWord[7];
	/* 基波相位 */
	uint16 Base_U_Ang[3];
	uint16 Base_I_Ang[3];
}TRemoteValue;

enum{
	VOL_STAT_TYPE_DAY		=	0,
	VOL_STAT_TYPE_MON,
	VOL_STAT_TYPE_MAX,
};

typedef struct{
	uint32 run_mins;						/* 统计时间 */
	uint32 flow_up_mins;					/* 越上限时间 */
	uint32 flow_down_mins;				/* 越下限时间 */
	uint16 percent_ok;					/* 合格率 */
	uint16 percent_bad;					/* 越限率 */
}tVolStat;

//SPI透传
typedef struct _TSpiPassThrough {
	uint8	pDownBuffer[1024];	//向SPI发送的APDU数据
	uint16	wDownLen;			//数据长度
	BOOL	bDownFlag;			//是否有向SPI转发的数据
	BOOL	bUpFlag;			//是否需要等待SPI回复的数据
	uint8	byTranStep;			//1、开始、2接收结束、0无效	
	uint8	bInFactory;		
	uint8	old2026Rx[8*1024];	//2026透传扩充处理
}TSpiPassThrough;

BOOL api_PassThrough(uint8* pBuf, uint16 len);

/* 外部c文件可设置标志位,用来重新同步参数/时间/获取指定读某一类数据 */
void Set_JC_flag(uint8 enum_type, uint8 isSet);

/*
	清电能量接口
*/
BOOL api_ClrEnergy(void);
/*
	创建一个ECU 交采APP线程
*/
void initCJ_Meter(void);

BOOL api_AjustSample();
/*
	获取当前无功工作象限(返回值为枚举)
*/
uint8 Get_Quadrant(uint8 ph);
#endif



