#ifndef __USERDB_H__
#define __USERDB_H__
#include "__def.h"
#include "usrmqtt.h"
#include "gdw698base.h"

#if defined(__cplusplus)
 extern "C" {
#endif
#define MAX_LEN_VERIFIY			6
#define MAX_LEN_DATABUF			8192	//2048

/** @brief 读普通数据	*/
typedef struct tag_DB00050010{
	uint8	logicDevNo;		/**< 逻辑设备号			*/
	uint16	infoPoint;		/**< 信息点号			*/
	uint32	dataID;			/**< 数据项标识			*/
	uint8	attrFlag;		/**< 属性标识			*/
	uint32	BufSize;
} DB00050010_T;
BOOL dbCenter_request_read_normal(DB00050010_T* request, void* data,uint8 *pbyResult);
void dbCenter_response_read_normal(void* response, uint32 dataLen);


/** @brief 写普通数据	*/
typedef struct tag_DB00050011
{
	uint8	logicDevNo;		/**< 逻辑设备号			*/
	uint16	infoPoint;		/**< 信息点号			*/
	uint32	dataID;			/**< 数据项标识			*/
	uint8	attrFlag;		/**< 属性标识			*/
	uint16	wType;
	uint32	dataLength;		/**< 数据长度			*/
	uint8	dataBuf[MAX_LEN_DATABUF];	/**< 数据缓冲			*/
} DB00050011_T;
BOOL dbCenter_request_write_normal(DB00050011_T* request);
void dbCenter_response_write_normal(uint8 response);


/** @brief 读记录型数据	*/
#define MAX_NUM_SUBID		(32)

typedef struct tag_DB00050012
{
	uint8	logicDevNo;		/**< 逻辑设备号			*/
	uint16	infoPoint;		/**< 信息点号			*/
	uint8	selMode;		/**< 时间查询			*/
	uint32	dwBegin;		/**< 时间起始点			*/
	uint32	dwEnd;			/**< 时间结束点			*/
	uint8	orderMode;		/**< 排序方式			*/
	uint32	mainID;			/**< 主数据ID			*/
	uint16	subIDNum;		/**< 次数据ID个数			*/
	uint32	subID[MAX_NUM_SUBID];		/**< 次数据ID			*/
	uint8	attrFlag[MAX_NUM_SUBID];	/**< 属性标识	*/
	uint8	verify[MAX_LEN_VERIFIY];
} DB00050012_T;
BOOL dbCenter_request_read_record(DB00050012_T* request, void* data, uint16* pwLen);
void dbCenter_response_read_record(uint32 dbHandle, uint32 dwCount);

/** @brief 单步读取记录	*/
typedef struct tag_DB00050013
{
	uint32	dbHandle;		/**< 数据库句柄			*/
	uint8	verify[MAX_LEN_VERIFIY];		/**< 附加校验			*/
	uint32	dataLength;		/**< 数据缓冲区长度		*/
	uint16	wMaxRxLen;		//最大接收数据长度
} DB00050013_T;
BOOL dbCenter_request_read_record_step(DB00050013_T* request, void* data,uint16 *pwLen);

/** @brief 结束记录型数据读取	*/
BOOL dbCenter_request_read_record_stop(uint32 dbHandle,uint8 *pbyResult);
void dbCenter_response_read_record_stop(uint8 response);

/** @brief 写记录型数据	*/
typedef struct tag_DB00050015
{
	uint8	logicDevNo;		/**< 逻辑设备号			*/
	uint32	mainID;			/**< 主数据ID			*/
	uint8	subOPT;			/**< 次数据标志			*/
	uint32	subID;			/**< 次数据ID			*/
	uint8	attrFlag;		/**< 属性标识			*/
	uint16	wType;
	uint32	timeBegin;		/**< 采集开始时间		*/
	uint32	timeEnd;		/**< 采集结束时间		*/
	uint32	timeSave;		/**< 采集存储时标		*/
	uint16	infoPoint;		/**< 信息点号			*/
	uint8	verify[MAX_LEN_VERIFIY];	/**< 附加校验			*/
	uint32	dataLength;		/**< 数据长度			*/
	uint8	dataBuf[MAX_LEN_DATABUF];	/**< 数据缓冲			*/
} DB00050015_T;
BOOL dbCenter_request_write_record(DB00050015_T* request);
void dbCenter_response_write_record(uint16 response);

/** @brief 写记录型数据(写多个OAD)	*/
typedef struct tag_DB00050015Ex
{
	uint8	logicDevNo;		/**< 逻辑设备号			*/
	uint32	mainID;			/**< 主数据ID			*/
	uint8	subOPT;			/**< 次数据标志			*/
	uint32	subID[10];		/**< 次数据ID			*/
	uint8	subIDNum;		/**< 次OAD个数			*/
	uint8	attrFlag;		/**< 属性标识			*/
	uint16	wType;
	uint32	timeBegin;		/**< 采集开始时间		*/
	uint32	timeEnd;		/**< 采集结束时间		*/
	uint32	timeSave;		/**< 采集存储时标		*/
	uint16	infoPoint;		/**< 信息点号			*/
	uint8	verify[MAX_LEN_VERIFIY];	/**< 附加校验			*/
	uint32	dataLength;		/**< 数据长度			*/
	uint8	dataBuf[MAX_LEN_DATABUF];	/**< 数据缓冲			*/
} DB00050015Ex_T;
BOOL dbCenter_request_write_recordEx(DB00050015Ex_T *request);

/** @brief 更新记录数据	*/
typedef struct tag_DB00050016
{
	uint8	logicDevNo;		/**< 逻辑设备号			*/
	uint32	mainID;			/**< 主数据ID			*/
	uint32	subID;			/**< 次数据ID			*/
	uint8	attrFlag;		/**< 属性标识			*/
	uint8	choice;			/**< 筛选方式			*/
	uint32	NO_TimeSign;	//序号和时标		 
	uint16	infoPoint;		/**< 信息点号			*/
	uint8	verify[MAX_LEN_VERIFIY];	/**< 附加校验			*/
	uint32	dataLength;		/**< 数据长度			*/
	uint8	dataBuf[MAX_LEN_DATABUF];	/**< 数据缓冲			*/
} DB00050016_T;
BOOL dbCenter_request_update_record(DB00050016_T* request);

/** @brief 获取存储记录条数	*/
typedef struct tag_DB00050020
{
	uint8	logicDevNo;		/**< 逻辑设备号			*/
	uint16	infoPoint;		/**< 信息点号			*/
	uint32	mainID;			/**< 主数据ID			*/
	uint8	subOPT;			/**< 次数据标志			*/
	uint32	subID;			/**< 次数据ID			*/
	uint8	choice;			/**< 筛选方式			*/
	uint32	Begin;			/**< 采集开始时间		*/
	uint32	End;			/**< 采集结束时间		*/
} DB00050020_T;
uint32 dbCenter_request_get_storage_num(DB00050020_T* request);

/** @brief 获取存储记录深度	*/
typedef struct tag_DB00050021
{
	uint32	mainID;			/**< 主数据ID			*/
	uint32	subID;			/**< 次数据ID			*/
} DB00050021_T;
void dbCenter_request_get_storage_deep(DB00050021_T* request);
void dbCenter_response_get_storage_deep(uint32 response);

/** @brief 数据初始化	*/
BOOL dbCenter_request_data_init(uint8 byLogic,uint16 dataType);

/** @brief 指定数据初始化	*/
typedef struct tag_DB00050031
{
	uint8	logicDevNo;		/**< 逻辑设备号			*/
	uint16	infoPoint;		/**< 信息点号			*/
	uint8	choice;
	uint32	mainID;			/**< 主数据ID			*/
	uint32	subID;			/**< 次数据ID			*/
	uint8	dataClass;
} DB00050031_T;
BOOL dbCenter_request_data_init_assign(DB00050031_T* request);

/** @brief 恢复出厂	*/
BOOL dbCenter_request_data_init_default(uint8 logicDevNo);

/** @brief 设置更新通知	*/
#define MAX_NUM_INFOPT		(32)
#define MAX_NUM_DATAID		(32)

typedef struct tag_DB00050040
{
	uint8	logicDevNo;		/**< 逻辑设备号			*/
	uint16	infoPointNum;	/**< 信息点号个数		*/
	uint16	infoPoint[MAX_NUM_INFOPT];	/**< 信息点号			*/
	uint16	dataIDNum;		/**< 数据项标识个数		*/
	uint32	dataID[MAX_NUM_DATAID];		/**< 数据项标识			*/
} DB00050040_T;
BOOL dbCenter_request_set_update_notice(DB00050040_T* request);
void dbCenter_response_set_update_notice(uint8 response);

/** @brief 数据更新通知	*/
typedef struct tag_DB00050041
{
	uint8	logicDevNo;		/**< 逻辑设备号			*/
	uint16	infoPoint;		/**< 信息点号			*/
	uint32	mainID;			/**< 主数据ID			*/
	uint16	subIDNum;		/**< 次数据ID			*/
	uint32	subID[MAX_NUM_SUBID];		/**< 次数据ID			*/
} DB00050041_T;
BOOL dbCenter_request_data_update_notice(DB00050041_T* request);
void dbCenter_response_data_update_notice(uint8 response);

typedef struct _TMsgResult{	
	uint8	byRxValid;
	uint16	wSrcLen;
	uint16	wDesLen;
	uint32	dwLength;
	uint32	dwMsgFlag;
	uint32	dwTag;
	uint8	byData[MAX_LEN_PAYLOAD];
}TMsgResult;
uint32 make_mqtt_msg(uint8 *pRx,uint16 mqttMsgNo,uint8 byPriory,char *szSAppName,char *szDAppName,uint32 msgTag,uint32 *pMsgFlag, void* msgPayload, uint32 msgLength);

/** @brief 读单条记录型数据	*/
typedef struct tag_DB00050017
{
	uint8	logicDevNo;		/**< 逻辑设备号			*/
	uint32	mainID;			/**< 主数据ID			*/
	uint8	subOPT;			/**< 次数据标志			*/
	uint32	subID;			/**< 次数据ID			*/
	uint32	timeBegin;		/**< 采集开始时间		*/
	uint32	timeEnd;		/**< 采集结束时间		*/
	uint32	timeSave;		/**< 采集存储时标		*/
	uint16	infoPoint;		/**< 信息点号			*/
	uint8	verify[MAX_LEN_VERIFIY];	/**< 附加校验			*/
} DB00050017_T;
//BOOL dbCenter_request_read_record_single(DB00050017_T* request, void* data, uint16 *pwLen);



/**
* @brief    订阅主题---无线模块消息接口
*/

#define STRING_LEN(l)			(l)//(l+1)

/** @brief 查询模块信息	*/
typedef struct tag_WL00020010
{
	uint8	logicDevNo;		/**< 插入状态			*/
	char	szFactory[STRING_LEN(4)];	/**< 厂商代号			*/
	char	szModel[STRING_LEN(8)];		/**< 模块型号			*/
	char	szSoftVer[STRING_LEN(4)];	/**< 软件版本号			*/
	char	szSoftDate[STRING_LEN(6)];	/**< 软件发布日期		*/
	char	szHardVer[STRING_LEN(4)];	/**< 硬件版本号			*/
	char	szHardDate[STRING_LEN(6)];	/**< 硬件发布日期		*/
	char	szTypeInfo[STRING_LEN(256)];/**< 模块类型信息		*/
	char	szIMEI[STRING_LEN(33)];		/**< 模块识别码IMEI		*/
} WL00020010_T;
BOOL WIRELESS_read_moduleinfo(uint8 logicDevNo, WL00020010_T* data);

/** @brief 查询模块拨号状态	*/
typedef struct tag_WL00020011
{
	uint8	simStatus;		/**< SIM卡状态			*/
	uint8	dialStatus;		/**< 拨号状态			*/
	uint8	simCCID[33];		/**< SIM卡CCID			*/
	uint8	simIMSI[33];		/**< SIM卡IMSI			*/
	char	szPhone[STRING_LEN(17)];	/**< 手机号			*/
	uint8	signalValue;	/**< 信号强度			*/
	uint8	netOperator;	/**< 运营商			*/
	uint8	netType;		/**< 网络制式			*/
	uint8	szIP[4];		/**< IP地址			*/
	uint8	szMask[4];		/**< 子网掩码			*/
	uint8	szGate[4];		/**< 网关			*/
	uint32	dialNo;			/**< 拨号参数序号			*/
	char	szAPN[STRING_LEN(64)];	/**< 拨号所选APN			*/
	uint8	dialType;		/**< 拨号类型(0-自动切换协议栈,1-内置协议栈2-外置协议栈)			*/
} WL00020011_T;
BOOL WIRELESS_read_dialinfo(uint8 logicDevNo, WL00020011_T* data);

/** @brief 发送短信	*/
typedef struct tag_WL00020012
{
	uint8	logicDevNo;		/**< 设备号			*/
	char	szPhone[STRING_LEN(32)];	/**< 手机号码			*/
	char	szSMS[STRING_LEN(100)];	/**< 短信			*/
} WL00020012_T;
BOOL WIRELESS_send_sms(WL00020012_T* request);

/** @brief 接收短信	*/
typedef struct tag_WL00020013
{
	char	szPhone[STRING_LEN(32)];	/**< 手机号码			*/
	char	szSMS[STRING_LEN(100)];	/**< 短信			*/
} WL00020013_T;

typedef struct _TOadInfo{
	uint8   byLogicNo;
	uint16	devNo;
	uint16	dataType;
	uint32	oad;
}TDBFreshInfo;

typedef struct _TMeterEvtInfo{
	uint8	UpStatus[12];
	uint8	EventIncNum[64];			//事件增加的个数(顺序见主动上报状态字和事件对应表,序号0代表是否需主动上报状态字)
	uint32	EventNum[64];				//事件的个数(顺序见主动上报状态字和事件对应表,序号0代表是否需主动上报状态字)
	uint8	ValidFlag[9];
	uint8	byFramLen;
}TMeterEvtInfo; 

TMeterEvtInfo *pGetEvtInfo(uint16 wMPNo);
int acquire_DBFresh_user(size_t user_critical);
BOOL dbCenter_get_FreshInfo(int usrNo,TDBFreshInfo *pOadInfo);
BOOL dbCenter_getDev_FreshInfo(int usrNo,uint8 byLogicNo,uint16 devNo,TDBFreshInfo *pOadInfo);
void dbCenter_set_RecFreshCtrl(FV_HDD frec);
void dbCenter_setDataTypeSpecial(FD_D func);

BOOL WIRELESS_Trans_AT(uint8 logicDevNo,char *pATCmd,uint8 *pResult,uint16 *pwlen);
int split(char *str, const char *delim, char dst[][40]);
BOOL WIRELESS_read_sms(uint8 logicDevNo, WL00020013_T* data);
BOOL gdw698_write_record_L(uint8 byLogicNo,uint16 wMPNo,uint32 dwBeginTime,uint32 dwSuccessTime, uint32 dwSaveTime,uint32 mainOAD,uint32 subOAD,HPARA hPARA,uint32 dwLen);
BOOL gdw698_write_record(uint16 wMPNo,uint32 dwBeginTime,uint32 dwSuccessTime, uint32 dwSaveTime,uint32 mainOAD,uint32 subOAD,HPARA hPARA,uint32 dwLen);
BOOL gdw698_read_RCSD_record_begin(uint8 byLogicId,uint16 wMPNo,uint16 HOrderMode_LSel, uint32 dwTime,uint32 dwEndTime,CSD *pCsd,HPARA hPARA,uint16 *pwLen);
BOOL gdw698_update_record(uint16 wMPNo,uint32 dwBeginTime,uint32 dwSuccessTime, uint32 dwSaveTime,uint32 mainOAD,uint32 subOAD,HPARA hPARA,uint32 dwLen);
BOOL gdw698_read_record_step(uint32 dbHandle,TSA *pSA,HPARA hPARA,uint16 *pwLen);
BOOL DB_Delete_record(uint16 wMPNo);

BOOL get_record_data(uint8 byLogic,uint8 byType,uint16 wMPNo,TTime *pTime,TTime *pEndTime,uint32 dwOAD,uint8 *pData,uint16 *pwDataLen);
BOOL dbCenter_request_read_record_begin(DB00050012_T* request, void* data, uint16* pwNum,uint8 *pbyResult);
void sys_AddFrzCfgBatch(uint32 oad_index,OOP_FROZENSETS_T *pFrzPara, OOP_FROZENOBJ_T *pFrzcfg);
void sys_AddFrzCfg(uint32 oad_index,OOP_FROZENOBJ_T *pFrzcfg);
void sys_DelFrzCfg(uint32 oad_index,uint32 frzOAD);
void sys_ClrFrzCfg(uint32 oad_index);

void dbCenterInit(char *szName);
void dbCenter_startMsg(uint8 IOP,uint32 dwPara1);
void add_safemode(SECURITYMODE *psafemode);
void del_safemode(OI oii);
BOOL gdw698_read_event_record_begin(uint16 wMPNo,uint8 bySel,uint32 dwBegin,uint32 dwEnd,CSD *pcsd,HPARA hPARA,uint16 *pwLen);
BOOL gdw698_read_event_record_step(uint32 dbHandle,TSA *pSA,HPARA hPARA,uint16 *pwLen);
BOOL gdw698_read_event_record_stop(uint32 dbHandle);
BOOL ReadEventStartTime(uint16 wMPNo,uint32 dwOAD,TTime *pStartTime,TTime *pStopTime,uint8 bySourceNo);
uint16 ReadOADEvent(CSD *pCSD,uint8 *pData,uint16 wMaxBufLen,uint8 *pEvent);
uint16 GetOADEventNum(uint32 oad);
uint16 GetOADEventMax(uint32 oadd);
uint16 ReadEvent(uint32 oadd,TSA *psa,uint32 dwHandle,RSD *rsd,uint8 *prcsd,uint8 *pData,uint16 Max_buf_len,BOOL bHeadAdd);

void GetProDefaultSerCfg(uint8 byDrvNo,ComDCB *pSerCfg);
void MetCfg2SerCfg(TMetCfg_Base *pMetCfg,ComDCB *pSerCfg);
BOOL sys_GetMPCfg(uint16 wMPSeq,TMetCfg_Base *pCfg);
BOOL TSA2MPSeqNo(TSA *sa,uint8 byType,uint16 *pwMPSeqNo);
BOOL DB_Read_Normal(uint16 wMPNo,uint32 dwOAD,HPARA hPARA,uint32 paraSize);
BOOL DB_Write_Normal(uint16 wMPNo,uint32 dwOAD,HPARA hPARA,uint32 dwLen);
BOOL DB_Delete_Normal(uint16 wMPNo,uint32 dwOAD);
BOOL Dbase_WriteNormal(uint8 logicDevNo,uint16 wMPNo,uint32 dwOAD,HPARA hPARA,uint32 dwLen);
BOOL Dbase_ReadNormal(uint8 logicDevNo,uint16 wMPNo,uint32 dwOAD,HPARA hPARA,uint32 paraSize);
BOOL gdw698_delete_class(uint8 byLogicId,uint8 byclass);
uint32 gdw698_get_storage_num(uint32 dwOAD);
BOOL IsRealToFrz(uint8 byTaskType,uint8 byProcolNo);
//698部分功能
TSUp698Para *pGetSUp698Para(void);

typedef enum GDW698Fun_Type{
	Fun_GET_Request=0x5,			//读取请求
	Fun_GET_Rec_Request,
	Fun_SET_Request,				//设置请求
	Fun_ACTION_Request,				//操作请求
}GDW698Fun_Type;

void registerGDW698ExFun(GDW698Fun_Type type,HPARA fun);
uint8 get_frztype_rcsd(uint8 *pRcsd);
BOOL RSDIsInMS(TSA *sa,RSD *rsd);
BOOL gdw698_read_record_stop(uint32 dbHandle);
BOOL gdw698_read_CSD_record_begin(uint8 byLogicId,uint16 wMPNo,uint16 HOrderMode_LSel, uint32 dwTime,uint32 dwEndTime,OOP_PCSD_T *pCsd,HPARA hPARA,uint16 *pwLen);
BOOL get_records_data_CSD(uint8 byType,uint16 wMPNo,uint32 dwBeginTime,uint32 dwEndTime,uint8 *pCsd,uint8 *pData,uint16 *pwDataLen);
OOP_PLAN_NORMAL_T *pGetGenSch(uint8 scheme_no);
BOOL read_sch698_gen(uint8 scheme_no,OOP_PLAN_NORMAL_T  *schinfo);
BOOL add_sch698_gen(OOP_PLAN_NORMAL_T *psch);
TDataCjPara *pGetDataCjPara(void);
uint8 get_scheme_num(uint8 sch_type);
BOOL read_sch698_report(uint8 scheme_no,OOP_PLAN_REPORT_T *schinfo);
BOOL read_sch698_event(uint8 scheme_no,OOP_PLAN_EVENT_T *schinfo);
BOOL read_sch698_trans(uint8 scheme_no,OOP_PLAN_TRANS_T *schinfo);
OOP_PLAN_TRANS_T *_pGetTransSch(uint8 scheme_no);
BOOL get_records_data_RCSD(uint8 byLogicId,uint8 byType,uint16 wMPNo,uint32 dwBeginTime,uint32 dwEndTime,CSD *pCsd,uint8 *pData,uint16 *pwDataLen);
BOOL gdw698_read_record(uint8 byLogicId,uint16 wMPNo, uint32 dwTime,uint32 dwEndTime,uint32 mainOAD,uint32 subOAD,HPARA hPARA,uint16 *pwLen);
BOOL add_sch698_report(OOP_PLAN_REPORT_T *psch);
BOOL del_sch698_report(uint8 scheme_no);
BOOL del_sch698_gen(uint16 scheme_no);
BOOL add_sch698_event(OOP_PLAN_EVENT_T *psch);
BOOL del_sch698_event(uint8 scheme_no);
BOOL set_event_up_status(uint8 sch_no,uint8 status);
BOOL set_event_up_channal(uint8 sch_no,OOP_PLAN_EVENT_CHANNEL_T *pChannel);
BOOL add_sch698_trans(OOP_PLAN_TRANS_T *psch);
#if(VER_2022)
BOOL add_meter_secerit(OOP_PLAN_ENCRYPT_T *schinfo);
#else
BOOL add_meter_secerit(OOP_PLAN_METER_SEC_T *schinfo);
#endif
BOOL del_sch698_trans(uint8 scheme_no,TSA *psa);
BOOL AddrIsInMS(TSA *sa,MSC *ms);
BOOL AddrIsInMSP(TSA *sa,MSP *ms);
//698参数
uint16 GetMeterNumOfMSP(MSP *ms);
uint16 GetAllMeterSum(void);
uint32 GetMetersOfPort(uint32 portOad);
uint32 GetMetersOfPort_Pro(uint32 portOad,uint8 byProNo);
BOOL GetMPAddr(uint16 wMPSeqNo,TSA *sa);
OOP_METER_T *pGetParaMeter(uint16 wMPNo);
BOOL GetMP698Para(uint16 wMPNo,OOP_METER_T *pPara);
BOOL GetMeterCfg(TSA *sa,OOP_METER_T *pPara);
BOOL add_meter_cfg(OOP_METER_T *pCfg);
BOOL del_meter_cfg(uint16 wNo);
BOOL MP_IsValid(uint16 wMPNo);
BOOL Addr_IsValid(OOP_TSA_T *psa);
BOOL GetschInfo(uint8 bytaskType,uint8 byShemeNo,uint8 *psch698);
BOOL IsDayFrzCjSch(OOP_PLAN_NORMAL_T *pPlanCfg,uint32 *pFirstOAD);
uint32 get_datasch_save_time(uint32 startTimesec,OOP_PLAN_NORMAL_T *pSch,uint8 bysch_saveflag);
void schCfgFreshDaemon(TDBFreshInfo *pOadInfo);

uint16 GetJCMPNo(void);
BOOL grp_IsValid(uint8 byGRPNo);
GB698_GRP_CFG * pGetGrpCfg(uint8 byGRPNo);
TSysPara *pGetSysCfgPara(void);
void GetSysCfgTSA(TSA *sa);
BOOL GetMPAddrEx_698(uint16 wMPNo,TSA *sa);
OOP_TGSETS_T *pGetGrpInfo(uint8 byGRPNo);
BOOL mp_GetBaseCfg(uint16 wMPNo,uint32 dwNo,uint32 *pData);
OOP_PULS_PARA *pGetPulsePara(uint8 byPulseNo);
OOP_PULSESETS_T *pGetPulseCfg(uint8 byPulseNo);
void defaultParaFreshDaemon(TDBFreshInfo *pOadInfo,uint8 byCleaned);
//事件管理
int acquire_Event_user(uint32 user_critical);
int release_Event_user(int user_no);
BOOL OI_EventNo(uint16 *OI,uint8 *pbyNo,TRANS_DIR td);
BOOL alm_IsEn(uint32 dwOAD);
BOOL alm_freshEn(uint32 dwOAD,uint8 byFlag);
uint16 GetEventNum(int userNo);
void IncEventPtr(int userNo);

BOOL ReadNewEvent(int userNo,uint8 byReqType,uint8 *pData,uint16 *pwdata_len,uint32 *mainoad);
uint16 ReadMeterEvent(uint32 oadd,uint16 wMPNo,RSD *rsd,uint8 *prcsd,uint8 *pData,uint16 Max_buf_len,BOOL bHeadAdd);
//任务管理
void taskCfgFreshDaemon(TDBFreshInfo *pOadInfo);
BOOL sys_set_task_cfg(uint8 byTaskID,OOP_TASK_T *ptkcfg);
void sys_del_task_cfg(uint8 byTaskID);
void set_task_status(uint8 byTaskID,uint8 task_status);
OOP_TASK_T *pGet698NoTaskCfg(uint8 byTaskID);
uint16 get_taskcfg_num(uint8 byMask);
void UpTaskStartDaemon(uint32 dwCheckTime);

BOOL oadIsInTransSch(uint16 wNo,uint32 oad);
OOP_ROAD_T* get_event_sch_No_ROAD(uint8 bySchNo,uint16 wNo);
BOOL oadIsInEventSch(uint16 wNo,uint32 oad);
OOP_PLAN_REPORT_T *pGetReportSch(uint8 scheme_no);
uint16  GetPeriodTMCjPointNum(uint32 dwTaskExeInterval,uint32 wCjInterval);

int32 acquire_TransData_user(uint32 user_critical);
TDataSPCjPara *pGetDataSPCjPara(void);
void freshRatePrice(OOP_RATETARIFF_T *pPara);
BOOL IsYCOad(uint32 dwOAD);
BOOL oadReadSeparate(uint32 dwOAD,uint32 *pBuf,uint8 *pFlag,uint8 *pOldFlag,BOOL bFirst);
BOOL IsZeroCurrent(uint32 dwOAD,uint32 *pBuf,uint8 *pFlag,uint8 *pOldFlag,BOOL bFirst);
TRatePrice *pGetRatePrice(void);
typedef enum{	
    MODE_NONE = 0,			/* 未知 */
    MODE_CURV_BLOCK,		/* 1-负荷记录块 */    
	MODE_CURV,				/* 2-负荷曲线 */
    MODE_REAL				/* 3-实时数据 */
}ModCurv_645;
ModCurv_645 GetMeter_645CurvCjMode(uint16 wMPNo);//获得645表曲线采集模式
void SetMeter_645CurvCjMode(uint16 wMPNo,ModCurv_645 curvMod);//设置645表曲线采集模式
uint8 Meter_GetNoAckCount(uint16 wMPNo);			//获得电表无应答计数
void Meter_AddNoAckCount(uint16 wMPNo);				//增加电表无应答计数	
void Meter_ClearNoAckCount(uint16 wMPNo);
BOOL StartRecRead_OAD(uint32 dwOAD,uint32 *pdwNum,uint32 *pdwHandle);
BOOL RecRead_OAD(uint32 dwHandle,uint32 dwOAD,uint8 *pData,uint16 *pwLen);
void EndRecRead_OAD(uint32 dwHandle);
void saSwitch(TSA *psa1,TSA *psa2,BOOL bIn);
void dbCenter_set_voltFreshCtrl(FV_WH ffff);
#ifdef __cplusplus
     }
#endif

#endif
