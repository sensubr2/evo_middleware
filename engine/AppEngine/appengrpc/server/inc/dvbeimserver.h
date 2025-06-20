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
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :
*  File Name           :
*  Author              :  Mei, Frank
*  Originated          :                                                      *
*                                                                             *
*  Description         :  DVBEIM server
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.47  $$Author:   dipankard  $$Date:   Jul 19 2007 17:17:54 $ *
*                                                                             *
******************************************************************************/

#ifndef _DVBEIM_SERVER_H_
#define _DVBEIM_SERVER_H_

/*******************************************************************************
 *  Function    : ENGAPIDvbEimGetDVBEitPFProgramEventInfo_Stub
 *  Description : Refer ENGAPIDvbEimGetDVBEitPFProgramEventInfo
 *
 *  Parameters  : Default Handler arguments
 *  Returns     : SYSTEM_STATUS_OK on success, Other STATUS value if an sending failed
 ******************************************************************************/
SYSTEM_STATUS ENGAPIDvbEimGetDVBEitPFProgramEventInfo_Stub(uint32_t msg_id,
                                                           uint8_t *pl, 
                                                           uint32_t pl_sz, 
                                                           IPCUtil_Message *msg);

#endif /* _DVBEIM_SERVER_H_ */

