///////////////////////////////////////////////////////////////
//	文件功能 :南网规约常用函数声明
///////////////////////////////////////////////////////////////
#ifndef _CSG2019Func_H
#define _CSG2019Func_H

FRAME_RESULT SmockRead(TCSG_FULL_FRAME_AFN_BASE *pAfnBase, uint8 *pBuf );
///////////////////////////////////////////////////////////////
//	函 数 名 : _SmockWrite
//	函数功能 : 为了结构化写入,套上报文数组，(未知长度)
//	处理过程 : 
//	备    注 : 
//	作    者 : 
//	时    间 : 2007年11月22日
//	返 回 值 : 
//	参数说明 :	pAfnBase - 帧指针，不可为空, 其中 pTxCtrl为报文缓冲区控制类指针，必须先赋值，不可为空
//				pShBaseUp - 上行帧壳指针，不可为空
//				fo - 帧次序, FO_FIR:首帧，FO_MID:中间帧
///////////////////////////////////////////////////////////////
typedef enum FM_ORDER{ FO_FIR, FO_MID } FM_ORDER; //帧次序
BOOL _SmockWrite( TCSG_FULL_FRAME_AFN_BASE *pAfnBase, TCSG_DATA_SHELL_BASE *pShBaseUp, FM_ORDER fo );

typedef enum WRITE_UP_RESULT{ WR_ERR, WR_OK, WR_NOT_NEED_ANSWER } WRITE_UP_RESULT;
WRITE_UP_RESULT SmockWriteAFNup( TCSGTxCtrl *pTxCtrl, TCSG_FULL_FRAME_AFN_BASE *pAfnBaseUp, TCSG_DATA_SHELL_BASE *pShBaseUp, 
					 AFN_TYPE at, TCSG_FULL_FRAME_AFN_BASE *pAfnBaseDwn );

BOOL SmockReadAFNdwn( TCSG_FULL_FRAME_AFN_BASE *pAfnBase, TCSG_DATA_SHELL_BASE *pShBase, AFN_TYPE at );
uint32 GetFrameLength( TCSG_FULL_FRAME_AFN_BASE *pAfnBase );
uint32 GetFrameSize( TCSG_FULL_FRAME_AFN_BASE *pAfnBase );
void* Data( TCSG_DATA_SHELL_BASE *pShBase );
BOOL CSGBufIsEnough( TCSG_DATA_SHELL_BASE *pShBaseUp, uint32 dwFnSize );
uint32 useSize(TCSG_DATA_SHELL_BASE *pShBaseUp);
///////////////////////////////////////////////////////////////
//	函 数 名 : GetAFNType
//	函数功能 : 获取AFN类型
//	处理过程 : 
//	备    注 : 
//	作    者 : 王福广
//	时    间 : 2007年11月22日
//	返 回 值 : AFN类型
//	参数说明 :	pAfnBase - 帧指针，不可为空
///////////////////////////////////////////////////////////////
AFN_TYPE GetAFNType( TCSG_FULL_FRAME_AFN_BASE *pAfnBase );
void ModifyAFN(TCSG_DATA_SHELL_BASE *pShBase,AFN_TYPE at);
void SetDataUnitID(  TCSG_DATA_UNIT_ID *pDUI, uint32 dwDI, uint16 pn );
BOOL GetTpValid( TCSG_FULL_FRAME_AFN_BASE *pAfnBase );
TCSG_DATA_PW* PW( TCSG_FULL_FRAME_AFN_BASE *pAfnBase );
TCSG_DATA_Tp* Tp( TCSG_FULL_FRAME_AFN_BASE *pAfnBase );
TCSG_DATA_UNIT_ID GetDataUnitID( uint32 dwDI, uint16 pn );
uint32 GetCurpns( TCSG_DATA_SHELL_BASE *pShBase, uint16 *pnArray/*uint16 pnArray[1024]*/ );//MAX_MP_NUM

void Add( TCSG_DATA_SHELL_BASE *pShBase, AFN_TYPE at);
void StartNewFrame(TCSG_FULL_FRAME_AFN_BASE *pAfnBaseDwn, TCSG_DATA_SHELL_BASE *pShBaseUp);
void BufFullProc( TCSG_FULL_FRAME_AFN_BASE *pAfnBaseDwn, TCSG_DATA_SHELL_BASE *pShBaseUp, uint32 dwDISize);
void AddUnitID( TCSG_FULL_FRAME_AFN_BASE *pAfnBaseDwn, TCSG_DATA_SHELL_BASE *pShBaseUp, uint32 dwDI, uint16 pn, uint32 dwFnSize );
void MoveFirst( TCSG_DATA_SHELL_BASE *pShBase );
void MovePrev( TCSG_DATA_SHELL_BASE *pShBase, AFN_TYPE at, uint32 dwDI );
BOOL MoveNext( TCSG_DATA_SHELL_BASE *pShBase,  AFN_TYPE at, uint32 dwDI  );
void AddTail( TCSG_FULL_FRAME_AFN_BASE *pAfnBaseDwn, TCSG_DATA_SHELL_BASE *pShBaseUp,BOOL bFin);
void AddTp( TCSG_FULL_FRAME_AFN_BASE *pAfnBaseDwn, TCSG_DATA_SHELL_BASE *pShBaseUp );
BOOL HaveData( TCSG_DATA_SHELL_BASE *pShBase );
BOOL NoData( TCSG_DATA_SHELL_BASE *pShBase);
BOOL CSGCheckPassWord(TCSG_FULL_FRAME_AFN_BASE *pAfnBaseDwn, uint8 *szPwd, uint8 *rErrType, uint8 *rErrData );
void CSGWriteCtrlEvent(uint8 byCtrlType,uint16 wMPNo);
BOOL DataReverse(uint8 * pSrcData,uint32 dwSize);
uint16 DA2Pn(uint8 byDa1,uint8 byDa2);
uint16 Pn2DA(uint16 pn);
BOOL HaveRate(uint32 dwDI);
BOOL GetMPandDI(TCSG_DATA_SHELL_BASE *pShBase,uint16 pnArray[1024]);//MAX_MP_NUM
BOOL IsHavePW(uint8 afn, uint16 usrsize, BOOL bTpV);

BOOL CSG_Check_BCD(uint8 *pBuf,uint32 len);
BOOL CSG_DTToTimeYYMDHm(  TCSG_DateTimeYYMDHM *pType, TTime *pTm, TRANS_DIR td );
BOOL CSG_DTToTimeYDMHm( TCSG_DateTimeYMDHm *pType, TTime *pTm, TRANS_DIR td );
BOOL CSG_DTToTimeSmHDMY( TCSG_DateTimeSmHDMY *pType, TTime *pTm, TRANS_DIR td );
BOOL CSG_DTToTimeYMDHmS( TCSG_DateTimeYMDHmS *pType, TTime *pTm, TRANS_DIR td );
BOOL CSG_DTToTimeYMWDHmS( TCSG_DateTimeYMDWHMS *pType, TTime *pTm, TRANS_DIR td );
BOOL CSG_DTToTimeYDMW( TCSG_DateTimeYMDW *pType, TTime *pTm, TRANS_DIR td );
BOOL CSG_DTToTimeMDHm( TCSG_DateTimeMDHm *pType, TTime *pTm, TRANS_DIR td );
BOOL CSG_DTToTimeHmS( TCSG_CurTimeHmS *pType, TTime *pTm, TRANS_DIR td );
BOOL CSG_DTToTimeYMDHM_Positive( TCSG_DateTimeYMDHM_Positive *pType, TTime *pTm, TRANS_DIR td );
BOOL CSG_DTToTimeYMDHMSMs( TCSG_DateTimeYMDHMSMs *pType, TTime *pTm, TRANS_DIR td );
void CSG_DDESwitch(uint8 * Density,uint8 *pPeriod,uint8 *byUnit,uint8 byRatio,TRANS_DIR td);
void IncTime(TTime *pTime,TCSG_DTField *pDTFiled,uint8 byClass);
uint32 CalcTTimesRetMins(TCSG_DTField *pDTFiled, FUNC_TYPE fType);
uint32 GetDISize(const TDI2Size DISizeArray[],uint32 dwDI);
uint32 SearchDI(const TDI2Size DISizeArray[],uint32 dwDI);
void SetAttachSize(uint32 dwSize);
uint32 GetAttachSize(void);
BOOL EventAlmErrProc(TCSG_DATA_SHELL_BASE*pShBaseUp, TCSG_DATA_SHELL_BASE*pShBaseDwn,uint8 * pCalDCnt,uint8 * pErrCnt);
BOOL doSomeRelayStuff(TCSG_E3020001dwn *pDwn,
					  TCSG_DATA_SHELL_BASE *pShBase);

BOOL LoopGetDataByTime(TCSG_FULL_FRAME_AFN_BASE	*pAfnBaseDwn,
					   TCSG_DATA_SHELL_BASE *pShBaseUp,
					   TCSG_LoopInfo *pLoopInfo);

void DealTaskData(TCSG_DATA_SHELL_BASE *pShBaseUp,TCSG_FULL_FRAME_AFN_BASE *pAfnBaseDwn,TCSG_DATA_UNIT_ID DataUnit,TTime *pTime,TTime *pETime);
BOOL GetTaskData(uint16 wPn,uint32 dwDI,TTime *pTime,TCSG_DATA_SHELL_BASE *pShBaseUp);
BOOL GetTaskReportData(uint16 wTaskNo,uint16 wPn,uint32 dwDI,TTime *pTime,TCSG_DATA_SHELL_BASE *pShBaseUp);
void mpReadAreaResult(uint32 dwDI,uint8 byFrameNo,TCSG_DATA_SHELL_BASE *pShBaseUp);
T3Bytes Dword2T3Byte(uint32 dwSrc);
void DataofDB2CSGBCD(uint8 byType, void * pOut,const void * pIn);
uint32 Long2CSGSignBcd(long nData,uint8 bySize,uint8 byUnit,BOOL bCheck);
//CSG2019TaskFunc.c
BOOL TaskInfoGet(uint32 dwDI,void* pPara ,TASK_PARA_TYPE tpType,uint32 size);
BOOL GetTaskDIPNByTaskID(uint32 dwTaskId,uint32 DIArray[],uint16 diMax,uint8 *pDICnt,uint16 pnArray[],uint16 pnMax,uint8 *pPnCnt);
BOOL CurTaskIsUpTime(TCSG2019 *p,uint8 *CurTaskId,TASK_PARA_TYPE tpType);
BOOL GetRelayMessage(uint32 dwDI,void * message);
void SetTaskInfo(uint32 dwDI,void *para);
void CaliTimeByPara(uint32 *pLastSendT,uint8 byUpUnit,uint8 byPeriod);
BOOL AlignTimeByDDE(TTime * pTime,uint32 dwStartMins,uint32 dwEndMins,uint8 byDDE,AFN_TYPE at);
void AddMeterCtrlTask(uint16 wMPNo,BOOL bTaskValid);
//CSG2019Event.c
void csgWriteEvent(uint16 wMPNo,TCsgEvent *pEvent);
void csgWriteEvent_Update(uint16 wMPNo,TCsgEvent *pEvent);
uint32 csgGetEventNum(uint16 wType,TTime *pSTime,TTime *pETime);
#if(TRUE)
uint16 csgReadEvent(uint16 wMPNo,uint32 dwDI,TTime *pSTime,TTime *pETime,uint8 *pBuf,uint16 wMaxLen,uint8 *next);
#else
BOOL csgReadEvent(uint16 wMPNo,uint16 wType,TTime *pTime,uint32 dwNo,TCsgEvent *pEvent);
#endif
BOOL Event2Buf(TCsgEvent *pEvent,uint8 *pBuf);
//返回序号个数及存储的数组
//返回值代表是否有事件
BOOL csgGetEventNo(/*uint16 wMPNo,*/uint16 wType,uint32 * pNoBuf,uint8 *pbyCount);
//根据序号取事件
//void csgGetEventByNo(uint32 dwNo,TCsgEvent *pEvent);
//CSG2019Alm.c
void csgWriteAlm(uint16 wMPNo,TCsgAlm *pAlm);
uint32 csgGetAlmNum(uint16 wType,TTime *pSTime,TTime *pETime);
uint16 csgReadAlm(uint16 wMPNo,uint32 dwDI,TTime *pSTime,TTime *pETime,uint8 byOrder,uint8 *pBuf,uint16 wMaxLen,uint8 *next);
//BOOL csgReadAlm(uint16 wMPNo,uint16 wType,TTime *pTime,uint32 dwNo,TCsgAlm *pAlm);
BOOL csgReadUpAlm(uint16 wMPNo,uint16 wType,TCsgAlm *pAlm);
BOOL Alm2Buf(TCsgAlm *pAlm,uint8 *pBuf);
void AlmUpComplete(void);
BOOL AlmNeedsUp(void);
void AlmACDSet(uint8 byNeedAcd);
uint8 AlmACDGet(void);
//CSG2019jl.c
void csgJLW_M2S(uint8 *pBuf,uint32 dwLen);
void JLSDevUpDaemon(void);
BOOL CSGJL_IsEnSlaveUp(void);
void CSGJL_SetSlaveUpStatus(BOOL bYes);
void CSGJL_SetMStep(uint8 status);
uint8 CSGJL_GetMStep(void);
uint8 CSGJL_GetTxNext(void);
void CSGJL_SetMTxNext(uint8 status);
BOOL CSGJL_CanSDisTxNext(void);
void CSGJL_ModifySDisTxNext(BOOL bYes);
void CSGJL_IncReqNo(void);
uint8 CSGJL_CurrentReqNo(void);
void CSGJL_SetCurCodeAddr(uint32 dwCode,uint32 dwAddr);
uint16 Period2Mins(uint8 unit,uint16 nvalue);
uint32 get_revdata_check(uint8 framing);
uint32 RemainDatalen(TCSG_DATA_SHELL_BASE *pShBase);
uint16 GetMeterNumOfTASK(uint16 wDA,uint16 *wArry);
uint16 GetMeterNumOfTask_ByType(uint16 wDA,uint16 *wArry);
uint32 GetEventSize(TCsgEvent *pEvent);
uint32 GetAlmSize(TCsgAlm *pAlm);

typedef struct _TCSGUpTimeCalc {
	uint32 dwUpBaseMin;      /* 上报基准（分） */
	uint32 dwSampleBaseMin;  /* 采集基准（分），多点窗口终点 */
	uint32 dwUpIntervalMin;  /* 上报周期（分），月任务保留原值 */
	uint32 dwCjIntervalMin;  /* 采集周期（分） */
	uint8  byUpUnit;         /* 0分 1时 2日 3月 */
	uint8  byCjUnit;         /* 0分 1时 2日 3月 */
	uint8  bySampleRatio;    /* 抽取倍率，0按1处理 */
}TCSGUpTimeCalc;

uint32 csgPeriodToMinutes(uint8 unit,uint16 period);
uint32 csgTimeAlignDown(uint32 dwTimeMin,uint32 dwBaseMin,uint32 dwIntervalMin);
BOOL   csgUpTimeReportWindow(uint32 dwReportMin,const TCSGUpTimeCalc *pCalc,uint32 *pStart,uint32 *pEnd);

BOOL csgtask_get_info(TASK_PARA_TYPE tpType,uint8 byTaskNo,uint8* pPara,uint32 size);
uint8 csgtask_getType(uint32 dataId);
void InitTaskParas(BOOL bClear);

BOOL GetReUpData(TCSG_DATA_SHELL_BASE *pShBaseUp,uint16 wMPNo,uint32 dwDI,uint32 dwTime);

#ifdef FUNC_VPP
uint16 GetVppNumOfTASK(uint8 taskId,uint16 wDA,uint16 *wArry);
#endif

#endif
