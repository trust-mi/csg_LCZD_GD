#ifndef MLCMONITOR_H__
#define MLCMONITOR_H__
#include "gy.h"
#include "userdb.h"

typedef struct _TMLcmonitor {		//接受帧属性	
	uint8 Status[10];
	uint8 tmpRecordNum;
	BOOL bSave;

	uint8 byShemeNo;
	
	uint32	CT_infoValid;
	OOP_CT_INFO CT_info;			//当前CT信息
}TMLcmonitor;

#endif
