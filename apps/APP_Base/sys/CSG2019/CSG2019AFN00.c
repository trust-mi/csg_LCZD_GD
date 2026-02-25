///////////////////////////////////////////////////////////////
//	文 件 名 :CSG2019AFN00.c
//	文件功能 :
//	作    者 :YBJ
//	创建时间 :2015.3.16
//	项目名称 :
//	操作系统 :Linux
//	备    注 :CSPG代表南方电网(China Southern Power Grid )，P代表规约。
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "CSG2019.h"
#include "gy.h"
#include "Sdistributor.h"
extern void SetLinkState(uint32 dwPortId,/*uint8 byMode,*/uint8 byStatus);

void DealAfn00( TCSG_FULL_FRAME_AFN_BASE *pAfnBaseDwn )
{
TCSG_DATA_SHELL_BASE shBaseDwn;
TCSG2019 *p=(TCSG2019*)GethGy();
TProtocol *pProtocol=(TProtocol *)GethProtocol();
TPort *pPort = pGetPort((uint8)pProtocol->dwPortID);
TCSGTxCtrl	*pTxCtrl = p->UpInfo.pTxCtrl;
uint8 byECode;
BOOL bRc;
	
	CHECKPTR0( pAfnBaseDwn );
	CHECKPTR0( p );
	SmockReadAFNdwn( pAfnBaseDwn, &shBaseDwn, AT_AFN_00 );				
	MoveNext( &shBaseDwn, ATE_UNIT_ID, 0 );	
	byECode = *(uint8*)Data(&shBaseDwn);
	if(0x00 == byECode)
	{//回复确认
		switch(p->dwLastLinkDI)
		{
		case 0xE0001002: //退出登录(AFN02F2)确认
			p->byLinkStep			= 9;
			p->dwLastLoginTime	= GetSec();	
			p->dwLastLinkDI	= 0;
			return;
		case 0xE0001000: //登陆
		case 0xE0001001: //心跳
			p->dwLastLinkDI	= 0;
			p->byNeedXTLogIn&= ~BIT1;
			SetLinkState(MDW2(pPort->wPortType,pPort->wPortNo),/*e_dist_mode_client,*/S_LOG);			
			return;
		}		
		if (((AT_AFN_10==p->UpInfo.byAfn)||(AT_AFN_12==p->UpInfo.byAfn)||(AT_AFN_13==p->UpInfo.byAfn)))
		{			
			bRc = TRUE;
			if (pTxCtrl->byRIndex == pTxCtrl->byWIndex)
				bRc = FALSE;
			if (bRc)
			{
				if (pTxCtrl->GBTx[pTxCtrl->byRIndex%CSG_BUF_NUM].byFlag == 0x5A)
					pTxCtrl->byRIndex ++;
			}	
		}
	}	
}

void AllDeny(TCSG_DATA_SHELL_BASE *pShBaseUp)
{
	MoveFirst(pShBaseUp);
	ModifyAFN(pShBaseUp,AT_AFN_00);
	pShBaseUp->_pFullFrame->pFrame->Ctrl.byCtrl	&= 0xF0;
	pShBaseUp->_pFullFrame->pFrame->Ctrl.byCtrl	|= CC_PRM0_NO_DATA;
	AddUnitID(NULL,pShBaseUp,0xE0000000,0,1);
	MoveNext( pShBaseUp, ATE_UNIT_ID, 0 );
	*(uint8*)Data(pShBaseUp) = 0x01;
	MoveNext( pShBaseUp,ATE_EDC,0);
	AddTail( NULL, pShBaseUp ,TRUE);
}

//全部确认回复
void AllAck(TCSG_DATA_SHELL_BASE *pShBaseUp)
{
	MoveFirst(pShBaseUp);
	ModifyAFN(pShBaseUp,AT_AFN_00);
	pShBaseUp->_pFullFrame->pFrame->Ctrl.byCtrl	&= 0xF0;
	pShBaseUp->_pFullFrame->pFrame->Ctrl.byCtrl	|= CC_PRM0_USR_DATA;
	AddUnitID(NULL,pShBaseUp,0xE0000000,0,1);
	MoveNext( pShBaseUp, ATE_UNIT_ID, 0 );
	*(uint8*)Data(pShBaseUp) = 0x00;
	MoveNext( pShBaseUp,ATE_EDC,0);
	AddTail( NULL, pShBaseUp ,TRUE);
}
