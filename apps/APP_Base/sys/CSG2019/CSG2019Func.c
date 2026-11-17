///////////////////////////////////////////////////////////////
//	文 件 名 : CSG2013Func.c
//	文件功能 : 南网规约常用函数定义
//	作    者 : YBJ
//	创建时间 : 2015.3.2
//	项目名称 :
//	操作系统 : Linux
//	备    注 :
///////////////////////////////////////////////////////////////
#include "CSG2019.h"
#include <math.h>
extern int serialMQTTWrite(uint32 dwPortId,uint8 *pBuf,int32 dataLen,uint16 wCharTimeout,uint16 wFrameTimeOut);

FRAME_RESULT SmockRead(TCSG_FULL_FRAME_AFN_BASE *pAfnBase, uint8 *pBuf )
{
	CHECKPTR( pAfnBase, FR_ERR );
	pAfnBase->pFrame = (TCSG_EXCEPT_TAIL*)pBuf;
	pAfnBase->pTail  = (TCSG_Tail*) (pBuf +sizeof(TCSG_Head)+pAfnBase->pFrame->Head.wFmLen_1);
	if( pAfnBase->pFrame->Head.byStart_1 != CSG_START_FLAG )
	{
		return FR_NOT_START_FLAG;
	}
	if( pAfnBase->pFrame->Head.byStart_2 != CSG_START_FLAG )
	{
		return FR_NOT_START_FLAG;
	}
	if( pAfnBase->pFrame->Head.wFmLen_1 != pAfnBase->pFrame->Head.wFmLen_2 )
	{
		return FR_LEN_NOT_EQUAL;
	}
	if( pAfnBase->pTail->byFrameEnd != CSG_END_FLAG )
	{
		return FR_NOT_END_FLAG;
	}
#if(MTP_PRO_VER == CSG_PROTOCOL_2401)
	{//判断召测帧是否包含PW域
		size_t dataLen = (size_t)((size_t)pAfnBase->pTail - (size_t)&pAfnBase->pFrame->dataHead)-sizeof(TCSG_APPHead);
		BOOL bTpV = GetTpValid(pAfnBase);
		if( IsHavePW(pAfnBase->pFrame->dataHead.byAFN,(uint16)dataLen,bTpV) )
			pAfnBase->bPWValid = TRUE;
		else
			pAfnBase->bPWValid = FALSE;
	}
#endif
		return FR_OK;
}

void PortTxClear(void )
{
	TCommIO *pTx=GetTx();
	uint32 portId = GetPortID();
	int dwRc;
	static uint32 lastWritetime = 0; //TODO 先不区分端口
	uint32 delayTime = 0;
	
	if(pTx->WritePtr > pTx->ReadPtr)
	{
		delayTime = (uint32)(GetMSecs() - lastWritetime);
		if(delayTime >= 100)
			delayTime = 0;
		else
			delayTime = (uint32)(100-delayTime);
		
		dwRc = serialMQTTWrite(portId,pTx->Buf,(uint16)(pTx->WritePtr-pTx->ReadPtr),(uint16)delayTime,1500);
		pTx->ReadPtr +=dwRc;
		lastWritetime = GetMSecs();
		os_Sleep(20);
	}
	else
		pTx->WritePtr = pTx->ReadPtr = 0;
} 

BOOL _SmockWrite( TCSG_FULL_FRAME_AFN_BASE *pAfnBaseUp, TCSG_DATA_SHELL_BASE *pShBaseUp, FM_ORDER fo )
{
TX_RESULT tr;
uint8 byTmp;

	CHECKPTR( pAfnBaseUp, FALSE );
	CHECKPTR( pShBaseUp, FALSE );
	CHECKPTR( pAfnBaseUp->pTxCtrl, FALSE );
	pAfnBaseUp->pFrame = (TCSG_EXCEPT_TAIL*)pAfnBaseUp->pTxCtrl->GBTx[pAfnBaseUp->pTxCtrl->byWIndex%CSG_BUF_NUM].Buf;
	while ((uint8)(pAfnBaseUp->pTxCtrl->byWIndex-pAfnBaseUp->pTxCtrl->byRIndex) >= CSG_BUF_NUM )
	{//需要等待，让出一个缓冲区即可
		PortTxClear();
		tr = csgCheckTxAckFM();//先清应答帧
		if ( (tr == TR_SEND_NEW) || (tr == TR_CAN_SEND))
		{
			tr = csgCheckTxUpFM();//清主动上报帧
			if ( (tr == TR_SEND_NEW) || (tr == TR_CAN_SEND))
			{
				if (tr == TR_SEND_NEW)
				{//清缓冲区的发送帧时，不再等待接收确认帧，直接跳到下一发送帧
					pAfnBaseUp->pTxCtrl->byRIndex++;
				}
				break;
			}
		}
	}
	pAfnBaseUp->pTxCtrl->GBTx[pAfnBaseUp->pTxCtrl->byWIndex%CSG_BUF_NUM].byFlag = 0x00;
	memset( pAfnBaseUp->pFrame, CSG_NO_DATA, pAfnBaseUp->pTxCtrl->cacheLen);
	switch( fo )
	{
	case FO_FIR://首帧清零
		memset( pAfnBaseUp->pFrame, 0, sizeof(TCSG_EXCEPT_TAIL)-1 );
		pAfnBaseUp->pFrame->dataHead.bySeq = FIR;
		break;
	case FO_MID://中间帧
		//复制首帧的帧头信息+第一个数据单元前2个字节的值，为了复制EC1,EC2
		memcpy( pAfnBaseUp->pTxCtrl->GBTx[pAfnBaseUp->pTxCtrl->byWIndex%CSG_BUF_NUM].Buf,
			pAfnBaseUp->pTxCtrl->GBTx[(uint8)(pAfnBaseUp->pTxCtrl->byWIndex-1)%CSG_BUF_NUM].Buf,//增加强制类型转换，防止组帧异常
			sizeof(TCSG_EXCEPT_TAIL)-sizeof(uint8));
		pAfnBaseUp->pFrame->dataHead.bySeq &= ~(FIR|FIN);
		pAfnBaseUp->pFrame->dataHead.bySeq &= ~CON;
		byTmp = pAfnBaseUp->pFrame->dataHead.bySeq&0x0F;
        pAfnBaseUp->pFrame->dataHead.bySeq &= 0xF0;
		pAfnBaseUp->pFrame->dataHead.bySeq |= (byTmp+1)&0x0F;//2011.11.5 sj
		break;
	}
	pAfnBaseUp->pTail		= NULL;
	pAfnBaseUp->pFrame->Head.byStart_1	= CSG_START_FLAG;
	pAfnBaseUp->pFrame->Head.wFmLen_1	= 0;
	pAfnBaseUp->pFrame->Head.wFmLen_2	= 0;
	pAfnBaseUp->pFrame->Head.byStart_2	= CSG_START_FLAG;

	pShBaseUp->_pFullFrame	= pAfnBaseUp;
	pShBaseUp->_pDataFirst	= &pAfnBaseUp->pFrame->dataUnitID;
	pShBaseUp->_pCursor		= pShBaseUp->_pDataFirst;
	pShBaseUp->_pDataEnd	= NULL; //在Add( ATE_TAIL )中赋值
	return TRUE;

}

//写指定AFN的帧, 根据下行帧确定上行帧的各个参数
WRITE_UP_RESULT SmockWriteAFNup( TCSGTxCtrl *pTxCtrl, TCSG_FULL_FRAME_AFN_BASE *pAfnBaseUp, TCSG_DATA_SHELL_BASE *pShBaseUp,
					 AFN_TYPE at, TCSG_FULL_FRAME_AFN_BASE *pAfnBaseDwn )
{
uint32 dwAreaCode=0,dwFKAddr=0;

	pAfnBaseUp->pTxCtrl = pTxCtrl;
	if (!_SmockWrite( pAfnBaseUp, pShBaseUp, FO_FIR ) )
	{
		return WR_ERR;
	}
	sys_TerminalAddrRead(&dwAreaCode,&dwFKAddr);
	pAfnBaseUp->pFrame->Ctrl.byCtrl = CTRL_DIR;
	if ( pAfnBaseDwn == NULL )
	{//主动上报时
		//控制域
		pAfnBaseUp->pFrame->Ctrl.byCtrl |= PRM;
		if ((AT_AFN_12 == at)
			||(AT_AFN_13 == at))
		{
			pAfnBaseUp->pFrame->Ctrl.byCtrl	|= CC_PRM1_CLASS2;	//功能码
		}
		else if(AT_AFN_02 == at)
			pAfnBaseUp->pFrame->Ctrl.byCtrl	|= CC_PRM1_LINK;
		//地址域
		pAfnBaseUp->pFrame->Addr.byMAddr = 0;
		memcpy(pAfnBaseUp->pFrame->Addr.AreaCode,&dwAreaCode,3);
	}
	else
	{
		//控制域
		switch( pAfnBaseDwn->pFrame->Ctrl.byCtrl&CSG_CTRLCODE )
		{//功能码
		case CC_PRM1_RESET://复位命令, 应答认可
			pAfnBaseUp->pFrame->Ctrl.byCtrl |= CC_PRM0_AFFIRM;
			break;
		case CC_PRM1_LINK://链路状态, 返回链路状态
			pAfnBaseUp->pFrame->Ctrl.byCtrl |= CC_PRM0_LINK;
			break;
		case CC_PRM1_CLASS1://1类数据
			pAfnBaseUp->pFrame->Ctrl.byCtrl |= CC_PRM0_USR_DATA;
			break;
		case CC_PRM1_CLASS2://2类数据
			//缺省按照有数据，如果没有数据，在AddEC中修改
			pAfnBaseUp->pFrame->Ctrl.byCtrl |= CC_PRM0_USR_DATA;
			break;
		}
		//地址域
		memcpy(&pAfnBaseUp->pFrame->Addr,&pAfnBaseDwn->pFrame->Addr,sizeof(TCSG_AddrField));
		memcpy(pAfnBaseUp->pFrame->Addr.AreaCode,&dwAreaCode,3);
	}
	memcpy(pAfnBaseUp->pFrame->Addr.Addr,&dwFKAddr,3);
	//AFN
	pAfnBaseUp->pFrame->dataHead.byAFN = at;
	//SEQ
	if ( pAfnBaseDwn == NULL )
	{//主动上报
		pAfnBaseUp->pFrame->dataHead.bySeq |= (pTxCtrl->byPFC&PSEQ);
		++pTxCtrl->byPFC;
	}
	else
	{
		pAfnBaseUp->pFrame->dataHead.bySeq |= (pAfnBaseDwn->pFrame->dataHead.bySeq&RSEQ);
	}
	return WR_OK;

}

//为了读,套上
BOOL SmockReadAFNdwn( TCSG_FULL_FRAME_AFN_BASE *pAfnBase, TCSG_DATA_SHELL_BASE *pShBase, AFN_TYPE at )
{
	CHECKPTR( pAfnBase, FALSE );
	CHECKPTR( pShBase, FALSE );
	pShBase->_pFullFrame = pAfnBase;
	pShBase->_pDataFirst = &pAfnBase->pFrame->dataUnitID;
	pShBase->_pCursor = pShBase->_pDataFirst;
	switch( at )
	{
	case AT_AFN_00:
	case AT_AFN_0F:			//文件传输
	case AT_AFN_10:			//数据转发
	case AT_AFN_14:			//级联命令
	case AT_AFN_15:			//用户自定义数据
		if ( GetTpValid( pAfnBase ) )
		{
			pShBase->_pDataEnd = (void*)( (size_t)pAfnBase->pTail - sizeof(TCSG_DATA_Tp) );
		}
		else
		{
			pShBase->_pDataEnd = pAfnBase->pTail;
		}
		break;
	case AT_AFN_0A:			//查询参数
	case AT_AFN_0C:			//请求1 类数据（实时数据）
	case AT_AFN_0D:			//请求2 类数据（历史数据）
	case AT_AFN_0E:			//请求3 类数据（事件数据）
	case AT_AFN_12:			//读任务数据
	case AT_AFN_13:			//读告警数据
	case AT_AFN_16:         //数据安全传输
	case AT_AFN_17:         //数据转加密
		{
#if(MTP_PRO_VER == CSG_PROTOCOL_2401)
			uint16 optional_len = 0;
			if(GetTpValid(pAfnBase))
				optional_len += sizeof(TCSG_DATA_Tp);
			if(pAfnBase->bPWValid)
				optional_len += sizeof(TCSG_DATA_PW);
            pShBase->_pDataEnd = (void*)((size_t)pAfnBase->pTail - optional_len);
#else
			if ( GetTpValid( pAfnBase ) )
			{
				pShBase->_pDataEnd = (void*)( (size_t)pAfnBase->pTail - sizeof(TCSG_DATA_Tp) );
			}
			else
			{
				pShBase->_pDataEnd = pAfnBase->pTail;
			}
#endif
		}
		break;
	case AT_AFN_04:			//设置参数
	case AT_AFN_06:			//身份认证及密钥协商
		if ( GetTpValid( pAfnBase ) )
		{
			pShBase->_pDataEnd = (void*)( (size_t)pAfnBase->pTail - sizeof(TCSG_DATA_PW) - sizeof(TCSG_DATA_Tp) );
		}
		else
		{
			pShBase->_pDataEnd = (void*)( (size_t)pAfnBase->pTail - sizeof(TCSG_DATA_PW) );
		}
		break;
	case AT_AFN_02:			//链路接口检测
	default:
		pShBase->_pDataEnd = pAfnBase->pTail;
		break;
	}
	return TRUE;
}

//获取帧长
uint32 GetFrameLength( TCSG_FULL_FRAME_AFN_BASE *pAfnBase )
{
	CHECKPTR( pAfnBase, 0 );
	if ( pAfnBase->pFrame->Head.wFmLen_1 != pAfnBase->pFrame->Head.wFmLen_2 )
	{
		return 0;
	}
	return (WX86(pAfnBase->pFrame->Head.wFmLen_1));
}

//获取整帧总的字节数
uint32 GetFrameSize( TCSG_FULL_FRAME_AFN_BASE *pAfnBase )
{
	CHECKPTR( pAfnBase, 0 );
	return GetFrameLength( pAfnBase ) + sizeof(TCSG_Head) + sizeof(TCSG_Tail);
}

//获取当前数据结构
void* Data( TCSG_DATA_SHELL_BASE *pShBase )
{
	CHECKPTR( pShBase, NULL );
	return pShBase->_pCursor;
}

uint32 useSize(TCSG_DATA_SHELL_BASE *pShBaseUp)
{
	CHECKPTR( pShBaseUp, 0 );
	return ((uint32)((size_t)pShBaseUp->_pCursor - (size_t)pShBaseUp->_pFullFrame->pFrame));
}

//检查缓冲是否够用
BOOL CSGBufIsEnough( TCSG_DATA_SHELL_BASE *pShBaseUp, uint32 dwFnSize )
{
	CHECKPTR( pShBaseUp, FALSE );
	return ( ((size_t)pShBaseUp->_pCursor - (size_t)pShBaseUp->_pFullFrame->pFrame)
			+ dwFnSize + sizeof(TCSG_DATA_UNIT_ID) + CSG_BUF_LACK_LMT
			< (pShBaseUp->_pFullFrame->pTxCtrl->cacheLen)
			);
}

void StartNewFrame(TCSG_FULL_FRAME_AFN_BASE *pAfnBaseDwn, TCSG_DATA_SHELL_BASE *pShBaseUp)
{
	AddTp(pAfnBaseDwn,pShBaseUp );
	AddTail(pAfnBaseDwn,pShBaseUp,FALSE);
	//使用下一个缓冲区
	_SmockWrite(pShBaseUp->_pFullFrame,pShBaseUp,FO_MID);
	MoveFirst(pShBaseUp);
}

//缓冲区满的处理
void BufFullProc( TCSG_FULL_FRAME_AFN_BASE *pAfnBaseDwn, TCSG_DATA_SHELL_BASE *pShBaseUp, uint32 dwDISize)
{
	CHECKPTR0( pShBaseUp );
	if ( !CSGBufIsEnough( pShBaseUp, dwDISize ) )
	{//缓冲区不足
		StartNewFrame(pAfnBaseDwn,pShBaseUp);
	}
}
//添加数据标识，暂时不能成组加
void AddUnitID( TCSG_FULL_FRAME_AFN_BASE *pAfnBaseDwn, TCSG_DATA_SHELL_BASE *pShBaseUp, uint32 dwDI, uint16 pn, uint32 dwFnSize )
{
TCSG_DATA_UNIT_ID ID;

	BufFullProc(pAfnBaseDwn,pShBaseUp,dwFnSize);
	ID = GetDataUnitID( dwDI, pn );
	*(TCSG_DATA_UNIT_ID*)Data( pShBaseUp ) = ID;
}

//获取AFN类型
AFN_TYPE GetAFNType( TCSG_FULL_FRAME_AFN_BASE *pAfnBase )
{
	CHECKPTR( pAfnBase, AT_AFN_NONE);
	return (AFN_TYPE)pAfnBase->pFrame->dataHead.byAFN;
}

//设置单帧的数据单元
void SetDataUnitID(  TCSG_DATA_UNIT_ID *pDUI, uint32 dwDI, uint16 pn )
{
	CHECKPTR0( pDUI );
	if ( pn<=2048 )
	{//pn有效时设置所有
		pDUI->byDA1 = (pn==0 ? 0 : 1<<((pn-1)%8));
		pDUI->byDA2 = (pn==0 ? 0 : ((pn-1)/8+1));
	}
	pDUI->dwDI	= dwDI;
}

BOOL GetTpValid( TCSG_FULL_FRAME_AFN_BASE *pAfnBase )
{//Tp是否有效
	CHECKPTR( pAfnBase, FALSE );
	return (pAfnBase->pFrame->dataHead.bySeq&TpV);
}

//PW标识
TCSG_DATA_PW* PW( TCSG_FULL_FRAME_AFN_BASE *pAfnBase )
{
	CHECKPTR( pAfnBase, NULL );
	if ( pAfnBase->pFrame->Ctrl.byCtrl&CTRL_DIR )
	{//上行无密码域
		return NULL;
	}
	if ( GetTpValid( pAfnBase ) )
	{
		return (TCSG_DATA_PW*)( (size_t)pAfnBase->pTail - sizeof(TCSG_DATA_PW) - sizeof(TCSG_DATA_Tp) );
	}
	return (TCSG_DATA_PW*)( (size_t)pAfnBase->pTail - sizeof(TCSG_DATA_PW) );
}

//Tp标识
TCSG_DATA_Tp* Tp( TCSG_FULL_FRAME_AFN_BASE *pAfnBase )
{
	CHECKPTR( pAfnBase, NULL );
	if ( GetTpValid( pAfnBase ) && pAfnBase->pTail != NULL )
	{
		return (TCSG_DATA_Tp*)( (size_t)pAfnBase->pTail - sizeof(TCSG_DATA_Tp) );
	}
	return NULL;
}

void ModifyAFN(TCSG_DATA_SHELL_BASE *pShBase,AFN_TYPE at)
{
TCSG_APPHead* pHeader;

	CHECKPTR0(pShBase);
	MovePrev(pShBase,ATE_APPHEADER,UNLIGAL_DI);
	pHeader = (TCSG_APPHead*)(Data(pShBase)) ;
	pHeader->byAFN = at;
	MoveNext(pShBase,ATE_APPHEADER,UNLIGAL_DI);
}

TCSG_DATA_UNIT_ID GetDataUnitID( uint32 dwDI, uint16 pn )
{
TCSG_DATA_UNIT_ID dataUnitID={0xff,0xff,0};		//..20150326添加表示所有测量点的DA1DA2

	if ( pn<=2048 )
	{
		dataUnitID.byDA1 = pn==0 ? 0 : 1<<((pn-1)%8);
		dataUnitID.byDA2 = pn==0 ? 0 : ((pn-1)/8+1);
	}
	dataUnitID.dwDI		= dwDI;
	return dataUnitID;
}

//获取当前pn的数组，返回数组pnArray实际包含pn的个数
uint32 GetCurpns( TCSG_DATA_SHELL_BASE *pShBase, uint16 *pnArray/*uint16 pnArray[1024]*/ ) //uint16 pnArray[MAX_MP_NUM]
{
uint32 byI;
uint32 dwTmp, dwIndex=0;
TCSG_DATA_UNIT_ID *pDataUnitID = (TCSG_DATA_UNIT_ID*)Data( pShBase );

	CHECKPTR( pShBase, 0 );
	if ( pDataUnitID == NULL)
	{
		return 0;
	}
	if ( (pDataUnitID->byDA2==0) && (pDataUnitID->byDA1==0) )
	{
		pnArray[dwIndex++]	= 0;
		return 1;
	}
	if((pDataUnitID->byDA1 == 0xFF) && (pDataUnitID->byDA2==0xFF))
	{
		for(dwTmp=1;dwTmp<CSG_MAX_MP_NUM;dwTmp++)
		{
			if(csg_mp_IsValid_Ex((uint16)dwTmp))
				pnArray[dwIndex++] = (uint16)dwTmp;
		}
		return dwIndex;
	}
	for( byI=0; byI<8; ++byI )
	{
		if( pDataUnitID->byDA1&(1<<byI) )
		{
			dwTmp = ((pDataUnitID->byDA2-1)*8 + byI+1);
			if( dwTmp <= 0xFFFF ) //wbw 不忽略>255的测量点
			{//忽略超过255的测量点号
		    	//在此需要增加对测量点有效性的判断。
				pnArray[dwIndex++] = (uint16)dwTmp;
			}
		}
	}
	return dwIndex; //数组的实际个数
}

//增加数据单元
void Add( TCSG_DATA_SHELL_BASE *pShBase, AFN_TYPE at)
{
uint16 wDataLen;
uint32	i;
uint8 *pBuf;

	CHECKPTR0( pShBase );
	switch( at )
	{
	case ATE_PW:
		memset( pShBase->_pCursor, 0, sizeof(TCSG_DATA_PW) );
		pShBase->_pDataEnd = pShBase->_pCursor;
		break;
	case ATE_Tp:
		memset( pShBase->_pCursor, 0, sizeof(TCSG_DATA_Tp) );
		pShBase->_pDataEnd = pShBase->_pCursor;
		break;
	case ATE_CSG_TAIL://增加帧尾、尾标志，并计算长度、校验和
		pBuf = &pShBase->_pFullFrame->pFrame->Ctrl.byCtrl;
		memset( pShBase->_pCursor, 0, sizeof(TCSG_Tail) );
		pShBase->_pFullFrame->pTail = (TCSG_Tail*)pShBase->_pCursor;
		wDataLen = (uint16)( (size_t)pShBase->_pFullFrame->pTail-(size_t)&pShBase->_pFullFrame->pFrame->Ctrl );
		pShBase->_pFullFrame->pFrame->Head.wFmLen_1 = wDataLen;
		pShBase->_pFullFrame->pFrame->Head.wFmLen_2 = pShBase->_pFullFrame->pFrame->Head.wFmLen_1;
		//求累加和
		pShBase->_pFullFrame->pTail->byCs = 0;
		for( i=0; i<wDataLen; ++i )
		{
			pShBase->_pFullFrame->pTail->byCs += pBuf[i];
		}
		pShBase->_pFullFrame->pTail->byFrameEnd = CSG_END_FLAG;
		wDataLen = (uint16)GetFrameSize(pShBase->_pFullFrame);
		if ( wDataLen >= pShBase->_pFullFrame->pTxCtrl->cacheLen)
		{
			Trace("AFN[%x]DI[%x]",pShBase->_pFullFrame->pFrame->dataHead.byAFN,pShBase->_pFullFrame->pFrame->dataUnitID.dwDI);
			Trace( "严重问题：帧长大于 CSG_BUF_SIZE[%d]\n", wDataLen );
			break;
		}
		//缓冲区可读
		pShBase->_pFullFrame->pTxCtrl->GBTx[pShBase->_pFullFrame->pTxCtrl->byWIndex%CSG_BUF_NUM].wLen	= wDataLen;
		if((pShBase->_pFullFrame->pFrame->dataHead.bySeq&(FIN)) == 0)//分帧
		{
			pShBase->_pFullFrame->pTxCtrl->GBTx[pShBase->_pFullFrame->pTxCtrl->byWIndex%CSG_BUF_NUM].CRC    = get_revdata_check(1);
			pShBase->_pFullFrame->pTxCtrl->GBTx[pShBase->_pFullFrame->pTxCtrl->byWIndex%CSG_BUF_NUM].framing = 1;
		}
		else
		{
			pShBase->_pFullFrame->pTxCtrl->GBTx[pShBase->_pFullFrame->pTxCtrl->byWIndex%CSG_BUF_NUM].CRC    = get_revdata_check(0);
			pShBase->_pFullFrame->pTxCtrl->GBTx[pShBase->_pFullFrame->pTxCtrl->byWIndex%CSG_BUF_NUM].framing = 0;
		}
		++pShBase->_pFullFrame->pTxCtrl->byWIndex;
		break;
	case ATE_UNIT_ID:
	case AT_AFN_00:
	case AT_AFN_02:			//链路接口检测
	case AT_AFN_04:			//设置参数
	case AT_AFN_06:			//身份认证及密钥协商	07H~09H 备用
	case AT_AFN_0A:			//查询参数
	case AT_AFN_0C:			//请求1 类数据（实时数据）
	case AT_AFN_0D:			//请求2 类数据（历史数据）
	case AT_AFN_0E:			//请求3 类数据（事件数据）
	case AT_AFN_0F:			//文件传输
	case AT_AFN_10:			//数据转发
	default:
		break;
	}
}

//移动到第一个数据结构
void MoveFirst( TCSG_DATA_SHELL_BASE *pShBase )
{
	CHECKPTR0( pShBase );
	pShBase->_pCursor = pShBase->_pDataFirst;
}

//是否有数据
BOOL HaveData( TCSG_DATA_SHELL_BASE *pShBase )
{
	CHECKPTR( pShBase, FALSE );
	return (pShBase->_pCursor < pShBase->_pDataEnd);
}

uint32 RemainDatalen(TCSG_DATA_SHELL_BASE *pShBase)
{
	CHECKPTR( pShBase, 0 );
	if(pShBase->_pCursor < pShBase->_pDataEnd)
		return ((size_t)pShBase->_pDataEnd - (size_t)pShBase->_pCursor);
	return 0;
}

BOOL IsHavePW(uint8 afn, uint16 usrsize, BOOL bTpV)
{//根据用户数据区长度，判断是否包含PW域（理论计算），在 CSG_PROTOCOL_2401 下使用
	uint16 unitlen = 0;

    switch(afn)
	{
	case AT_AFN_0A:	unitlen = 6;  break;		//查询参数
	case AT_AFN_0C:	unitlen = 6;  break;		//请求1 类数据（实时数据）
	case AT_AFN_0D:	unitlen = 19; break;		//请求2 类数据（历史数据）
	case AT_AFN_0E:	unitlen = 18; break;		//请求3 类数据（事件数据）
	case AT_AFN_12:	unitlen = 19; break;		//读任务数据
	case AT_AFN_13:	unitlen = 18; break;		//读告警数据
	case AT_AFN_04:			//设置参数
	case AT_AFN_06:			//身份认证及密钥协商
	case AT_AFN_16:         //数据安全传输
	case AT_AFN_17:         //数据转加密
		return TRUE;
	default:
		return FALSE;
	}
	if(bTpV)
	{
		if(usrsize <= sizeof(TCSG_DATA_Tp))
			return FALSE;
		usrsize -= sizeof(TCSG_DATA_Tp);
	}
	if(usrsize < (uint16)(unitlen + sizeof(TCSG_DATA_PW)))
		return FALSE;
	usrsize -= sizeof(TCSG_DATA_PW);
	if(unitlen)
	{
		if((usrsize%unitlen) == 0)
			return TRUE;
	}
	return FALSE;
}

//无数据
BOOL NoData( TCSG_DATA_SHELL_BASE *pShBase)
{
	CHECKPTR( pShBase, FALSE );
	if (( pShBase->_pFullFrame->pFrame->dataHead.byAFN == AT_AFN_12) &&
		LHBYTE(pShBase->_pFullFrame->pFrame->dataUnitID.dwDI)==0x03)
	{
		if(pShBase->_pCursor <=(void*)((size_t)pShBase->_pDataFirst+sizeof(TCSG_DATA_UNIT_ID)+3))
		{
			return TRUE;
		}
		return FALSE;
	}
	else
	{
		return (((size_t)pShBase->_pCursor) <= ((size_t)&pShBase->_pFullFrame->pFrame->_byDataStartAddr));
	}
}

void MovePrev( TCSG_DATA_SHELL_BASE *pShBase, AFN_TYPE at, uint32 dwDI )
{
	CHECKPTR0( pShBase );
	switch( at )
	{
	case ATE_UNIT_ID:
		pShBase->_pCursor = (void*)( (size_t)pShBase->_pCursor
					- sizeof(TCSG_DATA_UNIT_ID) );
		break;
	case ATE_APPHEADER:
		pShBase->_pCursor = (void*)( (size_t)pShBase->_pCursor
			- sizeof(TCSG_APPHead) );
		break;
	case AT_AFN_0D:
		MovePreAfn0D(pShBase,dwDI);
		break;
	case AT_AFN_0C:
		MovePreAfn0C(pShBase,dwDI);
		break;
	case ATE_RATECNT:
		pShBase->_pCursor = (void*)( (size_t)pShBase->_pCursor
			- 1 );
		break;
	case ATE_DTIME:
		pShBase->_pCursor = (void*)((size_t)pShBase->_pCursor-sizeof(TCSG_DateTimeYYMDHM));
		break;
	case ATE_DTYMDHM:
		pShBase->_pCursor = (void*)((size_t)pShBase->_pCursor-sizeof(TCSG_DateTimeYMDHm));
		break;
	default:
		break;
	}
}

//获取下一个数据结构
BOOL MoveNext( TCSG_DATA_SHELL_BASE *pShBase,  AFN_TYPE at, uint32 dwDI  )
{

	CHECKPTR( pShBase, FALSE );
	switch( at )
	{
	case ATE_UNIT_ID:
		pShBase->_pCursor = (void*)( (size_t)pShBase->_pCursor
					+ sizeof(TCSG_DATA_UNIT_ID) );
		break;
	case ATE_PW:
		pShBase->_pCursor = (void*)( (size_t)pShBase->_pCursor
					+ sizeof(TCSG_DATA_PW) );
		break;
	case ATE_Tp:
		pShBase->_pCursor = (void*)( (size_t)pShBase->_pCursor
					+ sizeof(TCSG_DATA_Tp) );
		break;
	case ATE_APPHEADER:
		pShBase->_pCursor = (void*)( (size_t)pShBase->_pCursor
			+ sizeof(TCSG_APPHead) );
		break;
	case ATE_DA:
		pShBase->_pCursor = (void*)((size_t)pShBase->_pCursor+2);
		break;
	case ATE_DI:
		pShBase->_pCursor = (void*)((size_t)pShBase->_pCursor+4);
		break;
	case AT_AFN_00:
	case ATE_EDC:
	case ATE_RATECNT:
	case ATE_DDENSITY:
		pShBase->_pCursor = (void*)((size_t)pShBase->_pCursor+1);
		break;
	case ATE_DTFIELD:
		pShBase->_pCursor = (void*)((size_t)pShBase->_pCursor+sizeof(TCSG_DTField));
		break;
	case ATE_DTIME:
		pShBase->_pCursor = (void*)((size_t)pShBase->_pCursor+sizeof(TCSG_DateTimeYYMDHM));
		break;
	case ATE_DTYMDHM:
		pShBase->_pCursor = (void*)((size_t)pShBase->_pCursor+sizeof(TCSG_DateTimeYMDHm));
		break;
	case AT_AFN_02:			//链路接口检测
		if((0xE0001000 == dwDI)
			&&(pShBase->_pFullFrame->pFrame->Ctrl.byCtrl&CTRL_DIR))
		{
			pShBase->_pCursor = (void*)((size_t)pShBase->_pCursor
					+sizeof(TCSG_AFN02_E0001000));
		}
		break;
	case AT_AFN_04:			//设置参数
		MoveNextAfn04( pShBase, dwDI );
		break;
//	case AT_AFN_06:			//身份认证及密钥协商	07H~09H 备用
//		MoveNextAfn06( pShBase, dwDI );
//		break;
	case AT_AFN_0A:	//查询参数
		if ( pShBase->_pFullFrame->pFrame->Ctrl.byCtrl&CTRL_DIR )
		{//上行
			MoveNextAfn0A(pShBase, dwDI);
		}
		else
		{
			break;
		}
		break;
	case AT_AFN_0C:								//实时数据
		if ( pShBase->_pFullFrame->pFrame->Ctrl.byCtrl&CTRL_DIR )
		{//上行
			MoveNextAfn0C( pShBase, dwDI );
		}
		else
		{
			//MoveNextAfn0Cdwn( pShBase, dwDI );
			break;
		}

		break;

	case AT_AFN_0D:								//历史数据
		if ( pShBase->_pFullFrame->pFrame->Ctrl.byCtrl&CTRL_DIR )
		{//上行
			MoveNextAfn0D( pShBase, dwDI );
		}
		else
		{
		//	MoveNextAfn0Ddwn( pShBase, dwDI );
			break;
		}
		break;
	case AT_AFN_0E:			//请求3 类数据（事件数据）
		if ( pShBase->_pFullFrame->pFrame->Ctrl.byCtrl&CTRL_DIR )
		{//上行
			MoveNextAfn0EUp( pShBase, dwDI );
		}
	/*	else
		{
			MoveNextAfn0Edwn( pShBase, dwDI );
		}
		break;*/
	case AT_AFN_0F:			//文件传输
		if ( pShBase->_pFullFrame->pFrame->Ctrl.byCtrl&CTRL_DIR )
		{//上行
			MoveNextAfn0Fup( pShBase, dwDI );
		}
		else
		{
			MoveNextAfn0Fdwn( pShBase, dwDI );
		}
		break;
	case AT_AFN_13:
		{
			MoveNextAfn13(pShBase,dwDI);
		}
		break;
	case AT_AFN_10:			//数据转发 11H~FFH 备用
		if ( pShBase->_pFullFrame->pFrame->Ctrl.byCtrl&CTRL_DIR )
		{//上行
			MoveNextAfn10up( pShBase, dwDI );
		}
		else
		{
			MoveNextAfn10dwn( pShBase, dwDI );
		}
		break;
	default://正常不应该进入此处，直接到尾
		Trace( "未知类型处理 AFN_TYPE %d", at );
		if ( (pShBase->_pFullFrame->pFrame->Ctrl.byCtrl&CTRL_DIR) == 0 )
		{//下行
			pShBase->_pCursor = pShBase->_pDataEnd;
		}
		break;
	}
	if ( (pShBase->_pFullFrame->pFrame->Ctrl.byCtrl&CTRL_DIR) == 0 )
	{//下行
		return ( pShBase->_pCursor <= pShBase->_pDataEnd );
	}
	//上行不判断是否到尾,在AddUnitID()中判断空间是否足够
	return TRUE;
}

BOOL IsReadAfn(TCSG_FULL_FRAME_AFN_BASE *pAfnBaseDwn)
{
//	TSysData *p=pGetSysData(); 

	if (NULL == pAfnBaseDwn)
		return TRUE;

#if(MUSER == MAR_SHEN_ZHEN)
	return TRUE;
#endif

	switch(pAfnBaseDwn->pFrame->dataHead.byAFN)
	{
		default:	return TRUE;
		case AT_AFN_0A:
		case AT_AFN_0C:
		case AT_AFN_0D:
		case AT_AFN_0E:
		case AT_AFN_12:
		case AT_AFN_13: 
			return (pAfnBaseDwn->pFrame->dataHead.bySeq&TpV) != 0;
	}
}

void AddPW( TCSG_FULL_FRAME_AFN_BASE *pAfnBaseDwn, TCSG_DATA_SHELL_BASE *pShBaseUp)
{
	TCSG_DATA_Tp TPTmp = {0};
	TCSG_DATA_PW *pPW;
	TCSG2019 *p=(TCSG2019*)GethGy();
	uint16 wLen = 0;
	uint8 *pDataE;
	CHECKPTR0( pShBaseUp );

	switch(pShBaseUp->_pFullFrame->pFrame->dataHead.byAFN)
	{
	default:			return;
	case AT_AFN_06:
	case AT_AFN_0A:
	case AT_AFN_0C:
	case AT_AFN_0D:
	case AT_AFN_0E:
	case AT_AFN_12:
	case AT_AFN_13:
	case AT_AFN_17:
		break;
	}
	if ( pAfnBaseDwn == NULL )
	{//主动上报
		Add( pShBaseUp, ATE_PW);
		pPW = (TCSG_DATA_PW*)Data( pShBaseUp );
		memset(pPW,0,sizeof(TCSG_DATA_PW));
		wLen = (uint16)((size_t)pPW-(size_t)&pShBaseUp->_pFullFrame->pFrame->dataUnitID.byDA1);//数据标识开始到PW之前
		if(GetTpValid(pShBaseUp->_pFullFrame))
		{
			wLen -= sizeof(TCSG_DATA_Tp);
		}
		memcpy(pPW->szPW,p->byESAMRecv,16);
		MoveNext(pShBaseUp,ATE_PW,0);
		memset(p->byESAMRecv,0,sizeof(p->byESAMRecv));//最后一帧清空mac，下次重新计算
		if(GetTpValid(pShBaseUp->_pFullFrame))
		{//调换TP和PW位置
			pDataE = (uint8 *)((size_t)pPW-sizeof(TCSG_DATA_Tp));
			memcpy(&TPTmp,pDataE,sizeof(TCSG_DATA_Tp));
			memmove(pDataE,pDataE+sizeof(TCSG_DATA_Tp),sizeof(TCSG_DATA_PW));
			memcpy(pDataE+sizeof(TCSG_DATA_PW),&TPTmp,sizeof(TCSG_DATA_Tp));
		}
		return;
	}
	else
	{
		Add( pShBaseUp, ATE_PW);
		pPW = (TCSG_DATA_PW*)Data( pShBaseUp );
		memset(pPW,0,sizeof(TCSG_DATA_PW));
		wLen = (uint16)((size_t)pPW-(size_t)&pShBaseUp->_pFullFrame->pFrame->dataUnitID.byDA1);//AFN开始到PW之前
		if(GetTpValid(pShBaseUp->_pFullFrame))
		{
			wLen -= sizeof(TCSG_DATA_Tp);
		}
		if(pShBaseUp->_pFullFrame->pFrame->dataHead.byAFN == AT_AFN_06)
		{
			memset(p->byESAMRecv,0,sizeof(p->byESAMRecv));
		}
		memcpy(pPW->szPW,p->byESAMRecv,16);
		MoveNext(pShBaseUp,ATE_PW,0);
		memset(p->byESAMRecv,0,sizeof(p->byESAMRecv));//最后一帧清空mac，下次重新计算
		if(GetTpValid(pShBaseUp->_pFullFrame))
		{//调换TP和PW位置
			pDataE = (uint8 *)((size_t)pPW-sizeof(TCSG_DATA_Tp));
			memcpy(&TPTmp,pDataE,sizeof(TCSG_DATA_Tp));
			memmove(pDataE,pDataE+sizeof(TCSG_DATA_Tp),sizeof(TCSG_DATA_PW));
			memcpy(pDataE+sizeof(TCSG_DATA_PW),&TPTmp,sizeof(TCSG_DATA_Tp));
		}
		return;
	}
}

void AddTp( TCSG_FULL_FRAME_AFN_BASE *pAfnBaseDwn, TCSG_DATA_SHELL_BASE *pShBaseUp )
{
TCSG_DATA_Tp *pTp;
uint16 wDelay=20; //允许发送传输延时时间
TTime time;

	pShBaseUp->_pFullFrame->pFrame->dataHead.bySeq &= ~TpV;
	if ( pAfnBaseDwn == NULL )
	{//主动上报
		if( sys_IsPortEsamEnable((uint8)GetPortNo()) )
		{//开启加密状态下携带TP
#if(MUSER == MAR_GUI_ZHOU) //贵州台体中继上报带PW无法解析
			if(pShBaseUp->_pFullFrame->pFrame->dataHead.byAFN == AT_AFN_12)
				return;
#endif
			if ( GetTime( &time ) )
			{
				pShBaseUp->_pFullFrame->pFrame->dataHead.bySeq |= TpV;
				Add( pShBaseUp, ATE_Tp);
				pTp = (TCSG_DATA_Tp*)Data( pShBaseUp );
				pTp->byAllowDelayTime = (uint8)(wDelay/60);
				pTp->byDay	= Bin2Bcd(time.Day);
				pTp->byHour	= Bin2Bcd(time.Hour);
				pTp->byMin	= Bin2Bcd(time.Min);
				pTp->bySec	= Bin2Bcd(time.Sec);
			//	pTp->byPFC = pShBaseUp->_pFullFrame->pTxCtrl->byPFC-1;//在SmockWriteAFNup已经加1了
				MoveNext( pShBaseUp, ATE_Tp, 0 );
			}
		}
	}
	else if ( GetTpValid(pAfnBaseDwn) )
	{//下行
		pShBaseUp->_pFullFrame->pFrame->dataHead.bySeq |= TpV;
		Add( pShBaseUp, ATE_Tp);
		pTp = (TCSG_DATA_Tp*)Data( pShBaseUp );
		*pTp = *Tp( pAfnBaseDwn );
		MoveNext( pShBaseUp, ATE_Tp, 0 );
	}
}

void AddTail( TCSG_FULL_FRAME_AFN_BASE *pAfnBaseDwn, TCSG_DATA_SHELL_BASE *pShBaseUp,BOOL bFin)
{
uint32 dwSAddr;
uint32 dwCode;
BOOL bRc;
uint8 byAFN;

	CHECKPTR0( pShBaseUp );
	if (bFin)
		pShBaseUp->_pFullFrame->pFrame->dataHead.bySeq |= FIN;
	if(pAfnBaseDwn != NULL)
	{
		bRc = TRUE;
		dwSAddr	= MDW(0,pAfnBaseDwn->pFrame->Addr.Addr[2],pAfnBaseDwn->pFrame->Addr.Addr[1],pAfnBaseDwn->pFrame->Addr.Addr[0]);

		if (((pAfnBaseDwn->pFrame->dataHead.bySeq&CON)==0) && (AT_AFN_00==GetAFNType(pShBaseUp->_pFullFrame)))
			bRc = FALSE;												//CON为不确认且上行为AFN00确认帧时直接返回

		if (dwSAddr == 0xFFFFFF)
		{
			bRc = FALSE;												//广播地址不用响应,直接返回
			dwCode	= MDW(0,pAfnBaseDwn->pFrame->Addr.AreaCode[2],pAfnBaseDwn->pFrame->Addr.AreaCode[1],pAfnBaseDwn->pFrame->Addr.AreaCode[0]);
			if (dwCode == 0xFFFFFF)										//此处为应对广东计量互换性台体测试
				bRc = TRUE;
		}

		if(FALSE == bRc)												//不需要答复
			return;

#if(ACD_0_KELU == YES)													//默认为科陆主站 ACD返回0
		pShBaseUp->_pFullFrame->pFrame->Ctrl.byCtrl &= (uint8)(~CSG_ACD);
#else
		if (AlmACDGet() > 0)
			pShBaseUp->_pFullFrame->pFrame->Ctrl.byCtrl |= CSG_ACD;
		else
			pShBaseUp->_pFullFrame->pFrame->Ctrl.byCtrl &= (uint8)(~CSG_ACD);
#endif
	}
	else
	{
		byAFN = pShBaseUp->_pFullFrame->pFrame->dataHead.byAFN;
		if ((byAFN==AT_AFN_10) || (byAFN==AT_AFN_12) || (byAFN==AT_AFN_13))//中继转发或任务或者告警
			pShBaseUp->_pFullFrame->pFrame->dataHead.bySeq |= CON;
	}
#if(MTP_PRO_VER == CSG_PROTOCOL_2401)
	{
		BOOL bAdd = TRUE;
		if(NULL == pAfnBaseDwn)
		{//主动上报
			bAdd = sys_IsPortEsamEnable((uint8)GetPortNo());
#if(MUSER == MAR_GUI_ZHOU) //贵州台体中继上报带PW无法解析
			if(pShBaseUp->_pFullFrame->pFrame->dataHead.byAFN == AT_AFN_12)
				bAdd = FALSE;
#endif
		}
		else
		{//下行
			if(pAfnBaseDwn->bPWValid || (sys_IsPortEsamEnable((uint8)GetPortNo()) && IsReadAfn(pAfnBaseDwn)))
				bAdd = TRUE;
			else
				bAdd = FALSE;
		}

		if(bAdd)
		{
			AddPW(pAfnBaseDwn,pShBaseUp); //增加PW域
			pShBaseUp->_pFullFrame->pTxCtrl->GBTx[pShBaseUp->_pFullFrame->pTxCtrl->byWIndex%CSG_BUF_NUM].encrypt = 1;
		}
		else
		{
			pShBaseUp->_pFullFrame->pTxCtrl->GBTx[pShBaseUp->_pFullFrame->pTxCtrl->byWIndex%CSG_BUF_NUM].encrypt = 0;
		}
	}
#endif
	Add( pShBaseUp, ATE_CSG_TAIL);
}

BOOL CSGCheckPassWord(TCSG_FULL_FRAME_AFN_BASE *pAfnBaseDwn, uint8 *szPwd, uint8 *rErrType, uint8 *rErrData )
{
	return TRUE;
}

//数据翻转
BOOL DataReverse(uint8 * pSrcData,uint32 dwSize)
{
uint32 dwI;
uint8 byTmp;

	CHECKPTR(pSrcData,FALSE);
	for(dwI = 0; dwI < (dwSize>>1); dwI++)
	{
		byTmp = pSrcData[dwI];
		pSrcData[dwI] = pSrcData[dwSize - 1 - dwI];
		pSrcData[dwSize - 1 - dwI] = byTmp;
	}
	return TRUE;
}

//DA转换成PN
uint16 DA2Pn(uint8 byDa1,uint8 byDa2)
{
uint8 wI,wCnt = 0;
	if((byDa2 == 0) &&
		(byDa1 == 0))
	{
		return 0;
	}
	if((byDa1 == 0xff)&&
		(byDa2 == 0xff))
	{
		return 0xffff;
	}
	for(wI = 0; wI < 8; wI++)
	{
		if(((1<<wI)&byDa1) == (1<<wI))
		{
			wCnt = wI;
			break;
		}
	}
	return ((uint16)((byDa2-1)*8+wCnt+1));
}

//PN转化成DA
uint16 Pn2DA(uint16 pn)
{
	uint16	wDA;
	uint8	*pDA = (uint8*)&wDA;

	pDA[0] = pn==0 ? 0 : 1<<((pn-1)%8);
	pDA[1] = pn==0 ? 0 : ((pn-1)/8+1);
	return wDA;
}

uint8 DA2MP(uint16 wDA,uint16 *wArry)
{
	uint8 byDA1;
	uint8 byDA2;
	uint8 byI;
	uint8 byNum;

	byNum = 0;
	if (wDA == 0xFFFF)
		wArry[byNum++] = 0xFFFF;
// 	else if (wDA == 0x0000)
// 		wArry[byNum++] = 0xFFFF;
	else
	{
		byDA1 = LOBYTE(wDA);
		byDA2 = HIBYTE(wDA);
		
		for(byI=0;byI<8;byI++)
		{
			if(byDA1&(uint8)(1<<byI))
				wArry[byNum++] = (uint16)((byDA2-1)*8+byI+1);
		}
	}
	return byNum;
}

////////////////////////////////////////////
//	函 数 名 : GetMeterNumOfTASK
//	函数功能 : 获取任务中实际测量点数量
//	处理过程 :
//	备    注 : 用于转换任务中测量点参数
//	作    者 : LQ
//	时    间 : 2022年11月20日
//	返 回 值 : uint8 有效测量点数量
//	参数说明 : wDA 信息点 wArry测量点列表
////////////////////////////////////////////
uint16 GetMeterNumOfTASK(uint16 wDA,uint16 *wArry)
{
	uint16 wI;
	uint8 byDA1;
	uint8 byDA2;
	uint8 byI;
	uint16 wMPNo;
	uint16 wMPNum;

	wMPNum = 0;
	if (wDA == 0xFFFF)
	{
		for(wI=0;wI<CSG_MAX_MP_NUM;wI++)
		{
			wMPNo	= (uint16)(wI+1);
			if(csg_mp_IsValid(wMPNo)
#ifdef FUNC_LVTS
				&& csg_mp_NeedTaskReport(wMPNo)
#endif
				)
				wArry[wMPNum++] = wMPNo;
		}
	}
	else
	{
		byDA1 = LOBYTE(wDA);
		byDA2 = HIBYTE(wDA);
		if ((byDA1==0x00) || (byDA2==0x00))
			wArry[wMPNum++] = 0;
		else
		{
			for(byI=0;byI<8;byI++)
			{
				if(byDA1&(uint8)(1<<byI))
				{
					wMPNo = (uint16)((byDA2-1)*8+byI+1);
					if(csg_mp_IsValid(wMPNo)
#ifdef FUNC_LVTS
						&& csg_mp_NeedTaskReport(wMPNo)
#endif
						)
				wArry[wMPNum++] = wMPNo;
				}
			}
		}
	}
	return wMPNum;
}

#ifdef FUNC_VPP
uint16 GetVppNumOfTASK(uint8 taskId,uint16 wDA,uint16 *wArry)
{
	uint16 wI;
	uint8 byDA1;
	uint8 byDA2;
	uint8 byI;
	uint16 wMPNum;
	
	wMPNum = 0;
	if (wDA == 0xFFFF)
	{
		for(wI=1;wI<CSG_MAX_MP_NUM;wI++)
		{
			if((taskId == 156)||(taskId == 158)||(taskId == 159))
			{
				if(csg_mp_Cmp(wI,Bin2Bcd(0x30),0,Bin2Bcd(0x11),0x05))
					wArry[wMPNum++] = wI;
			}
			else if(taskId == 157)
			{
				if(csg_mp_Cmp(wI,Bin2Bcd(0x30),0,Bin2Bcd(0x12),0x05))
					wArry[wMPNum++] = wI;
			}
		}
	}
	else
	{
		byDA1 = LOBYTE(wDA);
		byDA2 = HIBYTE(wDA);
		if ((byDA1==0x00) || (byDA2==0x00))
			wArry[wMPNum++] = 0;
		else
		{
			for(byI=0;byI<8;byI++)
			{
				if(byDA1&(uint8)(1<<byI))
				{
					if(csg_mp_IsValid((uint16)((byDA2-1)*8+byI+1)))
						wArry[wMPNum++] = (uint16)((byDA2-1)*8+byI+1);
				}
			}
		}
	}
	return wMPNum;
}
#endif

uint16 GetMeterNumOfTask_ByType(uint16 wDA,uint16 *wArry)
{//获取任务关联的测量点（云南任务配置数据结构方式=2时使用）
	uint16 i,num;
	CSG_METER_T *p_mp;
	
	num = 0;
	if(wDA == 0xFFFF)
	{
		for(i=0;i<CSG_MAX_MP_NUM;i++)
		{
			if(csg_mp_IsValid_Ex(i)
#ifdef FUNC_LVTS
				&& csg_mp_NeedTaskReport(i)
#endif
				)
			{
				wArry[num++] = i;
			}
		}
	}
	else
	{
		for(i=0;i<CSG_MAX_MP_NUM;i++)
		{
			if( !csg_mp_IsValid_Ex(i) )
				continue;
#ifdef FUNC_LVTS
			if( !csg_mp_NeedTaskReport(i) )
				continue;
#endif
			p_mp = pGetMeter(i);
			if(p_mp->cfg.basic.usertype == (uint8)wDA)
			{
				wArry[num++] = i;
			}
		}
	}
	return num;
}

//获取当前首标识
static const TDI2Size *  GetTheStartDIPtr(const TDI2Size *ptr)
{
const TDI2Size * pTD2Size;

	pTD2Size = ptr - GET_DISETS_CNT(ptr->dwSize) - GET_DISETS_JUMP(ptr->dwSize);
	return pTD2Size;
};

BOOL GetMPandDI(TCSG_DATA_SHELL_BASE *pShBase,uint16 pnArray[CSG_MAX_MP_NUM])
{
uint8 byI;
uint16 wTmp;
uint16 wIndex=0;
BOOL bRc;
TCSG_DATA_UNIT_ID *pDataUnitID = NULL;
TCSG2019 *p=(TCSG2019*)GethGy();

	CHECKPTR( p, 0 );
	CHECKPTR( pShBase, 0 );
	do
	{
		pDataUnitID = (TCSG_DATA_UNIT_ID*)Data( pShBase );
		if((pDataUnitID->byDA1 == 0) && (pDataUnitID->byDA2 == 0))									//终端测量点
		{
			p->pMPandDI.DI2MP[0].DI[p->pMPandDI.DI2MP[0].byDINum] = pDataUnitID->dwDI;				//需采集的DI集合
			p->pMPandDI.DI2MP[0].byDINum++;															//需采集的DI数量
		}
		else if((pDataUnitID->byDA1 == 0xFF) && (pDataUnitID->byDA2==0xFF))							//全部测量点（从1开始）
		{
			for(wTmp=1;wTmp<CSG_MAX_MP_NUM;wTmp++)
			{
				if(csg_mp_IsValid(wTmp))
				{
					if(p->pMPandDI.DI2MP[wTmp].byDINum < MAX_DINUM_COMB)
					{
						p->pMPandDI.DI2MP[wTmp].DI[p->pMPandDI.DI2MP[wTmp].byDINum] = pDataUnitID->dwDI;
						p->pMPandDI.DI2MP[wTmp].byDINum++;
					}
				}
			}
		}
		else																							//其他单个或组合测量点
		{
			for( byI=0; byI<8; byI++ )
			{
				if( pDataUnitID->byDA1&(1<<byI) )
				{
					wTmp = (uint16)((pDataUnitID->byDA2-1)*8 + byI + 1);								//获取测量点号
					if( wTmp < CSG_MAX_MP_NUM )
					{
						if (wTmp == 2000)
							bRc = TRUE;
						else if (csg_mp_IsValid(wTmp))
							bRc = TRUE;
						else
							bRc = FALSE;
						if(bRc)
						{
							if(p->pMPandDI.DI2MP[wTmp].byDINum < MAX_DINUM_COMB)
							{
								p->pMPandDI.DI2MP[wTmp].DI[p->pMPandDI.DI2MP[wTmp].byDINum] = pDataUnitID->dwDI;
								p->pMPandDI.DI2MP[wTmp].byDINum++;
							}
						}
					}
				}
			}
		}
		MoveNext(pShBase, ATE_UNIT_ID, 0);
	}while(HaveData(pShBase));

	for(wTmp=0;wTmp<CSG_MAX_MP_NUM;wTmp++)
	{
		if(p->pMPandDI.DI2MP[wTmp].byDINum)
		{
			pnArray[wIndex++] = wTmp;															//将需要采集的测量点依次排列
		}
	}
	p->pMPandDI.wMPNum = wIndex;
	return TRUE;
}

//获取当前数据DI的大小,如果是变长参数，获得除去出去变长的部分
uint32 GetDISize(const TDI2Size DISizeArray[],uint32 dwDI)
{
uint16 wI;
uint8 byJ;
uint32 dwSize = 0;
const TDI2Size *pTD2Size;

	CHECKPTR(DISizeArray,0);
	for(wI = 0; (UNLIGAL_DI != DISizeArray[wI].dwDI)&&(wI<1000);wI++)
	{
		if (dwDI == DISizeArray[wI].dwDI)
		{
			if(IS_SETS(DISizeArray[wI].dwSize))
			{//如果为数据集则返回整体的大小
				pTD2Size = GetTheStartDIPtr(&DISizeArray[wI]);
				if(pTD2Size < DISizeArray)													//只适用于小端机器
				{
					Trace("初始化数组排序错误！");
					return FALSE;
				}
				for(byJ = 0; byJ < GET_DISETS_CNT(DISizeArray[wI].dwSize); byJ++)
				{
					dwSize += pTD2Size[byJ].dwSize;
				}
				return dwSize;
			}
			if(IS_VAR(DISizeArray[wI].dwSize))
			{
				return GET_VAR_MIN_SIZE(DISizeArray[wI].dwSize);
			}
			return DISizeArray[wI].dwSize;
		}
	}
	return dwSize;
}

//是否有费率数
BOOL HaveRate(uint32 dwDI)
{
	if((((dwDI&0x0000FF00) == 0x0000FF00)
		&&(((dwDI &0xFF000000) == 0x01000000)			//附录c2  c4
		||((dwDI &0xFF000000 )== 0x00000000)))
		||((dwDI &0xFFFF00FF) == 0x050600FF)
		||((dwDI &0xFFFF00FF) == 0x056100FF))			//附录c3
	{
		return TRUE;
	}
	return FALSE;
}

BOOL CSG_Check_BCD(uint8 *pBuf,uint32 len)
{
	uint32 i;

	for(i=0;i<len;i++)
	{
		if(((pBuf[i]&0x0F) > 0x09) || ((pBuf[i]&0xF0) > 0x90))
			return FALSE;
	}
	return TRUE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : CSG_DTToTime***
//	函数功能 : 时间转换类函数
//	处理过程 : 其中*可为Y(年)M(月)D(日)W(星期)H(时)m(分钟)S(秒)ms(毫秒)
//	备    注 :
//	作    者 : 游博杰
//	时    间 : 2015年3月25日
//	返 回 值 : BOOL
//	参数说明 : TCSG_DateTimeYYMDHM *pType, TTime *pTm, TRANS_DIR td
///////////////////////////////////////////////////////////////
//时间转换1
BOOL CSG_DTToTimeYYMDHm( TCSG_DateTimeYYMDHM *pType, TTime *pTm, TRANS_DIR td )
{
	CHECKPTR( pType, FALSE );
	CHECKPTR( pTm, FALSE );
	switch( td )
	{
	case TD12:
		pTm->wMSec = 0;
		pTm->Sec = 0;
		pTm->Min = Bcd2Bin(pType->byMin);
		pTm->Hour = Bcd2Bin(pType->byHour);
		pTm->Day = Bcd2Bin(pType->byDay);
		pTm->Mon = Bcd2Bin(pType->byMon);
		pTm->wYear = WBcd2Bin(SwapWord(pType->wYear));
		return TRUE;
	case TD21:
		pType->byMin = Bin2Bcd(pTm->Min);
		pType->byHour = Bin2Bcd(pTm->Hour);
		pType->byDay = Bin2Bcd(pTm->Day);
		pType->byMon = Bin2Bcd(pTm->Mon);
		pType->wYear = SwapWord(WBin2Bcd(pTm->wYear));
		return TRUE;
	}
	return FALSE;
}

//时间转换2
BOOL CSG_DTToTimeYMDHmS( TCSG_DateTimeYMDHmS *pType, TTime *pTm, TRANS_DIR td )
{
	CHECKPTR( pType, FALSE );
	CHECKPTR( pTm, FALSE );
	switch( td )
	{
	case TD12:
		pTm->wMSec	= 0;
		pTm->Sec	= Bcd2Bin(pType->bySec);
		pTm->Min	= Bcd2Bin(pType->byMin);
		pTm->Hour	= Bcd2Bin(pType->byHour);
		pTm->Day	= Bcd2Bin(pType->byDay);
		pTm->Mon	= Bcd2Bin(pType->byMon);
		pTm->wYear	= Bcd2Bin(pType->byYear)+2000;
		return TRUE;
	case TD21:
		pType->bySec= Bin2Bcd(pTm->Sec);
		pType->byMin= Bin2Bcd(pTm->Min);
		pType->byHour= Bin2Bcd(pTm->Hour);
		pType->byDay= Bin2Bcd(pTm->Day);
		pType->byMon= Bin2Bcd(pTm->Mon);
		pType->byYear= (uint8)(WBin2Bcd(pTm->wYear)-0x2000);
		return TRUE;
	}
	return FALSE;
}

//时间转换2
BOOL CSG_DTToTimeYMWDHmS( TCSG_DateTimeYMDWHMS *pType, TTime *pTm, TRANS_DIR td )
{
	CHECKPTR( pType, FALSE );
	CHECKPTR( pTm, FALSE );
	switch( td )
	{
	case TD12:
		pTm->wMSec	= 0;
		pTm->Sec	= Bcd2Bin(pType->bySec);
		pTm->Min	= Bcd2Bin(pType->byMin);
		pTm->Hour	= Bcd2Bin(pType->byHour);
		pTm->Day	= Bcd2Bin(pType->byDay);
		pTm->Mon	= Bcd2Bin(pType->byMon);
		pTm->wYear	= Bcd2Bin(pType->byYear)+2000;
		return TRUE;
	case TD21:
		pType->bySec= Bin2Bcd(pTm->Sec);
		pType->byMin= Bin2Bcd(pTm->Min);
		pType->byHour= Bin2Bcd(pTm->Hour);
		pType->byDay= Bin2Bcd(pTm->Day);
		pType->byWeek = GetWeek(pTm);
		pType->byMon= Bin2Bcd(pTm->Mon);
		pType->byYear= (uint8)(WBin2Bcd(pTm->wYear)-0x2000);
		return TRUE;
	}
	return FALSE;
}

//时间转换2
BOOL CSG_DTToTimeSmHDMY( TCSG_DateTimeSmHDMY *pType, TTime *pTm, TRANS_DIR td )
{
	CHECKPTR( pType, FALSE );
	CHECKPTR( pTm, FALSE );
	switch( td )
	{
	case TD12:
		pTm->wMSec = 0;
		pTm->Sec = Bcd2Bin(pType->bySec);
		pTm->Min = Bcd2Bin(pType->byMin);
		pTm->Hour = Bcd2Bin(pType->byHour);
		pTm->Day = Bcd2Bin(pType->byDay);
		pTm->Mon = Bcd2Bin(pType->byMon);
		pTm->wYear = Bcd2Bin(pType->byYear)+2000;
		return TRUE;
	case TD21:
		pType->bySec = Bin2Bcd(pTm->Sec);
		pType->byMin = Bin2Bcd(pTm->Min);
		pType->byHour = Bin2Bcd(pTm->Hour);
		pType->byDay = Bin2Bcd(pTm->Day);
		pType->byMon = Bin2Bcd(pTm->Mon);
		pType->byYear = (uint8)(WBin2Bcd(pTm->wYear)-0x2000);
		return TRUE;
	}
	return FALSE;
}
//时间转换3
BOOL CSG_DTToTimeYDMW( TCSG_DateTimeYMDW *pType, TTime *pTm, TRANS_DIR td )
{
uint8 byWeek;

	CHECKPTR( pType, FALSE );
	CHECKPTR( pTm, FALSE );
	switch( td )
	{
	case TD12:
		pTm->wMSec = 0;
		pTm->Sec = 0;
		pTm->Min = 0;
		pTm->Hour = 0;
		pTm->Day = Bcd2Bin(pType->byDay);
		pTm->Mon = Bcd2Bin(pType->byMon);
		pTm->wYear = Bcd2Bin(pType->byYear)+2000;
		return TRUE;
	case TD21:
		pType->byDay = Bin2Bcd(pTm->Day);
		pType->byMon = Bin2Bcd(pTm->Mon);
		pType->byYear = (uint8)(WBin2Bcd(pTm->wYear)-0x2000);
		byWeek = GetWeek(pTm);
		pType->byWeek = (byWeek < 7)?byWeek:0;
		return TRUE;
	}
	return FALSE;
}
//时间转换4
BOOL CSG_DTToTimeHmS( TCSG_CurTimeHmS *pType, TTime *pTm, TRANS_DIR td )
{
	CHECKPTR( pType, FALSE );
	CHECKPTR( pTm, FALSE );
	switch( td )
	{
	case TD12:
		pTm->wMSec = 0;
		pTm->Sec = Bcd2Bin(pType->bySec);
		pTm->Min = Bcd2Bin(pType->byMin);
		pTm->Hour = Bcd2Bin(pType->byHour);
		return TRUE;
	case TD21:
		pType->bySec = Bin2Bcd(pTm->Sec);
		pType->byMin = Bin2Bcd(pTm->Min);
		pType->byHour = Bin2Bcd(pTm->Hour);
		return TRUE;
	}
	return FALSE;
}
//时间转换5
BOOL CSG_DTToTimeYDMHm( TCSG_DateTimeYMDHm *pType, TTime *pTm, TRANS_DIR td )
{
	CHECKPTR( pType, FALSE );
	CHECKPTR( pTm, FALSE );
	switch( td )
	{
	case TD12:
		pTm->wMSec = 0;
		pTm->Sec = 0;
		pTm->Min = Bcd2Bin(pType->byMin);
		pTm->Hour = Bcd2Bin(pType->byHour);
		pTm->Day = Bcd2Bin(pType->byDay);
		pTm->Mon = Bcd2Bin(pType->byMon);
		pTm->wYear = Bcd2Bin(pType->byYear)+2000;
		return TRUE;
	case TD21:
		pType->byMin = Bin2Bcd(pTm->Min);
		pType->byHour = Bin2Bcd(pTm->Hour);
		pType->byDay = Bin2Bcd(pTm->Day);
		pType->byMon = Bin2Bcd(pTm->Mon);
		pType->byYear = (uint8)(WBin2Bcd(pTm->wYear)-0x2000);
		return TRUE;
	}
	return FALSE;
}
//时间转换6
BOOL CSG_DTToTimeMDHm( TCSG_DateTimeMDHm *pType, TTime *pTm, TRANS_DIR td )
{
	CHECKPTR( pType, FALSE );
	CHECKPTR( pTm, FALSE );
	switch( td )
	{
	case TD12:
		pTm->wMSec = 0;
		pTm->Sec = 0;
		pTm->Min = Bcd2Bin(pType->byMin);
		pTm->Hour = Bcd2Bin(pType->byHour);
		pTm->Day = Bcd2Bin(pType->byDay);
		pTm->Mon = Bcd2Bin(pType->byMon);
		return TRUE;
	case TD21:
		pType->byMin = Bin2Bcd(pTm->Min);
		pType->byHour = Bin2Bcd(pTm->Hour);
		pType->byDay = Bin2Bcd(pTm->Day);
		pType->byMon = Bin2Bcd(pTm->Mon);
		return TRUE;
	}
	return FALSE;
}
//时间转换7
BOOL CSG_DTToTimeYMDHM_Positive( TCSG_DateTimeYMDHM_Positive *pType, TTime *pTm, TRANS_DIR td )
{
	CHECKPTR( pType, FALSE );
	CHECKPTR( pTm, FALSE );
	switch( td )
	{
	case TD12:
		pTm->wMSec = 0;
		pTm->Sec = 0;
		pTm->Min = Bcd2Bin(pType->byMin);
		pTm->Hour = Bcd2Bin(pType->byHour);
		pTm->Day = Bcd2Bin(pType->byDay);
		pTm->Mon = Bcd2Bin(pType->byMon);
		pTm->wYear = Bcd2Bin(pType->byYear)+2000;
		return TRUE;
	case TD21:
		pType->byMin = Bin2Bcd(pTm->Min);
		pType->byHour = Bin2Bcd(pTm->Hour);
		pType->byDay = Bin2Bcd(pTm->Day);
		pType->byMon = Bin2Bcd(pTm->Mon);
		pType->byYear = (uint8)(WBin2Bcd(pTm->wYear)-0x2000);
		return TRUE;
	}
	return FALSE;
}

BOOL CSG_DTToTimeYMDHMSMs( TCSG_DateTimeYMDHMSMs *pType, TTime *pTm, TRANS_DIR td )
{
	CHECKPTR( pType, FALSE );
	CHECKPTR( pTm, FALSE );
	switch( td )
	{
	case TD12:
		pTm->wMSec = (uint16)(Bcd2Bin(pType->byMSec)*10);
		pTm->Sec = Bcd2Bin(pType->bySec);
		pTm->Min = Bcd2Bin(pType->byMin);
		pTm->Hour = Bcd2Bin(pType->byHour);
		pTm->Day = Bcd2Bin(pType->byDay);
		pTm->Mon = Bcd2Bin(pType->byMon);
		pTm->wYear = (uint16)(Bcd2Bin(pType->byYear)+2000);
		return TRUE;
	case TD21:
		pType->byMSec = Bin2Bcd((uint8)(pTm->wMSec/10));
		pType->bySec = Bin2Bcd(pTm->Sec);
		pType->byMin = Bin2Bcd(pTm->Min);
		pType->byHour = Bin2Bcd(pTm->Hour);
		pType->byDay = Bin2Bcd(pTm->Day);
		pType->byMon = Bin2Bcd(pTm->Mon);
		pType->byYear = (uint8)(WBin2Bcd(pTm->wYear)-0x2000);
		return TRUE;
	}
	return FALSE;
}

//设置和取出变长参数大小
void SetAttachSize(uint32 dwSize)
{
TCSG2019 *p=(TCSG2019*)GethGy();

	CHECKPTR0(p);

	p->dwAttachLen = dwSize;
}
uint32 GetAttachSize(void)
{
TCSG2019 *p=(TCSG2019*)GethGy();
uint32 dwAttachLen ;

	CHECKPTR(p,0);
	dwAttachLen = p->dwAttachLen;
	p->dwAttachLen = 0;				//每次取完后都将其清0
	return	 dwAttachLen;
}


//搜索对应数据项是否存在
uint32 SearchDI(const TDI2Size DISizeArray[],uint32 dwDI)
{
uint16  wI;

	for (wI = 0 ; DISizeArray[wI].dwDI!=UNLIGAL_DI; wI++)
	{
		if ( DISizeArray[wI].dwDI == dwDI)
		{
			return dwDI;
		}
	}
	return UNLIGAL_DI;
}

void CSG_DDESwitch(uint8 * Density,uint8 *pPeriod,uint8 *byUnit,uint8 byRatio,TRANS_DIR td)
{
uint32  ArrayMinis[] = {1,60,1440,44640};		//分、时、日、月
uint32 dwMins;

	if(td == TD12)
	{
		switch (*Density)
		{
		case DDE_TER_OWN:
			{
				*pPeriod = 0;
				*byUnit = 0;
			}
			break;
		case DDE_ONE_MIN:
			{
				*byUnit = 0;
				*pPeriod = 1;
			}
			break;
		case DDE_FIVE_MIN:
			{
				*byUnit = 0;
				*pPeriod = 5;
			}
			break;
		case DDE_QUARTER:
			{
				*byUnit = 0;
				*pPeriod = 15;
			}
			break;
		case DDE_THRTY_MIN:
			{
				*byUnit = 0;
				*pPeriod = 30;
			}
			break;
		case DDE_OHOUR:
			{
				*byUnit = 1;
				*pPeriod = 1;
			}
			break;
		case DDE_ODAY:
			{
				*byUnit = 2;
				*pPeriod = 1;
			}
			break;
		case DDE_OMON:
			{
				*byUnit = 3;
				*pPeriod = 1;
			}
			break;
		default:
			break;
		}
	}
	else
	{
		if(*byUnit > 3)
		{
			return;
		}
		if(byRatio < 1)
		{
			byRatio = 1;
		}
		dwMins = ArrayMinis[*byUnit]*(*pPeriod)*byRatio;					//计算出分钟数
		if ((dwMins >= 1)
			&&(dwMins < 5))
		{
			*Density = DDE_ONE_MIN;
		}
		if((dwMins >= 5)
			&&(dwMins < 15))
		{
			*Density = DDE_FIVE_MIN;
		}
		if((dwMins >= 15)
			&&(dwMins < 30))
		{
			*Density = DDE_QUARTER;
		}
		if ((dwMins >=30)
			&& (dwMins < 60))
		{
			*Density = DDE_THRTY_MIN;
		}
		if ((dwMins >= 60)
			&&(dwMins < 1440))
		{
			*Density = DDE_OHOUR;
		}
		if ((dwMins >=1440)
			&&(dwMins <44640))
		{
			*Density = DDE_ODAY;
		}
		if(dwMins >= 44640)
		{
			*Density = DDE_OMON;
		}
	}
}


T3Bytes Dword2T3Byte(uint32 dwSrc)
{
T3Bytes tmp3Byte;
uint32 dwTmp = dwSrc;

	tmp3Byte.by3Bytes[0] = ((uint8 *)(&dwTmp))[0];
	tmp3Byte.by3Bytes[1] = ((uint8 *)(&dwTmp))[1];
	tmp3Byte.by3Bytes[2] = ((uint8 *)(&dwTmp))[2];
	return tmp3Byte;
}
void DataofDB2CSGBCD(uint8 byType, void * pOut,const void * pIn)
{
uint32 dwTmp = 0;

	CHECKPTR0(pIn);
	CHECKPTR0(pOut);
	switch(byType)
	{
	case sizeof(uint8):
		*(uint8*)pOut = Bin2Bcd(*(uint8*)pIn);
		break;
	case sizeof(uint16):
	case sizeof(T3Bytes):
	case sizeof(uint32):
		{
			memcpy(&dwTmp,pIn,byType);
			dwTmp = DWBin2Bcd(dwTmp);
			memcpy(pOut,&dwTmp,byType);
		}
		break;
	default:
		break;
	}
}
/*****************************************/
//函数名称：Long2CSGSignBcd
//功    能：将long型数据判断正负，并将符号位复制到正确位置,bCheck检查数据的有效性
/*****************************************/
uint32 Long2CSGSignBcd(long nData,uint8 bySize,uint8 byUnit,BOOL bCheck)
{
uint32 dwTmp;
BOOL IsNegative = FALSE;

	if(bySize > 4)
		bySize = 4;
	if((bySize == 0)||(byUnit == 0))
		return 0xFFFFFFFF;
 	if(((uint32)nData == 0xFFFFFFFF)&&(bCheck))
 		dwTmp = 0xFFFFFFFF;
 	else
	{
		if (nData < 0)
		{
			dwTmp = (uint32)(0-nData);
			IsNegative = TRUE;
		}
		else
			dwTmp = (uint32)nData;
		dwTmp /= byUnit;
		dwTmp = (dwTmp&(0xFFFFFFFF>>((4-bySize)*8)));
		dwTmp = DWBin2Bcd(dwTmp);
		dwTmp = (dwTmp|((IsNegative)?(BIT0<<(bySize*8-1)):0));
	}
	return dwTmp;
}

void IncTime(TTime *pTime,TCSG_DTField *pDTFiled,uint8 byClass)
{
	uint32 dwMins,dwInc;

	if((pDTFiled->byDataDensity == DDE_OMON)
		||((byClass==BIT1)&&(pDTFiled->byDataDensity == 0)))
	{//月
		pTime->Mon++;
		if(pTime->Mon > 12)
		{
			pTime->Mon	= 1;
			pTime->wYear++;
		}
	}
	else
	{
		dwMins=Time2Min(pTime);
		switch(pDTFiled->byDataDensity)
		{
		default:
			if(byClass == BIT0)
				dwInc = 1440;
			else
				dwInc = 15;
			break;
		case DDE_QUARTER:	dwInc	= 15;	break;
		case DDE_ONE_MIN:	dwInc	= 1;	break;
		case DDE_FIVE_MIN:	dwInc	= 5;	break;
		case DDE_THRTY_MIN:	dwInc	= 30;	break;
		case DDE_OHOUR:		dwInc	= 60;	break;
		case DDE_ODAY:		dwInc	= 1440;	break;
		}
		/*if(dwInc < 15)
			dwInc	= 15;*/
		dwMins	+= dwInc;
		Min2Time(dwMins,pTime);
	}
}
//1.根据所需配置的上报时间点校准初始时间
//2.返回主动上报所需的上报间隔
uint32 CalcTTimesRetMins(TCSG_DTField *pDTFiled, FUNC_TYPE fType)
{
uint32    dwSMins,dwEMins,dwInc = 1,dwRet = 0;
TTime	 tDwnS,tDwnE;

	CSG_DTToTimeYYMDHm(&pDTFiled->StartTime,&tDwnS,TD12);
	dwSMins = Time2Min(&tDwnS);
	CSG_DTToTimeYYMDHm(&pDTFiled->Deadline,&tDwnE,TD12);
	dwEMins = Time2Min(&tDwnE);

	switch(pDTFiled->byDataDensity)
	{
	case DDE_ONE_MIN:
		{
			dwInc = 1;
			dwRet = (dwEMins - dwSMins);
		}
		break;
	case DDE_FIVE_MIN:
		{
			dwInc = 5;
			dwRet = (dwEMins - dwSMins)/15;
		}
		break;
	case DDE_TER_OWN:
	case DDE_QUARTER:
		{
			dwInc = 15;
			dwRet = (dwEMins - dwSMins)/15;
		}
		break;
	case DDE_THRTY_MIN:
		{
			dwInc = 30;
			dwRet = (dwEMins - dwSMins)/30;
		}
		break;
	case DDE_OHOUR:
		{
			dwInc = 60;
			dwRet = (dwEMins - dwSMins)/60;
		}
		break;
	case DDE_ODAY:
		{
			dwInc = 60*24;
			dwRet = ((dwEMins - dwSMins)/(60*24));
		}
		break;
	case DDE_OMON:
		{
		uint8 byTmp;

			dwRet = (tDwnE.wYear-tDwnS.wYear)*12;
			byTmp = tDwnE.Mon-tDwnS.Mon;
			if (byTmp < 0xf5 )
			{//说明大于0
				dwRet += byTmp;
			}
			else
			{
				dwRet -= (256 - byTmp);
			}
		}
		break;
	default:
		{
			dwRet = 0;	//存储密度未知。
		}
		break;
	}
	if(pDTFiled->byDataDensity != DDE_OMON)
	{//当为非月时
		if((dwEMins%dwInc)
			&&((dwEMins - dwRet*dwInc) > dwSMins))
		{//是否有剩余时间比如当时间密度为15分钟时，dwEMins = 31，dwSMins = 7;那么就跨越 15与30这两个冻结点
			dwRet++;
		}
	}
	else
	{
		if(((tDwnE.Day > 1)
			||(tDwnE.Hour!= 0)
			||(tDwnE.Sec!=0)
			)&&((tDwnS.Day > 1)
			||(tDwnS.Hour!= 0)
			||(tDwnS.Sec!=0)
			))
		{//查询末月非整月且查询起始月为整月
			dwRet++;
		}
	}
	if(fType == CALICTIME)
	{//当前函数功能为校准时间
		if(DDE_OMON == pDTFiled->byDataDensity)
		{//上报时间点可配置
			tDwnE.Mon -= AUTO_UP_DATA_POINT;
			if (tDwnE.Mon > 12)
			{
				tDwnE.Mon	= 12-(uint8)(256-tDwnE.Mon);
				tDwnE.wYear--;
			}
			dwEMins = Time2Min(&tDwnE);
		}
		else
		{
			dwEMins = dwEMins - dwInc*AUTO_UP_DATA_POINT;
		}
		if (dwEMins > dwSMins)
		{//当上报最小时间点大于上次上报时间点时
			Min2Time(dwEMins,&tDwnS);											//转换当前结束时间为开始时间
			CSG_DTToTimeYYMDHm(&pDTFiled->StartTime,&tDwnS,TD21);
		}
	}
	return dwRet;
}

uint16 Period2Mins(uint8 unit,uint16 nvalue)
{
	uint16 wInterv = 0;
	switch(unit)
	{
	case 0: wInterv = nvalue;      break;  //分
	case 1: wInterv = nvalue*60;   break;  //时
	case 2: wInterv = nvalue*1440; break;  //日
	case 3: wInterv = 0xFFFF;      break;  //月
	default: break;
	}
	if(wInterv == 0)
		wInterv = 60;
	return wInterv;
}

//#endif


/* 上报时间计算使用：零周期保持无效，月周期保留月数。 */
uint32 csgPeriodToMinutes(uint8 unit,uint16 period)
{
	switch(unit)
	{
	case 0:
	case 3: return period;
	case 1: return (uint32)period*60;
	case 2: return (uint32)period*1440;
	default: return 0;
	}
}
