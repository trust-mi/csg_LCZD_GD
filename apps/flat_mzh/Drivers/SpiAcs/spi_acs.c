/*
	spi_acs.c
	底层API-SPI -ACS
*/
#ifndef _MSC_VER
#include <__def.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <fcntl.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <linux/types.h>
#include <linux/spi/spidev.h>
#include "spi_acs.h"
#include "../Gpio/libsysfs_gpio.h"

#define MHZ					(1000000)
#define KHZ					(1000)
#define MODE(x)				(x)

static const char *spidev[] =
{
	"/dev/ac0",
};

//驱动芯片选择
#define JC_spi_mode		MODE(1)
#define JC_spi_speed	(800*KHZ)
#define JC_spi_HiSpeed	(6*MHZ)

static int acs_fd = -1;
static uint8 spi_acs_null_buffer[8*1024 + 1];
extern void Trace(char *szLogInfo,...);
extern BOOL Is_fullduplex_with_mesurechip(void);

static int spitransfer(int spi, uint8_t *txbuf, uint8_t *rxbuf, int size)
{
struct spi_ioc_transfer xfer;

	memset(&xfer, 0x00, sizeof(xfer));
	xfer.bits_per_word = 8;
	xfer.tx_buf = (unsigned long)txbuf;
	xfer.rx_buf = (unsigned long)rxbuf;
	xfer.len = (uint32)size;

    if(Is_fullduplex_with_mesurechip())
	{
		if(xfer.rx_buf == (unsigned long)NULL)
		{
			xfer.rx_buf = (unsigned long)spi_acs_null_buffer;
		}
		if(xfer.tx_buf == (unsigned long)NULL)
		{
			xfer.tx_buf = (unsigned long)spi_acs_null_buffer;
			memset(spi_acs_null_buffer, 0x00, xfer.len);
		}
	}

	if (ioctl(spi, SPI_IOC_MESSAGE(1), &xfer) < 0) {
		Trace("spitransfer: %d", errno);
		return -1;
	}
	return 0;
}

/*2026改为DMA模式 无需发送两次 否则无法通信 该函数暂不使用*/
#if(FALSE)																
static int spitransfer_2(int spi, uint8_t *txbuf, uint8_t *rxbuf, int size)
{
struct spi_ioc_transfer xfer[2];
uint8_t FE[4] = {0xFE, 0xFE, 0xFE, 0xFE};

	memset(xfer, 0x00, sizeof(xfer));
	xfer[0].bits_per_word = 8;
	xfer[0].tx_buf = (unsigned long)FE;
	xfer[0].rx_buf = (unsigned long)rxbuf;
	xfer[0].len = sizeof(FE);

	if(Is_fullduplex_with_mesurechip())
	{
		if(xfer[0].rx_buf == (unsigned long)NULL)
		{
			xfer[0].rx_buf = (unsigned long)spi_acs_null_buffer;
		}
		if(xfer[0].tx_buf == (unsigned long)NULL)
		{
			xfer[0].tx_buf = (unsigned long)spi_acs_null_buffer;
			memset(spi_acs_null_buffer, 0x00, xfer[0].len);
		}
	}

	xfer[1].bits_per_word = 8;
	xfer[1].tx_buf = (unsigned long)txbuf;
	xfer[1].rx_buf = (unsigned long)rxbuf;
	xfer[1].len = (uint32)size;

	if(Is_fullduplex_with_mesurechip())
	{
		if(xfer[1].rx_buf == (unsigned long)NULL)
		{
			xfer[1].rx_buf = (unsigned long)spi_acs_null_buffer;
		}
		if(xfer[1].tx_buf == (unsigned long)NULL)
		{
			xfer[1].tx_buf = (unsigned long)spi_acs_null_buffer;
			memset(spi_acs_null_buffer, 0x00, xfer[1].len);
		}
	}
	
	if (ioctl(spi, SPI_IOC_MESSAGE(2), &xfer[0]) < 0) {
		return -1;
	}
	return 0;
}
#endif
/*	SPI总线配置 */
static int spibus_cfg(int fd, int speed_set, int mode_set)
{
uint8_t mode;

	if(fd < 0)
	{
		return -1;
	}

	if (ioctl(fd, SPI_IOC_RD_MODE, &mode) < 0) {
		return -1;
	}

	mode &= ~(SPI_CPOL | SPI_CPHA);
	mode |= (uint8_t)mode_set;

	if (ioctl(fd, SPI_IOC_WR_MODE, &mode) < 0) {
		return -1;
	}

	if (ioctl(fd, SPI_IOC_WR_MAX_SPEED_HZ, &speed_set) < 0) {
		return -1;
	}
	return 0;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _Init_SpiBus_For_JC
//	函数功能 : SCU交采通信初始化
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 : 2022年6月28日
//	返 回 值 : BOOL
//	参数说明 : void
///////////////////////////////////////////////////////////////
static BOOL _Init_SpiBus_For_JC(void)
{
	uint8 i;

	for(i=0;i<ArraySize(spidev);i++)
	{
		acs_fd = open(spidev[i], O_RDWR);
		if (acs_fd < 0)
		{
			Trace("SPIDev%d ERR",i);
			continue;
		}
		break;
	}
	if (spibus_cfg(acs_fd, JC_spi_speed, JC_spi_mode) < 0)
	{
		Trace("SPI ERR");
		close(acs_fd);
		acs_fd = -1;
		return FALSE;
	}
	else
	{
		return TRUE;
	}
	return FALSE;
}

static BOOL _reInit_SpiBus_For_JC(void)
{
	uint8 i;

	if (acs_fd >= 0)
	{
		close(acs_fd);
		acs_fd = -1;
	}
	
	for(i=0;i<ArraySize(spidev);i++)
	{
		acs_fd = open(spidev[i], O_RDWR);
		if (acs_fd >= 0)
			break;
		else
			Trace("SPIDev%d ERR",i);
	}
	if (i >= ArraySize(spidev))
		return FALSE;
	
	if (spibus_cfg(acs_fd, JC_spi_HiSpeed, JC_spi_mode) >= 0)
		return TRUE;
	else if (spibus_cfg(acs_fd, JC_spi_speed, JC_spi_mode) >= 0)
		return TRUE;
	else
	{
		Trace("reInit_SpiBus err");
		close(acs_fd);
		acs_fd = -1;
		return FALSE;
	}
}

BOOL _JC_SpiBus_Tx(uint8 *pDat, uint16 len)
{/*	发送数据给RN2026 */
int ret = -1;

	if(acs_fd < 0)
	{
		return FALSE;
	}
	{
		uint8 tx_buf[1024];
		uint8 FE[6]={0xFE,0xFE,0xFE,0xFE,0xFE,0xFE};
		memcpy(&tx_buf[0],&FE[0],6);
		memcpy(&tx_buf[6],pDat,len);
		ret = spitransfer(acs_fd,  &tx_buf[0], NULL, (len+6));
	}
	return (ret < 0) ? FALSE : TRUE;
}
static uint8 tmp_buf[8*1024+1];
BOOL _JC_SpiBus_Rx(uint8 *pDat, uint16 len)
{/*	读取数据从RN2026  */
BOOL ret = FALSE;

	if((acs_fd < 0) || (len > (uint16)(16*1024)))
	{
		return FALSE;
	}
	if(spitransfer(acs_fd, NULL, tmp_buf, len + 1) < 0)
	{
		Trace("spitransfer_recv Failed!");
	}
	else
	{
	    memcpy(pDat, tmp_buf , len);
		ret = TRUE;
	}
	return ret ;
}
#endif
#ifdef _MSC_VER
#include "__def.h"
#include "usrtime.h"
#include "usrfunc.h"
#include "usrdos.h"
#include "usros.h"
static int acs_fd = -1;
///////////////////////////////////////////////////////////////
//	函 数 名 : msvcInit_SpiBus_For_RN2026
//	函数功能 : MSVC环境下交采SPI初始化
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 : 2022年6月28日
//	返 回 值 : BOOL
//	参数说明 : void
///////////////////////////////////////////////////////////////
BOOL msvcInit_SpiBus_For_RN2026(void)
{
struct termios new_cfg,old_cfg;
int speed;

	acs_fd= open("/dev/ttyS0",O_RDWR|O_NOCTTY|O_NDELAY);
	if(acs_fd < 0)
	{
		return FALSE;
	}
	fcntl(acs_fd, F_SETFL, FNDELAY);
	if(tcgetattr(acs_fd,&old_cfg) != 0)
		return FALSE;
	new_cfg		= old_cfg;
	cfmakeraw(&new_cfg);
	new_cfg.c_cflag	&= ~CSIZE;
	switch(9600)
	{
	default:		speed	= B9600;	break;
	case 19200	:	speed	= B19200;	break;
	case 115200	:	speed	= B115200;	break;
	}
	cfsetispeed(&new_cfg,speed);
	cfsetospeed(&new_cfg,speed);//CDMA-B115200
	new_cfg.c_cflag		|= CS8;
	switch('E')
	{
	default:
	case 'E':
		new_cfg.c_cflag		|= PARENB;
		new_cfg.c_cflag		&= ~PARODD;
		new_cfg.c_cflag		|= INPCK;
		break;
	case 'O':
		new_cfg.c_cflag		|= (PARENB | PARODD);
		new_cfg.c_cflag		|= INPCK;
		break;
	case 'N':
		new_cfg.c_cflag		&= ~PARENB;
		new_cfg.c_cflag		&= ~PARODD;
		break;
	}
	new_cfg.c_cflag			&= ~CSTOPB;
	new_cfg.c_cc[VTIME]		= 0;
	new_cfg.c_cc[VMIN]		= 0;
	tcflush(acs_fd, TCIFLUSH);
	tcsetattr(acs_fd, TCSANOW, &new_cfg);
	return TRUE;
}
#endif

///////////////////////////////////////////////////////////////
//	函 数 名 : Init_SpiBus_For_JC
//	函数功能 : 交采接口SPI初始化
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 : 2022年6月28日
//	返 回 值 : BOOL
//	参数说明 : void
///////////////////////////////////////////////////////////////
BOOL Init_SpiBus_For_JC(void)
{
#ifdef _MSC_VER
	return msvcInit_SpiBus_For_RN2026();
#else
	return _Init_SpiBus_For_JC();
#endif
	return FALSE;
}

BOOL ReInit_SpiBus_For_JC(void)
{
#ifdef _MSC_VER
	return msvcInit_SpiBus_For_RN2026();
#else
	return _reInit_SpiBus_For_JC();
#endif
}

BOOL jcSpiBus_Tx(uint8 *pDat, uint16 len)
{
#ifndef _MSC_VER
	return _JC_SpiBus_Tx(pDat, len);
 #endif
	return FALSE;
}

BOOL jcSpiBus_Rx(uint8 *pDat, uint16 len)
{
#ifndef _MSC_VER
	return _JC_SpiBus_Rx(pDat, len);
#endif
	return FALSE;
}
