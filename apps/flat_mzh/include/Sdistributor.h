#ifndef S_DISTRIBUTOR_H
#define S_DISTRIBUTOR_H

#include "__def.h"
/*#include "userdb.h"*/

/* 报文分发S-distributor服务FID接口功能码定义 */
enum DIST_FID {
	DIST_FID_ONLINE=1,
	DIST_FID_REGIST,
	DIST_FID_CALLDATA,
	DIST_FID_REPORT,
	DIST_FID_GET_STA,
	DIST_FID_RPT_STACHG,
	DIST_FID_ASK_SETSTA,
	DIST_FID_GET_DETAILS,
	DIST_FID_GET_VER
};
/** @brief 相关参数及状态定义	*/
enum DIST_STATE_LINK {
	e_dist_link_registsuccess,
	e_dist_link_registfail,
	e_dist_link_heartbeatfail,
};

enum DIST_STATE_CHL {
	e_dist_chl_null,
	e_dist_chl_ready,
	e_dist_chl_online,
	e_dist_chl_offline,
};

enum DIST_STATE_MODE {		
    e_dist_mode_serial,
	e_dist_mode_client,
	e_dist_mode_server,
};

enum DIST_STATE_TYPE {
	e_dist_type_null,
	e_dist_type_wired ,
	e_dist_type_wireless,
};

enum DIST_STATE_CABLE {
	e_dist_cable_null,
	e_dist_cable_inserted,
	e_dist_cable_removed,
};

enum DIST_STATE_IP {		
	e_dist_ip_dhcp,
	e_dist_ip_static,
};

enum DIST_STATE_ISP {
	e_dist_isp_other,
	e_dist_isp_chinaMobile,
	e_dist_isp_chinaUnicom,
	e_dist_isp_chinaTelecom,
};

enum DIST_STATE_NET {	
	e_dist_net_nul,
	e_dist_net_1g,
	e_dist_net_2g,
	e_dist_net_3g,
	e_dist_net_4g,
	e_dist_net_5g,		
};

typedef struct tag_DIST_HEAD_MSG{
	char	funName[20];
	uint32	crc;
	uint8	next;
	uint8   encrypt;
}DIST_HEAD_MSG;

/** @brief 主动上报	*/
typedef struct tag_DIST_REPORT
{
	uint32   portid;
	uint8    timeout; /* 单位秒 */
	uint8    encrypt;
	uint16   framelen;
	uint8    *pframe;
}DIST_REPORT_T;

#define SET_DIST_REPORT_T(_p,_portid,_timeout,_encrypt,_fmlen,_pframe) do { \
    (_p)->portid = _portid; \
	(_p)->timeout = _timeout; \
	(_p)->encrypt = _encrypt; \
	(_p)->framelen = _fmlen; \
	(_p)->pframe = _pframe; \
} while(0)

/** @brief 连接状态查询 	*/
typedef struct tag_DIST_STATE_INFO
{
	uint32   portid;
	uint8    state;
	uint8    encrypt;
    uint8    mode;   
}DIST_STATE_INFO_T;

typedef struct tag_DIST_GETSTATE_RESP
{
	uint8    portnum;
    DIST_STATE_INFO_T infolist[MAX_SERIAL_NUM];
}DIST_GETSTATE_RESP_T;

/** @brief 连接详细信息查询 	*/
typedef struct tag_DIST_STATEDETAILS_RESP
{
	uint32   portid;
	uint8    state;
	uint8    encrypt;
    uint8    workmode;   
	uint32   lastcommtime;
	/* */
	char     sock_name[16];
    uint8    sock_type;
	uint32   sock_ip;
    uint16   sock_port;
	uint32   sock_netmask;
	uint32   sock_gateway;
	/* */
	uint32   peer_ip;
	uint16   peer_port;
	/* */
    char     serialInfo[32];
	/* */
    uint8    wired_cable;
	uint8    wired_dhcp;
    uint8    wired_macAddr[24];
	/* */
	uint8    wireless_simcard;
	char     wireless_iccid[32];
	char     wireless_imei[16];
    char     wireless_imsi[16];
	char     wireless_phone[24];
	char     wireless_moduleVer[24];
	/* */
    char     szapn[32];
	char     username[32];
	char     userpwd[32];
	/* */
    uint8    wireless_isp;
	uint8    wireless_generation;
	uint8    wireless_signal;  
	
}DIST_STATEDETAILS_RESP_T;

/*********************************************************************
* 对外接口函数定义
*********************************************************************/
// 注册函数
void distributor_register_callbackfun(FB_DH fRec);

// 主动上报
BOOL distrib_Report(DIST_REPORT_T *pReport,uint8 *pOutData,uint16 wMaxLen);

// 查询版本信息
BOOL distrib_GetVersion(uint8 *pData,uint16 wMaxLen);

// 连接状态查询
BOOL distrib_GetState(uint8 *pData,uint16 wMaxLen);

// 连接状态设置
BOOL distrib_AskSetState(uint32 portid,uint8 linkstate,uint8 *pOutData,uint16 wMaxLen);

// 连接详细信息查询
BOOL distrib_GetStateDetails(uint32 PortId,uint8 *pOutBuf,uint16 wMaxLen);

// 报文传输文件头
uint8 distrib_makeHeadMsg(uint8 *buf,char *name,uint32 crc,uint8 next,uint8 encrypt);

#endif