#include "xtvtypes.h"
typedef XULONG CTM_LISTENER_NOTIFY_PARAMS_HANDLE;
typedef XSTATUS CTM_TRANSFER_ERROR;
#define IP_DEFS_MAX_HTTP_URL_LEN (1024)

/*! @brief  Possible extended info types for a notification. */
typedef enum _CTM_NFY_EXT_INFO_TYPE 
{
	E_CTM_LISTENER_NFY_INFO_UNDEF = 0,	/*!< @brief undef value */

	E_CTM_LISTENER_NFY_URL_REDIRECTION,	/*!< @brief URL for redirection */
	
	E_CTM_LISTENER_NFY_INFO_LAST		/*!< @brief Last value (don't use it) */
} CTM_NFY_EXT_INFO_TYPE;

/*! @brief  Possible values for the different extended info types. 
See also #CTM_NFY_EXT_INFO_TYPE. */
typedef union _CTM_NFY_EXT_INFO_VAL
{
	char	pUrlRedirection[IP_DEFS_MAX_HTTP_URL_LEN];	/*!< @brief URL for redirection, as a null terminated string */
} CTM_NFY_EXT_INFO_VAL;
#if 1
XSTATUS CTM_LISTENER_GetCurrByteCount(CTM_LISTENER_NOTIFY_PARAMS_HANDLE handle,
									  XI64 *pCurr_byte_count)
{
	return 0;
}

XSTATUS CTM_LISTENER_GetPrevByteCount(CTM_LISTENER_NOTIFY_PARAMS_HANDLE handle,
									  XI64 *pPrev_byte_count)
{
	return 0;
}

XSTATUS CTM_LISTENER_GetCurrTimeStamp(CTM_LISTENER_NOTIFY_PARAMS_HANDLE handle,
									  XDURATION *pCurr_time_stamp)
{
	return 0;
}

XSTATUS CTM_LISTENER_GetPrevTimeStamp(CTM_LISTENER_NOTIFY_PARAMS_HANDLE handle,
									  XDURATION *pPrev_time_stamp)
{
	return 0;
}

XSTATUS CTM_LISTENER_GetFileByteCount(CTM_LISTENER_NOTIFY_PARAMS_HANDLE handle,
									  XI64 *pFile_byte_count)
{
	return 0;
}

XSTATUS CTM_LISTENER_GetUserData(CTM_LISTENER_NOTIFY_PARAMS_HANDLE handle,
								 XULONG *pUser_data)
{
	return 0;
}

XSTATUS CTM_LISTENER_GetErrorCode(CTM_LISTENER_NOTIFY_PARAMS_HANDLE handle,
								 CTM_TRANSFER_ERROR *pError_code)
{
	return 0;
}

XSTATUS CTM_LISTENER_GetExtendedInfo(CTM_LISTENER_NOTIFY_PARAMS_HANDLE handle,
									 CTM_NFY_EXT_INFO_TYPE	infoType,
									 CTM_NFY_EXT_INFO_VAL	*pExtendedInfo)
{
	return 0;
}

#endif