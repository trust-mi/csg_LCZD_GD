/*
 * The interface for handing gpio by using sysfs
 * qianfan Zhao 2020-03-19
 */

#ifndef LIBSYSFS_GPIO_H
#define LIBSYSFS_GPIO_H

//.#include "../../flat/include/__def.h"
#include "__def.h"

#define IOCTL_GPIO_CTRL_GET_VALUE		_IOR('I', 0x02, unsigned long)
#define IOCTL_GPIO_GET_STATE			_IOR('I', 0x0f, unsigned long)

#define PINMODE_OUT	0
#define PINMODE_IN	1

#define PINPA(x)				(0 * 32 + (x))
#define PINPB(x)				(1 * 32 + (x))
#define PINPC(x)				(2 * 32 + (x))
#define PINPD(x)				(3 * 32 + (x))
#define PINPE(x)				(4 * 32 + (x))
#define PINPF(x)				(5 * 32 + (x))
#define PINPG(x)				(6 * 32 + (x))
#define PINPH(x)				(7 * 32 + (x))
#define PINPI(x)				(8 * 32 + (x))

/** gpio_export: echo 123 > "/sys/class/gpio/export"
 *  gpio_unxport: echo 123 > "/sys/class/gpio/unexport"
 *  gpio_pinmode: echo "in" > "/sys/class/gpio/123/direction"
 *  gpio_read: cat "/sys/class/gpio/123/value"
 *  gpio_write: echo 1 > "/sys/class/gpio/123/value"
 */
int gpio_export(int gpio);
int gpio_unexport(int gpio);
int gpio_pinmode(int gpio, int pinmode);
int gpio_read(int gpio);
int gpio_write(int gpio, int val);

/** gpio_is_exported: [ -d "/sys/class/gpio/123/direction" ]
 *  gpio_get_pinmode:
 *    pinmode=$(cat "/sys/class/gpio/123/direction")
 *    if [ $pinmode = "in" ] return PINMODE_IN; fi
 */
int gpio_is_exported(int gpio);
int gpio_get_pinmode(int gpio);
//当前HUB的控制在taskManager APP中实现
void Hub_Reset(void);
#endif

