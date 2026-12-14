///////////////////////////////////////////////////////////////
//	文 件 名 : CSG2019.c
//	文件功能 : 南网规约
//	作    者 : WANG.KC && YBJ
//	创建时间 : 2024.8.12
//	项目名称 : Apps
//	操作系统 : Linux
//	备    注 :
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "CSG2019.h"
#include <math.h>
#include "gy.h"
#include <stddef.h>
#include "module.h"
#include "Sdistributor.h"
#include "sysPara.h"

static void MakeZDSBFM(AFN_TYPE at, uint32 dwDI);
static uint32 dwAlmDI = 0;
extern BOOL bLocalWriteEnable;
uint32 g_dwLastOnLineTime,g_dwLastOffLineTime;	//最后一次在线,离线时间
extern void RunLedSet(uint8 flag);
extern uint32 channel2SysPortID(char* pChannel);
extern uint8 GetGlobalPortIndex(uint32 dwPortID);
extern uint32 GetMonCycle(TTime *pTime);
extern void SystemReset(char *Msg);
extern void TimeInOrder(TTask_Para *pTaskPara,uint8 byTaskNo,uint8 byTaskType,TTime *pSTime,TTime *pETime,TTime *pUpTime);
#ifdef FUNC_VPP
extern BOOL check_taskHaveVpp(uint16 taskNo);
#endif
///////////////////////////////////////////////////////////////
//	函 数 名 : IsUpComm
//	函数功能 : 是否为上行帧
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 : 2015年7月07日
//	返 回 值 : BOOL
//	参数说明 : (TCSG_FULL_FRAME_AFN_BASE *pAfnBase
///////////////////////////////////////////////////////////////
BOOL IsUpComm(TCSG_FULL_FRAME_AFN_BASE *pAfnBase)
{
	CHECKPTR(pAfnBase,FALSE);

	if (pAfnBase->pFrame->Ctrl.byCtrl & CTRL_DIR)
	{
		return TRUE;
	}
	return FALSE;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : IsUpComm
//	函数功能 : 是否为下行帧
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 : 2015年7月07日
//	返 回 值 : BOOL
//	参数说明 : TPort *pPort
///////////////////////////////////////////////////////////////
BOOL IsDwnComm(TCSG_FULL_FRAME_AFN_BASE *pAfnBase)
{
	CHECKPTR(pAfnBase,FALSE);

	if (pAfnBase->pFrame->Ctrl.byCtrl & CTRL_DIR)
	{
		return FALSE;
	}
	return TRUE;
}

uint8 GetLinkState(TPort *pPort)
{
TSlavePara *pPara=(TSlavePara *)pPort->hPara;

    CHECKPTR(pPara,0);
	return ((TSlavePara*)pPort->hPara)->byLinkState;
}

void SetLinkState(uint32 dwPortId,/*uint8 byMode,*/uint8 byStatus)
{
	uint8 idx = GetGlobalPortIndex(dwPortId);
	uint8 pid = LLBYTE(dwPortId);
	if(idx != 0xFF)
	{
		TPort *pPort = pGetPort(idx);
		TSlavePara *pPara = (TSlavePara *)pPort->hPara;
		if(pPara)
		{
//			if(byMode == e_dist_mode_client)
			{
				if(byStatus == S_LINK)
				{
					if(pid == 11)
						gVars.byMLinkStatus |= BIT0;
					else
						gVars.bySLinkStatus |= BIT0;
				}
				else if(byStatus == S_LOG)
				{
					if(pid == 11)
						gVars.byMLinkStatus |= BIT2;
					else
						gVars.bySLinkStatus |= BIT2;
				}
				if((gVars.byMLinkStatus & BIT2) || (gVars.bySLinkStatus & BIT2))
				{
					RunLedSet(1);
				}

                pPara->byLinkState |= byStatus;

				if(pPara->byLinkState & S_LOG)
				{
					if(!(pPara->byLinkState & S_REGIST_OK))
					{
						if(	distrib_AskSetState(dwPortId,e_dist_link_registsuccess,NULL,0) )
						{
							pPara->byLinkState |= S_REGIST_OK;
						}
					}
				}
			}
		}
	}
}

void ClrLinkState(uint32 dwPortId,uint8 byStatus)
{
	uint8 idx = GetGlobalPortIndex(dwPortId);
	uint8 pid = LLBYTE(dwPortId);
	if(idx != 0xFF)
	{
		TPort *pPort = pGetPort(idx);
		TSlavePara *pPara = (TSlavePara *)pPort->hPara;
		if(pPara)
		{
//			if(byMode == e_dist_mode_client)
			{
				if(byStatus == S_LINK)
				{
					if(pid == 11)
						gVars.byMLinkStatus = 0;
					else
						gVars.bySLinkStatus = 0;
				}
				else if((byStatus == S_LOG)||(byStatus == S_REGIST_OK))
				{
					if(pid == 11)
						gVars.byMLinkStatus &= ~BIT2;
					else
						gVars.bySLinkStatus &= ~BIT2;
				}
				if(!(gVars.byMLinkStatus&BIT2) && !(gVars.byMLinkStatus&BIT2))
				{
					RunLedSet(0);
				}
				if(pPara->byLinkState)
				{
					if(byStatus == S_LINK)
						distrib_AskSetState(dwPortId,e_dist_link_registfail,NULL,0);
					else if(byStatus == S_LOG)
						distrib_AskSetState(dwPortId,e_dist_link_heartbeatfail,NULL,0);
				}
			}
			if(byStatus == S_LINK)	//连接失效，登陆自然失效
			{
				byStatus	|= S_LOG;
				byStatus	|= S_REGIST_OK;
			}
			else if(byStatus == S_REGIST_OK)
				byStatus	|= S_LOG;
			pPara->byLinkState	&= ~byStatus;
		}
	}
}

static void _check_channel_link(TPort *pPort)
{
	TCSG2019 *p=(TCSG2019*)GethGy();
	uint8 linkSta;
	uint8 flag=0;

	if(pPort->wPortNo == PORT_RS3_NO)
		return;
	if(!link_getData(MDW2(pPort->wPortType,pPort->wPortNo),0,(HPARA)&linkSta,1))
		return;
//	if(p->channelSta != linkSta)
	{
		flag = GetLinkState(pPort);
		if((flag&S_LINK))//主站已连接
		{
			if((p->channelSta == e_dist_chl_online)&&(linkSta == e_dist_chl_ready))//重新登陆
			{
				if((flag&S_LOG))
				{
					ClrLinkState(MDW2(pPort->wPortType,pPort->wPortNo),S_REGIST_OK);
					p->byLinkStep = 0;
				}
			}
			else if(linkSta == e_dist_chl_offline)
			{
				ClrLinkState(MDW2(pPort->wPortType,pPort->wPortNo),S_LINK);
			}
			p->channelSta = linkSta;
		}
		else
		{
			if((linkSta == e_dist_chl_ready)||(linkSta == e_dist_chl_online))
			{
				SetLinkState(MDW2(pPort->wPortType,pPort->wPortNo),S_LINK);
			}
		}
	}
}

static uint32 _add_data_head(char *szfun,uint8 *pIn,uint32 len,uint8 framing,uint32 data_crc,uint8 encrypt,uint8 *pout)
{
	uint8 headLen = distrib_makeHeadMsg(pout,szfun,data_crc,framing,encrypt);

	memcpy((pout+headLen),pIn,len);
	return (uint32)(len+headLen);
}

static void set_revdata_check(uint32 chk)
{
	TCSG2019 *p=(TCSG2019*)GethGy();

	p->rev_data_check = chk;
	return ;
}

uint32  get_revdata_check(uint8 framing)
{
TCSG2019 *p=(TCSG2019*)GethGy();
uint32 chk = p->rev_data_check;

	if(framing == 0)
		p->rev_data_check = 0;
	return chk;
}

static uint32 _calcTxWaitTime(uint16 ptno,uint16 txlen)
{//计算端口下次发送等待时间
	uint16 delaytime = 0;
	if(ptno == PORT_RS3_NO)
	{
		if(txlen < 200)
			delaytime = 0;
		else
			delaytime = (txlen/100)*100+100;
	}
	else// if(ptno == PORT_N01_NO)
	{
		if(txlen < 500)
			delaytime = 100;
		else if(txlen < 1000)
			delaytime = 500;
		else 
			delaytime = 1000;//qingyuanWKC800		
	}
/*	else
	{
		if(txlen < 500)
			delaytime = 100;
		else if(txlen < 1000)
			delaytime = 200;
		else 
			delaytime = 500;
	}*/
	return delaytime;
}

TX_RESULT csgCheckTxAckFM(void)
{
TCSG2019 *p=(TCSG2019*)GethGy();
TProtocol *pProtocol=(TProtocol *)GethProtocol();
TPort *pPort = pGetPort((uint8)pProtocol->dwPortID);
TAckFMInfo	*pAckInfo;
TCSGTxCtrl	*pTxCtrl;
TCommIO *pTx=GetTx();
uint32 dwCurTime;
int nTime;
uint32 dwAckDelay=20;

	pAckInfo	= &p->AckInfo;
	pTxCtrl		= pAckInfo->pTxCtrl;
	dwCurTime	= GetSec();
	if ( pTx->ReadPtr < pTx->WritePtr )
	{//底层没有发送完
		p->dwLastAckTime = dwCurTime;
		return TR_SENDING;
	}
	if ( pTxCtrl->byRIndex == pTxCtrl->byWIndex )
	{//无发送报文
		return TR_CAN_SEND;
	}
	//需要延时等待发送完成（mqtt层面发送已完成，实际端口未完成） 
	if(p->FmWaitMs)
	{
		if((uint32)(GetMSecs() - p->FmTxTimeMs) < p->FmWaitMs)
			return TR_SENDING;
		p->FmWaitMs = 0;
	}
	//判断连续上报
	if (p->byNeedFmDelay && p->byJLSDisTxNext)
	{
		nTime = dwCurTime - p->dwLastUpTime; //与最后上传的时间差
		if ( ((uint32)nTime<dwAckDelay) && (nTime>=0) )
		{//时间间隔太小
			return TR_SENDING;
		}
	}
	p->byNeedFmDelay	= 0;
	if((uint8)(pTxCtrl->byWIndex - pTxCtrl->byRIndex) >= CSG_BUF_NUM )
	{
		pTxCtrl->byRIndex = pTxCtrl->byWIndex - CSG_BUF_NUM;
	}
	if (p->byRxAddrType & BIT0)
	{//广播地址
		p->byRxAddrType	= 0;
		if (pTxCtrl->byRIndex != pTxCtrl->byWIndex)
		{
			pTxCtrl->byRIndex = pTxCtrl->byWIndex;
		}
		return TR_CAN_SEND;
	}
	if(pTxCtrl->GBTx[pTxCtrl->byRIndex%CSG_BUF_NUM].wLen < MAX_TXDFM_SIZE)
	{
		pTx->ReadPtr	= 0;
        pTx->WritePtr	= _add_data_head("F-CallData",pTxCtrl->GBTx[pTxCtrl->byRIndex%CSG_BUF_NUM].Buf, \
			pTxCtrl->GBTx[pTxCtrl->byRIndex%CSG_BUF_NUM].wLen,pTxCtrl->GBTx[pTxCtrl->byRIndex%CSG_BUF_NUM].framing,\
			pTxCtrl->GBTx[pTxCtrl->byRIndex%CSG_BUF_NUM].CRC,pTxCtrl->GBTx[pTxCtrl->byRIndex%CSG_BUF_NUM].encrypt,pTx->Buf);
		p->dwLastUpTime = dwCurTime;
		if(((pTxCtrl->GBTx[pTxCtrl->byRIndex%CSG_BUF_NUM].Buf[15] & FIN) == 0)&&(pTxCtrl->GBTx[pTxCtrl->byRIndex%CSG_BUF_NUM].Buf[0] == 0x68))
			p->byNeedFmDelay = 1;
	    p->FmWaitMs  = _calcTxWaitTime(pPort->wPortNo,pTxCtrl->GBTx[pTxCtrl->byRIndex%CSG_BUF_NUM].wLen);
		p->FmTxTimeMs= GetMSecs();
	}
	if ( pTxCtrl->byRIndex != pTxCtrl->byWIndex )
		++pTxCtrl->byRIndex;

	return TR_SEND_NEW;
}


void MakeZDSBFM(AFN_TYPE at, uint32 dwDI)
{
TCSG2019 *p=(TCSG2019*)GethGy();
TCSG_FULL_FRAME_AFN_BASE afnBaseUp;
TCSG_DATA_SHELL_BASE shBaseUp;
uint32 dwAlmCnt,dwI,dwJ;
TCsgAlm tmpAlm;
TCSG_DATA_UNIT_ID DataUnit;
TCSG_E3020001up *pUp = NULL;
TMetEveUpUnit *pMetEveUpUnit = NULL;
BOOL bZDSBFrameSuc = FALSE;	//主动上报组帧成功

	if (WR_ERR == SmockWriteAFNup( p->UpInfo.pTxCtrl, &afnBaseUp, &shBaseUp, at, NULL ))
	{
		return;
	}
	p->UpInfo.byAfn			= at;
	p->UpInfo.dwDISend		= dwDI;
	p->UpInfo.byRetryNum	= 0;
	switch( at )
	{
	case AT_AFN_13: //告警
		dwAlmCnt = csgGetAlmNum(0x10FF,NULL,NULL);
		dwAlmCnt = (dwAlmCnt > MAX_ALM_PERUP)? MAX_ALM_PERUP: dwAlmCnt;		//每次最多上送MAX_ALM_PERUP条
		dwJ		= 0;
		for ( dwI = 0; dwI < dwAlmCnt; dwI++ )
		{//对于每项告警
			if(csgReadUpAlm(0xFFFF,0x10FF,&tmpAlm))
			{
				dwDI = (uint32)(tmpAlm.Head.byAlmNo+0xE2000000);
				AddUnitID( NULL, &shBaseUp, dwDI, tmpAlm.Head.wMPNo,GetAfn13DISize(NULL,dwDI));
				MoveNext( &shBaseUp, ATE_UNIT_ID,dwDI);
				Alm2Buf(&tmpAlm,(uint8*)Data(&shBaseUp));
				if(tmpAlm.Head.byType == 22)
					SetAttachSize(tmpAlm.Ard.Ard22.byNum*sizeof(TSMeter));
				else if (tmpAlm.Head.byType == 99)
					SetAttachSize(tmpAlm.Ard.Ard99.byNum*sizeof(TZone));
				else if(tmpAlm.Head.byType == 42)
					SetAttachSize(tmpAlm.Ard.Ard42.wFrameLen);
				else if(tmpAlm.Head.byType == 97)
					SetAttachSize(tmpAlm.Ard.Ard97.wNum*sizeof(TTdInfo));
				MoveNext( &shBaseUp, AT_AFN_13,dwDI);
				dwJ++;
			}
		}
		if(dwJ)
		{
			bZDSBFrameSuc = TRUE;
			dwAlmDI = dwDI;
			AddTp(NULL,&shBaseUp);
			AddTail( NULL, &shBaseUp ,TRUE);
		}
		else
			bZDSBFrameSuc = FALSE;
		break;
	case AT_AFN_12: //任务上报
		{
			TASK_PARA_TYPE TaskType;
			uint8 byPeriod;
			uint8 byUnit;
			uint8 byRatio;
			uint8 byTaskNo;
			uint8 byIndex;
			uint16 wI;
			uint32 dwStartTime;
			uint32 dwEndTime;
			uint32 dwTimeGap;
			uint32 dwTmp;
			BOOL bRc;
			TTime StartTime;
			TTime EndTime;
			TTime UpTime;
			TTime DataTime;
			TTime Time;
			TTask_Para TaskPara;
			TCurveDataReup *pReUpInfo;
			TCSG_DATA_SELF_DES *pSelfDes = NULL;
			TCSG_DateTimeYYMDHM *pTaskTime;
			TVars *pVar=&gVars;

			TaskType = csgtask_getType(dwDI);
			byIndex = (uint8)(TaskType-COMMTASK);
			if(TaskInfoGet(dwDI,&TaskPara,TaskType,sizeof(TaskPara)))
			{
				byTaskNo = LLBYTE(dwDI);
				TimeInOrder(&TaskPara,byTaskNo,byIndex,&StartTime,&EndTime,&UpTime);

				bRc = FALSE;
				if ((byTaskNo==0xFD) || (byTaskNo==0xFE))
				{
					uint16 validnum = 0;

					DataUnit.byDA1 = 0;
					DataUnit.byDA2 = 0;
					DataUnit.dwDI = dwDI;
					AddUnitID(NULL,&shBaseUp,DataUnit.dwDI,DA2Pn(DataUnit.byDA1,DataUnit.byDA2),0);
					MoveNext(&shBaseUp,ATE_UNIT_ID,0);

					pSelfDes = (TCSG_DATA_SELF_DES *)Data(&shBaseUp);
					shBaseUp._pCursor = (void*)((size_t)shBaseUp._pCursor + sizeof(TCSG_DATA_SELF_DES));
					pSelfDes->byType = 0;
					pSelfDes->byDI = 0;
					pSelfDes->byPn = 0;

					for (wI=0;wI<MAX_REUP_POINT;wI++)
					{
						pReUpInfo = &pVar->cuvdata_reup[byTaskNo-0xFD][wI];
						if (csg_mp_IsValid_Ex(pReUpInfo->mpno))
						{
#ifdef FUNC_LVTS
							if (!csg_mp_NeedTaskReport(pReUpInfo->mpno))
							{
								memset(pReUpInfo,0xFF,sizeof(TCurveDataReup));
								continue;
							}
#endif
							validnum++;
						}
					}

					if(validnum)
					{
						dwTmp  = 0;
						for (wI=0;wI<MAX_REUP_POINT;wI++)
						{
							pReUpInfo = &pVar->cuvdata_reup[byTaskNo-0xFD][wI];
							if (csg_mp_IsValid_Ex(pReUpInfo->mpno)
#ifdef FUNC_LVTS
								&& csg_mp_NeedTaskReport(pReUpInfo->mpno)
#endif
								)
							{
								dwTmp += sizeof(TCSG_DATA_UNIT_ID);
								dwTmp += GetAfn0DDISize(&shBaseUp,pReUpInfo->dataId);
								dwTmp += sizeof(TCSG_DateTimeYMDHM_Positive);
								dwTmp += sizeof(TCSG_DateTimeYYMDHM);
								if (CSGBufIsEnough(&shBaseUp,(uint32)(dwTmp+sizeof(TCSG_DATA_UNIT_ID))))
									bRc = FALSE;
								else
									bRc = TRUE;

								if (bRc)
								{
									dwTmp = 0;
									pTaskTime = (TCSG_DateTimeYYMDHM*)Data(&shBaseUp);
									CSG_DTToTimeYYMDHm(pTaskTime,&UpTime,TD21);											//填充任务时间
									MoveNext(&shBaseUp,ATE_DTIME,0);

									StartNewFrame(NULL,&shBaseUp);														//开辟新帧
									AddUnitID(NULL,&shBaseUp,DataUnit.dwDI,DA2Pn(DataUnit.byDA1,DataUnit.byDA2),0);
									MoveNext(&shBaseUp,ATE_UNIT_ID,0);

									pSelfDes = (TCSG_DATA_SELF_DES *)Data(&shBaseUp);
									shBaseUp._pCursor = (void*)((size_t)shBaseUp._pCursor + sizeof(TCSG_DATA_SELF_DES));
									pSelfDes->byType = 0;
									pSelfDes->byDI = 0;
									pSelfDes->byPn = 0;
								}

								if (pSelfDes->byDI == 0)
									pSelfDes->byDI ++;
								pSelfDes->byPn ++;
								if (GetReUpData(&shBaseUp,pReUpInfo->mpno,pReUpInfo->dataId,pReUpInfo->frzTime))
								{
									//app_Trace("-----reup mp %d Id %08x time %s",pReUpInfo->mpno,pReUpInfo->dataId,ctimestr(0,pReUpInfo->frzTime));
									memset(pReUpInfo,0xFF,sizeof(TCurveDataReup));
								}
							}
						}
						pTaskTime = (TCSG_DateTimeYYMDHM*)Data(&shBaseUp);
						CSG_DTToTimeYYMDHm(pTaskTime,&UpTime,TD21);															//填充任务时间
						MoveNext(&shBaseUp,ATE_DTIME,0);
						AddTp(NULL,&shBaseUp);
						AddTail(NULL,&shBaseUp,TRUE);
					}

					bRc = FALSE;
				}
#ifdef FUNC_VPP
				if(TaskType == COMMTASK)
				{//虚拟电厂几个特定任务，如果没有指定测量点，则不进行上报
					if(!check_taskHaveVpp(byTaskNo))
					{
						Trace("up task %d have no mp data",byTaskNo);
						bRc = FALSE;
					}
					else
						bRc = TRUE;
				}
#endif
				else
					bRc = TRUE;
				if(bRc)
				{
					DataUnit.byDA1 = 0;
					DataUnit.byDA2 = 0;
					DataUnit.dwDI = dwDI;
					AddUnitID(NULL,&shBaseUp,DataUnit.dwDI,DA2Pn(DataUnit.byDA1,DataUnit.byDA2),0);
					MoveNext(&shBaseUp,ATE_UNIT_ID,0);

					dwStartTime = Time2Min(&StartTime);
					dwEndTime = Time2Min(&EndTime);
	
					switch(TaskType)
					{
					case COMMTASK:
						byPeriod = TaskPara.CommTaskPara.bySamplePeriod; 
						byUnit   = TaskPara.CommTaskPara.bySamplePeriodUnit;
						byRatio  = TaskPara.CommTaskPara.bySampleRatio;
						break;
					case RELAYTASK:
						byPeriod = TaskPara.RealyTaskPara.bySamplePeriod; 
						byUnit   = TaskPara.RealyTaskPara.bySamplePeriodUnit;
						byRatio  = TaskPara.RealyTaskPara.bySampleRatio;
						break;
					default:
						byPeriod = TaskPara.MpTaskPara.bySamplePeriod; 
						byUnit   = TaskPara.MpTaskPara.bySamplePeriodUnit;
						byRatio  = TaskPara.MpTaskPara.bySampleRatio;
						break;
					}

					switch(byUnit)
					{
					case 0: //分
						dwTimeGap = 1;
						break;
					case 1: //时
						dwTimeGap = 60;
						break;
					case 2: //月
						dwTimeGap = (uint32)(24*60);
						break;
					case 3:
						dwTimeGap = GetMonCycle(&StartTime);
						break;
					default:
						dwTimeGap = 0;
						break;
					}

					if (byUnit <= 2)									//月周期暂不支持按抽取倍率上报
					{
						dwTimeGap *= byPeriod;
						if (byRatio == 0)								//为现场任务配置抽取倍率为0修改，默认修正为1
							byRatio = 1;
						/* 多点窗口已覆盖这一拍的全部采集点，按采集周期逐点上报。再用倍率拉开步长会走到还没采集的时刻。 */
						if(dwTimeGap == 0 || dwEndTime <= dwStartTime || (dwEndTime-dwStartTime) <= dwTimeGap)
							dwTimeGap *= byRatio;
					}

					if (dwTimeGap)										//有效上报间隔
					{
						while (dwStartTime < dwEndTime)
						{
							dwTmp = dwStartTime;
							if (byUnit <= 2)
							{
								dwTmp /= dwTimeGap;
								dwTmp *= dwTimeGap;
								//非整点上报可能取不到数据，如日冻结
								//	if (dwStartTime%dwTimeGap)
								//		dwTmp += dwTimeGap;
								Min2Time(dwTmp,&DataTime);
							}
							else										//月周期
							{
								Min2Time(dwStartTime,&Time);
								dwTimeGap = GetMonCycle(&Time);			//计算上报间隔
								dwTmp += dwTimeGap;
								Min2Time(dwTmp,&DataTime);
								DataTime.Day = 1;
								DataTime.Hour = 0;
								DataTime.Min = 0;
								DataTime.Sec = 0;
							}
							DealTaskData(&shBaseUp,NULL,DataUnit,&DataTime,&EndTime);
							dwStartTime += dwTimeGap;
						}

						AddTp(NULL,&shBaseUp);
						AddTail(NULL,&shBaseUp,TRUE);
					}
				}
				taskCSGWriteUpTime(byTaskNo,byIndex,Time2Sec(&UpTime));

				if (CSG_MAX_TASK_NO == byTaskNo)
					byTaskNo = 0;
				else
					byTaskNo += 1;

				p->byLastAskedTaskNo[byIndex] = byTaskNo;

				bZDSBFrameSuc = TRUE;
			}
		}
		break;
	case AT_AFN_10:
		pMetEveUpUnit = pGetMetEveUpUnit();
		if (pMetEveUpUnit)
		{
			DataUnit = GetDataUnitID(dwDI,pMetEveUpUnit->wMPNo);
			*(TCSG_DATA_UNIT_ID*)Data(&shBaseUp) = DataUnit;
			MoveNext(&shBaseUp,ATE_UNIT_ID,dwDI);
			pUp	= (TCSG_E3020001up *)Data(&shBaseUp);
			pUp->byRelayType = 0x10;
			pUp->byRMessageLen = pMetEveUpUnit->byLen;
			memcpy(&pUp->byContent,pMetEveUpUnit->Buf,pMetEveUpUnit->byLen);
			MoveNext(&shBaseUp,AT_AFN_10,0xE3020001);
			AddTp(NULL,&shBaseUp);
			AddTail(NULL,&shBaseUp,TRUE);
			bZDSBFrameSuc = TRUE;
		}
		break;
	default:
		return;
	}
	if(bZDSBFrameSuc)
		p->UpInfo.bySEQ = afnBaseUp.pFrame->dataHead.bySeq;
}

void csgMsg2Link( TCSG2019 *p, uint32 dwCtrl )
{

}


TX_RESULT csgCheckTxUpFM(void)
{
TCSG2019 *p=(TCSG2019*)GethGy();
TUpFMInfo *pUpInfo;
TCSGTxCtrl *pTxCtrlUp;
TCommIO *pTx=GetTx();
uint32 dwCurTime=GetSec();

	pUpInfo		= &p->UpInfo;
	pTxCtrlUp	= pUpInfo->pTxCtrl;
	//等待发送结束
	if ( pTx->ReadPtr < pTx->WritePtr )
	{//底层没有发送完
		p->dwLastUpTime = dwCurTime;
		return TR_SENDING;
	}
	if ( pTxCtrlUp->byRIndex == pTxCtrlUp->byWIndex )
	{//无发送报文
		return TR_CAN_SEND;
	}
	dwCurTime	= GetSec();
	if((uint8)(pTxCtrlUp->byWIndex - pTxCtrlUp->byRIndex) >= CSG_BUF_NUM )
	{
		pTxCtrlUp->byRIndex = (uint8)(pTxCtrlUp->byWIndex-CSG_BUF_NUM);
	}
	if(pTxCtrlUp->GBTx[pTxCtrlUp->byRIndex%CSG_BUF_NUM].wLen < MAX_TXDFM_SIZE)
	{
		pTx->ReadPtr  = 0;
		pTx->WritePtr = _add_data_head("F-Report",pTxCtrlUp->GBTx[pTxCtrlUp->byRIndex%CSG_BUF_NUM].Buf, \
			pTxCtrlUp->GBTx[pTxCtrlUp->byRIndex%CSG_BUF_NUM].wLen,pTxCtrlUp->GBTx[pTxCtrlUp->byRIndex%CSG_BUF_NUM].framing,\
			0,pTxCtrlUp->GBTx[pTxCtrlUp->byRIndex%CSG_BUF_NUM].encrypt,pTx->Buf);
		pTxCtrlUp->GBTx[pTxCtrlUp->byRIndex%CSG_BUF_NUM].byFlag = 0x5A;
	}
	pUpInfo->shCurRIndex = pTxCtrlUp->byRIndex;
	p->dwLastUpTime = dwCurTime;
	return TR_SEND_NEW;
}

static BOOL csg_Init(HPARA hArg)
{//初始化
	TCSG2019 *p=(TCSG2019*)GethGy();
#if((MUSER == MAR_GUANG_DONG)||(MUSER == MAR_GUANG_ZHOU))
	TProtocol *pProtocol=(TProtocol *)GethProtocol();
#endif
	uint8 i;

	memset(p,0,sizeof(TCSG2019));

	p->dwLastAckTime		= 0;
	p->dwLastUpTime			= 0;
	p->AckInfo.pTxCtrl		= MemAlloc( sizeof(TCSGTxCtrl));
	p->UpInfo.pTxCtrl		= MemAlloc( sizeof(TCSGTxCtrl));
	p->dwAttachLen			= 0;		//变长参数记录
	p->bResetSystem = 0;
	p->channelSta = 0xFF;
	if( NULL == p->UpInfo.pTxCtrl )
	{
		MemFree(p->AckInfo.pTxCtrl);
		p->AckInfo.pTxCtrl = NULL;
		return FALSE;
	}
	//上次缓冲区的读指针备份初始化
	p->UpInfo.shCurRIndex	= -1;
	//上次级联轮询时间初始化
	p->dwLastJLReqTime = 0;
	//上次任务任务号的初始化（0：普通任务，1：中继任务，2：表端任务）
    for(i=0; i<sizeof(p->byLastAskedTaskNo); i++)
		p->byLastAskedTaskNo[i] = 1;

	//初始化缓冲区大小
#if((MUSER == MAR_GUANG_DONG)||(MUSER == MAR_GUANG_ZHOU))
	if(pProtocol->wPortNo == 11)
	{//以太网接口,东莞光纤-超1460时发送不出去
		p->AckInfo.pTxCtrl->cacheLen = CSG_BUF_SIZE;//min(1400,CSG_BUF_SIZE);
		p->UpInfo.pTxCtrl->cacheLen = CSG_BUF_SIZE;//min(1400,CSG_BUF_SIZE);
	}
	else
#endif
	{
		p->AckInfo.pTxCtrl->cacheLen = CSG_BUF_SIZE;
		p->UpInfo.pTxCtrl->cacheLen = CSG_BUF_SIZE;
	}
	p->taskUserNo = acquire_csgUpTask_user(pProtocol->dwPortID);
	return TRUE;
}

void csg_RxMonitor(void)
{
	TCSG_FULL_FRAME_AFN_BASE afnBase;
	TCSG2019 *p=(TCSG2019*)GethGy();
	TProtocol *pProtocol=(TProtocol *)GethProtocol();
	TPort *pPort = pGetPort((uint8)pProtocol->dwPortID);
	AFN_TYPE at;
	uint32 dwAreaCode,dwSAddr;
	uint32 dwSAddrSelf = 0,dwAreaCodeSelf=0;
	uint32 nowTime = GetSec();

	if ( FR_OK != SmockRead( &afnBase, (uint8*)GetRxFm() ) )
	{//格式错误
		return;
	}
	//判断控制域(方向错误)
	if(IsUpComm(&afnBase))
	{
		return;
	}
	//控制域分析
	at = GetAFNType( &afnBase );
//	if(pPara && pPara->EnUp)
	{//非维护口
		dwAreaCode = MDW(0,afnBase.pFrame->Addr.AreaCode[2],afnBase.pFrame->Addr.AreaCode[1],afnBase.pFrame->Addr.AreaCode[0]);
		dwSAddr	   = MDW(0,afnBase.pFrame->Addr.Addr[2],afnBase.pFrame->Addr.Addr[1],afnBase.pFrame->Addr.Addr[0]);
		sys_TerminalAddrRead(&dwAreaCodeSelf,&dwSAddrSelf);
		//判断是否是发往本终端的报文
		if((0 != memcmp(&dwAreaCode,&dwAreaCodeSelf,3))
			|| ((0 != memcmp(&dwSAddr,&dwSAddrSelf,3)) && (dwSAddr != 0xFFFFFF)))
		{
			if ((dwAreaCode == 0xFFFFFF) && (dwSAddr == 0xFFFFFF))
			{
				//此处为应对广东计量功能台体测试，以太网支持全F地址
			}
			else
			{
#if(MOS_LINUX)
				return;
#endif
			}
		}
		if (dwSAddr == 0xFFFFFF)
		{//广播地址
			p->byRxAddrType = BIT0;
			if (dwAreaCode == 0xFFFFFF)
			{
				p->byRxAddrType = 0; //全F地址召测时需要回复
			}
		}
		else
		{//站地址
			p->byRxAddrType	= 0;
		}
	}
	if( p->RxCtrl.byCtrl & PRM )
	{//对主站主动请求的处理(主站为启动站)
		if( (uint8)(p->RxCtrl.byCtrl&CSG_CTRLCODE) == CC_PRM1_RESET )
		{//如果是复位命令，需将FCB位置0
			p->RxCtrl.byCtrl	&= ~CSG_FCB;
		}
	}
	else if( (uint8)(p->RxCtrl.byCtrl&CSG_CTRLCODE) == CC_PRM0_LINK )
	{//如果是链路检测
		p->dwLastAckTime = GetSec();
	}

	//最后一次在线时间
	if(p->dwLastLinkDI != 0xE0001002)
		p->dwLastOnTime	= GetMSecs();
	p->byXinTiaoCount	= 0;
	p->byNeedFmDelay	= 0;
	link_setData(MDW2(pPort->wPortType,pPort->wPortNo),9,(HPARA)&nowTime,sizeof(nowTime));
	//更新接收PW
	switch(at)
	{
	default: break;
	case AT_AFN_02:
	case AT_AFN_04:
	case AT_AFN_06:
	case AT_AFN_0A:
	case AT_AFN_0C:
	case AT_AFN_0D:
	case AT_AFN_0E:
	case AT_AFN_12:
	case AT_AFN_13:
	case AT_AFN_16:
	case AT_AFN_17:
		{
			TCSG_DATA_PW *pw = PW(&afnBase);
			if(NULL != pw)
			{
				size_t DataLen = (size_t)((size_t)afnBase.pTail - (size_t)&afnBase.pFrame->dataHead);
				if ( GetTpValid( &afnBase ) )
				{
					if(DataLen >= (size_t)(sizeof(TCSG_DATA_Tp) + sizeof(TCSG_DATA_PW) + sizeof(TCSG_DATA_UNIT_ID)))
						memcpy(p->byESAMRecv,pw->szPW,16);
					else
						memset(p->byESAMRecv,0,16);
				}
				else
				{
					if(DataLen >= (size_t)(sizeof(TCSG_DATA_PW) + sizeof(TCSG_DATA_UNIT_ID)))
						memcpy(p->byESAMRecv,pw->szPW,16);
					else
						memset(p->byESAMRecv,0,16);
				}
			}
		}
		break;
	}
	//更新接收AFN
	p->byRxAFn	= at;
	set_revdata_check( CRC32(&afnBase.pFrame->Head.byStart_1,GetFrameSize(&afnBase)) );
	switch( at )
	{
	case AT_AFN_00:	DealAfn00( &afnBase );		return;	//确认
	case AT_AFN_04:	DealAfn04( &afnBase );		break;	//设置参数
//	case AT_AFN_06:	DealAfn06( &afnBase );		break;	//身份认证及密钥协商
	case AT_AFN_0A:	DealAfn0A( &afnBase );		break ;	//查询参数
	case AT_AFN_0C:	DealAfn0C( &afnBase );		break;	//请求1 类数据（实时数据）
	case AT_AFN_0D:	DealAfn0D( &afnBase );		break;	//请求2 类数据（历史数据）
	case AT_AFN_0E:	DealAfn0E( &afnBase );		break;	//请求3 类数据（事件数据）
	case AT_AFN_0F:	DealAfn0F( &afnBase );		break;	//文件传输
	case AT_AFN_10:	DealAfn10( &afnBase );		break;	//数据转发 11H~FFH 备用
	case AT_AFN_12:	DealAfn12( &afnBase );		break;	//读任务数据
	case AT_AFN_13:	DealAfn13( &afnBase );		break;	//读告警数据
//	case AT_AFN_14:	DealAfn14( &afnBase );		break;	//级联命令
//	case AT_AFN_15:	DealAfn15( &afnBase );		break;	//用户自定义数据
	case AT_AFN_17:	DealAfn17( &afnBase );		break;	//用户自定义数据
	default:	return;
	}
	//应答数据召唤
	csgCheckTxAckFM();
}

static uint32 csg_SearchOneFrame(HPARA hBuf,uint32 dwLen,BOOL bForce)
{//搜索有效帧
	TCSG_FULL_FRAME_AFN_BASE afnBase;
	TCSG2019 *p=(TCSG2019*)GethGy();
//	TProtocol *pProtocol=(TProtocol *)GethProtocol();

	uint8 *pBuf=(uint8*)hBuf;
	uint32 dwI,dwFrameSize;
	uint8 byCheckSum;

	if(dwLen < MIN_RXFM_SIZE)
	{
		return FM_LESS;
	}
	for(dwI=0;(dwI<(dwLen-6));dwI++)
	{
		if((pBuf[dwI] == CSG_START_FLAG) && (pBuf[dwI+5] == CSG_START_FLAG))
			break;
	}
	if(dwI)
		return FM_ERR | dwI;
	switch( SmockRead( &afnBase, (uint8*)hBuf ) )
	{
	case FR_NOT_START_FLAG://开始标识符错误
		return FM_ERR | 1;
	case FR_LEN_NOT_EQUAL: //长度不等
		return FM_ERR | 1;
	case FR_OK:
	default:
		break;
	}
	dwFrameSize = GetFrameSize( &afnBase );
	if( dwFrameSize >= MAX_RXFM_SIZE)
	{
		return FM_ERR | 1;
	}
	if(dwLen < dwFrameSize)
		return FM_LESS;
	byCheckSum = CheckSum(&afnBase.pFrame->Ctrl.byCtrl, GetFrameLength(&afnBase) );	//判断校验和
	if(byCheckSum != afnBase.pTail->byCs )
	{
		return FM_ERR | 1;
	}
	if( GetTpValid( &afnBase ))
	{//时间域有效
		p->RxTp = *Tp( &afnBase );
		if ( p->RxTp.byAllowDelayTime != 0 )
		{//校验帧是否过期
			TTime Time;
			long nTimeDiff;
			GetTime(&Time);
			nTimeDiff	= abs(
				(Bcd2Bin(p->RxTp.byDay)-(char)Time.Day)*86400
				+ (Bcd2Bin(p->RxTp.byHour)-(char)Time.Hour)*3600
				+ (Bcd2Bin(p->RxTp.byMin)-(char)Time.Min)*60
				+ ( Bcd2Bin(p->RxTp.bySec)-(char)Time.Sec )
				);
			if( nTimeDiff > (int)(p->RxTp.byAllowDelayTime*60) )
			{
				return FM_ERR | dwFrameSize;
			}
		}
	}
	//保存控制字
	p->RxCtrl = afnBase.pFrame->Ctrl;
	return FM_OK | dwFrameSize;
}

static void MakeLinkFrame(uint32 dwDI)
{//心跳，登陆，退出登陆
	TCSG2019 *p=(TCSG2019*)GethGy();
	TCommIO *pTx=GetTx();
	TCSG_EXCEPT_TAIL *pFram=NULL;
	TCSG_AFN02_E0001000_t SignCsg;
	TCSG_AFN02_E0001001_t Heartbeat;

	uint8 buf[50];
	uint32 dwAreaCode,dwAddr;
	uint8 byFmLen=16;
	uint8 *pBuf=NULL;
	TTime Time;

	pFram=(TCSG_EXCEPT_TAIL *)buf;
	pBuf=&pFram->_byDataStartAddr;
	memset(&SignCsg,0,sizeof(TCSG_AFN02_E0001000_t));
	memset(&Heartbeat,0,sizeof(TCSG_AFN02_E0001001_t));
	pFram->Head.byStart_1	= 0x68;
	pFram->Head.byStart_2	= 0x68;

	pFram->Ctrl.byCtrl		= (uint8)(CTRL_DIR | PRM | CC_PRM1_LINK);
	pFram->Addr.byMAddr		= 0;
	sys_TerminalAddrRead(&dwAreaCode,&dwAddr);
	memcpy(pFram->Addr.AreaCode,&dwAreaCode,3);
	memcpy(pFram->Addr.Addr,&dwAddr,3);
	pFram->dataUnitID.byDA1	= 0;
	pFram->dataUnitID.byDA2	= 0;
	pFram->dataUnitID.dwDI	= dwDI;

	pFram->dataHead.byAFN	= AT_AFN_02;
#if 0
	pFram->dataHead.bySeq	=  (p->UpInfo.pTxCtrl->byPFC&PSEQ) | (FIR | FIN | CON);
#else
	pFram->dataHead.bySeq	=  (FIR | FIN | CON);  /* seq 置0,由报文分发APP统一管理 */
#endif
	p->UpInfo.pTxCtrl->byPFC++;

	if(dwDI == 0xE0001000)
	{//登录
		uint16 version;

		GetTime(&Time);
		++p->byLoginNum;
		sys_CSGGetVer(&version);
		SignCsg.wPVersion = version;
		CSG_DTToTimeSmHDMY(&SignCsg.LoginTime,&Time,TD21);
		if(sys_IsPortEsamEnable((uint8)GetPortNo()))
			SignCsg.encrypt = 1;//配备安全芯片
		else
			SignCsg.encrypt = 0;
		memcpy(pBuf,&SignCsg,sizeof(TCSG_AFN02_E0001000_t));
		byFmLen	+= sizeof(TCSG_AFN02_E0001000_t);
		pBuf	+= sizeof(TCSG_AFN02_E0001000_t);
	}
	else if(dwDI == 0xE0001001)
	{//心跳
		uint8 valid = 0;

		if(!sys_tickTime(&valid))
			valid = 0;
		if(valid)
		{
			GetTime(&Time);
			CSG_DTToTimeSmHDMY(&Heartbeat.LoginTime,&Time,TD21);
			memcpy(pBuf,&Heartbeat,sizeof(TCSG_AFN02_E0001001_t));
			byFmLen	+= sizeof(TCSG_AFN02_E0001001_t);
			pBuf	+= sizeof(TCSG_AFN02_E0001001_t);
		}
	}
	pFram->Head.wFmLen_1	= byFmLen;
	pFram->Head.wFmLen_2	= byFmLen;
	pBuf[0]					= CheckSum(&pFram->Ctrl.byCtrl,byFmLen);
	pBuf[1]					= 0x16;
	pTx->ReadPtr			= 0;
	pTx->WritePtr           = _add_data_head("F-Report",buf,byFmLen+sizeof(TCSG_Tail)+sizeof(TCSG_Head),0,0,0,pTx->Buf);
	p->dwLastLinkDI			= dwDI;
	p->dwLastUpTime			= GetSec();
}

static BOOL CheckLink( void )
{
#define	DEFAULT_OVER_TIME	20
	TCSG2019 *p=(TCSG2019*)GethGy();
	TUpFMInfo *pUpInfo;
	TCSGTxCtrl *pTxCtrl;
	uint32 dwTime,dwCurTime;
	uint8 byLinkState;
	uint8 HeartTick=0;
	TProtocol *pProtocol=(TProtocol *)GethProtocol();
	TPort *pPort = pGetPort((uint8)pProtocol->dwPortID);

	pUpInfo		= &p->UpInfo;
	pTxCtrl		= pUpInfo->pTxCtrl;
	dwCurTime	= GetSec();

	//检查端口状态
	_check_channel_link(pPort);
	byLinkState	= GetLinkState(pPort);
	if ((byLinkState & S_LINK) == 0)
	{//检查是否已在线
		p->byLinkStep			= 0;
		p->dwLastLoginTime	= dwCurTime-DEFAULT_OVER_TIME+6;
		return FALSE;
	}
	if ((byLinkState&S_LOG) == 0)
	{//没有登录
		p->byXinTiaoCount	= 0;
		if(p->byLinkStep == 0)
		{//发送登陆帧
			//			sys_AddSta(9,1);
			MakeLinkFrame(0xE0001000 );//登录
			p->byLinkStep			= 1;
			p->dwLastLoginTime	= dwCurTime;
			return FALSE;
		}
		else if(p->byLinkStep == 1)
		{//等待超时
			dwTime	= (uint32)(dwCurTime - p->dwLastLoginTime);
			if(dwTime >= DEFAULT_OVER_TIME)
			{
				if (p->byLoginNum >= 9)
				{
					p->byLinkStep = 9;
					p->dwLastLoginTime = dwCurTime;
					p->byLoginNum = 0;
					ClrLinkState(MDW2(pPort->wPortType,pPort->wPortNo),S_LINK);
					return FALSE;
				}
				//				sys_AddSta(9,1);
				MakeLinkFrame(0xE0001000);//登录
				p->dwLastLoginTime = dwCurTime;
				return FALSE;//重发
			}
		}
		else if(p->byLinkStep == 9)
		{//等待挂断
			dwTime	= (uint32)(dwCurTime - p->dwLastLoginTime);
			if ( dwTime >= 60 )
			{
				p->byLinkStep = 0;
			}
		}
		else
		{
			p->byLinkStep	= 0;
		}
		return FALSE;//继续等待
	}
	//运行至此，已经登录,后面检查是否需要发送心跳
	dwTime = dwCurTime - p->dwLastUpTime; //与最后上传的时间差
#if(XIN_TIAO_TYPE == XTT_ALL)
	dwTime = min( dwTime, (uint32)(dwCurTime-p->dwLastAckTime) ); //与最后报文的时间差
#endif
	if ( pUpInfo->shCurRIndex == pTxCtrl->byRIndex )
	{//上帧还没有处理
		if( pUpInfo->bySEQ & CON )
		{//需要主站确认，现在还没有收到确认帧
			if ( dwTime < DEFAULT_OVER_TIME )
			{//还没有超时，继续等待
				return FALSE;
			}
			//超时未应答
			++pUpInfo->byRetryNum;
			if ( pUpInfo->byRetryNum >= 3 )
			{//大于重发次数
				pUpInfo->byRetryNum = 0;
				if ( pTxCtrl->byRIndex != pTxCtrl->byWIndex )
				{
					++pTxCtrl->byRIndex;
					if(pUpInfo->byAfn == AT_AFN_13)
					{
						//						AlmACDSet(0x55);
					}
				}
				return FALSE;
			}
			return TRUE; //重发
		}
		else if ( dwTime > 6 )
		{//不需要确认的，等待5秒发送下一帧
			if ( pTxCtrl->byRIndex != pTxCtrl->byWIndex )
			{
				++pTxCtrl->byRIndex;
			}
			else //不加此行时，会不上送
				pUpInfo->shCurRIndex	= -1;
			return TRUE;//可以接着发
		}
		return FALSE;//继续等待
	}
	else
	{//检查是否需要发心跳
		sys_HeartTickRead(&HeartTick);
		HeartTick	= max(HeartTick, 1 );
		if(((p->byNeedXTLogIn&BIT1)&&(dwTime > 5))
			||(dwTime >= (uint32)(HeartTick*60)))
		{//心跳周期

			if(p->byXinTiaoCount >= 3)
			{//3次心跳周期无应答则重新登陆
				p->byLinkStep	= 0;
				p->byXinTiaoCount	= 0;
				p->dwLastLoginTime	= dwCurTime;
				ClrLinkState(MDW2(pPort->wPortType,pPort->wPortNo),S_LOG);
				return FALSE;
			}
			p->byXinTiaoCount++;
			p->byNeedXTLogIn|=BIT1;
			MakeLinkFrame(0xE0001001);		//心跳
			p->dwLastUpTime	= dwCurTime;
			return FALSE;
		}
	}
	return TRUE;
}

static BOOL _IsInUpdateStatus(TCSG2019 *p)
{//是否处于升级流程中

	//TODO 待任务上报效率提高后可删除
	if(p->lastUpdateTime == 0)
		return FALSE;
	if(GetSec() < p->lastUpdateTime)
	{
		p->lastUpdateTime = 0;
		return FALSE;
	}
	if((uint32)(GetSec() - p->lastUpdateTime) > 120)
	{
		p->lastUpdateTime = 0;
		return FALSE;
	}
	return TRUE; //升级中...
}

static BOOL _IsNeedDelayUp(TCSG2019 *p)
{//是否需延时

	if(p->lastParaTime == 0)
		return FALSE;
	if(GetSec() < p->lastParaTime)
	{
		p->lastParaTime = 0;
		return FALSE;
	}
	if((uint32)(GetSec() - p->lastParaTime) > 3)
	{
		p->lastParaTime = 0;
		return FALSE;
	}
	return TRUE; //等待...
}

static BOOL HaveAutoUpAlm(TCSG2019 *p,AFN_TYPE *pAt,uint32 *pDI)
{
	//检查告警
	if (AlmNeedsUp())
	{
		*pAt = AT_AFN_13;
		return TRUE;
	}
	return FALSE;
}

static BOOL HaveAutoUpTask(TCSG2019 *p,AFN_TYPE *pAt,uint32 *pDI)
{
	uint8 byI;
	
	//检查任务
	if (CurTaskIsUpTime(p,&byI,COMMTASK))
	{//普通任务
		*pAt = AT_AFN_12;
		*pDI = byI + 0xE0000300;
		return TRUE;
	}
	if (CurTaskIsUpTime(p,&byI,RELAYTASK))
	{//中继任务
		*pAt = AT_AFN_12;
		*pDI = byI + 0xE0000400;
		return TRUE;
	}
	if (CurTaskIsUpTime(p,&byI,MPTASK))
	{//表端任务
		*pAt = AT_AFN_12;
		*pDI = byI + 0xE0001500;
		return TRUE;
	}
	return FALSE;
}

BOOL HaveAutoUp(TCSG2019 *p)
{
	AFN_TYPE at;
	uint32 dwDI=0;

	if(HaveAutoUpAlm(p,&at,&dwDI))
	{
		return TRUE;
	}
	if(HaveAutoUpTask(p,&at,&dwDI))
	{
		return TRUE;
	}
	return FALSE;
}

BOOL CheckAlmAndTask(TCSG2019 *p)
{
	AFN_TYPE at;
	uint32 dwDI=0;

    if( _IsInUpdateStatus(p) )
	{//升级过程中暂停上报
		return FALSE;
	}
	if( _IsNeedDelayUp(p) )
	{
		return FALSE;
	}

	if(HaveAutoUpAlm(p,&at,&dwDI))
	{//和上面函数分开的原因在于254个任务，
		//如果轮询上报，很可能告警任务就上报不上去了。
		MakeZDSBFM(at,dwDI);
		if((dwAlmDI == 0xE2000033)||(dwAlmDI == 0xE2000034))
		{
			SaveSysNvRam();//防止不带电池掉电会重复上报之前的告警
#if(!MOS_MSVC)
			sync();
#endif
			dwAlmDI = 0;
		}
	}
	else if(HaveAutoUpTask(p,&at,&dwDI))
	{
		os_Sleep(200); //TODO
		MakeZDSBFM(at,dwDI);
	}
	else if (IsHaveEveUp())
		MakeZDSBFM(AT_AFN_10,0xE3020001);
	else
		return FALSE;

	return TRUE;
}

BOOL csg_TxMonitor(void)
{
	TCSG2019 *p=(TCSG2019*)GethGy();

	//优先处理应答帧
	if ( TR_CAN_SEND != csgCheckTxAckFM() )
	{//有报文发送
		return TRUE;
	}
	if (p->bResetSystem & BIT0)
	{
	#ifdef FUNC_NEW_BD
		mpCSGWriteERD16(0x1A,0);
	#endif
		p->bResetSystem &= ~BIT0;
		SystemReset( "csg reboot" );
		return FALSE;
	}

	if ( CheckLink() )
	{//已连接，或有报文上报
		if ( TR_CAN_SEND == csgCheckTxUpFM() )
		{//没有需要发送的报文
			if ( CheckAlmAndTask(p) )
			{//任务上报
				return TRUE;
			}
		}
	}
	return FALSE;
}

static BOOL csg_GetGyCfg(TGyCfg *pCfg)
{
	pCfg->wTxdIdleTime	= 500;	//接收帧与发送帧间隔
	pCfg->wCommIdleTime	= 500;	//字符最大间隔
	pCfg->dwRxDelayMax	= 2000;	//最长等待时间
	pCfg->dwAPPSize		= sizeof(TCSG2019);
	return TRUE;
}

void gy_CSG2019(HPARA hPara)
{
 	TSGyInfo *pGyInfo=(TSGyInfo *)hPara;

 	pGyInfo->fGetCfg	= (FB_H)csg_GetGyCfg;
 	pGyInfo->fInit		= (FB_H)csg_Init;
 	pGyInfo->fRxMonitor	= (FV_V)csg_RxMonitor;
 	pGyInfo->fSearchOneFrame = (FD_HDB)csg_SearchOneFrame;
 	pGyInfo->fTxMonitor	= (FB_V)csg_TxMonitor;
}
