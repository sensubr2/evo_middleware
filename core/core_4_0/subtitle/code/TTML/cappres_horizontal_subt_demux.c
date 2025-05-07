/* Copyright © 2005 : NDS Ltd
 *
 *   PROPRIETARY & CONFIDENTIAL
 *
 * The copyright of this document is vested in NDS Ltd. without whose prior
 * written permission its content must not be published, adapted or reproduced
 * in any form or disclosed or issued to any third party.
*/
#ifdef ENABLE_TTML_SUBTITLES
#include "fusion2core.h"
#endif

#include "cappres_horizontal_subt_player.h"
#include "cappres_horizontal_subt_demux.h"
#include "cappres_friend.h"

#ifndef ENABLE_TTML_SUBTITLES
#include "cappres_event_buffer.h"
#endif
#include "cappres_horizontal_subt_profile_manager.h"
#include <string.h>

SYSTEMUTIL_THR_Mutex_t          cappres_horizontal_subt_demux_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;  /* The mutex for the display calls */

int CAPPRES_HORI_SUBT_demux_send_pes(CAPPRES_SUBT_TRACK_Player aPlayer,
                              ClockValue            aCurrent_STC,
                              const unsigned char*  pes,
                              const unsigned char*  pes_limit );


/*---------------------------------------------------------------------------*/
/* Demux device event callback */

/*---------------------------------------------------------------------------*/
void  CAPPRES_HORI_SUBT_DemuxCallback_p( uint8_t                   *anAddr,
                                        uint32_t                  aSize,
                                        ClockValue                aCurrent_STC,
                                        CAPPROC_CLIENT_COOKIE     aClient_cookie,
                                        CAPPROC_DELIVER_FLAGS     anAux_data)
{
    CAPPRES_SUBT_TRACK_Player aPlayer = NULL;
    SYSTEM_STATUS             status = CAPPRES_SUBT_TRACK_STATUS_OK;

    CAPPRES_PRINT_FN_ENTRY("CAPPRES_HORI_SUBT_DemuxCallback_p");

    if (!SYSTEM_STATUS_IS_OK(CAPPRES_GetPlayerUsingInstanceTag((void**)&aPlayer, aClient_cookie)))
    {
        CAPPRES_PRINT_W(("Error in getting the player[%p] using tag[%d]", aPlayer, aClient_cookie));
    }
    else
    {
        status = SYSTEMUTIL_THR_MutexLock (&cappres_horizontal_subt_demux_mutex);

        if (SYSTEM_STATUS_IS_OK (status))
        {
            if (aPlayer == NULL)
            {
                CAPPRES_PRINT_E(("Got NULL Player Instance!"));
            }
            else
            {
                if (aPlayer->demuxStarted)
                {
                    aPlayer -> stc = aCurrent_STC;
                    CAPPRES_PRINT_I(("aCurrent_STC.high[0x%x] aCurrent_STC.low[0x%x]",aCurrent_STC.high, aCurrent_STC.low));


                    anAddr = anAddr; /*MISRA*/

                    if (!anAddr)
                    {
                        CAPPRES_PRINT_E(("No valid PES\n"));
                    }
                    else if(anAux_data == (CAPPROC_DELIVER_FLAGS)CAPPROC_DELIVER_FLAG_RESET_OCCURRED)
                    {
                        /*reset signaling*/
                        CAPPRES_HORI_SUBT_EventManager eventManager = CAPPRES_HORI_SUBT_GetEventManager(aPlayer);

                            CAPPRES_HORI_SUBT_DisplayStop(aPlayer);

                        if(eventManager != NULL)
                        {
                            CAPPRES_HORI_SUBT_EventManagerReset(eventManager);
                        }
                        else
                        {
                            CAPPRES_PRINT_E(("EventMangaer is NULL"));
                        }
                    }
                    else
                    {
                        if (aSize)
                        {
                            CAPPRES_PRINT_I(("Push a PES - stc .high=0x%08x, stc .low=0x%08x\n",aCurrent_STC.high,aCurrent_STC.low));
                            (void)CAPPRES_HORI_SUBT_demux_send_pes(aPlayer,aCurrent_STC,anAddr,anAddr+aSize);
                        }
                        else
                        {
                            CAPPRES_PRINT_E(("Bad buffer in PES filtering\n"));
                        }
                    }
                }
                else
                {
                    CAPPRES_PRINT_E(("Receive a PES while CAPPRES demux is not started!"));
                }
            }

            (void) SYSTEMUTIL_THR_MutexUnlock (&cappres_horizontal_subt_demux_mutex);
        }
    }

    CAPPRES_PRINT_FN_EXIT("CAPPRES_HORI_SUBT_DemuxCallback_p");

    return;
}


SYSTEM_STATUS CAPPRES_HORI_SUBT_DemuxStart(CAPPRES_SUBT_TRACK_Player aPlayer,uint32_t aStreamHandle)
{
  SYSTEM_STATUS                 status = CAPPRES_STATUS_ERROR;
  CAPPROC_CLIENT_COOKIE         Capproc_Id;
  CAPPROC_CLIENT_COOKIE         client_cookie;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_HORI_SUBT_DemuxStart");

  if (!SYSTEM_STATUS_IS_OK(CAPPRES_GetInstanceTagUsingPlayer(aPlayer, &client_cookie)))
  {
    CAPPRES_PRINT_E(("Didn't Get the Instance Tag By using the Player[%p]", aPlayer));
  }
  else
  {
    status = CAPPROC_DELIVER_EnableCaptionDelivery(aStreamHandle,CAPPRES_HORI_SUBT_DemuxCallback_p, client_cookie, &Capproc_Id);

  (void) aPlayer;

  if(SYSTEM_STATUS_IS_OK (status))
  {
    CAPPRES_PRINT_I(("CAPPRES demux is started!"));

      aPlayer->CAPPROC_ID = Capproc_Id;
  }
  else
  {
    aPlayer->demuxStarted  = false;
    CAPPRES_PRINT_E(("CAPPRES demux didn't manage to start!"));
  }
  }

  CAPPRES_PRINT_FN_EXIT("CAPPRES_HORI_SUBT_DemuxStart");

  return status;
}

/*---------------------------------------------------------------------------*/

SYSTEM_STATUS
CAPPRES_HORI_SUBT_DemuxStop(CAPPRES_SUBT_TRACK_Player  aPlayer)
{
  SYSTEM_STATUS                 status = CAPPRES_STATUS_OK;

  CAPPRES_PRINT_FN_ENTRY("CAPPRES_HORI_SUBT_DemuxStop");

  if (SYSTEM_STATUS_IS_OK (status))
  {

    status = CAPPROC_DELIVER_DisableCaptionDelivery(aPlayer->CAPPROC_ID);

    if (!SYSTEM_STATUS_IS_OK (status))
    {
      CAPPRES_PRINT_E(("CAPPRES demux CAPPROC_DELIVER_DisableCaptionDelivery sends KO status!"));
    }

    aPlayer->demuxStarted  = false;

    (void) aPlayer;
  }

  CAPPRES_PRINT_FN_EXIT("CAPPRES_HORI_SUBT_DemuxStop");

  return status;
}


int CAPPRES_HORI_SUBT_demux_send_pes(CAPPRES_SUBT_TRACK_Player aPlayer,
                              ClockValue            aCurrent_STC,
                              const unsigned char*  pes,
                              const unsigned char*  pes_limit )
{
    size_t pts_lo;
    size_t pts_hi;
    size_t pes_length = pes_limit-pes;

    CAPPRES_PRINT_FN_ENTRY("CAPPRES_HORI_SUBT_demux_send_pes");

    (void)aPlayer; /*misra*/

    if(((pes + 9) > pes_limit) || (pes[0] != (unsigned char)0) || (pes[1] != (unsigned char)0) || (pes[2] != (unsigned char)1)) /*Stream id check is not required*/
    {
        return -1;
    }

    (void)pes_get_pts(pes,pes_length,&pts_hi,&pts_lo);

    {
      const unsigned char*  p       = (const unsigned char*)pes + pes[8U] + 9U;
      uint32_t ui32PesPacketLength = (pes_limit - pes);
      uint32_t ui32HeaderLength = (uint32_t)(pes[8U]);
      uint32_t ui32StringLength = 0U;

      ui32HeaderLength += 9U;
      ui32StringLength =  ui32PesPacketLength - ui32HeaderLength;


      (void) aPlayer->demuxSendPesCallback(aPlayer->decoder, p, ui32StringLength, pts_hi, pts_lo, aCurrent_STC);
    }

    CAPPRES_PRINT_FN_EXIT("CAPPRES_HORI_SUBT_demux_send_pes");

    return 0;
}

