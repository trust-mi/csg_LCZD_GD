#ifndef __CLASS_698_H_
#define __CLASS_698_H_
#define MAX_PARA_BUF_LEN	200
BOOL ComDCBIsValid(ComDCB *pPortcfg);

BOOL set_X_data_of_buf(uint8 *pInbuf,uint8 byoffset,uint8 *poutbuf);

uint16 Classx_1_get(uint16 oi,uint8 *pData);
BOOL Class_x_Set(uint32 oadd,uint8 *pData,DAR *rc);
BOOL Class_x_action(uint32 oadd,uint8 *pData);

BOOL Class6_Set(uint32 oadd,uint8 *pData,DAR *rc);

uint16 Class7_Get(uint32 oadd,uint32 dwOffset,uint8 *pData,uint32 dwMaxBufLen,BOOL *bNext);
BOOL Class7_Set(uint32 oadd,uint8 *pData,DAR *rc);
BOOL Class7_action(uint32 oadd,uint8 *pData,uint8 *pOutData,uint32 *poutLen);

uint16 Class8_Get(uint32 oadd,uint32 dwOffset,uint8 *pData,uint32 dwMaxBufLen,BOOL *bNext);
BOOL Class8_Set(uint32 oadd,uint8 *pData,DAR *rc);
BOOL Class8_action(uint32 oadd,uint8 *pData,uint8 *pOutData,uint32 *poutLen);
uint16 Class9_Get(uint32 oadd,uint32 dwOffset,uint8 *pData,uint32 dwMaxBufLen,BOOL *bNext);

BOOL Class9_Set(uint32 oadd,uint8 *pData,DAR *rc);
BOOL Class9_action(uint32 oadd,uint8 *pData,uint8 *pOutData,uint32 *poutLen);
uint16 Class10_Get(uint32 oadd,uint32 dwOffset,uint8 *pData,uint32 dwMaxBufLen,BOOL *bNext);
BOOL Class10_Set(uint32 oadd,uint8 *pData,DAR *rc);
BOOL Class10_action(uint32 oadd,uint8 *pData,uint8 *pOutData,uint32 *poutLen);
uint16 Class11_Get(uint32 oadd,uint32 dwOffset,uint8 *pData,uint32 dwMaxBufLen,BOOL *bNext);
BOOL Class11_Set(uint32 oadd,uint8 *pData,DAR *rc);
BOOL Class11_action(uint32 oadd,uint8 *pData,uint8 *pOutData,uint32 *poutLen);
uint16 Class12_Get(uint32 oadd,uint32 dwOffset,uint8 *pData,uint32 dwMaxBufLen,BOOL *bNext);
BOOL Class12_Set(uint32 oadd,uint8 *pData,DAR *rc);
BOOL Class12_action(uint32 oadd,uint8 *pData,uint8 *pOutData,uint32 *poutLen);
uint16 Class13_Get(uint32 oadd,uint32 dwOffset,uint8 *pData,uint32 dwMaxBufLen,BOOL *bNext);
BOOL Class13_Set(uint32 oadd,uint8 *pData,DAR *rc);
BOOL Class13_action(uint32 oadd,uint8 *pData,uint8 *pOutData,uint32 *poutLen);
uint16 Class18_Get(uint32 oadd,uint32 dwOffset,uint8 *pData,uint32 dwMaxBufLen,BOOL *bNext);
BOOL Class18_Set(uint32 oadd,uint8 *pData,DAR *rc);
BOOL Class18_action(uint32 oadd,uint8 *pData,uint8 *pOutData,uint32 *poutLen);
uint16 Class19_Get(uint32 oadd,uint32 dwOffset,uint8 *pData,uint32 dwMaxBufLen,BOOL *bNext);
BOOL Class19_Set(uint32 oadd,uint8 *pData,DAR *rc);
BOOL Class19_action(uint32 oadd,uint8 *pData,uint8 *pOutData,uint32 *poutLen);
uint16 Class20_Get(uint32 oadd,uint32 dwOffset,uint8 *pData,uint32 dwMaxBufLen,BOOL *bNext);
BOOL Class20_Set(uint32 oadd,uint8 *pData,DAR *rc);
uint16 Class21_Get(uint32 oadd,uint32 dwOffset,uint8 *pData,uint32 dwMaxBufLen,BOOL *bNext);
BOOL Class21_Set(uint32 oadd,uint8 *pData,DAR *rc);
BOOL Class21_action(uint32 oadd,uint8 *pData,uint8 *pOutData,uint32 *poutLen);
uint16 Class22_Get(uint32 oadd,uint32 wOffset,uint8 *pData,uint32 dwMaxBufLen,BOOL *bNext);
BOOL Class22_Set(uint32 oadd,uint8 *pData,DAR *rc);
BOOL Class22_action(uint32 oadd,uint8 *pData,uint8 *pOutData,uint32 *poutLen);
uint16 Class23_Get(uint32 oadd,uint32 dwOffset,uint8 *pData,uint32 dwMaxBufLen,BOOL *bNext);
BOOL Class23_Set(uint32 oadd,uint8 *pData,DAR *rc);
BOOL Class23_action(uint32 oadd,uint8 *pData,uint8 *pOutData,uint32 *poutLen);

uint16 Class24_Get(uint32 oadd,uint32 wOffset,uint8 *pData,uint32 dwMaxBufLen,BOOL *bNext);
BOOL Class24_Set(uint32 oadd,uint8 *pData,DAR *rc);
BOOL Class24_action(uint32 oadd,uint8 *pData,uint8 *pOutData,uint32 *poutLen);

uint16 Class25_Get(uint32 oadd,uint32 dwOffset,uint8 *pData,uint32 dwMaxBufLen,BOOL *bNext);
BOOL Class25_Set(uint32 oadd,uint8 *pData,DAR *rc);

uint16 Class26_Get(uint32 oadd,uint32 dwOffset,uint8 *pData,uint32 dwMaxBufLen,BOOL *bNext);
BOOL Class26_Set(uint32 oadd,uint8 *pData,DAR *rc);
#endif
