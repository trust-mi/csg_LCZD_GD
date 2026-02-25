#ifndef _ACTION_H_
#define _ACTION_H_
#pragma pack(1)
//操作一个对象方法请求的数据类型定义
typedef struct _TActionRequest{
	uint8   piid;	
	OMD	   method;		
}PACK TActionRequest;

typedef struct _TActionResponseNormal{
	uint8 piid_acd;	
	OMD	 method;		
	DAR	 result;
}PACK TActionResponseNormal;

//操作若干对象方法请求的数据类型定义
typedef struct _TActionRequestList{
	uint8 piid;
}PACK TActionRequestList;

//操作若干对象方法后然后读取若干个对象请求的数据类型定义
typedef struct _TActionThenGetRequestNormalList{
	uint8 piid;
}PACK TActionThenGetRequestNormalList;

#pragma pack()

uint32 get_Apdu_ACTION_request_len(uint8 *pAPDU);
void rx_Action_request(TRxAPDU *pRxApdu);
#endif
