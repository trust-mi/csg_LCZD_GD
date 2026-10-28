#ifndef S_DATA_CENTER_H
#define S_DATA_CENTER_H

#include "__def.h"
#include "userdb.h"

/* 数据中心FID接口功能码定义 */
enum DBC_FID {
	DBC_FID_ONLINE=1, DBC_FID_GET_VER, DBC_FID_SET_SUB, DBC_FID_NOTIFY_UPD, DBC_FID_NOTIFY_INIT,
		DBC_FID_RD_DATA, DBC_FID_WR_DATA, DBC_FID_DEL_NORMAL_DATA, DBC_FID_RD_REC_BEGIN, DBC_FID_RD_REC_STEP,
		DBC_FID_RD_REC_END, DBC_FID_INS_REC, DBC_FID_UPD_REC, DBC_FID_GET_SAVECOUNT, DBC_FID_GET_SUPPORTNUM,
		DBC_FID_SET_SUPPORTNUM, DBC_FID_FORMAT, DBC_FID_DEL_DATA, DBC_FID_RST_FACTORY,
		DBC_FID_ADD_USERDIC, DBC_FID_DEL_USERDIC,
		DBC_FID_DATACENTER,//------------双业务分界线
		DBC_FID_GET_MODELSCH,DBC_FID_SET_MODEL,DBC_FID_DEL_MODEL,DBC_FID_GET_MODEL,DBC_FID_GET_GUID,
		DBC_FID_SET_REGISTER,DBC_FID_GET_REGISTER,DBC_FID_DEL_REGISTER,DBC_FID_SET_REAL,DBC_FID_SET_FROZEN,
		DBC_FID_GET_REAL,DBC_FID_GET_FROZEN,DBC_FID_SET_SOE,DBC_FID_GET_SOE,DBC_FID_SET_SUBEVT,DBC_FID_SET_SOESTA,
		DBC_FID_GET_SOESTA,	DBC_FID_SET_PARAM,DBC_FID_GET_PARAM,DBC_FID_DEL_PARAM,DBC_FID_SET_CHILDMODEL,DBC_FID_DEL_CHILDMODEL,
		DBC_FID_GET_APPDEV,
		DBC_FID_REP_UPREGISTER,DBC_FID_REP_DELREGISTER,DBC_FID_REP_UPEVTRPT,DBC_FID_REP_UPPARAM,DBC_FID_REP_DELPARAM,
		DBC_FID_BRD,//---------------通知接口
		DBC_FID_BRD_SOE,DBC_FID_BRD_DEVSTATUS,DBC_FID_BRD_REALDATA,DBC_FID_BRD_FROZEN,
		DBC_FID_GET,//---------------获取接口
		DBC_FID_GET_DEVSTATUS,
};

enum _dbc_err
{
	DBC_ERR_NULL,
	DBC_ERR_SUCCESS,
	DBC_ERR_FAIL,
	DBC_ERR_BREAK,
};

enum _dbc_reg{
	DBC_REG_DEVSTATUS,		//设备状态查询
	DBC_REG_MAX
};

/** @brief 订阅设置	*/
#define MAX_SUBSCRIBE_NUM (16)
typedef struct tag_DBC_SUBPARAM
{
	uint16   metid;
	uint8    classnum;
	uint8    idclass[16];
}DBC_SUBPARAM_T;

typedef struct tag_DBC_SETSUBSCRIBE
{
	uint8   num;
    DBC_SUBPARAM_T params[MAX_SUBSCRIBE_NUM];
}DBC_SETSUBSCRIBE_T;

/** @brief 数据更新	*/
#define MAX_NOTIFYUPD_NUM (16)
typedef struct tag_DBC_UPDATEINF
{
	uint16   metid;
	uint8    afn;
	uint8    idclass;
	uint32   dataid;
}DBC_UPDATEINF_T;

/** @brief 读普通数据	*/
typedef struct tag_DBC_READDATA
{
	uint16   metid;
	uint8    afn;
	uint32   dataid;
}DBC_READDATA_T;

#define SET_DBC_ReadData_T(_p,_metid,_afn,_dataid) do { \
    (_p)->metid = _metid; \
	(_p)->afn = _afn; \
	(_p)->dataid = _dataid; \
} while(0)

#define  DBC_MAX_READ_NUM   (16)
#define  DBC_MAX_WRITE_NNUM (16)

#pragma pack(1)
typedef struct tag_DBC_NORMDATA_RESP
{
	uint16   metid;
	uint8    afn;
	uint32   dataid;
	uint32   createdtime;
	uint8    source[16];
	uint16   datalen;
	uint8    databuf[1];
}DBC_NORMDATA_RESP_T;

typedef struct tag_DBC_READDATA_RESP
{
    uint16   arrynum;
    DBC_NORMDATA_RESP_T dataitem;
	
}DBC_READDATA_RESP_T;
#pragma pack()

/** @brief 写普通数据	*/
typedef struct tag_DBC_WRITEDATA
{
	uint16   metid;
	uint8    afn;
	uint32   dataid;
	uint16   datalen;
	uint8    *pdatabuff;
}DBC_WRITEDATA_T;

#define SET_DBC_WriteData_T(_p,_metid,_afn,_dataid,_datalen,_pdatabuf) do { \
    (_p)->metid = _metid; \
	(_p)->afn = _afn; \
	(_p)->dataid = _dataid; \
	(_p)->datalen = _datalen; \
	(_p)->pdatabuff = _pdatabuf; \
} while(0)

typedef struct tag_DBC_WRITEDATA_ARRY
{
	uint16   arrynum;
	DBC_WRITEDATA_T wrItems[DBC_MAX_WRITE_NNUM];
}DBC_WRITEDATA_ARRY_T;

typedef struct tag_DBC_RTNMSG_RESP
{
	uint16   metid;
	uint8    afn;
	uint8    errmsg;
	uint32   dataid;
}DBC_RTNMSG_RESP_T;

typedef struct tag_DBC_WRITEDATA_RESP
{
	uint16   arrynum;
	DBC_RTNMSG_RESP_T  retmsg[DBC_MAX_READ_NUM];
}DBC_WRITEDATA_RESP_T;

/** @brief 开始读记录型数据	*/

#define DBC_MAX_RECORD_ID_NUM   (16)

typedef struct tag_DBC_READRECORDBEGIN
{
	uint16   metid;
	uint8    afn;
	uint8    choice;
	uint32   tm_from;
	uint32   tm_to;
	uint8    order;
	uint8    idnum;
	uint32   dataids[DBC_MAX_RECORD_ID_NUM];
}DBC_READRECORDBEGIN_T;

#define SET_DBC_ReadRecord_T(_p,_metid,_afn,_choice,_from,_to,_order,_dataid) do { \
    (_p)->metid = _metid; \
	(_p)->afn = _afn; \
	(_p)->choice = _choice; \
	(_p)->tm_from = _from; \
	(_p)->tm_to = _to; \
	(_p)->order = _order; \
	(_p)->idnum = 1; \
	(_p)->dataids[0] = _dataid; \
} while(0)

#define SET_DBC_ReadRecord_ID_T(_p,_dataid) do { \
	(_p)->dataids[ (_p)->idnum ] = _dataid; \
	(_p)->idnum += 1; \
} while(0)

#pragma pack(1)
typedef struct tag_DBC_RECORD_RESP
{
	uint16   metid;
	uint32   dataid;
//	uint32   createdtime;
	uint32   frozentime;
//	uint8    source[16];
	uint8    crcaux[6];
	uint16   datalen;
	uint8    databuf[1];
}DBC_RECORD_RESP_T;

typedef struct 
{
    uint16   arrynum;
    DBC_RECORD_RESP_T dataitem;
}DBC_READRECORDSTEP_T;

typedef struct tag_DBC_READRECORDBEGIN_RESP
{
	char    dbhandle[20];
	uint16   recordcount;
	uint16   currentnum;
    uint16   arrynum;
    DBC_RECORD_RESP_T dataitem;
}DBC_READRECORDBEGIN_RESP_T;
#pragma pack()

/** @brief 写记录型数据	*/
typedef struct tag_DBC_INSERTRECORD
{
	uint16   metid;
	uint8    afn;
	uint32   dataid;
	uint32   frozentime;
	uint8    crcaux[6];
	uint16   datalen;
	uint8    *pdatabuff;
}DBC_INSERTRECORD_T;

#define SET_DBC_InsertRecord_T(_p,_metid,_afn,_dataid,_frztime,_crcaux,_datalen,_pdatabuff) do { \
    (_p)->metid = _metid; \
	(_p)->afn = _afn; \
	(_p)->dataid = _dataid; \
	(_p)->frozentime = _frztime; \
	memcpy((_p)->crcaux,_crcaux,6); \
	(_p)->datalen = _datalen; \
	(_p)->pdatabuff = _pdatabuff; \
} while(0)

/** @brief 更新记录型数据	*/
typedef struct tag_DBC_UPDATERECORD
{
	uint16   metid;
	uint8    afn;
	uint32   dataid;
	uint8    updatetype;
	uint32   updatefilter;
	uint8    crcaux[6];
	uint16   datalen;
	uint8    *pdatabuff;
}DBC_UPDATERECORD_T;

#define SET_DBC_UpdateRecord_T(_p,_metid,_afn,_dataid,_updatetype,_updatefilter,_crcaux,_datalen,_pdatabuff) do { \
    (_p)->metid = _metid; \
	(_p)->afn = _afn; \
	(_p)->dataid = _dataid; \
	(_p)->updatetype = _updatetype; \
	(_p)->updatefilter = _updatefilter; \
	memcpy((_p)->crcaux,_crcaux,6); \
	(_p)->datalen = _datalen; \
	(_p)->pdatabuff = _pdatabuff; \
} while(0)

/** @brief 获取存储记录条数	*/
typedef struct tag_DBC_GETSAVECOUNT
{
	uint16   metid;
	uint8    afn;
	uint32   dataid;
	uint8    choice;
	uint32   tm_from;
	uint32   tm_to;
}DBC_GETSAVECOUNT_T;

#define SET_DBC_GetSaveCount_T(_p,_metid,_afn,_dataid,_choice,_from,_to) do { \
    (_p)->metid = _metid; \
	(_p)->afn = _afn; \
	(_p)->dataid = _dataid; \
	(_p)->choice = _choice; \
	(_p)->tm_from = _from; \
	(_p)->tm_to = _to; \
} while(0)

/** @brief 获取存储记录最大深度	*/
typedef struct tag_DBC_GETSUPPORTNUM
{
	uint16   metid;
	uint8    afn;
	uint32   dataid;
}DBC_GETSUPPORTNUM_T;

#define SET_DBC_GetSupportNum_T(_p,_metid,_afn,_dataid) do { \
    (_p)->metid = _metid; \
	(_p)->afn = _afn; \
	(_p)->dataid = _dataid; \
} while(0)

/** @brief 设置存储记录最大深度	*/
typedef struct tag_DBC_SETSUPPORTNUM
{
	uint8    idclass;
	uint16   timeofend;
}DBC_SETSUPPORTNUM_T;

/** @brief 添加/修改扩展自定义字典信息	*/
typedef struct tag_DBC_ADDUSERDIC
{
	uint8    afn;
	uint32   dataid;
	uint32   maxmetidnum;
	uint32   maxsavenum;
	uint8    idclass;
	uint32   exattr;
}DBC_ADDUSERDIC_T;

#define SET_DBC_AddUserDic_T(_p,_afn,_dataid,_maxmetidnum,_maxsavenum,_idclass,_exattr) do { \
	(_p)->afn = _afn; \
	(_p)->dataid = _dataid; \
	(_p)->maxmetidnum = _maxmetidnum; \
	(_p)->maxsavenum = _maxsavenum; \
	(_p)->idclass = _idclass; \
	(_p)->exattr = _exattr; \
} while(0)

/** @brief 删除扩展自定义字典信息	*/
typedef struct tag_DBC_DELUSERDIC
{
	uint8    delall;
	uint8    afn;
	uint32   dataid;
}DBC_DELUSERDIC_T;

#define SET_DBC_DelUserDic_T(_p,_all,_afn,_dataid) do { \
	(_p)->delall = _all; \
	(_p)->afn = _afn; \
	(_p)->dataid = _dataid; \
} while(0)

typedef struct tag_DBC_MODELSCH
{
	uint32 num;
	char model[32][16];//先暂定32个吧
}DBC_MODELSC;


enum MODEL_TYPE{
	MODEL_TYPE_STRING,
	MODEL_TYPE_FLOAT,
	MODEL_TYPE_INT,
	MODEL_TYPE_BOOL
};

//模型注册
typedef struct {
	char	name[32];	//模型名称
	uint8	type;		//数据类型
	char	unit[8];	//单位
	double	deadzone;	//属性值死区
	double	ratio;		//系数
	uint8	isReport;	//是否主动上报物联管理平台，0（不主动上报），1（主动上报）
}DBC_Model;

typedef struct {
	char	name[32];	//模型名称
}DBC_DelModel;
//设备注册
typedef  struct {
	char name[32];		//模型名称
	char port[32];			//端口
	char addr[32];			//地址
	char desc[64];			//描述
	char manuID[32];		//厂商ID
	char manuName[32];		//厂商名称
	char ProType[32];		//协议类型
	char deviceType[32];	//设备型号
	uint8	isReport;		//是否主动上报物联管理平台，0（不主动上报），1（主动上报）
	char nodeID[32];		//节点ID
	char productID[32];		//产品ID
}DBC_Register;

typedef struct{
	char addr[13];
	char guid[64];
}TGuid;

typedef struct{
	uint32 Count;        //数量
	TGuid *item;
}DBC_Rxguid;

typedef struct{
	char name[32];		    //模型名称
	char port[32];			//端口
	char addr[13];		    //地址
	char desc[64];			//描述
}DBC_Guid;

typedef struct{
	char name[32];		    //模型名称
	char port[32];			//端口
	char addr[13];		    //地址
	char desc[64];			//描述
}DBC_Delreg;

//实时数据
typedef struct {
	char	model[32];		//模型名称
	char	guid[64];		//设备标识
	char    datatype;       //0num 1string
	uint32	dataCount;		//数据数量
	char**	dataName;		//数据名称
	char**  datastring;		//数据值
	double*	dataValue;		//数据值
	uint8	quality;		//消息质量
	char	timestamp[32];		//数据时标
}DBC_Real;

//冻结数据
typedef struct {
	char	model[32];		//模型名称
	char	guid[64];		//设备标识
	char    type[16];		//冻结类型
	char	timestamp[32];	//数据时标
	char    check[13];		//附加校验
	uint32	dataCount;		//数据数量
	char**	dataName;		//数据名称
	double*	dataValue;		//数据值
}DBC_Frozen;

//设备状态
typedef struct {
	char	model[32];		//模型名称
	char	guid[64];		//设备标识
	uint8	dataValue;		//数据值
	char	timestamp[32];	//数据时标
}DBC_Devstatus;

typedef struct{
	char	model[32];		//模型名称
	char	dev[128];		//设备标识
	uint8   namenum;		//状态个数
	char	name[5][10];	//状态名称
	uint8   data[5];        //数值
}DBC_RxDevStatus;

//SOE
typedef struct {
	char	model[32];		//模型名称
	char	guid[64];		//设备标识
	char    eventname[32];  //事件名称
	char	timestamp[32];	//数据时标
	uint8   ishappen;       //是否发生
}DBC_Soe;
/*********************************************************************
* 对外接口函数定义
*********************************************************************/
// 查询版本信息
BOOL dataCenter_GetVersion(uint8 *pOutData,uint16 wMaxLen);

// 订阅设置
BOOL dataCenter_SetSubscribe(DBC_SETSUBSCRIBE_T *pSubscribe,uint8 *pOutData,uint16 wMaxLen);

// 读普通数据
BOOL dataCenter_ReadNormalData(DBC_READDATA_T *pNormal,uint8 *pOutData,uint16 wMaxLen);

// 读多个普通数据
BOOL dataCenter_mult_ReadNormalData(DBC_READDATA_T *pNormal,uint8 num,uint8 *pOutData,uint16 wMaxLen);

// 写普通数据
BOOL dataCenter_WriteNormalData(DBC_WRITEDATA_T *pNormal,uint8 *pOutData,uint16 wMaxLen);

// 写多个普通数据
BOOL dataCenter_mult_WriteNormalData(DBC_WRITEDATA_T *pNormal,uint8 num,uint8 *pOutData,uint16 wMaxLen);

// 删除普通数据
BOOL dataCenter_DeleteNormalData(DBC_READDATA_T *pNormal,uint8 *pOutData,uint16 wMaxLen);

// 开始读记录型数据
uint8 dataCenter_ReadRecordBegin(DBC_READRECORDBEGIN_T *pRecord,uint8 *pOutData,uint16 *len);

// 单步读取记录数据
uint8 dataCenter_ReadRecordStep(char *pHandle,uint8 *pOutData,uint16 *wMaxLen);

// 结束记录型数据读取
BOOL dataCenter_ReadRecordEnd(char *pHandle,uint8 *pOutData,uint16 wMaxLen);

// 写记录型数据
BOOL dataCenter_InsertRecord(DBC_INSERTRECORD_T *pRecord,uint8 *pOutData,uint16 wMaxLen);

// 写多个记录型数据
BOOL dataCenter_mult_InsertRecord(DBC_INSERTRECORD_T *pRecord,uint8 num,uint8 *pOutData,uint16 wMaxLen);

// 更新记录数据
BOOL dataCenter_UpdateRecord(DBC_UPDATERECORD_T *pRecord,uint8 *pOutData,uint16 wMaxLen);

// 获取存储记录条数
BOOL dataCenter_GetSaveCount(DBC_GETSAVECOUNT_T *pPara,uint8 *pOutData,uint16 wMaxLen);

// 获取存储记录最大深度
BOOL dataCenter_GetSupportNum(DBC_GETSUPPORTNUM_T *pPara,uint8 *pOutData,uint16 wMaxLen);

// 设置存储记录最大深度
BOOL dataCenter_SetSupportNum(uint8 idClass,uint16 timeofend,uint8 *pOutData,uint16 wMaxLen);

// 数据初始化
BOOL dataCenter_FormatData(uint8 *pOutData,uint16 wMaxLen);

// 清除指定存储类型数据
BOOL dataCenter_DeleteData(uint8 idclass,uint8 *pOutData,uint16 wMaxLen);

// 恢复出厂参数
BOOL dataCenter_FactoryReset(uint8 *pOutData,uint16 wMaxLen);

// 添加/修改扩展自定义字典信息
BOOL dataCenter_AddUserDic(const DBC_ADDUSERDIC_T *pPara,uint8 num,uint8 *pOutData,uint16 wMaxLen);

// 删除扩展自定义字典信息
BOOL dataCenter_DeleteUserDic(DBC_DELUSERDIC_T *pPara,uint8 *pOutData,uint16 wMaxLen);

// 向通知记录表申请App编号
uint8 acquire_DBC_user(uint32 nUserNo);

// 更新通知记录表
void upDateNotifyInfo(DBC_UPDATEINF_T *pUpDateInfo);

// 获取通知信息
BOOL userGetNotifyInfo(uint8 byAppNo,DBC_UPDATEINF_T *pUpDateInfo);

// 从通知记录表中删除App编号
BOOL delete_DBC_user(uint32 dwUser);

//模型设置
BOOL dataCenter_setModel(HPARA hModel,HPARA hHody,uint32 num);

//模型删除
BOOL dataCenter_delModel(HPARA hHody,uint32 num);

//设备/app注册
BOOL dataCenter_setRegister(HPARA hIn,uint32 num);

//获取GUID
BOOL dataCenter_getGuid(HPARA hIn,uint32 num,HPARA hOut,uint16 *len);

//数据更新
BOOL dataCenter_setReal(HPARA hIn);
BOOL dataCenter_setRealEx(HPARA hModel,HPARA hGuid,FV_H fMake);

//取消注册
BOOL dataCenter_repDelRegister(HPARA hIn,uint32 num);

//广播设备状态
BOOL dataCenter_brdDevstatus(HPARA hIn,uint32 num);

//冻结数据
BOOL dataCenter_setFrozen(HPARA hIn);
BOOL dataCenter_setFrozenEx(HPARA hModel,HPARA hGuid,HPARA hFrozen,FV_H fMake);

//广播冻结数据
BOOL dataCenter_brdUpdateFrozen(HPARA hIn);
BOOL dataCenter_brdUpdateFrozenEx(HPARA hModel,HPARA hGuid,HPARA hFrozen,FV_H fMake);

//回调注册
void dataCenter_register(uint8 type,HPARA func);

BOOL dataCenter_setSoe(HPARA hIn);
BOOL dataCenter_brdUpdatesoe(HPARA hIn);
BOOL dataCenter_brdRealdata(HPARA hIn);
#endif