#ifndef _SYSEVENT_H_
#define _SYSEVENT_H_
#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif
#include "__def.h"
#define MAX_ERD1_BUF_SIZE			512

//南网规约告警
typedef struct _TCsgArd1{
	uint8	byReserve;			//保留状态	
}TCsgArd1;

typedef struct _TCsgArd2{
	uint32	DD[4];				//总电度
	int32	YC[18];				//18个遥测数据	
}TCsgArd2;

typedef struct _TCsgArd3{
	uint32	DDbef[4];			//总电度
	int32	YCbef[18];			//18个遥测数据	
	uint32	DDaft[4];			//总电度
	int32	YCaft[18];			//18个遥测数据	
}TCsgArd3;

typedef struct _TCsgArd4{
	uint32	DD[4];				//总电度
	uint32	dwLeftDD;
}TCsgArd4;

typedef struct _TCsgArd5{
	uint32	DD[4];				//总电度
	uint16	PTbef;				//发生前PT	
	uint16	CTbef;				
	
	uint16	PTaft;				//发生后PT		
	uint16	CTaft;				
}TCsgArd5;

typedef struct _TCsgArd6{
	uint32	DD[4];				//总电度
	uint32	AConstbef;			//电表常数	
	uint32	RConstbef;				
	
	uint32	AConstaft;			//电表常数	
	uint32	RConstaft;				
}TCsgArd6;

typedef struct _TCsgArd7{
	uint32	DD[4];				//总电度
	TXL2	XL[4];				//需量
}TCsgArd7;

typedef struct _TCsgArd8{
	uint16	oldStatus[7];		//老的状态字
	uint16	newStatus[7];		//新的状态字
}TCsgArd8;

typedef struct _TCsgArd9{
	uint32	valid;				//有效状态
	uint32	dwOldYX;			//老的遥信状态
	uint32	dwNewStatus;		//新的遥信状态
}TCsgArd9;

typedef struct _TCsgArd10{
	uint32	dwMonFlow;			//月流量
}TCsgArd10;

typedef struct _TCsgArd11{
	uint32	dwNum;
	uint32	DDbef[6];				//电量
	uint32	DDaft[6];				//电量
}TCsgArd11;

typedef struct _TCsgArd12{
	uint16	wStatus;			//电表运行状态字	
}TCsgArd12;

typedef struct _TCsgArd13{
	uint32	dwMetTime;			//电表时间
	uint32	dwSysTime;			//终端时间
}TCsgArd13;

typedef struct _TCsgArd14{
	uint32	VXB[3];				//A~C电压总谐波含有量
	uint32	IXB[3];				//A~C电流总谐波含有量
	int16	Vbias[3];			//A~C电压偏差最大值
	uint16	Freqbias;
	uint16	wUnbal_Vmax;		
	uint16	Flicker[2];			//长闪、短闪最大值
	uint16	wVdistortion[3];	//电压总畸变最大值
}TCsgArd14;

typedef struct _TCsgArd15{
	uint16	Num[3];				//次数
	uint32	staTime[3];			//累积时间 
}TCsgArd15;

typedef TCsgArd15 TCsgArd16;

typedef TCsgArd15 TCsgArd17;

typedef struct _TCsgArd18{
	uint32	dwNum;				//次数
}TCsgArd18;

typedef struct _TCsgArd19{
	uint32	DD[4];				//总电度 
}TCsgArd19;

typedef struct _TCsgArd20{
	uint8	byType;				//事件类型
	uint16	wDurationpe;		//持续时间
	uint16	wVol;				//电压极值
}TCsgArd20;

typedef struct _TCsgArd21{
	uint16	wStartNo;			//起始序号
	uint8	MPFlag[100];		//测量点标识
}TCsgArd21;

typedef struct _TSMeter{
	uint8	Addr[6];			//电表地址
	uint8	byPhase;			//相序
	uint8	byProtocol;			//协议
}TSMeter;

typedef struct _TCsgArd22{		
	uint8	byNum;				//未知电表块数
	TSMeter	SMeter[20];
}TCsgArd22;

typedef struct _TCsgArd23{
	uint8	buf[4+4*32*2];		
}TCsgArd23;

typedef struct _TCsgArd27{
	char szIMEI[20];			//模块IMEI码
	char szICCID[20];			//SIM卡ICCID码
}TCsgArd27;

typedef struct _TCsgArd28{
	char szMD5[16];			   //测量点参数MD5校验码
}TCsgArd28;

typedef struct _TCsgArd29{
	uint8 ErrNo;			   //安全监测告警
}TCsgArd29;

typedef struct _MODULE_SLOT_T2{
    char    szFac[4];
	char    szAssetNum[32];
	char    szModuleType[7];
	char    szSoftVer[4];
	char    szSoftVerTime[6];
	char    szHardVer[4];
	char    szHardVerTime[6];
}PACK MODULE_SLOT_T2;

typedef struct _TCsgArd30{
	MODULE_SLOT_T2 moduleInfo[5];		//功能模块信息
}TCsgArd30;

#ifdef FUNC_CURDROP
typedef struct _TCsgArd33{
	uint8 flag;
	int32 data[12];
}TCsgArd33;
#else
typedef struct _TCsgArd33{
	uint16	wVal;					//备用电池电压
	uint8	byInstall;              //是否安装
}TCsgArd33;
#endif

typedef struct _TCsgArd34{
	uint8	byNum;				//新增停电次数
	uint32	dwHappenTime;		//(上1次)停电发生时刻
	uint32	dwOverTime;			//(上1次)停电结束时刻
}TCsgArd34;

typedef struct _TCsgArd36{
	uint16	wMPNum;				//节点编号
	uint8	byAddr[6];			//电表地址（倒序）
	uint8	byMAC[6];			//更换后的模块MAC地址
}TCsgArd36;

typedef struct{
	uint16	mpno;
	uint8	addr[6];
	uint8	status;
}TCsgDxjcInfo;

typedef struct _TCsgArd37{
	TCsgDxjcInfo	info[12];
}TCsgArd37;

typedef struct _TCsgArd38{
	uint16	word;				//电能表运行状态字3
	uint8	tmp[2];
	int32	YCbef[4];			//发生前有功功率	
	int32	YCaft[4];			//发生后有功功率
}TCsgArd38;

typedef struct _TCsgArd39{
	uint16	tem;				//温度
	uint8	cpuRate[3];			//CPU使用率
	uint16	mem;
	uint8	flash[3];
	uint8	memUse[3];
	uint8	flashUse[3];
	uint8	runTime[4];
}TCsgArd39;

typedef struct _TCsgArd40{
	char name[8];
	char version[8];
	char fatCode[2];
	uint8 cpu[3];
	uint8 status;
	uint8 memory[4];
}TCsgArd40;

typedef struct _TFaultData{
	uint16 U[3];
	int I[3];
	int P;
}TFaultData;

typedef struct _TCsgArd42{ //电表管理单元透传上送告警
	uint16	wFrameLen;   //报文长度
	uint8   Buf[1800];
}TCsgArd42;

typedef struct _TCsgArd43{
	uint8	byType;				//事件类型
	uint16	wDurationpe;		//持续时间
	uint16	wVol;				//电压极值
	uint16	wBack;				//预留
	TFaultData OccData;			//发生时刻后5秒有效值
	TFaultData RecData;			//结束时刻后5秒有效值
	TFaultData OccWave[20];		//发生时刻前、后各5个周波有效值
	TFaultData RecWave[20];		//结束时刻前、后各5个周波有效值
}TCsgArd43;

#ifdef FUNC_NEW_BD
#if (1) //固定使用老保电结构
typedef struct _TCsgArd73{
	uint8	byNum;
	uint16	wMpNo;
	uint32  dwDatabef;				
	uint32  dwDataaft;
}TCsgArd73;
#else
typedef struct _TCsgArd73{
	uint16	wYxData;			//遥信状态数据源
	uint32  dwDatabef;				
	uint32  dwDataaft;
}TCsgArd73;
#endif
#endif

typedef struct _TCsgArd72{
	char	appId[128];			//appId
	uint8	signType;			//app验签类型
	uint8	signTime;			//app验签时刻
	uint8	errMsg;				//告警类型内容
}TCsgArd72;

typedef struct _TSZone{
	uint16	wZoneMPNo;			//第N块跨台区测量点号
	uint8	MaterAddr[6];		//电表地址
	uint8	DcuAddr[6];			//电表所属集中器地址
	uint8	byTime[6];			//发生时间
}TZone;
#if (MOS_MSVC)
#pragma pack(1)
#endif
typedef struct _TTdInfo{
	uint16 wMpNo;
	uint8 addr[6];
	uint8 bySec;
	uint8 byMin;
	uint8 byHour;
	uint8 byDay;
	uint8 byMon;
	uint8 byYear;
	uint8 type;
}PACK TTdInfo;
#if (MOS_MSVC)
#pragma pack()
#endif
typedef struct _TCsgArd97       {
	uint16 wNum;
	TTdInfo Data[32];
}TCsgArd97;

typedef struct _TCsgArd99       {
	uint8	byNum;				//跨台区电表块数
	TZone	Zone[10];//MAX_OVERPLATNUM
}TCsgArd99;

typedef struct _TCsgArd9A{
	uint8	num;		//入网电能表个数
	uint8	addr[6];
	uint16	phase;		//相位
	uint8	result;		//结果
	uint8	father[6];	//父节点
	uint32	longitude;	//经度
	uint32	latitude;	//纬度
	uint32	high;		//高度
}TCsgArd9A;

//告警数据
typedef union _UCsgAlm{
	TCsgArd1	Ard1;
	TCsgArd2	Ard2;
	TCsgArd3	Ard3;
	TCsgArd4	Ard4;
	TCsgArd5	Ard5;
	TCsgArd6	Ard6;
	TCsgArd7	Ard7;
	TCsgArd8	Ard8;
	TCsgArd9	Ard9;
	TCsgArd10	Ard10;
	TCsgArd11	Ard11;
	TCsgArd12	Ard12;
	TCsgArd13	Ard13;
	TCsgArd14	Ard14;
	TCsgArd15	Ard15;
	TCsgArd16	Ard16;
	TCsgArd17	Ard17;
	TCsgArd18	Ard18;
	TCsgArd19	Ard19;
	TCsgArd20	Ard20;
	TCsgArd21	Ard21;
	TCsgArd22	Ard22;
	TCsgArd23	Ard23;
	TCsgArd27	Ard27;
	TCsgArd28   Ard28;
	TCsgArd29   Ard29;
	TCsgArd30   Ard30;
	TCsgArd33   Ard33;
	TCsgArd34	Ard34;
	TCsgArd36	Ard36;
	TCsgArd37	Ard37;
	TCsgArd38	Ard38;
	TCsgArd39	Ard39;
	TCsgArd40	Ard40;
	TCsgArd42   Ard42;
	TCsgArd43	Ard43;
#ifdef FUNC_NEW_BD
	TCsgArd73	Ard73;
#endif
	TCsgArd72	Ard72;
	TCsgArd97	Ard97;
	TCsgArd99	Ard99;
	TCsgArd9A	Ard9A;
}UCsgAlmArd;

typedef struct _TCsgAlmHead{
	uint8		byType;
	uint8		byStatus;			//告警状态	
	uint16		wMPNo;			
	union
	{
		uint32	dwTime;				//告警发生时间(相对于2000年的秒数)
		uint64	nTimeMs;			//告警发生时间(相对于2000年的毫秒数)
	};
	uint8		byAlmNo;			//告警号
}TCsgAlmHead;

typedef struct _TCsgAlm{
	TCsgAlmHead Head;
	UCsgAlmArd	Ard;
}TCsgAlm;

typedef struct _LastProgInfo{
	uint8 byIndex;					//编程DI下标
	uint8 byLastIndex;				//上次发送的编程DI
	uint8 byJuge;					//判断次数用于不回时控制重发
	uint8 byCurSize;				//当前BUF大小
	uint8 byDICount;				//编程标志个数
	uint16 wMPNo;					//当前测量点号
	uint32 dwTime;					//发生时间
	uint32 DISets[10];				//各个DI
	uint8 buf[MAX_ERD1_BUF_SIZE];	//用于盛放DI及其内容
}TLastProgInfo;

//南网事件接口
typedef struct _TCsgERD1{
	uint8		byComType;			//信道类型
	uint8		byDINum;
	uint8		byBufLen;
	uint32		dwTime;
	uint32		dwDI[10];			//用于显示
	uint8		dataLen[10];		//用于显示
	uint8		Buf[MAX_ERD1_BUF_SIZE];
}TCsgERD1;

typedef struct _TCsgERD2{
	uint32		dwTime;
}TCsgERD2;

typedef struct _TCsgERD3{
	uint32		dwSTime;
	uint32		dwETime;
	uint32		DD[4];
}TCsgERD3;

typedef struct _TCsgERD4{
	uint32		dwStopTime;
	uint32		dwUpTime;
}TCsgERD4;

typedef struct _TCsgERD5{
	uint32		dwSTime;
	uint32		dwETime;
	uint32		YC[8];
}TCsgERD5;

typedef struct _TCsgERD6{
	uint32		dwTime;				//控制时间
	uint8		byCtrlType;			//控制类型
	uint32		DD[2];
}TCsgERD6;

typedef struct _TCsgERD7{
	uint32		dwTime;
	uint8		pw[16];				//消息验证码
	uint8		msa;				//主站地址
}TCsgERD7;

typedef struct _TCsgERD8{
	uint32		dwTime;
	uint8		byDINum;
	uint32		DI[32];	
}TCsgERD8;

typedef struct _TCsgERD9{
	uint32		dwTime;
	uint32		DD[2];
}TCsgERD9;

typedef struct _TCsgERD10{
	uint32		dwSTime;
	uint32		dwETime;
	uint32		DD[4];
}TCsgERD10;

typedef struct _TCsgERD11{
	uint32		dwSTime;
	uint32		dwETime;
	uint8		bySta;
	uint32		DD[4];
}TCsgERD11;

typedef struct _TCsgERD12{
	uint32		dwSTime;
	uint32		dwETime;
	uint32		DD[2];
}TCsgERD12;

typedef struct _TCsgERD13{
	uint32		dwTime;
}TCsgERD13;

typedef struct _TCsgERD14{
	uint32		dwTime;
	uint8		type;
}TCsgERD14;

typedef struct _TCsgERD15{
	uint32		dwTime;
	uint8		slot;
	MODULE_SLOT_T2	before;
	MODULE_SLOT_T2	after;
}TCsgERD15;

#ifdef FUNC_NEW_BD
typedef struct _TCsgERD16{
	uint32		dwTime;
}TCsgERD16;

typedef struct _TCsgERD17{
	uint32		dwSTime;
	uint32		dwETime;
}TCsgERD17;
#endif

typedef struct _TCsgERD18{
	uint32		dwTime;
	uint8 		mode;
	uint32 		di;
	uint16 		actPwrPct[12];
	uint8 		result;
}TCsgERD18;

typedef struct _TCsgERD99{
	uint32		dwSTime;
	uint32		dwETime;
	uint32		DD[6];
}TCsgERD99;

typedef union _UCsgEvent2{
	TCsgERD1	ERD1;
	TCsgERD2	ERD2;
	TCsgERD3	ERD3;
	TCsgERD4	ERD4;
	TCsgERD5	ERD5;
	TCsgERD6	ERD6;
	TCsgERD7	ERD7;
	TCsgERD8	ERD8;
	TCsgERD9	ERD9;
	TCsgERD10	ERD10;
	TCsgERD11	ERD11;
	TCsgERD12	ERD12;
	TCsgERD13	ERD13;
	TCsgERD14	ERD14;
	TCsgERD15	ERD15;
#ifdef FUNC_NEW_BD
	TCsgERD16	ERD16;
	TCsgERD17	ERD17;
#endif
	TCsgERD18	ERD18;
	TCsgERD99	ERD99;
}UCsgEvent2;

typedef struct _TCsgEvtHead{
	uint16		wMPNo;	
	uint8		byType;    /* 类型，对应ERD1、ERD2、ERD3... */
	uint8       byEventNo; /* 事件号，对应数据标识最后一个字节 */
	uint32		dwTime;
}TCsgEvtHead;

typedef struct _TCsgEvent{
	uint16		wMPNo;	
	uint8		byType;
	uint8       byEventNo;
	uint32		dwTime;
	UCsgEvent2	ERD;
}TCsgEvent;

void InitAlm(void);
void almSave(void);

//uint16 GetEventNum(uint8 byType);
uint8 GetEventEC(uint8 byType);
//BOOL ReadEvent(uint8 byType, TGBEvent2 *pEvent, uint8 *byRPtr);
//BOOL ReadHisEvent(uint8 byType,uint8 byRPtr,TGBEvent2 *pEvent);
//void ReadLastEventInfo(uint8 byType,uint8 byNo,uint8 *pbyERC,TTime *pTime);
//void ReadLastEvent(uint8 *pbyERC,TTime *pTime);
void ReadEventRecInfo(uint8 *pBuf);
void csg_WriteEvent(uint16 wEventNo,uint32 dwFlag,uint32 *pData,uint8 byDataCnt);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif

#endif
