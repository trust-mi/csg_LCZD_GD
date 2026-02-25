///////////////////////////////////////////////////////////////
//	文 件 名 :event.c
//	文件功能 :事件处理
//	作    者 :张顺
//	创建时间 :2025年02月27日
//	项目名称 :Apps
//	操作系统 : 
//	备    注 :
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "event.h"
#include "SdataCenter.h"
#include "alarm.h"
static tEventData EventData;
char *Event_Record_File = FOLDER_DATA_PATH"MyEventRecord.dat";

static void SaveEventRecord(void)
{
	uint32 dwSize;
	TFileWrite tFW;
	tEventRecord *pEventRecord;

	dwSize = sizeof(tEventRecord);
	pEventRecord = &EventData.EventRecord;
	tFW.iszName = Event_Record_File;
	tFW.idwOffset = 0;
	tFW.idwBufLen = dwSize;
	tFW.ipvBuf = pEventRecord;
	if (FileWrite(&tFW))
		Trace("FileWrite:%s Fail",Event_Record_File);
}

void Hook_Save_Evt_File(void)
{
	SaveEventRecord();
}

void InitEventRecord(void)
{
	BOOL bRc;
	uint32 dwSize;
	TFileInfo tFI;
	TFileRead tFR;
	tEventRecord *pEventRecord;
	
	if (EventData.byInit == 0)
	{
		bRc = TRUE;
		dwSize = sizeof(tEventRecord);
		pEventRecord = &EventData.EventRecord;
		if (FileGetInfo(Event_Record_File,&tFI))
		{
			if (tFI.FileLen == dwSize)
			{			
				tFR.iszName = Event_Record_File;
				tFR.idwOffset = 0;
				tFR.idwBufLen = dwSize;
				tFR.ipvBuf = pEventRecord;
				if (FileRead(&tFR) == 0)
				{
					if ((pEventRecord->dwImagicB==IMAGIC_B) && (pEventRecord->dwImagicE==IMAGIC_E))
						bRc = FALSE;
				}
			}
			else
				CreateFixed(Event_Record_File,dwSize);
		}
		
		if (bRc)
		{
			memset(pEventRecord,0,sizeof(tEventRecord));
			pEventRecord->dwImagicB = IMAGIC_B;
			pEventRecord->dwImagicE = IMAGIC_E;
			Trace("Init:%s Fail",Event_Record_File);
		}
		EventData.byInit = 0x5A;
	}
}

static BOOL EventMask(uint32 dwDI)
{
	uint8 byNo;
	uint8 byOffset;
	uint8 byFlag;

	if (LLBYTE(dwDI))
	{
		byNo = (uint8)(LLBYTE(dwDI)-1);
		byOffset = (uint8)(byNo/8);
		byFlag = (uint8)(1<<byNo%8);
		if (pGetPara()->EventMaskWord[byOffset]&byFlag)
			return TRUE;
	}
	return FALSE;
}

static void WriteEventData(uint16 mpno,uint32 dataid,uint32 frztime,uint8 *pBuf,uint16 wlen)
{
	DBC_INSERTRECORD_T dbIns;

	SET_DBC_InsertRecord_T(&dbIns,mpno,0x0E,dataid,frztime,pGetPara()->addr,wlen,pBuf);
	dataCenter_InsertRecord(&dbIns,NULL,0);	
}

void WriteEventRecord(uint32 dwTime,uint32 dwDI,uint8 bySta)
{
	uint8 byI;
	uint8 *pData;
	tLoseVolRecord *pLoseVolRecord;
	tLoseCurRecord *pLoseCurRecord;
	tBreakPhRecord *pBreakPhRecord;
	tCsgErd *pCsgErd;
	tEventHead *pEventHead;

	if ((dwDI==0xE2010004) || (dwDI==0xE2010005) || (dwDI==0xE2010006))
	{
		pLoseVolRecord = &EventData.EventRecord.LoseVolRecord[(LLBYTE(dwDI)+2)/PH_NUM];
		pLoseVolRecord->bySta = bySta;
		if (pLoseVolRecord->bySta == 0x5A)
		{
			pLoseVolRecord->dwSTime = dwTime;
			pLoseVolRecord->dwETime = 0xFFFFFFFF;
			
			for (byI=0;byI<pGetPara()->EvtLoseVolPara.link_DI_num;byI++)
			{
				GetEventLinkData(pGetPara()->EvtLoseVolPara.link_DI[byI],&pLoseVolRecord->CI[byI]);
				pLoseVolRecord->Inc[byI] = 0xFFFFFFFF;
			}
		}
		else
		{
			pLoseVolRecord->dwETime = dwTime;
			for (byI=0;byI<pGetPara()->EvtLoseVolPara.link_DI_num;byI++)
			{
				pLoseVolRecord->Inc[byI] = pLoseVolRecord->CI[byI];
				GetEventLinkData(pGetPara()->EvtLoseVolPara.link_DI[byI],&pLoseVolRecord->CI[byI]);
				pLoseVolRecord->Inc[byI] = (uint32)(pLoseVolRecord->CI[byI]-pLoseVolRecord->Inc[byI]);
			}
		}
	}
	else if ((dwDI==0xE2010007) || (dwDI==0xE2010008) || (dwDI==0xE2010009))
	{
		pLoseCurRecord = &EventData.EventRecord.LoseCurRecord[(LLBYTE(dwDI)+2)/PH_NUM];
		pLoseCurRecord->bySta = bySta;
		if (pLoseCurRecord->bySta == 0x5A)
		{
			pLoseCurRecord->dwSTime = dwTime;
			pLoseCurRecord->dwETime = 0xFFFFFFFF;
			
			for (byI=0;byI<pGetPara()->EvtLoseCurPara.link_DI_num;byI++)
			{
				GetEventLinkData(pGetPara()->EvtLoseCurPara.link_DI[byI],&pLoseCurRecord->CI[byI]);
				pLoseCurRecord->Inc[byI] = 0xFFFFFFFF;
			}
		}
		else
		{
			pLoseCurRecord->dwETime = dwTime;
			for (byI=0;byI<pGetPara()->EvtLoseCurPara.link_DI_num;byI++)
			{
				pLoseCurRecord->Inc[byI] = pLoseCurRecord->CI[byI];
				GetEventLinkData(pGetPara()->EvtLoseCurPara.link_DI[byI],&pLoseCurRecord->CI[byI]);
				pLoseCurRecord->Inc[byI] = (uint32)(pLoseCurRecord->CI[byI]-pLoseCurRecord->Inc[byI]);
			}
		}
	}
	else if ((dwDI==0xE201000B) || (dwDI==0xE201000C) || (dwDI==0xE201000D))
	{
		pBreakPhRecord = &EventData.EventRecord.BreakPhRecord[(LLBYTE(dwDI)+2)/PH_NUM];
		pBreakPhRecord->bySta = bySta;
		if (pBreakPhRecord->bySta == 0x5A)
		{
			pBreakPhRecord->dwSTime = dwTime;
			pBreakPhRecord->dwETime = 0xFFFFFFFF;
			
			for (byI=0;byI<pGetPara()->EvtBreakPhPara.link_DI_num;byI++)
			{
				GetEventLinkData(pGetPara()->EvtBreakPhPara.link_DI[byI],&pBreakPhRecord->CI[byI]);
				pBreakPhRecord->Inc[byI] = 0xFFFFFFFF;
			}
		}
		else
		{
			pBreakPhRecord->dwETime = dwTime;
			for (byI=0;byI<pGetPara()->EvtBreakPhPara.link_DI_num;byI++)
			{
				pBreakPhRecord->Inc[byI] = pBreakPhRecord->CI[byI];
				GetEventLinkData(pGetPara()->EvtBreakPhPara.link_DI[byI],&pBreakPhRecord->CI[byI]);
				pBreakPhRecord->Inc[byI] = (uint32)(pBreakPhRecord->CI[byI]-pBreakPhRecord->Inc[byI]);
			}
		}
	}
	
	if (EventMask(dwDI))
	{
		pData = (uint8 *)MemAlloc(512);
		if (pData)
		{
			pEventHead = (tEventHead *)pData;
			pEventHead->byEventNo = LLBYTE(dwDI);
			pEventHead->dwTime = dwTime;

			pCsgErd = (tCsgErd *)(pEventHead+1);
			switch(dwDI)
			{
			case 0xE2010002:
			case 0xE2010003:
				pEventHead->wMPNo = 0;
				pEventHead->byType = ERD2;
				pCsgErd->EvtErd_2.dwSTime = dwTime;
				WriteEventData(0,dwDI,dwTime,pData,(uint16)(sizeof(tEventHead)+sizeof(tEvtErd_2)));
				break;
			case 0xE2010004:													//A 相失压记录
			case 0xE2010005:													//B 相失压记录
			case 0xE2010006:													//C 相失压记录
				pLoseVolRecord = &EventData.EventRecord.LoseVolRecord[(LLBYTE(dwDI)+2)/PH_NUM];
				pEventHead->wMPNo = 0;
				pEventHead->byType = ERD3;				
				
				pCsgErd->EvtErd_3.dwSTime = pLoseVolRecord->dwSTime;
				pCsgErd->EvtErd_3.dwETime = pLoseVolRecord->dwETime;
				for (byI=0;byI<pGetPara()->EvtLoseVolPara.link_DI_num;byI++)
				{
					pCsgErd->EvtErd_3.Inc[byI] = pLoseVolRecord->Inc[byI];
				}
				WriteEventData(0,dwDI,dwTime,pData,(uint16)(sizeof(tEventHead)+sizeof(tEvtErd_3)));
				break;
			case 0xE2010007:													//A 相失流记录
			case 0xE2010008:													//B 相失流记录
			case 0xE2010009:													//C 相失流记录
				pLoseCurRecord = &EventData.EventRecord.LoseCurRecord[(LLBYTE(dwDI)+2)/PH_NUM];
				pEventHead->wMPNo = 0;
				pEventHead->byType = ERD3;
				
				pCsgErd->EvtErd_3.dwSTime = pLoseCurRecord->dwSTime;
				pCsgErd->EvtErd_3.dwETime = pLoseCurRecord->dwETime;
				for (byI=0;byI<pGetPara()->EvtLoseCurPara.link_DI_num;byI++)
				{
					pCsgErd->EvtErd_3.Inc[byI] = pLoseCurRecord->Inc[byI];
				}
				WriteEventData(0,dwDI,dwTime,pData,(uint16)(sizeof(tEventHead)+sizeof(tEvtErd_3)));
				break;
			case 0xE201000B:													//A 相失流记录
			case 0xE201000C:													//B 相失流记录
			case 0xE201000D:													//C 相失流记录
				pBreakPhRecord = &EventData.EventRecord.BreakPhRecord[(LLBYTE(dwDI)+2)/PH_NUM];
				pEventHead->wMPNo = 0;
				pEventHead->byType = ERD3;
				
				pCsgErd->EvtErd_3.dwSTime = pBreakPhRecord->dwSTime;
				pCsgErd->EvtErd_3.dwETime = pBreakPhRecord->dwETime;
				for (byI=0;byI<pGetPara()->EvtBreakPhPara.link_DI_num;byI++)
				{
					pCsgErd->EvtErd_3.Inc[byI] = pBreakPhRecord->Inc[byI];
				}
				WriteEventData(0,dwDI,dwTime,pData,(uint16)(sizeof(tEventHead)+sizeof(tEvtErd_3)));
				break;
			case 0xE201000F://电能清零
				pEventHead->wMPNo = 0;
				pEventHead->byType = ERD3;				
				
				pCsgErd->EvtErd_3.dwSTime = dwTime;
				pCsgErd->EvtErd_3.dwETime = 0xFFFFFFFF;
				WriteEventData(0,dwDI,dwTime,pData,(uint16)(sizeof(tEventHead)+sizeof(tEvtErd_3)));
				break;
			default:
				break;
			}
			MemFree(pData);
		}
	}
}

static void Load_Default_Event_Para_Lose_Vol(TMeterPara *pPara)
{
tEvtLoseVolPara *para = (tEvtLoseVolPara *)&pPara->EvtLoseVolPara;

	memset(para, 0x00, sizeof(tEvtLoseVolPara));
	para->link_DI[para->link_DI_num ++] = 0x00010000;
	para->link_DI[para->link_DI_num ++] = 0x00020000;
	para->link_DI[para->link_DI_num ++] = 0x00030000;
	para->link_DI[para->link_DI_num ++] = 0x00040000;
}

static void Load_Default_Event_Para_Lose_Cur(TMeterPara *pPara)
{
tEvtLoseCurPara *para = (tEvtLoseCurPara *)&pPara->EvtLoseCurPara;

	memset(para, 0x00, sizeof(tEvtLoseCurPara));
	para->link_DI[para->link_DI_num ++] = 0x00010000;
	para->link_DI[para->link_DI_num ++] = 0x00020000;
	para->link_DI[para->link_DI_num ++] = 0x00030000;
	para->link_DI[para->link_DI_num ++] = 0x00040000;
}

static void Load_Default_Event_Para_Break_Ph(TMeterPara *pPara)
{
tEvtBreakPhPara *para = (tEvtBreakPhPara *)&pPara->EvtBreakPhPara;

	memset(para, 0x00, sizeof(tEvtBreakPhPara));
	para->link_DI[para->link_DI_num ++] = 0x00010000;
	para->link_DI[para->link_DI_num ++] = 0x00020000;
	para->link_DI[para->link_DI_num ++] = 0x00030000;
	para->link_DI[para->link_DI_num ++] = 0x00040000;
}


void Load_Default_Event_Para(TMeterPara *pPara)
{
	memset(pPara->EventMaskWord,0x00,sizeof(pPara->EventMaskWord));

	Load_Default_Event_Para_Lose_Vol(pPara);

	Load_Default_Event_Para_Lose_Cur(pPara);

	Load_Default_Event_Para_Break_Ph(pPara);
}

void Sync_dbCenter_Event_Para_To_RAM(uint32 dwOad)
{
TMeterPara *pPara = pGetPara();
uint8 Buf[512];
DBC_READDATA_RESP_T *pNormal;
DBC_READDATA_T dbRd;
	
	pNormal = (DBC_READDATA_RESP_T *)Buf;
	if ((dwOad == 0xE0000152) || (dwOad == 0))
	{
		SET_DBC_ReadData_T(&dbRd,0,0x04,0xE0000152);
		if (dataCenter_ReadNormalData(&dbRd,Buf,sizeof(Buf)))
		{		
			if (pNormal->dataitem.datalen)
				memcpy(pPara->EventMaskWord,pNormal->dataitem.databuf,sizeof(pPara->EventMaskWord));
		}
	}
}