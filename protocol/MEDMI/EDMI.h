#ifndef _EDMI_H_
#define _EDMI_H_
#include "gy.h"
#include "userdb.h"

#define MAX_RXFRM_SIZE  256		//最大接收帧长
#define MIN_RXFRM_SIZE  10		//最小接收帧长

#define STX             0x02
#define ETX             0x03
#define XON             0x11
#define XOFF            0x12
#define DLE             0x10  	

//响应功能码
#define ACK             0x06
#define CAN             0x18

#define EDMI_NAME       "EDMI"
#define EDMI_PASS       "IMDEIMDE"

#pragma pack(1)
typedef struct _TMEDMIFmRx{
	uint8    byStart;	 //起始符
	uint8    bySFlag;
	uint8    byDesAddr[4];	 //目的地址
	uint8    byData[MAX_RXFRM_SIZE];
}TMEDMIFmRx;
#pragma pack()

typedef struct _TOad_Reg_Tab{
	uint32 oadd;	
	uint16 wRegNo;
	uint8  byDataType;
}TOad_Reg_Tab;

typedef struct _TXL{
	uint32 xlValue;
	TTime  xlTime;
}TXL;

typedef struct _TMEDMI{
	uint8  byStep;
	uint16 wSequence; //序号，最小为1
	BOOL  bLogOn;	//登录标志
	BOOL  bSetTime;
	TXL meterXL[5];
	uint32 txOAD;
	uint32 dwDataRPtr;
	TTime  meterTime;
	uint16 wCurveInterval;//记录间隔
	uint8  byChannelNum;//通道个数
	uint8  byCurveType[26];//负荷类型,记录每个通道代表什么量
	uint32 dwScale[26];//每个通道比例系数
	uint8  byChannelType[26]; //每个通道数据类型 浮点型、十六进制、十进制
	TTime  curveStartTime; //负荷记录起始时间
	uint32 dwBlockOffset; //记录偏移
	uint32 dwReadFlag; //已读标识
	uint8  byDataType;
	uint8  byExpectNum;
	uint8  byRealNum;
	uint16 wRegNum[5];
	uint8  byRegFlag;
	uint64 tempData[5];
	uint8 byFreshFrzTime;
}TMEDMI;

enum{
	MSF_LOGON  = 0,	 //登录
	MSF_SYNCDATE,    //同步日期
	MSF_SYNCTIME,    //同步时间
	MSF_ACI,		//有功电能
	MSF_RCI,        //无功电能
	MSF_V,          //电压
	MSF_C,          //电流
	MSF_P,          //有功功
	MSF_PQ,         //无功功率
	MSF_PE,         //功率因数

	MSF_XL,
	MSF_TIME,		//电表时间
	
	MSF_CURVE,
	MSF_CUV_CYCLE,	//负荷记录周期
	MSF_CHANNEL_CNT, //通道个数
	MSF_CHAN_CFG,	//通道配置
	MSF_CHAN_SCALE, //比例系数
	MSF_CHAN_TYPE,  //数据类型
	MSF_CURVETIME,  //起始时间
	MSF_CURVERECORD,//曲线记录
	MSF_NULL
};

BOOL EDMI_GetGyCfg(TGyCfg *pCfg);
void EDMI_RxMonitor(HPARA pPara,uint8 *pAddr,uint8 *pBuf);
uint32 EDMI_SearchFrame(uint8 byCtrl_Dir,BOOL bForce,HPARA hBuf,uint32 dwLen,uint32 *pdwOffset);
BOOL EDMI_TxMonitor(HPARA pPara,TSA *pSa,uint8 *pBuf,uint16 *pwFrameLen,uint32 *fNext);
uint8 Txd_RFrame(TMEDMI *pEDMI,TSA *psa,uint16 wRegNo,uint8 *pBuf);
uint8 Txd_MFrame(TMEDMI *pEDMI,TSA *psa,uint32 dwRegNo,uint8 *pBuf);
uint8 Tx_FRCuvRecord(TMEDMI *pEDMI,TSA *psa,uint32 dwRegNum,uint8 *pBuf);
uint32 Tx_Logon(TMEDMI *pEDMI,TSA *pSA,uint8 *pOut);
uint32 Tx_LogOff(TMEDMI *pEDMI,TSA *pSA,uint8 *pOut);
uint8 Txd_Head(TMEDMI *pEDMI,TSA *psa,uint8 *pBuf);
uint8 Txd_Data(uint8 *pInBuf,uint8 byLen,uint8 *pOutBuf);

BOOL real_OAD2Reg(TMEDMI *pEdmi,uint32 dwOAD,uint16 *pRegNo,uint8 *pDataType);
uint8 Set_EDMITime(TMEDMI *pEDMI,TSA *pSA,uint8 *pOut);

void EdmiRx_Real(HPARA pPara,uint16 wMPNo,uint16 wRegType,uint8 *pDateBuf);
void EdmiRx_Date(HPARA pPara,uint16 wMPNo,uint16 wRegType,uint8 *pDateBuf);
void EdmiRx_Curve(HPARA pPara,uint16 wMPNo,uint16 wRegType,uint8 *pDateBuf);
void Rx_XL(HPARA pPara,uint16 wMPNo,uint16 wRegType,uint8 *pDateBuf);
void writ2DBCenter(HPARA pPara,uint16 wMPNo);
#endif
