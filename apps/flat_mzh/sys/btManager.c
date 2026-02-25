///////////////////////////////////////////////////////////////
//	文 件 名 :btManager.c
//	文件功能 :蓝牙代理监控
//	作    者 : 王本伟
//	创建时间 : 2021年12月23日
//	项目名称 ：Apps
//	操作系统 :
//	备    注 :
//	历史记录： :
///////////////////////////////////////////////////////////////
#include <stdio.h>
#include "__def.h"
#include "usrtime.h"
#include "usrfunc.h"
#include "usrdos.h"
#include "usros.h"
#include "gy.h"
#include "userdb.h"
#include "usrmqtt.h"
#include "Flat_MZH.h"
#include "gdw698base.h"

void btMsg_CallBack(char *topic, void *payload, uint32 payloadlen);
//static void _add_ReportData(uint32 dwMsgFlag, uint32 dwTag, uint8* pData, uint32 dwLen);
//static HPARA _PV_btManager_pub = NULL;
//static TMsgResult *btMsg_Rx = NULL;

typedef struct _TBlueTMQ{
	uint8	blueAddr[8];
	uint8	MasterBtFlag;
	uint32	bluePortNo;
}TBlueTMQ;
typedef struct _TBlueTMQCtrl{
	TBlueTMQ	btList[8];
	char szBtUserApp[100];
	uint16 wMsgNo;
}TBlueTMQCtrl;
//数据上报控制
#define MAX_REPORTMQDATA_NUM		32
typedef struct _TReportMQDataCtrl{
	TSerialReportData	Data[MAX_REPORTMQDATA_NUM];
	uint8 r_pos[MAX_SERIAL_NUM];
	uint8 w_pos;
}TReportMQDataCtrl;

#if 0
static TReportMQDataCtrl *gpRepMQDataCtrl = NULL;
static TBlueTMQCtrl     *gTBuleTCtl = NULL;

static void _notice_ChangerData(uint32 dwMsgFlag, uint32 dwTag, uint8* pData, uint32 dwLen)
{

}


static void _add_ReportData(uint32 dwMsgFlag, uint32 dwTag, uint8* pData, uint32 dwLen)
{

}

static void _RxbtManagerMsg(uint32 dwMsgFlag, uint32 dwTag, uint8* pData, uint32 dwLen)
{

}

void btMsg_CallBack(char *topic, void *payload, uint32 payloadlen)
{//蓝牙代理回调

}

BOOL req_btManager(uint32 dwMsgID,uint8 *reqData,uint16 wDataLen,uint32 dwMaxDelay,uint8 *pReponseData,uint16 *pwLen)
{
BOOL bRc=FALSE;

	return bRc;
}

#endif

///////////////////////////////////////////////////////////////
//	函 数 名 : bt_ManagerInit
//	函数功能 : 蓝牙代理管理
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2021年6月23日
//	返 回 值 : char *szApp,--当前APP名
//	参数说明 : uint8 byMode--模式1-主模式(数据的定阅和cjMTaskManager.c),0--从模式
///////////////////////////////////////////////////////////////
void bt_ManagerInit(char *szAppName,uint8 byMode)
{

}

BOOL bt_getInfo(uint16 wPortNo,TSerialReportData *pData)
{
	return FALSE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : bt_QueryPara
//	函数功能 : 读取蓝牙配置参数
//	处理过程 :
//	备    注 :
//	作    者 : 吴阳
//	时    间 : 2022年9月13日
//	返 回 值 : int
//	参数说明 : OOP_BLUETOOTHINFO_T *pInfo,
//				OOP_BTWORKPARAM_T *pPara
///////////////////////////////////////////////////////////////
int bt_QueryPara(OOP_BLUETOOTHINFO_T *pInfo,OOP_BTWORKPARAM_T *pPara)
{
	return -1;
}

BOOL bt_getModuleInfo(OOP_BTMODULEINFO *pInfo)
{
	return FALSE;
}

//蓝牙参数配置
BOOL bt_WorkParaSet(OOP_BLUETOOTHINFO_T *pInfo,OOP_BTWORKPARAM_T *pBlueToothPara)
{
	return TRUE;
}
//byMode 0主动 1从动
BOOL bt_setSlaveMode(uint8 byMode,OOP_BLUETOOTHMOD_T *pBlueToothMod)
{
    return TRUE;
}

BOOL bt_QueryLinkInfo(OOP_BTCONNECTINFO_T *pLinkList)
{
	return FALSE;
}

BOOL bt_CheckMeter(OOPM_BLUETOOTHERRCHK_T *pCheck)
{
	return FALSE;
}

BOOL blue_TxData(uint16 wPortNo,uint8 *pBuf,int32 dataLen)
{
	return TRUE;
}

BOOL btMQTTReset(uint16 wPortNo,uint8 byPortType_Mode,uint32 dwBaud, uint8 byCharSize,uint32 dwFlags)
{
	return TRUE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : btMQTTClose
//	函数功能 : 关闭指定的端口
//	处理过程 :
//	备    注 :
//	作    者 : 王本伟
//	时    间 : 2021年12月24日
//	返 回 值 : void
//	参数说明 : uint16 wPortNo
///////////////////////////////////////////////////////////////
void btMQTTClose(uint16 wPortNo)
{
	Trace("bt close !!!");
}

int btMQTTWrite(uint16 wPortNo,uint8 *pBuf,int32 dataLen)
{
	return 0;
}

int btMQTTRead(uint16 wPortNo,uint8 *pBuf,int32 reqReadLen)
{
	return 0;
}

