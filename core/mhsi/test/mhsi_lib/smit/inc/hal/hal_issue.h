/*******************************************************************************
* Copyright (C), 2003-2011, Shenzhen State Micro Technology Co., Ltd.(SMiT)
* All rights reserved
* File name:    hal_issue_api.h
* Author:       Ray Leng
* Version:      1.0
* Date:         2011-03-30
* Description:  SM1670 issue HAL driver API header
* History:
*               Ray Leng  2011-03-30  v1.0 created
*               hwliu     2012-02-02  revised
*******************************************************************************/

#ifndef __HAL_ISSUE_H
#define __HAL_ISSUE_H

#include "hal_errors.h"

#ifdef  __cplusplus
extern "C" {
#endif

#define UBOOT_CFG_DATA_BASE_ADDR        (0x20000000 + 0x1D300)
#define BOOTLOADER_CFG_DATA_BASE_ADDR   (0x20000000 + 0x1D200)

typedef enum
{
	HAL_ISSUE_OK = 0,
	HAL_ISSUE_ERROR_ARGUMENT = HAL_ISSUE_ERROR_BASE,
	HAL_ISSUE_ERROR_ARGUMENT_NULL_POINTER,
	HAL_ISSUE_ERROR_NOT_ISSUE,
	HAL_ISSUE_ERROR_NO_RESOURCES,
	HAL_ISSUE_ERROR_OPERATION_NOT_ALLOWED,
	HAL_ISSUE_ERROR_OTP_PROGRAM,
	HAL_ISSUE_ERROR_TIMEOUT,
	HAL_ISSUE_ERROR_OTHER
}hal_issue_error_code_t;


typedef enum
{
	HAL_CW_MOD_FORBIDDEN = 0x00ul, // 0x00 禁止解扰
	HAL_CW_MOD_ENCRYPTED,          // 0x01 加密的CW模式
	HAL_CW_MOD_APPCONTROL,         // 0x02 APP可配的CW模式
	HAL_CW_MOD_CLEAR,              // 0x03 透明CW模式
}hal_cw_mod_t;

//+++_s,20120320,Jollen, added for CCK functions
typedef enum
{
    HAL_CCK_MOD_ENCRYPTED,
    HAL_CCK_MOD_CLEAR,
}hal_cck_mod_t;
//+++_e,20120320


//+++_s, 20120809, added by YuDianXian

typedef struct hal_data_block_info_s
{
    unsigned char ctrl[3];
    unsigned char rev;
    unsigned long src_addr;
    unsigned long dest_addr;
    unsigned long size;
    unsigned long ss_addr; //Signature Structure Base Address
}hal_data_block_info_t;

typedef struct hal_boot_block_info_s
{
    unsigned char     m_arch;
    union{
	    hal_data_block_info_t   m_master;
	    hal_data_block_info_t   m_bldb;
	}master;
    union{
	    hal_data_block_info_t   m_slave;
	    hal_data_block_info_t   m_pbldb;
	}slave;
    union{
	    hal_data_block_info_t   m_data1;
	    hal_data_block_info_t   m_msdb;
	}data1;
    union{
	    hal_data_block_info_t   m_data2;
	    hal_data_block_info_t   m_pmsdb;
	}data2;
    hal_data_block_info_t   m_data3;
    hal_data_block_info_t   m_data4;

}hal_boot_block_info_t;

typedef struct hal_boot_cfg_s
{
	hal_boot_block_info_t   m_uboot;
	hal_boot_block_info_t   m_bootloader;
}hal_data_block_addr_t;

//+++_e 20120809


//获取芯片版本id
int hal_issue_get_vid_64(unsigned long* o_vid);

//获取芯片ID信息
int hal_issue_get_chip_id_64(unsigned long* o_chip_id);

int hal_issue_get_cw_mode(hal_cw_mod_t* o_cw_mode);//获得CW保护模式
int hal_issue_set_cw_mode(hal_cw_mod_t i_cw_mode);

int hal_issue_get_jtag_class(unsigned long* o_jtagclass);
int hal_issue_get_jtag_status(unsigned long* o_jtagstatus);
int hal_issue_get_jtag_ctrl(unsigned long* o_ctrl);
int hal_issue_get_boot_address(hal_data_block_addr_t* o_datablockaddr);

#ifdef  __cplusplus
}
#endif

#endif //__SM_ISSUE_H
