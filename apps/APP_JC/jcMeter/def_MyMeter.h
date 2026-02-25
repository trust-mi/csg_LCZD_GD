/*
	def_MyMeter.h
	自身交采电能表数据项一览
*/

#ifndef def_MyMeter_h
#define def_MyMeter_h

#define	ILLEGAL_VALUE_8F		0xffffffff

//谐波最大分析次数
#define HAMONIC_ANYSIS_NUM		(21)

enum{
	ACS_LINE_TYPE_3P4_220V		=	0,
	ACS_LINE_TYPE_3P4_57_7V,
	ACS_LINE_TYPE_3P3_100V,
	ACS_LINE_TYPE_MAX,
};

enum{
	e_type_VOL 		=	0,		//电压
	e_type_CUR,					//电流
	e_type_MAX,
};
#endif


