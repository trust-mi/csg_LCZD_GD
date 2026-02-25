#ifndef __LCDCFG_H__
#define __LCDCFG_H__
//是否存在液晶模块
#define MAX_WINNUM		10		//最多同时打开的窗口个数

//=====================================/
#define BAR_WIDTH		7		//状态条宽度(点阵)
#define BAR_HEIGHT		7		//状态条高度
	
#define MLCD_BAR		YES		//控制条
#define MLCD_CHKBOX		YES		//复选框控件
#define MLCD_EDIT		YES		//编辑框控件
#define MLCD_KEYBOARD   YES		//键盘控件
#define MLCD_LIST		YES		//列表框控件
#define MLCD_MSGBOX		YES		//消息框控件
#define MLCD_SELECTBOX  YES		//选择框控件
#define MLCD_SCHAR		YES
#define MLCD_CURVE		YES

//当前选择的页数提示模式
#define SM_PAGE_NONE	0		//不显示
#define SM_PAGE_HINT	1		//数字 页数提示模式
#define SM_ARROW_HINT	2		//上下箭头 页数提示模式
#define PAGE_SHOW_MODE	SM_PAGE_NONE//.SM_PAGE_HINT	

#endif


