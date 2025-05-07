/*******************************************************************************
* Copyright (C), 2003-2013, State Micro Technology Co., Ltd.(SMiT)
*                           All rights reserved
* File name:    sm_nds.h
* Author:       Jollen Wang
* Version:      1.0
* Date:         2013-05-28
* Description:  TSP module compatible driver for NDS
* History:
*               Jollen Wang   2013-05-28  v1.0 created
*******************************************************************************/

#ifndef __SM_NDS_H
#define __SM_NDS_H

#ifdef  __cplusplus
extern "C" {
#endif

unsigned long SM_TSPNdsPidFiltersAdd(tspIdentifier_t i_tspId, unsigned long i_pid, 
                                     unsigned char *i_secFltList, unsigned long i_secFltCnt);
unsigned long SM_TSPNdsPidFiltersSet(tspIdentifier_t i_tspId, unsigned long i_pid, 
                                     unsigned char *i_secFltList, unsigned long i_secFltCnt);
unsigned long SM_TSPNdsPidFiltersRemove(tspIdentifier_t i_tspId, unsigned long i_pid, 
                                        unsigned char *i_secFltList, unsigned long i_secFltCnt);
unsigned long SM_TSPNdsPidControlWordSet(tspIdentifier_t i_tspId, unsigned long i_pid, unsigned char i_cwSlot);
unsigned long SM_TSPNdsPidStart(tspIdentifier_t i_tspId, unsigned long i_pid);
unsigned long SM_TSPNdsPidStop(tspIdentifier_t i_tspId, unsigned long i_pid);
unsigned long SM_TSPNdsPidRemove(tspIdentifier_t i_tspId, unsigned long i_pid);
unsigned long SM_TSPNdsPidOptionSet(tspIdentifier_t i_tspId, unsigned long i_pid, 
                                    pidOption_t i_optId, unsigned long i_value1, unsigned long i_value2);
unsigned long SM_TSPNdsCPPidStart(tspIdentifier_t i_tspId, unsigned long i_pid);
unsigned long SM_TSPNdsCPPidStop(tspIdentifier_t i_tspId, unsigned long i_pid);
unsigned long SM_TSPNdsFixEcmKtsRowNumSet(tspIdentifier_t i_tspId, unsigned long i_ktsRow);

#ifdef  __cplusplus
}
#endif

#endif // __SM_NDS_H
