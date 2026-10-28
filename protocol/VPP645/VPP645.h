#ifndef __VPP645_H__
#define __VPP645_H__
#include "gy.h"
#include "userdb.h"

#define LEN_VPPFM_HEAD		11
#define LEN_VPPFM_TAIL		2

//#define VPP_DEBUG

//控制字
#define NODATA				0x40

#pragma pack(1)
typedef struct {
	uint8	byS68;			//起始68字符
	uint8	Addr[6];
	uint8   byE68;			//结束68字符
	uint8   byCtrl;			//控制字
#ifdef VPP_DEBUG
	uint8	wDataLen;
#else
	uint16	wDataLen;		//数据域长度
#endif
}TVPP645Fm;

typedef struct
{
	uint8	 byCS;
	uint8	 byE16;	
}TVPP645Tail;

#pragma pack()

typedef struct  
{
	uint8	valid;			//是否有效
	uint32	dataId;			//基础数据ID
	uint8	index;			//步号
	uint16	usrDataNum;		//数据个数
}TBlockInfo;

typedef struct {

	uint32		lastDataId;	//最后采集数据
	TBlockInfo	blockInfo;
}TVPP645;

uint32 searchVpp645Frame(uint8 byDirect,BOOL bForce,HPARA hBuf,uint32 dwLen,uint32 *pdwOffset);
#endif
