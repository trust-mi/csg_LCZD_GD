#ifndef Event_H
#define Event_H
#include "app_jc.h"

typedef struct  
{
	uint8			bySta;
	uint32			dwSTime;
	uint32			dwETime;
	uint32			CI[4];
	uint32			Inc[4];
}tLoseVolRecord;

typedef struct  
{
	uint8			bySta;
	uint32			dwSTime;
	uint32			dwETime;
	uint32			CI[4];
	uint32			Inc[4];
}tLoseCurRecord;

typedef struct  
{
	uint8			bySta;
	uint32			dwSTime;
	uint32			dwETime;
	uint32			CI[4];
	uint32			Inc[4];
}tBreakPhRecord;

typedef struct  
{
	uint32			dwImagicB;
	tLoseVolRecord	LoseVolRecord[PH_NUM];									//失压事件记录
	tLoseCurRecord	LoseCurRecord[PH_NUM];									//失流事件记录
	tBreakPhRecord	BreakPhRecord[PH_NUM];									//断相事件记录
	uint32			dwImagicE;
}tEventRecord;

typedef struct
{
	uint8			byInit;													//初始化状态
	tEventRecord	EventRecord;											//事件记录
}tEventData;

typedef struct 
{
	uint32			dwSTime;												//告警发生时间
}tEvtErd_2;

typedef struct 
{
	uint32			dwSTime;												//告警发生时间
	uint32			dwETime;												//告警发生时间
	uint32			Inc[4];													//总电度
}tEvtErd_3;

typedef union
{
	tEvtErd_2		EvtErd_2;
	tEvtErd_3		EvtErd_3;
}tCsgErd;

typedef struct  
{
	uint16		wMPNo;	
	uint8		byType;														//类型 对应ERD1、ERD2、ERD3
	uint8       byEventNo;													//事件号 对应数据标识最后一个字节
	uint32		dwTime;
}tEventHead;

typedef enum
{
	ERD1 = 1,
	ERD2,
	ERD3,
	ERD4,
	ERD5,
	ERD6,
	ERD7,
	ERD8,
	ERD9,
	ERD10,
	ERD11,
	ERD12,
	ERD13,
}ERD;

void Load_Default_Event_Para(TMeterPara *pPara);
void Sync_dbCenter_Event_Para_To_RAM(uint32 dwOad);
void GetEventLinkData(uint32 dwDI,HPARA pValue);
void Hook_Save_Evt_File(void);
#endif
