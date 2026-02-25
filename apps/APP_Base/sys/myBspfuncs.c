///////////////////////////////////////////////////////////////
//	文 件 名 : myBspfuncs.c
//	文件功能 :
//	作    者 : 蒋剑跃
//	创建时间 : 2019年9月7日
//	项目名称 : Apps
//	操作系统 :
//	备    注 :
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "hal.h"

#if MOS_LINUX
static struct hal_device_power *hal_pwr = NULL;
static struct hal_device_led *hal_led = NULL;
static struct hal_device_audio *audio = NULL;
#endif

static void _beepInit(void)
{
#if MOS_LINUX
	if(NULL == audio)
		audio = (struct hal_device_audio *)hal_device_get("audio");
	if(audio)
		app_Trace("bee init success");
#endif
}

void Alarm_Led(BOOL isOn)
{
#if(!MOS_MSVC)
	struct led_on_off_radio radio;

	if(NULL == hal_led)
		hal_led = (struct hal_device_led *)hal_device_get("led");
    if(hal_led)
	{
		radio.light_off_time_10ms = 100;
		radio.light_on_time_10ms  = 100;

		if(isOn)
			hal_led->led_state_set(hal_led, LED_INDEX_ALARM, LED_TYPE_ON, LED_MODE_FLICKER, &radio, 5);
		else
			hal_led->led_state_set(hal_led, LED_INDEX_ALARM, LED_TYPE_OFF, LED_MODE_COM, &radio, 5);
	}
#endif
}

void _Beep_Ctrl(BOOL isOn)
{
#if MOS_LINUX
	if(NULL == audio)
		audio = (struct hal_device_audio *)hal_device_get("audio");
	if(NULL == audio)
		return;
	if (isOn)
		audio->set_buzzer_out(audio, 1, 0, 0);
	else
		audio->set_buzzer_out(audio, 0, 0, 0);
#endif
}

static void _gpio_AlarmInit(void)
{

}

void Alarm_Beep(uint8 byStatus)
{

}

///////////////////////////////////////////////////////////////
//	函 数 名 : RunLedSet
//	函数功能 : 运行灯设置
//	参数说明 : flag 1-闪烁 0-常亮
///////////////////////////////////////////////////////////////
void RunLedSet(uint8 flag)
{
#if(!MOS_MSVC)
	struct led_on_off_radio radio;

	if(NULL == hal_led)
		hal_led = (struct hal_device_led *)hal_device_get("led");
    if(hal_led)
	{
		radio.light_off_time_10ms = 100;
		radio.light_on_time_10ms  = 100;

		if(flag)
			hal_led->led_state_set(hal_led, 1, LED_TYPE_ON, LED_MODE_FLICKER, &radio, 5);
		else
			hal_led->led_state_set(hal_led, 1, LED_TYPE_ON, LED_MODE_COM, &radio, 5);
	}
#endif
}

#if MOS_MSVC
extern BYTE bspReadStatus(uint8 byType);
#endif
uint8 bspGetKey(void)
{
#if MOS_MSVC
	return bspReadStatus(2);
#else
	return 0;
#endif
}

//交直流状态读取
BOOL IsACSupply(void)
{
#if(!MOS_MSVC)
	/* 交流供电/直流供电未知,判掉掉电监测引脚 */
	int state = 0;

	if(NULL == hal_pwr)
		hal_pwr = (struct hal_device_power *)hal_device_get("power");

	if(hal_pwr)
	{
		hal_pwr->mode_get(hal_pwr, 0, &state);
	}
	return state!=0;
#else
	return TRUE;
#endif
}

void myBspInit(void)
{
#if(!MOS_MSVC)
	//PWR
	hal_pwr = (struct hal_device_power *)hal_device_get("power");
	if (!hal_pwr) {
		Trace("hal_device_get pwr failed");
	}
	hal_led = (struct hal_device_led *)hal_device_get("led");
	if (!hal_led) {
		Trace("hal_device_get led failed");
	}
#endif
	_gpio_AlarmInit();

	//蜂鸣器初始化
	_beepInit();
}


