/*
	spi_acs.h
	底层交采通信SPI驱动
*/

#ifndef spi_acs_h
#define spi_acs_h


/* SPI上行/下行单帧大小 */
#define SPI_RX_MAX_LEN   1024
#define SPI_TX_MAX_LEN   512

 

/*
	初始化SPI总线(RN2026通讯)
*/
BOOL Init_SpiBus_For_JC(void);

/*
	发送数据给RN2026
*/
BOOL jcSpiBus_Tx(uint8 *pDat, uint16 len);

/*
	读取数据从RN2026
*/
BOOL jcSpiBus_Rx(uint8 *pDat, uint16 len);

BOOL ReInit_SpiBus_For_JC(void);
#endif



