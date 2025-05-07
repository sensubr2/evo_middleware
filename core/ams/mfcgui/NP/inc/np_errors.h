#ifndef __NDS_NP_RESULT_H__
#define __NDS_NP_RESULT_H__

/*! \file np_errors.h
	
    \brief Porting Layer error codes.
    
    Porting layer functions can return one of the following errors.<br>
    Same Error codes may have different meaning in contexts of different functions
    	  	 
*/

/*! 
\enum NP_RESULT
\brief Porting Layer Module return codes
*/ 
typedef enum  {	
#ifndef DVERNPNC_H
	NP_OK = 0, /*!< Success */
	NP_ERROR = -1 , /*!< Failure */
#endif
	NP_NOT_SUPPORTED  = -2,
	NP_ENTRY_NOT_FOUND = -11, /*!< Entry (File, Handle, etc) not found */
	NP_ACCESS_DENIED = -12, /*!< Access Denied */
	NP_INVALID_PARAMETER = -14, /*!< parameter is not valid */
	NP_BUFFER_TOO_SMALL  = -15, /*!< buffer length is insufficient to fulfill the operation */
    NP_TIMEOUT  = -16 /*!< Operation timeout*/	
} NP_RESULT;

typedef NP_RESULT NP_STATUS;/*!< Status type. Please use #NP_RESULT for return values */


#endif // __NDS_NP_RESULT_H__
