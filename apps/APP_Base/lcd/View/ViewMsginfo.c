///////////////////////////////////////////////////////////////
//	文 件 名 : ViewMsginfo.c
//	文件功能 : 消息显示
//	作    者 : 终端软件
//	创建时间 : 2025年10月05日
//	项目名称 : 南网基础应用
//	操作系统 :
//	备    注 :
//	历史记录 :
///////////////////////////////////////////////////////////////
#include <stdlib.h>
#include "app_base.h"
#include "lcd.h"
#include "ctrl.h"
extern BOOL IsBackLight(void);

#define MAC_LINE_SIZE	(32)		//一行最多显示32个字符

typedef struct
{
	uint32	dwTime;					//显示时间计数
	uint32	almTime;				//告警时间
	uint8	almChange;				//告警时间变化
	uint8	byVType;				//语音类型
	char	Info[300];				//信息内容
}TStatusInfo;

typedef struct
{
	uint32	dwTime;					//上次更新时间
	uint32	almTime;				//告警时间
	uint8	almChange;				//告警时间变化
	uint8	byVType;
	char	Info[200];				//信息内容
}TLcdAlmInfo;

typedef struct
{
	uint16	showCount;				//显示时间计数
	uint16	showTime;				//显示时间
	uint8	type;					//消息类型0-info 1-warn 2-dialog 3-车间调试
	char	Info[300];				//信息内容
}TMsgInfo;

typedef struct
{
	TStatusInfo Info[8];			//显示信息缓冲
	uint16	wPopStatus;
	uint8	byInfoRPtr;
	uint8	byInfoWPtr;				//信息
	//告警信息显示

	TLcdAlmInfo AlmInfo[8];
	uint16	wAlmStatus;
	uint8	byAlmPtr;

	TMsgInfo	msg;				//消息
	uint8	msgValid;				//消息是否有效

	uint32	dwOldKeyTime;			//上次按键时间
}TLcdInfo;


extern uint32 dwLastKeyTime;
extern void OpenBackLight(void);
extern int Display(char *p);
extern void GotoCursor(int Row,int Col);
extern uint8 g_LCDAlmFlag;

static TLcdInfo *gpLcdInfo;
static char *pCtrActMsg=NULL;

/**************************************************************
 *	函 数 名 : popInfoWrite
 *	函数功能 : 告警信息输出
 *	处理过程 :
 *	备    注 :
 *	作    者 : myk
 *	时    间 : 2020年11月30日
 *	返 回 值 : void
 *	参数说明 :
**************************************************************/
void popInfoWrite(uint8 type,uint32 *pData,uint32 almTime)
{
	TLcdInfo *p=gpLcdInfo;
	TStatusInfo *pInfo=&p->Info[p->byInfoWPtr%8];
	TTime tTime;

	GetTime(&tTime);
	switch(type)
	{
	case 0: //保电
		DF_sprintf(pInfo->Info," 类型: 保电%s\r\n 时间: %d时%d分\r\n 日期: %d月%d日",\
			pData[0]?"投入":"解除",tTime.Hour,tTime.Min,tTime.Mon,tTime.Day);
		break;
	case 1: //攻控投入
		DF_sprintf(pInfo->Info," 类型: 功率控制%s\r\n 时间: %d时%d分\r\n 日期: %d月%d日",\
			pData[0]?"投入":"解除",tTime.Hour,tTime.Min,tTime.Mon,tTime.Day);
		break;
	case 2:
		DF_sprintf(pInfo->Info," 类型: 月电控%s\r\n 时间: %d时%d分\r\n 日期: %d月%d日",\
			pData[0]?"投入":"解除",tTime.Hour,tTime.Min,tTime.Mon,tTime.Day);
		break;
	case 3:
		DF_sprintf(pInfo->Info," 类型: 购电量控%s\r\n 时间: %d时%d分\r\n 日期: %d月%d日",\
			pData[0]?"投入":"解除",tTime.Hour,tTime.Min,tTime.Mon,tTime.Day);
		break;
	case 4://功控轮次改变
		DF_sprintf(pInfo->Info," 类型: 功控轮次\r\n 轮次: 1 2 3 4 5 6 7 8 \r\n 状态: %d %d %d %d %d %d %d %d\r\n 时间: %d时%d分\r\n 日期: %d月%d日",\
			pData[0]&BIT0,(pData[0]>>1)&BIT0,(pData[0]>>2)&BIT0,(pData[0]>>3)&BIT0,(pData[0]>>4)&BIT0,(pData[0]>>5)&BIT0,(pData[0]>>6)&BIT0,(pData[0]>>7)&BIT0,\
			tTime.Hour,tTime.Min,tTime.Mon,tTime.Day);
		break;
	case 5://月电控轮次改变
		DF_sprintf(pInfo->Info," 类型: 月电控轮次\r\n 轮次: 1 2 3 4 5 6 7 8 \r\n 状态: %d %d %d %d %d %d %d %d\r\n 时间: %d时%d分\r\n 日期: %d月%d日",\
			pData[0]&BIT0,(pData[0]>>1)&BIT0,(pData[0]>>2)&BIT0,(pData[0]>>3)&BIT0,(pData[0]>>4)&BIT0,(pData[0]>>5)&BIT0,(pData[0]>>6)&BIT0,(pData[0]>>7)&BIT0,\
			tTime.Hour,tTime.Min,tTime.Mon,tTime.Day);
		break;
	case 6: //购电控轮次改变
		DF_sprintf(pInfo->Info," 类型: 购电控轮次\r\n 轮次: 1 2 3 4 5 6 7 8 \r\n 状态: %d %d %d %d %d %d %d %d\r\n 时间: %d时%d分\r\n 日期: %d月%d日",\
			pData[0]&BIT0,(pData[0]>>1)&BIT0,(pData[0]>>2)&BIT0,(pData[0]>>3)&BIT0,(pData[0]>>4)&BIT0,(pData[0]>>5)&BIT0,(pData[0]>>6)&BIT0,(pData[0]>>7)&BIT0,\
			tTime.Hour,tTime.Min,tTime.Mon,tTime.Day);
		break;
	case 7: //攻控投入
		DF_sprintf(pInfo->Info," 类型: 厂休控制%s\r\n 时间: %d时%d分\r\n 日期: %d月%d日",\
			pData[0]?"投入":"解除",tTime.Hour,tTime.Min,tTime.Mon,tTime.Day);
		break;
	case 8: //厂休控参数改变
		DF_sprintf(pInfo->Info," 类型: 厂休参数变更\r\n 时间: %d时%d分\r\n 日期: %d月%d日",\
			tTime.Hour,tTime.Min,tTime.Mon,tTime.Day);
		break;
	case 9: //时段参数改变
		DF_sprintf(pInfo->Info," 类型: 时段参数变更\r\n 时间: %d时%d分\r\n 日期: %d月%d日",\
			tTime.Hour,tTime.Min,tTime.Mon,tTime.Day);
		break;
	case 10: //月电控参数改变
		DF_sprintf(pInfo->Info," 类型: 月电控参变更\r\n 时间: %d时%d分\r\n 日期: %d月%d日",\
			tTime.Hour,tTime.Min,tTime.Mon,tTime.Day);
		break;
	case 11: //购电控参数改变
		DF_sprintf(pInfo->Info," 类型: 购电控参变更\r\n 时间: %d时%d分\r\n 日期: %d月%d日",\
			tTime.Hour,tTime.Min,tTime.Mon,tTime.Day);
		break;
	case 12: //遥控结果
		{
			int32 value = *(int32 *)&pData[1];

			if(value >= 0)
			{
				DF_sprintf(pInfo->Info," 类型: 遥控\r\n 轮次: 第%d轮\r\n 结果: 拉闸\r\n 功率: %d.%04dKw\r\n 时间: %d时%d分\r\n 日期: %d月%d日",\
			pData[0],value/10000,value%10000,tTime.Hour,tTime.Min,tTime.Mon,tTime.Day);
			}
			else
			{
				value = 0-value;
				DF_sprintf(pInfo->Info," 类型: 遥控\r\n 轮次: 第%d轮\r\n 结果: 拉闸\r\n 功率: -%d.%04dKw\r\n 时间: %d时%d分\r\n 日期: %d月%d日",\
			pData[0],value/10000,value%10000,tTime.Hour,tTime.Min,tTime.Mon,tTime.Day);
			}
		}
		break;
	case 13: //遥控解除
		DF_sprintf(pInfo->Info," 类型: 遥控\r\n 状态: 限电解除\r\n 轮次: 第%d轮\r\n 时间: %d时%d分\r\n 日期: %d月%d日",\
			pData[0],tTime.Hour,tTime.Min,tTime.Mon,tTime.Day);
		break;
	case 14: //电控结果
		if(HHBYTE(pData[0]) == CTRL_BEK)
			DF_sprintf(pInfo->Info," 轮次: 第%d轮\r\n 原因: 购电不足\r\n 结果: 拉闸成功",HLBYTE(pData[0]));
		else
			DF_sprintf(pInfo->Info," 轮次: 第%d轮\r\n 原因: 月电量超限\r\n 结果: 拉闸成功",HLBYTE(pData[0]));
		break;
	case 15: //功控结果
		if(HHBYTE(pData[0]) == CTRL_XDPK)
			DF_sprintf(pInfo->Info," 轮次: 第%d轮\r\n 类型: 临时限电控\r\n 原因: 功率超限\r\n 结果: 拉闸成功",HLBYTE(pData[0]));
		else if(HHBYTE(pData[0]) == CTRL_FRPK)
			DF_sprintf(pInfo->Info," 轮次: 第%d轮\r\n 类型: 厂休控\r\n 原因: 功率超限\r\n 结果: 拉闸成功",HLBYTE(pData[0]));
		else
			DF_sprintf(pInfo->Info," 轮次: 第%d轮\r\n 类型: 时段控\r\n 原因: 功率超限\r\n 结果: 拉闸成功",HLBYTE(pData[0]));
		break;
	case 16: //临时限电参数改变
		DF_sprintf(pInfo->Info," 类型: 临时限电控参变更\r\n 时间: %d时%d分\r\n 日期: %d月%d日",\
			tTime.Hour,tTime.Min,tTime.Mon,tTime.Day);
		break;
	case 17: //时段控结束
		DF_sprintf(pInfo->Info," 类型: 时段失效,控制解除\r\n 时间: %d时%d分\r\n 日期: %d月%d日",\
			tTime.Hour,tTime.Min,tTime.Mon,tTime.Day);
		break;
	default: return;
	}
	//关闭上一条告警
	pInfo->dwTime	= GetRSecs();
	pInfo->almTime = almTime;
	pInfo->almChange = 0;
	p->wPopStatus	|= (1<<(p->byInfoWPtr%8));
	p->byInfoWPtr++;
//	app_Trace("pop info type %d delay %d",type,almTime);
}

void AlmInfoWrite(uint8 byType,uint32 *pPara,uint32 almTime)
{
	TLcdInfo *p=gpLcdInfo;
	TLcdAlmInfo *pInfo=&p->AlmInfo[byType];
	int nTmp;

	switch(byType)
	{
	case CTRL_YK: //遥控命令检查
		DF_sprintf(pInfo->Info," 类型: 遥控\r\n 状态: 告警\r\n 计时: 剩余%d秒\r\n 轮次: 第%d轮",pPara[0],pPara[1]);
		break;
	case CTRL_MEK: //月电控运行信息
		DF_sprintf(pInfo->Info," 状态: 告警\r\n 类型: 月电控\r\n 电量: %dkWh\r\n %s: %dkWh\r\n 轮次: 第%d轮\r\n 计时: 剩余%d秒",
			pPara[0],pPara[4]==0?"告警":"定值",pPara[1],pPara[2],pPara[3]);
		break;
	case CTRL_BEK: //购电控运行信息
		nTmp	= (int)(pPara[0]);
		if(nTmp < 0)
		{
			nTmp	= -nTmp;
			if(pPara[2])
			{
				DF_sprintf(pInfo->Info," 状态: 告警\r\n 类型: 购电控\r\n 欠费: %dkWh\r\n 定值: %dkWh\r\n 轮次: 第%d轮",
					nTmp,pPara[1],pPara[2]);
			}
			else
			{
				DF_sprintf(pInfo->Info," 状态: 告警\r\n 类型: 购电控\r\n 欠费: %dkWh\r\n 定值: %dkWh\r\n ",
					nTmp,pPara[1]);
			}
		}
		else
		{
			if(pPara[2])
			{
				DF_sprintf(pInfo->Info," 状态: 告警\r\n 类型: 购电控\r\n 剩余: %dkWh\r\n 告警: %dkWh\r\n 轮次: 第%d轮",
					pPara[0],pPara[1],pPara[2]);
			}
			else if(pPara[1])
			{
				DF_sprintf(pInfo->Info," 状态: 告警\r\n 类型: 购电控\r\n 剩余: %dkWh\r\n 告警: %dkWh\r\n",
					pPara[0],pPara[1]);
			}
			else
			{
				DF_sprintf(pInfo->Info," 状态: 告警\r\n 类型: 购电控\r\n 剩余: %dkWh\r\n 定值: %dkWh\r\n",
					pPara[0],pPara[1]);
			}
		}
		break;
	case CTRL_XDPK: //当前功率下浮控
		DF_sprintf(pInfo->Info," 状态: 告警\r\n 类型: 临时限电控\r\n 功率: %dkW\r\n 定值: %dkW\r\n 轮次: 第%d轮\r\n 计时: 剩余%d秒",
				pPara[0],pPara[1],pPara[2],pPara[3]);
		break;
	case CTRL_FRPK: //厂休控
		DF_sprintf(pInfo->Info," 状态: 告警\r\n 类型: 厂休控\r\n 功率: %dkW\r\n 定值: %dkW\r\n 轮次: 第%d轮\r\n 计时: 剩余%d秒",
				pPara[0],pPara[1],pPara[2],pPara[3]);
		break;
	case CTRL_TMPK: //时段控
		DF_sprintf(pInfo->Info," 状态: 告警\r\n 类型: 时段控\r\n 功率: %dkW\r\n 定值: %dkW\r\n 轮次: 第%d轮\r\n 计时: 剩余%d秒",
				pPara[0],pPara[1],pPara[2],pPara[3]);
		break;
	default	: //关闭对应的告警
		if(byType & 0x80)
		{
			byType &= 0x7f;
			p->wAlmStatus	&= ~(1<<byType);
		}
		return;
	}
	pInfo->dwTime = GetRSecs();
	pInfo->almTime	= almTime;
	pInfo->almChange = 0;
	p->wAlmStatus	|= (1<<byType);
//	app_Trace("alm info type %d delay %d status %x",byType,almTime,p->wAlmStatus);
}

void msgWrite(uint8 byType,uint16 showTime,char *msg,uint16 len)
{
	TLcdInfo *p=gpLcdInfo;
	TMsgInfo *pInfo=&p->msg;
	char tmp[MAC_LINE_SIZE+1];
	uint8 i,num,size;

	if(showTime == 0)
	{
		if(byType == 0)
			pInfo->showTime = 12;
		else if(byType == 1)
			pInfo->showTime = 20;
		else if(byType == 2)
			pInfo->showTime = 10;
		else
			pInfo->showTime = showTime;
	}
	else
		pInfo->showTime = showTime;

	pInfo->showCount = 0;
	pInfo->type = byType;
	p->msgValid = 1;
//	printf("type %d msg %s \n",byType,msg);
	memset(pInfo->Info,0,sizeof(pInfo->Info));
	if(byType != 2)
	{
		num = (len+MAC_LINE_SIZE-1)/MAC_LINE_SIZE;
		num = min(num,8);
		for (i=0;i<num;i++)
		{
			if((i+1) == num)
				size = len - MAC_LINE_SIZE*i;
			else
				size = MAC_LINE_SIZE;
			memset(tmp,0,sizeof(tmp));
			memcpy(tmp,&msg[i*MAC_LINE_SIZE],size);
			strcpy(&pInfo->Info[i*MAC_LINE_SIZE],tmp);
			pInfo->Info[i*MAC_LINE_SIZE+size] = '\n';
		}
	}
	else
		memcpy(pInfo->Info,msg,min(len,300));
}


BOOL getMsgSta(char *status,uint8 len)
{
	TLcdInfo *p=gpLcdInfo;
	TMsgInfo *pInfo = &p->msg;

	if(p->msgValid == 0)
		return FALSE;
	if(pInfo->type != 2)
		return FALSE;
	if(++pInfo->showCount > pInfo->showTime)
	{
		g_LCDAlmFlag&= ~BIT0;
		p->msgValid = 0;
	}
	memset(status,0,len);
	memcpy(status,pInfo->Info,min(len,strlen(pInfo->Info)));
	if(!IsBackLight())
	{
		OpenBackLight();
		g_LCDAlmFlag|=(BIT0|BIT7);
	}
	return TRUE;
}

BOOL popMsgShow(void)
{
	TSysData *pSysData = pGetSysData();
	TLcdInfo *p=gpLcdInfo;
	TMsgInfo *pInfo = &p->msg;

	if(p->msgValid == 0)
		return FALSE;
	if(pInfo->type == 2)
		return FALSE;

	pInfo->showCount += 1;
	if((pInfo->showCount > pInfo->showTime)||((int)pInfo->showCount < 0)
		||((pSysData->Program.byStatus==0x5A)&&((uint32)(GetMSecs()-dwLastKeyTime) < 10000))
		)
	{
		p->msgValid = 0;
		return FALSE;
	}
	pCtrActMsg	= pInfo->Info;
	pCtrActMsg[299]	= 0;
	return TRUE;
}

BOOL popInfoShow(void)
{
	TLcdInfo *p=gpLcdInfo;
	uint8 byLast=p->byInfoWPtr-8;
	TStatusInfo *pInfo;
	uint32 nowTime=GetRSecs();
	uint32 almTime;
	uint8 byI;

	if(p->wPopStatus == 0)
		return FALSE;
	p->wPopStatus	&= 0xFF;
	for(byI=0;byI<8;byI++,byLast++)
	{
		if(p->wPopStatus & (1<<(byLast%8)))
		{
			pInfo=&p->Info[byLast%8];
			if(pInfo->almChange == 0)
			{
				if((p->wPopStatus & (~(1<<(byLast%8))))|| p->wAlmStatus)
				{
					almTime = (pInfo->dwTime+pInfo->almTime);
					pInfo->almTime = min(pInfo->almTime,5);
					if(nowTime < almTime)
						pInfo->dwTime = nowTime;
					pInfo->almChange = 1;
				}
			}
			//弹出式信息显示(无其他告警时1分钟、有其他告警时6秒)
//			app_Trace("info delay %d %d",(uint32)(nowTime - pInfo->dwTime) , pInfo->almTime);
			if((uint32)(nowTime - pInfo->dwTime) > pInfo->almTime)
				p->wPopStatus &= ~(1<<(byLast%8));
			else
				break;
		}
	}
	if(byI >= 8)
		return FALSE;
	pCtrActMsg	= pInfo->Info;
	pCtrActMsg[299]	= 0;
	return TRUE;
}

BOOL almInfoShow(void)
{
	TLcdInfo *p=gpLcdInfo;
	TLcdAlmInfo *pInfo=p->AlmInfo;
	uint32 nowTime=GetRSecs();
	uint8 byI;

	for(byI=0;byI<8;byI++,pInfo++)
	{
		if(p->wAlmStatus & (1<<byI))
		{
//			app_Trace("alm delay %d %d",(uint32)(nowTime - pInfo->dwTime) , pInfo->almTime);
			if((uint32)(nowTime - pInfo->dwTime) > pInfo->almTime)
				p->wAlmStatus &= ~(1<<byI);
		}
	}
	if(p->wAlmStatus == 0)
		return FALSE;
	pInfo=p->AlmInfo;
	for(byI=0;byI<8;byI++,p->byAlmPtr++)
	{
		if(p->wAlmStatus & (1<<(p->byAlmPtr%8)))
		{
			pInfo	+= (p->byAlmPtr%8);
			break;
		}
	}
	p->byAlmPtr++;
	pCtrActMsg	= pInfo->Info;
	pCtrActMsg[99]	= 0;
	return TRUE;
}

static void OnKey(HPARA hPara,uint32 dwKey)
{
	TLcdInfo *p=gpLcdInfo;

	p->wPopStatus = 0;
	p->wAlmStatus = 0;
	ClearWin();
	WinClose();
	return;
}

static void OnPaint(HPARA hPara,BOOL bActive)
{
	uint8 showType = 0;
	//状态信息显示
	if(!popMsgShow())
	{
		showType++;
		if(!popInfoShow())
		{
			showType++;
			//告警信息显示
			if(!almInfoShow())
			{
				g_LCDAlmFlag&= ~BIT1;
 				ClearWin();
 				WinClose();
				return;
			}
		}
	}
	if(!IsBackLight())
	{
		OpenBackLight();
		g_LCDAlmFlag|=(BIT1|BIT7);
	}
	ClearWin();
	GotoCursor(16,0);
	Display(pCtrActMsg);
}

BOOL PopMsgWin(void)
{
	TWin *pWin;
	TDCCfg *p;

	//判断在巡显状态则关闭巡显
	pWin=WinOpen();
	if(NULL==pWin)
	{
		return FALSE;
	}
	pWin->ipszTitle = "           操作信息";
	pWin->ibTitle	= TRUE;
	p=&pWin->iCfg;
	p->fOnTimeOut	= StdTimeOut;
	p->fOnKey		= OnKey;
	p->fOnPaint		= OnPaint;
	p->bBarEnable	= TRUE;
	WinOnActive(pWin);
	return TRUE;
}

BOOL IsAlmStatus(void)
{
TLcdInfo *p=gpLcdInfo;

	if(NULL == p)
		return FALSE;
	if((p->msgValid)&&((p->msg.type == 1)||(p->msg.type == 0)||(p->msg.type == 3)))
	{//重要信息
		PopMsgWin();
	}
	else if(p->wPopStatus || p->wAlmStatus)
	{//其他信息按键60秒内不显示
		if((uint32)(GetMSecs()-dwLastKeyTime) >= 60000)
		{
			PopMsgWin();
			return TRUE;
		}
	}
	if((p->msgValid&&p->msg.type == 1))
	{
		return TRUE;
	}
	return FALSE;
}

void infoInit(void)
{
	TLcdInfo *p;

	gpLcdInfo	= malloc(sizeof(TLcdInfo));
	memset(gpLcdInfo,0,sizeof(TLcdInfo));
	p	= gpLcdInfo;
	p->byInfoRPtr	= 0;
	p->byInfoWPtr	= 0;
}

