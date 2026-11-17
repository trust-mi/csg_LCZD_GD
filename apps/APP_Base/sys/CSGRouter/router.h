#ifndef _ROUTERDRIVER_CSG_H_
#define _ROUTERDRIVER_CSG_H_
#include "__def.h"

#if(!__arm)
#pragma pack(1)
#endif

typedef struct
{
	uint8	bySec;
	uint8	byMin;
	uint8	byHou;
	uint8	byDay;
	uint8	byMon;
	uint8	byYea;
}PACK DATATYPE_TIME;

typedef struct
{
	uint8	byMin;
	uint8	byHour;
	uint8	byDay;
	uint8	byMon;
	uint8	byYear;
}PACK DATATIME_YMDHm;


typedef struct
{
	uint8		byS68;
	uint16		wLen;
	uint8		byCtrl;
}PACK TRxFm_Head_CSG;

typedef struct
{
	uint32		dwAddr_SRC;
	uint16		wAddr_SRC;
	uint32		dwAddr_DST;
	uint16		wAddr_DST;
}PACK Data_Addr_CSG;

typedef struct
{
	uint8		byAFN;
	uint8		bySEQ;
	uint32		dwDI;
}PACK TRxFm_Data_CSG;

typedef struct
{
	uint8		byCS;
	uint8		byE16;
}PACK TRxFm_Tail_CSG;

typedef struct
{
	uint8		byAddr[6];
}PACK IDADDR;

//-----------------------------------------------------------------------
typedef struct _PWROFF_T{
    uint8    event_type;  //事件类型
	uint8    meter_type;  //电表类型 0-电表 1-采集器 2-采集器下挂电表
	uint16   meter_no;    //测量点号
	uint32   occur_time;  //发生时间
}PWROFF_T;

typedef struct _EVENT_FRAME_UP{
    uint8    buffer[256];
}FRAME_UP_T;

//停电上报暂存缓冲区
typedef struct _PWROFF_EVENT_T{
    uint8    pwr_wptr;
	uint8    pwr_rptr;
	PWROFF_T pwr_array[200];
	//------------
	uint8    frm_wptr;
	uint8    frm_rptr;
	FRAME_UP_T frm_array[200];
}PWROFF_EVT_T;

#if(!__arm)
#pragma pack()
#endif

//分钟上报暂存缓冲区
#define MAX_MINUTE_DATA_NUM  (2048)
typedef struct _MINUTE_BLOCK_T{
	uint32 frztime;
	uint16 mpno;
	uint16 saveflag;
	uint8  validflag[10];
	uint32 voldata_01[3];
	uint32 curdata_02[3];
	uint32 pwrdata_03[4];
	uint32 pwrdata_04[4];
	uint32 facdata_05[4];
	uint32 enydata_06[4];
	uint32 phydata_07[4];
	uint32 xlldata_08[2];
}MINUTE_BLOCK_T;
//////////////////////////////////////////////////////////////////////////
typedef enum CCO_AFN_TYPE
{
	AFN00 = 0x00,
	AFN01,
	AFN02,
	AFN03,
	AFN04,
	AFN05,
	AFN06,
	AFN07,
	AFN08,
	AFN09,
	AFN10 = 0x10,
	AFN11,
	AFN12,
	AFN13,
	AFN14,
	AFNF0 = 0xF0
}CCO_AFN_TYPE;
//////////////////////////////////////////////////////////////////////////
// 处理CCO上报事件
void ondeal_cco_event(uint16 datalen,uint8 *pBuf);
//从节点注册结束
void ondeal_search_finish(void);
//分钟采集数据
void ondeal_cco_minutedata(uint16 InLen,uint8 *pBuf);
void ondeal_cco_minutefinish(void);
BOOL IsMinuteDataInCache(uint16 mpno,uint32 frztime,uint32 dataId);
uint16 _GetMinuteNumofFrztime(uint32 frztime);
//
void RouterDaemon(void);
//读取路由定长参数，校验完整应答后返回len字节参数内容
BOOL router_readParam(uint8 afn,uint32 dataId,uint8 *buf,uint16 len);
BOOL ondeal_CSGRouterCtrl(uint16 mNo,uint32 dataid,uint8 *pData,uint32 len);
//负荷曲线采集
BOOL cco_loaddata_enable(void);
//精准校时
BOOL cco_precisetime_enable(uint8 *pFrame,uint16 datalen,TTime *tTime);
//////////////////////////////////////////////////////////////////////////

#endif
