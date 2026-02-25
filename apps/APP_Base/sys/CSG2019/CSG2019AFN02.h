#ifndef _CSG2019AFN02_H__
#define _CSG2019AFN02_H__
#if (MOS_MSVC)
#pragma pack(1)
#endif

//登陆帧	
typedef struct _afn02_e0001000{
	uint16	 wPVersion;		
}PACK TCSG_AFN02_E0001000;

//登陆帧带时标	
typedef struct _afn02_e0001000_t{
	uint16	 wPVersion;	
	uint8	 encrypt;
	TCSG_DateTimeSmHDMY	 LoginTime;
}PACK TCSG_AFN02_E0001000_t;

//心跳帧带时标	
typedef struct _afn02_e0001001_t{
	TCSG_DateTimeSmHDMY	 LoginTime;
}PACK TCSG_AFN02_E0001001_t;

#if (MOS_MSVC)
#pragma pack()
#endif
#endif
