#ifndef _MISI_H_
#define _MISI_H_
#include "__def.h"

#define  MODE_SIGNAL  0   //独占模式    （0），
#define  MODE_MASTER  1    //主模式     （1），
#define  MODE_SLAVE	  2    //从模式		（2）
/*---------------------------------------------------------------------------------------*/
/* 串口参数结构定义																		 */
/*---------------------------------------------------------------------------------------*/
typedef struct _TSerialCfg{
	uint8		byType;					/* 类型 1、HAL 型 ，0、ttyS0 */
	uint8		byMode;					//模式 0独占 1主 2从
	uint8		byCharSize;				/*每个字符的位数,=5,6,7,8*/		
	char		szDevName[53];			
	uint32		dwBaud;					/*波特率*/		
	//7,6:  00:无效		01:1位停止位 10:2位停止位 11: 1.5位停止位
	//5,4:  00:无效验   10:偶校验	 01:奇校验  
	//3,2: 工作模式		00:异步模式  01:同步模式  10: HDLC模式
	//1,0: RTS控制模式
	uint32		dwFlags;				/*校验位,停止位,流控制方式等*/
	uint16		wUART_MANGCommIdle;		/* 串口代理字节间通道空闲延时 */
	uint16		wUART_MANGFrameTimeout;	/* 串口代理帧超时 */
	FB_DH		fGetSerDevName;			//获得指定端口的设备名称
}TSerialCfg;


void  MisiDaemon(void);
uint32 MisiRead (uint16 wPortType,uint16 wPortNo,uint8 *pBuf,uint32 dwLen);
uint32 MisiWrite(uint16 wPortType,uint16 wPortNo,uint8 *pBuf,uint32 dwLen,uint32 dwMode);

uint32 MisiOpen(uint16 wPortType,uint16 wPortNo,TSerialCfg *pCfg);
uint32 MisiCtrl(uint16 wPortType,uint16 wPortNo,uint32 EventID,size_t EventValue);
void MisiClose(uint16 wPortType,uint16 wPortNo,TSerialCfg *pCfg);

uint8 Txd_GetAChar(uint32 wPortNo);
void Txd_PutAChar(uint32 wPortNo,uint8 ch);

uint32 Txd_GetChars(uint32 wPortNo,uint8 *pBuf,uint32 dwLen);
uint32 Txd_PutChars(uint32 wPortNo,uint8 *pBuf,uint32 dwLen);

void Rxd_PutAChar(uint32 wPortNo,uint8 ch);

uint32 Rxd_PutChars(uint32 wPortNo,uint8 *pBuf,uint32 dwLen);
uint32 Rxd_GetChars(uint32 wPortNo,uint8 *pBuf,uint32 dwLen);

#endif
