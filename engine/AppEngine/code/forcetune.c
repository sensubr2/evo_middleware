/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  System utilities                                    *
*  File Name           :  ForceTune.c                                            *
*  Author              :  Rajesh Jain                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with System                       *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.12  $$Author:   rajeshj  $$Date:   Jun 05 2007 16:12:46  $ *
*                                                                             *
******************************************************************************/

#include <string.h>
#include <time.h>

/* XTV specific headers */
#include "xtv1_037.h"

#include "type.h"
#include "apitype.h"
#include "appevent.h"
#include "apievent.h"
#include "apimodem.h"
#include "apidld.h"
#include "device.h"
#include "xtvtypes.h"
#include "apisvm.h"
#include "apirtc.h"
#include "apicontext.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apisienq.h"
#include "apigui.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine Includes */
#include "appbase.h"
#include "transportstream.h"
#include "istorage.h"
#include "system.h"
#include "data2ird.h"
#include "states.h"
#include "forcetune.h"
#include "applog.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)  EPGE_FORCETUNE_DBG(params)
#else
    #define EPGE_DBG(params)

#endif

extern Data2IRDHandler NotifyData2IRDHandler;

static
    void NotifyForceTune(UBYTE act_item);


static
    STATUS ForceTuneTimerProc(TIMEUTIL_TIMER *timer);

static void
    CollectForceTunePayload(UBYTE *payload,PL_NCP_MESSAGE *force_tune_payload);


static TIMEUTIL_TIMER   f_force_tune_timer = {0, NULL, NULL};
static UBYTE            action_item = DATA2IRD_NCP_FORCE_TUNE;
static LOCATOR      force_tune_locator  = {0};






    /*******************************************************************************
     *
     *  Function Name : CollectForceTunePayload
     *  Description   : The payload has values in BIG Endian form.This has to be converted
     *                  to Little Endian form & the struct has to be filled.
     *                  This function does used to do the above things.
     *
     *
     *  Parameters    : Paylod structure and the native structure
     *
     *  Changes       : NOTHING.
     *  Returns       : void
     *
     *
     ******************************************************************************/
    static
        void CollectForceTunePayload(UBYTE *payload,PL_NCP_MESSAGE *force_tune_payload)
        {
            force_tune_payload->length = GET_16BIGEND(payload);
            payload+=sizeof(USHORT);
            force_tune_payload->command = *payload;
            payload+=sizeof(UBYTE);
            force_tune_payload->ncp_time.hours = *payload;
            payload+=sizeof(UBYTE);
            force_tune_payload->ncp_time.minutes = *payload;
            payload+=sizeof(UBYTE);
            force_tune_payload->ncp_time.seconds = *payload;
            payload+=sizeof(UBYTE);
            force_tune_payload->mjd_time =  GET_16BIGEND(payload);
            payload+=sizeof(USHORT);
            force_tune_payload->service_id = GET_16BIGEND(payload);
            payload+=sizeof(USHORT);
            force_tune_payload->transport_stream_id = GET_16BIGEND(payload);
            payload+=sizeof(USHORT);
            force_tune_payload->original_network_id = GET_16BIGEND(payload);
            payload+=sizeof(USHORT);
        }

    /*******************************************************************************
     *
     *  Function Name : NotifyForceTune
     *  Description   : This function does the notification for force tune.
     *
     *
     *  Parameters    :  DATA2IRD_TYPE *action_item
     *
     *  Changes       : Nothing
     *  Returns       : void
     *
     *
     ******************************************************************************/
    static
        void NotifyForceTune(UBYTE act_item)
        {

            EPGE_DBG(("NotifyForceTune : act_item [%d]",act_item));
            if(NotifyData2IRDHandler != NULL)
            {
                EPGE_DBG(("NotifyForceTune :  Notifying to EPG"));
                NotifyData2IRDHandler(act_item);
            }
            else if(ENGAPIStatesGetApplicationType() != A_EPG)
            {
                ENGAPIAppStateSetLastITVExitEvent(AP_EV_ITV_FORCE_TUNE);
                EPGE_DBG(("NotifyForceTune : InteractiveApp is Active... existing Interactive"));
                ApplicationExitInteractive();
            }
        }

    /*******************************************************************************
     *
     *  Function Name : ForceTuneTimerProc
     *  Description   : This timer proc does the notification for force tune.
     *
     *
     *  Parameters    :  Timer details
     *
     *  Changes       : Nothing.
     *  Returns       : STATUS
     *
     *
     ******************************************************************************/
    static
        STATUS ForceTuneTimerProc(TIMEUTIL_TIMER *timer)
        {
            NotifyForceTune(action_item);
            return OK;

        }

    /*******************************************************************************
     *
     *  Function Name : HandleNCPMessage
     *  Description   : Notify the NCP message with apropriate payload details
     *
     *  Parameters    :  .
     *
     *  Changes       : NOTHING.
     *  Returns       : STATUS OK.
     *
     *
     ******************************************************************************/

    STATUS
        Data2IRD_HandleNCPMessage(PL_NCP_MESSAGE* payload)
        {
            STATUS retval = OK;
            NDS_TIME commandexetime={0,0};
            NDS_TIME currenttime={0,0};
            BOOLEAN pasttime_stillexec;
            PL_NCP_MESSAGE force_tune_payload;
            ULONG mutc;
            ULONG ansitime_1 = 0;
            ULONG ansitime_2 = 0;
            LONG diff = 0;
            UBYTE hours = 0;
            UBYTE mins = 0;
            UBYTE secs = 0;

            EPGE_ENTRY_DBG(("Data2IRD_HandleNCPMessage"));

            if(payload != NULL)
            {
                CollectForceTunePayload((UBYTE *)payload,&force_tune_payload);
                EPGE_DBG(("Data2IRD_HandleNCPMessage : force_tune_payload  			    length [%d]",force_tune_payload.length));
                EPGE_DBG(("Data2IRD_HandleNCPMessage : force_tune_payload  			   command [%d]",force_tune_payload.command));
                EPGE_DBG(("Data2IRD_HandleNCPMessage : force_tune_payload  NCP_TIME hours [%d] minutes [%d] seconds [%d]",
                        force_tune_payload.ncp_time.hours,force_tune_payload.ncp_time.minutes,force_tune_payload.ncp_time.seconds));
                EPGE_DBG(("Data2IRD_HandleNCPMessage : force_tune_payload  			  mjd_time [%d]",force_tune_payload.mjd_time));
                EPGE_DBG(("Data2IRD_HandleNCPMessage : force_tune_payload  			service_id [%d]",force_tune_payload.service_id));
                EPGE_DBG(("Data2IRD_HandleNCPMessage : force_tune_payload  transport_stream_id [%d]",force_tune_payload.transport_stream_id));
                EPGE_DBG(("Data2IRD_HandleNCPMessage : force_tune_payload  original_network_id [%d]",force_tune_payload.original_network_id));

                if(force_tune_payload.command == NCP2_FORCE_CHANNEL_SELECTION)
                {
                    /*Save the Service ref in Static variable*/
                    force_tune_locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;
                    force_tune_locator.loc.srv_ref.service_id = force_tune_payload.service_id;
                    force_tune_locator.loc.srv_ref.transport_stream_id = force_tune_payload.transport_stream_id;
                    force_tune_locator.loc.srv_ref.original_network_id = force_tune_payload.original_network_id;

                    /*Store the time of execution of the command*/
                    hours=force_tune_payload.ncp_time.hours;
                    mins = force_tune_payload.ncp_time.minutes;
                    secs = force_tune_payload.ncp_time.seconds;

                    /*Check if we have to force tune even if the time is in the past.*/
                    pasttime_stillexec = (hours & (0x80));

                    commandexetime.mjd= force_tune_payload.mjd_time;

                    /*Convert the Hour mins & secs format of the command execution time to mutc foramt*/
                    mutc = (hours*60L*60L)+(mins*60L)+secs;
                    APIAddSecondsToNdsTime (&commandexetime, mutc);
                    TIMEUTIL_GetUtcNdsCurrentTime(&currenttime);

                    EPGE_DBG(("Data2IRD_HandleNCPMessage currenttime    mjd [%d] mutc [%d]",currenttime.mjd,currenttime.mutc));
                    EPGE_DBG(("Data2IRD_HandleNCPMessage commandexetime mjd [%d] mutc [%d]",commandexetime.mjd,commandexetime.mutc));
                    EPGE_DBG(("Data2IRD_HandleNCPMessage pasttime_stillexec [%d]",pasttime_stillexec));

                    action_item = DATA2IRD_NCP_FORCE_TUNE;

                    /*Check if command has to be executed now or later.*/
                    if ((APPBASE_TimeDiff(currenttime,commandexetime) && pasttime_stillexec) || (commandexetime.mjd==0))
                    {
                        EPGE_DBG(("Data2IRD_HandleNCPMessage : Command to be executed Now"));
                        NotifyForceTune(action_item);
                    }
                    else
                    {
                    	EPGE_DBG(("Data2IRD_HandleNCPMessage : Command to be executed in future"));
                        APINdsTimeToAnsiTimeType(&currenttime, &ansitime_1);
                        APINdsTimeToAnsiTimeType(&commandexetime,&ansitime_2);
                        diff = (LONG)ansitime_2 - (LONG)ansitime_1;
                        if ( diff >= 0)
                        {
                            f_force_tune_timer.delay = (ULONG)diff;
                            f_force_tune_timer.timer_proc = (&ForceTuneTimerProc);
                            retval = TIMEUTIL_SetTimer(&f_force_tune_timer);
                         }
                    }
                }
                else
                {
                    retval = ERROR;
                    EPGE_ERROR_DBG(("Data2IRD_HandleNCPMessage : Invalid ForeTuneCommand  commandId [%d] retval [%d]",force_tune_payload.command,retval));
                }
            }
            else
            {
                retval = ERROR;
                EPGE_ERROR_DBG(("Data2IRD_HandleNCPMessage : Invalid ForeTunePayload  payload [0x%x] retval [%d]",payload,retval));
            }

            EPGE_EXIT_DBG(("Data2IRD_HandleNCPMessage"));
            return retval;
        }

    STATUS Data2IRD_HandleEPGParamMessage(_in_ UBYTE* payload)
    {
        STATUS retval = ERROR;
        if(payload != NULL)
        {
            /* Skipping 1st 4 bytes of information, as we are not using this information in EPG
            1st byte - represents date, 2nd byte - represents number of bytes that follows,
            3rd byte - represents action type, 4th byte - represents payload length in bytes. */
            payload += sizeof(ULONG);
            force_tune_locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;
            force_tune_locator.loc.srv_ref.service_id = GET_16BIGEND(payload);
            payload += sizeof(USHORT);
            force_tune_locator.loc.srv_ref.transport_stream_id = GET_16BIGEND(payload);
            payload += sizeof(USHORT);
            force_tune_locator.loc.srv_ref.original_network_id = GET_16BIGEND(payload);
            action_item = DATA2IRD_NCP_FORCE_TUNE;
            NotifyForceTune(DATA2IRD_NCP_FORCE_TUNE);
            retval = OK;
        }
        else
        {
            EPGE_ERROR_DBG(("Data2IRD_HandleNCPMessage : Invalid ForeTunePayload retval [%d]",retval));
        }
        return retval;
    }

    STATUS ENGForceTune_GetForceTuneLocator(LOCATOR *serv_loc)
    {
        STATUS status = OK;

        EPGE_ENTRY_DBG(("ENGForceTune_GetForceTuneLocator"));

        if((force_tune_locator.loc_type == 0)&&(force_tune_locator.loc.srv_ref.original_network_id == 0)\
            &&(force_tune_locator.loc.srv_ref.transport_stream_id == 0)\
            &&(force_tune_locator.loc.srv_ref.service_id == 0))
        {
            status = ERROR;
        }
        else
        {
            *serv_loc = force_tune_locator;
        }

        EPGE_DBG(("ENGForceTune_ClearForceTuneLocator status [%d] loc_type [%d] service_id [%d] transport_stream_id [%d] original_network_id [%d]",
                                                            status,
                                                            serv_loc->loc_type,
                                                            serv_loc->loc.srv_ref.service_id,
                                                            serv_loc->loc.srv_ref.transport_stream_id,
                                                            serv_loc->loc.srv_ref.original_network_id));


        EPGE_EXIT_DBG(("ENGForceTune_GetForceTuneLocator"));
        return status;
    }

    void ENGForceTune_ClearForceTuneLocator(void)
    {
        EPGE_ENTRY_DBG(("ENGForceTune_ClearForceTuneLocator"));

        force_tune_locator.loc_type = 0;
        memset(&(force_tune_locator.loc.srv_ref),0,sizeof(SERVICE_REF));
        EPGE_DBG(("ENGForceTune_ClearForceTuneLocator loc_type [%d] service_id [%d] transport_stream_id [%d] original_network_id [%d]",
                                                            force_tune_locator.loc_type,
                                                            force_tune_locator.loc.srv_ref.service_id,
                                                            force_tune_locator.loc.srv_ref.transport_stream_id,
                                                            force_tune_locator.loc.srv_ref.original_network_id));

        EPGE_EXIT_DBG(("ENGForceTune_ClearForceTuneLocator"));
    }




