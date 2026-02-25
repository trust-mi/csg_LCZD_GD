#ifndef GDW698_H__
#define GDW698_H__
#include "__def.h"
#include "Flat_MZH.h"
#include "md5.h"
//最大谐波次数
#define FILE_UPDATE		"df6203"

typedef struct _TTask698RunInfo{
	 uint8				id;
     uint8				taskState;  /**< 任务状态(enum)		*/
     DATETIME_S			startTime;  /**< 任务执行开始时间	*/
     DATETIME_S			endTime;    /**< 任务执行结束时间	*/
     uint16				sum;        /**< 采集总数量			*/
     uint16				success;    /**< 采集成功数量		*/
     uint16				send;       /**< 已发送报文条数		*/
     uint16				receive;    /**< 已接收报文条数		*/
     BOOL				bValid;		/**< 有效标记			*/
}TTask698RunInfo;

//透传用缓冲区
typedef struct _TTrans{
	uint8	*pTx;				//发送
	uint8	*pRx;				//接收
	uint16	wTxLen;
	uint16	wRxLen;
	BOOL	bFinish;			//结束标识
	uint32	dwMaxRxTimeOut;		//最大接收超时时间
	uint16   dwMaxCharTimeOut;	//最大字节超时
	uint8	byMode;
	ComDCB	commdcb;
	OAD		portoad;
}TTrans;

typedef struct _TOad40410200{
	BOOL speEnable[3];
}TOad40410200;

#define WIRE_33				0x33
#define WIRE_34				0x34
#define WIRE_S				0x11
#define WIRE_BAK			0xFF

#endif
