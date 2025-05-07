#ifdef ENABLE_TTML_SUBTITLES
#include "fusion2core.h"
#endif

#include "cappres_subt_track.h"
#include "cappres_friend.h"
#include "cappres_horizontal_subt_display.h"


/*****************************************************************************/

SYSTEM_STATUS CAPPRES_SUBT_TRACK_Init( void )
{
    SYSTEM_STATUS status = CAPPRES_STATUS_ERROR;

    CAPPRES_PRINT_FN_ENTRY("CAPPRES_SUBT_TRACK_Init");

    if (!SYSTEM_STATUS_IS_OK (CAPPRES_Init()))
    {
        CAPPRES_PRINT_E(("CAPPRES_Init Fails"));
    }   
    else
    {
        if (CAPPRES_HorizontalSubtOpenFontObject( ) != CAPPRES_SUBT_TRACK_STATUS_OK)
        {
            CAPPRES_PRINT_E(("Can't Initialise horizontal_subt Font Object\n"));
        }
        else
        {
            status = CAPPRES_STATUS_OK;
        }
    }
        
    CAPPRES_PRINT_FN_EXIT("CAPPRES_SUBT_TRACK_Init");
        
    return status;
}

/*****************************************************************************/

SYSTEM_STATUS CAPPRES_SUBT_TRACK_Term( void )
{
   CAPPRES_HorizontalSubtCloseFontObject( );
   
  return CAPPRES_Term();
}
