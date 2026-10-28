///////////////////////////////////////////////////////////////
//	文 件 名 :__def.h
//	文件功能 :
//	作    者 : 
//	创建时间 : 2022年6月21日
//	项目名称 ：Apps
//	操作系统 : 
//	备    注 :
// 需要配置的几个宏定义
//1、ECU  SCU 二者选择一个 
//2、HAL_DRV_2022 定义为YES时采用2022规范HAL接口,现场使用的ECU只能定义为NO
//3、VER_2022 应用层接口变换为2022规范 选YES 支持物联表（支持物联表,地址格式变更,数据库存取方式变更）;现场ECU建议选择NO和原来的存贮格式吻合
//	历史记录： : 
///////////////////////////////////////////////////////////////
#ifndef __DEF_H__
#define __DEF_H__

//////////////////////////////////////////////////////////////
//	宏 名 称 : 常用宏定义S
//	功    能 : 
//	备    注 : 
//	作    者 : 用电信息软件组
//	时    间 : 2015年7月17日
///////////////////////////////////////////////////////////////
#undef  YES
#define YES					1

#undef	NO					
#define NO					0

#undef  ON
#define ON                  1

#undef  OFF
#define OFF                 0

#undef  NULL
#define NULL				0

#define NONE				0

#define FALSE				0		//错误
#define TRUE				1		//正确

#define EPSINON				(0.00001)	//float 0

#ifdef _MSC_VER  //MSVC编译器
	#define MOS_LINUX		NO
	#define MOS_MSVC		YES
#else
	#define MOS_LINUX		YES
	#define MOS_MSVC		NO
#endif

///////////////////////////////////////////////////////////////
//	宏 名 称 : ECU
//	功    能 : 
//	备    注 : 老融合终端时将此配置定义为YES  SCU时注释此行即可
//	作    者 : 蒋剑跃
//	时    间 : 2021年9月30日
///////////////////////////////////////////////////////////////
#define ECU					YES


///////////////////////////////////////////////////////////////
//	宏 名 称 : JZQ_2022
//	功    能 : 
//	备    注 : 用于22规范的集中器和III型专变
//	作    者 : 吴阳
//	时    间 : 2022年6月26日
///////////////////////////////////////////////////////////////
//一定要检查以下宏定义!!!!!!!!!!!!!!!!!!!!!!!!!!!!! 
#define JC_TYPE			    0x2026//..0x2026 //0x6025 //	//区分采集终端交采类型 2026或6025  (0x2026 or 0x6025 )
#define JZQ_2022			YES
///////////////////////////////////////////////////////////////
//	宏 名 称 : HAL_DRV_2022
//	功    能 : 定义Hal层版本类型
//	备    注 : 
//	作    者 : 
//	时    间 : 2022年6月21日
///////////////////////////////////////////////////////////////
#define HAL_DRV_2022		YES

///////////////////////////////////////////////////////////////
//	宏 名 称 : VER_2022
//	功    能 : 2022规范(支持物联表,地址格式变更,数据库存取方式变更)
//	备    注 : 
//	作    者 : 
//	时    间 : 2022年6月21日
///////////////////////////////////////////////////////////////
#define VER_2022			YES

#ifndef ECU
#define ECU					NO
#define SCU					YES

#else
#undef	SCU					
#define SCU					NO
#endif

//#define ECUCCT				YES

//=============  通讯检测位定义  ===============
//=============  通讯检测位定义  ===============
#define FM_SHIELD   	0xF0000000      //屏蔽字
#define FM_OK       	0x10000000      //检测到一个完整的帧
#define FM_ERR      	0x20000000      //检测到一个校验错误的帧
#define FM_LESS     	0x30000000      //检测到一个不完整的帧（还未收齐）

#define ASSERT_HANDLE(p)	if ((p) == NULL) return
#define ASSERT1_HANDLE(p,v)	if ((p) == NULL) return	(v)


///////////////////////////////////////////////////////////////
//	宏 名 称 : DEBUG_WATCH_PORT
//	功    能 : 启动时需要监视端口定义为YES，不需要监视时注释此行
//	备    注 : 
//	作    者 : 吴阳
//	时    间 : 2022年2月15日
///////////////////////////////////////////////////////////////
#define DEBUG_WATCH_PORT	YES	

#ifndef DEBUG_WATCH_PORT
#define DEBUG_WATCH_PORT	NO
#endif

///////////////////////////////////////////////////////////////
//	宏 名 称 : ENABLE_DEBUG_LOG
//	功    能 : 记录日志
//	备    注 : 
//	作    者 : mayuke
//	时    间 : 2022年5月18日
///////////////////////////////////////////////////////////////
#define ENABLE_DEBUG_LOG	NO	

#ifndef ENABLE_DEBUG_LOG
#define ENABLE_DEBUG_LOG	NO
#endif

///////////////////////////////////////////////////////////////
//	宏 名 称 : 常用类型定义
//	功    能 : 
//	备    注 : 
//	作    者 : 用电信息软件组
//	时    间 : 2015年7月17日
///////////////////////////////////////////////////////////////
typedef unsigned long       DWORD;
typedef unsigned long       ULONG;
typedef int                 BOOL;
typedef unsigned char       BYTE;
typedef short				SHORT;
typedef unsigned short      WORD;
typedef void*			    PVOID;
typedef char*			    PCHAR;
typedef int                 INT;
typedef unsigned int        UINT;
typedef unsigned int        *PUINT;

#ifndef _MSC_VER
typedef long long			DLONG;
typedef unsigned long long	UDLONG;
#else
typedef __int64				DLONG;
typedef __int64				UDLONG;
#endif
typedef DLONG				GRP_CI;	

/** @brief oopType.h	*/
#define bool				char
#define uchar				unsigned char

#define int8				char
#define uint8				unsigned char

#define int16				short
#define uint16				unsigned short

#define int32				int
#define uint32				unsigned int

#define float32				float
#define float64				double

#ifdef _MSC_VER
#define int64				__int64
#define uint64				unsigned __int64
#else
#define int64				long long
#define uint64				unsigned long long
#endif
#if( MOS_MSVC)
  #define PACK 	
#elif(MOS_LINUX)
  #define PACK __attribute__ ((packed,aligned(1)))  
#endif

#define	IMAGIC_START	0x12345678
#define	IMAGIC_END		0x87654321


#define OOP_TSA_SIZE	(16)			/**< 服务器地址最大长度			*/

#if(VER_2022)

/**
 * @brief 目标服务器地址
 * @note
 *		电能表地址是1，地址域(add)排列顺序如下
 *      OOP_TSA_T.len = 5
 *      OOP_TSA_T.add[0] = 0x00;
 *      OOP_TSA_T.add[1] = 0x00;
 *      OOP_TSA_T.add[2] = 0x00;
 *      OOP_TSA_T.add[3] = 0x00;
 *      OOP_TSA_T.add[4] = 0x00;
 *      OOP_TSA_T.add[5] = 0x01;
 */
typedef struct Target_Server_Address
{
	union
	{
		uint8		af;
		struct
		{
			uint8	len	 	 : 4; /**< 地址长度取值范围：0…15，对应表示1…16个字节长度										*/
			uint8	oldvxd	 : 1; /**< 逻辑地址																*/
			uint8	flag 	 : 1; /**< 扩展逻辑地址标志															*/
			uint8	type 	 : 2; /**< 地址类型0表示单地址，1表示通配地址，2表示组地址，3表示广播地址								*/
		};
	};
	uint8 vxd;						/**< 扩展逻辑地址			*/
	uint8 addr[OOP_TSA_SIZE-1];		/**< 地址域			*/
}OOP_TSA_T;
#else
/** @brief 目标服务器地址		*/
typedef struct Target_Server_Address{
	union
	{
		uint8		AF;
		struct
		{
			uint8	len	 : 4;			/**< 地址长度取值范围：0…15，对应表示1…16个字节长度					*/
			uint8	vxd	 : 2;			/**< 逻辑地址														*/
			uint8	type : 2;			/**< 地址类型0表示单地址，1表示通配地址，2表示组地址，3表示广播地址	*/
		};
	};
	uint8 addr[OOP_TSA_SIZE];			/**< 地址域			*/
}OOP_TSA_T;
#endif

#define TSA		OOP_TSA_T

//!!!!!!!!!!!!!!!!!!!特殊参数配置!!!!!!!!!!!!!!!!!!!	 
//0xDFDF6203()
typedef struct _TUsrCfg_6203{
	uint8 byUsrType;		//用户类型(参见__def.h中用户类型定义)
	char szTermType[8];
	char szFactory[8];
	uint8 Resv[99];		
 }TUsrCfg_6203;

///////////////////////////////////////////////////////////////
//	宏 名 称 : 常用函数指针类型定义
//	功    能 : 
//	备    注 : 
//	作    者 : 用电信息软件组
//	时    间 : 2015年7月17日
///////////////////////////////////////////////////////////////
typedef void*	HNPARA;  //指针与ID智能识别型，
typedef void*	HPARA;

typedef BOOL (*FB_V  )(void);
typedef BOOL (*FB_D  )(uint32);
typedef BOOL (*FB_DD )(uint32,uint32);
typedef BOOL (*FB_H  )(HPARA);
typedef BOOL (*FB_HH )(HPARA,HPARA);
typedef BOOL (*FB_HD )(HPARA,uint32);
typedef BOOL (*FB_DH )(uint32,HPARA);
typedef BOOL (*FB_DHD)(uint32,HPARA,uint32);
typedef BOOL (*FB_DDH)(uint32,uint32,HPARA);
typedef BOOL (*FB_WDH)(uint32,uint32,HPARA);
typedef BOOL (*FB_WDHD)(uint32,uint32,HPARA,uint32);
typedef BOOL (*FB_HDD)(HPARA,uint32,uint32);
typedef BOOL (*FB_HDH)(HPARA,uint32,HPARA);
typedef BOOL (*FB_BB)(uint8,uint8);
typedef BOOL (*FB_HHDD)(HPARA,HPARA,uint32,uint32);
typedef BOOL (*FB_HHH)(HPARA,HPARA,HPARA);
typedef BOOL (*FB_DHH)(uint32,HPARA,HPARA);
typedef BOOL (*FB_DHHH)(uint32,HPARA,HPARA,HPARA);
typedef INT	  (*ID_HHI)(HPARA hPort,HPARA hBuf,int nSize);
typedef uint32 (*FD_V  )(void);
typedef uint32 (*FD_H  )(HPARA);
typedef uint32 (*FD_HH )(HPARA,HPARA);
typedef uint32 (*FD_HHD)(HPARA,HPARA,uint32);
typedef uint32 (*FD_HHS)(HPARA,HPARA,short*);
typedef uint32 (*FD_HD )(HPARA,uint32);
typedef uint32 (*FD_HDB )(HPARA,uint32,BOOL);
typedef uint32 (*FD_DH )(uint32,HPARA);
typedef uint32 (*FD_HDD)(HPARA,uint32,uint32);
typedef uint32 (*FD_HDH)(HPARA,uint32,HPARA);
typedef uint32 (*FD_D)(uint32);
typedef uint32 (*FD_DD)(uint32,uint32);
typedef uint32 (*FD_DDD)(uint32,uint32,uint32);
typedef uint32 (*FD_DBHDH)(uint32,BOOL,HPARA,uint32,HPARA);

typedef HPARA (*FH_V  )(void);
typedef HPARA (*FH_H  )(HPARA);
typedef HPARA (*FH_HH )(HPARA,HPARA);
typedef HPARA (*FH_HD )(HPARA,uint32);
typedef HPARA (*FH_BB )(uint8,uint8);
typedef HPARA (*FH_HDD)(HPARA,uint32,uint32);
typedef HPARA (*FH_HDH)(HPARA,uint32,HPARA);

typedef void  (*FV_D  )(uint32);
typedef void  (*FV_B  )(BOOL);
typedef void  (*FV_V  )(void);
typedef void  (*FV_H  )(HPARA);
typedef void  (*FV_HB )(HPARA,BOOL);
typedef void  (*FV_HBY )(HPARA,uint8);
typedef void  (*FV_HBD )(uint8 *,uint8,uint32);
typedef void  (*FV_HH )(HPARA,HPARA);
typedef void  (*FV_HHD)(HPARA,HPARA,uint32);
typedef void  (*FV_HHH)(HPARA,HPARA,HPARA);
typedef void  (*FV_HHHH)(HPARA,HPARA,HPARA,HPARA);
typedef void  (*FV_HD )(HPARA,uint32);
typedef void  (*FV_HDB)(HPARA,uint32,uint8);
typedef void  (*FV_HDS)(HPARA,uint32,short);
typedef void  (*FV_HDD)(HPARA,uint32,uint32);
typedef void  (*FV_HBB)(HPARA,uint8,uint8);
typedef void  (*FV_HDH)(HPARA,uint32,HPARA);
typedef void  (*FV_HDHD)(HPARA,uint32,HPARA,uint32);
typedef void  (*FV_HDHH)(HPARA,uint32,HPARA,HPARA);
typedef void  (*FV_DD)(uint32,uint32);
typedef void  (*FV_HW )(HPARA,uint16);
typedef void  (*FV_WH )(uint16,HPARA);
typedef void  (*FV_DDH)(uint32,uint32,HPARA);
typedef void  (*FV_DDD)(uint32,uint32,uint32);
typedef void  (*FV_BHH)(uint8,HPARA,HPARA);
typedef void  (*FV_BHHB)(uint8,HPARA,HPARA,uint8);
typedef uint16  (*FW_DDHDH)(uint32,uint32,HPARA,uint32,HPARA);
typedef uint16  (*FW_H)(HPARA);
typedef uint16  (*FW_HW)(HPARA,uint16);
typedef uint16  (*FW_BB)(uint8,uint8);
typedef uint16  (*FW_DWHWH)(uint32,uint16,HPARA,uint16,HPARA);
typedef uint16  (*FW_DHWHWH)(uint32,HPARA,uint16,HPARA,uint16,HPARA);
typedef uint16  (*FW_DHDHDHH)(uint32,HPARA,uint32,HPARA,uint32,HPARA,HPARA);
typedef uint16  (*FW_DHWHWHH)(uint32,HPARA,uint16,HPARA,uint16,HPARA,HPARA);
typedef BOOL  (*FB_HHHHH)(HPARA,HPARA,HPARA,HPARA,HPARA);
typedef BOOL  (*FB_WWHH)(uint16,uint16,HPARA,HPARA);
typedef BOOL  (*FB_WWH)(uint16,uint16,HPARA);
typedef void*  (*FPV_PV)(void*);
typedef void  (*FV_DDHW)(uint32, uint32, HPARA, uint16); 
///////////////////////////////////////////////////////////////
//	宏 名 称 : 常用位操作宏定义
//	功    能 : 
//	备    注 : 
//	作    者 : 用电信息软件组
//	时    间 : 2015年7月17日
///////////////////////////////////////////////////////////////
#define BIT31		0x80000000
#define BIT30       0x40000000
#define BIT29       0x20000000
#define BIT28       0x10000000
#define BIT27       0x8000000
#define BIT26       0x4000000
#define BIT25       0x2000000
#define BIT24       0x1000000
#define BIT23       0x800000
#define BIT22       0x400000
#define BIT21       0x200000
#define BIT20       0x100000
#define BIT19       0x80000
#define BIT18       0x40000
#define BIT17       0x20000
#define BIT16       0x10000
#define BIT15       0x8000
#define BIT14       0x4000
#define BIT13       0x2000
#define BIT12       0x1000
#define BIT11       0x800
#define BIT10       0x400
#define BIT9        0x200
#define BIT8        0x100
#define BIT7        0x80
#define BIT6        0x40
#define BIT5        0x20
#define BIT4        0x10
#define BIT3        0x08
#define BIT2        0x04
#define BIT1        0x02
#define BIT0        0x01

//以下变量需和上位机配置一致
#define MAR_STANDARD		1			//标准版本
#define MAR_SHAN_DONG		2   		//山东省
#define MAR_HE_NAN			3			//河南
#define MAR_SHAN_XI			4  			//山西
#define MAR_BEI_JING		5  			//北京
#define MAR_HU_BEI			6  			//湖北
#define MAR_HU_NAN			7  			//湖南
#define MAR_JIANG_SU		8  			//江苏
#define MAR_ZHE_JIANG		9  			//浙江
#define MAR_AN_HUI			10  		//安徽
#define MAR_JIANG_XI		11  		//江西
#define MAR_GUANG_DONG		12  		//广东
#define MAR_SI_CHUAN		13  		//四川
#define MAR_CHONG_QING		14  		//重庆
#define MAR_GAN_SU			15			//甘肃
#define MAR_NING_XIA		16			//宁夏
#define MAR_QING_HAI		17			//青海
#define MAR_JI_LIN			18			//吉林
#define MAR_HEI_LONG_JIANG	19			//黑龙江
#define MAR_JI_BEI			20			//冀北
#define MAR_FU_JIAN			21			//福建
#define MAR_XB_SHAN_XI      22      	//陕西
#define MAR_XIN_JIANG		23			//新疆
#define MAR_XI_ZANG			24			//西藏
#define MAR_LIAO_NING       25      	//辽宁
#define MAR_NEI_MENG        26      	//内蒙古
#define MAR_HE_BEI          27      	//河北
#define MAR_TIAN_JIN        28      	//天津
#define MAR_SHEN_ZHEN       29			//深圳
#define MAR_GUI_ZHOU        30			//贵州
#define MAR_GUANG_XI        31			//广西
#define MAR_YUN_NAN         32			//云南
#define MAR_HAI_NAN			33			//海南
#define MAR_GUANG_ZHOU      34			//广州

///////////////////////////////////////////////////////////////
//	宏 名 称 : 常用格式转换
//	功    能 : 
//	备    注 : 
//	作    者 : 用电信息软件组
//	时    间 : 2015年7月17日
///////////////////////////////////////////////////////////////
#undef  LOBYTE
#define LOBYTE(w)		(uint8)(w)   //取一个uint16的低字节
#undef  HIBYTE
#define HIBYTE(w)		(uint8)((uint16)(w) >> 8) //取一个uint16的高字节
#undef  LOWORD
#define LOWORD(l)		(uint16)(l)  //取一个uint32的低uint16
#undef  HIWORD
#define HIWORD(l)		(uint16)((uint32)(l) >> 16)//取一个uint32的高uint16

#undef  HIDWORD
#define HIDWORD(l)		(uint32)((uint64)(l) >> 32)//取一个uint64的高uint32

#undef  LODWORD
#define LODWORD(l)		(uint32)(l)  //取一个uint64的低uint32

#define LLBYTE(w)		((uint8)(w))  //取一个uint32的最低字节
#define LHBYTE(w)		((uint8)((uint16)(w) >> 8))//取一个uint32的次低字节
#define HLBYTE(w)		((uint8)((uint32)(w) >> 16))//取一个uint32的次高字节
#define HHBYTE(w)		((uint8)((uint32)(w) >>24))//取一个uint32的最高字节

#define MW(hi,lo)			(uint16)(((hi)<<8) | (lo))  //合成一个uint16
#define MDW(hh,hl,lh,ll)	(uint32)(((hh)<<24) | ((hl)<<16) | ((lh)<<8) | (ll)) //合成一个uint32
#define MDW2(hi,lo)			(uint32)(((hi)<<16) | (lo))  //合成一个uint32

#define ArraySize(a)  (sizeof(a)/sizeof(a[0])) //计算数缓大小

#define max(a,b)	(((a) > (b)) ? (a) : (b))
#define min(a,b)	(((a) < (b)) ? (a) : (b))

#define INVALID(ptr)			\
	((uint32)ptr == NULL))

#define CHECKPTR( ptr, Ret )	\
	if( ptr == NULL )			\
	{							\
		return Ret;				\
	}

#define CHECKPTR0( ptr )		\
	if( ptr == NULL )			\
	{							\
		return;					\
	}

#define CHECKGOTO(ptr,res,tail)	\
	if(res == ptr)				\
	{							\
	goto tail;					\
	}

//检查大小
#define COMPARECHK( MIN, MAX )	\
	if( MIN > MAX )				\
	{							\
	MIN = MAX;				\
	}
#define COMPARECHK0( a, b )		\
	if( a == 0 )				\
	{							\
	a = b;					\
	}
#define DEFAULT_VALUE(a,b)		COMPARECHK0( a, b )	
#define DEFAULT_VAL(v, dv) ((v)?(v):(dv))	//如果v为0，取dv
							
#endif

#define DEBUG_FUNCI				\
	printf(" func: %s start \n", __func__)\

#define DEBUG_LINE				\
	printf(" func: %s line %d \n", __func__,__LINE__)\

#define DEBUG_FUNCO                         \
	printf(" func: %s finish \n", __func__)\

