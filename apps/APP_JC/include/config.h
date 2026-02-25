#ifndef __CONFIG_H__
#define __CONFIG_H__
#include "jcMacros.h"
#include "oopType.h"

//-----------------------------------------------------------
//-硬件平台定义
//-----------------------------------------------------------
#define HT_DF6203_D9_V1			0xdf0000A1	//数网科技D9平台
#define HT_DF6203_T7_V1			0xdf0000B1	//南网科技T717平台
//-----------------------------------------------------------
//-操作系统定义
//-----------------------------------------------------------
#define SYSOS_LINUX             0xdf010001
#define SYSOS_HarMony           0xdf010002
#define SYSOS_EULER             0xdf010003
///////////////////////////////////////////////////////////////
//	宏 名 称 : APP_SEL
//	功    能 : 选择用户类型
///////////////////////////////////////////////////////////////
#define MT_HARDTYPE             HT_DF6203_D9_V1         /* !!! must choose !!! */

#define SYSOS_TYPE              SYSOS_LINUX             /* !!! must choose !!! */


///////////////////////////////////////////////////////////////

#define CLIENTIDPUB				"JCAppPub"
#define CLIENTIDSUB				"JCAppSub"
#define NAME_APP				"sys.acmeter"

//!!!!!!!!!!!!!!!!!注意目前只支持4费率,需在oopType.h中定义OOP_FULL_RATES 为5
#if(OOP_FULL_RATES != 5)
ERROR	"当前只支持4费率"
#endif

//为防止下发程序出错,将版本的最后一位代表是6025版还是2026版
#if(JC_TYPE == 0x6025)
#define VER_TYPE				0
#else
#define VER_TYPE				1
#endif

#define VER_APP					MDW(0,1,0,VER_TYPE)		//显示0.1.0.0

#if(MOS_MSVC)    
    #define CFG_PATH			"./app_jc/workspace/ForVC/TTU/Cache/"
    #define HIS_MINCI_PATH      "./app_jc/workspace/ForVC/TTU/Cache/min_ci.dat"
    #define HIS_DAYCI_PATH      "./app_jc/workspace/ForVC/TTU/Cache/day_ci.dat"
    #define USTA_INFO_PATH      "./app_jc/workspace/ForVC/TTU/Cache/u_sta.dat"
    #define YX_SOE_PATH         "./app_jc/workspace/ForVC/TTU/Cache/yx_soe.dat"
    #define YX_PARA_PATH        "./app_jc/workspace/ForVC/TTU/Cache/yx_para.dat"
#else
    #define CFG_PATH			"/data/app/WSDjc/"    
    #define HIS_MINCI_PATH      "/data/app/WSDjc/min_ci.dat"
    #define HIS_DAYCI_PATH      "/data/app/WSDjc/day_ci.dat"
    #define USTA_INFO_PATH      "/data/app/WSDjc/u_sta.dat"
    #define YX_SOE_PATH         "/data/app/WSDjc/yx_soe.dat"
    #define YX_PARA_PATH        "/data/app/WSDjc/yx_para.dat"
#endif

#ifndef	MAX_ENERGY_PHASE
#define MAX_ENERGY_PHASE		4
#endif

#ifndef	MAX_PARTIAL
#define	MAX_PARTIAL				19
#endif

#define PORT_UDP				((PORT_UNIX_DOMAIN<<16)+1)
#define MAX_VPORT_NUM			2

#endif
