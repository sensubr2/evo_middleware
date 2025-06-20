/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Statistic Engine                                    *
*  Task/Module Name    :  Statistic Engine Services Module					  *
*  File Name           :  seevent.h											  *
*  Author              :  Dipankar Dey                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface for Statistic Engine's internal message   *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*******************************************************************************/

#ifndef _SE_EVENT_H_
#define _SE_EVENT_H_

/* need to think what to do */
#define SE_EV_APPLICATION                   0x00090000UL

#define SE_EV_NONE                          0xFFFFFFFFUL
#define SE_EVENT_MASK_NONE                  0xFFFFFFFFUL


#define SE_EV_BASE                      (SE_EV_APPLICATION | 0x0000E000UL)
#define SE_EV_BASE_MASK                 (SE_EV_APPLICATION | 0xFFFFE000UL)


#define SE_EV_START                     (SE_EV_BASE | 0x00000001UL)
#define SE_EV_CHANNEL_CHANGE            (SE_EV_BASE | 0x00000002UL)
#define SE_EV_STANDBY                   (SE_EV_BASE | 0x00000003UL)
#define SE_EV_TIMER                     (SE_EV_BASE | 0x00000004UL)
#define SE_EV_ENABLE_LOGGING            (SE_EV_BASE | 0x00000005UL)
#define SE_EV_CONFIG_UPDATE             (SE_EV_BASE | 0x00000006UL)
#define SE_EV_SUPPRESSION_LIST_UPDATE   (SE_EV_BASE | 0x00000007UL)
#define SE_EV_SDT_ACQUISITION_COMPLETE  (SE_EV_BASE | 0x00000008UL)
#define SE_EV_BAT_UPDATED               (SE_EV_BASE | 0x00000009UL)
#define SE_EV_SUSPEND_LOGGING           (SE_EV_BASE | 0x0000000AUL)

#endif
