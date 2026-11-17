#ifndef _SYSPARA_H_
#define	_SYSPARA_H_

enum CSGPARAMRES{//
	CSG_PARAM_FAIL=0,	//失败
	CSG_PARAM_SUCCESS,	//正确
	CSG_PARAM_DBC,		//数据中心不存在
	CSG_PARAM_ONLYW,	//只写
};

/**************************************************************
 *	函 数 名 : sys_IPPortWrite
 *	函数功能 : 主站IP地址和端口写
**************************************************************/

BOOL sys_IPPortRead(uint16 wFlag,uint32 *pPara);
BOOL syschk_IPPortRepeat(uint16 mNo,uint32 dwDI, uint8 *pData);
BOOL syschk_MeterRepeat(uint16 mNo,uint32 dwDI, uint8 *pData);
BOOL syschk_AllEvent(uint16 mNo,uint32 dwDI,uint8 *pData);
BOOL sys_APNParaRead(uint16 wFlag,char *pPara);
BOOL sys_SysParaRead(uint16 wFlag,uint32 *pPara);
BOOL sys_SysParaReadEx(uint32 wFlag,uint32 *pPara);
BOOL sys_AnalogAdd(uint8 byAnalogNo,uint8 byYCType,uint16 wMPNo);
BOOL sys_AnalogCfgRead(uint8 byAnalogNo,uint16 *pwMPNo,uint8 *pbyYCType);

uint8 sys_GetValidCfgChannel(uint8 *pOutFlag);
uint8 sys_GetValidTaskNum(uint8 task_type,uint8 *pOutFlag);

BOOL sys_tickTime(uint8 *valid);
BOOL sys_HeartTickRead(uint8 *pHeart);
BOOL sys_TerminalAddrRead(uint32 *pCity,uint32 *pAddr);
BOOL sys_TerminalAddrReadEx(uint8 *pAddr,uint8 bReverse);

BOOL sys_downCommTime(uint32 *delay);

void sys_SetAnalogNum(uint8 byMaxNum);
uint8 sys_GetAnalogNum(void);
uint32 sys_GetAnalogValid(void);
BOOL sys_PulsAdd(uint8 byPulsNo,uint8 byDDType,uint16 wConst,uint16 wMPNo);
BOOL sys_PulsCfgRead(uint8 byPulsNo,uint16 *pwMPNo,uint8 *pbyDDType,uint16 *pwConst);
void sys_SetPulseNum(uint8 byMaxNum);
uint8 sys_GetPulseNum(void);
uint32 sys_GetPulseValid(void);
BOOL sys_CfgDwnPort(uint8 byPortNo,uint8 byPortContrl,uint32 dwPortRate,uint8 byFunc);
uint8 sys_Yk2LC(uint8 byYKNo);
uint8 sys_LC2Yk(uint8 bySWNo);
BOOL sys_PKTmParaRead(uint8 byNo,TPkTM *pPkTM);
BOOL sys_CSGPKTmParaRead(uint8 byNo,uint8 byPKTMNo,uint8 *pBuf);
//南网专用参数
BOOL sys_CSGGetAlmMask(uint16 wFlag,uint8 *pMask,uint32 size);
BOOL sys_CSGGetAccount(uint16 wFlag,uint16 *pAuto);

void sys_CSGSetCalcNum(uint8 byMaxNum);
uint8 sys_CSGGetCalcNum(void);
uint32 sys_CSGGetCalValid(void);
void sys_CSGSetDiffNum(uint8 byMaxNum);
uint8 sys_CSGGetDiffNum(void);
uint32 sys_CSGGetDiffValid(void);
void sys_CSGSetDiffValid(uint32 dwFlag);

BOOL sys_CSGJLCfgRead(uint32 dwFlag,uint32 *pPara);
void sys_CSGGetVer(uint16 *pVer);
BOOL sys_CSGCfgSysPara(uint32 dwFlag,uint32 *pdwPara);
BOOL ParaMode_APQ_Def(void);
BOOL sys_CSGGetSysAlmPara(uint8 id,uint8 *pBuf,uint32 size);
BOOL CSGAlmIsCheck(uint8 byAlmNo);
BOOL CSGEventIsRec(uint8 byAlmNo);
BOOL CSGAlmIsUp(uint8 byAlmNo);
uint16 sys_CSGGetYXType(void);
void sys_CSGWriteYX(uint32 valid,uint32 status);;
BOOL sys_CSGCfgYK(uint8 byYKNo,uint8 byType);
BOOL sys_CSGFKParaWrite(uint8 byNo,uint32 dwVal);
BOOL sys_CSGFKParaRead(uint8 byNo,uint32 *pdwVal);
BOOL sys_CSGCfgGrp(uint8 byNo,uint8 *pBuf);
BOOL sys_CSGGetGrpCfg(uint8 byNo,uint8 *pBuf);
BOOL sys_CSGEKTmParaWrite(uint8 byNo,uint8 *pBuf);
BOOL sys_CSGEKTmParaRead(uint8 byNo,uint8 *pBuf);
BOOL sys_CSGFRParaWrite(uint8 *pBuf);
BOOL sys_CSGFRParaRead(uint8 *pBuf);
BOOL sys_CSGJSCfgWrite(uint16 wMPNo,uint16 wRelTime);
BOOL sys_ExactJSCfgWrite(uint16 wMPNo,uint32 dwTime);
BOOL sys_CSGJSCfgRead(uint16 *pPara);
BOOL sys_ExactJSCfgRead(uint16 *wMPNo,uint32 *dwTime);
BOOL sys_CSGFuncCtrlWrite(uint8 byNo,uint8 *pPara);
BOOL sys_CSGFuncCtrlRead(uint8 byNo,uint8 *pPara);
BOOL sys_CSGAssetCtrlWrite(uint8 *pPara);
BOOL sys_CSGAssetCtrlRead(uint8 *pPara);
BOOL sys_CSGSearchMetWrite(uint8 *pPara);
BOOL sys_CSGSearchMetRead(uint8 *pPara);
BOOL sys_CSGCTParaWrite(uint16 wFlag,uint32 *pPara);
BOOL sys_CSGCTParaRead(uint16 wFlag,uint32 *pPara);
BOOL sys_CommDelayPara_Write(uint32 dwDelaySec);
BOOL sys_CommDelayPara_Read(uint32 *dwDelaySec);
/**************************************************************
 *	函 数 名 : sys_VIPUsr
 *	函数功能 : 重点用户
**************************************************************/
BOOL sys_VIPUsrWrite( uint8 byFlag, uint16 *pPara );
BOOL sys_VIPUsrRead(uint16 *pPara);

/**************************************************************
 *	函 数 名 : sys_DifCfgWrite
 *	函数功能 : 写差动配置
**************************************************************/

/**************************************************************
 *	函 数 名 : sys_EKTmParaWrite
 *	函数功能 : 电控时段写
**************************************************************/

/**************************************************************
 *	函 数 名 : sys_AnalogWrite
 *	函数功能 : 写直流模拟量参数
**************************************************************/
BOOL sys_AnalogWrite(uint8 byAnalogNo,uint16 wFlag,uint32 *pPara);
BOOL sys_AnalogRead(uint8 byAnalogNo,uint16 wFlag,uint32 *pPara);
/**************************************************************
 *	函 数 名 : sys_HarmonyMaxWrite
 *	函数功能 : 谐波含有率上限
**************************************************************/
BOOL sys_HarmonyMaxWrite(uint32 dwFlag,uint32 *pPara);
BOOL sys_HarmonyMaxRead(uint32 dwFlag,uint32 *pPara);
BOOL sys_HarmonyMaxWriteEx(uint32 dwFlag,uint32 *pPara);
BOOL sys_HarmonyMaxReadEx(uint32 dwFlag,uint32 *pPara);

BOOL sys_AlmCfgWrite(uint32 dwFlag,uint16 *pPara);
BOOL sys_AlmCfgRead(uint32 dwFlag,uint16 *pPara);
/**************************************************************
 *	函 数 名 : sys_COMUserPswdWrite
 *	函数功能 : 通信参数用户名\用户密码设置
**************************************************************/
BOOL sys_COMUserPswdWrite(uint8 byFlag,char *pPara);
BOOL sys_COMUserPswdRead(uint8 byFlag,char *pPara);

BOOL sys_StatusIsOn(uint32 dwNo);
void sys_SetStatus(uint32 dwNo,uint32 dwArg0);
void sys_ClrStatus(uint32 dwNo,uint8 byFlag);

void chinaInfoWrite(uint8 byType,uint8 byBNo,char *pszInfo, uint8 byLen );
uint8 chinaInfoRead(uint8 byOffset,uint32 *pdwTime,uint8 *pbyType, uint8 *bRead, uint8 *pbyBNo,char *pszInfo);
BOOL sys_SetYK(uint8 bySwNo);
BOOL sys_ClrYK(uint8 bySwNo);

uint8 sys_CSGxxParaRead(uint16 mNo,uint32 dataid,uint8 *pData,uint32 size);
uint8 sys_CSGxxParaWrite(uint16 mNo,uint32 dataid,uint8 *pData,uint32 wMaxLen);

BOOL sys_CSGGetThreshold(CSG_THRESHOLD_T *pTh);
BOOL sys_CSGGetEnergyQualityPara(uint16 wNo,uint16 *pMask);
BOOL sys_CSGGetEnergyQualityPara2(uint16 wNo,uint16 *pMask);
BOOL sys_CSGGetSearchPara(uint8 *pOnOff,uint8 *pDay,uint8 *pHour,uint8 *pMin,uint8 *pDuration);
BOOL sys_CSGGetIdaPara(uint8 *pOnOff,uint8 *pDay,uint8 *pHour,uint8 *pMin,uint8 *pDuration);
BOOL sys_CSGGetPhasePara(uint8 *pOnOff,uint8 *pDay,uint8 *pHour,uint8 *pMin,uint8 *pDuration);
BOOL sys_CSGGetAssetPara(uint8 *pOnOff,uint8 *pDay,uint8 *pHour,uint8 *pMin);
BOOL sys_GetPortCJCfg(uint8 pno,uint8 *pUnit,uint8 *pPeriod);
uint32 sys_CSGGetMonFlow(void);
BOOL sys_IsMeterPwrRptEnable(void);
BOOL sys_IsPortEsamEnable(uint8 ptno);
BOOL sys_IsPrecisetimeEnable(void);
BOOL sys_IsBcEnable(void);
BOOL sys_IsMinuteDataEnable(void);
//
void cache_add_dataid(uint8 paratype,uint16 mpno,uint32 dataid);
void cache_remove_dataid(uint8 paratype,uint16 mpno,uint32 dataid);

TCsgCfg *pGetCsgCfg(void);
TOTPCfg *pGetOTPCfg(void);
BOOL csg_mp_IsPublic(uint16 mpno);
BOOL csg_mp_IsValid(uint16 mpno);
BOOL csg_mp_IsValid_Ex(uint16 mpno);
#ifdef FUNC_LVTS
BOOL csg_mp_NeedTaskReport(uint16 mpno);
#endif
BOOL csg_mp_IsZBPort(uint16 mpno);
BOOL csg_mp_IsGy97(uint16 mpno);
BOOL csg_mp_IsGy07(uint16 mpno);
BOOL csg_mp_IsVIP(uint16 mpno);
CSG_METER_T *pGetMeter(uint16 mNo);
uint32 csg_mp_GetRatedCurrent(uint16 mpno);
uint16 csg_mp_GetRatedVol(uint16 mpno);
BOOL csg_mp_IsJCValid(void);
BOOL csg_mp_IsPulse(uint16 mpno);
BOOL csg_MPAddr2No(uint8 *pAddr,uint16 *pwNo);
BOOL csg_mp_IsAddrValid(uint8 *pAddr);
BOOL csg_mp_IsMulti(uint16 mpno);
BOOL csg_GetMPAddr(uint16 mpno,TSA *saa);
uint16 csg_GetMPBaud(uint16 mpno);
char csg_GetMPParity(uint16 mpno);
uint16 GetMPNum(uint8 byType,uint8 *pOutFlag);
void csg_mp_GetVipList(uint16 *plist, uint16 wMaxNum);
void csg_mp_GetMD5(uint16 mpno,uint8 *pHash, uint8 len);
uint16 csg_mp_GetJCNo(void);
BOOL csg_DelMP(uint16 mpno,BOOL bWritedb);
BOOL csg_mp_CSGGetCtrlPara(uint16 wMPNo,uint32 *pdwCtrlPass,uint32 *pdwOpCode,uint8 *pbyValidMin);
uint16 csg_mp_GetNumInPort(uint8 portno,uint8 *poutflag);
uint32 csg_mp_getPortFlag(uint16 mpno);
uint8 csg_mp_getPort(uint16 mpno);

#ifdef FUNC_DATASHARE
BOOL csg_mp_GetGuid(uint16 mpno,char *addr,char *guid);
BOOL csg_mp_SetGuid(uint8 *addr,char *guid,uint8 len,BOOL isJC);
BOOL csg_mp_GetStaGuid(uint16 mpno,char *addr,char *guid);
BOOL csg_mp_SetStaGuid(uint8 *addr,char *guid,uint8 len,BOOL iscco);
BOOL csg_mp_ClearPdFlag(uint16 mpno);
uint8 csg_mp_GetDevSta(uint16 mpno);
BOOL csg_mp_SetDevSta(uint16 mpno,uint8 online);
uint32 csg_mp_GetPdDevOnline(HPARA hDev);
#endif

uint16 csg_mp_getDiffNcategory(uint16 start,uint8 ncategory);
uint16 csg_mp_getDiffmp(uint16 start);
BOOL csg_mp_ctpt(uint16 mpno,uint16 *ct,uint16 *pt);

BOOL csg_mp_isHave(uint8 ncategory,uint8 ntype,uint8 istotal,uint8 flag);
BOOL csg_mp_Cmp(uint16 mpno,uint8 ncategory,uint8 ntype,uint8 istotal,uint8 flag);

BOOL csg_mp_fzAddr(uint16 wmpNo,uint8 *addr);

BOOL csg_mp_info(uint16 mpno,uint8 *addr,uint8 *protocol,uint8 *port);
BOOL csg_mp_checkAttr(uint16 mpno,uint8 attr);
BOOL csg_mp_checkCategory(uint16 mpno,uint8 ncategory);
BOOL sys_broadcastSub(TBTSubsec *p);

void csg_mp_clearAll(void);
void task_clear_all(void);
void task_check_clear_startup(void);
void clear_taskcfg_factory(void);

void set_mp_safemode(uint16 wMPSeqNo,BOOL bUse);
void set_mp_safemode(uint16 wMPSeqNo,BOOL bUse);
BOOL SafeModeIsInit(uint16 wMPSeqNo);
void write_mp_meterno(WORD wMPSeqNo,BYTE *meterno);
BOOL TSA2MPSeqNo(TSA *sa,uint8 byType,uint16 *pwMPSeqNo);

BOOL sys_GetDxjcCfg(uint8 *valid,uint16 *hhmm,uint8 *inter);
BOOL sys_GetDxjcTime(uint16 *value);
BOOL sys_GetDxJcWith(uint16 *with);
BOOL sys_GetYkTime(uint16 *value);

BOOL sys_GetCtrlWith(uint8 *model,uint16 *with);
BOOL sys_getOccurTime(uint8 *mins);
BOOL sys_getRecoverTime(uint8 *mins);
//端口授权监控参数
BOOL sys_GetPortMonitor(uint8 *rs485,uint8 *bt,uint8 *ssh);
BOOL sys_dataShare(void);
#ifdef FUNC_CURDROP
BOOL sys_curDrop(uint8 *thresHold,uint8 *time,uint32 *lastRange);
#endif
#ifdef PEE_DEEP_APP
BOOL sys_getPlugPlay(uint8 *value);
#endif
#endif
