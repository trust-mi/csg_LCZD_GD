/*
 **********************************************************************
 *
 *  Copyright(C) 2018 LINYANG Electronics.
 *  All rights reserved. 
 *  @file    : hal_esam.h
 *  @brief   : esam模块硬件接口层定义
 *  @version : V1.0.0.0
 *  @date    : 06/13/2018
 *  @author  : Linyang
 *
 ***********************************************************************
*/

#ifndef __HAL_ESAM_H__
#define __HAL_ESAM_H__

#ifdef __cplusplus
extern "C" {
#endif 
#define HW_DEVICE_ID_YX_ESAM "yx_esam" /* 营销esam*/
#define HW_DEVICE_ID_PW_ESAM "pw_esam" /* 配网esam*/

typedef struct tag_ESAM_DEVICE
{
struct tag_HW_DEVICE    base;
/**
* @brief 控制esam复位
* @param[in] dev: 设备描述
* @return 成功返回读出的大于0的数据长度；失败返回错误码。详见：附录1。
*/
int (*esam_set_reset)(struct tag_ESAM_DEVICE *dev);
/**
* @brief 设置esam电源状态 1：开启 0：关闭
* @param[in] dev: 设备描述
* @param[in] val: 电源状态
* @return成功返回ERR_OK；失败返回错误码。详见：附录1。
*/
int (*esam_set_power)(struct tag_ESAM_DEVICE *dev, int val);
/**
* @brief 设置esam设备加锁
* @param[in] dev: 设备描述
* @param[in] val: 1为上锁  0 为解锁
* @return成功返回ERR_OK；失败返回错误码。详见：附录1。
*/
int (*esam_set_lock)(struct tag_ESAM_DEVICE *dev, int val);

/**
* @brief 读取esam数据
* @param[out] buf: 读取数据缓存
* @param[in] len: 读取数据长度
* @return成功返回ERR_OK；失败返回错误码。详见：附录1。
*/
int (*esam_data_read)(struct tag_ESAM_DEVICE *dev, uint8 *buf,int len);
/**
* @brief写ESAM数据
* @param[in] dev: 设备描述
* @param[in] buf: 写数据缓存
* @param[in] len: 写数据长度
* @return成功返回ERR_OK；失败返回错误码。详见：附录1。
*/
int (*esam_data_write)(struct tag_ESAM_DEVICE *dev, uint8 *buf,int len);  
// 用户扩展部分   
}ESAM_DEVICE_T;


#ifdef __cplusplus
}
#endif 

#endif // __HAL_ESAM_H__
