#ifndef __NDS_CA_RETURN_CODES_H__
#define __NDS_CA_RETURN_CODES_H__

/*! \file nds_ca_return_codes.h
	
    \brief CA return codes.
    	  	 
*/

/*! 
\enum CA_RESULT
\brief CA Module return codes
*/ 
typedef enum  {
	
	CA_OK = 0, 					/*!< Success */
	CA_ERROR = -1 , 				/*!< General error occurred */
	CA_NOT_SUPPORTED  = -2, 			/*!< The feature is not supported */
	CA_NO_MEMORY      = -3, 			/*!< Out of memory */
	CA_WRONG_SESSION_ID  = -4, 		/*!< Call to specific API function with unknown session ID */
	CA_UNKNOWN_TYPE     = -5, 		/*!< The data type is unknown. For example pass CA_CHANNEL_DATA when the type member is not one of the CA_CHANNEL_DATA_TYPE */
	CA_VERIFIER_NOT_RUNNING  = -6, 	/*!< Using CA functions without calling CA_Init */
	CA_STACK_EMPTY  = -7, 			/*!< Internal use */
	CA_STACK_FULL  = -8,				/*!< Internal use */
	CA_NOT_FOUND  = -9, 			/*!< Item not found */
	CA_TIMEOUT  = -10,				/*!< operation timed out */
	CA_ENTRY_NOT_FOUND = -11, 		/*!< Entry (File, Handle, etc) not found */
	CA_ACCESS_DENIED = -12, 			/*!< Access Denied */
	CA_UNKNOWN_HANDLE = -13,	 	/*!< Operation on unknown handle */
	CA_INVALID_PARAMETER = -14, 		/*!< parameter passes is not valid */
	CA_BUFFER_TOO_SMALL      = -15, 	/*!< Buffer passes is to small */
	CA_KEY_NOT_FOUND = -16, 			/*!< Key not found */
	CA_UNKNOWN_SIM = -17, 			/*!< there is a SIM, but not from NDS*/
	CA_SIM_COMMUNICATION_ERROR = -18 	/*!< There is no SIM at all or has some communication problem*/
} CA_RESULT;

typedef CA_RESULT CA_STATUS;/*!< CA Status type. Please use #CA_RESULT for return values */


#endif // __NDS_CA_RETURN_CODES_H__
