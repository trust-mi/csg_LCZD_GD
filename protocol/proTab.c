///////////////////////////////////////////////////////////////
//	文 件 名 :proTab.c
//	文件功能 :规约
//	作    者 : 蒋剑跃
//	创建时间 : 2021年7月27日
//	项目名称 ：Apps
//	操作系统 :
//	备    注 :
//	历史记录： :
///////////////////////////////////////////////////////////////
#include "__def.h"
#include <string.h>
#include "gy.h"
extern void gy_SWeiHu(HPARA hPara);
#define MD_MDLT645_CSG
#define MD_MGDW698
#define MD_VPP645

#ifdef MD_MDLT645_CSG
extern void gy_MDLT645(HPARA hPara);
#else
#define gy_MDLT645		NULL
#endif

#ifdef MD_SGDW698
extern void gy_SGDW698(HPARA hPara);
#else
#define gy_SGDW698		NULL
#endif

#ifdef MD_VPP645
extern void gy_VPP645(HPARA hPara);
#else
#define gy_VPP645		NULL
#endif

extern void gy_CSG2019(HPARA hPara);

#ifdef MD_MJC698
extern void gy_MJC698(HPARA hPara);
#else
#define gy_MJC698		NULL
#endif
#ifdef MD_MGDW698
extern void gy_MGDW698(HPARA hPara);
#else
#define gy_MGDW698		NULL
#endif
#ifdef MD_MLCMONITOR
extern void gy_MLcMonitor(HPARA hPara);
#else
#define gy_MLcMonitor		NULL
#endif

#ifdef MD_MMODBUS
extern void gy_MModBus(HPARA hPara);
#else
#define gy_MModBus   NULL
#endif

#ifdef MD_MCJT188
extern void gy_MCJT188(HPARA hPara);
#else
#define gy_MCJT188   NULL
#endif

#ifdef MD_MECA
extern void gy_MECA(HPARA hPara);
#else
#define gy_MECA   NULL
#endif

#ifdef MD_MHYW645
extern void gy_MHYW645(HPARA hPara);
#else
#define gy_MHYW645   NULL
#endif

#ifdef MD_MultiMeter
extern void gy_MDMultiMeter(HPARA hPara);
#else
#define gy_MDMultiMeter		NULL
#endif

#ifdef MD_MDLMS
extern void gy_DLMS(HPARA hPara);
#else
#define gy_DLMS		NULL
#endif

#ifdef MD_MEDMI
extern void gy_EDMI(HPARA hPara);
#else
#define gy_EDMI		NULL
#endif

#ifdef MD_MIEC1107
extern void gy_IEC1107(HPARA hPara);
#else
#define gy_IEC1107 NULL
#endif

#ifdef MD_MDLT645_97
extern void gy_MDLT645_97(HPARA hPara);
#else
#define gy_MDLT645_97		NULL
#endif
typedef struct _TProCfg{
    char    *szName;							//规约名称
	uint8	byProtocolNo;						//主站定义的规约序号
    FV_H    fGetGyInfo;							//该规约对应的任务入口
}TProCfg;

const TProCfg MProCfgTab[]={
	{"JC_698"	,	0,		gy_MJC698	},		//.交流采样
	{"645_07"	,	1,		gy_MDLT645	},
	{"645_97"	,	2,		gy_MDLT645_97},
	{"MGDW698.45",	3,		gy_MGDW698	},
	{"MCJ188",	    4,		gy_MCJT188	},

	{"M698.45_20",	8,		gy_MGDW698	},		//安徽高精度
	{"MCB"	,		13,		gy_MDLT645	},
	{"MHYW645",     46,     gy_MHYW645  },		//互感器监测装置-不规范645
	{"MultiMeter",  48,     gy_MDMultiMeter },
	{"MModBus",	    5,		gy_MModBus	},		//河南
	{"MModBus",	    55,		gy_MModBus	},		//山东
	{"DLMS",        201,    gy_DLMS     },		//兰吉尔DLMS 山东201
	{"IEC1107",     202,    gy_IEC1107  },		//兰吉尔1107 山东202
	{"vpp645",		203,    gy_VPP645  },		//虚拟电厂
//100以后为特殊采集规约(100号规约被山东用户绑定为TTU通信,不要使用)
	{"MLcMonitor",	110,	gy_MLcMonitor},		//回路巡检
	{"MGDW698_DM",	240,	gy_MGDW698	},		//江苏点名
	{"MECA",        101,    gy_MECA}			// ECOA-通信规约
};

BOOL GetMGyInfo(uint16 wGyID,TMGyInfo *pGyInfo)
{//获取规约
int i,num=ArraySize(MProCfgTab);

	memset(pGyInfo,0,sizeof(TMGyInfo));
	for(i=0;i<num;i++)
	{
		if(MProCfgTab[i].byProtocolNo == (uint8)wGyID)
		{
			if(MProCfgTab[i].fGetGyInfo)
			{
				MProCfgTab[i].fGetGyInfo(pGyInfo);
				if((size_t)MProCfgTab[i].fGetGyInfo == (size_t)gy_MGDW698)
					pGyInfo->byType_698	= 1;
				return TRUE;
			}
		}
	}
	return FALSE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : GetMGyNum
//	函数功能 : 获得主动式规约的个数
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2021年9月14日
//	返 回 值 : uint8
//	参数说明 : void
///////////////////////////////////////////////////////////////
uint8 GetMGyNum(void)
{
int i,num=ArraySize(MProCfgTab);
uint8 gyNum=0;

	for(i=0;i<num;i++)
	{
		if(MProCfgTab[i].fGetGyInfo)
		{
			gyNum++;
		}
	}
	return gyNum;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : *pGetMGyName
//	函数功能 : 获得第no规约的规约名
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2021年9月14日
//	返 回 值 : char
//	参数说明 : uint8 no -从0开始
///////////////////////////////////////////////////////////////
char *pGetMGyName(uint8 no)
{
int i,num=ArraySize(MProCfgTab);
uint8 gyNum=0;

	for(i=0;i<num;i++)
	{
		if(MProCfgTab[i].fGetGyInfo)
		{
			if(no == gyNum)
			{
				return MProCfgTab[i].szName;
			}
			gyNum++;
		}
	}
	return NULL;
}

const TProCfg SProCfgTab[]={
	{"SWeiHu"	,	0,		NULL	},		//0
	{"SGDW698"	,	1,		gy_SGDW698	},		//1
	{"SCSG2019" ,   2,      gy_CSG2019  },      //2
};

BOOL GetSGyInfo(uint16 wGyID,TSGyInfo *pGyInfo)
{//获取规约
int i,num=ArraySize(SProCfgTab);

	memset(pGyInfo,0,sizeof(TSGyInfo));
	for(i=0;i<num;i++)
	{
		if(SProCfgTab[i].byProtocolNo == (uint8)wGyID)
		{
			if(SProCfgTab[i].fGetGyInfo)
			{
				SProCfgTab[i].fGetGyInfo(pGyInfo);
				return TRUE;
			}
		}
	}
	return FALSE;
}