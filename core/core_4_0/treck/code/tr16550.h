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
 * Description: 16550 serial driver header file
 *
 * Filename: tr16550.h
 * Author: Jason
 * Date Created: 10/29/1999
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:04:16  $
 * Author:
 * Version:  $Revision:   1.3  $
 * Description:
 */

#ifndef _TR16550_H_

#define _TR16550_H_

#ifdef __cplusplus
extern "C" {
#endif


/* Forward Definitions */
int  tf16550Open(ttUserInterface interfaceHandle);
int  tf16550Send(ttUserInterface interfaceHandle,
                 char TM_FAR *   dataPtr,
                 int             len,
                 int             flag);
int  tf16550Close(ttUserInterface interfaceHandle);
void interrupt tf16550IsrHandler(void);
int  tf16550Receive(ttUserInterface         interfaceHandle,
                    char TM_FAR * TM_FAR *  dataPtr,
                    int  TM_FAR *           dataLength,
                    ttUserBufferPtr         bufHandlePtr);
int  tf16550Ioctl(ttUserInterface interfaceHandle,
                  int             flag,
                  void TM_FAR *   optionPtr,
                  int             optionLen);
int tf16550FreeReceiveBuffer(ttUserInterface interfaceHandle,
                             char TM_FAR *   dataPtr);


#ifdef __cplusplus
}
#endif

#endif /* _TR16550_H_ */
