/*****************************************************************************
*  Copyright (c) 2001  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  CA Generic Interface
*  File Name           :  CaEmail.h
*  Author              :  Nicholas Howroyd
*  Originated          :  02 July 2001
*
*  Description         :  Email header for NDS Jupiter N3T009 based CA Module
*			           :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*	08.01.96 - v1.0		Initial version.
*
*  $Revision:   1.2  $$Author:   POWERC  $$Date:   20 Dec 2001 12:59:38  $
*
******************************************************************************/
#ifndef CAEMAIL_H
#define CAEMAIL_H

/**************
* Prototypes  *  
**************/

void CaInitEmail(void *dummy);
GCA_STATUS CaEmailLockDB(void);
GCA_STATUS CaEmailUnlockDB(void);
GCA_STATUS CaEmailGetNumMsgs(UBYTE *num_unread_email, UBYTE *total_num_email);
GCA_STATUS CaEmailGetProperties(UBYTE message_index, CA_EMAIL_RECORD *email_record);
GCA_STATUS CaEmailGetText(USHORT email_id, ULONG text_offset, ULONG text_length, UBYTE *email_text);
GCA_STATUS CaEmailDelete(USHORT email_id);
GCA_STATUS CaEmailMarkAsRead(USHORT email_id);
void CaEmailHandleChangeInStatus(ULONG payload_length, UBYTE *payload_ptr);


#endif


