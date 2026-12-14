///////////////////////////////////////////////////////////////
//	文 件 名 : ViewAlarmInfo.c
//	文件功能 : 告警内容显示
//	作    者 : 终端软件
//	创建时间 : 2025年10月05日
//	项目名称 : 南网基础应用
//	操作系统 : 
//	备    注 : 
//	历史记录 : 
///////////////////////////////////////////////////////////////
#include "app_base.h"
#include "lcd.h"
extern TCsgAlm *pGetDispLastAlmInfo(uint16 wNo);
extern uint16 csgReadAlm(uint16 wMPNo,uint32 dwDI,TTime *pSTime,TTime *pETime,uint8 byOrder,uint8 *pBuf,uint16 wMaxLen,uint8 *next);
extern uint32 GetAlmSize(TCsgAlm *pAlm);
extern uint16 DA2Pn(uint8 byDa1,uint8 byDa2);

static void OnPaint(HPARA hPara,int nPage);
static void OnCreate(HPARA hPara);
static uint8 getIndex(uint8 byType);
static char *szDD[] = {"正有功","反有功","无功 I","无功II"};
static char *szVol[] = {"Ua","Ub","Uc"};
static char *szCur[] = {"Ia","Ib","Ic"};
static char *szFV[] = {"总","A ","B ","C "};
static char *szStat[] = {"恢复","发生"};
static uint16 AlmNum = 0;
static char cache[2048] = {0};
extern const WIN_STRUCT g_wsTxt[WS_TXT_SIZE];

static void DispArd2(TCsgAlm *pAlm,int nPage);
static void DispArd3(TCsgAlm *pAlm,int nPage);
static void DispArd4(TCsgAlm *pAlm,int nPage);
static void DispArd5(TCsgAlm *pAlm,int nPage);
static void DispArd6(TCsgAlm *pAlm,int nPage);
static void DispArd7(TCsgAlm *pAlm,int nPage);
static void DispArd8(TCsgAlm *pAlm,int nPage);
static void DispArd9(TCsgAlm *pAlm,int nPage);
static void DispArd10(TCsgAlm *pAlm,int nPage);
static void DispArd11(TCsgAlm *pAlm,int nPage);
static void DispArd12(TCsgAlm *pAlm,int nPage);
static void DispArd13(TCsgAlm *pAlm,int nPage);
static void DispArd14(TCsgAlm *pAlm,int nPage);
static void DispArd15(TCsgAlm *pAlm,int nPage);
static void DispArd16(TCsgAlm *pAlm,int nPage);
static void DispArd17(TCsgAlm *pAlm,int nPage);
static void DispArd18(TCsgAlm *pAlm,int nPage);
static void DispArd19(TCsgAlm *pAlm,int nPage);
static void DispArd20(TCsgAlm *pAlm,int nPage);
static void DispArd21(TCsgAlm *pAlm,int nPage);
static void DispArd22(TCsgAlm *pAlm,int nPage);
static void DispArd23(TCsgAlm *pAlm,int nPage);
static void DispArd24(TCsgAlm *pAlm,int nPage);
static void DispArd25(TCsgAlm *pAlm,int nPage);
static void DispArd26(TCsgAlm *pAlm,int nPage);
static void DispArd27(TCsgAlm *pAlm,int nPage);
static void DispArd28(TCsgAlm *pAlm,int nPage);
static void DispArd29(TCsgAlm *pAlm,int nPage);
static void DispArd30(TCsgAlm *pAlm,int nPage);
static void DispArd31(TCsgAlm *pAlm,int nPage);
static void DispArd32(TCsgAlm *pAlm,int nPage);
static void DispArd33(TCsgAlm *pAlm,int nPage);
static void DispArd34(TCsgAlm *pAlm,int nPage);
static void DispArd36(TCsgAlm *pAlm,int nPage);
static void DispArd37(TCsgAlm *pAlm,int nPage);
static void DispArd38(TCsgAlm *pAlm,int nPage);
static void DispArd39(TCsgAlm *pAlm,int nPage);
static void DispArd40(TCsgAlm *pAlm,int nPage);
static void DispArd41(TCsgAlm *pAlm,int nPage);
static void DispArd43(TCsgAlm *pAlm,int nPage);
static void DispArd97(TCsgAlm *pAlm,int nPage);
static uint16 GetArd97Pages(TCsgAlm *pAlm,uint16 wNum);

static TAlmType tAlmType[]=
{
	{0x01,	7,	"计量装置门开闭"},			//ard2
	{0x02,	7,	"电流反极性"},				//ard2
	{0x03,	7,	"电压逆相序"},				//ard2
	{0x04,	7,	"电流不平衡"},				//ard2
	{0x05,	7,	"电压不平衡"},				//ard2
	{0x06,	7,	"零序电流偏大"},			//ard2
	{0x07,	7,	"A相CT二次侧短路"},			//ard2
	{0x08,	7,	"B相CT二次侧短路"},			//ard2
	{0x09,	7,	"C相CT二次侧短路"},			//ard2
	{0x0A,	7,	"A相CT二次侧开路"},			//ard2
	{0x0B,	7,	"B相CT二次侧开路"},			//ard2
	{0x0C,	7,	"C相CT二次侧开路"},			//ard2
	{0x0D,	7,	"A相潮流反向"},				//ard2
	{0x0E,	7,	"B相潮流反向"},				//ard2
	{0x0F,	7,	"C相潮流反向"},				//ard2
	{0x10,	7,	"A相电流过流"},				//ard2
	{0x11,	7,	"B相电流过流"},				//ard2
	{0x12,	7,	"C相电流过流"},				//ard2
	{0x13,	7,	"A相电流失流"},				//ard2
	{0x14,	7,	"B相电流失流"},				//ard2
	{0x15,	7,	"C相电流失流"},				//ard2
	{0x16,	7,	"A相电压失压"},				//ard2
	{0x17,	7,	"B相电压失压"},				//ard2
	{0x18,	7,	"C相电压失压"},				//ard2
	{0x19,	7,	"全失压"},					//ard2
	{0x1A,	7,	"A相电压过压"},				//ard2
	{0x1B,	7,	"B相电压过压"},				//ard2
	{0x1C,	7,	"C相电压过压"},				//ard2
	{0x1D,	7,	"A相电压断相"},				//ard2
	{0x1E,	7,	"B相电压断相"},				//ard2
	{0x1F,	7,	"C相电压断相"},				//ard2
	{0x20,	4,	"A相电压畸变"},				//ard14
	{0x21,	4,	"B相电压畸变"},				//ard14
	{0x22,	4,	"C相电压畸变"},				//ard14
	{0x23,	4,	"A相电流畸变"},				//ard14
	{0x24,	4,	"B相电流畸变"},				//ard14
	{0x25,	4,	"C相电流畸变"},				//ard14
	{0x26,	7,	"无功过补偿"},				//ard2
	{0x27,	7,	"无功欠补偿"},				//ard2
	{0x28,	7,	"功率超定值"},				//ard2
	{0x29,	7,	"负荷过载"},				//ard2
	{0x2A,	7,	"超合同容量用电"},			//ard2
	{0x2B,	2,	"剩余电费不足"},			//ard4
	{0x2C,	11,	"示度下降"},				//ard3
	{0x2D,	11,	"电能表飞走"},				//ard3
	{0x2E,	7,	"电能表停走"},				//ard2
	{0x2F,	1,	"电能表通讯失败"},			//ard1
	{0x30,	11,	"差动告警"},				//ard3
	{0x31,	4,	"最大需量手动复零"},		//ard7
	{0x32,	1,	"时钟电池电压过低"},		//ard1
	{0x33,	7,	"终端掉电"},				//ard2
	{0x34,	7,	"终端上电"},				//ard2
	{0x35,	7,	"电能表编程时间更改"},		//ard2
	{0x36,	1,	"电能表时段或费率更改"},	//ard1
	{0x37,	3,	"电能表脉冲常数更改"},		//ard6
	{0x38,	3,	"计量互感器倍率更改"},		//ard5
	{0x39,	2,	"遥信变位"},				//ard9
	{0x3A,	2,	"月通信流量越限"},			//ard10
	{0x3B,	2,	"继电器变位"},				//ard12
	{0x3C,	2,	"电能表拉合闸失败"},		//ard12
	{0x3D,	2,	"抄表失败"},				//ard21
	{0x3E,	2,	"电能表时钟异常"},			//ard13
	{0x3F,	1,	"电能表校时失败"},			//ard1
	{0x40,	2,	"表ABC相失压总次数"},		//ard15
	{0x41,	2,	"表ABC相失流总次数"},		//ard16
	{0x42,	2,	"表三相潮流反向总次数"},	//ard17
	{0x43,	2,	"电能表编程总次数"},		//ard18
	{0x44,	4,	"A相电压偏差越限"},			//ard14
	{0x45,	4,	"B相电压偏差越限"},			//ard14  
	{0x46,	4,	"c相电压偏差越限"},			//ard14 
	{0x47,	4,	"频率偏差越限"},			//ard14
	{0x48,	4,	"A相闪变越限"},				//ard14
	{0x49,	4,	"B相闪变越限"},				//ard14
	{0x4A,	4,	"C相闪变越限"},				//ard14
	{0x4B,	4,	"电压不平衡越限"},			//ard14
	{0x4C,	12,	"发现未知电表"},			//ard22
	{0x4D,	4,	"表端钮盒开启告警"},		//ard11
	{0x4E,	4,	"表盖开启告警"},			//ard11
	{0x4F,	1,	"费率参数表编程次数更改"},	//ard23
	{0x50,	1,	"阶梯表编程次数更改"},		//ard24
	{0x51,	1,	"异常插卡告警"},			//ard25
	{0x52,	1,	"非法插卡告警"},			//ard26
	{0x53,	1,	"恒定磁场干扰告警"},		//ard1
	{0x54,	1,	"负荷开关误动作告警"},		//ard1
	{0x55,	1,	"电源异常告警"},		    //ard1
#ifndef FUNC_CURDROP
	{0x56,	2,	"备用电池异常告警"},		//ard33
#endif
	{0x57,	2,	"SIM卡更换告警"},			//ard27
	{0x58,	2,	"电表通信模块更换告警"},	//ard36
	{0x60,	2,	"安全监测告警"},			//ard29
	{0x61,	2,	"测量点参数变更"},			//ard28
	{0x62,	6,	"终端模块更换告警"},		//ard30
	{0x63,	1,	"拓扑信息变更"},		    //ard31
	{0x64,	7,	"电能表计量芯片故障"},		//ard2
	{0x65,	1,	"文件传输情况告警"},		//ard32
	{0x66,	1,	"低压故障告警"},			//ard34
	{0x67,	7,	"负荷控制回路断线告警"},	//ard37
	{0x68,	3,	"负荷控制告警"},			//ard38
	{0x70,	2,	"操作系统异常告警"},		//ard39
	{0x71,	2,	"微应用异常告警"},			//ard40
	{0x80,	4,	"安全管理告警"},			//ard41
	{0x81,	2,	"A相电压质量异常"},			//ard20
	{0x82,	2,	"B相电压质量异常"},			//ard20
	{0x83,	2,	"C相电压质量异常"},			//ard20
	{0x85,	44,	"A相暂态电压异常"},			//ard43
	{0x86,	44,	"B相暂态电压异常"},			//ard43
	{0x87,	44,	"C相暂态电压异常"},			//ard43
	{0xFC,	2,	"分支装置停上电信息"},		//ard97
};
typedef struct _TLcdAlarmInfo{
	char Buf[WS_TXT_SIZE][31];
	uint16 wNo;
	uint32 dwDI;
	TTime tFTime;
	TTime tTTime;
}TLcdAlarmInfo;

void ViewAlarmInfo(uint16 no,uint32 di,TTime ftime,TTime ttime)
{
TWin *pWin;
TDCCfg *p;
TLcdAlarmInfo *pCfgPara;
PARA_WIN_STRUCT *pWinPara;
uint8 byI;
	
	pWin = WinOpenOnDesk();
	if(NULL==pWin)
		return ;
	
	p = &pWin->iCfg;
	p->fOnPaint = OnPaint;
	p->fOnCreate = OnCreate;
	pWin->hWinVar = MemAlloc(sizeof(TLcdAlarmInfo) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	pCfgPara = (TLcdAlarmInfo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
	pCfgPara->wNo = no;
	pCfgPara->dwDI = di;
	pCfgPara->tFTime = ftime;
	pCfgPara->tTTime = ttime;
	pWinPara = (PARA_WIN_STRUCT *)pWin->hWinVar;
	for(byI=0;byI<WS_TXT_SIZE;byI++)
		pWinPara[byI].adwPara[2] = (size_t)pCfgPara->Buf[byI];
	SetWinStruct( p,g_wsTxt, ArraySize(g_wsTxt), 1 );
	WinOnActive(pWin);
}

uint16 readAlm(void)
{
TWin *pWin = GetActiveWin();
TLcdAlarmInfo *pCfg = (TLcdAlarmInfo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
TCsgAlm *pCsgAlm;
uint8 next = 0;
uint16 wNum = 0, wI = 0, Num = 0;
uint8 *pBuf = (uint8 *)cache;
uint16 remain = 2048;

	while((wNum = csgReadAlm(pCfg->wNo,pCfg->dwDI,&pCfg->tFTime,&pCfg->tTTime,0,pBuf,remain,&next)))
	{
		for (wI=0;wI<wNum;wI++)
		{
			pCsgAlm = (TCsgAlm *)pBuf;
			pBuf += GetAlmSize(pCsgAlm);
			remain -= GetAlmSize(pCsgAlm);
		}
		Num += wNum;
		if(next == 0)
			break;
	}
	return Num;
}

void OnPaint(HPARA hPara,int nPage)
{
TWin *pWin = GetActiveWin();
TLcdAlarmInfo *pCfg = (TLcdAlarmInfo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int32 nInd;
TTime tTime;
TCsgAlm *pCsgAlm = (TCsgAlm *)cache;
TCsgAlm almInfo;
uint8 AlmPage,byPage;

	SetLineInfo(FONT16,0);
	SetTxtStyle(0, PS_WIN_LEFT);
	
	nInd = 0;	
	if (AlmNum)
	{	
		//ARD97按节点数量动态分页，由专属显示函数完成记录定位和绘制
		if (pCsgAlm->Head.byType == 97)
		{
			DispArd97(pCsgAlm,nPage);
			return;
		}
		AlmPage = tAlmType[getIndex(pCsgAlm->Head.byAlmNo)].byPageNum;
		//缓存按实际记录长度存放，复制时避免读到记录末尾之外
		memset(&almInfo,0,sizeof(almInfo));
		memcpy(&almInfo,cache+(GetAlmSize(pCsgAlm)*(nPage/AlmPage)),GetAlmSize(pCsgAlm));
		byPage = nPage%AlmPage;
		if (0 == byPage)
		{
			DF_sprintf( pCfg->Buf[nInd++], "告警序号: %d/%d",(nPage/AlmPage)+1,AlmNum);
			DF_sprintf( pCfg->Buf[nInd++], "告警编码: E20000%02X", almInfo.Head.byAlmNo);
			DF_sprintf( pCfg->Buf[nInd++], "测量点号: %03d",almInfo.Head.wMPNo);
			DF_sprintf( pCfg->Buf[nInd++], "%s",tAlmType[getIndex(almInfo.Head.byAlmNo)].szAlmName);
			if ((almInfo.Head.byStatus==0) || (almInfo.Head.byStatus==1))
				DF_sprintf( pCfg->Buf[nInd++], "告警状态: %s",szStat[almInfo.Head.byStatus]);
			else
				DF_sprintf( pCfg->Buf[nInd++], "告警状态: 无效");
			if((almInfo.Head.byType == 20)||(almInfo.Head.byType == 43))
				MSec2Time(almInfo.Head.nTimeMs,&tTime);
			else
				Sec2Time(almInfo.Head.dwTime,&tTime);
			DF_sprintf( pCfg->Buf[nInd++], "%04d-%02d-%02d %02d:%02d:%02d",tTime.wYear,tTime.Mon,tTime.Day,tTime.Hour,tTime.Min,tTime.Sec);
			return;
		}
		
		switch(almInfo.Head.byType)
		{
		case 2: 
			DispArd2(&almInfo, byPage);	
			break;
		case 3: 
			DispArd3(&almInfo, byPage);	
			break;
		case 4: 
			DispArd4(&almInfo, byPage);	
			break;
		case 5: 
			DispArd5(&almInfo, byPage);	
			break;
		case 6: 
			DispArd6(&almInfo, byPage);	
			break;
		case 7: 
			DispArd7(&almInfo, byPage);	
			break;
		case 8: 
			DispArd8(&almInfo, byPage);	
			break;
		case 9: 
			DispArd9(&almInfo, byPage);	
			break;
		case 10: 
			DispArd10(&almInfo, byPage);	
			break;
		case 11: 
			DispArd11(&almInfo, byPage);	
			break;
		case 12: 
			DispArd12(&almInfo, byPage);	
			break;
		case 13: 
			DispArd13(&almInfo, byPage);	
			break;
		case 14: 
			DispArd14(&almInfo, byPage);	
			break;
		case 15: 
			DispArd15(&almInfo, byPage);	
			break;
		case 16: 
			DispArd16(&almInfo, byPage);	
			break;
		case 17: 
			DispArd17(&almInfo, byPage);	
			break;
		case 18: 
			DispArd18(&almInfo, byPage);	
			break;
		case 19: 
			DispArd19(&almInfo, byPage);	
			break;
		case 20: 
			DispArd20(&almInfo, byPage);	
			break;
		case 21: 
			DispArd21(&almInfo, byPage);	
			break;
		case 22: 
			DispArd22(&almInfo, byPage);	
			break;
		case 23: 
			DispArd23(&almInfo, byPage);	
			break;
		case 24: 
			DispArd24(&almInfo, byPage);	
			break;
		case 25: 
			DispArd25(&almInfo, byPage);	
			break;
		case 26: 
			DispArd26(&almInfo, byPage);	
			break;
		case 27: 
			DispArd27(&almInfo, byPage);	
			break;
		case 28: 
			DispArd28(&almInfo, byPage);	
			break;
		case 29: 
			DispArd29(&almInfo, byPage);	
			break;
		case 30: 
			DispArd30(&almInfo, byPage);	
			break;
		case 31: 
			DispArd31(&almInfo, byPage);	
			break;
		case 32: 
			DispArd32(&almInfo, byPage);	
			break;
		case 33: 
			DispArd33(&almInfo, byPage);	
			break;
		case 34: 
			DispArd34(&almInfo, byPage);	
			break;
		case 36: 
			DispArd36(&almInfo, byPage);	
			break;
		case 37: 
			DispArd37(&almInfo, byPage);	
			break;
		case 38: 
			DispArd38(&almInfo, byPage);	
			break;
		case 39: 
			DispArd39(&almInfo, byPage);	
			break;
		case 40: 
			DispArd40(&almInfo, byPage);	
			break;
		case 41: 
			DispArd41(&almInfo, byPage);	
			break;
		case 43:
			DispArd43(&almInfo, byPage);
			break;
		default:
			break;
		}
	}
	else
	{
		DF_sprintf( pCfg->Buf[nInd++], "");
		DF_sprintf( pCfg->Buf[nInd++], "        告警信息");
		DF_sprintf( pCfg->Buf[nInd++], "");
		DF_sprintf( pCfg->Buf[nInd++], "     无%08X告警事件",pCfg->dwDI);
		DF_sprintf( pCfg->Buf[nInd++], "");
		DF_sprintf( pCfg->Buf[nInd++], "");		
	}	
}

void OnCreate(HPARA hPara)
{
TWin *pWin = GetActiveWin();
TLcdAlarmInfo *pCfg = (TLcdAlarmInfo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
uint8 byI;

	AlmNum = readAlm();
	byI = getIndex(LLBYTE(pCfg->dwDI));
	if (byI == 0xFF)
		AlmNum = 0;
	if (AlmNum)
	{
		//仅ARD97统计实际页数，其他告警保持原有固定分页方式
		if (LLBYTE(pCfg->dwDI) == 0xFC)
			SetPageMax(GetArd97Pages((TCsgAlm *)cache,AlmNum));
		else
			SetPageMax(tAlmType[byI].byPageNum*AlmNum);
	}
}


void DispArd2(TCsgAlm *pAlm,int nPage)
{
TWin *pWin = GetActiveWin();
TLcdAlarmInfo *pCfg = (TLcdAlarmInfo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nInd = 0,w;
uint32 absValue;
int32 data;

	if (nPage == 1)
	{
		DF_sprintf( pCfg->Buf[nInd++], "发生时电度(kWh)");
		for (w = 0; w < 4; w++)
		{
			if ((uint32)pAlm->Ard.Ard2.DD[w] != 0xFFFFFFFF)
			{
				data = (int32)pAlm->Ard.Ard2.DD[w];
				if (w < 2)
					DF_sprintf(pCfg->Buf[nInd++], "%s: %6d.%02d", szDD[w], pAlm->Ard.Ard2.DD[w]/100, pAlm->Ard.Ard2.DD[w] % 100);
				else
				{
					absValue = (data < 0) ? -data : data;
					DF_sprintf(pCfg->Buf[nInd++], "%s: %s%6d.%02d", szDD[w], (data < 0) ? "-" : "", absValue/100, absValue % 100);
				}
			}
			else
			{
				DF_sprintf(pCfg->Buf[nInd++], "%s: xxxxxx.xx", szDD[w]);
			}
		}
	}
	else if (nPage == 2)
	{
		DF_sprintf( pCfg->Buf[nInd++], "发生时电压(V)");
		for (w=0;w<3;w++)
		{
			if((uint32)pAlm->Ard.Ard2.YC[w] != 0xFFFFFFFF)
				DF_sprintf( pCfg->Buf[nInd++], "%s: %3d.%d",szVol[w],pAlm->Ard.Ard2.YC[w]/10,pAlm->Ard.Ard2.YC[w]%10);
			else
				DF_sprintf( pCfg->Buf[nInd++], "%s: xxx.x",szVol[w]);
		}
	}
	else if (nPage == 3)
	{
		DF_sprintf( pCfg->Buf[nInd++], "发生时电流(A)");
		for (w=0;w<3;w++)
		{
			if((uint32)pAlm->Ard.Ard2.YC[w+3] != 0xFFFFFFFF)
			{
				if (pAlm->Ard.Ard2.YC[w+3]<0)
				{
					pAlm->Ard.Ard2.YC[w+3] = 0-pAlm->Ard.Ard2.YC[w+3];
					DF_sprintf( pCfg->Buf[nInd++], "%s:-%3d.%03d",szCur[w],pAlm->Ard.Ard2.YC[w+3]/1000,pAlm->Ard.Ard2.YC[w+3]%1000);
				}
				else
				{
					DF_sprintf( pCfg->Buf[nInd++], "%s: %3d.%03d",szCur[w],pAlm->Ard.Ard2.YC[w+3]/1000,pAlm->Ard.Ard2.YC[w+3]%1000);
				}
			}
			else
				DF_sprintf( pCfg->Buf[nInd++], "%s: xxx.xxx",szCur[w]);
		}
	}
	else if (nPage == 4)
	{
		DF_sprintf( pCfg->Buf[nInd++], "发生时有功功率 KW");
		for (w=0;w<4;w++)
		{
			if((uint32)pAlm->Ard.Ard2.YC[w+6] != 0xFFFFFFFF)
			{
				if (pAlm->Ard.Ard2.YC[w+6]<0)
				{
					pAlm->Ard.Ard2.YC[w+6] = 0-pAlm->Ard.Ard2.YC[w+6];
					DF_sprintf( pCfg->Buf[nInd++], "%s:-%2d.%04d",szFV[w],pAlm->Ard.Ard2.YC[w+6]/10000,pAlm->Ard.Ard2.YC[w+6]%10000);
				}
				else
				{
					DF_sprintf( pCfg->Buf[nInd++], "%s: %2d.%04d",szFV[w],pAlm->Ard.Ard2.YC[w+6]/10000,pAlm->Ard.Ard2.YC[w+6]%10000);
				}
			}
			else
				DF_sprintf( pCfg->Buf[nInd++], "%s: xx.xxxx",szFV[w]);
		}
	}
	else if (nPage == 5)
	{
		DF_sprintf( pCfg->Buf[nInd++], "发生时无功功率 Kvar");
		for (w=0;w<4;w++)
		{
			if(pAlm->Ard.Ard2.YC[w+10] != 0xFFFFFFFF)
			{
				if (pAlm->Ard.Ard2.YC[w+10]<0)
				{
					pAlm->Ard.Ard2.YC[w+10] =0-pAlm->Ard.Ard2.YC[w+10];
					DF_sprintf( pCfg->Buf[nInd++], "%s:-%2d.%04d",szFV[w],pAlm->Ard.Ard2.YC[w+10]/10000,pAlm->Ard.Ard2.YC[w+10]%10000);
				}
				else
				{
					DF_sprintf( pCfg->Buf[nInd++], "%s: %2d.%04d",szFV[w],pAlm->Ard.Ard2.YC[w+10]/10000,pAlm->Ard.Ard2.YC[w+10]%10000);
				}
			}
			else
				DF_sprintf( pCfg->Buf[nInd++], "%s: xx.xxxx",szFV[w]);
		}
	}
	else if (nPage == 6)
	{
		DF_sprintf( pCfg->Buf[nInd++], "发生时功率因数");
		for (w=0;w<4;w++)
		{
			printf("index %d value %x \n",w,pAlm->Ard.Ard2.YC[w+14]);
			if(pAlm->Ard.Ard2.YC[w+14] != 0xFFFFFFFF)
			{
				if (pAlm->Ard.Ard2.YC[w+14]<0)
				{
					pAlm->Ard.Ard2.YC[w+14]= 0-pAlm->Ard.Ard2.YC[w+14];
					DF_sprintf( pCfg->Buf[nInd++], "%s:-%d.%03d",szFV[w],pAlm->Ard.Ard2.YC[w+14]/1000,pAlm->Ard.Ard2.YC[w+14]%1000);
				}
				else
				{
					DF_sprintf( pCfg->Buf[nInd++], "%s: %d.%03d",szFV[w],pAlm->Ard.Ard2.YC[w+14]/1000,pAlm->Ard.Ard2.YC[w+14]%1000);
				}
			}
			else
				DF_sprintf( pCfg->Buf[nInd++], "%s: x.xxxx",szFV[w]);
		}
	}

}

void DispArd3(TCsgAlm *pAlm,int nPage)
{
TWin *pWin = GetActiveWin();
TLcdAlarmInfo *pCfg = (TLcdAlarmInfo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nInd = 0,w;
uint32 absValue;
int32 data;
	if (nPage == 1)
	{
		DF_sprintf( pCfg->Buf[nInd++], "发生前电度(kWh)");
		for (w = 0; w < 4; w++)
		{
			if ((uint32)pAlm->Ard.Ard3.DDbef[w] != 0xFFFFFFFF)
			{
				data = (int32)pAlm->Ard.Ard3.DDbef[w];
				if (w < 2)
					DF_sprintf(pCfg->Buf[nInd++], "%s: %6d.%02d", szDD[w], pAlm->Ard.Ard3.DDbef[w]/100, pAlm->Ard.Ard3.DDbef[w] % 100);
				else
				{
					absValue = (data < 0) ? -data : data;
					DF_sprintf(pCfg->Buf[nInd++], "%s: %s%d.%02d", szDD[w], (data < 0) ? "-" : "", absValue/100, absValue % 100);
				}
			}
			else
			{
				DF_sprintf(pCfg->Buf[nInd++], "%s: xxxxxx.xx", szDD[w]);
			}
		}
	}
	else if (nPage == 2)
	{
		DF_sprintf( pCfg->Buf[nInd++], "发生前电压(V)");
		for (w=0;w<3;w++)
		{
			if((uint32)pAlm->Ard.Ard3.YCbef[w] != 0xFFFFFFFF)
				DF_sprintf( pCfg->Buf[nInd++], "%s: %3d.%d",szVol[w],pAlm->Ard.Ard3.YCbef[w]/10,pAlm->Ard.Ard3.YCbef[w]%10);
			else
				DF_sprintf( pCfg->Buf[nInd++], "%s: xxx.x",szVol[w]);
		}
	}
	else if (nPage == 3)
	{
		DF_sprintf( pCfg->Buf[nInd++], "发生前电流(A)");
		for (w=0;w<3;w++)
		{
			if((uint32)pAlm->Ard.Ard3.YCbef[w+3] != 0xFFFFFFFF)
			{
				if (pAlm->Ard.Ard3.YCbef[w+3]<0)
				{
					pAlm->Ard.Ard3.YCbef[w+3] = 0-pAlm->Ard.Ard3.YCbef[w+3];
					DF_sprintf( pCfg->Buf[nInd++], "%s:-%3d.%03d",szCur[w],pAlm->Ard.Ard3.YCbef[w+3]/1000,pAlm->Ard.Ard3.YCbef[w+3]%1000);
				}
				else
				{
					DF_sprintf( pCfg->Buf[nInd++], "%s: %3d.%03d",szCur[w],pAlm->Ard.Ard3.YCbef[w+3]/1000,pAlm->Ard.Ard3.YCbef[w+3]%1000);
				}
			}
			else
				DF_sprintf( pCfg->Buf[nInd++], "%s: xxx.xxx",szCur[w]);
		}
	}
	else if (nPage == 4)
	{
		DF_sprintf( pCfg->Buf[nInd++], "发生前有功功率 KW");
		for (w=0;w<4;w++)
		{
			if((uint32)pAlm->Ard.Ard3.YCbef[w+6] != 0xFFFFFFFF)
			{
				if (pAlm->Ard.Ard3.YCbef[w+6]<0)
				{
					pAlm->Ard.Ard3.YCbef[w+6] = 0-pAlm->Ard.Ard3.YCbef[w+6];
					DF_sprintf( pCfg->Buf[nInd++], "%s:-%2d.%04d",szFV[w],pAlm->Ard.Ard3.YCbef[w+6]/10000,pAlm->Ard.Ard3.YCbef[w+6]%10000);
				}
				else
				{
					DF_sprintf( pCfg->Buf[nInd++], "%s: %2d.%04d",szFV[w],pAlm->Ard.Ard3.YCbef[w+6]/10000,pAlm->Ard.Ard3.YCbef[w+6]%10000);
				}
			}
			else
				DF_sprintf( pCfg->Buf[nInd++], "%s: xx.xxxx",szFV[w]);
		}
	}
	else if (nPage == 5)
	{
		DF_sprintf( pCfg->Buf[nInd++], "发生前无功功率 Kvar");
		for (w=0;w<4;w++)
		{
			if((uint32)pAlm->Ard.Ard3.YCbef[w+10] != 0xFFFFFFFF)
			{
				if (pAlm->Ard.Ard3.YCbef[w+10]<0)
				{
					pAlm->Ard.Ard3.YCbef[w+10] = 0-pAlm->Ard.Ard3.YCbef[w+10];
					DF_sprintf( pCfg->Buf[nInd++], "%s:-%2d.%04d",szFV[w],pAlm->Ard.Ard3.YCbef[w+10]/10000,pAlm->Ard.Ard3.YCbef[w+10]%10000);
				}
				else
				{
					DF_sprintf( pCfg->Buf[nInd++], "%s: %2d.%04d",szFV[w],pAlm->Ard.Ard3.YCbef[w+10]/10000,pAlm->Ard.Ard3.YCbef[w+10]%10000);
				}
			}
			else
				DF_sprintf( pCfg->Buf[nInd++], "%s: xx.xxxx",szFV[w]);
		}
	}
	/*else if (nPage == 6)
	{
		DF_sprintf( pCfg->Buf[nInd++], "发生前功率因数");
		for (w=0;w<4;w++)
		{
			if((uint32)pAlm->Ard.Ard3.YCbef[w+14] != 0xFFFFFFFF)
			{
				if (pAlm->Ard.Ard3.YCbef[w+14]<0)
				{
					pAlm->Ard.Ard3.YCbef[w+14] = 0-pAlm->Ard.Ard3.YCbef[w+14];
					DF_sprintf( pCfg->Buf[nInd++], "%s:-%d.%03d",szFV[w],pAlm->Ard.Ard3.YCbef[w+14]/10000,(pAlm->Ard.Ard3.YCbef[w+14]%10000)/10);
				}
				else
				{
					DF_sprintf( pCfg->Buf[nInd++], "%s: %d.%03d",szFV[w],pAlm->Ard.Ard3.YCbef[w+14]/10000,(pAlm->Ard.Ard3.YCbef[w+14]%10000)/10);
				}
			}
			else
			{
				DF_sprintf( pCfg->Buf[nInd++], "%s: x.xxx",szFV[w]);
			}
		}
	}*/
	else if (nPage == 6)
	{
		DF_sprintf( pCfg->Buf[nInd++], "发生后电度(kWh)");
		for (w = 0; w < 4; w++)
		{
			if ((uint32)pAlm->Ard.Ard3.DDaft[w] != 0xFFFFFFFF)
			{
				data = (int32)pAlm->Ard.Ard3.DDaft[w];
				if (w < 2)
					DF_sprintf(pCfg->Buf[nInd++], "%s: %6d.%02d", szDD[w], pAlm->Ard.Ard3.DDaft[w]/100, pAlm->Ard.Ard3.DDaft[w] % 100);
				else
				{
					absValue = (data < 0) ? -data : data;
					DF_sprintf(pCfg->Buf[nInd++], "%s: %s%d.%02d", szDD[w], (data < 0) ? "-" : "", absValue/100, absValue % 100);
				}
			}
			else
			{
				DF_sprintf(pCfg->Buf[nInd++], "%s: xxxxxx.xx", szDD[w]);
			}
		}
	}
	else if (nPage == 7)
	{
		DF_sprintf( pCfg->Buf[nInd++], "发生后电压(V)");
		for (w=0;w<3;w++)
		{
			if((uint32)pAlm->Ard.Ard3.YCaft[w] != 0xFFFFFFFF)
				DF_sprintf( pCfg->Buf[nInd++], "%s: %3d.%d",szVol[w],pAlm->Ard.Ard3.YCaft[w]/100,(pAlm->Ard.Ard3.YCaft[w]%100)/10);
			else
				DF_sprintf( pCfg->Buf[nInd++], "%s: xxx.x",szVol[w]);
		}
	}
	else if (nPage == 8)
	{
		DF_sprintf( pCfg->Buf[nInd++], "发生后电流(A)");
		for (w=0;w<3;w++)
		{
			if((uint32)pAlm->Ard.Ard3.YCaft[w+3] != 0xFFFFFFFF)
			{
				if (pAlm->Ard.Ard3.YCaft[w+3]<0)
				{
					pAlm->Ard.Ard3.YCaft[w+3] = 0-pAlm->Ard.Ard3.YCaft[w+3];
					DF_sprintf( pCfg->Buf[nInd++], "%s:-%3d.%03d",szCur[w],pAlm->Ard.Ard3.YCaft[w+3]/1000,pAlm->Ard.Ard3.YCaft[w+3]%1000);
				}
				else
				{
					DF_sprintf( pCfg->Buf[nInd++], "%s: %3d.%03d",szCur[w],pAlm->Ard.Ard3.YCaft[w+3]/1000,pAlm->Ard.Ard3.YCaft[w+3]%1000);
				}
			}
			else
				DF_sprintf( pCfg->Buf[nInd++], "%s: xxx.xxx",szCur[w]);
		}
	}
	else if (nPage == 9)
	{
		DF_sprintf( pCfg->Buf[nInd++], "发生后有功功率 KW");
		for (w=0;w<4;w++)
		{
			if(pAlm->Ard.Ard3.YCaft[w+6] != 0xFFFFFFFF)
			{
				if (pAlm->Ard.Ard3.YCaft[w+6]<0)
				{
					pAlm->Ard.Ard3.YCaft[w+6] = 0-pAlm->Ard.Ard3.YCaft[w+6];
					DF_sprintf( pCfg->Buf[nInd++], "%s:-%2d.%04d",szFV[w],pAlm->Ard.Ard3.YCaft[w+6]/10000,pAlm->Ard.Ard3.YCaft[w+6]%10000);
				}
				else
				{
					DF_sprintf( pCfg->Buf[nInd++], "%s: %2d.%04d",szFV[w],pAlm->Ard.Ard3.YCaft[w+6]/10000,pAlm->Ard.Ard3.YCaft[w+6]%10000);
				}
			}
			else
				DF_sprintf( pCfg->Buf[nInd++], "%s: xx.xxxx",szFV[w]);
		}
	}
	else if (nPage == 10)
	{
		DF_sprintf( pCfg->Buf[nInd++], "发生后无功功率 Kvar");
		for (w=0;w<4;w++)
		{
			if(pAlm->Ard.Ard3.YCaft[w+10] != 0xFFFFFFFF)
			{
				if (pAlm->Ard.Ard3.YCaft[w+10]<0)
				{
					pAlm->Ard.Ard3.YCaft[w+10] = 0-pAlm->Ard.Ard3.YCaft[w+10];
					DF_sprintf( pCfg->Buf[nInd++], "%s:-%xd.%04d",szFV[w],pAlm->Ard.Ard3.YCaft[w+10]/10000,pAlm->Ard.Ard3.YCaft[w+10]%10000);
				}
				else
				{
					DF_sprintf( pCfg->Buf[nInd++], "%s: %xd.%04d",szFV[w],pAlm->Ard.Ard3.YCaft[w+10]/10000,pAlm->Ard.Ard3.YCaft[w+10]%10000);
				}
			}
			else
				DF_sprintf( pCfg->Buf[nInd++], "%s: x.xxxx",szFV[w]);
		}
	}
	/*else if (nPage == 12)
	{
		DF_sprintf( pCfg->Buf[nInd++], "发生后功率因数");
		for (w=0;w<4;w++)
		{
			if(pAlm->Ard.Ard3.YCaft[w+14] != 0xFFFFFFFF)
			{
				if (pAlm->Ard.Ard3.YCaft[w+14]<0)
				{
					pAlm->Ard.Ard3.YCaft[w+14] = 0-pAlm->Ard.Ard3.YCaft[w+14];
					DF_sprintf( pCfg->Buf[nInd++], "%s:-%d.%03d",szFV[w],pAlm->Ard.Ard3.YCaft[w+14]/10000,(pAlm->Ard.Ard3.YCaft[w+14]%10000)/10);
				}
				else
				{
					DF_sprintf( pCfg->Buf[nInd++], "%s: %d.%03d",szFV[w],pAlm->Ard.Ard3.YCaft[w+14]/10000,(pAlm->Ard.Ard3.YCaft[w+14]%10000)/10);
				}
			}
			else
				DF_sprintf( pCfg->Buf[nInd++], "%s: x.xxx",szFV[w]);
		}
	}*/
}

void DispArd4(TCsgAlm *pAlm,int nPage)
{
TWin *pWin = GetActiveWin();
TLcdAlarmInfo *pCfg = (TLcdAlarmInfo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nInd = 0,w;
uint32 absValue;
int32 data;
	if (nPage == 1)
	{
		DF_sprintf( pCfg->Buf[nInd++], "发生时电度(kWh)");
		for (w = 0; w < 4; w++)
		{
			if ((uint32)pAlm->Ard.Ard4.DD[w] != 0xFFFFFFFF)
			{
				data = (int32)pAlm->Ard.Ard4.DD[w];
				if (w < 2)
					DF_sprintf(pCfg->Buf[nInd++], "%s: %6d.%02d", szDD[w], pAlm->Ard.Ard4.DD[w]/100, pAlm->Ard.Ard4.DD[w] % 100);
				else
				{
					absValue = (data < 0) ? -data : data;
					DF_sprintf(pCfg->Buf[nInd++], "%s: %s%d.%02d", szDD[w], (data < 0) ? "-" : "", absValue/100, absValue % 100);
				}
			}
			else
			{
				DF_sprintf(pCfg->Buf[nInd++], "%s: xxxxxx.xx", szDD[w]);
			}
		}
		DF_sprintf( pCfg->Buf[nInd++], "剩余金额: %d(元)",pAlm->Ard.Ard4.dwLeftDD);
	}

}

void DispArd5(TCsgAlm *pAlm,int nPage)
{
TWin *pWin = GetActiveWin();
TLcdAlarmInfo *pCfg = (TLcdAlarmInfo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nInd = 0,w;
uint32 absValue;
int32 data;
	if (nPage == 1)
	{
		DF_sprintf( pCfg->Buf[nInd++], "发生时电度(kWh)");
		for (w = 0; w < 4; w++)
		{
			if ((uint32)pAlm->Ard.Ard5.DD[w] != 0xFFFFFFFF)
			{
				data = (int32)pAlm->Ard.Ard5.DD[w];
				if (w < 2)
					DF_sprintf(pCfg->Buf[nInd++], "%s: %6d.%02d", szDD[w], pAlm->Ard.Ard5.DD[w]/100, pAlm->Ard.Ard5.DD[w] % 100);
				else
				{
					absValue = (data < 0) ? -data : data;
					DF_sprintf(pCfg->Buf[nInd++], "%s: %s%d.%02d", szDD[w], (data < 0) ? "-" : "", absValue/100, absValue % 100);
				}
			}
			else
			{
				DF_sprintf(pCfg->Buf[nInd++], "%s: xxxxxx.xx", szDD[w]);
			}
		}
	}
	else if (nPage == 2)
	{
		DF_sprintf( pCfg->Buf[nInd++], "发生前PT:%05d",pAlm->Ard.Ard5.PTbef);
		DF_sprintf( pCfg->Buf[nInd++], "发生前CT:%05d",pAlm->Ard.Ard5.CTbef);
		DF_sprintf( pCfg->Buf[nInd++], "");
		DF_sprintf( pCfg->Buf[nInd++], "发生后PT:%05d",pAlm->Ard.Ard5.PTaft);
		DF_sprintf( pCfg->Buf[nInd++], "发生后CT:%05d",pAlm->Ard.Ard5.CTaft);
	}
}

void DispArd6(TCsgAlm *pAlm,int nPage)
{
TWin *pWin = GetActiveWin();
TLcdAlarmInfo *pCfg = (TLcdAlarmInfo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nInd = 0,w;
uint32 absValue;
int32 data;
	if (nPage == 1)
	{
		DF_sprintf( pCfg->Buf[nInd++], "发生时电度(kWh)");
		for (w = 0; w < 4; w++)
		{
			if ((uint32)pAlm->Ard.Ard6.DD[w] != 0xFFFFFFFF)
			{
				data = (int32)pAlm->Ard.Ard6.DD[w];
				if (w < 2)
					DF_sprintf(pCfg->Buf[nInd++], "%s: %6d.%02d", szDD[w], pAlm->Ard.Ard6.DD[w]/100, pAlm->Ard.Ard6.DD[w] % 100);
				else
				{
					absValue = (data < 0) ? -data : data;
					DF_sprintf(pCfg->Buf[nInd++], "%s: %s%d.%02d", szDD[w], (data < 0) ? "-" : "", absValue/100, absValue % 100);
				}
			}
			else
			{
				DF_sprintf(pCfg->Buf[nInd++], "%s: xxxxxx.xx", szDD[w]);
			}
		}
	}
	else if (nPage == 2)
	{
		DF_sprintf( pCfg->Buf[nInd++], "发生前电表常数");
		DF_sprintf( pCfg->Buf[nInd++], "有功:%06d p/(kWh)",pAlm->Ard.Ard6.AConstbef);
		DF_sprintf( pCfg->Buf[nInd++], "无功:%06d p/(kvarh)",pAlm->Ard.Ard6.RConstbef);
		DF_sprintf( pCfg->Buf[nInd++], "");
		DF_sprintf( pCfg->Buf[nInd++], "发生后电表常数");
		DF_sprintf( pCfg->Buf[nInd++], "有功:%06d p/(kWh)",pAlm->Ard.Ard6.AConstaft);
		DF_sprintf( pCfg->Buf[nInd++], "无功:%06d p/(kvarh)",pAlm->Ard.Ard6.RConstaft);
	}
}

void DispArd7(TCsgAlm *pAlm,int nPage)
{
TWin *pWin = GetActiveWin();
TLcdAlarmInfo *pCfg = (TLcdAlarmInfo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nInd = 0,w;
TTime tXl;
uint32 absValue;
int32 data;
	if (nPage == 1)
	{
		DF_sprintf( pCfg->Buf[nInd++], "发生时电度(kWh)");
		for (w = 0; w < 4; w++)
		{
			if ((uint32)pAlm->Ard.Ard7.DD[w] != 0xFFFFFFFF)
			{
				data = (int32)pAlm->Ard.Ard7.DD[w];
				if (w < 2)
					DF_sprintf(pCfg->Buf[nInd++], "%s: %6d.%02d", szDD[w], pAlm->Ard.Ard7.DD[w]/100, pAlm->Ard.Ard7.DD[w] % 100);
				else
				{
					absValue = (data < 0) ? -data : data;
					DF_sprintf(pCfg->Buf[nInd++], "%s: %s%d.%02d", szDD[w], (data < 0) ? "-" : "", absValue/100, absValue % 100);
				}
			}
			else
			{
				DF_sprintf(pCfg->Buf[nInd++], "%s: xxxxxx.xx", szDD[w]);
			}
		}
	}
	else if (nPage == 2)
	{
		DF_sprintf( pCfg->Buf[nInd++], "总最大需量及发生时间");
		if ((pAlm->Ard.Ard7.XL[0].dwValue != 0xFFFFFF) && (pAlm->Ard.Ard7.XL[0].dwValue != 0x000000))
		{
			DF_sprintf( pCfg->Buf[nInd++], "正向有功: %2d.%04d kW",pAlm->Ard.Ard7.XL[0].dwValue/10000,pAlm->Ard.Ard7.XL[0].dwValue%10000);
			DF_sprintf(pCfg->Buf[nInd++],"发生时间:");
			Sec2Time(pAlm->Ard.Ard7.XL[0].dwTime,&tXl);
			DF_sprintf(pCfg->Buf[nInd++], "%04d-%02d-%02d %02d:%02d:%02d",tXl.wYear,tXl.Mon,tXl.Day,tXl.Hour,tXl.Min,tXl.Sec);
		}
		else
		{
			DF_sprintf( pCfg->Buf[nInd++], "正向有功: %**.****");
			DF_sprintf(pCfg->Buf[nInd++],"发生时间:");
			DF_sprintf(pCfg->Buf[nInd++],"YYYY-MM-DD HH:mm:SS");
		}

		if ((pAlm->Ard.Ard7.XL[1].dwValue != 0xFFFFFF) && (pAlm->Ard.Ard7.XL[1].dwValue != 0x000000))
		{
			DF_sprintf( pCfg->Buf[nInd++], "反向有功: %2d.%04d kW",pAlm->Ard.Ard7.XL[1].dwValue/10000,pAlm->Ard.Ard7.XL[1].dwValue%10000);
			DF_sprintf(pCfg->Buf[nInd++],"发生时间:");
			Sec2Time(pAlm->Ard.Ard7.XL[1].dwTime,&tXl);
			DF_sprintf(pCfg->Buf[nInd++], "%04d-%02d-%02d %02d:%02d:%02d",tXl.wYear,tXl.Mon,tXl.Day,tXl.Hour,tXl.Min,tXl.Sec);
		}
		else
		{
			DF_sprintf( pCfg->Buf[nInd++], "反向有功: %**.****");
			DF_sprintf(pCfg->Buf[nInd++],"发生时间:");
			DF_sprintf(pCfg->Buf[nInd++],"YYYY-MM-DD HH:mm:SS");
		}
	}
	else if (nPage ==3)
	{
		DF_sprintf( pCfg->Buf[nInd++], "组合需量及发生时间");
		if ((pAlm->Ard.Ard7.XL[2].dwValue != 0xFFFFFF) && (pAlm->Ard.Ard7.XL[2].dwValue != 0x000000))
		{
			DF_sprintf( pCfg->Buf[nInd++], "无功 I: %2d.%04d kW",pAlm->Ard.Ard7.XL[2].dwValue/10000,pAlm->Ard.Ard7.XL[2].dwValue%10000);
			DF_sprintf(pCfg->Buf[nInd++],"发生时间:");
			Sec2Time(pAlm->Ard.Ard7.XL[2].dwTime,&tXl);
			DF_sprintf(pCfg->Buf[nInd++], "%04d-%02d-%02d %02d:%02d:%02d",tXl.wYear,tXl.Mon,tXl.Day,tXl.Hour,tXl.Min,tXl.Sec);
		}
		else
		{
			DF_sprintf( pCfg->Buf[nInd++], "无功 I: %**.****");
			DF_sprintf(pCfg->Buf[nInd++],"发生时间:");
			DF_sprintf(pCfg->Buf[nInd++],"YYYY-MM-DD HH:mm:SS");
		}
		if ((pAlm->Ard.Ard7.XL[3].dwValue != 0xFFFFFF) && (pAlm->Ard.Ard7.XL[3].dwValue != 0x000000))
		{
			DF_sprintf( pCfg->Buf[nInd++], "无功II: %2d.%04d kW",pAlm->Ard.Ard7.XL[3].dwValue/10000,pAlm->Ard.Ard7.XL[3].dwValue%10000);
			DF_sprintf(pCfg->Buf[nInd++],"发生时间:");
			Sec2Time(pAlm->Ard.Ard7.XL[3].dwTime,&tXl);
			DF_sprintf(pCfg->Buf[nInd++], "%04d-%02d-%02d %02d:%02d:%02d",tXl.wYear,tXl.Mon,tXl.Day,tXl.Hour,tXl.Min,tXl.Sec);
		}
		else
		{
			DF_sprintf( pCfg->Buf[nInd++], "无功II: %**.****");
			DF_sprintf(pCfg->Buf[nInd++],"发生时间:");
			DF_sprintf(pCfg->Buf[nInd++],"YYYY-MM-DD HH:mm:SS");
		}
	}
}

void DispArd8(TCsgAlm *pAlm,int nPage)
{
TWin *pWin = GetActiveWin();
TLcdAlarmInfo *pCfg = (TLcdAlarmInfo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nInd = 0,w;
char *szPrix[] = {"发生前","状态字","数据块"};

	if (nPage == 1)
	{
		DF_sprintf( pCfg->Buf[nInd++], "发生前状态字数据块");
		for (w=0;w<7;w++)
		{
			if (w<3)
			{
				if(pAlm->Ard.Ard8.oldStatus[w] != 0xFFFFFF)
					DF_sprintf( pCfg->Buf[nInd++], "%s |%d: %04X",szPrix[w],w+1,pAlm->Ard.Ard8.oldStatus[w]);
				else
					DF_sprintf( pCfg->Buf[nInd++], "%s |%d: HHHH",szPrix[w],w+1);
			}
			else
			{
				if(pAlm->Ard.Ard8.oldStatus[w] != 0xFFFFFF)
					DF_sprintf( pCfg->Buf[nInd++], "       |%d: %04X",w+1,pAlm->Ard.Ard8.oldStatus[w]);
				else
					DF_sprintf( pCfg->Buf[nInd++], "       |%d: HHHH",w+1);
			}
		}
	}
	else if (nPage ==2)
	{
		DF_sprintf( pCfg->Buf[nInd++], "发生后状态字数据块");
		for (w=0;w<7;w++)
		{
			if (w<3)
			{
				if(pAlm->Ard.Ard8.newStatus[w] != 0xFFFFFF)
					DF_sprintf( pCfg->Buf[nInd++], "%s |%d: %04X",szPrix[w],w+1,pAlm->Ard.Ard8.newStatus[w]);
				else
					DF_sprintf( pCfg->Buf[nInd++], "%s |%d: HHHH",szPrix[w],w+1);
			}
			else
			{
				if(pAlm->Ard.Ard8.newStatus[w] != 0xFFFFFF)
					DF_sprintf( pCfg->Buf[nInd++], "       |%d: %04X",w+1,pAlm->Ard.Ard8.newStatus[w]);
				else
					DF_sprintf( pCfg->Buf[nInd++], "       |%d: HHHH",w+1);
			}
		}
	}
}

void DispArd9(TCsgAlm *pAlm,int nPage)
{
TWin *pWin = GetActiveWin();
TLcdAlarmInfo *pCfg = (TLcdAlarmInfo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nInd = 0,w;

	if (nPage == 1)
	{
		DF_sprintf( pCfg->Buf[nInd++], "发生前输入开关数据块");
		for (w=0;w<15;w++)
		{
			if((pAlm->Ard.Ard9.dwOldYX>>w)&BIT0)
				strcat(g_wsTxt[nInd].szBuf,"1");
			else
				strcat(g_wsTxt[nInd].szBuf,"0");
		}
		nInd++;
		DF_sprintf( pCfg->Buf[nInd++], "");
		DF_sprintf( pCfg->Buf[nInd++], "发生后输入开关数据块");
		for (w=0;w<15;w++)
		{
			if((pAlm->Ard.Ard9.dwNewStatus>>w)&BIT0)
				strcat(g_wsTxt[nInd].szBuf,"1");
			else
				strcat(g_wsTxt[nInd].szBuf,"0");
		}
	}
}

void DispArd10(TCsgAlm *pAlm,int nPage)
{
TWin *pWin = GetActiveWin();
TLcdAlarmInfo *pCfg = (TLcdAlarmInfo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nInd = 0;
	if (nPage == 1)
	{
		DF_sprintf( pCfg->Buf[nInd++], "月通信流量");
		DF_sprintf( pCfg->Buf[nInd++], "  ");
		DF_sprintf( pCfg->Buf[nInd++], "  ");
		DF_sprintf( pCfg->Buf[nInd++], "%08d kB",pAlm->Ard.Ard10.dwMonFlow/1000);//单位byte
	}
}

void DispArd11(TCsgAlm *pAlm,int nPage)
{
TWin *pWin = GetActiveWin();
TLcdAlarmInfo *pCfg = (TLcdAlarmInfo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nInd = 0,w;
char *szPref[]={"正有","反有","一无","二无","三无","四无"};

	if (nPage == 1)
	{
		DF_sprintf( pCfg->Buf[nInd++], "表端钮盒或盖开启次数");
		DF_sprintf( pCfg->Buf[nInd++], "  ");
		DF_sprintf( pCfg->Buf[nInd++], "  ");
		DF_sprintf( pCfg->Buf[nInd++], "%06d 次",pAlm->Ard.Ard11.dwNum);
	}
	else if (nPage == 2)
	{
		DF_sprintf( pCfg->Buf[nInd++], "  发生前数据");
		for(w=0;w<6;w++)
		{
			if((uint32)pAlm->Ard.Ard11.DDbef[w] != 0xFFFFFFFF)
				DF_sprintf( pCfg->Buf[nInd++], "%s: %6d.%02d",szPref[w],pAlm->Ard.Ard11.DDbef[w]/1000,(pAlm->Ard.Ard11.DDbef[w]%1000)/10);
			else
				DF_sprintf( pCfg->Buf[nInd++], "%s: xxxxxx.xx",szPref[w]);
		}
	}
	else if (nPage == 3)
	{
		DF_sprintf( pCfg->Buf[nInd++], "  发生后数据");
		for(w=0;w<6;w++)
		{
			if((uint32)pAlm->Ard.Ard11.DDbef[w] != 0xFFFFFFFF)
				DF_sprintf( pCfg->Buf[nInd++], "%s: %6d.%02d",szPref[w],pAlm->Ard.Ard11.DDaft[w]/1000,(pAlm->Ard.Ard11.DDaft[w]%1000)/10);
			else
				DF_sprintf( pCfg->Buf[nInd++], "%s: xxxxxx.xx",szPref[w]);
		}
	}
}

void DispArd12(TCsgAlm *pAlm,int nPage)
{
TWin *pWin = GetActiveWin();
TLcdAlarmInfo *pCfg = (TLcdAlarmInfo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nInd = 0;
char szTmp[17],szFinal[17];

	if (nPage == 1)
	{
		memset(szTmp,0,sizeof(szTmp));
		memset(szFinal,0,sizeof(szFinal));
		DF_sprintf( pCfg->Buf[nInd++], "发生时电表状态字");
		DF_sprintf(szTmp,"%02X",pAlm->Ard.Ard12.wStatus);
		strcat(szFinal,szTmp);
		DF_sprintf( pCfg->Buf[nInd++],szFinal);
	}
}

void DispArd13(TCsgAlm *pAlm,int nPage)
{
TWin *pWin = GetActiveWin();
TLcdAlarmInfo *pCfg = (TLcdAlarmInfo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nInd = 0;
TTime tGet;

	if (nPage == 1)
	{
		DF_sprintf( pCfg->Buf[nInd++], "发生时数据");
		Sec2Time(pAlm->Ard.Ard13.dwMetTime,&tGet);
		DF_sprintf( pCfg->Buf[nInd++], "电表日期时间");
		DF_sprintf( pCfg->Buf[nInd++], "%04d-%02d-%02d %02d:%02d:%02d",
			tGet.wYear,tGet.Mon,tGet.Day,tGet.Hour,tGet.Min,tGet.Sec);
		Sec2Time(pAlm->Ard.Ard13.dwSysTime,&tGet);
		DF_sprintf( pCfg->Buf[nInd++], "终端日期时间");
		DF_sprintf( pCfg->Buf[nInd++], "%04d-%02d-%02d %02d:%02d:%02d",
			tGet.wYear,tGet.Mon,tGet.Day,tGet.Hour,tGet.Min,tGet.Sec);
	}
}

void DispArd14(TCsgAlm *pAlm,int nPage)
{
TWin *pWin = GetActiveWin();
TLcdAlarmInfo *pCfg = (TLcdAlarmInfo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nInd = 0,w;
char *szPref[] = {"长时","短时"};
uint16 wVdistortion;

	if (nPage == 1)
	{
		DF_sprintf(pCfg->Buf[nInd++]," 发生时总谐波含有量");

		for(w=0;w<3;w++)
		{
			if((uint16)pAlm->Ard.Ard14.VXB[w] != 0xFFFF)
				DF_sprintf( pCfg->Buf[nInd++], "%s: %d.%02d %%",szVol[w],pAlm->Ard.Ard14.VXB[w]/100,pAlm->Ard.Ard14.VXB[w]%100);
			else
				DF_sprintf( pCfg->Buf[nInd++], "%s: xx.xx",szVol[w]);
		}
		for(w=0;w<3;w++)
		{
			if((uint16)pAlm->Ard.Ard14.IXB[w] != 0xFFFF)
				DF_sprintf( pCfg->Buf[nInd++], "%s: %d.%02d %%",szCur[w],pAlm->Ard.Ard14.IXB[w]/100,pAlm->Ard.Ard14.IXB[w]%100);
			else
				DF_sprintf( pCfg->Buf[nInd++], "%s: xx.xx",szVol[w]);
		}
	}
	else if (nPage ==2)
	{
		DF_sprintf(pCfg->Buf[nInd++]," 发生时偏差最大值");

		for(w=0;w<3;w++)
		{
			if((uint16)pAlm->Ard.Ard14.Vbias[w] != 0xFFFF)
				DF_sprintf( pCfg->Buf[nInd++], "%s: %d.%02d %%",szVol[w],pAlm->Ard.Ard14.Vbias[w]/100,pAlm->Ard.Ard14.Vbias[w]%100);
			else
				DF_sprintf( pCfg->Buf[nInd++], "%s: xx.xx",szVol[w]);
		}
		if((uint16)pAlm->Ard.Ard14.Vbias[w] != 0xFFFF)
			DF_sprintf( pCfg->Buf[nInd++], "频率: %d.%02d %%",pAlm->Ard.Ard14.Freqbias/100,pAlm->Ard.Ard14.Freqbias%100);
		else
			DF_sprintf( pCfg->Buf[nInd++], "频率: xx.xx");
	}
	else if (nPage ==3)
	{
		DF_sprintf(pCfg->Buf[nInd++]," 电压不平衡度最大值:");
		for (w=0;w<3;w++)
		{
			if((uint16)pAlm->Ard.Ard14.Vbias[w] != 0xFFFF)
				DF_sprintf( pCfg->Buf[nInd++], "%d.%02d %%",pAlm->Ard.Ard14.wUnbal_Vmax/100,pAlm->Ard.Ard14.wUnbal_Vmax%100);
			else
				DF_sprintf( pCfg->Buf[nInd++], " xx.xx");
		}
		for (w=0;w<2;w++)
		{
			//DF_sprintf(pCfg->Buf[nInd++]," %s闪变最大值:%d",szPref[w],pAlm->Ard.Ard14.Flicker[w]);
			if((uint16)pAlm->Ard.Ard14.Flicker[w] != 0xFFFF)
				DF_sprintf(pCfg->Buf[nInd++]," %s闪变最大值:%d",szPref[w],pAlm->Ard.Ard14.Flicker[w]);
			else
				DF_sprintf(pCfg->Buf[nInd++]," %s闪变最大值:**",szPref[w]);
		}

		wVdistortion = 0;
		for (w=0;w<3;w++)
		{
			wVdistortion += pAlm->Ard.Ard14.wVdistortion[w];
		}
		DF_sprintf(pCfg->Buf[nInd++]," 电压总畸变最大值");
		if((uint16)pAlm->Ard.Ard14.wVdistortion[0] != 0xFFFF)
			DF_sprintf( pCfg->Buf[nInd++], "%s: %d.%02d %%",szVol[w],wVdistortion/100,wVdistortion%100);
		else
			DF_sprintf( pCfg->Buf[nInd++], "%s: xx.xx");
	}
}

void DispArd15(TCsgAlm *pAlm,int nPage)
{
TWin *pWin = GetActiveWin();
TLcdAlarmInfo *pCfg = (TLcdAlarmInfo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nInd = 0;
	if (nPage == 1)
	{
		DF_sprintf( pCfg->Buf[nInd++], "发生时数据");
		DF_sprintf( pCfg->Buf[nInd++], "A、B、C相失压总次数");
		DF_sprintf( pCfg->Buf[nInd++], "%d 次",pAlm->Ard.Ard15.Num[0]+pAlm->Ard.Ard15.Num[1]+pAlm->Ard.Ard15.Num[2]);
		DF_sprintf( pCfg->Buf[nInd++], "总累计时间");
		DF_sprintf( pCfg->Buf[nInd++], "%d 分",pAlm->Ard.Ard15.staTime[0]+pAlm->Ard.Ard15.staTime[1]+pAlm->Ard.Ard15.staTime[2]);
	}
}

void DispArd16(TCsgAlm *pAlm,int nPage)
{
TWin *pWin = GetActiveWin();
TLcdAlarmInfo *pCfg = (TLcdAlarmInfo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nInd = 0;
	if (nPage == 1)
	{
		DF_sprintf( pCfg->Buf[nInd++], "发生时数据");
		DF_sprintf( pCfg->Buf[nInd++], "A、B、C相失流总次数");
		DF_sprintf( pCfg->Buf[nInd++], "%d 次",pAlm->Ard.Ard16.Num[0]+pAlm->Ard.Ard16.Num[1]+pAlm->Ard.Ard16.Num[2]);
		DF_sprintf( pCfg->Buf[nInd++], "总累计时间");
		DF_sprintf( pCfg->Buf[nInd++], "%d 分",pAlm->Ard.Ard16.staTime[0]+pAlm->Ard.Ard16.staTime[1]+pAlm->Ard.Ard16.staTime[2]);
	}

}

void DispArd17(TCsgAlm *pAlm,int nPage)
{
TWin *pWin = GetActiveWin();
TLcdAlarmInfo *pCfg = (TLcdAlarmInfo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nInd = 0;
	if (nPage == 1)
	{
		DF_sprintf( pCfg->Buf[nInd++], "发生时数据");
		DF_sprintf( pCfg->Buf[nInd++], "A、B、C相潮流反向");
		DF_sprintf( pCfg->Buf[nInd++], "总次数");
		DF_sprintf( pCfg->Buf[nInd++], "%d 次",pAlm->Ard.Ard17.Num[0]+pAlm->Ard.Ard17.Num[1]+pAlm->Ard.Ard17.Num[2]);
		DF_sprintf( pCfg->Buf[nInd++], "总累计时间");
		DF_sprintf( pCfg->Buf[nInd++], "%d 分",pAlm->Ard.Ard17.staTime[0]+pAlm->Ard.Ard17.staTime[1]+pAlm->Ard.Ard17.staTime[2]);
	}
}

void DispArd18(TCsgAlm *pAlm,int nPage)
{
TWin *pWin = GetActiveWin();
TLcdAlarmInfo *pCfg = (TLcdAlarmInfo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nInd = 0;
	if (nPage == 1)
	{
		DF_sprintf( pCfg->Buf[nInd++], "发生时数据");
		DF_sprintf( pCfg->Buf[nInd++], "  ");
		DF_sprintf( pCfg->Buf[nInd++], "编程总次数");
		DF_sprintf( pCfg->Buf[nInd++], "%d 次",pAlm->Ard.Ard18.dwNum);
	}
}

void DispArd19(TCsgAlm *pAlm,int nPage)
{
TWin *pWin = GetActiveWin();
TLcdAlarmInfo *pCfg = (TLcdAlarmInfo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nInd = 0,w;
uint32 absValue;
int32 data;
	if (nPage == 1)
	{
		DF_sprintf( pCfg->Buf[nInd++], "发生时电度(kWh)");
		for (w = 0; w < 4; w++)
		{
			if ((uint32)pAlm->Ard.Ard19.DD[w] != 0xFFFFFFFF)
			{
				data = (int32)pAlm->Ard.Ard19.DD[w];
				if (w < 2)
					DF_sprintf(pCfg->Buf[nInd++], "%s: %6d.%02d", szDD[w], pAlm->Ard.Ard19.DD[w]/100, pAlm->Ard.Ard19.DD[w] % 100);
				else
				{
					absValue = (data < 0) ? -data : data;
					DF_sprintf(pCfg->Buf[nInd++], "%s: %s%d.%02d", szDD[w], (data < 0) ? "-" : "", absValue/100, absValue % 100);
				}
			}
			else
			{
				DF_sprintf(pCfg->Buf[nInd++], "%s: xxxxxx.xx", szDD[w]);
			}
		}
	}
}

void DispArd20(TCsgAlm *pAlm,int nPage)
{
TWin *pWin = GetActiveWin();
TLcdAlarmInfo *pCfg = (TLcdAlarmInfo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nInd = 0;
char *szPref[]={"未知","暂降","暂升","短时中断"};

	if ((pAlm->Ard.Ard20.byType<=0)||(pAlm->Ard.Ard20.byType>3))
	{
		DF_sprintf(pCfg->Buf[nInd++],"类型: %s",szPref[0]);
	}
	else
		DF_sprintf(pCfg->Buf[nInd++],"类型: %s",szPref[pAlm->Ard.Ard20.byType]);
	if(pAlm->Ard.Ard20.wDurationpe<0)
	{
		DF_sprintf(pCfg->Buf[nInd++],"持续时间: **** ms");
	}
	else
		DF_sprintf(pCfg->Buf[nInd++],"持续时间: %04d ms",pAlm->Ard.Ard20.wDurationpe);
	if(pAlm->Ard.Ard20.wVol<0)
	{
		DF_sprintf(pCfg->Buf[nInd++],"电压极值: ***.* V");
	}
	else
		DF_sprintf(pCfg->Buf[nInd++],"电压极值: %d.%d V",pAlm->Ard.Ard20.wVol/10,pAlm->Ard.Ard20.wVol%10);
}

void DispArd21(TCsgAlm *pAlm,int nPage)
{
TWin *pWin = GetActiveWin();
TLcdAlarmInfo *pCfg = (TLcdAlarmInfo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
uint8 nInd,w,i,k;
uint16 wMPNo;

	if (nPage > 0)
	{
		nInd = 0;
		k = 0;
		DF_sprintf(pCfg->Buf[nInd++], "失败的测量点号:");
		for (i = 0; i < 100; i++)
		{
			for (w  = 0 ; w < 8 ; w++)
			{
				if(pAlm->Ard.Ard21.MPFlag[i]&(1<<w))
				{
					wMPNo = i*8+w;
					if(k > 40)
					{
						break;
					}
					DF_sprintf(&pCfg->Buf[nInd][(k%5)*6],"%04d  ",wMPNo);
					if(k%5 == 0)
					{
						nInd++;
					}
					k++;
				}
			}
		}
	}
}

/*void DispArd22(TCsgAlm *pAlm,int nPage)
{
TWin *pWin = GetActiveWin();
TLcdAlarmInfo *pCfg = (TLcdAlarmInfo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nInd = 0;
uint8 byAddr[6];
char *szPref[] = {"无效","A相","B相","C相","备用"};
uint8 byI;
uint8 byJ;

	if (nPage == 1)
	{
		DF_sprintf( pCfg->Buf[nInd++], "     发生时数据");
		DF_sprintf( pCfg->Buf[nInd++], "发现电表数:  %d 块",pAlm->Ard.Ard22.byNum);
	}
	for (byI=0;byI<pAlm->Ard.Ard22.byNum;byI++)
	{
		memcpy(byAddr,pAlm->Ard.Ard22.SMeter[byI].Addr,6);
		for (byJ=0;byJ<4;byJ++)
		{
			//if((((pAlm->Ard.Ard22.SMeter[byI].byPhase)>>byJ)+5)==0)
			//	break;
			//if((((pAlm->Ard.Ard22.SMeter[byI].byPhase)>>byJ)+5)&BIT0)
			//	break;
			if (pAlm->Ard.Ard22.SMeter[byI].byPhase & (1 << (byJ+5)))
				break; 
		}
		DF_sprintf( pCfg->Buf[nInd++], "   第 %d 块电表信息",byI+1);
		DF_sprintf( pCfg->Buf[nInd++], "表地址: %X%X%X%X%X%X",byAddr[5],byAddr[4],byAddr[3],byAddr[2],byAddr[1],byAddr[0]);
		DF_sprintf( pCfg->Buf[nInd++], "实际相位: %s",szPref[byJ]);
		DF_sprintf( pCfg->Buf[nInd++], "信号品质: %d",pAlm->Ard.Ard22.SMeter[byI].byPhase&0x0F);
	}
}*/

void DispArd22(TCsgAlm *pAlm, int nPage)
{
    TWin *pWin = GetActiveWin();
    TLcdAlarmInfo *pCfg = (TLcdAlarmInfo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
    int nInd = 0;
    uint8 byAddr[6];
    char *szPref[] = {"A相", "B相", "C相", "无有效相位", "备用"}; 
    uint8 byI,bit,bitPos,startIdx,endIdx;
    uint8 byJ;
	if (nPage == 1)
	{
		DF_sprintf(pCfg->Buf[nInd++], "     发生时数据");
		DF_sprintf(pCfg->Buf[nInd++], "发现电表数:  %d 块", pAlm->Ard.Ard22.byNum);
	}
    else if (nPage > 1)
	{
		startIdx = (nPage - 1) * 2;
		endIdx = startIdx + 2;  
		
		if (endIdx > pAlm->Ard.Ard22.byNum) {
			endIdx = pAlm->Ard.Ard22.byNum;
		}
		
		for (byI = startIdx; byI < endIdx; byI++) {
			memcpy(byAddr, pAlm->Ard.Ard22.SMeter[byI].Addr, 6);
			
			byJ = 3; 
			for (bit = 0; bit < 3; bit++) { 
				bitPos = 5 + bit; 
				if (pAlm->Ard.Ard22.SMeter[byI].byPhase & (1 << bitPos)) {
					byJ = bit; 
					break;
				}
			}
			
			DF_sprintf(pCfg->Buf[nInd++], "   第 %d 块电表信息", byI + 1);
			DF_sprintf(pCfg->Buf[nInd++], "表地址: %X%X%X%X%X%X", byAddr[5], byAddr[4], byAddr[3], byAddr[2], byAddr[1], byAddr[0]);
			DF_sprintf(pCfg->Buf[nInd++], "实际相位: %s", szPref[byJ]);
			DF_sprintf(pCfg->Buf[nInd++], "信号品质: %d", pAlm->Ard.Ard22.SMeter[byI].byPhase & 0x0F);
		}
		
		if (startIdx >= pAlm->Ard.Ard22.byNum) {
			DF_sprintf(pCfg->Buf[nInd++], "   无更多电表数据");
		}
	}
}


void DispArd23(TCsgAlm *pAlm,int nPage)
{
}

void DispArd24(TCsgAlm *pAlm,int nPage)
{
}

void DispArd25(TCsgAlm *pAlm,int nPage)
{
}

void DispArd26(TCsgAlm *pAlm,int nPage)
{
}

void DispArd27(TCsgAlm *pAlm,int nPage)
{
TWin *pWin = GetActiveWin();
TLcdAlarmInfo *pCfg = (TLcdAlarmInfo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nInd = 0;

	if (nPage == 1)
	{
		DF_sprintf(pCfg->Buf[nInd++], "   发生时数据");
		DF_sprintf(pCfg->Buf[nInd++], "IMEI:%s", pAlm->Ard.Ard27.szIMEI);
		DF_sprintf(pCfg->Buf[nInd++], "ICCID:%s", pAlm->Ard.Ard27.szICCID);
	}
}

void DispArd28(TCsgAlm *pAlm,int nPage)
{
TWin *pWin = GetActiveWin();
TLcdAlarmInfo *pCfg = (TLcdAlarmInfo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));	
int nInd = 0;

	if (nPage == 1)
	{
		DF_sprintf(pCfg->Buf[nInd++], "   发生时数据");
		DF_sprintf(pCfg->Buf[nInd++], "MD5:%s", pAlm->Ard.Ard28.szMD5);
	}
}

void DispArd29(TCsgAlm *pAlm,int nPage)
{
TWin *pWin = GetActiveWin();
TLcdAlarmInfo *pCfg = (TLcdAlarmInfo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nInd = 0;

	if (nPage == 1)
	{
		DF_sprintf(pCfg->Buf[nInd++], "   发生时数据");
		DF_sprintf(pCfg->Buf[nInd++], "发生项目:%d", pAlm->Ard.Ard29.ErrNo);
	}	
}

void DispArd30(TCsgAlm *pAlm,int nPage)
{
TWin *pWin = GetActiveWin();
TLcdAlarmInfo *pCfg = (TLcdAlarmInfo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nInd = 0;
uint8 idx = nPage -1; 

	if ((nPage >= 1) && (nPage <= 5))
	{
		DF_sprintf(pCfg->Buf[nInd++], "  功能模块%d信息",nPage);
		DF_sprintf(pCfg->Buf[nInd++], "厂商代码:%s", pAlm->Ard.Ard30.moduleInfo[idx].szFac);
		DF_sprintf(pCfg->Buf[nInd++], "资产编号:%s", pAlm->Ard.Ard30.moduleInfo[idx].szAssetNum);
		DF_sprintf(pCfg->Buf[nInd++], "模块型号:%s", pAlm->Ard.Ard30.moduleInfo[idx].szModuleType);
		DF_sprintf(pCfg->Buf[nInd++], "软件版本:%s", pAlm->Ard.Ard30.moduleInfo[idx].szSoftVer);
		DF_sprintf(pCfg->Buf[nInd++], "软件日期:%s", pAlm->Ard.Ard30.moduleInfo[idx].szSoftVerTime);
		DF_sprintf(pCfg->Buf[nInd++], "硬件版本:%s", pAlm->Ard.Ard30.moduleInfo[idx].szHardVer);
		DF_sprintf(pCfg->Buf[nInd++], "硬件日期:%s", pAlm->Ard.Ard30.moduleInfo[idx].szHardVerTime);
	}
}

void DispArd31(TCsgAlm *pAlm,int nPage)
{
}

void DispArd32(TCsgAlm *pAlm,int nPage)
{
}

void DispArd33(TCsgAlm *pAlm,int nPage)
{
#ifndef FUNC_CURDROP
TWin *pWin = GetActiveWin();
TLcdAlarmInfo *pCfg = (TLcdAlarmInfo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nInd = 0;

	if (nPage == 1)
	{
		DF_sprintf(pCfg->Buf[nInd++], "   发生时数据");
		DF_sprintf(pCfg->Buf[nInd++], "备用电池电压:%d.%02d", pAlm->Ard.Ard33.wVal/100,pAlm->Ard.Ard33.wVal%100);
		DF_sprintf(pCfg->Buf[nInd++], "电池是否安装:%d", pAlm->Ard.Ard33.byInstall);
	}	
#endif
}

void DispArd34(TCsgAlm *pAlm,int nPage)
{
}

void DispArd36(TCsgAlm *pAlm,int nPage)
{
TWin *pWin = GetActiveWin();
TLcdAlarmInfo *pCfg = (TLcdAlarmInfo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nInd = 0;

	if (nPage == 1)
	{
		DF_sprintf(pCfg->Buf[nInd++], "   发生时数据");
		DF_sprintf(pCfg->Buf[nInd++], "节点编号:%d", pAlm->Ard.Ard36.wMPNum);
		DF_sprintf(pCfg->Buf[nInd++], "电表地址:%02X%02X%02X%02X%02X%02X", 
			pAlm->Ard.Ard36.byAddr[5],pAlm->Ard.Ard36.byAddr[4],pAlm->Ard.Ard36.byAddr[3],pAlm->Ard.Ard36.byAddr[2],pAlm->Ard.Ard36.byAddr[1],pAlm->Ard.Ard36.byAddr[0]);
		DF_sprintf(pCfg->Buf[nInd++], "更换后模块MAC:%02X%02X%02X%02X%02X%02X", 
			pAlm->Ard.Ard36.byMAC[0],pAlm->Ard.Ard36.byMAC[1],pAlm->Ard.Ard36.byMAC[2],pAlm->Ard.Ard36.byMAC[3],pAlm->Ard.Ard36.byMAC[4],pAlm->Ard.Ard36.byMAC[5]);
	}
}

void DispArd37(TCsgAlm *pAlm,int nPage)
{
TWin *pWin = GetActiveWin();
TLcdAlarmInfo *pCfg = (TLcdAlarmInfo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nInd = 0;
uint8 byAddr[6];
uint8 byI,startIdx,endIdx;

    if (nPage >= 1)
	{
		startIdx = (nPage - 1) * 2;
		endIdx = startIdx + 2;  
		
		if (endIdx > 12) {
			endIdx = 12;
		}
		
		for (byI = startIdx; byI < endIdx; byI++) {
			memcpy(byAddr,pAlm->Ard.Ard37.info[byI].addr,6);
			DF_sprintf(pCfg->Buf[nInd++], "   第 %d 路", byI + 1);
			DF_sprintf(pCfg->Buf[nInd++], "测量点号: %d", pAlm->Ard.Ard37.info[byI].mpno);
			DF_sprintf(pCfg->Buf[nInd++], "测量点地址: %X%X%X%X%X%X", byAddr[5], byAddr[4], byAddr[3], byAddr[2], byAddr[1], byAddr[0]);
			DF_sprintf(pCfg->Buf[nInd++], "检测结果: %d", pAlm->Ard.Ard37.info[byI].status);
		}
	}
}

void DispArd38(TCsgAlm *pAlm,int nPage)
{
TWin *pWin = GetActiveWin();
TLcdAlarmInfo *pCfg = (TLcdAlarmInfo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nInd = 0;
uint8 w;
	
	if (nPage == 1)
	{
		DF_sprintf(pCfg->Buf[nInd++], "   发生前数据");
		DF_sprintf(pCfg->Buf[nInd++], "状态字3:%X",pAlm->Ard.Ard38.word);
		for (w=0;w<4;w++)
		{
			if((uint32)pAlm->Ard.Ard38.YCbef[w] != 0xFFFFFFFF)
			{
				if (pAlm->Ard.Ard38.YCbef[w]<0)
				{
					DF_sprintf( pCfg->Buf[nInd++], "%s:-%2d.%04d",szFV[w],pAlm->Ard.Ard38.YCbef[w]/10000,pAlm->Ard.Ard38.YCbef[w]%10000);
				}
				else
				{
					DF_sprintf( pCfg->Buf[nInd++], "%s: %2d.%04d",szFV[w],pAlm->Ard.Ard38.YCbef[w]/10000,pAlm->Ard.Ard38.YCbef[w]%10000);
				}
			}
			else
				DF_sprintf( pCfg->Buf[nInd++], "%s: xx.xxxx",szFV[w]);
		}
	}
	else if (nPage == 2)
	{
		DF_sprintf(pCfg->Buf[nInd++], "   发生后数据");
		for (w=0;w<4;w++)
		{
			if((uint32)pAlm->Ard.Ard38.YCaft[w] != 0xFFFFFFFF)
			{
				if (pAlm->Ard.Ard38.YCaft[w]<0)
				{
					DF_sprintf( pCfg->Buf[nInd++], "%s:-%2d.%04d",szFV[w],pAlm->Ard.Ard38.YCaft[w]/10000,pAlm->Ard.Ard38.YCaft[w]%10000);
				}
				else
				{
					DF_sprintf( pCfg->Buf[nInd++], "%s: %2d.%04d",szFV[w],pAlm->Ard.Ard38.YCaft[w]/10000,pAlm->Ard.Ard38.YCaft[w]%10000);
				}
			}
			else
				DF_sprintf( pCfg->Buf[nInd++], "%s: xx.xxxx",szFV[w]);
		}
	}
}

void DispArd39(TCsgAlm *pAlm,int nPage)
{
TWin *pWin = GetActiveWin();
TLcdAlarmInfo *pCfg = (TLcdAlarmInfo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nInd = 0;
uint32 dwtmp;

	if (nPage == 1)
	{
		DF_sprintf(pCfg->Buf[nInd++], "CPU温度:%d.%d",pAlm->Ard.Ard39.tem/10,pAlm->Ard.Ard39.tem%10);
		dwtmp = MDW(0,pAlm->Ard.Ard39.cpuRate[2],pAlm->Ard.Ard39.cpuRate[1],pAlm->Ard.Ard39.cpuRate[0]);
		DF_sprintf(pCfg->Buf[nInd++], "CPU使用率:%d.%02d",dwtmp/100,dwtmp%100);
		DF_sprintf(pCfg->Buf[nInd++], "内存占用率:%d.%d",pAlm->Ard.Ard39.mem/100,pAlm->Ard.Ard39.mem%100);
		dwtmp = MDW(0,pAlm->Ard.Ard39.flash[2],pAlm->Ard.Ard39.flash[1],pAlm->Ard.Ard39.flash[0]);
		DF_sprintf(pCfg->Buf[nInd++], "磁盘使用率:%d.%d",dwtmp/100,dwtmp%100);
		dwtmp = MDW(0,pAlm->Ard.Ard39.memUse[2],pAlm->Ard.Ard39.memUse[1],pAlm->Ard.Ard39.memUse[0]);
		DF_sprintf(pCfg->Buf[nInd++], "内存使用数量:%d",dwtmp);
		dwtmp = MDW(0,pAlm->Ard.Ard39.flashUse[2],pAlm->Ard.Ard39.flashUse[1],pAlm->Ard.Ard39.flashUse[0]);
		DF_sprintf(pCfg->Buf[nInd++], "磁盘使用数量:%d",dwtmp);
		dwtmp = MDW(pAlm->Ard.Ard39.runTime[3],pAlm->Ard.Ard39.runTime[2],pAlm->Ard.Ard39.runTime[1],pAlm->Ard.Ard39.runTime[0]);
		DF_sprintf(pCfg->Buf[nInd++], "运行时间:%d",dwtmp);
	}
}

void DispArd40(TCsgAlm *pAlm,int nPage)
{
TWin *pWin = GetActiveWin();
TLcdAlarmInfo *pCfg = (TLcdAlarmInfo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
int nInd = 0;
uint32 dwtmp;

	if (nPage == 1)
	{
		DF_sprintf(pCfg->Buf[nInd++], "APP名称:%s",pAlm->Ard.Ard40.name);
		DF_sprintf(pCfg->Buf[nInd++], "APP版本号:%s",pAlm->Ard.Ard40.version);
		DF_sprintf(pCfg->Buf[nInd++], "APP厂家代码:%s",pAlm->Ard.Ard40.fatCode);
		dwtmp = MDW(0,pAlm->Ard.Ard40.cpu[2],pAlm->Ard.Ard40.cpu[1],pAlm->Ard.Ard40.cpu[0]);
		DF_sprintf(pCfg->Buf[nInd++], "APP CPU占用率:%d.%d",dwtmp/100,dwtmp%100);
		DF_sprintf(pCfg->Buf[nInd++], "APP运行状态:%d",pAlm->Ard.Ard40.status);
		dwtmp = MDW(pAlm->Ard.Ard40.memory[3],pAlm->Ard.Ard40.memory[2],pAlm->Ard.Ard40.memory[1],pAlm->Ard.Ard40.memory[0]);
		DF_sprintf(pCfg->Buf[nInd++], "APP虚拟内存大小:%d",dwtmp);
	}
}

void DispArd41(TCsgAlm *pAlm,int nPage)
{
}

void DispArd43(TCsgAlm *pAlm,int nPage)
{
TWin *pWin = GetActiveWin();
TLcdAlarmInfo *pCfg = (TLcdAlarmInfo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
TCsgArd43 *pInfo;
int nInd = 0,iValue;
uint8 i;

	pInfo = &pAlm->Ard.Ard43;
	if (nPage == 1)
	{
		DF_sprintf(pCfg->Buf[nInd++],"暂态类型:%s",pInfo->byType==1?"暂降":"");
		DF_sprintf(pCfg->Buf[nInd++],"持续时间:%d ms",pInfo->wDurationpe);
		DF_sprintf(pCfg->Buf[nInd++],"电压极值:%03d.%d V",pInfo->wVol/10,pInfo->wVol%10);
		DF_sprintf(pCfg->Buf[nInd++],"预留字段:%04X",pInfo->wBack);
	}
	else if((nPage == 2)||(nPage == 3))
	{
		TFaultData *pData = NULL;

		if(nPage==2)
			pData = &pInfo->OccData;
		else
			pData = &pInfo->RecData;
		DF_sprintf(pCfg->Buf[nInd++],"事件%s后5s有效数据",nPage==2?"发生":"结束");
		for(i=0;i<3;i++)
			DF_sprintf(pCfg->Buf[nInd++],"%c 相电压: %3d.%d    V",'A'+i,pData->U[i]/10,pData->U[i]%10);
		for(i=0;i<3;i++)
		{
			if (pData->I[i] < 0)
			{
				iValue = (0-pData->I[i]);
				DF_sprintf( pCfg->Buf[nInd++], "%c 相电流:-%3d.%03d  A",'A'+i,iValue/1000,iValue%1000);
			}
			else
			{
				iValue = pData->I[i];
				DF_sprintf( pCfg->Buf[nInd++], "%c 相电流: %3d.%03d  A",'A'+i,iValue/1000,iValue%1000);
			}
		}
		if (pData->P < 0)
		{
			iValue = (0-pData->P);
			DF_sprintf( pCfg->Buf[nInd++], "有功功率:- %2d.%04d KW",iValue/10000,iValue%10000);
		}
		else
		{
			iValue = pData->P;
			DF_sprintf( pCfg->Buf[nInd++], "有功功率:  %2d.%04d KW",iValue/10000,iValue%10000);
		}
	}
	else if((nPage>=4)&&(nPage<=43))
	{
		TFaultData *pData = NULL;
		uint8 index = nPage-4;

		if(nPage<=23)
		{
			index = nPage-4;
			pData = &pInfo->OccWave[index];
		}
		else
		{
			index = nPage-24;
			pData = &pInfo->RecWave[index];
		}
		DF_sprintf(pCfg->Buf[nInd++],"%s%s%d个周波有效数据%d",nPage<=23?"发生":"结束",index<10?"前":"后",index<10?(5-(index/2)):((index-10)/2+1),index%2);

		for(i=0;i<3;i++)
			DF_sprintf(pCfg->Buf[nInd++],"%c 相电压: %3d.%d    V",'A'+i,pData->U[i]/10,pData->U[i]%10);
		for(i=0;i<3;i++)
		{
			if (pData->I[i] < 0)
			{
				iValue = (0-pData->I[i]);
				DF_sprintf( pCfg->Buf[nInd++], "%c 相电流:-%3d.%03d  A",'A'+i,iValue/1000,iValue%1000);
			}
			else
			{
				iValue = pData->I[i];
				DF_sprintf( pCfg->Buf[nInd++], "%c 相电流: %3d.%03d  A",'A'+i,iValue/1000,iValue%1000);
			}
		}
		if (pData->P < 0)
		{
			iValue = (0-pData->P);
			DF_sprintf( pCfg->Buf[nInd++], "有功功率:- %2d.%04d KW",iValue/10000,iValue%10000);
		}
		else
		{
			iValue = pData->P;
			DF_sprintf( pCfg->Buf[nInd++], "有功功率:  %2d.%04d KW",iValue/10000,iValue%10000);
		}
	}
}

//ARD97页数统计：一页基本信息，每个节点一页；无节点时保留提示页
//wNum为待统计的告警条数，传1时返回当前一条告警的页数
static uint16 GetArd97Pages(TCsgAlm *pAlm,uint16 wNum)
{
uint16 wI,wNodeNum,wPages = 0;

	for (wI=0;wI<wNum;wI++)
	{
		wNodeNum = pAlm->Ard.Ard97.wNum;
		//异常节点数量按本地数组容量限制，与节点显示保持一致
		if (wNodeNum > ArraySize(pAlm->Ard.Ard97.Data))
			wNodeNum = ArraySize(pAlm->Ard.Ard97.Data);
		wPages += 1 + (wNodeNum ? wNodeNum : 1);
		pAlm = (TCsgAlm *)((uint8 *)pAlm + GetAlmSize(pAlm));
	}
	return wPages;
}

//ARD97显示
void DispArd97(TCsgAlm *pAlm,int nPage)
{
TWin *pWin = GetActiveWin();
TLcdAlarmInfo *pCfg = (TLcdAlarmInfo *)(((size_t)pWin->hWinVar) + ArraySize(g_wsTxt)*sizeof(PARA_WIN_STRUCT));
TTdInfo *pInfo;
uint16 wNum,wI,wPages,wCurPage,wTotalPages;
int nInd = 0;
TTime tTime;

	//各页行数不同，清空ARD97上一页内容，避免显示残留
	memset(pCfg->Buf,0,sizeof(pCfg->Buf));
	if (nPage < 0)
		return;
	wTotalPages = GetArd97Pages(pAlm,AlmNum);
	wCurPage = (uint16)(nPage + 1);
	//逐条扣除页数，定位后nPage为记录内页号，wI为告警序号（从0开始）
	for (wI=0;wI<AlmNum;wI++)
	{
		wPages = GetArd97Pages(pAlm,1);
		if (nPage < wPages)
			break;
		nPage -= wPages;
		pAlm = (TCsgAlm *)((uint8 *)pAlm + GetAlmSize(pAlm));
	}
	if (wI >= AlmNum)
		return;
	if (nPage == 0)
	{
		DF_sprintf(pCfg->Buf[nInd++],"告警序号: %02d/%02d   页码:%02d/%02d",wI+1,AlmNum,wCurPage,wTotalPages);
		DF_sprintf(pCfg->Buf[nInd++],"告警编码: E20000%02X",pAlm->Head.byAlmNo);
		DF_sprintf(pCfg->Buf[nInd++],"测量点号: %03d",pAlm->Head.wMPNo);
		DF_sprintf(pCfg->Buf[nInd++],"分支装置停上电信息");
		if (pAlm->Head.byStatus <= 1)
			DF_sprintf(pCfg->Buf[nInd++],"告警状态: %s",szStat[pAlm->Head.byStatus]);
		else
			DF_sprintf(pCfg->Buf[nInd++],"告警状态: 无效");
		Sec2Time(pAlm->Head.dwTime,&tTime);
		DF_sprintf(pCfg->Buf[nInd++],"%04d-%02d-%02d %02d:%02d:%02d",tTime.wYear,tTime.Mon,tTime.Day,tTime.Hour,tTime.Min,tTime.Sec);
		return;
	}

	wNum = pAlm->Ard.Ard97.wNum;
	DF_sprintf(pCfg->Buf[nInd++],"节点数量: %-5d   页码:%02d/%02d",wNum,wCurPage,wTotalPages);
	//与分页时的数量上限一致；异常数量保留原值显示，仅限制数组访问
	if (wNum > ArraySize(pAlm->Ard.Ard97.Data))
	{
		wNum = ArraySize(pAlm->Ard.Ard97.Data);
		DF_sprintf(pCfg->Buf[nInd++],"数量异常,仅显示%d个",wNum);
	}
	if (wNum == 0)
	{
		DF_sprintf(pCfg->Buf[nInd++],"无节点数据");
		return;
	}
	if ((nPage < 1) || (nPage > wNum))
		return;
	//第0页显示基本信息，第1页对应节点数组下标0
	pInfo = &pAlm->Ard.Ard97.Data[nPage-1];
	DF_sprintf(pCfg->Buf[nInd++],"第 %d/%d 个节点",nPage,wNum);
	//测量点号存储为DA编码，低字节为DA1、高字节为DA2
	DF_sprintf(pCfg->Buf[nInd++],"测量点号: %03d",DA2Pn((uint8)pInfo->wMpNo,(uint8)(pInfo->wMpNo>>8)));
	//地址按A6到A1显示，每字节补足两位，保留前导0
	DF_sprintf(pCfg->Buf[nInd++],"通信地址:%02X%02X%02X%02X%02X%02X",
		pInfo->addr[5],pInfo->addr[4],pInfo->addr[3],pInfo->addr[2],pInfo->addr[1],pInfo->addr[0]);
	//节点时间为BCD编码，年份为两位年，与首页告警时间分别显示
	DF_sprintf(pCfg->Buf[nInd++],"节点事件发生时间:");
	DF_sprintf(pCfg->Buf[nInd++],"%04d-%02d-%02d %02d:%02d:%02d",
		2000+Bcd2Bin(pInfo->byYear),Bcd2Bin(pInfo->byMon),Bcd2Bin(pInfo->byDay),
		Bcd2Bin(pInfo->byHour),Bcd2Bin(pInfo->byMin),Bcd2Bin(pInfo->bySec));
	//01H为停电、02H为上电，其他值显示原始编码
	if (pInfo->type == 0x01)
		DF_sprintf(pCfg->Buf[nInd++],"事件类型: 停电事件");
	else if (pInfo->type == 0x02)
		DF_sprintf(pCfg->Buf[nInd++],"事件类型: 上电事件");
	else
		DF_sprintf(pCfg->Buf[nInd++],"事件类型: 备用(%02XH)",pInfo->type);
}

uint8 getIndex(uint8 byType)
{
	int i = 0;

	for (i=0;i<ArraySize(tAlmType);i++)
	{
		if (byType == tAlmType[i].byAlmNoIndex)
			break;
	}
	if (i>=ArraySize(tAlmType))
	{
		return 0xFF;
	}
	return (uint8)i;
}
