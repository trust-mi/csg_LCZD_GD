#ifndef S_SECURITY_H
#define S_SECURITY_H

#include "__def.h"

/* 安全代理S-security服务FID接口功能码定义 */
enum SYS_SEC_FID {
		SEC_FID_ONLINE=1,SEC_FID_GET_VER,SEC_FID_GET_INFO,SEC_FID_AUTHERR
};

typedef struct tag_SEC_GETINFO_RESP
{
	uint16   result;
	uint8    device_id[17];
	uint8    esam_sn[17];
	uint8    esam_ver[9];
	uint8    key_ver[33];
	uint8    arctr[9];
	uint8    terctr[9];
	uint8    ter_sn[33];
	uint8    mas_sn[33];
	uint8    ter_cert[1024];
	uint8    mas_cert[1024];
}SEC_GETINFO_RESP_T;

typedef struct{
	uint8	pw[16];
	uint8	msa;
}SEC_AUTHERR;

/*********************************************************************
* 对外接口函数定义
*********************************************************************/
// 通知消息

// 查询设备安全芯片信息
BOOL sec_GetInformation(uint8 *pOutData,uint16 wMaxLen);
#endif