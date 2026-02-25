#include "__def.h"
#include <stdlib.h>
#include <string.h>
#include "usros.h"
#include "usrtime.h"
#include "usrfunc.h"
#include "usrdos.h"
#include <time.h>
#include <stdio.h>
#include "lcd.h"
#include "lcdflat.h"
#include "Flat_MZH.h"
#if(MTP_LCD)
TWin Win[MAX_WINNUM];
//当前活动控件
TMenu ActiveMenu;				//当前选中的菜单项信息
TWin *pAW;						//活动窗口信息
BOOL bAutoRedraw;				//自动刷屏
BOOL gbPwd;
#if(MLCD_CURVE)
TCurve g_Curve;
#endif
const uint8 HzBits[72]={0};
FONT_PARA s_fp[] ={
	{15, 16, 8}					//16, 下标0对应的字体是主字体
};
///////////////////////////////////////////////////////////////
//	函 数 名 : InitFlat_Lcd
//	函数功能 : 液晶模块启动入口
//	处理过程 :
//	备    注 :
//	作    者 : jiangjy
//	时    间 : 2015年9月23日
//	返 回 值 : void
//	参数说明 : void
///////////////////////////////////////////////////////////////
void InitFlat_Lcd(void)
{
uint32 *ZK;
TZkInfo *pZK;
int i;
int fb;
char szFileName[128]={0};
char szDirName[128] = { 0 };
uint32 dwZKLen=sizeof(uint32)*0x20000;

	ZK	= MemAlloc(dwZKLen);
	memset(&ActiveMenu,0,sizeof(TMenu));
	memset(Win,0,sizeof(Win));
	pAW			= NULL;
	bAutoRedraw	= FALSE;
	for ( i=0; i<FONTMAX; ++i )
	{
		memset( &s_fp[i].zk, 0, sizeof(s_fp[i].zk) );
	}
	if(!GetAppRunPath(szDirName, sizeof(szDirName)))
	{
		Trace("Get app run path failed");
		return;
	}
#if(MOS_LINUX)
	//字符集文件放在程序同级路径下的lib文件夹中
	DF_sprintf(szFileName, "%s/../lib/ZKG.DWN", szDirName);
#else
	DF_sprintf(szFileName, "%s/../vclib/ZKG.DWN", szDirName);
#endif
	if ((fb = open(szFileName, O_RDONLY)) < 0)
	{
		Trace("open %s fail!!!",szFileName);
		return;
	}
	lseek(fb, 0, 0);
	read(fb, (uint8 *)ZK, dwZKLen);
    close(fb);
	//字库
	pZK	= (TZkInfo *)&ZK[0xc80/sizeof(uint32)];//去掉引导图片偏移
	pZK->p16	= (uint8*)((size_t)pZK->p16-0x420C80+(size_t)pZK);
	pZK->pEMap	= (uint8*)((size_t)pZK->pEMap-0x420C80+(size_t)pZK);
	pZK->pCIndex= (uint16*)((size_t)pZK->pCIndex-0x420C80+(size_t)pZK);
	pZK->pCMap	= (uint8*)((size_t)pZK->pCMap-0x420C80+(size_t)pZK);
	if(pZK->MAGIC != 0x5a4d5241)
	{//非字库
		return;
	}
	for ( i=0; i<FONTMAX; ++i )
	{
		if( s_fp[i].CWidth	== 16)
		{//16字体字库
			s_fp[i].zk.SNum		= pZK->w16Num;	//特殊字库字符个数
			s_fp[i].zk.pSStart	= pZK->p16;		//特殊字库入口
			s_fp[i].zk.pEStart	= pZK->pEMap;	//英文字库入口
			s_fp[i].zk.CNum		= pZK->wCNum;	//中文字库入库
			s_fp[i].zk.pCIndex	= pZK->pCIndex;	//中文索引表入口
			s_fp[i].zk.pCStart	= pZK->pCMap;	//中文字库入口
		}
	}
	Trace("lcd flat init");
}

static BOOL SearhHz(uint16 *pStart,uint16 wHz, FONT_TYPE Font)
{//查找汉字偏移
uint16 wTmp;

	if( *pStart>s_fp[Font].zk.CNum
		|| s_fp[Font].zk.pCStart==0
		|| s_fp[Font].zk.pCIndex==0 )
		return FALSE;
	if(s_fp[Font].zk.pCIndex[*pStart] == wHz)
	{
		return TRUE;
	}
	for( wTmp=0; wTmp<s_fp[Font].zk.CNum; ++ wTmp )
	{
		if (s_fp[Font].zk.pCIndex[wTmp] == wHz)
		{
			*pStart = wTmp;
			return TRUE;
		}
	}
	return FALSE;
}

uint8 *GetCMap(char *p, uint32 Font)
{//中文字库
uint32 MOFFSET=(CCHAR_H(Font)*((CCHAR_W(Font)+7)/8));
uint16 wHz= MW((uint8)(p[1]),(uint8)p[0]);//MW(p[1],p[0]);
uint16 Start=0;

	if(SearhHz(&Start,wHz,(FONT_TYPE)Font))
	{
		return (uint8*)&s_fp[Font].zk.pCStart[Start*MOFFSET];
	}
	return (uint8 *)HzBits;
}

uint8 *GetEMap(char ch, FONT_TYPE Font)
{//英文字库
int OffSet=ch*(ECHAR_H(Font)*((ECHAR_W(Font)+7)/8));

	if( s_fp[Font].zk.pEStart==0 )
	{
		return (uint8 *)HzBits;
	}
	return &s_fp[Font].zk.pEStart[OffSet];
}

uint8 *GetSMap(char *pSC, FONT_TYPE Font)
{//获取特殊字符点阵
int Row=pSC[0]-1;
int Col=pSC[1]-'a';
int OffSet = Row*26+Col; //a-z 26个字符

    if(OffSet < 0)
	{
		return (uint8 *)HzBits;
	}
	if((OffSet > s_fp[Font].zk.SNum)
		|| (s_fp[Font].zk.pSStart==0))
	{
		return (uint8 *)HzBits;
	}
	OffSet = OffSet*(CCHAR_H(Font)*((CCHAR_W(Font)+7)/8));
	return &s_fp[Font].zk.pSStart[OffSet];
}

void StandarSelectKey(uint32 dwKey,int *pSelect,int nMax,int nUpDownStep)
{
	if (nUpDownStep==0)
		nUpDownStep = 1;
	if(NULL==pSelect)
		return;
	if(nMax<1)
	{
		pSelect[0]=0;
		return;
	}
	switch(dwKey)
	{
	case KEY_LEFT:
		if(--pSelect[0]>=nMax)
			pSelect[0] = nMax-1;
		break;
	case KEY_RIGHT:
		if(++pSelect[0]>=nMax)
			pSelect[0] = 0;
		break;
	case KEY_UP:
		pSelect[0] -= nUpDownStep;
		if (pSelect[0]>=nMax)
			pSelect[0] = nMax-1;
		break;
	case KEY_DOWN:
		pSelect[0] += nUpDownStep;
		if (pSelect[0]>=nMax)
			pSelect[0] = 0;
		break;
	}
	pSelect[0] += nMax;
	pSelect[0] %= nMax;
}

int ToPixelLen( int nLen )
{//nLen-半个字节数，根据字节数返回象素个数
	nLen = (nLen&PS_VAL_MASK);
	return nLen*ECHAR_W(GetFont());
}

int GetStrPixelLen( const char *sz )
{//获取字符串长度的象素长度
	if (sz==NULL)
		return 0;
	return strlen(sz)*ECHAR_W(GetFont()); //返回像素数
}
#endif


