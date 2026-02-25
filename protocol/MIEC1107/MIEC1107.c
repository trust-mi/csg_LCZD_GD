///////////////////////////////////////////////////////////////
//	文 件 名 :MIEC1107.c
//	文件功能 :兰吉尔1107
//	作    者 : 马玉可
//	创建时间 : 2022年12月24日
//	项目名称 ：ECU
//	操作系统 :
//	备    注 : 7数据位,偶检验,1个停止位,先用300去握手,后用9600
//  由于22规范用的460单片机不支持7个数据位,因此软件在发送和接收时进行调整,
//变成8个数据位无校验,如果后续单片机支持7个数据位,则将_changeDataFormat()去掉
///////////////////////////////////////////////////////////////
#include "usrfunc.h"
#include "MIEC1107.h"
#ifdef MD_MIEC1107

///////////////////////////////////////////////////////////////
//	函 数 名 : _changeDataFormat
//	函数功能 : 将7个数据位偶检验,变成8个数据位无校验
//	处理过程 : 传输时LSB在前，因此BIT7是校验位
//	备    注 : 主板460单片机不支持7个数据位
//	作    者 :
//	时    间 :
//	返 回 值 :
//	参数说明 :bDirect:TRUE 发送,FALSE:接收
//////////////////////////////////////////////////////////////
void _changeDataFormat(uint8 *pData,uint16 wLen,BOOL bDirect)
{
uint8 byI,byJ;
uint8 bytmp;
uint8 byParity;
uint8 *pBuf = pData;
	
	for(byI=0;byI<wLen;byI++)
	{
		byParity = 0;
		bytmp = pBuf[byI];
		if(bDirect)
		{
			for(byJ=0;byJ<7;byJ++)
			{
				if(bytmp&(1<<byJ))
					byParity++;
			}
			if(byParity%2)
				bytmp |= BIT7;
		}
		else
		{
			if(bytmp&BIT7)
				bytmp &= ~BIT7;
		}
		pBuf[byI] = bytmp;
	}
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _code2OAD
//	函数功能 : 1107代码到对应的OAD
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 :
//	返 回 值 :
//	参数说明 :
///////////////////////////////////////////////////////////////
uint32 _code2OAD(uint16 wCode)
{
uint32 dwTmp=0xFFFFFFFF;;
		
	switch(wCode)
	{
	case 0x180: dwTmp = 0x00100200;break;
	case 0x280: dwTmp = 0x00200200;break;
	case 0x380: dwTmp = 0x00300200;break;
	case 0x480: dwTmp = 0x00400200;break;
	case 0x580: dwTmp = 0x00500200;break;
	case 0x680: dwTmp = 0x00600200;break;
	case 0x780: dwTmp = 0x00700200;break;
	case 0x880: dwTmp = 0x00800200;break;
	case 0x327:
	case 0x527:
	case 0x727: dwTmp = 0x20000200;break;
	case 0x317:
	case 0x517:
	case 0x717: dwTmp = 0x20010200;break;
	case 0x167: dwTmp = 0x20040200;break;
	case 0x177: dwTmp = 0x20050200;break;
	case 0x137: dwTmp = 0x200A0200;break;
	default:break;
	}
	return dwTmp;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : Txd_LogOn
//	函数功能 : 登录电表命令
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 :
//	返 回 值 :
//	参数说明 :
///////////////////////////////////////////////////////////////
uint16 Txd_LogOn(TIEC1107 *pIEC,TSA *psa,uint8 *pOutBuf)
{
uint16 wTmp;
uint32 dwTmp;
char *pCh = (char *)pOutBuf;

	wTmp = MW(psa->addr[0],psa->addr[1]);
	dwTmp = MDW(psa->addr[2],psa->addr[3],psa->addr[4],psa->addr[5]);
	if(wTmp)
		DF_sprintf(pCh,"/?%x%08x!\r\n",wTmp,dwTmp);
	else
		DF_sprintf(pCh,"/?%x!\r\n",dwTmp);
	return strlen(pCh);
}
///////////////////////////////////////////////////////////////
//	函 数 名 : Txd_Ack
//	函数功能 : 应答电表
//	处理过程 :
//	备    注 : ACK 0 x 0/1 CR LF
//	作    者 :
//	时    间 :
//	返 回 值 :
//	参数说明 : 
///////////////////////////////////////////////////////////////
uint16 Txd_Ack(TIEC1107 *pIEC,uint8 *pOutBuf)
{
uint16 wLen=0;

	pOutBuf[wLen++] = ACK;
	pOutBuf[wLen++] = 0x30;
	pOutBuf[wLen++] = pIEC->xbaud+'0';
	pOutBuf[wLen++] = (pIEC->Program ? 1:0) + '0';
	pOutBuf[wLen++] = 0x0D;
	pOutBuf[wLen++] = 0x0A;
	return wLen;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : Txd_Ack_R2
//	函数功能 : 读负荷记录
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 :
//	返 回 值 :
//	参数说明 : 	SOH R5 STX P.O1 (SYYMMDDHHMM;syymmddhhmm) ETX BCC
///////////////////////////////////////////////////////////////
uint16 Txd_Ack_R2(TIEC1107 *pIEC,TTime *pStart,uint8 *pOutBuf)
{
uint8 byBCC=0;
uint16 wLen=0;
	
	pOutBuf[wLen++] = SOH;
	pOutBuf[wLen++] = 'R';
	pOutBuf[wLen++] = '5';
	pOutBuf[wLen++] = STX;
	pOutBuf[wLen++] = 'P';
	pOutBuf[wLen++] = '.';
	pOutBuf[wLen++] = '0';
	pOutBuf[wLen++] = '1';
	pOutBuf[wLen++] = '(';
	pOutBuf[wLen++] = '0';//夏令时-开始
	pOutBuf[wLen++] = (pStart->wYear-2000)/10 + '0'; //年
	pOutBuf[wLen++] = (pStart->wYear-2000)%10 + '0'; //年
	pOutBuf[wLen++] = pStart->Mon/10   + '0'; //月-高位
	pOutBuf[wLen++] = pStart->Mon%10   + '0'; //月-低位
	pOutBuf[wLen++] = pStart->Day/10   + '0'; //日-高位
	pOutBuf[wLen++] = pStart->Day%10   + '0'; //日-低位
	pOutBuf[wLen++] = pStart->Hour/10  + '0'; //时-高位
	pOutBuf[wLen++] = pStart->Hour%10  + '0'; //时-低位
	pOutBuf[wLen++] = pStart->Min/10   + '0'; //分-高位
	pOutBuf[wLen++] = pStart->Min%10   + '0'; //分-低位
	
	pOutBuf[wLen++] = ';';
	
	pOutBuf[wLen++] = '0';//夏令时-结束
	pOutBuf[wLen++] = (pStart->wYear-2000)/10 + '0'; //年
	pOutBuf[wLen++] = (pStart->wYear-2000)%10 + '0'; //年
	pOutBuf[wLen++] = pStart->Mon/10   + '0'; //月-高位
	pOutBuf[wLen++] = pStart->Mon%10   + '0'; //月-低位
	pOutBuf[wLen++] = pStart->Day/10   + '0'; //日-高位
	pOutBuf[wLen++] = pStart->Day%10   + '0'; //日-低位
	pOutBuf[wLen++] = pStart->Hour/10  + '0'; //时-高位
	pOutBuf[wLen++] = pStart->Hour%10  + '0'; //时-低位
	pOutBuf[wLen++] = pStart->Min/10   + '0'; //分-高位
	pOutBuf[wLen++] = pStart->Min%10   + '0'; //分-低位
	pOutBuf[wLen++] = ')';
	pOutBuf[wLen++] = ETX;
	byBCC = BCC((uint8*)&pOutBuf[1],wLen);
	pOutBuf[wLen++] = byBCC;
	return wLen;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : Txd_quit
//	函数功能 : 退出电表
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 :
//	返 回 值 :
//	参数说明 :
///////////////////////////////////////////////////////////////
uint16 Txd_quit(TIEC1107 *pIEC,uint8 *pOutBuf)
{
uint8 byBCC;
uint16 wLen=0;

	pOutBuf[wLen++] = SOH;
	pOutBuf[wLen++] = 'B';
	pOutBuf[wLen++] = '0';
	pOutBuf[wLen++] = ETX;
	byBCC = BCC(&pOutBuf[1],3);
	pOutBuf[wLen++] = byBCC;
	return wLen;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : GetData
//	函数功能 : 解析数据
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 :
//	返 回 值 :
//	参数说明 :
///////////////////////////////////////////////////////////////
uint32 GetData(char *pRxFm,uint8 *pbyLen)
{
uint32 dwFnCode;
uint8 byBuf[9];
int i=1,j=0, k, nDotPos=0, nDotNum;
uint8 ch;
BOOL bOK=FALSE;

	*pbyLen	= 0;
	if(pRxFm[0]!='(')
		return VALIDDATA;
	memset(byBuf,0,sizeof(byBuf));
	while(!bOK && j<9)
	{
		ch=pRxFm[i];	
		switch(ch)
		{
			case '.':
				if(i==1)
					return VALIDDATA;
				nDotPos = i;
				break;

			case '*'://找出单位，根据单位转换到我们自己的单位
				if(i==1)
					return VALIDDATA;
				*pbyLen	= i; 
				if ( nDotPos == 0) 
				{//无小数点
					nDotNum = 0;
				}
				else
				{
					nDotNum = i-nDotPos-1; //小数个数
				}
				if( memcmp( &pRxFm[1+i], "W)", 2 ) == 0 
					|| memcmp( &pRxFm[1+i], "var)", 4 ) == 0  )
				{//0.0001kW/kvar
					if ( nDotNum > 1 ) 
					{
						for ( k=0; k<nDotNum-1; ++k )
						{
							--j;
						}
					}
					else if ( nDotNum == 0 ) 
					{
						byBuf[j++] = 0;
					}
					bOK=TRUE;
				}
				else if( memcmp( &pRxFm[1+i], "kW)", 3 ) == 0 
					|| memcmp( &pRxFm[1+i], "kvar)", 5 ) == 0  )
				{//0.0001kW/kvar
					if ( nDotNum > 4 ) 
					{
						for ( k=0; k<nDotNum-4; ++k )
						{
							--j;
						}
					}
					else
					{
						for ( k=0; k<4-nDotNum; ++k )
						{
							byBuf[j++] = 0;
						}
					}
					bOK=TRUE;
				}
				else if( memcmp( &pRxFm[1+i], "Wh)", 3 ) == 0 
					|| memcmp( &pRxFm[1+i], "varh)", 5 ) == 0  )
				{//0.001kWh
					if ( nDotNum > 0 ) 
					{
						for ( k=0; k<nDotNum; ++k )
						{
							--j;
						}
					}
					bOK=TRUE;
				}
				else if( memcmp( &pRxFm[1+i], "kWh)", 4 ) == 0 
					|| memcmp( &pRxFm[1+i], "kvarh)", 6 ) == 0  )
				{//0.0001kWh 
					if ( nDotNum > 4 ) 
					{
						for ( k=0; k<nDotNum-4; ++k )
						{
							--j;
						}
					}
					else if( nDotNum < 4)
					{
						for ( k=0; k<4-nDotNum; ++k )
						{
							byBuf[j++] = 0;
						}
					}
					bOK=TRUE;
				}
				else if ( memcmp( &pRxFm[1+i], "V)", 2 ) == 0 ) 
				{//0.01V
					if ( nDotNum > 2 ) 
					{
						for ( k=0; k<nDotNum-2; ++k )
						{
							--j;
						}
					}
				/*	else
					{
						for ( k=0; k<2-nDotNum; ++k )
						{
							byBuf[j++] = 0;
						}
					}*/
					bOK=TRUE;
				}
				else if ( memcmp( &pRxFm[1+i], "A)", 2 ) == 0 ) 
				{//0.001A
					if ( nDotNum > 3 ) 
					{
						for ( k=0; k<nDotNum-3; ++k )
						{
							--j;
						}
					}
					else
					{
						for ( k=0; k<3-nDotNum; ++k )
						{
							byBuf[j++] = 0;
						}
					}
					bOK=TRUE;
				}
				break;
			case ')':
				if ( *pbyLen == 0 ) 
				{//没有"*单位"
					*pbyLen	= i;
				}
				bOK=TRUE;
				break;
			default:
				if((ch>='0')&&(ch<='9'))
				{
					byBuf[j++] = ch-'0';
				}
				else if (ch == '-') 
				{//无数据
					byBuf[j++] = 0;
				}
				else
					return VALIDDATA;
			break;
		}
		i++;
	}

	if(!bOK)
		return VALIDDATA;
	dwFnCode=0;
	//myk 2014.4.22
//由于在读安徽的某种兰吉尔的表时，表回复了功能码为91的数据项，这样与正向无功峰费率(功能码9.1)的数据
//在解析的时候发生覆盖，导致数据不正确。表的数据电能、需量、瞬时量都会带有小数点，故通过有无小数点把
//功能码为91的数据项剔除，因为该数据项只有一串数字
	if (nDotPos)
	{
		for(i=0;i<j;i++)
		{
			dwFnCode<<=4;
			dwFnCode+=byBuf[i];
		}
		return dwFnCode;
	}
	else
		return VALIDDATA;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : WriteToDBCenter
//	函数功能 : 写数据中心
//	处理过程 : 将各费率组合后写数据中心
//	备    注 :
//	作    者 :
//	时    间 : 2023年3月09日
//	返 回 值 :
//	参数说明 :
///////////////////////////////////////////////////////////////
void WriteToDBCenter(HPARA pPara)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TIEC1107 *pApp=(TIEC1107 *)pFramePara->App;
uint8 byI,byJ;
uint8 byPos;
uint8 len=0,len2=0;
uint8 data[100];
uint8 data2[100];
uint16 wTemp;
uint32 dwOAD,dwOAD2;
uint32 dwTemp;
uint64 udlong64;
int64 nlong64;
int32 tlong;
short shtemp;
TTime tTime;
DATETIME_S dtime;
BOOL  bValid = FALSE;

	if(pFramePara->dwMainOad==0x50020200)
		return;
	pFramePara->rxValid=1;
	memset(data,0,sizeof(data));
	memset(data2,0,sizeof(data2));
	if(pFramePara->dwMainOad)
	{
		Sec2Time(pFramePara->dwDataReqTime,&tTime);
		data[len++] = dt_datetime_s;
		dtime.year = tTime.wYear;
		dtime.month= tTime.Mon;
		dtime.day  = tTime.Day;
		dtime.hour = tTime.Hour;
		dtime.minute= tTime.Min;
		dtime.second = tTime.Sec;
		len += gdw698buf_DATETIME_S(&data[len],&dtime,TD21);
		gdw698_write_record(pApp->wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad,0x20210200,data,len);
	}
	for( byI=0; byI<8; byI++ )
	{
		dwOAD = 0x00000200 + ((byI+1)<<20);
		dwOAD2 = 0x00000400 + ((byI+1)<<20);
		len = 0;
		len2 = 0;
		bValid = FALSE;
		data[len++] = dt_array;
		data[len++] = 5;
		data2[len2++] = dt_array;
		data2[len2++] = 5;
		for( byJ=0; byJ<5; byJ++ )
		{
			byPos = byI*5 + byJ;
			if(pApp->energyFlag[byPos/32]&(1<<(byPos%32)))
			{
				bValid = TRUE;//有1个费率则认为该OAD有效
				if((dwOAD==0x00300200)||(dwOAD==0x00400200))//正无、反无
				{
					if(pApp->energyData[byPos] < 0)
					{
						tlong = (int32)((0-pApp->energyData[byPos])/100);
						nlong64 = (int64)(0-pApp->energyData[byPos]);
					}
					else
					{
						tlong = (int32)(pApp->energyData[byPos]/100);
						nlong64 = pApp->energyData[byPos];
					}
					data[len++] = dt_double_long;
					len	+= gdw698Buf_double_long(&data[len],&tlong,TD21);
					data2[len2++] = dt_long64;
					len2 += gdw698Buf_long64(&data2[len2],&nlong64,TD21);
				}
				else
				{
					dwTemp = pApp->energyData[byPos]/100;
					udlong64 = pApp->energyData[byPos];
					data[len++] = dt_double_long_unsigned;
					len	+= gdw698Buf_double_long_unsigned(&data[len],&dwTemp,TD21);
					data2[len2++] = dt_long64_unsigned;
					len2 += gdw698Buf_long64_unsigned(&data2[len2],&udlong64,TD21);
				}
			}
			else
			{
				data[len++] = dt_null;
				data2[len2++] = dt_null;
			}
		}
		if(bValid)
		{
			gdw698_write_record(pApp->wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad,dwOAD,data,len);
			gdw698_write_record(pApp->wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad,dwOAD2,data2,len2);
		}
	}
	if(pFramePara->dwMainOad==0)
	{//只有实时才写
		for( byI=0; byI<2; byI++ )
		{
			dwOAD = 0x20000200 + (byI<<16);
			len = 0;
			bValid = FALSE;
			data[len++] = dt_array;
			data[len++] = 3;
			for( byJ=0; byJ<3; byJ++ )
			{
				byPos = byI*3 + byJ;
				if(pApp->ycFlag&(1<<byPos))
				{
					bValid = TRUE;
					if(byPos<3)//电压
					{
						wTemp = (uint16)pApp->ycData[byPos];
						data[len++] = dt_long_unsigned;
						len	+= gdw698Buf_long_unsigned(&data[len],&wTemp,TD21);
					}
					else//电流
					{
						if(pApp->ycData[byPos]<0)
							tlong = (int32)(0-pApp->ycData[byPos]);
						else
							tlong = (int32)pApp->ycData[byPos];
						data[len++] = dt_double_long;
						len	+= gdw698Buf_double_long(&data[len],&tlong,TD21);
					}
				}
				else
					data[len++] = dt_null;
			}
			if(bValid)
				gdw698_write_record(pApp->wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad,dwOAD,data,len);
		}
		for( byI=0; byI<2; byI++ )
		{
			dwOAD = 0x20040200 + (byI<<16);
			len = 0;
			bValid = FALSE;
			data[len++] = dt_array;
			data[len++] = 4;
			for( byJ=0; byJ<4; byJ++ )
			{
				byPos = byI*4 + 10 + byJ;
				if(pApp->ycFlag&(1<<byPos))
				{
					bValid = TRUE;
					if(pApp->ycData[byPos]<0)
						tlong = (int32)(0-pApp->ycData[byPos]);
					else
						tlong = (int32)pApp->ycData[byPos];
					data[len++] = dt_double_long;
					len	+= gdw698Buf_double_long(&data[len],&tlong,TD21);
				}
				else
					data[len++] = dt_null;
			}
			if(bValid)
				gdw698_write_record(pApp->wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad,dwOAD,data,len);
		}
		len = 0;
		bValid = FALSE;
		data[len++] = dt_array;
		data[len++] = 4;
		for( byI=0; byI<4; byI++ )//因数
		{
			byPos = 6 + byI;
			if(pApp->ycFlag&(1<<byPos))
			{
				bValid = TRUE;
				if(pApp->ycData[byPos]<0)
					shtemp = (short)(0-pApp->ycData[byPos]);
				else
					shtemp = (short)pApp->ycData[byPos];
				data[len++] = dt_long;
				len	+= gdw698Buf_long(&data[len],&shtemp,TD21);
			}
			else
				data[len++] = dt_null;
		}
		if(bValid)
			gdw698_write_record(pApp->wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad,0x200A0200,data,len);
	}
	memset(pApp->energyData,0,sizeof(pApp->energyData));
	memset(pApp->energyFlag,0,sizeof(pApp->energyFlag));
	memset(pApp->ycData,0,sizeof(pApp->ycData));
	pApp->ycFlag = 0;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : GetFunCode
//	函数功能 : 组合功能码
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 :
//	返 回 值 :
//	参数说明 : 
///////////////////////////////////////////////////////////////
uint32 GetFunCode(char *pRxFm,uint8 *pbyLen)
{
uint32 dwFnCode;
uint8 byBuf[8],byTmp=0;
int i=0,j=0;
uint8 szchar;
BOOL bOK=FALSE;

	*pbyLen	= 0;
	memset(byBuf,0,8);

	while(!bOK && j<8)
	{
		szchar=pRxFm[i];	
		switch(szchar)
		{
		case 'A':		case 'B':
		case 'C':		case 'L':
			if(i!=0)
				return VALIDDATA;
			byBuf[0] = (szchar>>4)&0x0f;
			byBuf[1] = szchar&0x0f;
			j=2;
			break;
		case '.':
		case '*':
		case '&':
			if(i==0)
				return VALIDDATA;
			if((szchar == '*')||(szchar == '&'))
				byTmp = 1;
			break;
		case '(':
			*pbyLen	= i;
			bOK=TRUE;
			break;
		default:
			/*	if((ch>='0')&&(ch<='9'))
				{
					byBuf[j] = ch-'0';
					j++;
				}
				else
					return VALIDDATA;*/
			if(byTmp >= 3)
				break;
			if((szchar>='0')&&(szchar<='9'))
			{
				if(byTmp == 1)
				{
					if(szchar != '0')
						byTmp = 2;
					else
						break;
				}
				else if(byTmp > 0)
					byTmp++;
				byBuf[j] = szchar-'0';
				j++;
			}
			else
				return VALIDDATA;
			break;
		}
		i++;
	}

	if(!bOK)
		return VALIDDATA;
	dwFnCode=0;
	if(byTmp == 1)
	{
		byBuf[j++]	= 0;
		byBuf[j++]	= 0;
	}
	else if(byTmp == 2)
	{
		byBuf[j]	= byBuf[j-1];
		byBuf[j-1]	= 0;
		j++;
	}
	for(i=0;i<j;i++)
	{
		dwFnCode<<=4;
		dwFnCode += byBuf[i];
	}
	return dwFnCode;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : GetObjCode
//	函数功能 : 获得曲线存储变量的代码
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 : 2022年12月24日
//	返 回 值 :
//	参数说明 : 
///////////////////////////////////////////////////////////////
uint32 GetObjCode(char *pRxFm,uint8 byLenth)
{
uint8 ch;
uint8 byBuf[8];
uint32 dwFnCode;	
int i=0,j=0;
		
	memset(byBuf,0,sizeof(byBuf));
	
	while(i<byLenth)
	{
		ch=pRxFm[i];
		switch(ch)
		{
		case '.':
			if(i==0)
				return VALIDDATA;
			break;
		default:
			if((ch>='0')&&(ch<='9'))
			{
				byBuf[j] = ch-'0';
				j++;
			}
			else
				return VALIDDATA;
			break;
		}
		i++;
	}
	dwFnCode=0;
	for( i=0; i<j; i++ )
	{
		dwFnCode<<=4;
		dwFnCode+=byBuf[i];
	}
	return dwFnCode;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : Rx_CurveInfo
//	函数功能 : 解析曲线冻结间隔,时标和冻结对象
//	处理过程 : 返回"STX P.01(曲线信息 带时标) EXT BCC"
//	备    注 : 返回"STX P.01(ERROR) EXT BCC",无此时间曲线,退出编程
//	作    者 :
//	时    间 : 2022年12月24日
//	返 回 值 :
//	参数说明 : 
///////////////////////////////////////////////////////////////
void Rx_CurveInfo(HPARA pPara,char *pRxFm)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TIEC1107 *pApp=(TIEC1107 *)pFramePara->App;
uint8 byI,byLen;
uint16 wOffset=0;
char szTemp[6]={0};
char szUnits[26][6];	

	pFramePara->rxValid = 1;	
	if(NULL != strstr(pRxFm,"ERROR"))
	{
	//	Txd_B0(pApp);
		return;
	}
	if(*pRxFm != '.')
		return;
	pRxFm++;
	if((pRxFm[0]=='0') && (pRxFm[1]=='1'))
	{//曲线
		pRxFm+=2;
		if(pRxFm[0]=='(')
		{
			pRxFm += 2;
			pApp->curveTime.wYear = (pRxFm[0]-'0')*10 + (pRxFm[1]-'0')+2000;
			pApp->curveTime.Mon   = (pRxFm[2]-'0')*10 + (pRxFm[3]-'0');
			pApp->curveTime.Day   = (pRxFm[4]-'0')*10 + (pRxFm[5]-'0');
			pApp->curveTime.Hour  = (pRxFm[6]-'0')*10 + (pRxFm[7]-'0');
			pApp->curveTime.Min   = (pRxFm[8]-'0')*10 + (pRxFm[9]-'0');
			pApp->curveTime.Sec   = 0;
			pApp->curveTime.wMSec = 0;
			pRxFm += 19;
			pApp->byFrzeGap = SearchValue(pRxFm,"(",")");//存储间隔
			wOffset = GetTextPosition(pRxFm,")");
			pRxFm += (wOffset+1);
			pApp->byCurveCnt = SearchValue(pRxFm,"(",")");//存储对象的个数
			wOffset = GetTextPosition(pRxFm,")");
			pRxFm += (wOffset+1);
			for( byI=0; byI<pApp->byCurveCnt; byI++ )
			{
				memset(szTemp,0,sizeof(szTemp));
				GetMiddleStr(pRxFm,"(",")",szTemp);
				byLen = strlen(szTemp);
				pApp->wObjCode[byI] = (uint16)GetObjCode(szTemp,byLen);//获得代码
				pRxFm += (2+byLen);//指向单位处
				
				memset(szTemp,0,sizeof(szTemp));
				GetMiddleStr(pRxFm,"(",")",szTemp);
				byLen = strlen(szTemp);
				memcpy(&szUnits[byI],szTemp,byLen);
				pRxFm += (byLen+2);
			}
		}
	}
	else if((pRxFm[0]=='0') && (pRxFm[1]=='2'))
	{//增量曲线
	}
	Trace("rx curve info");
}
///////////////////////////////////////////////////////////////
//	函 数 名 : _getCurveData
//	函数功能 : 解析曲线数据
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 : 2022年12月28日
//	返 回 值 :
//	参数说明 : 
///////////////////////////////////////////////////////////////
uint32 _getCurveData(char *szStr,uint8 byLenth,uint16 wOAD)
{
uint8 byDot=0;
uint8 i=0,j=0,k=0;
uint8 byDotNum=0;
char ch;
uint8 byTemp[10]={0};
uint32 dwTemp=0;

	while( i<byLenth )
	{
		ch = szStr[i];
		switch(ch)
		{
		case '.':
			if(i==0)
				return VALIDDATA;
			byDot = i;
			break;
		default:
			if((ch>='0') && (ch<='9'))
				byTemp[j++] = ch-'0';
			else
				return VALIDDATA;
			break;
		}
		i++;
	}
	//根据数据类型决定小数位
	if(byDot==0)
		byDotNum = 0;
	else
		byDotNum = byLenth-byDot -1;
	if((wOAD==0x2004) || (wOAD==0x2005)||((wOAD>=0x0010)&&(wOAD<=0x0080)))//电能 功率
	{
		if ( byDotNum > 4 ) 
		{
			for ( k=0; k<byDotNum-4; ++k )
			{
				--j;
			}
		}
		else
		{
			for ( k=0; k<4-byDotNum; ++k )
			{
				byTemp[j++] = 0;
			}
		}

	}
	else if(wOAD==0x2000)//电压
	{
		if ( byDotNum > 2 ) 
		{
			for ( k=0; k<byDotNum-2; ++k )
			{
				--j;
			}
		}
	/*	else
		{
			for ( k=0; k<2-byDotNum; ++k )
			{
				byTemp[j++] = 0;
			}
		}*/
	}
	else if(wOAD==0x2001)//电流
	{
		if ( byDotNum > 3 ) 
		{
			for ( k=0; k<byDotNum-3; ++k )
			{
				--j;
			}
		}
		else
		{
			for ( k=0; k<3-byDotNum; ++k )
			{
				byTemp[j++] = 0;
			}
		}
	}
	//整理数据
	for(i=0;i<j;i++)
	{
		dwTemp<<=4;
		dwTemp+=byTemp[i];
	}
	return dwTemp;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : Rx_CurveData
//	函数功能 : 曲线数据写数据中心
//	处理过程 :
//	备    注 :电表返回(000.0000)(000.0000)(000.0000)(000.0000)(000.0000)
//	作    者 :
//	时    间 :
//	返 回 值 :
//	参数说明 : 
///////////////////////////////////////////////////////////////
void Rx_CurveData(HPARA pPara,char *pRxFm)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TIEC1107 *pApp=(TIEC1107 *)pFramePara->App;
uint8 byI=0,byLen=0;
uint8 data[100];
uint8 data2[100];
uint16 wVlt;
uint32 oadd,oadd1,len2;
uint32 dwLen=0;
uint32 dwData,dwTemp;
int32  lValue;
uint64 udlong64=0;
int64 long64=0;
DATETIME_S dtime;
short  sValue;
char szTmp[20]={0};
BOOL bRes=FALSE;

	dwTemp = Time2Sec(&pApp->curveTime);
	Trace("rx curve data");
	if(dwTemp != pFramePara->dwDataSaveTime)
		return;
	data[dwLen++] = dt_datetime_s;
	dtime.year = pApp->curveTime.wYear;
	dtime.month = pApp->curveTime.Mon;
	dtime.day   = pApp->curveTime.Day;
	dtime.hour  = pApp->curveTime.Hour;
	dtime.minute= pApp->curveTime.Min;
	dtime.second= pApp->curveTime.Sec;
	dwLen += gdw698buf_DATETIME_S(&data[dwLen],&dtime,TD21);
	gdw698_write_record(pApp->wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad,0x20210200,data,dwLen);
	for( byI=0; byI<pApp->byCurveCnt; byI++ )
	{
		bRes = FALSE;
		dwLen = 0;
		len2 = 0;
		if( GetMiddleStr(pRxFm,"(",")",szTmp) )
		{
			byLen = strlen(szTmp);
			oadd = _code2OAD(pApp->wObjCode[byI]);
			oadd1 = oadd  + 0x200;//高精度
			dwData = _getCurveData(szTmp,byLen,HIWORD(oadd));
			if(dwData != VALIDDATA)
			{
				dwData = DWBcd2Bin(dwData);
				switch(HIWORD(oadd))
				{
				case 0x0010:
				case 0x0020:
				case 0x0050:
				case 0x0060:
				case 0x0070:
				case 0x0080:
					data2[len2++] = dt_array;
					data2[len2++] = 1;
					data2[len2++] = dt_long64_unsigned;
					udlong64 = dwData;
					len2 += gdw698Buf_long64_unsigned(&data2[len2],&udlong64,TD21);
					data[dwLen++] = dt_array;
					data[dwLen++] = 1;
					data[dwLen++] = dt_double_long_unsigned;
					dwTemp = dwData/100;
					dwLen += gdw698Buf_double_long_unsigned(&data[dwLen],&dwTemp,TD21);
					bRes = TRUE;
					break;
				case 0x0030:
				case 0x0040:
					data2[len2++] = dt_array;
					data2[len2++] = 1;
					data2[len2++] = dt_long64;
					long64 = dwData;
					if(long64<0)
						long64 = (int64)(0-long64);
					len2 += gdw698Buf_long64(&data2[len2],&long64,TD21);
					data[dwLen++] = dt_array;
					data[dwLen++] = 1;
					data[dwLen++] = dt_double_long;
					if(dwData<0)
						lValue = (int32)((0-dwData)/100);
					else
						lValue = (int32)(dwData/100);
					dwLen += gdw698Buf_double_long(&data[dwLen],&lValue,TD21);
					bRes = TRUE;
					break;
				case 0x2000:
					if(pApp->wObjCode[byI]==0x327)
					{
						data[dwLen++] = dt_array;
						data[dwLen++] = 3;
					}
					else if(pApp->wObjCode[byI]==0x527)
						dwLen += 5;
					else if(pApp->wObjCode[byI]==0x727)
					{
						dwLen += 8;
						bRes = TRUE;
					}
					data[dwLen++] = dt_long_unsigned;
					wVlt = dwData;
					dwLen += gdw698Buf_long_unsigned(&data[dwLen],&wVlt,TD21);
					break;
				case 0x2001:
					if(pApp->wObjCode[byI]==0x317)
					{
						data[dwLen++] = dt_array;
						data[dwLen++] = 3;
					}
					else if(pApp->wObjCode[byI]==0x517)
						dwLen += 7;
					else if(pApp->wObjCode[byI]==0x717)
					{
						dwLen += 12;
						bRes = TRUE;
					}
					data[dwLen++] = dt_double_long;
					if(dwData<0)
						lValue = (int32)(0-dwData);
					else
						lValue =  (int32)dwData;
					dwLen += gdw698Buf_double_long(&data[dwLen],&lValue,TD21);
					break;
				case 0x2004:
				case 0x2005:
					data[dwLen++] = dt_array;
					data[dwLen++] = 1;
					data[dwLen++] = dt_double_long;
					if(dwData<0)
						lValue = (int32)(0-dwData);
					else
						lValue = (int32)dwData;
					dwLen += gdw698Buf_double_long(&data[dwLen],&lValue,TD21);
					bRes = TRUE;
					break;
				case 0x200A:
					data[dwLen++] = dt_array;
					data[dwLen++] = 1;
					data[dwLen++] = dt_long;
					if(dwData<0)
						sValue = (short)(0-dwData);
					else
						sValue = (short)dwData;
					dwLen += gdw698Buf_long(&data[dwLen],&sValue,TD21);
					bRes = TRUE;
					break;
				default:
					Trace("curve %x not support",oadd);
				}
			}
			pRxFm += (byLen+2);//指向下一个数据区
		}
		if(bRes)
			gdw698_write_record(pApp->wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad, oadd, data, dwLen);
		if(len2)
			gdw698_write_record(pApp->wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad, oadd1, data2, len2);
	}
}

void Rxd_Time(HPARA pPara,char *pData)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TIEC1107 *pApp=(TIEC1107 *)pFramePara->App;
	
	if((pData[0] != '(')||(pData[9] != ')'))
	{
		pApp->tTime.wMSec = 0x0;
		return;
	}
	pApp->tTime.Hour = (pData[1]-'0')*10+pData[2]-'0';
	pApp->tTime.Min	= (pData[4]-'0')*10+pData[5]-'0';
	pApp->tTime.Sec	= (pData[7]-'0')*10+pData[8]-'0';
	pApp->tTime.wMSec = 0xffff;
}

void Rxd_Date(HPARA pPara,char *pData)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TIEC1107 *pApp=(TIEC1107 *)pFramePara->App;
uint16 len = 0;
uint8 data[100] = {0};
DATETIME_S dtime;
	
	if((pData[0] != '(')||(pData[9] != ')'))
	{
		pApp->tTime.wMSec = 0x0;
		return;
	}
	if(pApp->tTime.wMSec != 0xffff)
		return;
	pApp->tTime.wMSec = 0;
	pApp->tTime.wYear = (pData[1]-'0')*10+pData[2]-'0'+2000;
	pApp->tTime.Mon	 = (pData[4]-'0')*10+pData[5]-'0';
	pApp->tTime.Day	 = (pData[7]-'0')*10+pData[8]-'0';

	data[len++] = dt_datetime_s;
	dtime.year  = pApp->tTime.wYear;
	dtime.month = pApp->tTime.Mon;
	dtime.day   = pApp->tTime.Day;
	dtime.hour  = pApp->tTime.Hour;
	dtime.minute =pApp->tTime.Min;
	dtime.second =pApp->tTime.Sec;
	len	+= gdw698buf_DATETIME_S(&data[len],&dtime,TD21);
	gdw698_write_record(pApp->wMPNo,pFramePara->dwDataReqTime,pFramePara->dwTimeSuc,pFramePara->dwDataSaveTime,pFramePara->dwMainOad,0x40000200,data,len);
	Trace("rx date");
}
///////////////////////////////////////////////////////////////
//	函 数 名 : Rxd_DD
//	函数功能 : 电能数据
//	处理过程 :
//	备    注 : 费率(1:峰,2:平,3:谷,4:尖)
//	作    者 :
//	时    间 :
//	返 回 值 :
//	参数说明 : 
///////////////////////////////////////////////////////////////
void Rxd_DD(HPARA pPara,uint32 dwCode,char *pData)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TIEC1107 *pApp=(TIEC1107 *)pFramePara->App;
uint8 byPos,byOffset;
uint8 byFv = (dwCode&0xF);
uint8 byType = LHBYTE(dwCode)&0xF;
uint32 dwData=GetData(pData,&byOffset);
	
	if(dwData == VALIDDATA)
		return;
	if((byType<1) || (byType>8))
		return;
	if(byFv>4)
		return;
	if(byFv==4)
		byFv=1;
	else if(byFv==0)
		byFv = 0;
	else
		byFv += 1;
	byPos = (byType-1)*5 +byFv;
	dwData = DWBcd2Bin(dwData);
	pApp->energyData[byPos] = dwData;
	pApp->energyFlag[byPos/32] |= (1<<(byPos%32));
	Trace("dwCode=%x pos = %d data=%d",dwCode,byPos,dwData);
}
///////////////////////////////////////////////////////////////
//	函 数 名 : Rxd_YC
//	函数功能 : 电压/流数据
//	处理过程 :
//	备    注 : 0x17:电流,0x27:电压 3 5 7( A B C)
//	作    者 :
//	时    间 :
//	返 回 值 :
//	参数说明 : 
///////////////////////////////////////////////////////////////
void Rxd_YC(HPARA pPara,uint32 dwCode,char *pData)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TIEC1107 *pApp=(TIEC1107 *)pFramePara->App;
uint8 byOffset,byPos;
uint8 byType = (dwCode>>4)&0xF;
uint8 byPhase = LHBYTE(dwCode)&0xF;
uint32 dwData=GetData(pData,&byOffset);

	if(dwData == VALIDDATA)
		return;
	if((byType<1) || (byType>2))
		return;
	if((byPhase==3) || (byPhase==5) || (byPhase==7))
	{
		byPos = (byType%2)*3 +(byPhase-3)/2;
		pApp->ycData[byPos] = DWBcd2Bin(dwData);
		pApp->ycFlag |= (1<<byPos);
	}
}

///////////////////////////////////////////////////////////////
//	函 数 名 : Rxd_PQF
//	函数功能 : 功率数据
//	处理过程 :
//	备    注 : 0x167:有功功率,0x177:无功
//	作    者 :
//	时    间 :
//	返 回 值 :
//	参数说明 : 
///////////////////////////////////////////////////////////////
void Rxd_PQF(HPARA pPara,uint32 dwCode,char *pData)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TIEC1107 *pApp=(TIEC1107 *)pFramePara->App;
uint8 byOffset,byPos;
uint8 byType = (dwCode>>4)&0xF;
uint8 byPhase = LHBYTE(dwCode)&0xF;
uint32 dwData=GetData(pData,&byOffset);
	
	if(dwData == VALIDDATA)
		return;
	if((byType==3) || (byType==6) || (byType==7))
	{
		if((byPhase==1) || (byPhase==3) || (byPhase==5) || (byPhase==7))
		{
			byPos = ((byType-3) - (byType-3)%2)*2 +6 +(byPhase-1)/2;
			pApp->ycData[byPos] = DWBcd2Bin(dwData);
			pApp->ycFlag |= (1<<byPos);
		}
	}
}

void Rx_Default(HPARA pPara,char *pData)
{
uint8 byOffset;
uint32 dwFunCode=GetFunCode(pData,&byOffset);
	
	if(dwFunCode == VALIDDATA)
		return;
	pData += byOffset;

	switch(dwFunCode)
	{
	case 0x91: Rxd_Time(pPara,pData); break;	//当前时间
	case 0x92: Rxd_Date(pPara,pData); break;	//当前日期
		
	case 0x180://正向有功总
	case 0x181:
	case 0x182://正向有功峰
	case 0x183://正向有功平
	case 0x184://正向有功谷
		
	case 0x380://正向无功总
	case 0x381:
	case 0x382://正向无功峰
	case 0x383://正向无功平
	case 0x384://正向无功谷
		
	case 0x280://反向有功总
	case 0x281:
	case 0x282://反向有功峰
	case 0x283://反向有功平
	case 0x284://反向有功谷
		
	case 0x480://反向无功总
	case 0x481:
	case 0x482://反向无功峰
	case 0x483://反向无功平
	case 0x484://反向无功谷
		
	case 0x580://一象限有功总
	case 0x581:
	case 0x582://一象限有峰
	case 0x583://一象限有平
	case 0x584://一象限有谷
		
	case 0x680://2象限有功总
	case 0x681:
	case 0x682://2象限有峰
	case 0x683://2象限有平
	case 0x684://2象限有谷
		
	case 0x780://3象限有功总
	case 0x781:
	case 0x782://3象限有峰
	case 0x783://3象限有平
	case 0x784://3象限有谷
		
	case 0x880://4象限有功总
	case 0x881:
	case 0x882://4象限有峰
	case 0x883://4象限有平
	case 0x884: Rxd_DD(pPara,dwFunCode,pData);  break;
		
/*	case 0x160: Rxd_XL(pPara,dwFunCode,pData);	return; //正向有功总最大需量 
	case 0x161: Rxd_XL(pPara,dwFunCode,pData);	return; //正向有功需量峰
	case 0x162: Rxd_XL(pPara,dwFunCode,pData);	return; //正向有功需量平
	case 0x163: Rxd_XL(pPara,dwFunCode,pData);	return; //正向有功需量谷
		
	case 0x260: Rxd_XL(pPara,dwFunCode,pData);   return;//反向有功需量总
	case 0x360: Rxd_XL(pPara,dwFunCode,pData);  return;//正向无功需量总
	case 0x460: Rxd_XL(pPara,dwFunCode,pData);  return;*/ //反向无功需量总
		
	case 0x327://A相电压
	case 0x527://B相电压
	case 0x727://C相电压		
	case 0x317://A相电流
	case 0x517://B相电流
	case 0x717://C相电流
		Rxd_YC(pPara,dwFunCode,pData);break;
	case 0x137://总功率因数
	case 0x337://A功率因数
	case 0x537://B功率因数
	case 0x737: 
	case 0x167:
	case 0x367:
	case 0x567:
	case 0x767:
	case 0x177:
	case 0x377:
	case 0x577:
	case 0x777:Rxd_PQF(pPara,dwFunCode,pData);break;
	default:break;
	}
}

void _addr2MPNo(TIEC1107 *pIECApp,uint16 wAddr,uint32 dwAddrEx)
{
uint16 wMPSeq;
TSA tsa={0};

	tsa.len = 5;
	tsa.addr[0] = HIBYTE(wAddr);
	tsa.addr[1] = LOBYTE(wAddr);
	tsa.addr[2] = HHBYTE(dwAddrEx);
	tsa.addr[3] = HLBYTE(dwAddrEx);
	tsa.addr[4] = LHBYTE(dwAddrEx);
	tsa.addr[5] = LLBYTE(dwAddrEx);

	if(!TSA2MPSeqNo(&tsa,0,&wMPSeq))
		return;
	pIECApp->wMPNo = wMPSeq;
}

void RxAddr(HPARA pPara,char *pData)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TIEC1107 *pApp=(TIEC1107 *)pFramePara->App;
uint8 byPos;
uint16 wAddrHi=0;
uint32 dwAddr,dwCode;
int i=2;
int AddrLen;
	
	if(pData[1]!='(')
	{
		dwCode=GetFunCode(pData,&byPos);
		if((dwCode!=0)||(pData[byPos]!='('))
		{
			if(dwCode==0x091)
			{
				pData += byPos;
				Rxd_Time(pPara,pData);
			}
			else if(dwCode==0x92)
			{
				pData += byPos;
				Rxd_Date(pPara,pData);
			}
			return;
		}
		i = byPos+1;
	}
	
	pData += i;
	AddrLen=0;
	while(pData[AddrLen] != ')')
		AddrLen++;
	
	if(AddrLen>8)
	{
		wAddrHi=0;
		for(i=0;i<AddrLen-8;i++)
		{
			wAddrHi<<=4;
			wAddrHi |= Bcd2Dec(pData[i]);
		}
		pData+=AddrLen-8;
	}
	
	dwAddr=0;
	for(i=0;i<8;i++)
	{
		if(pData[i]==')')
			break;
		dwAddr<<=4;
		dwAddr |= Bcd2Dec(pData[i]);
	}
	if(AddrLen > 8 )
	{
		pApp->bRxEnb = TRUE;
	}
	else
	{
		if(AddrLen == 0)
			pApp->bRxEnb = TRUE;
		else
			pApp->bRxEnb = TRUE;
	}
	_addr2MPNo(pApp,wAddrHi,dwAddr);
}

BOOL _RxMonitor2(HPARA pPara,char *pData)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TIEC1107 *pApp=(TIEC1107 *)pFramePara->App;
uint8 byI;
	
	switch(*pData)
	{
	case '/':  // RX:/LGZ5\2ZMD4024457.B23, Z后面的数字代表波特率
		pData++;
		for( byI=0; byI<7; byI++)
		{
			if((pData[byI]>='0')&&(pData[byI]<='9')&&(pData[byI+1]=='\\'))
			{
				pApp->xbaud = pData[byI]-'0';
				pApp->bLogOn = TRUE;
				pApp->bNeedChBand = TRUE;
				break;
			}
		}
		return TRUE;
	case STX://开始发送报文 02
		pData++;//跳过02解析后面的报文
		_RxMonitor2(pPara,pData);
		return TRUE;
		
	case 6://开始发送报文 02
	//	if(pApp->WaitForACK)
	//	{
		//	TxCmd(pApp);
	//	}
		return TRUE;
	case '!'://报文结束
		return FALSE;
	case '0'://表地址
		RxAddr(pPara,pData);
		if(pApp->bRxEnb)
		{
			return  TRUE;//结束
		}
		return  FALSE;//结束
	case ETX://报文结束
		pApp->bRxEnb = FALSE;
		WriteToDBCenter(pPara);
		pApp->bExit = TRUE;
		return TRUE;
	case '('://对方发负荷曲线
		Rx_CurveData(pPara,pData);
		return TRUE;
	case 'P':
		pData++;
		Rx_CurveInfo(pPara,pData);
		return TRUE;
	case 01://编程
	//	RxCmd(p,pData);
		return TRUE;
	default:
		Rx_Default(pPara,pData);
		return TRUE;
	}
}
///////////////////////////////////////////////////////////////
//	函 数 名 : SearchFrame1107
//	函数功能 : 判断帧合理性
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 :
//	返 回 值 :
//	参数说明 : HPARA hBuf
///////////////////////////////////////////////////////////////
uint32 SearchFrame1107(uint8 byCtrl_Dir,BOOL bForce,HPARA hBuf,uint32 dwLen,uint32 *pdwOffset)
{
uint8 *pB=(uint8 *)hBuf;
uint32 i=0,j,dwDataLen=dwLen;

	_changeDataFormat(pB,(uint16)dwDataLen,FALSE);
	while((*pB==0) && (i<dwLen))
	{
		pB++;
		i++;
	}
	if(i)
		return FM_ERR | i;
	while(1)
	{
	/*	dwDataLen	= dwLen-dwOffset;
		if(dwDataLen < 3)
		{
			*pdwOffset	= dwOffset;
			return FM_LESS | dwDataLen;
		}*/
		for(i=1;i<dwDataLen;i++)
		{
			if(!((pB[i-1]=='\r' && pB[i]=='\n') || pB[i-1]==3))
				continue;
			i++;
			if(*pB=='/')// /LGZ4ZMB410CT647.SsE  登陆报文
				return  FM_OK | (i);
			switch(*pB)
			{
			case STX://开始发送报文 02
			case ETX://报文结束
			case '!':
			case '*'://处于编程状态??
			case 0x01://没有\r\n
			case 0x06://没有\r\n
				return FM_OK | (i);
			case '0'://表地址
				return  FM_OK | (i);
			default:			
				for(j=0;j<i-2;j++)
				{
					if(!(pB[j]>=' ' && pB[j] <=0x7F ))
					{
						return  FM_ERR | (i);//结束
					}
				}
			return  FM_OK | (i);//结束
			}
		}
		return FM_LESS | dwDataLen;
	}
}

void IEC1107_RxMonitor(HPARA pPara,uint8 *pAddr,uint8 *pBuf)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TIEC1107 *pApp=(TIEC1107 *)pFramePara->App;
char *pRx = (char *)pBuf;
uint16 wLen=pApp->wFrmLenth;
uint16 wI=0;

	if(!_RxMonitor2(pPara,pRx))
		return;

	while(wI++<wLen)
	{
		if(*pRx++!='\n')
			continue;
		if(wI>=wLen)
			return;
		if(!_RxMonitor2(pPara,pRx))
			return;
	}
}
///////////////////////////////////////////////////////////////
//	函 数 名 : IEC11107_TxNext
//	函数功能 : 读后续数据
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 :
//	返 回 值 : BOOL
//	参数说明 :
///////////////////////////////////////////////////////////////
BOOL IEC1107_TxNext(HPARA pPara,TSA *pSa,uint8 *pBuf,uint16 *pwFrameLen,uint32 *fNext)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TIEC1107 *pApp=(TIEC1107 *)pFramePara->App;
uint16 wLen=0;

	if(pFramePara->byMaxFrame == 0)
		pFramePara->byMaxFrame	= 1;
	pFramePara->realTxOadNum	= 0;
	*fNext	= 0;
	*pwFrameLen	= 0;
	if(pApp->bLogOn && pApp->bNeedChBand)
	{
		pApp->bNeedChBand = FALSE;
		if(pFramePara->dwMainOad==0x50020200)
			pApp->Program = 1;
		else
			pApp->Program = 0;
		wLen = Txd_Ack(pApp,pBuf);
		Trace("ack meter");
	}
	*pwFrameLen = wLen;
	_changeDataFormat(pBuf,wLen,TRUE);
	return (*pwFrameLen !=0);
}

///////////////////////////////////////////////////////////////
//	函 数 名 : IEC1107_TxMonitor
//	函数功能 :
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 :
//	返 回 值 : BOOL
//	参数说明 :
///////////////////////////////////////////////////////////////
BOOL IEC1107_TxMonitor(HPARA pPara,TSA *pSa,uint8 *pBuf,uint16 *pwFrameLen,uint32 *fNext)
{
TMasterFramePara *pFramePara=(TMasterFramePara *)pPara;
TIEC1107 *pApp=(TIEC1107 *)pFramePara->App;
uint8 byI;
uint16 wOffset=0;
TTime tTime1;

	if(pFramePara->byMaxFrame == 0)
		pFramePara->byMaxFrame	= 1;
	pFramePara->realTxOadNum	= 0;
	*fNext	= 0;
	*pwFrameLen	= 0;
	if(!TSA2MPSeqNo(pSa,0,&pApp->wMPNo))
		return FALSE;
	if(!pApp->bLogOn)
	{
		*pwFrameLen = Txd_LogOn(pApp,pSa,pBuf);
		*fNext	= (uint32)IEC1107_TxNext;
		_changeDataFormat(pBuf,*pwFrameLen,TRUE);
		Trace("log on meter");
		return TRUE;
	}
	if(pApp->bExit)
	{
		pApp->bExit = FALSE;
		pApp->bLogOn = FALSE;
		Trace("Quit meter");
		*pwFrameLen = Txd_quit(pApp,pBuf);
		_changeDataFormat(pBuf,*pwFrameLen,TRUE);
		return TRUE;
	}
	for(byI=0;byI<pFramePara->oadNum;byI++)
	{
		pFramePara->realTxOadNum++;
	}
	if((pFramePara->dwMainOad == 0x50020200)||(pFramePara->dwMainOad == 0x50030200))
	{//分钟冻结
		Sec2Time(pFramePara->dwDataSaveTime,&tTime1);
		wOffset = Txd_Ack_R2(pApp,&tTime1,pBuf);
	}
	*pwFrameLen	= wOffset;
	_changeDataFormat(pBuf,wOffset,TRUE);
	Trace("read data");
	return (pFramePara->realTxOadNum != 0);
}
///////////////////////////////////////////////////////////////
//	函 数 名 : IEC1107_GetGyCfg
//	函数功能 : 兰吉尔1107规约初始化
//	处理过程 :
//	备    注 :
//	作    者 :
//	时    间 :
///////////////////////////////////////////////////////////////
BOOL IEC1107_GetGyCfg(TGyCfg *pCfg)
{
	pCfg->wTxdIdleTime	= 10000;//接收帧与发送帧间隔
	pCfg->wCommIdleTime	= 500;	//字符最大间隔
	pCfg->dwRxDelayMax	= 6000; //最长等待时间
	pCfg->dwAPPSize		= sizeof(TIEC1107);
	return TRUE;
}
///////////////////////////////////////////////////////////////
//	函 数 名 : gy_IEC1107
//	函数功能 : 兰吉尔
//	处理过程 :
//	备    注 :
//	作    者 : 马玉可
//	时    间 : 2022年12月24日
//	返 回 值 : void
//	参数说明 : HPARA hPara
///////////////////////////////////////////////////////////////
void gy_IEC1107(HPARA hPara)
{
TMGyInfo *pGyInfo=(TMGyInfo *)hPara;

	pGyInfo->fGetCfg	= (FB_H)IEC1107_GetGyCfg;
	pGyInfo->fRxMonitor	= (FV_HHH)IEC1107_RxMonitor;
	pGyInfo->fSearchOneFrame = (FD_DBHDH)SearchFrame1107;
	pGyInfo->fTxMonitor	= (FB_HHHHH)IEC1107_TxMonitor;
}
#endif

