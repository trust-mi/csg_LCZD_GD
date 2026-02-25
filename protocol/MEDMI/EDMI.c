///////////////////////////////////////////////////////////////
//	文 件 名 :EDMI.c
//	文件功能 :红相MK6E
//	作    者 : 马玉可
//	创建时间 : 2023年1月20日
//	项目名称 ：app
//	操作系统 :
//	备    注 : 9600bps,无校验
///////////////////////////////////////////////////////////////
#include "EDMI.h"
#include <string.h>
#ifdef MD_MEDMI
extern BOOL GetMPCfg(TSA *psa,OOP_METER_BASIC_T *pBasicCfg);
const TOad_Reg_Tab Reg_Array[]={
	{0x00100200,0x0169,MSF_ACI},
	{0x00200200,0x0069,MSF_ACI},
	{0x00300200,0x0369,MSF_RCI},
	{0x00400200,0x0269,MSF_RCI},
	{0x00500200,0x0669,MSF_ACI},
	{0x00600200,0x0769,MSF_ACI},
	{0x00700200,0x0869,MSF_ACI},
	{0x00800200,0x0969,MSF_ACI},
	{0x20000200,0xe000,MSF_V},
	{0x20010200,0xe010,MSF_C},
	{0x20040200,0xe033,MSF_P},
	{0x20050200,0xe043,MSF_PQ},
	{0x200A0200,0xe026,MSF_PE},
	{0x40000200,0xF010,MSF_TIME},
	{0x40000200,0xF011,MSF_TIME},
	{0x10100200,0x1109,MSF_XL},
	{0x10200200,0x1009,MSF_XL},
	{0x10300200,0x1309,MSF_XL},
	{0x10400200,0x1209,MSF_XL}
};

///////////////////////////////////////////////////////////////
//	函 数 名 : _Float2Bin
//	函数功能 : 浮点到2进制数
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 : 2023年1月20日
//	返 回 值 : DWORD
//	参数说明 : DWORD dwDD
///////////////////////////////////////////////////////////////
uint32 _Float2Bin(uint32 *pdwDD)
{
float32 *fData=(float32*)pdwDD;
float32 fd=(*fData)*100;

	return (uint32)(fd);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _DBFloat2Bin
//	函数功能 : 双精度浮点到2进制数
//	处理过程 :
//	备    注 : 精确到小数点4位
//	作    者 :
//	时    间 : 2023年1月20日
//	返 回 值 :
//	参数说明 :
///////////////////////////////////////////////////////////////
uint64 _DBFloat2Bin(uint32 dwHI,uint32 dwLO)
{
DLONG dlData;
uint64 dbValue;
double *dfData;
double dfd;

	dlData = (DLONG)dwHI;
	dlData = (dlData<<32)|dwLO;
	dfData=(double*)&dlData;
	dfd=(*dfData)*10;
	dbValue = (uint64)(dfd);
	return dbValue;
}

long _Float2NAI(uint32 *pdwDD,uint8 byDataType)
{
float32 *fData=(float32*)pdwDD;
long  nai;
float32 fd;
	switch(byDataType)
	{
	case MSF_V: fd=(*fData)*10; break;
	case MSF_C: fd=(*fData)*1000; break;
	case MSF_PE: fd=(*fData)*1000;	break;
	case MSF_P:
	case MSF_PQ: fd=(*fData)*10; break;
	}
	nai=(long)(fd);
	return nai;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : EDMI_Crc16
//	函数功能 : 红相表CRC计算
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 : 2023年1月20日
//	返 回 值 :
//	参数说明 :
///////////////////////////////////////////////////////////////
uint16 EDMI_Crc16(uint8 *pBuf,uint8 byLen)
{
uint16 wRc=0;
uint8 byNo1,byNo2,byTmp;
uint8 *p=pBuf;

	for(byNo1=0;byNo1<byLen;byNo1++)
	{
		byTmp = *p++;
		if(byTmp == DLE)
		{
			byTmp = (*p++)-0x40;
			byNo1++;
		}
		wRc ^= (byTmp<<8);
		for(byNo2=0;byNo2<8;byNo2++)
		{
			if(wRc&0x8000)
			{
				wRc <<= 1;
				wRc ^= 0x1021;
			}
			else
				wRc <<= 1;
		}
	}
	return wRc;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : IncSequence
//	函数功能 : 增加序号
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 : 2023年1月20日
//	返 回 值 : void
//	参数说明 :
///////////////////////////////////////////////////////////////
void IncSequence(TMEDMI *p)
{
uint8 byTmp[2];
uint8 byNo;

	p->wSequence++;
	byTmp[0] = LOBYTE(p->wSequence);
	byTmp[1] = HIBYTE(p->wSequence);
	for(byNo=0;byNo<2;byNo++)
	{
		if((byTmp[byNo]==STX)||(byTmp[byNo]==ETX)||(byTmp[byNo]==DLE)||(byTmp[byNo]==XON)||(byTmp[byNo]==XOFF))
			byTmp[byNo] += 0x40;
	}
	p->wSequence = MW(byTmp[1],byTmp[0]);
}
///////////////////////////////////////////////////////////////
//	函 数 名 : GetEDMIAddr
//	函数功能 : 红相表地址转换
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 : 2023年1月20日
//	返 回 值 : void
//	参数说明 :
///////////////////////////////////////////////////////////////
void GetEDMIAddr(uint32 dwMeterAddr,TSA *psa)
{
uint8 byTemp;
uint8 byNo;
uint32 dwTemp=dwMeterAddr;

	memset(psa,0,sizeof(TSA));
	psa->len = 5;
	for(byNo=0;byNo<(psa->len+1);byNo++)
	{
		byTemp = (uint8)(dwTemp%10);
		dwTemp /= 10;
		byTemp += (uint8)((dwTemp%10)<<4);
		dwTemp /= 10;
		psa->addr[psa->len-byNo] = byTemp;
	}
}
///////////////////////////////////////////////////////////////
//	函 数 名 : Txd_RFrame
//	函数功能 : 发送'R'帧
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 : 2023年1月20日
//	返 回 值 :
//	参数说明 :
///////////////////////////////////////////////////////////////
uint8 Txd_RFrame(TMEDMI *pEDMI,TSA *psa,uint16 wRegNo,uint8 *pBuf)
{
uint8 byFmLen=0;
uint8 byTmp[5];
uint16 wCrc;

	byFmLen = Txd_Head(pEDMI,psa,pBuf);
	pBuf[byFmLen++] = 'R';
	byTmp[0] = HIBYTE(wRegNo);
	byTmp[1] = LOBYTE(wRegNo);
	byFmLen += Txd_Data(byTmp,2,&pBuf[byFmLen]);

	pBuf[byFmLen++] = 'F';

	wCrc = EDMI_Crc16(pBuf,byFmLen);
	byTmp[0] = HIBYTE(wCrc);
	byTmp[1] = LOBYTE(wCrc);
	byFmLen += Txd_Data(byTmp,2,&pBuf[byFmLen]);
	pBuf[byFmLen++] = ETX;
	IncSequence(pEDMI);
	return byFmLen;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : Txd_MFrame
//	函数功能 : 发送'M'帧
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 : 2023年1月20日
//	返 回 值 :
//	参数说明 :
///////////////////////////////////////////////////////////////
uint8 Txd_MFrame(TMEDMI *pEDMI,TSA *psa,uint32 dwRegNo,uint8 *pBuf)
{
uint8 byFmLen=0;
uint8 byTmp[5];
uint16 wCrc;

	byFmLen = Txd_Head(pEDMI,psa,pBuf);
	pBuf[byFmLen++] = 'M';
	byTmp[0] = HHBYTE(dwRegNo);
	byTmp[1] = HLBYTE(dwRegNo);
	byTmp[2] = LHBYTE(dwRegNo);
	byTmp[3] = LLBYTE(dwRegNo);
	byFmLen += Txd_Data(byTmp,4,&pBuf[byFmLen]);
	pBuf[byFmLen++] = 'F';
	wCrc = EDMI_Crc16(pBuf,byFmLen);
	byTmp[0] = HIBYTE(wCrc);
	byTmp[1] = LOBYTE(wCrc);
	byFmLen += Txd_Data(byTmp,2,&pBuf[byFmLen]);

	pBuf[byFmLen++] = ETX;
	IncSequence(pEDMI);
	return byFmLen;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : Txd_MFrameEx
//	函数功能 : 发送'M'帧,可同时读两个不连续的寄存器
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 : 2023年2月11日
//	返 回 值 :
//	参数说明 :
///////////////////////////////////////////////////////////////
uint8 Txd_MFrameEx(TMEDMI *pEDMI,TSA *psa,uint16 wRegNum,uint8 *pBuf)
{
uint8 byFmLen=0;
uint8 byTmp[5];
uint16 wCrc;
uint16 wRegTime;

	byFmLen = Txd_Head(pEDMI,psa,pBuf);
	pBuf[byFmLen++] = 'M';
	byTmp[0] = 0x00;
	byTmp[1] = 0x00;
	byTmp[2] = 0xff;
	byTmp[3] = 0xf0;
	byFmLen += Txd_Data(byTmp,4,&pBuf[byFmLen]);

	byTmp[0] = 0x00;
	byTmp[1] = 0x00;
	byTmp[2] = HIBYTE(wRegNum);
	byTmp[3] = LOBYTE(wRegNum);
	byFmLen += Txd_Data(byTmp,4,&pBuf[byFmLen]);

	wRegTime = (wRegNum&0x0FFF)|0x8000;
	byTmp[0] = 0x00;
	byTmp[1] = 0x00;
	byTmp[2] = HIBYTE(wRegTime);
	byTmp[3] = LOBYTE(wRegTime);
	byFmLen += Txd_Data(byTmp,4,&pBuf[byFmLen]);

	pBuf[byFmLen++] = 'F';
	wCrc = EDMI_Crc16(pBuf,byFmLen);
	byTmp[0] = HIBYTE(wCrc);
	byTmp[1] = LOBYTE(wCrc);
	byFmLen += Txd_Data(byTmp,2,&pBuf[byFmLen]);

	pBuf[byFmLen++] = ETX;
	IncSequence(pEDMI);
	return byFmLen;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : Tx_FRCuvRecord
//	函数功能 : 发送'FR'帧,读负荷记录
//	处理过程 :
//	备    注 :
//	作    者 : 马玉可
//	时    间 : 2023年01月20日
//	返 回 值 : void
//	参数说明 :
///////////////////////////////////////////////////////////////
uint8 Tx_FRCuvRecord(TMEDMI *pEDMI,TSA *psa,uint32 dwRegNum,uint8 *pBuf)
{
uint8 byFmLen=0;
uint8 byTmp[6];
uint16 wCrc;

	byFmLen = Txd_Head(pEDMI,psa,pBuf);
	pBuf[byFmLen++] = 'F';
	pBuf[byFmLen++] = 'R';

	byTmp[0] = HHBYTE(dwRegNum);
	byTmp[1] = HLBYTE(dwRegNum);
	byTmp[2] = LHBYTE(dwRegNum);
	byTmp[3] = LLBYTE(dwRegNum);
	byFmLen += Txd_Data(byTmp,4,&pBuf[byFmLen]);

	//记录序号
	byTmp[0] = HHBYTE(pEDMI->dwBlockOffset);
	byTmp[1] = HLBYTE(pEDMI->dwBlockOffset);
	byTmp[2] = LHBYTE(pEDMI->dwBlockOffset);
	byTmp[3] = LLBYTE(pEDMI->dwBlockOffset);
	byFmLen += Txd_Data(byTmp,4,&pBuf[byFmLen]);
	//记录条数 2字节
	pBuf[byFmLen++] = 0x00;
	pBuf[byFmLen++] = 0x01;
	//记录偏移 2字节
	pBuf[byFmLen++] = 0x00;
	pBuf[byFmLen++] = 0x00;
	//记录大小 2字节
	pBuf[byFmLen++] = 0x00;
	pBuf[byFmLen++] = 0xFF;

	wCrc = EDMI_Crc16(pBuf,byFmLen);
	byTmp[0] = HIBYTE(wCrc);
	byTmp[1] = LOBYTE(wCrc);
	byFmLen += Txd_Data(byTmp,2,&pBuf[byFmLen]);

	pBuf[byFmLen++] = ETX;
	IncSequence(pEDMI);
	return byFmLen;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : _Rxd_Data
//	函数功能 : 接收指定长度的数据
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 : 2023年1月20日
//	返 回 值 :
//	参数说明 :
///////////////////////////////////////////////////////////////
uint8 _Rxd_Data(uint8 *pInBuf,uint8 byLen,uint8 *pOutBuf)
{
uint8 *sp=pInBuf;
uint8 *dp=pOutBuf;
uint8 byFmLen=0;
uint8 byNo;

	for(byNo=0;byNo<byLen;byNo++)
	{
		if(*sp==DLE)
		{
			sp++;
			*dp = (*sp)&0xbf;
			sp++;
			dp++;
			byFmLen += 2;
		}
		else
		{
			*dp = *sp;
			sp++;
			dp++;
			byFmLen++;
		}
	}
	return byFmLen;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : Txd_Data
//	函数功能 : 发送数据（特殊字符处理）
//	处理过程 :
//	备    注 :
//	作    者 : 马玉可
//	时    间 : 2023年1月20日
//	返 回 值 :
//	参数说明 :
///////////////////////////////////////////////////////////////
uint8 Txd_Data(uint8 *pInBuf,uint8 byLen,uint8 *pOutBuf)
{
uint8 *sp=pInBuf;
uint8 *dp=pOutBuf;
uint8 byFmLen=0;
uint8 byNo;

	for(byNo=0;byNo<byLen;byNo++)
	{
		if((*sp==STX)||(*sp==ETX)||(*sp==DLE)||(*sp==XON)||(*sp==XOFF))
		{
			*dp++ = DLE;
			*dp++ = *sp + 0x40;
			sp++;
			byFmLen += 2;
		}
		else
		{
			*dp++ = *sp++;
			byFmLen++;
		}
	}
	return byFmLen;
}
uint8 Txd_Head(TMEDMI *pEDMI,TSA *psa,uint8 *pBuf)
{
uint8 byFmLen=0;
uint8 byTmp[5];
uint32 dwAddr=0;

	dwAddr = DWBcd2Bin(MDW(psa->addr[2],psa->addr[3],psa->addr[4],psa->addr[5]));
	dwAddr += 100000000*WBcd2Bin(MW(psa->addr[0],psa->addr[1]));
	//起始字符
	pBuf[byFmLen++] = STX;
	//扩展命令方式
	pBuf[byFmLen++] = 'E';
	//目的地址（电表地址）
	byTmp[0] = HHBYTE(dwAddr);
	byTmp[1] = HLBYTE(dwAddr);
	byTmp[2] = LHBYTE(dwAddr);
	byTmp[3] = LLBYTE(dwAddr);

	byFmLen += Txd_Data(byTmp,4,&pBuf[byFmLen]);
	//源地址
	pBuf[byFmLen++] = 0x01;
	pBuf[byFmLen++] = 0x2B;
	pBuf[byFmLen++] = 0x16;
	pBuf[byFmLen++] = 0x68;
	//序号
	byTmp[0]  = HIBYTE(pEDMI->wSequence);
	byTmp[1]  = LOBYTE(pEDMI->wSequence);
	byFmLen += Txd_Data(byTmp,2,&pBuf[byFmLen]);
	return 	byFmLen;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : Tx_Logon
//	函数功能 : 登录电表
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 :2023年1月20日
//	返 回 值 :
//	参数说明 :
///////////////////////////////////////////////////////////////
uint32 Tx_Logon(TMEDMI *pEDMI,TSA *pSA,uint8 *pOut)
{
uint8 byFmLen=0;
uint8 byTmp[5];
uint16 wCrc;

	byFmLen	= Txd_Head(pEDMI,pSA,pOut);

	pOut[byFmLen++]	= 'L';
	memcpy(&pOut[byFmLen],EDMI_NAME,strlen(EDMI_NAME));
	byFmLen += strlen(EDMI_NAME);

    pOut[byFmLen++]	= ',';

    memcpy(&pOut[byFmLen],EDMI_PASS,strlen(EDMI_PASS));
	byFmLen += strlen(EDMI_PASS);
    pOut[byFmLen++]	= '\0';
	//CRC校验
	wCrc	 = EDMI_Crc16(pOut,byFmLen);
	byTmp[0] = HIBYTE(wCrc);
	byTmp[1] = LOBYTE(wCrc);
	byFmLen	 += Txd_Data(byTmp,2,&pOut[byFmLen]);
	//结束标志
   	pOut[byFmLen++]	= ETX;
	IncSequence(pEDMI);
	return byFmLen;
}

uint32 Tx_LogOff(TMEDMI *pEDMI,TSA *pSA,uint8 *pOut)
{
uint8 byFmLen=0;
uint8 byTmp[3];
uint16 wCrc;
	
	byFmLen	= Txd_Head(pEDMI,pSA,pOut);
	pOut[byFmLen++]	= 'X';
	wCrc	 = EDMI_Crc16(pOut,byFmLen);
	byTmp[0] = HIBYTE(wCrc);
	byTmp[1] = LOBYTE(wCrc);
	byFmLen	 += Txd_Data(byTmp,2,&pOut[byFmLen]);
   	pOut[byFmLen++]	= ETX;
	IncSequence(pEDMI);
	return byFmLen;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : Set_EDMITime
//	函数功能 : 同步日期时间
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 : 2023年2月5日
//	返 回 值 :
//	参数说明 :
///////////////////////////////////////////////////////////////
uint8 Set_EDMITime(TMEDMI *pEDMI,TSA *pSA,uint8 *pOut)
{
uint8 byFmLen=0;
uint8 byTmp[5];
uint16 wCrc;
TTime syncTime;

	GetTime(&syncTime);
	byFmLen	= Txd_Head(pEDMI,pSA,pOut);
	pOut[byFmLen++]	= 'W';
	pOut[byFmLen++]	= 0xf0;
    pOut[byFmLen++]	= 0x10;
	if(pEDMI->byStep==MSF_SYNCDATE)
	{
		pOut[byFmLen++]	= 0x50;
		byTmp[0] = syncTime.Day;
		byTmp[1] = syncTime.Mon;
		byTmp[2] = (uint8)(syncTime.wYear%100);
		pEDMI->byStep=MSF_SYNCTIME;
	}
	else
	{
		pOut[byFmLen++]	= 0x51;
		byTmp[0] = syncTime.Hour;
		byTmp[1] = syncTime.Min;
		byTmp[2] = syncTime.Sec;
	}
	byFmLen	 += Txd_Data(byTmp,3,&pOut[byFmLen]);
	wCrc = EDMI_Crc16(pOut,byFmLen);
	byTmp[0] = HIBYTE(wCrc);
	byTmp[1] = LOBYTE(wCrc);
	byFmLen	+= Txd_Data(byTmp,2,&pOut[byFmLen]);
   	pOut[byFmLen++]	= ETX;
	IncSequence(pEDMI);
	return byFmLen;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : real_OAD2Reg
//	函数功能 : OAD转换为寄存器地址
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 :2023年1月20日
//	返 回 值 :
//	参数说明 : 	*pDataType: 数据类型
///////////////////////////////////////////////////////////////
BOOL real_OAD2Reg(TMEDMI *pEdmi,uint32 dwOAD,uint16 *pRegNo,uint8 *pDataType)
{
uint8 byI,byJ;
uint16 wOI = HIWORD(dwOAD);

	for(byI=0;byI<ArraySize(Reg_Array);byI++)
	{
		if(wOI==HIWORD(Reg_Array[byI].oadd))
		{
			*pRegNo = Reg_Array[byI].wRegNo;
			*pDataType = Reg_Array[byI].byDataType;
			pEdmi->byRealNum = 0;
			pEdmi->byRegFlag = 0;
			memset(&pEdmi->wRegNum[0],0,sizeof(pEdmi->wRegNum));
			switch(*pDataType)
			{
			case MSF_ACI:
			case MSF_RCI:
				pEdmi->byExpectNum=5;
				for( byJ=0; byJ<(pEdmi->byExpectNum-1); byJ++)
				{
					pEdmi->wRegNum[byJ] = ((*pRegNo)&0xFFF0)|byJ;
					pEdmi->byRegFlag |= (1<<byJ);
				}
				return TRUE;
			case MSF_V:
				pEdmi->byExpectNum=3;
				for( byJ=1; byJ<pEdmi->byExpectNum; byJ++)
				{
					pEdmi->wRegNum[byJ-1] = ((*pRegNo)&0xF000)|byJ;
					pEdmi->byRegFlag |= (1<<(byJ-1));
				}
				return TRUE;
			case MSF_C:
				pEdmi->byExpectNum=3;
				for( byJ=1; byJ<pEdmi->byExpectNum; byJ++)
				{
					pEdmi->wRegNum[byJ-1] = ((*pRegNo)&0xF0F0)|byJ;
					pEdmi->byRegFlag |= (1<<(byJ-1));
				}
				return TRUE;
			case MSF_P:
			case MSF_PQ:
				pEdmi->byExpectNum=4;
				for( byJ=0; byJ<(pEdmi->byExpectNum-1); byJ++)
				{
					pEdmi->wRegNum[byJ] = ((*pRegNo)&0xF0F0)|byJ;
					pEdmi->byRegFlag |= (1<<byJ);
				}
				return TRUE;
			case MSF_XL:
				pEdmi->byExpectNum=5;
				for( byJ=0; byJ<(pEdmi->byExpectNum-1); byJ++)
				{
					pEdmi->wRegNum[byJ] = ((*pRegNo)&0xFFF0)|byJ;
					pEdmi->byRegFlag |= (1<<byJ);
				}
				return TRUE;
			case MSF_PE: pEdmi->byExpectNum=1; return TRUE;
			case MSF_TIME:
				pEdmi->byExpectNum = 2;
				pEdmi->wRegNum[0] = 0xF011;
				pEdmi->byRegFlag = BIT0;
				return TRUE;
			}
		}
	}
	return FALSE;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : writ2DBCenter
//	函数功能 : 写数据中心
//	处理过程 : 将各费率组合后写数据中心
//	备    注 :
//	作    者 :
//	时    间 :2023年1月20日
//	返 回 值 :
//	参数说明 :
///////////////////////////////////////////////////////////////
void writ2DBCenter(HPARA pPara,uint16 wMPNo)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMEDMI *pApp=(TMEDMI *)pFramePara->App;
uint8 byNo,len=0,len1=0;
uint8 data[100],data2[100];
uint16 wTemp;
uint32 dwOAD,dwData;
int32 tlong;
short shtemp;
TTime tTime;
DATETIME_S dtime;

	pFramePara->rxValid=1;
	memset(data,0,sizeof(data));
	if((pFramePara->dwMainOad==0x50040200)&&(pApp->byFreshFrzTime==0))
	{
		pApp->byFreshFrzTime = 1;
		Sec2Time(pFramePara->dwDataReqTime,&tTime);
		data[len++] = dt_datetime_s;
		dtime.year  = tTime.wYear;
		dtime.month = tTime.Mon;
		dtime.day   = tTime.Day;
		dtime.hour  = tTime.Hour;
		dtime.minute = tTime.Min;
		dtime.second = 0;
		len	+= gdw698buf_DATETIME_S(&data[len],&dtime,TD21);
		gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad,0x20210200,data,len);
		len = 0;
	}
	data[len++] = dt_array;
	data[len++] = pApp->byRealNum;
	if((pApp->byDataType==MSF_RCI) || (pApp->byDataType==MSF_ACI))
	{
		data2[len1++] = dt_array;
		data2[len1++] = pApp->byRealNum;
	}
	dwOAD = (pApp->txOAD&0xFFFFFF00);
	for(byNo=0;byNo<pApp->byRealNum;byNo++)
	{
		if(pApp->byDataType==MSF_RCI)
		{//正无、反无
			dwOAD &= 0xFFFF00FF;
			dwOAD |= (0x04<<8);
			data[len++] = dt_long64;
			len	+= gdw698Buf_long64(&data[len],(int64 *)&pApp->tempData[byNo],TD21);
			//低精度
			data2[len1++] = dt_double_long;
			tlong = (int32)(pApp->tempData[byNo]/100);
			len1	+= gdw698Buf_double_long(&data2[len1],&tlong,TD21);
		}
		else if(pApp->byDataType==MSF_ACI)
		{//正有、反有、1-4象限
			dwOAD &= 0xFFFF00FF;
			dwOAD |= (0x04<<8);
			data[len++] = dt_long64_unsigned;
			len	+= gdw698Buf_long64_unsigned(&data[len],&pApp->tempData[byNo],TD21);
			//低精度
			data2[len1++] = dt_double_long_unsigned;
			dwData = (uint32)(pApp->tempData[byNo]/100);
			len1	+= gdw698Buf_double_long_unsigned(&data2[len1],&dwData,TD21);
		}
		else if((pApp->byDataType==MSF_C)||(pApp->byDataType==MSF_P)||(pApp->byDataType==MSF_PQ))
		{//电流、有无功率
			tlong = (int32)pApp->tempData[byNo];
			data[len++] = dt_double_long;
			len	+= gdw698Buf_double_long(&data[len],&tlong,TD21);
		}
		else if(pApp->byDataType==MSF_V)
		{//电压
			wTemp = (uint16)pApp->tempData[byNo];
			data[len++] = dt_long_unsigned;
			len	+= gdw698Buf_long_unsigned(&data[len],&wTemp,TD21);
		}
		else if(pApp->byDataType==MSF_PE)
		{
			shtemp = (short)pApp->tempData[byNo];
			data[len++] = dt_long;
			len	+= gdw698Buf_long(&data[len],&shtemp,TD21);
		}
		else if(pApp->byDataType==MSF_XL)
		{
			data[len++] = dt_structure;
			data[len++] = 2;
			if((dwOAD==0x10100200) || (dwOAD==0x10200200))
			{
				data[len++] = dt_double_long_unsigned;
				len += gdw698Buf_double_long_unsigned(&data[len],&pApp->meterXL[byNo].xlValue,TD21);
			}
			else
			{
				tlong = (int32)pApp->meterXL[byNo].xlValue;
				data[len++] = dt_double_long;
				len += gdw698Buf_double_long(&data[len],&tlong,TD21);
			}
			data[len++] = dt_datetime_s;
			dtime.year  = pApp->meterXL[byNo].xlTime.wYear;
			dtime.month = pApp->meterXL[byNo].xlTime.Mon;
			dtime.day   = pApp->meterXL[byNo].xlTime.Day;
			dtime.hour  = pApp->meterXL[byNo].xlTime.Hour;
			dtime.minute= pApp->meterXL[byNo].xlTime.Min;
			dtime.second= pApp->meterXL[byNo].xlTime.Sec;
			len	+= gdw698buf_DATETIME_S(&data[len],&dtime,TD21);
		}
	}
	gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad,dwOAD,data,len);
	if(len1)
		gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad,((dwOAD&0xFFFF00FF)|0x200),data2,len1);
}

void EdmiRx_Date(HPARA pPara,uint16 wMPNo,uint16 wRegType,uint8 *pDateBuf)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMEDMI *pApp=(TMEDMI *)pFramePara->App;
TMEDMIFmRx *pRxFm = (TMEDMIFmRx *)pDateBuf;
uint8 byTemp[5];
uint8 byLen=0;
DATETIME_S dtime;
uint8 data[20] = {0};
TTime tTime1;
uint32 dwTime;

	pApp->dwDataRPtr += _Rxd_Data(&pRxFm->byData[pApp->dwDataRPtr],3,byTemp);
	if(wRegType==0xF010)
	{
		pApp->meterTime.wYear = byTemp[2] + 2000;
		pApp->meterTime.Mon   = byTemp[1];
		pApp->meterTime.Day   = byTemp[0];
	}
	else
	{
		pFramePara->rxValid=1;
		pApp->meterTime.Hour = byTemp[0];
		pApp->meterTime.Min  = byTemp[1];
		pApp->meterTime.Sec  = byTemp[2];
		pApp->meterTime.wMSec= 0;
		data[byLen++] = dt_datetime_s;
		dtime.year = pApp->meterTime.wYear;
		dtime.month= pApp->meterTime.Mon;
		dtime.day  = pApp->meterTime.Day;
		dtime.hour = pApp->meterTime.Hour;
		dtime.minute=pApp->meterTime.Min;
		dtime.second=pApp->meterTime.Sec;
		byLen	+= gdw698buf_DATETIME_S(&data[byLen],&dtime,TD21);
		gdw698_write_record(wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad,(pApp->txOAD&0xFFFFFF00),data,byLen);
		GetTime(&tTime1);
		dwTime = abs(Time2Sec(&pApp->meterTime)-Time2Sec(&tTime1));
		if(dwTime>300)
		{
			pApp->byStep = MSF_SYNCDATE;
			pApp->bSetTime = TRUE;
		}
	}
}

void EdmiRx_Real(HPARA pPara,uint16 wMPNo,uint16 wRegType,uint8 *pDateBuf)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMEDMI *pApp=(TMEDMI *)pFramePara->App;
TMEDMIFmRx *pRxFm = (TMEDMIFmRx *)pDateBuf;
uint8 byTemp[10];
uint32 dwData;
long lValue;

	pApp->dwDataRPtr += _Rxd_Data(&pRxFm->byData[pApp->dwDataRPtr],4,byTemp);
	dwData = MDW(byTemp[0],byTemp[1],byTemp[2],byTemp[3]);
	if((pApp->byDataType==MSF_ACI) || (pApp->byDataType==MSF_RCI))
	{
		dwData = _Float2Bin(&dwData);
		dwData = dwData/10 + ((dwData%10)/5);//丢掉最后1位,四舍五入
		pApp->tempData[pApp->byRealNum%5] = dwData;
	}
	else
	{
		lValue = _Float2NAI(&dwData,pApp->byDataType);
		pApp->tempData[pApp->byRealNum%5] = lValue;
	}
	pApp->byRealNum++;
	if(pApp->byExpectNum == pApp->byRealNum)
		writ2DBCenter(pFramePara,wMPNo);
}

void _rx_CurveCycle(TMEDMI *pEdmi,uint8 *pBuf)
{
TMEDMIFmRx *pRxFm = (TMEDMIFmRx *)pBuf;
uint8 byTemp[5];
uint32 dwTemp;

	pEdmi->dwDataRPtr += _Rxd_Data(&pRxFm->byData[pEdmi->dwDataRPtr],4,byTemp);
	dwTemp = MDW(byTemp[0],byTemp[1],byTemp[2],byTemp[3]);
	dwTemp /=60;
	pEdmi->wCurveInterval = (uint16)dwTemp;
	pEdmi->byStep = MSF_CHANNEL_CNT;
}

void _rx_Channel(TMEDMI *pEdmi,uint8 *pBuf)
{
TMEDMIFmRx *pRxFm = (TMEDMIFmRx *)pBuf;
uint8 byTemp[5];

	pEdmi->dwDataRPtr += _Rxd_Data(&pRxFm->byData[pEdmi->dwDataRPtr],1,byTemp);
	pEdmi->byChannelNum = byTemp[0];
	pEdmi->byStep = MSF_CHAN_TYPE;
	pEdmi->dwReadFlag = 0;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : _rx_CuvStartTime
//	函数功能 : 负荷记录起始时间
//	处理过程 :
//	备    注 : 0305f020 返回的起始时间格式为dd-mm-yy hh:mm:ss
//	作    者 :
//	时    间 :2023年2月8日
//	返 回 值 :
//	参数说明 :
///////////////////////////////////////////////////////////////
void _rx_CuvStartTime(TMEDMI *pEdmi,uint8 *pBuf)
{
TMEDMIFmRx *pRxFm = (TMEDMIFmRx *)pBuf;
uint8 byTemp[7];

	pEdmi->dwDataRPtr += _Rxd_Data(&pRxFm->byData[pEdmi->dwDataRPtr],6,byTemp);
	pEdmi->curveStartTime.wYear = byTemp[2]+2000;
	pEdmi->curveStartTime.Mon = byTemp[1];
	pEdmi->curveStartTime.Day   = byTemp[0];
	pEdmi->curveStartTime.Hour  = byTemp[3];
	pEdmi->curveStartTime.Min   = byTemp[4];
	pEdmi->curveStartTime.Sec   = byTemp[5];
	pEdmi->curveStartTime.wMSec = 0;
	pEdmi->byStep = MSF_CURVERECORD;
}

BOOL _channel2OAD(uint8 byIndex,uint8 *pType,uint32 *pObj)
{
BOOL bRes=TRUE;

	if((byIndex==0) ||(byIndex==1)||((byIndex>=4)&&(byIndex<=7)))
	{
		*pType = MSF_ACI;
		*pObj  = 0x00000400 + ((byIndex+1)<<20);
	}
	else if((byIndex==2) ||(byIndex==3))
	{
		*pType = MSF_RCI;
		*pObj  = 0x00000400 + ((byIndex+1)<<20);
	}
	else if((byIndex>=8)&&(byIndex<=10))
	{
		*pType = MSF_V;
		*pObj  = 0x20000201 + (byIndex-8);
	}
	else if((byIndex>=11)&&(byIndex<=13))
	{
		*pType = MSF_C;
		*pObj  = 0x20010201 + (byIndex-11);
	}
	else if((byIndex>=14)&&(byIndex<=17))
	{
		*pType = MSF_P;
		*pObj  = 0x20040201 + (byIndex-14);
	}
	else if((byIndex>=18)&&(byIndex<=21))
	{
		*pType = MSF_PQ;
		*pObj  = 0x20050201 + (byIndex-18);
	}
	else if((byIndex>=22)&&(byIndex<=25))
	{
		*pType = MSF_PE;
		*pObj  = 0x200A0201 + (byIndex-22);
	}
	else
		bRes = FALSE;
	return bRes;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _original2Bin
//	函数功能 : 负荷记录原始数据到bin
//	处理过程 :
//	备    注 :
//	作    者 : 马玉可
//	时    间 :2023年2月8日
//	返 回 值 :
//	参数说明 : byOffset:电能or遥测量,byFormat:数据格式,byType:遥测量类型
///////////////////////////////////////////////////////////////
uint8 _original2Bin(uint8 byOffset,uint8 byFormat,uint8 byType,uint32 *pdwData,uint64 *pLData,uint8 *pBuf)
{
uint8 byLen,Buf[10];
uint32 dwHIData,dwLOData=0;

	memset(Buf,0,sizeof(Buf));
	if(byFormat == 'D')//双精度
	{
		byLen = _Rxd_Data(pBuf,8,Buf);
		dwHIData = MDW(Buf[0],Buf[1],Buf[2],Buf[3]);
		dwLOData = MDW(Buf[4],Buf[5],Buf[6],Buf[7]);
		*pLData   = _DBFloat2Bin(dwHIData,dwLOData);
	}
	else
	{
		byLen = _Rxd_Data(pBuf,4,Buf);
		dwLOData = MDW(Buf[0],Buf[1],Buf[2],Buf[3]);
		if(byOffset<8)//电能
			*pdwData = _Float2Bin(&dwLOData);
		else//遥测量
			*pdwData = _Float2NAI(&dwLOData,byType);
	}
	return byLen;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _ycDataNormalize
//	函数功能 : 遥测数据规整
//	处理过程 :
//	备    注 : 按总 A B C
//	作    者 : 马玉可
//	时    间 :2023年2月8日
//	返 回 值 :
//	参数说明 :
///////////////////////////////////////////////////////////////
uint8 _ycDataNormalize(uint16 wOI,uint8 byClass,uint8 byFlag,uint32 *pdwData,uint8 *pBuf)
{
uint8 byI,byLen=0;
uint8 Buf[100];
uint16 wTemp;
int32 intValue;
short stmp;
uint8 byNum=byClass;

	Buf[byLen++] = dt_array;
	Buf[byLen++] = byNum;
	for(byI=0;byI<byNum;byI++)
	{
		if(byFlag&(1<<byI))
		{
			if(wOI==0x2000)
			{
				wTemp = (uint16)pdwData[byI];
				Buf[byLen++] = dt_long_unsigned;
				byLen	+= gdw698Buf_long_unsigned(&Buf[byLen],&wTemp,TD21);
			}
			else if((wOI==0x2001)||(wOI==0x2004)||(wOI==0x2005))
			{
				intValue = (int32)pdwData[byI];
				Buf[byLen++] = dt_double_long;
				byLen	+= gdw698Buf_double_long(&Buf[byLen],&intValue,TD21);
			}
			else if(wOI==0x200A)
			{
				stmp = (short)pdwData[byI];
				Buf[byLen++] = dt_long;
				byLen	+= gdw698Buf_long(&Buf[byLen],&stmp,TD21);
			}
		}
		else
			Buf[byLen++] = dt_null;
	}
	memcpy(pBuf,Buf,byLen);
	return byLen;
}

void _rx_CurveRecord(HPARA pPara,uint16 wMPSeq,uint8 *pDateBuf)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMEDMI *pApp=(TMEDMI *)pFramePara->App;
TMEDMIFmRx *pRxFm = (TMEDMIFmRx *)pDateBuf;
uint8 data[100],data2[100];
uint8 len=0,len2=0;
uint8 byMaskFlag=0;
uint8 byI,byDataType;
uint8 byTypeIndex;
uint8 byOffset,byClassNo;
uint16 wTemp;
uint16 wOIOld=0,wOINew=0;
uint32 dwData=0;
uint32 dwOAD,dwTmpOAD;
uint32 arrayData[4];
int32 intValue;
uint64 dbData;
TTime SaveTime={0};
DATETIME_S dtime;
BOOL bNeedSave=FALSE;

	pApp->dwDataRPtr += _Rxd_Data(&pRxFm->byData[pApp->dwDataRPtr],4,data);
	dwData = MDW(data[0],data[1],data[2],data[3]);//块偏移
	if( dwData!=pApp->dwBlockOffset)
		return;
	//计算曲线存储时间
	dwData = pApp->wCurveInterval*dwData + Time2Min(&pApp->curveStartTime);
	Min2Time(dwData,&SaveTime);
	pApp->dwDataRPtr += _Rxd_Data(&pRxFm->byData[pApp->dwDataRPtr],2,data); //记录条数
	pApp->dwDataRPtr += _Rxd_Data(&pRxFm->byData[pApp->dwDataRPtr],2,data);//记录偏移量
	pApp->dwDataRPtr += _Rxd_Data(&pRxFm->byData[pApp->dwDataRPtr],2,data);
	wTemp = MW(data[0],data[1]);//本记录总字节
	pApp->dwDataRPtr += _Rxd_Data(&pRxFm->byData[pApp->dwDataRPtr],2,data);
	wTemp = MW(data[0],data[1]);//负荷记录状态字
	if(wTemp&BIT1)// bit1时 no data
	{
		return;
	}
	pFramePara->rxValid	= 1;
	data[len++] = dt_datetime_s;
	dtime.year  = SaveTime.wYear;
	dtime.month = SaveTime.Mon;
	dtime.day   = SaveTime.Day;
	dtime.hour  = SaveTime.Hour;
	dtime.minute = SaveTime.Min;
	dtime.second = 0;
	len	+= gdw698buf_DATETIME_S(&data[len],&dtime,TD21);
	gdw698_write_record(wMPSeq,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad, 0x20210200, data, len);
	for( byI=0; byI<pApp->byChannelNum; byI++ )
	{
		byTypeIndex = pApp->byCurveType[byI];
		if(!_channel2OAD(byTypeIndex,&byDataType,&dwOAD))
			continue;
		wOINew = HIWORD(dwOAD);
		dwData = 0;
		dbData = 0;
		pApp->dwDataRPtr += _original2Bin(byTypeIndex,pApp->byChannelType[byI],byDataType,&dwData,&dbData,&pRxFm->byData[pApp->dwDataRPtr]);
		if((wOIOld!=wOINew) && wOIOld)
		{
			oi2class(wOIOld,&byClassNo);
			if(byClassNo>1)
			{
				len = _ycDataNormalize(wOIOld,byClassNo,byMaskFlag,arrayData,data);
				byMaskFlag = 0;
				bNeedSave = TRUE;
				dwTmpOAD = (wOIOld<<16) + 0x200;
			}
			else
				dwTmpOAD = (wOIOld<<16) +0x400;
			if(bNeedSave)
			{
				gdw698_write_record(wMPSeq,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad, dwTmpOAD, data, len);
				if(len2)
					gdw698_write_record(wMPSeq,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad, (dwTmpOAD&0xFFFF00FF)+0x0200, data2, len2);
			}
			bNeedSave = FALSE;
		}
		len = len2 = 0;
		wOIOld = wOINew;
		oi2class(wOINew,&byClassNo);
		if((byClassNo==3) || (byClassNo==4))
			byOffset = LLBYTE(dwOAD)-1;
		switch(wOIOld)
		{
		case 0x0010:
		case 0x0020:
		case 0x0050:
		case 0x0060:
		case 0x0070:
		case 0x0080:
			data[len++] = dt_array;
			data[len++] = 1;
			data[len++] = dt_long64_unsigned;
			len	+= gdw698Buf_long64_unsigned(&data[len],&dbData,TD21);
			data2[len2++] = dt_array;
			data2[len2++] = 1;
			data2[len2++] = dt_double_long_unsigned;
			dwData = (uint32)(dbData/100);
			len2 += gdw698Buf_double_long_unsigned(&data2[len2],&dwData,TD21);
			bNeedSave = TRUE;
			break;
		case 0x0030:
		case 0x0040:
			data[len++] = dt_array;
			data[len++] = 1;
			data[len++] = dt_long64;
			len	+= gdw698Buf_long64(&data[len],(DLONG*)&dbData,TD21);
			data2[len2++] = dt_array;
			data2[len2++] = 1;
			data2[len2++] = dt_double_long;
			intValue = (int32)(dbData/100);
			len2 += gdw698Buf_double_long(&data2[len2],&intValue,TD21);
			bNeedSave = TRUE;
			break;
		case 0x2000:
		case 0x2001:
		case 0x2004:
		case 0x2005:
		case 0x200A:
			arrayData[byOffset] = dwData;
			byMaskFlag |= (1<<byOffset);
			break;
		default:break;
		}
		if(byI==(pApp->byChannelNum-1))/*****最后一个OAD*******/
		{
			if(byClassNo>1)
			{
				len = _ycDataNormalize(wOIOld,byClassNo,byMaskFlag,arrayData,data);
				bNeedSave = TRUE;
				dwTmpOAD = (wOIOld<<16) + 0x200;
			}
			else
				dwTmpOAD = (wOIOld<<16) +0x400;
			if(bNeedSave)
			{
				gdw698_write_record(wMPSeq,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad,dwTmpOAD,data,len);
				if(len2)
					gdw698_write_record(wMPSeq,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad, (dwTmpOAD&0xFFFF00FF)+0x0200,data2,len2);
			}
		}
	}
}
//通道配置
void _rx_ChannelCfg(TMEDMI *pEdmi,uint16 wMPNo,uint16 wRegNo,uint8 *pBuf)
{
TMEDMIFmRx *pRxFm = (TMEDMIFmRx *)pBuf;
char byBuf[50];
uint8 byRegNo;

	byRegNo = wRegNo&0xFF;
	byRegNo -= 1;
	if(byRegNo>25)
		return;
	pEdmi->dwDataRPtr += _Rxd_Data(&pRxFm->byData[pEdmi->dwDataRPtr],40,(uint8 *)byBuf);
	if(0==strcmp(byBuf,"Export Wh Total"))
	{//正有
		pEdmi->byCurveType[byRegNo] = 0;
	}
	else if((0 == strcmp(byBuf,"Total Energy Wh++ @RUnified")) || (0 == strcmp(byBuf,"Total Energy Wh++")))
	{
		pEdmi->byCurveType[byRegNo] = 0;
	}
	else if(0 == strcmp(byBuf,"Total Energy W+ @RUnified"))
	{
		pEdmi->byCurveType[byRegNo] = 0;
	}
	else if(0==strcmp(byBuf,"Import Wh Total"))
	{//反有
		pEdmi->byCurveType[byRegNo] = 1;
	}
	else if(0 == strcmp(byBuf,"Total Energy W- @RUnified"))
	{
		pEdmi->byCurveType[byRegNo] = 1;
	}
	else if((0 == strcmp(byBuf,"Total Energy Wh-- @RUnified")) || (0 == strcmp(byBuf,"Total Energy Wh--")))
	{
		pEdmi->byCurveType[byRegNo] = 1;
	}
	else if(0==strcmp(byBuf,"Export varh Total"))
	{//正无
		pEdmi->byCurveType[byRegNo] = 2;
	}
	else if(0 == strcmp(byBuf,"Total Energy Q+ @RUnified"))
	{
		pEdmi->byCurveType[byRegNo] = 2;
	}
	else if((0 == strcmp(byBuf,"Total Energy Varh++ @RUnified")) || (0 == strcmp(byBuf,"Total Energy varh++")))
	{
		pEdmi->byCurveType[byRegNo] = 2;
	}
	else if(0 == strcmp(byBuf,"Total Energy var++ @RUnified"))
	{
		pEdmi->byCurveType[byRegNo] = 32;
	}
	else if(0==strcmp(byBuf,"Import varh Total"))
	{//反无
		pEdmi->byCurveType[byRegNo] = 3;
	}
	else if(0 == strcmp(byBuf,"Total Energy Q- @RUnified"))
	{
		pEdmi->byCurveType[byRegNo] = 3;
	}
	else if((0 == strcmp(byBuf,"Total Energy Varh-- @RUnified"))  || (0 == strcmp(byBuf,"Total Energy varh--")))
	{
		pEdmi->byCurveType[byRegNo] = 3;
	}
	else if(0 == strcmp(byBuf,"Total Energy var-- @RUnified"))
	{
		pEdmi->byCurveType[byRegNo] = 3;
	}
	else if(0==strcmp(byBuf,"Q1 varh Total"))
	{//1象限
		pEdmi->byCurveType[byRegNo] = 4;
	}
	else if((0 == strcmp(byBuf,"Total Energy Q1 @RUnified")) || (0 == strcmp(byBuf,"Total Energy Q1")))
	{
		pEdmi->byCurveType[byRegNo] = 4;
	}
	else if(0==strcmp(byBuf,"Q2 varh Total"))
	{//2象限
		pEdmi->byCurveType[byRegNo] = 5;
	}
	else if((0 == strcmp(byBuf,"Total Energy Q2 @RUnified")) || (0 == strcmp(byBuf,"Total Energy Q2")))
	{
		pEdmi->byCurveType[byRegNo] = 5;
	}
	else if(0==strcmp(byBuf,"Q3 varh Total"))
	{//3象限
		pEdmi->byCurveType[byRegNo] = 6;
	}
	else if((0 == strcmp(byBuf,"Total Energy Q3 @RUnified")) || (0 == strcmp(byBuf,"Total Energy Q3")))
	{
		pEdmi->byCurveType[byRegNo] = 6;
	}
	else if(0==strcmp(byBuf,"Q4 varh Total"))
	{//4象限
		pEdmi->byCurveType[byRegNo] = 7;
	}
	else if((0 == strcmp(byBuf,"Total Energy Q4 @RUnified")) || (0 == strcmp(byBuf,"Total Energy Q4")))
	{
		pEdmi->byCurveType[byRegNo] = 7;
	}
	else if((0==strcmp(byBuf,"Avg Voltage Ph-A")) || (0==strcmp(byBuf,"Voltage Ph-A")))
	{//A电压
		pEdmi->byCurveType[byRegNo] = 8;
	}
	else if((0==strcmp(byBuf,"Avg Voltage Ph-B")) || (0==strcmp(byBuf,"Voltage Ph-B")))
	{//B电压
		pEdmi->byCurveType[byRegNo] = 9;
	}
	else if((0==strcmp(byBuf,"Avg Voltage Ph-C")) || (0==strcmp(byBuf,"Voltage Ph-C")))
	{//C电压
		pEdmi->byCurveType[byRegNo] = 10;
	}
	else if((0==strcmp(byBuf,"Avg Current Ph-A")) || (0==strcmp(byBuf,"Current Ph-A")))
	{//A电流
		pEdmi->byCurveType[byRegNo] = 11;
	}
	else if((0==strcmp(byBuf,"Avg Current Ph-B")) || (0==strcmp(byBuf,"Current Ph-B")))
	{//B电流
		pEdmi->byCurveType[byRegNo] = 12;
	}
	else if((0==strcmp(byBuf,"Avg Current Ph-C")) || (0==strcmp(byBuf,"Current Ph-C")))
	{//C电流
		pEdmi->byCurveType[byRegNo] = 13;
	}
	else if((0==strcmp(byBuf,"Avg Watts Total")) || (0==strcmp(byBuf,"W Total")))
	{//总有功功率
		pEdmi->byCurveType[byRegNo] = 14;
	}
	else if(0==strcmp(byBuf,"Avg Watts Ph-A"))
	{//A
		pEdmi->byCurveType[byRegNo] = 15;
	}
	else if(0==strcmp(byBuf,"Avg Watts Ph-B"))
	{//B
		pEdmi->byCurveType[byRegNo] = 16;
	}
	else if(0==strcmp(byBuf,"Avg Watts Ph-C"))
	{//C
		pEdmi->byCurveType[byRegNo] = 17;
	}
	else if((0==strcmp(byBuf,"Avg var Total")) || (0==strcmp(byBuf,"var Total")))
	{//总无功功率
		pEdmi->byCurveType[byRegNo] = 18;
	}
	else if(0==strcmp(byBuf,"Avg var Ph-A"))
	{//A
		pEdmi->byCurveType[byRegNo] = 19;
	}
	else if(0==strcmp(byBuf,"Avg var Ph-B"))
	{//B
		pEdmi->byCurveType[byRegNo] = 20;
	}
	else if(0==strcmp(byBuf,"Avg var Ph-C"))
	{//C
		pEdmi->byCurveType[byRegNo] = 21;
	}
	else if((0==strcmp(byBuf,"Avg Power Factor Total")) || (0==strcmp(byBuf,"Power Factor ")))//四川红相后面有空格
	{//功率因数
		pEdmi->byCurveType[byRegNo] = 22;
	}
	pEdmi->byRealNum++;
	if(pEdmi->byRealNum==pEdmi->byChannelNum)
	{
		pEdmi->byRealNum = 0;
		pEdmi->dwReadFlag = 0;
		pEdmi->byStep = MSF_CHAN_SCALE;
	}
}
///////////////////////////////////////////////////////////////
//	函 数 名 : _rx_DataType
//	函数功能 : 通道数据类型
//	处理过程 :
//	备    注 : D:双精度,F:浮点,H:十六进制
//	作    者 :
//	时    间 :2023年1月20日
//	返 回 值 :
//	参数说明 :
///////////////////////////////////////////////////////////////
void _rx_DataType(TMEDMI *pEdmi,uint16 wMPNo,uint16 wRegNo,uint8 *pBuf)
{
TMEDMIFmRx *pRxFm = (TMEDMIFmRx *)pBuf;
uint8 byTemp[2];
uint8 byRegNo;

	byRegNo = wRegNo&0xFF;
	byRegNo -= 1;
	if(byRegNo>25)
		return;
	pEdmi->dwDataRPtr += _Rxd_Data(&pRxFm->byData[pEdmi->dwDataRPtr],1,byTemp);
	pEdmi->byChannelType[byRegNo] = byTemp[0];
	pEdmi->byRealNum++;
	if(pEdmi->byRealNum==pEdmi->byChannelNum)
	{
		pEdmi->byRealNum = 0;
		pEdmi->dwReadFlag = 0;
		pEdmi->byStep = MSF_CHAN_CFG;
	}
}
//通道比例系数
void _rx_scale(TMEDMI *pEdmi,uint16 wMPNo,uint16 wRegNo,uint8 *pBuf)
{
TMEDMIFmRx *pRxFm = (TMEDMIFmRx *)pBuf;
uint8 byTemp[5];
uint8 byRegNo;
uint32 dwScale;

	byRegNo = wRegNo&0xFF;
	byRegNo -= 1;
	if(byRegNo>25)
		return;
	 pEdmi->dwDataRPtr += _Rxd_Data(&pRxFm->byData[pEdmi->dwDataRPtr],4,byTemp);
	 dwScale = MDW(byTemp[0],byTemp[1],byTemp[2],byTemp[3]);
	 pEdmi->dwScale[byRegNo] = _Float2Bin(&dwScale)/100;
	 pEdmi->byRealNum++;
	 if(pEdmi->byRealNum==pEdmi->byChannelNum)
	 {
		 pEdmi->byRealNum = 0;
		 pEdmi->dwReadFlag = 0;
		 pEdmi->byStep = MSF_CURVETIME;
	 }
}

void _rx_CurveCfg(TMEDMI *pEdmi,uint16 wMPNo,uint16 wRegistNo,uint8 *pBuf)
{

	switch(wRegistNo&0xFF00)
	{
	case 0xE200: _rx_DataType(pEdmi,wMPNo,wRegistNo,pBuf);break;
	case 0xE400: _rx_ChannelCfg(pEdmi,wMPNo,wRegistNo,pBuf);break;
	case 0xE800: _rx_scale(pEdmi,wMPNo,wRegistNo,pBuf);break;
	default: break;
	}
}

void EdmiRx_Curve(HPARA pPara,uint16 wMPNo,uint16 wRegType,uint8 *pDateBuf)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMEDMI *pApp=(TMEDMI *)pFramePara->App;
TMEDMIFmRx *pRxFm = (TMEDMIFmRx *)pDateBuf;
uint8 byTemp[5];
uint16 wRegNo;

	pApp->dwDataRPtr += _Rxd_Data(&pRxFm->byData[pApp->dwDataRPtr],2,byTemp);
	wRegNo = MW(byTemp[0],byTemp[1]);
	switch(wRegNo)
	{
	case 0xF014:_rx_CurveCycle(pApp,pDateBuf);break;
	case 0xF012:_rx_Channel(pApp,pDateBuf);break;
	case 0xF020:_rx_CuvStartTime(pApp,pDateBuf);break;
	case 0xF008:_rx_CurveRecord(pPara,wMPNo,pDateBuf);break;
	default:_rx_CurveCfg(pApp,wMPNo,wRegNo,pDateBuf);break;
	}
}
///////////////////////////////////////////////////////////////
//	函 数 名 : Rx_XL
//	函数功能 : 
//	处理过程 :
//	备    注 :需量发生时间按(日、月、年、时、分、秒)顺序传送,16进制
//	作    者 :
//	时    间 : 2023年2月11日
//	返 回 值 :
//	参数说明 :
///////////////////////////////////////////////////////////////
void Rx_XL(HPARA pPara,uint16 wMPNo,uint16 wRegType,uint8 *pDateBuf)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMEDMI *pApp=(TMEDMI *)pFramePara->App;
TMEDMIFmRx *pRxFm = (TMEDMIFmRx *)pDateBuf;
uint8 byTmp[10];
uint32 dwData;

	if(wRegType!=0)
		return;
	pApp->dwDataRPtr += _Rxd_Data(&pRxFm->byData[pApp->dwDataRPtr],2,byTmp);
	if(MW(byTmp[0],byTmp[1]) != 0xFFF0)
		return;
	pApp->dwDataRPtr += _Rxd_Data(&pRxFm->byData[pApp->dwDataRPtr],4,byTmp);
	dwData = MDW(byTmp[0],byTmp[1],byTmp[2],byTmp[3]);
	pApp->meterXL[pApp->byRealNum%5].xlValue = _Float2Bin(&dwData)/10;
	pApp->dwDataRPtr += _Rxd_Data(&pRxFm->byData[pApp->dwDataRPtr],6,byTmp);
	pApp->meterXL[pApp->byRealNum%5].xlTime.wYear = byTmp[2] +2000;
	pApp->meterXL[pApp->byRealNum%5].xlTime.Mon   = byTmp[1];
	pApp->meterXL[pApp->byRealNum%5].xlTime.Day   = byTmp[0];
	pApp->meterXL[pApp->byRealNum%5].xlTime.Hour  = byTmp[3];
	pApp->meterXL[pApp->byRealNum%5].xlTime.Min   = byTmp[4];
	pApp->meterXL[pApp->byRealNum%5].xlTime.Sec   = byTmp[5];
	pApp->byRealNum++;
	if(pApp->byExpectNum == pApp->byRealNum)
		writ2DBCenter(pFramePara,wMPNo);
}
///////////////////////////////////////////////////////////////
//	函 数 名 : EDMI_SearchFrame
//	函数功能 : 判断帧合理性
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 :2023年1月20日
//	返 回 值 :
//	参数说明 : HPARA hBuf
///////////////////////////////////////////////////////////////
uint32 EDMI_SearchFrame(uint8 byCtrl_Dir,BOOL bForce,HPARA hBuf,uint32 dwLen,uint32 *pdwOffset)
{
TMEDMIFmRx *pRxFm;
uint8 *pBuf=(uint8 *)hBuf;
uint16 wCrc;
uint32 dwRc,dwOffset=0,dwDataLen=dwLen;
uint32 dwTmpLen=0;
uint32 dwSAddr,dwI,dwFmLen=0;
uint8 byTmp[20];

	while(1)
	{
		dwDataLen	= dwLen-dwOffset;
		if(dwDataLen < MIN_RXFRM_SIZE)
		{
			*pdwOffset	= dwOffset;
			return FM_LESS | dwDataLen;
		}
		//搜索STX,'E'
		dwRc = SearchHead2(&pBuf[dwOffset],dwDataLen,0,STX,1,'E');
		if(dwRc)
		{
			dwOffset	+= dwRc;
			continue;
		}
		pRxFm = (TMEDMIFmRx *)&pBuf[dwOffset];
		//检测目的地址
		dwSAddr = MDW(pRxFm->byDesAddr[0],pRxFm->byDesAddr[1],pRxFm->byDesAddr[2],pRxFm->byDesAddr[3]);
		if(dwSAddr != 0x012B1668)
			return FM_ERR | dwDataLen;
		//检查源地址
		dwFmLen = _Rxd_Data(&pRxFm->byData[0],4,byTmp);
		if((dwFmLen+9)>dwDataLen)
			return FM_LESS;
		//序号2字节
		dwTmpLen = dwFmLen;
		dwTmpLen += _Rxd_Data(&pRxFm->byData[dwFmLen],2,byTmp);
		if((dwTmpLen+6)>dwDataLen)//2字节帧头,4字节源地址
		{
			if(bForce)
			{
				dwOffset++;
				continue;
			}
			*pdwOffset	= dwOffset;
			return FM_LESS | dwDataLen;
		}
		//检查ETX
		for(dwI=dwTmpLen;dwI<(dwDataLen-6);dwI++)
		{
			if(pRxFm->byData[dwI] == ETX)
				break;
		}
		if(dwI == (dwDataLen-6))
		{
			*pdwOffset	= dwOffset;
			return FM_LESS | dwDataLen;
		}
		//检查CRC校验码
		if(_Rxd_Data(&pRxFm->byData[dwI-4],2,byTmp)==4)
		{
			dwFmLen = 4;
		}
		else if(_Rxd_Data(&pRxFm->byData[dwI-3],2,byTmp)==3)
		{
			dwFmLen = 3;
		}
		else if(_Rxd_Data(&pRxFm->byData[dwI-2],2,byTmp)==2)
		{
			dwFmLen = 2;
		}
		dwFmLen = dwI-dwFmLen+6;
		wCrc = MW(byTmp[0],byTmp[1]);
		if(wCrc != EDMI_Crc16(&pRxFm->byStart,(uint8)dwFmLen))
		{
			dwOffset++;
			continue;
		}
		*pdwOffset	= dwOffset;
		return (FM_OK | dwDataLen);
	}
}

void EDMI_RxMonitor(HPARA pPara,uint8 *pAddr,uint8 *pBuf)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMEDMI *pApp=(TMEDMI *)pFramePara->App;
TMEDMIFmRx *pRxFm = (TMEDMIFmRx *)pBuf;
TSA tsa={0};
uint8 byTmp[10];
uint16 wMPSeq,wLen,wDataType;
uint32 dwTemp;

	wLen = _Rxd_Data(&pRxFm->byData[0],4,byTmp);
	dwTemp = MDW(byTmp[0],byTmp[1],byTmp[2],byTmp[3]);
	GetEDMIAddr(dwTemp,&tsa);
	if(!TSA2MPSeqNo(&tsa,0,&wMPSeq))
		return;
	//序号2字节
	wLen += _Rxd_Data(&pRxFm->byData[wLen],2,byTmp);
	pApp->dwDataRPtr = wLen;
	if(pRxFm->byData[pApp->dwDataRPtr] == ACK)
	{
		pApp->bLogOn = TRUE;
		return;
	}
	if(pRxFm->byData[pApp->dwDataRPtr] == CAN)
		return;
	pApp->dwDataRPtr += _Rxd_Data(&pRxFm->byData[pApp->dwDataRPtr],1,byTmp);
	if(byTmp[0] == 'F')
		pApp->dwDataRPtr += _Rxd_Data(&pRxFm->byData[pApp->dwDataRPtr],1,byTmp);
	pApp->dwDataRPtr += _Rxd_Data(&pRxFm->byData[pApp->dwDataRPtr],2,byTmp);
	wDataType = MW(byTmp[0],byTmp[1]);
	switch(pApp->byDataType)
	{
	case MSF_ACI:
	case MSF_RCI:
	case MSF_V:
	case MSF_C:
	case MSF_P:
	case MSF_PQ:
	case MSF_PE: EdmiRx_Real(pPara,wMPSeq,wDataType,pBuf); break;
	case MSF_XL: Rx_XL(pPara,wMPSeq,wDataType,pBuf);break;
	case MSF_TIME: EdmiRx_Date(pPara,wMPSeq,wDataType,pBuf); break;
	case MSF_CURVE: EdmiRx_Curve(pPara,wMPSeq,wDataType,pBuf);break;
	default:break;
	}
}
///////////////////////////////////////////////////////////////
//	函 数 名 : EDMI_TxNext
//	函数功能 : 在此实现读分费率寄存器和配置
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 :2023年1月20日
//	返 回 值 : BOOL
//	参数说明 :
///////////////////////////////////////////////////////////////
BOOL EDMI_TxNext(HPARA pPara,TSA *pSa,uint8 *pBuf,uint16 *pwFrameLen,uint32 *fNext)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMEDMI *pApp=(TMEDMI *)pFramePara->App;
uint8 byI;
uint16 wOffset=0;
uint32 dwRegNo;
BOOL bRc = FALSE;

	if(pFramePara->byMaxFrame == 0)
		pFramePara->byMaxFrame	= 1;
	pFramePara->realTxOadNum = 0;
	*fNext = 0;
	*pwFrameLen	= 0;
	if(!pApp->bLogOn)
		return bRc;
	if(pApp->bSetTime)
	{
		*fNext = (uint32)EDMI_TxNext;
		if(pApp->byStep==MSF_SYNCTIME)
		{
			*fNext = 0;
			pApp->byStep = MSF_NULL;
			pApp->bSetTime = FALSE;
		}
		*pwFrameLen = Set_EDMITime(pApp,pSa,pBuf);
		return TRUE;
	}
	switch(pFramePara->dwMainOad)
	{
	case 0:
	case 0x50040200:
		for(byI=0;byI<pApp->byExpectNum;byI++)
		{
			if(pApp->byRegFlag&(1<<byI))
			{
				if(pApp->byDataType==MSF_XL)
					wOffset = Txd_MFrameEx(pApp,pSa,pApp->wRegNum[byI],pBuf);
				else
					wOffset = Txd_RFrame(pApp,pSa,pApp->wRegNum[byI],pBuf);
				*fNext	= (uint32)EDMI_TxNext;
				bRc = TRUE;
				pApp->byRegFlag &= ~(1<<byI);
				break;
			}
		}
		break;
	case 0x50020200:
	case 0x50030200:
		switch(pApp->byStep)
		{
		case MSF_CHANNEL_CNT:
			wOffset = Txd_MFrame(pApp,pSa,0x0305F012,pBuf);
			bRc=TRUE;
			*fNext	= (uint32)EDMI_TxNext;
			break;
		case MSF_CHAN_CFG:
		case MSF_CHAN_SCALE:
		case MSF_CHAN_TYPE:
			if(pApp->byStep==MSF_CHAN_CFG)
				dwRegNo = 0x0305E400;
			else if(pApp->byStep==MSF_CHAN_SCALE)
				dwRegNo = 0x0305E800;
			else
				dwRegNo = 0x0305E200;
			for(byI=1;byI<=pApp->byChannelNum;byI++)
			{
				if(pApp->dwReadFlag&(1<<byI))
					continue;
				pApp->dwReadFlag |= (1<<byI);
				wOffset = Txd_MFrame(pApp,pSa,(dwRegNo+byI),pBuf);
				bRc=TRUE;
				*fNext	= (uint32)EDMI_TxNext;
				break;
			}
			break;
		case MSF_CURVETIME:
			wOffset = Txd_MFrame(pApp,pSa,0x0305F020,pBuf);
			bRc = TRUE;
			break;
		default:break;
		}
		break;
	default:break;
	}
	if(bRc)
		*pwFrameLen	= wOffset;
	return bRc;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : EDMI_TxMonitor
//	函数功能 :
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 :2023年1月20日
//	返 回 值 : BOOL
//	参数说明 :
///////////////////////////////////////////////////////////////
BOOL EDMI_TxMonitor(HPARA pPara,TSA *pSa,uint8 *pBuf,uint16 *pwFrameLen,uint32 *fNext)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TMEDMI *pApp=(TMEDMI *)pFramePara->App;
uint8 byI;
uint8 byType=0;
uint16 wRegNo = 0;
uint8 byOffset=0;

	if(pFramePara->byMaxFrame == 0)
		pFramePara->byMaxFrame	= 1;
	pFramePara->realTxOadNum	= 0;
	*fNext	= 0;
	*pwFrameLen	= 0;
	if(!pApp->bLogOn)
	{
		byOffset = Tx_Logon(pApp,pSa,pBuf);
		*pwFrameLen	= byOffset;
		return TRUE;
	}
	for(byI=0;byI<pFramePara->oadNum;byI++)
	{
		if((pFramePara->dwMainOad==0)||(pFramePara->dwMainOad==0x50040200))
		{
			if(real_OAD2Reg(pApp,pFramePara->txOads[byI],&wRegNo,&byType))
			{
				if(byType==MSF_XL)
					byOffset = Txd_MFrameEx(pApp,pSa,wRegNo,pBuf);
				else
					byOffset = Txd_RFrame(pApp,pSa,wRegNo,pBuf);
				pApp->byDataType = byType;
				pApp->txOAD = pFramePara->txOads[byI];
				*fNext	= (uint32)EDMI_TxNext;
				pFramePara->realTxOadNum++;
				break;//只能读单个数据项
			}
			else
			{
				pFramePara->realTxOadNum++;
			}
		}
		else if((pFramePara->dwMainOad == 0x50020200)||(pFramePara->dwMainOad == 0x50030200))
		{//分钟冻结
			pApp->byDataType = MSF_CURVE;
			if(pApp->byStep != MSF_CURVERECORD)
			{
				pApp->byStep = MSF_CUV_CYCLE;
				byOffset = Txd_MFrame(pApp,pSa,0x0305F014,pBuf);
				pFramePara->realTxOadNum++;
				*fNext	= (uint32)EDMI_TxNext;
			}
			else if(pApp->byStep == MSF_CURVERECORD)
			{
				if(pApp->wCurveInterval)
					pApp->dwBlockOffset = (pFramePara->dwDataSaveTime/60 - Time2Min(&pApp->curveStartTime))/pApp->wCurveInterval;
				else
					pApp->dwBlockOffset = 0xFFFFFFFF;
				byOffset = Tx_FRCuvRecord(pApp,pSa,0x0305F008,pBuf);
				pFramePara->realTxOadNum = pFramePara->oadNum;
			}
			break;
		}
	}
	if(byOffset==0)
		byOffset = Tx_LogOff(pApp,pSa,pBuf);
	*pwFrameLen	= byOffset;
	return (pFramePara->realTxOadNum != 0);
}
///////////////////////////////////////////////////////////////
//	函 数 名 : EDMI_GetGyCfg
//	函数功能 : 兰吉尔DLMS规约初始化
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 :2023年1月20日
///////////////////////////////////////////////////////////////
BOOL EDMI_GetGyCfg(TGyCfg *pCfg)
{
	pCfg->wTxdIdleTime	= 1500;	//接收帧与发送帧间隔
	pCfg->wCommIdleTime	= 1500;	//字符最大间隔
	pCfg->dwRxDelayMax	= 3000; //最长等待时间
	pCfg->dwAPPSize		= sizeof(TMEDMI);
	return TRUE;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : gy_EDMI
//	函数功能 : 红相
//	处理过程 :
//	备    注 :
//	作    者 : 马玉可
//	时    间 : 2023年1月20日
//	返 回 值 : void
//	参数说明 : HPARA hPara
///////////////////////////////////////////////////////////////
void gy_EDMI(HPARA hPara)
{
TMGyInfo *pGyInfo=(TMGyInfo *)hPara;

	pGyInfo->fGetCfg	= (FB_H)EDMI_GetGyCfg;
	pGyInfo->fRxMonitor	= (FV_HHH)EDMI_RxMonitor;
	pGyInfo->fSearchOneFrame = (FD_DBHDH)EDMI_SearchFrame;
	pGyInfo->fTxMonitor	= (FB_HHHHH)EDMI_TxMonitor;
}
#endif

