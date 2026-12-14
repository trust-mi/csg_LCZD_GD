 ///////////////////////////////////////////////////////////////
//	文 件 名 : mp.h
//	文件功能 : 测量点相关结构信息
///////////////////////////////////////////////////////////////
#ifndef __MP_H__
#define __MP_H__
#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif
#define MAX_DD_NUM		70							//最多电度个数
#define MAX_HPDD_NUM    46							//最多精确电能数据个数 HP：high precision高精度
#ifndef MAX_DIFF_NUM
#define MAX_DIFF_NUM	253
#define MAX_OVERLOAD_NUM 10
#endif
#define MAX_XL_NUM		20							//最多需量个数	
#define MAX_MIN_DD		16
#define MAX_TIME_NUM	10							//最多考核表抄表时间个数(8个正反有无功、一个其他电能、一个组合有功)
	
#define MAX_PREPAID_NUM (24+8+7)					//预付费+事件记录
//告警状态字位定义
#define ALMNO_METTIME	0							//0	电表时间错误
#define ALMNO_SY		1							//(1~3)	失压
#define ALMNO_DX		4							//(4~6)断相
#define ALMNO_ERRPHASE	8							//(8~9)		电压逆相序、电流逆相序	
#define ALMNO_METSTOP	10							//10		电表停走
#define ALMNO_IUNBAL	11							//11		电流不平衡
						
#define ALMNO_RPCLACK	12							//12--无功欠补偿
#define ALMNO_RPCOVER	13							//13--无功过补偿
	
#define ALMNO_GV		14							//(14~16)	过压
#define ALMNO_GL		17							//(17~19)	过流	
#define ALMNO_ERRPOLAR	20							//(20~22)	电流反极性
#define ALMNO_POVER		23							//23		负荷过载
#define ALMNO_IOERR		24							//24		零序电流偏大
#define ALMNO_ILOSE		26							//26		失流	
#define ALMNO_VUNBAL	29							//29		电压不平衡
#define ALMNO_METFLAY	30							//30		电能表飞走
#define ALMNO_METERR	31							//31		电能表超差
						
//告警状态扩展字位定义（不需要累计时间）
#define ALMNOEX_METREDUCE	0						//0~1	电表示度下降
#define ALMNOEX_METFLAY	2							//电表飞走反向
#define ALMNOEX_METDIFF	3							//3~4		差动 有功1 无功2
#define ALMNOEX2_XB		0							//0总 1~18 2~19	次谐波
#define ALMNOEX_METLOWV 5							//电能表电池欠压 

#define MAX_METDATA_NUM	37
#define MAX_OTHER_NUM	85

//测量点类型
#define	MP_METER				(1)
#define	MP_ANALOG				(2)
#define	MP_PULSE				(3)
#define	MP_CALCUL				(4)
#define	MP_SAMPLE				(5)
#define MP_FPOINTER				(6)				//故障指示器

typedef struct
{
	uint32 dwValue;					//需量值
	TTime Time;						//需量发生时间（年、月、日、时、分、秒、毫秒）
	uint8  byAttr;					//属性字
}TXL;
	
typedef struct _TXL2{//需量
	uint32 dwTime;
	uint32 dwValue;
}TXL2;

typedef struct{
    uint32 dwValue;					//极值
	TTime tTime;						//极值发生时间（年、月、日、时、分、秒、毫秒）
	uint8  byAttr;					//属性字
}TMM;

typedef struct _TMM2{//极值
    uint32 dwVal; 
	uint32 dwTime;	
}TMM2;

/** @brief 精确电能定义	5字节数据 XXXXXX.XXXX *///HPData:High Precision Data高精度数据
typedef struct _HPENERGY {
	uint32 dataval;
	uint8  decimalval;
}HPENERGY_T;

typedef struct _HPDATA_T{						
	union{
		uint8	hBuf[5];			
		HPENERGY_T energy; //精确电能
	}uhp;
}HPDATA_T;

/** @brief 普通电能定义	4字节数据 XXXXXX.XX */
typedef struct _NORM_ENERGY_T{
	uint8   validflag;
	uint32  dd[OOP_FULL_RATES];
}NM_ENERGY_T;

/** @brief 精确电能定义	5字节数据 XXXXXX.XXXX */
typedef struct _HP_ENERGY_T{
	uint8   validflag;
    uint64  dd[OOP_FULL_RATES];
//	uint32  dd_val[OOP_FULL_RATES];
//	uint8   lodecimal[OOP_FULL_RATES];
}HP_ENERGY_T;

/** @brief 需量数据定义	 */
typedef struct _DATA_XL_T{
	uint8   validflag;
	TXL2    xl_val[OOP_FULL_RATES];
}DATA_XL_T;

/** @brief 电压数据定义	 */
typedef struct _DATA_VOL_T{
	uint8   validflag;
	int32   vol_val[3];
}DATA_VOL_T;

/** @brief 电流数据定义	 */
typedef struct _DATA_CURR_T{
	uint8   validflag;
	int32   curr_val[3];
}DATA_CURR_T;

/** @brief 功率数据定义	 */
typedef struct _DATA_PWR_T{
	uint8   validflag;
	int32   pwr_val[4];
}DATA_PWR_T;

/** @brief 功率因数数据定义	 */
typedef struct _DATA_FACTOR_T{
	uint8   validflag;
	int32   factor_val[4];
}DATA_FACTOR_T;

/** @brief 相角数据定义	 */
typedef struct _DATA_PHANGLE_T{
	uint8   validflag;
	int32   ph_angle_val[3];
}DATA_PHANGLE_T;

/** @brief 频率数据定义	 */
typedef struct _DATA_FREQ_T{
	uint8   validflag;
	uint16   freq_val[1];
}DATA_FREQ_T;

/** @brief 曲线电能数据定义（4个）	 */
typedef struct _DATA_CURV_N4_T{
	uint8   validflag;
	uint32  data[4];
}DATA_CURV_N4_T;

/** @brief 曲线精确电能数据定义（2个）	 */
typedef struct _DATA_HP_CURV_N2_T{
	uint8   validflag;
	uint64  data[2];
}DATA_HP_CURV_N2_T;

/** @brief 曲线精确电能数据定义（4个）	 */
typedef struct _DATA_HP_CURV_N4_T{
	uint8   validflag;
	uint64  data[4];
}DATA_HP_CURV_N4_T;

/** @brief 电压合格率数据定义	 */
typedef struct _DATA_VOL_STA_T{
    uint8   validflag;
	uint32	runtime;
	uint32  passrate;
	uint32  overrate;
	uint32	uptime;
	uint32	dwtime;
	uint16	maxvol;
	uint32	maxtime;
	uint16	minvol;
	uint32	mintime;
    uint16  avgvol;
	uint8   strunum; //结构体元素个数，用于区分E1000010/E1000060
}DATA_VOL_STA_T;

/** @brief 谐波含有量统计数据定义	 */
typedef struct _DATA_XB21_T{
	uint32	validflag;
	uint16  xbdata[21];
}DATA_XB21_T;

/** @brief 谐波功率统计数据定义	 */
typedef struct _DATA_XBP_T{
	uint32	validflag;
	int32   xbpdata[21];
}DATA_XBP_T;

/** @brief 电流、功率极值统计数据定义	 */
typedef struct _DATA_CUR_MM_T{
	uint8   validflag;
	uint32	maxcurrent;
	uint32  maxtime;
	uint32  mincurrent;
	uint32  mintime;
}DATA_CUR_MM_T;

/** @brief 不平衡度越限统计数据定义	 */
typedef struct _DATA_UNBAL_STA_T{
	uint8   validflag;
	uint16	unbal_vale;
	uint32  starttime;
	uint32  totaltime;
}DATA_UNBAL_STA_T;

/** @brief 日电流不平衡度越限统计数据定义	 */
typedef struct _DATA_DAY_UNBAL_CUR_T{
	uint8   validflag;
	uint16	max_unbal_vale;
	uint32  max_starttime;
	uint16	min_unbal_vale;
	uint32  min_starttime;
	uint16  avg_unbal_vale;
    uint16  rate_95_vale;
}DATA_DUB_CUR_T;

/** @brief 日电压不平衡度越限统计数据定义	 */
typedef struct _DATA_DAY_UNBAL_VOL_T{
	uint8   validflag;
	uint16	runtime;
	uint16  passrate;
	uint16  overrate;
	uint16  uptime;
	uint16  max_unbal_vale;
    uint32  max_starttime;
	uint16  min_unbal_vale;
    uint32  min_starttime;
	uint16  avg_unbal_vale;
	uint16  rate_95_vale;
}DATA_DUB_VOL_T;

/** @brief 功率因数区段	 */
typedef struct {
	uint8   validflag;
	uint16	runtime;
	uint16  pfZone[10];
}DATA_PF_T;

/** @brief 相角	 */
typedef struct _DATA_PHANG_T{
	uint8   validflag;
	uint16  ph_vale[6];
}DATA_PHANG_T;

typedef struct _DATA_TMP32_T{
	uint8	num;
	uint32	data[32];
}DATA_TMP32_T;

typedef struct _DATA_COMMON_T{
	uint8	valid;
	uint8   len;
	uint8	data[1200];
}DATA_COMMON_T;

typedef struct _DATA_METSTATUS_T{
	uint16  validflag;
	uint16  status[9];
}DATA_METSTATUS_T;

/** @brief 日电流极值统计扩展数据定义	 */
typedef struct _DATA_CUR_MM_EX_T{
	uint8   validflag;
	uint32	maxcurrent;
	uint32  maxtime;
	uint32  mincurrent;
	uint32  mintime;
	uint32  avgcurrent;
}DATA_CUR_MM_EXT_T;

/** @brief 日频率合格率统计数据定义	 */
typedef struct _DATA_FREQ_STAT_T{
	uint8   validflag;
	uint16	runtime;
	uint16  passrate;
	uint16  overrate;
	uint16  uptime;
	uint16  dwtime;
	uint16  max_value;
    uint32  max_starttime;
	uint16  min_value;
    uint32  min_starttime;
}DATA_FREQ_STAT_T;

/** @brief 电压总畸变合格率统计数据定义	 */
typedef struct _DATA_ABERSTAT_T{
	uint8   validflag;
	uint16	runtime;
	uint16  passrate;
	uint16  overrate;
	uint16  uptime;
	uint16  max_value;
	uint32  max_starttime;
	uint16  min_value;
    uint32  min_starttime;
}DATA_ABERSTAT_T;

/** @brief 电压闪变合格率统计数据定义	 */
typedef struct _DATA_FLICK_VOL_T{
	uint8   validflag;
	uint16	runtime;
	uint16  passrate;
	uint16  overrate;
	uint16  uptime;
	uint32  max_value;
    uint32  max_starttime;
	uint32  min_value;
    uint32  min_starttime;
	uint32  avg_value;
	uint32  rate_value;
}DATA_FLICK_VOL_T;

/** @brief 日相电压波动统计数据定义	 */
typedef struct _DATA_FLUC_VOL_T{
	uint8   validflag;
	uint32	max_value;
	uint32  max_starttime;
	uint32	min_value;
	uint32  min_starttime;
	uint32  avg_value;
    uint32  rate_value;
}DATA_FLUC_VOL_T;

/** @brief 相电压暂降/暂升/短时中断事件统计数据定义	 */
typedef struct _DATA_QUALITY_T{
	uint8   validflag;					//数据有效标志
	uint16	minDuration;				//持续时间最小值
	uint16	maxDuration;				//持续时间最大值
	uint16	maxValue;					//电压最大值
	uint32	Freq;						//频次
}DATA_QUALITY_T;

//断相
typedef struct _DATA_DX_T{
	uint8   validflag;					//数据有效标志
	uint32	count[4];					//次数
	uint32	accTime[4];					//累计时间
	uint32	sTime[4];					//发生时间
	uint32	eTime[4];					//结束时间
}DATA_DX_T;

//失压失流
typedef struct _DATA_SYL_T{
	uint8   validflag;					//数据有效标志
	uint32	count[4];					//次数
	uint32	accTime[4];					//累计时间
	uint32	accEnergy[4];				//正反有功、组合12无功电能
}DATA_SYL_T;

//云南光伏
#ifdef	PV_CTRL
/** @brief 逆变器电压数据块定义	 */
typedef struct _DATA_VOL_PV_T{
	uint16   validflag;
	int32    vol_val[12][3];
}DATA_VOL_PV_T;

/** @brief 逆变器电流数据块定义	 */
typedef struct _DATA_CURR_PV_T{
	uint16   validflag;
	int32    curr_val[12][3];
}DATA_CURR_PV_T;

/** @brief 逆变器功率数据块定义	 */
typedef struct _DATA_PWR_PV_T{
	uint16   validflag;
	int32    pwr_val[12][4];
}DATA_PWR_PV_T;

/** @brief 逆变器功率因数数据定义	 */
typedef struct _DATA_FACTOR_PV_T{
	uint16   validflag;
	short    factor_val[12][4];
}DATA_FACTOR_PV_T;

#endif

/** @brief 分钟级采集统计数据	 */
typedef struct _DATA_MIN_STAT_T{
	uint8   validflag;
	uint32  timestamp;
    uint16  cycle_duration;
    uint16  avg_point_time;
    uint16  total_points;
    uint16  valid_points;
}DATA_MIN_STAT_T;

/** @brief 日冻结电碳增量数据定义	 */
typedef struct _DATA_EC_DAY_DD {
	uint16  validflag;
	uint8	byLen;
	uint32	dwTime;
	uint64	EC_Quantity;
	uint32	EC_Factor;
	uint64	EC_DD;
}DATA_EC_DAY_DD;

/** @brief 负荷辨识数据定义	 */
typedef struct _load_data {
	uint8 byType;
	uint32 dwLoadData;
	uint16 wLoadTime;
}load_data;
typedef struct _DATA_LOADIDF {
	uint16  validflag;
	uint8	byLen;
	uint32	dwTime;
	load_data data[6];
}DATA_LOADIDF;

typedef union
{
	uint8             buff[128];
	DATA_COMMON_T     commont;
	NM_ENERGY_T       ent;
	HP_ENERGY_T       hnt;
	DATA_XL_T         dxt;
	DATA_VOL_T        dvt;
	DATA_CURR_T       dct;
	DATA_PWR_T        dpt;
	DATA_FACTOR_T     dft;
	DATA_FREQ_T		  dht;
	DATA_CURV_N4_T    den4t;
	DATA_HP_CURV_N4_T dhn4t;
	DATA_VOL_STA_T	  dvolsta;
	DATA_XB21_T       dxbt;
	DATA_XBP_T		  dxbp;
	DATA_CUR_MM_T     dcmmt;
	DATA_UNBAL_STA_T  dunsta;
	DATA_DUB_CUR_T    ddubcur;
	DATA_DUB_VOL_T    ddubvol;
	DATA_TMP32_T	  d32;
	DATA_PF_T		  dpf;
	DATA_PHANG_T      dpht;
	DATA_METSTATUS_T  dmetstat;
	DATA_CUR_MM_EXT_T dcmmet;
	DATA_FREQ_STAT_T  dfst;
	DATA_ABERSTAT_T   dat;
	DATA_FLICK_VOL_T  dfvt;
	DATA_FLUC_VOL_T   dfluc;
	DATA_QUALITY_T	  dquality;
	DATA_DX_T		  ddx;
	DATA_SYL_T		  dsyl;
#ifdef	PV_CTRL
	DATA_VOL_PV_T     dvt_gf;
	DATA_CURR_PV_T	  dct_gf;
	DATA_PWR_PV_T	  dpt_gf;
	DATA_FACTOR_PV_T  dft_gf;
#endif
	DATA_MIN_STAT_T   dmst;
	DATA_EC_DAY_DD    dECdd;
	DATA_LOADIDF      dLoadIDF;
}DATA_SET_UNION;

typedef struct _TPrepaid{
	uint32	dwPrepaid[MAX_PREPAID_NUM];				//0 状态、(上1次)跳闸 合闸发生时刻 上1次总购电数、(当前)剩余金额、上1次累计购电金额、(当前)透支金额
	//8 开盖次数 9最近一次开盖时间 10 时段编程次数 11最近一次时段编程时间 12 电池工作时间 13编程总次数
	//14最近一次编程发生时刻 15电表清零总次数 16最近一次清零发生时刻 17需量清零总次数 18最近一次清零发生时刻 
	//19事件清零总次数 20最近一次清零发生时刻 21 校时总次数 22 最近一次校时前时刻 23最近一次校时后时间
	//24最近一次开盖结束时间 25开端钮盒次数 26最近一次开端钮盒时间 27最近一次开端钮盒结束时间
	//28电表掉电次数 29最近一次掉电时间 30最近一次掉电结束时间 32~39 电能质量
	
	uint32	dwPrepaidFreshTime[8];					//0跳闸数据刷新时间、1剩余金额数据刷新时间、2最近一次开盖时间刷新时间 
	//3组合有功抄表时间(作废不用) 4最近一次时段编程时间刷新 5浪费不用 7 北京F27终端抄表时间
	uint32	dwPrepaidValidFlag[2];	    					
}TPrepaid;

typedef struct _TMPCIXL2{
	//0正有、5反有、10正无、15反无、20, 25, 30, 35 一~四象限  
	//40 A相正有、41 B相正有、42 C相正有 43 A相反有、44 B相反有、45 C相反有
	//46 A相正无、47 B相正无、48 C相正无 49 A相反无、50 B相反无、51 C相反无
	//52 铜损、53 铁损 55_59 组合有功，60~64-正向视在电能 65~69-反向向视在电能
	HPDATA_T CI[MAX_DD_NUM];							
	uint32 ci_freshtimes[MAX_TIME_NUM];				//最后一次刷新的时间(相对于20001/1/的秒数) 
	uint32 ci_validflags[(MAX_DD_NUM+31)/32];		//电量有效标识
	uint32 ci_dbaseflags[(MAX_DD_NUM+31)/32];       //数据库同步标识
	TXL2  XL[MAX_XL_NUM];							//正有、反有、正无、反无	
	uint32 xl_freshtime[MAX_XL_NUM/5];				//最后一次需量刷新的时间(相对于20001/1/的秒数) MAX_XL_NUM/5
	uint32 xl_validflag;							//需量有效标识
	uint32 xl_dbaseflag;                            //数据库同步标识

	TPrepaid pre_data;                              //预付费数据
}TMPCIXL2;

typedef struct _TMPYC2{//公变计量点遥测数据

	uint32 last_freshtime;							//最后一次刷新的时间(相对于20001/1/的秒数)
	uint32 ai_validflag;							//遥测数据有效标识
	uint32 ai_dbaseflag;                            //需要更新到数据库标识
	int32  YC[34];									//0~2A~C电压、3~5A~C电流、6~9总及A~C有、10~13无功率、14~17总及A~C功率因素、18零序电流、19~21A~C电压相位角、22~24A~C电流相位角、25~28视在功率、29-电网频率,30-零线电流
	uint32 xb_validflag[8];							//谐波数据有效标识	
	uint16  XB[6*21];							    //A~C总谐波电压含有率、A~C总谐波电流含有率、/*A~C2次谐波电压、A~C2次谐波电流*/、A~C2次谐波电压含有率、A~C2次谐波电流含有率~19次
	//南网扩充
	//0~1,A相失压次数、时间,...,6~7A相失流次数、时间,...,12~13A相潮流反向次数、时间...16~17C相潮流反向次数、时间,18~19A相过流次数，时间
	//24~26ABC相欠压,27~29ABC相过压,30~32ABC相断相,33电压逆向序次数34电压不平衡次数35全失压次数 36全失压时间
	uint32 AIEx[37];								
	uint8  aiex_validflags[5];	
}TMPYC2;

typedef struct _TMPAIDaySta{//公变计量点日冻结数据
	TMM2  MM[36];									//0-2最大电压、3-5最小电压、6-9最大电流、10-13最大功率、14-17最大需量、18~21最小有功功率
													//22~25最大无功功率、26~29最小无功功率、30~31最大最小功率因素、32~34电流谷值
	TMM2  MM_BP[6];									//0~1电流/电压不平衡度最大 2-3最大最小负载率  4~5电流、电压不平衡度95%概率值
	//0~3-断相次数、4~7断相累计时间(分)、8~11--最近一次断相起始时间(相对于2000年秒数),12~15--最近一次断相结束时间(相对于2000年秒数)
	//16-18失压累计时间、19-22失压累计电量	
	//23-25失流累计时间、26-29失压累计电量	
	//30+(0-3功率为零时间、4-5电压电流不平衡越限累计时间、6-7视在功率越上限上上限累计时间)
	//30+(8-10功率因素区段运行时间、11-25((电压越上上限*3、下下限*3、上限*3、下限*3、累计运行时间*3)))
	//30+(26-31(3*(电流越上上限、上限累计时间))、32零序电流越上限累计时间)
	//30+(33~38 A~C电压超上限次数,A~C越下限次数)
	//30+(39~41 平均电压,42~44计算平均电压的次数
	//30+(45-48失压总ABC次数49总累计时间50-53失流总ABC次数54失流总时间)
	uint32  Other[85];
	uint32  dwFlagOther[3];
	//支持国标规约谐波数据
}TMPAIDaySta;

typedef struct _TMPAIMonSta{//公变计量点月冻结数据
	TMM2  MM[36];									//0-2最大电压、3-5最小电压、6-9最大电流、10-13最大功率、14-17最大需量、18~21最小有功功率
													//22~25最大无功功率、26~29最小无功功率、30~31最大最小功率因素、32~34电流谷值
	TMM2  MM_BP[6];									//0~1电流/电压不平衡度最大 2-3最大最小负载率 4~5电流、电压不平衡度95%概率值 6~7电流/电压不平衡度最小
													//8~10 零序、正序、负序最大值、	11~13 零序、正序、负序最小值
	//0~3-断相次数、4~7断相累计时间(分)、8~11--最近一次断相起始时间(相对于2000年秒数),12~15--最近一次断相结束时间(相对于2000年秒数)
	//16-18失压累计时间、19-22失压累计电量	
	//23-25失流累计时间、26-29失压累计电量	
	//30+(0-3功率为零时间、4-5电压电流不平衡越限累计时间、6-7视在功率越上限上上限累计时间)
	//30+(8-10功率因素区段运行时间、11-25((电压越上上限*3、下下限*3、上限*3、下限*3、累计运行时间*3)))
	//30+(26-31(3*(电流越上上限、上限累计时间))、32零序电流越上限累计时间)
	//30+(33~38 A~C电压超上限次数,A~C越下限次数)
	//30+(39~41 平均电压,42~44计算平均电压的次数
	//30+(45-48失压总ABC次数49总累计时间50-53失流总ABC次数54失流总时间)
	uint32 Other[85];
	uint32  dwFlagOther[3];
}TMPAIMonSta;

typedef struct{//公变计量点越限标识
//越限标志BIT0--总有功为0，BIT1~BIT3-A~C相有功功率为0
//BIT4~BIT6 电压越上限,BIT7~BIT9 电压越下限 BIT10~BIT12 ABC停电 BIT30-当前通信状态BIT31-上次通信状态
	uint32	dwYXFlag;							
//标志位
	//BIT0--时钟超差,BIT1~BIT3--A~C失压 BIT4~BIT7--断相
	//BIT8~9电压逆相序、电流逆相序
	//BIT10--电表停走、BIT11--电流不平衡
	//BIT12--无功欠补偿、BIT13--无功过补偿
	//BIT14~BIT16过电压
	//BIT17~BIT19过电流
	//BIT20~BIT22反极性
	//BIT23~负荷过载、BIT24零序电流偏大、BIT25差动告警
	//BIT26~BIT28失流
	//BIT29--电压不平衡
	uint32	dwAlmFlag;
	//BIT0 功率超额定 BIT1 超用户容量
	uint32   dwAlmFlagEx;
	//BIT1~BIT3--A~C失压中间标志 BIT4~BIT7--断相中间标识
	//BIT8~9电压逆相序、电流逆相序中间标志
	//BIT10--电表停走中间标识、BIT11--电流不平衡中间标识
	//BIT12--无功欠补偿、BIT13--无功过补偿中间标识
	//BIT14~BIT16过电压
	//BIT17~BIT19过电流
	//BIT20~BIT22反极性
	//BIT23~负荷过载、BIT24零序电流偏大、BIT25差动告警
	//BIT26~BIT28失流
	//BIT29--电压不平衡
	//BIT30--电表飞走
	//BIT31--电表超差
	uint32   dwAlmFlag2;	
	uint32	AlmPara[32];
#define		PW_INDEX			0				//功率超定值
#define		OVERUSER_INDEX		1				//超用户容量
#define		XBOVERVTAG(x)		(1<<(2+x))
#define		XBOVERITAG(x)		(1<<(5+x))
#define		XBVOVELOD_INDEX(x)  (2+x)			//电压畸变
#define		XBIOVELOD_INDEX(x)  (5+x)			//电流畸变
	uint32   AlmParaEx[16];	
	uint32	dwAlmFlagEx2[6];  //0~2 abc电压，3~5 abc电流
}TMPStatus;

typedef struct _TMPData1{//公变计量点数据
	//须定时存到EEPROM中(无电池时)
	TMPAIDaySta	AIDaySta;
	TMPAIMonSta	AIMonSta;
	TMPStatus	MPStatus;
	//实时数据(重新上电时需检查是否存贮)
	TMPCIXL2 RCIXL;									//实时电量
	TMPCIXL2 DCIXL[2];								//日电量
	TMPCIXL2 MonCIXL;    							//结算日电量
	//电表其他数据
	//0最近一次编程时间、1最近一次编程次数、2最近一次需量清零时间、3最近一次需量清零次数
	//4电表状态字、5电网状态字、6电表时间(相对于2000年的秒数)
	//7电池工作时间、8周休日状态字、9剩余电量、10~16新645规约电表状态字
	//17-电表清零时间(相对于2000年的秒数)，18-电表清零次数 19-电表事件清零时间(相对于2000年的秒数)，20-电表事件清零次数
	//21-电表最近校时时间(相对于2000年的秒数)，22-电表校时次数，23-电表校时前时间,24-时段表编程总次数，25-最近一次时段表编程时间
	//26~28 ABC过压总次数 29终端下发抄读电表时钟任务的终端时间 30-电表返回时间 31电能表冻结标志 32-费率参数
	//34-费率参数变更时间 35-广播校时次数 36-广播校时时间
	uint32	MetData[MAX_METDATA_NUM];
	uint8	ValidMetData[(MAX_METDATA_NUM+7)/8];

	//电表时间信息
	int32	diffTime;	//电表时间差
	uint8	timeFlag;	//时间有效性,BIT0-有效，BIT1-校时
	
	uint8	bakBuf[40];

	uint8	abyCSGFlag[3];							//失压、失流、潮流反向
	uint32  Other[MAX_OTHER_NUM];					//--暂时未使用，实现需增加标识
	uint32  dwFlagOther[(MAX_OTHER_NUM+31)/32];
	uint8   byXLclean;//自动清零为1,结算日清零为0；
}TMPData1;

typedef struct _TMetPara{
	//从表中获得的参数0自动抄表日、1~2当前电表常数、3~10时段参数（第1-第8时段）、11~12起始电度,13自动抄表日2 14自动抄表日3 15~16电能表互感器变更 17~22时段参数（第9-第14时段）
	uint32	MPPara[17+6];	
	uint32	dwValidFlag;
}TMetPara;

//事件次数及发生、恢复时间
typedef struct {
	uint32	count;		//事件次数
	uint32	starTm;		//发生时间
	uint32	endTm;		//结束时间
	uint8	valid;		//以上数据有效性
}TMetEvent1;

//编程记录
// typedef struct{
// 	
// }TMetEventPro;

typedef struct _TMPData2{
	//在NvRAM中保存但丢失后不需恢复
	TMPYC2	AI;										//测量点实时遥测数据
	uint32  dwLastOKTime;	
	uint32  dwParaFlag;								//参数表识
	uint32	dwOldMetErrDD;							//表记异常前电度
	uint32	dwOldMetErrTime;						//表记异常前时间

	//停走判断
	uint8	byInitStop;
	uint32	dwFreshDDCount;							//电度刷新计数
	uint32  dwStopCalDD;							//停走累计电量	
	uint32	dwStopLastRunCount;
	uint32	dwStopLastRunCount2;					//国网判断
	uint32	dwStopCalTime;
	
	//国标电能量超差判断
	uint8	byMetErrStep;				
	uint32	dwOldDDFreshTime;						//电度刷新时间
	uint32	dwYCFreshTime;							//功率刷新时间
	uint32	dwYCSaveTime;							//功率存贮时间
	uint32	dwMetErrWPtr;							//电能量超差写指针
	uint32	dwLastCalDD;							//上次计算剩余电度(w.ms)
	uint32  DD_Min2[MAX_MIN_DD];					//有功分钟累计电度0-正向
	uint32	DDCal_Min2[MAX_MIN_DD];					//根据功率计算有功分钟累计电度0-正向

	TMetEvent1	event1[4];	//0-尾盖，1-开表盖，2-磁场干扰 3-计量芯片故障

}TMPData2;

typedef struct{//所有计量点共有越限标识
//越限标志BIT30-当前通信状态BIT31-上次通信状态
	uint32	dwYXFlag;
	//BIT0--时钟超差,BIT1~BIT3--A~C失压 BIT4~BIT7--断相
	//BIT8~9电压逆相序、电流逆相序
	//BIT10--电表停走、BIT11--电流不平衡
	//BIT12--无功欠补偿、BIT13--无功过补偿
	//BIT14~BIT16过电压
	//BIT17~BIT19过电流
	//BIT20~BIT22反极性
	//BIT23~负荷过载、BIT24零序电流偏大、BIT25差动告警
	//BIT26~BIT28失流
	//BIT29--电压不平衡
	
	uint32	dwAlmFlag;	
	uint8	byAlmFlagEx;		
	uint32	AlmPara[32];
}TMPStatusEx;

typedef struct _SYSLDXJL{
	uint32 dwSyStartTime[3];
	uint32 dwSyEndTime[3];
	uint32 dwSLStartTime[3];
	uint32 dwSLEndTime[3];
	uint32 dwDxStartTime[3];
	uint32 dwDxEndTime[3];
	uint32 dwEventCIAdd[3][3][4];//时间发生时，电量值：（失压、失流、断相）（A、B、C）（正有、反有、正无、反无）	
}TSySlDxTimeRecord;

typedef struct{
	//在NvRAM中保存但丢失后不需恢复
	uint8  OldTxNum;								
	uint8  TxNum;									//上次发送计数
	uint32 dwLastOKTime;
	TSySlDxTimeRecord timeRcord;
}TMPDataEx2;

//南网电表飞走
typedef struct _TCSGDDErr{
	uint32	dwIncDD;								//通过功率计算	
	uint32	OldDD[2];
	uint32	dwLastTime[2];
	uint32	adwIncDD[2];							//通过正、反向电度相减
	uint32	dwLastDD[2];							//最后一次累加量
	uint8	byFlag;									
}TCSGDDErr;		

typedef struct _DB_ENERGY_CI_T{
	HPDATA_T CI[MAX_HPDD_NUM];					//0-46;0-4正有、5-9反有、10-14无功1、15-19无功2、20-24一象限无功、
	                                            //25-29二象限无功、30-34三象限无功、35-39四象限无功、40-44组合有功、45月度累计组合有功
	uint8  validflag[(MAX_HPDD_NUM+7)/8];			//精确电能有效标识,6字节
	uint32 freshtime[(MAX_HPDD_NUM+4)/5];			//精确电能刷新时间,一组数据记录一个时间，10个，顺序同上
}DB_ENERGY_CI_T;

typedef struct 
{
	uint8 byAddress[6];
	uint32 CI;
	BOOL bValid;
	uint8 byAreaSta;  //台区识别结果
//	uint8 byCLLNo[6]; //采集器地址
	uint8 byMainAddr[6]; //台区主节点地址
	uint8 byRule;	 //规约号
	uint8 byBaud;	 //波特率
	uint8 byPhase;	 //相位信息	
	uint8 byDelFlag; //
}TNewMeter;

typedef struct _TMPOverLoad
{
	uint8  bySta;
	uint16 mpNo;
	uint32 dwActiveTime;
	uint32 dwRecoverTime;
}TMPOverLoad;

typedef struct _TMPSData { //测量点所有数据集合
	uint32  dwImagicB;
	uint32  dwPubMPLastSTM;							//最后一次曲线存盘的时间(相对于20001/1/的秒数)
	uint32  dwPubMPLastDSTM;
	
	uint32	dwLastTimeErrUp;
	uint8	abyTimeErr[(CSG_MAX_MP_NUM+7)/8];
	uint8	abyBatErr[(CSG_MAX_MP_NUM+7)/8];			//时钟电池异常
	
	uint8	abyFlyErr[(CSG_MAX_MP_NUM+7)/8];	        //电能表飞走
	uint8	abCIDrop[(CSG_MAX_MP_NUM+7)/8];	        	//示度下降
	uint8	abySegBG[(CSG_MAX_MP_NUM+7)/8];				//时段参数变更
	uint8	abyDDAlm[(CSG_MAX_MP_NUM+7)/8];				//剩余电费不足
	uint8	abyStop[(CSG_MAX_MP_NUM+7)/8];				//电能表停走标识
	uint8	flagInfo[CSG_MAX_MP_NUM];					//标志bit0-日冻结时标时钟异常
	uint32	adwCalDD[CSG_MAX_MP_NUM];					//累加电度
	uint32	adwLastTime[CSG_MAX_MP_NUM];				//上次运算时间
	uint8   stopDDFlag[CSG_MAX_MP_NUM];					//电表停走事件，电能过程数据BIT0-正有，BIT1-反有
	uint8	abyPhaseErr[CSG_MAX_MP_NUM];			    //电表逆相序
	uint8   abyPhaseLoss[CSG_MAX_MP_NUM];			    //电表断相 bit0 A bit1 B bit3 C
	uint8   abyRevPoarity[CSG_MAX_MP_NUM];		        //电表反极性 bit0 A bit1 B bit3 C
	uint8   SY;											//JC失压 BIT0-A失压 BIT1-B失压 BIT2-C失压
	uint8   SL;											//JC失流 BIT0-A失流 BIT1-B失流 BIT2-C失流
														
	TMetPara MetPara[CSG_MAX_MP_NUM];					//电表参数
	TMPStatusEx	mpStatusEx[CSG_MAX_MP_NUM];
    TMPDataEx2	mpDataEx2[CSG_MAX_MP_NUM];
	TMPData1 mpData1[CSG_MAX_MP_NUM];
	TMPData2 mpData2[CSG_MAX_MP_NUM];		
	TCSGDDErr CSGDDErr[CSG_MAX_MP_NUM];
	
	//测量点控制
	uint8	CsgCtrlMins[CSG_MAX_MP_NUM];				//测量点控制有效时间
	uint8	CsgCtrlType[CSG_MAX_MP_NUM];				//控制类型(BIT3~BIT0- 控制类型/(BIT7 为该控制有效，BIT6已下发控制命令  BIT5-已采集到状态字))
	uint32	CtrlPass[CSG_MAX_MP_NUM];
	uint32	OpCode[CSG_MAX_MP_NUM];
	uint8	CallMeterSucc[3][100];						//抄表成功
	uint8	CallMeterErr[3][100];						//前面为判断的天数,后为测量点标识
	uint32	dwLastDays;	
		
	uint32	dwDiffCI[MAX_DIFF_NUM][2];					//计量差异电度0-交采 1-测量点
	uint32	dwDiffInc[MAX_DIFF_NUM][2];					//计量差异电量0-交采 1-测量点
	uint8	byDiffTag[(MAX_DIFF_NUM+7)/8];				//计量差异标识
	uint8	byDiffSta[MAX_DIFF_NUM];					//计量差异状态
	uint32	dwLastFreshTime;

	uint8	mpChangeFlag[(CSG_MAX_MP_NUM+7)/8];
	uint32	dwImagicE;	

	uint16   newMeterNum;
    TNewMeter newMeters[CSG_MAX_MP_NUM];

    uint8    commfail_count[CSG_MAX_MP_NUM];           //测量点通讯失败累计次数
	
	TMPOverLoad mpOverloadData[MAX_OVERLOAD_NUM];      //负荷过载
	uint8   BrdaTdFlag[20];
}TMPSData;

typedef struct tsgERD3_info
{
	uint32 dwTStart;
	uint32 dwDDInc[4];								//电度增量
}TCSGERD3Info;
//模块资产
typedef struct _TSNodeInfo							//SecondaryNode从节点
{
	char		szAssetCode[32];					//通信模块资产编码
	char		szFac[2];							//厂商代码
	uint8		byVer[2];							//软件版本号（模块_Moudle）
	uint8		bybootVer;							//Bootloader版本号
	char		szChip[2];							//芯片厂商代码
	uint8		bySVerTime_M[3];					//软件发布日期（模块）
	uint8		byMainAddr_M[6];					//出厂通信地址（模块）
	uint8		byHVer_M[2];						//硬件版本号（模块）
	uint8		byHVerTime_M[3];					//硬件发布日期（模块）
	uint8		bySVer_C[2];						//软件版本号（芯片_Chip）
	uint8		bySVerTime_C[3];					//软件发布日期（芯片）
	uint8		byHVer_C[2];						//硬件版本号（芯片）
	uint8		byHVerTime_C[3];					//硬件发布日期（芯片）
	uint8		byYVer[2];							//应用程序版本号（深化应用手册版本）
}PACK TSNodeInfo;				

typedef struct _TNodeAsset
{
	uint32      vaildflag[CSG_MAX_MP_NUM+1];
	TSNodeInfo	tNodeArry[CSG_MAX_MP_NUM+1];			//CCO(1)+STA(MAX_MP_NUM)
	uint8       changflag[(CSG_MAX_MP_NUM+7)/8];
	uint32      datacrc;
}TNodeAsset;

//台区识别
typedef struct
{
	uint8		CommAddr[6];						//通信地址
	uint8		byResult;							//台区识别结果
}PACK TAreaResult_L;

typedef struct _TAreaResultInfo_L
{
	uint16		wAreaNum;							//台区识别结果从节点总数量				
	TAreaResult_L	AreaResult[CSG_MAX_MP_NUM];
}PACK TAreaResultInfo_L;							//本台区识别结果

typedef struct
{
	uint8		MainAddr[6];						//应属台区主节点地址
	uint8		byR[2];								//两字节保留
}PACK TAreaAddr_F;

typedef struct
{
	uint8		CommAddr[6];						//通信地址
	TAreaAddr_F AreaAddr;							//台区归属
}PACK TAreaResult_N;

typedef struct _TAreaResultInfo_N
{
	uint16		wAreaNum;							//台区识别结果从节点总数量				
	TAreaResult_N AreaResult[CSG_MAX_MP_NUM];
}PACK TAreaResultInfo_N;							//非本台区识别结果

typedef struct _IdaResultInfo_T{
	uint8 ida_state_valid;             //有效性
	uint8 ida_state;                   //台区识别状态
	uint16 remain_time;                //剩余时间
    TAreaResultInfo_L ida_result_l;    //本台区识别结果
	TAreaResultInfo_N ida_result_n;    //非本台区识别结果
	
}IdaResult_T;

//相位识别
typedef struct _TNodePhaseInfo
{
    uint8		nodeAddr[6];						//节点地址
	uint8		nodePhase[2];						//节点相位
}TNodePhaseInfo;

typedef struct _TPhaseInfoCtrl
{
	uint16		nodeNum;
	TNodePhaseInfo phaseArray[CSG_MAX_MP_NUM];
	uint8       changflag[(CSG_MAX_MP_NUM+7)/8];
}TPhaseInfoCtrl;


typedef  struct _csgappInfo{
	char    name[8];
	char    version[8];
	uint8	factory[2];
	uint8	cpu_usage[3];
	uint8	status;
	uint8	mem[4];
}PACK TCSGAppInfo;

//车间生产使用
typedef struct _kzappList{
	char	name[20];
	char	ver[10];
	char	data[10];
	uint8	status;
}TKZAppList;

typedef struct
{
	int16			Vol_Diff[3];										//A/B/C 相电压偏差
	uint16			Freq_Diff;											//频率偏差
	uint16			U_Unbalance;										//电压不平衡度
	uint16			U_Seq[3];											//正/负/零序电压
	uint16			I_Unbalance;										//电流不平衡度
	uint16			I_Seq[3];											//正/负/零序电流	
	uint32			Flicker_Short;										//短时闪变
	uint32			Flicker_Long;										//长时闪变
	uint16			Vol_Aber[3];										//A/B/C 相电压总畸变率
	uint16			Cur_Aber[3];										//A/B/C 相电流总畸变率
}TDiffStat;
//////////////////////////////////////////////////////////////////////////
/********************************系统信息********************************/
//todo 整理系统数据



//////////////////////////////////////////////////////////////////////////
extern TMPSData *gMPSData;

void mpDataInit(void);
void mpInitData(uint16 wMPNo,uint8 byType);
void mpDataNvRam2File(void);

void mpFreshDataDaemon(void);

void mpCSGWriteCtrlEvent(uint16 wMPNo,uint8 byType);
void mpCSGWriteERD3(uint8 byEventNo,uint16 wMPNo,uint32 *pData);
void mpCSGWriteERD9CaliTime(uint16 wMPNo,uint32 dwTime);
void mpCSGWriteERD2(uint8 byEventNo,uint16 wMPNo,uint32 dwData);
void mpCSGWriteERD1(void * pInfo);
void mpCSGWriteERD7(uint8 byEventNo,uint32 dwTime,uint8 *pw,uint8 msa);
void mpCSGWriteERD10(uint8 byEventNo,uint16 wMPNo,uint32 *pData);
void mpCSGWriteERD13(uint8 byEventNo,uint16 wMPNo,uint32 dwData);
void mpCSGWriteERD14(uint8 byEventNo,uint8 type);
void mpCSGWriteERD15(uint8 byEventNo,uint8 slot,HPARA hBefore,HPARA hAfter);
#ifdef FUNC_NEW_BD
void mpCSGWriteERD16(uint8 byEventNo,uint16 wMPNo);
void mpCSGWriteERD17(uint8 byEventNo,uint16 wMPNo,uint32 dwStime,uint32 dwEtime);
#endif
void mpCSGWriteERD18(uint8 byEventNo,uint16 wMPNo,uint8 mode,uint32 di,uint8 result,uint16 *pwData);
void mpCSGWriteERD4(uint8 byEventNo,uint16 wMPNo,uint32 dwstoptime, uint32 dwuptime);

void mpCSGWriteAlmARD1(uint16 wMPNo,uint8 byAlmNo,uint8 byStatus);
void mpCSGWriteAlmARD2(uint16 wMPNo,uint8 byAlmNo,uint32 dwTime,uint8 byStatus);
void mpCSGWriteAlmARD2EX(uint16 wMPNo,uint8 byAlmNo,uint32 *pdwData,uint8 byStatus);

void mpCSGWriteAlmARD3(uint16 wMPNo,uint8 byAlmNo,uint32 dwDDNo,uint32 dwNewDD);
void mpCSGWriteAlmARD3Ex(uint16 wMPNo,uint8 byAlmNo,uint8 byStatus);
void mpCSGWriteAlmARD5(uint16 wMPNo,uint8 byAlmNo,uint16 *pwData);
void mpCSGWriteAlmARD6(uint16 wMPNo,uint8 byAlmNo,uint32 *pdwData);
void mpCSGWriteAlmARD7(uint16 wMPNo,uint8 byAlmNo);
void mpCSGWriteAlmARD9(uint8 status,uint8 almNo,uint32 almTime,uint32 valid,uint32 oldStatus,uint32 nowStatus);
void mpCSGWriteAlmARD10(uint16 wMPNo,uint8 byAlmNo,uint32 dwData);
void mpCSGWriteAlmARD11(uint16 wMPNo,uint8 byAlmNo,uint8 byStatus,uint8 byFlag,uint32 dwNum,uint32 *pData);
void mpCSGWriteAlmARD12(uint16 wMPNo,uint8 byAlmNo);
void mpCSGWriteAlmARD18(uint16 wMPNo,uint8 byAlmNo,uint32 count);
void mpCSGWriteAlmARD21(uint16 wMPNo,uint8 byAlmNo,const uint8 MPFlag[],uint8 bySize,uint8 byStatus);
void mpCSGWriteAlmARD23(uint16 wMPNo,uint8 byAlmNo,uint8 *buf,uint8 bySize);
void mpCSGWriteAlmARD27(uint16 wMPNo,uint8 byAlmNo,const char *szIMEI,uint8 imeiLen,const char *szICCID,uint8 iccidLen,uint8 byStatus);
void mpCSGWriteAlmARD28(uint16 wMPNo,uint8 byAlmNo,const char *szMD5,uint8 byStatus);
void mpCSGWriteAlmARD29(uint16 wMPNo,uint8 byAlmNo,uint8 ErrNo,uint8 byStatus);
void mpCSGWriteAlmARD30(uint16 wMPNo,uint8 byAlmNo,uint8 byStatus,uint8 *pInfo);
#ifdef FUNC_CURDROP
void mpCSGWriteAlmARD33(uint16 wMPNo,uint8 byAlmNo,uint8 flag, int32 lastdata[6],int32 data[6]);
#else
void mpCSGWriteAlmARD33(uint16 wMPNo,uint8 byAlmNo,uint8 byStatus,uint16 wVal,uint8 install);
#endif
void mpCSGWriteAlmARD36(uint16 wMPNo,uint8 byAlmNo,uint8 *byMAC);
void mpCSGWriteAlmARD37(uint8 byAlmNo);
void mpCSGWriteAlmARD38(uint16 mpno,uint8 byAlmNo,int32 *value);
void mpCSGWriteAlmARD39(uint8 byAlmNo,BOOL bOn,uint16 tem,uint16 cpuRate,uint16 mem,uint16 flash,uint32 memUse,uint32 flashUse);
void mpCSGWriteAlmARD40(uint8 byAlmNo,BOOL bOn,char *name,char *version,char *fatCode,uint8 status,uint16 cpuRate,uint32 mem);
#ifdef FUNC_NEW_BD
#if (1) //固定使用老保电结构
void mpCSGWriteAlmARD73(BOOL bOn,uint16 wMPNo,uint8 byAlmNo,uint8 byNum,uint16 wMpNo,uint32 dwBef,uint32 dwAft);
#else
void mpCSGWriteAlmARD73(BOOL bOn,uint16 wMPNo,uint8 byAlmNo,uint16 wYxData,uint32 dwBef,uint32 dwAft);
#endif
#endif
void mpCSGWriteAlmARD97(uint8 byAlmNo,uint16 wmpno,uint8 *addr,uint8 type);
void mpCSGWriteAlmARD9A(uint8 byAlmNo,uint8 *addr,uint16 phase,uint8 result,uint8 *father,uint32 longitude,uint32 latitude,uint32 high);
void mpCSGTimeErrDaemon(uint16 wMPNo,uint32 dwTime);
void mpCSGBatErrDaemon(uint16 wMPNo,uint32 dwData);
void mpCSGPayAlmDaemon(uint16 wMPNo,uint32 dwCI);
void mpClearData(uint16 mpno);
BOOL getAppInfo(uint8 *pData,uint8 type);

BOOL mpChange_check(uint16 mpNo);
void mpChange_set(uint16 mpNo);

TNodeAsset *pGetNodeInfoCtrl(void);
TPhaseInfoCtrl *pGetPhaseInfoCtrl(void);
IdaResult_T *pGetIdaResult(void);
uint16 GetAreaResultNum_L(void);
uint16 GetAreaResultNum_N(void);
uint16 GetNodePhaseAllNum(void);
BOOL GetSearchResult(uint8 byType,void *pData);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif
#endif
