#ifndef JCDATABASE_H
#define JCDATABASE_H

#include "__def.h"

//模型路径
#define	JC_MODEL_PATH	FOLDER_DATA_PATH"model.json"

typedef struct{
	char name[16];			//模型名称
	char port[16];			//端口
	char addr[13];			//地址
	char desc[16];			//描述
}TRegister;

enum _pd_status{
	PD_STATUS_LOAD,			//加载参数
	PD_STATUS_MODEL,		//模型注册
	PD_STATUS_REGISTER,		//设备注册
	PD_STATUS_GUID,			//获取GUID
	PD_STATUS_MAX
};

enum _data_type{
	DATA_TYPE_YX,			//遥信
	DATA_TYPE_YC,			//遥测
	DATA_TYPE_YM,			//遥脉
	DATA_TYPE_XL,			//需量
	DATA_TYPE_ALL,			//所有数据
	DATA_TYPE_ONLINE,
	DATA_TYPE_MIN,
	DATA_TYPE_DAY,
	DATA_TYPE_MAX
};

typedef struct{
	uint32		inter;		//间隔
	uint32		lastTime;	//上次时间
}TInterInfo;

typedef struct{
	uint8		status;		//状态--见上
	TRegister	regInfo;	//注册信息
	char		guid[64];	//guid
	TInterInfo	fresh[DATA_TYPE_MAX];
}TPDInfo;
#endif