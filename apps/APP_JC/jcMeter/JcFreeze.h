/*
	JcFreeze.h
	交采冻结
*/

#ifndef JcFreeze_h
#define JcFreeze_h

//分钟冻结点数
#define MAX_FREEZE_MIN_DEPTH				28800
#define MAX_FREEZE_ATTRIBUTE				26	
// 瞬时
#define MAX_INS_FRZ_DEPTH					3
#define MAX_INSTANT_FREEZE_ATTRIBUTE		(12+4)							// 默认 电能*8个，最大需量及发生时间*2，有功功率无功功率	一共12个
// 分钟
#define MAX_MINUTE_FREEZE_ATTRIBUTE			(12+4)							// 默认 正反向有功,1,2,3,4象限无功总电能，有功需量，无功需量，电压，电流，      有功功率，功率因数 12个
// 小时
#define MAX_HOUR_FRZ_DEPTH					254
#define MAX_HOUR_FREEZE_ATTRIBUTE			(2+1)							// 默认 正反向有功总电能 2个
// 日
#define MAX_DAY_FRZ_DEPTH					62
#define MAX_DAY_FREEZE_ATTRIBUTE			(17+6)							// 默认 正反向有功,组合无功1,2,第1,2,3,4象限无功总，尖峰平谷电能,正反向有功最大需量及发生时间；有功无功功率,ABC电压合格率@@s剩余金额还没加
// 月
#define MAX_MON_FRZ_DEPTH					12
#define MAX_MON_FREEZE_ATTRIBUTE			(20+6)							// 默认 35个电能，  正向反向有功最大需量及发生时间  ，月度用电量，总ABC电压合格率  42个
// 时区表切换
#define MAX_TIME_ZONE_FRZ_DEPTH				2
#define MAX_TIME_ZONE_FREEZE_ATTRIBUTE		(12+4)							// 默认 电能8个	最大需量以及发生时间2个	有功/无功功率2个	   一共12个

// 日时段表切换
#define MAX_TIMETABLE_FRZ_DEPTH				2
#define MAX_DAY_TIMETABLE_FREEZE_ATTRIBUTE	(12+4)							// 默认 电能8个	最大需量以及发生时间2个	有功/无功功率2个	   一共12个

// 结算日冻结
#define MAX_CLOSING_FRZ_DEPTH				12
#define MAX_CLOSING_FREEZE_ATTRIBUTE		(12+4)							// 默认 正反向有功总，尖峰平谷电能 2个

#define MAX_FRZ_FILE_NUM					62

typedef enum{
	//非周期冻结类 eFREEZE_CLOSING固定为第一个
	eFREEZE_CLOSING				=	0,			//结算日冻结
	eFREEZE_TIME_ZONE_CHG,		//时区表切换
	eFREEZE_DAY_TIMETABLE_CHG,	//日时段表切换	
	eFREEZE_INSTANT,			//瞬时冻结		
	//周期冻结类 eFREEZE_HOUR固定为周期冻结的第一个，eFREEZE_MIN固定为最后一个
	eFREEZE_HOUR,				//小时冻结
	eFREEZE_DAY,				//日冻结	
	eFREEZE_MON,				//月冻结	
	eFREEZE_MIN,				//分钟冻结(放在最后面)
	eFREEZE_MAX_NUM,			//冻结的最大种类数量          置1代表第一结算日结算
	eFREEZE_Cross_Mon = eFREEZE_MAX_NUM,	//跨月冻结
}eFreezeType;

typedef enum{
	eDELETE_ATT_BY_OAD,			// 删除指定OAD
	eDELETE_ATT_ALL				// 按照OI删除所有OAD
}eDELETE_ATT_TYPE;

typedef struct TFreezeInfoTab_t{
	uint16		OI;
	uint8		FreezeIndex;
	uint8		MaxAttNum;
	uint32		dwDataLen;
}TFreezeInfoTab; 

typedef struct{
	/* 掉电时间 */
	uint32		poweroff_tim;
	/* 分钟冻结序号*/
	uint32      num_Free;
	/* 预留 */
	uint8		rsv[28];
}tFreezeVarOnFile;

#pragma pack(1)
typedef struct  TFreezePara_t{
    uint16 Cycle;
    uint32 OAD;
    uint16 Depth;
}TFreezePara;

typedef struct TFreezeAttOad_t{
	uint32	Oad;				// OAD  属性标识特征的bit5~bit7有效
	uint16	AttDataLen;			// 此属性对应一个数据的长度,分钟冻结包含时标长度
	uint32	Offset;				// 对分钟冻结，此属性数据首地址相对整个分钟冻结的偏移地址
								// 对于其他冻结，此属性数据在整条冻结里面的偏移地址（包含时标）
}TFreezeAttOad;

#pragma pack()

typedef struct TFreezeAttCycleDepth_t{
	uint16	Cycle;				// 冻结周期 698 long unsigned 为16bit
	uint16	Depth;				// 存储深度 规定深度
	uint32	CRC32;
}TFreezeAttCycleDepth;

typedef struct TFreezeDataInfo_t{
	uint32	RecordNo;			//记录序号(单调递增)	
	uint32	SaveDot;			//冻结数据剩余的冻结个数，修改时间时，在UpdataFreezeTime函数需要修改
	uint32	CRC32;
}TFreezeDataInfo;

typedef struct TFreezeAllInfoRom_t{
	uint8	NumofOad;			//OAD的个数
	uint8	Rsv;
	uint16	AllAttDataLen;		//对分钟冻结没有作用
	uint32	CRC32;
}TFreezeAllInfoRom;

typedef struct TFreezeUpdateTimeFlag_t{
	uint16 	wFreezeFlag;		//修改时间时日月冻结补冻标志
	uint16 	wMinFlag;			//修改时间分钟冻结各属性补冻标志
	uint32	CRC32;
}TFreezeUpdateTimeFlag;

// 属性OAD信息
typedef struct TFreezeAttCycleDepthRom_t{
	TFreezeAttCycleDepth	Freeze[eFREEZE_MIN];				//除分钟冻结外，每种冻结只有一个
	TFreezeAttCycleDepth	Min[MAX_MINUTE_FREEZE_ATTRIBUTE];	//分钟冻结每个属性都有一个
}TFreezeAttCycleDepthRom;

//保存在安全空间里面的关联属性信息，最后8个字节是放CRC的，为避免对齐问题，所以开了8个字节。
//在存储时，不一定是按照最大个数保存，因此crc放在紧跟数据后面，不一定在后8个字节里面
typedef struct TFreezeAttOadRom_t{
	uint8		Closing[sizeof(TFreezeAttOad)*MAX_CLOSING_FREEZE_ATTRIBUTE+8];		
	uint8		TimeZone[sizeof(TFreezeAttOad)*MAX_TIME_ZONE_FREEZE_ATTRIBUTE+8];	
	uint8		DayTimeTab[sizeof(TFreezeAttOad)*MAX_DAY_TIMETABLE_FREEZE_ATTRIBUTE+8];	
	uint8		Instant[sizeof(TFreezeAttOad)*MAX_INSTANT_FREEZE_ATTRIBUTE+8];		
	uint8		Hour[sizeof(TFreezeAttOad)*MAX_HOUR_FREEZE_ATTRIBUTE+8];	
	uint8		Day[sizeof(TFreezeAttOad)*MAX_DAY_FREEZE_ATTRIBUTE+8];	
	uint8		Mon[sizeof(TFreezeAttOad)*MAX_MON_FREEZE_ATTRIBUTE+8];		
	uint8		Min[sizeof(TFreezeAttOad)*MAX_MINUTE_FREEZE_ATTRIBUTE+8];	
}TFreezeAttOadRom;

// 指针
typedef struct TFreezeInfoRom_t
{
	TFreezeDataInfo	DataInfo[eFREEZE_MIN];						//除分钟冻结外，每种冻结有一个RecordNo	
	TFreezeDataInfo	MinDataInfo[MAX_MINUTE_FREEZE_ATTRIBUTE];	//分钟冻结，每个属性有一个RecordNo
	uint32			CRC32;										//给掉电保存分钟冻结指针用，一次写入
}TFreezeInfoRom;

//数据
typedef struct TFreezeEeData_t{
	//将数据放在外置flash中
	uint8	Rsv[1];
}TFreezeEeData;

typedef struct TFreeze_t
{
	TFreezeEeData			EeData;		// 冻结数据
}TFreezeConRom;

typedef struct TFreezeSafe_t{
	TFreezeInfoRom			FreezeInfoRom;						//指针信息
	TFreezeAllInfoRom		FreezeAllInfoRom[eFREEZE_MAX_NUM];	//整条信息
	TFreezeUpdateTimeFlag	FreezeUpdateTimeFlag;				//改时间标志
	TFreezeAttCycleDepthRom	AttCycleDepthRom;					//周期 深度
	TFreezeAttOadRom		AttOadRom;							// OAD信息
}TFreezeSafeRom;

typedef struct TFreezeAddrLen_t{
	uint16	wAllInfoAddr;
	uint16	wDataInfoEeAddr;
	uint32	dwAttOadEeAddr;
	uint32	dwAttCycleDepthEeAddr;
	uint32	dwDataAddr;                 //数据存储地址，第三存储空间
}TFreezeAddrLen;

typedef struct TFreezeData_t{
	//.TDLT698RecordPara 		*pDLT698RecordPara;
	TFreezeAttOad			*pAttOad;
	TFreezeAttCycleDepth	*pAttCycleDepth;
	TFreezeDataInfo			*pDataInfo;
	TFreezeAddrLen			*pFreezeAddrLen;
	TFreezeAllInfoRom		*pAllInfo;
	uint8					*pBuf;
	uint32					*pTime;
	uint8					MinAttOadIndex;     //要读分钟冻结对应的第几个属性
	uint8					Tag;
	uint8					FreezeIndex;
	uint16					Len;
	uint32					SearchTime;         // [out] 找到的时间
	uint32					RecordNo;           // [out] 找到的序号
}TFreezeData; 

typedef struct _TFrzBackUnit{	
	uint32 dwDI;
	uint16 wLen;
	uint16 wCRC;
	uint8 Buf[256];														//普通电能单费率长度5字节
																		//精确电能单费率长度9字节 
																		//最大需量单费率长度15字节
}TFrzBackUnit;

typedef struct _TFrzBackData{
	uint32 dwImagicB;
	uint32 dwMain;
	uint32 dwFrzTime;
	TFrzBackUnit tFrzUnit[48];											//目前共使用了29个
	uint32 dwImagicE;
}TFrzBackData;

typedef struct _TFrzBack{
	BYTE byFlag;														//更新标志
	TFrzBackData tFrzBackData;
}TFrzBack;
//-----------------------------------------------
//函数功能: 添加冻结关联对象属性
//
//参数: 
//	OI[in]:		0x5000~0x500B,0x5011 冻结类的对象标识OI  
//	pOad[in]:	指向OAD Buffer的指针  2字节冻结周期+4字节OAD+2字节存储深度                    
//  OadNum[in]: 批量添加OAD的个数
//                    
//返回值:	TRUE   正确
//			FALSE  错误
//
//备注:   添加删除所有数据
//-----------------------------------------------
BOOL api_AddFreezeAttribue( uint16 OI, uint8 *pOad ,uint8 OadNum );

//-----------------------------------------------
//函数功能: 删除冻结关联对象属性
//
//参数: 
//	OI[in]:	0x5000~0x500B,0x5011 冻结类的对象标识OI
//  
//	Type[in]:	eDELETE_ATT_TYPE
//  
//	pOad[in]:	要删除的OAD,属性标识及特征的bit5~bit7代表各类冻结的冻结方案
//                    
//返回值:	TRUE   正确
//			FALSE  错误
//
//备注:   删掉一个OAD，所有的重新计，重新分配EEP空间
//-----------------------------------------------
BOOL api_DeleteFreezeAttribue( uint16 OI, uint8 Type, uint8 *pOad );

//-----------------------------------------------
//函数功能: 设置冻结关联对象属性
//
//参数: 
//	FreezeOI[in]:	0x5000~0x500B,0x5011 冻结类的对象标识OI
//  
//  OadType[in]:
//			0 ~ 代表所有的OAD
//			N ~ 属性列表里的第N个OAD
//	
//  pOad[in]:  指向OAD Buffer的指针  2字节冻结周期+4字节OAD+2字节存储深度
//                
//  OadNum[in]:	OAD的个数
//
//  返回值:	TRUE   正确
//			FALSE  错误
//
//备注:	所有的重新计，重新分配EEP空间
//-----------------------------------------------
BOOL api_WriteFreezeAttribue( uint16 FreezeOI, uint8 OadType, uint8 *pOad, uint16 OadNum );

//-----------------------------------------------
//函数功能: 读冻结关联对象属性
//
//参数: 
//	Type[in]:	0x5000~0x500B,0x5011 冻结类的对象标识OI
//                 
//  No[in]:	0   读所有方案的所有OAD	
//			1~N 从8个方案里读第No个OAD	
//                
//  Len[in]:规约层传来数据长度，超过此长度返回FALSE	
//
//  pBuf[out]: 返回数据的指针
//				按照冻结周期，OAD，存储深度顺序返回，每个uint32，总共3*4字节
//
//  返回值:	
//    值为0x8000 ：代表出现错误（ OI不支持，读取Epprom错误等问题）
//    值为0x0000 ：代表buf长度不够
//    其他:     正常数据长度( 在个数为0时，添加1字节的0 返回长度为1)
//
//备注: 
//-----------------------------------------------
uint16 api_ReadFreezeAttribute( uint16 Type, uint8 No, uint16 Len, uint8 *pBuf );


//-----------------------------------------------
//函数功能: 清冻结数据
//
//参数: 
//
//                    
//返回值:	TRUE   正确
//			FALSE  错误设置
//
//备注:   
//-----------------------------------------------
void api_ClrFreezeData( void );

//-----------------------------------------------
//函数功能: 冻结任务
//
//参数: 
//	无
//                    
//返回值:
//	无
//
//备注:   大循环调用
//-----------------------------------------------
void api_FreezeTask( void );

//-----------------------------------------------
//函数功能: 读冻结记录
//
//参数: 
//	Tag[in]:	0 不加Tag 
//				1 加Tag
//                
//	pDLT698RecordPara[in]: 读取冻结的参数结构体
//                
//  Len[in]：输入的buf长度 用来判断buf长度是否够用
//                
//  pBuf[out]: 返回数据的指针，有的传数据，没有的补0
//				
//	
//  返回值:	bit15位置1 代表冻结无此类型 置0代表数据能正确返回； 
//			bit0~bit14 代表返回的冻结数据长度
//
//备注:	
//-----------------------------------------------
//uint16 api_ReadFreezeRecord( uint8 Tag, TDLT698RecordPara *pDLT698RecordPara, uint16 Len, uint8 *pBuf );

//-----------------------------------------------
//函数功能: 冻结上电处理
//
//参数: 
//	无
//	
//  返回值:	
//  无
//
//备注:	 
//-----------------------------------------------
void api_PowerUpFreeze( void );

//-----------------------------------------------
//函数功能: 冻结掉电处理
//
//参数: 
//	无
//	
//  返回值:	
//  无
//
//备注:	 
//-----------------------------------------------
void api_PowerDownFreeze( void );

//-----------------------------------------------
//函数功能: 初始化冻结参数
//
//参数: 
//	无
//	
//  返回值:	
//  无
//
//备注:	  初始化调用
//-----------------------------------------------
void api_FactoryInitFreeze( void );

//-----------------------------------------------
//函数功能: 更新冻结判断用的时间,并更新RecordNo
//
//参数: InOldRelativeMin[in]:修改时间之前的相对时间
//                    
//返回值:
//	无
//
//备注:只处理分钟冻结
//-----------------------------------------------
void api_UpdateFreezeTime( uint32 InOldRelativeMin );

/*	外部调用函数,置冻结标志位 */
BOOL api_SetFreezeFlag( uint16 OI, uint16 Delay );

void Hook_Save_FreezeVar_Dat(void);

/*	同步数据中心事件参数到RAM上 */
void Sync_dbCenter_Freeze_Para_To_RAM(uint32 dwOad);

/*	上电冻结初始化  */
void PowerUp_Freeze(void);

void jcFreezeDaemon(void);

BOOL WriteRecordData(uint16 mpno,uint32 dataid,uint32 frztime,uint8 *pBuf,uint16 wlen);

void Hook_Save_Stat_Dat(void);

void PowerUp_Stat_Dat(void);

BOOL GetNormalData(uint16 wNo,uint8 byAFN,uint32 dwDI,uint8 *pData,uint16 wLen);

BOOL WriteNormalData(uint16 wNo,uint8 byAFN,uint32 dwDI,uint8 *pData,uint16 wLen);

void UpDateFrzBackData(uint32 dwMain,uint32 dwDI,uint32 dwFrzTime,uint16 wLen,uint8 *pBuf);

void UpDateFrzBackFile(uint32 dwMain,uint32 dwFrzTime);

uint16 GetFrzBackData(uint32 dwMain,uint32 dwDI,uint32 dwFrzTime,uint8 *pBuf,uint16 wMax);

int CompareTime(const void *pSrc,const void *pDes);

void FrzFileManager(char *pPath,uint16 wMax);
void ClearFrzFile(void);
BOOL GetLastFrzTime(char *pPath,uint32 *pFrzTime);
#endif

