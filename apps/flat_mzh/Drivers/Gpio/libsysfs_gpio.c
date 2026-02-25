/*
 * The interface for handing gpio by using sysfs
 * qianfan Zhao 2020-03-19
 2022.3.1 修正open close 不成对的情形
 */
#ifndef _MSC_VER
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <signal.h>
#include <unistd.h>
#include <linux/types.h>
#include <sys/select.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/ioctl.h>
#include <fcntl.h>
#include "hal.h"
#define LOG_ID "GPIO"
#include "libsysfs_gpio.h"

extern void Trace(char *szLogInfo,...);
#if ECU
int gpio_is_exported(int gpio)
{
	char buf[50];
	int gpiofd;

	snprintf(buf, sizeof(buf), "/sys/class/gpio/gpio%d/direction", gpio);
	gpiofd = open(buf, O_RDONLY);
	close(gpiofd);

	return !(gpiofd < 0);
}

int gpio_get_pinmode(int gpio)
{
	char buf[50], mode[16] = {0};
	int gpiofd, ret;

	snprintf(buf, sizeof(buf), "/sys/class/gpio/gpio%d/direction", gpio);
	gpiofd = open(buf, O_RDONLY);
	if(gpiofd < 0)
		return -1;

	ret = read(gpiofd, mode, sizeof(mode));
	close(gpiofd);

	if (ret < 0) {
		Trace("%d: Couldn't get gpiofd direction", gpio);
		return -1;
	}

	if (!strncmp(mode, "in", 2)) {
		return PINMODE_IN;
	} else if (!strncmp(mode, "out", 2)) {
		return PINMODE_OUT;
	} else {
		Trace("%d: Invalid mode %s", gpio, mode);
	}

	return -1;
}

int gpio_pinmode(int gpio, int dir)
{
	int gpiofd, ret = 0;
	char buf[50];

	snprintf(buf, sizeof(buf), "/sys/class/gpio/gpio%d/direction", gpio);
	gpiofd = open(buf, O_WRONLY);
	if(gpiofd < 0) {
		Trace("%s: Couldn't open gpiofd file", buf);
		return -1;
	}

	if (dir == PINMODE_OUT) {
		if (3 != write(gpiofd, "out", 3)) {
			Trace("%d: Couldn't set GPIO direction to out",gpio);
			ret = -1;
		}
	} else if (dir == PINMODE_IN) {
		if(2 != write(gpiofd, "in", 2)) {
			Trace("%d: Couldn't set GPIO directio to in",gpio);
			ret = -1;
		}
	} else {
		Trace("%d: Invalid dir %d", gpio, dir);
		ret = -1;
	}
	close(gpiofd);
	return ret;
}

int gpio_export(int gpio)
{
	int efd, ret;
	char buf[50];

	/* Quick test if it has already been exported */
	if (gpio_is_exported(gpio))
		return 0;

	efd = open("/sys/class/gpio/export", O_WRONLY);

	if(efd != (-1)) {
		sprintf(buf, "%d", gpio);
		ret = write(efd, buf, strlen(buf));
		close(efd);
		if(ret < 0) {			
			return -2;
		}
	} else {
		/* If we can't open the export file, we probably
		 * dont have any gpio permissions */
		return -1;
	}

	return 0;
}

int gpio_unexport(int gpio)
{
	int gpiofd, ret;
	char buf[50];

	gpiofd = open("/sys/class/gpio/unexport", O_WRONLY);
	if (gpiofd != (-1)) {
		sprintf(buf, "%d", gpio);
		ret = write(gpiofd, buf, strlen(buf));
		close(gpiofd);
	} else {
		/* If we can't open the export file, we probably
		 * dont have any gpio permissions */
		return -1;
	}
	return ret;
}

int gpio_read(int gpio)
{
	char buf[50], in[16];
	int nread, gpiofd;

	snprintf(buf, sizeof(buf), "/sys/class/gpio/gpio%d/value", gpio);
	gpiofd = open(buf, O_RDWR);
	if(gpiofd < 0) {		
		Trace("%s: GPIO Open failed", buf);
		return -1;
	}

	nread = read(gpiofd, in, sizeof(in));
	close(gpiofd);

	if(nread == -1){
		Trace("%d: GPIO Read failed", gpio);
		return -1;
	}

	return atoi(in);
}

int gpio_write(int gpio, int val)
{
	char buf[50], v[8];
	int ret, gpiofd;

	snprintf(buf, sizeof(buf), "/sys/class/gpio/gpio%d/value", gpio);
	gpiofd = open(buf, O_RDWR);
	if(gpiofd >= 0) {
		snprintf(v, sizeof(v), "%d", val);
		ret = write(gpiofd, v, 2); /* including '\0' */
		close(gpiofd);
		if(ret < 0) {
			Trace("%d: failed to set gpio", gpio);			
			return -1;
		}
		if(ret == 2) return 0;
	}
	Trace("%d: open %s failed", gpio, buf);
	return -1;
}
#endif

#if SCU
static int common_ioctl_rdwr(const char *dev, int cmd, int *arg)
{
int fd = open(dev, O_RDWR);
int ret = -1;

	if (fd < 0) 
	{
		Trace("open %s failed: %m\n", dev);
		return ret;
	}

	ret = ioctl(fd, cmd, arg);
	if (ret < 0) 
	{
		Trace("ioctl command %d to dev %s failed: %d\n",cmd, dev, ret);
	}

	close(fd);
	return ret;
}

#define HUB_IOCTL_ENABLE    _IOW('I', 1, __u8)
#define HUB_IOCTL_DISABLE    _IOW('I', 0, __u8)
#define HUB_GPIO_RST      1
#endif

void Hub_Reset(void)
{//非线程安全,只能由一个线程调用
#if(!MOS_MSVC)  
  #if ECU 
	#if ((VER_2022) && (!JZQ_2022))
	    struct tag_POWER_DEVICE * hubfd = NULL;		
		hubfd = (struct tag_POWER_DEVICE *)hal_device_get(HW_DEVICE_ID_POWER);
		if(NULL != hubfd)
		{
			int rec = hubfd->power_ply_vcc_out_set(hubfd,MODULE_USB_HUB,0);		
			//printf("hub off = %d \n",rec);	
			usleep(1000000);
			rec = hubfd->power_ply_vcc_out_set(hubfd,MODULE_USB_HUB,1);	
			usleep(1000000);
			printf("hub on = %d \n",rec);
			hal_device_release((struct tag_HW_DEVICE*)hubfd);
		}	
	#else
	    gpio_export(PINPH(1));
	    gpio_write(PINPH(1), 0);
	    usleep(1000000);
	    gpio_write(PINPH(1), 1);
	#endif
  #else
    int idx = HUB_GPIO_RST;
    common_ioctl_rdwr("/dev/hubrst", HUB_IOCTL_DISABLE, &idx);
	usleep(1000000);
    common_ioctl_rdwr("/dev/hubrst", HUB_IOCTL_ENABLE, &idx);
  #endif
#endif
}
#endif
