#ifndef _NORTHFUNC_H_
#define _NORTHFUNC_H_
#include "ctrlBase.h"

#pragma pack(1)
typedef struct {
	uint8	s68;			//起始68字符
	uint8	addr[6];
	uint8	e68;			//结束68字符
	uint8   ctrl;			//控制字
	uint8	len;			//数据域长度
}TNorth_07Head;

typedef struct {
	uint8	s68;			//起始68字符
	uint8	addr[6];
	uint8	e68;			//结束68字符
	uint8   ctrl;			//控制字
	//vpp test
//	uint8	len;
	uint16	len;			//数据域长度
}TNorth_vppHead;

typedef struct
{
	uint8	 crc;
	uint8	 e16;	
}TNorth_07Tail;

#pragma pack()


int north_send(uint16 mpno,uint32 dataId,uint8 timeOut,uint8 *data,uint16 dataLen,uint32 *hash);
int north_revc(TNorthInfo *pInfo,uint32 hash,uint32 timeOut,HPARA hData);
BOOL make_northFrame(uint8 protocol,uint8 *addr,uint32 dataId,uint8 *data,uint16 dataLen,uint8 *buf,uint16 *len);
#endif
