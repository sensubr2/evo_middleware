#ifndef __FT_TYPES_H__
#define __FT_TYPES_H__

#include "ip_defs.h"

typedef int FT_Handle;
typedef FT_Handle FT_TransferHandle;
typedef FT_Handle FT_SourceHandle;
typedef FT_Handle FT_SinkHandle;

typedef enum _FT_TriggerEvent {
	FT_EV_STARTED,
	FT_EV_COMPLETE,
	FT_EV_ERROR,
	FT_EV_STOPPED,
	FT_EV_PROGRESS_REPORT,
} FT_TriggerEvent;

typedef enum _SinkFS {
	VFS = 0, // content file system
	DFS,     // metadata file system
} SinkFS;

/*! @brief  Possible extended info types for a notification. */
typedef enum _FT_NFY_EXT_INFO_TYPE 
{
	E_FT_NFY_INFO_UNDEF = 0,	/*!< @brief undef value */

	E_FT_NFY_URL_REDIRECTION,	/*!< @brief URL for redirection */

	E_FT_NFY_INFO_LAST		/*!< @brief Last value (don't use it) */
} FT_NFY_EXT_INFO_TYPE;

/*! @brief  Possible values for the different extended info types. 
See also #FT_NFY_EXT_INFO_TYPE. */
typedef union _FT_NFY_EXT_INFO_VAL
{
	char	pUrlRedirection[IP_DEFS_MAX_HTTP_URL_LEN];	/*!< @brief URL for redirection, as a null terminated string */
} FT_NFY_EXT_INFO_VAL;

#endif
