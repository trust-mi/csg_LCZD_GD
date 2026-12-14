///////////////////////////////////////////////////////////////
//	文 件 名 : CSG2019AFN0E.c
//	文件功能 :
//	作    者 : WANG.KC && YBJ
//	创建时间 : 2015.3.16
//	项目名称 : Apps
//	操作系统 : Linux
//	备    注 :
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "CSG2019.h"
#include "gy.h"
#include "CSG2019AFN0E.h"
const TDI2Size afn0EDI2Size[] = {										//对于变长部分，需要减去多余的作为存储头的部分
	{0xE2010001,VAR_PARA(sizeof(TCSG_E2010001)-1)}, //编程记录
	{0xE2010002,sizeof(TCSG_E2010002)},        //最大需量结算日自动复零
	{0xE2010003,sizeof(TCSG_E2010003)},        //最大需量手动复零
	{0xE2010004,sizeof(TCSG_E2010004)},        //A相失压记录
	{0xE2010005,sizeof(TCSG_E2010005)},        //B相失压记录
	{0xE2010006,sizeof(TCSG_E2010006)},        //C相失压记录
	{0xE2010007,sizeof(TCSG_E2010007)},        //A相失流记录
	{0xE2010008,sizeof(TCSG_E2010008)},        //B相失流记录
	{0xE2010009,sizeof(TCSG_E2010009)},        //C相失流记录
	{0xE201000A,sizeof(TCSG_E201000A)},        //掉电/上电记录
	{0xE201000B,sizeof(TCSG_E201000B)},        //A相断相记录
	{0xE201000C,sizeof(TCSG_E201000C)},        //B相断相记录
	{0xE201000D,sizeof(TCSG_E201000D)},        //C相断相记录
	{0xE201000E,sizeof(TCSG_E201000E)},        //控制事件记录
	{0xE201000F,sizeof(TCSG_E201000F)},        //电量清零记录
	{0xE2010010,sizeof(TCSG_E2010010)},        //校时记录
	{0xE2010011,sizeof(TCSG_E2010011)},        //表端钮盒开启记录
	{0xE2010012,sizeof(TCSG_E2010012)},        //表盖开启记录
	{0xE2010013,sizeof(TCSG_E2010013)},        //消息认证错误记录
	{0xE2010014,VAR_PARA(sizeof(TCSG_E2010014)-4)}, //参数变更记录
	{0xE2010015,sizeof(TCSG_E2010015)},        //计量门箱开闭记录
	{0xE2010016,sizeof(TCSG_E2010016)},        //恒定磁场干扰记录
	{0xE2010017,sizeof(TCSG_E2010017)},        //负荷开关误动作记录
	{0xE2010018,sizeof(TCSG_E2010018)},        //电源异常记录
	{0xE2010019,sizeof(TCSG_E2010019)},        //电能表广播校时记录
	{0xE2010027,sizeof(TCSG_E2010027)},        //光伏调控记录
	#ifdef FUNC_NEW_BD
	{0xE201001A,sizeof(TCSG_E201001A)},        //
	{0xE201001B,sizeof(TCSG_E201001B)},        //
	#endif
	{0xE2010020,sizeof(TCSG_E2010020)},        //
	{0xE2010021,sizeof(TCSG_E2010021)},        //
	{0xE20100FF,DI_SETS(0,0x01,0x19)},         //
	{UNLIGAL_DI,0}
};
static uint8 Buf[2048];
uint32 GetAfn0EDISize(TCSG_DATA_SHELL_BASE *pShBase, uint32 dwDI )
{
	CHECKPTR( pShBase, 0);

	if(dwDI!=0xE2010001&&
		dwDI!=0xE2010014)
	{
		return GetDISize(afn0EDI2Size,dwDI);
	}
	if(NULL == pShBase)
	{//获取最大空间作为判定
		return	(GetDISize(afn0EDI2Size,dwDI)+256);
	}
	else
	{//作为偏移这个值必须准确
		return (GetDISize(afn0EDI2Size,dwDI)+GetAttachSize()) ;
	}
}

void MoveNextAfn0EUp( TCSG_DATA_SHELL_BASE *pShBase, uint32 dwDI )
{
	CHECKPTR0( pShBase );
	pShBase->_pCursor = (void*)( (size_t)pShBase->_pCursor + GetAfn0EDISize( pShBase, dwDI) );
}

void DealAfn0E(TCSG_FULL_FRAME_AFN_BASE	*pAfnBaseDwn)
{
TCSG_DATA_SHELL_BASE shBaseDwn;
TCSG_DATA_SHELL_BASE shBaseUp;
TCSG_FULL_FRAME_AFN_BASE afnBaseUp;
TCSG2019	*p = (TCSG2019*)GethGy();
//TCsgEvent	tmpEvent;					//事件暂时存储
TCSG_DateTimeYYMDHM *pDTStart,*pDTEnd;	//开始、结束时间
TTime		   tStart,tEnd,tTmp;				//开始、结束系统时间
//uint32		   dwStartSec,dwEndSec;
//uint8 byI,byDISetsCnt;
uint16 wMPCnt,wPn;
TCSG_DATA_UNIT_ID tmpDUId;				//存储的临时的测量点信息和数据标识
//uint32			  dwCurDI;				//加上数据集子项后的DI
//uint8			  byEventCnt = 0,byE;	//时间记录个数，时间循环变量
//uint8			  byCalDCnt = 0,byErrCnt = 0;//招测的数据项个数和无对应数据项数据项个数
uint8 *pBuf;
uint16 wNum;
uint16 wI;
uint8 next=0;
TCsgEvent *pCsgEvent;

	CHECKPTR0( pAfnBaseDwn );
	CHECKPTR0( p );
	if(!SmockReadAFNdwn( pAfnBaseDwn, &shBaseDwn, AT_AFN_0E ))
	{
		return;
	}
	//组上行帧
	if ( WR_OK == SmockWriteAFNup( p->AckInfo.pTxCtrl, &afnBaseUp, &shBaseUp, AT_AFN_0E, pAfnBaseDwn ) )
	{
#if(TRUE)
		do
		{
			pBuf = Buf;
			tmpDUId = *(TCSG_DATA_UNIT_ID*)Data(&shBaseDwn);
			wMPCnt = (uint16)GetCurpns(&shBaseDwn,p->pnArray);
			if (wMPCnt)
			{
				if(MoveNext(&shBaseDwn,ATE_UNIT_ID,0))
				{
					pDTStart = (TCSG_DateTimeYYMDHM*)Data(&shBaseDwn);
					CSG_DTToTimeYYMDHm(pDTStart,&tTmp,TD12);
					MoveNext(&shBaseDwn,ATE_DTIME,0);

					pDTEnd = (TCSG_DateTimeYYMDHM*)Data(&shBaseDwn);
					CSG_DTToTimeYYMDHm(pDTEnd,&tEnd,TD12);
					MoveNext(&shBaseDwn,ATE_DTIME,0);

					for(wPn=0;wPn<wMPCnt;wPn++)
					{
						memcpy(&tStart,&tTmp,sizeof(TTime));
						next = 0;
						while((wNum = csgReadEvent(p->pnArray[wPn],tmpDUId.dwDI,&tStart,&tEnd,pBuf,(uint16)sizeof(Buf),&next)))
						{
							for (wI=0;wI<wNum;wI++)
							{
								AddUnitID(pAfnBaseDwn,&shBaseUp,tmpDUId.dwDI,p->pnArray[wPn],GetAfn0EDISize(NULL,tmpDUId.dwDI));
								MoveNext(&shBaseUp,ATE_UNIT_ID,0);
								
								pCsgEvent = (TCsgEvent *)pBuf;
								Sec2Time(pCsgEvent->dwTime+1,&tStart);
								Event2Buf(pCsgEvent,(uint8*)Data(&shBaseUp));
								switch(tmpDUId.dwDI)
								{
								case 0xE2010001:
									SetAttachSize(pCsgEvent->ERD.ERD1.byBufLen);
									break;
								case 0xE2010014:
									SetAttachSize(pCsgEvent->ERD.ERD8.byDINum*sizeof(uint32));
									break;
								default:
									break;
								}
								MoveNext(&shBaseUp,AT_AFN_0E,tmpDUId.dwDI);
								pBuf += GetEventSize(pCsgEvent);
							}
							if(next == 0)
								break;
							pBuf = Buf;
						}
					}
				}
				else
					goto ENDWHILE;
			}
			else
			{
				if (MoveNext(&shBaseDwn,ATE_UNIT_ID,0))
					continue;
				else
					goto ENDWHILE;
			}
		} while(HaveData(&shBaseDwn));
#else
		do
		{
			tmpDUId = *(TCSG_DATA_UNIT_ID*)Data(&shBaseDwn);
			//获取实际的DI和当前数据标识集合中的DI个数用于循环解析
			if(0!=(wMPCnt=(uint16)GetCurpns(&shBaseDwn,p->pnArray)))//获取测量点个数
			{
				byCalDCnt++;
				if(!MoveNext( &shBaseDwn, ATE_UNIT_ID, 0 ))
				{//下行帧滚动
					goto ENDWHILE;
				}
				pDTStart= (TCSG_DateTimeYYMDHM*)Data(&shBaseDwn);
				CSG_DTToTimeYYMDHm(pDTStart,&tStart,TD12);
				MoveNext(&shBaseDwn,ATE_DTIME,0);
				dwStartSec = Time2Sec(&tStart);
				pDTEnd	= (TCSG_DateTimeYYMDHM*)Data(&shBaseDwn);
				CSG_DTToTimeYYMDHm(pDTEnd,&tEnd,TD12);
				MoveNext(&shBaseDwn,ATE_DTIME,0);
				dwEndSec = Time2Sec(&tEnd);
				if(dwStartSec >= dwEndSec)
				{//两个时间相同
					if(!EventAlmErrProc(&shBaseUp,&shBaseDwn,&byCalDCnt,&byErrCnt))
					{
						return;
					}
					continue;
				}
				if (0 == (byEventCnt = (uint8)csgGetEventNum((uint8)(tmpDUId.dwDI&0xff),&tStart,&tEnd)))
				{
					if(!EventAlmErrProc(&shBaseUp,&shBaseDwn,&byCalDCnt,&byErrCnt))
					{
						return;
					}
					continue;
				}
				for(wPn = 0 ; wPn < wMPCnt; wPn++)
				{
					for (byE = 0; byE < byEventCnt; byE++)
					{//获取实际的DI值
						dwCurDI = tmpDUId.dwDI;
						AddUnitID( pAfnBaseDwn, &shBaseUp,dwCurDI, p->pnArray[wPn],  GetAfn13DISize(NULL,dwCurDI));
						MoveNext( &shBaseUp, ATE_UNIT_ID, 0 );
						if(csgReadEvent(p->pnArray[wPn],(uint8)(tmpDUId.dwDI&0xff),&tStart,byE,&tmpEvent))
						{
							switch(dwCurDI)
							{
							case 0xE2010001:
								{
									Event2Buf(&tmpEvent,(uint8*)Data(&shBaseUp));
									SetAttachSize(tmpEvent.ERD.ERD1.byBufLen);								//设置变长部分长度
								}
								break;
							case 0xE2010014:
								{
									Event2Buf(&tmpEvent,(uint8*)Data(&shBaseUp));
									SetAttachSize(tmpEvent.ERD.ERD8.byDINum*sizeof(uint32));
								}
								break;
							case 0xE2010002:
							case 0xE2010003:
							case 0xE2010004:
							case 0xE2010005:
							case 0xE2010006:
							case 0xE2010007:
							case 0xE2010008:
							case 0xE2010009:
							case 0xE201000A:
							case 0xE201000B:
							case 0xE201000C:
							case 0xE201000D:
							case 0xE201000E:
							case 0xE201000F:
							case 0xE2010010:
							case 0xE2010011:
							case 0xE2010012:
							case 0xE2010013:
							case 0xE2010015:
							case 0xE2010016:
							case 0xE2010017:
							case 0xE2010018:
							case 0xE2010019:
								{//都是一样的操作
									Event2Buf(&tmpEvent,(uint8*)Data(&shBaseUp));
								}
							default:
								break;
							}//switch
							MoveNext( &shBaseUp, AT_AFN_0E, dwCurDI );//上行帧滚动
						}
						else
						{
							MovePrev(&shBaseUp,ATE_UNIT_ID,UNLIGAL_DI);
						}
					}//for(byE)
				}//for(wPn);
			}//if(GetRealDIandCnt)
			else
			{//如果数据标识不存在
				if(!MoveNext( &shBaseDwn, ATE_UNIT_ID, 0 ))
				{//下行帧滚动
					goto ENDWHILE;
				}
				continue;
			}

		} while (HaveData(&shBaseDwn));
#endif
		//加尾即可
ENDWHILE:
		if (NoData(&shBaseUp))
		{
			AllDeny(&shBaseUp);
			return;
		}
#if(MTP_PRO_VER == CSG_PROTOCOL_2401)
		AddTp(pAfnBaseDwn, &shBaseUp);
#endif
		AddTail( pAfnBaseDwn, &shBaseUp ,TRUE);
		return;
	}//if(SmockWriteAFNup)

}

//返回真代表仍然有数据需要处理
//返回假则无数处理直接返回即可
BOOL EventAlmErrProc(TCSG_DATA_SHELL_BASE*pShBaseUp,
					   TCSG_DATA_SHELL_BASE*pShBaseDwn,
					   uint8 * pCalDCnt,
					   uint8 * pErrCnt
					   )
{
	(*pErrCnt)++;
	if(!HaveData(pShBaseDwn))
	{//无数据了
		if(*pCalDCnt == *pErrCnt)
		{//招测数据项和无数据项相等
			AllDeny(pShBaseUp);
			return FALSE;
		}
		//直接加尾
		AddTail(pShBaseDwn->_pFullFrame,pShBaseUp,TRUE);
	}
	return TRUE;
}
//#endif
