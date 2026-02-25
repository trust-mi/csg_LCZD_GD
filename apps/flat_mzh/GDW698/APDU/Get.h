#ifndef _GET_H_
#define _GET_H_
#pragma pack(1)
//读取一个对象属性的数据类型定义
typedef struct _TGetRequestNormal{
	uint8	byPIID;
	OAD		objOAD;
}PACK TGetRequestNormal;

//读取若干对象属性的数据类型定义
typedef struct _TGetRequestNormalList{
	uint8	byPIID;	
}PACK TGetRequestNormalList;
#pragma pack()

typedef struct _TGetResponsePara{
	uint8 *pTxBuff;
	uint32 wBufLen;
	uint16 wNum;
	uint8 ctrl;
	uint8 piid;	
	uint16 seq_ok_no;
	TimeTag time_tag;
}TGetResponsePara;

uint32 get_Apdu_GET_request_len(uint8 *pAPDU);
void rx_Get_request(TRxAPDU *pRxApdu);
//客户端
uint16 get_Apdu_GET_response_len(uint8 *pAPDU);
#endif
