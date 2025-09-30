
/* ANSI Includes */
#include <stdio.h>
/* CMCF includes */
//#include "system_common.h"

/* API includes */
#include "type.h"
#include "apitype.h"
#if 0

/* XTV includes */
#include "x37_ctlg.h"
#include "locator.h"
#endif
#include "x37_common.h"
#include "x37_ctlg.h"

/* LPS includes */
//#include "lpsapi_common.h"

/* XTV includes */
//#include "xsignup.h"
//#include "msptypes.h"

/* Internal includes */
//#include "dp_api.h"
//#include "dpp_pvr_api.h"

typedef enum MEDIA_SESSION_TYPE_ {

    E_CDL_MEDIA_SESSION,            /*indicates download session */
    E_TRANSCODE_MEDIA_SESSION,      /* indicates the transcoding session*/
    E_TRANSFER_MEDIA_SESSION,       /* indicates transfer of transcoded content */
    /* NOTE: More sesssion types will be added as need arises
       When a new session type is added MAX_MEDIA_SESSION_TYPES has to be updated*/
    E_UNDEFINED_MEDIA_SESSION = 0xFFFFFFFF

} MEDIA_SESSION_TYPE;


typedef enum MEDIA_SESSION_QUERY_TYPE_ {

    E_QUERY_BY_XPROGRAM_ID = 0,            /* Query by program id */
    E_QUERY_BY_XPROGHANDLE,                /* Query by program handle */
    E_QUERY_BY_TRANSCODE_XPROGRAM_ID,      /* Query by transcode prog_id */
    E_QUERY_BY_TRANSCODE_XPROGHANDLE,      /* Query by transcode program handle */
    E_QUERY_BY_TRANSFER_XPROGRAM_ID,       /* Query by transfer prog_id */
    E_QUERY_BY_TRANSFER_XPROGHANDLE,        /* Query by transfer program handle */
    E_QUERY_BY_ABR_VOD_XPROGRAM_ID            /* Query by abr vod program id */
} MEDIA_SESSION_QUERY_TYPE;



typedef struct MEDIA_SESSION_QUERY_INFO_ {

    MEDIA_SESSION_QUERY_TYPE    query_type;     /* Mention query type here */

    union QUERY_INFO_UNION_ {

        XPROGRAM_ID    prog_id;
        XPROGHANDLE    prog_handle;

        /* More params can be added here */

    } type;

} MEDIA_SESSION_QUERY_INFO;


typedef ULONG   MEDIA_SESSION_HANDLE;
typedef LONG    MSP_STATUS;
typedef int SESSION_PROPERTY;



void MSP_FindSession (MEDIA_SESSION_QUERY_INFO query_info,
                      MEDIA_SESSION_HANDLE *session_handle)
{
}

MSP_STATUS MSP_GetMediaSessionProperty (MEDIA_SESSION_HANDLE session_handle,
                                        SESSION_PROPERTY sess_prop,
                                        void* value)

{
    return 0;

}
