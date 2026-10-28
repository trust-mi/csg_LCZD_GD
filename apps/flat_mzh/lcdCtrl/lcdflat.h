#ifndef _LCDFLAT_H_
#define _LCDFLAT_H_
#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif
#include "lcdcfg.h"
#include <string.h>

#pragma pack(1)
typedef struct _TZkInfo{			//文件头信息
	uint32 MAGIC;				//0:  魔码 //“ARMZ	0x5A4D5241
	uint32 dwStart2;				//1:  0x00008008		//起始地址,固定位置
	uint16  wVer;					//2.0 版本号

	uint16  wCNum;    			//2.1:汉字个数		编码从0xA1A1-0xF7FF
	uint16  w8Num;				//3.0: 8位位图个数		编码从\0a-\0Z  8位位图
	uint16  w12Num;				//3.1:12位位图个数		编码从\1a-\1Z 16位位图
	uint16  w16Num;				//4.0:16位位图个数		编码从\1a-\1Z 16位位图
	uint16  w24Num;				//4.1:24位位图个数		编码从\2a-\2Z 24位位图
	uint16  w32Num;				//5.0:32位位图个数		编码从\3a-\3Z 32位位图
	uint16  wBitNum;				//5.1:自定义位图个数	编码从\4a-\4Z m*n位位图
	uint32 dwRsv1[6];			//6-15 保留
	//必需安排在16-20，保留
	uint32 dwSysType; 			//16 固定位置！！！文件类型 0x0000DFFD 
	uint32 dwTime;    			//17 固定位置　文件日期
	uint32 dwStart;   			//18 固定位置 起始地址
	uint32 dwSize;    			//19 固定位置 文件长度
	uint32 dwChk;     			//20 校验码
	uint32 dwRsv2[3]; 			//21\22\23 校验码

	uint8 *pEMap;				//24 :英文字符表入口
	uint8 *pCMap;				//25 :汉字位图入口
	uint16 *pCIndex;				//26:中文索引表入口
	uint8 *p8;					//27 :8位位图入口
	uint8 *p12;					//28 :16位位图入口
	uint8 *p16;					//29 :16位位图入口
	uint8 *p24;					//30 :24位位图入口
	uint8 *p32;					//31 :32位位图入口
	uint32  pMaps;				//32:自定义位图入口
}PACK TZkInfo; //共33*4=128字节

typedef struct _TZkInfo2{
	uint16 SNum;					//特殊字库字符个数
	uint8 *pSStart;				//特殊字库入口
	uint8 *pEStart;				//英文字库入口
	uint16 CNum;					//中文字库入库
	uint16 *pCIndex;				//中文索引表入口
	uint8 *pCStart;				//中文字库入口
}PACK TZkInfo2;

typedef struct FONT_PARA{
	uint8 High;					//字高
	uint8 CWidth;				//中文字宽
	uint8 EWidth;				//英文字宽
	TZkInfo2 zk;					//相应的字库
}PACK FONT_PARA;
#pragma pack()

#	define OFFSET1	1
#	define OFFSET2	2
#	define OFFSET_1	0
#	define OFFSET_2	0

FONT_TYPE SetFont( FONT_TYPE ft );
FONT_TYPE GetFont(void);
extern FONT_PARA s_fp[];

#define MH_TITLE   (CCHAR_H(0)+2)	//标题栏高度
#define MH_STATUS  (CCHAR_H(0)+1)	//状态栏高度

#define	MENU_HUSER_VALUE1(v)	((uint32)v&0x000000FF)	//CT_POP_MENU 菜单参数 HPARA hUser 值分布
#define	MENU_HUSER_VALUE2(v)	(((uint32)v&0x0000FF00)>>8)
#define	MENU_HUSER_VALUE3(v)	(((uint32)v&0x00FF0000)>>16)
#define	MENU_HUSER_VALUE4(v)	(((uint32)v&0xFF000000)>>24)
#define	VALUE_MASK3	0xFFFFFF

typedef struct _TPOINT{
	int nX;
	int nY;
}TPOINT;

#define MASK_LINE_SPACE 0xFFFF
#define MASK_LINE_STEP	0xFFFF0000

#define MENUS_PER_PAGE(_nMenuMax)	((_nMenuMax)>>16)		//每页显示的菜单数量,在菜单窗口下，根据此宏进行换页计算

typedef struct _TMenuWin{
	TDCCfg iCfg;
	FV_HB fMenuOnPaint;			//菜单区显示处理
	FV_HB fUserOnPaint;			//用户区显示处理
}TMenuWin; //带菜单的窗口

typedef struct _TPopMenu{
	TDCCfg iCfg;
}TPopMenu; //弹出式菜单的窗口

typedef struct _TMenu{
	int  Top;
	int  Left;
	char *pszMenu;
	char *pszStatus;
	HPARA hUser;				//用户信息
	FV_H  fOnMenu;				//当该菜单项选中时的处理入口
}TMenu;

#define SF_IP		1
#define SF_DATE		2
#define SF_TIME		3
#define SF_SEGTIME	4
#define SF_FLT      5

typedef enum{DATA_BCD,DATA_HEX,DATA_IP,DATA_PWD}DATA_TYPE;

typedef struct _TEditCfg{
	TRc Rc;
	char *pszBuf;				//缓冲区指针
	int  BufSize;				//缓冲区大小,外部需大一位保存\0结束符
	BOOL bPassWord;				//密码标志
	BOOL bDigital;				//是数字型
	BOOL bHex;
	uint8 type;					//是数据格式
	BOOL bFixed;				//是否固定长度
	uint8 bySpFlag;				//1-3: IP地址、日期、时间 标志
	char *pszStatus;			//选中此项时状态栏显示的内容
	char *pszMsg;				//跟在编辑框后的信息
}TEditCfg;

typedef struct _TEdit{
	BOOL bInitOk;
	TEditCfg Cfg;
	TDC DC;
	TDCCfg iCfg;
	int nSelect;				//当前指针
	BOOL bFocus;				//编辑焦点
}TEdit;

typedef struct _TButtonCfg{
	TRc Rc;
	char *pszStatus;			//选中此项时状态栏显示的内容
	char *pszMsg;				//按钮中显示的信息
}TButtonCfg;

typedef struct _TButton{
	TButtonCfg Cfg;
	BOOL bInitOk;
	TDC DC;
	TDCCfg iCfg;
	char *szMsg;
}TButton;

typedef struct {
	int Top;
	int Left;
	char *szMsg;
	BOOL bChecked;
}TCheckBox,TCheckBoxCfg;

typedef struct {
	int Top;
	int Left;
	char *szMsg;
	int iValue; //预期值
	int *piRealValue;//目标地址
}TSelectBox,TSelectBoxCfg;

//缺省按键处理
void DefaultOnCreate(HPARA hPara);
int GetMaxSelect( const WIN_STRUCT *pWS, int nSize );
int GetMaxSelectEx(TDCCfg *pc);

//画横线
int RowLine(int Top,int Left,int Len,int width,uint8 bData);
int RowLineEx(int Top,int Left,int Len,int width,uint8 bData);
//两点间画线
int PPLineEx(int Top,int Left,int Len,int width,uint8 bData);
//画竖线
void ColLine(int Top,int Left,int Len,uint8 bData);
void ColLineEx(int Row,int Col,int Len, uint8 byData);
//取反区域
void FillRc(TRc *ipRc,uint8 bData);
//取反区域
void XorRc(TRc *ipRc, int n5A);
//清除区域
#define ClearRc(x) FillRc(x,0);
//文字扩展输出
#define PS_STY_MASK	0xFFFF0000 //文字格式掩码
//.#define PS_VAL_MASK	0xFFFF //文字值掩码
#define PS_VAL_MASK	0x7FFF //文字值掩码
#define PS_FORWAD	0x8000 //文字偏移方向  1-负，x轴前移、y轴上移；0- x轴后移、y轴下移
//带符号偏移值 1-负，x轴前移、y轴上移；0- x轴后移、y轴下移
#define PS_SIGN_VAL(offset) (((offset)&PS_FORWAD)?-((offset)&PS_VAL_MASK):((offset)&PS_VAL_MASK)) 

//根据带格式的坐标获取窗口坐标
int GetRowEx(int Row, int nSingleHigh, int nStartRow);
//nStepNum - 字符串长度占步长的个数
int GetColEx(int Col, int nStepNum );
//
int GetStrPixelLen( const char *);
//
int ToPixelLen( int nLen );


BOOL WinMoveLeft(int Step); //左移窗口
BOOL WinMoveRight(int Step);//右移窗口
BOOL WinMoveUp(int Step);//上移窗口
BOOL WinMoveDown(int Step);//下移窗口
BOOL WinPageUp(void);//向上翻页
BOOL WinPageDown(void);//向下翻页
BOOL WinPageRight(void);//向右翻页
BOOL WinPageLeft(void);//向左翻页

void AddMenu(TMenu *pMenu,BOOL bActive);
//可带行列格式
void AddMenuEx(TMenu *pMenu,BOOL bActive);
void ShowMenu( const WIN_STRUCT *pWS, uint16 wInd, char* pDesc, int nMPNo );

void List_StdCfg(TListCfg *p);
void List_OnCreate(TListCfg *pCfg,TList *pList);
void List_OnInit(TList *pList);
void List_OnPaint(HPARA hObj,BOOL bActive);
void List_OnActive(TList *pList);

void Edit_StdCfg(TEditCfg *p);
void Edit_OnCreate(TEditCfg *pCfg,TEdit *p);
void Edit_OnInit(TEdit *p);
void Edit_OnPaint(TEdit *p,BOOL bActive);
void Edit_OnActive(TEdit *p);

void Button_StdCfg(TButtonCfg *p);
void Button_OnCreate(TButtonCfg *pCfg,TButton *p);
void Button_OnInit(TButton *p);
void Button_OnPaint(TButton *p,BOOL bActive);

void CheckBox_OnCreate(TCheckBox *ip,TCheckBox *op);
void CheckBox_OnPaint(TCheckBox *p,BOOL bActive);
void CheckBox_OnActive(TCheckBox *p);

void SelectBox_OnCreate(TSelectBoxCfg *pc,TSelectBox *p);
void SelectBox_OnPaint(TSelectBox *p,BOOL bActive);
void SelectBox_OnActive(TSelectBox *p);
#if(MLCD_CURVE)
void Curve_StdCfg(TCurveCfg *p);
void Curve_OnCreate(TCurveCfg *pCfg,TCurve *pCurve);
void Curve_OnInit(TCurve *pCurve);
void Curve_OnPaint(TCurve *pCurve,BOOL bActive);
void Curve_OnActive(TCurve *pCurve);
#endif//#if(MLCD_CURVE)

void KeyBoard_OnActive(TEdit *pParent);
void StandarSelectKey(uint32 dwKey,int *pSelect,int nMax,int nUpDownStep);
void MenuOnActive(void);

//全局控制变量
extern BOOL gbPwd; //密码模式
extern TWin *pAW; //当前活动窗口信息
void RedrawAll(void); //全部刷新
void SetWinDirty(void); //窗口需要重画
extern TMenu     ActiveMenu;//当前选中的菜单项信息

void StdTimeOutWithTime(HPARA hPara);
void StdTimeAndPaint(HPARA hPara);
int RowInvalid(int iTop,uint16 Height);

void SetScreenInfo(int UnionNum);
uint32 GetStartUnion(void);

typedef struct _TVirKey{
	char  Name[9];	
	uint32 dwKey;
}TVirKey;

void SetDefaultVKey(uint32 dwKeyID);
void OnFunKey(TVirKey *pVK,uint8 byVKNum);
void GotoCursor(int Row,int Col);
int Display(char *p);

#include "LcdDrv.h"
#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif
#endif

