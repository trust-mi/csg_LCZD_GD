#ifndef __LCD__H__
#define __LCD__H__
#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif
#include "__def.h"
#include <stdio.h>
//配置
#define MTP_LCD			YES	
#define MLCD_WIDTH		240		//长
#define MLCD_HEIGHT		160		//宽

//对应的数组s_fp的下标的字体大小
typedef enum FONT_TYPE{			
	FONT16=0,
	FONTMAX
}FONT_TYPE;

//字高、字宽
#define CCHAR_H(h)	((h)<FONTMAX?s_fp[h].High:0)
#define CCHAR_W(h)	((h)<FONTMAX?s_fp[h].CWidth:0)
#define ECHAR_H(h)	((h)<FONTMAX?s_fp[h].High:0)
#define ECHAR_W(h)	((h)<FONTMAX?s_fp[h].EWidth:0)

#define PS_WIN_CENT BIT16		//屏幕中
#define PS_WIN_LEFT BIT17		//屏幕左
#define PS_WIN_RIGT BIT18		//屏幕右
#define PS_WIN_TOP	BIT19		//屏幕顶
#define PS_WIN_BTM	BIT20		//屏幕底
#define PS_ROW_CENT BIT21		//行中
#define PS_ROW_TOP	BIT22		//行顶
#define PS_ROW_BTM	BIT23		//行底
#define PS_CYC_SHOW BIT24		//循环提示信息
#define PS_WIN_PRENT BIT25		//菜单自动根据父窗口位置计算位置，在能显示开的情况下，对其父窗口光标位置，否则以显示窗底为基准向上移

typedef struct _TRc{
	int32 Top;
	int32 Left;
	int32 Height;
	int32 Width;
}TRc;

typedef enum{
	CT_PAGE,					//分页符
	CT_ROW,						//画横线
	CT_COL,						//画竖线
	CT_STATIC,					//静态文本，不可刷新
	CT_TXT,						//动态文本，可刷新
	//0x100之下是可选择控件
	CT_CAN_SEL = 0x100,
	CT_LISTCTRL,				//列表控件控制
	CT_EDIT,					//编辑控件
	CT_BTN,						//按钮控件
	CT_BTN_OK,					//确认按钮,有关闭窗口操作
	CT_BTN_CANCEL,				//取消按钮,有关闭窗口操作
	CT_CURVE_CTRL,				//任意曲线 Top Left X轴起点、终点; Width Ctrl 以指针方式输入，分别代表(原点起始Y轴值数组下标LLBYTE-x轴间隔;LHBYTE-pYArray起始下标;HLBYTE-pYArray下标间隔)、Y轴值(数组pYArray)
	CT_ROW_MOVE,				//移动横线	与 CT_CURVE_CTRL 共用 Top Left Width; Ctrl:传入int32型地址，记录当前X轴坐标 nSize: HIWORD-线起点 LOWORD-线长度;
	CT_COL_MOVE,				//移动竖线
	//之下是根据条件可选择控件
	CT_OPI_SEL = 0x1000,
	CT_MENU,					//定制菜单，不画外框
	CT_POP_MENU,				//弹出式菜单，画外框
	CT_FIXED_MENU,				//固定菜单，不画外框
	CT_MASK = 0x0000FFFF,		//控件掩码
	//0x0001 0000以下为附加属性
	//EDIT 属性
	CT_E_DIT = 0x00010000,		//编辑控件附加数字属性
	CT_E_HEX = 0x00020000,		//编辑控件附加16进制属性
	CT_E_PWD = 0x00040000,		//编辑控件附加密码属性
	CT_E_FIX = 0x00080000,		//编辑控件长度固定，ESC不可删除
	CT_E_IP  = 0x00100000,		//编辑控件IP属性
	CT_E_DATE  = 0x00200000,	//编辑控件日期属性
	CT_E_TIME  = 0x00400000,	//编辑控件时间属性
	CT_E_SEGTIME = 0x00800000,	//编辑控件时段属性
	CT_E_FLT = 0x01000000,		//编辑浮点数属性
	CT_E_IPS = 0x02000000,		//编辑控件IP扩展属性
	CT_E_PWDS = 0x04000000,		//编辑控件密码扩展属性
	//BTN 属性
	CT_B_NOFR =0x00010000,		//按钮无边框
	//箭头(附横线竖线属性)
	CT_ROW_LEFT=0x00010000,		//横线左箭头
	CT_ROW_RGHT=0x00020000,		//横线右箭头
	CT_COL_TOP =0x00040000,		//竖线上箭头
	CT_COL_BTM =0x00080000,		//竖线下箭头
	CT_COL_ANG =0x00100000,		//角度，低16字节为角度(0-359)

	//公共属性
	CT_DEFAULT=0x10000000,		//缺省选择当前
	CT_RDONLY =0x20000000		//控件只读属性
} CTRL_TYPE;

typedef struct _WIN_STRUCT{
	CTRL_TYPE ct;
	int32	Top;
	int32	Left;
	int32	Width;
	char	*szDesc;
	HPARA	Ctrl;				//TList/TEdit/MenuIsShow
	FV_H	fvh;
	char	*szBuf;				//Edit Buf/Txt Buf/Menu status
	int32	nSize;				//list size/Edit size/Menu hUser
}WIN_STRUCT;

typedef struct _PARA_WIN_STRUCT{
	size_t	adwPara[4];			//0-szDesc地址，1-控件地址，2-Edit Buf/Txt Buf/Menu status，3-list size/Edit size/Menu hUser
}PARA_WIN_STRUCT;

typedef struct {
	HPARA hObj;
	uint8 bBarEnable;			//状态条允许
	TRc Rc;
	uint8 nTopLH;				//上边框高度
	uint8 nBottomLH;				//上边框高度
	uint8  byLeftLM;				//左边框类型
	uint8  byRightLM;			//右边框类型
	const WIN_STRUCT *pWinStruct;//窗口存放的控件
	uint8 byWinStructSize;		//存放控件的个数
	uint8 byPageMax;				//最大页数,最高位为显示页数提示标志
	uint8 byCurPage;				//当前页数,
	int32 _nCurSelect;			//当前选择的控件,内部使用
	int32 _nMenuMax;				//可定制菜单窗口中的菜单最大个数,内部使用
	int32 _nLineSpace;			//当前窗口 低4位字间距, 高4位为按键Step 内部使用
	int32 _nRowStyle;				//行风格
	int32 _nColStyle;				//列风格	
	FONT_TYPE curFont;			//此窗口字体
	char *pszStatus;			//选中后状态条显示的信息
	FV_H  fOnCreate;			//创建只调用一次的函数
	FV_H  fOnInit;				//初始化 允许调用多次
	FV_HB fOnPaint;				//显示处理
	FV_H  fOnTimeOut;			//定时处理
	FV_HD fOnKey;				//按键处理
	FV_H  fOnDestroy;			//关闭处理
	FV_H  fOnActive;			//激活处理
}TDCCfg;

typedef struct _TDC{
	TRc Rc;						//用户信息
	TRc BRc;					//边框信息
	TRc VRc;					//虚拟用户信息
}TDC;

typedef struct _TWin{
	TDCCfg iCfg;
	uint8 ibTitle;				//有标题栏
	uint8 ibStatus;				//有状态栏
	char *ipszTitle;			//标题
	uint8 ibKeepBackGround;		//保留背景图
	int32 iUnionHeight;			//单元信息高度

	TDC WinDC;
	TDC TiTleDC;
	TDC UserDC;
	TDC StatusDC;
	TDC DeskUsrDC;
	uint8 bOpen;
	HPARA hFather;				//父窗口
	HPARA hSon;					//子窗口
	uint32 dwVKey;
	uint8 IsDirty;				//控件结构是否需要重画
	uint8 IsDCWin;				//是否DC窗口
	uint8 WinID;					//窗口标示
	HPARA hWinVar;				//窗口变量区
}TWin;

typedef struct _TListCfg{
	TRc   Rc;
	int32   nMaxNum;				//有几个选择项
	char  *pszStatus;
	FV_H  fOnSelect;
}TListCfg;

typedef struct 
{
	int32  nSelectID;				//选择的ID
	int32  nMaxNum;				//有几个选择项
}TListCtrl;

typedef struct _TList{
	TListCfg Cfg;
	TDCCfg iCfg;
	TDC DC;
	int32  nSelectID;				//选择的ID
	BOOL bInitOk;
	TListCtrl *pCtrl;			//列表控制.为兼容以前，保留原来nSelectID、nMaxNum，如果不为空，nSelectID、nMaxNum以Ctrl为准
}TList;

typedef struct _TListInfo{
	int32  nSelectID;				//选择的ID
	char *pszMsg;
	char *pszStatus;
}TListInfo;

typedef struct {
	TRc Rc;
	int32 lXYArray;				//坐标箭头属性
	FV_V UpdateStatus;			//选中此项时更新状态栏显示的内容
	FV_H UpdateData;			//更新显示曲线数据
}TCurveCfg;

typedef struct TCurveCtrl{
	uint8 byXInv;				//x轴初始间隔
	uint8 byZoom;				//当前放大倍数
	uint8 byYIndx;				//pYArray当前下标
	uint8 byYIndMax;				//pYArray显示最大下标
	uint8 byYSize;				//pYArray大小
	int32 *pYArray;				//曲线Y轴值(实际值)
}TCurveCtrl;

typedef struct _TCurve{
	BOOL bInitOk;
	TCurveCfg Cfg;
	TDC DC;
	TDCCfg iCfg;
	uint8 byCurX;				//当前X轴相对坐标
	uint8 byYIndS;				//原点对应pYArray下标
	uint8 byYIndE;				//X轴终点对应pYArray下标
	short shCurveXS;			//曲线开始X轴点	
	short shCurveXE;			//曲线结束X轴点
	int32 *pYShowArray;			//曲线Y轴显示值(根据实际值换算)
	TCurveCtrl *pCtrl;			//曲线控制组件指针
}TCurve;

#define MASK_PAGE_SHOW  0x80
void StdTimeOut(HPARA hPara);
/*
单位：
Row - 半行
Col - 半列
*/
int32 TxtOutEx(int32 Top,int32 Left, char *szStr, uint32 Font );
//文字输出
int32 TxtOut(int32 Top,int32 Left,char *szStr, uint32 Font );
//反向文字输出
int32 XorTxtOut(int32 Top,int32 Left,char *szStr, int32 n5A);
//关闭窗口
void WinClose(void);
//刷新窗口
void WinOnPaint(void);
//缺省刷新窗口处理
void DefaultOnPaint(HPARA hPara,int32 nPage);
//处理按键
void WinOnKey(uint32 dwKey);
//处理定时消息
void WinOnTimeOut(void);
//清屏
void ClearScreen(void); 
//清当前活动窗口
void ClearWin(void); 
//打开窗口
TWin *WinOpen(void);
TWin *WinOpenOnDesk(void);
void WinOnActive(HPARA hWin);
TWin* GetActiveWin(void);
void CloseAllWin(void);
BOOL Open_DeskTop(void);

void SetMenuMax( int32 nCnt,int32 nNumPerPage);
void SetLineInfoEx(FONT_TYPE ft,int32 LineSpace, TDCCfg *pc );
void MsgBox(char *pszTille,char *Msg);
void AckMsgBox(char* szTitle,FV_H fAck,void* AckPara, FV_H fNak, void* NakPara);
void MsgBoxAutoClose(char *pszTille,char *pszMsg, uint32 dwSec);
void DefaultOnKey(HPARA hPara,uint32 dwKey, BOOL bRedraw);

//设置标题栏
void SetTitle(int32 Top,int32 Left,char *pMsg);
void SetTitleEx(int32 Top,int32 Left,char *pMsg, TWin *pWin);

//设置状态栏
void SetStatus(int32 Top,int32 Left,char *pMsg);
char* GetStatus(int32 *rnTop,int32 *rnLeft);

//设置字符高度
void SetTxtStyle( int32 nRStyle, int32 nCStyle );
void SetLineInfo(FONT_TYPE ft,int32 nLineSpace);

//设置按键step
void SetKeyStep( uint16 wLineStep, TDCCfg *pc );
void SetPageMax( int32 nPageMax );

//设置失压失流告警显示
void SetDisplayFlag(uint8 flag);
void SetSYSLFlag(uint8 bySY, uint8 status);

#define LINES_OF_PAGE	8		//每页显示的行数,在菜单窗口下，根据此宏进行换页计算
#define WS_TXT_SIZE		8		//共用TXT结构大小
//TXT 文字属性
#define TC_FRAME		BIT0	//加外框
#define TC_XOR			BIT1	//反显
#define TC_UNDERLINE	BIT2	//下划线

void SetWinStruct( TDCCfg *pCfg, const WIN_STRUCT *pWS, uint8 byWSSize, uint8 byPageMax );
int32 GetMenuHeigh( int32 nLineSpace, int32 nLineCnt );
void SetTitleInfo(void);
//2、按键
#define KEY_NULL		0x00
#define KEY_ESC			1
#define KEY_ENT			28
#define KEY_UP			103
#define KEY_LEFT		105
#define KEY_RIGHT		106
#define KEY_DOWN		108
#define KEY_PROG		148
#define KEY_UP_DOWN		(KEY_UP|KEY_DOWN)	
#define KEY_RIGHT_DOWN	(KEY_RIGHT|KEY_DOWN)	
#define KEY_LEFT_RIGHT	(KEY_RIGHT|KEY_LEFT)	
#define KEY_LEFT_DOWN	(KEY_LEFT|KEY_DOWN)	
#define KEY_LEFT_UP		(KEY_LEFT|KEY_UP)
#define KEY_RIGHT_UP	(KEY_RIGHT|KEY_UP)
#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif
#endif

