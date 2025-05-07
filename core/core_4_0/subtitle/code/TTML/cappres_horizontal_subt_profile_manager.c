#ifdef ENABLE_TTML_SUBTITLES
#include "fusion2core.h"
#endif

#include "cappres_horizontal_subt_player.h"
#include "cappres_horizontal_subt_display.h"
#include "cappres_horizontal_subt_demux.h"
#include "cappres_horizontal_subt_profile_manager.h"
#include "cappres_horizontal_subt_TTML.h"

#ifndef ENABLE_TTML_SUBTITLES
#include "cappres_horizontal_subt_SRT.h"
#endif
#include "cappres_horizontal_subt_common.h"

/*---------------------------------------------------------------------------*/
#ifdef SUBT_TRACK_SRT
SYSTEM_STATUS CAPPRES_HORI_SUBT_InitSRT_Player(CAPPRES_SUBT_TRACK_Player aPlayer, const CAPPRES_SUBT_TRACK_PlayerStartParamBag *pstPlayerStartParamBagParam);
SYSTEM_STATUS CAPPRES_HORI_SUBT_TermSRT_Player(CAPPRES_SUBT_TRACK_Player aPlayer);
#endif

#ifdef SUBT_TRACK_TTML
SYSTEM_STATUS CAPPRES_HORI_SUBT_InitTTML_Player(CAPPRES_SUBT_TRACK_Player aPlayer, const CAPPRES_SUBT_TRACK_PlayerStartParamBag *pstPlayerStartParamBagParam);
SYSTEM_STATUS CAPPRES_HORI_SUBT_TermTTML_Player(CAPPRES_SUBT_TRACK_Player aPlayer);
#endif


#ifdef SUBT_TRACK_SRT
SYSTEM_STATUS CAPPRES_HORI_SUBT_InitSRT_Player(CAPPRES_SUBT_TRACK_Player aPlayer, const CAPPRES_SUBT_TRACK_PlayerStartParamBag *pstPlayerStartParamBagParam)
{
    CAPPRES_HORI_SUBT_DisplayRec      decoderDisplayInterface[1];
    SYSTEM_STATUS                     status = CAPPRES_SUBT_TRACK_STATUS_OK;
    CAPPRES_HORI_SUBT_SRT_Reader        SRTReader = NULL;

    CAPPRES_PRINT_FN_ENTRY("CAPPRES_HORI_SUBT_Init_SRT");

    (void)aPlayer; /*misra*/

    /* Create horizontal_subt subtitle decoder */
    aPlayer->decoder = (void*) CAPPRES_HORI_SUBT_SRT_decoder_new();

    if(aPlayer->decoder == NULL)
    {
        CAPPRES_PRINT_E(("Can't create a horizontal_subt decoder"));
        status = CAPPRES_SUBT_TRACK_STATUS_ERROR;
    }
    else
    {
        /* Init the display interface of the Horizontal_subt decoder */
        decoderDisplayInterface[0].display     =  aPlayer;
        decoderDisplayInterface[0].disp_start  =  CAPPRES_DisplayHorizontalSubtStartFunc;
        decoderDisplayInterface[0].disp_end    =  CAPPRES_DisplayHorizontalSubtEndFunc;
        decoderDisplayInterface[0].disp_bitmap =  CAPPRES_DisplayHorizontalSubtBitmapFunc;
        decoderDisplayInterface[0].disp_stop   = CAPPRES_HORI_SUBT_DisplayStop;

        /* Give the display interface to the horizontal_subt subtitle decoder */
        CAPPRES_HORI_SUBT_SRT_decoder_set_display((CAPPRES_HORI_SUBT_SRT_Decoder)aPlayer->decoder,
                                      decoderDisplayInterface);

        aPlayer->demuxSendPesCallback = (void(*)( void* decoder,const unsigned char* data,uint32_t prefixlen,size_t pts_hi, size_t pts_lo,ClockValue stc))CAPPRES_HORI_SUBT_SRT_send_packet;

        SRTReader = ((CAPPRES_HORI_SUBT_SRT_Decoder)aPlayer->decoder)->reader;

        status = CAPPRES_HORI_SUBT_reader_EventManagerInit(SRTReader->EventManager,CAPPRES_SUBT_TRACK_STREAM_TYPE_SRT);

        if (!(SYSTEM_STATUS_IS_OK (status)))
        {
            CAPPRES_PRINT_E(("Can't start the sync reader\n"));
            status = CAPPRES_SUBT_TRACK_STATUS_ERROR;
        }
        else
        {
            status = CAPPRES_HORI_SUBT_SRT_SetEventManager(SRTReader);
            if (!(SYSTEM_STATUS_IS_OK (status)))
            {
                CAPPRES_PRINT_E(("Can't SetEventManager properties"));
                status = CAPPRES_SUBT_TRACK_STATUS_ERROR;
            }
            else
            {
                status = CAPPRES_SetPlayerInstance((void*)aPlayer, (void*)SRTReader->EventManager, CAPPRES_PLAYER_INSTANCE_HORIZONTAL_SUBT_SRT);

                if (!(SYSTEM_STATUS_IS_OK (status)))
                {
                    CAPPRES_PRINT_E(("Didn't Set the Player/Reader Instance"));
                    status = CAPPRES_SUBT_TRACK_STATUS_ERROR;
                }
                else
                {
                    /* Start PES filtering */
                    status = CAPPRES_HORI_SUBT_DemuxStart(aPlayer, pstPlayerStartParamBagParam->ui32StreamHandle);
                    if (!(SYSTEM_STATUS_IS_OK (status)))
                    {
                        CAPPRES_PRINT_E(("Can't start the demux\n"));
                        status = CAPPRES_SUBT_TRACK_STATUS_ERROR;
                    }
                    else
                    {
                        aPlayer->demuxStarted  = true;
                    }
                }
            }
        }
    }
    if (!(SYSTEM_STATUS_IS_OK (status)))
    {
        (void) CAPPRES_HORI_SUBT_EventManagerEnd(SRTReader->EventManager);

        (void) CAPPRES_DeletePlayerInstance(aPlayer);

        if(aPlayer->decoder != NULL)
        {
            (void) CAPPRES_HORI_SUBT_SRT_decoder_free(aPlayer->decoder);
        }
    }
    else
    {
        CAPPRES_PRINT_I(("CAPPRES_HORI_SUBT_Init_SRT Success\n"));
    }

    CAPPRES_PRINT_FN_EXIT("CAPPRES_HORI_SUBT_Init_SRT");
    return status;
}


SYSTEM_STATUS CAPPRES_HORI_SUBT_TermSRT_Player(CAPPRES_SUBT_TRACK_Player aPlayer)
{
  SYSTEM_STATUS    status = CAPPRES_SUBT_TRACK_STATUS_OK;
  CAPPRES_PRINT_FN_ENTRY("CAPPRES_HORI_SUBT_TermSRT_Player");

  (void) CAPPRES_HORI_SUBT_EventManagerEnd(((CAPPRES_HORI_SUBT_SRT_Decoder)aPlayer->decoder)->reader->EventManager);
  (void) CAPPRES_DeletePlayerInstance(aPlayer);
  CAPPRES_HORI_SUBT_SRT_decoder_free(aPlayer->decoder);
  CAPPRES_HORI_SUBT_DisplayStop(aPlayer);

  CAPPRES_PRINT_FN_EXIT("CAPPRES_HORI_SUBT_TermSRT_Player");
  return status;
}
#endif

#ifdef SUBT_TRACK_TTML

SYSTEM_STATUS CAPPRES_HORI_SUBT_InitTTML_Player(CAPPRES_SUBT_TRACK_Player aPlayer, const CAPPRES_SUBT_TRACK_PlayerStartParamBag *pstPlayerStartParamBagParam)
{
    SYSTEM_STATUS                     status = CAPPRES_STATUS_OK;
    CAPPRES_HORI_SUBT_DisplayRec        decoderDisplayInterface[1];

    CAPPRES_HORI_SUBT_TTML_Decoder  TTMLDecoder = NULL;
    CAPPRES_HORI_SUBT_TTML_Reader     TTMLReader = NULL;
    CAPPRES_PRINT_FN_ENTRY("CAPPRES_HORI_SUBT_InitTTML_Player");

    /* Create TTML decoder */
    aPlayer->decoder = (void*) CAPPRES_HORI_SUBT_TTML_decoder_new();

    if(aPlayer->decoder == NULL)
    {
        CAPPRES_PRINT_E(("Can't create TTML decoder"));
        aPlayer->decoder = NULL;
        status = CAPPRES_SUBT_TRACK_STATUS_ERROR;
    }
    else
    {
        /* Init the display interface of the Horizontal_subt decoder */
        decoderDisplayInterface[0].display     =  aPlayer;
        decoderDisplayInterface[0].disp_start  =  CAPPRES_DisplayHorizontalSubtStartFunc;
        decoderDisplayInterface[0].disp_end    =  CAPPRES_DisplayHorizontalSubtEndFunc;
        decoderDisplayInterface[0].disp_bitmap =  CAPPRES_DisplayHorizontalSubtBitmapFunc;
        decoderDisplayInterface[0].disp_stop   =  CAPPRES_HORI_SUBT_DisplayStop;

        /* Give the display interface to the horizontal_subt subtitle decoder */
        CAPPRES_HORI_SUBT_TTML_decoder_set_display((CAPPRES_HORI_SUBT_TTML_Decoder)aPlayer->decoder,
                                      decoderDisplayInterface);

        aPlayer->demuxSendPesCallback = (void(*)( void* decoder,const unsigned char* data,uint32_t prefixlen,size_t pts_hi, size_t pts_lo,ClockValue stc))CAPPRES_HORI_SUBT_TTML_send_packet;

        TTMLDecoder = (CAPPRES_HORI_SUBT_TTML_Decoder)aPlayer->decoder;
        TTMLReader = TTMLDecoder->reader;

        status = CAPPRES_HORI_SUBT_TTML_Reader_SetEventManager(TTMLReader);
        if (!(SYSTEM_STATUS_IS_OK (status)))
        {
            CAPPRES_PRINT_E(("Can't SetEventManager properties"));
            status = CAPPRES_SUBT_TRACK_STATUS_ERROR;
        }
        else
        {
            /*Init Reader event manager*/
            status = CAPPRES_HORI_SUBT_reader_EventManagerInit(TTMLReader->EventManager,CAPPRES_SUBT_TRACK_STREAM_TYPE_TTML);
            if(!(SYSTEM_STATUS_IS_OK (status)))
            {
                CAPPRES_PRINT_E(("Can't start the sync reader"));
                status = CAPPRES_SUBT_TRACK_STATUS_ERROR;
            }
            else
            {
                status = CAPPRES_SetPlayerInstance((void*)aPlayer, (void*)TTMLReader->EventManager, CAPPRES_PLAYER_INSTANCE_HORIZONTAL_SUBT_TTML);

                if (!(SYSTEM_STATUS_IS_OK (status)))
                {
                    CAPPRES_PRINT_E(("Didn't Set the Player/Reader Instance"));
                    status = CAPPRES_SUBT_TRACK_STATUS_ERROR;
                }
                else
                {
                    /* Start PES filtering */
                    status = CAPPRES_HORI_SUBT_DemuxStart(aPlayer, pstPlayerStartParamBagParam->ui32StreamHandle);
                    if (!(SYSTEM_STATUS_IS_OK (status)))
                    {
                        CAPPRES_PRINT_E(("Can't start the demux\n"));
                        status = CAPPRES_SUBT_TRACK_STATUS_ERROR;
                    }
                    else
                    {
                        aPlayer->demuxStarted  = true;
                    }
                }
            }
        }
    }
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        (void) CAPPRES_HORI_SUBT_EventManagerEnd(TTMLReader->EventManager);

        (void) CAPPRES_DeletePlayerInstance(aPlayer);

        if(aPlayer->decoder != NULL)
        {
            (void) CAPPRES_HORI_SUBT_TTML_decoder_free(aPlayer->decoder);
        }
    }
    else
    {
        CAPPRES_PRINT_I(("CAPPRES_HORI_SUBT_InitTTML_Player Success\n"));
    }

    CAPPRES_PRINT_FN_EXIT("CAPPRES_HORI_SUBT_InitTTML_Player");
    return status;
}


SYSTEM_STATUS CAPPRES_HORI_SUBT_TermTTML_Player(CAPPRES_SUBT_TRACK_Player aPlayer)
{
  SYSTEM_STATUS    status = CAPPRES_SUBT_TRACK_STATUS_OK;
  CAPPRES_PRINT_FN_ENTRY("CAPPRES_HORI_SUBT_TermTTML_Player");

  (void)aPlayer; /*misra*/

  (void) CAPPRES_HORI_SUBT_EventManagerEnd(((CAPPRES_HORI_SUBT_TTML_Decoder)aPlayer->decoder)->reader->EventManager);

  (void) CAPPRES_DeletePlayerInstance(aPlayer);

  CAPPRES_HORI_SUBT_TTML_decoder_free(aPlayer->decoder);

  CAPPRES_HORI_SUBT_DisplayStop(aPlayer);  /*TODO - Display stop*/

  CAPPRES_PRINT_FN_EXIT("CAPPRES_HORI_SUBT_TermTTML_Player");
  return status;
}

#endif

SYSTEM_STATUS CAPPRES_HORI_SUBT_CheckForFormatSupport(const CAPPRES_SUBT_TRACK_PlayerStartParamBag *pstPlayerStartParamBagParam)
{
    SYSTEM_STATUS   status = CAPPRES_SUBT_TRACK_STATUS_BAD_STREAM_TYPE;

    CAPPRES_PRINT_FN_ENTRY("CAPPRES_HORI_SUBT_CheckForFormatSupport");

    switch(pstPlayerStartParamBagParam->enStreamTypeParam)
    {
        case CAPPRES_SUBT_TRACK_STREAM_TYPE_SRT:
        {
            status = CAPPRES_STATUS_OK;
        }
        break;

        case CAPPRES_SUBT_TRACK_STREAM_TYPE_TTML:
        {
            status = CAPPRES_STATUS_OK;
        }
        break;

        default:
        {
            CAPPRES_PRINT_E(("Invalid STREAM Type=%d",pstPlayerStartParamBagParam->enStreamTypeParam));
            status = CAPPRES_SUBT_TRACK_STATUS_BAD_STREAM_TYPE;
        }
        break;
    }

    CAPPRES_PRINT_FN_EXIT("CAPPRES_HORI_SUBT_CheckForFormatSupport");

    return status;
}


SYSTEM_STATUS CAPPRES_HORI_SUBT_InitPlayer(CAPPRES_SUBT_TRACK_Player aPlayer, const CAPPRES_SUBT_TRACK_PlayerStartParamBag *pstPlayerStartParamBagParam)
{
  SYSTEM_STATUS    status = CAPPRES_SUBT_TRACK_STATUS_OK;
  CAPPRES_PRINT_FN_ENTRY("CAPPRES_HORI_SUBT_InitPlayer");

  switch(aPlayer->enStreamType)
  {
#ifdef SUBT_TRACK_SRT
    case CAPPRES_SUBT_TRACK_STREAM_TYPE_SRT:
    {
        status = CAPPRES_HORI_SUBT_InitSRT_Player(aPlayer, pstPlayerStartParamBagParam);
    }
    break;
#endif

#ifdef SUBT_TRACK_TTML
    case CAPPRES_SUBT_TRACK_STREAM_TYPE_TTML:
    {
        status = CAPPRES_HORI_SUBT_InitTTML_Player(aPlayer, pstPlayerStartParamBagParam);
    }
    break;
#endif
    default:
    {
        CAPPRES_PRINT_E(("Can't InitPlayer for unsupported stream type\n"));
        status = CAPPRES_SUBT_TRACK_STATUS_BAD_STREAM_TYPE;
        break;
    }
  }

  CAPPRES_PRINT_FN_EXIT("CAPPRES_HORI_SUBT_InitPlayer");
  return status;
}

SYSTEM_STATUS CAPPRES_HORI_SUBT_TermPlayer(CAPPRES_SUBT_TRACK_Player aPlayer)
{
  SYSTEM_STATUS    status = CAPPRES_SUBT_TRACK_STATUS_BAD_STREAM_TYPE;
  CAPPRES_PRINT_FN_ENTRY("CAPPRES_HORI_SUBT_TermPlayer");

  switch(aPlayer->enStreamType)
  {
#ifdef SUBT_TRACK_SRT
    case CAPPRES_SUBT_TRACK_STREAM_TYPE_SRT:
    {
        status = CAPPRES_HORI_SUBT_TermSRT_Player(aPlayer);
    }
    break;
#endif

#ifdef SUBT_TRACK_TTML
    case CAPPRES_SUBT_TRACK_STREAM_TYPE_TTML:
    {
        status = CAPPRES_HORI_SUBT_TermTTML_Player(aPlayer);
    }
    break;
#endif
    default:
    {
      CAPPRES_PRINT_E(("Can't InitPlayer for unsupported stream type\n"));
      status = CAPPRES_SUBT_TRACK_STATUS_BAD_STREAM_TYPE;
      break;
    }
  }

  CAPPRES_PRINT_FN_EXIT("CAPPRES_HORI_SUBT_TermPlayer");
  return status;
}

SYSTEM_STATUS CAPPRES_HORI_SUBT_CreateResource(void)
{
    SYSTEM_STATUS                     status = CAPPRES_SUBT_TRACK_STATUS_BAD_STREAM_TYPE;

    CAPPRES_PRINT_FN_ENTRY("CAPPRES_HORI_SUBT_CreateResource");

#ifdef SUBT_TRACK_SRT
    status = CAPPRES_HORI_SUBT_SRT_CreateResource();
    if (!(SYSTEM_STATUS_IS_OK (status)))
    {
        CAPPRES_PRINT_E (("CAPPRES_HORI_SUBT_SRT_CreateResource fails\n"));
        status = CAPPRES_SUBT_TRACK_STATUS_ERROR;
        return status;
    }
#endif

#ifdef SUBT_TRACK_TTML
    status = CAPPRES_HORI_SUBT_TTML_CreateResource();
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        CAPPRES_PRINT_E (("CAPPRES_HORI_SUBT_TTML_CreateResource fails\n"));
        status = CAPPRES_SUBT_TRACK_STATUS_ERROR;
    }
#endif
    return status;
}


void CAPPRES_HORI_SUBT_DestroyResource(void)
{
    CAPPRES_PRINT_FN_ENTRY("CAPPRES_HORI_SUBT_DestroyResource");

#ifdef SUBT_TRACK_SRT
    (void) CAPPRES_HORI_SUBT_SRT_DestroyResource();
#endif

#ifdef SUBT_TRACK_TTML
    (void) CAPPRES_HORI_SUBT_TTML_DestroyResource();
#endif
    CAPPRES_PRINT_FN_EXIT("CAPPRES_HORI_SUBT_DestroyResource");
}

CAPPRES_HORI_SUBT_EventManager CAPPRES_HORI_SUBT_GetEventManager(CAPPRES_SUBT_TRACK_Player aPlayer)
{
    CAPPRES_HORI_SUBT_EventManager eventManager = NULL;

    CAPPRES_PRINT_FN_ENTRY("CAPPRES_HORI_SUBT_GetEventManager");

    switch(aPlayer->enStreamType)
    {
#ifdef SUBT_TRACK_SRT
        case CAPPRES_SUBT_TRACK_STREAM_TYPE_SRT:
        {
            CAPPRES_HORI_SUBT_SRT_Reader SRTReader = NULL;
            SRTReader = ((CAPPRES_HORI_SUBT_SRT_Decoder)aPlayer->decoder)->reader;
            eventManager = SRTReader ->EventManager;
            break;
        }
#endif

#ifdef SUBT_TRACK_TTML
        case CAPPRES_SUBT_TRACK_STREAM_TYPE_TTML:
        {
            CAPPRES_HORI_SUBT_TTML_Reader TTMLReader = NULL;
            TTMLReader =  ((CAPPRES_HORI_SUBT_TTML_Decoder)aPlayer->decoder)->reader;
            eventManager = TTMLReader->EventManager;
            break;
        }
#endif
        default:
        {
            CAPPRES_PRINT_E(("Unknown streamType = %d",aPlayer->enStreamType));
            break;
        }
    }

    CAPPRES_PRINT_FN_EXIT("CAPPRES_HORI_SUBT_GetEventManager");

    return eventManager;
}

void CAPPRES_HORI_SUBT_CWB_Delete(CAPPRES_HORI_SUBT_EventManager eventManager)
{
    CAPPRES_PRINT_FN_ENTRY("CAPPRES_HORI_SUBT_CWB_Delete");
    switch(eventManager->streamType)
    {
#ifdef SUBT_TRACK_SRT
        case CAPPRES_SUBT_TRACK_STREAM_TYPE_SRT:
        {
            (void)CAPPRES_HORI_SUBT_SRT_CWB_Delete(eventManager);
            break;
        }
#endif

#ifdef SUBT_TRACK_TTML
        case CAPPRES_SUBT_TRACK_STREAM_TYPE_TTML:
        {
            (void)CAPPRES_HORI_SUBT_TTML_CWB_Delete(eventManager);
            break;
        }
#endif
        default:
        {
            CAPPRES_PRINT_E(("Invalid streamType=%d",eventManager->streamType));
            break;
        }
    }

    CAPPRES_PRINT_FN_EXIT("CAPPRES_HORI_SUBT_CWB_Delete");

    return;
}

void CAPPRES_HORI_SUBT_PESBuffer_Reset(CAPPRES_HORI_SUBT_EventManager eventManager)
{
    CAPPRES_PRINT_FN_ENTRY("CAPPRES_HORI_SUBT_PESBuffer_Reset");
    switch(eventManager->streamType)
    {
#ifdef SUBT_TRACK_SRT
        case CAPPRES_SUBT_TRACK_STREAM_TYPE_SRT:
        {
            (void)CAPPRES_HORI_SUBT_SRT_PESBuffer_Reset(eventManager);
            break;
        }
#endif

#ifdef SUBT_TRACK_TTML
        case CAPPRES_SUBT_TRACK_STREAM_TYPE_TTML:
        {
            (void)CAPPRES_HORI_SUBT_TTML_PESBuffer_Reset(eventManager);
            break;
        }
#endif
        default:
        {
            CAPPRES_PRINT_E(("Invalid streamType=%d",eventManager->streamType));
            break;
        }
    }

    CAPPRES_PRINT_FN_EXIT("CAPPRES_HORI_SUBT_PESBuffer_Reset");

    return;
}

