/*****************************************************************************
*  Copyright (c) 2001  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core 4.0
*  Task/Module Name    : OIG Client(OIGC)
*  File Name           : oqtpport.h
*  Author              : Prathima K.
*  Originated          :
*
*  Description         :OQTP OS porting layer

******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#ifndef _OQTP_PORT_INCLUDE_H_
#define _OQTP_PORT_INCLUDE_H_


/* Macros */

#define OQTP_STACK_SIZE      (5120)
#define OQTPQ_SIZE      (30)

/* Function Prototypes */

/* Posts a message to the queue*/
STATUS OqtpMessageQueuePost(ULONG event, void *payload, USHORT payload_size);

/* Posts a message allowing sending task to synchronize with
  the receiving task */
STATUS OqtpMessageQueuePostSync(ULONG event, void * payload, USHORT payload_size,
                                ULONG * return_event, void * return_payload,
                                USHORT return_payload_size);
/* Memory Request Function */
STATUS OqtpMemoryRequest(MEMORY_TAG *p_tag, size_t size);

/* Releases the allocated memory*/
STATUS OqtpMemoryRelease(MEMORY_TAG *tag);

/* Locks the memory block to be used */
STATUS OqtpMemoryLock(MEMORY_TAG tag, void **ptr);

/* Unlocks the memory block */
STATUS OqtpMemoryUnLock(MEMORY_TAG tag);

/* waits on semaphore */
STATUS OqtpPendOnSemaphore(USHORT timeout);

/* releases the semaphore */
STATUS OqtpPostSemaphore(void);

/* check whether the box has acquired an IP on any of the interfaces */
STATUS OqtpGetIPStatus(void);

#endif /*_OQTP_PORT_INCLUDE_H_*/

