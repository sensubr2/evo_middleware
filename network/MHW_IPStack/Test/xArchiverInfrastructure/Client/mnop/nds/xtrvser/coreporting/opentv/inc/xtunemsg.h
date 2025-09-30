/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted 
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV PSC
*  Task/Module Name    :  
*  File Name           :  xtunemsg.c
*  Author              :  Reuven Wachtfogel
*  Originated          :  01/06/00  09:52:51
*
*  Description         : Receive OTV messages for tsl and trec
*					   : 
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 1 $$Author: Ninbari $$Date: 11/20/01 2:50p $
*
******************************************************************************/

/****************************************************************
*							VSS									*
*****************************************************************
*$Archive: /NEW/Modules/PSC/CP_SkyPlus/Inc/xtunemsg.h $
*$Author: Ninbari $ 										
*$Date: 11/20/01 2:50p $
*$Modtime: 11/07/01 3:28p $ 
*$Revision: 1 $
*$Workfile: xtunemsg.h $								
*$History: xtunemsg.h $
 * 
 * *****************  Version 1  *****************
 * User: Ninbari      Date: 11/20/01   Time: 2:50p
 * Created in $/NEW/Modules/PSC/CP_SkyPlus/Inc
 * 
 * *****************  Version 2  *****************
 * User: Mkraus       Date: 3/19/01    Time: 3:51p
 * Updated in $/XTV/XTV_0_5/Environment/PC/PC_PSC_OpenTV/TunerRecorder/INC
 * added headers to trec private header files
 * ****************************************************/

#ifndef XTUNEMSG_H
#define XTUNEMSG_H

PKGFUNC void MYTUNE_MessageHandler (TREC *this _in_out_ ,optv_message *msg _in_);

#endif
