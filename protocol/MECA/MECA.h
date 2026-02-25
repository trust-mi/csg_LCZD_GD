#ifndef __MECA_H__
#define __MECA_H__

#include "gy.h"
#include "userdb.h"

#define MAX_TXSENFM_SIZE	20
#define MAX_RXSENFM_SIZE	256
#define MIN_RXSENFM_SIZE	7

// 帧头 内容固定为ECA 3字节
#define Frame_Head_1 0x45
#define Frame_Head_2 0x43
#define Frame_Head_3 0x41

// 命令字 1字节
#define CTRL_R_CODE 	0x04

// 帧尾 内容固定为 0x0D 0x0A
#define Frame_Tail_1 0x0D
#define Frame_Tail_2 0x0A

// 传感器类型
#define Sensor_temp  0x01
#define Sensor_shidu 0x02
#define Sensor_ddao  0x0D

typedef struct _TOad_modinfo_tab{
	uint32 oadd;
	uint8  regNo;			//传感器类型
}TOad_modinfo_tab;

typedef struct _TECACJInfo{
	uint32	oadd;
	uint16	regNo[5];
	uint8	byRegNum;
	uint8	byRxValid;			//发送时清0
}TECACJInfo;

#pragma pack(1)
typedef struct _TECAFmTx{
	uint8 byHead_1;             //帧头1
	uint8 byHead_2;             //帧头2
	uint8 byHead_3;             //帧头3
	uint8 byCtrl;				//功能码
	uint8 byLen;				//长度
	uint8 bySensor_type;		//传感器类型
	uint8 bySensor_No;          //传感器标号
	uint8 byVerify;             //校验和
	uint8 byTail_1;             //帧尾1
	uint8 byTail_2;             //帧尾2
}TECAFmTx;

typedef struct _TECAFmRx{
	uint8 byHead_1;             //帧头1
	uint8 byHead_2;             //帧头2
	uint8 byHead_3;             //帧头3
	uint8 byCtrl;				//功能码
	uint8 byLen;				//长度
}TECAFmRx;
#pragma pack()

typedef struct _TMECA {
	uint8	byNum;
	uint8	byFreshFrzTime;
	uint16	regList[5];
	TECACJInfo	CJInfo[5];
}TMECA;

void Rx_Sensor_Temp(uint8 *pBuf,uint8 byLenth,uint32 oadd);
void Rx_Sensor_Status(uint8 *pBuf,uint8 byLenth,uint32 oadd);
void Rx_Sensor_Data(uint8 *pBuf,uint8 byLenth,uint32 oadd);
#endif
