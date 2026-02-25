#ifndef __ESAM_H__
#define __ESAM_H__
#include "__def.h"
#include "oopType.h"
#ifdef __cplusplus
extern "C"
{
#endif

BOOL ESAM_Reset(uint8 *pbyKeyType,char *esam_client);	
BOOL TESAM_GetRandom( uint8 *prRand,uint8 byDataLen );
uint16 TESAM_AutoReport( uint16 wDataLen, uint8 *pData);
uint32 TESAM_SesionSetUpOrRecovery(uint16 wLen, uint8* pSendData, uint8* pRevData);
uint32 TESAM_MACVerify(uint8 *byCmdType,uint16 wCmdLen,uint8 *pSendBuf,uint16 wDataLen,uint8 *byMacType,uint16 wMACLen, uint8 *pRecBuf);
BOOL TESAM_VerifyMeterMAC(uint8 *pMerterNo,uint8 *pbyRand,uint8 *pSend,uint16 wDataLen);
uint16 TESAM_GetStationcMAC(uint8 *pbyRand,uint8 *pSend,uint16 wDataLen);
uint16 TESAM_CardInfo(uint8 ByTYPE,uint32 dwLen,uint8 *pData);
uint32 TESAM_Update(uint8 *byCmdType,uint16 wCmdLen,uint8 *pSendBuf,uint16 wDataLen,uint8 *pMacBuf,uint16 wMacLen);
uint16 TESAM_GetRtuMAC(uint8 byType,uint8 *pSend,uint16 wDataLen);
uint32 Meter_SessionSetResult(OOP_OCTETVAR512_T *pKey,uint8 *pDataBuf,uint8 wDataLen,uint8 *pMac,uint8 macNum,uint16 meterType,uint8 *RxSecBuf);
uint32 Meter_JustTimeData(OOP_OCTETVAR512_T *pSecPackage,uint8 *pdateTime,OOP_OCTETVAR512_T *pTaskData,uint8 *RxSecBuf);
uint32 Meter_SecPara0(OOP_OCTETVAR512_T *pSeesion,OOP_OCTETVAR512_T *pTaskData,uint8 *RxSecBuf);
uint32 Meter_SecPara1(OOP_OCTETVAR512_T *pSeesion,OOP_OCTETVAR512_T *pTaskData,uint8 *RxSecBuf);
uint32 Meter_SecPara2(OOP_OCTETVAR512_T *pSeesion,OOP_OCTETVAR512_T *pTaskData,uint8 *pEndata1,uint32 pEndataLen1,uint8 *RxSecBuf);
uint32 Meter_EnSec_Data(uint8 *pSendBuf,uint32 wDataLen,uint8 *RxBuf);
uint32 Meter_SessionSet(OOP_OCTETVAR512_T *pseesion,uint32 sesionNum,uint16 meterType,uint8 *RxSecBuf);
uint32 Meter_DataResult(uint8 *pSessionBuf,uint16 wDataLen,uint8 *pSecData,uint16 secNum,uint8 byType,uint8 *RxSecBuf);
uint16 TESAM_645EnSecTime(uint8 *ptime,OOP_OCTETVAR512_T *task,uint8 *pSecBuf,uint8 *pRnd,uint8 *Rxbuf);
uint16 TESAM_645Auth(uint8 *pMerterNo,uint8 *pbyRand,uint8 *pSend,uint16 wDataLen,uint8 *pSecData);
#ifdef __cplusplus
}
#endif

#endif
