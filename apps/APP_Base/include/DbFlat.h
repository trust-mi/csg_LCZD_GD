#ifndef _DBFLAT_H_
#define _DBFLAT_H_
#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif
#include "grp.h"
#include "sysData.h"
	
#define CSG_TKPARA_SIZE_MAX		(512)	
#define CSG_PARAM_SIZE_MAX		(512)

typedef enum
{
	Order_Pos = 0,
	Order_Rev,
	Order_Def = 0xFF,		
}DBC_Order;

#if (MOS_MSVC)
#pragma pack(1)
#endif
	
//测量点参数定义
typedef uint8 TCSG_E0800000;				//测量点状态
typedef uint8 TCSG_E0800001;				//测量点性质
typedef struct  _e0800002{
	uint8 szaddr[6];					
}PACK TCSG_E0800002;						//测量点地址
typedef uint8 TCSG_E0800003;				//测量点通信规约
typedef uint8 TCSG_E0800004;				//电能表类型
typedef uint8 TCSG_E0800005;				//总分类型
typedef uint8 TCSG_E0800006;				//重点用户属性
typedef uint8 TCSG_E0800007;				//拉闸功能
typedef uint8 TCSG_E0800008;				//最大费率数
typedef TCSG_E0800002 TCSG_E0800009;		//采集器地址
typedef uint8 TCSG_E080000A;				//测量点端口号
typedef struct _e080000b{
	uint8 byBuadRate;						//波特率
	uint8 byPP;								//校验方式
	uint8 byDD;								//数据位
	uint8 bySS;								//停止位
}PACK TCSG_E080000B;						
typedef uint16  TCSG_E080000C	;			//CT变比
typedef uint16  TCSG_E080000D	;			//PT变比
typedef struct _DIE080000F{
	TCSG_E0800000   nvalid;					//测点有效性
	TCSG_E0800001   ncategory;				//测点性质
	TCSG_E0800002   addr;                   //地址（倒序）
	TCSG_E0800003   protocol;				//协议
	TCSG_E0800004   ntype;					//电能表类型
	TCSG_E0800005   istotal;				//总分类型
	TCSG_E0800006   usertype;				//重点用户类型
	TCSG_E0800007   fun_lazha;				//拉闸功能
	TCSG_E0800008   rateNum;				//最大费率数
	TCSG_E0800009   clladdr;				//采集器地址
	TCSG_E080000A   nport;					//端口
	TCSG_E080000B   compara;				//端口参数
	TCSG_E080000C   TA;						//TA变比
	TCSG_E080000D   TV;						//TV变比
}PACK TCSG_E080000F;
	
typedef uint8  TCSG_E0800010	;			//测量点接线方式
typedef uint16  TCSG_E0800011	;			//额定电压
typedef struct _e0800012{
	uint8	databuf[3];						//额定电流	
}PACK TCSG_E0800012;
typedef uint16  TCSG_E0800013	;			//用户申报容量
typedef uint16  TCSG_E0800014	;			//变压器容量
typedef struct _DIE080001F{
	TCSG_E0800010   linetype;
    TCSG_E0800011   ratedvol;
	TCSG_E0800012   ratedcurrent;
    TCSG_E0800013   v_capacity;
	TCSG_E0800014   r_capacity;
}PACK TCSG_E080001F;
	
typedef struct _e0800021{
	uint8 szPass[8];						//电能表通讯密码
}PACK TCSG_E0800021;
typedef struct _e0800022{
	uint8 szUser[8];						//电能表通讯用户名
}PACK TCSG_E0800022;
	
typedef struct _DIE080002F{
	uint8 szUser[8];						//电能表通讯用户名
	uint8 szPwd[8];
}PACK TCSG_E080002F;

typedef struct _DIE0800032{                 //负荷曲线补采补上送控制
	uint8  bc_fun;					     	//补采功能控制（0:关闭 1:开启）
	uint16 bb_cycle;                        //补报周期（单位分钟)
}PACK TCSG_E0800032;	

typedef struct _THIGH_RRI_DI{                 
    uint32 dataid;                         //曲线数据标识
	uint8  interv;                         //对应采集间隔
}PACK THIGH_PRI_DI;	

typedef struct _DIE0800033{                 //高优先级曲线控制参数 （长度不固定）
	uint8  num;					     	    //高优先级数据标识数量
    THIGH_PRI_DI idarry[20];                //最多20个
}PACK TCSG_E0800033;	

typedef struct _DIE0800040{                 //测量点状态字
	uint16  status;					     	    
}PACK TCSG_E0800040;	

typedef struct _DIE0800050{
	uint8 meter_no[6];						//表号
}PACK TCSG_E0800050;
	
typedef struct _DIE0800051{
	uint8 user_no[20];						//户号
}PACK TCSG_E0800051;

typedef struct _DIE080FF00{                  //电能表数据分级归类参数
	uint8 event_level;
}PACK TCSG_E080FF00;

typedef struct ALL_EVENT_T{
    uint32 dataId;                           //数据标识
	uint8  cj_cycle;                         //数据周期
    uint8  cj_unit;                          //数据单位
}PACK ALL_EVENT_T;

typedef struct _DIE000FF00{                  //电能表数据分级参数
	uint8 num;                               //数据个数   
	ALL_EVENT_T event_t[1];                     
}PACK TCSG_E000FF00;

#ifdef FUNC_FLEXIBLE_CTRL
typedef uint16		TCSG_E0020107;		//制冷温度可调范围：最高制冷温度
typedef uint16		TCSG_E0020108;		//制冷温度可调范围：最低制冷温度
typedef uint16		TCSG_E0020109;		//制热温度可调范围：最高制热温度
typedef uint16		TCSG_E0020110;		//制热温度可调范围：最低制热温度
typedef uint16		TCSG_E000019A;		//温湿度传感器阈值上限
typedef uint16		TCSG_E000019B;		//温湿度传感器阈值下限
#endif	

#ifdef FUNC_DATASHARE
typedef struct _PDINFO{
	uint8 flag;  //bit0-设备注册 bit-1获取guid bit2-网管注册 bit-3网管guid bit-6状态变化 bit-7状态
	char guid[64];   
	char staguid[64];
}PACK TPD_INFO;
#endif
typedef struct _CSG_METER_CFG
{
	TCSG_E080000F      basic;      /**< 基本信息	*/
	TCSG_E080001F      extend;     /**< 扩展信息	*/
	TCSG_E080002F      userpwd;    /**< 用户名密码	*/
	TCSG_E0800032      bcctrl;     /**< 曲线补采   	*/
	TCSG_E0800033      bcId;       /**< 补采标识   	*/
	TCSG_E0800040      metersta;   /**< 测量点状态字   	*/
	TCSG_E0800050      meterno;    /**< 表号    	*/
	TCSG_E0800051      userno;     /**< 户号    	*/
	TCSG_E080FF00      evtclass;   /**< 分级类号  	*/
#ifdef FUNC_FLEXIBLE_CTRL
    TCSG_E0020107      maxCool;		//最高制冷温度
    TCSG_E0020108      minCool;		//最低制冷温度
	TCSG_E0020109      maxHeat;		//最高制热温度
	TCSG_E0020110      minHeat;		//最低制热温度
	TCSG_E000019A      thUpper;		//温湿度传感器上限
	TCSG_E000019B      thLower;		//温湿度传感器下限
#endif
#ifdef FUNC_DATASHARE
	TPD_INFO           pdinfo;		//配电信息
#endif
}PACK TCSG_METER_CFG_T;
		
typedef struct tag_CSG_METER
{
	uint16	   nIndex;	   /**< 配置序号	*/
	union{
		TCSG_METER_CFG_T   cfg;   /**< 电表信息集合*/	
		uint8  mpinfo[256];
	};
}CSG_METER_T;

#if (MOS_MSVC)
#pragma pack()
#endif

typedef struct tag_CSG_THRESHOLD{
	uint8  th_upMin;                //过载判断时间
	uint8  th_upResmin;             //过载恢复判断时间
	uint8  th_dwnMin;               //失压失流判断时间
	uint8  th_dwnResMin;            //失压失流恢复判断时间
	uint8  th_vErrMin;              //电压逆相序判断时间
	uint8  th_vErrResMin;           //电压逆相序恢复判断时间
	uint8  th_cPolarErrMin;         //电流反极性判断时间
	uint8  th_cPolarErrResMin;      //电流反极性恢复判断时间
	uint8  th_timeErrMin;           //电表时钟异常阀值
	uint8  th_flyErr;               //电能表飞走阀值(缺省为10倍)
	uint16 th_ddStop;               //电表停走阀值(0.1KWh)
	uint32 th_ddAlm;                //剩余金额不足阀值
	uint32 th_monflow;
}CSG_THRESHOLD_T;

typedef struct _TPkTM{
	uint8	byTmNum;								//时段个数
	TTime	TimeStart;								//时段执行开始时间
	TTime	TimeEnd;								//时段执行结束时间
	uint8	byFreq;									//执行频率
	uint16	awStartMin[8];							//时段开始时间
	uint8	byTMValid;								//时段投入标识
	int64   adwFixVal[8];							//时段定值
	uint32	dwFlag;									//标志omm
}TPkTM;		

typedef struct _TEkTM{
	uint8	byFvNum;								//终端电能费率个数
	uint8	Type_TM[48];							//时段的费率序号0~13
}TEkTM;		

typedef struct _TYx{
	uint32  dwTM;		
	uint16  wOldStatus;
	uint16	wOldValid;	
}TYx;	

typedef struct _TDiffRule
{
	uint32 dwDI;
	uint16 wMPNo[2];
	uint32 dwMM;
	uint16 wRR;
	uint16 wSS;
}TDiffRule;

typedef struct _TDiffCfg
{
	uint8 byNum;
	TDiffRule DiffRule[MAX_DIFF_NUM];
	uint8 byTag[32];
}TDiffCfg;

typedef struct _TOverLoadCfg
{
	uint16 active_limit;
	uint16 recover_limit;
	uint8  active_time;
	uint8  recover_time;
}TOverLoadCfg;

//重点
typedef struct{
	uint16	mpno;	//测量点号
	uint8	valid;	//有效性
}TMPVip1;

typedef struct  
{
	uint8	yxShakeValid;				//遥信防抖有效状态
	uint8	yxshakeSta;					//遥信防抖状态
	uint32	yxLastTime[MAX_YX_INPUT];	//上次遥信变位时间
	TTime	tTime[MAX_YX_INPUT];		//变位时间
	uint8	yxChangeFlag;				//遥信变位状态
	uint32	mcCount[MAX_YX_INPUT];		//脉冲计数
}TYxShark;

typedef struct{
	uint8	valid;		//有效
	uint8	change;		//变化
	uint8	oldFunc;	//上次
	uint8	nowFunc;	//功能
}TYxFunc;

typedef struct
{
	//本体
	uint8	yxValid;					//遥信有效状态
	uint8	yxStatus;					//遥信当前状态
	TYxShark jlInfo;

#ifdef FUNC_DATASHARE
	TYxShark pdInfo;
	TYxFunc	yxFunc[6];					//遥信类别
#endif

	//综合
	uint32	sysYxValid;					//整体遥信有效性
	uint32	sysShakeSta;				//终端遥信状态
}TYXInfo;

typedef struct  
{
	uint8	byStatus;					//告警状态0x5A:发生 0xA5:恢复 其他:未发生
	uint8	byNum;						//研判次数
}TAuxAlam;

//终端基本参数
typedef struct _TCsgCfg 
{
	uint32  dwImagicB;
	uint8   byACDCFlag;                              //5A-交流 A5-直流
	uint8   BaseBuffer[64 * 1024];                   //系统参数区
	uint8   paraTskBuff[4096];
	uint8   commTskBuff[CSG_TKPARA_SIZE_MAX * 255];  //普通任务参数区
	uint8   tranTskBuff[CSG_TKPARA_SIZE_MAX * 255];  //中继任务参数区
	uint8   metrTskBuff[CSG_TKPARA_SIZE_MAX * 255];  //表端任务参数区
	uint8   pushTskBuff[CSG_TKPARA_SIZE_MAX * 255];  //数据推送任务参数区
	uint8   allEvntBuff[CSG_TKPARA_SIZE_MAX * 33];   //全事件采集
	CSG_METER_T metCfgs[CSG_MAX_MP_NUM];             //测量点参数区
	uint32  dwImagicE;
	uint32  OldTaskTime[10][1024]; //TODO
	
	uint32	dwMaxMonFlow;				//最大月通信流量	
	//遥信
	TYXInfo	yxInfo;						//遥信		
	int32	nPower_Safe;				//终端保安定值
    //自适应APN
	uint8   byAutoAPN;
    //差动配置
	TDiffCfg DiffCfg;
	TAuxAlam tAuxAlam;					//辅助电源告警
	TOverLoadCfg OverLoadCfg;			//负荷过载配置
	//日冻结补采天数
	uint8    bcDayNum;                  //BIT7-有效性
	uint8	dataShare;					//共享数据开关---已弃用
}TCsgCfg;

typedef struct _TOTPCfg 
{
	uint32  dwImagicB;
	uint8   sys_assetnumer[24];  //资产编号
	uint8   sys_extend_buf[2048];
	uint32  dwImagicE;
}TOTPCfg;

#define MARRAYTMP			100			//动态数组(临时结构)的大小 
typedef struct _THisBuf{
	union
	{
		struct  
		{
			uint8	DataType;						//数据类型
			uint8	byDevType;						//设备类型	
			uint8	byDevNo;
		};
		struct  
		{
			uint16	wMPNo;							//测量点号
			uint32	dwFrzTime;						//冻结时标
			uint16	wMpList[100];	//重点用户列表MAX_ZBMULTIMETER_NUM
		};			
	};
	uint32 Buf[MARRAYTMP];
}THisBuf;

typedef struct _TFileCheck{
	void *ipvFBuf;						//输入项：文件缓冲区
	uint32 idwFLen;						//输入项：文件长度
}TFileCheck;

#define MAX_DBCCACHE_SIZE		4096
typedef struct{
	uint16				mpno;		//测量点
	uint32				dataId;		//数据标识
	uint32				saveTime;	//存储时间
	uint16				len;		//数据长度
	uint8				data;		//数据内容
}TCacheBody;
typedef struct{
	uint16				count;		//数量
	TCacheBody			body;		//数据信息
}TCacheData;

typedef struct _cacheInfo
{
	struct _cacheInfo	*next;
	struct _cacheInfo	*pre;
	
	size_t				key;
	
	uint32				sTime;	//起始时间
	uint32				eTime;	//结束时间
	uint32				lastTime;//最后一个数据时间
	uint32				dealTime;//处理时间

	uint8				status;	//1-完成，2-中断 3-超时
	uint8				integrity;//0-完整，1-不完整
	uint8				order;	//排序 0-正序，1-倒序
	uint8				afn;
	uint32				dataId;
	uint16				mpno;

	uint8				cache[MAX_DBCCACHE_SIZE];
}TCacheInfo;

#ifdef FUNC_LVTS
typedef struct{
    uint16 Fzmp_valid;				//分支对应测量点有效性BIT0-BIT11--测量点1600-1611
	uint16 Fzmp_Regisvalid;			//分支测量点注册有效性BIT0-BIT11--测量点1600-1611
	uint16 Fzsensormp_Regisvalid;	//分支感应模块注册有效性BIT0-BIT11--测量点1640-1651
	char  appName[30];				//业务APP名称
	uint32 lasttime;				//上次查询分支模组状态时间
}FZSta;

typedef struct{
	char  metid_str[8];				//请求测量点
	char  DI_str[16];				//请求DI
	uint8  byRxValid;				//数据有效性
	uint8  databuff[512];			//向业务APP请求数据
	uint32 len;						//数据长度
	uint32 requesttime;				//查询数据时间
}FZData;
#endif

BOOL IsACSupply(void);
uint16 GetJCType(void);
BOOL db_GetRecordDataByTime(uint16 wMPNo,uint32 sTime,uint32 eTime,uint32 dataid,uint8 *pBuf,uint16 wLen);
BOOL db_GetAlarmDataByTime(uint16 wMPNo,TTime *pSTime,TTime *pETime,uint32 dataid,uint8 byOrder,uint8 *pBuf,uint16 wLen);
BOOL db_GetEventDataByTime(uint16 wMPNo,TTime *pSTime,TTime *pETime,uint32 dataid,uint8 *pBuf,uint16 wLen);
BOOL db_GetEventDataByNo(uint16 wMPNo, uint32 No_from, uint32 No_to, uint32 dataid, uint8 *pBuf, uint16 wLen, uint32 No);

BOOL db_WriteRecordData(uint16 mpno,uint32 dataid,uint32 frztime,uint8 *pBuf,uint16 wlen);
int db_WriteNormalData(uint16 mpno,uint8 afn,uint32 dataid,uint8 *pBuf,uint16 wlen);
BOOL db_ReadNormalData(uint16 mpno,uint8 afn,uint32 dataid,uint8 *pBuf,uint16 wlen);
BOOL JC_ProxyTrans(uint8 *pTxBuf,uint16 txLen,uint8 *pRxBuf,uint16 *rxLen);

//属性字的d7位为1时，该数据无效。
BOOL IsDlt645_07(uint16 wDrvID);
BOOL IsDlt645_97(uint16 wDrvID);

void SaveSysNvRam(void);
//系统部分数据接口
//下行
void sys_WriteAI(uint32 dwNo,uint32 dwVal);
void sys_AddSta(uint32 dwNo,uint32 dwInc);
BOOL mpCSGReadUnbal(uint8 byDMType,uint8 byType,uint32 dwNo,uint8 *pData);
//上行
void ResetSysData(void);
BOOL sys_ReadRSta(uint32 dwNo,uint8 byType,uint32 *pData);
BOOL sys_ReadHisDStaMM(uint8 byType,TTime *pTime,uint32 dwNo,uint8 *pData);
BOOL sys_ReadDStaMM(uint8 byType,TTime *pTime,uint32 dwNo,uint8 *pData);
BOOL sys_ReadHisMStaMM(uint8 byType,TTime *pTime,uint32 dwNo,uint8 *pData);
BOOL sys_ReadMStaMM(uint8 byType,TTime *pTime,uint32 dwNo,uint8 *pData);	
BOOL sys_ReadAI(uint32 dwNo,uint32 *pdwVal);
uint8 sysYXReadFromModule(void);
void sysYXReadDaemon(void);
uint16 sysYXReadVer(uint8 byFlag);
uint32 yx_sysStatus(uint32 *data);
#ifdef FUNC_DATASHARE
void yx_pd_getStatus(TYxShark *pInfo);
void yx_funcSet(uint8 index,uint8 func);
BOOL yx_funcChange(uint8 index);
BOOL yx_funcGet(uint8 index,uint8 *nowFunc,uint8 *oldFunc);
uint8 yx_change_num(void);
void yx_staClear(void);
#endif
//南网专用
uint16 sysTerStatus(void);
uint16 sysFKstatus(uint8 type);
uint16 sysCSGCtrlStatus(void);
void sysYkAttr(uint8 id,uint8 *data);
BOOL sysCSGReadTDInfo(uint8 byRStaType,uint32 dwNo,uint8 *pBuf);

//测量点接口
void mpResetData(void);
void mpWriteCI(uint16 wMPNo,uint32 dwNo,uint32 dwCI);
BOOL mpReadCI(uint16 wMPNo,uint32 dwNo,uint32 *pCI);

BOOL mpReadDTDData(uint16 wMPNo,TTime *pTime,TMPPWOffRec *pData);
BOOL mpReadPrepaid(uint16 wMPNo,uint32 dwNo,uint32 *pCI);
BOOL mpCSGReadHg(uint16 wMPNo,uint32 dwNo,uint8 *pBuf);
BOOL mpCSGReadHg_M(uint16 wMPNo,uint32 dwNo,uint8 *pBuf);
BOOL mpCSGReadMoudleAsset(uint16 wMPNo,uint8 byNo,uint8 *pBuf);
BOOL mpCSGReadLCDHg(uint16 wMPNo,uint32 dwNo,uint32 *pCI);
BOOL mpCSGReadPF(uint8 byType,uint8 byNo,uint8 *pData);
//参数
void FreshPara(uint32 dwType);
uint16 GetSuccNum(uint8 byType,uint8 byPortNo);
//新程序
void mpWriteOpen(uint16 mpno,uint8 id,uint8 flag,uint32 *base,uint32 *data);
void mpWriteMCI(uint16 wMPNo,uint32 dwNo,uint32 dwCI);

BOOL mpReadMonCI(uint16 wMPNo,uint32 dwNo,uint32 *pCI);
void mpWriteDayCI(uint8 byDay,uint16 wMPNo,uint32 dwNo,uint32 dwCI);
void mpWriteDayXL(uint16 wMPNo,uint32 dwNo,TXL *pXL);
BOOL mpReadDayXL(uint16 wMPNo,uint32 dwNo,TXL *pXL);

void mpWriteXL(uint16 wMPNo,uint32 dwNo,TXL *pXL);
BOOL mpReadXL(uint16 wMPNo,uint32 dwNo,TXL *pXL);
void mpWriteMonXL(uint16 wMPNo,uint32 dwNo,TXL *pXL);
BOOL mpReadMonXL(uint16 wMPNo,uint32 dwNo,TXL *pXL);//二类数据月冻结
BOOL mpReadMCI(uint16 wMPNo,uint32 dwNo,uint32 *pCI);
void mpWritePrepaid(uint16 wMPNo,uint32 dwNo,uint32 dwCI);
void mpWriteAI(uint16 wMPNo,uint32 dwNo,int32 nAI);

BOOL mpReadAI(uint16 wMPNo,uint32 dwNo,int32 *pAI);

BOOL mpReadXB(uint16 wMPNo,uint32 dwDI,uint16 *pHarm);
BOOL mpReadHarmP(uint16 wMPNo,uint32 dwDI,int32 *pHarm);
BOOL mpReadHarmAng(uint16 wMPNo,uint32 dwDI,uint16 *pHarm);
BOOL mpReadDMXB(uint16 wMPNo,uint8 byType,uint32 dwNo,int32 *pnAI);
BOOL mpProxyData(uint16 wMPNo,uint32 oad,HPARA hData,uint8 num);

BOOL mpReadDDx(uint16 wMPNo,uint32 dwNo,uint32 *pdwData);
BOOL mpReadMDx(uint16 wMPNo,uint32 dwNo,uint32 *pdwData);
BOOL mpReadDxSySl(uint8 byType,uint16 wMPNo,uint32 dwNo,uint32 *pdwData);
void mpWriteMetCfg(uint16 wMPNo,uint32 dwNo,uint32 dwPara);
BOOL mpReadMetCfg(uint16 wMPNo,uint32 dwNo,uint32 *pData);
BOOL mpClearDx(uint16 wMPNo);
void mpWriteDLInfo(uint16 wMPNo,uint16 wNo,uint32 dwData);
BOOL mpReadCJTime(uint16 wMPNo,uint32 dwNo,uint32 *pdwTime);

void mpWriteAIEx(uint16 wMPNo,uint32 dwNo,uint32 dwAI);
BOOL mpReadAIEx(uint16 wMPNo,uint32 dwNo,uint32 *pdwAI);
void mpCSGWriteAIEx(uint16 wMPNo,uint32 dwNo,uint32 dwAI);
BOOL mpCSGReadAIEx(uint16 wMPNo,uint32 dwNo,uint32 *pdwAI);
void mpAddTxCount(uint16 wMPNo);
void mpWriteMeterData(uint16 wMPNo,uint32 dwNo,uint32 dwData);
BOOL mpReadMeterData(uint16 wMPNo,uint32 dwNo,uint32 *pData);
void mpWriteOtherData(uint16 wMPNo,uint32 dwNo,uint32 dwData);
BOOL mpReadOtherData(uint16 wMPNo,uint32 dwNo,uint32 *pData);
BOOL mpDealInfo(uint16 wMPNo,uint32 dwNo,uint32 dwData);
void mpFreshSta(uint16 wMPNo,uint32 dwAddMins);
void ClearMPDataFlag(uint16 wMPNo);
void InitStopAlmStatus2(uint16 wMPNo);
void mpEventDaemon(uint16 wMPNo);
void mpPowerOnInit(void);
uint16 mpGetIUnbal(uint16 wMPNo);
uint16 mpGetVUnbal(uint16 wMPNo);
void mpCommErr(uint16 wMPNo,uint32 *pdwTime,BOOL flag);
void mpDataNvRam2File(void);
void mpInitHData(void);
void mpSaveData(uint32 dwTimeNew);
BOOL mpReadDData(uint16 wMPNo,uint8 byType,TTime *pTime,uint32 dataid,uint32 *pData);
BOOL mpReadStepDCI(uint16 wMPNo,TTime *pTime,uint32 dwNo,uint32 *pCI);
BOOL mpReadMData(uint16 wMPNo,uint8 byType,TTime *pTime,uint32 dataid,uint32 *pData);
BOOL mpReadHMonTimeData(uint16 wMPNo,uint8 byType,TTime *pTime,uint32 dwNo,uint32 *pData);
BOOL mpReadPrepaidHisDData(uint16 wMPNo,uint8 byType,TTime *pTime,uint32 dwNo,uint32 *pData);
BOOL mpWrieTDSysData(uint16 wMPNo,uint32 *pdwData);
BOOL mpReadTDSysData(uint16 wMPNo,uint32 dwNo,uint32 *pData);
BOOL mpReadPhaseDData(uint16 wMPNo,TTime *tTime,uint8 *pPhase,uint8 *pType);
BOOL mpReadAssetData(uint16 wMPNo,TTime *tTime,uint8 *pData);

//
void csg_dbasebuf_2_structdata(uint8 byType,uint8 *pBuf,uint32 datalen,HPARA hData);
uint16 csg_structdata_2_gybuf(uint8 datatype,uint8 dataindex,uint8 signbit,HPARA hData,uint8 *pOutData);
//控制数据
int64 ctrlAvgPower(uint8 byMins);
BOOL ctrlReadMCI(uint8 id,int32 *pCI);
//总加组
void ctrlResetData(BOOL bData);
BOOL ctrl_valid(uint8 type);
BOOL sys_setBD(void);
//测量点
void mpComResume(uint16 wMPNo);
void mp_set_commfailcount(uint16 mpno,uint8 count);
uint8 mp_get_commfailcount(uint16 mpno);
BOOL mpIsCommFail(uint16 mpno,uint16 failnum);
uint8 mp_get_mpstatus(uint16 mpno,uint8 type);
//////////////////////////////////////////////////////////////////////////
void taskCSGReadUpTime(uint8 byTaskNo,uint8 byType,uint32 *pdwTime);
void taskCSGWriteUpTime(uint8 byTaskNo,uint8 byType,uint32 dwTime);
uint32 getCommTaskUpTime(uint8 byTaskNo,uint8 portIndex);
//////////////////////////////////////////////////////////////////////////
void popInfoWrite(uint8 type,uint32 *pData,uint32 almTime);
void AlmInfoWrite(uint8 byType,uint32 *pPara,uint32 almTime);
void msgWrite(uint8 byType,uint16 showTime,char *msg,uint16 len);
void InitPara(uint8 byType);
void InitFKData(BOOL bData);
void InitMPParas(void);
BOOL sysCSGGetMac(uint8 *buf,uint8 len);

//采集失败测量点信息
uint16 getFailNum(uint8 type,BOOL bOk);
uint16 getFailList(uint16 start,uint16 *list,uint8 listNum);

//缓存结构
void cache_init(void);
HPARA cache_getTimeRecord(uint16 mpno,uint32 frzTime,uint32 dataId,uint16 *len);
BOOL readRecord(uint16 mpno,uint32 sTime,uint32 eTime,uint8 afn,uint32 dataId,uint8 choice,uint8 order);
void cache_initData(void);
BOOL cache_checkIn(uint16 mpno,uint8 afn,uint32 dataId,uint32 frzTime);
BOOL mpCSGReadFluc(uint16 wMPNo,uint32 dwNo,uint32 *pBuf);
BOOL mpCSGReadFlick(uint16 wMPNo,uint32 dwNo,uint32 *pBuf);
BOOL mpCSGReadDiffStat(uint16 wMPNo,uint32 dwDI,uint8 *pBuf);

#define MAX_METEREVNTBUF_NUM	8		//2的n次幂
//电表采集用
#define MAX_METEREVENT_NUM		28		//最多电表事件个数

#define MAX_EVENT_CJ_NUM		3		//单个事件最多上采次数	

#define MAX_EVENT_UP			32		//最大上报缓冲区个数	

//任务上报
#define MAX_CSGUPTASK_USERS		8
#define MAX_TASKLIST_NUM		512

typedef struct _TTaskListInfo{
	uint8	taskNo;
	uint8	type;		//任务类型
	uint32	sTime;		//任务启动时间	
}TTaskListInfo;

typedef struct _TCsgUpTaskList{
	uint16	rPtr[MAX_UPTASK_USERS];
	uint32	userId[MAX_UPTASK_USERS];
	uint8	userFlag[MAX_UPTASK_USERS];
	//普通和中继每个任务对应的执行时间
	uint32	exeTime[2][256];//上次执行时间
	
	TTaskListInfo taskList[MAX_TASKLIST_NUM];
	uint16	wPtr;	//写指针
}TCsgUpTaskList;

//////////////////////////////////////////////////////////////////////////
typedef struct 
{
	uint16			wMPNo;												//待上报测量点号
	uint8			byLen;												//待上报数据长度
	uint8			Buf[255];											//待上报数据
}TMetEveUpUnit;

typedef struct 
{
	uint8			byRPtr;												//缓冲区读指针
	uint8			byWPtr;												//缓冲区写指针
	TMetEveUpUnit	MetEveUpUnit[MAX_EVENT_UP];							//缓冲区
}TMetEveUpCtrl;

TMetEveUpCtrl *pGetMetEveUpCtrl(void);
void WriteMetEveBuf(uint16 wMPNo,uint8 *pData,uint8 byLen);
BOOL IsHaveEveUp(void);
TMetEveUpUnit *pGetMetEveUpUnit(void);

int32 acquire_csgUpTask_user(uint32 userId);
BOOL ReadNewCsgUpTask(int32 userNo,TTaskListInfo *pInfo);
void IncCsgTaskPtr(int32 userNo);
uint16 GetUpCsgTaskNum(int32 userNo);

extern THisBuf *pHisBuf;
extern HPARA _PV_Hisbuf;

///////////////////////////////////////////////////////////////
//	宏 名 称 : 数据类型宏定义
//	功    能 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2015年3月20日
///////////////////////////////////////////////////////////////
#define	MTP_AI					1			//遥测（瞬时量）
#define	MTP_CI					2 			//电度 (电量)
#define	MTP_XL					3 			//需量
#define MTP_MM					4 			//极值
#define MTP_STA					5 			//统计数据
#define	MTP_MXL					6			//月需量
#define	MTP_DCI					7
#define	MTP_MCI					8
#define	MTP_DAISTA				9
#define	MTP_MAISTA				10
#define	MTP_DCIEX				11  		//预付费
#define	MTP_XBMM				12
#define	MTP_XBSTA				13
#define MTP_MM_PAY				14			//预付费控制
#define	MTP_MM_BP				15			//国网698报批稿极值
#define MTP_CJTIME				16 			//采集时间
#define MTP_METSTAT		    	17 			//电表状态字
#define MTP_SY					19			//失压
#define	MTP_MCI_BC				20
#define	MTP_MXL_BC				21
#define MTP_GY					22			//规约结构

#define MTP_DATE                25          //日期
#define MTP_TIME                26          //时间
#define MTP_DTTM                27          //日期及时间
#define MTP_HCI                 28          //实时精确电能
#define MTP_HDCI                29          //日精确电能
#define MTP_HMCI                30          //月精确电能

#define MTP_PF_ZONE             79          //功率因数区段
#define MTP_VHG			    	80          //电压合格率统计
#define MTP_MM_CUR		    	81          //电流极值统计
#define MTP_MM_PWR			    82          //功率极值统计
#define MTP_MM_PF		    	83          //功率因数极值统计
#define MTP_UB_CUR		    	84          //电流不平衡越限统计
#define MTP_UB_VOL		      	85          //电压不平衡越限统计
#define MTP_DUB_CUR		    	86          //日电流不平衡越限统计
#define MTP_DUB_VOL			    87          //日电压不平衡越限统计
#define MTP_MUB_VOL             88          //月电压不平衡越限统计

#define MTP_RR_VOL              92          //电压（实时）
#define MTP_RR_CUR              93          //电流（实时）
#define MTP_RR_IN               94          //零线电流（实时）
#define MTP_RR_PWR              95          //功率（实时）
#define MTP_RR_PF               96          //功率因数（实时）
#define MTP_RR_ANG              97          //相角（实时）
#define MTP_RR_HZ				98          //频率（实时）
#define MTP_RR_I0               99          //零序电流（实时）

#define MTP_AI_VOL             100          //电压（曲线）
#define MTP_AI_CUR             101          //电流（曲线）
#define MTP_AI_I0              102          //零线电流（曲线）
#define MTP_AI_PWR             103          //功率（曲线）
#define MTP_AI_PF              104          //功率因数（曲线）
#define MTP_AI_XL              105          //需量（曲线）
#define MTP_AI_EN4             106          //电能4项（曲线）
#define MTP_AI_EN2             107          //电能2项（曲线）
#define MTP_AI_HN4             108          //高精度电能4项（曲线）
#define MTP_AI_HN2             109          //高精度电能2项（曲线）

#define MTP_NUL                112
#define MTP_DSTA               113
#define MTP_DXB                114
#define MTP_MXB                115
#define MTP_DCAP               116
#define MTP_DTM                117          //日冻结时间
#define MTP_DPF				   118          //日冻结功率因数

#define MTP_MM_CUR_EX		   119          //日电流极值统计(扩展)
#define MTP_DUB_CUR_EX         120          //日电流不平衡越限统计(扩展)
#define MTP_FREQ_STAT		   121          //日频率合格率统计
#define MTP_ABER_STAT		   122          //日谐波畸变率统计
#define MTP_FLICK_STAT		   123          //日电压闪变合格率统计
#define MTP_FLUC_STAT		   124          //日电压电压波动数统计
#define MTP_ABER_STAT_EX	   125          //日谐波畸变率统计
#define MTP_QUALITY_STAT	   126          //电能质量统计
#define	MTP_HOUR_DD			   127			//整点冻结
#define	MTP_DX_STAT			   128			//断相统计
#define	MTP_SYL_STAT		   129			//失压失流统计
#define MTP_XB_ANG			   130			//谐波电压电流相角
#define MTP_XB_PWR			   131			//谐波功率
#define MTP_EC_DD			   132			//日电碳计量统计数据

//云南光伏
#define MTP_RR_VOL_PV		   140			//逆变器电压块
#define MTP_RR_CUR_PV          141          //逆变器电流块
#define MTP_RR_PWR_PV		   142			//逆变器功率块
#define MTP_RR_PF_PV		   143	        //逆变器功率因数块
#define MTP_RR_YC_PV		   144	        //逆变器遥测数据块

#define MTP_MINCUR_STAT		   145			//分钟级数据统计数据

#define MTP_LOADIDF			   150			//负荷辨识数据

#define	MT_MP					1			//模块类型
#define	MT_GRP					2
#define	MT_SYS					3

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif
#endif
