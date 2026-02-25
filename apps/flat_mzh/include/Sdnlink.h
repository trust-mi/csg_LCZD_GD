#ifndef S_DNLINK_H
#define S_DNLINK_H

#include "__def.h"

/* 本地通信S-dnlink服务FID功能码定义 */
enum DNC_FID {DNC_FID_ACT_IDA=1, DNC_FID_GET_IDA_STA, DNC_FID_GET_IDA_RESULT, DNC_FID_RPT_IDA_RES,
DNC_FID_GET_IDA_UNRESULT, DNC_FID_RPT_IDA_UNRES, DNC_FID_RPT_IDA_UN, DNC_FID_GET_NODELINE, DNC_FID_GET_ASSET,
DNC_FID_SEARCH_METER,DNC_FID_REDUNDANT,DNC_FID_RPT_REDUNDANT,DNC_FID_FILEUPDATE,DNC_FID_GET_ALLNODELINE,DNC_FID_RPT_ALLNODELINE,
DNC_FID_GET_CLOCKSYNC,DNC_FID_GET_MINCOLL,DNC_FID_GET_REPINTERV,DNC_FID_SET_REPINTERV,DNC_FID_GET_REPSWITCH,DNC_FID_SET_REPSWITCH,
};

/** @brief 查询台区识别结果	*/
#define DNC_MAX_IDA_RESULT   (20)
typedef struct tag_DNC_IDARESULT
{
    uint8 addr[6];
	uint8 result;
//-------------------
	uint8 main_addr[6];
	uint16 describe;
}DNC_IDARESULT_T;

typedef struct tag_DNC_GETIDARESULT
{
    uint8    node_num;
	DNC_IDARESULT_T ida_result[DNC_MAX_IDA_RESULT];
}DNC_GETIDARESULT_RESP_T;

typedef struct tag_DNC_IDASTA
{ 
    uint8  state;     
	uint16 remain_time;
}DNC_IDASTA_T;

/** @brief 查询相位识别状态	*/
#define DNC_MAX_LINE_INFO   (20)
typedef struct tag_DNC_LINEINFO
{
    uint8 addr[6];
	uint16 line;
}DNC_LINEINFO_T;

typedef struct tag_DNC_GETLINEINFO
{
    uint8    node_num;
	DNC_LINEINFO_T lineinfos[DNC_MAX_LINE_INFO];
}DNC_GETLINEINFO_T;

/** @brief 查询资产信息	*/
typedef struct tag_DNC_GETASSET_T
{
	uint8   addr[6];
    uint16  factory;
	uint16  module_soft_ver;
	uint8   bootversion;
	uint16  chipfactory;
	uint32  module_fireware_time;
	uint8   module_init_addr[6];
	uint16  module_hard_ver;
	uint32  module_hard_time;
	uint16  chip_soft_ver;
	uint32  chip_soft_time;
	uint16  chip_hard_ver;
	uint32  chip_hard_time;
	uint16  app_ver;
	char   asset_no[33];
}DNC_GETASSET_RESP_T;

/** @brief 文件升级请求	*/
typedef struct tag_DNC_FILEUPDATE
{
    uint8   attr;
	uint8   id;
	uint8   desAddr[6];
	uint16  timeout;
	char    szpath[120];
}DNC_FILEUPDATE_T;


/*********************************************************************
* 对外接口函数定义
*********************************************************************/

// 配置台区识别开关
BOOL clldnlink_ActIda(uint8 onoff,uint16 duration,uint8 *pOutData,uint16 wMaxLen);

// 请求台区识别结果
BOOL clldnlink_GetIdaResult(uint8 *pOutData,uint16 wMaxLen);

//  请求非台区识别结果
BOOL clldnlink_GetIdaUnResult(uint8 *pOutData,uint16 wMaxLen);

//  请求台区识别状态
BOOL clldnlink_GetIdaState(uint8 *pOutData,uint16 wMaxLen);

//  请求多余从节点信息
BOOL clldnlink_RedundantNode(uint8 *pOutData,uint16 wMaxLen);

// 查询相位状态信息
BOOL clldnlink_GetNodeLineInfo(uint8 PortId,uint8 *pOutData,uint16 wMaxLen);

// 查询资产管理信息
BOOL clldnlink_GetAsset(uint8 *pNodeAddr,uint32 flags,uint8 *pOutData,uint16 wMaxLen);

// 搜表开关
BOOL clldnlink_SearchMeter(uint8 onoff,uint8 *pOutData,uint16 wMaxLen);

// 批量请求相位识别结果
BOOL clldnlink_GetNodeLine(uint8 *pOutData,uint16 wMaxLen);

// 文件升级请求
BOOL clldnlink_FileUpdate(DNC_FILEUPDATE_T *pFile,uint8 *pOutData,uint16 wMaxLen);

// 查询分钟采集功能是否支持
BOOL clldnlink_GetMinColl(uint8 *pOutData,uint16 wMaxLen);

// 查询上报间隔
BOOL clldnlink_GetRepInterv(uint8 *pOutData,uint16 wMaxLen);

// 设置上报间隔
BOOL clldnlink_SetRepInterv(uint8 interv,uint8 *pOutData,uint16 wMaxLen);

// 查询上报开关
BOOL clldnlink_GetRepSwitch(uint8 *pOutData,uint16 wMaxLen);

// 设置上报开关
BOOL clldnlink_SetRepSwitch(uint8 onoff,uint8 *pOutData,uint16 wMaxLen);

// 查询万年历同步状态
BOOL clldnlink_GetClockSync(uint8 *pOutData,uint16 wMaxLen);

// 注册接收回调函数
void clldnlink_register_callbackfun(FV_DDH fRec);
#endif