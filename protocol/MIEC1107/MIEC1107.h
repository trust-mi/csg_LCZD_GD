#ifndef _MIEC1107_H_
#define _MIEC1107_H_
#include "gy.h"
#include "userdb.h"

#define MAX_TXDFM_SIZE  100	  //最大发送帧长
#define MAX_RXDFM_SIZE  3000  //最大接收帧长

#define ONEMINUTE       60  
	
#define MSF_LOGON       0		//登陆电表
#define MSF_ACK         1       //应答
#define MSF_REAL        2  //实时
#define MSF_CURVE       3  //曲线
#define MSF_WTM         2		//写时间
#define MSF_P2			3		//电表编程
#define MSF_QUIT		4		//中断通信命令
#define MSF_SYSTM       5		//系统对钟

#define SOH             0x01
#define STX             0x02
#define ETX             0x03
#define ACK             0x06
#define CODE_SIZE		10 //兰吉尔功能码长度

#define VALIDDATA  0xFFFFFFFF
typedef struct 
{
	BOOL bLogOn;
	BOOL bExit;
	BOOL bNeedChBand;
	uint16 wBaudRate;
	BOOL bRxEnb; 
	uint8 xbaud;
	uint8 Program; //编程标志	
	TTime	tTime;

	uint16  wFrmLenth; //接收报文长度
	uint8   byStep;//当前操作
	uint8   byFrzeGap;//冻结间隔
	uint8   byCurveCnt;//通道数量
	uint16  wObjCode[26];//标识
	TSA     tsa;
	uint16  wMPNo;
	TTime   curveTime;//冻结时标
	uint32  energyData[40];//正有、反有、正无、反无、1-4;每个都是总、尖、峰、平、谷
	uint32  energyFlag[2];
	uint32  ycData[18];//电压、电流、因数、有功功率、无功
	uint32  ycFlag;
}TIEC1107;

static BOOL IEC1107_GetGyCfg(TGyCfg *pCfg);
static void IEC1107_RxMonitor(HPARA pPara,uint8 *pAddr,uint8 *pBuf);
static uint32 SearchFrame1107(uint8 byCtrl_Dir,BOOL bForce,HPARA hBuf,uint32 dwLen,uint32 *pdwOffset);
static BOOL IEC1107_TxMonitor(HPARA pPara,TSA *pSa,uint8 *pBuf,uint16 *pwFrameLen,uint32 *fNext);
static uint16 Txd_Ack(TIEC1107 *pIEC,uint8 *pOutBuf);
static uint16 Txd_LogOn(TIEC1107 *pIEC,TSA *psa,uint8 *pOutBuf);
static uint16 Txd_Ack_R2(TIEC1107 *pIEC,TTime *pStart,uint8 *pOutBuf);
static uint16 Txd_quit(TIEC1107 *pIEC,uint8 *pOutBuf);
static void WriteToDBCenter(HPARA pPara);
static void RxAddr(HPARA pPara,char *pData);

static uint32 GetData(char *pRxFm,uint8 *pbyLen);
static uint32 GetFunCode(char *pRxFm,uint8 *pbyLen);

static void Rxd_DD(HPARA pPara,uint32 dwCode,char *pData);
//static void Rxd_XL(HPARA pPara,uint32 dwCode,char *pData);
static void Rxd_YC(HPARA pPara,uint32 dwCode,char *pData);
static void Rxd_PQF(HPARA pPara,uint32 dwCode,char *pData);

//static void Txd_WTM(TMZfb446 *p);
//static void UnLockPass(TMZfb446 *p,char *pRxFm);
static void Rxd_Time(HPARA pPara,char *pData);
static void Rxd_Date(HPARA pPara,char *pData);
static void Rx_CurveInfo(HPARA pPara,char *pRxFm);
static void Rx_CurveData(HPARA pPara,char *pRxFm);
static uint32 GetObjCode(char *pRxFm,uint8 byLenth);
static void Rx_Default(HPARA pPara,char *pData);
static BOOL _RxMonitor2(HPARA pPara,char *pData);

#endif
