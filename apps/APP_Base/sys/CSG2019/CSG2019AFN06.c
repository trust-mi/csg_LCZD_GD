///////////////////////////////////////////////////////////////
//	文 件 名 :CSG2015AFN06.c
//	文件功能 :
//	作    者 :
//	创建时间 :
//	项目名称 :
//	操作系统 :
//	备    注 :CSPG代表南方电网(China Southern Power Grid )，P代表规约。
///////////////////////////////////////////////////////////////
#include "CSG2019.h"
#include "Ssecurity.h"

extern BOOL T7_GetEsamInformation(uint8 *pOutData);

BOOL TESAM_GetEsamInfoAll(uint8 *pInfo)
{
	TCSG_E0010181 *pDIE0010181 = (TCSG_E0010181 *)pInfo;
	uint8 *pBuff = gdw698_malloc(4096);
#if (APP_SEL == APP_STTU)
	if(pBuff)
	{
		if(sec_GetInformation(pBuff,4096))
		{
			SEC_GETINFO_RESP_T *presp = (SEC_GETINFO_RESP_T*)pBuff;
			memcpy(pDIE0010181->esamSn,presp->esam_sn,8);
			memcpy(pDIE0010181->esamVer,presp->esam_ver,4);
			memcpy(pDIE0010181->keyVer,presp->key_ver,16);
			memcpy(pDIE0010181->terSn,presp->ter_sn,16);
			memcpy(pDIE0010181->masSn,presp->mas_sn,16);
			gdw698_free(pBuff);
			return TRUE;
		}
	}
#else
	if (T7_GetEsamInformation(pBuff))
	{
		memcpy(pInfo,pBuff,74);
		InvertBuf(8,pDIE0010181->esamSn);
		InvertBuf(4,pDIE0010181->esamVer);
		InvertBuf(16,pDIE0010181->keyVer);
		InvertBuf(16,pDIE0010181->terSn);
		InvertBuf(16,pDIE0010181->masSn);
		gdw698_free(pBuff);
		return TRUE;
	}
#endif
	if (pBuff)
		gdw698_free(pBuff);
	return FALSE;
}
