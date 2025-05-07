/*******************************************************************************
* Copyright (C), 2003-2012, State Micro Technology Co., Ltd.(SMiT)
*                           All rights reserved
* File name:    sm_pcmcia.h
* Author:       Jollen Wang
* Version:      1.0
* Date:         2012-07-05
* Description:  SM1670 CMI module compatible layer APIs header file
* History:
*               Jollen Wang  2012-07-05  v1.0 created
*******************************************************************************/

#ifndef __SM_PCMCIA_H
#define __SM_PCMCIA_H

#ifdef  __cplusplus
extern "C" {
#endif

#define MAX_CMIBUF_LEN                  4096

#define PCMCIA_BUF_LENGTH_MIN           16
#define PCMCIA_BUF_LENGTH_MAX           MAX_CMIBUF_LEN

#define PCMCIA_ERROR_BASE 	            0x00200000
typedef enum
{
   PCMCIA_ERROR_ARGUMENT = PCMCIA_ERROR_BASE,
   PCMCIA_ERROR_INTERFACE_NOT_OPEN,
   PCMCIA_ERROR_LEN_NOT_ACCEPTED,
   PCMCIA_ERROR_OVERFLOW,
   PCMCIA_ERROR_INTERFACE_NOT_READY,
   PCMCIA_ERROR_TIMEOUT,
   PCMCIA_ERROR_UNDERFLOW,
} pcmciaError_t;

typedef struct
{
   unsigned char  data[PCMCIA_BUF_LENGTH_MAX];
   unsigned short size;
} pcmciaLPDU_t;

//用于设置PCMCIA Ready信号高/低的选项，通过SM_PcmciaSetReady()调用来设置
typedef enum
{
    PCMCIA_READY_LOW,
    PCMCIA_READY_HIGH,
}PcmciaReady_t;

//+++_s20120816,Jollen,add for SM_PcmciaInitEx()
typedef enum
{
    PCMCIA_CIS_TYPE_GENERAL,    //genral cis
    PCMCIA_CIS_TYPE_CIPLUS_V12, //ciplus 1.2
    PCMCIA_CIS_TYPE_CIPLUS_V13, //ciplus 1.3
    PCMCIA_CIS_TYPE_USR,        //user define
    PCMCIA_CIS_TYPE_NONE,       //none
}pcmciaCisType_t;
//+++_e20120816

void SM_PcmciaInit(unsigned char *i_cis, unsigned long i_cisLength);
void SM_PcmciaInitEx(pcmciaCisType_t i_cisType, unsigned char *i_cis, unsigned long i_cisLen);
unsigned long SM_PcmciaOpen(unsigned long *io_bufferLength);
unsigned long SM_PcmciaRead(unsigned char *o_lpdu, unsigned long *io_lpduLength, 
                            unsigned long i_timeout);
unsigned long SM_PcmciaReadEx(unsigned char *o_trans_id, 
                              unsigned char *o_ml,
                              unsigned char *o_lpdu, 
                              unsigned long *io_lpduLength,
                              unsigned long i_timeout);

unsigned long SM_PcmciaWrite(unsigned char *i_lpdu, unsigned long i_lpduLength);
unsigned long SM_PcmciaWriteStart(unsigned long i_total_size);
unsigned long SM_PcmciaWriteFIFO(unsigned char *i_data, unsigned long i_lpduLength);
unsigned long SM_PcmciaWriteEnd(void);
unsigned long SM_PcmciaGetCor(unsigned long *o_cor);
unsigned long SM_PcmciaSetReady(PcmciaReady_t i_Status);

#ifdef  __cplusplus
}
#endif

#endif // __SM_PCMCIA_H


