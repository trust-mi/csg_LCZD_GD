///////////////////////////////////////////////////////////////
//	文 件 名 :MGDW698.c
//	文件功能 :698客户端(整包下发(发送缓冲区小于对方的最大接收缓冲区)和分帧下发)
//	作    者 : 蒋剑跃
//	创建时间 : 2017年6月27日
//	项目名称 ：DF62XX
//	操作系统 : 
//	备    注 : 采集一个测量点的所有任务数据,任务的最小判断时间为1分钟,当前未实现链路层分帧
//  曲线采集按时间段，一次４个点（对２次采集之间小于４个点的按实际点来采，补采按冻结时间点来采）
//	历史记录： : 
///////////////////////////////////////////////////////////////
#ifndef MGDW698_H__
#define MGDW698_H__
#define	MSF_SAFE_MOD	0
#define	MSF_METER_NO	1
#include "gy.h"
#include "userdb.h"

#define NOVALID_LEN		0xFFFF		
#define FRAMING_LINK	0xA5
#define FRAMING_APP		0x5A

typedef struct _TGetPara{
	uint8 *pTxBuff;
	uint16 wBufLen;
	uint16 wNum;
	BOOL bUseSafeMode;
	uint8 Rand[16];	
	uint8 byType;	
}TGetPara;

typedef struct _TMGDW698 {		//接受帧属性	
	uint8	SafeModeStep;
	uint8	byReqNext;			//是否需要请求下一帧
	uint8	Rand[16];			
	uint16	wRxOKSeq;			//最近一次接收Ok帧序号
	uint16	wRxLinkSeq;			//最近一次接收Ok帧序号
	uint8	byFreshFrzTime;		//刷新冻结时标	
	
	
//透明任务参数
	uint16	wCommIdleTime_tran;	//字符最大间隔 
	uint32	dwRxDelayMax_tran;	//最长等待时间
	uint16	wAPDUSize;			//APDU长度
	
	//---begin-------			//组合一次写实时数据
	uint32	OadList[10];		//数据库最大定义了十个
	uint8   byOadNum;			
	uint8	DataBuf[512];
	uint16	wDataWPtr;	
	//----end--------

	uint8	framingType;		//分帧类型（FRAMING_LINK-链路层，FRAMING_APP-应用层）	
	uint8	linkFrameCount;		
	uint16	wLinkWPtr;			//链路写指针
	uint8	LinkBuf[2048];      //暂存APDU数据
	uint16  wLinkFmWptr;        //链路写指针
	uint8   LinkFrameBuf[2048]; //暂存整帧数据
	uint8   byLastpiid;
	uint8   byReportType;  //上报类型 06, 02
	uint8	secStep;
	uint8   byOldTMOffset;
	TMeterEsamPara tMeterPara;
}TMGDW698;

BOOL GetReponseAPDUDatalen(uint8 *pAPDU,uint16 wLen);
#endif
