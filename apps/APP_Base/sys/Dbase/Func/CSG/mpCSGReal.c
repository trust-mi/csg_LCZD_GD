///////////////////////////////////////////////////////////////
//	文 件 名 : mpCSGReal.c
//	文件功能 : 南网实时数据处理
//	作    者 :
//	创建时间 : 2015年4月4日
//	项目名称 : VerManage
//	操作系统 :
//	备    注 :
//	历史记录 :
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "Sappmanager.h"
#include "csgFunc.h"
#include "appm.h"
#include <math.h>
#include "Sdnlink.h"

extern void csgWriteAlm(uint16 wMPNo,TCsgAlm *pAlm);
extern void csgWriteEvent(uint16 wMPNo,TCsgEvent *pEvent);
extern void csgWriteEvent_Update(uint16 wMPNo,TCsgEvent *pEvent);
extern BOOL JC_GetStaData(uint8 byType,uint8 byNo,uint8 *pData);
extern BOOL JC_GetVolFluc(uint32 dwNo,uint32 *pVal);
extern BOOL JC_GetVolFlick(uint8 byType,uint32 dwNo,uint32 *pVal);
extern BOOL JC_GetDiffStat(uint8 byNo,TDiffStat *pDiffStat);
extern uint8 get_jcsta_datatype(uint8 byNo);
extern uint16 dualchan_getMpno(uint8 index);
extern uint8 dualchan_result(uint8 index);
extern void write_soe(uint16 mpno,uint8 type,uint8 status);
extern uint16 Pn2DA(uint16 pn);

void mpCSGWriteAlmARD1(uint16 wMPNo,uint8 byAlmNo,uint8 byStatus)
{
TCsgAlm Alm;

	memset(&Alm,0,sizeof(TCsgAlm));
	Alm.Head.byStatus	= byStatus;
	Alm.Head.dwTime		= GetSec();
	Alm.Head.wMPNo		= wMPNo;
	Alm.Head.byType		= 1;
	Alm.Head.byAlmNo	= byAlmNo;
	csgWriteAlm(wMPNo,&Alm);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : mpCSGWriteAlmARD2
//	函数功能 : 更新告警类型2
//	处理过程 :
//	备    注 :
//	作    者 : jiangjy
//	时    间 : 2015年5月5日
//	返 回 值 : void
//	参数说明 : uint16 wMPNo,
//				uint8 byAlmNo
//              uint8 byStatus 00-恢复 01-发生
///////////////////////////////////////////////////////////////
static TCSGERD3Info sgERD3Info = {0};
void mpCSGWriteAlmARD2(uint16 wMPNo,uint8 byAlmNo,uint32 dwTime,uint8 byStatus)
{
TCsgAlm Alm;
uint8 byI;

#ifdef FUNC_DATASHARE
	if (byAlmNo == 0x33)
	{//掉电
		write_soe(wMPNo,0,0);
		write_soe(wMPNo,1,1);
	}
	if (byAlmNo == 0x34)
	{//上电
		write_soe(wMPNo,0,1);
		write_soe(wMPNo,1,0);
	}
#endif
	memset(&Alm,0,sizeof(TCsgAlm));
	Alm.Head.byStatus	= byStatus;
	Alm.Head.dwTime		= dwTime;
	Alm.Head.wMPNo		= wMPNo;
	Alm.Head.byType		= 2;
	Alm.Head.byAlmNo	= byAlmNo;
	for(byI=0;byI<4;byI++)
	{
		if(!mpReadCI(wMPNo,5*byI,&Alm.Ard.Ard2.DD[byI]))
			Alm.Ard.Ard2.DD[byI]	= 0xFFFFFFFF;
	}
	for(byI=0;byI<18;byI++)
	{
		if(!mpReadAI(wMPNo,byI,&Alm.Ard.Ard2.YC[byI]))
			Alm.Ard.Ard2.YC[byI]	= 0xFFFFFFFF;
	}

	if(byStatus == 0x00)												//以下恢复事件不上报
	{
		switch (byAlmNo)
		{
		case 0x0D:														//潮流反向
		case 0x13:														//失压
		case 0x16:														//失流
			break;
		default:
			csgWriteAlm(wMPNo,&Alm);
			break;
		}
	}
	else
		csgWriteAlm(wMPNo,&Alm);

	if(byAlmNo == 0x34)
	{//生成事件
		uint32 dwCurTime = GetSec();
		TCsgEvent tmpEvent;

		memset(&tmpEvent,0xff,sizeof(TCsgEvent));
		tmpEvent.dwTime = dwCurTime;
		tmpEvent.byType = 4;
		tmpEvent.byEventNo = 0x0A;
		tmpEvent.wMPNo	= 0;
		tmpEvent.ERD.ERD4.dwStopTime	= pGetSysData()->dwStopTime;
		tmpEvent.ERD.ERD4.dwUpTime		= dwTime ;
		csgWriteEvent(wMPNo,&tmpEvent);
	}
	if (byAlmNo == 0x01)
	{
	uint32 dwData[6] = {0};
	uint32 dwCurTime = GetSec();

		if (1 == byStatus)
		{//发生未恢复
			sgERD3Info.dwTStart = dwCurTime;
			for (byI = 0; byI < 4; byI++)
			{
				mpReadCI(wMPNo,5*byI,&sgERD3Info.dwDDInc[byI]);
			}
			dwData[0] = dwCurTime;
			memset(&dwData[1],0xff,5*sizeof(uint32));
#if((MUSER == MAR_YUN_NAN) && (APP_SEL == APP_FK))
#else
			{
				mpCSGWriteERD3(0x15,wMPNo,dwData);
			}
#endif
		}
		else if (0 == byStatus)
		{ //写入记录过的时间
			dwData[0] = sgERD3Info.dwTStart;
			dwData[1] = dwCurTime;
			for (byI = 0; byI < 4; byI++)
			{
				mpReadCI(wMPNo,5*byI,&dwData[byI+2]);
				dwData[byI+2] = dwData[byI+2] - sgERD3Info.dwDDInc[byI];
			}
			mpCSGWriteERD3(0x15,wMPNo,dwData);
		}
	}
}

void mpCSGWriteAlmARD2EX(uint16 wMPNo,uint8 byAlmNo,uint32 *pdwData,uint8 byStatus)
{
TCsgAlm Alm;
uint8 byI;

	memset(&Alm,0,sizeof(TCsgAlm));
	Alm.Head.byStatus	= byStatus;
	Alm.Head.dwTime		= pdwData[0];
	Alm.Head.wMPNo		= wMPNo;
	Alm.Head.byType		= 2;
	Alm.Head.byAlmNo	= byAlmNo;
	for(byI=1;byI<=4;byI++)
	{
		Alm.Ard.Ard2.DD[byI-1]	= pdwData[byI];
	}
	for(byI=0;byI<18;byI++)
	{
		Alm.Ard.Ard2.YC[byI]	= pdwData[byI+5];
	}
	csgWriteAlm(wMPNo,&Alm);
}

void mpCSGWriteAlmARD14(uint16 wMPNo,uint8 byAlmNo,uint32 dwTime,uint8 byStatus)
{
TCsgAlm Alm;
uint8 byI;
uint16 nTHD;

	memset(&Alm,0xFF,sizeof(TCsgAlm));
	Alm.Head.byStatus	= byStatus;
	Alm.Head.dwTime		= dwTime;
	Alm.Head.wMPNo		= wMPNo;
	Alm.Head.byType		= 14;
	Alm.Head.byAlmNo	= byAlmNo;
	for(byI = 0; byI < 3; byI++)
	{
		if(mpReadXB(0,byI,&nTHD))
			Alm.Ard.Ard14.VXB[byI] = nTHD;
		else
			Alm.Ard.Ard14.VXB[byI] = 0xFFFFFFFF;
		if(mpReadXB(0,byI+3,&nTHD))
			Alm.Ard.Ard14.IXB[byI] = nTHD;
		else
			Alm.Ard.Ard14.IXB[byI] = 0xFFFFFFFF;

	}
	csgWriteAlm(wMPNo,&Alm);

}
///////////////////////////////////////////////////////////////
//	函 数 名 : mpCSGWriteCtrlEvent
//	函数功能 : 控制事件记录
//	处理过程 :
//	备    注 :
//	作    者 : 游博杰
//	时    间 : 2015年7月14日
//	返 回 值 : void
//	参数说明 : uint8 byType(控制事件类型),uint16 wMPNo(对应测量点号)
///////////////////////////////////////////////////////////////
void mpCSGWriteCtrlEvent(uint16 wMPNo,uint8 byType)
{
TCsgEvent tmpEvent;
uint8 byI;

	tmpEvent.byType = 6;
	tmpEvent.byEventNo = 0x0E;
	tmpEvent.dwTime = GetSec();
	tmpEvent.wMPNo = wMPNo;
	tmpEvent.ERD.ERD6.byCtrlType = (uint8)(byType+1);
	tmpEvent.ERD.ERD6.dwTime = GetSec();
	for (byI = 0; byI < 2; byI++)
	{
		if(!mpReadCI(wMPNo,byI*5,&tmpEvent.ERD.ERD6.DD[byI]))
		{
			tmpEvent.ERD.ERD6.DD[byI] = 0xFFFFFFFF;
		}
	}
	csgWriteEvent(wMPNo,&tmpEvent);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : mpCSGWriteERD3
//	函数功能 : 写ER3事件
//	处理过程 :
//	备    注 :
//	作    者 : YBJ
//	时    间 : 2015年7月14日
//	返 回 值 : void
//	参数说明 : byEventNo:事件的类号（具体参考规约）wMPNo:测量点号
//			   pData 下标0 - 5 为开始时间到组合无功电能增量(参考规约)
///////////////////////////////////////////////////////////////
void mpCSGWriteERD3(uint8 byEventNo,uint16 wMPNo,uint32 *pData)
{
TCsgEvent tmpEvent;
uint8 byI;

	CHECKPTR0(pData);
	if (pData[1] == 0)
	{
		for (byI = 1; byI < 6 ; byI++)
		{
			pData[byI] = 0xFFFFFFFF;
		}
	}
	tmpEvent.byType = 3;
	tmpEvent.byEventNo = byEventNo;
	tmpEvent.dwTime = GetSec();
	tmpEvent.wMPNo = wMPNo;
	tmpEvent.ERD.ERD3.dwETime = pData[1];
	tmpEvent.ERD.ERD3.dwSTime = pData[0];

	for (byI = 0; byI < 4; byI++)
	{
		tmpEvent.ERD.ERD3.DD[byI] = pData[2+byI];
	}

	csgWriteEvent(wMPNo,&tmpEvent);
}

void mpCSGWriteERD2(uint8 byEventNo,uint16 wMPNo,uint32 dwData)
{
TCsgEvent tmpEvent;

	tmpEvent.byType = 2;
	tmpEvent.byEventNo = byEventNo;
	tmpEvent.dwTime = GetSec();
	tmpEvent.wMPNo = wMPNo;
	tmpEvent.ERD.ERD2.dwTime  = dwData;
	csgWriteEvent(wMPNo,&tmpEvent);
}

void mpCSGWriteERD4(uint8 byEventNo,uint16 wMPNo,uint32 dwstoptime, uint32 dwuptime)
{
	TCsgEvent tmpEvent;
	
	tmpEvent.byType = 4;//这个类型怎么定义
	tmpEvent.byEventNo = byEventNo;
	tmpEvent.dwTime = GetSec();
	tmpEvent.wMPNo = wMPNo;
	tmpEvent.ERD.ERD4.dwStopTime = dwstoptime;
	tmpEvent.ERD.ERD4.dwUpTime = dwuptime;
	csgWriteEvent(wMPNo,&tmpEvent);
}

void mpCSGWriteERD1(void *pInfo)
{
TCsgEvent Event;
TLastProgInfo *p = (TLastProgInfo *)pInfo;
uint16 comType=4;//TODO

	Event.byType = 0x01;
	Event.byEventNo = 0x01;
	Event.dwTime = GetSec();
	Event.wMPNo = p->wMPNo ;
	Event.ERD.ERD1.dwTime = p->dwTime;
	Event.ERD.ERD1.byDINum = p->byDICount;
	Event.ERD.ERD1.byBufLen = p->byCurSize;
//	sys_CSGComParaRead(BIT0,&comType); //TODO
	Event.ERD.ERD1.byComType = (uint8)comType;
	//拷贝N个编程标志
	memcpy(Event.ERD.ERD1.dwDI,p->DISets,p->byDICount*sizeof(uint32));
	memcpy(Event.ERD.ERD1.Buf,p->buf,p->byCurSize);

	csgWriteEvent(Event.wMPNo,&Event);
}

void mpCSGWriteERD7(uint8 byEventNo,uint32 dwTime,uint8 *pw,uint8 msa)
{
	TCsgEvent tmpEvent;
	
	tmpEvent.byType = 7;
	tmpEvent.byEventNo = byEventNo;
	tmpEvent.dwTime = GetSec();
	tmpEvent.wMPNo = 0;
	tmpEvent.ERD.ERD7.dwTime  = dwTime;
	tmpEvent.ERD.ERD7.msa = msa;
	memcpy(tmpEvent.ERD.ERD7.pw,pw,16);
	csgWriteEvent(0,&tmpEvent);
}

void mpCSGWriteERD10(uint8 byEventNo,uint16 wMPNo,uint32 *pData)
{
	TCsgEvent tmpEvent;
	uint8 byI;

	CHECKPTR0(pData);
	if (pData[1] == 0)
	{
		for (byI = 0; byI < 2 ; byI++)
		{
			pData[byI+4] = 0xFFFFFFFF;
		}
	}
	tmpEvent.byType = 3;
	tmpEvent.byEventNo = byEventNo;
	tmpEvent.dwTime = GetSec();
	tmpEvent.wMPNo = wMPNo;
	tmpEvent.ERD.ERD10.dwETime = pData[1];
	tmpEvent.ERD.ERD10.dwSTime = pData[0];

	for (byI = 0; byI < 4; byI++)
	{
		tmpEvent.ERD.ERD10.DD[byI] = pData[2+byI];
	}

	csgWriteEvent(wMPNo,&tmpEvent);
}

void mpCSGWriteERD13(uint8 byEventNo,uint16 wMPNo,uint32 dwData)
{
	TCsgEvent tmpEvent;

	tmpEvent.byType = 13;
	tmpEvent.byEventNo = byEventNo;
	tmpEvent.dwTime = GetSec();
	tmpEvent.wMPNo = wMPNo;
	tmpEvent.ERD.ERD13.dwTime = dwData;

	csgWriteEvent(wMPNo,&tmpEvent);
}

void mpCSGWriteERD9CaliTime(uint16 wMPNo,uint32 dwTime)
{
TCsgEvent tmpEvent;
uint8 byI;

	tmpEvent.byType = 9;
	tmpEvent.byEventNo = 0x10;
	tmpEvent.dwTime = GetSec();
	tmpEvent.wMPNo = wMPNo;
	tmpEvent.ERD.ERD9.dwTime = dwTime;

	for (byI = 0; byI < 2; byI++)
	{
		if(!mpReadCI(wMPNo,byI*5,&tmpEvent.ERD.ERD9.DD[byI]))
		{
			tmpEvent.ERD.ERD9.DD[byI] = 0xFFFFFFFF;
		}
	}
	csgWriteEvent(wMPNo,&tmpEvent);
}

void mpCSGWriteERD14(uint8 byEventNo,uint8 type)
{
	TCsgEvent tmpEvent;
	
	memset(&tmpEvent,0,sizeof(TCsgEvent));
	tmpEvent.byType = 14;
	tmpEvent.byEventNo = byEventNo;
	tmpEvent.dwTime = GetSec();
	tmpEvent.wMPNo = 0;
	tmpEvent.ERD.ERD14.type=type;
	tmpEvent.ERD.ERD14.dwTime = GetSec();
	csgWriteEvent(0,&tmpEvent);
}

void mpCSGWriteERD15(uint8 byEventNo,uint8 slot,HPARA hBefore,HPARA hAfter)
{
	TCsgEvent tmpEvent;
	
	CHECKPTR0(hBefore);
	CHECKPTR0(hAfter);
	tmpEvent.byType = 15;
	tmpEvent.byEventNo = byEventNo;
	tmpEvent.dwTime = GetSec();
	tmpEvent.wMPNo = 0;
	tmpEvent.ERD.ERD15.dwTime = GetSec();
	tmpEvent.ERD.ERD15.slot=slot;
	memcpy(&tmpEvent.ERD.ERD15.before,hBefore,sizeof(tmpEvent.ERD.ERD15.before));
	memcpy(&tmpEvent.ERD.ERD15.after,hAfter,sizeof(tmpEvent.ERD.ERD15.after));
	csgWriteEvent(0,&tmpEvent);
}

#ifdef FUNC_NEW_BD
void mpCSGWriteERD16(uint8 byEventNo,uint16 wMPNo)
{
	TCsgEvent tmpEvent;
	
	tmpEvent.byType = 16;
	tmpEvent.byEventNo = byEventNo;
	tmpEvent.dwTime = GetSec();
	tmpEvent.wMPNo = wMPNo;
	tmpEvent.ERD.ERD16.dwTime = GetSec();
	
	csgWriteEvent(wMPNo,&tmpEvent);
}

void mpCSGWriteERD17(uint8 byEventNo,uint16 wMPNo,uint32 dwStime,uint32 dwEtime)
{
	TCsgEvent tmpEvent;

	tmpEvent.byType = 17;
	tmpEvent.byEventNo = byEventNo;
	tmpEvent.dwTime = dwStime;
	tmpEvent.wMPNo = wMPNo;
	tmpEvent.ERD.ERD17.dwSTime = dwStime;
	if (dwEtime == 0)
	{
		tmpEvent.ERD.ERD17.dwETime = 0xFFFFFFFF;
		csgWriteEvent(wMPNo,&tmpEvent);
	}
	else
	{
		tmpEvent.ERD.ERD17.dwETime = dwEtime;
		csgWriteEvent_Update(wMPNo,&tmpEvent);
	}
}
#endif

void mpCSGWriteERD18(uint8 byEventNo,uint16 wMPNo,uint8 mode,uint32 di,uint8 result,uint16 *pwData)
{
	TCsgEvent tmpEvent;
	
	CHECKPTR0(pwData);
	memset(&tmpEvent,0,sizeof(tmpEvent));
	tmpEvent.byType = 18;
	tmpEvent.byEventNo = byEventNo;
	tmpEvent.dwTime = GetSec();
	tmpEvent.wMPNo = wMPNo;
	tmpEvent.ERD.ERD18.dwTime = GetSec();
	tmpEvent.ERD.ERD18.mode = mode;
	tmpEvent.ERD.ERD18.di = di;
	tmpEvent.ERD.ERD18.result = result;
	if(LLBYTE(di) == 0xFF)
	{
		memcpy(&tmpEvent.ERD.ERD18.actPwrPct,pwData,sizeof(tmpEvent.ERD.ERD18.actPwrPct));
	}
	else
	{
		uint8 i = LLBYTE(di);
		if (i >= 1 && i <= 12)
		{
			memset(&tmpEvent.ERD.ERD18.actPwrPct,0,sizeof(tmpEvent.ERD.ERD18.actPwrPct));
			memcpy(&tmpEvent.ERD.ERD18.actPwrPct[i-1],pwData,sizeof(tmpEvent.ERD.ERD18.actPwrPct[i-1]));
		}
	}
	
	csgWriteEvent(wMPNo,&tmpEvent);
}

void mpCSGWriteAlmARD3(uint16 wMPNo,uint8 byAlmNo,uint32 dwDDNo,uint32 dwNewDD)
{
TCsgAlm Alm;
uint8 byI;

	memset(&Alm,0,sizeof(TCsgAlm));
	Alm.Head.byStatus	= 1;
	Alm.Head.dwTime		= GetSec();
	Alm.Head.wMPNo		= wMPNo;
	Alm.Head.byType		= 3;
	Alm.Head.byAlmNo	= byAlmNo;
	for(byI=0;byI<4;byI++)
	{
		if(!mpReadCI(wMPNo,5*byI,&Alm.Ard.Ard3.DDbef[byI]))
			Alm.Ard.Ard3.DDbef[byI]	= 0xFFFFFFFF;
		Alm.Ard.Ard3.DDaft[byI]		= Alm.Ard.Ard3.DDbef[byI];
	}
	Alm.Ard.Ard3.DDaft[dwDDNo/5]	= dwNewDD;
	for(byI=0;byI<14;byI++)
	{
		if(!mpReadAI(wMPNo,byI,&Alm.Ard.Ard3.YCbef[byI]))
			Alm.Ard.Ard3.YCbef[byI]	= 0xFFFFFFFF;
		Alm.Ard.Ard3.YCaft[byI]	= Alm.Ard.Ard3.YCbef[byI];
	}

	csgWriteAlm(wMPNo,&Alm);
}

void mpCSGWriteAlmARD3Ex(uint16 wMPNo,uint8 byAlmNo,uint8 byStatus)
{
TCsgAlm Alm;
uint8 byI;

	memset(&Alm,0,sizeof(TCsgAlm));
	Alm.Head.byStatus	= byStatus;
	Alm.Head.dwTime		= GetSec();
	Alm.Head.wMPNo		= wMPNo;
	Alm.Head.byType		= 3;
	Alm.Head.byAlmNo	= byAlmNo;
	for(byI=0;byI<4;byI++)
	{
		if(!mpReadCI(wMPNo,5*byI,&Alm.Ard.Ard3.DDbef[byI]))
			Alm.Ard.Ard3.DDbef[byI]	= 0xFFFFFFFF;
		Alm.Ard.Ard3.DDaft[byI]		= Alm.Ard.Ard3.DDbef[byI];
	}
	for(byI=0;byI<14;byI++)
	{
		if(!mpReadAI(wMPNo,byI,&Alm.Ard.Ard3.YCbef[byI]))
			Alm.Ard.Ard3.YCbef[byI]	= 0xFFFFFFFF;
		Alm.Ard.Ard3.YCaft[byI]	= Alm.Ard.Ard3.YCbef[byI];
	}
	csgWriteAlm(wMPNo,&Alm);
}

void mpCSGWriteAlmARD5(uint16 wMPNo,uint8 byAlmNo,uint16 *pwData)
{
TCsgAlm Alm;
uint8 byI;

	memset(&Alm,0,sizeof(TCsgAlm));
	Alm.Head.byStatus	= 1;
	Alm.Head.dwTime		= GetSec();
	Alm.Head.wMPNo		= wMPNo;
	Alm.Head.byType		= 5;
	Alm.Head.byAlmNo	= 0x38;
	for(byI=0;byI<4;byI++)
		mpReadCI(wMPNo,byI*5,&Alm.Ard.Ard5.DD[byI]);
	Alm.Ard.Ard5.PTbef	= pwData[0];
	Alm.Ard.Ard5.CTbef	= pwData[1];
	Alm.Ard.Ard5.PTaft	= pwData[2];
	Alm.Ard.Ard5.CTaft	= pwData[3];
	csgWriteAlm(wMPNo,&Alm);
}

void mpCSGWriteAlmARD6(uint16 wMPNo,uint8 byAlmNo,uint32 *pdwData)
{
TCsgAlm Alm;
uint8 byI;

	memset(&Alm,0,sizeof(TCsgAlm));
	Alm.Head.byStatus	= 1;
	Alm.Head.dwTime		= GetSec();
	Alm.Head.wMPNo		= wMPNo;
	Alm.Head.byType		= 6;
	Alm.Head.byAlmNo	= 0x37;
	for(byI=0;byI<4;byI++)
		mpReadCI(wMPNo,byI*5,&Alm.Ard.Ard6.DD[byI]);
	Alm.Ard.Ard6.AConstbef	= pdwData[0];
	Alm.Ard.Ard6.RConstbef	= pdwData[1];
	Alm.Ard.Ard6.AConstaft	= pdwData[2];
	Alm.Ard.Ard6.RConstaft	= pdwData[3];
	csgWriteAlm(wMPNo,&Alm);
}

void mpCSGWriteAlmARD7(uint16 wMPNo,uint8 byAlmNo)
{
TCsgAlm Alm;
TCsgEvent Event;
TXL XL;
uint8 byI;

	memset(&Alm,0,sizeof(TCsgAlm));
	memset(&Event,0,sizeof(TCsgEvent));
	Alm.Head.byStatus	= 1;
	Alm.Head.dwTime		= GetSec();
	Alm.Head.wMPNo		= wMPNo;
	Alm.Head.byType		= 7;
	Alm.Head.byAlmNo	= 0x31;
	for(byI=0;byI<4;byI++)
	{
		mpReadCI(wMPNo,byI*5,&Alm.Ard.Ard7.DD[byI]);
		mpReadXL(wMPNo,byI*5,&XL);
		Alm.Ard.Ard7.XL[byI].dwTime	= Time2Sec(&XL.Time);
		Alm.Ard.Ard7.XL[byI].dwValue= XL.dwValue;
	}
	csgWriteAlm(wMPNo,&Alm);
	Event.byType = 0x02;
	Event.byEventNo = 0x03;
	Event.dwTime = Alm.Head.dwTime;
	Event.wMPNo = wMPNo;
	Event.ERD.ERD2.dwTime = Event.dwTime;
	csgWriteEvent(wMPNo,&Event);
}

void mpCSGWriteAlmARD9(uint8 status,uint8 almNo,uint32 almTime,uint32 valid,uint32 oldStatus,uint32 nowStatus)
{
	TCsgAlm Alm;

	memset(&Alm,0,sizeof(TCsgAlm));
	Alm.Head.byStatus	= status;//台体测试必须为1//(uint8)(!(p->yxInfo.sysShakeSta & flag));
	Alm.Head.dwTime		= almTime;
	Alm.Head.wMPNo		= 0;
	Alm.Head.byType		= 9;
	Alm.Head.byAlmNo	= almNo;
	Alm.Ard.Ard9.valid		= valid;
	Alm.Ard.Ard9.dwOldYX	= oldStatus;
	Alm.Ard.Ard9.dwNewStatus= nowStatus;
	csgWriteAlm(0,&Alm);
}

void mpCSGWriteAlmARD10(uint16 wMPNo,uint8 byAlmNo,uint32 dwData)
{
TCsgAlm Alm;

	memset(&Alm,0,sizeof(TCsgAlm));
	Alm.Head.byStatus	= 1;
	Alm.Head.dwTime		= GetSec();
	Alm.Head.wMPNo		= wMPNo;
	Alm.Head.byType		= 10;
	Alm.Head.byAlmNo	= byAlmNo;
	Alm.Ard.Ard10.dwMonFlow	= dwData;
	csgWriteAlm(wMPNo,&Alm);
}
///////////////////////////////////////////////////////////////
//	函 数 名 : 11类告警
//	函数功能 : 电能表时间超差判断
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 : 2015年5月5日
//	返 回 值 : void
//	参数说明 : uint16 wMPNo 测量点号
//	uint8 byAlmNo	告警代号
//	uint8 byStatus	告警状态 发生or恢复
//	uint8 byFlag	电能表事件数据内容有效标志 0 无效 1有效
//	uint16 wNum		电能表事件次数
//	uint32 *pData	电能表事件数据内容
///////////////////////////////////////////////////////////////
void mpCSGWriteAlmARD11(uint16 wMPNo,uint8 byAlmNo,uint8 byStatus,uint8 byFlag,uint32 dwNum,uint32 *pData)
{
TCsgAlm Alm;
uint8 byI,No[]={0,5,20,25,30,35};

	memset(&Alm,0,sizeof(TCsgAlm));
	Alm.Head.byStatus	= byStatus;
	Alm.Head.dwTime		= GetSec();
	Alm.Head.wMPNo		= wMPNo;
	Alm.Head.byType		= 11;
	Alm.Head.byAlmNo	= byAlmNo;
	Alm.Ard.Ard11.dwNum	= dwNum;
	if(byFlag == 0)
	{
		for(byI=0;byI<6;byI++)
		{
			mpReadCI(wMPNo,No[byI],&Alm.Ard.Ard11.DDbef[byI]);
			Alm.Ard.Ard11.DDaft[byI]	= Alm.Ard.Ard11.DDbef[byI];
		}
	}
	else
	{
		for(byI=0;byI<6;byI++)
		{
			Alm.Ard.Ard11.DDaft[byI] = pData[6+byI];
			Alm.Ard.Ard11.DDbef[byI] = pData[byI];
		}
	}
	csgWriteAlm(wMPNo,&Alm);
}

void mpCSGWriteAlmARD12(uint16 wMPNo,uint8 byAlmNo)
{
TCsgAlm Alm;
uint32 dwTmp;

	memset(&Alm,0,sizeof(TCsgAlm));
	Alm.Head.dwTime		= GetSec();
	Alm.Head.wMPNo		= wMPNo;
	Alm.Head.byType		= 12;
	Alm.Head.byAlmNo	= byAlmNo;
	if(mpReadMeterData(wMPNo,12,&dwTmp))
		Alm.Ard.Ard12.wStatus	= (uint16)dwTmp;
	else
		Alm.Ard.Ard12.wStatus	= 0xFFFF;
#if(TRUE)
	Alm.Head.byStatus	= 1;
#else
	if(dwTmp & BIT4)
		Alm.Head.byStatus	= 1;
	else
		Alm.Head.byStatus	= 0;
#endif
	csgWriteAlm(wMPNo,&Alm);
}

void mpCSGWriteAlmARD18(uint16 wMPNo,uint8 byAlmNo,uint32 count)
{
	TCsgAlm Alm;

	memset(&Alm,0,sizeof(TCsgAlm));
	Alm.Head.dwTime		= GetSec();
	Alm.Head.wMPNo		= wMPNo;
	Alm.Head.byType		= 18;
	Alm.Head.byAlmNo	= byAlmNo;
	Alm.Ard.Ard18.dwNum = count;
	Alm.Head.byStatus	= 1;
	csgWriteAlm(wMPNo,&Alm);
}

void mpCSGWriteAlmARD21(uint16 wMPNo,uint8 byAlmNo,const uint8 MPFlag[],uint8 bySize,uint8 byStatus)
{
TCsgAlm Alm;

	memset(&Alm,0,sizeof(TCsgAlm));
	Alm.Head.dwTime		= GetSec();
	Alm.Head.wMPNo		= wMPNo;
	Alm.Head.byType		= 21;
	Alm.Head.byAlmNo	= byAlmNo;
	Alm.Head.byStatus	= byStatus;

	Alm.Ard.Ard21.wStartNo = 0;
	memcpy(Alm.Ard.Ard21.MPFlag,MPFlag,bySize);
	csgWriteAlm(wMPNo,&Alm);
}

void mpCSGWriteAlmARD23(uint16 wMPNo,uint8 byAlmNo,uint8 *buf,uint8 bySize)
{
	TCsgAlm Alm;

	memset(&Alm,0,sizeof(TCsgAlm));
	Alm.Head.dwTime		= GetSec();
	Alm.Head.wMPNo		= wMPNo;
	Alm.Head.byType		= 23;
	Alm.Head.byAlmNo	= byAlmNo;
	Alm.Head.byStatus	= 1;

	memcpy(Alm.Ard.Ard23.buf,buf,bySize);
	csgWriteAlm(wMPNo,&Alm);
}

void mpCSGWriteAlmARD27(uint16 wMPNo,uint8 byAlmNo,const char *szIMEI,uint8 imeiLen,const char *szICCID,uint8 iccidLen,uint8 byStatus)
{
TCsgAlm Alm;

	memset(&Alm,0,sizeof(TCsgAlm));
	Alm.Head.dwTime		= GetSec();
	Alm.Head.wMPNo		= wMPNo;
	Alm.Head.byType		= 27;
	Alm.Head.byAlmNo	= byAlmNo;
	Alm.Head.byStatus	= byStatus;

	memcpy(Alm.Ard.Ard27.szIMEI,szIMEI,min(imeiLen,sizeof(Alm.Ard.Ard27.szIMEI)));
	memcpy(Alm.Ard.Ard27.szICCID,szICCID,min(iccidLen,sizeof(Alm.Ard.Ard27.szICCID)));
	csgWriteAlm(wMPNo,&Alm);
}

void mpCSGWriteAlmARD28(uint16 wMPNo,uint8 byAlmNo,const char *szMD5,uint8 byStatus)
{
	TCsgAlm Alm;

	memset(&Alm,0,sizeof(TCsgAlm));
	Alm.Head.dwTime		= GetSec();
	Alm.Head.wMPNo		= wMPNo;
	Alm.Head.byType		= 28;
	Alm.Head.byAlmNo	= byAlmNo;
	Alm.Head.byStatus	= byStatus;

	memcpy(Alm.Ard.Ard28.szMD5,szMD5,16);
	csgWriteAlm(wMPNo,&Alm);
}

void mpCSGWriteAlmARD29(uint16 wMPNo,uint8 byAlmNo,uint8 ErrNo,uint8 byStatus)
{
	TCsgAlm Alm;

	memset(&Alm,0,sizeof(TCsgAlm));
	Alm.Head.dwTime		= GetSec();
	Alm.Head.wMPNo		= wMPNo;
	Alm.Head.byType		= 29;
	Alm.Head.byAlmNo	= byAlmNo;
	Alm.Head.byStatus	= byStatus;

	Alm.Ard.Ard29.ErrNo = ErrNo;
	csgWriteAlm(wMPNo,&Alm);
}

void mpCSGWriteAlmARD30(uint16 wMPNo,uint8 byAlmNo,uint8 byStatus,uint8 *pInfo)
{
	TCsgAlm Alm;

	memset(&Alm,0,sizeof(TCsgAlm));
	Alm.Head.dwTime		= GetSec();
	Alm.Head.wMPNo		= wMPNo;
	Alm.Head.byType		= 30;
	Alm.Head.byAlmNo	= byAlmNo;
	Alm.Head.byStatus	= byStatus;

	memcpy(Alm.Ard.Ard30.moduleInfo[0].szFac,pInfo,sizeof(Alm.Ard.Ard30));
	csgWriteAlm(wMPNo,&Alm);
}

#ifdef FUNC_CURDROP
void mpCSGWriteAlmARD33(uint16 wMPNo,uint8 byAlmNo,uint8 flag, int32 lastdata[6],int32 data[6])
{
	TCsgAlm Alm;
	uint8 i = 0;
	
	memset(&Alm,0,sizeof(TCsgAlm));
	Alm.Head.dwTime		= GetSec();
	Alm.Head.wMPNo		= wMPNo;
	Alm.Head.byType		= 33;
	Alm.Head.byAlmNo	= byAlmNo;
	Alm.Head.byStatus	= 1;
	
	Alm.Ard.Ard33.flag = flag;
	for (i = 0;i < 12; i++)
	{
		if (i < 6)
			Alm.Ard.Ard33.data[i] = lastdata[i];
		else
			Alm.Ard.Ard33.data[i] = data[i-6];
	}
	csgWriteAlm(wMPNo,&Alm);
}
#else
void mpCSGWriteAlmARD33(uint16 wMPNo,uint8 byAlmNo,uint8 byStatus,uint16 wVal,uint8 install)
{
	TCsgAlm Alm;
	
	memset(&Alm,0,sizeof(TCsgAlm));
	Alm.Head.dwTime		= GetSec();
	Alm.Head.wMPNo		= wMPNo;
	Alm.Head.byType		= 33;
	Alm.Head.byAlmNo	= byAlmNo;
	Alm.Head.byStatus	= byStatus;
	
	Alm.Ard.Ard33.wVal = wVal;
	Alm.Ard.Ard33.byInstall = install;
	csgWriteAlm(wMPNo,&Alm);
}
#endif

void mpCSGWriteAlmARD36(uint16 wMPNo,uint8 byAlmNo,uint8 *byMAC)
{
TCsgAlm Alm;
uint8 byAddr[6];
CSG_METER_T *p_mp=pGetMeter(wMPNo);

    CHECKPTR0(p_mp);
	memset(&Alm,0,sizeof(TCsgAlm));
	Alm.Head.dwTime		= GetSec();
	Alm.Head.wMPNo		= wMPNo;
	Alm.Head.byType		= 36;
	Alm.Head.byAlmNo	= byAlmNo;
	Alm.Head.byStatus	= 1;

	Alm.Ard.Ard36.wMPNum = wMPNo;
	memcpy(&byAddr[0],p_mp->cfg.basic.addr.szaddr,6);
	memcpy(Alm.Ard.Ard36.byAddr,byAddr,sizeof(Alm.Ard.Ard36.byAddr));
	memcpy(Alm.Ard.Ard36.byMAC,byMAC,sizeof(Alm.Ard.Ard36.byMAC));
	csgWriteAlm(wMPNo,&Alm);
}

void mpCSGWriteAlmARD37(uint8 byAlmNo)
{
	CSG_METER_T *p;
	TCsgAlm Alm;
	uint16 mpno;
	uint8 i;
	
	memset(&Alm,0,sizeof(TCsgAlm));
	Alm.Head.dwTime		= GetSec();
	Alm.Head.wMPNo		= 0;
	Alm.Head.byType		= 37;
	Alm.Head.byAlmNo	= byAlmNo;
	Alm.Head.byStatus	= 1;
	
	for (i=0;i<12;i++)
	{
		mpno = dualchan_getMpno(i);
		if(0xFFFF != mpno)
		{
			p=pGetMeter(mpno);
			if(NULL == p)
				continue;
			Alm.Ard.Ard37.info[i].mpno = mpno;
			memcpy(Alm.Ard.Ard37.info[i].addr,p->cfg.basic.addr.szaddr,6);
			Alm.Ard.Ard37.info[i].status  =dualchan_result(i);
		}
	}
	csgWriteAlm(0,&Alm);
}

void mpCSGWriteAlmARD38(uint16 mpno,uint8 byAlmNo,int32 *value)
{
	TCsgAlm Alm;
	uint8 i;
	
	memset(&Alm,0,sizeof(TCsgAlm));
	Alm.Head.dwTime		= GetSec();
	Alm.Head.wMPNo		= 0;
	Alm.Head.byType		= 38;
	Alm.Head.byAlmNo	= byAlmNo;
	Alm.Head.byStatus	= 1;
	
	for (i=0;i<4;i++)
	{
		mpReadAI(mpno,6+i,&Alm.Ard.Ard38.YCbef[i]);
		if(value)
			Alm.Ard.Ard38.YCaft[i] = value[i];
		else
			Alm.Ard.Ard38.YCaft[i] = 0;
	}
	csgWriteAlm(mpno,&Alm);
}

void mpCSGWriteAlmARD39(uint8 byAlmNo,BOOL bOn,uint16 tem,uint16 cpuRate,uint16 mem,uint16 flash,uint32 memUse,uint32 flashUse)
{
	TCsgAlm Alm;
	uint32 tmp;

	memset(&Alm,0,sizeof(TCsgAlm));
	Alm.Head.dwTime		= GetSec();
	Alm.Head.wMPNo		= 0;
	Alm.Head.byType		= 39;
	Alm.Head.byAlmNo	= byAlmNo;
	Alm.Head.byStatus	= bOn?1:0;

	Alm.Ard.Ard39.tem = tem;
	tmp = DWBin2Bcd(cpuRate)&0xFFFFF;
	Alm.Ard.Ard39.cpuRate[0] = LLBYTE(tmp);
	Alm.Ard.Ard39.cpuRate[1] = LHBYTE(tmp);
	Alm.Ard.Ard39.cpuRate[2] = HLBYTE(tmp);
	Alm.Ard.Ard39.mem = mem;

	tmp = DWBin2Bcd(flash)&0xFFFFF;
	Alm.Ard.Ard39.flash[0] = LLBYTE(tmp);
	Alm.Ard.Ard39.flash[1] = LHBYTE(tmp);
	Alm.Ard.Ard39.flash[2] = HLBYTE(tmp);

	tmp = DWBin2Bcd(memUse)&0xFFFFF;
	Alm.Ard.Ard39.memUse[0] = LLBYTE(tmp);
	Alm.Ard.Ard39.memUse[1] = LHBYTE(tmp);
	Alm.Ard.Ard39.memUse[2] = HLBYTE(tmp);

	tmp = DWBin2Bcd(flashUse)&0xFFFFF;
	Alm.Ard.Ard39.flashUse[0] = LLBYTE(tmp);
	Alm.Ard.Ard39.flashUse[1] = LHBYTE(tmp);
	Alm.Ard.Ard39.flashUse[2] = HLBYTE(tmp);
	tmp = GetSec();
	Alm.Ard.Ard39.runTime[0] = LLBYTE(tmp);
	Alm.Ard.Ard39.runTime[1] = LHBYTE(tmp);
	Alm.Ard.Ard39.runTime[2] = HLBYTE(tmp);
	Alm.Ard.Ard39.runTime[3] = HHBYTE(tmp);
	csgWriteAlm(0,&Alm);
}

void mpCSGWriteAlmARD40(uint8 byAlmNo,BOOL bOn,char *name,char *version,char *fatCode,uint8 status,uint16 cpuRate,uint32 mem)
{
	TCsgAlm Alm;
	uint32 tmp;
	
	memset(&Alm,0,sizeof(TCsgAlm));
	Alm.Head.dwTime		= GetSec();
	Alm.Head.wMPNo		= 0;
	Alm.Head.byType		= 40;
	Alm.Head.byAlmNo	= byAlmNo;
	Alm.Head.byStatus	= bOn?1:0;
	
	memcpy(Alm.Ard.Ard40.name,name,min(sizeof(Alm.Ard.Ard40.name),strlen(name)));
	memcpy(Alm.Ard.Ard40.version,version,min(sizeof(Alm.Ard.Ard40.version),strlen(version)));
	memcpy(Alm.Ard.Ard40.fatCode,fatCode,min(sizeof(Alm.Ard.Ard40.fatCode),strlen(fatCode)));
	Alm.Ard.Ard40.status = status;

	tmp = DWBin2Bcd(cpuRate)&0xFFFFF;
	Alm.Ard.Ard40.cpu[0] = LLBYTE(tmp);
	Alm.Ard.Ard40.cpu[1] = LHBYTE(tmp);
	Alm.Ard.Ard40.cpu[2] = HLBYTE(tmp);
	
	tmp = DWBin2Bcd(mem);
	Alm.Ard.Ard40.memory[0] = LLBYTE(tmp);
	Alm.Ard.Ard40.memory[1] = LHBYTE(tmp);
	Alm.Ard.Ard40.memory[2] = HLBYTE(tmp);
	Alm.Ard.Ard40.memory[3] = HHBYTE(tmp);
	
	csgWriteAlm(0,&Alm);
}

#ifdef FUNC_NEW_BD
#if (1) //固定使用老保电结构
void mpCSGWriteAlmARD73(BOOL bOn,uint16 wMPNo,uint8 byAlmNo,uint8 byNum,uint16 wMpNo,uint32 dwBef,uint32 dwAft)
{
	TCsgAlm Alm;
	
	memset(&Alm,0,sizeof(TCsgAlm));
	Alm.Head.byStatus	= bOn?1:0;
	Alm.Head.dwTime		= GetSec();
	Alm.Head.wMPNo		= wMPNo;
	Alm.Head.byType		= 73;
	Alm.Head.byAlmNo	= byAlmNo;
	
	Alm.Ard.Ard73.byNum = byNum;
	Alm.Ard.Ard73.wMpNo = wMpNo;
	Alm.Ard.Ard73.dwDatabef = dwBef;
	Alm.Ard.Ard73.dwDataaft = dwAft;
	csgWriteAlm(wMPNo,&Alm);
}
#else
void mpCSGWriteAlmARD73(BOOL bOn,uint16 wMPNo,uint8 byAlmNo,uint16 wYxData,uint32 dwBef,uint32 dwAft)
{
	TCsgAlm Alm;
	
	memset(&Alm,0,sizeof(TCsgAlm));
	Alm.Head.byStatus	= bOn?1:0;
	Alm.Head.dwTime		= GetSec();
	Alm.Head.wMPNo		= wMPNo;
	Alm.Head.byType		= 73;
	Alm.Head.byAlmNo	= byAlmNo;
	
	Alm.Ard.Ard73.wYxData = wYxData;
	Alm.Ard.Ard73.dwDatabef = dwBef;
	Alm.Ard.Ard73.dwDataaft = dwAft;
	csgWriteAlm(wMPNo,&Alm);
}
#endif
#endif

void mpCSGWriteAlmARD97(uint8 byAlmNo,uint16 wmpno,uint8 *addr,uint8 type)
{
	TCsgAlm Alm;
	TTime tTime;
	
	memset(&Alm,0,sizeof(TCsgAlm));
	Alm.Head.dwTime		= GetSec();
	Alm.Head.wMPNo		= 0;
	Alm.Head.byType		= 97;
	Alm.Head.byAlmNo	= byAlmNo;
	Alm.Head.byStatus	= 1;
	
	Alm.Ard.Ard97.wNum = 1;
	Alm.Ard.Ard97.Data[0].wMpNo = Pn2DA(wmpno);
	memcpy(Alm.Ard.Ard97.Data[0].addr,addr,6);
	GetTime(&tTime);
	Alm.Ard.Ard97.Data[0].bySec = Bin2Bcd(tTime.Sec);
	Alm.Ard.Ard97.Data[0].byMin = Bin2Bcd(tTime.Min);
	Alm.Ard.Ard97.Data[0].byHour = Bin2Bcd(tTime.Hour);
	Alm.Ard.Ard97.Data[0].byDay = Bin2Bcd(tTime.Day);
	Alm.Ard.Ard97.Data[0].byMon = Bin2Bcd(tTime.Mon);
	Alm.Ard.Ard97.Data[0].byYear = (uint8)(WBin2Bcd(tTime.wYear)-0x2000);
	Alm.Ard.Ard97.Data[0].type = type;
	csgWriteAlm(0,&Alm);
}

void mpCSGWriteAlmARD9A(uint8 byAlmNo,uint8 *addr,uint16 phase,uint8 result,uint8 *father,uint32 longitude,uint32 latitude,uint32 high)
{
	TCsgAlm Alm;
	
	memset(&Alm,0,sizeof(TCsgAlm));
	Alm.Head.dwTime		= GetSec();
	Alm.Head.wMPNo		= 0;
	Alm.Head.byType		= 0x9A;
	Alm.Head.byAlmNo	= byAlmNo;
	Alm.Head.byStatus	= 1;
	
	Alm.Ard.Ard9A.num = 1;
	memcpy(Alm.Ard.Ard9A.addr,addr,6);
	Alm.Ard.Ard9A.phase = phase;
	Alm.Ard.Ard9A.result = result;
	memcpy(Alm.Ard.Ard9A.father,father,6);
	Alm.Ard.Ard9A.longitude = longitude;
	Alm.Ard.Ard9A.latitude =latitude;
	Alm.Ard.Ard9A.high = high;
	
	csgWriteAlm(0,&Alm);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : mpCSGTimeErrDaemon
//	函数功能 : 电能表时间超差判断
//	处理过程 :
//	备    注 :
//	作    者 : jiangjy
//	时    间 : 2015年5月5日
//	返 回 值 : void
//	参数说明 : uint16 wMPNo,
//				uint32 dwData
///////////////////////////////////////////////////////////////
void mpCSGTimeErrDaemon(uint16 wMPNo,uint32 dwData)
{
TMPSData *p=gMPSData;
TSysData *pSysData=pGetSysData();
uint32 dwTime=GetSec();
long nTime=(dwTime-dwData);
uint16 wMaxErr;
TCsgAlm Alm;
uint8 bRc;
CSG_THRESHOLD_T thr;

    sys_CSGGetThreshold(&thr);
	wMaxErr = thr.th_timeErrMin;
	if(wMaxErr == 0)
		wMaxErr	= 10;//默认10分钟
//	Trace("time diff %d %d flag %d",nTime,wMaxErr*60,(p->abyTimeErr[(wMPNo)/8] & (1<<((wMPNo)&0x07))));
	if(CSGAlmIsCheck(0x3E))
	{
		if((uint16)abs(nTime) >= wMaxErr*60)
		{//误差超差
			if((p->abyTimeErr[(wMPNo)/8] & (1<<((wMPNo)&0x07))) == 0)
			{
				memset(&Alm,0,sizeof(TCsgAlm));
				Alm.Head.dwTime		= GetSec();
				Alm.Head.wMPNo		= wMPNo;
				Alm.Head.byType		= 13;
				Alm.Head.byAlmNo	= 62;
				Alm.Head.byStatus	= 1;
				Alm.Ard.Ard13.dwMetTime	= dwData;
				Alm.Ard.Ard13.dwSysTime	= dwTime;
				p->abyTimeErr[(wMPNo)/8] |= (1<<((wMPNo)&0x07));
				csgWriteAlm(wMPNo,&Alm);
			}
		}
		else if(p->abyTimeErr[(wMPNo)/8] & (1<<((wMPNo)&0x07)))
		{
			memset(&Alm,0,sizeof(TCsgAlm));
			Alm.Head.dwTime		= GetSec();
			Alm.Head.wMPNo		= wMPNo;
			Alm.Head.byType		= 13;
			Alm.Head.byAlmNo	= 62;
			Alm.Head.byStatus	= 0;
			Alm.Ard.Ard13.dwMetTime	= dwData;
			Alm.Ard.Ard13.dwSysTime	= dwTime;
			p->abyTimeErr[(wMPNo)/8] &= ~(1<<((wMPNo)&0x07));

// #if (MUSER == MAR_GUANG_DONG)											//此处应对广东计量功能台体测试
// 			bRc = FALSE;												//不上报时钟异常恢复事件
// #else
			bRc = TRUE;
//#endif
			if (bRc == TRUE)
				csgWriteAlm(wMPNo,&Alm);
		}

		if (((uint16)abs(nTime)>5*60) && ((uint16)abs(nTime)<=30*60))
		{
			if (wMPNo <= MAX_MP_NUM)
			{
				if (pSysData)
					pSysData->byTimeFlag[(wMPNo)/8] |= (uint8)(1<<((wMPNo)%8));
			}
		}
	}
}

void mpCSGBatErrDaemon(uint16 wMPNo,uint32 dwData)
{//电池电压低
TMPSData *p=gMPSData;
TCsgAlm Alm;

	if(!CSGAlmIsCheck(50))
	{
		p->abyBatErr[(wMPNo)/8] &= ~(1<<((wMPNo)&0x07));
		return;
	}
	if(dwData & BIT2)
	{//误差超差
		if((p->abyBatErr[(wMPNo)/8] & (1<<((wMPNo)&0x07))) == 0)
		{
			memset(&Alm,0,sizeof(TCsgAlm));
			Alm.Head.dwTime		= GetSec();
			Alm.Head.wMPNo		= wMPNo;
			Alm.Head.byType		= 1;
			Alm.Head.byAlmNo	= 0x32;
			Alm.Head.byStatus	= 1;
			Alm.Ard.Ard1.byReserve = 0;
			p->abyBatErr[(wMPNo)/8] |= (1<<((wMPNo)&0x07));
			csgWriteAlm(wMPNo,&Alm);
		}
	}
	else if(p->abyBatErr[(wMPNo)/8] & (1<<((wMPNo)&0x07)))
	{//恢复
		memset(&Alm,0,sizeof(TCsgAlm));
		Alm.Head.dwTime		= GetSec();
		Alm.Head.wMPNo		= wMPNo;
		Alm.Head.byType		= 1;
		Alm.Head.byAlmNo	= 0x32;
		Alm.Head.byStatus	= 0;
		p->abyBatErr[(wMPNo)/8] &= ~(1<<((wMPNo)&0x07));
		csgWriteAlm(wMPNo,&Alm);
	}
}

void mpCSGPayAlmDaemon(uint16 wMPNo,uint32 dwCI)
{//电费不足告警
TMPSData *p=gMPSData;
TCsgAlm Alm;
uint32 dwMinLeft;
uint8 byI;
CSG_THRESHOLD_T thr;

    sys_CSGGetThreshold(&thr);
	dwMinLeft = thr.th_ddAlm;
	if(dwMinLeft == 0)
		dwMinLeft	= 20000;
	if(dwCI < dwMinLeft)
	{
		if((p->abyDDAlm[(wMPNo)/8] & (1<<((wMPNo)&0x07))) == 0)
		{
			memset(&Alm,0,sizeof(TCsgAlm));
			Alm.Head.dwTime		= GetSec();
			Alm.Head.wMPNo		= wMPNo;
			Alm.Head.byType		= 4;
			Alm.Head.byAlmNo	= 43;
			Alm.Head.byStatus	= 1;
			for(byI=0;byI<4;byI++)
			{
				if(!mpReadCI(wMPNo,byI*5,&Alm.Ard.Ard4.DD[byI]))
					Alm.Ard.Ard4.DD[byI]	= 0xFFFFFFFF;
			}
			Alm.Ard.Ard4.dwLeftDD	= dwCI;
			p->abyDDAlm[(wMPNo)/8] |= (1<<((wMPNo)&0x07));
			csgWriteAlm(wMPNo,&Alm);
		}
	}
	else if((dwCI > dwMinLeft) && (p->abyDDAlm[(wMPNo)/8] & (1<<((wMPNo)&0x07))))
	{
		memset(&Alm,0,sizeof(TCsgAlm));
		Alm.Head.dwTime		= GetSec();
		Alm.Head.wMPNo		= wMPNo;
		Alm.Head.byType		= 4;
		Alm.Head.byAlmNo	= 43;
		Alm.Head.byStatus	= 0;
		for(byI=0;byI<4;byI++)
		{
			if(!mpReadCI(wMPNo,byI*5,&Alm.Ard.Ard4.DD[byI]))
				Alm.Ard.Ard4.DD[byI]	= 0xFFFFFFFF;
		}
		Alm.Ard.Ard4.dwLeftDD	= dwCI;
		p->abyDDAlm[(wMPNo)/8] &= ~(1<<((wMPNo)&0x07));
//#if(APP_SEL == APP_FK)
//剩余金额负控恢复，配变不恢复
		csgWriteAlm(wMPNo,&Alm);
//#endif
	}
}

///////////////////////////////////////////////////////////////
//	函 数 名 : mpCSGReadHg
//	函数功能 : 读当日电压合格率数据
//	处理过程 :
//	备    注 :
//	作    者 : jiangjy
//	时    间 : 2015年6月29日
//	返 回 值 : BOOL
//	参数说明 : uint16,
//				uint32 dwNo,0-总，1~3-对应A~C相
//				uint8 *pBuf
///////////////////////////////////////////////////////////////
BOOL mpCSGReadHg(uint16 wMPNo,uint32 dwNo,uint8 *pBuf)
{
TMPSData *p=gMPSData;
uint16 wNo=wMPNo;
TMPData1 *pMPData1;
uint32 dwTmp,dwTmp2,dwTmp3;
uint8 byI;
TTime Time;

	if(!csg_mp_IsPublic(wNo))
		return FALSE;

	if (wNo == 0)
	{
		DATA_SET_UNION dsu;
		memset(dsu.buff,0,sizeof(dsu.buff));
		if( JC_GetStaData(0,(uint8)dwNo,(uint8*)&dsu) )
		{
			uint8 datatype = get_jcsta_datatype((uint8)dwNo);
			if(datatype)
			{
				csg_structdata_2_gybuf(datatype,0,0,(HPARA)&dsu,pBuf);
				return TRUE;
			}
		}
        return FALSE;
	}
	else
	{
		pMPData1= &p->mpData1[wNo];
		if(dwNo == 0)
		{
			//电压监测时间
			dwTmp	= DWBin2Bcd(pMPData1->AIDaySta.Other[41]);
			pBuf[0]	= LLBYTE(dwTmp);
			pBuf[1]	= LHBYTE(dwTmp);
			pBuf[2]	= HLBYTE(dwTmp);
			//电压合格率
			if(dwTmp)
			{
				dwTmp2	= ((pMPData1->AIDaySta.Other[42]*10000)/pMPData1->AIDaySta.Other[41]);
				dwTmp3	= 10000-dwTmp2;
				dwTmp2	= DWBin2Bcd(dwTmp2);
			}
			else
			{
				dwTmp2	= 0x10000;
				dwTmp3	= 0;
			}
			pBuf[3]	= LLBYTE(dwTmp2);
			pBuf[4]	= LHBYTE(dwTmp2);
			pBuf[5]	= HLBYTE(dwTmp2);
			//超限率
			dwTmp3	= DWBin2Bcd(dwTmp3);
			pBuf[6]	= LLBYTE(dwTmp3);
			pBuf[7]	= LHBYTE(dwTmp3);
			pBuf[8]	= HLBYTE(dwTmp3);
			//越上限、下限时间
			dwTmp	= DWBin2Bcd(pMPData1->AIDaySta.Other[43]);
			pBuf[9]	= LLBYTE(dwTmp);
			pBuf[10]= LHBYTE(dwTmp);
			pBuf[11]= HLBYTE(dwTmp);
			dwTmp	= DWBin2Bcd(pMPData1->AIDaySta.Other[44]);
			pBuf[12]= LLBYTE(dwTmp);
			pBuf[13]= LHBYTE(dwTmp);
			pBuf[14]= HLBYTE(dwTmp);
			//最大电压
			if(pMPData1->AIDaySta.MM[0].dwVal >= pMPData1->AIDaySta.MM[1].dwVal)
			{
				if(pMPData1->AIDaySta.MM[0].dwVal >= pMPData1->AIDaySta.MM[2].dwVal)
					byI	= 0;
				else
					byI	= 2;
			}
			else if(pMPData1->AIDaySta.MM[1].dwVal >= pMPData1->AIDaySta.MM[2].dwVal)
				byI	= 1;
			else
				byI	= 2;
			dwTmp	= DWBin2Bcd(pMPData1->AIDaySta.MM[byI].dwVal/10);
			Sec2Time(pMPData1->AIDaySta.MM[byI].dwTime,&Time);
			pBuf[15]= LLBYTE(dwTmp);
			pBuf[16]= LHBYTE(dwTmp);
			pBuf[17]= Bin2Bcd(Time.Min);
			pBuf[18]= Bin2Bcd(Time.Hour);
			pBuf[19]= Bin2Bcd(Time.Day);
			pBuf[20]= Bin2Bcd(Time.Mon);
			//最小电压
			if(pMPData1->AIDaySta.MM[3].dwVal >= pMPData1->AIDaySta.MM[4].dwVal)
			{
				if(pMPData1->AIDaySta.MM[3].dwVal >= pMPData1->AIDaySta.MM[5].dwVal)
					byI	= 3;
				else
					byI	= 5;
			}
			else if(pMPData1->AIDaySta.MM[4].dwVal >= pMPData1->AIDaySta.MM[5].dwVal)
				byI	= 4;
			else
				byI	= 5;
			dwTmp	= DWBin2Bcd(pMPData1->AIDaySta.MM[byI].dwVal/10);
			Sec2Time(pMPData1->AIDaySta.MM[byI].dwTime,&Time);
			pBuf[21]= LLBYTE(dwTmp);
			pBuf[22]= LHBYTE(dwTmp);
			pBuf[23]= Bin2Bcd(Time.Min);
			pBuf[24]= Bin2Bcd(Time.Hour);
			pBuf[25]= Bin2Bcd(Time.Day);
			pBuf[26]= Bin2Bcd(Time.Mon);
		}
		else if(dwNo <= 3)
		{	//电压监测时间
			dwTmp	= DWBin2Bcd(pMPData1->AIDaySta.Other[52+dwNo]);
			pBuf[0]	= LLBYTE(dwTmp);
			pBuf[1]	= LHBYTE(dwTmp);
			pBuf[2]	= HLBYTE(dwTmp);
			//电压合格率
			if(dwTmp)
			{
				dwTmp3	= (((pMPData1->AIDaySta.Other[46+dwNo]+pMPData1->AIDaySta.Other[49+dwNo])*10000)/pMPData1->AIDaySta.Other[52+dwNo]);
				if(dwTmp3 > 10000)
					dwTmp3 = 10000;
				dwTmp2	= 10000-dwTmp3;
				dwTmp2	= DWBin2Bcd(dwTmp2);
			}
			else
			{
				dwTmp2	= 0x10000;
				dwTmp3	= 0;
			}
			pBuf[3]	= LLBYTE(dwTmp2);
			pBuf[4]	= LHBYTE(dwTmp2);
			pBuf[5]	= HLBYTE(dwTmp2);
			//超限率
			dwTmp3	= DWBin2Bcd(dwTmp3);
			pBuf[6]	= LLBYTE(dwTmp3);
			pBuf[7]	= LHBYTE(dwTmp3);
			pBuf[8]	= HLBYTE(dwTmp3);
			//越上限、下限时间
			dwTmp	= DWBin2Bcd(pMPData1->AIDaySta.Other[46+dwNo]);
			pBuf[9]	= LLBYTE(dwTmp);
			pBuf[10]= LHBYTE(dwTmp);
			pBuf[11]= HLBYTE(dwTmp);
			dwTmp	= DWBin2Bcd(pMPData1->AIDaySta.Other[49+dwNo]);
			pBuf[12]= LLBYTE(dwTmp);
			pBuf[13]= LHBYTE(dwTmp);
			pBuf[14]= HLBYTE(dwTmp);
			//最大电压
			dwTmp	= DWBin2Bcd(pMPData1->AIDaySta.MM[dwNo-1].dwVal/10);
			Sec2Time(pMPData1->AIDaySta.MM[dwNo-1].dwTime,&Time);
			pBuf[15]= LLBYTE(dwTmp);
			pBuf[16]= LHBYTE(dwTmp);
			pBuf[17]= Bin2Bcd(Time.Min);
			pBuf[18]= Bin2Bcd(Time.Hour);
			pBuf[19]= Bin2Bcd(Time.Day);
			pBuf[20]= Bin2Bcd(Time.Mon);
			//最小电压
			dwTmp	= DWBin2Bcd(pMPData1->AIDaySta.MM[dwNo+2].dwVal/10);
			Sec2Time(pMPData1->AIDaySta.MM[dwNo+2].dwTime,&Time);
			pBuf[21]= LLBYTE(dwTmp);
			pBuf[22]= LHBYTE(dwTmp);
			pBuf[23]= Bin2Bcd(Time.Min);
			pBuf[24]= Bin2Bcd(Time.Hour);
			pBuf[25]= Bin2Bcd(Time.Day);
			pBuf[26]= Bin2Bcd(Time.Mon);
		}
		return TRUE;

	}
}

BOOL mpCSGReadLCDHg(uint16 wMPNo,uint32 dwNo,uint32 *pCI)
{
TMPSData *p=gMPSData;
uint16 wNo=wMPNo;
TMPData1 *pMPData1;
uint32 dwTmp;

	if(!csg_mp_IsPublic(wNo))
		return FALSE;
	pMPData1= &p->mpData1[wNo];
	if(dwNo == 0)
	{
		//电压监测时间
		dwTmp	= pMPData1->AIDaySta.Other[41];
		//电压合格率
		if(dwTmp)
		{
			pCI[1]  = pMPData1->AIDaySta.Other[42];
			pCI[3]	= pMPData1->AIDaySta.Other[43];
			pCI[5]	= pMPData1->AIDaySta.Other[44];
			pCI[0]	= ((pCI[1]*10000)/dwTmp);
			pCI[2]	= ((pCI[3]*10000)/dwTmp);
			pCI[4]	= ((pCI[5]*10000)/dwTmp);
		}
		else
		{
			pCI[0]	= 10000;
			pCI[1]  = 0;
			pCI[2]	= 0;
			pCI[3]	= 0;
			pCI[4]	= 0;
			pCI[5]	= 0;
		}
	}
	else if(dwNo <= 3)
	{	//电压监测时间
		dwTmp	= pMPData1->AIDaySta.Other[52+dwNo];
		//电压合格率
		if(dwTmp)
		{
			pCI[3]	= (pMPData1->AIDaySta.Other[46+dwNo]);
			pCI[5]	= (pMPData1->AIDaySta.Other[49+dwNo]);
			pCI[1]  = dwTmp - (pCI[3]+pCI[5]);
			pCI[0]	= ((pCI[1]*10000)/dwTmp);
			pCI[2]	= ((pCI[3]*10000)/dwTmp);
			pCI[4]	= ((pCI[5]*10000)/dwTmp);
		}
		else
		{
			pCI[0]	= 10000;
			pCI[1]  = 0;
			pCI[2]	= 0;
			pCI[3]	= 0;
			pCI[4]	= 0;
			pCI[5]	= 0;
		}
	}
	return TRUE;
}

BOOL mpCSGReadHg_M(uint16 wMPNo,uint32 dwNo,uint8 *pBuf)
{//本月电压合格率
TMPSData *p=gMPSData;
uint16 wNo=wMPNo;
TMPData1 *pMPData1;
uint32 dwTmp,dwTmp2,dwTmp3;
uint8 byI;
TTime Time;

	if(!csg_mp_IsPublic(wNo))
		return FALSE;
	if (wNo == 0)
	{
		DATA_SET_UNION dsu;
		memset(dsu.buff,0,sizeof(dsu.buff));
		if( JC_GetStaData(1,(uint8)dwNo,(uint8*)&dsu) )
		{
			uint8 datatype = get_jcsta_datatype((uint8)dwNo);
			if(datatype)
			{
				csg_structdata_2_gybuf(datatype,0,0,(HPARA)&dsu,pBuf);
				return TRUE;
			}
		}
		return FALSE;
	}
	else
	{
		pMPData1= &p->mpData1[wNo];
		if(dwNo == 0)
		{
			//电压监测时间
			dwTmp	= DWBin2Bcd(pMPData1->AIMonSta.Other[41]);
			pBuf[0]	= LLBYTE(dwTmp);
			pBuf[1]	= LHBYTE(dwTmp);
			pBuf[2]	= HLBYTE(dwTmp);
			//电压合格率
			if(dwTmp)
			{
				dwTmp2	= ((pMPData1->AIMonSta.Other[42]*10000)/pMPData1->AIMonSta.Other[41]);
				dwTmp3	= 10000-dwTmp2;
				dwTmp2	= DWBin2Bcd(dwTmp2);
			}
			else
			{
				dwTmp2	= 0x10000;
				dwTmp3	= 0;
			}
			pBuf[3]	= LLBYTE(dwTmp2);
			pBuf[4]	= LHBYTE(dwTmp2);
			pBuf[5]	= HLBYTE(dwTmp2);
			//超限率
			dwTmp3	= DWBin2Bcd(dwTmp3);
			pBuf[6]	= LLBYTE(dwTmp3);
			pBuf[7]	= LHBYTE(dwTmp3);
			pBuf[8]	= HLBYTE(dwTmp3);
			//越上限、下限时间
			dwTmp	= DWBin2Bcd(pMPData1->AIMonSta.Other[43]);
			pBuf[9]	= LLBYTE(dwTmp);
			pBuf[10]= LHBYTE(dwTmp);
			pBuf[11]= HLBYTE(dwTmp);
			dwTmp	= DWBin2Bcd(pMPData1->AIMonSta.Other[44]);
			pBuf[12]= LLBYTE(dwTmp);
			pBuf[13]= LHBYTE(dwTmp);
			pBuf[14]= HLBYTE(dwTmp);
			//最大电压
			if(pMPData1->AIMonSta.MM[0].dwVal >= pMPData1->AIMonSta.MM[1].dwVal)
			{
				if(pMPData1->AIMonSta.MM[0].dwVal >= pMPData1->AIMonSta.MM[2].dwVal)
					byI	= 0;
				else
					byI	= 2;
			}
			else if(pMPData1->AIMonSta.MM[1].dwVal >= pMPData1->AIMonSta.MM[2].dwVal)
				byI	= 1;
			else
				byI	= 2;
			dwTmp	= DWBin2Bcd(pMPData1->AIMonSta.MM[byI].dwVal/10);
			Sec2Time(pMPData1->AIMonSta.MM[byI].dwTime,&Time);
			pBuf[15]= LLBYTE(dwTmp);
			pBuf[16]= LHBYTE(dwTmp);
			pBuf[17]= Bin2Bcd(Time.Min);
			pBuf[18]= Bin2Bcd(Time.Hour);
			pBuf[19]= Bin2Bcd(Time.Day);
			pBuf[20]= Bin2Bcd(Time.Mon);
			//最小电压
			if(pMPData1->AIMonSta.MM[3].dwVal >= pMPData1->AIMonSta.MM[4].dwVal)
			{
				if(pMPData1->AIMonSta.MM[3].dwVal >= pMPData1->AIMonSta.MM[5].dwVal)
					byI	= 3;
				else
					byI	= 5;
			}
			else if(pMPData1->AIMonSta.MM[4].dwVal >= pMPData1->AIMonSta.MM[5].dwVal)
				byI	= 4;
			else
				byI	= 5;
			dwTmp	= DWBin2Bcd(pMPData1->AIMonSta.MM[byI].dwVal/10);
			Sec2Time(pMPData1->AIMonSta.MM[byI].dwTime,&Time);
			pBuf[21]= LLBYTE(dwTmp);
			pBuf[22]= LHBYTE(dwTmp);
			pBuf[23]= Bin2Bcd(Time.Min);
			pBuf[24]= Bin2Bcd(Time.Hour);
			pBuf[25]= Bin2Bcd(Time.Day);
			pBuf[26]= Bin2Bcd(Time.Mon);
		}
		else if(dwNo <= 3)
		{	//电压监测时间
			dwTmp	= DWBin2Bcd(pMPData1->AIMonSta.Other[52+dwNo]);
			pBuf[0]	= LLBYTE(dwTmp);
			pBuf[1]	= LHBYTE(dwTmp);
			pBuf[2]	= HLBYTE(dwTmp);
			//电压合格率
			if(dwTmp)
			{
				dwTmp3	= (((pMPData1->AIMonSta.Other[46+dwNo]+pMPData1->AIMonSta.Other[49+dwNo])*10000)/pMPData1->AIMonSta.Other[52+dwNo]);
				if(dwTmp3 > 10000)
					dwTmp3 = 10000;
				dwTmp2	= 10000-dwTmp3;
				dwTmp2	= DWBin2Bcd(dwTmp2);
			}
			else
			{
				dwTmp2	= 0x10000;
				dwTmp3	= 0;
			}
			pBuf[3]	= LLBYTE(dwTmp2);
			pBuf[4]	= LHBYTE(dwTmp2);
			pBuf[5]	= HLBYTE(dwTmp2);
			//超限率
			dwTmp3	= DWBin2Bcd(dwTmp3);
			pBuf[6]	= LLBYTE(dwTmp3);
			pBuf[7]	= LHBYTE(dwTmp3);
			pBuf[8]	= HLBYTE(dwTmp3);
			//越上限、下限时间
			dwTmp	= DWBin2Bcd(pMPData1->AIMonSta.Other[46+dwNo]);
			pBuf[9]	= LLBYTE(dwTmp);
			pBuf[10]= LHBYTE(dwTmp);
			pBuf[11]= HLBYTE(dwTmp);
			dwTmp	= DWBin2Bcd(pMPData1->AIMonSta.Other[49+dwNo]);
			pBuf[12]= LLBYTE(dwTmp);
			pBuf[13]= LHBYTE(dwTmp);
			pBuf[14]= HLBYTE(dwTmp);
			//最大电压
			dwTmp	= DWBin2Bcd(pMPData1->AIMonSta.MM[dwNo-1].dwVal/10);
			Sec2Time(pMPData1->AIMonSta.MM[dwNo-1].dwTime,&Time);
			pBuf[15]= LLBYTE(dwTmp);
			pBuf[16]= LHBYTE(dwTmp);
			pBuf[17]= Bin2Bcd(Time.Min);
			pBuf[18]= Bin2Bcd(Time.Hour);
			pBuf[19]= Bin2Bcd(Time.Day);
			pBuf[20]= Bin2Bcd(Time.Mon);
			//最小电压
			dwTmp	= DWBin2Bcd(pMPData1->AIMonSta.MM[dwNo+2].dwVal/10);
			Sec2Time(pMPData1->AIMonSta.MM[dwNo+2].dwTime,&Time);
			pBuf[21]= LLBYTE(dwTmp);
			pBuf[22]= LHBYTE(dwTmp);
			pBuf[23]= Bin2Bcd(Time.Min);
			pBuf[24]= Bin2Bcd(Time.Hour);
			pBuf[25]= Bin2Bcd(Time.Day);
			pBuf[26]= Bin2Bcd(Time.Mon);
		}
		return TRUE;

	}
}
//读模块资产
BOOL mpCSGReadMoudleAsset(uint16 wMPNo,uint8 byNo,uint8 *pBuf)
{
TNodeAsset *pNodeInfo = pGetNodeInfoCtrl();
uint16 i,len = 0;
uint32 flag = 0;
	
	CHECKPTR(pNodeInfo,0);
	
	if(wMPNo > 0)
	{
		if( !csg_mp_IsValid(wMPNo) || !csg_mp_IsZBPort(wMPNo))
		{
			pNodeInfo->vaildflag[wMPNo] = 0;
			return FALSE;
		}
	}
	
	if(byNo==0x0F || byNo==0xFF)
		flag = 0x7FFE;
	else
		flag = (1<<byNo);
	
    for(i=0; i<16; i++)
	{
		if( !(flag & (1<<i)) )
			continue;
		if( !(pNodeInfo->vaildflag[wMPNo] & (1<<i)) )
		{//内存数据无效时，直接从CCO读取
			CSG_METER_T *p_mp = pGetMeter(wMPNo);
			uint8 node_addr[6]={0};
			if(wMPNo == 0) 
			{
				sys_TerminalAddrReadEx(node_addr,FALSE);
			}
			else
			{
				memcpy(node_addr,p_mp->cfg.basic.addr.szaddr,6);	
				InvertBuf(6,node_addr);
			}
			clldnlink_GetAsset(node_addr,0x0001FF67,NULL,0);
			break;
		}	
	}

	for(i=0; i<16; i++)
	{
		if( !(flag & (1<<i)) )
			continue;
        switch(i)
		{
		case 0x01:
			if( pNodeInfo->vaildflag[wMPNo] & (1<<i) )
				memcpy(&pBuf[len],pNodeInfo->tNodeArry[wMPNo].szAssetCode,32);
			else
				memset(&pBuf[len],0xFF,32); //'0'
			len += 32;
			break;
		case 0x02:
			if( pNodeInfo->vaildflag[wMPNo] & (1<<i) )
				memcpy(&pBuf[len],pNodeInfo->tNodeArry[wMPNo].szFac,2);
			else
				memset(&pBuf[len],0xFF,2);
			len += 2;
			break;
		case 0x03:
			if( pNodeInfo->vaildflag[wMPNo] & (1<<i) )
				memcpy(&pBuf[len],pNodeInfo->tNodeArry[wMPNo].byVer,2);
			else
				memset(&pBuf[len],0xFF,2);
			len += 2;
			break;
		case 0x04:
			if( pNodeInfo->vaildflag[wMPNo] & (1<<i) )
				pBuf[len] = pNodeInfo->tNodeArry[wMPNo].bybootVer;
			else
				memset(&pBuf[len],0xFF,1);
			len++;
			break;
		case 0x05:
			if( pNodeInfo->vaildflag[wMPNo] & (1<<i) )
				memcpy(&pBuf[len],pNodeInfo->tNodeArry[wMPNo].szChip,2);
			else
				memset(&pBuf[len],0xFF,2);
			len += 2;
			break;
		case 0x06:
			if( pNodeInfo->vaildflag[wMPNo] & (1<<i) )
				memcpy(&pBuf[len],pNodeInfo->tNodeArry[wMPNo].bySVerTime_M,3);
			else
				memset(&pBuf[len],0xFF,3);
			len += 3;
			break;
		case 0x07:
			if( pNodeInfo->vaildflag[wMPNo] & (1<<i) )
				memcpy(&pBuf[len],pNodeInfo->tNodeArry[wMPNo].byMainAddr_M,6);
			else
				memset(&pBuf[len],0xFF,6);
			len += 6;
			break;
		case 0x08:
			if( pNodeInfo->vaildflag[wMPNo] & (1<<i) )
				memcpy(&pBuf[len],pNodeInfo->tNodeArry[wMPNo].byHVer_M,2);	
			else
				memset(&pBuf[len],0xFF,2);
			len += 2;
			break;
		case 0x09:
			if( pNodeInfo->vaildflag[wMPNo] & (1<<i) )
				memcpy(&pBuf[len],pNodeInfo->tNodeArry[wMPNo].byHVerTime_M,3);
			else
				memset(&pBuf[len],0xFF,3);
			len += 3;
			break;
		case 0x0A:
			if( pNodeInfo->vaildflag[wMPNo] & (1<<i) )
				memcpy(&pBuf[len],pNodeInfo->tNodeArry[wMPNo].bySVer_C,2);
			else
				memset(&pBuf[len],0xFF,2);
			len += 2;
			break;
		case 0x0B:
			if( pNodeInfo->vaildflag[wMPNo] & (1<<i) )
				memcpy(&pBuf[len],pNodeInfo->tNodeArry[wMPNo].bySVerTime_C,3);
			else
				memset(&pBuf[len],0xFF,3);
			len += 3;
			break;
		case 0x0C:
			if( pNodeInfo->vaildflag[wMPNo] & (1<<i) )
				memcpy(&pBuf[len],pNodeInfo->tNodeArry[wMPNo].byHVer_C,2);
			else
				memset(&pBuf[len],0xFF,2);
			len += 2;
			break;
		case 0x0D:
			if( pNodeInfo->vaildflag[wMPNo] & (1<<i) )
				memcpy(&pBuf[len],pNodeInfo->tNodeArry[wMPNo].byHVerTime_C,3);
			else
				memset(&pBuf[len],0xFF,3);
			len += 3;
			break;
		case 0x0E:
			if( pNodeInfo->vaildflag[wMPNo] & (1<<i) )
				memcpy(&pBuf[len],pNodeInfo->tNodeArry[wMPNo].byYVer,2);
			else
				memset(&pBuf[len],0xFF,2);
			len += 2;
			break;
		default:
			break;
		}
	}
	return TRUE;
}

void check_unknown_meter(void)
{//发现未知电表 (E200004C)
TMPSData *p=gMPSData;
TCsgAlm Alm;
uint16 wIndex,mpno;
uint8 num = 0;

	memset(&Alm,0,sizeof(Alm));

	Alm.Head.byStatus	= 1;
	Alm.Head.dwTime		= GetSec();
	Alm.Head.wMPNo		= 0;
	Alm.Head.byType		= 22;
	Alm.Head.byAlmNo	= 0x4C;

	for (wIndex=0;wIndex<p->newMeterNum;wIndex++)
	{
	//	if ((p->newMeters[wIndex].byDelFlag & BIT1) == BIT1)
		if (p->newMeters[wIndex].byDelFlag)
		{
            if( csg_MPAddr2No(p->newMeters[wIndex].byAddress,&mpno) )
			{
				continue;
			}
			if (num >= ArraySize(Alm.Ard.Ard22.SMeter))
			{
				Alm.Ard.Ard22.byNum = num;
				csgWriteAlm(0,&Alm);
				num = 0;
			}
			memcpy(Alm.Ard.Ard22.SMeter[num].Addr,p->newMeters[wIndex].byAddress,6);
			
			if (p->newMeters[wIndex].byRule == 1)
				Alm.Ard.Ard22.SMeter[num].byProtocol = 0;
			else if (p->newMeters[wIndex].byRule == 2)
				Alm.Ard.Ard22.SMeter[num].byProtocol = 1;
			else
				Alm.Ard.Ard22.SMeter[num].byProtocol = 0xFF;
			
			if (p->newMeters[wIndex].byPhase == 0xFF)
				Alm.Ard.Ard22.SMeter[num].byPhase = 0;
			else
				Alm.Ard.Ard22.SMeter[num].byPhase = p->newMeters[wIndex].byPhase;
			
			Alm.Ard.Ard22.SMeter[num].byPhase <<= 5;
			num ++;
		}
	}

	if (num)
	{
		Alm.Ard.Ard22.byNum = num;
		csgWriteAlm(0,&Alm);
	}
}

BOOL getAppInfo(uint8 *pData,uint8 type)
{
	uint32 tmp,mem;
	uint16 cpu;
	uint8 i,total,status;
	char szTmp[32];

	if(NULL == pData)
		return FALSE;
	total = appInfo_getNum();
	if (type == 1)
		pData[0] = total;
	else
		pData[0] = Bin2Bcd(total);
	if(type == 0)
	{
		TCSGAppInfo *pAppInfo = (TCSGAppInfo *)&pData[1];

		for(i=0;i<total;i++)
		{
			memset(&pAppInfo[i],0,sizeof(TCSGAppInfo));
			if(appInfo_getInfo(i,0,(HPARA)szTmp,sizeof(szTmp)))
				memcpy(pAppInfo[i].name,&szTmp[4],min(sizeof(pAppInfo[i].name),strlen(&szTmp[4])));
			if(appInfo_getInfo(i,2,(HPARA)szTmp,sizeof(szTmp)))
				memcpy(pAppInfo[i].version,szTmp,min(sizeof(pAppInfo[i].version),strlen(szTmp)));
			pAppInfo[i].factory[0] = 0x57;
			pAppInfo[i].factory[1] = 0x44;
			if(appInfo_getInfo(i,4,(HPARA)&status,1))
				pAppInfo[i].status = status;
			if(appInfo_getInfo(i,5,(HPARA)&cpu,sizeof(cpu)))
			{
				tmp = DWBin2Bcd(cpu);
				pAppInfo[i].cpu_usage[0] = LLBYTE(tmp);
				pAppInfo[i].cpu_usage[1] = LHBYTE(tmp);
				pAppInfo[i].cpu_usage[2] = HLBYTE(tmp)&0xF;
			}
			if(appInfo_getInfo(i,6,(HPARA)&mem,sizeof(mem)))
			{
				tmp = DWBin2Bcd(mem);
				pAppInfo[i].mem[0]= LLBYTE(tmp);
				pAppInfo[i].mem[1]= LHBYTE(tmp);
				pAppInfo[i].mem[2]= HLBYTE(tmp);
				pAppInfo[i].mem[3]= HHBYTE(tmp);
			}
		}
	}
	else
	{
		TKZAppList *pAppList = (TKZAppList *)&pData[1];

		for(i=0;i<total;i++)
		{
			memset(&pAppList[i],0,sizeof(TKZAppList));
			if(appInfo_getInfo(i,0,(HPARA)szTmp,sizeof(szTmp)))
				memcpy(pAppList[i].name,szTmp,min(sizeof(pAppList[i].name),strlen(szTmp)));
			if(appInfo_getInfo(i,2,(HPARA)szTmp,sizeof(szTmp)))
				memcpy(pAppList[i].ver,szTmp,min(sizeof(pAppList[i].ver),strlen(szTmp)));
			if(appInfo_getInfo(i,3,(HPARA)szTmp,sizeof(szTmp)))
				memcpy(pAppList[i].data,szTmp,min(sizeof(pAppList[i].data),strlen(szTmp)));
			if(appInfo_getInfo(i,4,(HPARA)&status,1))
				pAppList[i].status = status;
		}
	}
	return TRUE;
}

BOOL mpCSGReadFluc(uint16 wMPNo,uint32 dwNo,uint32 *pBuf)
{
	if (wMPNo == 0)
		return JC_GetVolFluc(dwNo,pBuf);
	else
		return FALSE;
}

BOOL mpCSGReadFlick(uint16 wMPNo,uint32 dwNo,uint32 *pBuf)
{
	if (wMPNo == 0)
		return JC_GetVolFlick(0,dwNo,pBuf);
	else
		return FALSE;
}

BOOL mpCSGReadDiffStat(uint16 wMPNo,uint32 dwDI,uint8 *pBuf)
{
	if (wMPNo == 0)
	{
		BOOL bRc;
		uint8 byI;
		uint8 byAttr;
		uint16 wLen;
		uint16 wTmp;
		TDiffStat tDiffStat;

		bRc = JC_GetDiffStat(LHBYTE(dwDI),&tDiffStat);
		if (bRc)
		{
			wLen = 0;
			byAttr = LLBYTE(dwDI);
			if (byAttr == 0xFF)
			{				
				for (byI=0;byI<3;byI++)
				{
					wTmp = tDiffStat.Vol_Diff[byI];
					if (tDiffStat.Vol_Diff[byI] < 0)
						wTmp = (uint16)(0-tDiffStat.Vol_Diff[byI]);
					wTmp = WBin2Bcd(wTmp);
					pBuf[wLen ++] = LOBYTE(wTmp);
					pBuf[wLen] = HIBYTE(wTmp);
					if (tDiffStat.Vol_Diff[byI] < 0)
						pBuf[wLen] |= BIT7;
					wLen += 1;
				}
			}
			else if ((byAttr >=1) && (byAttr<=3))
			{
				byI = (uint8)(byAttr-1);
				wTmp = tDiffStat.Vol_Diff[byI];
				if (tDiffStat.Vol_Diff[byI] < 0)
					wTmp = (uint16)(0-tDiffStat.Vol_Diff[byI]);
				wTmp = WBin2Bcd(wTmp);
				pBuf[wLen ++] = LOBYTE(wTmp);
				pBuf[wLen] = HIBYTE(wTmp);
				if (tDiffStat.Vol_Diff[byI] < 0)
					pBuf[wLen] |= BIT7;
				wLen += 1;
			}
			
			if ((byAttr==0xFF) || (byAttr==4))
			{
				wTmp = WBin2Bcd(tDiffStat.Freq_Diff);
				pBuf[wLen ++] = LOBYTE(wTmp);
				pBuf[wLen ++] = HIBYTE(wTmp);
			}
			
			if ((byAttr==0xFF) || (byAttr==5))
			{
				wTmp = WBin2Bcd(tDiffStat.U_Unbalance);
				pBuf[wLen ++] = LOBYTE(wTmp);
				pBuf[wLen ++] = HIBYTE(wTmp);
			}
			
			if ((byAttr==0xFF) || (byAttr==6))
			{
				wTmp = WBin2Bcd(tDiffStat.U_Seq[0]);
				pBuf[wLen ++] = LOBYTE(wTmp);
				pBuf[wLen ++] = HIBYTE(wTmp);
			}
			
			if ((byAttr==0xFF) || (byAttr==7))
			{
				wTmp = WBin2Bcd(tDiffStat.U_Seq[1]);
				pBuf[wLen ++] = LOBYTE(wTmp);
				pBuf[wLen ++] = HIBYTE(wTmp);
			}
			
			if ((byAttr==0xFF) || (byAttr==8))
			{
				wTmp = WBin2Bcd(tDiffStat.U_Seq[2]);
				pBuf[wLen ++] = LOBYTE(wTmp);
				pBuf[wLen ++] = HIBYTE(wTmp);
			}			

			if ((byAttr==0xFF) || (byAttr==9))
			{
				wTmp = WBin2Bcd(tDiffStat.I_Unbalance);
				pBuf[wLen ++] = LOBYTE(wTmp);
				pBuf[wLen ++] = HIBYTE(wTmp);
			}

			if ((byAttr==0xFF) || (byAttr==10))
			{
				wTmp = WBin2Bcd(tDiffStat.I_Seq[0]);
				pBuf[wLen ++] = LOBYTE(wTmp);
				pBuf[wLen ++] = HIBYTE(wTmp);
			}

			if ((byAttr==0xFF) || (byAttr==11))
			{
				wTmp = WBin2Bcd(tDiffStat.I_Seq[1]);
				pBuf[wLen ++] = LOBYTE(wTmp);
				pBuf[wLen ++] = HIBYTE(wTmp);
			}
			
			if ((byAttr==0xFF) || (byAttr==12))
			{
				wTmp = WBin2Bcd(tDiffStat.I_Seq[2]);
				pBuf[wLen ++] = LOBYTE(wTmp);
				pBuf[wLen ++] = HIBYTE(wTmp);
			}

			if ((byAttr==0xFF) || (byAttr==13))
			{
				wTmp = WBin2Bcd((uint16)tDiffStat.Flicker_Short);
				pBuf[wLen ++] = LOBYTE(wTmp);
				pBuf[wLen ++] = HIBYTE(wTmp);
			}

			if ((byAttr==0xFF) || (byAttr==14))
			{
				wTmp = WBin2Bcd((uint16)tDiffStat.Flicker_Long);
				pBuf[wLen ++] = LOBYTE(wTmp);
				pBuf[wLen ++] = HIBYTE(wTmp);
			}
			
			if (byAttr == 0xFF)
			{
				for (byI=0;byI<3;byI++)
				{
					wTmp = WBin2Bcd(tDiffStat.Vol_Aber[byI]);
					pBuf[wLen ++] = LOBYTE(wTmp);
					pBuf[wLen ++] = HIBYTE(wTmp);
				}
			}
			else if ((byAttr>=15) && (byAttr<=17))
			{
				byI = (uint8)(byAttr-15);
				wTmp = WBin2Bcd(tDiffStat.Vol_Aber[byI]);
				pBuf[wLen ++] = LOBYTE(wTmp);
				pBuf[wLen ++] = HIBYTE(wTmp);
			}
			
			if (byAttr == 0xFF)
			{
				for (byI=0;byI<3;byI++)
				{
					wTmp = WBin2Bcd(tDiffStat.Cur_Aber[byI]);
					pBuf[wLen ++] = LOBYTE(wTmp);
					pBuf[wLen ++] = HIBYTE(wTmp);
				}
			}
			else if ((byAttr>=18) && (byAttr<=20))
			{
				byI = (uint8)(byAttr-18);
				wTmp = WBin2Bcd(tDiffStat.Cur_Aber[byI]);
				pBuf[wLen ++] = LOBYTE(wTmp);
				pBuf[wLen ++] = HIBYTE(wTmp);
			}
		}
		return bRc;
	}
	else
		return FALSE;
}