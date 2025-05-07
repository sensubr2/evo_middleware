/*****************************************************************************
*  Copyright (c) 1999  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :   
*  Task/Module Name    :    SYSTEM
*  File Name           :    MD5.H
*  Author              :    Vimaladhithan Krishnan
*  Originated          :    
*
*  Description         :    Header for MD5.C
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   convend  $$Date:   Oct 29 2004 16:10:52  $
*
******************************************************************************/
#ifndef _MD5_HEADER_H_
#define _MD5_HEADER_H_

/*Picked up from the original Implementation of Md5 in Treck*/
#ifndef TM_UL
#define TM_UL(x) x##UL
#endif /* TM_UL */

#ifndef TM_L
#define TM_L(x) x##L
#endif /* TM_L */

void Md5Init (void* contextPtr);
void Md5Update (void* contextPtr, UBYTE* inBufPtr, LONG inLen, ULONG offset);
void Md5Final (UBYTE* digestPtr, void * contextPtr);
void tfMd5Init (void* contextPtr);
void tfMd5Update (void* contextPtr, UBYTE* inBufPtr, LONG inLen, ULONG offset);
void tfMd5Final (UBYTE* digestPtr, void * contextPtr);



#endif /*MD5_HEADER*/


