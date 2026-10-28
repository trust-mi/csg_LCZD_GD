#ifndef _CSG2019AFN0C_H__
#define _CSG2019AFN0C_H__
#if (MOS_MSVC)
#pragma pack(1)
#endif
//附录C1终端特有数据
typedef uint16 TCSG_E1800001;					//终端状态字
typedef uint8 TCSG_E1800002;					//最大脉冲量路数
typedef uint8 TCSG_E1800003;					//串行通信端口数量
typedef uint16 TCSG_E1800004;					//支持最大测量点数
typedef uint16 TCSG_E1800005;					//测量点总数，所有有效测量点数量
typedef uint16 TCSG_E1800006;					//终端普通用户表中暑
typedef uint16 TCSG_E1800007;					//终端多功能表总数
typedef uint16 TCSG_E1800008;					//终端重点用户电能表总数
typedef struct _e1800009{
	uint16 wReadMeterCnt;						//要抄电表总块数
	uint16 wRSuccessCnt;						//抄表成功总块数
	TCSG_DateTimeSmHDMY tStart;					//抄表开始时间
	TCSG_DateTimeSmHDMY tEnd;					//抄表结束时间
}PACK TCSG_E1800009;							//终端抄表状态信息
typedef struct _e1800010{
	uint8	arrTodayLLos[3]	;					//今日线损
}PACK TCSG_E1800010;									
typedef uint16 TCSG_E1800011;					//(当前)日通信流量
typedef uint16 TCSG_E1800012;					//(冻结)日通信流量
typedef T3Bytes TCSG_E1800013;					//(当前)月通信流量
typedef T3Bytes TCSG_E1800014;					//(冻结)月通信流量
typedef uint8 TCSG_E1800015;					//信号强度
typedef uint16 TCSG_E1800016;					//(当前)月终端复位次数
typedef uint16 TCSG_E1800017;					//(冻结)月终端复位次数
typedef struct _e1800018{
	char		sIncCode[2];					//厂家代码
	char		sChipCOde[2];					//芯片代码
	uint8		byDate;
	uint8		byMon;
	uint8		byYear;
	uint16		wVersion;
}PACK TCSG_E1800018;							//载波模块程序版本号

typedef  struct _e180001c{
	uint16		power;												
}PACK TCSG_E180001C;							//备用电池电量百分比

typedef  struct _e1800020{
	uint16 wVipMPNo[20];
}PACK TCSG_E1800020;							//重点用户电能表N版本号

typedef  struct _e1800021{
	uint8 para_md5[16];
}PACK TCSG_E1800021;

typedef  struct _e1800023{						//搜表结果
	uint8 total;								//总记录数量
	uint8 num;									//本帧数量
	uint8 starNum;								//起始序号
}PACK TCSG_E1800023;

typedef  struct _e1800026{						//搜表结果
	uint16 wALLNum;								//总记录数量
	uint16 wUnitNum;							//本帧数量
	uint16 wStartNum;							//起始序号
}PACK TCSG_E1800026;

typedef  struct _e180002e{						//CCO网络是否支持分钟采集
	uint8 fun_minutecj;							//0:不支持 1:支持 0xFF:查询失败或不支持查询
}PACK TCSG_E180002E;

typedef  struct _e1800030{
	uint16  cpu_temp;
	T3Bytes cpu_usage_rate;
	uint16  mem_usage_rate;
	T3Bytes disk_usage_rate;
}PACK TCSG_E1800030;

typedef  struct _e1800031{
	T3Bytes  mem_usage;
	T3Bytes  disk_usage;
	uint32   sys_runsec;
}PACK TCSG_E1800031;

typedef  struct _e1800032{
	uint8	num;
}PACK TCSG_E1800032;

typedef  struct _e1800033{
	uint8 bySta;								//台区识别状态
	uint16 wLeaveTime;							//剩余时间
}PACK TCSG_E1800033;

typedef  struct _e1800034{
	uint16 wNum;								//应答本台区节点总数量
}PACK TCSG_E1800034;
typedef TCSG_E1800034 TCSG_E1800035;			//非本台区识别结果
typedef TCSG_E1800034 TCSG_E1800036;			//多余节点搜表识别结果

typedef  struct _e1800040{
	uint8 demand_cycle;							//需量周期
	uint8 slidtime;								//滑差时间
}PACK TCSG_E1800040;

typedef  struct _e1800060{
	uint16 cycle_time;							//分钟级采集本轮用时(秒)
}PACK TCSG_E1800060;

typedef  struct _searchresult{
	uint16 wMPNo;								//测量点号
	uint8 byAddr[6];							//节点地址
	uint8 bySearchResult;						//搜表结果？
}PACK TCSG_SearchResult;						//搜表识别结果单元

typedef  struct _oversearchresult{
	uint8 byAddr1[6];							//表计地址
	uint8 byAreaResult;							//台区识别结果
	uint8 byAddr2[6];							//应属台区主节点地址
}PACK TCSG_OverSearchResult;					//多余节点搜表识别结果单元

typedef  struct _arearesult{
	uint8 byAddr[6];							//表计地址
	uint8 byAreaResult;							//台区识别结果：0-属于、1-不属于、2-无法通信、3-无法判断、4-不支持
}PACK TCSG_AreaResult;

typedef  struct _areaaddr{
	uint8 byAddr1[6];							//节点地址
	uint8 byAddr2[6];							//应属台区主节点地址
}PACK TCSG_AreaAddr;

typedef  struct _e1800101{
	uint8 mac[6];
}PACK TCSG_E1800101;							//终端MAC地址（16进制数）

typedef  struct _e1800102{
	char szIMEI[15];
	char szICCID[20];									
}PACK TCSG_E1800102;							//远程通信模块信息

typedef uint32 TCSG_00000000;					//组合有功电能费率0-3
typedef uint32 TCSG_00000100;
typedef uint32 TCSG_00000200;
typedef uint32 TCSG_00000300;
typedef uint32 TCSG_00000400;
                  
typedef uint32 TCSG_NORMALCI;

typedef struct _HPCI{
	uint8 byCI[5];
}PACK TCSG_HPCI;								//对应精确电能数据长度，5字节

typedef struct _ylfl{
	T3Bytes	XL;
	TCSG_DateTimeYMDHm tYMDHm;
}PACK TCSG_XLFL;								//对应需量费率的通用结构
typedef struct _abcProc{
	T3Bytes AV;
	T3Bytes AT;
	T3Bytes BV;
	T3Bytes BT;
	T3Bytes CV;
	T3Bytes CT;
}PACK TCSG_03010000;
typedef struct _e1000010{
	T3Bytes vMtime;
	T3Bytes vQRate;
	T3Bytes vORate;
	T3Bytes vOTime;
	T3Bytes vDtime;
	uint16	vMax;
	TCSG_DateTimeMDHm vMaxTime;
	uint16	vMin;
	TCSG_DateTimeMDHm vMinTime;
}PACK TCSG_E1000010;

typedef struct _E1000060{
	T3Bytes vMtime;
	T3Bytes vQRate;
	T3Bytes vORate;
	T3Bytes vOTime;
	T3Bytes vDtime;
	uint16	vMax;
	TCSG_DateTimeMDHm vMaxTime;
	uint16	vMin;
	TCSG_DateTimeMDHm vMinTime;
	uint16  vAverage;
}PACK TCSG_E1000060;

typedef struct _e1000014{
	T3Bytes	cMax;
	TCSG_DateTimeMDHm cMaxTime;
	T3Bytes	cMin;
	TCSG_DateTimeMDHm cMinTime;
}PACK TCSG_E1000014;
typedef struct _e1000018{
	T3Bytes	powMax;
	TCSG_DateTimeMDHm powTime;
	T3Bytes	powMin;
	TCSG_DateTimeMDHm powMinTime;
}PACK TCSG_E1000018;
typedef struct _e100001A{
	uint16	PFMax;
	TCSG_DateTimeMDHm PFMaxTime;
	uint16	PFMin;
	TCSG_DateTimeMDHm PFMinTime;
}PACK TCSG_E100001A;
typedef struct _e100001b{
	uint16	wOr;
	TCSG_DateTimeMDHm orApTime;
	T3Bytes orCalTime;
}PACK TCSG_E100001B;
typedef TCSG_E100001B TCSG_E100001C;
typedef struct _e1000030{
	T3Bytes losOfPhaseCnt;
	T3Bytes ALosOfPhaseCnt;
	T3Bytes BLosOfPhaseCnt;
	T3Bytes CLosOfPhaseCnt;
	T3Bytes	LFPTimeCnt;
	T3Bytes	ALFPTimeCnt;
	T3Bytes	BLFPTimeCnt;
	T3Bytes	CLFPTimeCnt;
	TCSG_DateTimeYMDHmS NLFPSTime;
	TCSG_DateTimeYMDHmS ANLFPSTime;
	TCSG_DateTimeYMDHmS BNLFPSTime;
	TCSG_DateTimeYMDHmS CNLFPSTime;
	TCSG_DateTimeYMDHmS NLFPETime;
	TCSG_DateTimeYMDHmS ANLFPETime;
	TCSG_DateTimeYMDHmS BNLFPETime;
	TCSG_DateTimeYMDHmS CNLFPETime;
}PACK TCSG_E1000030;

typedef struct _e1000031{
	T3Bytes losOfVolCnt;
	T3Bytes ALosOfVolCnt;
	T3Bytes BLosOfVolCnt;
	T3Bytes CLosOfVolCnt;
	T3Bytes	LFVTimeCnt;
	T3Bytes	ALFVTimeCnt;
	T3Bytes	BLFVTimeCnt;
	T3Bytes	CLFVTimeCnt;
	uint32	LosVPosAcEngInc;
	uint32	LosVRevAcEngInc;
	uint32	LosVComBinReacEngInc;
	uint32   LosVCombinReacEngInc;
}PACK TCSG_E1000031;

typedef struct _e1000032{
	T3Bytes losOfCurCnt;
	T3Bytes ALosOfCurCnt;
	T3Bytes BLosOfCurCnt;
	T3Bytes CLosOfCurCnt;
	T3Bytes	LFCTimeCnt;
	T3Bytes	ALFCTimeCnt;
	T3Bytes	BLFCTimeCnt;
	T3Bytes	CLFCTimeCnt;
	uint32	LosCPosAcEngInc;
	uint32	LosCRevAcEngInc;
	uint32	LosCComBinReacEngInc;
	uint32   LosCCombinReacEngInc;
}PACK TCSG_E1000032;

typedef struct _e1009d00{
	uint32					dwDiffSec;			//终端和电表时钟偏差秒数
	uint8					byTimeValid;
	TCSG_DateTimeSmHDMY		T1;					//终端下发抄读电表时钟任务的终端时间
	TCSG_DateTimeSmHDMY		T2;					//终端接收到电表时钟的终端时间
	TCSG_DateTimeSmHDMY		T3;					//电表返回的电表时间
}PACK TCSG_E1009D00;

/******************************************************************************
 * WARNING - WSD 电能表采集问题
 *
 * 0x031000xx（电压合格率统计数据）在终端采集 WSD 电能表时数据可能异常。
 * 该数据通过 mpCSGReadHg_M 从 AIMonSta 读取
 *
 * 影响范围:
 *   0x03100000 - 本月总电压合格率统计数据
 *   0x03100001 - 0x0310000C 上n月电压合格率总统计数据
 ******************************************************************************/
typedef TCSG_E1000010 TCSG_03100000;			//月（WSD电能表采集时数据可能异常，详见上方警告）
typedef TCSG_E1000014 TCSG_E1004014;
typedef TCSG_E1000018 TCSG_E1004018;			
typedef TCSG_E100001A TCSG_E100401A;
typedef TCSG_E100001B TCSG_E100401B;
typedef TCSG_E100001C TCSG_E100401C;
typedef TCSG_E1000030 TCSG_E1004030;
typedef TCSG_E1000031 TCSG_E1004031;
typedef TCSG_E1000032 TCSG_E1004032;
typedef TCSG_E1800101 TCSG_03110101;
typedef TCSG_E1800101 TCSG_03111201;

//新增
typedef struct _e1000033{
	T3Bytes VarTime[11];
}PACK TCSG_E1000033;
typedef TCSG_E1000033 TCSG_E1004033;

typedef struct _DI07000001{
	uint16  temp;
}PACK TCSG_07000001;

typedef struct _DI07000002{
	uint16  humidity;
}PACK TCSG_07000002;

typedef struct _DI07000003{
	T3Bytes  current;
}PACK TCSG_07000003;

typedef struct _DI07000004{
	uint8  statusEx;
}PACK TCSG_07000004;

typedef struct _DI07000005{
	uint8  statusEx;
}PACK TCSG_07000005;

typedef struct _DI07000006{
	uint32  nvale;
}PACK TCSG_07000006;
typedef TCSG_07000006 TCSG_07000007;

typedef struct _TUserLoad{
	uint8 type_no;
	uint32 dd;
	uint16 usetime;
}PACK TUserLoad;

typedef struct _DI06E00001{
    TUserLoad loadarry[6];
}TCSG_06E00001;


typedef struct _DIE1800050Info{
    uint16	mpno;
	uint8	status;
}PACK TCSG_E1800050Info;

typedef struct _DIE1800050{
	TCSG_E1800050Info dxInfo[12];
} TCSG_E1800050;

typedef struct _DIE1800051{
    uint16	yxStatus;
	uint16	ykStatus;
}PACK TCSG_E1800051;

//掉电总次数
typedef struct _DI03110000{
	T3Bytes  current;
}PACK TCSG_03110000;

//掉电总累计时间
typedef struct _DI0311000C{
	T3Bytes  tdTime;
}PACK TCSG_0311000C;

//最近1次停上电时间
typedef struct _DI03110001{
	TCSG_DateTimeYMDHmS  sTime;
	TCSG_DateTimeYMDHmS  eTime;
}PACK TCSG_03110001;

typedef struct _DI03300D00{
	T3Bytes  current;
}PACK TCSG_03300D00;

//最近1次开表盖事件
typedef struct _DI03300D01{
	uint8	buf[60];
}PACK TCSG_03300D01;

//柔性控制参数
#ifdef FUNC_FLEXIBLE_CTRL

typedef struct _DIE1800100{
	uint32  value;
}PACK TCSG_E1800100;//当前负荷监测总加的功率值

#endif

#ifdef FUNC_VPP
typedef struct _DI02250XFF{
	uint16  total;
	uint8	now;
}PACK TCSG_02250XFF;
#endif

typedef struct _DIEEFFFFFF{
    uint8	num;
}PACK TCSG_EEFFFFFF;

typedef struct _KZmodule_info{
	uint8	valid;
    char    szFac[4];
	char    szAssetNum[32];
	char    szModuleType[7];
	char    szSoftVer[4];
	char    szSoftVerTime[6];
	uint8	funcType;
}PACK TKZModuleInfo;

typedef struct _DIEEFFFFFE{
    TKZModuleInfo fun_module[6];
}PACK TCSG_EEFFFFFE;

typedef struct _EFFFFF12{						//测量点有效性标识
	uint16 mp_valid_num;
	uint8 mp_valid_flag[256];
}PACK TCSG_EFFFFF12;

typedef TCSG_EFFFFF12 TCSG_EFFFFF13;			//485测量点有效性标识
typedef TCSG_EFFFFF12 TCSG_EFFFFF14;			//载波测量点有效性标识

typedef uint8 TCSG_EEFFFFFD;					//证书是否存在

typedef struct  
{
	uint8 byLen;
	uint32 dwDI;
}PACK TCSG_EEEEEENN;
#if (MOS_MSVC)
#pragma pack()
#endif
void DealAfn0C(TCSG_FULL_FRAME_AFN_BASE	*pAfnBase);
void MoveNextAfn0C( TCSG_DATA_SHELL_BASE *pShBase, uint32 dwDI );
uint32 GetAfn0CDISize(TCSG_DATA_SHELL_BASE *pShBase, uint32 dwDI );
void MovePreAfn0C( TCSG_DATA_SHELL_BASE *pShBase, uint32 dwDI );
BOOL bDirectGetData(uint16 wMPNo,uint32 *pDIList,uint8 byDINum,uint8 *pOutBuf,uint8 *status);
#endif
