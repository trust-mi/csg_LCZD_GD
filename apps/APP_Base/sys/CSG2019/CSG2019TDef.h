///////////////////////////////////////////////////////////////
//	文件功能 :南网规约类型定义
///////////////////////////////////////////////////////////////
#ifndef _CSGP2015TDef_H
#define _CSGP2015TDef_H

#if(MOS_LINUX)
#define INLINE inline			//GCC编译器的内联优化关键字
#elif(MOS_MSVC)
#define INLINE
#endif

//AFN定义
typedef enum AFN_TYPE {
	AT_AFN_NONE = -1,
	AT_AFN_00 = 0x0,			//确认
	AT_AFN_02 = 0x02,			//链路接口检测
	AT_AFN_04 = 0x04,			//写参数
	AT_AFN_06 = 0x06,			//身份认证及密钥协商
	AT_AFN_0A = 0x0A,			//读参数
	AT_AFN_0C = 0x0C,			//读当前数据
	AT_AFN_0D = 0x0D,			//读历史数据
	AT_AFN_0E = 0x0E,			//读事件记录
	AT_AFN_0F = 0x0F,			//文件传输
	AT_AFN_10,					//中继转发
	AT_AFN_12 = 0x12,			//读任务数据
	AT_AFN_13,					//读告警数据
	AT_AFN_14,					//级联数据
	AT_AFN_15,					//用户自定义数据
	AT_AFN_16,                  //数据安全传输
	AT_AFN_17,                  //数据转加密
	ATE_UNIT_ID, ATE_EC, ATE_PW, //方便程序编程增加，但不是真正的AFN TYPE
	ATE_Tp, ATE_CSG_TAIL,ATE_EDC,
	ATE_APPHEADER,				//应用首部头
	ATE_DA,						//信息点标识
	ATE_DI,						//数据标识
	ATE_RATECNT,				//RATCENT代表费率数
	ATE_DTIME,					//DTIME代表单个时间戳（数据时间1）
	ATE_DTYMDHM,				//YMDHM时间戳
	ATE_DTFIELD,				//DTFIELD代表0D下行时间域(包括数据时间1、2和数据密度)
	ATE_DDENSITY,				//DDENSITY代表数据密度
	ATE_0DCONTCNT			    //0D内容数
} AFN_TYPE;
/*
typedef enum FRAME_RESULT2{
	FR_ERR,
	FR_NOT_START_FLAG,
	FR_LEN_NOT_EQUAL,
	FR_NOT_END_FLAG,
	FR_LESS,
	FR_OK
} FRAME_RESULT2;
*/
typedef enum FILEPROPERTIE{
	FILE_TERMINAL_UPDATE	= 0x00,	//终端升级文件
	FILE_TERMINAL_NORMAL,			//终端普通文件
	FILE_REMOTE_UPDATE,				//远程通信模块文件
	FILE_APP_PACK,					//app安装包
	FILE_CLEAR_UPDATE		= 0x0F,	//清除正在传输的文件

	FILE_LOCAL_UPDATE		= 0x11,	//集中器本地通信模块文件
	FILE_NODE_UPDATE,				//从节点模块文件
	FILE_CLL_UPDATE,				//采集器文件

	FILE_METER_UPDATE		= 0x15, //电表升级模块
	
	FILE_RS485_UPDATE		= 0x20, //RS485模块
	FILE_YX_UPDATE,					//遥信模块
	FILE_CTRL_UPDATE,				//遥控模块
	FILE_FZ_UPDATE,					//分支检测模块
	FILE_MBUS_UPDATE,				//M-Bus模块
} FILEPROPERTIE;
//时间记录屏蔽类型：告警主动上报，告警判断，事件判断
typedef enum MASK_TYPE{ALMAUTOUP = (1<<0),ALMJUGE=(1<<1),EVENTJUGE=(1<<2)} TMASK_TYPE;
//typedef enum TRANS_DIR{ TD12, TD21 } TRANS_DIR; //转换方向: TD12:1形参->2形参; TD21:2->1
typedef enum TASK_PARA_TYPE{
	COMMTASK = 3,
	RELAYTASK = 4,
	MPTASK = 5,
	DATATASK= 6
} TASK_PARA_TYPE;	//任务参数类型普通任务，中继任务，表端任务,数据推送任务
typedef enum COMBIN_TYPE{PNDI,PNONLY,DIONLY}COMBIN_TYPE;//组帧类型 包含信息点和DI，只包含信息点,只包含DI
typedef enum FUNC_TYPE{CALICTIME,RETTIMES}FUNC_TYPE;	//函数功能:校准时间,返回次数
typedef enum _DA_SELECT_TYPE{ //信息点标识数组的选择方式
    DA_NORMAL = 0x00, //默认，按照信息点标识选择
	DA_VIP,       //按重点用户选择（E0800006）
	DA_VIP_LIST,  //按重点用户选择（E0800006）-云南扩展，数据结构方式=2时使用
	DA_TYPE,      //按电能表类型选择（E0800004）
	DA_TYPE_LIST, //按电能表类型选择（E0800004）-数据结构方式=2时使用
	DA_CONTROL,   //按调控设备选择（E0020205）-广州扩展
}DA_SELECT_TYPE;

typedef enum _PARA_TYPE {PARA_SYS0,PARA_SYS1,PARA_MET0,PARA_TSK0,PARA_TSK1,PARA_TSK2,PARA_TSK3,PARA_TSK4,PARA_EVNT,PARA_PV} PARA_TYPE;

#endif /*_CSGP2015TDef_H*/
