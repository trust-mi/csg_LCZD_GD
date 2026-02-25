#include "Flat_MZH.h"
#include "gdw698base.h"
#include "../GDW698.h"
#include "Class_698.h"

uint16 Class15_Get(uint32 oadd,uint32 dwOffset,uint8 *pData,uint32 dwMaxBufLen,BOOL *bNext)
{
uint16 wLen=0;

	*bNext	= FALSE;
	switch(LHBYTE(oadd))
	{
	case 1:
	case 2:
	case 3:
	case 4:
	case 5:
		break;
	}
	if(wLen && LLBYTE(oadd))
	{
		if(!get_X_data_of_buf(pData,LLBYTE(oadd),pData,&wLen))
			wLen	= 0;
	}
	return wLen;
}

BOOL Class15_Set(uint32 oadd,uint8 *pData,DAR *rc)
{
	if((LHBYTE(oadd) == 0) 
		&& ((LHBYTE(oadd) > 3))
		)	
		*rc	= dar_object_class_inconsistent;
	else
		*rc	= dar_read_write_denied;
	return FALSE;
}

BOOL Class15_action(uint32 oadd,uint8 *pData)
{
	if((LHBYTE(oadd) == 0) 
		&& ((LHBYTE(oadd) > 2))
		)	
		return FALSE;
	return TRUE;
}

