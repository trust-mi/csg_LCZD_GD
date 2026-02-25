#ifndef __MJC698_H__
#define __MJC698_H__
#include "gy.h"
#include "userdb.h"

#define NOVALID_LEN		0xFFFF		

typedef struct _TGetPara{
	uint8 *pTxBuff;
	uint16 wBufLen;
	uint16 wNum;
	BOOL bUseSafeMode;
	uint8 Rand[16];	
	uint8 byType;	
}TGetPara;

typedef struct _TMJC698 {		//接受帧属性	
	uint8	byOldTMOffset;      //???
	uint8	byFreshFrzTime;		//刷新冻结时标	
}TMJC698;
#endif
