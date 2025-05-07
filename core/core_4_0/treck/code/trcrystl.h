/*
 * Copyright Notice:
 * Copyright Elmic Systems Japan 1997, 1998
 * Copyright Treck Incorporated 1997, 1998
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Treck Incorporated OR
 * Elmic Systems.  Copyright laws and International Treaties protect the 
 * contents of this file.  Unauthorized use is prohibited.  All rights 
 * reserved.
 *
 * Description: Crystal LAN (CS8900) driver header file
 *
 * Filename: trcrystl.h
 * Author: Jason
 * Date Created: 11/29/1999
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:04:14  $
 * Author:
 * Version:  $Revision:   1.3  $
 * Description:
 */

#ifndef _TRCRYSTAL_H_

#define _TRCRYSTAL_H_

#ifdef __cplusplus
extern "C" {
#endif

/* IOCTL function type flags */
#define TM_CRYSTAL_IOCTL_REFILL         TM_DEV_IOCTL_REFILL_POOL_FLAG

/* Driver API prototypes */
int  tfCrystalOpen(ttUserInterface interfaceHandle);
int  tfCrystalSend(ttUserInterface interfaceHandle,
                 char TM_FAR *   dataPtr,
                 int             len,
                 int             flag);
int  tfCrystalClose(ttUserInterface interfaceHandle);

#ifdef __BORLANDC__
void interrupt tfCrystalIsrHandler(void);
#else
void tfCrystalIsrHandler(void);
#endif

/* NOTE: Can use tfPoolRecvBuffer instead in tfAddInterface */
int  tfCrystalReceive(ttUserInterface         interfaceHandle,
                    char TM_FAR * TM_FAR *  dataPtr,
                    int  TM_FAR *           dataLength,
                    ttUserBufferPtr         bufHandlePtr);
int  tfCrystalIoctl(ttUserInterface interfaceHandle,
                  int             flag,
                  void TM_FAR *   optionPtr,
                  int             optionLen);
int tfCrystalGetPhysicalAddress(ttUserInterface interfaceHandle,
                                char TM_FAR *   physicalAddress);


#ifdef __cplusplus
}
#endif

#endif /* _TRCRYSTAL_H_ */
