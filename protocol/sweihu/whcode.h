#ifndef _whCode_H_
#define _whCode_H_

//功能码定义
#define WH_UNKNOW		0x00	//无效命令
#define SYS_RESET       0x01	//系统复位 
#define COMM_BUF		0x02	//察看通讯缓冲区
#define GY_MESSAGE		0x03	//查看规约报文
#define SYS_INFO		0x04	//查看系统运行信息
#define RESET_SYSINFO	0x05	//复位系统运行信息读指针
#define TIMEREQ         0x06	//请求时钟
#define TIMESET         0x07	//对钟

#define FILE_WRITE		0x08	//文件下装
#define FILE_READ		0x09	//文件上装
#define	FILE_DIR		0x0A	//目录列表
#define FILE_DEL		0x0B	//文件删除

#define FILE_UPLOAD_HEAD	0x12	//文件上装头
#define FILE_UPLOAD_TAIL	0x13	//文件上装尾
#define FILE_WRITE_HEAD		0x14	//文件下装头
#define FILE_WRITE_TAIL		0x15	//文件下装尾

#define ON_WATCH	    0x16	//打开端口监视
#define GET_WATCHDATA   0x17	//读监视报文
#define OFF_WATCH       0x18	//关闭监视
#define GNetModeSet		0x19	//4G网络模式写(BIT1~0, 0:自由选择 1:2G 2:3G 3:4G )BIT2: 1 保活机制打开,0 关闭, BIT4~3:鉴权类型0:NONE 1:PAP 2:CHAP
#define GNetModeRead	0x1A	//4G网络模式读(BIT1~0, 0:自由选择 1:2G 2:3G 3:4G )BIT2: 1 保活机制打开,0 关闭, BIT4~3:鉴权类型0:NONE 1:PAP 2:CHAP

#define CF_FORMAT		0x1E	//格式化CF卡
#define READ_MIMA		0x1F	//读取用户密码
#define READ_SYSTEM     0x20    //读取系统信息
#define READ_CONTAINER	0x21	//读取容器信息
#define SET_WATCH_DEBUG	0x22	//打开端口监视（调试状态）
#define RENFILE         0x39    //重命名文件
#define FILETIME        0x3A    //修改文件时间
#define FILE_WRITE2		0x41	//带地址信息的文件下装
#define ZHENGDING		0x43	//系数整定
#define MVER_VEREX_WRITE	0x53	//设置河南用户批次
#define MVER_VEREX_READ		0x54	//读取河南用户批次
#define PARAFAC			0x55    //出厂参数设置
#define PARAFACREAD		0x56    //出厂参数读取
#define TASKINFO_R		0x57
#define DEBUGINFO_R		0x58    //调试信息 读
#define DEBUGINFO_W		0x59    //调试信息 写
#define CODEADDR_R		0x60    //行政区码终端地址 读
#define CODEADDR_W		0x61    //行政区码终端地址 写
#define LOCAL_NET_R		0x62    //本地网络地址 读
#define LOCAL_NET_W		0x63    //本地网络地址 写
#define LCD_PASS_W		0x64	//液晶密码	写
#define LCD_PASS_R		0X65	//液晶密码	读

#define TRACEINFO		0x66    //车间调试
#define PREFERENCE_W	0x67	//基本参数
#define PREFERENCE_R	0x68	//基本参数
#define JC_CONFIG_W		0x69	//交采参数
#define JC_CONFIG_R		0x6A	//交采参数
#define USER_CONFIG_W	0x6B	//用户配置
#define USER_CONFIG_R	0x6C	//用户配置
#define CJ_CONFIG_W		0x6D	//采集参数
#define CJ_CONFIG_R		0x6E	//采集参数
#define FK_CONFIG_W		0x6F	//控制参数
#define FK_CONFIG_R		0x70	//控制参数
#define SEARCH_CONFIG_W	0x71	//搜表参数
#define SEARCH_CONFIG_R	0x72	//搜表参数
#define UPDATA_CONFIG_W	0x73	//升级参数
#define UPDATA_CONFIG_R	0x74	//升级参数
#define MAC_CONFIG_W	0x75	//MAC参数
#define MAC_CONFIG_R	0x76	//MAC参数
#define SPECIAL_CONFIG_W 0x77	//特殊参数
#define SPECIAL_CONFIG_R 0x78	//特殊参数

#define AUTOAPN_CONFIG_W 0x79	//备用APN写入
#define AUTOAPN_CONFIG_R 0x7A	//备用APN读取
#define SECURITY_W       0x7B	//安全防护开关
#define SECURITY_R       0x7D	//安全防护开关

#define FILE_CRC      0x7C    // 文件校验码

#define WEIHU_TRANS		0x7F    //维护转发
#define EXEC_COMMAND	0x80	//执行命令

//版本号定义
#define VERSION_01		0x01
#define VERSION_02		0x02

#define VERSION_03		0x03


#define TRACEINFO_YX_3					3
#define TRACEINFO_CLRARENERGY_5			5
#define TRACEINFO_DEBUGINFO_READ_6		6
#define TRACEINFO_APPMODE_WRITE_7		7
#define TRACEINFO_DEBUGTIME_WRITE_8		8
#define TRACEINFO_SURPERCMD_WRITE_9		9
#define TRACEINFO_CLEARSYSPARA_10		10
#define TRACEINFO_DEFINEPARA_WRITE_11	11
#define TRACEINFO_FUNDEBUG_WRITE_12		12
#define TRACEINFO_USERMODE_13			13

#define TRACEINFO_EEPROM_DATA_14		14
//#define TRACEINFO_SETFLAG_CLEAR_15		15

#endif
