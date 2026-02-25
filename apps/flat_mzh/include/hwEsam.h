/**
 * Copyright (C), 2014-2020, Jiangsu Linyang Electronics
 *  All rights reserved. 
 *  @file    : hwEsam.h
 *  @brief   : 加密芯片
 *  @version : 1.0.0
 *  @date    : 2019.03.10
 *  @author  : 
* */

#ifndef __HW_ESAM_H__
#define __HW_ESAM_H__

#ifdef __cplusplus
extern "C"
{
#endif

// ESAM数据类型定义
typedef struct
{
    uint8            *pbuf;          ///<缓存区指针
    int             size;           ///<缓存区长度
    int             len;            ///<数据长度
}ESAM_TYPE_T;

#ifdef __cplusplus
}
#endif

#endif
