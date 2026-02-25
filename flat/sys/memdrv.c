///////////////////////////////////////////////////////////////
//	文 件 名 :memdrv.c
//	文件功能 :内存管理
//	作    者 : 蒋剑跃
//	创建时间 : 2019年9月2日
//	项目名称 ：Flats
//	操作系统 :
//	备    注 :
//	历史记录： :
///////////////////////////////////////////////////////////////
#include "os.h"
#define MEMBEGIN   0x3C3C3C3C		//<<<<
#define MEMEND     0x3E3E3E3E		//>>>>

typedef struct _TMallocCtrl{
	uint32  dwBeginID;				//开始标志
	uint32  dwSize;					//分配的大小
	struct _TMallocCtrl *pNext;
	struct _TMallocCtrl *pPre;
}TMallocCtrl;

typedef struct{
	uint32 dwEndID;
}TMemEndCtrl;

#define MEM_PACKAGE_SIZE	(sizeof(TMallocCtrl)+sizeof(TMemEndCtrl))
#define MINI_FRAGMENT_SIZE	40		/*最小内存碎片大小*/

#define MCF_BEGIN     (1<<0)
#define MCF_END       (1<<1)
#define MCF_SIZE      (1<<2)


#define MAX_LITTLEMEM_BUF   0x10000	//可动态分配小片内存总空间(32K)
#define MAX_LITTLEMEM_SIZE  8192	//动态分配小片内存最大值(5K)

#if(MAX_LITTLEMEM_BUF < (MAX_LITTLEMEM_SIZE + 100))
	#error "MAX_LITTLEMEM_BUF 比　MAX_LITTLEMEM_SIZE小，无效配置"
#endif

TMallocCtrl gFree;			/*可分配内存队列指针头*/
TMallocCtrl gAlloced;		/*已分配内存队列指针头*/
TMallocCtrl *pAllocedTail;  /*已分配内存队列指针尾*/
static HPARA _PV_mem=NULL;
#if(MOS_MSVC)
uint32 dwUseRam=0;
#endif

///////////////////////////////////////////////////////////////
//	函 数 名 : MEMInit
//	函数功能 : 内存管理初始化
//	处理过程 : 初始化链表指针，分配内存分配用PV
//	备    注 :
//	作    者 : 蒋剑跃
//	时    间 : 2019年9月2日
//	返 回 值 : void
//	参数说明 : void
///////////////////////////////////////////////////////////////
void MEMInit(void)
{
	gFree.dwSize	= 0;
	gFree.pNext		= NULL;
	gFree.pPre		= NULL;

	gAlloced.dwSize	= 0;
	gAlloced.pNext	= NULL;
	gAlloced.pPre	= NULL;

	pAllocedTail	= &gAlloced;
	//创建一个PV
	_PV_mem			= os_SEMInit();
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _MemProcessor
//	函数功能 : 为一段内存加识别标记
//	处理过程 :
//	备    注 : 内部函数
//	作    者 : 吴成谱
//	时    间 : 2004年2月4日
//	返 回 值 : uint32
//	参数说明 : TMallocCtrl *pMem,
//				uint32 dwAllSize,
///////////////////////////////////////////////////////////////
static uint32 _MemProcessor(TMallocCtrl *pMem,uint32 dwAllSize)
{
	uint32 ChangeFlag=0;
	TMallocCtrl *pMemCtrl=(TMallocCtrl *)pMem;
	TMemEndCtrl *pEndCtrl;
	uint8 *pbBuf=(uint8*)pMem;
	uint32 dwUsefulSize;

	dwUsefulSize=dwAllSize-MEM_PACKAGE_SIZE;

	pbBuf+=dwAllSize-sizeof(TMemEndCtrl);
	pEndCtrl=(TMemEndCtrl*)pbBuf;

	if(pMemCtrl->dwBeginID != MEMBEGIN)
	{
		pMemCtrl->dwBeginID = MEMBEGIN;
		ChangeFlag	|= MCF_BEGIN;
	}
	if(pMemCtrl->dwSize != dwUsefulSize)
	{
		pMemCtrl->dwSize = dwUsefulSize;
		ChangeFlag	|= MCF_SIZE;
	}
	if(pEndCtrl->dwEndID != MEMEND)
	{
		pEndCtrl->dwEndID = MEMEND;
		ChangeFlag	|= MCF_END;
	}
	pMemCtrl->pNext=NULL; //后续队列为空
	pMemCtrl->pPre=NULL;
	return 	ChangeFlag;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _AddToAlloc
//	函数功能 : 添加到已分配内存链表中
//	处理过程 :
//	备    注 : 内部函数
//	作    者 : 吴成谱
//	时    间 : 2004年2月4日
//	返 回 值 : void
//	参数说明 : TMallocCtrl*pMem
///////////////////////////////////////////////////////////////
void _AddToAlloc(TMallocCtrl*pMem)
{
	pAllocedTail->pNext=pMem;
	pMem->pPre=pAllocedTail;
	pMem->pNext=NULL;
	pAllocedTail=pMem;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _DelFromFree
//	函数功能 : 从空闲队列中删除
//	处理过程 :
//	备    注 : 内部函数
//	作    者 : 吴成谱
//	时    间 : 2004年2月4日
//	返 回 值 : void
//	参数说明 : TMallocCtrl *pMem
///////////////////////////////////////////////////////////////
void _DelFromFree(TMallocCtrl *pMem)
{
	TMallocCtrl *pNext;
	TMallocCtrl *pPre;

	pNext	= pMem->pNext;
	pPre	= pMem->pPre;

	/*防止在其它地方出错*/
	pMem->pNext = NULL;
	pMem->pPre	= NULL;

	if(pPre)
		pPre->pNext=pNext;

	if(pNext) /*最后一个队列*/
		pNext->pPre=pPre;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _AddToFree
//	函数功能 : 加入到空闲队列
//	处理过程 :
//	备    注 : 内部函数
//	作    者 : 吴成谱
//	时    间 : 2004年2月4日
//	返 回 值 : void
//	参数说明 : TMallocCtrl *pMem
///////////////////////////////////////////////////////////////
void _AddToFree(TMallocCtrl *pMem)
{
	TMallocCtrl *pNext;

	pNext=gFree.pNext;
	if(pNext)
		pNext->pPre=pMem;

	pMem->pNext=pNext;
	pMem->pPre=&gFree;
	gFree.pNext=pMem;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _LittleMalloc
//	函数功能 : 小内存分配
//	处理过程 :
//	备    注 : 内部函数
//	作    者 : jiangjy
//	时    间 : 2015年7月21日
//	返 回 值 : TMallocCtrl* 分配成功的带控制头的内存地址
//	参数说明 : TMallocCtrl *pFree,要分配的带控制头的内存地址
//				uint32 dwMemSize, 内存大小
///////////////////////////////////////////////////////////////
TMallocCtrl* _LittleMalloc(TMallocCtrl *pFree,uint32 dwMemSize)
{
uint32 dwBest=MAX_LITTLEMEM_BUF;
uint8 *pbPtr;
TMallocCtrl *pMem,*pBest=NULL;
TMallocCtrl *pNext=pFree;

	while(pNext != NULL)
	{
		if(pNext->dwSize == dwMemSize)
		{
			_DelFromFree(pNext);
			return (pNext);
		}
		if(pNext->dwSize > dwMemSize)
		{
			if(pNext->dwSize < dwBest)
			{
				dwBest	= pNext->dwSize;
				pBest	= pNext;
			}
		}
		pNext	= pNext->pNext;
	}

	if(pBest)
	{/*有最佳小碎片*/
		_DelFromFree(pBest);
		if((dwBest - dwMemSize) > MINI_FRAGMENT_SIZE)
		{/*剩余空间大于最小碎片，保留剩余部分*/
			/*调整pBest大小为dwMemSize*/
			_MemProcessor(pBest, dwMemSize+MEM_PACKAGE_SIZE);
			/*剩余空间等待下次分配*/
			pbPtr	= (uint8*)pBest;
			pbPtr	+= dwMemSize+MEM_PACKAGE_SIZE;
			_MemProcessor((TMallocCtrl*)pbPtr,(dwBest-dwMemSize));
			_AddToFree((TMallocCtrl*)pbPtr);
		}
		return (pBest);
	}
	/*完全没有合适的空闲队列*/
	pMem=(TMallocCtrl *)malloc(MAX_LITTLEMEM_BUF);
	if(pMem != NULL)
	{
	#if(MOS_MSVC)
		dwUseRam	+= MAX_LITTLEMEM_BUF;
	#endif
		_MemProcessor(pMem,MAX_LITTLEMEM_BUF);
		//._AddToAlloc(pMem);
		_AddToFree(pMem);
		return _LittleMalloc(pMem,dwMemSize);
	}
	return (TMallocCtrl *)NULL;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : _DelFromAlloc
//	函数功能 : 从已分配内存链表中删除
//	处理过程 :
//	备    注 : 内部函数
//	作    者 : 吴成谱
//	时    间 : 2004年2月4日
//	返 回 值 : void
//	参数说明 : TMallocCtrl *pMem
///////////////////////////////////////////////////////////////
void _DelFromAlloc(TMallocCtrl *pMem)
{
	TMallocCtrl *pNext;
	TMallocCtrl *pPre;

	pNext=pMem->pNext;
	pPre=pMem->pPre;

	/*防止在其它地方出错*/
	pMem->pNext=NULL;
	pMem->pPre=NULL;

	pPre->pNext=pNext;

	if(pNext==NULL) /*最后一个队列*/
	{
		pAllocedTail=pPre;
	}
	else
	{
		pNext->pPre=pPre;
	}
}

///////////////////////////////////////////////////////////////
//	函 数 名 : MemAlloc
//	函数功能 : 内存分配
//	处理过程 :
//	备    注 : 接口函数
//	作    者 : 吴成谱
//	时    间 : 2004年2月4日
//	返 回 值 : void* 实际分配的地址，如果失败，则返回NULL
//	参数说明 : uint32 dwMemSize,要分配的内存大小
//				uint32 dwCheckID，该内存的ID，用于查错。
///////////////////////////////////////////////////////////////
void* MemAlloc(uint32 dwMemSize)
{
	uint32 dwSize; /*实际上分配的大小*/
	uint32 *pdwBuf;
	TMallocCtrl *pMem;
	uint32 i;

	if((dwMemSize==0)||(dwMemSize>10240*2048)) //0 or 20M
		return NULL;

	//规整dwMemSize数值为4的倍数
	dwMemSize=((dwMemSize+3)/4)*4;

	os_SEM_P(_PV_mem);
	if(dwMemSize<MAX_LITTLEMEM_SIZE)
	{
		pMem=_LittleMalloc(&gFree,dwMemSize);
	}
	else
	{
		dwSize=dwMemSize+MEM_PACKAGE_SIZE;
		pMem=(TMallocCtrl *)malloc(dwSize);
	#if(MOS_MSVC)
		dwUseRam	+= dwSize;
	#endif
		if(pMem != NULL)
			_MemProcessor(pMem,dwSize);
	}
	if(pMem == NULL)
	{
		os_SEM_V(_PV_mem);
		return NULL;
	}
	_AddToAlloc(pMem);
	os_SEM_V(_PV_mem);

	pdwBuf=(uint32 *)(((uint8*)pMem) + sizeof(TMallocCtrl));
	for(i=0;i<dwMemSize/4;i++)
		pdwBuf[i]=0;
	return (void*)pdwBuf;
}

///////////////////////////////////////////////////////////////
//	函 数 名 : MemFree
//	函数功能 : 内存释放
//	处理过程 :
//	备    注 : 接口函数
//	作    者 : 吴成谱
//	时    间 : 2004年2月4日
//	返 回 值 : void
//	参数说明 : void *pMem 要释放的内存空间
///////////////////////////////////////////////////////////////
void MemFree(void *pMem)
{
TMallocCtrl *pMCtrl;

	if(pMem == NULL)
		return;

	if((size_t)pMem%4)
		return;

	pMCtrl=(TMallocCtrl*)((size_t)pMem-sizeof(TMallocCtrl));
	if(pMCtrl->dwBeginID != MEMBEGIN)
	{/*通过系统malloc分配的内存*/
		free(pMem);
		pMem	= NULL;
		return;
	}
	os_SEM_P(_PV_mem);
	if(pMCtrl->dwSize >= MAX_LITTLEMEM_SIZE )
	{
		_DelFromAlloc(pMCtrl);
		os_SEM_V(_PV_mem);
		//*通过系统malloc分配的内存*/
		free(pMCtrl);
		pMem	= NULL;
		return;
	}
	_DelFromAlloc(pMCtrl);
	_AddToFree(pMCtrl);
	os_SEM_V(_PV_mem);
	pMem	= NULL;
}
