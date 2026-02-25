#ifndef _REPORT_H_
#define _REPORT_H_

typedef struct _TReportPara{
	uint8 *pTxBuff;
	uint32 dwBufLen;
	uint32 dwNum;
	uint32 dwEventOAD;
	uint8  byPIID;
	BOOL   bGiven;
}TReportPara;

#pragma pack(1)
typedef struct _TMDlt645Fm{
	uint8	byS68;				//起始68字符
	uint8	Addr[6];
	uint8    byE68;				//结束68字符
	uint8    byCtrl;				//控制字
	uint8	byDataLen;			//数据域长度
}TMDlt645Fm;

typedef struct _TMCJT188FmRx{
	uint8	byS68;				//起始68字符
	uint8   byType;             //仪表类型
	uint8	Addr[7];
	uint8   byCtrl;				//控制字
	uint8	byDataLen;			//数据域长度
}TMCJT188FmRx;
#pragma pack()

uint32 get_Apdu_REPORT_response_len(uint8 *pAPDU);
void rx_rs_Reponse(TRxAPDU *pRxApdu);
BOOL UpDaemon(HPARA hPort);
#endif
