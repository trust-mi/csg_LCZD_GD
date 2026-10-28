#ifndef _CSG2019AFN04_H_
#define _CSG2019AFN04_H_
#if (MOS_MSVC)
#pragma pack(1)
#endif

typedef struct  _ipPort{
	uint16	wPort;							//端口在前
	uint32	dwIP;					
	uint16	wPadding;
} PACK TCSG_IPPort ;

typedef struct _DIE0000100{
	union{
		uint8	infos[8];				//主站号码
		TCSG_IPPort IpPort;				//主站IP/端口
	}mAddr;
	uint8		comtype;					//通信类型
}PACK TCSG_E0000100;
//通信类型定义
#define		COT_GPRS_CMDA				02
#define		COT_PSTN					03
#define		COT_ETHERNET				04
#define		COT_S485_RS232				06
#define		COT_CSD						07
#define		COT_RADIO					08
typedef  TCSG_E0000100 TCSG_E0000101;
typedef  TCSG_E0000100 TCSG_E0000102;
typedef  TCSG_IPPort   TCSG_E0000103;

typedef	struct _DIE0000104{
	uint8	szapn[16];
}PACK TCSG_E0000104;

typedef	struct _DIE0000105{
	uint8	usrname[32];
}PACK TCSG_E0000105;

typedef	struct _DIE0000106{
	uint8	usrpwd[32];
}PACK TCSG_E0000106;

typedef uint8	TCSG_E0000107;
typedef uint8	TCSG_E0000108;
typedef uint8	TCSG_E0000109;
typedef uint8	TCSG_E000010A;
typedef uint8   TCSG_E000010B;

typedef struct _DIE000010F{
	TCSG_E0000100 masteraddr;
	TCSG_E0000101 masteraddr_1bak;
	TCSG_E0000102 masteraddr_2bak;
	TCSG_E0000103 serveraddr;
	TCSG_E0000104 apn;
	TCSG_E0000105 apnname;
	TCSG_E0000106 apnpwd;
	TCSG_E0000107 heart_cycle;
	TCSG_E0000108 redial_interv;
	TCSG_E0000109 redial_num;
	TCSG_E000010A isudp;
	TCSG_E000010B compresstype;
}PACK TCSG_E000010F; 

typedef uint8   TCSG_E000010C;
typedef uint8   TCSG_E0000110;

typedef struct _DIE0000111{
	TCSG_E0000100 CommPara;
	TCSG_E0000100 CommPara1;
	TCSG_E0000100 CommPara2;
	TCSG_E0000100 CommPara3;
	uint8 szAPN[32];
	uint8 szUser[32];
	uint8 szPass[32];

	uint8 szAPN1[32];
	uint8 szUser1[32];
	uint8 szPass1[32];

	uint8 szAPN2[32];
	uint8 szUser2[32];
	uint8 szPass2[32];

	uint8 szAPN3[32];
	uint8 szUser3[32];
	uint8 szPass3[32];
}PACK TCSG_E0000111;
typedef TCSG_E0000111 TCSG_E0000112;
typedef TCSG_E0000111 TCSG_E0000113;

//esam设置
typedef struct _DIE000011E{
	uint8 esam[4];
}PACK TCSG_E000011E;

typedef struct _DIE0000120{
	uint8	city[3];
}PACK TCSG_E0000120;

typedef struct _DIE0000121{
	uint8	addr[3];
}PACK TCSG_E0000121;

typedef uint8	TCSG_E0000122;
typedef uint16	TCSG_E0000123;
typedef uint32	TCSG_E0000124;
typedef uint32	TCSG_E0000125;
typedef uint32	TCSG_E0000126;
typedef uint8	TCSG_E0000127;
typedef struct _DIE000012F{
	TCSG_E0000120 citycode;
	TCSG_E0000121 devaddr;
	TCSG_E0000122 workmode;
	TCSG_E0000123 listenport;
	TCSG_E0000124 localip;
	TCSG_E0000125 mask;
	TCSG_E0000126 gate;
	TCSG_E0000127 isautoip;
}PACK TCSG_E000012F;

typedef TCSG_DateTimeSmHDMY TCSG_E0000130;
typedef struct _DIE0000131{
	uint16 wMPNo;								//测量点号
	uint16 wTime;								//相对误差
}PACK TCSG_E0000131;

typedef struct _DIE0000132{
	TCSG_DateTimeSmHDMY TerminalTime;		//终端时间
	uint16 wTime;								//传输延迟
}PACK TCSG_E0000132;
typedef struct _DIE0000133{
	uint16 wMPNo;								//测量点号
	TCSG_DateTimeSmHDMY MeterTime;			//电表时间（具体用法未知）
}PACK TCSG_E0000133;
typedef struct _DIE0000134{
	uint8	byValid;
	uint8	byJSNum;
	uint8	byBroadInterval;
	uint8	byJSInterval;
	TCSG_DateTimeSmHDMY	JSBeginTime;
	TCSG_DateTimeSmHDMY JSEndTime;
}PACK TCSG_E0000134;
typedef uint8 TCSG_E0000140;
typedef struct _DIE0000150{
	uint8 byArrZDSBMask[32];					//告警主动上报屏蔽字	
}PACK TCSG_E0000150;	
typedef struct _DIE0000151{
	uint8 byArrJugeMask[32];					//告警判断屏蔽字	
}PACK TCSG_E0000151;
typedef struct _DIE0000152{
	uint8 byArrRecordMask[32];				//时间记录屏蔽字
}PACK TCSG_E0000152;
typedef struct _DIE0000160{
//月冻结电量时间
	uint8	byHour;							//小时
	uint8	byDay;							//日
}PACK TCSG_E0000160;
typedef struct _DIE0000161{
//日冻结电量时间
	uint8	byHour;							//小时
}PACK TCSG_E0000161;
typedef struct _DIE0000162{
//月冻电压结合格率时间
	uint8	byHour;							//小时
	uint8	byDay;							//日
}PACK TCSG_E0000162;
typedef struct _DIE0000163{
//日冻结电压合格率时间
	uint8	byHour;							//小时
}PACK TCSG_E0000163;
typedef uint8 TCSG_E0000170;
typedef struct _e0000171{
	uint8 passWord[16];
}PACK TCSG_E0000171;
typedef TCSG_E0000171 TCSG_E0000172;
typedef TCSG_E0000171 TCSG_E0000173;
typedef TCSG_E0000171 TCSG_E0000174;
typedef uint8	TCSG_E0000180;
typedef uint8	TCSG_E0000181;
typedef uint8	TCSG_E0000182;
typedef uint8	TCSG_E0000183;
typedef uint8	TCSG_E0000184;
typedef uint8	TCSG_E0000185;
typedef uint8	TCSG_E0000186;
typedef uint8	TCSG_E0000187;
typedef uint8	TCSG_E0000188;
typedef uint8	TCSG_E0000189;
typedef uint16	TCSG_E000018A;
typedef struct	_DIE000018b{
	uint8	szRemainMoney[3];			//剩余金额不足阈值
}PACK TCSG_E000018B;
typedef struct	_DIE000018c{
	uint8	szMonFlow[3];			//月通信流量越限值
}PACK TCSG_E000018C;

typedef struct	_DIE000018F{
	TCSG_E0000180 threshold_upMin;
	TCSG_E0000181 threshold_upResmin;
	TCSG_E0000182 threshold_dwnMin;
	TCSG_E0000183 threshold_dwnResMin;
	TCSG_E0000184 threshold_vErrMin;
	TCSG_E0000185 threshold_vErrResMin;
	TCSG_E0000186 threshold_cPolarErrMin;
	TCSG_E0000187 threshold_cPolarErrResMin;
	TCSG_E0000188 threshold_timeErrMin;
	TCSG_E0000189 threshold_flyErr;
	TCSG_E000018A threshold_ddStop;
	TCSG_E000018B threshold_ddAlm;
	TCSG_E000018C threshold_monflow;
}PACK TCSG_E000018F;

typedef struct	_DIE0000190{
	uint16 wSysCPUUsage;					//系统CPU占用率
}PACK TCSG_E0000190;
typedef struct	_DIE0000191{
	uint16 wSysRAMUsage;					//系统内存占用率
}PACK TCSG_E0000191;
typedef struct	_DIE0000192{
	uint16 wSysROMUsage;					//系统内存占用率
}PACK TCSG_E0000192;
typedef struct	_DIE0000193{
	uint8 szCPUTemp[3];						//CPU温度阈值
}PACK TCSG_E0000193;
typedef struct	_DIE0000194{
	uint16 wAPPCPUUsage;					//应用CPU占用率阈值
}PACK TCSG_E0000194;
typedef struct	_DIE0000195{
	uint16 wAPPRAMUsage;					//应用内存占用率阈值
}PACK TCSG_E0000195;
typedef struct	_DIE0000196{
	uint8 szAPPROMUsage[3];				//应用内存占用阈值
}PACK TCSG_E0000196;
typedef struct	_DIE0000197{
	uint8 szSysLogUsage[3];				//应用内存占用阈值
}PACK TCSG_E0000197;

#ifdef FUNC_CURDROP
typedef struct	_DIE00001A0{
	uint8	curRange;		    //阈值
	uint8	curTime;		    //判断间隔
	uint8   lastRange[3];		//上周期阈值
}PACK TCSG_E00001A0;
#endif

typedef struct _DIEE0000200{
	TCSG_DateTimeYMDHm	meterReadBaseTime;	//抄表基准时间
	uint8 meterReadPeriodUnit;				//定时抄表周期单位
	uint8 meterReadPeriod;					//定时抄表周期

}PACK TCSG_E0000200;						//有效抄表通道定义
typedef TCSG_E0000200 TCSG_E0000201;
typedef TCSG_E0000200 TCSG_E0000202;
typedef TCSG_E0000200 TCSG_E0000203;
typedef TCSG_E0000200 TCSG_E0000204;
typedef TCSG_E0000200 TCSG_E0000205;
typedef TCSG_E0000200 TCSG_E0000206;
typedef TCSG_E0000200 TCSG_E0000207;
typedef TCSG_E0000200 TCSG_E0000208;
typedef TCSG_E0000200 TCSG_E0000209;
typedef TCSG_E0000200 TCSG_E000020A;
typedef TCSG_E0000200 TCSG_E000020B;
typedef TCSG_E0000200 TCSG_E000020C;
typedef TCSG_E0000200 TCSG_E000020D;
typedef TCSG_E0000200 TCSG_E000020E;
typedef TCSG_E0000200 TCSG_E000020F;


//.typedef TCSG_E0000200 TCSG_E0000210;
typedef TCSG_E0000200 TCSG_E0000211;
typedef TCSG_E0000200 TCSG_E0000212;
typedef TCSG_E0000200 TCSG_E0000213;
typedef TCSG_E0000200 TCSG_E0000214;
typedef TCSG_E0000200 TCSG_E0000215;
typedef TCSG_E0000200 TCSG_E0000216;
typedef TCSG_E0000200 TCSG_E0000217;
typedef TCSG_E0000200 TCSG_E0000218;
typedef TCSG_E0000200 TCSG_E0000219;
typedef TCSG_E0000200 TCSG_E0000210;
typedef TCSG_E0000200 TCSG_E000021A;
typedef TCSG_E0000200 TCSG_E000021B;
typedef TCSG_E0000200 TCSG_E000021C;
typedef TCSG_E0000200 TCSG_E000021D;
typedef TCSG_E0000200 TCSG_E000021E;
typedef TCSG_E0000200 TCSG_E000021F;
typedef TCSG_E0000200 TCSG_E0000220;

typedef uint8 TCSG_E0000221;

typedef struct _attributTable{
	uint8	byValid;						//有效性
	uint16	wSave;   						//存储点数
	uint8	byType;  						//电表类型
	uint8	byVipAttribute; 				//重点用户类型
	uint8	byDACnt;  						//信息点组数
	uint8	byContent;						//变长内容开始处
}PACK TCSG_E0000230;

typedef TCSG_E0000230 TCSG_E000024F;
typedef TCSG_E0000230 TCSG_E0000250;

//485通道数据补抄时间
typedef struct _TCSG_E0000260{
	uint8	rsCurve;	//曲线数据
	uint8	rsDay;		//日冻结
	uint8	rsMon;		//月冻结
	uint8	otCurve;	//曲线数据
	uint8	otDay;		//日冻结
	uint8	otMon;		//月冻结	
}PACK TCSG_E0000260;

//485日、月冻结电能表时钟判断
typedef struct _TCSG_E0000261{
	uint8	rsCheckTime;	//Rs485通道
	uint8	otCheckTime;	//其他通道
}PACK TCSG_E0000261;

//端口参数
typedef struct _port_para{
	uint8 byFF;
	uint8 byBB;
	uint8 byPP;
	uint8 byDD;
	uint8 bySS;
}PACK TCSG_E0000A01;

typedef struct _TCSG_TerAddrField{
	uint8 Addr[3];							//终端地址
	uint8 AreaCode[3];						//省地市区县码
}PACK TCSG_JLAddr;
//级联参数
typedef struct  _jlSlaveAddr{
	TCSG_JLAddr jlAddr[4];
}PACK TCSG_E0000A20;

typedef TCSG_JLAddr TCSG_E0000A21;
typedef TCSG_JLAddr TCSG_E0000A22;
typedef uint8  TCSG_E0000A23;
typedef uint8  TCSG_E0000A24;
typedef uint16  TCSG_E0000A25;
typedef uint16  TCSG_E0000A26;

typedef uint8  TCSG_E0000040;
typedef uint8  TCSG_E0003002;

typedef uint16 TCSG_E0010301;
typedef uint16 TCSG_E0010401;
typedef uint16 TCSG_E0011501;
typedef uint16 TCSG_E0011601;
//版本参数
typedef uint16  TCSG_E0000B00;
typedef struct _terswVersion{
	uint16 wCCCC;
	uint8 byTT;
	uint8 byYYMMDD[3];
}PACK TCSG_E0000B01;

typedef struct _DIE0000B03{
	uint8 assetnumer[24];
}PACK TCSG_E0000B03;

typedef struct _DecInfo{
	char szFactory[4];
	uint8 byYYMMDD[3];
}PACK TCSG_E0000B04;

typedef struct _GPRSModuleInfo{
	char	szFactory[4];				//厂家代码
	char    szModle[8];					//模块型号
	char    szSoftVer[4];
	char    szSoftDate[6];
	char    szHardVer[4];
	char    szHardDate[6];
}PACK TCSG_E0000B05;

typedef struct _localInfo{
	char		sIncCode[2];					//厂家代码
	char		sChipCOde[2];					//芯片代码
	uint8		byDate;
	uint8		byMon;
	uint8		byYear;
	uint16		wVersion;
}PACK TCSG_E0000B06;

typedef uint8 TCSG_E0000B07;

typedef struct _MODULE_SLOT_T{
    char    szFac[4];
	char    szAssetNum[32];
	char    szModuleType[7];
	char    szSoftVer[4];
	char    szSoftVerTime[6];
	char    szHardVer[4];
	char    szHardVerTime[6];
}PACK MODULE_SLOT_T;

typedef struct _DIE0000B08{
    MODULE_SLOT_T fun_module[5];
}PACK TCSG_E0000B08;

typedef struct _DIE0000B09{
    uint8   netNum;           //以太网接口数量
	uint8   net_mac1[6];      //以太网接口1的mac地址 
	uint8   net_mac2[6];      //以太网接口2的mac地址 
}PACK TCSG_E0000B09;

typedef struct _DIE0000B10{
    uint8   szImei[20];           //IMEI
	uint8   szIccid[20];          //ICCID
}PACK TCSG_E0000B10;

typedef struct _DIE0000B11{
    uint8   mac_addr[6];        
}PACK TCSG_E0000B11;

typedef struct _DIE0000B12{
    uint8   longitude[5];           //经度
	uint8   latitude[5];            //纬度
	uint8   altitude[4];            //海拔
}PACK TCSG_E0000B12;

typedef struct _DIE0000B13{
    uint8   szTermModule[16];           //终端型号
}PACK TCSG_E0000B13;

typedef uint16  TCSG_E0000B02;
typedef uint8  TCSG_E0000300;
typedef uint8  TCSG_E0000400;
typedef uint8  TCSG_E0001500;
typedef uint8  TCSG_E0001600;
//运算量参数
//模拟量
typedef uint8  TCSG_E0000500;
typedef struct _analog_no{
	uint8		byYP;
	uint16		wMPNo;
}PACK TCSG_AnalogNo;
typedef TCSG_AnalogNo	TCSG_E0000501;
typedef struct _analog_tag{
	uint8	arrANalogTag[32];				//模拟量状态标记
}PACK TCSG_E00005FE;

typedef struct _DIE00005FF{
	TCSG_E0000500 analog_num;
	TCSG_E0000501 analogarry[253];
	TCSG_E00005FE analog_sta;
}PACK TCSG_E00005FF;

//脉量
typedef uint8 TCSG_E0000600;
typedef struct _pulse_no{
	uint16 wMPNo;								//测量点号
	uint8 byYY;								//脉冲类型
	uint8 arrPluseConst[3];					//脉冲常数
}PACK TCSG_E0000601;
typedef struct _pulse_tag{
	uint8	arrPulseTag[32];				//脉冲量状态标记
}PACK TCSG_E00006FE;

typedef struct _DIE00006FF{
	TCSG_E0000600 pulse_num;
	TCSG_E0000601 pulsearry[253];
	TCSG_E00006FE pulse_sta;
}PACK TCSG_E00006FF;
//运算量
typedef uint8 TCSG_E0000700;
typedef struct _op{
	uint8 CCn;
	uint16 wMPNo;
}PACK TOp;
typedef struct _operation{
	uint16 wMPNo;
	uint32 dwDI;
	TOp   Op[8];
}PACK TCSG_E0000701;
typedef struct _operation_tag{
	uint8	arrOpTag[32];					//运算状态标记
}PACK TCSG_E00007FE;

typedef struct _DIE00007FF{
	TCSG_E0000700 calc_num;
	TCSG_E0000701 calcarry[253];
	TCSG_E00007FE calc_sta;
}PACK TCSG_E00007FF;

//差动规则
typedef struct _DIE0000800{
	uint8 num;
}PACK TCSG_E0000800;

typedef struct _diff_rule{
	uint32 dwDI;
	uint16 wMPNo[2];
	uint8 arrDifAlmAbs[3];
	uint16 wDiffRateAlmThreshold;				//差动报警阈值
	uint16 wDiffRateAlmRecThreshold;			//差动报警恢复阈值
}PACK TCSG_E0000801;

typedef struct _Diff_tag{
	uint8	arrDiffTag[32];					//运算状态标记
}PACK TCSG_E00008FE;

typedef struct _DIE00008FF{
	TCSG_E0000800 diff_num;
	TCSG_E0000801 diff_arry[253];
	TCSG_E00008FE diff_sta;
}PACK TCSG_E00008FF;

typedef struct e0000900{
	uint8 byAcPowSFlag;
	uint8 byReacPowSFlag;
	uint8 byReac2PowSFlag;
} PACK TCSG_E0000900;
//负荷管理参数
typedef uint8 TCSG_E0000C00;

typedef	struct _DIE0000C0F{
	uint8	para[15];
}PACK TCSG_E0000C0F;

typedef struct e0000c40{
	uint16 whhmm;								//遥控拉闸时间
}PACK TCSG_E0000C40;
typedef uint8 TCSG_E0000C50;
typedef uint8 TCSG_E0000C60;
typedef uint8 TCSG_E0000C61;
typedef uint8 TCSG_E0000C62;
typedef uint8 TCSG_E0000C63;
typedef uint8 TCSG_E0000C64;
typedef uint8 TCSG_E0000C65;
typedef struct _e0000c066
{
	uint8 byHour;
	uint8 byMin;
	uint8 bySec;
}PACK TCSG_E0000C66;

typedef TCSG_E0000C66 TCSG_E0000C67;
typedef uint8 TCSG_E0000C68;
typedef struct _e0000c069{
	uint8 byFlag;
	uint16 wMPNo[8];
}PACK TCSG_E0000C69;

typedef TCSG_E0000C69 TCSG_E0000C6A;
typedef uint8 TCSG_E0000C6B;
typedef uint8 TCSG_E0000C6C;
typedef uint32 TCSG_E0000C6D;

typedef struct _DIE0000C70{
	uint8 byTmpFlag;
	uint8 byTLPFlag;							//临时限电标志
	uint16 whhmm; 
}PACK TCSG_E0000C70;
typedef uint8 TCSG_E0000C71;					//功控滑窗时间

typedef uint8 TCSG_E0000D00;					//功控系列1时段数
typedef struct _DIE0000d01{
	uint16 whhmm;								//起始时间
	uint8 byIsInput;							//是否投入
	uint32 dwPwSetting;						//功率定值
}PACK TCSG_E0000D01;	
typedef struct _DIE0000d09{
	uint16 wStartMD;							//开始的月和日期
	uint16 wEndMD;							//结束的月和日期
	uint8 byFreq;							//频率
	uint8 byNo[4];							//标识数据
}PACK TCSG_E0000D09;

typedef struct _DIE0000D0F{
	TCSG_E0000D00  periodnum;
    TCSG_E0000D01  periodarry[8];
    TCSG_E0000D09  exectime;
}PACK TCSG_E0000D0F;


typedef uint8 TCSG_E0000D10;					//功控系列2时段数
typedef TCSG_E0000D01		TCSG_E0000D11;
typedef TCSG_E0000D09		TCSG_E0000D19;
typedef struct _DIE0000D1F{
	TCSG_E0000D10  periodnum;
    TCSG_E0000D11  periodarry[8];
    TCSG_E0000D19  exectime;
}PACK TCSG_E0000D1F;


typedef uint8 TCSG_E0000D20;					//功控系列3时段数
typedef TCSG_E0000D01		TCSG_E0000D21;
typedef TCSG_E0000D09		TCSG_E0000D29;
typedef struct _DIE0000D2F{
	TCSG_E0000D20  periodnum;
    TCSG_E0000D21  periodarry[8];
    TCSG_E0000D29  exectime;
}PACK TCSG_E0000D2F;


typedef uint8 TCSG_E0000D30;					//功控系列3时段数
typedef TCSG_E0000D01		TCSG_E0000D31;
typedef TCSG_E0000D09		TCSG_E0000D39;

typedef struct _DIE0000D3F{
	TCSG_E0000D30  periodnum;
    TCSG_E0000D31  periodarry[8];
    TCSG_E0000D39  exectime;
}PACK TCSG_E0000D3F;


typedef uint32				TCSG_E0000E00;	//月电量控(月电量限额)
typedef uint32				TCSG_E0000E01;	//月电量控制,轮次电量(1次)
typedef struct _e0000e02{
	uint32	dwPurCrtl;						//购电控(本次购电量)
	uint8	bySign;							//符号位
}PACK TCSG_E0000E02;
typedef struct _e0000e03{
	uint8	arrPurCtrl[5];					//购电控(剩余电量)
}PACK TCSG_E0000E03;
typedef struct _e0000e04{
	uint8	rate[48];						//费率时间段
	uint8	count;							//费率数
}PACK TCSG_E0000E04;
typedef uint8 TCSG_E0000E05;

typedef uint8 TCSG_E0000E10;

typedef struct _e0000e11{
	uint8 arrCXCtrl[5];						//厂休控定值
	uint16 whhmm;								//限电起始时间
	uint16 wMMMM;								//限电线序时间（单位分钟）
	uint8 byFlag;							//每周限电日
}PACK TCSG_E0000E11;

typedef uint8 TCSG_E0000E21;				//输出控制轮次断线检测结果

typedef uint16 TCSG_E0000E30;				//断线检测允许时间
typedef uint16 TCSG_E0000E31;				//遥控信号允许时间
typedef uint16 TCSG_E0000E32;				//连续无通信保电判定时间
typedef uint8  TCSG_E0000E33;				//控制脉冲脉宽
typedef uint8  TCSG_E0000E34;				//断线检测脉宽

//测量点控制参数
typedef struct _e0001100{
	uint8 arrMeterAddr[6];					//电能表地址
	uint8 szPass[4];						//密码
	uint8 arrOpCode[4];						//操作者代码
	uint8 byCValidTime;						//控制有效时间
}PACK TCSG_E0001100;						//遥控拉闸		

typedef struct _TCSG_E0001101{
	TCSG_E0001100 infoB;
	uint8	byCType;						//合闸类型
}PACK TCSG_E0001101;						//遥控合闸

typedef TCSG_E0001100 TCSG_E0001102;		//保电
typedef TCSG_E0001100 TCSG_E0001103;		//保电解除
typedef struct _e0001104{
	uint16 wMPNo;							//待删除的测量点
	uint8 arrMeterAddr[6];					//测量点地址
}PACK TCSG_E0001104;						//删除测量点

//功能控制参数
typedef struct _e0001200{					//户变关系识别功能
	uint8 bySta;							//是否启用
	TCSG_DateTimeDHm tStartTime;			//起始时间
	uint8 byDelay;							//执行时长
}PACK TCSG_E0001200;
typedef TCSG_E0001200 TCSG_E0001201;		//相位识别功能
typedef TCSG_E0001200 TCSG_E0001202;		//定时搜表功能

typedef struct _e0001203{					//手动搜表功能
	uint8 bySta;
	uint8 byDelay;
}PACK TCSG_E0001203;

typedef TCSG_E0001200 TCSG_E0001204;		//拓扑识别功能
typedef struct _e0001206{					//校时功能
	uint8 bySta;
}PACK TCSG_E0001206;
typedef TCSG_E0001206 TCSG_E0001205;		//电能表停上电告警功能
typedef TCSG_E0001206 TCSG_E0001207;		//终端采集负荷曲线功能

typedef struct _DIE0001208{					//负荷控制回路断线检测功能
	uint8	valid;
	uint16	hhmm;
	uint8	inter;
}PACK TCSG_E0001208;

#if((MUSER == MAR_GUANG_DONG)||(MUSER == MAR_GUANG_ZHOU))//广东用E0001210
typedef struct _TCSG_E0001210{					//负荷控制回路断线检测功能
	uint8	valid;
	uint16	hhmm;
	uint8	inter;
}PACK TCSG_E0001210;
#else
//表示终端心跳是否带时标
typedef struct _TCSG_E0001210{
	uint8	valid;							//0不带时标；1带时标。默认为0
}PACK TCSG_E0001210;
#endif

typedef struct _e000120a{					//资产管理功能
	uint8 bySta;							//是否启用
	TCSG_DateTimeDHm tStartTime;			//起始时间
}PACK TCSG_E000120A;

typedef struct _E000120B{					//设置CCO分钟采集上报功能
	uint8 func;			                    //功能控制
}PACK TCSG_E000120B;

typedef struct _E000120C{					//曲线采集完整率保障模式功能控制参数
	uint8 data_yy;						    //对应数据项
	uint8 func_zz;			                //功能控制
}PACK TCSG_E000120C;

typedef struct _E00012A0{					//终端即装即采功能
	uint8 value;						    //开关
}PACK TCSG_E00012A0;

#ifdef FUNC_COMPRESS
typedef struct _E000123C{					//数据压缩
	uint8 bySta;						    //开关
	uint8 algo;								//算法 0-lz4
}PACK TCSG_E000123C;
#endif

typedef struct _DIE0001300{					
    uint8 LcdPassWord[6];
}PACK TCSG_E0001300;

typedef struct _DIE0001301{					
    uint8 byValidMin;
}PACK TCSG_E0001301;

typedef struct _DIE0001302{					
    uint8 rs232;
	uint8 rs485;
    uint8 usb;
	uint8 bt;
	uint8 ssh;
}PACK TCSG_E0001302;
typedef TCSG_E0000B09 TCSG_EFFFFFFD;

typedef  struct _effffffc{
	uint8 byDevAddr[6];
}PACK TCSG_EFFFFFFC;						//终端地址

typedef  struct _efffffe0{
	uint8 byVerInfo[5];
}PACK TCSG_EFFFFFE0;						//终端版本日期


typedef uint8 TCSG_EFFFFFFA;				//设备生产日期设置
typedef	uint8 TCSG_EFFFFFF6;				//数据共享开启状态

#if 0
//测量点参数定义
typedef uint8 TCSG_E0800000;					//测量点状态
typedef uint8 TCSG_E0800001;					//测量点性质
typedef struct  _e0800002{
	uint8 arrMeterAddr[6];					
}PACK TCSG_E0800002;						//测量点地址
typedef uint8 TCSG_E0800003;					//测量点通信规约
typedef uint8 TCSG_E0800004;					//电能表类型
typedef uint8 TCSG_E0800005;					//总分类型
typedef uint8 TCSG_E0800006;					//重点用户属性
typedef uint8 TCSG_E0800007;					//拉闸功能
typedef uint8 TCSG_E0800008;					//最大费率数
typedef TCSG_E0800002 TCSG_E0800009;		//采集器地址
typedef uint8 TCSG_E080000A;					//测量点端口号
typedef struct _e080000b{
	uint8 byBuadRate;						//波特率
	uint8 byPP;								 //校验方式
	uint8 byDD;								//数据位
	uint8 bySS;								//停止位
}PACK TCSG_E080000B;						
typedef uint16  TCSG_E080000C	;				//CT变比
typedef uint16  TCSG_E080000D	;				//PT变比
typedef struct _DIE080000F{
	TCSG_E0800000   nvalid;
    TCSG_E0800001   ncategory;
    TCSG_E0800002   addr;
	TCSG_E0800003   protocol;
	TCSG_E0800004   ntype;
	TCSG_E0800005   istotal;
	TCSG_E0800006   usertype;
	TCSG_E0800007   ntype2;
	TCSG_E0800008   rateNum;
	TCSG_E0800009   clladdr;
	TCSG_E080000A   nport;
	TCSG_E080000B   compara;
	TCSG_E080000C   TA;
	TCSG_E080000D   TV;
}PACK TCSG_E080000F;

typedef uint8  TCSG_E0800010	;				//测量点接线方式
typedef uint16  TCSG_E0800011	;				//额定电压
typedef struct _e0800012{
	uint8	byRatedCur[3];					//额定电流

}PACK TCSG_E0800012;
typedef uint16  TCSG_E0800013	;				//用户申报容量
typedef uint16  TCSG_E0800014	;				//变压器容量
typedef struct _DIE080001F{
	uint8	byRatedCur[3];					//额定电流
	
}PACK TCSG_E080001F;

typedef struct _e0800021{
	uint8 szPass[8];							//电能表通讯密码
}PACK TCSG_E0800021;
typedef struct _e0800022{
	uint8 szUser[8];							//电能表通讯用户名
}PACK TCSG_E0800022;

typedef struct _DIE080002F{
	uint8 szUser[8];							//电能表通讯用户名
}PACK TCSG_E080002F;

typedef struct _DIE0800050{
	uint8 meter_no[6];							//表号
}PACK TCSG_E0800050;

typedef struct _DIE0800051{
	uint8 user_no[20];							//户号
}PACK TCSG_E0800051;

typedef struct _CSG_METER_CFG
{
	TCSG_E080000F      basic;      /**< 基本信息	*/
	TCSG_E080001F      extend;     /**< 扩展信息	*/
	TCSG_E080002F      userpwd;    /**< 用户名密码	*/
	TCSG_E0800050      meterno;    /**< 表号    	*/
	TCSG_E0800051      userno;     /**< 户号    	*/
}PACK TCSG_METER_CFG_T;
#endif

typedef uint16		TCSG_E0800100;
typedef uint16		TCSG_E0800101;
typedef uint16		TCSG_E0800102;
typedef uint16		TCSG_E0800103;
typedef uint16		TCSG_E0800104;
typedef uint16		TCSG_E0800105;
typedef uint16		TCSG_E0800106;
typedef uint16		TCSG_E0800107;
typedef uint16		TCSG_E0800108;
typedef uint16		TCSG_E0800109;
typedef uint16		TCSG_E080010A;
typedef uint16		TCSG_E080010B;
typedef struct _e080010c{
	uint16 wYC[4];							//0启动电压，1返回电压，2启动电流，3返回电流
}PACK TCSG_E080010C;

typedef struct _DIE080010F{
	TCSG_E0800100    threshold_IUnbalOn;
	TCSG_E0800101    threshold_IUnbalOff;
    TCSG_E0800102    threshold_VMaxHg;
	TCSG_E0800103    threshold_VMinHg;
	TCSG_E0800104    threshold_IExLoad;
	TCSG_E0800105    threshold_PExLoadOn;
	TCSG_E0800106    threshold_PExLoadOff;
	TCSG_E0800107    threshold_I0AlmOn;
	TCSG_E0800108    threshold_I0AlmOff;
	TCSG_E0800109    threshold_IExLoadOff;
	TCSG_E080010A    threshold_VUnbalOn;
	TCSG_E080010B    threshold_VUnbalOff;
	TCSG_E080010C    threshold_sysldx;
}PACK TCSG_E080010F;

typedef uint16		TCSG_E0800200;
typedef uint16		TCSG_E0800201;
typedef uint16		TCSG_E0800202;
typedef uint16		TCSG_E0800203;
//typedef uint8		TCSG_E0800204;
typedef struct _e0800205{
	uint16 byPwValue[9];						//功率因数区段；
}PACK TCSG_E0800205;

typedef struct _e080020f{
	uint32 dwDelayTime;
}PACK TCSG_E080020F;

typedef struct _e0800401{
	uint8 byAssetNo[32];
}PACK TCSG_E0800401;
typedef struct _e0800406{
	uint8 byVerTime[3];
}PACK TCSG_E0800406;
typedef struct _e080040f{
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
}PACK TCSG_E080040F;
typedef uint8		TCSG_E0800206;
typedef uint16		TCSG_E0800207;
typedef uint16		TCSG_E0800208;
typedef uint16		TCSG_E0800209;
typedef uint16		TCSG_E080020A;
typedef uint16		TCSG_E080020B;
typedef uint16		TCSG_E080020C;
typedef uint16		TCSG_E080020D;
typedef uint16		TCSG_E080020E;
typedef uint16		TCSG_E0800210;
typedef uint16		TCSG_E0800211;
typedef uint16		TCSG_E0800212;
typedef uint16		TCSG_E0800213;
typedef uint8		TCSG_E0800214;
typedef uint8		TCSG_E0800215;
typedef uint8		TCSG_E0800216;
typedef uint8		TCSG_E0800217;
typedef uint8		TCSG_E0800218;
typedef uint16		TCSG_E0800402;
typedef uint16		TCSG_E0800403;
typedef uint8		TCSG_E0800404;
typedef uint16		TCSG_E0800405;
typedef TCSG_E0800002 TCSG_E0800407;
typedef TCSG_E0800406 TCSG_E0800409;
typedef TCSG_E0800406 TCSG_E080040B;
typedef TCSG_E0800406 TCSG_E080040D;
typedef uint16		TCSG_E0800408;
typedef uint16		TCSG_E080040A;
typedef uint16		TCSG_E080040C;
typedef uint16		TCSG_E080040E;
typedef uint8		TCSG_E0800030;



#ifdef FUNC_FLEXIBLE_CTRL
typedef struct _DIE0020201{
	uint8	valid;	//有效性
	uint16	msds;	//开始的日期MS月DS日
	uint16	mede;	//结束的日期ME月DE日
	uint8	info[5];//
	uint16	hhmm;	//执行的起始时间
	uint16	durTime;//执行的持续时间 min
}PACK TCSG_E0020201;	//充电桩

typedef TCSG_E0020201 TCSG_E0020202;	//空调
typedef TCSG_E0020201 TCSG_E0020203;	//基站
typedef uint16	TCSG_E0020204;			//负荷检测测量点
typedef uint16	TCSG_E0020205;			//调控设备测量点

typedef uint16		TCSG_E0020101;		//温度调节的频率
typedef uint16		TCSG_E0020102;		//温度调节的步长
typedef uint32		TCSG_E0020106;		//需要压降的功率值

typedef struct _DIE0001211{
	uint8	addr[6];	//电能表地址--地址与设置测量点E0800002顺序不一致
	uint8	password[4];//电能表控制密码P2P1P0PA
	uint8	code[4];	//操作者代码C0C1C2C3
	uint16	value;		//温度/电压下限
	uint8	ctrlTime;	//控制有效时间
}PACK TCSG_E0001211;	//空调制冷温度控制

typedef TCSG_E0001211 TCSG_E0001212;	//空调制热温度控制
typedef TCSG_E0001211 TCSG_E0001213;	//蓄电池电压设置下限阈值

typedef struct _DIE0001214{
	uint8	addr[6];	//电能表地址--地址与设置测量点E0800002顺序不一致
	uint8	password[4];//电能表控制密码P2P1P0PA
	uint8	code[4];	//操作者代码C0C1C2C3
	uint32	value;		//限制功率
	uint8	index;		//充电枪号
	uint8	ctrlTime;	//控制有效时间
}PACK TCSG_E0001214;			//充电桩设置限制功率值

typedef struct _DIE0001215{
	uint8	addr[6];			//电能表地址
	uint8	password[4];		//电能表控制密码P2P1P0PA
	uint8	code[4];			//操作者代码C0C1C2C3
	uint32	value;				//限制功率
	uint8	ctrlTime;			//控制有效时间
}PACK TCSG_E0001215;			//空调设置限制功率值

#endif // FUNC_FLEXIBLE_CTRL

#ifdef FUNC_VPP
typedef struct
{
	uint8 unitPwr[11];			//交易单元的限制功率值
}PACK TCSG_tradUnit;

typedef struct _DIE0001216
{
	uint8	addr[6];			//电能表地址
	uint8	password[4];		//电能表控制密码P2P1P0PA
	uint8	code[4];			//操作者代码C0C1C2C3
	uint8	busType;			//指令业务类型
	uint8	tradUnit[32];		//交易单元编号
	uint8	testType;			//测试类型
	uint8	cmdDir;				//指令方向
	uint8	cmdType;			//指令类型
	uint8	testYMD[3];			//测试日期
	uint8	testSHMS[3];		//调控开始时间
	uint8	testEHMS[3];		//调控结束时间
	uint16	ctrlTime;			//控制有效时间
	uint8	pwrNum;				//交易单元限制功率
}PACK TCSG_E0001216;

typedef TCSG_tradUnit TCSG_loadPwr;
typedef struct _DIE0001217
{
	uint8	addr[6];			//电能表地址
	uint8	password[4];		//电能表控制密码P2P1P0PA
	uint8	code[4];			//操作者代码C0C1C2C3
	uint8	tradUnit[32];		//交易单元编号
	uint8	loadTime[3];		//基线负荷日期
	TCSG_loadPwr loadPwr[24];	//基线负荷
}PACK TCSG_E0001217;

typedef struct
{
	uint8 tradCode[16];			//交易单元绑定用户编号
}PACK TCSG_E0001230Unit;

typedef struct _DIE0001230
{
	uint8	addr[6];			//电能表地址
	uint8	password[4];		//电能表控制密码P2P1P0PA
	uint8	code[4];			//操作者代码C0C1C2C3
	uint8	tradNum;			//交易单元绑定用户编号N
}PACK TCSG_E0001230;

typedef struct _DIE0001231
{
	uint8	addr[6];			//电能表地
	uint8	password[4];		//电能表控制密码P2P1P0PA
	uint8	code[4];			//操作者代码C0C1C2C3
	uint8	tradCode[32];		//交易单元编号
}PACK TCSG_E0001231;

typedef struct _DIE0001232
{
	uint8	addr[6];			//电能表地址
	uint8	password[4];		//电能表控制密码P2P1P0PA
	uint8	code[4];			//操作者代码C0C1C2C3
	uint8	tradCode[32];		//交易单元编号
	uint8	cmdType;			//指令类型
	uint8	ctrlYMD[3];			//调控日期
	uint8	ctrlSHM[2];			//调控开始时间
	uint8	ctrlEHM[2];			//调控结束时间
	uint16	ctrlTime;			//控制有效时间
	uint8	loadNum;			//基线负荷个数
}PACK TCSG_E0001232;

typedef struct
{
	uint8	dmSHM[2];			//调控开始时间
	uint8	dmEHM[2];			//调控结束时间
	uint8	dmCap;				//需求容量
}PACK TCSG_E0001233Unit;

typedef struct _DIE0001233
{
	uint8	addr[6];			//电能表地址
	uint8	password[4];		//电能表控制密码P2P1P0PA
	uint8	code[4];			//操作者代码C0C1C2C3
	uint8	tradCode[32];		//交易单元编号
	uint8	needCode[32];		//需求计划编号
	uint8	drType;				//需求响应类型
	uint8	drTime[3];			//需求日期
	uint8	drScopeType;		//需求范围类型
	uint8	drScTypeLen;		//需求范围字节长度
}PACK TCSG_E0001233;

typedef struct  
{
	uint16	unreachTime[2];		//不到位时刻点
	uint8	loadPwr[11];		//不到位基线
}PACK TCSG_E0001234Unit;

typedef struct  
{
	uint8	publishTime[5];		//发布时间
	uint8	rspStartTime[5];	//响应开始时间
	uint8	rspEndTime[5];		//响应结束时间
}PACK TCSG_E0001234Time;

typedef struct _DIE0001234
{
	uint8	addr[6];			//电能表地址
	uint8	password[4];		//电能表控制密码P2P1P0PA
	uint8	code[4];			//操作者代码C0C1C2C3
	uint8	drCode[32];			//交易单元编号
	uint8	dmDspItem;			//参与调用品种
	uint8	dmUnreachPtCnt;		//不到位时刻点数量
}PACK TCSG_E0001234;

typedef struct _DIE0001235
{
	uint8	addr[6];			//电能表地址
	uint8	password[4];		//电能表控制密码P2P1P0PA
	uint8	code[4];			//操作者代码C0C1C2C3
	uint8	drCode[32];			//交易单元编号
	uint8	dmProject;			//参与测试项目
	uint8	peakMaxCap[11];		//削峰最大调节能力
	uint8	peakMinCap[11];		//削峰最小调节能力
	uint16	peakDur[2];			//削峰响应持续时间
	uint8	peakAdjRate[11];	//削峰调节速率
	uint8	peakAdjAcc[3];		//削峰调节精度
	uint8	valleyMaxCap[11];	//填谷最大调节能力
	uint8	valleyMinCap[11];	//填谷最小调节能力
	uint16	valleyDur;			//填谷响应持续时间
	uint8	valleyAdjRate[11];	//填谷调节速率
	uint8	valleyAdjAcc[3];	//填谷调节精度
	uint8	dPeakMaxCap[11];	//日内削峰最大调节能力
	uint8	dValleyMaxCap[11];	//日内填谷最大调节能力
	uint8	energyMaxCap[11];	//电能量最大调节能力
	uint8	minPeriodCap[11];	//15分钟时间周期的最大可调节能力
}PACK TCSG_E0001235;
#endif

#ifdef PEE_DEEP_APP
typedef uint16	TCSG_E18000A0;//添加黑名单节点
#endif // _DEBUG

typedef struct _EFFFFF10{  //任务有效性标识
	uint8 comm_task_num;
	uint8 comm_task_flag[32];
	uint8 tran_task_num;
	uint8 tran_task_flag[32];
	//uint8 metr_task_num;
	//uint8 metr_task_flag[32];
	//uint8 push_task_num;
	//uint8 push_task_flag[32];
}PACK TCSG_EFFFFF10;

typedef struct _EFFFFF11{  //通道配置有效性标识
	uint8 chl_valid_num;
	uint8 chl_valid_flag[5];
}PACK TCSG_EFFFFF11;

typedef struct _EFFFFFE7{  //通道配置有效性标识
	uint16	showTime;		//显示时间
	uint8	showLen;		//显示长度
}PACK TCSG_EFFFFFE7;

#if (MOS_MSVC)
#pragma pack()
#endif
void DealAfn04(TCSG_FULL_FRAME_AFN_BASE	*pAfnBaseDwn);
void CSGAfn04EventWrite(TDealResult *pDR,uint16 DrCnt);
uint32 GetAfn04DISize(TCSG_DATA_SHELL_BASE *pShBase, uint32 dwDI );
void MoveNextAfn04( TCSG_DATA_SHELL_BASE *pShBase, uint32 dwDI );
#endif
