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
 * Description: SMC9000 Ethernet driver header file
 *
 * Filename: trsmc.h
 * Author: Jason
 * Date Created: 2/16/2000
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:32  $
 * Author:
 * Version:  $Revision:   1.3  $
 * Description:
 */

#ifndef _TRSMC_H_

#define _TRSMC_H_

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Initialize and start the SMC device, setup interrupts, install ISR
 * handler and initialize data structures.
 */
int  tfSmcOpen(ttUserInterface interfaceHandle);

/* 
 * Attempt to send a packet to the SMC.  If there is no on-chip memory available
 * and the Treck transmit queue is enabled, this routine will return immediately
 * and queue the packet.  Otherwise this routine will spin until memory is
 * available.
 */
int  tfSmcSend(ttUserInterface interfaceHandle,
               char TM_FAR *   dataPtr,
               int             len,
               int             flag);

/* Free any used memory and shut down the device. */
int  tfSmcClose(ttUserInterface interfaceHandle);

/* ISR to handle received packets and transmit errors */
void interrupt tfSmcIsrHandler(void);

/* Pass a packet which was recieved in the ISR to the Treck stack. */
int  tfSmcReceive(ttUserInterface         interfaceHandle,
                  char TM_FAR * TM_FAR *  dataPtr,
                  int  TM_FAR *           dataLength,
                  ttUserBufferPtr         bufHandlePtr);

/* Adds and removes entries in the SMC's multicast table */
int  tfSmcIoctl(ttUserInterface interfaceHandle,
                int             flag,
                void TM_FAR *   optionPtr,
                int             optionLen);

/* Returns the physical address associated with this device */
int tfSmcGetPhysAddr(ttUserInterface interfaceHandle,
                     char TM_FAR *   physicalAddress);

#ifdef __cplusplus
}
#endif

#endif /* _TRSMC_H_ */
