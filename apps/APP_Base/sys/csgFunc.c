 ///////////////////////////////////////////////////////////////
//	文 件 名 : csgFunc.c
//	文件功能 :
//	作    者 : crazy
//	创建时间 : 2025.5.29
//	项目名称 : sys.base
//	操作系统 : CSG
//	备    注 :
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "md5.h"

//计算MD5值
void makeMd5(uint8 *buf, uint32 buflen,uint8 *outbuf)
{
	MD5_CTX md5;
	
	MD5Init(&md5);				//初始化
	MD5Update(&md5,buf,29);		//进行初步分组加
	MD5Final(&md5,outbuf);		//进行后序的补足，并加密
}

void show_ddPoint(char *showInfo,uint8 infoSize,char *pHead,uint64 value,uint8 valuePoint,uint8 showPonit,BOOL bValid)
{
	uint64 integer;
	uint32 unit=1,decimal;
	char szTmp[22];
	uint8 i;
	
	memset(showInfo,0,infoSize);
	if(bValid)
	{
		for (i=0;i<valuePoint;i++)
			unit*=10;	
		//数据正式和小数部分
		integer = value/unit;
		decimal = (uint32)(value%unit);
		
		if(valuePoint>showPonit)
		{//
			unit = 1;
			for (i=0;i<(valuePoint-showPonit);i++)
				unit*=10;
			decimal /= unit;
		}
		else
		{
			unit = 1;
			for (i=0;i<(showPonit-valuePoint);i++)
				unit*=10;
			decimal *= unit;
		}
		snprintf(szTmp,sizeof(szTmp),"%s%%6llu.%%0%du",pHead,showPonit);
		snprintf(showInfo,infoSize,szTmp,integer,decimal);
	}
	else
	{
		snprintf(showInfo,infoSize,"%s------.",pHead);
		for(i=0;i<showPonit;i++)
		{
			strcat(showInfo,"-");
		}
	}
}

void show_xlInfo(char *showInfo,uint8 infoSize,char *pHead,uint32 dwValue,TTime time,BOOL bValid)
{
	int32 value;
	uint32 integer,decimal;
	char szTmp[31];
	BOOL bNeg=FALSE;
	
	memset(showInfo,0,infoSize);
	if(bValid)
	{
		value = (int32)dwValue;
		if (value < 0)
		{
			value = (int32)(0-value);
			bNeg = TRUE;
		}
		//数据正式和小数部分
		integer = value/10000;
		decimal = value%10000;
		
		snprintf(szTmp,sizeof(szTmp),"%s%s%%2u.%%04u %02d-%02d-%02d %02d:%02d",pHead,bNeg?"-":" ",time.wYear%100,time.Mon,time.Day,time.Hour,time.Min);
		snprintf(showInfo,infoSize,szTmp,integer,decimal);
	}
	else
	{
		snprintf(showInfo,infoSize,"%s--.----",pHead);
	}
}