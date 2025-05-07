
/*******************************************************************************
* Copyright (C), 2003-2011, Shenzhen State Micro Technology Co., Ltd.(SMiT)
*                        All rights reserved
* File name:    hal_module.h
* Author:       xbli
* Version:      1.0
* Date:         2011-08-27
* Description:  SM1670 HAL driver log header
* History:
*               xbli 2011-08-27  v1.0 created
*******************************************************************************/
#ifndef __HAL_MODULE_H__
#define __HAL_MODULE_H__

#ifdef __cplusplus
extern "C"
{
#endif /*__cplusplus*/

//enum of module ID
typedef enum
{

    MODULE_ID_COMMON  = 0    ,
    MODULE_ID_CI             ,
    MODULE_ID_CIPLUSAPPMMI   ,
    MODULE_ID_FIRMUPGRADE    ,
    MODULE_ID_HLC            ,
    MODULE_ID_HOSTDATETIME   ,
    MODULE_ID_HOSTTUNE       ,
    MODULE_ID_LSC            ,
    MODULE_ID_EBI            ,
    MODULE_ID_SPI            ,

    MODULE_ID_OTP            ,
    MODULE_ID_ISSUE          ,

    MODULE_ID_CMI            ,
    MODULE_ID_FLASH          ,
    MODULE_ID_SC0            ,
	MODULE_ID_SDHOST         ,  //+++ 20130307 added by Louis xiao 
	
    MODULE_ID_CRYPTO         ,
    MODULE_ID_ADES           ,
    MODULE_ID_STEALING       ,
    MODULE_ID_X509           ,
    MODULE_ID_SHA            ,
    MODULE_ID_RNG            ,
    MODULE_ID_RSA            ,
    MODULE_ID_DMA            ,
    MODULE_ID_TSP            ,
    MODULE_ID_TSP1           ,
    MODULE_ID_TSP2           ,
    MODULE_ID_KL             ,
    MODULE_ID_KL1            ,
    MODULE_ID_KL2            ,
    MODULE_ID_KL3            ,
    MODULE_ID_CP             ,
    MODULE_ID_NSK2           ,
    MODULE_ID_UART           ,
    MODULE_ID_TSB            ,

    MODULE_ID_WM		     ,
    MODULE_ID_SPI2UART       ,
    MODULE_ID_I2C            ,
    MODULE_ID_CIOVERUSB      ,
    MODULE_ID_TSOVERUSB      ,
    MODULE_ID_USB            ,

    MODULE_ID_USER0          ,
    MODULE_ID_USER1          ,
    MODULE_ID_USER2          ,
    MODULE_ID_USER3          ,
    MODULE_ID_USER4          ,
    MODULE_ID_USER5          ,
    MODULE_ID_USER6          ,
    MODULE_ID_USER7          ,
    MODULE_ID_USER8          ,
    MODULE_ID_USER9          ,

    MODULE_ID_USER10         ,
    MODULE_ID_USER11         ,
    MODULE_ID_USER12         ,
    MODULE_ID_USER13         ,
    MODULE_ID_USER14         ,
    MODULE_ID_USER15         ,
    MODULE_ID_USER16         ,
    MODULE_ID_USER17         ,
    MODULE_ID_USER18         ,
    MODULE_ID_USER19         ,

    MODULE_ID_USER20         ,
    MODULE_ID_USER21         ,
    MODULE_ID_USER22         ,
    MODULE_ID_USER23         ,
    MODULE_ID_USER24         ,
    MODULE_ID_USER25         ,
    MODULE_ID_USER26         ,
    MODULE_ID_USER27         ,
    MODULE_ID_USER28         ,
    MODULE_ID_USER29         ,

    MODULE_ID_MAX            ,

}module_t;


#ifdef __cplusplus
extern "C"
}
#endif /*__cplusplus*/

#endif /*__HAL_MODULE_H__*/
