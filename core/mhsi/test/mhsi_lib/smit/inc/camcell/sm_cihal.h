/*******************************************************************************
* Copyright (C), 2003-2013, State Micro Technology Co., Ltd.(SMiT)
*                           All rights reserved
* File name:    sm_cihal.h
* Author:       Jollen Wang
* Version:      1.0
* Date:         2013-11-19
* Description:  SM1670 CI hardware abstract layer header file.
* History:
*               Jollen Wang   2013-11-19  v1.0 created
*******************************************************************************/

#ifndef __SM_CIHAL_H
#define __SM_CIHAL_H

#ifdef  __cplusplus
extern "C" {
#endif

enum cisType {
    CIS_TYPE_GENERAL,       //genral cis
    CIS_TYPE_CIPLUS_V12,    //ciplus 1.2
    CIS_TYPE_CIPLUS_V13,    //ciplus 1.3
    CIS_TYPE_USR,           //user define
    CIS_TYPE_NONE,          //none
};

enum ciHwPort {
    CI_OVER_PCMCIA,
    CI_OVER_USB,
};

struct ciHwPortOps {
    void (*SM_HwPortInit)(unsigned char *i_privateData, unsigned long i_count);
    unsigned long (*SM_HwPortOpen)(unsigned long *o_negotiationBufLen);
    unsigned long (*SM_HwPortRead)(unsigned char *o_lpdu, unsigned long *o_len, unsigned long i_timeout);
    unsigned long (*SM_HwPortReadEx)(unsigned char *o_transId, unsigned char *o_ml, unsigned char *o_lpdu, 
                                     unsigned long *io_lpduLen, unsigned long i_timeout);
    unsigned long (*SM_HwPortWrite)(unsigned char *i_lpdu, unsigned long i_len);
    unsigned long (*SM_HwPortWriteStart)(unsigned long i_totalSize);
    unsigned long (*SM_HwPortWriteFIFO)(unsigned char *i_lpdu, unsigned long i_len);
    unsigned long (*SM_HwPortWriteEnd)(void);
};

/*******************************************************************************
* Function:     SM_CISelect
* Description:  Select the HW port for CI protocol implementation.
* Input:        i_port - target hardware port,USB or PCMCIA.
* Output:       None.
* Return:       None.
* Notice:       This function must be called before SM_CIInit() to select hardware
*               port for CI protocol implementation.
*               if not called, default port PCMCIA is selected.
*******************************************************************************/
void SM_CISelect(enum ciHwPort i_port);


/*******************************************************************************
* Function:     SM_CIHwPortOpsGet
* Description:  Get hardware CI port operations handle.
* Input:        None.
* Output:       o_ops - pointer to the CI operations handle.
* Return:       OK    - if o_ops is not NULL;
*               HAL_COMMON_ERROR_NULL_POINTER - if o_ops is NULL.
* Notice:       This function is called by SM_CIInit().
*******************************************************************************/
unsigned long SM_CIHwPortOpsGet(struct ciHwPortOps **o_ops);

#ifdef  __cplusplus
}
#endif

#endif // __SM_CIHAL_H
