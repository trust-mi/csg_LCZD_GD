#include "CSG2019.h"
#include "CSG2019AFN17.h"

const TDI2Size afn17DI2Size[] = {
	{0xE0010190,sizeof(TCSG_E0010190)},
	{0xE0010191,sizeof(TCSG_E0010191)}
};

DWORD GetAfn17FnSize(TCSG_DATA_SHELL_BASE *pShBase, DWORD dwDI )
{
	CHECKPTR( pShBase, 0);
	if((dwDI == 0xE0010190)||(dwDI == 0xE0010191))
	{//有效任务;
		return (DWORD)(GetAttachSize());
	}
	return GetDISize(afn17DI2Size,dwDI);
}
void MoveNextAfn17( TCSG_DATA_SHELL_BASE *pShBase, DWORD dwDI )
{
	CHECKPTR0( pShBase );
	pShBase->_pCursor = (void*)( (DWORD)pShBase->_pCursor + GetAfn17FnSize( pShBase, dwDI) );
}

void DealAfn17(TCSG_FULL_FRAME_AFN_BASE	*pAfnBaseDwn)
{
	TCSG2019	*p = (TCSG2019*)GethGy();
	TCSG_DATA_SHELL_BASE shBaseDwn;
	TCSG_DATA_SHELL_BASE shBaseUp;
	TCSG_FULL_FRAME_AFN_BASE afnBaseUp;
	TCSG_DATA_UNIT_ID tmpDUId;		//存储的临时的测量点信息和数据标识
	uint16 wMPCnt;

	CHECKPTR0( pAfnBaseDwn );
	CHECKPTR0( p );
	if(!SmockReadAFNdwn( pAfnBaseDwn, &shBaseDwn, AT_AFN_17 ))
	{
		return;
	}
	tmpDUId = *(TCSG_DATA_UNIT_ID*)Data(&shBaseDwn);
	wMPCnt = (uint16)GetCurpns(&shBaseDwn,p->pnArray);
	if(wMPCnt)
	{
		if(!MoveNext(&shBaseDwn,ATE_UNIT_ID,0))
		{
			SmockWriteAFNup( p->AckInfo.pTxCtrl, &afnBaseUp, &shBaseUp, AT_AFN_17, pAfnBaseDwn );
			AllDeny(&shBaseUp);
			return;
		}
		switch(tmpDUId.dwDI)
		{
		default:
			SmockWriteAFNup( p->AckInfo.pTxCtrl, &afnBaseUp, &shBaseUp, AT_AFN_17, pAfnBaseDwn );
			AllDeny(&shBaseUp);
			return;
		case 0xE0010190:
			{
				SmockWriteAFNup( p->AckInfo.pTxCtrl, &afnBaseUp, &shBaseUp, AT_AFN_17, pAfnBaseDwn );
			}
			break;
		case 0xE0010191:
			{
				SmockWriteAFNup( p->AckInfo.pTxCtrl, &afnBaseUp, &shBaseUp, AT_AFN_17, pAfnBaseDwn );
				AddUnitID( pAfnBaseDwn, &shBaseUp,tmpDUId.dwDI,0,  GetAfn17FnSize(&shBaseUp,tmpDUId.dwDI));
				MoveNext( &shBaseUp, ATE_UNIT_ID, 0 );
			}
			break;
		}
		AllAck(&shBaseUp);
		return;
	}
	else
	{
		SmockWriteAFNup( p->AckInfo.pTxCtrl, &afnBaseUp, &shBaseUp, AT_AFN_17, pAfnBaseDwn );
		AllDeny(&shBaseUp);
		return;
	}
}
