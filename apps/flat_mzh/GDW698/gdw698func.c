#include "Flat_MZH.h"
#include "gdw698base.h"
#include "gy.h"
#include "userdb.h"
//#include "baseMZH.h"

uint32 gdw698_get_storage_num(uint32 dwOAD)
{
	return (uint32)0;
}

BOOL gdw698_read_record(uint8 byLogicId,uint16 wMPNo, uint32 dwTime,uint32 dwEndTime,uint32 mainOAD,uint32 subOAD,HPARA hPARA,uint16 *pwLen)
{
    return FALSE;
}

BOOL get_record_data(uint8 byLogic,uint8 byType,uint16 wMPNo,TTime *pTime,TTime *pEndTime,uint32 dwOAD,uint8 *pData,uint16 *pwDataLen)
{
	return FALSE;
}
