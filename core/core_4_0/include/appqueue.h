/*******************************************************************************
 *           Copyright (c) 2013       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/
#ifndef APPQUEUE_H
#define APPQUEUE_H

#define APPQUEUE_PRIORITY_LOW  (0)
#define APPQUEUE_PRIORITY_HIGH (1)

/**************
* Typedefs    *
**************/

/**************
* Prototypes  *  
**************/
int CORE_PostApplicationEventEx(ULONG event, void *payload, int payload_length, UBYTE queue_priority);

#endif /* APPQUEUE_H */
