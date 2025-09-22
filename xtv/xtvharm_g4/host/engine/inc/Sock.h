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
*  Project Name			: XTV Harmonizer
*  Task/Module Name		:
*  File Name			: Sock.h
*  Author				: Shlomi Rosenberg
*  Originated			: 30/07/01 
*						:
*  Description			: Header file for TCP/IP Socket sample application.
*						: The communication module was developed for the Harmonizer tool(RASP/XTVFS), but it is 
*						: a general module that gives the ability to comunicate the Target(IRD) and the
*						: Host (PC).
*						:
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 1 $$Author: Obental $$Date: 7/20/05 8:44p $
*
******************************************************************************/

/****************************************************************
*							VSS									*
*****************************************************************
*$Archive: /XTV/XTVHarmonizer/HarmG4/Host/engine/inc/Sock.h $Author: SWaksman
*$Date: 7/20/05 8:44p $Modtime:
*$Revision: 1 $Workfile:
*$History: Sock.h $ 	File history, VSS format
 * 
 * *****************  Version 1  *****************
 * User: Obental      Date: 7/20/05    Time: 8:44p
 * Created in $/XTV/XTVHarmonizer/HarmG4/Host/engine/inc
 * copy Host(GUI) files from ClearCase to SourceSafe
 * Version G4 4.0.6
 * Source: 
 * From Stream:       G4env_proj\G4env_proj_Integration
 * base line:             G4env_proj_07_20_2005_G4_406.4626
 * Selector: baseline:G4env_proj_07_20_2005_G4_406.4626@\SkyLA_PVOB
 * 
 * *****************  Version 4  *****************
 * User: Swaksman     Date: 12/16/01   Time: 1:30p
 * Updated in $/XTV/XTVHarmonizer/UserInterface/GUI/MFC/COMMUNICATION.DLL/INC
 * For labeling generic version.
 * 
 * *****************  Version 2  *****************
 * User: Swaksman     Date: 11/15/01   Time: 11:02a
 * Updated in $/XTV/XTVHarmonizer/UserInterface/GUI/MFC/COMMUNICATION.DLL/INC
 * Set header to be VSS compliant.
*/

#define	MAX_PATH_LEN	10					/* Maximum items of path section of a packet. */		
#define	MAX_DATA		1000				/* Maximum items of data section of a packet. */
#define DATA_SIZE		(MAX_DATA * 4)		/* Packet data section size in bytes. */
#define MODULE			0					/* Module sending the packet. */
#define PORTNUM         5000				/* Port number */
#define HOSTNAME        "localhost"			/* Server name string */
                                      
/*#define IP_1			10					
#define IP_2			10					
#define IP_3			251					
#define IP_4			70	*/			


typedef struct xethernet_packet				/* Packet definition. */
{
	XULONG module;							/* Module sending the packet. */
	XULONG action;							/* Packet action. */
	XULONG path[MAX_PATH_LEN];				/* Path to commit action on. */
	XULONG data[MAX_DATA];					/* Data delivered. */
	XULONG data_len;						/* Data length in bytes. */
} XPACKET;





