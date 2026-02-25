#ifndef _SET_H_
#define _SET_H_
#pragma pack(1)
//设置一个对象属性请求的数据类型
typedef struct _TSetRequestNormal{
	uint8 piid;				
	OAD attrib;	
}PACK TSetRequestNormal;

typedef struct _TSetResponseNormal2{
	OAD	 attrib;				//结果	
	DAR	 result;				
}PACK TSetResponseNormal2;

typedef struct _TSetResponseNormal{
	uint8 piidAcd;				//服务序号-优先级-ACD     PIID-ACD
	TSetResponseNormal2	result;
}PACK TSetResponseNormal;

//设置若干对象属性请求的数据类型
typedef struct _TSetRequestNormalList{
	uint8 piid;		
}PACK TSetRequestNormalList;

typedef struct _TSetResponseNormalList{
	uint8 piidAcd;				//服务序号-优先级-ACD     PIID-ACD
	uint8 Result;				//结果	
}PACK TSetResponseNormalList;

typedef struct _TSetThenGetRequestNormalList{
	uint8 piid;		
}PACK TSetThenGetRequestNormalList;

typedef struct _TSetThenGetResponseNormalList{
	uint8 piidAcd;				//服务序号-优先级-ACD     PIID-ACD
	uint8 Result;				//结果	
}PACK TSetThenGetResponseNormalList;
#pragma pack()

uint32 get_Apdu_Set_request_len(uint8 *pAPDU);
void rx_Set_request(TRxAPDU *pRxApdu);
#endif
