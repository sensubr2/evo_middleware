/*******************************************************************************
* Copyright (C), 2003-2011, State Micro Technology Co., Ltd.(SMiT)
*                           All rights reserved
* File name:    hal_otp.h
* Author:       Jollen Wang
* Version:      1.0
* Date:         2010-09-02
* Description:  SM1670 OTP module HAL definition file
* History:
*               Jollen Wang  2010-09-02  v1.0 created
*******************************************************************************/
#ifndef __HAL_OTP_H__
#define __HAL_OTP_H__

#include "hal_errors.h"

#ifdef _cplusplus
extern "C" {
#endif

//OTP module error code define
typedef enum
{
    HAL_OTP_ERROR_NOT_INIT = HAL_OTP_ERROR_BASE,
    HAL_OTP_ERROR_ARGUMENT,
    HAL_OTP_ERROR_NULL_POINTER,
    HAL_OTP_ERROR_TIMEOUT,
    HAL_OTP_ERROR_ADDR,
}hal_otp_err_t;

typedef enum
{
    HAL_SECURE_CODE_BOOT            = 0x0301,
    HAL_SECURE_CODE_OTP_WRITE       = 0x0302,
    HAL_SECURE_CODE_KL_FUNC         = 0x0401,
    HAL_SECURE_CODE_KL_DOB          = 0x0402,
    HAL_SECURE_CODE_SC_SCT          = 0x0501,
    SECURE_CODE_SC                  = 0x0501, //for nds
    SECURE_CODE_TAMPER              = 0x0601, //for nds
    SECURE_CODE_AES_ATIS_EN         = 0x0701,
}hal_secure_code_type_t;

typedef struct
{
    int result;                     //response
    unsigned long code_type;
    void *func_data;                //other necessary data, it's a struct for each function code.
    char accesskey[16];             //OTP access key
}hal_secure_code_cfg_t;

typedef enum
{
    HAL_OTP_BANK1 = 0,
    HAL_OTP_BANK2,
    HAL_OTP_BANK3,
    HAL_OTP_BANK4,
}hal_otp_bank_t;

//+++_s 20120814, YuDianXian, added for compatible layer use
typedef enum
{
    HAL_CWE_ENABLE    = 0x04,
    HAL_CWE_DUAL_MODE = 0x00,
    HAL_CWE_INVALID   = 0xFF
}hal_cwe_mod_t;

typedef struct hal_fuse_data_s
{
    volatile unsigned char feature[2];
    volatile unsigned char rsa_key_sel[2];
    volatile unsigned char rev[4];
    volatile unsigned char ver_nb[4];
    volatile unsigned char rev1[4];
}hal_fuse_data_t;
//+++_e 20120814

typedef void (*secure_code_func_t)(hal_secure_code_cfg_t *i_param);

int hal_create_scode_intr(void);
int hal_secure_func(hal_secure_code_cfg_t *i_secure_param, unsigned long i_priv_size);
int hal_otp_fuse(unsigned long i_addr, unsigned char *i_data, unsigned int i_cnt);
int hal_otp_lock(hal_otp_bank_t i_bank);

//+++_s20120814, YuDianXian, added for compatible layer use
int hal_otp_get_cwe(unsigned char *o_status);
int hal_otp_set_cwe(void);
int hal_otp_get_fuse_data(hal_fuse_data_t *o_data);
int hal_otp_set_bl_ver(unsigned long i_bl_ver);
//+++_e20120814

//+++_s 20121203 added by ChenQi
int hal_otp_fuse_write_byte(unsigned long i_addr, unsigned char i_byte, unsigned char i_mask);
int hal_otp_exfuse_map(unsigned char i_offset, unsigned long *o_addr);
//+++_e 20121203

//+++_s20130411,Jollen,add function for enable OTP standby after read OTP area
#define HAL_CHECK_OTP_ADDR(addr)    do {                                                        \
                                        if ((addr >= 0x80000000ul) && (addr <= 0x80007FFFul ))  \
                                            hal_otp_standby();                                  \
                                    }while(0)

void hal_otp_standby(void);
int hal_otp_read(unsigned long i_addr, unsigned long i_size, unsigned char *o_buf);
unsigned char hal_otp_read_byte(unsigned long i_addr);
unsigned long hal_otp_read_word(unsigned long i_addr);
//+++_e20130411

#ifdef  __cplusplus
}
#endif

#endif  // __HAL_OTP_H__
