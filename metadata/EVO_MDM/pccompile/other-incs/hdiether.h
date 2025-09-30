/*****************************************************************************
*  Copyright (c) 2006  : NDS Limited
*
*  P R O P R I E T A R Y	&	 C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name 	   : HDI TEST TOOL 4
*  Task/Module Name    	   : HDI/CORE
*  File Name		   : hdiether.h
*  Author		   : Yong-Hae Lee
*  Originated		   : 
*
*  Description		   : Data Type & HDI Function for Ethernet
*			   :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   sundlee  $$Date:   Aug 16 2006 12:47:02  $
*
******************************************************************************/

#ifndef _HDIETHER_H_
#define _HDIETHER_H_

/*****************************************************************************/
/* Defines																	 */
/*****************************************************************************/


/*****************************************************************************/
/* typedefs - enumerations													 */
/*****************************************************************************/
/* EN_NETWORK_STATUS is similar to CM_NETWORK_STATUS which is already defined in hdicable.h */
typedef enum en_network_status											 
{																		 
	EN_NO_ERROR = 0, 		/* No error */ 									 
	EN_EINVAL = 1, 			/* Invalid function call (parameter) */				 
	EN_ENETDOWN = 2, 		/* Network is down (send failed) */				 
	EN_ENETUNREACH = 3, 		/* Network unreachable (keep alive failed) */	 
	EN_ENOTINITIALIZED = 4, 	/* Not initialised */						 
	EN_EOUTPUTFULL = 5, 		/* Send failed due to output list being full */  
	EN_ERENTRANT = 6, 		/* Non re-entrancy error */						 
	EN_ERSCINITFAIL = 7, 		/* Resource initialisation failed */			 
	EN_ETIMEDOUT = 8 		/* Timeout */										 
} EN_NETWORK_STATUS;													 

/*****************************************************************************/
/* typedefs - structs / unions etc											 */
/*****************************************************************************/
typedef struct						 
{									 
	ULONG alignmentErrors;			 
	ULONG fcsErrors;				 
	ULONG singleCollisionFrames;	 
	ULONG multipleCollisionFrames;	 
	ULONG deferredTransmissions;	 
	ULONG lateCollisions;			 
	ULONG excessiveCollisions;		 
	ULONG internalMacTransmitErrors; 
	ULONG carrierSenseErrors;		 
	ULONG frameTooLongs;			 
	ULONG internalMacReceiveErrors;  
} EN_STAT_DATA;					 

/* TBD */
typedef struct						 
{									 
	ULONG dummy;			 
} EN_IOCTL_DATA;					 


/*****************************************************************************/
/* public function prototypes												 */
/*****************************************************************************/
extern HDI_STATUS CORERequestEthernetRxDataBuffer(USHORT length, void **buffer);
extern HDI_STATUS COREEthernetDataReceived(UBYTE *buffer, USHORT length);
extern HDI_STATUS COREEthernetDataSent(UBYTE *buffer);

 

/*******************************************************************************
 *
 *	Function Name : HDIEthernetInitialise
 *	Description   : 
 *	Parameters	  : 
 *	Changes 	  :
 *	Returns 	  : 
 *	  
 ******************************************************************************/
extern HDI_STATUS HDIEthernetInitialise(UBYTE *mac_address);

/*******************************************************************************
 *
 *	Function Name : HDIEthernetOpen
 *	Description   : 
 *	Parameters	  : 
 *	Changes 	  :
 *	Returns 	  : 
 *	  
 ******************************************************************************/
extern HDI_STATUS HDIEthernetOpen(void);

/*******************************************************************************
 *
 *	Function Name : HDIEthernetSend
 *	Description   : 
 *				  : 
 *	Parameters	  : 
 *	Changes 	  :
 *	Returns 	  : 
 *	  
 ******************************************************************************/
extern HDI_STATUS HDIEthernetSend(UBYTE *buffer, USHORT length);

/*******************************************************************************
 *
 *	Function Name : HDIEthernetSendDone
 *	Description   : 
 *	Parameters	  : 
 *	Changes 	  :
 *	Returns 	  : 
 *	  
 ******************************************************************************/
extern HDI_STATUS HDIEthernetSendDone(UBYTE *buffer, USHORT length, EN_NETWORK_STATUS *error);

/*******************************************************************************
 *
 *	Function Name : HDIEthernetClose
 *	Description   : 
 *	Parameters	  : 
 *	Changes 	  :
 *	Returns 	  : 
 *	  
 ******************************************************************************/
extern HDI_STATUS HDIEthernetClose(void);

/*******************************************************************************
 *
 *	Function Name : HDIEthernetSetMulticastList
 *	Description   : 
 *	Parameters	  : 
 *	Changes 	  :
 *	Returns 	  : 
 *	  
 ******************************************************************************/
extern HDI_STATUS HDIEthernetSetMulticastList(UBYTE *pMACAddr, USHORT elems);

/*******************************************************************************
 *
 *	Function Name : HDIEthernetRemoveMulticastList
 *	Description   :
 *	Parameters	  :
 *	Changes 	  :
 *	Returns 	  :
 *
 ******************************************************************************/
extern HDI_STATUS HDIEthernetRemoveMulticastList(UBYTE *pMACAddr, USHORT elems);

/*******************************************************************************
 *
 *	Function Name : HDIEthernetIoctl
 *	Description   : 
 *	Parameters	  : 
 *	Changes 	  :
 *	Returns 	  : 
 *	  
 ******************************************************************************/
extern HDI_STATUS HDIEthernetIoctl(EN_IOCTL_DATA *ioctl_data);

/*******************************************************************************
 *
 *	Function Name : HDIEthernetStats
 *	Description   : 
 *	Parameters	  : 
 *	Changes 	  :
 *	Returns 	  : 
 *	  
 ******************************************************************************/
extern HDI_STATUS HDIEthernetStats(EN_STAT_DATA *statistics);

/*******************************************************************************
 *
 *	Function Name : HDIEthernetDown
 *	Description   : 
 *	Parameters	  : 
 *	Changes 	  :
 *	Returns 	  : 
 *	  
 ******************************************************************************/
extern HDI_STATUS HDIEthernetDown(void);

#endif /* _HDIETHER_H_ */


