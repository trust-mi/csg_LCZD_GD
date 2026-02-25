#ifndef __MMODBUS_H__
#define __MMODBUS_H__
#include "gy.h"
#include "userdb.h"

#define MAX_TXSENFM_SIZE	20
#define MAX_RXSENFM_SIZE	256
#define MIN_RXSENFM_SIZE	7

//控制字
#define NODATA				0x40
#define CTRL_W_BROADCAST	0x08//广播校时

#define HH	3			//uint32的最高8位或者uint16的最高4位
#define HL	2
#define LH	1
#define	LL	0

#define CTRL_R_CODE			0x03
#define CTRL_E_CODE			0x83

#define MSF_GETDATA			1	//获取数据
#define MSF_GETSTATUS		2	//检查状态

typedef struct _TOad_modinfo_tab{
	uint32 oadd;	
	uint8  regNo;			//起始点号
	uint8  usr_type;        //用户类型
}TOad_modinfo_tab;

typedef struct _TModBusCJInfo{
	uint32	oadd;	
	uint16	regNo[5];
	uint8	byRegNum;
	uint8	byRxValid;			//发送时清0	
}TModBusCJInfo;


#pragma pack(1)
typedef struct _TModBusFmTx{
	uint8 byAddr;				//设备地址
	uint8 byCtrl;				//功能码
	uint8 byHRegAddr;			//寄存器地址
	uint8 byLRegAddr;
	uint8 byHNum;				//读取寄存器个数
	uint8 byLNum;
	uint8 byLCrc;
	uint8 byHCrc;				//CRC校验
}TModBusFmTx;

typedef struct _TModBusFmRx{
	uint8 byAddr;				//设备地址
	uint8 byCtrl;				//功能码
	uint8 byLen;					//数据长度
}TModBusFmRx;
#pragma pack()

typedef struct _TMMODBUS {
	uint8	byNum;
	uint8	byFreshFrzTime;
	uint16	regList[5];
	TModBusCJInfo	CJInfo[5];		
}TMMODBUS;

void Rx_Sensor_Temp(uint8 *pBuf,uint8 byLenth,uint32 oadd);
void Rx_Sensor_Status(uint8 *pBuf,uint8 byLenth,uint32 oadd);
void Rx_Sensor_Data(uint8 *pBuf,uint8 byLenth,uint32 oadd);
#endif
