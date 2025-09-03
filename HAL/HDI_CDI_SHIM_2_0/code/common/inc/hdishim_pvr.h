/*****************************************************************************
*  Copyright (c) 2008  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MOR
*  Task/Module Name    :  HDI to CDI Conversion Layer
*  File Name           :  hdishim_pvr.h
*  Author              :  Karthik S
*  Originated          :  15/03/2012
*
*  Description         :  HDI SHIM - PVR Prototypes
*
******************************************************************************
*  Modification History  (Ref. CVS for Modification History)
*  ---------------------------------------------------------------------------
*  $Revision:   1.0  $$Author:   karthiks  $$Date:   Mar 15 2012 19:45:29  $
*
******************************************************************************/
/*CQ=>ULive01137606 - Handling of REMUX RESET request in SHIM for BDL feature v2.59,v2.63*/
/*CQ=>ULive01148353-CLONE of 1142430: [IN] Unable to playback any content after removing and re-inserting the Ethernet cable during the  ... v2.79*/
/*CQ=>ULive01137969 - USB tuner support handling v3.06_CI_234*/
/*CQ=> ULive01467869 Post a new key event with key state as repeat to Core. Initial changes done.v3.29_CI_261*/
/*CQ=>ULive01467869=>Post a new key event with key state as repeat to Core v3.36_CI_268*/

#ifndef __HDISHIM_PVR_H__
#define __HDISHIM_PVR_H__



/* The Following event will be notified in case of REMUX RESET.
The Payload shall be of type HDISHIM_PL_REMUX_RESET  */
#define HDISHIM_EV_REMUX_RESET  (HDI_EV_OFFSET + 0x00FE)

/*HDI SHIM Error Codes base start, the SHIM errors can be above 0x1000 till 0xFFFF*/
#define HDISHIM_STATUS_BASE	0x1000


#define HDISHIM_ERR_FRONTEND_NOT_AVAILABLE ( HDISHIM_STATUS_BASE + 0x0A ) 		/*0x100A*/
#define HDISHIM_ERR_SERVER_ACCESS_FORBIDDEN ( HDISHIM_STATUS_BASE + 0x0B ) 	/*0x100B*/
#define HDISHIM_ERR_SERVER_BUSY ( HDISHIM_STATUS_BASE + 0x0C ) 					/*0x100C*/
#define HDISHIM_ERR_READ_ERROR ( HDISHIM_STATUS_BASE + 0x0D ) 					/*0x100D*/
#define HDISHIM_ERR_SERVER_CONNECTION_ERROR ( HDISHIM_STATUS_BASE + 0x0E ) 	/*0x100E*/
#define HDISHIM_ERR_CLIENT_CONNECTION_LOST ( HDISHIM_STATUS_BASE + 0x0F ) 		/*0x100F*/
#define HDISHIM_ERR_NETWORK_READ_TIME_OUT  ( HDISHIM_STATUS_BASE + 0x10 ) 		/*0x1010*/
#define HDISHIM_ERR_CLIENT_CONNECTION_FAILED  ( HDISHIM_STATUS_BASE + 0x11 ) 	/*0x1011*/

typedef struct 
{ 
    XCONNECTION xconnection; 
} HDISHIM_PL_REMUX_RESET;

/* API's used for REMUX RESET */

/* HDIPrepareRecordXt performs a subset of the HDIOpenRecordXt function, 
opening the CDI devices without allocating the software resources used by the xconnection. 
The API shall be invoked for BDL recording as part of the remux reset sequence. */

HDI_STATUS  HDISHIMPrepareRecordXt(TAG tag);

/* HDIFreeRecordXt performs a subset of the HDICloseFileXt function, 
closing the CDI devices without closing the software resources used by the xconnection.
The API shall be invoked for BDL recording as part of the remux reset sequence. */
HDI_STATUS  HDISHIMFreeRecordXt(TAG tag);

/* HDISHIM_SetFileVirtualBoundary sets virtual boundary for playback in big recording . */
HDI_STATUS HDISHIM_SetFileVirtualBoundary (TAG tag, ULONG start_pos_in_ms, ULONG end_pos_in_ms);

#endif  /* __HDISHIM_PVR_H__ */
