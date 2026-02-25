///////////////////////////////////////////////////////////////
//	文 件 名 :Class11_set.c
//	文件功能 :7.3.11　集合接口类
//	作    者 : 蒋剑跃
//	创建时间 : 2017年8月19日
//	项目名称 ：DF62XX
//	操作系统 :
//	备    注 :0x6000 0x6002{先跳过} 0x6014 0x6016 0x6018 0x601A 0x601C 0x601E
//				[0x6032]  0x6034
//	历史记录： :
// 2022 08-18 jjy 适应三星跑分软件,测量点配置参数从内存中读
///////////////////////////////////////////////////////////////
#include "Flat_MZH.h"
#include "gdw698base.h"
#include "../GDW698.h"
#include "Class_698.h"
#include "userdb.h"
#include "../SGDW698/SGDW698.h"
#include <time.h>
extern void chinaInfoWrite(uint8 byType,uint8 byBNo,uint32 dwTime,BOOL bRead,char *pszInfo, uint8 byLen );
extern void delChinainfo(uint8 byType,uint8 byBNo);
extern uint8 chinaInfoRead(uint8 byOffset,uint32 *pdwTime,uint8 *pbyType, BOOL *bRead, uint8 *pbyBNo,char *pszInfo);
#if(VER_2022)
static uint16 gdw698Buf_meter_secrect(uint8 *pBuf,OOP_PLAN_ENCRYPT_T *pcfg,TRANS_DIR td);
#else
BOOL gdw698Buf_meter_secrect(uint8 *pBuf,OOP_PLAN_METER_SEC_T *pcfg,TRANS_DIR td);
#endif
static BOOL _Class11_action_128(uint32 oadd,uint8 *pData,uint8 *pOutData,uint32 *poutLen);
static BOOL _Class11_action_127(uint32 oadd,uint8 *pData,uint8 *pOutData,uint32 *poutLen);
extern int TESAM_GetAPPInfo(uint8 *appName,uint32 dataLen,uint8 *strObj);

uint8 getchinaInfoNum(uint8 byType)
{
	return 0;
}

BOOL sys_GetTaskRunInfo(uint8 no,OOP_TASK_T *pbyTask,TTask698RunInfo *pRunInfo)
{
	memset(pRunInfo,0,sizeof(TTask698RunInfo));
	if( ! DB_Read_Normal(no,0x60340200,pRunInfo,sizeof(TTask698RunInfo)) )
	{
		TTime time;
		OOP_PLAN_NORMAL_T cfg;
		GetTime(&time);
		pRunInfo->id = no;
		read_sch698_gen(pbyTask->planID,&cfg);
		pRunInfo->sum = GetMeterNumOfMSP(&cfg.ms);
		//。printf("no 0x60340200 %d %d %d %d \n",pbyTask->planID,pRunInfo->sum,pRunInfo->send,pRunInfo->receive);
		DATETIME_S_Time(&pRunInfo->startTime, &time, TD21);
		pRunInfo->taskState = 0;
	}
	return TRUE;
}


uint16 gdw698Buf_MP_basic(uint8 *pBuf,OOP_METER_BASIC_T *pBasic,TRANS_DIR td)
{
uint32 dwTMMP;
uint16 wRc=0,wTMMP;
BOOL bRc=FALSE;

	switch(td)
	{
	case TD12:
		if((pBuf[wRc] != dt_structure) || (pBuf[wRc+1] != 10))
			break;
		wRc	+= 2;
		if(pBuf[wRc++] != dt_TSA)
			break;
		wRc	+= gdw698buf_TSA(&pBuf[wRc],&pBasic->tsa,TD12,TRUE);
		// 波特率
		if(pBuf[wRc++] != dt_enum)
			break;
		if((pBuf[wRc] > 20) && (pBuf[wRc] != 255))
			break;
		pBasic->baud	= pBuf[wRc++];
		// 规约类型
		if(pBuf[wRc++] != dt_enum)
			break;
		//if(pBuf[wRc] > 5)
		//	break;
		pBasic->protocol	= pBuf[wRc++];
		// 端口
		if(pBuf[wRc++] != dt_OAD)
			break;
		wRc	+= gdw698buf_OAD(&pBuf[wRc],&dwTMMP,TD12);
		pBasic->port.value      = dwTMMP;
		// 通信密码
		if(pBuf[wRc++] != dt_octet_str)
			break;
		pBasic->pwdLen	= pBuf[wRc];
		if(pBasic->pwdLen > OOP_PWD_LEN)
			pBasic->pwdLen = OOP_PWD_LEN;
		memcpy(pBasic->password,&pBuf[wRc+1],pBasic->pwdLen);
		wRc	+= pBuf[wRc]+1;
		// 费率个数
		if(pBuf[wRc++] != dt_unsigned)
			break;
		pBasic->rateNum	= pBuf[wRc++];
		// 用户类型
		if(pBuf[wRc++] != dt_unsigned)
			break;
		pBasic->userType	= pBuf[wRc++];
		// 接线方式
		if(pBuf[wRc++] != dt_enum)
			break;
		if(pBuf[wRc] > 3)
			break;
		pBasic->pwrType	= pBuf[wRc++];
		// 额定电压
		if(pBuf[wRc++] != dt_long_unsigned)
			break;
		wRc	+= gdw698Buf_long_unsigned(&pBuf[wRc],&wTMMP,TD12);
                pBasic->stVolt  = wTMMP;
		// 额定电流
		if(pBuf[wRc++] != dt_long_unsigned)
			break;
		wRc	+= gdw698Buf_long_unsigned(&pBuf[wRc],&wTMMP,TD12);
		pBasic->stAmp     = wTMMP;
		bRc	= TRUE;
		break;
	case TD21:
		pBuf[wRc++] = dt_structure;
		pBuf[wRc++] = 10;
		pBuf[wRc++] = dt_TSA;
		wRc	+= gdw698buf_TSA(&pBuf[wRc],&pBasic->tsa,TD21,TRUE);
		// 波特率
		pBuf[wRc++] = dt_enum;
		pBuf[wRc++]	= pBasic->baud;
		// 规约类型
		pBuf[wRc++] = dt_enum;
		pBuf[wRc++]	= pBasic->protocol;
		// 端口
		pBuf[wRc++] = dt_OAD;
		dwTMMP  = pBasic->port.value;
		wRc	+= gdw698buf_OAD(&pBuf[wRc],&dwTMMP,TD21);
		// 通信密码
		pBuf[wRc++] = dt_octet_str;
		if(pBasic->pwdLen > OOP_PWD_LEN)
			pBasic->pwdLen = OOP_PWD_LEN;
		pBuf[wRc]	= pBasic->pwdLen;
		memcpy(&pBuf[wRc+1],pBasic->password,pBasic->pwdLen);
		wRc	+= pBuf[wRc]+1;
		// 费率个数
		pBuf[wRc++] = dt_unsigned;
		pBuf[wRc++]	= pBasic->rateNum;
		// 用户类型
		pBuf[wRc++] = dt_unsigned;
		pBuf[wRc++]	= pBasic->userType;
		// 接线方式
		pBuf[wRc++] = dt_enum;
		pBuf[wRc++]	= pBasic->pwrType;
		// 额定电压
		pBuf[wRc++] = dt_long_unsigned;
                wTMMP   = pBasic->stVolt;
		wRc	+= gdw698Buf_long_unsigned(&pBuf[wRc],&wTMMP,TD21);
		// 额定电流
		pBuf[wRc++] = dt_long_unsigned;
		wTMMP   = pBasic->stAmp;
		wRc	+= gdw698Buf_long_unsigned(&pBuf[wRc],&wTMMP,TD21);
		bRc	= TRUE;
		break;
	}
	if(!bRc)
		wRc	= 0;
	return wRc;
}

uint16 gdw698Buf_MP_Extended(uint8 *pBuf,OOP_METER_EXTENDED_T *pExtend,TRANS_DIR td)
{
uint16 wRc=0,wTMMP;
BOOL bRc=FALSE;

	switch(td)
	{
	case TD12:
		if((pBuf[wRc] != dt_structure) || (pBuf[wRc+1] != 4))
			break;
		wRc	+= 2;
		//采集器地址
		if(pBuf[wRc++] != dt_TSA)
			break;
		wRc	+= gdw698buf_TSA(&pBuf[wRc],&pExtend->add,TD12,TRUE);
		//资产号      octet-string，
		if(pBuf[wRc++] != dt_octet_str)
			break;
		pExtend->astLen	= pBuf[wRc];
		if(pExtend->astLen > sizeof(pExtend->assetNo))
			pExtend->astLen = sizeof(pExtend->assetNo);
		memcpy(pExtend->assetNo,&pBuf[wRc+1],pExtend->astLen);
		wRc	+= pBuf[wRc]+1;
		// PT
		if(pBuf[wRc++] != dt_long_unsigned)
			break;
		wRc	+= gdw698Buf_long_unsigned(&pBuf[wRc],&wTMMP,TD12);
                pExtend->PT     = wTMMP;
		// CT
		if(pBuf[wRc++] != dt_long_unsigned)
			break;
		wRc	+= gdw698Buf_long_unsigned(&pBuf[wRc],&wTMMP,TD12);
                pExtend->CT     = wTMMP;
		bRc	= TRUE;
		break;
	case TD21:
		pBuf[wRc++] = dt_structure;
		pBuf[wRc++] = 4;
		//采集器地址
		pBuf[wRc++] = dt_TSA;
		wRc	+= gdw698buf_TSA(&pBuf[wRc],&pExtend->add,TD21,TRUE);
		//资产号      octet-string，
		pBuf[wRc++] = dt_octet_str;

		if(pExtend->astLen > sizeof(pExtend->assetNo))
			pExtend->astLen = sizeof(pExtend->assetNo);
		pBuf[wRc++]	= pExtend->astLen;
		memcpy(&pBuf[wRc],pExtend->assetNo,pExtend->astLen);
		wRc	+= pExtend->astLen;
		// PT
		pBuf[wRc++] = dt_long_unsigned;
                wTMMP   = pExtend->PT;
		wRc	+= gdw698Buf_long_unsigned(&pBuf[wRc],&wTMMP,TD21);
		// CT
		pBuf[wRc++] = dt_long_unsigned;
                wTMMP   = pExtend->CT;
		wRc	+= gdw698Buf_long_unsigned(&pBuf[wRc],&wTMMP,TD21);
		bRc	= TRUE;
		break;
	}
	if(!bRc)
		wRc	= 0;
	return wRc;
}

uint16 gdw698Buf_MP_Annex(uint8 *pBuf,OOP_METER_ANNEX_T *pAnnex,TRANS_DIR td)
{
uint32 dwTMMP;
uint16 wRc=0,i,tmp;
uint8 num;
BOOL bRc=FALSE;

	switch(td)
	{
	case TD12:
		if(pBuf[wRc++] != dt_array)
			break;
		num	= pBuf[wRc++];
		pAnnex->nNum	= num;
		if(pAnnex->nNum > OOP_MAX_ANNEX_LEN)
			pAnnex->nNum = OOP_MAX_ANNEX_LEN;
		for(i=0;i<pAnnex->nNum;i++)
		{
			if((pBuf[wRc] != dt_structure) || (pBuf[wRc+1] != 2))
				break;
			wRc	+= 2;
			if(pBuf[wRc++] != dt_OAD)
				break;
			wRc	+= gdw698buf_OAD(&pBuf[wRc],&dwTMMP,TD12);
			pAnnex->annexObj[i].oad.value   = dwTMMP;
			tmp	= (uint16)objGetDataLen((OBJ_DATA_TYPE)pBuf[wRc],&pBuf[wRc+1],MAX_NUM_NEST);
			if(tmp >= OOP_MAX_ANNEX_LEN)
				break;
			tmp	+= 1;
			pAnnex->annexObj[i].nLen	= (uint8)tmp;
			memcpy(pAnnex->annexObj[i].value,&pBuf[wRc],tmp);
			wRc	+= tmp;
		}
		if(i >= pAnnex->nNum)
			bRc	= TRUE;
		break;
	case TD21:
		pBuf[wRc++] = dt_array;
		if(pAnnex->nNum > OOP_MAX_ANNEX_LEN)
			pAnnex->nNum = OOP_MAX_ANNEX_LEN;
		pBuf[wRc++]	= (uint8)(pAnnex->nNum);
		for(i=0;i<pAnnex->nNum;i++)
		{
			pBuf[wRc++] = dt_structure;
			pBuf[wRc++] = 2;
			pBuf[wRc++] = dt_OAD;
                        dwTMMP  = pAnnex->annexObj[i].oad.value;
			wRc	+= gdw698buf_OAD(&pBuf[wRc],&dwTMMP,TD21);
			tmp	= (uint16)objGetDataLen((OBJ_DATA_TYPE)pAnnex->annexObj[i].value[0],&pAnnex->annexObj[i].value[1],MAX_NUM_NEST);
			if((uint8)(tmp-1) >= OOP_MAX_ANNEX_LEN)
				pBuf[wRc++] = 0;
			else
			{
				tmp	+= 1;
				memcpy(&pBuf[wRc],&pAnnex->annexObj[i].value[0],tmp);
				wRc	+= tmp;
			}
		}
		bRc	= TRUE;
		break;
	}
	if(!bRc)
		wRc	= 0;
	return wRc;
}

uint16 gdw698Buf_meter_cfg(uint8 *pBuf,OOP_METER_T *pcfg,TRANS_DIR td)
{
TSGDW698 *p=(TSGDW698*)GethGy();
uint16 offset=0,tmp,wTMMP;

	switch(td)
	{
	case TD12:
		if((pBuf[offset] != dt_structure) || (pBuf[offset+1] != 4))
			return 0;
		offset	+= 2;
		//序号
		if(pBuf[offset++] != dt_long_unsigned)
			return 0;
		offset	+= gdw698Buf_long_unsigned(&pBuf[offset],&wTMMP,TD12);
		pcfg->nIndex    = wTMMP;
		//基本信息
		tmp	= gdw698Buf_MP_basic(&pBuf[offset],&pcfg->basic,TD12);
		if(tmp == 0)
			return 0;
		if(p->byUsrType==MAR_ZHE_JIANG)
		{
			if((HIWORD(pcfg->basic.port.value)==0xF208) && (pcfg->nIndex==0))
				pcfg->nIndex = (uint16)(MAX_MP_NUM-1);
		}
		offset	+= tmp;
		//扩展信息
		tmp	= gdw698Buf_MP_Extended(&pBuf[offset],&pcfg->extend,TD12);
		if(tmp == 0)
			return 0;
		//附录信息
		offset	+= tmp;
		tmp	= gdw698Buf_MP_Annex(&pBuf[offset],&pcfg->annex,TD12);
		if(tmp == 0)
			return 0;
		offset	+= tmp;
		break;
	case TD21:
		pBuf[offset++] = dt_structure;
		pBuf[offset++] = 4;
		//序号
		pBuf[offset++] = dt_long_unsigned;
		if(p->byUsrType==MAR_ZHE_JIANG)
		{
			if((HIWORD(pcfg->basic.port.value)==0xF208) && (pcfg->nIndex==(MAX_MP_NUM-1)))
				pcfg->nIndex = 0;
		}
		wTMMP   = pcfg->nIndex;
		offset	+= gdw698Buf_long_unsigned(&pBuf[offset],&wTMMP,TD21);
		//基本信息
		offset	+= gdw698Buf_MP_basic(&pBuf[offset],&pcfg->basic,TD21);
		//扩展信息
		offset	+= gdw698Buf_MP_Extended(&pBuf[offset],&pcfg->extend,TD21);
		//附录信息
		offset	+= gdw698Buf_MP_Annex(&pBuf[offset],&pcfg->annex,TD21);
		break;
	}
	return offset;
}

static uint16 _get_cj_cfg(uint32 oadd,uint16 wOffset,uint8 *pData,uint16 wMaxBufLen,BOOL *bNext)
{
uint16 wLen=0,i,wOffset2=0,wNum=0,wNumOffset=1;
uint16 wMaxNum,wCfgLen,wTotalNum,wNum2=0,wRamTotalNum;
OOP_METER_T cfg;
OOP_METER_T *pCfg;
uint8 *pBuf=gdw698_malloc(1024);
uint32 dwNum,dwHandle=0xFFFFFFFF;
BOOL bRc;

	*bNext	= FALSE;
	if(NULL == pBuf)
		return 0;
	wTotalNum	= (uint16)gdw698_get_storage_num(0x60000200);
	wRamTotalNum= GetAllMeterSum();
	if(LLBYTE(oadd))
	{//召单个配置
		wMaxNum	= 1;
		wOffset	= LLBYTE(oadd)-1;
	}
	else
	{
		wMaxNum	= wTotalNum;
		if(wMaxNum >= wOffset)
			wMaxNum	-= wOffset;
		else
			wMaxNum	= 0;
		pData[wLen++]	= 1;
		wNumOffset		= wLen;
		wLen++;
	}
	wNum2	= 0;
	bRc	= StartRecRead_OAD(0x60000200,&dwNum,&dwHandle);
	for(i=1; (i<=MAX_MP_NUM)&&(wNum2<wTotalNum)&&bRc; i++)
	{
		if((wTotalNum == wRamTotalNum)&&(wTotalNum > 100))
		{
			pCfg = pGetParaMeter(i);
			if(pCfg==NULL)
				continue;
			if(pCfg->nIndex==0)
				continue;
			memcpy(&cfg,pCfg,sizeof(OOP_METER_T));				
		}
		else
		{
			uint16 wTmpLen=sizeof(OOP_METER_T);
			if(!RecRead_OAD(dwHandle,0x60000200,(uint8*)&cfg,&wTmpLen))
				break;				
		}
		wNum2++;
		if(cfg.nIndex == 0)
			continue;
		if(wOffset2 >= wOffset)
		{
			wCfgLen	= gdw698Buf_meter_cfg(pBuf,&cfg,TD21);
			if((wLen+wCfgLen) > wMaxBufLen)
			{
				*bNext	= TRUE;
				break;
			}
			memcpy(&pData[wLen],pBuf,wCfgLen);
			wLen	+= wCfgLen;
			wNum++;
			if((wNum >= wMaxNum)||LLBYTE(oadd))
				break;
			if(wNum >= 10)
			{
				*bNext	= TRUE;
				break;
			}
		}
		wOffset2++;
	}
	if(bRc)
		EndRecRead_OAD(dwHandle);
	if(LLBYTE(oadd) == 0)
		pData[wNumOffset]	= (uint8)wNum;
	gdw698_free(pBuf);

	return wLen;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _update_meter_cfg1
//	函数功能 : 更新电表基本配置信息
//	处理过程 :
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2017年7月25日
//	返 回 值 : DAR
//	参数说明 : uint8 *pBuf,
//				uint8 *pOutData,
//				uint16 *pwout_len
///////////////////////////////////////////////////////////////
DAR _update_meter_cfg1(uint8 *pBuf)
{
OOP_METER_T mpcfg={0};
uint16 offset=0,tmp,no;

	if((pBuf[offset] != dt_structure) || (pBuf[offset+1] != 2))
		return dar_object_unavailable;
	offset	+= 2;
	if(pBuf[offset++] != dt_long_unsigned)
		return dar_object_unavailable;
	//序号
	offset	+= gdw698Buf_long_unsigned(&pBuf[offset],&no,TD12);
	DB_Read_Normal(no, 0x60000200, &mpcfg,sizeof(OOP_METER_T));
	if(mpcfg.nIndex != no)
		return dar_object_unavailable;
	mpcfg.nIndex	= no;
	//基本信息
	tmp	= gdw698Buf_MP_basic(&pBuf[offset],&mpcfg.basic,TD12);
	if(tmp == 0)
		return dar_object_unavailable;
	offset	+= tmp;
	add_meter_cfg(&mpcfg);
	return dar_success;
}

DAR _update_meter_cfg2(uint8 *pBuf)
{
OOP_METER_T mpcfg={0};
uint16 offset=0,tmp,no;

	if((pBuf[offset] != dt_structure) || (pBuf[offset+1] != 3))
		return dar_object_unavailable;
	offset	+= 2;
	if(pBuf[offset++] != dt_long_unsigned)
		return dar_object_unavailable;
	//序号
	offset	+= gdw698Buf_long_unsigned(&pBuf[offset],&no,TD12);
	DB_Read_Normal(no, 0x60000200, &mpcfg,sizeof(OOP_METER_T));
	if(mpcfg.nIndex != no)
		return dar_object_unavailable;
	mpcfg.nIndex	= no;
	tmp	= gdw698Buf_MP_Extended(&pBuf[offset],&mpcfg.extend,TD12);
	if(tmp == 0)
		return dar_object_unavailable;
	offset	+= tmp;
	//附录信息
	tmp	= gdw698Buf_MP_Annex(&pBuf[offset],&mpcfg.annex,TD12);
	if(tmp == 0)
		return dar_object_unavailable;
	offset	+= tmp;
	add_meter_cfg(&mpcfg);
	return dar_success;
}

#if(VER_2022)
DAR _update_meter_cfg_Ex(uint8 *pBuf)
{
OOP_METER_T mpcfg={0};
uint16 offset=0,tmp,no,wTotalNum= (uint16)gdw698_get_storage_num(0x60000200),wNum=0;
TSA sa;

	if((pBuf[offset] != dt_structure) || (pBuf[offset+1] != 2))
		return dar_object_unavailable;
	offset	+= 2;
	if(pBuf[offset++] != dt_TSA)
		return dar_object_unavailable;
	offset	+= gdw698buf_TSA(&pBuf[offset],&sa,TD12,TRUE);
	for(no=1;(no<MAX_MP_NUM)&&(wNum<wTotalNum);no++)
	{
		if(DB_Read_Normal(no, 0x60000200, &mpcfg,sizeof(OOP_METER_T)))
		{
			wNum++;
			if( comp_TSA_addr(&sa,&mpcfg.basic.tsa) == 0 )
			{
				tmp	= gdw698Buf_MP_Annex(&pBuf[offset],&mpcfg.annex,TD12);
				if(tmp == 0)
					return dar_object_unavailable;
				offset	+= tmp;
				add_meter_cfg(&mpcfg);
				break;
			}
		}
	}
	return dar_success;
}
#endif

DAR _del_meter(uint8 *pBuf)
{
uint16 offset=0,no;

	if(pBuf[offset++] != dt_long_unsigned)
		return dar_object_unavailable;
	//序号
	offset	+= gdw698Buf_long_unsigned(&pBuf[offset],&no,TD12);
	if (del_meter_cfg(no))
		return dar_success;
	return dar_object_unavailable;
}

DAR _del_meter_bycfg1(uint8 *pBuf)
{
OOP_METER_T mpcfg={0};
OOP_METER_BASIC_T basiccfg={0};
uint16 offset=0,tmp,no,wNum=0,wTotalNum= (uint16)gdw698_get_storage_num(0x60000200);

	//基本信息
	tmp	= gdw698Buf_MP_basic(&pBuf[offset],&basiccfg,TD12);
	if(tmp == 0)
		return dar_object_unavailable;
	for(no=1;(no<=MAX_MP_NUM)&&(wNum<wTotalNum);no++)
	{
		if(DB_Read_Normal(no, 0x60000200, &mpcfg,sizeof(OOP_METER_T)))
		{
			wNum++;
			if(memcmp(&mpcfg.basic,&basiccfg,sizeof(OOP_METER_BASIC_T)) == 0)
				del_meter_cfg(no);
		}
	}
	return dar_success;
}

DAR _del_meter_byport(uint8 *pBuf)
{
OOP_METER_T mpcfg={0};
TSA sa;
OAD oadd;
uint32 dwTMMP;
uint16 offset=0,no,wNum=0,wTotalNum=(uint16)gdw698_get_storage_num(0x60000200);

	if((pBuf[offset] != dt_structure) || (pBuf[offset+1] != 2))
		return dar_object_unavailable;
	offset	+= 2;
	if(pBuf[offset++] != dt_TSA)
		return dar_object_unavailable;
	offset	+= gdw698buf_TSA(&pBuf[offset],&sa,TD12,TRUE);
	if(pBuf[offset++] != dt_OAD)
		return dar_object_unavailable;
	offset	+= gdw698buf_OAD(&pBuf[offset],&dwTMMP,TD12);
    oadd.value      = dwTMMP;
	for(no=1;(no<MAX_MP_NUM)&&(wNum<wTotalNum);no++)
	{
		if(DB_Read_Normal(no, 0x60000200, &mpcfg,sizeof(OOP_METER_T)))
		{
			wNum++;
			if((comp_TSA_addr(&sa,&mpcfg.basic.tsa) == 0)
				&& (oadd.value == mpcfg.basic.port.value))
				del_meter_cfg(no);
		}
	}
	return dar_success;
}


uint16 gdw698Buf_general_cjscheme(uint8 *pBuf,OOP_PLAN_NORMAL_T *pcjsch,TRANS_DIR td)
{
uint16 offset=0,i,wTMMP;
uint32 num;
BOOL bRc=FALSE;

	switch(td)
	{
	case TD12:
		memset(pcjsch,0,sizeof(OOP_PLAN_NORMAL_T));
		if((pBuf[offset] != dt_structure)||(pBuf[offset+1] != 6))
			break;
		offset	+= 2;
		//方案编号  unsigned，
		if(pBuf[offset++] != dt_unsigned)
			break;
		offset	+= gdw698Buf_unsigned(&pBuf[offset],&pcjsch->planID,TD12);
		//存储深度  long-unsigned，
		if(pBuf[offset++] != dt_long_unsigned)
			break;
		offset	+= gdw698Buf_long_unsigned(&pBuf[offset],&wTMMP,TD12);
		pcjsch->memDepth       = wTMMP;
		//采集方式  structure{采集类型  unsigned，  采集内容  Data}，
		if((pBuf[offset] != dt_structure)||(pBuf[offset+1] != 2))
			break;
		offset	+= 2;
		if(pBuf[offset++] != dt_unsigned)
			break;
		offset	+= gdw698Buf_unsigned(&pBuf[offset],&pcjsch->recdRow.choice,TD12);
		if((pcjsch->recdRow.choice > 4) && (pcjsch->recdRow.choice != 0xF0))
			break;
		switch(pcjsch->recdRow.choice)
		{
		case 0: //采集当前数据
		case 2: //按冻结时标采集
		case 0xF0: //点名采集
			offset	+= (uint16)objGetDataLen((OBJ_DATA_TYPE)pBuf[offset],&pBuf[offset+1],MAX_NUM_NEST)+1;
			break;
		case 1: //采集上第N次
			if(pBuf[offset++] != dt_unsigned)
				break;
			offset	+= gdw698Buf_unsigned(&pBuf[offset],&pcjsch->recdRow.num,TD12);
			break;
		case 3: //按时标间隔采集
			if(pBuf[offset++] != dt_TI)
				break;
			offset	+= gdw698buf_TI(&pBuf[offset],&pcjsch->recdRow.ti,TD12);
			break;
		case 4: //补抄
			if((pBuf[offset] != dt_structure) ||(pBuf[offset+1] != 2))
				break;
			offset += 2;
			if(pBuf[offset++] != dt_TI)
				break;
			offset	+= gdw698buf_TI(&pBuf[offset],&pcjsch->recdRow.rd.ti,TD12);
			if(pBuf[offset++] != dt_long_unsigned)
				break;
			offset	+= gdw698Buf_long_unsigned(&pBuf[offset],&wTMMP,TD12);
                        pcjsch->recdRow.rd.last   = wTMMP;
			break;
		}
		//记录列选择  array CSD，
		if(pBuf[offset++] != dt_array)
			break;
		offset	+= (uint16)gdw698Buf_Num(&pBuf[offset],&num,TD12);
		if (num > OOP_MAX_CSDS)
			num = OOP_MAX_CSDS;
		pcjsch->recdCol.num = (uint8)num;
		for(i=0;i<num;i++)
		{
			if(pBuf[offset++] != dt_CSD)
				break;
			wTMMP = (uint16)gdw698buf_CSD(&pBuf[offset],&pcjsch->recdCol.csd[i],TD12);
			if (wTMMP < 2)
			{//出错了
				break;
			}
			offset += wTMMP;
		}
		//电能表集合  MS，
		if(pBuf[offset++] != dt_MS)
			break;
		offset	+= (uint16)gdw698Buf_MSP(&pBuf[offset],&pcjsch->ms,TD12);
		//存储时标选择 enum
		if(pBuf[offset++] != dt_enum)
			break;
		pcjsch->tmFlag	= pBuf[offset++];
		if(pcjsch->tmFlag > 7)
			break;
		bRc	= TRUE;
		break;
	case TD21:
		pBuf[offset++] = dt_structure;
		pBuf[offset++] = 6;

		//方案编号  unsigned，
		pBuf[offset++] = dt_unsigned;
		offset	+= gdw698Buf_unsigned(&pBuf[offset],&pcjsch->planID,TD21);
		//存储深度  long-unsigned，
		pBuf[offset++] = dt_long_unsigned;
		wTMMP   = pcjsch->memDepth;
		offset	+= gdw698Buf_long_unsigned(&pBuf[offset],&wTMMP,TD21);
		//采集方式  structure{采集类型  unsigned，  采集内容  Data}，
		pBuf[offset++] = dt_structure;
		pBuf[offset++] = 2;
		pBuf[offset++] = dt_unsigned;
		offset	+= gdw698Buf_unsigned(&pBuf[offset],&pcjsch->recdRow.choice,TD21);
		switch(pcjsch->recdRow.choice)
		{
		case 0: //采集当前数据
		case 2: //按冻结时标采集
		case 0xF0:
			pBuf[offset++] = dt_null;
			break;
		case 1: //采集上第N次
			pBuf[offset++] = dt_unsigned;
			offset	+= gdw698Buf_unsigned(&pBuf[offset],&pcjsch->recdRow.num,TD21);
			break;
		case 3: //按时标间隔采集
			pBuf[offset++] = dt_TI;
			offset	+= gdw698buf_TI(&pBuf[offset],&pcjsch->recdRow.ti,TD21);
			break;
		case 4: //补抄
			pBuf[offset++] = dt_structure;
			pBuf[offset++] = 2;
			pBuf[offset++] = dt_TI;
			offset	+= gdw698buf_TI(&pBuf[offset],&pcjsch->recdRow.rd.ti,TD21);
			pBuf[offset++] = dt_long_unsigned;
			wTMMP   = pcjsch->recdRow.rd.last;
			offset	+= gdw698Buf_long_unsigned(&pBuf[offset],&wTMMP,TD21);
			break;
		}
		//记录列选择  array CSD，
		pBuf[offset++] = dt_array;
		num = pcjsch->recdCol.num;
		if(num > OOP_MAX_CSDS)
			num = OOP_MAX_CSDS;
		offset	+= (uint16)gdw698Buf_Num(&pBuf[offset],&num,TD21);
		for(i=0;i<num;i++)
		{
			pBuf[offset++] = dt_CSD;
			wTMMP = (uint16)gdw698buf_CSD(&pBuf[offset],&pcjsch->recdCol.csd[i],TD21);
			if (wTMMP < 2)
			{//出错了
				break;
			}
			offset += wTMMP;
		}
		//电能表集合  MS，
		pBuf[offset++] = dt_MS;
		offset	+= (uint16)gdw698Buf_MSP(&pBuf[offset],&pcjsch->ms,TD21);
		//存储时标选择 enum
		pBuf[offset++] = dt_enum;
		pBuf[offset++]	= pcjsch->tmFlag;
		bRc	= TRUE;
		break;
	}
	if(!bRc)
		offset	= 0;
	return offset;
}

DAR add_general_schemes(uint8 *pBuf)
{
uint16 offset=0,i;
uint32 num;
OOP_PLAN_NORMAL_T sch={0};
BOOL bRc=FALSE;

	if(pBuf[offset++] != dt_array)
		return dar_object_unavailable;
	offset	+= (uint16)gdw698Buf_Num(&pBuf[offset],&num,TD12);
	for(i=0;i<num;i++)
	{
		if(gdw698Buf_general_cjscheme(&pBuf[offset],&sch,TD12))
		{
			bRc = add_sch698_gen(&sch);
		}
		offset	+= (uint16)objGetDataLen((OBJ_DATA_TYPE)pBuf[offset],&pBuf[offset+1],MAX_NUM_NEST)+1;
	}
	if(bRc)
		return dar_success;
	else
		return dar_type_unmatched;
}

uint16 gdw698Buf_event_cjscheme(uint8 *pBuf,OOP_PLAN_EVENT_T *pcjsch,TRANS_DIR td)
{
uint16 offset=0,i,wTMMP;
uint32 num;
bool bRc=FALSE,bTMMP;

	switch(td)
	{
	case TD12:
		memset(pcjsch,0,sizeof(OOP_PLAN_EVENT_T));
		if((pBuf[offset] != dt_structure)||(pBuf[offset+1] != 5))
			break;
		offset	+= 2;
		//方案编号  unsigned，
		if(pBuf[offset++] != dt_unsigned)
			break;
		offset	+= gdw698Buf_unsigned(&pBuf[offset],&pcjsch->planID,TD12);
		//采集方式  structure{采集类型  unsigned，  采集内容  Data}，
		if((pBuf[offset] != dt_structure)||(pBuf[offset+1] != 2))
			break;
		offset	+= 2;
		if(pBuf[offset++] != dt_unsigned)
			break;
		offset	+= gdw698Buf_unsigned(&pBuf[offset],&pcjsch->nType,TD12);
		if(pcjsch->nType > 5)
			break;
		switch(pcjsch->nType)
		{
		case 0: //周期采集事件数据
		case 2: //根据通知采集指定事件数据
			if(pBuf[offset++] != dt_array)
				break;
			num	= pBuf[offset++];
			if (num > OOP_MAX_EVENT)
				num = OOP_MAX_EVENT;
			pcjsch->events.nNum	= num;
			for(i=0;i<num;i++)
			{
				if(pBuf[offset++] != dt_ROAD)
					break;
				offset	+= (uint16)gdw698buf_ROAD(&pBuf[offset], &pcjsch->events.cols[i], TD12);
			}
			break;
		case 3:
		case 1: //根据通知采集所有事件数据
			offset	+= (uint16)objGetDataLen((OBJ_DATA_TYPE)pBuf[offset],&pBuf[offset+1],MAX_NUM_NEST)+1;
			break;
		default:
			offset += 1;
			break;
		}
		//电能表集合  MS，
		if(pBuf[offset++] != dt_MS)
			break;
		offset	+= (uint16)gdw698Buf_MSP(&pBuf[offset],&pcjsch->ms,TD12);

		if(pBuf[offset++] != dt_boolean)
			break;
		offset	+= gdw698Buf_boolean(&pBuf[offset],&bTMMP,TD12);
		pcjsch->bReport = (uint8)bTMMP;
		//存储深度  long-unsigned，
		if(pBuf[offset++] != dt_long_unsigned)
			break;
		offset	+= gdw698Buf_long_unsigned(&pBuf[offset],&wTMMP,TD12);
		pcjsch->nDepth       = wTMMP;
		bRc	= TRUE;
		break;
	case TD21:
		pBuf[offset++] = dt_structure;
		pBuf[offset++] = 5;
		//方案编号  unsigned，
		pBuf[offset++] = dt_unsigned;
		offset	+= gdw698Buf_unsigned(&pBuf[offset],&pcjsch->planID,TD21);
		//采集方式  structure{采集类型  unsigned，  采集内容  Data}，
		pBuf[offset++] = dt_structure;
		pBuf[offset++] = 2;
		pBuf[offset++] = dt_unsigned;
		offset	+= gdw698Buf_unsigned(&pBuf[offset],&pcjsch->nType,TD21);
		switch(pcjsch->nType)
		{
		case 0: //周期采集事件数据
		case 2: //根据通知采集指定事件数据
			pBuf[offset++] = dt_array;
			num	= pcjsch->events.nNum;
			offset	+= (uint16)gdw698Buf_Num(&pBuf[offset],&num,TD21);
			for(i=0;i<num;i++)
			{
				pBuf[offset++] = dt_ROAD;
				offset	+= (uint16)gdw698buf_ROAD(&pBuf[offset], &pcjsch->events.cols[i], TD21);
			}
			break;
		default:
		case 3:
		case 1: //根据通知采集所有事件数据
			pBuf[offset++] = dt_null;
			break;
		}
		//电能表集合  MS，
		pBuf[offset++] = dt_MS;
		offset	+= (uint16)gdw698Buf_MSP(&pBuf[offset],&pcjsch->ms,TD21);
		pBuf[offset++] = dt_boolean;
                bTMMP   = pcjsch->bReport;
		offset	+= gdw698Buf_boolean(&pBuf[offset],&bTMMP,TD21);
		//存储深度  long-unsigned，
		pBuf[offset++] = dt_long_unsigned;
                wTMMP   = pcjsch->nDepth;
		offset	+= gdw698Buf_long_unsigned(&pBuf[offset],&wTMMP,TD21);
		bRc	= TRUE;
		break;
	}
	if(!bRc)
		offset	= 0;
	return offset;
}
uint16 gdw698Buf_trans_cjscheme(uint8 *pBuf,OOP_PLAN_TRANS_T *pcjsch,TRANS_DIR td)
{
uint16 offset=0,i,wTMMP,j;
uint32 num;
bool bRc=FALSE;
bool bTmp=FALSE;
	switch(td)
	{
	case TD12:
		memset(pcjsch,0,sizeof(OOP_PLAN_TRANS_T));
		if((pBuf[offset] != dt_structure)||(pBuf[offset+1] != 3))
			break;
		offset	+= 2;
		//方案编号  unsigned，
		if(pBuf[offset++] != dt_unsigned)
			break;
		offset	+= gdw698Buf_unsigned(&pBuf[offset],&pcjsch->planID,TD12);
		//方案内容集   array 方案内容，
		if((pBuf[offset++] != dt_array))
			break;
		offset	+= (uint16)gdw698Buf_Num(&pBuf[offset],&num,TD12);
		pcjsch->value.nNum = (uint8)num;
		for (i=0;i<pcjsch->value.nNum;i++)
		{
			if((pBuf[offset] != dt_structure)||(pBuf[offset+1] != 6))
				break;
			offset	+= 2;
			if(pBuf[offset++] != dt_long_unsigned)
				break;
			offset	+= gdw698Buf_long_unsigned(&pBuf[offset],&pcjsch->value.info[i].nIndex,TD12);
			if(pBuf[offset++] != dt_TSA)
				break;
			offset	+= gdw698buf_TSA(&pBuf[offset],&pcjsch->value.info[i].addr,TD12,TRUE);
			if(pBuf[offset++] != dt_long_unsigned)
				break;
			offset	+= gdw698Buf_long_unsigned(&pBuf[offset],&pcjsch->value.info[i].startid,TD12);
			if(pBuf[offset++] != dt_long_unsigned)
				break;
			offset	+= gdw698Buf_long_unsigned(&pBuf[offset],&pcjsch->value.info[i].endid,TD12);
			if((pBuf[offset] != dt_structure)||(pBuf[offset+1] != 4))
				break;
			offset	+= 2;
			if(pBuf[offset++] != dt_boolean)
				break;
			offset	+= gdw698Buf_boolean(&pBuf[offset],&bTmp,TD12);
			pcjsch->value.info[i].flag.bReport = bTmp;
			if(pBuf[offset++] != dt_long_unsigned)
				break;
			offset	+= gdw698Buf_long_unsigned(&pBuf[offset],&pcjsch->value.info[i].flag.nDelay,TD12);
			if(pBuf[offset++] != dt_enum)
				break;
			pcjsch->value.info[i].flag.nCompare = pBuf[offset++];
			if((pBuf[offset] != dt_structure)||(pBuf[offset+1] != 3))
				break;
			offset	+= 2;
			if(pBuf[offset++] != dt_unsigned)
				break;
			offset	+= gdw698Buf_unsigned(&pBuf[offset],&pcjsch->value.info[i].flag.cmpParm.flag,TD12);
			if(pBuf[offset++] != dt_long_unsigned)
				break;
			offset	+= gdw698Buf_long_unsigned(&pBuf[offset],&pcjsch->value.info[i].flag.cmpParm.start,TD12);
			if(pBuf[offset++] != dt_long_unsigned)
				break;
			offset	+= gdw698Buf_long_unsigned(&pBuf[offset],&pcjsch->value.info[i].flag.cmpParm.len,TD12);
			if((pBuf[offset++] != dt_array))
				break;
			offset	+= (uint16)gdw698Buf_Num(&pBuf[offset],&num,TD12);
			pcjsch->value.info[i].cmd.nNum = (uint8)num;
			for(j=0;j<pcjsch->value.info[i].cmd.nNum;j++)
			{
				if((pBuf[offset] != dt_structure)||(pBuf[offset+1] != 2))
					break;
				offset	+= 2;
				if(pBuf[offset++] != dt_unsigned)
					break;
				offset	+= gdw698Buf_unsigned(&pBuf[offset],&pcjsch->value.info[i].cmd.value[j].nIndex,TD12);
				if(pBuf[offset++] != dt_octet_str)
					break;
				offset	+= (uint16)gdw698Buf_Num(&pBuf[offset],&num,TD12);
				pcjsch->value.info[i].cmd.value[j].data.nNum = num;
				memcpy(pcjsch->value.info[i].cmd.value[j].data.value,&pBuf[offset],num);
				offset += (uint16)num;
			}
		}
		if(pBuf[offset++] != dt_long_unsigned)//存储深度  long-unsigned，
			break;
		offset	+= gdw698Buf_long_unsigned(&pBuf[offset],&wTMMP,TD12);
		pcjsch->nSaveCount       = wTMMP;
		bRc	= TRUE;
		break;
	case TD21:
		pBuf[offset++] = dt_structure;
		pBuf[offset++] = 3;
		//方案编号  unsigned，
		pBuf[offset++] = dt_unsigned;
		offset	+= gdw698Buf_unsigned(&pBuf[offset],&pcjsch->planID,TD21);
		pBuf[offset++] = dt_array;
		pBuf[offset++] = pcjsch->value.nNum;
		//offset	+= gdw698Buf_Num(&,&,TD21);
		for (i=0;i<pcjsch->value.nNum;i++)
		{
			pBuf[offset++] = dt_structure;
			pBuf[offset++] = 6;
			pBuf[offset++] = dt_long_unsigned;
			offset	+= gdw698Buf_long_unsigned(&pBuf[offset],&pcjsch->value.info[i].nIndex,TD21);
			pBuf[offset++] = dt_TSA;
			offset	+= gdw698buf_TSA(&pBuf[offset],&pcjsch->value.info[i].addr,TD21,TRUE);
			pBuf[offset++] = dt_long_unsigned;
			offset	+= gdw698Buf_long_unsigned(&pBuf[offset],&pcjsch->value.info[i].startid,TD21);
			pBuf[offset++] = dt_long_unsigned;
			offset	+= gdw698Buf_long_unsigned(&pBuf[offset],&pcjsch->value.info[i].endid,TD21);
			pBuf[offset++] = dt_structure;
			pBuf[offset++] = 4;
			pBuf[offset++] = dt_boolean;
			bTmp = (bool)pcjsch->value.info[i].flag.bReport;
			offset	+= gdw698Buf_boolean(&pBuf[offset],&bTmp,TD21);
			pBuf[offset++] = dt_long_unsigned;
			offset	+= gdw698Buf_long_unsigned(&pBuf[offset],&pcjsch->value.info[i].flag.nDelay,TD21);
			pBuf[offset++] = dt_enum;
			pBuf[offset++] = pcjsch->value.info[i].flag.nCompare;
			pBuf[offset++] = dt_structure;
			pBuf[offset++] = 3;
			pBuf[offset++] = dt_unsigned;
			offset	+= gdw698Buf_unsigned(&pBuf[offset],&pcjsch->value.info[i].flag.cmpParm.flag,TD21);
			pBuf[offset++] = dt_long_unsigned;
			offset	+= gdw698Buf_long_unsigned(&pBuf[offset],&pcjsch->value.info[i].flag.cmpParm.start,TD21);
			pBuf[offset++] = dt_long_unsigned;
			offset	+= gdw698Buf_long_unsigned(&pBuf[offset],&pcjsch->value.info[i].flag.cmpParm.len,TD21);
			pBuf[offset++] = dt_array;
			pBuf[offset++] = pcjsch->value.info[i].cmd.nNum;
			for(j=0;j<pcjsch->value.info[i].cmd.nNum;j++)
			{
				pBuf[offset++] = dt_structure;
				pBuf[offset++] = 2;
				pBuf[offset++] = dt_unsigned;
				offset	+= gdw698Buf_unsigned(&pBuf[offset],&pcjsch->value.info[i].cmd.value[j].nIndex,TD21);
				pBuf[offset++] = dt_octet_str;
				num = pcjsch->value.info[i].cmd.value[j].data.nNum;
				offset	+= (uint16)gdw698Buf_Num(&pBuf[offset],&num,TD21);
				memcpy(&pBuf[offset],pcjsch->value.info[i].cmd.value[j].data.value,num);
				offset += (uint16)num;
			}
		}
		pBuf[offset++] = dt_long_unsigned;
		wTMMP          = pcjsch->nSaveCount;
		offset	+= gdw698Buf_long_unsigned(&pBuf[offset],&wTMMP,TD21);
		bRc	= TRUE;
		break;
	}
	if(!bRc)
		offset	= 0;
	return offset;
}
uint16 gdw698Buf_Report_scheme(uint8 *pBuf,OOP_PLAN_REPORT_T *pcjsch,TRANS_DIR td)
{
uint32 dwTMMP;
uint32 offset=0,i,num;
BOOL bRc=FALSE;

	switch(td)
	{
	case TD12:
		memset(pcjsch,0,sizeof(OOP_PLAN_REPORT_T));
		if((pBuf[offset] != dt_structure)||(pBuf[offset+1] != 5))
			break;
		offset	+= 2;
		//方案编号  unsigned，
		if(pBuf[offset++] != dt_unsigned)
			break;
		offset	+= gdw698Buf_unsigned(&pBuf[offset],&pcjsch->planID,TD12);
		if(pBuf[offset++] != dt_array)
			break;
		//上报通道          array OAD，
		offset	+= (uint16)gdw698Buf_Num(&pBuf[offset],&num,TD12);
		if(num > OOP_MAX_MODULE_CHANNEL)
			num = OOP_MAX_MODULE_CHANNEL;
		pcjsch->channel.nNum = num;
		for(i=0;i<num;i++)
		{
			if(pBuf[offset++] != dt_OAD)
				break;
			offset	+= gdw698buf_OAD(&pBuf[offset],&dwTMMP,TD12);
			pcjsch->channel.oad[i].value = dwTMMP;
		}
		if(i < num)
			break;
		//上报响应超时时间  TI，
		if(pBuf[offset++] != dt_TI)
			break;
		offset	+= gdw698buf_TI(&pBuf[offset],&pcjsch->timeout,TD12);
		//最大上报次数      unsigned，
		if(pBuf[offset++] != dt_unsigned)
			break;
		offset	+= gdw698Buf_unsigned(&pBuf[offset],&pcjsch->retry,TD12);

		//上报内容          strcuture
		if((pBuf[offset] != dt_structure)||(pBuf[offset+1] != 2))
			break;
		offset	+= 2;
		if(pBuf[offset++] != dt_unsigned)
			break;
		offset	+= gdw698Buf_unsigned(&pBuf[offset],&pcjsch->data.choice,TD12);
		if (pcjsch->data.choice == 0)
		{//OAD
			if(pBuf[offset++] != dt_OAD)
				break;
			offset	+= gdw698buf_OAD(&pBuf[offset],&pcjsch->data.oad.value,TD12);
		}
		else if (pcjsch->data.choice == 1)
		{//RECORD
			if(pBuf[offset++] != dt_structure)
				break;
			if(pBuf[offset++] != 3)
				break;
			if(pBuf[offset++] != dt_OAD)
				break;
			offset	+= gdw698buf_OAD(&pBuf[offset],&pcjsch->data.record.oad.value,TD12);
			if(pBuf[offset++] != dt_RCSD)
				break;
			offset	+= (uint16)gdw698buf_PCSD(&pBuf[offset],&pcjsch->data.record.tRCSD,TD12);
			if(pBuf[offset++] != dt_RSD)
				break;
			offset	+= (uint16)gdw698buf_PRSD(&pBuf[offset],&pcjsch->data.record.tRSD,TD12);
		}
		bRc	= TRUE;
		break;
	case TD21:
		pBuf[offset++] = dt_structure;
		pBuf[offset++] = 5;
		//方案编号  unsigned，
		pBuf[offset++] = dt_unsigned;
		offset	+= gdw698Buf_unsigned(&pBuf[offset],&pcjsch->planID,TD21);
		pBuf[offset++] = dt_array;
		if(pcjsch->channel.nNum > 3)
			pcjsch->channel.nNum	= 3;
		num	= pcjsch->channel.nNum;
		offset	+= (uint16)gdw698Buf_Num(&pBuf[offset],&num,TD21);
		for(i=0;i<num;i++)
		{
			pBuf[offset++] = dt_OAD;
			dwTMMP	= pcjsch->channel.oad[i].value;
			offset	+= gdw698buf_OAD(&pBuf[offset],&dwTMMP,TD21);
		}
		//上报响应超时时间  TI，
		pBuf[offset++] = dt_TI;
		offset	+= gdw698buf_TI(&pBuf[offset],&pcjsch->timeout,TD21);
		//最大上报次数      unsigned，
		pBuf[offset++] = dt_unsigned;
		offset	+= gdw698Buf_unsigned(&pBuf[offset],&pcjsch->retry,TD21);
		//上报内容          strcuture
		pBuf[offset++] = dt_structure;
		pBuf[offset++] = 2;
		pBuf[offset++] = dt_unsigned;
		offset	+= gdw698Buf_unsigned(&pBuf[offset],&pcjsch->data.choice,TD21);
		if (pcjsch->data.choice == 0)
		{//OAD
			pBuf[offset++] = dt_OAD;
			offset	+= gdw698buf_OAD(&pBuf[offset],&pcjsch->data.oad.value,TD21);
		}
		else if (pcjsch->data.choice == 1)
		{//RECORD
			pBuf[offset++] = dt_structure;
			pBuf[offset++] = 3;
			pBuf[offset++] = dt_OAD;
			offset	+= gdw698buf_OAD(&pBuf[offset],&pcjsch->data.record.oad.value,TD21);
			pBuf[offset++] = dt_RCSD;
			num = pcjsch->data.record.tRCSD.nNum;
			if (num > OOP_MAX_CSDS)
				num = OOP_MAX_CSDS;
			offset	+= (uint16)gdw698Buf_Num(&pBuf[offset],&num,TD21);
			for(i=0;i<num;i++)
			{
				offset	+= (uint16)gdw698buf_CSD(&pBuf[offset],&pcjsch->data.record.tRCSD.cols[i],TD21);
			}
			pBuf[offset++] = dt_RSD;
			offset	+= (uint16)gdw698buf_PRSD(&pBuf[offset],&pcjsch->data.record.tRSD,TD21);
		}
		bRc	= TRUE;
		break;
	}
	if(!bRc)
		offset	= 0;
	return (uint16)offset;
}

static uint16 _get_scheme(uint32 oadd,uint16 wOffset,uint8 *pData,uint16 wMaxBufLen,BOOL *bNext)
{
uint16 wLen=0,i,wOffset2=0,wNum=0,wNumOffset=1;
uint16 wMaxNum=0,wCfgLen;
uint8 *pBuf=gdw698_malloc(4096);
TSGDW698 *p=(TSGDW698*)GethGy();

	*bNext	= FALSE;
	if(HIWORD(oadd) == 0x6014)
		wMaxNum	= get_scheme_num(TT_DATA_CJ);
	else if(HIWORD(oadd) == 0x6016)
		wMaxNum	= get_scheme_num(TT_EVENT_CJ);
	else if(HIWORD(oadd) == 0x6018)
		wMaxNum	= get_scheme_num(TT_TRANS_CJ);
	else if(HIWORD(oadd) == 0x601C)
		wMaxNum	= get_scheme_num(TT_REPORT);
	else if(HIWORD(oadd) == 0x601E)
		wMaxNum	= get_scheme_num(TT_TRANS_METER);
	if(NULL == pBuf)
		return 0;
	if(LLBYTE(oadd))
	{//召单个配置
		wMaxNum	= 1;
		wOffset	= LLBYTE(oadd)-1;
	}
	else
	{
		if(wMaxNum >= wOffset)
			wMaxNum	-= wOffset;
		else
			wMaxNum	= 0;
		pData[wLen++]	= dt_array;
		wNumOffset	= wLen;
		wLen++;
	}

	for(i=1;i<256;i++)
	{
		uint16 wDefaultNum = 10;
		wCfgLen	= 0;
		if(HIWORD(oadd) == 0x6014)
		{
			OOP_PLAN_NORMAL_T cfg={0};
			if(!DB_Read_Normal((uint8)i, 0x60140200, &cfg, sizeof(OOP_PLAN_NORMAL_T)))
				continue;
			wCfgLen	= gdw698Buf_general_cjscheme(pBuf,&cfg,TD21);
		}
		else if(HIWORD(oadd) == 0x6016)
		{
			OOP_PLAN_EVENT_T cfg={0};
			if(!DB_Read_Normal((uint8)i, 0x60160200, &cfg, sizeof(OOP_PLAN_EVENT_T)))
				continue;
			wCfgLen	= gdw698Buf_event_cjscheme(pBuf,&cfg,TD21);
		}
		else if(HIWORD(oadd) == 0x6018)
		{
			OOP_PLAN_TRANS_T cfg={0};
			if(!DB_Read_Normal((uint8)i, 0x60180200, &cfg, sizeof(OOP_PLAN_TRANS_T)))
				continue;
			wCfgLen	= gdw698Buf_trans_cjscheme(pBuf,&cfg,TD21);
		}
		else if(HIWORD(oadd) == 0x601C)
		{
			OOP_PLAN_REPORT_T cfg={0};
			if(!DB_Read_Normal((uint8)i, 0x601C0200, &cfg, sizeof(OOP_PLAN_REPORT_T)))
				continue;
			if(cfg.planID==0)
				continue;
			wCfgLen	= gdw698Buf_Report_scheme(pBuf,&cfg,TD21);
		}
		else if(HIWORD(oadd) == 0x601E)
		{
		#if(VER_2022)
			OOP_PLAN_ENCRYPT_T cfg={0};
			if(!DB_Read_Normal(i,0x601E0200,&cfg,sizeof(OOP_PLAN_ENCRYPT_T)))
				continue;
		#else
			OOP_PLAN_METER_SEC_T cfg={0};
			if(!DB_Read_Normal(i,0x601E0200,&cfg,sizeof(OOP_PLAN_METER_SEC_T)))
				continue;
		#endif
			wCfgLen	= (uint16)gdw698Buf_meter_secrect(pBuf,&cfg,TD21);
		}
		else continue;
		if(wOffset2 < wOffset)
		{
			wOffset2++;
			continue;
		}
		if((wLen+wCfgLen) > wMaxBufLen)
		{
			*bNext	= TRUE;
			break;
		}
		memcpy(&pData[wLen],pBuf,wCfgLen);
		wLen	+= wCfgLen;
		wNum++;
		if((wNum >= wMaxNum)||LLBYTE(oadd))
			break;
		if(p->byUsrType == MAR_HEI_LONG_JIANG)
			wDefaultNum = 18;		// 黑龙江需要15个 
		if(wNum >= wDefaultNum)
		{
			*bNext	= TRUE;
			break;
		}
	}
	if(LLBYTE(oadd)==0)
		pData[wNumOffset]	= (uint8)wNum;
	gdw698_free(pBuf);
	return wLen;
}

uint16 gdw698Buf_TaskRunInfo(uint8 *pData,uint8 byTaskNo,TTask698RunInfo *pRunInfo)
{
uint16 wLen=0;

	pData[wLen++]	= dt_structure;
	pData[wLen++]	= 8;
	pData[wLen++]	= dt_unsigned;
	wLen	+= gdw698Buf_unsigned(&pData[wLen],&byTaskNo,TD21);
	pData[wLen++]	= dt_enum;
	pData[wLen++]	= pRunInfo->taskState;

	pData[wLen++]	= dt_datetime_s;
	wLen	+= gdw698buf_DATETIME_S(&pData[wLen],&pRunInfo->startTime,TD21);

	if(pRunInfo->endTime.year==0 || pRunInfo->endTime.month==0)
		pData[wLen++]	= dt_null;
	else
	{
		pData[wLen++]	= dt_datetime_s;
		wLen	+= gdw698buf_DATETIME_S(&pData[wLen],&pRunInfo->endTime,TD21);
	}
	pData[wLen++]	= dt_long_unsigned;
	wLen	+= gdw698Buf_long_unsigned(&pData[wLen],&pRunInfo->sum,TD21);
	pData[wLen++]	= dt_long_unsigned;
	wLen	+= gdw698Buf_long_unsigned(&pData[wLen],&pRunInfo->success,TD21);
	pData[wLen++]	= dt_long_unsigned;
	wLen	+= gdw698Buf_long_unsigned(&pData[wLen],&pRunInfo->send,TD21);
	pData[wLen++]	= dt_long_unsigned;
	wLen	+= gdw698Buf_long_unsigned(&pData[wLen],&pRunInfo->receive,TD21);
	return wLen;
}

static uint16 _get_cj_info(uint32 oadd,uint16 wOffset,uint8 *pData,uint16 wMaxBufLen,BOOL *bNext)
{
uint16 wLen=0;
uint16 i;
uint8 byTaskNum=0;
OOP_TASK_T *pCfg;
TTask698RunInfo RunInfo;

	pData[wLen++]	= dt_array;
	pData[wLen++]	= byTaskNum;
	memset(&RunInfo,0,sizeof(TTask698RunInfo));
	for(i=1;i<=MAX_698TASK_NUM;i++)
	{
		pCfg	= pGet698NoTaskCfg((uint8)i);
		if(pCfg == NULL)
			continue;
		if((pCfg->planType != TT_DATA_CJ)
			&& (pCfg->planType != TT_EVENT_CJ))
		{
			continue;
		}
		byTaskNum++;
		if(!sys_GetTaskRunInfo((uint8)i,pCfg,&RunInfo))
		{
			memset(&RunInfo,0,sizeof(TTask698RunInfo));
		}
		wLen	+= gdw698Buf_TaskRunInfo(&pData[wLen],(uint8)i,&RunInfo);
	}
	pData[1]	= byTaskNum;
	return wLen;
}
static uint16 _get_search_Meter_Result(uint32 oadd,uint16 wOffset,uint8 *pData,uint16 wMaxBufLen,BOOL *bNext)
{
uint16 wLen=0,wOffset2=0,wNum2=0,wNumOffset=1;
uint32 i,wNum=0,wMaxNum = gdw698_get_storage_num(0x60020200);
OOP_SEARCHMET_RES_T  tNewMeter;

	*bNext	= FALSE;
	if(LLBYTE(oadd))
	{//召单个配置
	//	wMaxNum	= 1;
		wOffset	= LLBYTE(oadd)-1;
	}
	else
	{
		if (wMaxNum < wOffset)
			wMaxNum = 0;
		pData[wLen++]	= 1;
		wNumOffset		= wLen;
		wLen++;
	}
	for(i=1;(i<=MAX_MP_NUM)&&(wNum2<wMaxNum);i++)
	{
		if(DB_Read_Normal((uint16)(i),0x60020200,&tNewMeter,sizeof(OOP_SEARCHMET_RES_T)))
		{
			wNum2++;
			if(wOffset2 >= wOffset)
			{
				pData[wLen++]   = dt_structure;
				pData[wLen++]   = 7;
				pData[wLen++]   = dt_TSA;
				wLen	+= gdw698buf_TSA(&pData[wLen],&tNewMeter.commAdd,TD21,TRUE);
				if(tNewMeter.collAdd.len)
				{
					pData[wLen++]   = dt_TSA;
					wLen	+= gdw698buf_TSA(&pData[wLen],&tNewMeter.collAdd,TD21,TRUE);
				}
				else
					pData[wLen++]   = dt_null;
				pData[wLen++]   = dt_enum;
				pData[wLen++]   = tNewMeter.proto;
				pData[wLen++]   = dt_enum;
				pData[wLen++]   = tNewMeter.phase;
				pData[wLen++]   = dt_unsigned;
				pData[wLen++]   = tNewMeter.quality;
				pData[wLen++]   = dt_datetime_s;
				wLen += gdw698buf_DATETIME_S(&pData[wLen],&tNewMeter.serchTime,TD21);
// 				Sec2Time(tNewMeter.dwSearchTime,&tTime);
// 				DATETIME_S_Time(&dTime,&tTime,TD21);
// 				wLen	+= gdw698buf_DATETIME_S(&pData[wLen],&dTime,TD21);
				pData[wLen++]   = dt_array;
				pData[wLen++]   = 0;
				if(wLen > wMaxBufLen)
				{
					*bNext	= TRUE;
					break;
				}
				wNum++;
				if((wNum >= wMaxNum)||LLBYTE(oadd))
					break;
				if(wNum >= 32)
				{
					*bNext	= TRUE;
					break;
				}
			}
			wOffset2++;
		}
	}
	if(LLBYTE(oadd) == 0)
		pData[wNumOffset]	= (uint8)wNum;

	return wLen;
}

static uint16 _get_area_result(uint32 oadd,uint16 wOffset,uint8 *pData,uint16 wMaxBufLen,BOOL *bNext)
{
uint16 wLen=0,i,wOffset2=0,wNum=0,wNumOffset=1;
uint32 wNum2=0,wMaxNum = gdw698_get_storage_num(0x60020500);
uint8 *pBuf=gdw698_malloc(1024);
OOP_ACROSSAREA_RES_T  tAreaInfo;

	*bNext	= FALSE;

	if(NULL == pBuf)
		return 0;

	if(LLBYTE(oadd))//召单个配置
	{
		wMaxNum	= 1;
		wOffset	= (uint16)(LLBYTE(oadd)-1);
	}
	else
	{
		if(wMaxNum >= wOffset)
			wMaxNum	-= wOffset;
		else
			wMaxNum	= 0;
		pData[wLen++] = 1;
		wNumOffset = wLen;
		wLen++;
	}

	for(i=1;(i<MAX_MP_NUM) && (wNum2<wMaxNum);i++)
	{
		if(DB_Read_Normal(i,0x60020500,&tAreaInfo,sizeof(OOP_ACROSSAREA_RES_T)))
		{
			wNum2++;
			if(wOffset2 >= wOffset)
			{
				pData[wLen++]   = dt_structure;
				pData[wLen++]   = 3;

				pData[wLen++]   = dt_TSA;
				wLen	+= gdw698buf_TSA(&pData[wLen],&tAreaInfo.commAdd,TD21,TRUE);

				pData[wLen++]   = dt_TSA;
				wLen	+= gdw698buf_TSA(&pData[wLen],&tAreaInfo.netAdd,TD21,TRUE);

				pData[wLen++]   = dt_datetime_s;
				gdw698buf_DATETIME_S(&pData[wLen],&tAreaInfo.change,TD21);
				wLen += 7;
				if(wLen > wMaxBufLen)
				{
					*bNext	= TRUE;
					break;
				}
				wNum++;
				if((wNum >= wMaxNum)||LLBYTE(oadd))
					break;
				if(wNum >= 10)
				{
					*bNext	= TRUE;
					break;
				}
			}
			wOffset2++;
		}
	}
	if(LLBYTE(oadd) == 0)
		pData[wNumOffset]	= (uint8)wNum;
	gdw698_free(pBuf);
	return wLen;
}
uint16 gdw698Buf_CJStatusInfo(uint8 *pData,uint16 wNo,OOP_ACQ_RLUESTATE_T *pStatusInfo)
{
uint16 wLen=0;

	pData[wLen++]	= dt_structure;
	pData[wLen++]	= 8;
	pData[wLen++]	= dt_TSA;
	wLen	+= gdw698buf_TSA(&pData[wLen],&pStatusInfo->add,TD21,TRUE);
	pData[wLen++]	= dt_unsigned;
	pData[wLen++]	= pStatusInfo->relayLevel;
	if(pStatusInfo->relayLevel==0)
	{
		pData[wLen++]	= dt_TSA;pData[wLen++]	= 2;pData[wLen++]	= 0;pData[wLen++]	= 0;
	}
	else
	{
		pData[wLen++]	= dt_TSA;
		wLen	+= gdw698buf_TSA(&pData[wLen],&pStatusInfo->relayAdd,TD21,TRUE);
	}
    pData[wLen++]	= dt_OAD;
	wLen	+= gdw698buf_OAD(&pData[wLen],&pStatusInfo->port.value,TD21);
	pData[wLen++]	= dt_datetime_s;
	//memcpy(&pData[wLen],&pStatusInfo->time,7);
	wLen += gdw698buf_DATETIME_S(&pData[wLen],&pStatusInfo->time,TD21);
	pData[wLen++]	= dt_unsigned;
	pData[wLen++]	= pStatusInfo->failTimes;
	pData[wLen++]	= dt_enum;
	pData[wLen++]	= pStatusInfo->phase;
	pData[wLen++]	= dt_enum;
	pData[wLen++]	= pStatusInfo->phaseSeq;
	return wLen;
}

#if(VER_2022)
uint16 gdw698Buf_EncryStatusInfo(uint8 *pData,uint16 wNo,OOP_ENCRYPTRES_T *pStatusInfo)
{
uint16 wLen=0,i;
uint32 num=0;

	pData[wLen++]	= dt_structure;
	pData[wLen++]	= 4;
	pData[wLen++]	= dt_unsigned;
	wLen	+= gdw698Buf_unsigned(&pData[wLen],&pStatusInfo->planID,TD21);
	pData[wLen++]	= dt_unsigned;
	pData[wLen++]	= pStatusInfo->planType;
	pData[wLen++]	= dt_long_unsigned;
	wLen	+= gdw698Buf_long_unsigned(&pData[wLen],&pStatusInfo->nMetTotal,TD21);
	pData[wLen++]	= dt_array;
	num = pStatusInfo->ms.nNum;
	wLen	+= (uint16)gdw698Buf_Num(&pData[wLen],&num,TD21);
	for(i=0;i<num;i++)
	{
		pData[wLen++]	= dt_octet_str;
		pData[wLen++]   = 6;
		memcpy(&pData[wLen],pStatusInfo->ms.addr[i].nValue,6);
		wLen += 6;
	}
	return wLen;
}

static uint16 _get_meterSecResult(uint32 oadd,uint16 wOffset,uint8 *pData,uint16 wMaxBufLen,BOOL *bNext)
{
uint16 wI,wNumOffset,wLen=0;
uint16 wNum=0,wOffset2=0;
OOP_ENCRYPTRES_T statusInfo;
OOP_PLAN_ENCRYPT_T cfg={0};

    *bNext = FALSE;
	if(LLBYTE(oadd))
	{//召单个配置
		wOffset	= LLBYTE(oadd)-1;
	}
	else
	{
		pData[wLen++]	= dt_array;
		wNumOffset      = wLen;
		pData[wLen++]	= (uint8)wNum;
	}
	for(wI=1; wI<=255; wI++)
	{		
		if(!DB_Read_Normal(wI,0x601E0200,&cfg,sizeof(OOP_PLAN_ENCRYPT_T)))
			continue;
		if(!DB_Read_Normal(wI,0x60200200,&statusInfo,sizeof(OOP_ENCRYPTRES_T)))
			continue;
		if(wOffset2 >= wOffset)
		{
			wLen	+= gdw698Buf_EncryStatusInfo(&pData[wLen],wI,&statusInfo);
			wNum++;
			if((wLen + 100) > wMaxBufLen)
			{
				*bNext	= TRUE;
				break;
			}
			if(LLBYTE(oadd))
				break;
			if(wNum >= 45)
			{
				*bNext	= TRUE;
				break;
			}
		}
		wOffset2++;
	}
	if(LLBYTE(oadd) == 0)
		pData[wNumOffset] = (uint8)(wNum);
	return wLen;
}
#endif
static uint16 _get_cj_status_info(uint32 oadd,uint16 wOffset,uint8 *pData,uint16 wMaxBufLen,BOOL *bNext)
{
uint16 wI,wNumOffset,wLen=0;
uint16 wNum=0,wOffset2=0;
//uint32 wMaxNum = gdw698_get_storage_num(0x60320200);
OOP_ACQ_RLUESTATE_T statusInfo;

    *bNext = FALSE;
	if(LLBYTE(oadd))
	{//召单个配置
		wOffset	= LLBYTE(oadd)-1;
	}
	else
	{
		pData[wLen++]	= dt_array;
		wNumOffset      = wLen;
		pData[wLen++]	= (uint8)wNum;
	}
	for(wI=1; wI<=MAX_MP_NUM; wI++)
	{
		if(!MP_IsValid(wI))
			continue;
		if(!DB_Read_Normal(wI,0x60320200,&statusInfo,sizeof(OOP_ACQ_RLUESTATE_T)))
			continue;
        if(!Addr_IsValid(&statusInfo.add))
            continue;
		if(wOffset2 >= wOffset)
		{
			wLen	+= gdw698Buf_CJStatusInfo(&pData[wLen],wI,&statusInfo);
			wNum++;
			if((wLen + 100) > wMaxBufLen)
			{
				*bNext	= TRUE;
				break;
			}
			if(LLBYTE(oadd))
				break;
			if(wNum >= 45)
			{
				*bNext	= TRUE;
				break;
			}
		}
		wOffset2++;
	}
	if(LLBYTE(oadd) == 0)
		pData[wNumOffset] = (uint8)(wNum);
	return wLen;
}

static uint16 _get_container_info(uint8* pData)
{
uint16 wLen = 0;
OOP_CONTAINER_LIST_T conList = { 0 };

	if(iotManager_GetContainer(NULL, &conList))
	{
		uint8 i;
		pData[wLen++] = dt_array;
		pData[wLen++] = LLBYTE(conList.nNum);
		for(i = 0; (i < conList.nNum) && (i < OOP_MAX_CONTAINER); i++)
		{
			pData[wLen++] = dt_structure;
			pData[wLen++] = 0x0C;
			pData[wLen++] = dt_visible_string;
			wLen += gdw698Buf_Num(pData + wLen, (uint32*)&(conList.container[i].id.nNum), TD21);
			memcpy(pData + wLen, conList.container[i].id.value, conList.container[i].id.nNum);
			wLen += conList.container[i].id.nNum;
			pData[wLen++] = dt_visible_string;
			wLen += gdw698Buf_Num(pData + wLen, (uint32*)&(conList.container[i].name.nNum), TD21);
			memcpy(pData + wLen, conList.container[i].name.value, conList.container[i].name.nNum);
			wLen += conList.container[i].name.nNum;
			pData[wLen++] = dt_visible_string;
			wLen += gdw698Buf_Num(pData + wLen, (uint32*)&(conList.container[i].state.nNum), TD21);
			memcpy(pData + wLen, conList.container[i].state.value, conList.container[i].state.nNum);
			wLen += conList.container[i].state.nNum;
			pData[wLen++] = dt_long_unsigned;
			wLen += gdw698buf_WORD(pData + wLen, &(conList.container[i].nCpuUsage), TD21);
			pData[wLen++] = dt_long_unsigned;
			wLen += gdw698buf_WORD(pData + wLen, &(conList.container[i].nRamUsage), TD21);
			pData[wLen++] = dt_long_unsigned;
			wLen += gdw698buf_WORD(pData + wLen, &(conList.container[i].nMemUsage), TD21);
			pData[wLen++] = dt_octet_str;
			wLen += gdw698Buf_Num(pData + wLen, (uint32*)&(conList.container[i].ip.nNum), TD21);
			memcpy(pData + wLen, conList.container[i].ip.value, conList.container[i].ip.nNum);
			wLen += conList.container[i].ip.nNum;
			pData[wLen++] = dt_visible_string;
			wLen += gdw698Buf_Num(pData + wLen, (uint32*)&(conList.container[i].image.nNum), TD21);
			memcpy(pData + wLen, conList.container[i].image.value, conList.container[i].image.nNum);
			wLen += conList.container[i].image.nNum;
			pData[wLen++] = dt_datetime_s;
			wLen += gdw698buf_DATETIME_S(pData + wLen, &(conList.container[i].dtCreate), TD21);
			pData[wLen++] = dt_datetime_s;
			wLen += gdw698buf_DATETIME_S(pData + wLen, &(conList.container[i].dtStart), TD21);
			pData[wLen++] = dt_double_long_unsigned;
			wLen += gdw698buf_DWORD(pData + wLen, &(conList.container[i].nRunTime), TD21);
			pData[wLen++] = dt_structure;
			pData[wLen++] = 0x0A;
			pData[wLen++] = dt_unsigned;
			pData[wLen++] = conList.container[i].nCpu;
			pData[wLen++] = dt_long_unsigned;
			wLen += gdw698buf_WORD(pData + wLen, &(conList.container[i].cpuThreshold), TD21);
			pData[wLen++] = dt_long_unsigned;
			wLen += gdw698buf_WORD(pData + wLen, &(conList.container[i].ramLimit), TD21);
			pData[wLen++] = dt_long_unsigned;
			wLen += gdw698buf_WORD(pData + wLen, &(conList.container[i].ramThreshold), TD21);
			pData[wLen++] = dt_long_unsigned;
			wLen += gdw698buf_WORD(pData + wLen, &(conList.container[i].memoryLimit), TD21);
			pData[wLen++] = dt_long_unsigned;
			wLen += gdw698buf_WORD(pData + wLen, &(conList.container[i].memThreshold), TD21);
			pData[wLen++] = dt_visible_string;
			wLen += gdw698Buf_Num(pData + wLen, (uint32*)&(conList.container[i].hostFolder.nNum), TD21);
			memcpy(pData + wLen, conList.container[i].hostFolder.value, conList.container[i].hostFolder.nNum);
			wLen += conList.container[i].hostFolder.nNum;
			pData[wLen++] = dt_visible_string;
			wLen += gdw698Buf_Num(pData + wLen, (uint32*)&(conList.container[i].appDownLoad.nNum), TD21);
			memcpy(pData + wLen, conList.container[i].appDownLoad.value, conList.container[i].appDownLoad.nNum);
			wLen += conList.container[i].appDownLoad.nNum;
			pData[wLen++] = dt_visible_string;
			wLen += gdw698Buf_Num(pData + wLen, (uint32*)&(conList.container[i].hwItf.nNum), TD21);
			memcpy(pData + wLen, conList.container[i].hwItf.value, conList.container[i].hwItf.nNum);
			wLen += conList.container[i].hwItf.nNum;
			pData[wLen++] = dt_visible_string;
			wLen += gdw698Buf_Num(pData + wLen, (uint32*)&(conList.container[i].portConfig.nNum), TD21);
			memcpy(pData + wLen, conList.container[i].portConfig.value, conList.container[i].portConfig.nNum);
			wLen += conList.container[i].portConfig.nNum;
		}
	}
	return wLen;
}

static uint16 _get_app_info(uint8* pData)
{
OOP_APP_LIST_CLIENT_T* pAppList = (OOP_APP_LIST_CLIENT_T*)MemAlloc(sizeof(OOP_APP_LIST_CLIENT_T));
uint32 i;
uint16 wLen = 0;

	memset(pAppList, 0, sizeof(OOP_APP_LIST_CLIENT_T));
	if(iotManager_GetAppInfo(NULL, NULL, pAppList))
	{
		uint32 temp = min(pAppList->nNum, OOP_MAX_APP);
		pData[wLen++] = dt_array;
		wLen += gdw698Buf_Num(pData + wLen, &temp, TD21);
		for(i = 0; i < temp; i++)
		{
			uint32 j, dwMin;
			pData[wLen++] = dt_structure;
			pData[wLen++] = 0x07;
			//应用序号
			pData[wLen++] = dt_unsigned;
			pData[wLen++] = pAppList->app[i].nId;
			//应用名称
			pData[wLen++] = dt_visible_string;
			wLen += gdw698Buf_Num(pData + wLen, &(pAppList->app[i].nameApp.nNum), TD21);
			memcpy(pData + wLen, pAppList->app[i].nameApp.value, pAppList->app[i].nameApp.nNum);
			wLen += pAppList->app[i].nameApp.nNum;
			//容器名称
			pData[wLen++] = dt_visible_string;
			wLen += gdw698Buf_Num(pData + wLen, &(pAppList->app[i].nameContainer.nNum), TD21);
			memcpy(pData + wLen, pAppList->app[i].nameContainer.value, pAppList->app[i].nameContainer.nNum);
			wLen += pAppList->app[i].nameContainer.nNum;
			//应用版本
			pData[wLen++] = dt_visible_string;
			wLen += gdw698Buf_Num(pData + wLen, &(pAppList->app[i].version.nNum), TD21);
			memcpy(pData + wLen, pAppList->app[i].version.value, pAppList->app[i].version.nNum);
			wLen += pAppList->app[i].version.nNum;
			//应用哈希值
			pData[wLen++] = dt_visible_string;
			wLen += gdw698Buf_Num(pData + wLen, &(pAppList->app[i].hash.nNum), TD21);
			memcpy(pData + wLen, pAppList->app[i].hash.value,pAppList->app[i].hash.nNum);
			wLen += pAppList->app[i].hash.nNum;
			//应用服务列表
			pData[wLen++] = dt_array;
			dwMin = min(pAppList->app[i].nServerNum, OOP_MAX_APP_SERVER);
			wLen += gdw698Buf_Num(pData + wLen, &dwMin, TD21);
			for(j = 0; j < dwMin; j++)
			{
				pData[wLen++] = dt_structure;
				pData[wLen++] = 0x08;
				//服务索引       	unsigned，
				pData[wLen++] = dt_unsigned;
				pData[wLen++] = pAppList->app[i].serverInfo[j].nIndex;
				//服务名称       	visible-string，
				pData[wLen++] = dt_visible_string;
				wLen += gdw698Buf_Num(pData + wLen, &(pAppList->app[i].serverInfo[j].name.nNum), TD21);
				memcpy(pData + wLen, pAppList->app[i].serverInfo[j].name.value, pAppList->app[i].serverInfo[j].name.nNum);
				wLen += pAppList->app[i].serverInfo[j].name.nNum;
				//服务是否使能   	bool，
				pData[wLen++] = dt_boolean;
				pData[wLen++] = pAppList->app[i].serverInfo[j].bEnable ? 0x01 : 0x00;
				//服务状态		enum{运行（0），停止（1）}，
				pData[wLen++] = dt_enum;
				pData[wLen++] = pAppList->app[i].serverInfo[j].nState;
				//CPU使用率限值  	long-unsigned （单位：%，换算：-2），
				pData[wLen++] = dt_long_unsigned;
				wLen += gdw698buf_WORD(pData + wLen, &(pAppList->app[i].serverInfo[j].nCpuUsageLimit), TD21);
				//CPU实际使用率  	long-unsigned （单位：%，换算：-2），
				pData[wLen++] = dt_long_unsigned;
				wLen += gdw698buf_WORD(pData + wLen, &(pAppList->app[i].serverInfo[j].nCpuUsage), TD21);
				//内存实际使用率  	long-unsigned （单位：%，换算：-2），
				pData[wLen++] = dt_long_unsigned;
				wLen += gdw698buf_WORD(pData + wLen, &(pAppList->app[i].serverInfo[j].nRamUsage), TD21);
				//启动时间        	datetime_s
				pData[wLen++] = dt_datetime_s;
				wLen += gdw698buf_DATETIME_S(pData + wLen, &(pAppList->app[j].serverInfo[j].dtStart), TD21);
			}
			//应用配置信息
			pData[wLen++] = dt_structure;
			pData[wLen++] = 0x04;
			pData[wLen++] = dt_unsigned;
			pData[wLen++] = pAppList->app[i].appConfig.nCpu;
			pData[wLen++] = dt_long_unsigned;
			wLen += gdw698buf_WORD(pData + wLen, &(pAppList->app[i].appConfig.cpuThreshold), TD21);
			pData[wLen++] = dt_long_unsigned;
			wLen += gdw698buf_WORD(pData + wLen, &(pAppList->app[i].appConfig.ramLimit), TD21);
			pData[wLen++] = dt_long_unsigned;
			wLen += gdw698buf_WORD(pData + wLen, &(pAppList->app[i].appConfig.ramThreshold), TD21);
		}
	}
	MemFree(pAppList);
	return wLen;
}

uint16 _Class11_2_Get(uint32 oadd,uint32 dwOffset,uint8 *pData,uint32 dwMaxBufLen,BOOL *bNext)
{
uint16 oi=HIWORD(oadd);
uint16 wLen=0;

	switch(oi)
	{
	case 0x6000://采集档案配置
		wLen	= _get_cj_cfg(oadd,(uint16)dwOffset,pData,(uint16)dwMaxBufLen,bNext);
		break;
	case 0x6002:
		wLen	= _get_search_Meter_Result(oadd,(uint16)dwOffset,pData,(uint16)dwMaxBufLen,bNext);
		break;
	case 0x6014://普通采集方案配置
	case 0x6016:
	case 0x6018:
	case 0x601C:
	case 0x601E:
		wLen	=  _get_scheme(oadd,(uint16)dwOffset,pData,(uint16)dwMaxBufLen,bNext);
		break;
	#if(VER_2022)
	case 0x6020:
		wLen	=  _get_meterSecResult(oadd,(uint16)dwOffset,pData,(uint16)dwMaxBufLen,bNext);
	#endif
		break;
	case 0x6032://采集状态集
		wLen	= _get_cj_status_info(oadd,(uint16)dwOffset,pData,(uint16)dwMaxBufLen,bNext);
		break;
	case 0x6034://采集任务监控集
		wLen	= _get_cj_info(oadd,(uint16)dwOffset,pData,(uint16)dwMaxBufLen,bNext);
		break;
	case 0x7300:	//读取容器信息列表
		wLen	= _get_container_info(pData);
		break;
	case 0x7301:
		wLen	= _get_app_info(pData);
		break;
	case 0x8003:
	case 0x8004:
		{
			DATETIME_S dTime;
			TTime tTime;
			uint32 dwTime=0;
			uint32 wI,wNum,wTmp;
			//.uint8 byType;
			uint8 byBNo;
			bool bRead;
			uint8 Buf[201];
			pData[wLen++] = dt_array;
			wNum	=  getchinaInfoNum((uint8)(oi-0x8003));
			wLen	+=  (uint16)gdw698Buf_Num(&pData[wLen],&wNum,TD21);
			//.byType	= (uint8)(oi-0x8003);
			for(wI=0;wI<wNum;wI++)
			{
//				wTmp	= chinaInfoRead((uint8)wI,&dwTime,&byType, &bRead, &byBNo,(char*)&Buf[0]);
				Sec2Time(dwTime,&tTime);
				DATETIME_S_Time(&dTime,&tTime,TD21);

				pData[wLen++] = dt_structure;
				pData[wLen++] = 4;
				pData[wLen++] = dt_unsigned;
				wLen	+= gdw698Buf_unsigned(&pData[wLen],&byBNo,TD21);
				pData[wLen++] = dt_datetime_s;
				wLen	+= gdw698buf_DATETIME_S(&pData[wLen],&dTime,TD21);
				pData[wLen++] = dt_boolean;
				wLen	+= gdw698Buf_boolean(&pData[wLen],&bRead,TD21);
				pData[wLen++] = dt_visible_string;
				wLen	+= (uint16)gdw698Buf_Num(&pData[wLen],&wTmp,TD21);
				memcpy(&pData[wLen],Buf,wTmp);
				wLen	+= (uint16)wTmp;
			}
		}
		break;
	}
	return wLen;
}

uint16 _Class11_5_Get(uint32 oadd,uint32 dwOffset,uint8 *pData,uint32 dwMaxBufLen,BOOL *bNext)
{
uint16 oi=HIWORD(oadd);
uint16 wLen=0;

	switch(oi)
	{
	case 0x6002:
		wLen = _get_area_result(oadd,(uint16)dwOffset,pData,(uint16)dwMaxBufLen,bNext);
		break;
	case 0x7301:
		{
			OOPM_APP_LICENSE_CLIENT_T license = { 0 };
			if(iotManager_GetAppLicense(NULL, &license))
			{
				uint32 temp = min(license.nNum, OOP_MAX_APP_LICENSE);
				uint32 i;
				pData[wLen++] = dt_array;
				wLen += gdw698Buf_Num(pData + wLen, &temp, TD21);
				for(i = 0; i < temp; i++)
				{
					pData[wLen++] = dt_structure;
					pData[wLen++] = 0x03;
					//应用编号
					pData[wLen++] = dt_visible_string;
					wLen += gdw698Buf_Num(pData + wLen, &(license.lics[i].szAppNO.nNum), TD21);
					memcpy(pData + wLen, license.lics[i].szAppNO.value, license.lics[i].szAppNO.nNum);
					wLen += license.lics[i].szAppNO.nNum;
					//应用名称
					pData[wLen++] = dt_visible_string;
					wLen += gdw698Buf_Num(pData + wLen, &(license.lics[i].szAppName.nNum), TD21);
					memcpy(pData + wLen, license.lics[i].szAppName.value, license.lics[i].szAppName.nNum);
					wLen += license.lics[i].szAppName.nNum;
					//应用许可
					pData[wLen++] = dt_octet_str;
					wLen += gdw698Buf_Num(pData + wLen, &(license.lics[i].license.nNum), TD21);
					memcpy(pData + wLen, license.lics[i].license.value, license.lics[i].license.nNum);
					wLen += license.lics[i].license.nNum;
				}
			}
		}
		break;
	}
	return wLen;
}

uint16 Class11_Get(uint32 oadd,uint32 dwOffset,uint8 *pData,uint32 dwMaxBufLen,BOOL *bNext)
{
uint16 oi=HIWORD(oadd);
uint16 wLen=0;
uint16 wNum=0;

	*bNext	= FALSE;
	switch(LHBYTE(oadd))
	{
	case 1://逻辑名
		wLen	= Classx_1_get(oi,pData);
		break;
	case 2://集合
		wLen	= _Class11_2_Get(oadd&0xFFFFFF00,dwOffset,pData,dwMaxBufLen,bNext);
		return wLen;
	case 3://当前元素个数
		//临时添加测试台体，后续删除
		if(oi == 0x7301)
		{
			OOPM_APP_LICENSE_CLIENT_T license = { 0 };
			if(iotManager_GetAppLicense(NULL, &license))
			{
				uint32 temp = min(license.nNum, OOP_MAX_APP_LICENSE);
				uint32 i;
				pData[wLen++] = dt_array;
				wLen += gdw698Buf_Num(pData + wLen, &temp, TD21);
				for(i = 0; i < temp; i++)
				{
					pData[wLen++] = dt_structure;
					pData[wLen++] = 0x03;
					//应用编号
					pData[wLen++] = dt_visible_string;
					wLen += gdw698Buf_Num(pData + wLen, &(license.lics[i].szAppNO.nNum), TD21);
					memcpy(pData + wLen, license.lics[i].szAppNO.value, license.lics[i].szAppNO.nNum);
					wLen += license.lics[i].szAppNO.nNum;
					//应用名称
					pData[wLen++] = dt_visible_string;
					wLen += gdw698Buf_Num(pData + wLen, &(license.lics[i].szAppName.nNum), TD21);
					memcpy(pData + wLen, license.lics[i].szAppName.value, license.lics[i].szAppName.nNum);
					wLen += license.lics[i].szAppName.nNum;
					//应用许可
					pData[wLen++] = dt_octet_str;
					wLen += gdw698Buf_Num(pData + wLen, &(license.lics[i].license.nNum), TD21);
					memcpy(pData + wLen, license.lics[i].license.value, license.lics[i].license.nNum);
					wLen += license.lics[i].license.nNum;
				}
			}
		}
		else
		{
			switch(oi)
			{
			case 0x6000:	wNum	= (uint16)gdw698_get_storage_num(0x60000200);break;
			case 0x6002:    wNum    = (uint16)gdw698_get_storage_num(0x60020200);break;
			case 0x6014:	wNum	= get_scheme_num(TT_DATA_CJ);break;
			case 0x6016:	wNum	= get_scheme_num(TT_EVENT_CJ);break;
			case 0x6018:	wNum	= get_scheme_num(TT_TRANS_CJ);break;
			case 0x601C:	wNum	= get_scheme_num(TT_REPORT);break;
			case 0x601E:	wNum	= get_scheme_num(TT_TRANS_METER);break;
			case 0x6032:	wNum    = (uint16)gdw698_get_storage_num(0x60320200); break;
			case 0x6034:	wNum	= get_taskcfg_num(BIT1|BIT2);break;
			case 0x8003:
			case 0x8004:	wNum	= getchinaInfoNum((uint8)(oi-0x8003));	break;
			}
			pData[wLen++]	= dt_long_unsigned;
			wLen	+= gdw698Buf_long_unsigned(&pData[wLen],&wNum,TD21);
		}
		break;
	case 4://最大元素个数
		{
			switch(oi)
			{
			case 0x6002:
			case 0x6000:	wNum	= MAX_MP_NUM;	break;
			case 0x6014:	wNum	= MAX_SCH_GENERAL;	break;
			case 0x6016:	wNum	= MAX_SCH_EVENT;	break;
			case 0x6018:	wNum	= MAX_SCH_TRANS;	break;
			case 0x601C:	wNum	= MAX_SCH_REPORT;	break;
			case 0x601E:	wNum	= MAX_MP_NUM;	break;
			case 0x6032:	wNum = MAX_MP_NUM;	break;
			case 0x6034:	wNum	= MAX_SCH_GENERAL;	break;
			case 0x8003:
			case 0x8004:	wNum	= getchinaInfoNum((uint8)((oi-0x8003)|0x80));	break;
			}
			pData[wLen++]	= dt_long_unsigned;
			wLen	+= gdw698Buf_long_unsigned(&pData[wLen],&wNum,TD21);
		}
		break;
	case 5:
		wLen	= _Class11_5_Get(oadd,dwOffset,pData,dwMaxBufLen,bNext);
		return wLen;
	case 6:
		if(oi==0x6002)
		{//所有搜表结果记录
			wNum = (uint16)gdw698_get_storage_num(0x60020200);
			pData[wLen++]	= dt_long_unsigned;
			wLen	+= gdw698Buf_long_unsigned(&pData[wLen],&wNum,TD21);
		}
		break;
	case 7:
		if(oi==0x6002)
		{//垮台区结果记录
			wNum = (uint16)gdw698_get_storage_num(0x60020700);
			pData[wLen++]	= dt_long_unsigned;
			wLen	+= gdw698Buf_long_unsigned(&pData[wLen],&wNum,TD21);
		}
		break;
	case 8:
		if(oi==0x6002)
		{
			OOP_SEARCHPARAM_T para={0};
			DB_Read_Normal(0,oadd&0xFFFFFF00,&para,sizeof(OOP_SEARCHPARAM_T));
			pData[wLen++] = dt_structure;
			pData[wLen++] = 4;
			pData[wLen++] = dt_boolean;
			pData[wLen++] = para.periodSearch;
			pData[wLen++] = dt_boolean;
			pData[wLen++] = para.atuoUpdate;
			pData[wLen++] = dt_boolean;
			pData[wLen++] = para.touchEvent;
			pData[wLen++] = dt_enum;
			pData[wLen++] = para.clearChoice;
		}
		break;
	case 9:
		if(oi == 0x6002)
		{
			uint8 byIdx = 0;
			OOP_TIMINGSEARCH_T cfg={0};
            DB_Read_Normal(0,oadd&0xFFFFFF00,&cfg,sizeof(OOP_TIMINGSEARCH_T));
			pData[wLen++] = dt_array;
			pData[wLen++] = (uint8)min((uint8)(cfg.nNum),OOP_MAX_TIMINGSEARCH);
			for (byIdx=0;(byIdx<cfg.nNum)&&(byIdx<OOP_MAX_TIMINGSEARCH);byIdx++)
			{
				pData[wLen++] = dt_structure;
				pData[wLen++] = 2;
				pData[wLen++] = dt_time;
				wLen	+= gdw698buf_TIME(&pData[wLen],&cfg.period[byIdx].start,TD21);
				pData[wLen++] = dt_long_unsigned;
				wLen	+= gdw698Buf_long_unsigned(&pData[wLen],&cfg.period[byIdx].time,TD21);
			}
		}
		break;
	case 10:
		if(oi==0x6002)
		{//搜表状态
			uint8 statusInfo = 0;
			pData[wLen++]	= dt_enum;
			DB_Read_Normal(0,0x60020A00,&statusInfo,1);
			pData[wLen++]   = statusInfo;
		}
		break;
	}
	if(wLen && LLBYTE(oadd))
	{
		if(!get_X_data_of_buf(pData,LLBYTE(oadd),pData,&wLen))
			wLen	= 0;
	}
	return wLen;
}
uint16 _put_tran_res_priff_buff(uint32 mainOAD,uint8 *pSource,uint8 *pDes)
{//透明结果的前3个元素(方案编号、执行时间、通信地址)
uint16 wOffset=0,wLen=0;
uint16 wMPNo;
TSA sa={0};

	wMPNo = MW(pSource[1],pSource[2]);
	pDes[wOffset++] = dt_unsigned;
	pDes[wOffset++] = LLBYTE(mainOAD);
	GetMPAddr(wMPNo,&sa);
	get_data_content(0x60400200,pSource,&pDes[wOffset],&wLen);
	wOffset += wLen;
	pDes[wOffset++] = dt_TSA;
	wOffset	+= gdw698buf_TSA(&pDes[wOffset],&sa,TD21,TRUE);
	return wOffset;
}

uint16 _put_one_tarn_buff(uint32 mainOAD,uint8 frameseq,uint8 *pSource,uint8 *pDes)
{//1个透明结果
uint16 wOffset=0,wLen=0;
uint16 wtmp;

	pDes[wOffset++] = dt_structure;
	pDes[wOffset++] = 3;
	pDes[wOffset++] = dt_unsigned;
	pDes[wOffset++] = frameseq; //报文序号
	get_data_content(0x60410200,pSource,&pDes[wOffset],&wLen);
	wOffset += wLen;
	pDes[wOffset++] = dt_octet_str;
	wtmp = wOffset;
	pDes[wOffset++] = 0;
	get_data_content((0x60190200 +frameseq),pSource,&pDes[wOffset],&wLen);
	pDes[wtmp] = (uint8)wLen;
	return (wOffset+wLen);
}

uint16 ReadMeterTrans(uint32 MainOAD,RSD *prsdd,RCSD *pRCSD,uint8* pdata,uint16 wMaxBufLen)
{
uint8 i;
uint8 data[1024] = {0};
uint16 wLen = sizeof(data),offset=0,tmpoffset=0;
TTime time;
bool bRc = FALSE;
TSA sa={0};

	GetTime(&time);
	pdata[offset++] = dt_structure;
	pdata[offset++] = 4;
	switch(prsdd->choice)
	{
	case 0:
		MainOAD += 1;
		wLen	= sizeof(data);
		bRc = (bool)gdw698_read_record(0,0xFFFF,0,Time2Sec(&time)+1,MainOAD,0x60190201,data,&wLen);
		break;
	case 1:
		MainOAD +=  prsdd->sel1.value.byVal;
		wLen	= sizeof(data);
		bRc = (bool)gdw698_read_record(0,0xFFFF,0,Time2Sec(&time)+1,MainOAD,0x60190201,data,&wLen);
		break;
	case 2:
		for(i=prsdd->sel2.from.byVal;i<prsdd->sel2.to.byVal;i=i+prsdd->sel2.span.byVal)
		{
			wLen	= sizeof(data);
			bRc = (bool)gdw698_read_record(0,0xFFFF,0,Time2Sec(&time)+1,(MainOAD+i),0x60190201,data,&wLen);
		}
	    break;
	case 9:
	    break;
	default:
	    break;
	}
	if(bRc)
	{
		uint16 wMPNo = MW(data[1],data[2]);
		pdata[offset++] = dt_unsigned;
		pdata[offset++] = LLBYTE(MainOAD);
		GetMPAddr(wMPNo,&sa);
		get_data_content(0x60410200,data,&pdata[offset],&wLen);
		offset += wLen;
		pdata[offset++] = dt_TSA;
		offset	+= gdw698buf_TSA(&pdata[offset],&sa,TD21,TRUE);
		pdata[offset++] = dt_array;
		pdata[offset++] = 1;
		pdata[offset++] = dt_structure;
		pdata[offset++] = 3;
		pdata[offset++] = dt_unsigned;
		pdata[offset++] = 3;
		get_data_content(0x60420200,data,&pdata[offset],&wLen);
		offset += wLen;
		//pdata[offset++] = dt_datetime_s;
		//offset	+= gdw698buf_DATETIME_S(&pdata[offset],&time,TD21);
		pdata[offset++] = dt_octet_str;
		tmpoffset = offset;
		pdata[offset++] = 0;
		get_data_content(0x60190201,data,&pdata[offset],&wLen);
		pdata[tmpoffset] = (uint8)wLen;  //>127 ...........................
		return offset+wLen;
	}
	return 0;
}

BOOL Class11_Get_rec(uint32 oadd,TRecRead *pRecRead,uint8 *pData,uint32 *pdwBufLen)
{
uint16 wI,wLen=0,j,wNum=0,wNum2=0,wNum3=0;
uint16 wTmp,wOldLen;
uint8 *pRCSD;
uint16 wCSDNum,wTotalNum,wRamTotalNum;
uint8 *Buf=gdw698_malloc(4096);
CSD csdd;
uint32 dwNum,dwHandle,dwMaxLen=*pdwBufLen;
BOOL bRc;

	if(dwMaxLen>1600) dwMaxLen = 1600;//跑分测试时一次20个测量点,不能接收分包,故改为1600
	pRecRead->bNext	= FALSE;
	pRecRead->byRealNum	= 0;
	if(((pRecRead->rsdd.choice != 1) && (pRecRead->rsdd.choice != 2) && (pRecRead->rsdd.choice != 3) && (pRecRead->rsdd.choice != 0)) || (Buf == NULL) )
	{
		*pdwBufLen = 0;
		if(Buf != NULL)
			gdw698_free(Buf);
		return FALSE;
	}
	wCSDNum	= (uint16)(pRecRead->rcsdd.nNum);
	pRCSD	= (uint8 *)&pRecRead->rcsdd;
	switch(oadd)
	{
	case 0x60000200:
		{
			OOP_METER_T mpcfg ={0};
			uint32 dwI,dwItemNum=1;
			wNum2	= 0;
			if(pRecRead->rsdd.choice==3)
				dwItemNum = pRecRead->rsdd.sel3.nNum;
			for(dwI=0;dwI<dwItemNum;dwI++)
			{
				if(pRecRead->bNext==TRUE)
					break;
				wNum3   = 0;
				wTotalNum	= (uint16)(gdw698_get_storage_num(0x60000200));
				wRamTotalNum= GetAllMeterSum();
				bRc	= StartRecRead_OAD(0x60000200,&dwNum,&dwHandle);
				for(wI=1;(wI<=MAX_MP_NUM)&&(wNum3<wTotalNum)&&bRc;wI++)
				{
					mpcfg.nIndex = 0;
					if((wRamTotalNum == wTotalNum)&&(wTotalNum > 100))
					{//内存中已有(高分送测从数据库中读取会每一包要8秒左右,1000个测量点系统总共等待120秒,故改为从内存中读)
						if(!GetMP698Para(wI,&mpcfg))
							continue;					
						if(mpcfg.nIndex != wI)
							continue;
					}
					else{
						uint16 wTmpLen=sizeof(OOP_METER_T);
						if(!RecRead_OAD(dwHandle,0x60000200,(uint8*)&mpcfg,&wTmpLen))
							break;		
					}
					wNum3++;	
					if(mpcfg.nIndex == 0)
						continue;
					if(wNum2 < pRecRead->offset)
					{//pRecRead->offset以前的不读
						wNum2++;
						continue;
					}
					if(pRecRead->rsdd.choice==1)
					{
						if(pRecRead->rsdd.sel1.oad.value == 0x60010201)
						{
							if(pRecRead->rsdd.sel1.value.wVal != mpcfg.nIndex)
								continue;
						}
						else
							continue;
					}
					else if(pRecRead->rsdd.choice == 2)
					{
						if(pRecRead->rsdd.sel2.oad.value == 0x60010201)
						{
							if((mpcfg.nIndex<pRecRead->rsdd.sel2.from.wVal)
								||(mpcfg.nIndex>=pRecRead->rsdd.sel2.to.wVal))
								continue;
							if(pRecRead->rsdd.sel2.span.wVal == 0 || pRecRead->rsdd.sel2.span.wVal>255 )
								pRecRead->rsdd.sel2.span.wVal = 1;
							if((mpcfg.nIndex - pRecRead->rsdd.sel2.from.wVal) % pRecRead->rsdd.sel2.span.wVal)
								continue;
						}
						else continue;
					}
					else if(pRecRead->rsdd.choice==3)
					{
						if(pRecRead->rsdd.sel3.item[dwI].oad.value == 0x60010201)
						{
							if((mpcfg.nIndex<pRecRead->rsdd.sel3.item[dwI].from.wVal)||(mpcfg.nIndex>=pRecRead->rsdd.sel3.item[dwI].to.wVal))
								continue;
							if(pRecRead->rsdd.sel3.item[dwI].span.wVal == 0 || pRecRead->rsdd.sel3.item[dwI].span.wVal>255 )
								pRecRead->rsdd.sel3.item[dwI].span.wVal = 1;
							if((mpcfg.nIndex - pRecRead->rsdd.sel3.item[dwI].from.wVal) % pRecRead->rsdd.sel3.item[dwI].span.wVal)
								continue;
						}
					}
					else if(pRecRead->rsdd.choice == 0)
					{
					}
					else
						continue;
					wOldLen	= gdw698Buf_meter_cfg(Buf,&mpcfg,TD21);
					for(j=0;j<wCSDNum;j++)
					{
						get_no_csd_of_RCSD(pRCSD,j,&csdd);
						if(csdd.choice)
							continue;
						if(LLBYTE(csdd.oad.value))
						{
							get_X_data_of_buf(Buf,LLBYTE(csdd.oad.value),&pData[wLen],&wTmp);
							wLen	+= wTmp;
						}
						else
						{
							memcpy(&pData[wLen],Buf,wOldLen);
							wLen	+= wOldLen;
						}
					}
					wNum++;
					if( (wLen+200) > (uint16)dwMaxLen )
					{
						pRecRead->bNext	= TRUE;
						break;
					}
				}
			}
			if(bRc)
				EndRecRead_OAD(dwHandle);
		}
		break;
	case 0x60140200:
		{
			OOP_PLAN_NORMAL_T gensch = {0};
			wNum2	= 0;
			wNum3   = 0;
			wTotalNum	= get_scheme_num(TT_DATA_CJ);
			for(wI=1;(wI<=MAX_SCH_GENERAL)&&(wNum3<wTotalNum);wI++)
			{
				if(!DB_Read_Normal((uint8)wI, 0x60140200, &gensch, sizeof(OOP_PLAN_NORMAL_T)))
					continue;
				wNum3++;
				if(wNum2 < pRecRead->offset)
				{//pRecRead->offset以前的不读
					wNum2++;
					continue;
				}
				if(pRecRead->rsdd.choice == 1)
				{
					if(pRecRead->rsdd.sel1.oad.value == 0x60150201)
					{
						if(pRecRead->rsdd.sel1.value.byVal != gensch.planID)
							continue;
					}
					else if(pRecRead->rsdd.sel1.oad.value == 0x60150206)
					{//存贮时标选择
						if(pRecRead->rsdd.sel1.value.byVal != gensch.tmFlag)
							continue;
					}
					else
						continue;
				}
				else if(pRecRead->rsdd.choice == 2)
				{
					if(pRecRead->rsdd.sel2.oad.value == 0x60150201)
					{
						if((gensch.planID<pRecRead->rsdd.sel2.from.byVal)
							||(gensch.planID>=pRecRead->rsdd.sel2.to.byVal))
							continue;
						if(pRecRead->rsdd.sel2.span.byVal == 0)
							pRecRead->rsdd.sel2.span.byVal = 1;
						if((gensch.planID - pRecRead->rsdd.sel2.from.byVal) % pRecRead->rsdd.sel2.span.byVal)
							continue;
					}
					else continue;
				}
				else if(pRecRead->rsdd.choice==0)
				{

				}
				else
					continue;

				wOldLen	= gdw698Buf_general_cjscheme(Buf,&gensch,TD21);
				for(j=0;j<wCSDNum;j++)
				{
					get_no_csd_of_RCSD(pRCSD,j,&csdd);
					if(csdd.choice)
						continue;
					if(LLBYTE(csdd.oad.value))
					{
						get_X_data_of_buf(Buf,LLBYTE(csdd.oad.value),&pData[wLen],&wTmp);
						wLen	+= wTmp;
					}
					else
					{
						memcpy(&pData[wLen],Buf,wOldLen);
						wLen	+= wOldLen;
					}
				}
				wNum++;
				if( (wLen+200) > (uint16)dwMaxLen )
				{
					pRecRead->bNext	= TRUE;
					break;
				}
			}
		}
		break;
	case 0x60160200:
		{
			OOP_PLAN_EVENT_T eventsch = {0};
			wNum2	= 0;
			wNum3   = 0;
			wTotalNum	= get_scheme_num(TT_EVENT_CJ);
			for(wI=1;(wI<=MAX_SCH_EVENT)&&(wNum3<wTotalNum);wI++)
			{
				if(!DB_Read_Normal((uint8)wI, 0x60160200, &eventsch, sizeof(OOP_PLAN_EVENT_T)))
					continue;
				wNum3++;
				if(wNum2 < pRecRead->offset)
				{//pRecRead->offset以前的不读
					wNum2++;
					continue;
				}
				if(pRecRead->rsdd.choice == 1)
				{
					if(pRecRead->rsdd.sel1.oad.value == 0x60170201)
					{
						if(pRecRead->rsdd.sel1.value.byVal != eventsch.planID)
							continue;
					}
					else if(pRecRead->rsdd.sel1.oad.value == 0x60170204)
					{//上报标识
						if(pRecRead->rsdd.sel1.value.byVal != eventsch.bReport)
							continue;
					}
					else
						continue;
				}
				else if(pRecRead->rsdd.choice == 2)
				{
					if(pRecRead->rsdd.sel2.oad.value == 0x60170201)
					{
						if((eventsch.planID<pRecRead->rsdd.sel2.from.byVal)
							||(eventsch.planID>=pRecRead->rsdd.sel2.to.byVal))
							continue;
						if(pRecRead->rsdd.sel2.span.byVal == 0)
							pRecRead->rsdd.sel2.span.byVal = 1;
						if((eventsch.planID - pRecRead->rsdd.sel2.from.byVal) % pRecRead->rsdd.sel2.span.byVal)
							continue;
					}
					else continue;
				}
				else if(pRecRead->rsdd.choice==0)
				{

				}
				else
					continue;

				wOldLen	= gdw698Buf_event_cjscheme(Buf,&eventsch,TD21);
				for(j=0;j<wCSDNum;j++)
				{
					get_no_csd_of_RCSD(pRCSD,j,&csdd);
					if(csdd.choice)
						continue;
					if(LLBYTE(csdd.oad.value))
					{
						get_X_data_of_buf(Buf,LLBYTE(csdd.oad.value),&pData[wLen],&wTmp);
						wLen	+= wTmp;
					}
					else
					{
						memcpy(&pData[wLen],Buf,wOldLen);
						wLen	+= wOldLen;
					}
				}
				wNum++;
				if( (wLen+200) > (uint16)dwMaxLen )
				{
					pRecRead->bNext	= TRUE;
					break;
				}
			}
		}
		break;
	case 0x60180200:
		{
			OOP_PLAN_TRANS_T transch = {0};
			uint8 byFrom = 1;
			if(pRecRead->rsdd.choice == 2)
				byFrom = pRecRead->rsdd.sel2.from.byVal;
			wNum2	= 0;
			wTotalNum	= get_scheme_num(TT_TRANS_CJ);
			for(wI=1;(wI<=MAX_SCH_TRANS)&&(wNum2<wTotalNum);wI++)
			{
				if(!DB_Read_Normal((uint8)wI, 0x60180200, &transch, sizeof(OOP_PLAN_TRANS_T)))
					continue;
				wNum2++;
				if(pRecRead->rsdd.choice == 1)
				{
					if(pRecRead->rsdd.sel1.oad.value == 0x60190201)
					{
						if(pRecRead->rsdd.sel1.value.byVal != transch.planID)
							continue;
					}
					else
						continue;
				}
				else if(pRecRead->rsdd.choice == 2)
				{
					if(pRecRead->rsdd.sel2.oad.value == 0x60190201)
					{
						if(byFrom >= pRecRead->rsdd.sel2.to.byVal)
							break;
						if(byFrom != transch.planID)
							continue;
						byFrom++;
					}
					else continue;
				}
				wOldLen	= gdw698Buf_trans_cjscheme(Buf,&transch,TD21);
				for(j=0;j<wCSDNum;j++)
				{
					get_no_csd_of_RCSD(pRCSD,j,&csdd);
					if(csdd.choice)
						continue;
					if(LLBYTE(csdd.oad.value))
					{
						get_X_data_of_buf(Buf,LLBYTE(csdd.oad.value),&pData[wLen],&wTmp);
						wLen	+= wTmp;
					}
					else
					{
						memcpy(&pData[wLen],Buf,wOldLen);
						wLen	+= wOldLen;
					}
				}
				wNum++;
			}
		}
		break;
	case 0x601C0200:
		{
			OOP_PLAN_REPORT_T rptsch = {0};
			wNum2	= 0;
			wNum3   = 0;
			wTotalNum	= get_scheme_num(TT_REPORT);
			for(wI=1;(wI<=MAX_SCH_REPORT)&&(wNum3<wTotalNum);wI++)
			{
				if(!DB_Read_Normal((uint8)wI, 0x601C0200, &rptsch, sizeof(OOP_PLAN_REPORT_T)))
					continue;
				wNum3++;
				if(wNum2 < pRecRead->offset)
				{//pRecRead->offset以前的不读
					wNum2++;
					continue;
				}
				if(pRecRead->rsdd.choice == 1)
				{
					if(pRecRead->rsdd.sel1.oad.value == 0x601D0201)
					{
						if(pRecRead->rsdd.sel1.value.byVal != rptsch.planID)
							continue;
					}
					else if(pRecRead->rsdd.sel1.oad.value == 0x601D0204)
					{//上报次数
						if(pRecRead->rsdd.sel1.value.byVal != rptsch.retry)
							continue;
					}
					else
						continue;
				}
				else if(pRecRead->rsdd.choice == 2)
				{
					if(pRecRead->rsdd.sel2.oad.value == 0x601D0201)
					{
						if((rptsch.planID<pRecRead->rsdd.sel2.from.byVal)
							||(rptsch.planID>=pRecRead->rsdd.sel2.to.byVal))
							continue;
						if(pRecRead->rsdd.sel2.span.byVal == 0)
							pRecRead->rsdd.sel2.span.byVal = 1;
						if((rptsch.planID - pRecRead->rsdd.sel2.from.byVal) % pRecRead->rsdd.sel2.span.byVal)
							continue;
					}
					else continue;
				}
				else if(pRecRead->rsdd.choice == 0)
				{

				}
				else
					continue;
				wOldLen	= gdw698Buf_Report_scheme(Buf,&rptsch,TD21);
				for(j=0;j<wCSDNum;j++)
				{
					get_no_csd_of_RCSD(pRCSD,j,&csdd);
					if(csdd.choice)
						continue;
					if(LLBYTE(csdd.oad.value))
					{
						get_X_data_of_buf(Buf,LLBYTE(csdd.oad.value),&pData[wLen],&wTmp);
						wLen	+= wTmp;
					}
					else
					{
						memcpy(&pData[wLen],Buf,wOldLen);
						wLen	+= wOldLen;
					}
				}
				wNum++;
				if( (wLen+200) > (uint16)dwMaxLen )
				{
					pRecRead->bNext	= TRUE;
					break;
				}
			}
		}
		break;
	case 0x60340200:
		{//读采集任务监控集
			OOP_TASK_T *pCfg;
			TTask698RunInfo RunInfo;
			for(wI=1;wI<=MAX_698TASK_NUM;wI++)
			{
				pCfg	= pGet698NoTaskCfg((uint8)wI);
				if(pCfg == NULL)
					continue;
				if(pCfg->id==0)
					continue;
				if(pRecRead->rsdd.choice == 1)
				{
					if(pRecRead->rsdd.sel1.oad.value == 0x60350201)
					{
						if(pRecRead->rsdd.sel1.value.byVal != pCfg->id)
							continue;
					}
					else continue;
				}
				else if(pRecRead->rsdd.choice == 2)
				{
					if(pRecRead->rsdd.sel2.oad.value == 0x60350201)
					{
						if((pCfg->id<pRecRead->rsdd.sel2.from.byVal)
							||(pCfg->id>=pRecRead->rsdd.sel2.to.byVal))
							continue;
						if(pRecRead->rsdd.sel2.span.byVal == 0)
							pRecRead->rsdd.sel2.span.byVal = 1;
						if((pCfg->id - pRecRead->rsdd.sel2.from.byVal) % pRecRead->rsdd.sel2.span.byVal)
							continue;
					}
					else continue;
				}
				else
					continue;
				sys_GetTaskRunInfo((uint8)wI,pCfg,&RunInfo);
				wOldLen	= gdw698Buf_TaskRunInfo(Buf,(uint8)wI,&RunInfo);
				for(j=0;j<wCSDNum;j++)
				{
					get_no_csd_of_RCSD(pRCSD,j,&csdd);
					if(csdd.choice)
						continue;
					if(LLBYTE(csdd.oad.value))
					{
						get_X_data_of_buf(Buf,LLBYTE(csdd.oad.value),&pData[wLen],&wTmp);
						wLen	+= wTmp;
					}
					else
					{
						memcpy(&pData[wLen],Buf,wOldLen);
						wLen	+= wOldLen;
					}
				}
				wNum++;
			}
		}
		break;
	case 0x601A0200: //读采集透明数据
		{
			uint32 mainOAD = 0;
			if(pRecRead->rsdd.choice==1)
			{
				mainOAD = pRecRead->rsdd.sel1.oad.value&0xFFFFFF00;
				wOldLen = ReadMeterTrans(mainOAD,&pRecRead->rsdd,(RCSD*)pRCSD,&pData[wLen],2048);
				if(wOldLen)
				{
					wLen +=wOldLen;
					wNum++;
				}
			}
			else if(pRecRead->rsdd.choice == 2)
			{
				RSD rsdd={0};
				if( pRecRead->rsdd.sel2.span.byVal==0 )
					pRecRead->rsdd.sel2.span.byVal = 1;
				mainOAD = pRecRead->rsdd.sel2.oad.value&0xFFFFFF00;
				for( j=pRecRead->rsdd.sel2.from.byVal; j<=pRecRead->rsdd.sel2.to.byVal; j+=pRecRead->rsdd.sel2.span.byVal)
				{
					rsdd.choice = 1;
					rsdd.sel1.oad.value = pRecRead->rsdd.sel2.oad.value;
					rsdd.sel1.value.byVal = (uint8)j;
					wOldLen = ReadMeterTrans(mainOAD,&rsdd,(RCSD*)pRCSD,&pData[wLen],2048);
					if(wOldLen)
					{
						wLen +=wOldLen;
						wNum++;
					}
				}
			}
		}
		break;
	case 0x73000200:
		{
			OOP_CONTAINER_LIST_T conList;
			if(0x01 != pRecRead->rsdd.choice)
				break;
			if(0xF4010200 != (pRecRead->rsdd.sel1.oad.value & 0xFFFFFF00))
				break;
			if(0x0a != pRecRead->rsdd.sel1.value.type)
				break;
			if(iotManager_GetContainer(pRecRead->rsdd.sel1.value.szVal.value, &conList))
			{
				uint8 i;
				for(i = 0; (i < conList.nNum) && (i < OOP_MAX_CONTAINER); i++)
				{
					pData[wLen++] = dt_structure;
					pData[wLen++] = 0x0C;
					pData[wLen++] = dt_visible_string;
					wLen += gdw698Buf_Num(pData + wLen, (uint32*)&(conList.container[i].id.nNum), TD21);
					memcpy(pData + wLen, conList.container[i].id.value, conList.container[i].id.nNum);
					wLen += conList.container[i].id.nNum;
					pData[wLen++] = dt_visible_string;
					wLen += gdw698Buf_Num(pData + wLen, (uint32*)&(conList.container[i].name.nNum), TD21);
					memcpy(pData + wLen, conList.container[i].name.value, conList.container[i].name.nNum);
					wLen += conList.container[i].name.nNum;
					pData[wLen++] = dt_visible_string;
					wLen += gdw698Buf_Num(pData + wLen, (uint32*)&(conList.container[i].state.nNum), TD21);
					memcpy(pData + wLen, conList.container[i].state.value, conList.container[i].state.nNum);
					wLen += conList.container[i].state.nNum;
					pData[wLen++] = dt_long_unsigned;
					wLen += gdw698buf_WORD(pData + wLen, &(conList.container[i].nCpuUsage), TD21);
					pData[wLen++] = dt_long_unsigned;
					wLen += gdw698buf_WORD(pData + wLen, &(conList.container[i].nRamUsage), TD21);
					pData[wLen++] = dt_long_unsigned;
					wLen += gdw698buf_WORD(pData + wLen, &(conList.container[i].nMemUsage), TD21);
					pData[wLen++] = dt_octet_str;
					wLen += gdw698Buf_Num(pData + wLen, (uint32*)&(conList.container[i].ip.nNum), TD21);
					memcpy(pData + wLen, conList.container[i].ip.value, conList.container[i].ip.nNum);
					wLen += conList.container[i].ip.nNum;
					pData[wLen++] = dt_visible_string;
					wLen += gdw698Buf_Num(pData + wLen, (uint32*)&(conList.container[i].image.nNum), TD21);
					memcpy(pData + wLen, conList.container[i].image.value, conList.container[i].image.nNum);
					wLen += conList.container[i].image.nNum;
					pData[wLen++] = dt_datetime_s;
					wLen += gdw698buf_DATETIME_S(pData + wLen, &(conList.container[i].dtCreate), TD21);
					pData[wLen++] = dt_datetime_s;
					wLen += gdw698buf_DATETIME_S(pData + wLen, &(conList.container[i].dtStart), TD21);
					pData[wLen++] = dt_double_long_unsigned;
					wLen += gdw698buf_DWORD(pData + wLen, &(conList.container[i].nRunTime), TD21);
					pData[wLen++] = dt_structure;
					pData[wLen++] = 0x0A;
					pData[wLen++] = dt_unsigned;
					pData[wLen++] = conList.container[i].nCpu;
					pData[wLen++] = dt_long_unsigned;
					wLen += gdw698buf_WORD(pData + wLen, &(conList.container[i].cpuThreshold), TD21);
					pData[wLen++] = dt_long_unsigned;
					wLen += gdw698buf_WORD(pData + wLen, &(conList.container[i].ramLimit), TD21);
					pData[wLen++] = dt_long_unsigned;
					wLen += gdw698buf_WORD(pData + wLen, &(conList.container[i].ramThreshold), TD21);
					pData[wLen++] = dt_long_unsigned;
					wLen += gdw698buf_WORD(pData + wLen, &(conList.container[i].memoryLimit), TD21);
					pData[wLen++] = dt_long_unsigned;
					wLen += gdw698buf_WORD(pData + wLen, &(conList.container[i].memThreshold), TD21);
					pData[wLen++] = dt_visible_string;
					wLen += gdw698Buf_Num(pData + wLen, (uint32*)&(conList.container[i].hostFolder.nNum), TD21);
					memcpy(pData + wLen, conList.container[i].hostFolder.value, conList.container[i].hostFolder.nNum);
					wLen += conList.container[i].hostFolder.nNum;
					pData[wLen++] = dt_visible_string;
					wLen += gdw698Buf_Num(pData + wLen, (uint32*)&(conList.container[i].appDownLoad.nNum), TD21);
					memcpy(pData + wLen, conList.container[i].appDownLoad.value, conList.container[i].appDownLoad.nNum);
					wLen += conList.container[i].appDownLoad.nNum;
					pData[wLen++] = dt_visible_string;
					wLen += gdw698Buf_Num(pData + wLen, (uint32*)&(conList.container[i].hwItf.nNum), TD21);
					memcpy(pData + wLen, conList.container[i].hwItf.value, conList.container[i].hwItf.nNum);
					wLen += conList.container[i].hwItf.nNum;
					pData[wLen++] = dt_visible_string;
					wLen += gdw698Buf_Num(pData + wLen, (uint32*)&(conList.container[i].portConfig.nNum), TD21);
					memcpy(pData + wLen, conList.container[i].portConfig.value, conList.container[i].portConfig.nNum);
					wLen += conList.container[i].portConfig.nNum;

					wNum++;
				}
			}
		}
		break;
	case 0x73010500:
		{
			OOPM_APP_LICENSE_CLIENT_T license = { 0 };
			if(0x01 != pRecRead->rsdd.choice)
				break;
			if(0xF4030200 != (pRecRead->rsdd.sel1.oad.value & 0xFFFFFF00))
				break;
			if(0x0a != pRecRead->rsdd.sel1.value.type)
				break;
			if(iotManager_GetAppLicense(pRecRead->rsdd.sel1.value.szVal.value, &license))
			{
				uint32 temp = min(license.nNum, OOP_MAX_APP_LICENSE);
				uint32 i;
				for(i = 0; i < temp; i++)
				{
					pData[wLen++] = dt_structure;
					pData[wLen++] = 0x03;
					//应用编号
					pData[wLen++] = dt_visible_string;
					wLen += gdw698Buf_Num(pData + wLen, &(license.lics[i].szAppNO.nNum), TD21);
					memcpy(pData + wLen, license.lics[i].szAppNO.value, license.lics[i].szAppNO.nNum);
					wLen += license.lics[i].szAppNO.nNum;
					//应用名称
					pData[wLen++] = dt_visible_string;
					wLen += gdw698Buf_Num(pData + wLen, &(license.lics[i].szAppName.nNum), TD21);
					memcpy(pData + wLen, license.lics[i].szAppName.value, license.lics[i].szAppName.nNum);
					wLen += license.lics[i].szAppName.nNum;
					//应用许可
					pData[wLen++] = dt_octet_str;
					wLen += gdw698Buf_Num(pData + wLen, &(license.lics[i].license.nNum), TD21);
					memcpy(pData + wLen, license.lics[i].license.value, license.lics[i].license.nNum);
					wLen += license.lics[i].license.nNum;
					
					wNum++;
				}
			}
		}
		break;
	}
	*pdwBufLen = wLen;
	pRecRead->byRealNum = (uint8)wNum;
	gdw698_free(Buf);
	return (wNum != 0);
}

BOOL Class11_Set(uint32 oadd,uint8 *pData,DAR *rc)
{
uint16 oi=HIWORD(oadd);
uint32 wOffset=0,wNum,wI,wTmp;
uint8 byBNo;

	switch(LHBYTE(oadd))
	{
	case 2:
		if((oi == 0x8003)||(oi == 0x8004))
		{
			DATETIME_S dTime;
			TTime tTime;
			uint32 dwTime;
			bool bRead;
			*rc	= dar_type_unmatched;
			if(pData[wOffset++] != dt_array)
				return FALSE;
			wOffset	+=  (uint16)gdw698Buf_Num(&pData[wOffset],&wNum,TD12);
			for(wI=0;wI<wNum;wI++)
			{
				if((pData[wOffset] != dt_structure)||(pData[wOffset+1] != 4))
					return FALSE;
				wOffset	+= 2;
				if(pData[wOffset++] != dt_unsigned)
					return FALSE;
				wOffset	+= gdw698Buf_unsigned(&pData[wOffset],&byBNo,TD12);
				if(pData[wOffset++] != dt_datetime_s)
					return FALSE;
				wOffset	+= gdw698buf_DATETIME_S(&pData[wOffset],&dTime,TD12);
				DATETIME_S_Time(&dTime,&tTime,TD12);
				dwTime	= Time2Sec(&tTime);
				if(pData[wOffset++] != dt_boolean)
					return FALSE;
				wOffset	+= gdw698Buf_boolean(&pData[wOffset],&bRead,TD12);
				if(pData[wOffset++] != dt_visible_string)
					return FALSE;
				wOffset	+= gdw698Buf_Num(&pData[wOffset],&wTmp,TD12);
				if(wTmp > 200)
					wTmp	= 200;
				chinaInfoWrite((uint8)(oi-0x8003),byBNo,dwTime,bRead,(char*)&pData[wOffset],(uint8)wTmp);
			}
			*rc	= dar_success;
		}
		else if(oi == 0x6000)
		{
			uint8 OutBuf[10];
			uint32 wTmpOutLen;
			if(LLBYTE(oadd) == 0)
			{
				if(_Class11_action_128(MDW2(oi,0x8000),&pData[wOffset],OutBuf,&wTmpOutLen))
					*rc	= dar_success;
			}
			else
			{
				if(_Class11_action_127(MDW2(oi,0x8000),&pData[wOffset],OutBuf,&wTmpOutLen))
					*rc	= dar_success;
			}
		}
		else if(oi == 0x6014)
		{
			if(LLBYTE(oadd) == 0)
				*rc	= add_general_schemes(&pData[wOffset]);
			else
			{
				OOP_PLAN_NORMAL_T sch={0};
				if(gdw698Buf_general_cjscheme(&pData[wOffset],&sch,TD12))
				{
					add_sch698_gen(&sch);
					*rc	= dar_success;
				}
			}
		}
		else
			*rc	= dar_no_long_set_in_progress;
		break;
	case 8://搜表配置
		{
			OOP_SEARCHPARAM_T para;
			uint16 offset = 0;
			if((pData[offset] != dt_structure) || (pData[offset+1] != 4))
				return dar_object_unavailable;
			offset	+= 2;
			if(pData[offset++] != dt_boolean)
				return dar_object_unavailable;
			para.periodSearch = (bool)(pData[offset++]);
			if(pData[offset++] != dt_boolean)
				return dar_object_unavailable;
			para.atuoUpdate = (bool)(pData[offset++]);
			if(pData[offset++] != dt_boolean)
				return dar_object_unavailable;
			para.touchEvent = (bool)(pData[offset++]);
			if(pData[offset++] != dt_enum)
				return dar_object_unavailable;
			para.clearChoice = pData[offset++];
			DB_Write_Normal(0,oadd,&para,sizeof(OOP_SEARCHPARAM_T));
			*rc	= dar_success;
		}
		break;
	case 9://每天周期搜表的配置
		if(oi == 0x6002)
		{
			OOP_TIMINGSEARCH_T cfg={0};
			uint8 byNum = 0,byIdx=0,byTmp;

			*rc	= dar_type_unmatched;
			if((pData[wOffset++] != dt_array))
				return FALSE;
			byNum = pData[wOffset++];
			cfg.nNum = min(3,byNum);
			for (byIdx=0;byIdx<byNum;byIdx++)
			{
				if( byIdx >= 2 )
					byTmp = 2;
				else
					byTmp = byIdx;
				if((pData[wOffset] != dt_structure)||(pData[wOffset+1] != 2))
					return FALSE;
				wOffset += 2;
				if(pData[wOffset++] != dt_time)
					return FALSE;
				wOffset	+= gdw698buf_TIME(&pData[wOffset],&cfg.period[byTmp].start,TD12);
				if(pData[wOffset++] != dt_long_unsigned)
					return FALSE;
				wOffset	+= gdw698Buf_long_unsigned(&pData[wOffset],&cfg.period[byTmp].time,TD12);
			}
			DB_Write_Normal(0,oadd,&cfg,sizeof(OOP_TIMINGSEARCH_T));
			*rc	= dar_success;
		}
		break;
	default:
		*rc	= dar_no_long_set_in_progress;
		break;
	}
	return ((*rc)	== dar_success);
}

DAR add_report_schemes(uint8 *pBuf)
{
uint32 offset=0,i,num;
OOP_PLAN_REPORT_T sch={0};

	if(pBuf[offset++] != dt_array)
		return dar_object_unavailable;
	offset	+= gdw698Buf_Num(&pBuf[offset],&num,TD12);
	for(i=0;i<num;i++)
	{
		if(gdw698Buf_Report_scheme(&pBuf[offset],&sch,TD12))
			add_sch698_report(&sch);
		offset	+= objGetDataLen((OBJ_DATA_TYPE)pBuf[offset],&pBuf[offset+1],MAX_NUM_NEST)+1;
	}
	return dar_success;
}

DAR del_report_schemes(uint8 *pBuf)
{
uint32 offset=0,i,num;
uint8 sch_no;

	if(pBuf[offset++] != dt_array)
		return dar_object_unavailable;
	offset	+= gdw698Buf_Num(&pBuf[offset],&num,TD12);
	for(i=0;i<num;i++)
	{
		offset++;
		offset	+= gdw698Buf_unsigned(&pBuf[offset],&sch_no,TD12);
		del_sch698_report(sch_no);
	}
	return dar_success;
}

DAR clear_report_schemes(uint8 *pBuf)
{
	DB_Delete_Normal(0xFFFF,0x601C0200);
	return dar_success;
}

DAR del_tran_meters(uint8 *pBuf)
{
uint32 offset=0,i,num;
uint8 sch_no;

	if(pBuf[offset++] != dt_array)
		return dar_object_unavailable;
	offset	+= gdw698Buf_Num(&pBuf[offset],&num,TD12);
	for(i=0;i<num;i++)
	{
		offset++;
		offset	+= gdw698Buf_unsigned(&pBuf[offset],&sch_no,TD12);
		DB_Delete_Normal(sch_no,0x601E0200)	;
		DB_Delete_Normal(sch_no,0x60200200)	;
	}
	return dar_success;
}

DAR clear_tran_meters(uint8 *pBuf)
{
	DB_Delete_Normal(0xFFFF,0x601E0200);
	DB_Delete_Normal(0xFFFF,0x60200200)	;
	return dar_success;
}

#if(VER_2022)
uint16 gdw698Buf_meter_secrect(uint8 *pBuf,OOP_PLAN_ENCRYPT_T *pcfg,TRANS_DIR td)
{
uint32 offset=0,i,tmp,wTmmp2;

	switch(td)
	{
	case TD12:
		if((pBuf[offset] != dt_structure) || (pBuf[offset+1] != 4))
			return dar_object_unavailable;
		offset	+= 2;
		if(pBuf[offset++] != dt_unsigned)
			return dar_object_unavailable;
		offset	+= gdw698Buf_unsigned(&pBuf[offset],&pcfg->planID,TD12);

		if(pBuf[offset++] != dt_unsigned)
			return dar_object_unavailable;
		offset	+= gdw698Buf_unsigned(&pBuf[offset],&pcfg->planType,TD12);

		if(pBuf[offset] != dt_structure || (pBuf[offset+1] != 2) )
			return dar_object_unavailable;
		offset += 2;
		if(pBuf[offset++] != dt_octet_str)
			return dar_object_unavailable;
		offset	+= gdw698Buf_Num(&pBuf[offset],&tmp,TD12);
		pcfg->endata.apdu.nNum = min(tmp,256);
		memcpy(pcfg->endata.apdu.value,&pBuf[offset],min(tmp,256));
		offset	+= tmp;
		if(pBuf[offset++] != dt_octet_str)
			return dar_object_unavailable;
		offset	+= gdw698Buf_Num(&pBuf[offset],&tmp,TD12);
		pcfg->endata.param.nNum = min(tmp,64);
		memcpy(pcfg->endata.param.value,&pBuf[offset],min(tmp,64));
		offset	+= tmp;

		if( pBuf[offset++] != dt_array )
			return dar_object_unavailable;
		offset	+= gdw698Buf_Num(&pBuf[offset],&wTmmp2,TD12);
		pcfg->config.nNum = wTmmp2;
		for(i=0;i<wTmmp2;i++)
		{
			if(pBuf[offset] != dt_structure || (pBuf[offset+1] != 2) )
				return dar_object_unavailable;
			offset += 2;
			if(pBuf[offset++] != dt_long_unsigned)
				return dar_object_unavailable;
			offset	+= gdw698Buf_long_unsigned(&pBuf[offset],&pcfg->config.meter[i].metid,TD12);
			if(pBuf[offset++] != dt_octet_str)
				return dar_object_unavailable;
			offset	+= gdw698Buf_Num(&pBuf[offset],&tmp,TD12);
			pcfg->config.meter[i].key.nNum = min(tmp,256);
			memcpy(pcfg->config.meter[i].key.value,&pBuf[offset],min(tmp,256));
			offset	+= tmp;
		}
		break;
	case TD21:
		pBuf[offset++] = dt_structure;
		pBuf[offset++] = 4;
		pBuf[offset++] = dt_unsigned;
		offset	+= gdw698Buf_unsigned(&pBuf[offset],&pcfg->planID,TD21);
		pBuf[offset++] = dt_unsigned;
		offset	+= gdw698Buf_unsigned(&pBuf[offset],&pcfg->planType,TD21);

		pBuf[offset++] = dt_structure;
		pBuf[offset++] = 2;
		pBuf[offset++] = dt_octet_str;
		tmp = pcfg->endata.param.nNum;
		offset	+= gdw698Buf_Num(&pBuf[offset],&tmp,TD21);
		memcpy(&pBuf[offset],pcfg->endata.param.value,tmp);
		offset	+= tmp;
		pBuf[offset++] = dt_octet_str;
		tmp = pcfg->endata.apdu.nNum;
		offset	+= gdw698Buf_Num(&pBuf[offset],&tmp,TD21);
		memcpy(&pBuf[offset],pcfg->endata.apdu.value,tmp);
		offset	+= tmp;

		pBuf[offset++] = dt_array;
		wTmmp2 = pcfg->config.nNum;
		offset	+= gdw698Buf_Num(&pBuf[offset],&wTmmp2,TD21);
		for(i=0;i<wTmmp2;i++)
		{
			pBuf[offset++] = dt_structure;
			pBuf[offset++] = 2;
			pBuf[offset++] = dt_long_unsigned;
			offset	+= gdw698Buf_long_unsigned(&pBuf[offset],&pcfg->config.meter[i].metid,TD21);
			pBuf[offset++] = dt_octet_str;
			tmp = pcfg->config.meter[i].key.nNum;
			offset	+= gdw698Buf_Num(&pBuf[offset],&tmp,TD21);
			memcpy(&pBuf[offset],pcfg->config.meter[i].key.value,tmp);
			offset	+= tmp;
		}
		break;
	}
	return offset;
}


DAR set_ex_cjRule(uint8 *pBuf)
{
OOP_PLAN_ENCRYPT_T cfg={0};
uint32 offset=0,i,num;

	if(pBuf[offset++] != dt_array)
		return dar_object_unavailable;
	offset	+= gdw698Buf_Num(&pBuf[offset],&num,TD12);
	for(i=0;i<num;i++)
	{
		if(gdw698Buf_meter_secrect(&pBuf[offset],&cfg,TD12)!=dar_object_unavailable)
			add_meter_secerit(&cfg);
		offset	+= objGetDataLen((OBJ_DATA_TYPE)pBuf[offset],&pBuf[offset+1],MAX_NUM_NEST)+1;
	}
	return dar_success;
}
#else
BOOL gdw698Buf_meter_secrect(uint8 *pBuf,OOP_PLAN_METER_SEC_T *pcfg,TRANS_DIR td)
{
uint32 offset=0,i,tmp,wTmmp2;

	if((pBuf[offset] != dt_structure) || (pBuf[offset+1] != 4))
		return dar_object_unavailable;
	offset	+= 2;
	if(pBuf[offset++] != dt_unsigned)
		return dar_object_unavailable;
	offset	+= gdw698Buf_unsigned(&pBuf[offset],&pcfg->planID,TD12);

	if(pBuf[offset++] != dt_unsigned)
		return dar_object_unavailable;
	offset	+= gdw698Buf_unsigned(&pBuf[offset],&pcfg->planType,TD12);
	if(pBuf[offset++] != dt_bit_string)
		return dar_object_unavailable;
	offset	+= gdw698Buf_Num(&pBuf[offset],&tmp,TD12);
	pcfg->byNum = (uint8)tmp;
	memcpy(pcfg->byContend,&pBuf[offset],tmp);
	offset  += tmp;

	if(pBuf[offset++] != dt_array)
		return dar_object_unavailable;
	offset	+= gdw698Buf_Num(&pBuf[offset],&tmp,TD12);

	for(i=0;i<tmp&&i<200;i++)
	{
		if(pBuf[offset++] != dt_structure || (pBuf[offset+1] != 2) )
			return dar_object_unavailable;
		if(pBuf[offset++] != dt_long_unsigned)
			return dar_object_unavailable;
		offset	+= gdw698Buf_long_unsigned(&pBuf[offset],&pcfg->recContent[i].wNo,TD12);
		if(pBuf[offset++] != dt_bit_string)
			return dar_object_unavailable;
		offset	+= gdw698Buf_Num(&pBuf[offset],&wTmmp2,TD12);
		pcfg->recContent[i].byLen = (uint8)wTmmp2;
		memcpy(&pcfg->recContent[i].metSecrect[0],&pBuf[offset],wTmmp2);
		offset  += wTmmp2;
	}
	return dar_success;
}


DAR set_ex_cjRule(uint8 *pBuf)
{
OOP_PLAN_METER_SEC_T cfg={0};
uint32 offset=0,i,num;

	if(pBuf[offset++] != dt_array)
		return dar_object_unavailable;
	offset	+= gdw698Buf_Num(&pBuf[offset],&num,TD12);
	for(i=0;i<num;i++)
	{
		if(gdw698Buf_meter_secrect(&pBuf[offset],&cfg,TD12)==dar_success)
			add_meter_secerit(&cfg);
		offset	+= objGetDataLen((OBJ_DATA_TYPE)pBuf[offset],&pBuf[offset+1],MAX_NUM_NEST)+1;
	}
	return dar_success;
}
#endif

DAR _set_gen_sch_CSD(uint8 *pBuf)
{
OOP_PLAN_NORMAL_T cfg={0};
uint32 offset=0,tmp,i,wCSDDatalen,wTmmp2;
uint8 sch_no;

	if((pBuf[offset] != dt_structure) || (pBuf[offset+1] != 2))
		return dar_object_unavailable;
	offset	+= 2;
	if(pBuf[offset++] != dt_unsigned)
		return dar_object_unavailable;
	offset	+= gdw698Buf_unsigned(&pBuf[offset],&sch_no,TD12);

	if(pBuf[offset++] != dt_array)
		return dar_object_unavailable;
	offset	+= gdw698Buf_Num(&pBuf[offset],&tmp,TD12);
	if(!read_sch698_gen(sch_no,&cfg))
		return dar_object_unavailable;

	wCSDDatalen	= 0;
	cfg.recdCol.num = 0;
	for(i=0;i<tmp&&i<OOP_MAX_CSDS;i++)
	{
		if(pBuf[offset++] != dt_CSD)
			return dar_object_unavailable;
		wTmmp2	= objGetDataLen(dt_CSD,&pBuf[offset],MAX_NUM_NEST);
		memcpy(&cfg.recdCol.csd[i],&pBuf[offset],wTmmp2);
		wCSDDatalen	+= wTmmp2;
		cfg.recdCol.num++;
		offset	+= wTmmp2;
	}
	cfg.planID	= sch_no;
	add_sch698_gen(&cfg);
	return dar_success;
}

DAR _set_gen_sch_MS(uint8 *pBuf)
{
	OOP_PLAN_NORMAL_T cfg={0};
	uint16 offset=0;
	uint8 sch_no;

	if((pBuf[offset] != dt_structure) || (pBuf[offset+1] != 2))
		return dar_object_unavailable;
	offset	+= 2;
	if(pBuf[offset++] != dt_unsigned)
		return dar_object_unavailable;
	offset	+= gdw698Buf_unsigned(&pBuf[offset],&sch_no,TD12);

	if(pBuf[offset++] != dt_MS)
		return dar_object_unavailable;
	read_sch698_gen(sch_no,&cfg);
	offset	+= (uint16)gdw698Buf_MSP(&pBuf[offset],&cfg.ms,TD12);
	cfg.planID	= sch_no;
	add_sch698_gen(&cfg);
	return dar_success;
}

DAR del_general_schemes(uint8 *pBuf)
{
uint32 offset=0,i,num;
uint8 sch_no;

	if(pBuf[offset++] != dt_array)
		return dar_object_unavailable;
	offset	+= gdw698Buf_Num(&pBuf[offset],&num,TD12);
	for(i=0;i<num;i++)
	{
		offset++;
		offset	+= gdw698Buf_unsigned(&pBuf[offset],&sch_no,TD12);
		del_sch698_gen(sch_no);
	}
	return dar_success;
}

DAR clear_general_schemes(uint8 *pBuf)
{
	del_sch698_gen(0xFFFF);
	return dar_success;
}

DAR add_event_schemes(uint8 *pBuf)
{
uint32 offset=0,i,num;
OOP_PLAN_EVENT_T sch;

	if(pBuf[offset++] != dt_array)
		return dar_object_unavailable;
	offset	+= gdw698Buf_Num(&pBuf[offset],&num,TD12);
	for(i=0;i<num;i++)
	{
		if(gdw698Buf_event_cjscheme(&pBuf[offset],&sch,TD12))
			add_sch698_event(&sch);
		offset	+= objGetDataLen((OBJ_DATA_TYPE)pBuf[offset],&pBuf[offset+1],MAX_NUM_NEST)+1;
	}
	return dar_success;
}

DAR del_event_schemes(uint8 *pBuf)
{
uint32 offset=0,i,num;
uint8 sch_no;

	if(pBuf[offset++] != dt_array)
		return dar_object_unavailable;
	offset	+= gdw698Buf_Num(&pBuf[offset],&num,TD12);
	for(i=0;i<num;i++)
	{
		offset++;
		offset	+= gdw698Buf_unsigned(&pBuf[offset],&sch_no,TD12);
		del_sch698_event(sch_no);
	}
	return dar_success;
}

DAR clear_event_schemes(uint8 *pBuf)
{
	DB_Delete_Normal(0xFFFF, 0x60160200);
	return dar_success;
}

DAR set_event_channel(uint8 *pBuf)
{
uint16 offset=0;
uint8 sch_no,i;
OOP_PLAN_EVENT_CHANNEL_T tChannel;

	if((pBuf[offset] != dt_structure)||(pBuf[offset+1] != 2))
		return dar_object_unavailable;
	offset	+= 2;
	if(pBuf[offset++] != dt_unsigned)
		return dar_object_unavailable;
	offset	+= gdw698Buf_unsigned(&pBuf[offset],&sch_no,TD12);
	if(pBuf[offset++] != dt_array)
		return dar_object_unavailable;
	tChannel.planID = sch_no;
	tChannel.channel.nNum = min(3,pBuf[offset++]);
	if(pBuf[offset++] != dt_OAD)
		return dar_object_unavailable;
	for (i=0;i<tChannel.channel.nNum;i++)
	{
		offset	+= gdw698buf_OAD(&pBuf[offset],&tChannel.channel.oad[i].value,TD12);
	}
	if( set_event_up_channal(sch_no, &tChannel) )
		return dar_success;
	return dar_object_unavailable;
}

DAR set_event_reportflag(uint8 *pBuf)
{
uint16 offset=0;
uint8 sch_no,status;

	if((pBuf[offset] != dt_structure)||(pBuf[offset+1] != 2))
		return dar_object_unavailable;
	offset	+= 2;
	if(pBuf[offset++] != dt_unsigned)
		return dar_object_unavailable;
	offset	+= gdw698Buf_unsigned(&pBuf[offset],&sch_no,TD12);
	if(pBuf[offset++] != dt_boolean)
		return dar_object_unavailable;
	status	= pBuf[offset];
	if (set_event_up_status(sch_no,status))
		return dar_success;
	return dar_object_unavailable;
}

DAR add_trans_schemes(uint8 *pBuf)
{
uint32 offset=0;
OOP_PLAN_TRANS_T sch;

//	if(pBuf[offset++] != dt_array)
	//	return dar_object_unavailable;
//	offset	+= gdw698Buf_Num(&pBuf[offset],&num,TD12);
//	for(i=0;i<num;i++)
	{
		if(gdw698Buf_trans_cjscheme(&pBuf[offset],&sch,TD12))
			add_sch698_trans(&sch);
		offset	+= objGetDataLen((OBJ_DATA_TYPE)pBuf[offset],&pBuf[offset+1],MAX_NUM_NEST)+1;
	}
	return dar_success;
}

DAR add_trans_schemes_tsa(uint8 *pBuf)
{
uint8 scheme_no = 0,j,k;
OOP_PLAN_TRANS_T *pschinfo;
uint32 offset = 0,num = 0;
bool bTmp = FALSE;

	if(pBuf[offset++] != dt_structure)
		return dar_object_unavailable;
	if(pBuf[offset++] != 4)
		return dar_object_unavailable;
	if(pBuf[offset++] != dt_unsigned)
		return dar_object_unavailable;
	scheme_no = pBuf[offset++];
	pschinfo = _pGetTransSch(scheme_no);
	if(pschinfo!=NULL)
	{
		uint16 wno = 	pschinfo->value.nNum;
		TSA sa;
		if(pBuf[offset++] != dt_TSA)
			return dar_object_unavailable;
		if(wno>OOP_MAX_TRANS_INFO)
			return dar_object_unavailable;
		offset	+= gdw698buf_TSA(&pBuf[offset],&sa,TD12,TRUE);
		for(j=0;j<wno;j++)
		{
			if( comp_TSA_addr(&pschinfo->value.info[j].addr,&sa)!=0 )
				continue;
			if((pBuf[offset] != dt_structure)||(pBuf[offset+1] != 4))
				return dar_object_unavailable;
			offset	+= 2;
			if(pBuf[offset++] != dt_boolean)
				return dar_object_unavailable;
            bTmp = (bool)(pschinfo->value.info[j].flag.bReport);
			offset	+= gdw698Buf_boolean(&pBuf[offset],&bTmp,TD12);
			if(pBuf[offset++] != dt_long_unsigned)
				return dar_object_unavailable;
			offset	+= gdw698Buf_long_unsigned(&pBuf[offset],&pschinfo->value.info[j].flag.nDelay,TD12);
			if(pBuf[offset++] != dt_enum)
				return dar_object_unavailable;
			pschinfo->value.info[j].flag.nCompare = pBuf[offset++];
			if((pBuf[offset] != dt_structure)||(pBuf[offset+1] != 3))
				return dar_object_unavailable;
			offset	+= 2;
			if(pBuf[offset++] != dt_unsigned)
				return dar_object_unavailable;
			offset	+= gdw698Buf_unsigned(&pBuf[offset],&pschinfo->value.info[j].flag.cmpParm.flag,TD12);
			if(pBuf[offset++] != dt_long_unsigned)
				return dar_object_unavailable;
			offset	+= gdw698Buf_long_unsigned(&pBuf[offset],&pschinfo->value.info[j].flag.cmpParm.start,TD12);
			if(pBuf[offset++] != dt_long_unsigned)
				return dar_object_unavailable;
			offset	+= gdw698Buf_long_unsigned(&pBuf[offset],&pschinfo->value.info[j].flag.cmpParm.len,TD12);
			if((pBuf[offset++] != dt_array))
				return dar_object_unavailable;
			offset	+= gdw698Buf_Num(&pBuf[offset],&num,TD12);
			//.pschinfo->value.info[j].cmd.nNum = (uint8)num;
			for(k=0;k<num;k++)
			{
				uint32 num2 = 0;
				if((pBuf[offset] != dt_structure)||(pBuf[offset+1] != 2))
					break;
				offset	+= 2;
				if(pBuf[offset++] != dt_unsigned)
					break;
				offset	+= gdw698Buf_unsigned(&pBuf[offset],&pschinfo->value.info[j].cmd.value[pschinfo->value.info[j].cmd.nNum].nIndex,TD12);
				if(pBuf[offset++] != dt_octet_str)
					break;
				offset	+= gdw698Buf_Num(&pBuf[offset],&num2,TD12);
				pschinfo->value.info[j].cmd.value[pschinfo->value.info[j].cmd.nNum].data.nNum = num2;
				memcpy(pschinfo->value.info[j].cmd.value[pschinfo->value.info[j].cmd.nNum].data.value,&pBuf[offset],num2);
				offset += num;
				pschinfo->value.info[j].cmd.nNum++;
			}
			add_sch698_trans(pschinfo);
			break;
		}
	}
	return dar_success;
}

DAR del_trans_schemes_tsa(uint8 *pBuf)
{
uint32 offset=0,i,num;
uint8 sch_no;
TSA sa;

// 	if(pBuf[offset++] != dt_array)
// 		return dar_object_unavailable;
// 	offset	+= gdw698Buf_Num(&pBuf[offset],&num,TD12);
// 	for(i=0;i<num;i++)
	{
		if(pBuf[offset++] != dt_structure)
			return dar_object_unavailable;
		if(pBuf[offset++] != 2)
			return dar_object_unavailable;
		if(pBuf[offset++] != dt_unsigned)
			return dar_object_unavailable;
		offset	+= gdw698Buf_unsigned(&pBuf[offset],&sch_no,TD12);

	 	if(pBuf[offset++] != dt_array)
			return dar_object_unavailable;
		offset	+= gdw698Buf_Num(&pBuf[offset],&num,TD12);
		for(i=0;i<num;i++)
		{
			if(pBuf[offset++] != dt_TSA)
				return dar_object_unavailable;
			offset	+= gdw698buf_TSA(&pBuf[offset],&sa,TD12,TRUE);
			del_sch698_trans(sch_no,&sa);
		}
	}
	return dar_success;
}

DAR del_trans_schemes(uint8 *pBuf)
{
uint32 offset=0,i,num;
uint8 sch_no;

	if(pBuf[offset++] != dt_array)
		return dar_object_unavailable;
	offset	+= gdw698Buf_Num(&pBuf[offset],&num,TD12);
	for(i=0;i<num;i++)
	{
		offset++;
		offset	+= gdw698Buf_unsigned(&pBuf[offset],&sch_no,TD12);
		del_sch698_trans(sch_no,NULL);
	}
	return dar_success;
}

DAR clear_trans_schemes(uint8 *pBuf)
{
uint16 byNo;

	for (byNo=1; byNo<=MAX_SCH_TRANS; byNo++)
	{
		del_sch698_trans((uint8)byNo,NULL);
	}
	return dar_success;
}

static DAR _install_container(uint8* pData)
{
OOP_INSTALL_CONTAINER_CLIENT_T container = { 0 };
uint32 temp;
uint16 wOffset = 0;

	if((pData[wOffset] != dt_structure) || (pData[wOffset + 1] != 5))
		return dar_object_unavailable;
	wOffset += 2;
	//容器名称
	if(pData[wOffset++] != dt_visible_string)
		return dar_object_unavailable;
	wOffset += gdw698Buf_Num(pData + wOffset, &temp, TD12);
	if(temp > (sizeof(container.containerName.value) - 1))
		return dar_object_unavailable;
	container.containerName.nNum = temp;
	memcpy(container.containerName.value, pData + wOffset, container.containerName.nNum);
	wOffset += temp;
	//应用名称
	if(pData[wOffset++] != dt_visible_string)
		return dar_object_unavailable;
	wOffset += gdw698Buf_Num(pData + wOffset, &temp, TD12);
	if(temp > (sizeof(container.appName.value) - 1))
		return dar_object_unavailable;
	container.appName.nNum = temp;
	memcpy(container.appName.value, pData + wOffset, container.appName.nNum);
	wOffset += temp;
	//容器镜像
	if(pData[wOffset] == dt_null)
		wOffset++;
	else 
	{
		container.bContainerImage = TRUE;
		if((pData[wOffset] != dt_structure) || (pData[wOffset + 1] != 2))
			return dar_object_unavailable;
		wOffset += 2;
		if(pData[wOffset++] != dt_visible_string)
			return dar_object_unavailable;
		wOffset += gdw698Buf_Num(pData + wOffset, &temp, TD12);
		if(temp > (sizeof(container.containerImage.imageName.value) - 1))
			return dar_scope_of_access_violated;
		container.containerImage.imageName.nNum = temp;
		memcpy(container.containerImage.imageName.value, pData + wOffset, container.containerImage.imageName.nNum);
		wOffset += temp;
		if(pData[wOffset++] != dt_visible_string)
			return dar_object_unavailable;
		wOffset += gdw698Buf_Num(pData + wOffset, &temp, TD12);
		if(temp > (sizeof(container.containerImage.imageSavePath.value) - 1))
			return dar_scope_of_access_violated;
		container.containerImage.imageSavePath.nNum = temp;
		memcpy(container.containerImage.imageSavePath.value, pData + wOffset, container.containerImage.imageSavePath.nNum);
		wOffset += temp;
	}
	//容器配置
	if((pData[wOffset] != dt_structure) || (pData[wOffset + 1] != 10))
		return dar_object_unavailable;
	wOffset += 2;
	if(pData[wOffset++] != dt_unsigned)
		return dar_object_unavailable;
	container.containerConfig.nCpu = pData[wOffset++];
	if(pData[wOffset++] != dt_long_unsigned)
		return dar_object_unavailable;
	wOffset += gdw698buf_WORD(pData + wOffset, &(container.containerConfig.cpuThreshold), TD12);
	if(pData[wOffset++] != dt_long_unsigned)
		return dar_object_unavailable;
	wOffset += gdw698buf_WORD(pData + wOffset, &(container.containerConfig.ramLimit), TD12);
	if(pData[wOffset++] != dt_long_unsigned)
		return dar_object_unavailable;
	wOffset += gdw698buf_WORD(pData + wOffset, &(container.containerConfig.ramThreshold), TD12);
	if(pData[wOffset++] != dt_long_unsigned)
		return dar_object_unavailable;
	wOffset += gdw698buf_WORD(pData + wOffset, &(container.containerConfig.memoryLimit), TD12);
	if(pData[wOffset++] != dt_long_unsigned)
		return dar_object_unavailable;
	wOffset += gdw698buf_WORD(pData + wOffset, &(container.containerConfig.memThreshold), TD12);

	if(pData[wOffset] == dt_null)
	{
		wOffset++;
		snprintf(container.containerConfig.hostFolder.value, sizeof(container.containerConfig.hostFolder.value) - 1, "/lib/hal_lib:/lib/hal_lib");
		container.containerConfig.hostFolder.nNum = strlen(container.containerConfig.hostFolder.value);
	}
	else 
	{
		if(pData[wOffset++] != dt_visible_string)
			return dar_object_unavailable;
		wOffset += gdw698Buf_Num(pData + wOffset, &temp, TD12);
		if(temp > (sizeof(container.containerConfig.hostFolder.value) - 1))
			return dar_scope_of_access_violated;
		container.containerConfig.hostFolder.nNum = temp;
		memcpy(container.containerConfig.hostFolder.value, pData + wOffset, container.containerConfig.hostFolder.nNum);
		wOffset += temp;
	}
	if(pData[wOffset] == dt_null)
		wOffset++;
	else 
	{
		if(pData[wOffset++] != dt_visible_string)
			return dar_object_unavailable;
		wOffset += gdw698Buf_Num(pData + wOffset, &temp, TD12);
		if(temp > (sizeof(container.containerConfig.appSavePath.value) - 1))
			return dar_scope_of_access_violated;
		container.containerConfig.appSavePath.nNum = temp;
		memcpy(container.containerConfig.appSavePath.value, pData + wOffset, container.containerConfig.appSavePath.nNum);
		wOffset += temp;
	}
	if(pData[wOffset] == dt_null)
		wOffset++;
	else
	{
		if(pData[wOffset++] != dt_visible_string)
			return dar_object_unavailable;
		wOffset += gdw698Buf_Num(pData + wOffset, &temp, TD12);
		if(temp > (sizeof(container.containerConfig.hwItf.value) - 1))
			return dar_scope_of_access_violated;
		container.containerConfig.hwItf.nNum = temp;
		memcpy(container.containerConfig.hwItf.value, pData + wOffset, container.containerConfig.hwItf.nNum);
		wOffset += temp;
	}
	if(pData[wOffset] == dt_null)
		wOffset++;
	else
	{
		if(pData[wOffset++] != dt_visible_string)
			return dar_object_unavailable;
		wOffset += gdw698Buf_Num(pData + wOffset, &temp, TD12);
		if(temp > (sizeof(container.containerConfig.portConfig.value) - 1))
			return dar_scope_of_access_violated;
		container.containerConfig.portConfig.nNum = temp;
		memcpy(container.containerConfig.portConfig.value, pData + wOffset, container.containerConfig.portConfig.nNum);
		wOffset += temp;
	}
	//应用信息
	if(pData[wOffset] != dt_null)
	{
		container.bAppInfo = TRUE;
		if((pData[wOffset] != dt_structure) || (pData[wOffset + 1] != 3))
			return dar_object_unavailable;
		wOffset += 2;
		if(pData[wOffset++] != dt_visible_string)
			return dar_object_unavailable;
		wOffset += gdw698Buf_Num(pData + wOffset, &temp, TD12);
		if(temp > (sizeof(container.appInfo.appVersion.value) - 1))
			return dar_scope_of_access_violated;
		container.appInfo.appVersion.nNum = temp;
		memcpy(container.appInfo.appVersion.value, pData + wOffset, container.appInfo.appVersion.nNum);
		wOffset += temp;
		if((pData[wOffset] != dt_structure) || (pData[wOffset + 1] != 6))
			return dar_object_unavailable;
		wOffset += 2;
		if(pData[wOffset++] != dt_visible_string)
			return dar_object_unavailable;
		wOffset += gdw698Buf_Num(pData + wOffset, &temp, TD12);
		if(temp > (sizeof(container.appInfo.fileInfo.fileName.value) - 1))
			return dar_scope_of_access_violated;
		container.appInfo.fileInfo.fileName.nNum = temp;
		memcpy(container.appInfo.fileInfo.fileName.value, pData + wOffset, container.appInfo.fileInfo.fileName.nNum);
		wOffset += temp;
		if(pData[wOffset] == dt_null)
			wOffset++;
		else
		{
			if(pData[wOffset++] != dt_visible_string)
				return dar_object_unavailable;
			wOffset += gdw698Buf_Num(pData + wOffset, &temp, TD12);
			if(temp > (sizeof(container.appInfo.fileInfo.fileType.value) - 1))
				return dar_scope_of_access_violated;
			container.appInfo.fileInfo.fileType.nNum = temp;
			memcpy(container.appInfo.fileInfo.fileType.value, pData + wOffset, container.appInfo.fileInfo.fileType.nNum);
			wOffset += temp;
		}
		if(pData[wOffset++] != dt_visible_string)
			return dar_object_unavailable;
		wOffset += gdw698Buf_Num(pData + wOffset, &temp, TD12);
		if(temp > (sizeof(container.appInfo.fileInfo.filePath.value) - 1))
			return dar_scope_of_access_violated;
		container.appInfo.fileInfo.filePath.nNum = temp;
		memcpy(container.appInfo.fileInfo.filePath.value, pData + wOffset, container.appInfo.fileInfo.filePath.nNum);
		wOffset += temp;
		if(pData[wOffset] == dt_null)
			wOffset++;
		else
		{
			if(pData[wOffset++] != dt_double_long_unsigned)
				return dar_object_unavailable;
			wOffset += gdw698buf_DWORD(pData + wOffset, &(container.appInfo.fileInfo.dwFileSize), TD12);
		}
		if(pData[wOffset] == dt_null)
			wOffset++;
		else
		{
			if(pData[wOffset++] != dt_octet_str)
				return dar_object_unavailable;
			wOffset += gdw698Buf_Num(pData + wOffset, &temp, TD12);
			if(temp > (sizeof(container.appInfo.fileInfo.md5.value) - 1))
				return dar_scope_of_access_violated;
			container.appInfo.fileInfo.md5.nNum = temp;
			memcpy(container.appInfo.fileInfo.md5.value, pData + wOffset, container.appInfo.fileInfo.md5.nNum);
			wOffset += temp;
		}
		if(pData[wOffset] == dt_null)
			wOffset++;
		else
		{
			if((pData[wOffset] != dt_structure) || (pData[wOffset + 1] != 4))
				return dar_object_unavailable;
			wOffset += 2;
			
			if(pData[wOffset++] != dt_visible_string)
				return dar_object_unavailable;
			wOffset += gdw698Buf_Num(pData + wOffset, &temp, TD12);
			if(temp > (sizeof(container.appInfo.fileInfo.signInfo.fileName.value) - 1))
				return dar_scope_of_access_violated;
			container.appInfo.fileInfo.signInfo.fileName.nNum = temp;
			memcpy(container.appInfo.fileInfo.signInfo.fileName.value, pData + wOffset, container.appInfo.fileInfo.signInfo.fileName.nNum);
			wOffset += temp;
			if(pData[wOffset++] != dt_visible_string)
				return dar_object_unavailable;
			wOffset += gdw698Buf_Num(pData + wOffset, &temp, TD12);
			if(temp > (sizeof(container.appInfo.fileInfo.signInfo.filePath.value) - 1))
				return dar_scope_of_access_violated;
			container.appInfo.fileInfo.signInfo.filePath.nNum = temp;
			memcpy(container.appInfo.fileInfo.signInfo.filePath.value, pData + wOffset, container.appInfo.fileInfo.signInfo.filePath.nNum);
			wOffset += temp;
			if(pData[wOffset++] != dt_double_long_unsigned)
				return dar_object_unavailable;
			wOffset += gdw698buf_DWORD(pData + wOffset, &(container.appInfo.fileInfo.signInfo.dwFileSize), TD12);
			if(pData[wOffset++] != dt_octet_str)
				return dar_object_unavailable;
			wOffset += gdw698Buf_Num(pData + wOffset, &temp, TD12);
			if(temp > (sizeof(container.appInfo.fileInfo.signInfo.md5.value) - 1))
				return dar_scope_of_access_violated;
			container.appInfo.fileInfo.signInfo.md5.nNum = temp;
			memcpy(container.appInfo.fileInfo.signInfo.md5.value, pData + wOffset, container.appInfo.fileInfo.signInfo.md5.nNum);
			wOffset += temp;
			//判断是否有签证信息
			if((container.appInfo.fileInfo.signInfo.filePath.nNum > 0) && (container.appInfo.fileInfo.signInfo.dwFileSize > 0)
				&& (container.appInfo.fileInfo.signInfo.md5.nNum > 0))
				container.appInfo.fileInfo.bSignInfo = TRUE;
		}
		
		if((pData[wOffset] != dt_structure) || (pData[wOffset + 1] != 4))
			return dar_object_unavailable;
		wOffset += 2;
		if(pData[wOffset++] != dt_unsigned)
			return dar_object_unavailable;
		container.appInfo.appConfig.nCpu = pData[wOffset++];
		if(pData[wOffset++] != dt_long_unsigned)
			return dar_object_unavailable;
		wOffset += gdw698buf_WORD(pData + wOffset, &(container.appInfo.appConfig.cpuThreshold), TD12);
		if(pData[wOffset++] != dt_long_unsigned)
			return dar_object_unavailable;
		wOffset += gdw698buf_WORD(pData + wOffset, &(container.appInfo.appConfig.ramLimit), TD12);
		if(pData[wOffset++] != dt_long_unsigned)
			return dar_object_unavailable;
		wOffset += gdw698buf_WORD(pData + wOffset, &(container.appInfo.appConfig.ramThreshold), TD12);
	}
	
	if(!iotManager_InstallContainer(&container))
		return dar_other_reason;
	return dar_success;
}

static DAR _install_app(uint8* pBuf)
{
OOP_APP_INFO_CLIENT_T appInfo = { 0 };
uint32 temp;
uint16 wOffset = 0;
char szContainer[256] = { 0}, szApp[256] = { 0 };

	if((dt_structure != pBuf[wOffset]) || (3 != pBuf[wOffset + 1]))
		return dar_object_unavailable;
	wOffset += 2;
	//容器名称
	if(dt_visible_string != pBuf[wOffset++])
		return dar_object_unavailable;
	wOffset += gdw698Buf_Num(pBuf + wOffset, &temp, TD12);
	if(temp > (sizeof(szContainer) - 1))
		return dar_object_unavailable;
	memcpy(szContainer, pBuf + wOffset, temp);
	wOffset += temp;
	//应用名称
	if(dt_visible_string != pBuf[wOffset++])
		return dar_object_unavailable;
	wOffset += gdw698Buf_Num(pBuf + wOffset, &temp, TD12);
	if(temp > (sizeof(szApp) - 1))
		return dar_object_unavailable;
	memcpy(szApp, pBuf + wOffset, temp);
	wOffset += temp;
	//应用信息
	if((dt_structure != pBuf[wOffset]) || (3 != pBuf[wOffset + 1]))
		return dar_object_unavailable;
	wOffset += 2;
	//应用版本
	if(dt_visible_string != pBuf[wOffset++])
		return dar_object_unavailable;
	wOffset += gdw698Buf_Num(pBuf + wOffset, &temp, TD12);
	if(temp > (sizeof(appInfo.appVersion.value) - 1))
		return dar_object_unavailable;
	memcpy(appInfo.appVersion.value, pBuf + wOffset, temp);
	appInfo.appVersion.nNum = temp;
	wOffset += temp;
	//file-info
	if((dt_structure != pBuf[wOffset]) || (6 != pBuf[wOffset + 1]))
		return dar_object_unavailable;
	wOffset += 2;
	if(dt_visible_string != pBuf[wOffset++])
		return dar_object_unavailable;
	wOffset += gdw698Buf_Num(pBuf + wOffset, &temp, TD12);
	if(temp > (sizeof(appInfo.fileInfo.fileName.value) - 1))
		return dar_object_unavailable;
	memcpy(appInfo.fileInfo.fileName.value, pBuf + wOffset, temp);
	appInfo.fileInfo.fileName.nNum = temp;
	wOffset += temp;
	if(dt_null == pBuf[wOffset])
		wOffset++;
	else
	{	
		if(dt_visible_string != pBuf[wOffset++])
			return dar_object_unavailable;
		wOffset += gdw698Buf_Num(pBuf + wOffset, &temp, TD12);
		if(temp > (sizeof(appInfo.fileInfo.fileType.value) - 1))
			return dar_object_unavailable;
		memcpy(appInfo.fileInfo.fileType.value, pBuf + wOffset, temp);
		appInfo.fileInfo.fileType.nNum = temp;
		wOffset += temp;
	}
	if(dt_visible_string != pBuf[wOffset++])
		return dar_object_unavailable;
	wOffset += gdw698Buf_Num(pBuf + wOffset, &temp, TD12);
	if(temp > (sizeof(appInfo.fileInfo.filePath.value) - 1))
		return dar_object_unavailable;
	memcpy(appInfo.fileInfo.filePath.value, pBuf + wOffset, temp);
	appInfo.fileInfo.filePath.nNum = temp;
	wOffset += temp;
	if(dt_null == pBuf[wOffset])
		wOffset++;
	else
	{
		if(dt_double_long_unsigned != pBuf[wOffset++])
			return dar_object_unavailable;
		wOffset += gdw698buf_DWORD(pBuf + wOffset, &(appInfo.fileInfo.dwFileSize), TD12);
	}
	if(dt_null == pBuf[wOffset])
		wOffset++;
	else
	{
		if(dt_octet_str != pBuf[wOffset++])
			return dar_object_unavailable;
		wOffset += gdw698Buf_Num(pBuf + wOffset, &temp, TD12);
		if(temp > (sizeof(appInfo.fileInfo.md5.value) - 1))
			return dar_object_unavailable;
		memcpy(appInfo.fileInfo.md5.value, pBuf + wOffset, temp);
		appInfo.fileInfo.md5.nNum = temp;
		wOffset += temp;
	}
	if(dt_null == pBuf[wOffset])
		wOffset++;
	else
	{
		if((dt_structure != pBuf[wOffset]) || (4 != pBuf[wOffset + 1]))
			return dar_object_unavailable;
		wOffset += 2;
		
		if(dt_visible_string != pBuf[wOffset++])
			return dar_object_unavailable;
		wOffset += gdw698Buf_Num(pBuf + wOffset, &temp, TD12);
		if(temp > (sizeof(appInfo.fileInfo.signInfo.fileName.value) - 1))
			return dar_object_unavailable;
		memcpy(appInfo.fileInfo.signInfo.fileName.value, pBuf + wOffset, temp);
		appInfo.fileInfo.signInfo.fileName.nNum = temp;
		wOffset += temp;
		if(dt_visible_string != pBuf[wOffset++])
			return dar_object_unavailable;
		wOffset += gdw698Buf_Num(pBuf + wOffset, &temp, TD12);
		if(temp > (sizeof(appInfo.fileInfo.signInfo.filePath.value) - 1))
			return dar_object_unavailable;
		memcpy(appInfo.fileInfo.signInfo.filePath.value, pBuf + wOffset, temp);
		appInfo.fileInfo.signInfo.filePath.nNum = temp;
		wOffset += temp;
		if(dt_double_long_unsigned != pBuf[wOffset++])
			return dar_object_unavailable;
		wOffset += gdw698buf_DWORD(pBuf + wOffset, &(appInfo.fileInfo.signInfo.dwFileSize), TD12);
		if(dt_octet_str != pBuf[wOffset++])
			return dar_object_unavailable;
		wOffset += gdw698Buf_Num(pBuf + wOffset, &temp, TD12);
		if(temp > (sizeof(appInfo.fileInfo.signInfo.md5.value) - 1))
			return dar_object_unavailable;
		memcpy(appInfo.fileInfo.signInfo.md5.value, pBuf + wOffset, temp);
		appInfo.fileInfo.signInfo.md5.nNum = temp;
		wOffset += temp;
		//判断是否有签证信息
		if((appInfo.fileInfo.signInfo.filePath.nNum > 0) && (appInfo.fileInfo.signInfo.dwFileSize > 0) && (appInfo.fileInfo.signInfo.md5.nNum > 0))
			appInfo.fileInfo.bSignInfo = TRUE;
	}
	//app-config
	if(dt_null == pBuf[wOffset])
		wOffset++;
	else
	{
		if((dt_structure != pBuf[wOffset]) || (4 != pBuf[wOffset + 1]))
			return dar_object_unavailable;
		wOffset += 2;
		if(dt_unsigned != pBuf[wOffset++])
			return dar_object_unavailable;
		appInfo.appConfig.nCpu = pBuf[wOffset++];
		if(dt_long_unsigned != pBuf[wOffset++])
			return dar_object_unavailable;
		wOffset += gdw698Buf_long_unsigned(pBuf + wOffset, &(appInfo.appConfig.cpuThreshold), TD12);
		if(dt_long_unsigned != pBuf[wOffset++])
			return dar_object_unavailable;
		wOffset += gdw698Buf_long_unsigned(pBuf + wOffset, &(appInfo.appConfig.ramLimit), TD12);
		if(dt_long_unsigned != pBuf[wOffset++])
			return dar_object_unavailable;
		wOffset += gdw698Buf_long_unsigned(pBuf + wOffset, &(appInfo.appConfig.ramThreshold), TD12);
	}

	if(!iotManager_InstallApp(szContainer, szApp, &appInfo))
		return dar_other_reason;
	return dar_success;
}

BOOL _Class11_action_127(uint32 oadd,uint8 *pData,uint8 *pOutData,uint32 *poutLen)
{
uint16 oi=HIWORD(oadd),wTmp;
BOOL bRc=TRUE;
uint16 wOffset=0;

	if(oi == 0x6000)
	{
		OOP_METER_T cfg ={0};
		wTmp	= gdw698Buf_meter_cfg(pData,&cfg,TD12);
		if(wTmp)
			bRc = add_meter_cfg(&cfg);
		else
			bRc	= FALSE;
	}
	else if(oi == 0x6002)
	{
		if(pData[0] != dt_long_unsigned)
			return dar_object_unavailable;
		if( !startSearchMeter(MW(pData[1],pData[2])) )
			bRc	= FALSE;
	}
	else if(oi == 0x6014)
	{
		DAR ar;
		ar	= add_general_schemes(pData);
		bRc	= (ar == dar_success);
	}
	else if(oi == 0x6016)
	{
		DAR ar;
		ar	= add_event_schemes(pData);
		bRc	= (ar == dar_success);
	}
	else if(oi == 0x6018)
	{
		DAR ar;
		ar	= add_trans_schemes(pData);
		bRc	= (ar == dar_success);
	}
	else if(oi == 0x601C)
	{
		DAR ar;
		ar	= add_report_schemes(pData);
		bRc	= (ar == dar_success);
	}
	else if(oi == 0x601E)
	{
		DAR ar;
		ar	= set_ex_cjRule(pData);
		bRc	= (ar == dar_success);
	}
	else if(oi == 0x7300)
	{
		DAR ar;
		ar	= _install_container(pData);
		bRc = (ar == dar_success);
	}
	else if(oi == 0x7301)
	{
		DAR ar;
		ar = _install_app(pData);
		bRc = (ar == dar_success);
	}
	else if((oi == 0x8003)||(oi == 0x8004))
	{
		DATETIME_S dTime;
		TTime tTime;
		uint32 dwTime,dwLen;
		uint8 byBNo;
		if((pData[wOffset] != dt_structure)||(pData[wOffset+1] != 3))
			return FALSE;
		wOffset	+= 2;
		if(pData[wOffset++] != dt_unsigned)
			return FALSE;
		wOffset	+= gdw698Buf_unsigned(&pData[wOffset],&byBNo,TD12);
		if(pData[wOffset++] != dt_datetime_s)
			return FALSE;
		wOffset	+= gdw698buf_DATETIME_S(&pData[wOffset],&dTime,TD12);
		DATETIME_S_Time(&dTime,&tTime,TD12);
		dwTime	= Time2Sec(&tTime);
		if(pData[wOffset++] != dt_visible_string)
			return FALSE;
		wOffset	+= (uint16)gdw698Buf_Num(&pData[wOffset],&dwLen,TD12);
		if(dwLen > 200)
			dwLen	= 200;
		chinaInfoWrite((uint8)(oi-0x8003),byBNo,dwTime,FALSE,(char*)&pData[wOffset],(uint8)dwLen);
	}
	return bRc;
}

static DAR _modify_container_config(uint8* pBuf)
{
OOP_CONTAINER_CONFIG_CLIENT_T config = { 0 };
char szName[256] = { 0 };
uint16 wLen = 0;
uint32 temp = 0;

	if((pBuf[wLen] != dt_structure) || (pBuf[wLen + 1] != 2))
		return dar_object_unavailable;
	wLen += 2;
	//容器名称
	if(pBuf[wLen++] != dt_visible_string)
		return dar_object_unavailable;
	wLen += gdw698Buf_Num(pBuf + wLen, &temp, TD12);
	if(temp > (sizeof(szName) - 1))
		return dar_scope_of_access_violated;
	memcpy(szName, pBuf + wLen, temp);
	wLen += temp;
	//容器配置
	if((pBuf[wLen] != dt_structure) || (pBuf[wLen + 1] != 10))
		return dar_object_unavailable;
	wLen += 2;

	if(pBuf[wLen++] != dt_unsigned)
		return dar_object_unavailable;
	config.nCpu = pBuf[wLen++];
	if(pBuf[wLen++] != dt_long_unsigned)
		return dar_object_unavailable;
	wLen += gdw698Buf_long_unsigned(pBuf + wLen, &(config.cpuThreshold), TD12);
	if(pBuf[wLen++] != dt_long_unsigned)
		return dar_object_unavailable;
	wLen += gdw698Buf_long_unsigned(pBuf + wLen, &(config.ramLimit), TD12);
	if(pBuf[wLen++] != dt_long_unsigned)
		return dar_object_unavailable;
	wLen += gdw698Buf_long_unsigned(pBuf + wLen, &(config.ramThreshold), TD12);
	if(pBuf[wLen++] != dt_long_unsigned)
		return dar_object_unavailable;
	wLen += gdw698Buf_long_unsigned(pBuf + wLen, &(config.memoryLimit), TD12);
	if(pBuf[wLen++] != dt_long_unsigned)
		return dar_object_unavailable;
	wLen += gdw698Buf_long_unsigned(pBuf + wLen, &(config.memThreshold), TD12);
	if(pBuf[wLen] == dt_null)
		wLen++;
	else
	{
		if(pBuf[wLen++] != dt_visible_string)
			return dar_object_unavailable;
		wLen += gdw698Buf_Num(pBuf + wLen, &temp, TD12);
		if(temp > (sizeof(config.hostFolder.value) - 1))
			return dar_scope_of_access_violated;
		config.hostFolder.nNum = temp;
		memcpy(config.hostFolder.value, pBuf + wLen, config.hostFolder.nNum);
		wLen += temp;
	}
	if(pBuf[wLen] == dt_null)
		wLen++;
	else
	{
		if(pBuf[wLen++] != dt_visible_string)
			return dar_object_unavailable;
		wLen += gdw698Buf_Num(pBuf + wLen, &temp, TD12);
		if(temp > (sizeof(config.appSavePath.value) - 1))
			return dar_scope_of_access_violated;
		config.appSavePath.nNum = temp;
		memcpy(config.appSavePath.value, pBuf + wLen, config.appSavePath.nNum);
		wLen += temp;
	}
	if(pBuf[wLen] == dt_null)
		wLen++;
	else
	{
		if(pBuf[wLen++] != dt_visible_string)
			return dar_object_unavailable;
		wLen += gdw698Buf_Num(pBuf + wLen, &temp, TD12);
		if(temp > (sizeof(config.hwItf.value) - 1))
			return dar_scope_of_access_violated;
		config.hwItf.nNum = temp;
		memcpy(config.hwItf.value, pBuf + wLen, config.hwItf.nNum);
		wLen += temp;
	}
	if(pBuf[wLen] == dt_null)
		wLen++;
	else
	{
		if(pBuf[wLen++] != dt_visible_string)
			return dar_object_unavailable;
		wLen += gdw698Buf_Num(pBuf + wLen, &temp, TD12);
		if(temp > (sizeof(config.portConfig.value) - 1))
			return dar_scope_of_access_violated;
		config.portConfig.nNum = temp;
		memcpy(config.portConfig.value, pBuf + wLen, config.portConfig.nNum);
		wLen += temp;
	}
	if(!iotManager_ConfigContainer(szName, &config))
		return dar_other_reason;
	return dar_success;
}

static DAR _start_app_operate(uint8* pBuf)
{
char szContainer[256] = { 0 }, szApp[256] = { 0 };
uint16 wLen = 0;
uint32 temp = 0;

	if((pBuf[wLen] != dt_structure) || (pBuf[wLen + 1] != 2))
		return dar_object_unavailable;
	wLen += 2;
	//容器名称
	if(pBuf[wLen++] != dt_visible_string)
		return dar_object_unavailable;
	wLen += gdw698Buf_Num(pBuf + wLen, &temp, TD12);
	if(temp > (sizeof(szContainer) - 1))
		return dar_scope_of_access_violated;
	memcpy(szContainer, pBuf + wLen, temp);
	wLen += temp;
	//应用名称
	if(pBuf[wLen++] != dt_visible_string)
		return dar_object_unavailable;
	wLen += gdw698Buf_Num(pBuf + wLen, &temp, TD12);
	if(temp > (sizeof(szApp) - 1))
		return dar_scope_of_access_violated;
	memcpy(szApp, pBuf + wLen, temp);
	wLen += temp;

	if(iotManager_OperateApp(szContainer, szApp, 0))
		return dar_success;
	return dar_other_reason;
}

static DAR _stop_app_operate(uint8* pBuf)
{
char szContainer[256] = { 0 }, szApp[256] = { 0 };
uint16 wLen = 0;
uint32 temp = 0;

	if((pBuf[wLen] != dt_structure) || (pBuf[wLen + 1] != 2))
		return dar_object_unavailable;
	wLen += 2;
	//容器名称
	if(pBuf[wLen++] != dt_visible_string)
		return dar_object_unavailable;
	wLen += gdw698Buf_Num(pBuf + wLen, &temp, TD12);
	if(temp > (sizeof(szContainer) - 1))
		return dar_scope_of_access_violated;
	memcpy(szContainer, pBuf + wLen, temp);
	wLen += temp;
	//应用名称
	if(pBuf[wLen++] != dt_visible_string)
		return dar_object_unavailable;
	wLen += gdw698Buf_Num(pBuf + wLen, &temp, TD12);
	if(temp > (sizeof(szApp) - 1))
		return dar_scope_of_access_violated;
	memcpy(szApp, pBuf + wLen, temp);
	wLen += temp;

	if(iotManager_OperateApp(szContainer, szApp, 1))
		return dar_success;
	return dar_other_reason;
}

static DAR _uninstall_app_operate(uint8* pBuf)
{
char szContainer[256] = { 0 }, szApp[256] = { 0 };
uint16 wLen = 0;
uint32 temp = 0;

	if((pBuf[wLen] != dt_structure) || (pBuf[wLen + 1] != 2))
		return dar_object_unavailable;
	wLen += 2;
	//容器名称
	if(pBuf[wLen++] != dt_visible_string)
		return dar_object_unavailable;
	wLen += gdw698Buf_Num(pBuf + wLen, &temp, TD12);
	if(temp > (sizeof(szContainer) - 1))
		return dar_scope_of_access_violated;
	memcpy(szContainer, pBuf + wLen, temp);
	wLen += temp;
	//应用名称
	if(pBuf[wLen++] != dt_visible_string)
		return dar_object_unavailable;
	wLen += gdw698Buf_Num(pBuf + wLen, &temp, TD12);
	if(temp > (sizeof(szApp) - 1))
		return dar_scope_of_access_violated;
	memcpy(szApp, pBuf + wLen, temp);
	wLen += temp;

	if(iotManager_OperateApp(szContainer, szApp, 2))
		return dar_success;
	return dar_other_reason;
}

static DAR _enable_app_operate(uint8* pBuf)
{
char szContainer[256] = { 0 }, szApp[256] = { 0 };
uint16 wLen = 0;
uint32 temp = 0;

	if((pBuf[wLen] != dt_structure) || (pBuf[wLen + 1] != 2))
		return dar_object_unavailable;
	wLen += 2;
	//容器名称
	if(pBuf[wLen++] != dt_visible_string)
		return dar_object_unavailable;
	wLen += gdw698Buf_Num(pBuf + wLen, &temp, TD12);
	if(temp > (sizeof(szContainer) - 1))
		return dar_scope_of_access_violated;
	memcpy(szContainer, pBuf + wLen, temp);
	wLen += temp;
	//应用名称
	if(pBuf[wLen++] != dt_visible_string)
		return dar_object_unavailable;
	wLen += gdw698Buf_Num(pBuf + wLen, &temp, TD12);
	if(temp > (sizeof(szApp) - 1))
		return dar_scope_of_access_violated;
	memcpy(szApp, pBuf + wLen, temp);
	wLen += temp;

	if(iotManager_OperateApp(szContainer, szApp, 3))
		return dar_success;
	return dar_other_reason;
}

static DAR _disable_app_operate(uint8* pBuf)
{
char szContainer[256] = { 0 }, szApp[256] = { 0 };
uint16 wLen = 0;
uint32 temp = 0;

	if((pBuf[wLen] != dt_structure) || (pBuf[wLen + 1] != 2))
		return dar_object_unavailable;
	wLen += 2;
	//容器名称
	if(pBuf[wLen++] != dt_visible_string)
		return dar_object_unavailable;
	wLen += gdw698Buf_Num(pBuf + wLen, &temp, TD12);
	if(temp > (sizeof(szContainer) - 1))
		return dar_scope_of_access_violated;
	memcpy(szContainer, pBuf + wLen, temp);
	wLen += temp;
	//应用名称
	if(pBuf[wLen++] != dt_visible_string)
		return dar_object_unavailable;
	wLen += gdw698Buf_Num(pBuf + wLen, &temp, TD12);
	if(temp > (sizeof(szApp) - 1))
		return dar_scope_of_access_violated;
	memcpy(szApp, pBuf + wLen, temp);
	wLen += temp;

	if(iotManager_OperateApp(szContainer, szApp, 4))
		return dar_success;
	return dar_other_reason;
}

static DAR _modify_app_config(uint8* pBuf)
{
OOP_APP_CONFIG_CLIENT_T config = { 0 };
char szContainer[256] = { 0 }, szApp[256] = { 0 };
uint16 wLen = 0;
uint32 temp = 0;

	if((pBuf[wLen] != dt_structure) || (pBuf[wLen + 1] != 3))
		return dar_object_unavailable;
	wLen += 2;
	//容器名称
	if(pBuf[wLen++] != dt_visible_string)
		return dar_object_unavailable;
	wLen += gdw698Buf_Num(pBuf + wLen, &temp, TD12);
	if(temp > (sizeof(szContainer) - 1))
		return dar_scope_of_access_violated;
	memcpy(szContainer, pBuf + wLen, temp);
	wLen += temp;
	//应用名称
	if(pBuf[wLen++] != dt_visible_string)
		return dar_object_unavailable;
	wLen += gdw698Buf_Num(pBuf + wLen, &temp, TD12);
	if(temp > (sizeof(szApp) - 1))
		return dar_scope_of_access_violated;
	memcpy(szApp, pBuf + wLen, temp);
	wLen += temp;
	//应用配置
	if((pBuf[wLen] != dt_structure) || (pBuf[wLen + 1] != 4))
		return dar_object_unavailable;
	wLen += 2;

	if(dt_unsigned != pBuf[wLen++])
		return dar_object_unavailable;
	config.nCpu = pBuf[wLen++];
	if(dt_long_unsigned != pBuf[wLen++])
		return dar_object_unavailable;
	wLen += gdw698Buf_long_unsigned(pBuf + wLen, &(config.cpuThreshold), TD12);
	if(dt_long_unsigned != pBuf[wLen++])
		return dar_object_unavailable;
	wLen += gdw698Buf_long_unsigned(pBuf + wLen, &(config.ramLimit), TD12);
	if(dt_long_unsigned != pBuf[wLen++])
		return dar_object_unavailable;
	wLen += gdw698Buf_long_unsigned(pBuf + wLen, &(config.ramThreshold), TD12);

	if(iotManager_ConfigApp(szContainer, szApp, &config))
		return dar_success;
	return dar_other_reason;
}

static DAR _download_app_license(uint8* pBuf)
{
OOPM_APP_LICENSE_CLIENT_T license = { 0 };
uint32 temp = 0, i = 0;
uint16 wLen = 0;

	if(dt_array != pBuf[wLen++])
		return dar_object_unavailable;
	wLen += gdw698Buf_Num(pBuf + wLen, &temp, TD12);

	if(temp > OOP_MAX_APP_LICENSE)
		return dar_scope_of_access_violated;
	license.nNum = temp;
	for(i = 0; i < license.nNum; i++)
	{
		if((dt_structure != pBuf[wLen]) || (3 != pBuf[wLen + 1]))
			return dar_object_unavailable;
		wLen += 2;
		//应用编号
		if(dt_visible_string != pBuf[wLen++])
			return dar_object_unavailable;
		wLen += gdw698Buf_Num(pBuf + wLen, &temp, TD12);
		if(temp > (sizeof(license.lics[i].szAppNO.value) - 1))
			return dar_object_unavailable;
		memcpy(license.lics[i].szAppNO.value, pBuf + wLen, temp);
		license.lics[i].szAppNO.nNum = temp;
		wLen += temp;
		//应用名称
		if(dt_visible_string != pBuf[wLen++])
			return dar_object_unavailable;
		wLen += gdw698Buf_Num(pBuf + wLen, &temp, TD12);
		if(temp > (sizeof(license.lics[i].szAppName.value) - 1))
			return dar_object_unavailable;
		memcpy(license.lics[i].szAppName.value, pBuf + wLen, temp);
		license.lics[i].szAppName.nNum = temp;
		wLen += temp;
		//应用许可
		if(dt_octet_str != pBuf[wLen++])
			return dar_object_unavailable;
		wLen += gdw698Buf_Num(pBuf + wLen, &temp, TD12);
		if(temp > (sizeof(license.lics[i].license.value) - 1))
			return dar_object_unavailable;
		memcpy(license.lics[i].license.value, pBuf + wLen, temp);
		license.lics[i].license.nNum = temp;
		wLen += temp;
	}

	if(iotManager_ConfigAppLicense(&license))
		return dar_success;
	return dar_other_reason;
}

BOOL _Class11_action_128(uint32 oadd,uint8 *pData,uint8 *pOutData,uint32 *poutLen)
{
uint16 oi=HIWORD(oadd),wTmp,wLen=0;
BOOL bRc=TRUE;

	if(oi == 0x6000)
	{//批量添加
		uint32 num,i;
		OOP_METER_T cfg;
		if(pData[wLen++] != dt_array)
			return FALSE;
		bRc	= FALSE;
		wLen	+= (uint16)gdw698Buf_Num(&pData[wLen],&num,TD12);
		for(i=0;i<num;i++)
		{
			wTmp	= gdw698Buf_meter_cfg(&pData[wLen],&cfg,TD12);
			if(wTmp)
			{
				bRc	= TRUE;
				add_meter_cfg(&cfg);
			}
			wLen	+= (uint16)objGetDataLen((OBJ_DATA_TYPE)pData[wLen],&pData[wLen+1],MAX_NUM_NEST)+1;
		}
	}
	else if(oi == 0x6002)
	{
		DAR ar=dar_success;
		DB_Delete_Normal(0xFFFF,0x60020200);

		bRc	= (ar == dar_success);
	}
	else if(oi == 0x6014)
	{
		DAR ar=dar_success;
		del_general_schemes(pData);
		bRc	= (ar == dar_success);
	}
	else if(oi == 0x6016)
	{
		DAR ar;
		ar	= del_event_schemes(pData);
		bRc	= (ar == dar_success);
	}
	else if(oi == 0x6018)
	{
		DAR ar;
		ar	= add_trans_schemes_tsa(pData);
		bRc	= (ar == dar_success);
	}
	else if(oi == 0x601C)
	{
		DAR ar;
		ar	= del_report_schemes(pData);
		bRc	= (ar == dar_success);
	}
	else if(oi == 0x601E)
	{
		DAR ar;
		ar	= del_tran_meters(pData);
		bRc	= (ar == dar_success);
	}
	else if(oi == 0x7300)
	{
		DAR ar;
		ar = _modify_container_config(pData);
		bRc = (ar == dar_success);
	}
	else if(oi == 0x7301)
	{
		DAR ar;
		ar = _start_app_operate(pData);
		bRc = (ar == dar_success);
	}
	else if((oi == 0x8003)||(oi == 0x8004))
	{
		uint8 byBNo;
		if(pData[0] != dt_unsigned)
			return FALSE;
		gdw698Buf_unsigned(&pData[1],&byBNo,TD12);
//		delChinainfo((uint8)(oi-0x8003),byBNo);
	}
	return bRc;
}

BOOL _Class11_action_129(uint32 oadd,uint8 *pData,uint8 *pOutData,uint32 *poutLen)
{
uint16 oi=HIWORD(oadd);
BOOL bRc=TRUE;

	if(oi == 0x6000)
	{
		if(_update_meter_cfg1(pData) != dar_success)
			bRc	= FALSE;
	}
	else if(oi == 0x6002)
	{
		//.uint16 wMPNo = 0;
// 		for(wMPNo=1;wMPNo<=MAX_MP_NUM;wMPNo++)
// 		{
// 			gdw698_delete_normal(wMPNo,0x60020500);
// 		}
		DB_Delete_Normal(0xFFFF,0x60020500);
		DB_Delete_Normal(0xFFFF,0x60020700);
	}
	else if(oi == 0x6014)
	{
		DAR ar;
		ar	= clear_general_schemes(pData);
		bRc	= (ar == dar_success);
	}
	else if(oi == 0x6016)
	{
		DAR ar;
		ar	= clear_event_schemes(pData);
		bRc	= (ar == dar_success);
	}
	else if(oi == 0x6018)
	{
		DAR ar;
		ar	= del_trans_schemes_tsa(pData);
		bRc	= (ar == dar_success);
	}
	else if(oi == 0x601C)
	{
		DAR ar;
		ar	= clear_report_schemes(pData);
		bRc	= (ar == dar_success);
	}
	else if(oi == 0x601E)
	{
		DAR ar;
		ar	= clear_tran_meters(pData);
		bRc	= (ar == dar_success);
	}
	else if(oi == 0x7000)
	{
		char szName[256] = { 0 };
		uint16 wLen = 0;
		uint32 dwTmp = 0;
		if(dt_visible_string != pData[wLen++])
			bRc = FALSE;
		else
		{
			wLen += gdw698Buf_Num(pData + wLen, &dwTmp, TD12);
			memcpy(szName, pData + wLen, (dwTmp > (sizeof(szName) - 1)) ? (sizeof(szName) - 1) : dwTmp);
			if(0 == FileDelete(szName))
				bRc = TRUE;
			else 
				bRc = FALSE;
		}
	}		
	else if(oi == 0x7300)
	{
		char szName[256] = { 0 };
		uint16 wLen = 0;
		uint32 dwTmp = 0;
		if(dt_visible_string != pData[wLen++])
			bRc = FALSE;
		else
		{
			wLen += gdw698Buf_Num(pData + wLen, &dwTmp, TD12);
			memcpy(szName, pData + wLen, (dwTmp > (sizeof(szName) - 1)) ? (sizeof(szName) - 1) : dwTmp);
			bRc = iotManager_OperateContainer(szName, 0);
		}
	}
	else if(oi == 0x7301)
	{
		DAR ar = _stop_app_operate(pData);
		bRc = (ar == dar_success);
	}
	else if(oi==0x7302)
	{//应用软件摘要信息05 00 00 06 05 00 00 00 00 10 06 00 73 6d 69 4f 53 00 9c 3f
		uint8 byCpu = 0,j,idx=0;
		uint16 wLen = 0,wLen2 = 0;
		uint32 dataLen = 0,num;
		if(pData[wLen++] != dt_array)
			return FALSE;
		wLen	+= (uint16)gdw698Buf_Num(&pData[wLen],&num,TD12);
		pOutData[wLen2++] = dt_array;
		idx = (uint8)wLen2;
		pOutData[wLen2++] = 0;
		for(j=0;j<num;j++)
		{
			if(pData[wLen] != dt_structure || pData[wLen+1]!=2 )
				return FALSE;
			wLen += 2;
			if(pData[wLen++] != dt_unsigned)
				return FALSE;
			gdw698Buf_unsigned(&pData[wLen++],&byCpu,TD12);
			if(pData[wLen++] != dt_visible_string)
				return FALSE;
			wLen += gdw698Buf_Num(&pData[wLen],&dataLen,TD12);
			pOutData[wLen2++] = dt_structure;
			pOutData[wLen2++] = 3;
			pOutData[wLen2++] = dt_unsigned;
			pOutData[wLen2++] = byCpu;
			pOutData[wLen2++] = dt_visible_string;
			wLen2 += gdw698Buf_Num(&pOutData[wLen2],&dataLen,TD21);
			memcpy(&pOutData[wLen2],&pData[wLen2],dataLen);
			wLen2 += dataLen;
			pOutData[wLen2++] = dt_octet_str;
			wLen2 += TESAM_GetAPPInfo(&pData[wLen],dataLen,&pOutData[wLen2]);

			pOutData[idx]++;

		}
		*poutLen = wLen2;
		bRc	= TRUE;
	}
	return bRc;
}

static BOOL _get_file_info(char* szName, uint32* pFileLen, DATETIME_S* pCreate, DATETIME_S* pModify)
{
struct stat st;
struct tm *pTime;

	if(NULL == szName)
		return FALSE;
	if(stat(szName, &st) < 0)
		return FALSE;
	
	if(NULL != pFileLen)
		*pFileLen	= (uint32)(st.st_size);

	if(NULL != pCreate)
	{
		pTime = localtime(&st.st_ctime);
		pCreate->year = (uint16)(pTime->tm_year+1900); //1900基准
		pCreate->month	= (uint8)(pTime->tm_mon+1);//0-11
		pCreate->day	= (uint8)(pTime->tm_mday);
		pCreate->hour	= (uint8)(pTime->tm_hour);
		pCreate->minute	= (uint8)(pTime->tm_min);
		pCreate->second	= (uint8)(pTime->tm_sec);
	}
	if(NULL != pModify)
	{
		pTime = localtime(&st.st_mtime);
		pModify->year = (uint16)(pTime->tm_year+1900); //1900基准
		pModify->month	= (uint8)(pTime->tm_mon+1);//0-11
		pModify->day	= (uint8)(pTime->tm_mday);
		pModify->hour	= (uint8)(pTime->tm_hour);
		pModify->minute	= (uint8)(pTime->tm_min);
		pModify->second	= (uint8)(pTime->tm_sec);
	}
	return TRUE;
}

BOOL Class11_action(uint32 oadd,uint8 *pData,uint8 *pOutData,uint32 *poutLen)
{
uint16 oi=HIWORD(oadd);
BOOL bRc=TRUE;

	*poutLen	= 0;
	switch(LHBYTE(oadd))
	{
	case 127:
		bRc	= _Class11_action_127(oadd,pData,pOutData,poutLen);
		break;
	case 128:
		bRc	= _Class11_action_128(oadd,pData,pOutData,poutLen);
		break;
	case 129:
		bRc	= _Class11_action_129(oadd,pData,pOutData,poutLen);
		break;
	case 130:
		if(oi == 0x6000)
		{
			if(_update_meter_cfg2(pData) != dar_success)
				bRc	= FALSE;
		}
		else if(oi == 0x6014)
		{
			if(_set_gen_sch_CSD(pData) != dar_success)
				bRc	= FALSE;
		}
		else if(oi == 0x6016)
		{
			if(set_event_reportflag(pData) != dar_success)
				bRc	= FALSE;
		}
		else if(oi == 0x6018)
		{
			DAR ar;
			ar	= del_trans_schemes(pData);
			bRc	= (ar == dar_success);
		}
		else if(oi == 0x7300)
		{
			char szName[256] = { 0 };
			uint16 wLen = 0;
			uint32 dwTmp = 0;
			if(dt_visible_string != pData[wLen++])
				bRc = FALSE;
			else
			{
				wLen += gdw698Buf_Num(pData + wLen, &dwTmp, TD12);
				memcpy(szName, pData + wLen, (dwTmp > (sizeof(szName) - 1)) ? (sizeof(szName) - 1) : dwTmp);
				bRc = iotManager_OperateContainer(szName, 1);
			}
		}
		else if(oi == 0x7301)
		{
			DAR ar = _uninstall_app_operate(pData);
			bRc = (ar == dar_success);
		}
		break;
	case 131:
		if(oi == 0x6000)
		{
			if(_del_meter(pData) != dar_success)
				bRc	= FALSE;
		}
		if(oi == 0x6016)
		{
			DAR ar;
			ar	= set_event_channel(pData);
			bRc	= (ar == dar_success);
		}
		if(oi == 0x6018)
		{
			DAR ar;
			ar	= clear_trans_schemes(pData);
			bRc	= (ar == dar_success);
		}
		else if(oi == 0x7000)
		{
			char szName[256] = { 0 };
			uint16 wLen = 0;
			uint32 dwTmp = 0;
			if(dt_visible_string != pData[wLen++])
				bRc = FALSE;
			else
			{
				DATETIME_S cTime, mTime;
				uint8 md5Array[MD5_DIGEST_SIZE] = { 0 };
				wLen += gdw698Buf_Num(pData + wLen, &dwTmp, TD12);
				if(dwTmp > (sizeof(szName) - 1))
					dwTmp = sizeof(szName) - 1;
				memcpy(szName, pData + wLen, dwTmp);
				//读取打包文件属性
				wLen = 0;
				pOutData[wLen++] = dt_structure;
				pOutData[wLen++] = 0x05;
				pOutData[wLen++] = dt_visible_string;
				wLen += gdw698Buf_Num(pOutData + wLen, &dwTmp, TD21);
				memcpy(pOutData + wLen, szName, dwTmp);
				wLen += (uint16)dwTmp;
				if(!_get_file_info(szName, &dwTmp, &cTime, &mTime))
				{
					*poutLen = 0;
					bRc = FALSE;
					break;
				}
				pOutData[wLen++] = dt_double_long_unsigned;
				wLen += gdw698Buf_double_long_unsigned(pOutData + wLen, &dwTmp, TD21);
				pOutData[wLen++] = dt_datetime_s;
				wLen += gdw698buf_DATETIME_S(pOutData + wLen, &cTime, TD21);
				pOutData[wLen++] = dt_datetime_s;
				wLen += gdw698buf_DATETIME_S(pOutData + wLen, &mTime, TD21);
				md5_fromFile(szName, 0, 0xFFFFFFFF, md5Array);
				pOutData[wLen++] = dt_octet_str;
				dwTmp = MD5_DIGEST_SIZE;
				wLen += gdw698Buf_Num(pOutData + wLen, &dwTmp, TD21);
				memcpy(pOutData + wLen, md5Array, MD5_DIGEST_SIZE);
				wLen += MD5_DIGEST_SIZE;
				*poutLen = wLen;
			}
		}
		else if(oi == 0x7300)
		{
			char szName[256] = { 0 };
			uint16 wLen = 0;
			uint32 dwTmp = 0;
			if(dt_visible_string != pData[wLen++])
				bRc = FALSE;
			else
			{
				wLen += gdw698Buf_Num(pData + wLen, &dwTmp, TD12);
				memcpy(szName, pData + wLen, (dwTmp > (sizeof(szName) - 1)) ? (sizeof(szName) - 1) : dwTmp);
				bRc = iotManager_OperateContainer(szName, 2);
			}
		}
		else if(oi == 0x7301)
		{
			DAR ar = _modify_app_config(pData);
			bRc = (ar == dar_success);
		}
		break;
	case 132:
		if(oi == 0x6000)
		{
			if(_del_meter_bycfg1(pData) != dar_success)
				bRc	= FALSE;
		}
		else if(oi == 0x7301)
		{
			DAR ar = _download_app_license(pData);
			bRc = (ar == dar_success);
		}
		break;
	case 133:
		if(oi == 0x6000)
		{
			if(_del_meter_byport(pData) != dar_success)
				bRc	= FALSE;
		}
		else if(oi == 0x7301)
		{	//升级应用，直接使用安装应用接口
			DAR ar = _install_app(pData);
			bRc = (ar == dar_success);
		}
		break;
	case 134:
		if(oi == 0x6000)
		{
			if(pData[0] != dt_null)
				return FALSE;
			if(del_meter_cfg(0xFFFF) != TRUE)
				bRc	= FALSE;
		}
		else if(oi == 0x7301)
		{
			DAR ar = _enable_app_operate(pData);
			bRc = (ar == dar_success);
		}
		break;
#if(VER_2022)
	case 135:
		if(oi == 0x6000)
		{
			if(pData[0] == dt_null)
				return FALSE;
			if(_update_meter_cfg_Ex(pData) != dar_success)
				bRc	= FALSE;
		}
		else if(oi == 0x7301)
		{
			DAR ar = _disable_app_operate(pData);
			bRc = (ar == dar_success);
		}
		break;
#endif
	case 200:
		if(oi == 0x6014)
		{
			if(_set_gen_sch_MS(pData) != dar_success)
				bRc = FALSE;
		}
		break;
	}
	return bRc;
}

