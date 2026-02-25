///////////////////////////////////////////////////////////////
//	文 件 名 :jcMacros.h
//	文件功能 :交采APP用到的宏定义在此
//	作    者 : jjy
//	创建时间 : 2020年4月30日
//	项目名称 ：Apps
//	操作系统 : 
//	备    注 :
//	历史记录： : 
///////////////////////////////////////////////////////////////
#ifndef __JCMACROS_H__
#define __JCMACROS_H__

//#define DATA_PATH				"/data/app/WSDjc"
#define FILE_DD					"jc_dd.dat"
#define FILE_STA				"jc_sta.dat"
#define FILE_XL					"jc_XL.dat"

#define MAX_PHASE				3

#define	MJC_33					0x33	//三相三线交流采样
#define	MJC_34					0x34	//三线四线交流采样

#define MAX_MONTH				3
#define MAX_TIME_AREA			12

#define	P_ACTIVE				0		//正向有功
#define	N_ACTIVE				1		//反向有功
#define	P_RACTIVE				2		//正向无功
#define	N_RACTIVE				3		//反向无功
#define	RACTIVE1				4		//1象限无功
#define	RACTIVE2				5		//2象限无功
#define	RACTIVE3				6		//3象限无功
#define	RACTIVE4				7		//4象限无功
#define APPARENT				8		//视在电能
#define MAX_DD_TYPE				9		

#define LOGICNO_JC				1		//交采对应逻辑设备号
#define MPNO_JC					0		//交采对应测量点号
enum{
	RATE_0_ALL		=	0,
	RATE_1_JIAN		=	1,
	RATE_2_FENG		=	2,
	RATE_3_PING		=	3,
	RATE_4_GU		=	4,
	RATE_MAX,
};

#endif			
