#ifndef _APP_CONFIG_H_
#define _APP_CONFIG_H_
#include "__def.h"
#define MAX_VPORT_NUM		    (24)	//虚拟端口个数
//-----------------------------------------------------------
//-端口定义
//-----------------------------------------------------------
#define PORT_RS1_NO             (1)    //第一路485
#define PORT_RS2_NO             (2)    //第二路485
#define PORT_RS3_NO             (3)    //第三路485
#define PORT_RS4_NO             (4)    //第四路485
#define PORT_RS5_NO             (5)    //第五路485
#define PORT_RS6_NO             (6)    //第六路485
#define PORT_RS7_NO             (7)    //第七路485
#define PORT_PLC_NO             (8)    //载波通道
#define PORT_BT1_NO             (9)    //第一路蓝牙
#define PORT_BT2_NO             (10)   //第二路蓝牙
#define PORT_N01_NO             (11)   //第一路上行通道
#define PORT_N02_NO             (12)   //第二路上行通道
#define PORT_FZ1_NO             (22)   //本体分支
#define PORT_FZ2_NO             (23)   //扩展槽分支1
#define PORT_FZ3_NO             (24)   //扩展槽分支2

#define PORT_DWN_MAX_NUM        (13)   //最大下行端口数量
//-----------------------------------------------------------
//-APP类型定义
//-----------------------------------------------------------
#define APP_FK					0xdf620301
#define APP_JZQ					0xdf620302
#define APP_STTU                0xdf620303
//-----------------------------------------------------------
//-硬件平台定义
//-----------------------------------------------------------
#define HT_DF6203_D9_V1			0xdf0000A1	//数网科技D9平台
#define HT_DF6203_T7_V1			0xdf0000B1	//南网科技T717平台
//-----------------------------------------------------------
//-操作系统定义
//-----------------------------------------------------------
#define SYSOS_LINUX             0xdf010001  //开源LINUX
#define SYSOS_SILU				0xdf010002  //丝路系统
#define SYSOS_EULER             0xdf010003  //欧拉系统
//-----------------------------------------------------------
//-计量自动化终端 上行通讯协议
//-说明，1901: 19代表大版本，使用年份定义； 01代表小版本，可以区分不同地区差异
//-----------------------------------------------------------
#define CSG_PROTOCOL_1901       0xdf001901  
#define CSG_PROTOCOL_2401       0xdf002401

//厂商
#define FACTORY_NAME_WSD		0xdf020001
#define FACTORY_NAME_JH			0xdf020002
///////////////////////////////////////////////////////////////
//	宏 名 称 : APP_SEL
//	功    能 : 选择用户类型
///////////////////////////////////////////////////////////////
#define MUSER                   MAR_GUANG_ZHOU

#define	APP_SEL					APP_FK // APP_STTU // APP_JZQ // ..     /* !!! must choose !!! */

//现阶段同一款产品不涉及两个平台，此处暂时使用产品型号，强制规整以下类型
#if(APP_SEL == APP_STTU)		//台区终端
	#define MT_HARDTYPE			HT_DF6203_D9_V1         /* !!! must choose !!! */
	#define SYSOS_TYPE			SYSOS_EULER             /* !!! must choose !!! */
#else
	#define MT_HARDTYPE			HT_DF6203_T7_V1         /* !!! must choose !!! */
	#define SYSOS_TYPE			SYSOS_SILU				/* !!! must choose !!! */
#endif

#define ORDINARY_TASK           NO						//普通任务是否启用
//-----------------------------------------------------------
//-规约版本选择
//-----------------------------------------------------------
#define MTP_PRO_VER				(CSG_PROTOCOL_2401)  
#define FACTORY_NAME_CODE		(FACTORY_NAME_WSD)
//-----------------------------------------------------------
//-功能选择
//-----------------------------------------------------------
#define FUNC_FLEXIBLE_CTRL			//柔性控制

//#define FUNC_NEW_BD				//26版本保电

//#define FUNC_NEW_REPORT			//新主动上报模式
#if(APP_SEL == APP_STTU)
	#define FUNC_DATASHARE			//数据共享
	//#define PEE_DEEP_APP			//电鸿深化应用
	#define FUNC_TWOWAY_INTERACTION //电鸿--居民双向互动
#endif

/********* 深圳 *********/
#if(MUSER == MAR_SHEN_ZHEN)
	#define FUNC_ALLEVENT_CJ		//全事件采集
	#define FUNC_CURVE_REPORT		//曲线补上送
#endif
/********* 广东 *********/
#if(MUSER == MAR_GUANG_DONG)
	#define FUNC_CURVE_REPORT       //曲线补上送
//	#define FUNC_VPP				//虚拟
	#define PV_CTRL					//光伏调控
	#define	FUNC_NEW_BD		
	#define FUNC_LVTS				//低压透明化场景	
#endif

/********* 广州 *********/
#if(MUSER == MAR_GUANG_ZHOU)
	#define FUNC_CURVE_REPORT       //曲线补上送
	#define FUNC_MINUTE_CJ          //分钟采集
	#define FUNC_CURDROP		    //电流骤降

#if(APP_SEL == APP_FK)
	#define PV_CTRL					//光伏调控
#elif(APP_SEL == APP_JZQ)
	#define FUNC_LVTS				//低压透明化场景
#endif
#endif

#if((MUSER == MAR_YUN_NAN) && (APP_SEL == APP_STTU))
	#define PV_CTRL					//云南光伏
#endif
//-----------------------------------------------------------
//-厂商编码
//-----------------------------------------------------------
#if(MUSER == MAR_SHEN_ZHEN)
 #if(FACTORY_NAME_CODE == FACTORY_NAME_JH)
	#define	FACTORY_CODE		(0x4A48)
 #else
	#define	FACTORY_CODE		(0x5745)
 #endif
#elif(MUSER == MAR_GUI_ZHOU)
	#define	FACTORY_CODE		(0x6115)
#else
	#define	FACTORY_CODE		(0xDF00)
#endif

//-----------------------------------------------------------
//-设备厂商代号(4字节)
//-----------------------------------------------------------
#if(FACTORY_NAME_CODE == FACTORY_NAME_JH)
	#define TERMINAL_CODE		"HZJH"
#else
	#define TERMINAL_CODE		"DWSD"
#endif
//-----------------------------------------------------------
//app名称
#define APP_BASE				"base"
#define APP_NAME				"sys."APP_BASE

//app内部SV01.000
#define APP_VERSION				"010090"
#define HADVER					"010000"
#define APP_VERSION_CSG			"V1.0.0"
//配置文件
#define CFG_NAME				"base.json"
#define FILE_NAME				"file.json"
//内部文件夹
#define FOLDER_CFG_NAME			"config"
#define FOLDER_LOG_NAME			"log"
#define FOLDER_DATA_NAME		"DF6203FS"
#define FOLDER_DATA_TASK_NAME   "taskinfo"     //此目录下使用 .inf 文件后缀
#define TERMINAL_BASE_NAME		"termConfig"
#define TERMINAL_USER_NAME		"userConfig"
#define TERMINAL_MONITOR_NAME	"safeMonitor"
#define TERMINAL_VERSION_NAME	"verConfig"

//配置文件路径
#if(MOS_MSVC)
 #define FOLDER_DATA_PATH		"./"APP_NAME"/"
 #define FOLDER_INSTALL_PATH	"./"APP_NAME"/"
 #define FOLDER_LOG_PATH		"./"APP_NAME"/"
 #define FOLDER_LIB_PATH		"./"APP_NAME"/"

 #define FOLDER_CFG_PATH_MAIN	"./"APP_NAME"/"
 #define FOLDER_CFG_PATH_BAK	"./"APP_NAME"/BAK/"
 #define FOLDER_WAVE_PATH		"./"APP_NAME"/WaveRecord/"		//录波文件存储路径
#else
 #define FOLDER_DATA_PATH		"/data0/"APP_NAME"/"
 #define FOLDER_LOG_PATH		"/data0/log/"APP_NAME"/"
 //app安装目录
 #define FOLDER_INSTALL_PATH	"/home/"APP_NAME"/conf/"
 #define FOLDER_LIB_PATH		"/data/libwsd/"

 #define FOLDER_CFG_PATH_MAIN	"/home/wisdom/"
 #define FOLDER_CFG_PATH_BAK	"/data/wisdom/"
 #define FOLDER_WAVE_PATH		"/data0/WaveRecord/"		//录波文件存储路径
#endif

#if(APP_SEL == APP_STTU)
#define PORT_CONFIG				"/userdata/dgri/app/MQTTIoT/project/port_auth_param.json"		//端口配置
#define VIDEO_CONFIG			"/userdata/dgri/app/MQTTIoT/project/route_forward_video.json"	//视频转发配置
#define ROUTE_CONFIG			"/PowerHarmony/SMC/Config/route.json"							//运维配置
#define MASTER_CONFIG			"/userdata/dgri/app/MQTTIoT/project/masterinfo.json"			//业务配置
#endif

//终端生产文件，只读，用于标记设备生产日期
#define PRODUCT_DATA_PATH		"/data/product_date"

//设备型号
#if(APP_SEL == APP_JZQ)	
	#define TERMINAL_NAME		"MT12-DF03"
#elif(APP_SEL == APP_STTU)
    #define TERMINAL_NAME		"STTU12-DF03"
#else
	#define TERMINAL_NAME		"MT11-DF03"
#endif

//内部数据文件
#define FILE_SYSPARA			"syspara.dat"
#define FILE_SYSDATA			"sysdata.nvm"
#define FILE_MPSDATA			"mpsdata.nvm"
#define FILE_EVENT				"sysevent.nvm"
#define FILE_SYSALM				"sysalm.nvm"
#define FILE_TSKDATA			"taskdata.nvm"
#define FILE_TSKINFO			"taskrun.inf" 
#define FILE_CTRLPARA			"ctrl.dat"
#define FILE_GRPINFO			"ctrlinfo.nvm"
#define FILE_GRPDATA			"grp.ai"
#define FILE_DAY_SYSDATA		"system.dai"
#define FILE_DAY_GRPDATA		"grp.dai"
#define FILE_MON_SYSDATA		"system.mai"
#define FILE_MON_GRPDATA		"grp.mai"
#define FILE_UPDATE				"update.tar"
#define FILE_UPDATA_APP			"app"
#define FILE_UPDATA_MODULE		"_update"
#define FILE_OTP_CFG			"sysotp.dat"
#define FILE_ASSET				"asset.dat"
#define FILE_METER_UP_STATUS	"meterUpStatus.nvm"

//订阅主题
#define CLIENTIDPUB				APP_NAME "_Pub"
#define CLIENTIDSUB				APP_NAME "_Sub"

//
#define CSG_MAX_MP_NUM          (2048)
#ifndef MAX_MULTIMETER_NUM		//多功能电表（全功能所有数据）
#define MAX_MULTIMETER_NUM		9
#endif

#define MAX_MODULEYK_NUM		(3)
#define MAX_YK_NUM				(MAX_MODULEYK_NUM*5)

#define MAX_YX_INPUT			(3)		//最多遥信输入路数（本体3+模组6）

#define CTRL_PK					1		//功控用总加组号
#define CTRL_EK					2		//电控用总加组号


#ifndef	DAYS_SAVE
#define	DAYS_SAVE				62
#endif

#ifndef	MONS_SAVE
#define	MONS_SAVE				12	//固定
#endif

#ifndef ACD_0_KELU				//..南网规约里有对ACD的要求，即如果是0则不带告警，1带告警，但附加域里没有事件计数器。但科陆主站如果ACD=1还判断计数器，因此这里ACD=0；
#define ACD_0_KELU				YES
#endif

#define	YX_SHAKE_TIME			(8*1000)//遥信防抖时间
#define	PD_SHAKE_TIME			(200)	//遥信防抖时间

#define MIN_EVENT_LEVEL			(1)    //全事件采集最小分级类号
#define MAX_EVENT_LEVEL			(32)   //全事件采集最大分级类号
///////////////////////////////////////////////////////////////
//	宏 名 称 : EN_LCD_DISPLAY
//	功    能 : 配置显示
///////////////////////////////////////////////////////////////
#define EN_LCD_DISPLAY	    NO

//设置查看模式定义
#define		LCD_VS_PARA		0		//查看设置通信参数
#define		LCD_VS_MP		1		//电能表参数维护
#define		LCD_VS_TIME		2		//查看设置时间
#define		LCD_VS_NO		3		//查看设置终端地址
#define		LCD_VS_TC		4		//查看设置测试通道
#define		LCD_VS_JL		5		//查看设置级联参数
#define		LCD_VS_SIG_BAT	6		//查看信号强度、电池电量
#define		LCD_VS_NET		7		//查看网络状态
#define		LCD_VS_SYS		8		//查看系统信息,版本等
#define		LCD_VS_LIMIT	9		//查看限值参数
#define		LCD_VS_STST		10		//查看遥信状态
#define		LCD_VS_PC		11		//查看停电统计
#define		LCD_VS_MODUINFO	12		//本地通信模块信息
#define		LCD_VS_PROG_STA 13		//编程状态

//MeterSelect 模式定义
#define		MS_MP_ENGY		0		//查看电量
#define		MS_MP_PARA		1		//显示电能表参数
#define		MS_MP_MODIFY	2		//修改表地址
#define		MS_MP_DEL		3		//删除电表地址
#define		MS_MP_REAL		4		//计量点实时数据
#define		MS_MP_DAY		5		//计量点日数据
#define		MS_MP_MONTH		6		//计量点月数据
#define		MS_MP_HIS		7
#define		MS_MP_STATUS	8
#define		MS_MP_VOL_DAY	9
#define		MS_MP_VOL_MON	10
#define		MS_MP_VIEWALARM 11
#define		MS_MP_LIMIT		12		//测量点限制参数

#define		MS_MP_DYDX		13		//测量点电压断相
#define		MS_MP_DLJX		14		//测量点电流极性
#define		MS_MP_DYXX		15		//测量点电压相序
#define		MS_MP_DIRECT	16		//测量点透传抄表
#define		MS_MP_DAYDATA	17		//测量点透传日冻结
#define		MS_MP_CURV		18		//测量点曲线数据
#define		MS_HPLC_ASSET	19		//查询资产信息
#define		MS_HPLC_CURVE	20		//查询负荷曲线
#define		MS_HPLC_DYXX	21		//查询电压相序
#define     MS_HPLC_TIME    22      //查询时间
#define		MS_MP_PVSET		23		//光伏协议转换器参数设置

//液晶调节功能定义
#define		BACKLIGHT_PLUS	0		//背光+
#define		BACKLIGHT_MINUS	1		//背光-
#define		CONTRAST_PLUS	10		//对比度+
#define		CONTRAST_MINUS	11		//对比度-

//日期选择宏定义
#define		TIMETYPE_DAY	0		//日数据
#define		TIMETYPE_MON	1		//月数据
#define		TIMETYPE_HIS	2		//历史数据
#define		TIMETYPE_FAIL	3		//失败列表

//重启功能宏定义
#define		REBOOT_HARDWARE	0		//硬件初始化
#define		REBOOT_DATA		1		//数据初始化
#define		REBOOT_PARA		2		//参数初始化

//通信参数宏定义
#define		LCD_COMM_PARA	0		//通信参数
#define		LCD_COMM_MASTER	1		//主站参数
#define		LCD_COMM_LOCAL	2		//本地参数

//停电统计数据显示
#define		POWER_CUT_CUR	0		//当前停电统计数据
#define		POWER_CUT_DAY	3		//日停电统计数据//跟随日期选择宏定义
#define		POWER_CUT_MON	4		//月停电统计数据

//电能质量监测
#define		ENGY_MON_HARMO	 0		//谐波数据
#define		ENGY_MON_VOLT	 1		//电压监测数据
#define		ENGY_MON_VOL_LMT 2		//电压不平衡度越限统计数据
#define		ENGY_MON_CUR_LMT 3		//电流不平衡度越限统计数据
#define		ENGY_MON_FAC	 4		//功率因数区段统计数据

//控制信息查询
#define		CONTROL_PK		 0		//功控
#define		CONTROL_BEK		 1		//购电控
#define		CONTROL_MEK		 2		//月电控

#if(MUSER == MAR_GUI_ZHOU)
	#define		LCD_DD_POINT	4		//液晶显示位数
#else
	#define		LCD_DD_POINT	2		//液晶显示位数
#endif

//事件记录
typedef enum {
    ERC_MIN = 0,         // 起始
    ERC_PROG = 1,        // 编程事件
	ERC_XL_Auto = 2,	 // 自动需量清零事件
    ERC_XL_Man = 3,      // 手动需量清零事件
    ERC_LOS_VOL_A = 4,   // A相失压事件
    ERC_LOS_VOL_B = 5,   // B相失压事件
    ERC_LOS_VOL_C = 6,   // C相失压事件
    ERC_LOS_CUR_A = 7,   // A相失流事件
    ERC_LOS_CUR_B = 8,   // B相失流事件
    ERC_LOS_CUR_C = 9,   // C相失流事件
    ERC_POWER_CUT = 10,  // 掉电/上电事件
    ERC_OUT_PHR_A = 11,  // A相断相事件
    ERC_OUT_PHR_B = 12,  // B相断相事件
    ERC_OUT_PHR_C = 13,  // C相断相事件
    ERC_CLEAR = 15,      // 清零事件
    ERC_TIMING = 16,     // 校时事件
    ERC_MP_ON = 17,      // 表端钮盒开启事件
    ERC_MP_OPEN = 18,    // 表盖开启事件
    ERC_AUTH_ERR = 19,   // 消息认证错误事件
    ERC_DOOR_CLOSE = 21, // 箱门开启事件
	ERC_GB_TIME = 25,    // 电能表广播校时
	ERC_GF_CTL = 39,     // 光伏本地调控记录
    ERC_MAX
} EventRecordCode;

//告警事件数目
#define		LCD_ALARM_NUM	400		//400条

//显示规约和表底层规约转换
typedef struct SHOW_DRIVER
{
	uint8 byShow;	//list下拉下标
	uint8 byDrive;	//对应METER参数
	char *szDesc;	//描述
}SHOW_DRIVER;

//告警事件格式
typedef struct TAlmType
{
	uint8	byAlmNoIndex;	//告警事件编码，后两位
	uint8	byPageNum;		//需要显示的页数
	char	szAlmName[30];	//告警名称
}TAlmType;

//增加表记、修改表记临时用结构体
typedef struct _TLCDMPStruct
{
	uint16	wMPNo;				//测量点编号
	char	strBMeteraddress[13];	//测量点地址
	char	strBCLLAddress[13];	//采集器地址
	char	strBMpRate[4];			//最大费率数
	char	strBCT[5];				//CT变比
	char	strBPT[5];				//PT变比
	char	strBVol[6];			//额定电压
	char	strBCur[8];			//额定电流
	char	strUser[9];			//用户名
	char	strPwd[9];			//密码
	uint8	byVailid;			//有效
	uint16	wRule;				//规约
	uint8	byMPProp;			//测量点性质
	int		iMPType;			//计量点类型
	uint8	byPorts;				//端口号
	int		iBaud;				//波特率
	int		iChk;				//校验位
	int		iStop;				//停止位
	int		iData;				//数据位
	int		iMaster;			//总表分表
	uint8	byVIP;			//重点用户属性
	int		iPull;				//拉闸功能
	int		iConn;				//连接方式
}TLCDMPStruct;



//确认按钮功能定义
#define		BTN_MOD_ADDR	0		//修改终端地址
#define		BTN_MOD_PWD		1		//修改终端密码
#define		BTN_MOD_TIME	2		//修改终端时间
#define		BTN_MOD_TC		3		//修改测试通道

#define MAX_BATV				580										//最高可充电电池电压
#define BAT_V_1					510										//1/4容量电池电压
#define BAT_V_2					530										//2/4容量电池电压
#define BAT_V_3					550										//3/4容量电池电压
#define BAT_V_FULL				570										//满容量电池电压
#define BAT_V_LOW				500										//电池电压低
#define BAT_ERR					300										//电池异常


/********************************其他功能********************************/
//获取主节点地址
BOOL get_host_addr(char *addr,uint8 len);
#endif


