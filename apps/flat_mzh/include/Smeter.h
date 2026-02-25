#ifndef S_METER_H
#define S_METER_H

#include "__def.h"

/* 抄表调度S-meter服务FID功能码定义 */
enum CLL_FID {CM_FID_ONLINE=1, CM_FID_GET_VER, CM_FID_ADD_NORMTASK, CM_FID_DEL_TASK,
CM_FID_ADD_REALTASK, CM_FID_RPT_DATA, CM_FID_RPT_STA, CM_FID_GET_TASKSTA, CM_FID_GET_TASKLIST,
CM_FID_GET_RUNSTA, CM_FID_RPT_EVENT, CM_FID_GET_SUMINFO, CM_FID_GET_DETAILINFO, CM_FID_RPT_CHG,
CM_FID_COM_STA, CM_FID_PROXY	
};

/** @brief 相关参数及状态定义	*/
enum CLL_STATE {
	e_cll_state_noAccess,
		e_cll_state_timeOutNotExec,
		e_cll_state_timeOutExecuted,
		e_cll_state_routerTimeout,
		e_cll_state_routerRespErr,
		e_cll_state_routerRespReject,
		e_cll_state_otherErr,

		e_cll_state_waiting,
		e_cll_state_executing,

		e_cll_comm_commNormal,
		e_cll_comm_portErr,
		e_cll_comm_resetPort,

		e_cll_state_online,
		e_cll_state_offline,	
};

/** @brief 添加抄表任务	*/
typedef struct tag_CLL_PORT_PARAM
{
	uint16   bps;
	uint8    databit;
	uint8    parity;
	uint8    stopbit;
	uint16   timeout_ms;
	uint16   max_byte;
}CLL_PORT_PARAM_T;

typedef struct tag_CLL_ADDNORMTASK
{
	uint8    portid;
	uint16   taskid;
	uint8    patternword;
	CLL_PORT_PARAM_T param;
	uint8    dstAddr[6];
	uint8    protocol;
	uint8    timeout;
	uint16   framelen;
	uint8    *pframe;
}CLL_ADDNORMTASK_T;

#define SET_CLL_AddPortParam_T(_p,_bps,_databit,_parity,_stopbit,_tmout,_maxbyte) do { \
    (_p)->param.bps = _bps; \
    (_p)->param.databit = _databit; \
	(_p)->param.parity = _parity; \
	(_p)->param.stopbit = _stopbit; \
	(_p)->param.timeout_ms = _tmout; \
	(_p)->param.max_byte = _maxbyte; \
} while(0)

#define SET_CLL_AddNormTask_T(_p,_portid,_taskid,_word,_dstAddr,_protocol,_timeout,_fmlen,_pframe) do { \
    (_p)->portid = _portid; \
	(_p)->taskid = _taskid; \
    (_p)->patternword = _word; \
	memcpy((_p)->dstAddr,_dstAddr,6); \
	(_p)->protocol = _protocol; \
	(_p)->timeout = _timeout; \
	(_p)->framelen = _fmlen; \
	(_p)->pframe = _pframe; \
} while(0)

typedef struct tag_CLL_ADDNORMTASK_RESP
{
	uint8    portid;
	uint16   taskid;
	uint8    ack;
    uint8    errmsg[32];
}CLL_ADDNORMTASK_RESP_T;

/** @brief 删除抄表任务	*/
typedef struct tag_CLL_DELTASK
{
	BOOL     delall;
	uint8    portid;
	uint16   taskid;
}CLL_DELTASK_T;

#define SET_CLL_DelTask_T(_p,_all,_portid,_taskid) do { \
    (_p)->delall = _all; \
	(_p)->portid = _portid; \
    (_p)->taskid = _taskid; \
} while(0)


/** @brief 实时点抄任务	*/
typedef CLL_ADDNORMTASK_T CLL_ADDREALTASK_T;

typedef struct tag_CLL_ADDREALTASK_RESP
{
	uint8    portid;
	uint16   taskid;
	uint8    ack;
    uint8    errmsg[32];
}CLL_ADDREALTASK_RESP_T;

/** @brief 上报任务数据	*/
typedef struct tag_CLL_REPORTDATA
{
	uint8    portid;
	uint16   taskid;
	uint16   datalen;
	uint8    *pframe;
}CLL_REPORTDATA_T;

/** @brief 上报任务状态	*/
typedef struct tag_CLL_REPORTSTATE_RESP
{
	uint8    portid;
	uint16   taskid;
	uint8    taskstate;
    uint8    routerResp;
}CLL_REPORTSTATE_RESP_T;

/** @brief 查询指定端口任务状态统计	*/
#define CLL_MAX_PORT_INFO   (8)
typedef struct tag_CLL_PORTINFO
{
    uint8    portid;
	uint8    sparenum;
	uint8    curwaitnum;
	uint8    curexecnum;	
}CLL_PORTINFO_T;

typedef struct tag_CLL_GETTASKSTATE_RESP
{
    uint8    portnum;
	CLL_PORTINFO_T portinfos[CLL_MAX_PORT_INFO];
}CLL_GETTASKSTATE_RESP_T;

/** @brief 查询指定端口任务列表	*/
typedef struct tag_CLL_GETTASKLIST
{
	uint8    portid;
	uint16   startId;
	uint16   count;
}CLL_GETTASKLIST_T;

#define SET_CLL_GetTaskList_T(_p,_portid,_startid,_count) do { \
    (_p)->portid = _portid; \
	(_p)->startId = _startid; \
    (_p)->count = _count; \
} while(0)

#define CLL_MAX_TASK_LIST   (100)
typedef struct tag_CLL_TASKLIST
{
    uint16    taskid;
	uint8     state;
}CLL_TASKLIST_T;

typedef struct tag_CLL_GETTASKLIST_RESP
{
    uint8    tasknum;
	CLL_TASKLIST_T taskinfos[CLL_MAX_TASK_LIST];
}CLL_GETTASKLIST_RESP_T;

/** @brief 查询当前运行状态	*/
typedef struct tag_CLL_GETRUNSTATE_RESP
{
    uint16    totalExecRate;
	uint16    curAppExecRate;
	uint16    curAppTaskProp;
	uint16    curAppTotalTasks;
	uint16    totalSuccRate;
	uint16    curAppSuccRate;
}CLL_GETRUNSTATE_RESP_T;

/** @brief 主动上报	*/
typedef struct tag_CLL_REPORTEVENT
{
    uint8     portid;
	uint8     srcAddr[6];
	uint32    DI;
	uint16    datalen;
	uint8     *pframe;
}CLL_REPORTEVENT_T;

/** @brief 查询端口详细信息	*/

typedef struct tag_CLL_PORT_DETAIL
{
    uint32    portid;
	char      port_func[16];
	char      port_devname[32];
    char      port_halname[32];   
	uint8     channel_idx;
	uint8     related_port[6];
    uint8     mod_slot;
	uint32    mod_pid;
    uint32    mod_vid;
	char      mod_verdate[16];
	char      mod_ver[16];
    char      mod_vendorid[32];
	char      mod_chipid[32];
	char      mod_type[32];
	char      mod_id[32];
}CLL_PORTDETAIL_T;

typedef struct tag_CLL_GETDETAILINFO_RESP
{
    uint8    portnum;
	CLL_PORTDETAIL_T portinfos[CLL_MAX_PORT_INFO];
}CLL_GETDETAILINFO_RESP_T;

/** @brief 上报端口变更信息	*/
typedef struct tag_CLL_PORTCHG
{
    uint8    portid;
    uint8    state;
}CLL_PORTCHG_T;

typedef struct tag_CLL_REPORT_PORTCHG
{
    uint8    portnum;
    CLL_PORTCHG_T  chginfo[CLL_MAX_PORT_INFO];
}CLL_REPORT_PORTCHG_T;

/** @brief 查询全部端口摘要信息	*/
typedef CLL_REPORT_PORTCHG_T CLL_PORTSUM_T;

/** @brief 端口通信状态通知	*/
typedef struct tag_CLL_COMMSTATE
{
	uint8    portid;
}CLL_COMMSTATE_T;

typedef struct tag_CLL_COMMSTATE_RESP
{
    uint8     portid;
	uint8     state;
	uint32    lastResetTime;
	uint32    lastCommTime;
}CLL_COMMSTATE_RESP_T;

/** @brief 代理传输	*/
typedef struct tag_CLL_PROXYFRAME
{
	uint16   taskid;
	uint8    portid;
	CLL_PORT_PARAM_T param;
	uint16    timeout;
	uint16   framelen;
	uint8    *pframe;
}CLL_PROXYFRAME_T;

#define SET_CLL_ProxyFrame_T(_p,_taskid,_portid,_timeout,_fmlen,_pframe) do { \
	(_p)->taskid = _taskid; \
	(_p)->portid = _portid; \
	(_p)->timeout = _timeout; \
	(_p)->framelen = _fmlen; \
	(_p)->pframe = _pframe; \
} while(0)

typedef struct tag_CLL_PROXYFRAME_RESP
{
    uint8    errmsg[32];
	uint8    portid;
	uint16   taskid;
    uint16   datalen;
	uint8    databuff[1];
}CLL_PROXYFRAME_RESP_T;


/*********************************************************************
* 对外接口函数定义
*********************************************************************/

BOOL cllMeter_GetVersion(uint8 *pOutData,uint16 wMaxLen);
// 添加抄表任务
BOOL cllMeter_AddNormTask(CLL_ADDNORMTASK_T *pNormal,uint8 *pOutData,uint16 wMaxLen);

// 删除抄表任务
BOOL cllMeter_DelTask(CLL_DELTASK_T *pNormal,uint8 *pOutData,uint16 wMaxLen);

//  实时点抄任务
BOOL cllMeter_AddRealTask(CLL_ADDREALTASK_T *pNormal,uint8 *pOutData,uint16 wMaxLen);

// 查询指定端口任务状态统计
BOOL cllMeter_GetPortTaskState(uint8 PortId,uint8 *pOutData,uint16 wMaxLen);

// 查询指定端口任务列表
BOOL cllMeter_GetPortTaskList(CLL_GETTASKLIST_T *pList,uint8 *pOutData,uint16 wMaxLen);

// 查询端口详细信息
BOOL cllMeter_GetPortDetailInfo(uint8 PortId,uint8 *pOutData,uint16 wMaxLen);

// 端口通信状态通知
BOOL cllMeter_CommState(uint8 PortId,uint8 *pOutData,uint16 wMaxLen);

// 代理传输
BOOL cllMeter_ProxyFrame(CLL_PROXYFRAME_T *pTrans,uint8 *pOutData,uint16 *pOutLen,uint16 wMaxLen);

// 注册接收回调函数
void cllMeter_Register_RecFunction(FV_WH fRec);
#endif