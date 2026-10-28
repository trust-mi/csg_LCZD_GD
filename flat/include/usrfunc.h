///////////////////////////////////////////////////////////////
//	文 件 名 :usrfunc.h
//	文件功能 :中间层常用接口函数集
//	作    者 : 蒋剑跃
//	创建时间 : 2019年9月3日
//	项目名称 ：VCLib
//	操作系统 : 
//	备    注 :
//	历史记录： : 
///////////////////////////////////////////////////////////////
#ifndef _USRFUN_H_
#define _USRFUN_H_
#ifdef __cplusplus
 #if __cplusplus
	extern "C" {
 #endif
#endif
#include "__def.h"
#include <stdarg.h>
#include <string.h>

typedef struct _list_object{
	void 	(*list_fun)(void);
	struct _list_object	*link;
}list_object;
//应用程序退出该执行的操作
void AddExitHookList(list_object *object);

//内存管理
void* MemAlloc(uint32 dwMemSize);
void MemFree(void *pMem);

int32 DF_sprintf(char *buf, char *format, ...);

typedef struct _TStrGrp{
	uint32 dwBufSize;	
	int length;							//本节内容大小
	char *pStr;							//节点内容
}TStrGrp;
TStrGrp *strGrpCreat(void);
char *strGrpAdd(TStrGrp *pStrGrp, const char *source);
void strGrpDestory(TStrGrp *pstrGrp);
//基本功能函数
uint16 WX86(uint16 wVal);
uint16 W68K(uint16 wVal);
uint32 DWX86(uint32 dwVal);
uint32 DW68K(uint32 dwVal);

void SetDot(uint8 *pBuf, uint32 DotNo,uint32 dwMax);
uint8 GetDot(uint8 *pBuf, uint32 DotNo,uint32 dwMax);
void ClearDot(uint8 *pBuf,uint32 DotNo,uint32 dwMax);
uint32 GetDot_1_Num(uint8 *pBuf,uint32 dwMax);

uint8 CheckSum(HPARA pBuf,uint32 dwLen);
uint32 SearchHead1(HPARA hBuf, uint32 Len,uint32 Offset1,uint8 Key1);
uint32 SearchHead2(HPARA hBuf, uint32 Len,uint32 Offset1,uint8 Key1,uint32 Offset2,uint8 Key2);
BOOL IsBigEndian(void);
uint8 Bcd2Bin(uint8 byIn);
uint8 Bin2Bcd(uint8 byIn);
uint16 WBcd2Bin(uint16 wIn);
uint16 WBin2Bcd(uint16 wIn);
uint8 Bcd2Dec(uint8 byBcd);
uint8 Dec2Bcd(uint8 byDec);
uint32 DWBcd2Bin(uint32 dwIn);
uint32 DWBin2Bcd(uint32 dwIn);
uint64 DL64Bcd2Bin(uint64 dlBcd);
uint64 DL64Bin2Bcd(uint64 dlBin);
uint16 SwapWord(uint16 iw);
uint32 SwapDWord(uint32 idw);

uint16 CRC16_1021(uint16 crc,uint8 *pBuf,uint32 count);
uint32 CRC32(uint8 *buf, uint32 len);
uint16 CRC16_CCITT (uint16 crc,uint8 *pdata, uint32 len);
uint8 BCC(uint8 *pBuf,uint32 dwLen);
void InvertBuf(uint16 wBufLen, uint8 *pBuf);

//收发报文监视
void SetWatchPath(char* path);
void SetWatch(uint32 dwPortID,uint8 byFlag);
BOOL IsInWatching(uint32 portID);
void WriteWatchData(uint8 *pBuf,uint32 dwLen);
void WriteRxWatch(uint8 *pBuf,uint32 dwLen,char *pStr);
void WriteTxWatch(uint8 *pBuf,uint32 dwLen,char *pStr);
uint32 ReadWatch(uint8 *pBuf,uint32 dwLen);
void SaveWatchFile();
void CancelWatch(void);

int32 ASCII2INT(char *p,int32 MaxLen);
int32 ASCII2INTEX(char *p,int32 MaxLen);
uint8 Hex2ASCII(uint8 byData,char *pStr,BOOL bCapsLock);
uint32 a2Hex(char *p,int MaxLen);
int a2i(char *p,int MaxLen);
BOOL IsBCD(uint32 dwData);
BOOL bIsBcdBuf(uint8 *pBuf, uint16 len);
void Sub33(uint8 *pBuf, uint16 wLen);
void Add33(uint8 *pBuf, uint16 wLen);
int comp_TSA_addr(TSA *s1,TSA *s2);
BOOL comp_data(HPARA data1,HPARA data2,uint32 datalen);
//base64解码
char *Base64_decode(HPARA hCode,uint32 dwCodeLen,uint32 *pdwLen);
//base64编码
char *Base64_encode(HPARA hCode,uint32 dwCodeLen,uint32 *pdwLen);
uint8 *string2hex(char *pBuf, uint32 dwCodeLen, uint32 *pdwLen);
void string2hexFree(uint8 *p);
char *hex2string(uint8 *pBuf, uint32 dwCodeLen, uint32 *pdwLen);

BOOL arrayToStr(uint8 *buf, uint32 buflen, char *out,uint32 outlen);
BOOL StrToArray(char *str, uint8 *out,uint32 maxlen,uint32 *outlen);

BOOL InterceptString(char *pSource, char *pKey, uint8 byStar,uint8 byEnd, char *pResult, uint8 byMaxLen);
uint16 GetTextPosition(char* szStr,char* szResult);
BOOL GetMiddleStr(char* szString, char* szStart, char* szEnd, char* szResult);
int32 SearchValue(char* szString, char* szStart, char* szEnd);

uint32 Oct2Str(uint8 *oct, uint32 dwOctLen, char *str, uint32 dwStrLen);
uint32 Str2Oct(char *str, uint8 *oct, uint32 dwMaxLen);

BOOL check_dataSame(uint8 *data,uint32 len,uint8 key);
BOOL bIsNullBuf(uint8 *pBuf,uint32 dwLen);
#if(MOS_MSVC)
int snprintf(char *str, size_t size, const char *format, ...);
#endif
#ifdef __cplusplus
 #if __cplusplus
	}
 #endif
#endif
#endif


