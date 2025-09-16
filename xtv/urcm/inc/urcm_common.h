#ifndef __URCM_COMMON_H__
#define __URCM_COMMON_H__

/*! @file urcm_common.h
 *  @brief :-
 *  It provides all the common structures, definitions and functions used in URCM module.
 */

#ifdef __cplusplus
extern "C" {
#endif


/* system include files */
#include <string.h>

/* project include files */
#include "urcm.h"
#include "apitype.h"
#include "content_util.h"


typedef USHORT URCM_REQUEST_INDEX;		/*Request index*/

/*Enumeration of interface type*/
typedef enum URCM_INTERFACE_TYPE_
{
	URCM_INTERFACE_TYPE_CHECK_CONFLICT,		/*Check  Conflict interface type*/
	URCM_INTERFACE_TYPE_GET_CONFLICT_SETS,	/*Get Conflict sets Interface type*/
	URCM_INTERFACE_TYPE_GET_CONFLICT_ITEMS,	/*Get Conflict items Interface type*/
	URCM_INTERFACE_TYPE_RESOLVE_CONFLICT,	/*Resolve connflict Interface type*/
	
}URCM_INTERFACE_TYPE;

/*Enumeration of message type*/
typedef enum URCM_MSG_TYPE_
{
	URCM_MSG_TYPE_SERVICE_REQUEST,			/*Service request*/
	URCM_MSG_TYPE_RCM_NOTIFICATION,			/* RCM notification*/
	URCM_MSG_TYPE_XINIT_MODE_CHANGE, 		/* Xinit mode change notification*/
	URCM_MSG_TYPE_XINIT_STOP_DEV,			/* Xinit stop device notification*/
}URCM_MSG_TYPE;

/*Enumeration of module type*/
typedef enum URCM_MODULE_TYPE_
{
	URCM_MODULE,	 /*Generic URCM module*/
	URCM_RCM_MODULE, /*RCM specific URCM module*/
	URCM_PPS_MODULE, /*PPS specific URCM module*/
	
}URCM_MODULE_TYPE;

/*! Structures*/

/* Structure of URCM message*/
typedef struct URCM_MSG_
{
	USHORT 	module;	/*Id of module to handle - URCM_MODULE_TYPE*/
	USHORT 	type;	/*message type - URCM_MSG_TYPE*/
	ULONG  	data;	/* data of message*/
	ULONG	data1;	/* data of message*/
}URCM_MSG;


/* URCM internal booking target structure*/
typedef struct URCM_INT_TARGET_
{
    URCM_TARGET_TYPE 	target_type;  		 								/*!< Target type */
    UBYTE 				target_identifier[URCM_TARGET_IDENTIFIER_MAX_LEN];  /*!< Target used to specify in which device the operation to be done */
	USHORT		 	    target_identifier_len; 								/*!< Target identifier length*/
	
}URCM_INT_TARGET;


/* URCM internal conflict initiator structure*/
typedef struct URCM_INT_CONFLICT_INITIATOR_
{
	URCM_REQUEST_TYPE request_type;										     		 /*!< type of the request (live change/record book)*/
	UBYTE		      content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN]; 	 /*!< Content identifier of initiator*/
	USHORT			  content_identifier_len;										 /*!< Content identifier length*/
	URCM_INT_TARGET   target;													 	 /*!< Target on which booking to be done*/

	union
	{
		URCM_TBR_INFO tbr_info;   /*!<  TBR request info*/
		USHORT		  context_id; /*!< context info*/
		ULONG		  quota_id;	  /*!<  Quota id to transfer*/
		ULONG		  exp_size;	  /*!<  Expected size of PDL item*/
	}request_info;																 /*!<  request specific info*/

} URCM_INT_CONFLICT_INITIATOR;


/* URCM internal conflict item structure*/
typedef struct URCM_INT_CONFLICTED_ITEM_
{
    UBYTE		 			 content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN];        /*!< Content identifier */
	USHORT					 content_identifier_len;											/*!< Content identifier length*/
	URCM_REQUEST_TYPE		 item_type;		       												/*!< type of the item(live/record)*/
	URCM_CONFLICT_ITEM_TYPE  conflicting_type;          										/*!< type of conflicting (used in legacy UI)*/
	
}URCM_INT_CONFLICTED_ITEM;


/* URCM internal conflict set structure*/
typedef struct URCM_INT_CONFLICTED_SET_
{
    USHORT 					      no_of_items;  	   							/*!< Number of items */
	URCM_CONFLICT_SET_TYPE	      type;				  							/*!< Type of the set*/
	URCM_INT_TARGET  			  target;			  							/*!< Target on which suggesion is found*/
    URCM_INT_CONFLICTED_ITEM 	  conflict_items[URCM_MAX_ITEMS_PER_SET];       /*!< Array of conflicting items */
	
}URCM_INT_CONFLICTED_SET;


/* Structure to hold information of check conflict interface*/
typedef struct URCM_CHECK_CONFLICT_REQUEST_
{
	BOOLEAN			  			  isUsed;   	 /* Is the object used*/
	URCM_CHECK_CONFLICT_CALLBACK  callback; 	 /*callback to inform status asynchronously*/
	ULONG						  conflict_mask; /*Mask of conflict found*/
	URCM_STATUS					  status;		 /*Result status*/
 	
}URCM_CHECK_CONFLICT_REQUEST;


/* Structure to hold information of get conflict sets interface*/
typedef struct URCM_GET_CONFLICT_SETS_REQUEST_
{
	BOOLEAN			  			 isUsed;		 /* Is the object used*/
	ULONG		                 conflict_mask;  /*mask of the conflicts (More than one conflict is not supported as of now)*/
	URCM_CONFLICT_SETS_CALLBACK  callback;       /*callback to inform status asynchronously*/
 	
}URCM_GET_CONFLICT_SETS_REQUEST;

/* Structure to hold information of get conflict items interface*/
typedef struct URCM_GET_CONFLICT_ITEMS_REQUEST_
{
	BOOLEAN			  			  isUsed;		  /* Is the object used*/
	ULONG		                  conflict_mask;  /*mask of the conflicts (More than one conflict is not supported as of now)*/
	URCM_CONFLICT_ITEMS_CALLBACK  callback;       /*callback to inform status asynchronously*/
 	
}URCM_GET_CONFLICT_ITEMS_REQUEST;


/* Structure to hold information of resolve conflict interface*/
typedef struct URCM_RESOLVE_CONFLICT_REQUEST_
{
	BOOLEAN			  				isUsed;		    	 /* Is the object used*/
	BOOLEAN						    is_commit;      	 /*whether to commit or test*/
	ULONG		      				conflict_mask;   	 /*mask of the conflicts (More than one conflict is not supported as of now)*/
	URCM_RESOLVE_CONFLICT_CALLBACK  callback;  		     /*callback to inform status asynchronously*/
	URCM_INT_CONFLICTED_SET		    sel_conflict_set;	 /* selected set to resolve conflict*/
	
}URCM_RESOLVE_CONFLICT_REQUEST;

/* Structure to hold information of request*/
typedef struct URCM_REQUEST_
{
	BOOLEAN			  			isUsed;			/* Is the object used*/
	BOOLEAN			  			isSynch;		/* Is the request to be handled synchronously*/
	URCM_INTERFACE_TYPE 		interface_type;	/*Type of interface*/
	void*			  			interface_data;	/*Interface specific data*/
	URCM_USER_TAG               user_tag; 		/*user tag to differentiate asynchronous callbacks*/
	URCM_INT_CONFLICT_INITIATOR initiator; 		/*Conflict initiator info*/
 	
}URCM_REQUEST;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
URCM_STATUS URCM_CheckInitialized (void);
/*!<
  \Description: Checks whether URCM initialized
  \Returns: URCM_STATUS_OK or URCM_STATUS_NOT_INITIALIZED
\*===========================================================================*/

/*===========================================================================*/
URCM_STATUS URCM_SendMsg (URCM_MSG* msg);
/*!<
  \Description: Send a message to URCM task
  \Parameters: 
      \- msg : Message to be sent
  \Returns: URCM_STATUS_OK or URCM_STATUS_ERROR
\*===========================================================================*/

/*===========================================================================*/
URCM_STATUS URCM_HandleImmConflictNotification (  URCM_INT_CONFLICT_INITIATOR *initiator,
															ULONG						conflict_mask,
															URCM_CONFLICT_NOTIFICATION	conflict_notification);
/*!<
  \Description: Handles the immediate conflict notifications
  \Parameters: 
	  \- initiator : conflict initiator
	\- conflict_mask :	conflict types (More than one conflict is not supported as of now)
	\- conflict_notification : type of conflict notification
  \Returns: URCM_STATUS_OK or URCM_STATUS_ERROR
\*===========================================================================*/ 

/*===========================================================================*/
URCM_STATUS URCM_HandleCheckConflictResponse (URCM_REQUEST_INDEX reqIndex, URCM_STATUS status, ULONG conflict_mask);
/*!<
  \Description: Handles the check conflict response from target specific module
  \Parameters: 
      \- reqIndex : request index
  	\- status : status of request
  	\- conflict_mask : conflict mask 
  \Returns: URCM_STATUS_OK or URCM_STATUS_ERROR
\*===========================================================================*/

/*===========================================================================*/
URCM_STATUS URCM_HandleGetConflictSetsResponse (URCM_REQUEST_INDEX reqIndex, URCM_STATUS status, 
																		URCM_INT_CONFLICTED_SET	* sug_sets, USHORT num_of_sets);
/*!<
  \Description: Handles the get conflict sets  response from target specific module
  \Parameters: 
      \- reqIndex : request index
  	\- status : status of request
  	\- sug_sets : suggestion sets
  	\- num_of_sets: number of sets
  \Returns: URCM_STATUS_OK or URCM_STATUS_ERROR
\*===========================================================================*/

/*===========================================================================*/
URCM_STATUS URCM_HandleGetConflictItemsResponse (URCM_REQUEST_INDEX reqIndex, URCM_STATUS status, 
																		URCM_INT_CONFLICTED_ITEM* conf_items, USHORT num_of_items);
/*!<
  \Description: Handles the get conflict items response from target specific module
  \Parameters: 
      \- reqIndex : request index
  	\- status : status of request
  	\- conf_items : conflict items
  	\- num_of_items: number of items
  \Returns: URCM_STATUS_OK or URCM_STATUS_ERROR
\*===========================================================================*/

/*===========================================================================*/
URCM_STATUS URCM_HandleResolveConflictResponse (URCM_REQUEST_INDEX reqIndex, URCM_STATUS status, URCM_CONFLICT_STATUS conf_status);
/*!<
  \Description: Handles the resolve conflict response from target specific module
  \Parameters: 
      \- reqIndex : request index
  	\- status : status of request
  	\- conf_status : status of conflict
  \Returns: URCM_STATUS_OK or URCM_STATUS_ERROR
\*===========================================================================*/

/*===========================================================================*/
URCM_STATUS URCM_GetRequest (URCM_REQUEST_INDEX reqIndex, URCM_REQUEST *request);
/*!<
  \Description: Returns the request object from request array.
  \Parameters: 
      \- reqIndex : request index
  	\- request : request object
  \Returns: URCM_STATUS_OK or URCM_STATUS_ERROR
\*===========================================================================*/
	
/*===========================================================================*/
URCM_STATUS URCM_GetInterfaceData (URCM_REQUEST_INDEX reqIndex,URCM_INTERFACE_TYPE interface_type, void *interface_data);
/*!<
  \Description: Returns the request object from request array.
  \Parameters: 
	  \- reqIndex : request index
	  \- interface_type : interface type
	  \- interface_data: interface data
  \Returns: URCM_STATUS_OK or URCM_STATUS_ERROR
\*===========================================================================*/

#ifdef __cplusplus
}
#endif

#endif /* !__URCM_COMMON_H__ */


