#include "lcd.h"
#include "lcdflat.h"
#if(MLCD_EDIT && MTP_LCD)
#include <string.h>
#include "win.h"
static char EMBuf[2];
static TMenu Menu;

///////////////////////////////////////////////////////////////
//	函 数 名 : Insert
//	函数功能 : 插入一个字符
//	处理过程 : 
//	备    注 : 
//	作    者 : 吴成谱
//	时    间 : 2004年2月4日
//	返 回 值 : void
//	参数说明 : TEdit *p,编辑框控件指针
//				char ch 插入的字符
///////////////////////////////////////////////////////////////
void InsertChar(TEdit *p,char ch)
{
TEditCfg *pEc=&p->Cfg; 
char *sp=pEc->pszBuf+p->nSelect;
char *dp=sp;
int i=0;
	while(*dp)
	{
		i++;
		dp++;
	}
	if(i+p->nSelect < pEc->BufSize)
	{
		while(dp>=sp)
		{
			dp[1]=*dp;
			dp--;
		}
	}

	*sp=ch;
	if(1+p->nSelect < pEc->BufSize)
		p->nSelect++;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : MoveToRight
//	函数功能 : 光标右移
//	处理过程 : 
//	备    注 : 
//	作    者 : 吴成谱
//	时    间 : 2004年2月4日
//	返 回 值 : void
//	参数说明 : TEdit *p,编辑框控件指针
///////////////////////////////////////////////////////////////
void MoveToRight(TEdit *p)
{
	if(p->nSelect < (int)strlen(p->Cfg.pszBuf))
		p->nSelect++;
	if(p->nSelect>=p->Cfg.BufSize)
		p->nSelect=p->Cfg.BufSize-1;
	if ( ((p->Cfg.bySpFlag==SF_IP) && p->Cfg.pszBuf[p->nSelect]=='.') 
		||((p->Cfg.bySpFlag==SF_DATE) && p->Cfg.pszBuf[p->nSelect] == '-')
		||((p->Cfg.bySpFlag==SF_TIME) && p->Cfg.pszBuf[p->nSelect] == ':')
		||((p->Cfg.bySpFlag==SF_SEGTIME) && p->Cfg.pszBuf[p->nSelect] == ':')
		||((p->Cfg.bySpFlag==SF_SEGTIME) && p->Cfg.pszBuf[p->nSelect] == '-')
		||((p->Cfg.bySpFlag==SF_FLT) && p->Cfg.pszBuf[p->nSelect]=='.')
		)
	{
		MoveToRight(p);
	}
}

///////////////////////////////////////////////////////////////
//	函 数 名 : MoveToLeft
//	函数功能 : 光标左移
//	处理过程 : 
//	备    注 : 
//	作    者 : 吴成谱
//	时    间 : 2004年2月4日
//	返 回 值 : void
//	参数说明 : TEdit *p,编辑框控件指针
///////////////////////////////////////////////////////////////
void MoveToLeft(TEdit *p)
{
	if(p->nSelect>=1)
		p->nSelect--;
	if ( ((p->Cfg.bySpFlag==SF_IP) && p->Cfg.pszBuf[p->nSelect] == '.') 
		||((p->Cfg.bySpFlag==SF_DATE) && p->Cfg.pszBuf[p->nSelect] == '-')
		||((p->Cfg.bySpFlag==SF_TIME) && p->Cfg.pszBuf[p->nSelect] == ':')
		||((p->Cfg.bySpFlag==SF_SEGTIME) && p->Cfg.pszBuf[p->nSelect] == ':')
		||((p->Cfg.bySpFlag==SF_SEGTIME) && p->Cfg.pszBuf[p->nSelect] == '-')
		||((p->Cfg.bySpFlag==SF_FLT) && p->Cfg.pszBuf[p->nSelect]=='.')
		)
	{
		MoveToLeft(p);
	}
}

///////////////////////////////////////////////////////////////
//	函 数 名 : OnPaint
//	函数功能 : 处理编辑框控件绘画消息
//	处理过程 : 
//	备    注 : 
//	作    者 : 吴成谱
//	时    间 : 2004年2月4日
//	返 回 值 : void
//	参数说明 : HPARA hObj,编辑框控件句柄
//				BOOL bActive 活动标志
///////////////////////////////////////////////////////////////
static void OnPaint(HPARA hObj,BOOL bActive)
{
TEdit *p=(TEdit *)hObj;
TEditCfg *pEc = &p->Cfg; 

int i;

	ClearWin();

	gbPwd=pEc->bPassWord; 
	for(i=0;i<pEc->BufSize;i++)
	{
		Menu.Left =i*ECHAR_W(p->iCfg.curFont);
		if(pEc->pszBuf[i])
		{
			EMBuf[0]=pEc->pszBuf[i];
		}
		else
		{
			gbPwd=FALSE;
			EMBuf[0]=' ';
		}
		if (!p->bFocus)
		{//非输入焦点，用0x55AA反显
			if(p->nSelect==i)
				AddMenu(&Menu,2);
			else
				AddMenu(&Menu,FALSE);
		}
		else
		{
			AddMenu(&Menu,p->nSelect==i);
		}
		
		if(!pEc->pszBuf[i])
		{
			break;
		}
	}
	gbPwd=FALSE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : OnInit
//	函数功能 : 处理编辑框控件初始化消息
//	处理过程 : 
//	备    注 : 
//	作    者 : 吴成谱
//	时    间 : 2004年2月4日
//	返 回 值 : void
//	参数说明 : HPARA hObj,编辑框控件句柄
///////////////////////////////////////////////////////////////
static void OnInit(HPARA hObj)
{
TEdit *p=(TEdit *)hObj;
TDCCfg *pc=&p->iCfg;
	pc->hObj = p; 
	Menu.pszMenu = 	EMBuf;
}

void DeleteChar( TEdit *p )
{
TEditCfg *pEc = &p->Cfg; 
char *sp;
int Len;
	sp=pEc->pszBuf + p->nSelect;
	while(*sp)
	{
		sp[0]=sp[1];
		sp++;
	}
	Len=(int)strlen(pEc->pszBuf);
	if(Len)
		Len--;
	if(p->nSelect > Len)
		p->nSelect=Len;
}

static void CharToUpper( char* pChar )
{
	if ( *pChar>='a'&& *pChar<='f' )
	{
		*pChar = *pChar-'a'+'A';
	}
}
static BOOL DigitalIsValid( char byDit, uint8 type )
{
	CharToUpper(&byDit);
	if ( type == DATA_HEX)
	{
		if ( (byDit>='0'&&byDit<='9')||(byDit>='A'&&byDit<='F') )
		{
			return TRUE;
		}
	}
	else if(type == DATA_IP)
	{
		if ( (byDit>='0'&&byDit<='9')||(byDit>='A'&&byDit<='F') 
			|| (byDit == '.') || (byDit == ':'))
		{
			return TRUE;
		}
	}
	else if(DATA_PWD == type)
	{
		if ((byDit>=0x21)&&(byDit<=0x7E))
			return TRUE;
	}
	else if ( byDit>='0'&&byDit<='9' )
	{
		return TRUE;
	}
	return FALSE;
}

typedef enum{ND_ADD,ND_DEC}NEXT_DIR;
static char GetNextDigital( char byDit, NEXT_DIR nt, uint8 type )
{
	CharToUpper( &byDit );
	if ( !DigitalIsValid(byDit, type) )
	{
		return '0';
	}
	switch(nt)
	{
	case ND_ADD:
		if (type == DATA_HEX)
		{
			if (byDit=='9')
			{
				return 'A';
			}
			else if (byDit=='F')
			{
				return '0';
			}
			return ++byDit;
		}
		else if(type == DATA_IP)
		{
			if (byDit=='9')
			{
				return 'A';
			}
			else if (byDit=='F')
			{
				return '.';
			}
			else if (byDit=='.')
			{
				return ':';
			}
			else if (byDit==':')
			{
				return '0';
			}
			return ++byDit;
		}
		else if(type == DATA_PWD)
		{
			if(byDit == 0x7E)
				return 0x21;
			return ++byDit;
		}
		else
		{
			if ( byDit=='9')
				return '0';
			return ++byDit;
		}
		break;
	case ND_DEC:
		if (type == DATA_HEX)
		{
			if (byDit=='0')
			{
				return 'F';
			}
			else if (byDit=='A')
			{
				return '9';
			}
			return --byDit;
		}
		else if(type == DATA_IP)
		{
			if (byDit=='0')
			{
				return ':';
			}
			else if (byDit=='A')
			{
				return '9';
			}
			else if (byDit=='.')
			{
				return 'F';
			}
			else if (byDit==':')
			{
				return '.';
			}
			return --byDit;
		}
		else if(type == DATA_PWD)
		{
			if(byDit == 0x21)
				return 0x7E;
			return --byDit;
		}
		else
		{
			if ( byDit=='0')
				return '9';
			return --byDit;
		}
		break;
	}
	return '0';
}

///////////////////////////////////////////////////////////////
//	函 数 名 : OnKey
//	函数功能 : 处理编辑框控件按键消息
//	处理过程 : 
//	备    注 : 
//	作    者 : 吴成谱
//	时    间 : 2004年2月4日
//	返 回 值 : void
//	参数说明 : HPARA hObj,编辑框控件句柄
//				uint32 dwKey
///////////////////////////////////////////////////////////////
static void OnKey(HPARA hObj,uint32 dwKey)
{
TEdit *p=(TEdit *)hObj;
TEditCfg *pEc = &p->Cfg;
char cOld;

	switch(dwKey)
	{
	case KEY_DOWN: //删除当前字符
		if ((pEc->bySpFlag==SF_FLT) && (pEc->pszBuf[p->nSelect]=='.'))
            break;
		if (pEc->bDigital)
		{//数字,减1
			cOld = pEc->pszBuf[p->nSelect];
			pEc->pszBuf[p->nSelect] = GetNextDigital(cOld,ND_DEC,pEc->type);
			if( cOld == '\0' )
			{//如果替换的是结束符，后需主动跟一个结束符，防止将后面的字符全部显示出来
				pEc->pszBuf[min(pEc->BufSize,p->nSelect+1)] = '\0';
			}
		}
		break;
	case KEY_UP: //插入字符
		if ((pEc->bySpFlag==SF_FLT) && (pEc->pszBuf[p->nSelect]=='.'))
            break;
		if (pEc->bDigital)
		{//数字，加1
			cOld = pEc->pszBuf[p->nSelect];
			pEc->pszBuf[p->nSelect] = GetNextDigital(cOld,ND_ADD,pEc->type);
			if( cOld == '\0' )
			{//如果替换的是结束符，后需主动跟一个结束符，防止将后面的字符全部显示出来
				pEc->pszBuf[min(pEc->BufSize,p->nSelect+1)] = '\0';
			}
		}
		break;
	case KEY_LEFT:  
		MoveToLeft(p);
		break;
	case KEY_RIGHT:
		MoveToRight(p);
		break;
	case KEY_ENT:
		WinClose();
		return;
	case KEY_ESC:
		if (!pEc->bFixed)
		{
			DeleteChar(p);	
		}
		break;
	default:
		return;
	}
	WinOnPaint();
}

///////////////////////////////////////////////////////////////
//	函 数 名 : Edit_StdCfg
//	函数功能 : 编辑框控件标准配置
//	处理过程 : 
//	备    注 : 
//	作    者 : 吴成谱
//	时    间 : 2004年2月4日
//	返 回 值 : void
//	参数说明 : TEditCfg *p 编辑框控件指针
///////////////////////////////////////////////////////////////
void Edit_StdCfg(TEditCfg *p)
{
	memset(p,0,sizeof(TEditCfg));
	p->Rc.Height = CCHAR_H(GetFont())+4;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : Edit_OnCreate
//	函数功能 : 处理编辑框控件创建信息
//	处理过程 : 
//	备    注 : 
//	作    者 : 吴成谱
//	时    间 : 2004年2月4日
//	返 回 值 : void
//	参数说明 : TEditCfg *pc,编辑框控件配置表
//				TEdit *po   编辑框控件指针
///////////////////////////////////////////////////////////////
void Edit_OnCreate(TEditCfg *pc,TEdit *po)
{
TDCCfg *p;

	memset(po,0,sizeof(*po));
	if( pc->bySpFlag )
	{
		pc->bDigital = TRUE;
		pc->bFixed = TRUE;
	}
	memcpy(&po->Cfg,pc,sizeof(*pc));

	p=&po->iCfg;
	memcpy(&p->Rc,&pc->Rc,sizeof(TRc));

	p->byLeftLM = 0xC0;
	p->byRightLM = 0x80;
	p->nTopLH =2;
	p->nBottomLH =1;
	p->hObj = po;
	p->pszStatus = pc->pszStatus; 
}

///////////////////////////////////////////////////////////////
//	函 数 名 : Edit_OnInit
//	函数功能 : 处理编辑框控件初始化信息
//	处理过程 : 
//	备    注 : 
//	作    者 : 吴成谱
//	时    间 : 2004年2月4日
//	返 回 值 : void
//	参数说明 : TEditCfg *p 编辑框控件指针
///////////////////////////////////////////////////////////////
void Edit_OnInit(TEdit *p)
{
TDCCfg *pc=&p->iCfg;
TEditCfg *pEC=&p->Cfg; 
	p->bInitOk = FALSE;

	if(!CreateDC(pc))
		return ;
	memcpy(&p->DC,pAD,sizeof(TDC));

	p->bInitOk = TRUE;
	DeleteDC();
	if(pEC->pszMsg)
		TxtOut(pEC->Rc.Top+2, pEC->Rc.Left+p->DC.BRc.Width, pEC->pszMsg, pc->curFont );
}

///////////////////////////////////////////////////////////////
//	函 数 名 : Edit_OnPaint
//	函数功能 : 处理编辑框控件绘画信息
//	处理过程 : 
//	备    注 : 
//	作    者 : 吴成谱
//	时    间 : 2004年2月4日
//	返 回 值 : void
//	参数说明 : TEditCfg *p 编辑框控件指针
//				BOOL bActive 活动标志
///////////////////////////////////////////////////////////////
void Edit_OnPaint(TEdit *p,BOOL bActive)
{
long lBuf = (long)strlen(p->Cfg.pszBuf);

	if(!p->bInitOk)
		return ;
	ChangeDC(&p->DC);
	ClearWin();
	gbPwd=p->Cfg.bPassWord; 
	if(p->Cfg.pszBuf)
	{
		if ( p->Cfg.bFixed && lBuf<p->Cfg.BufSize )
		{//长度不足，前面补零
			memcpy( &p->Cfg.pszBuf[p->Cfg.BufSize-lBuf], p->Cfg.pszBuf, (uint32)lBuf );
			memset( p->Cfg.pszBuf, '0', (uint32)(p->Cfg.BufSize-lBuf) );
		}
		TxtOut(0,0,p->Cfg.pszBuf, p->iCfg.curFont);
	}
	
	gbPwd=FALSE;

	if(bActive)
		DX_XorRc(&pAD->Rc,0);

	ResetDC();
}

///////////////////////////////////////////////////////////////
//	函 数 名 : Edit_OnDestroy
//	函数功能 : 处理编辑框控件取消信息
//	处理过程 : 
//	备    注 : 
//	作    者 : 吴成谱
//	时    间 : 2004年2月4日
//	返 回 值 : void
//	参数说明 : HPARA hObj 编辑框控件句柄
///////////////////////////////////////////////////////////////
void Edit_OnDestroy(HPARA hObj)
{
TEdit *p=(TEdit *)hObj;
	p->bFocus=FALSE;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : Edit_OnActive
//	函数功能 : 处理编辑框控件激活消息
//	处理过程 : 
//	备    注 : 
//	作    者 : 吴成谱
//	时    间 : 2004年2月4日
//	返 回 值 : void
//	参数说明 : TEditCfg *p 编辑框控件指针
///////////////////////////////////////////////////////////////
void Edit_OnActive(TEdit *p)
{
TDCCfg *pc=&p->iCfg;
TWin *pWin;	
	
	pWin= DC_WinCreate(pc);
	if(NULL==pWin)
		return;
	//防错
	p->Cfg.pszBuf[p->Cfg.BufSize] = '\0';
	p->bFocus=TRUE;
	pc=&pWin->iCfg; 
	pc->hObj = p;

	//改变边框风格
	pc->byRightLM	= 0xDE;
	pc->fOnInit		= OnInit;
	pc->fOnKey		= OnKey;
	pc->fOnPaint	= OnPaint;
	if (p->Cfg.bFixed)
	{
		pc->pszStatus = "\1f确认";
	}
	else
	{
		pc->pszStatus = "\1e删除 \1f确认";
	}
	DC_WinOnActive(pWin);
	if (!p->Cfg.bDigital)
	{
		KeyBoard_OnActive( p );
	}
}
#endif

