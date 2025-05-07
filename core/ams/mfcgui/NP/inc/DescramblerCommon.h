#ifndef _DSCR_COMMON_TYPES_
#define _DSCR_COMMON_TYPES_

#include "CATypes.h"

/*! \file DescramblerCommon.h
	
    \brief Descrambler types
    	  	 
*/
#define DSCR_CLEAR_MID -1	/*!< Indicating a clear stream */

typedef CA_INT32 DSCR_MID; 	/*!< Elementary stream id */

/*!
	\enum DSCRSTATUS
	\brief Descrambler module return codes.
	
*/
typedef enum {
	DSCR_OK			=	0,	/*!<Success */
	DSCR_ERROR    		=	-1,	/*!< General error occurred*/
	DSCR_INVALID_KEY 	=  	-2,	/*!< Key is invalid*/
	DSCR_KEY_NOT_FOUND	=	-3,	/*!< Key not found */
	DSCR_INVALID_PARAM 	=	-4	/*!< Invalid parameter  passed*/
}DSCRSTATUS;

#define DSCR_MAX_SALT_LEN 255

#ifdef PLT_VERIFIER_SECURECHANNEL_OFF
#define DSCR_CW_LEN 8
#else
#define DSCR_CW_LEN 16
#endif

 

#endif /*_DSCR_COMMON_TYPES_*/