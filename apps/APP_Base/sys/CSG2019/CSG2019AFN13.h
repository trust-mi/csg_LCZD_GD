#ifndef _CSG2019AFN13_H__
#define _CSG2019AFN13_H__

#if (MOS_MSVC)
#pragma pack(1)
#endif

typedef struct _ard1{
	uint8	byAlmStatus;
	TCSG_DateTimeSmHDMY	aTime;
}PACK TAlmHead;

typedef TAlmHead TCSG_ARD1;
//用于声明告警类型的宏
//全都需要重新写
typedef struct __ard2{
	uint32 DD[4];
	uint16  YC_V[9];				//电压数据块
	T3Bytes	YC_C[6];			//电流数据块
	T3Bytes YC_ACPW[4];			//有功功率
	T3Bytes	YC_NGPW[4];			//无功
	uint16  YC_PF[4];				//功率因数
}PACK TCSGArd2;

typedef struct __ard3{
//发生前发生前
	uint32 DD[4];
	uint16  YC_V[9];				//电压数据块
	T3Bytes	YC_C[6];			//电流数据块
	T3Bytes YC_ACPW[4];			//有功功率
	T3Bytes	YC_NGPW[4];			//无功
//发生后
	uint32 _DD[4];
	uint16  _YC_V[9];				//电压数据块
	T3Bytes	_YC_C[6];			//电流数据块
	T3Bytes _YC_ACPW[4];			//有功功率
	T3Bytes	_YC_NGPW[4];			//无功
}PACK TCSGArd3;

typedef struct __ard4{
	uint32 DD[4];				
	uint32 dwLeftDD;
}PACK TCSGArd4;

typedef struct __ard5{
	uint32 DD[4];				
	uint16  wPT;
	uint16  wCT;
//发生前发生后
	uint16  _wPT;
	uint16  _wCT;
}PACK TCSGArd5;

typedef struct __ard6{
	uint32 DD[4];				
	T3Bytes wConstP;
	T3Bytes wConstR;
//发生前发生后
	T3Bytes _wConstP;
	T3Bytes _wConstR;
}PACK TCSGArd6;

typedef struct __ard7{
	uint32 DD[4];				
//发生前
	TCSG_XLFL XL[4];
}PACK TCSGArd7;

typedef struct __ard14{
	uint16	VXB[3];				//A~C电压总谐波含有量
	uint16	IXB[3];				//A~C电流总谐波含有量
	int16	Vbias[3];			//A~C电压偏差最大值
	uint16	Freqbias;
	uint16	wUnbal_Vmax;		
	uint16	Flicker[2];			//长闪、短闪最大值
	uint16	wVdistortion[3];	//电压总畸变最大值
}PACK TCSGArd14;

#define  _ALM_DECLARE(x)			\
typedef struct TCSG_ARD##x{			\
	TAlmHead	almHead	;			\
	TCSGArd##x	ard##x ;			\
}PACK TCSG_ARD##x

#define  ALM_DECLARE(x)				\
typedef struct TCSG_ARD##x{			\
	TAlmHead	almHead	;			\
	TCsgArd##x	ard##x ;			\
}PACK TCSG_ARD##x
									
_ALM_DECLARE(2);								//ARD2
_ALM_DECLARE(3);
_ALM_DECLARE(4);
_ALM_DECLARE(5);
_ALM_DECLARE(6);
_ALM_DECLARE(7);
ALM_DECLARE(8);

typedef struct TCSG_ARD9{
	TAlmHead	almHead	;
	uint8		byBefstatus[0x0f];
	uint8		byAftstatus[0x0f];
}PACK TCSG_ARD9;

typedef struct TCSG_ARD10{
	TAlmHead	almHead	;
	T3Bytes		MonFlow;
}PACK TCSG_ARD10;
typedef struct TCSG_ARD11{
	TAlmHead	almHead	;
	uint8		byOCnt[3];				//开盖次数
	uint32	BefDD[6];					//发生前电量
	uint32	AftDD[6];					//发生后电量
}PACK TCSG_ARD11;
ALM_DECLARE(12);
typedef struct TCSG_ARD13{
	TAlmHead	almHead	;
	TCSG_DateTimeYMDW meterDateTime;
	TCSG_CurTimeHmS meterCurTime;
	TCSG_DateTimeSmHDMY TerDateTime; 
}PACK TCSG_ARD13;

_ALM_DECLARE(14);

typedef struct TCSG_ARD15{
	TAlmHead	almHead	;
	uint8		byAEffecCnt[3];
	uint8		byACTime[3];
	uint8		byBEffecCnt[3];
	uint8		byBCTime[3];
	uint8		byCEffecCnt[3];
	uint8		byCCTime[3];
}PACK TCSG_ARD15;

typedef TCSG_ARD15 TCSG_ARD16;
typedef TCSG_ARD15 TCSG_ARD17;
typedef struct TCSG_ARD18{
	TAlmHead	almHead	;
	uint8		byPraCnt[3];				//编程总次数
}PACK TCSG_ARD18;

typedef struct TCSG_ARD20{
	uint8	byAlmStatus;					//告警状态
	TCSG_DateTimeYMDHMSMs	aTime;			//告警发生时间
	uint8	byType;							//告警类型
	uint16	wDurationpe;					//持续时间
	uint16	wVol;							//电压极值
}PACK TCSG_ARD20;

typedef struct _TCSG_ARD21{				
	TAlmHead	almHead;
	uint8		MPFlag[256];	
}PACK TCSG_ARD21;

typedef struct _TCSG_ARD22{				
	TAlmHead	almHead;
	uint8		byMeterCnt;
	uint8		byConStart;					//循环实体，可变参数
}PACK TCSG_ARD22;

typedef struct _TCSG_ARD27{
	TAlmHead    almHead;
	char szIMEI[20];						//模块IMEI码
	char szICCID[20];						//SIM卡ICCID码
}PACK TCSG_ARD27;							//远程通信模块变更事件

typedef struct _TCSG_ARD28{
	TAlmHead    almHead;
	char szMD5[16];						    //测量点MD5校验
}PACK TCSG_ARD28;	

typedef struct _TCSG_ARD29{
	TAlmHead    almHead;
	uint8       ErrNo;						//安全监测告警
}PACK TCSG_ARD29;

typedef struct _TCSG_ARD30{
	TAlmHead    almHead;
	uint8       almBuf[63*5];			    //模块更换
}PACK TCSG_ARD30;

#ifdef FUNC_CURDROP
typedef struct _TCSG_ARD33{
	TAlmHead    almHead;
	uint8   flag;
	uint16  lastV[3];
	T3Bytes	lastI[3];		
	uint16  V[3];		
	T3Bytes	I[3];			
}PACK TCSG_ARD33;
#else
typedef struct _TCSG_ARD33{
	TAlmHead    almHead;
	uint16		value;
	uint8		install;
}PACK TCSG_ARD33;
#endif

typedef struct _TCSG_ARD34{
	TAlmHead	almHead;
	uint8	byNum;							//新增次数
	TCSG_DateTimeSmHDMY HappenTime;			//停电发生时刻
	TCSG_DateTimeSmHDMY OverTime;			//停电结束时刻
}PACK TCSG_ARD34;

typedef struct _TCSG_ARD36{
	TAlmHead	almHead;
	uint16		wMPNum;						//本次上报节点编号
	uint8		byAddr[6];					//电表地址（倒序）
	uint8		byMAC[6];					//更换后的模块MAC地址
}PACK TCSG_ARD36;

typedef struct{
	uint16	mpno;
	uint8	addr[6];
	uint8	status;
}PACK TCSG_ARD37Info;

typedef struct _TCSG_ARD37{
	TAlmHead	almHead;
	TCSG_ARD37Info	info[12];
}PACK TCSG_ARD37;

typedef struct _TCSG_ARD38{
	TAlmHead	almHead;
	uint16		word;
	uint8		tmp[2];

	T3Bytes		beP[4];	
	T3Bytes		afP[4];	
}PACK TCSG_ARD38;

typedef struct _TCSG_ARD39{
	TAlmHead	almHead;
	uint16	tem;				//温度
	uint8	cpuRate[3];			//CPU使用率
	uint16	mem;
	uint8	flash[3];
	uint8	memUse[3];
	uint8	flashUse[3];
	uint8	runTime[4];
}PACK TCSG_ARD39;

typedef struct _TCSG_ARD40{
	TAlmHead	almHead;
	char name[8];
	char version[8];
	char fatCode[2];
	uint8 cpu[3];
	uint8 status;
	uint8 memory[4];
}PACK TCSG_ARD40;

typedef struct _TCSG_ARD42{
	TAlmHead	almHead;
    uint16 framelen;
}PACK TCSG_ARD42;

typedef struct _TARD43Data{
	uint16 U[3];
	T3Bytes I[3];
	T3Bytes P;
}PACK TARD43Data;

typedef struct TCSG_ARD43{
	uint8	byAlmStatus;					//告警状态
	TCSG_DateTimeYMDHMSMs	aTime;			//告警发生时间
	uint8	byType;							//告警类型
	uint16	wDurationpe;					//持续时间
	uint16	wVol;							//电压极值
	uint16	wBack;							//预留
	TARD43Data OccData;						//事件发生时刻后5秒有效值数据块
	TARD43Data RecData;						//事件结束时刻后5秒有效值数据块
	TARD43Data OccWave[20];					//事件发生时刻前后各5个周波有效值
	TARD43Data RecWave[20];					//事件结束时刻前后各5个周波有效值
}PACK TCSG_ARD43;

#ifdef FUNC_NEW_BD
#if (1) //固定使用老保电结构
typedef struct _TCSG_ARD73{
	TAlmHead	almHead;
	uint8		byNum;
	uint16		wMpNo;
	uint32		dwDatabef;				
	uint32		dwDataaft;
}PACK TCSG_ARD73;
#else
typedef struct _TCSG_ARD73{
	TAlmHead	almHead;
	uint16		wYxData;			//遥信状态数据源
	uint32		dwDatabef;				
	uint32		dwDataaft;
}PACK TCSG_ARD73;
#endif
#endif

typedef struct _TCSG_ARD72{
	TAlmHead	almHead;
	char appId[128];
	uint8 signType;
	uint8 signTime;
	uint8 errMsg;
}PACK TCSG_ARD72;

typedef struct _TCSG_ARD97{				
	TAlmHead	almHead;
	uint16		wNum;
}PACK TCSG_ARD97;

typedef struct _TCSG_ARD99{				
	TAlmHead	almHead;
	uint8		byZoneCnt;
	uint8		byConStart;					//循环实体，可变参数
}PACK TCSG_ARD99;

typedef struct _TCSG_ARD9A{	
	TAlmHead	almHead;
	uint8	num;		//入网电能表个数
	uint8	addr[6];
	uint16	phase;		//相位
	uint8	result;		//结果
	uint8	father[6];	//父节点
	uint32	longitude;	//经度
	uint32	latitude;	//纬度
	T3Bytes	high;		//高度
}PACK TCSG_ARD9A;

//告警数据标识声明宏
#define ALM_DI_DEClAR(x,y)					\
typedef	TCSG_ARD##y		TCSG_E20000##x

ALM_DI_DEClAR(01,2);					//计量装置门开闭
ALM_DI_DEClAR(02,2);					//电流反极性
ALM_DI_DEClAR(03,2);					//电压逆相序
ALM_DI_DEClAR(04,2);					//电流不平衡
ALM_DI_DEClAR(05,2);					//电压不平衡
ALM_DI_DEClAR(06,2);					//零序电流大
ALM_DI_DEClAR(07,2);					//A相二次侧短路
ALM_DI_DEClAR(08,2);					//B相二次侧短路
ALM_DI_DEClAR(09,2);					//C相二次侧短路
ALM_DI_DEClAR(0A,2);					//A相二次侧开路
ALM_DI_DEClAR(0B,2);					//B相二次侧开路
ALM_DI_DEClAR(0C,2);					//C相二次侧开路
ALM_DI_DEClAR(0D,2);					//A相潮流反向
ALM_DI_DEClAR(0E,2);					//B相潮流反向
ALM_DI_DEClAR(0F,2);					//C相潮流反向
ALM_DI_DEClAR(10,2);					//A相电流过流
ALM_DI_DEClAR(11,2);								
ALM_DI_DEClAR(12,2);									
ALM_DI_DEClAR(13,2);					//A相电流失流
ALM_DI_DEClAR(14,2);					
ALM_DI_DEClAR(15,2);
ALM_DI_DEClAR(16,2);					//A相电压失压
ALM_DI_DEClAR(17,2);					
ALM_DI_DEClAR(18,2);
ALM_DI_DEClAR(19,2);					//全失压
ALM_DI_DEClAR(1A,2);					//A相过压
ALM_DI_DEClAR(1B,2);
ALM_DI_DEClAR(1C,2);
ALM_DI_DEClAR(1D,2);					//A相断相
ALM_DI_DEClAR(1E,2);
ALM_DI_DEClAR(1F,2);
ALM_DI_DEClAR(20,14);					//A相电压畸变
ALM_DI_DEClAR(21,14);
ALM_DI_DEClAR(22,14);					
ALM_DI_DEClAR(23,14);					//A相电流畸变									
ALM_DI_DEClAR(24,14);
ALM_DI_DEClAR(25,14);
ALM_DI_DEClAR(26,2);					//无功过补偿
ALM_DI_DEClAR(27,2);					//无功欠补偿
ALM_DI_DEClAR(28,2);					//功率超定值
ALM_DI_DEClAR(29,2);					//负荷过载
ALM_DI_DEClAR(2A,2);					//超合同容量用电
ALM_DI_DEClAR(2B,4);					//剩余电费不足					
ALM_DI_DEClAR(2C,3);					//示度下降
ALM_DI_DEClAR(2D,3);					//电能表飞走
ALM_DI_DEClAR(2E,2);					//电能表停走
ALM_DI_DEClAR(2F,1);					//电能表通讯失败
ALM_DI_DEClAR(30,3);					//差动告警
ALM_DI_DEClAR(31,7);					//最大需量手动复0
ALM_DI_DEClAR(32,1);					//电池电压过低
ALM_DI_DEClAR(33,2);					//终端掉电
ALM_DI_DEClAR(34,2);					//终端上电
ALM_DI_DEClAR(35,2);					//电能表编程时间更改
ALM_DI_DEClAR(36,1);					//电能表时段或费率更改
ALM_DI_DEClAR(37,6);					//电能表脉冲常数更改
ALM_DI_DEClAR(38,5);					//电能表的互感器倍率更改
ALM_DI_DEClAR(39,9);					//遥信变位
ALM_DI_DEClAR(3A,10);					//月通信流量越限制
ALM_DI_DEClAR(3B,12);					//继电器变位
ALM_DI_DEClAR(3C,12);					//电能表拉合闸失败
ALM_DI_DEClAR(3D,21);					//抄表失败
ALM_DI_DEClAR(3E,13);					//电能表时钟异常
ALM_DI_DEClAR(3F,1);					//电能表校时失败
ALM_DI_DEClAR(40,15);					//电能表A、B、C相失压总次数
ALM_DI_DEClAR(41,16);					//电能表A、B、C相失流总次数
ALM_DI_DEClAR(42,17);					//电能表A、B、C相潮流反向总次数
ALM_DI_DEClAR(43,18);					//电能表编程总次数
ALM_DI_DEClAR(44,14);					//A相电压偏差越限
ALM_DI_DEClAR(45,14);
ALM_DI_DEClAR(46,14);			
ALM_DI_DEClAR(47,14);					//频率偏差越限
ALM_DI_DEClAR(48,14);					//A相闪变越限
ALM_DI_DEClAR(49,14);	
ALM_DI_DEClAR(4A,14);	
ALM_DI_DEClAR(4B,14);					//电压不平衡越限
ALM_DI_DEClAR(4C,22);					//发现未知电表
ALM_DI_DEClAR(4D,11);					//表盖扭盒开启告警
ALM_DI_DEClAR(4E,11);					//表盖开启告警
#ifdef FUNC_TWOWAY_INTERACTION
ALM_DI_DEClAR(A1,2);                    //电瓶车充电告警
#else
ALM_DI_DEClAR(A1, 34);					//停电告警
#endif // FUNC_TWOWAY_INTERACTION
ALM_DI_DEClAR(56,33);					//备用电池欠压告警
ALM_DI_DEClAR(58,36);					//电能表载波模块更换告警
ALM_DI_DEClAR(60,29);                   //安全监测告警
ALM_DI_DEClAR(61,28);                   //测量点参数变更
ALM_DI_DEClAR(62,30);                   //模块更换
ALM_DI_DEClAR(64,2);					//计量芯片故障告警
ALM_DI_DEClAR(57,27);					//远程模块更换告警
ALM_DI_DEClAR(70,39);                   //测量点参数变更
ALM_DI_DEClAR(71,40);                   //测量点参数变更
#ifdef FUNC_NEW_BD
ALM_DI_DEClAR(73,73);					//开关状态异常
#endif
ALM_DI_DEClAR(7A, 2);					//电流逆相序
ALM_DI_DEClAR(7B, 2);					//零线电流异常
ALM_DI_DEClAR(81,20);                   //A相电能质量告警
ALM_DI_DEClAR(82,20);                   //B相电能质量告警
ALM_DI_DEClAR(83,20);                   //C相电能质量告警
ALM_DI_DEClAR(84,42);                   //电表管理单元透传上送告警
ALM_DI_DEClAR(85,43);                   //A相暂态电压异常告警
ALM_DI_DEClAR(86,43);                   //B相暂态电压异常告警
ALM_DI_DEClAR(87,43);                   //C相暂态电压异常告警
ALM_DI_DEClAR(A2,33);                   //负荷骤降
ALM_DI_DEClAR(FC,97);					//节点停上电
ALM_DI_DEClAR(FE,99);
ALM_DI_DEClAR(9A,9A);
#if (MOS_MSVC)
#pragma pack()
#endif
void DealAfn13(TCSG_FULL_FRAME_AFN_BASE	*pAfnBase);
uint32 GetAfn13DISize(TCSG_DATA_SHELL_BASE *pShBase, uint32 dwDI );
void MoveNextAfn13( TCSG_DATA_SHELL_BASE *pShBase, uint32 dwDI );
#endif
