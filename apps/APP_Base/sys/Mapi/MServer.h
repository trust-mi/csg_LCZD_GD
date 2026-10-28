#ifndef _MSERVER_H_
#define _MSERVER_H_
#include "ttuBase.h"
#if defined(FUNC_DATASHARE) || defined(FUNC_LVTS)

#define MAX_APPNAME_LEN			(30)	//app名称长度

//错误代码
enum errcode
{
	BASE_ERR_SUCCESS=0,		//成功
	BASE_ERR_FAIL,			//错误
};

enum _baseCode{
	FC_REP_ONLINE,
	FC_GET_YX,
	FC_REP_YXCHAGE,
	FC_SET_YXFUNC,
#ifdef FUNC_LVTS
	FC_SET_Regist,			//业务APP注册测量点
	FC_GET_RealData,		//向业务APP查询数据
#endif
	FC_FUN_NULL,			//未知
};

typedef struct{
	TToken	token;						//token
	uint8	funCode;					//功能码
	uint8	classType;					//CODE类别 
}TBHead;
//主题相关
typedef struct
{
	char	appName[MAX_APPNAME_LEN];	//app名称			--需要删掉
	TBHead	base;
}THead;

void push_base_message(THead *head,uint32 num,HPARA hData,uint8 rc);
#endif
#endif
