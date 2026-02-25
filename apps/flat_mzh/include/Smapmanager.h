#ifndef S_MAPMANAGER_H
#define S_MAPMANAGER_H

#include "__def.h"

/* 模组管理S-mapmanager服务FID接口功能码定义 */
enum MAPM_FID {
	MAPM_FID_ONLINE=1,
		MAPM_FID_GET_VER,
		MAPM_FID_GET_SLOTINFO,
		MAPM_FID_GET_MODULE,
		MAPM_FID_GET_MODULESTA,
		MAPM_FID_RPT_LINKCHG,
		MAPM_FID_RST_MODULE,
		MAPM_FID_RST_SLOT,
		MAPM_FID_ACT_FILETRANS,
		MAPM_FID_ACT_DATATRANS,
		MAPM_FID_GET_BATINFO
};

/* 功能模组功能配置定义 */
enum MAPM_FUN_ID {
	MAPM_FUN_ERR = 0,
		MAPM_FUN_CTRL,
		MAPM_FUN_LOCAL,
		MAPM_FUN_RS485,
		MAPM_FUN_YXPULSE,
		MAPM_FUN_CAN,
		MAPM_FUN_MBUS,
		MAPM_FUN_YK,
		MAPM_FUN_ANALOG,
		MAPM_FUN_RS232,
		MAPM_FUN_RESERVE,
		MAPM_FUN_REMOTE_CTRL,
		MAPM_FUN_REMOTE_DATA,
		MAPM_FUN_BRANCH,
		MAPM_FUN_BATTERY,			
};

/** @brief 模块查找	*/
typedef struct tag_MAP_MODFIND_RESP
{
	uint8    modnum;
	uint8    modindex[3];
}MAP_MODFIND_RESP_T;

/** @brief 槽位信息查询	*/
#define MAX_SLOT_MOD_NUM (6)
typedef struct tag_MAP_MODINFO
{
	uint8    idx;
	uint8    port;
	uint8    func;
	uint8    type[16];
	uint8    attr[16];
	uint8    devname[32];
	uint8    halname[32];
}MAP_MODINFO_T;

typedef struct tag_MAP_USB_MODINFO
{
	uint8    index;
	uint8    status;
	char	 pid[8];
    char     vid[8];
	char     verDate[16];
	char     ver[16];
	char     verdorid[16];
	char     chipid[16];
	char     typd[13];
	char     id[32];
	uint8    modnum;
    MAP_MODINFO_T modinf[MAX_SLOT_MOD_NUM];
}MAP_USB_MODINFO_T;

typedef struct tag_MAP_SLOTINFO_RESP
{
	uint8    identstatus;
	uint8    slotstatus;
    /* */
	MAP_USB_MODINFO_T usbmod;
}MAP_SLOTINFO_RESP_T;

/** @brief 模块状态查询	*/
typedef struct tag_MAP_MODSTA_RESP
{
	uint8    status;
	uint8    plug;
    uint8    change;
}MAP_MODSTA_RESP_T;

/** @brief 插拔状态变化事件	*/
typedef struct tag_MAP_LINKCHG_RESP
{
	uint8    modindex;
	uint8    linkstat;
    /* */
	MAP_USB_MODINFO_T usbmod;	
}MAP_LINKCHG_RESP_T;

/** @brief 文件传输	*/

typedef struct tag_MAP_ACTFILE
{
	uint8    index;
	uint8    fileId; /*  */
	char     desAddr[13];
	uint8    timeout;
	char     szpath[64];
}MAP_ACTFILE_T;


/*********************************************************************
* 对外接口函数定义
*********************************************************************/
// 注册函数


// 获取版本
BOOL mapmanager_GetVersion(uint8 *pData,uint16 wMaxLen);

// 查询槽位信息
BOOL mapmanager_GetSlotInfo(uint8 slotno,uint8 *pOutData,uint16 wMaxLen);

// 查询模块信息
BOOL mapmanager_GetModStatus(uint8 midno,uint8 *pOutData,uint16 wMaxLen);

// 模块查找
BOOL mapmanager_GetModFind(uint8 funno,uint8 *pOutData,uint16 wMaxLen);

// 模组重启
BOOL mapmanager_ResetModule(uint8 midno,uint8 *pOutData,uint16 wMaxLen);

// 槽位重启
BOOL mapmanager_ResetSlot(uint8 slotno,uint16 pwrofftime,uint8 *pOutData,uint16 wMaxLen);

// 文件传输
BOOL mapmanager_ActFileTrans(MAP_ACTFILE_T *pPara,uint8 *pOutData,uint16 wMaxLen);

void mapmanager_Register_callbackfun(FV_WH fRec);

#endif