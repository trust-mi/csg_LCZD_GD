/**
*********************************************************************
* @copyright Copyright(C) 2018 China Electric Power Research Institute
* All rights reserved.
* @file    hal.h
* @brief  硬件接口层基础数据结构定义及接口声明
* @note  硬件接口层基础数据结构定义及接口声明
* @warning  无
* @date    07/29/2018
*********************************************************************
*/

#ifndef __HAL_H__
#define __HAL_H__
#include "__def.h"

#if ECU

#ifdef __cplusplus
extern "C" {
#endif

#define HW_MODULE_MAXDEVICES		(64)

#define CAN0_DEVICE_ID_STR			"can0"
#define HW_DEVICE_ID_WATCHDOG      	"drv_watchdog"
#define HW_DEVICE_ID_POWER			"power"
#define HW_DEVICE_ID_LED			"led"					//指示灯
#define UART_232_DEVICE_ID_STR      "uart_232"				/* 232串口  */
#define HW_DEVICE_ID_CLOSING        "drv_closing"			//合闸及告警
#define HW_DEVICE_ID_DEVINFO   		"devinfo"				//设备信息模块
#define STATUS_SIGNAL_DEVICE_ID_STR "status_signal"         //状态信号
#define HW_DEVICE_ID_ADC			"adc"	
	
struct tag_HW_DEVICE;

typedef struct tag_HW_DEVICE 
{ 
    void *pModule;      /**< 设备所属模块对象指针 */
    int nVer;                           /**< 设备接口版本号 */
    const char *szDeviceID;             /**< 设备ID名 */
}HW_DEVICE_T;

enum {
	HAL_UART_PARITY_NONE,
	HAL_UART_PARITY_ODD,
	HAL_UART_PARITY_EVEN,
};

struct hal_module {
	const char	*name;
	uint32	version;
	const char	*author;
	uint32	factory;
	const char	*build_date;
	uint32	nDevNum;			//模块包含的硬件设备数
	char	**szdevices;
	
//	int	(*open)(struct hal_module **module, const char *device_id,struct hal_device **device);
//	int	(*close)(struct hal_module **module,struct hal_device *device);
};

//#if(!MOS_MSVC)

struct hal_device_uart {
	HW_DEVICE_T base;
	int (*set_param)(struct hal_device_uart *uart, uint32 baud,
			 uint32 databits, uint32 stopbits, int parity);
	int (*recv)(struct hal_device_uart *uart, uint8 *buf, uint32 len);
	int (*send)(struct hal_device_uart *uart, const uint8 *buf, int len);
	int (*getfd)(struct hal_device_uart *uart);
};
//#endif

struct tag_HW_DEVICE;
struct tag_HW_MODULE;

struct hal_device_devinfo {
	struct tag_HW_DEVICE base;

	int (*read_appid)(struct hal_device_devinfo *devinfo,
			  const char *appname, char *appid_buf, int bufsize);
	int (*write_appid)(struct hal_device_devinfo *devinfo,
			   const char *appname, const char *appid_buf, int bufsize);
};

typedef struct tag_WATCHDOG_DEVICE
{
    HW_DEVICE_T base;
    /**
    * @brief 设置看门狗溢出时间
    * @param[in] dev: 设备描述
    * @param[in] period: 超时时间，取值范围[1,3600]，单位：秒
    * @return 成功返回SUCCEED； 失败返回小于0错误代号
    */
    int (*watchdog_set_period)(struct tag_WATCHDOG_DEVICE *dev, 
                               unsigned int period);
    /**
    * @brief 喂狗操作
    * @param[in] dev: 设备描述
    * @return 成功返回SUCCEED； 失败返回小于0错误代号
    */
    int (*watchdog_clear)(struct tag_WATCHDOG_DEVICE *dev);
    /**
    * @brief 看门狗复位
    * @param[in] dev: 设备描述
    * @return 成功返回SUCCEED； 失败返回小于0错误代号
    */
    int (*watchdog_rst)(struct tag_WATCHDOG_DEVICE *dev);
    /**
    * @brief 读取看门狗运行时间
    * @param[in] dev: 设备描述
    * @return 成功返回运行秒数； 失败返回小于0错误代号
    */
    int (*watchdog_get_runsec)(struct tag_WATCHDOG_DEVICE *dev);
}WATCHDOG_DEVICE;


typedef enum///<校验
{
	POWER_MAIN=0,
	POWER_BACKUP,
} POWER_ID_E;

typedef enum///<校验
{
	USB_NO =0,
	MODULE_1,
	MODULE_2,
	MODULE_3,
	MODULE_4,
	MODULE_5,
	MODULE_BT,
	MODULE_USB_HUB,
} MODULE_ID_E;

typedef struct tag_POWER_DEVICE
{
	struct tag_HW_DEVICE    base;
	/**
	* @brief 获取系统电源状态
	* @param[in] dev: 设备描述
	* @param[in] power_id 主电源ID 或备用电源ID
	* @param[out] state: 电源状态，1有电，0 掉电
	* @return成功返回ERR_OK；失败返回错误码。详见：附录1。*/
	int32 (*power_power_state_get)(struct tag_POWER_DEVICE *dev, uint8 power_id,int32*state);
	/**
	* @brief 备用电源充电控制
	* @param[in] dev: 设备描述
	* @param[in] type: 0：备用电池， 1：法拉电容
	* @param[in] val: 0：不充电， 1：充电
	* @return成功返回ERR_OK；失败返回错误码。详见：附录1。
	*/
#if(VER_2022 == NO)	
	int32 (*power_battery_charge_set)(struct tag_POWER_DEVICE *dev, uint8 type, uint8 val);
#endif
	/**
	* @brief 备用电源供电控制
	* @param[in] dev: 设备描述
	* @param[in] type: 0：备用电池， 1：法拉电容
	* @param[in] val: 0：关闭供电， 1：供电
	* @return成功返回ERR_OK；失败返回错误码。详见：附录1。
	*/
	int32 (*power_battery_out_set)(struct tag_POWER_DEVICE *dev, uint8 type, uint8 val);
	/**
	* @brief 扩展模块电源控制
	* @param[in] dev: 设备描述
	* @param[in] module_id：5个模块+1个蓝牙+usb hub
	* @param[in] val: 0：关闭， 1：开启
	* @return成功返回ERR_OK；失败返回错误码。详见：附录1。
	*/
	int32 (*power_ply_vcc_out_set)(struct tag_POWER_DEVICE *dev,uint8 module_id,uint8 val);

	/**
	* @brief 扩展模块电源控制
	* @param[in] dev: 设备描述
	*@param[in] module_id：5个模块+1个蓝牙+usb hub
	* @param[in] val: 0：关闭， 1：开启
	* @return成功返回ERR_OK；失败返回错误码。详见：附录1。
	*/
	int32 (*power_ply_vcc_state_get)(struct tag_POWER_DEVICE *dev,uint8 module_id,int32*state);
// 用户扩展部分
}POWER_DEVICE_T;

//LED控制
typedef enum {//<LED状态
	LED_OFF =0,    
	LED_ON
}LED_TYPE_E;

typedef enum {//<运行模式
    COM_MODE =0,
    FLICKER_MODE,
}MODE_TYPE_E;

typedef struct{
	uint32 light_on_time;  //<点亮时间,单位10ms
	uint32 light_off_time; //<熄灭时间,单位10ms
}LED_ON_OFF_RATIO_E;

typedef enum{
    EMLED_RUN =1,           //<运行灯
    EMLED_ALARM,            //<告警灯
    EMLED_PC,               //<功控灯
    EMLED_EC,               //<电控灯
    EMLED_ES,               //<保电灯
    EMLED_OL,               //<在线灯    
	EMLED_SIGG,				//<信号强度绿灯
    EMLED_SIGR,				//<信号强度红灯
    EMLED_DR,               //<下行接收灯
    EMLED_DT,               //<下行发送灯
    EMLED_UR,               //<上行接收灯 
    EMLED_UT,               //<上行发送灯
    EMLED_485IR,            //< 485-1接收灯
    EMLED_485IT,            //< 485-1发送灯
    EMLED_485IIR,           //< 485-2接收灯
    EMLED_485IIT,           //< 485-2发送灯
    EMLED_ROUND1G,          //<轮次1绿灯
    EMLED_ROUND1R,          //<轮次1红灯
    EMLED_ROUND2G,          //<轮次2绿灯
    EMLED_ROUND2R,          //<轮次2红灯
    EMLED_ROUND3G,          //<轮次3绿灯
	EMLED_ROUND3R,          //<轮次3红灯
    EMLED_ROUND4G,          //<轮次4绿灯
    EMLED_ROUND4R,          //<轮次4红灯
	EMLED_ROUND5G,          //<轮次5绿灯
    EMLED_ROUND5R,          //<轮次5红灯
    EMLED_ROUND6G,          //<轮次6绿灯
    EMLED_ROUND6R,          //<轮次6红灯
    EMLED_ROUND7G,          //<轮次7绿灯
    EMLED_ROUND7R,          //<轮次7红灯
    EMLED_ROUND8G,          //<轮次8绿灯 
    EMLED_ROUND8R,          //<轮次8红灯
    EMLED_RADIOTX,          //<电台发送灯
    EMLED_RADIORX,          //<电台接收灯
    EMLED_RADIOTEL,			//<电台通话灯
}LED_INDEX_E;

typedef struct tag_LED_DEVICE{
	struct tag_HW_DEVICE	base;
	/**
	* @brief 配置LED状态
	* @param[in] dev: 设备描述
	* @param[in] index: LED灯序号
	* @param[in] state: LED灯状态
	* @param[in] mode: 配置模式（电平/闪烁模式）
	* @param[in] ratio: 亮灭时间(单位：10ms)
	* @param[in] flicker_count: 闪烁次数
	* @return成功返回ERR_OK；失败返回错误码。
	*/
	int32 (*led_state_set)(struct tag_LED_DEVICE *dev, LED_INDEX_E index, LED_TYPE_E state, MODE_TYPE_E mode, LED_ON_OFF_RATIO_E* ratio, uint32 flicker_count);
	// 用户扩展部分
}LED_DEVICE_T;

typedef enum{//合闸模式
	CLOSING_PULSE = 0,
	CLOSING_LEVEL,
}CLOSING_MODE_E;

typedef enum{//动作控制
	CLOSING_TURN_ON = 0,
	CLOSING_TURN_OFF,
}CLOSING_TURN_E;

typedef struct tag_CLOSING_DEVICE{
	struct tag_HW_DEVICE  base;
	/**
	* @brief 设置合闸继电器输出模式
	* @param[in] dev: 设备描述
	* @param[in] mode: 合闸模式
	* @return成功返回ERR_OK；失败返回错误码。
	*/
	int32 (*closing_mode_set)(struct tag_CLOSING_DEVICE *dev,CLOSING_MODE_E mode);
	/**
	* @brief 设置合闸继电器输出脉冲宽度
	* @param[in] dev: 设备描述
	* @param[in] period: 合闸继电器输出脉冲宽度,单位:ms，默认300ms
	* @return成功返回ERR_OK；失败返回错误码。
	*/
	int32 (*closing_pulse_width_set)(struct tag_CLOSING_DEVICE *dev,uint32 pulse_width);
	/**
	* @brief 获取跳闸接线状态
	* @param[in] dev: 设备描述
	* @param[out] state: 接线状态,bit0.....bit(n-1)按位表示1~n轮接线状态,1有接线,0无接线
	* @return成功返回ERR_OK；失败返回错误码。
	*/
	int32 (*closing_line_state_get)(struct tag_CLOSING_DEVICE *dev,uint32 *state);
	/**
	* @brief 合闸继电器输出控制
	* @param[in] dev: 设备描述
	* @param[in] id: 1~n为n轮合闸
	* @param[in] turn: 动作控制
	* @return成功返回ERR_OK；失败返回错误码。
	*/
	int32 (*closing_turn)(struct tag_CLOSING_DEVICE *dev,uint8 id,CLOSING_TURN_E turn);
	/**
	* @brief 告警继电器输出控制
	* @param[in] dev: 设备描述
	* @param[in] turn: 动作控制
	* @return成功返回ERR_OK；失败返回错误码。
	*/
	int32 (*closing_turn_alarm)(struct tag_CLOSING_DEVICE *dev,CLOSING_TURN_E turn);

	//用户扩展部分
}CLOSING_DEVICE_T;

typedef struct tag_DEVINFO_DEVICE
{
	struct tag_HW_DEVICE    base;
	/**
	* @brief读取appid
	* @param[in] appname: app英文名称
	* @param[out] appid: 对应app的ID信息
	* @param[in] max_appid_size: 存放appid的缓冲区大小
	* @return成功返回ERR_OK；失败返回错误码。
	*/
	int32 (*devinfo_read_appid)(struct tag_DEVINFO_DEVICE *dev, const uint8 *appname, uint8 *appid, int32 max_appid_size);

	/**
	* @brief写appid
	* @param[in] appname: app英文名称
	* @param[in] appid: 对应app的ID信息
	* @param[in] appid_size: appid的大小
	* @return成功返回ERR_OK；失败返回错误码。
	*/
	int32 (*devinfo_write_appid)(struct tag_DEVINFO_DEVICE *dev, const uint8 *appname, const uint8 *appid, int32 appid_size);

	/**
	* @brief读取内核大小
	* @return返回内核大小。
	*/
	int32 (*devinfo_get_kernel_size)(struct tag_DEVINFO_DEVICE *dev);

	/**
	* @brief 读取内核数据
	* @param[out] read_buf: 读取内核数据的buffer
	* @param[in] read_len: 读取一定大小的内核数据
	* @param[in] offset: 读取内核数据的起始偏移
	* @return成功返回大于0的数据长度，失败返回错误码。
	*/
	int32 (*devinfo_read_kernel_data)(struct tag_DEVINFO_DEVICE *dev, uint8 *read_buf, uint32 read_len, uint32 offset);

	/**
	* @brief读取bootloader大小
	* @return返回bootloader大小。
	*/
	int32 (*devinfo_get_bootloader_size)(struct tag_DEVINFO_DEVICE *dev);

	/**
	* @brief 读取bootloader数据
	* @param[out] read_buf: 读取bootloader数据的buffer
	* @param[in] read_len: 读取一定大小的bootloader数据
	* @param[in] offset: 读取bootloader数据定的起始偏移
	* @return成功返回大于0的数据长度，失败返回错误码。
	*/
	int32 (*devinfo_read_bootloader_data)(struct tag_DEVINFO_DEVICE *dev, uint8 *read_buf, uint32 read_len, uint32 offset);

	/**
	* @brief 读取BootLoader签名id
	* @param[out] cert_id: 读取BootLoader签名id的缓冲区
	cert_id = NULL,获取BootLoader签名id的长度
	* @return成功返回大于0的BootLoader签名id的长度，失败返回错误码。
	*/
	int32 (*devinfo_read_bootloader_cert_id)(struct tag_DEVINFO_DEVICE *dev, uint8 * cert_id);

	/**
	* @brief 读取BootLoader签名
	* @param[out] cert_buf: 读取签名数据的缓冲区
	cert_buf = NULL,获取bootloader签名长度
	* @return成功返回大于0的数据签名长度，失败返回错误码。
	*/
	int32 (*devinfo_read_bootloader_sign)(struct tag_DEVINFO_DEVICE *dev, uint8 *cert_buf);

	/**
	* @brief 读取内核签名id
	* @param[out] cert_id: 读取内核签名id的缓冲区
	cert_id = NULL,获取内核签名id的长度
	* @return成功返回大于0的内核签名id的长度，失败返回错误码。
	*/
	int32 (*devinfo_read_kernel_cert_id)(struct tag_DEVINFO_DEVICE *dev, uint8 * cert_id);

	/**
	* @brief 读取内核签名
	* @param[out] cert_buf: 读取内核签名的缓冲区
	cert_buf = NULL,获取内核签名的长度
	* @return成功返回大于0的内核签名的长度，失败返回错误码。
	*/
	int32 (*devinfo_read_kernel_sign)(struct tag_DEVINFO_DEVICE *dev, uint8 * cert_buf);

	/** 
	* @brief 读取 APP 许可信息 
	* @param[in] appno: app 编号 
	* @param[out] appname: 对应 app 的名称
	* @param[out] license: 对应 app 的许可信息 
	* @param[in] max_license_size: 存放 license 的缓冲区大小 
	* @return 成功返回 ERR_OK；失败返回错误码。 
	*/
	int32 (*devinfo_read_applicense)(struct tag_DEVINFO_DEVICE *dev, const char *appno, char *appname,char *license, int32 max_license_size); 

	/** 
	* @brief 写 app 许可信息 
	* @param[in] appno: app 编号	
	* @param[in] appname: 对应 app 的名称
	* @param[in] license: 对应 app 的许可信息 
	* @param[in] license_size: app 许可信息的大小 
	* @return 成功返回 ERR_OK；失败返回错误码。
	*/ 
	int32 (*devinfo_write_applicense)(struct tag_DEVINFO_DEVICE *dev, const char *appno, const char *appname, const char *license, int32 license_size);

	/** 
	* @brief 当前 app 许可数量 
	* @return 返回当前app许可数量
	*/ 
	uint32 (*devinfo_applicense_count)( struct tag_DEVINFO_DEVICE *dev);

	/** 
	* @brief 按序号读取 APP 许可信息 
	* @param[in] index: 序号（从0开始） 
	* @param[out] appno: 对应 app 的编号 
	* @param[out] appname: 对应 app 的名称  
	* @param[out] license: 对应 app 的许可信息 
	* @param[in] max_license_size: 存放 license 的缓冲区大小 
	* @return 成功返回 ERR_OK；失败返回错误码。
	*/
	int32 (*devinfo_read_applicense_index)(struct tag_DEVINFO_DEVICE *dev, uint32 index, char *appno, char *appname, char *license, int32 max_license_size);
	// 用户扩展部分
		/**
	* @brief 获取终端设备类型
	* @return成功返回大于0的类型值,0x1NXXXXXX表示集中器类终端(例如:0x11XXXXXX表示I型集中器、0x12XXXXXX表示II型集中器),
	                               0x2NXXXXXX表示专变类终端(例如:0x21XXXXXX表示I型专变、0x22XXXXXX表示II型专变、0x23XXXXXX表示III型专变),
								   0x3NXXXXXX表示能源控制器类终端(例如:0x31XXXXXX表示能源控制器专变),其中XXXXXX为厂家自定义;失败返回错误码。
	*/
	int32 (*devinfo_get_device_type)(struct tag_DEVINFO_DEVICE *dev);

	//获取cpu温度
	int32 (*devinfo_get_cpu_temperature)(struct tag_DEVINFO_DEVICE *dev);
}DEVINFO_DEVICE_T;

//CAN接口
typedef struct tag_CAN_DEVICE{
	struct tag_HW_DEVICE base;
	/**
	* @brief 设置CAN通信参数
	* @param[in] dev: 设备描述
	表C.19（续）
	接口名称	接口定义
	CAN驱动接口	* @param[in] baud 波特率
	* @return成功返回ERR_OK；失败返回错误码。详见：附录。
	*/
	int32 (*can_param_set)(struct tag_CAN_DEVICE *dev, uint32 baud);

	/**
	* @brief 从CAN接收数据
	* @param[in] dev: 设备描述
	* @param[out] buf 接收缓存区
	* @param[in] len 缓存区长度
	* @return 成功返回大于0的数据长度，失败返回错误码。详见：附录。
	*/
	int32 (*can_data_recv)(struct tag_CAN_DEVICE *dev, uint8*buf, uint32 len);

	/**
	* @brief 通过CAN发送数据
	* @param[in] dev: 设备描述
	* @param[in] buf 发送缓存区
	* @param[in] len 缓存区长度
	* @return成功返回ERR_OK；失败返回错误码。详见：附录。
	*/

	int32 (*can_data_send)(struct tag_CAN_DEVICE *dev, const uint8*buf, int32 len);
	/**
	* @brief 获取CAN句柄
	* @param[in] dev: 设备描述
	* @return返回CAN打开时的句柄值（正常>0，异常<=0）。
	*/

	int32 (*can_get_handle)(struct tag_CAN_DEVICE *dev);
	/**
	* @brief 获取CAN口状态
	* @param[in] dev: 设备描述
	* @return返回CAN口当前状态（正常>=0，异常<0）。
	*/
	int32 (*can_get_status)(struct tag_CAN_DEVICE *dev);

	// 用户扩展部分???
}CAN_DEVICE_T;

typedef enum{
    EMADC_RTCVOL_CHANNEL = 0,		//时钟电池ADC通道号
    EMADC_BATVOL_CHANNEL,			//备用电池ADC通道号
	EMADC_TEMP_CHANNEL,				//温度传感器ADC通道号单位 0.1°
	EMADC_CAPVOL_CHANNEL,			//超级电容电压
    EMADC_MAX_CHANNEL =255,			//ADC通道号最大限定值
} ADC_CHANNEL_E;

typedef struct tag_ADC_DEVICE{
	struct tag_HW_DEVICE    base;
	/**
	* @brief 获取指定ADC通道数据
	* @param[in] dev: 设备描述
	* @param[in] index: ADC通道序号（0~max）
	* @param[out] data: ADC通道数据（单位：mv）
	* @note pData返回转换之后的模拟电压值，单位为mv，不能直接返回ADC采样的寄存器数字量
	* @return 成功返回ERR_OK；失败返回错误码。
	*/
	int32 (*adc_volt_read)(struct tag_ADC_DEVICE *dev, ADC_CHANNEL_E index, int32* data);
	// 用户扩展部分
}ADC_DEVICE_T;

//状态信号驱动接口 门节点、上盖触点
typedef struct tag_STATUS_SIGNAL_DEVICE{
	struct tag_HW_DEVICE base;
	/**
	* @brief 获取门节点、上盖触点等状态信号数据
	* @param[in] dev: 设备描述
	* @param[in] status: 状态数据,按位表示
	bit0:门节点; bit1:上盖触点; bit2:端尾盖触点,其他保留;
	值为0表示分，值为1表示合
	* @return成功返回ERR_OK；失败返回错误码。详见：附录。
	*/
	int32 (*status_signal_get)(struct tag_STATUS_SIGNAL_DEVICE *dev, uint32 *status);

	// 用户扩展部分
}STATUS_SIGNAL_DEVICE_T;

struct lcd_pixel_info {
	uint32			row;
	uint32			col;
};
#if 0
struct hal_device_lcd {
	struct tag_HW_DEVICE base;

	int (*backlight_set)(struct hal_device_lcd *lcd, int ison);
	/* level: from 0 to 15 */
	int (*ctrst_set)(struct hal_device_lcd *lcd, int level);
	/* val: from 0 to 3 */
	int (*gray_set)(struct hal_device_lcd *lcd, uint32 val);
	/* val: from 0 to 3 */
	int (*tempcompensation_set)(struct hal_device_lcd *lcd, uint32 val);

	int (*info_get)(struct hal_device_lcd *lcd, struct lcd_pixel_info *info);
	int (*draw)(struct hal_device_lcd *lcd, uint32 rs, uint32 cs,
		    uint32 re, uint32 ce, const uint8 *buf, int size);

	int (*reset)(struct hal_device_lcd *lcd);
	int (*state_get)(struct hal_device_lcd *lcd, uint8 *is_normal);

	int (*activeid_set)(struct hal_device_lcd *lcd, uint32 activeid);
	int (*activeid_get)(struct hal_device_lcd *lcd, uint32 *activeid);

	uint32 app_registed_id;
};


struct cached_key_event {
	uint8			key;
	uint8			status;
};

struct hal_device_key {
	struct tag_HW_DEVICE base;

	int (*get)(struct hal_device_key *key, struct cached_key_event *buf,
		   uint32 size);
};
#endif
/**
*********************************************************************
* @brief       hal库初始化
* @param[in]   无
* @param[out]  无
* @return      成功返回0; 失败返回小于0错误编号
* @note        函数的应用编程手册（详细描述函数的使用说明）
* @warning     注意事项
*********************************************************************
*/
int hal_init(void);

/**
*********************************************************************
* @brief       获取设备驱动
* @param[in]  device_id: 设备名称
* @param[out]  无
* @return      成功返回设备操作函数接口; 失败返回NULL
* @note        函数的应用编程手册（详细描述函数的使用说明）
* @warning     注意事项
*********************************************************************
*/
//struct tag_HW_DEVICE *hal_device_get(const char *device_id);

/**
*********************************************************************
* @brief       关闭设备并释放设备驱动
* @param[in]  dev: 设备指针
* @param[out]  无
* @return      成功返回SUCCEED; 失败返回错误编号
* @note        函数的应用编程手册（详细描述函数的使用说明）
* @warning     注意事项
*********************************************************************
*/
//int hal_device_release(struct tag_HW_DEVICE* dev);

/**
*********************************************************************
* @brief       驱动库退出
* @param[in]  无
* @param[out]  无
* @return      成功返回0; 失败返回小于0错误编号
* @note        函数的应用编程手册（详细描述函数的使用说明）
* @warning     注意事项
*********************************************************************
*/
int hal_exit(void);

#define  ERR_OK       (0)
#define  ERR_NORMAL   (-1)   /**一般性错误**/
#define  ERR_PTR      (-2)   /**错误指针**/
#define  ERR_O_RANGE  (-3)
#define  ERR_LOCK     (-4)
#define  ERR_MEM      (-5)
#define  ERR_ACCESS   (-6)
#define  ERR_TYPE     (-7)
#define  ERR_ITEM     (-8)

/******************************************** euler ********************************************/
#ifndef HAL_MODULE_H_
/*
 * @module:	设备所属模块对象指针
 * @version:	设备接口版本号
 * @device_id:	设备ID名
 */
struct hal_device {
	void			*module;
	uint32		version;
	const char		*device_id;
};
#endif

/*
 * The user interface.
 */
int hal_init(void);
int hal_exit(void);

struct hal_device *hal_device_get(const char *device_id);
int hal_device_release(struct hal_device *device);

/*
 * HAL uart device
 */
#if 0
enum {
	HAL_UART_PARITY_NONE,
	HAL_UART_PARITY_ODD,
	HAL_UART_PARITY_EVEN,
};

struct hal_device_uart {
	struct hal_device base;

	int (*set_param)(struct hal_device_uart *uart, uint32 baud,
			 uint32 databits, uint32 stopbits, int parity);
	int (*recv)(struct hal_device_uart *uart, uint8 *buf, uint32 len);
	int (*send)(struct hal_device_uart *uart, const uint8 *buf, int len);
	int (*getfd)(struct hal_device_uart *uart);
};
#endif

/*
 * HAL power device
 */

enum {
	HAL_DEVICE_POWER_MODULE_START = 0,
	HAL_DEVICE_POWER_MODULE_1 = 1,
	HAL_DEVICE_POWER_MODULE_2,
	HAL_DEVICE_POWER_MODULE_3,
	HAL_DEVICE_POWER_MODULE_4,
	HAL_DEVICE_POWER_MODULE_5,
	HAL_DEVICE_USBHUB_RST,
	HAL_DEVICE_POWER_MODULE_MAX_NUMBER,
};

struct hal_device_power {
	struct hal_device base;

	int (*mode_get)(struct hal_device_power *power, uint8 powerid, int *mode);
	int (*battery_out_set)(struct hal_device_power *power,
			       uint8 type, uint8 val);
	int (*module_power_set)(struct hal_device_power *power,
				uint8 module, uint8 val);
	int (*module_power_get)(struct hal_device_power *power,
				uint8 module, int *val);
};

#if 0
struct lcd_pixel_info {
	uint32			row;
	uint32			col;
};
#endif

struct hal_device_lcd {
	struct hal_device base;

	int (*backlight_set)(struct hal_device_lcd *lcd, int ison);
	/* level: from 0 to 15 */
	int (*ctrst_set)(struct hal_device_lcd *lcd, int level);
	/* val: from 0 to 3 */
	int (*gray_set)(struct hal_device_lcd *lcd, uint32 val);
	/* val: from 0 to 3 */
	int (*tempcompensation_set)(struct hal_device_lcd *lcd, uint32 val);

	int (*info_get)(struct hal_device_lcd *lcd, struct lcd_pixel_info *info);
	int (*draw)(struct hal_device_lcd *lcd, uint32 rs, uint32 cs, 
		    uint32 re, uint32 ce, const uint8 *buf, uint32 size); //size_t size;

	int (*reset)(struct hal_device_lcd *lcd);
	int (*state_get)(struct hal_device_lcd *lcd, uint8 *is_normal);

	int (*activeid_set)(struct hal_device_lcd *lcd, uint32 activeid);
	int (*activeid_get)(struct hal_device_lcd *lcd, uint32 *activeid);

	uint32 app_registed_id;
};

struct cached_key_event {
	uint8			key;
	uint8			status;
};

struct hal_device_key {
	struct hal_device base;

	int (*get)(struct hal_device_key *key, struct cached_key_event *buf,
		   uint32 size);
};

//#include "hal_devtype_code.h"
#if 0
struct hal_device_devinfo {
	struct hal_device base;

	int (*read_appid)(struct hal_device_devinfo *devinfo,
			  const char *appname, char *appid_buf, int bufsize);
	int (*write_appid)(struct hal_device_devinfo *devinfo,
			   const char *appname, const char *appid_buf, int bufsize);

	/* get kernel size and data */
	int (*get_kl_size)(struct hal_device_devinfo *devinfo);
	int (*read_kl_data)(struct hal_device_devinfo *devinfo,
			    uint8 *buf, uint32 bufsz, uint32 offset);

	/* get bootloader size and data */
	int (*get_bl_size)(struct hal_device_devinfo *devinfo);
	int (*get_bl_data)(struct hal_device_devinfo *devinfo,
			   uint8 *buf, uint32 bufsz, uint32 offset);

	/* get bootloader cert id and sign */
	int (*read_bl_cert_id)(struct hal_device_devinfo *devinfo, uint8 *id);
	int (*read_bl_sign)(struct hal_device_devinfo *devinfo, uint8 *buf);

	/* read kernel cert id and sign */
	int (*read_kl_cert_id)(struct hal_device_devinfo *devinfo, uint8 *id);
	int (*read_kl_sign)(struct hal_device_devinfo *devinfo, uint8 *buf);

	/* reading applicense */
	int (*read_applicense)(struct hal_device_devinfo *devinfo, const char *appno,
			       char *appname, char *license, int max_license_sz);
	int (*write_applicense)(struct hal_device_devinfo *devinfo, const char *appno,
				const char *appname, const char *license, int license_sz);
	uint32 (*get_applicense_count)(struct hal_device_devinfo *devinfo);
	int (*read_applicense_index)(struct hal_device_devinfo *devinfo, uint32 idx,
				     char *appno, char *appname, char *license,
				     int max_license_sz);

	int (*get_device_type)(struct hal_device_devinfo *devinfo);

	/* Returns a temperature value in 0.1 degrees Celsius */
	int (*get_cpu_temperature)(struct hal_device_devinfo *devinfo);

	int (*get_vendor_info)(struct hal_device_devinfo *devinfo, char *info,
			       int sz_info);
};
#endif

enum {
	LED_TYPE_OFF,
	LED_TYPE_ON,
};

enum {
	LED_MODE_COM,
	LED_MODE_FLICKER,
};

enum {
	LED_INDEX_RUN = 1,		/* 运行灯 */
	LED_INDEX_ALARM,		/* 告警灯 */
	LED_INDEX_RS4851_RX = 13,	/*1路485数据接收灯*/
	LED_INDEX_RS4851_TX,		/*1路485数据发送灯*/
	LED_INDEX_RS4852_RX,		/*2路485数据接收灯*/
	LED_INDEX_RS4852_TX,		/*2路485数据发送灯*/
	LED_INDEX_MAX,
};

struct led_on_off_radio {
	uint32			light_on_time_10ms;
	uint32			light_off_time_10ms;
};

struct hal_device_led {
	struct hal_device base;

	int (*led_state_set)(struct hal_device_led *led, int led_idx,
			     int led_type, int led_mode,
			     struct led_on_off_radio *radio,
			     uint32 flicker_count);
};

/*
 * ADC sections
 */
enum {
	ADC_CHANNEL_RTC,
	ADC_CHANNEL_BAT,
	ADC_CHANNEL_TEMP,
	ADC_CHANNEL_CAP,
	ADC_CHANNEL_MAX,
};

struct hal_device_adc {
	struct hal_device base;
	int (*read)(struct hal_device_adc *adc, int idx, int *voltage_mv);
};

struct hal_device_esam {
	struct hal_device base;

	int (*reset)(struct hal_device_esam *esam);
	int (*power)(struct hal_device_esam *esam, int val);
	int (*lock) (struct hal_device_esam *esam, int val);

	int (*read) (struct hal_device_esam *esam, uint8 *buf, int len);
	int (*write)(struct hal_device_esam *esam, uint8 *buf, int len);
};

struct hal_device_audio {
	struct hal_device base;

	int (*state_set)(struct hal_device_audio *audio, uint32 state);
	int (*play)(struct hal_device_audio *audio, uint8 index);
	int (*set_buzzer_out)(struct hal_device_audio *audio,  uint8 val,
			      uint32 frq, uint32 count);

};
/****************************************************************************************/

#ifdef __cplusplus
}
#endif
#endif
#endif // __HAL_H__
