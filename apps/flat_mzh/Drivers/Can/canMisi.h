#ifndef _CANMISI_H_
#define _CANMISI_H_
#include "__def.h"

void  canMisiDaemon(void);
uint32 canMisiRead (uint16 wPortType,uint16 wPortNo,uint8 *pBuf,uint32 dwLen);
uint32 canMisiWrite(uint16 wPortType,uint16 wPortNo,uint8 *pBuf,uint32 dwLen,uint32 dwMode);

uint32 canMisiOpen(uint16 wPortType,uint16 wPortNo,TSerialCfg *pCfg);
uint32 canMisiCtrl(uint16 wPortType,uint16 wPortNo,uint32 EventID,size_t EventValue);

#endif
