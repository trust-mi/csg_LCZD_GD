#ifndef _DLMS_H_
#define _DLMS_H_
#include "gy.h"
#include "userdb.h"

#define MAX_TX_SIZE   100	//最大发送帧长
#define MAX_RX_SIZE   512	//最大接收帧长
#define MIN_RX_SIZE   12	//最小接收帧长
#define	COSEM_FLAG	  0x7E	//标志字

//负荷曲线寄存器地址
#define   LOAD_DD_AP     0
#define   LOAD_DD_AR     1
#define   LOAD_DD_RP     2
#define   LOAD_DD_RR     3
#define   LOAD_DD_Q1     4
#define   LOAD_DD_Q2     5
#define   LOAD_DD_Q3     6
#define   LOAD_DD_Q4     7
#define   LOAD_YC_UA     8
#define   LOAD_YC_UB     9
#define   LOAD_YC_UC     10
#define   LOAD_YC_IA     11
#define   LOAD_YC_IB     12
#define   LOAD_YC_IC     13
#define   LOAD_YC_P      14
#define   LOAD_YC_Q      15
#define   LOAD_YC_F      16
#define   LOAD_TIME      17
#define   LOAD_NOVLAUE   0xFF

typedef struct _TRegCfg{
	uint8  byInUse;	//使用标志
	uint16 wSN;		//短名(物理地址)
}TRegCfg;

typedef struct _TDataCfg{
	BOOL   havecfg;  //配置已存在标志
	TRegCfg RegCfg[100]; //寄存器配置
	/***************************************\
	| 寄存器配置：							|
	|	00-19:正反有无功电量配置			|
	|	20-39:四象限无功电量配置			|
	|	40-45:三相电压、电流配置			|
	|	46-48:有功无功功率、功率因数配置	|
	|	49-50:正向有功需量及需量时间配置	|
	|	51-52:反向有功需量及需量时间配置    |
	|   53-54:正向无功需量及需量时间配置    |
	|   55-56:反向无功需量及需量时间配置    |
	|	57-61:事项数/事项/曲线/存储值/时钟	|
	|	62-65:正反向有无功总谐波电量        |
	|	66-69:有无功/总电压/总电流谐波失真	|
	\***************************************/
	uint8 byUnit[8]; //量程
	uint8 byUnitValid[8];//量程有效性,有时会读不到正常量程
	uint8 byCurveGap;//曲线间隔
	uint32 curvetab[50];//曲线通道配置
}TDataCfg;

#pragma pack(1)
typedef struct _TMDlmsFmRx{
	uint8    bySFlag;	 //起始符
	uint8    byLen[2];   //命令格式及长度
	uint8    byDesAddr;	 //目的地址
	uint8    bySrcAddr[4];//源地址(前两位固定格式，后两位表地址)
	uint8    byCtrl;      //控制字
	uint8    byHCS[2];    //校验
	uint8    byData[MAX_RX_SIZE];
}TMDlmsFmRx;
#pragma pack()

typedef struct _TOad_tab{
	uint32 oadd;	
	uint32 dataID;	
}TOad_tab;

typedef struct _TFramApp{
	uint8 *pTxBuff;
	uint16 wBufLen;
	uint8  byCtrl;
}TFramApp;

typedef struct _TXL{
	uint32 xlValue;
	TTime  xlTime;
}TXL;

typedef struct _TMDLMS{	
	uint8	byStep;
	BOOL    bLoadCfg; //读配置
	uint8	byReqNext;//是否需要请求下一帧
	BOOL    byFirst;
	uint16  wBaseAddr;
	uint8   by_RRR_Seq;  //接收帧序号
	uint8   by_SSS_Seq;  //发送帧序号
	uint16	wRxOKSeq;	//最近一次接收Ok帧序号
	uint16	wRxLinkSeq;	//最近一次接收Ok帧序号	
	uint16	wRxAppPtr;
	uint16	wRxAppRPtr;
	uint8	AppRxBuf[MAX_RX_SIZE];
	uint8	ReqDataType;//请求数据类型
	
	uint8	byProfileStep;
	uint16	wRecCounter;//已接收个数
	uint16	wRecTotal; //配置表内数据项总个数
	uint8   byCurveNum;//曲线通道数
	TXL		XL;
	uint32  txOAD;//请求的oad
	uint64  tempData[5];
	uint8   byExpectNum;//期望数据项个数
	uint8   byRealNum;//实际的数据项个数
	uint32  DayDITab[50];//日冻结对象
	uint8   byDayNum;//日冻结数据项个数
}TMDLMS;

enum{
	MSF_LINK  = 0,	  			//链路层连接
	MSF_APP   = 21,				//应用层连接
	MSF_AP0,					//正向有功电能(总)
	MSF_AP1,					//正向有功电能(费率1)
	MSF_AP2,					//正向有功电能(费率2)
	MSF_AP3,          			//正向有功电能(费率3)
	MSF_AP4,          			//正向有功电能(费率4)
	MSF_AR0,          			//反向有功电能(总)
	MSF_AR1,          			//反向有功电能(费率1)
	MSF_AR2,          			//反向有功电能(费率2)
	MSF_AR3,          			//反向有功电能(费率3)
	MSF_AR4,          			//反向有功电能(费率4)
	MSF_RP0,          			//正向无功电能(总)
	MSF_RP1,		  			//正向无功电能(费率1)
	MSF_RP2,		  			//正向无功电能(费率2)
	MSF_RP3,		  			//正向无功电能(费率3)
	MSF_RP4,		  			//正向无功电能(费率4)
	MSF_RR0,          			//反向无功电能(总)
	MSF_RR1,		  			//反向无功电能(费率1)
	MSF_RR2,		  			//反向无功电能(费率2)
	MSF_RR3,		  			//反向无功电能(费率3)
	MSF_RR4,		  			//反向无功电能(费率4)
	MSF_R10,          			//1象限无功电能(总)
	MSF_R11,		  			//1象限无功电能(费率1)
	MSF_R12,		  			//1象限无功电能(费率2)
	MSF_R13,		  			//1象限无功电能(费率3)
	MSF_R14,		  			//1象限无功电能(费率4)
	MSF_R20,          			//2象限无功电能(总)
	MSF_R21,		  			//2象限无功电能(费率1)
	MSF_R22,		  			//2象限无功电能(费率2)
	MSF_R23,		  			//2象限无功电能(费率3)
	MSF_R24,		  			//2象限无功电能(费率4)
	MSF_R30,          			//3象限无功电能(总)
	MSF_R31,		  			//3象限无功电能(费率1)
	MSF_R32,		  			//3象限无功电能(费率2)
	MSF_R33,					//3象限无功电能(费率3)
	MSF_R34,		  			//3象限无功电能(费率4)
	MSF_R40,          			//4象限无功电能(总)
	MSF_R41,		  			//4象限无功电能(费率1)
	MSF_R42,		  			//4象限无功电能(费率2)
	MSF_R43,		  			//4象限无功电能(费率3)
	MSF_R44,		  			//4象限无功电能(费率4)
	MSF_VA,           			//A相电压  ---62
	MSF_VB,           			//B相电压
	MSF_VC,           			//C相电压
	MSF_CA,           			//A相电流  ---65
	MSF_CB,           			//B相电流
	MSF_CC,           			//C相电流
	MSF_PA,           			//有功功率 ----68
//	MSF_PAA,           			//A有功功率
//	MSF_PAB,           			//B有功功率
//	MSF_PAC,           			//C有功功率
	MSF_PR,           			//无功功率
//	MSF_PRA,           			//A无功功率
//	MSF_PRB,           			//B无功功率
//	MSF_PRC,           			//C无功功率
	MSF_PE,           			//功率因数
//	MSF_PEA,           			//A功率因数
//	MSF_PEB,           			//B功率因数
//	MSF_PEC,           			//C功率因数
	MSF_AP0XL,        			//正向有功需量总  71
	MSF_AP0XLTM,	  			//正向有功需量总时间
	MSF_AR0XL,		  			//反向有功需量总
	MSF_AR0XLTM,	  			//反向有功需量总时间
	MSF_RP0XL,        			//正向无功需量总
	MSF_RP0XLTM,	  			//正向无功需量总时间
	MSF_RR0XL,		  			//反向无功需量总
	MSF_RR0XLTM,	  			//反向无功需量总时间
//	MSF_THD_1,        			//正向有功总谐波电量
//	MSF_THD_2,        			//反向有功总谐波电量
//	MSF_THD_3,        			//正向无功总谐波电量
//	MSF_THD_4,        			//反向无功总谐波电量
//	MSF_THD_5,        			//正向有功总谐波失真
//	MSF_THD_6,        			//反向有功总谐波失真
//	MSF_THD_7,        			//总电压谐波失真
//	MSF_THD_8,        			//总电流谐波失真

//	MSF_METSTS,					//状态字

//	MSF_E_CURUBLANCE,			//电流不平衡事件
//	MSF_E_CURREVERSE,			//电流反向
//	MSF_E_DCGR,					//电磁干扰
//	MSF_E_KBG,					//开表盖
//	MSF_E_KWG,					//开尾盖

//	MSF_EVENT_NUM,	  			//事项数 
//	MSF_EVENT,		  			//事项
	MSF_STOREDAY,		  			//日冻结存储值
	MSF_TIME,		 			//电表时间
	MSF_STOREDMON,   			//月冻结

	MSF_LOADCFG,				//读配置
	MSF_CONTINUE,     			//后续数据
	MSF_NEXTBLOCK,				//读下一块
	MSF_FINISHAPP,    			//应用层结束
	MSF_DISLINK,      			//断开链接
	
	MSF_UNIT_CI,	  //105		
	MSF_UNIT_U,			
	MSF_UNIT_I,			
	MSF_UNIT_P,
	MSF_UNIT_Q,
	MSF_UNIT_F,
	MSF_UNIT_XL,
	MSF_LOAD,
//	MSF_INTERVAL,		//曲线间隔
	MSF_CURVECFG,       //曲线通道配置
	MSF_Record
};

#define MSF_BASE	MSF_AP0

typedef struct _TOad_OBj_Tab{
	uint32 oadd;	
	uint32 object;	
}TOad_OBj_Tab;

BOOL DLMS_GetGyCfg(TGyCfg *pCfg);
void DLMS_RxMonitor(HPARA pPara,uint8 *pAddr,uint8 *pBuf);
uint32 SearchFrameDLMS(uint8 byCtrl_Dir,BOOL bForce,HPARA hBuf,uint32 dwLen,uint32 *pdwOffset);
BOOL DLMS_TxMonitor(HPARA pPara,TSA *pSa,uint8 *pBuf,uint16 *pwFrameLen,uint32 *fNext);
void Rx_ReadReponse(HPARA pPara,uint16 wMPNo,uint8 *pBuf);
void rx_Curve(HPARA pPara,uint16 wMPNo,BOOL bFollow);
void writeYC(HPARA pPara,uint16 wMPNo,uint32 dwValue);
void writeDD(HPARA pPara,uint16 wMPNo,uint32 dwValH,uint32 dwValL);
void writeXL(HPARA pPara,uint16 wMPNo);
void writeToDataBase(HPARA pPara,uint16 wMPNo);
void DealFollow(HPARA pPara,uint16 wMPNo,uint8 *pBuf);
void rec_LnSnMap(TMDLMS *pAPP,uint8 byNum,uint8 *pBuf);
void rec_CurveCfg(TMDLMS *pAPP,uint8 byNum,uint8 *pBuf);
uint8 GetRecNum(TMDLMS *pApp,uint8 **pData);
int getScale(uint8 byType);
BOOL real_OAD2SN(TMDLMS *pDLMS,uint32 dwOAD,uint16 *pSN,uint8 *pDataType);
BOOL get_sn(uint8 byDataType,uint16 *preg);
uint16 MakeHDLCFrame(TMDLMS *pDLMS,TSA *psa,TFramApp *pFrameApp,BYTE *pOutBuf);
uint16 Make_FrameProfile(TMDLMS *pApp,TFramApp *pPara,uint16 wSN,TTime *pStartTime,TTime *pEndTime);
uint16 Make_FrameRR(TMDLMS *pApp,TFramApp *pPara);
uint16 Make_FrameI(TMDLMS *pApp,TFramApp *pPara,uint16 wSN);
uint16 MakeLinkAPPFrame(TSA *psa,BYTE *pOutBuf);
uint16 getDLMSAddr(uint8 *paddres);
uint32 object2OAD(uint32 dwObj,BOOL bDirect);
void rx_DayCfg(TMDLMS *pAPP,uint8 byNum,uint8 *pBuf);
void rx_DayRecord(HPARA pPara,uint16 wMPNo,BOOL bFollow);
BOOL getOBISData(uint8 *pInBuf,uint8 *pOutBuf,uint8 byPosition,uint16 wLenth);
uint8 getObjPosition(uint32 dwOBJ,TMDLMS *pAPP,uint8 dataType);
#endif
