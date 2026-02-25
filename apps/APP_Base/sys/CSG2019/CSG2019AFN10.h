#ifndef _CSG2019AFN10_H__
#define _CSG2019AFN10_H__
#if (MOS_MSVC)
#pragma pack(1)
#endif
typedef struct _e3020001dwn{
	uint8  byRelayType;				//中继类型
	uint8  byPortNo;				//端口号
	uint8  byBudNum;				//波特率
	uint8  byCsType;				//校验方式
	uint8  byDataBits;				//数据位
	uint8  byStopBits;				//停止位
	uint8  byTimeout;				//超时时间
	uint8  byRMessageLen;			//中继报文长度
	uint8  byContent;				//报文内容
}PACK TCSG_E3020001dwn;

typedef struct _e3020001up{
	uint8 byRelayType;
	uint8 byRMessageLen;
	uint8 byContent;
}PACK TCSG_E3020001up;

typedef struct _e3020002dwn{
	uint8  byRelayType;				//中继类型
	uint8  byPortNo;				//端口号
	uint8  byBudNum;				//波特率
	uint8  byCsType;				//校验方式
	uint8  byDataBits;				//数据位
	uint8  byStopBits;				//停止位
	uint8  byTimeout;				//超时时间
	uint16 wRMessageLen;			//中继报文长度
	uint8  byContent;				//报文内容
}PACK TCSG_E3020002dwn;

typedef struct _e3020002up{
	uint8 byRelayType;
	uint16 wRMessageLen;
	uint8 byContent;
}PACK TCSG_E3020002up;
#if (MOS_MSVC)
#pragma pack()
#endif
void DealAfn10(TCSG_FULL_FRAME_AFN_BASE	*pAfnBase);
void MoveNextAfn10up( TCSG_DATA_SHELL_BASE *pShBase, uint32 dwDI );
void MoveNextAfn10dwn( TCSG_DATA_SHELL_BASE *pShBase, uint32 dwDI );
uint32 GetAfn10DISize(TCSG_DATA_SHELL_BASE *pShBase, uint32 dwDI );
#endif




















