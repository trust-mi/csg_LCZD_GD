#ifndef __CTRL_H__
#define __CTRL_H__

//控制类型
#define	CTRL_YK					1	//遥控
#define	CTRL_MEK				2	//月电控
#define	CTRL_BEK				3	//购电控
#define	CTRL_XDPK				4	//限电控
#define	CTRL_FRPK				5	//厂休控
#define	CTRL_TMPK				6	//时段控

#define MSG_CTRL_OPEN			1	//跳闸
#define MSG_CTRL_CLOSE			2	//合闸

#define NAME_TASK_CTRL			"sys_Ctrl"

typedef struct _TCtrlCfg{
	uint8	byNo;						//总加组序号
	uint8	byMPNum;					//总加测量点个数 
	uint8	byCSGAddFlag;				//南网累加标识
	uint16	MP[16];						//总加测量点列表
	uint8	AddFlag[16];				//总加测量点标志 D6: 0-正向;1-反向 D7:0-加 1-减
}TCtrlCfg;

//电控相关
typedef struct _TCtrlEK{
	uint8		byValid;
	TCtrlCfg	Cfg;
	
	uint8		byFlag_EK;				//电控投入标志	
	uint32		flag_MEKSw;				//月电控轮次标志
	uint32		flag_BEKSw;				//购电控轮次标志	
	//电量控
	long		nDD_MonFix;				//月电度定值
	long		nDD_SWSkp;				//轮次电量
	uint32		dwBEKSheetNo;			//购电单号
	uint8		byBEKFlag;				//购电标志
	long		nDD_BEK;				//购电量	
	uint16		wPer_MEKCoft;			//月电控浮动系数
	uint8		byDir_MEKCoft;			//月电控浮动属性
//	TEkTM		EkTM;					//电控费率时段	
}TCtrlEKParam;

//功控相关
typedef struct _TCtrlPK{
	uint8		byValid;
	uint8		byMin_Slide;			//功率计算滑差时间
	TCtrlCfg	Cfg;
	
	uint8		byFlag_PK;				//功控投入标志bit0-攻控，bit1-厂休控 bit2-临时限电控
	uint8		byFlag_PKSw;			//功控轮次标志
	//临时限电
	uint16		wMins_LSXD;
	uint8		byCoft_LSPK;			//临时限电指标%

	//最低负荷
	int64		nPower_Safe;			//最低负荷
	
	//厂休控制
	int64		nPower_FRFix;			//厂休控定值
	uint16		wMins_FRStart;			//厂休控限电起始日期
	uint16		wMins_FRXD;				//限电时间---设置时更新，从数据中心加载，会导致时间错误
	uint8		byFlag_FRXD;			//厂休限电标志
	
	uint32		dwSecs_PKJumpAlm;		//功控跳闸告警时间
	uint32		dwSecs_PKResume;		//功控跳闸恢复时间
	
	TPkTM		PkTM[4];				//攻控时段
	uint8		byDir_PKCoft;			//上下浮标志
	uint16		wPer_PKCoft;			//功控浮动系数	
}TCtrlPKParam;

//通用部分
typedef struct {
	uint8		bdFlag;					//保电状态
	uint16		autoBdTime;				//与主站无通讯进入保电时间
	uint8		Sw2YK[MAX_YK_NUM];		//轮次和开关号（数组中为实际的开关号）
//	uint8		ctrlType;				//控制脉冲脉宽
	
	uint16		wMins_YKTime;			//遥控拉闸时间（单位：分钟 0代表遥控后不自动合闸，否则代表延时本时间后自动合闸）
	uint16		wMins_YKAlm;			//拉闸命令告警时间
}TCtrlCommParam;

typedef struct _TCtrlParam{
	uint32		dwImagicB;
	TCtrlCommParam	commParam;		//通用数据
	TCtrlEKParam	ekParam;		//电控数据
	TCtrlPKParam	pkParam;		//功控数据
	uint32		dwImagicE;
}TCtrlParam;

typedef struct _TYkInfo{
	BOOL    bValid;                     //是否有效
	uint32	dwTime;						//遥控命令投入时间(秒)
	uint32	dwDelay;					//告警延时
	uint32	dwJumpTime;					//跳闸时间
	uint8	byAutoResume;				//自动合闸
}TYkInfo;

typedef struct _TfkDaemon{
	
	TSwStatus	*pSwStatus;				//开关状态
	uint32		ykSwStatus;				//遥控开关状态

	uint32		ykAlmFlag;				//遥控告警
	
	uint32		swValid;				//当前轮次有效状态
	//模组相关最多4个模组
	uint8		lastCtrlData[MAX_YK_NUM];
	TYkInfo		Yk[MAX_YK_NUM];			//遥控参数
}TfkDaemon;

TCtrlParam *pGetCtrlParam(void);
uint8 switchSw2Lc(uint8 sw);

void ctrlNvRam2File(void);
void ctrlWriteLeftDD(DLONG nLeftDD);
#endif
