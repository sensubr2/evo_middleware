/******************************************************************************
*  Copyright (c) 2005 - 2006  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*******************************************************************************
*
*  Project Name        :  Sky Mexico
*  Task/Module Name    :  FTM
*  File Name           :  ftm_tspd.c
*  Author              :  Franklin Suvi Jesudhas
*  Originated          :
*
*  Description         :  Handles transponder change requests
*                      :
*******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.0  $$Author:   fjesudha  $$Date:   May 20 2014 10:50:00  $
*
******************************************************************************/

#include <string.h>
#include "type.h"
#include "ucos.h"
#include "apitype.h"
#include "hditype.h"
#include "hdievent.h"
#include "apisvm.h"
#include "coreid.h"
#include "apirtc.h"
#include "rtc.h"
#include "apiftm.h"
#include "ftmevent.h"
#include "ftm.h"
#include "ftm_int.h"
#include "coretask.h"
#include "svmevent.h"
#include "apievent.h"

/******************************************************************************
                              Local Defines
******************************************************************************/

#define FTM_REREGISTER_TIME     ((ULONG)(60u * TIMER_TICKS_PER_SEC))
#define FTM_TUNER_STATES_NET_TUNER_IDX (0u)
#define FTM_SWITCH_PORT_1   (1u)
#define FTM_SWITCH_PORT_2   (2u)
#define FTM_WAIT_TRANSPONDER_TIME    (10u) /* 100ms delay */
#define MAX_WAIT_TRANPONDER_COUNT    (5u)

#define FTM_TUNER_ID_UNASSIGNED                 (0xFFU)
#define FTM_TUNER_ADDRESS_UNASSIGNED            (0x0FU)
#define FTM_TUNER_CHANNEL_FREQUENCY_UNASSIGNED  (0x00U)

/* A cache of a transponder request change. */
typedef struct ftm_transponder_request
{
    FTM_CMD_STATE state;
    FTM_TRANSPONDER_CONFIG transponder_config;
} FTM_TRANSPONDER_REQUEST;

/* A structure holding a current tuner state. */
typedef struct ftm_tuner_state
{
    FTM_TUNER_STATES state;
    UBYTE ftm_tuner_address;
/* The following data elements need protecting using
   mutex,FTM_MUTEX_TUNER_DATA */
    struct
    {
        ULONG signal_frequency;
        DEVICE_NO core_tuner_id;
        FTM_TRANSPONDER_REQUEST current_cache;
        FTM_TRANSPONDER_REQUEST reserve_cache;
    } shared;
} FTM_TUNER_STATE;

/******************************************************************************
                              Local Variables
******************************************************************************/

/* Array of tuner states */
static FTM_TUNER_STATE f_ftm_tuner_states[FTM_NUM_TUNERS];

/* Array of last tuner states reported to UI */
static FTM_TUNER_STATES f_last_tuner_state_reported[ FTM_NUM_TUNERS ];

/* Unique STB identity */
static ULONG f_ftm_STB_token = FTM_INVALID_TOKEN;

/* Time of last registration of tuners */
static ULONG f_ftm_register_time = 0 ;

/* Tuner id that registration request was sent for. Stored for failure response */
static UBYTE f_ftm_req_register_tuner_id = FTM_TUNER_ID_UNASSIGNED;


/******************************************************************************
                                Local Function Prototypes
******************************************************************************/

static FTM_STATUS ftm_GetTunerStateFromCoreTunerId(UBYTE core_tuner_id,
                        FTM_TUNER_STATE **pp_tuner_state);
static FTM_STATUS ftm_GetTunerStateFromTunerAddress(UBYTE ftm_tuner_address,
                        FTM_TUNER_STATE **pp_tuner_state);

/******************************************************************************
                              API Function Definitions
******************************************************************************/

/******************************************************************************
 *  Function Name : APIFTMIsTunerRegistered
 *  Description   : Check to see if the given tuner is registered with FTM
 *
 *
 *  Arguments In  : IN: tuner_id    API tuner number
 *
 *  Modifies      : None
 *
 *  Returns       : BOOLEAN - true if the tuner was registered, false otherwise
 *****************************************************************************/
BOOLEAN APIFTMIsTunerRegistered(DEVICE_NO tuner_id)
{
    return FTMIsTunerRegistered(tuner_id);
}

/******************************************************************************
 *  Function Name : APIFTMGetTunerStateInformation
 *  Description   : Obtains ftm status information to be displayed in the UI
 *
 *  Arguments In  : UBYTE        Core tuner id for the tuner information is
 *                               required for. NOTE id 0 is reserved for network
 *                               tuners - real tuners start at 1
 *                  FTM_TUNER_STATE_INFO    Pointer to structure to populate with
 *                                          status information
 *
 *  Returns       : FTM_STATUS - FTM_STATUS_OK if everything suceeds and
 *                               information returned is valid
 *                               FTM_STATUS_BAD_PARAMETER if null pointer passed
 *                               for tuner info, or tuner id is out of range
 *****************************************************************************/
FTM_STATUS APIFTMGetTunerStateInformation(DEVICE_NO tuner_id,FTM_TUNER_STATE_INFO* tuner_info)
{
    FTM_STATUS retval = FTM_STATUS_NOT_OK;
    FTM_TRANSPONDER_CONFIG* p_xpndr_cfg = NULL;
    DEVICE_NO tuner_count = 0;

    if (tuner_info == NULL)
    {
        return FTM_STATUS_BAD_PARAMETER;
    }

    for (tuner_count = 0; tuner_count < FTM_NUM_TUNERS; tuner_count++)
    {
        if (f_ftm_tuner_states[tuner_count].shared.core_tuner_id == tuner_id)
        {
            tuner_info->tuner_state = f_ftm_tuner_states[tuner_count].state;
            tuner_info->ftm_tuner_address = f_ftm_tuner_states[tuner_count].ftm_tuner_address;
            p_xpndr_cfg = &(f_ftm_tuner_states[tuner_count].shared.current_cache.transponder_config);
            tuner_info->port_id = p_xpndr_cfg->port_id;
            tuner_info->signal_frequency = p_xpndr_cfg->signal_frequency;
            tuner_info->tone_control = p_xpndr_cfg->tone_control;
            tuner_info->polarisation = p_xpndr_cfg->polarisation;
            tuner_info->core_tuner_id = p_xpndr_cfg->core_tuner_id;
            tuner_info->channel_frequency = p_xpndr_cfg->channel_frequency;

            retval = FTM_STATUS_OK;
            break;
        }
    }

    if(tuner_count == FTM_NUM_TUNERS)
    {
        retval = FTM_STATUS_BAD_PARAMETER;
    }

    FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE, "FTM tuner state", " [%d] is %d",
        tuner_count, tuner_info->tuner_state));

    return retval;
}

/******************************************************************************
 *  Function Name : FTMGetPortNumber
 *  Description   : Retrieves the port to be used by polarisation and tone.
 *
 *  Arguments In  : Polarisation     Polarisation to be used
 *                  tone_control     tone voltage to be applied
 *
 *  Returns       : Port Number
 *****************************************************************************/
UBYTE FTMGetPortNumber(UBYTE polarisation, BOOLEAN tone_control)
{
    UBYTE port_id = FTM_SWITCH_PORT_1;
    UBYTE common_polarisation = DVB_POLARISATION_H;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "FTMGetPortNumber():", " --> "));

    FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,  "FTMGetPortNumber(): ",
        "Polarisation %08x Tone %s", polarisation, (tone_control) ? "TRUE" : "FALSE"));

    if ((DVB_POLARISATION_H == polarisation) ||
        (DVB_POLARISATION_CL == polarisation))
    {
        common_polarisation = DVB_POLARISATION_H;
    }
    else
    {
        common_polarisation = DVB_POLARISATION_V;
    }

    port_id = (common_polarisation == DVB_POLARISATION_H) ? FTM_SWITCH_PORT_1 : FTM_SWITCH_PORT_2;

    if (tone_control)
    {
        port_id += 2;
    }

    FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,  "FTMGetPortNumber(): ",
        "Port Number %08x", port_id));

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "FTMGetPortNumber():", " <-- "));

    return port_id;
}

/******************************************************************************
 *  Function Name : FTMRequestTransponder
 *  Description   : Request a transponder from the FTM.
 *
 *  Arguments In  : ptc     Pointer to transponder configuration
 *
 *  Returns       : FTM_STATUS_OK
 *                  FTM_STATUS_FTM_NOT_ENABLED
 *                  FTM_STATUS_NOT_OK
 *                  FTM_STATUS_BAD_PARAMETER
 *****************************************************************************/
FTM_STATUS FTMRequestTransponder(FTM_TRANSPONDER_CONFIG *ptc)
{
    FTM_TRANSPONDER_REQUEST *p_request = NULL;
    FTM_STATUS ftm_status = FTM_STATUS_BAD_PARAMETER;
    FTM_STATUS tmp_ftm_status;
    FTM_TUNER_STATE *p_tuner_state;
    BOOLEAN new_command = FALSE;
    UBYTE common_polarisation;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "FTMRequestTransponder():", " --> (%08x)", ptc));

    if (NULL != ptc)
    {
        ftm_status = FTM_STATUS_OK;

        if (FTM_STATUS_OK == ftm_status)
        {
            ptc->port_id = FTMGetPortNumber(ptc->polarisation, ptc->tone_control);
        }

        if (FTM_STATUS_OK == ftm_status)
        {
            /* Wait for access to shared data with FTM task */
            ftm_status = ftm_WaitOnMutex(FTM_MUTEX_TUNER_DATA, OS_NO_TIMEOUT);
        }

        if (FTM_STATUS_OK == ftm_status)
        {
            ftm_status = ftm_GetTunerStateFromCoreTunerId(ptc->core_tuner_id,
                                                          &p_tuner_state);

            if (FTM_STATUS_OK == ftm_status)
            {
                ptc->channel_frequency = p_tuner_state->shared.signal_frequency;

                /* Check if current cached command is not pending a response, if it
                 * is store the data in the reserve cache.
                 */
                p_request = &p_tuner_state->shared.current_cache;
                if (FTM_CMD_PENDING == p_request->state)
                {
                    FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,  "FTMRequestTransponder(): ",
                        "Tune req stored in reserve, %08x", p_tuner_state->ftm_tuner_address));
                    p_request = &p_tuner_state->shared.reserve_cache;
                }
                else
                {
                    FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,  "FTMRequestTransponder(): ",
                        "Tune req stored in current, %08x", p_tuner_state->ftm_tuner_address));
                }
                p_request->transponder_config = *ptc;
                p_request->state = FTM_CMD_NEW;
                new_command = TRUE;
            }
            /* Release access to shared data with FTM task */
            tmp_ftm_status = ftm_ReleaseMutex(FTM_MUTEX_TUNER_DATA);
            if ((FTM_STATUS_OK == ftm_status) ||
                (FTM_STATUS_OK != tmp_ftm_status))
            {
                ftm_status = tmp_ftm_status;
            }

            if (FTM_STATUS_OK == ftm_status)
            {
                UBYTE  ftm_addr;

                /* Only post tune request if tuner is registered with FTM */
                if (FALSE == ftm_GetTunerRegistered((DEVICE_NO)ptc->core_tuner_id, &ftm_addr))
                {
                    ftm_SetFTMReRegistering(TRUE);
                    ftm_status = FTM_STATUS_NOT_REGISTERED;
                    FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,  "FTMRequestTransponder(): ",
                        "FTM tuner %d not registered", ptc->core_tuner_id));
                }
                else
                {
                    /* Inform the FTM task that a new command is ready to be sent */
                    if (TRUE == new_command)
                    {
                        ftm_status = ftm_PostEvent(FTM_EV_TUNE_REQUEST, NULL, 0u);
                    }
                }
            }
        }
    }
    else
    {
        FTM_LOG((CORE_SEVERITY_FATAL, INS_FILE_LINE,  "FTMRequestTransponder():",
            " ptc was NULL", ftm_status));
    }

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "FTMRequestTransponder():",
        "<-- %08x", ftm_status));

    return ftm_status;
}

/******************************************************************************
 *  Function Name : FTMIsTunerRegistered
 *  Description   : Check to see if the given tuner is registered with FTM
 *
 *  Arguments In  : tuner_id    CORE tuner number
 *
 *  Modifies      : None
 *
 *  Returns       : BOOLEAN - true if the tuner was registered, false otherwise
 *****************************************************************************/
BOOLEAN FTMIsTunerRegistered(DEVICE_NO tuner_id)
{
    BOOLEAN ret_val  = FALSE;
    UBYTE   ftm_addr = 0u;

    ret_val = ftm_GetTunerRegistered(tuner_id, &ftm_addr);

    return ret_val;
}

/******************************************************************************
 *  Function Name : FTM_InitialiseTunerData
 *  Description   : This is called from Service Monitor to inform the FTM task
 *                  that it has completed it's initialisation. This is required
 *                  as the FTM tuner initialisation code requires access to
 *                  ServMon data.
 *
 *  Returns       : void
 *****************************************************************************/
void FTM_InitialiseTunerData(void)
{
    /* Release access to tuner data structure */
    (void) ftm_ReleaseMutex(FTM_MUTEX_TUNER_DATA);
}

/******************************************************************************
 *  Function Name : FTMWaitForTransponderCommandComplete
 *  Description   : Waits for a maximum of 500ms to check if transponder has
 *                  switched as a result of a tuning request
 *
 *  Returns       : FTM_STATUS_OK - if the transponder has switched
 *                  FTM_STATUS_ERROR - if the transponder has not switched
 *                                     before the time out
 *****************************************************************************/
FTM_STATUS FTMWaitForTransponderCommandComplete(void)
{
    FTM_STATUS transponder_command_status = FTM_STATUS_ERROR;
    FTM_STATUS ftm_status = FTM_STATUS_NOT_OK;
    BOOLEAN    tuning_in_progress = FALSE;
    USHORT     i = 0U;

    for (i = 0U; i < MAX_WAIT_TRANPONDER_COUNT; i++)
    {
        ftm_status = ftm_PendingTransponderCommand(&tuning_in_progress);

        if (FTM_STATUS_OK == ftm_status)
        {
            if (tuning_in_progress == TRUE)
            {
                FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                "FTMWaitForTransponderCommandComplete(): ",
                " Waiting for transponder command to complete"));

                OSTimeDly(FTM_WAIT_TRANSPONDER_TIME);
            }
            else
            {
                FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                    "FTMWaitForTransponderCommandComplete(): ",
                    " No pending transponder command"));

                transponder_command_status = FTM_STATUS_OK;

                break;
            }
        }
    }

    return transponder_command_status;
}

/******************************************************************************
                              Local Function Definitions
******************************************************************************/

/******************************************************************************
 *  Function Name : ftm_IsTunerRegistered
 *  Description   : return tuner registration status
 *
 *  Arguments In  : UBYTE tuner_index index of tuner
 *
 *  Returns       : TRUE if tuner is registered
 *                  FALSE otherwise
 *****************************************************************************/
BOOLEAN ftm_IsTunerRegistered( UBYTE tuner_idx )
{
    if ( tuner_idx < FTM_NUM_TUNERS )
        return (f_ftm_tuner_states[ tuner_idx ].state == FTM_TUNER_STATE_REGISTERED);

    return FALSE;
}

/******************************************************************************
 *  Function Name : ftm_GetAddressAnyRegisteredTuner
 *  Description   : Get the ftm address of any registered tuner
 *
 *  Arguments In  : None
 *
 *  Returns       : FTM_STATUS_OK
 *                  FTM_STATUS_NOT_OK
 *****************************************************************************/
FTM_STATUS ftm_GetAddressAnyRegisteredTuner(UBYTE *p_ftm_tuner_address)
{
    FTM_STATUS ftm_status = FTM_STATUS_NOT_OK;
    UBYTE i = 0;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "ftm_GetAddressAnyRegisteredTuner():", " -->"));

    if (NULL != p_ftm_tuner_address)
    {
        for (i = 0uL; i < FTM_NUM_TUNERS; i++)
        {
            if (FTM_TUNER_STATE_REGISTERED == f_ftm_tuner_states[i].state)
            {
                *p_ftm_tuner_address = f_ftm_tuner_states[i].ftm_tuner_address;
                ftm_status = FTM_STATUS_OK;
                break;
            }
        }
    }
    else
    {
        FTM_LOG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
            "ftm_GetAddressAnyRegisteredTuner():", " p_ftm_tuner_address was NULL"));
    }

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "ftm_GetAddressAnyRegisteredTuner():", " <-- %08x(%08x)", ftm_status,
        p_ftm_tuner_address ? *p_ftm_tuner_address : 0x0F));

    return ftm_status;
}

/******************************************************************************
 *  Function Name : ftm_CheckSTBToken
 *  Description   : Check the STB token id matches this STBs token id.
 *
 *  Arguments In  : p_packet    Pointer to the received FTM Communication Protocol
 *                              message.
 *
 *  Returns       : TRUE        STB token matches
 *                  FALSE       No match, or bad payload
 *****************************************************************************/
BOOLEAN ftm_CheckSTBToken(UBYTE *p_packet)
{
    FTM_STATUS ftm_status = FTM_STATUS_BAD_PARAMETER;
    ULONG   request_token = 0;
    ULONG  channel_frequency = FTM_TUNER_CHANNEL_FREQUENCY_UNASSIGNED;
    UBYTE   tuner_id = FTM_TUNER_ID_UNASSIGNED;
    UBYTE   tuner_address = FTM_TUNER_ADDRESS_UNASSIGNED;

    ftm_status = ftm_ntwk_RegistrationResponse(p_packet, &request_token,
                                &channel_frequency, &tuner_id, &tuner_address);

    return (FTM_STATUS_OK == ftm_status) && (request_token == f_ftm_STB_token);
}

/******************************************************************************
 *  Function Name : ftm_RegistrationResponse
 *  Description   : Process response message from FTM network for result of
 *                : "registration" command.
 *
 *  Arguments In  : p_packet    Pointer to the received FTM Communication Protocol
 *                              message.
 *
 *  Returns       : FTM_STATUS_OK
 *                  FTM_STATUS_WRONG_IRD_RESPONSE
 *                  FTM_STATUS_BAD_PARAMETER
 *                  FTM_STATUS_NOT_OK
 *****************************************************************************/
FTM_STATUS ftm_RegistrationResponse(UBYTE *p_packet, FTM_EVENT_ID event)
{
    FTM_STATUS              ftm_status = FTM_STATUS_BAD_PARAMETER;
    FTM_TUNER_STATE         *p_tuner_state;
    ULONG                   request_token;
    ULONG                   channel_frequency = FTM_TUNER_CHANNEL_FREQUENCY_UNASSIGNED;
    UBYTE                   tuner_id = FTM_TUNER_ID_UNASSIGNED;
    UBYTE                   tuner_address = FTM_TUNER_ADDRESS_UNASSIGNED;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_RegistrationResponse():",
        " --> (%08x)", p_packet));

    if (FTM_EV_REGISTRATION_RESPONSE == event)
    {
        ftm_status = ftm_ntwk_RegistrationResponse(p_packet, &request_token,
                                    &channel_frequency, &tuner_id, &tuner_address);

        if (ftm_status == FTM_STATUS_OK)
        {
            if (tuner_id < FTM_NUM_TUNERS)
            {

                p_tuner_state = &f_ftm_tuner_states[tuner_id];
                p_tuner_state->state = FTM_TUNER_STATE_REGISTERED;
                p_tuner_state->ftm_tuner_address = tuner_address;

                /* Wait for access to shared data with FTM task */
                ftm_status = ftm_WaitOnMutex(FTM_MUTEX_TUNER_DATA,
                                                                 OS_NO_TIMEOUT);

                /* If there is a completed response, better resend it */
                if (FTM_STATUS_OK == ftm_status)
                {
                    p_tuner_state->shared.signal_frequency = channel_frequency;
                    if (FTM_CMD_COMPLETE ==
                                    p_tuner_state->shared.current_cache.state)
                    {
                        p_tuner_state->shared.current_cache.state = FTM_CMD_NEW;
                    }
                    /* Release access to shared data with FTM task */
                    ftm_status = ftm_ReleaseMutex(FTM_MUTEX_TUNER_DATA);
                }
                FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,  "ftm_RegistrationResponse(): ",
                    "Registered ack, STBToken = %08x, TunerAddress = %08x, TunerId = %08x, Freq = %08x",
                    request_token, tuner_address, tuner_id, channel_frequency));

                FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,  "ftm_RegistrationResponse(): ",
                    "tuner->state (%d)", p_tuner_state->state ));

            }
            else
            {
                ftm_status = FTM_STATUS_BAD_PARAMETER;
            }
        }
    }

    /*
     *  (FTM_EV_FAILURE || FTM_EV_NO_MORE_ADDR) - update tuner state.
     */
    else if ( (FTM_EV_FAILURE == event) || (FTM_EV_NO_MORE_ADDR == event) )
    {
        tuner_id = f_ftm_req_register_tuner_id;
        if (tuner_id < FTM_NUM_TUNERS)
        {
            p_tuner_state = &f_ftm_tuner_states[tuner_id];
            switch (event)
            {
                case FTM_EV_FAILURE:
                    p_tuner_state->state = FTM_TUNER_STATE_FAILED;
                    break;

                case FTM_EV_NO_MORE_ADDR:
                    p_tuner_state->state = FTM_TUNER_STATE_NO_MORE_ADDRESS;
                    break;
            }
            FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,  "ftm_RegistrationResponse(): ",
                "Register failed, STBToken = %08x, TunerId = %08x", request_token,
                f_ftm_req_register_tuner_id));
         }
         else
         {
            ftm_status = FTM_STATUS_BAD_PARAMETER;
         }

    }

    /*
     * others event
     */
    else
    {
        /* do nothing prevents lint from moaning*/
    }

    /*
     * tell UI of status
     */
    ftm_sendUIEvent(tuner_id);

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_RegistrationResponse():", " <-- %08x",
        ftm_status));

    return ftm_status;
}


/******************************************************************************
 *  Function Name : ftm_RegisterAnyUnregisteredTuner
 *  Description   : Loop through tuners and send a registration command for
 *                  the first uninitialised tuner.
 *
 *  Arguments In  : p_tuner_to_register Pointer to return flag to indicate
 *                                      if there was a tuner to register.
 *
 *  Modifies      : p_tuner_to_register
 *
 *  Returns       : FTM_STATUS_OK
 *                  FTM_STATUS_HDI_ERROR
 *                  FTM_STATUS_BAD_PARAMETER
 *                  FTM_STATUS_NOT_OK
 *****************************************************************************/
FTM_STATUS ftm_RegisterAnyUnregisteredTuner(BOOLEAN *p_tuner_to_register)
{
    FTM_STATUS      ftm_status = FTM_STATUS_BAD_PARAMETER;
    ULONG           i;
    UBYTE           tuner_address = FTM_TUNER_ADDRESS_UNASSIGNED;
    UBYTE           local_tuner_id = FTM_TUNER_ID_UNASSIGNED;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_RegisterAnyUnregisteredTuner():",
        " --> (%08x)", p_tuner_to_register));

     if (NULL != p_tuner_to_register)
    {
        ftm_status = FTM_STATUS_OK;
        *p_tuner_to_register = FALSE;

        /* Send registering event for first unregistered tuner */
        for (i = 0UL; i < FTM_NUM_TUNERS; i++)
        {
            if ( ( FTM_TUNER_STATE_UNINITIALISED   == f_ftm_tuner_states[i].state) ||
                 ( FTM_TUNER_STATE_FAILED          == f_ftm_tuner_states[i].state) ||
                 ( FTM_TUNER_STATE_NO_MORE_ADDRESS == f_ftm_tuner_states[i].state) )
            {
                tuner_address = f_ftm_tuner_states[i].ftm_tuner_address;
                local_tuner_id = (UBYTE)i;
                f_ftm_req_register_tuner_id = local_tuner_id;
                ftm_status = ftm_ntwk_Registration(tuner_address,
                                               local_tuner_id, f_ftm_STB_token);
                *p_tuner_to_register = TRUE;
                f_ftm_register_time = OSTimeGet();
                break;
            }
        }
    }
    else
    {
        FTM_LOG((CORE_SEVERITY_FATAL, INS_FILE_LINE,  "ftm_RegisterAnyUnregisteredTuner():",
            " p_tuner_to_register was NULL"));
    }

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_RegisterAnyUnregisteredTuner():",
        " <-- %08x(%08x)", p_tuner_to_register ? *p_tuner_to_register : 0));

    return ftm_status;
}


/******************************************************************************
 *  Function Name : ftm_ReregisterTunerTime
 *  Description   : Return if time to try registering unregistered tuners.
 *
 *  Arguments In  : None
 *
 *  Returns       : TRUE, Time to try to register unregistered tuners
 *****************************************************************************/
BOOLEAN ftm_ReregisterTunerTime(BOOLEAN *p_unregistered_tuner)
{
    ULONG current_time, difference;
    ULONG i;
    BOOLEAN reregister = FALSE;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_ReregisterTunerTime():", " <--"));

    *p_unregistered_tuner = FALSE;

    current_time = OSTimeGet();
    difference = FTM_DIFF_TIME(current_time, f_ftm_register_time);

    /* Send registering event for first unregistered tuner */
    for (i = 0UL; i < FTM_NUM_TUNERS; i++)
    {
        if ((FTM_TUNER_STATE_UNINITIALISED == f_ftm_tuner_states[i].state) ||
            (FTM_TUNER_STATE_NO_MORE_ADDRESS == f_ftm_tuner_states[i].state ) ||
            (FTM_TUNER_STATE_FAILED == f_ftm_tuner_states[i].state))
        {
            *p_unregistered_tuner = TRUE;
            if (difference > FTM_REREGISTER_TIME)
            {
                f_ftm_tuner_states[i].state = FTM_TUNER_STATE_UNINITIALISED;
                reregister = TRUE;
            }
        }
    }
    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_ReregisterTunerTime():", " <-- %01x", reregister));

    return reregister;
}

/******************************************************************************
 *  Function Name : ftm_InitTuners
 *  Description   : Initialise all the tuner states
 *
 *  Arguments In  : None
 *
 *  Returns       : FTM_STATUS_OK
 *                  FTM_STATUS_BAD_PARAMETER
 *                  FTM_STATUS_NOT_OK
 *****************************************************************************/
FTM_STATUS ftm_InitTuners(void)
{
    FTM_STATUS ftm_status;
    ULONG i;
    DEVICE_NO num_sat_tuners = 0;
	DEVICE_NO dev_no = 0; 

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_InitTuners():", " -->"));

    /* Wait for access to tuner data. ServMon will release this mutex once its
     * initialisation is complete. This is required for SVM_GetNumberOfSatFrontEnds()
     * to return valid data */
    ftm_status = ftm_WaitOnMutex(FTM_MUTEX_TUNER_DATA, OS_NO_TIMEOUT);

    if (FTM_STATUS_OK == ftm_status)
    {
        num_sat_tuners = XCGetNumberOfSatFrontends();

        FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                        "ftm_InitTuners():", "%d tuners found",
                        num_sat_tuners));

        /* Initialise the tuner structures */
        for (i = 0UL; i < FTM_NUM_TUNERS; i++)
        {
            f_last_tuner_state_reported[i] =
            f_ftm_tuner_states[i].state = FTM_TUNER_STATE_NOT_USED;
            f_ftm_tuner_states[i].ftm_tuner_address = FTM_TUNER_ADDRESS_UNASSIGNED;
            f_ftm_tuner_states[i].shared.core_tuner_id = FTM_TUNER_ID_UNASSIGNED;
            f_ftm_tuner_states[i].shared.current_cache.state = FTM_CMD_UNINITIALISED;
            f_ftm_tuner_states[i].shared.reserve_cache.state = FTM_CMD_UNINITIALISED;
        }

        for (i = 0UL; i < num_sat_tuners; i++)
        {
            if (i < (FTM_NUM_TUNERS - 1) && 
				(OK == RESGetNthDevNoByDevSubType(PDT_SATFRONTEND, i, &dev_no) ) )
            {
                FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                    "ftm_InitTuners():", " Initialised tuner, tuner_id 0x%08x",
                    i));
                /*  Index 0 is reserved for network tuner */
                f_ftm_tuner_states[i+1].state = FTM_TUNER_STATE_UNINITIALISED;
                f_ftm_tuner_states[i+1].shared.core_tuner_id = dev_no;
            }
            else
            {
                FTM_LOG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "ftm_InitTuners():", " Too many tuners to initialise"));
            }
        }

        ftm_status = ftm_ReleaseMutex(FTM_MUTEX_TUNER_DATA);
    }

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_InitTuners():", " <-- %08x", ftm_status));

    return ftm_status;
}

/******************************************************************************
 *  Function Name : ftm_ReInitTuners
 *  Description   : Re-Initialise the tuner states, but don't clear cache
 *
 *  Arguments In  : None
 *
 *  Returns       : None
 *****************************************************************************/
void ftm_ReInitTuners(void)
{
    ULONG i;
    FTM_STATUS ftm_status;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_ReInitTuners():", " -->"));

    /* Wait for access to shared data with FTM task */
    ftm_status = ftm_WaitOnMutex(FTM_MUTEX_TUNER_DATA, OS_NO_TIMEOUT);

    /* Initialise the tuner structures */
    for (i = 0UL; i < FTM_NUM_TUNERS; i++)
    {

        if (f_ftm_tuner_states[i].state != FTM_TUNER_STATE_NOT_USED)
        {
            f_last_tuner_state_reported[i] =
            f_ftm_tuner_states[i].state = FTM_TUNER_STATE_UNINITIALISED;
        }
        f_ftm_tuner_states[i].ftm_tuner_address = FTM_TUNER_ADDRESS_UNASSIGNED;
    }

    /* Release access to shared data with FTM task */
    ftm_status = ftm_ReleaseMutex(FTM_MUTEX_TUNER_DATA);

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_ReInitTuners():", " <--"));
}

/******************************************************************************
 *  Function Name : ftm_ReregisterTunerResponse
 *  Description   : Process re-register response message from FTM network.
 *
 *  Arguments In  : p_packet    Pointer to the received FTM Communication
 *                                 Protocol message.
 *
 *  Returns       : FTM_STATUS_OK
 *                  FTM_STATUS_BAD_PARAMETER
 *                  FTM_STATUS_NOT_OK
 *                  FTM_STATUS_TIMEOUT
 *****************************************************************************/
FTM_STATUS ftm_ReregisterTunerResponse(UBYTE *p_packet)
{
    FTM_STATUS ftm_status;
    FTM_TUNER_STATE *p_tuner_state = NULL;
    UBYTE tuner_address;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_ReregisterTunerResponse():",
        " --> (%08x)", p_packet));

    ftm_status = ftm_ntwk_ExTuningResponse(p_packet, &tuner_address);

    if (FTM_STATUS_OK == ftm_status)
    {
        ftm_status = ftm_GetTunerStateFromTunerAddress(tuner_address,
                                                       &p_tuner_state);

        if ((FTM_STATUS_OK == ftm_status) && (NULL != p_tuner_state))
        {
            FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,  "ftm_ReregisterTunerResponse(): ",
                "Re-registering tuner, %08x", tuner_address));
            p_tuner_state->state = FTM_TUNER_STATE_UNINITIALISED;
            p_tuner_state->ftm_tuner_address = FTM_TUNER_ADDRESS_UNASSIGNED;
        }
    }

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_ReregisterTunerResponse():",
        " <-- %08x", ftm_status));

    return ftm_status;
}

/******************************************************************************
 *  Function Name : ftm_PendingTransponderCommand
 *  Description   : Return if there is a pending command in the cache.
 *                :
 *  Arguments In  : p_pending_command Pointer to return if a pending transponder
 *                                    request .
 *
 *  Modifies      : p_pending_command
 *
 *  Returns       : FTM_STATUS_OK
 *                  FTM_STATUS_BAD_PARAMETER
 *                  FTM_STATUS_NOT_OK
 *                  FTM_STATUS_TIMEOUT
 *****************************************************************************/
FTM_STATUS ftm_PendingTransponderCommand(BOOLEAN *p_pending_command)
{
    FTM_STATUS ftm_status = FTM_STATUS_BAD_PARAMETER;
    FTM_TRANSPONDER_REQUEST *p_current_request = NULL;
    FTM_TRANSPONDER_REQUEST *p_reserve_request = NULL;
    ULONG i;
    FTM_TUNER_STATE *p_tuner_state;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_PendingTransponderCommand():", " --> (%08x)", p_pending_command));

    if (NULL != p_pending_command)
    {
        *p_pending_command = FALSE;

        /* Wait for access to shared data with FTM task */
        ftm_status = ftm_WaitOnMutex(FTM_MUTEX_TUNER_DATA,
                                                                OS_NO_TIMEOUT);

        if (FTM_STATUS_OK == ftm_status)
        {
            for (i = 0UL; (i < FTM_NUM_TUNERS) && (*p_pending_command == FALSE);
                                                                            i++)
            {
                p_tuner_state = &f_ftm_tuner_states[i];
                if (FTM_TUNER_STATE_REGISTERED == p_tuner_state->state)
                {
                    p_current_request = &p_tuner_state->shared.current_cache;
                    p_reserve_request = &p_tuner_state->shared.reserve_cache;
                    if ((FTM_CMD_NEW == p_current_request->state) ||
                        (FTM_CMD_PENDING == p_current_request->state))
                    {
                        FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                            "ftm_PendingTransponderCommand(): ", "New current tune request, %08x",
                            p_tuner_state->ftm_tuner_address));
                        *p_pending_command = TRUE;
                    }
                    if ((FTM_CMD_NEW == p_reserve_request->state) ||
                        (FTM_CMD_PENDING == p_reserve_request->state))
                    {
                        FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                            "ftm_PendingTransponderCommand(): ", "New reserve tune request, %08x",
                            p_tuner_state->ftm_tuner_address));
                        *p_pending_command = TRUE;
                    }
                }
            }

            /* Release access to shared data with FTM task */
            ftm_status = ftm_ReleaseMutex(FTM_MUTEX_TUNER_DATA);
        }
    }
    else
    {
        FTM_LOG((CORE_SEVERITY_FATAL, INS_FILE_LINE,  "ftm_PendingTransponderCommand():", " p_pending_command was NULL"));
    }

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_PendingTransponderCommand():", " <-- %08x(%08x)", ftm_status, p_pending_command ? *p_pending_command : 0));

    return ftm_status;
}

/******************************************************************************
 *  Function Name : ftm_TransponderCommand
 *  Description   : Create and send the transponder request command packet to
 *                  the FTM.
 *                :
 *  Arguments In  : p_command_sent  Pointer to return if a transponder request
 *                                  was sent.
 *
 *  Modifies      : p_command_sent
 *
 *  Returns       : FTM_STATUS_OK
 *                  FTM_STATUS_BAD_PARAMETER
 *                  FTM_STATUS_NOT_OK
 *                  FTM_STATUS_TIMEOUT
 *****************************************************************************/
FTM_STATUS ftm_TransponderCommand(BOOLEAN *p_command_sent)
{
    FTM_STATUS ftm_status = FTM_STATUS_BAD_PARAMETER;
    FTM_TRANSPONDER_REQUEST *p_current_request = NULL;
    FTM_TRANSPONDER_REQUEST *p_reserve_request = NULL;
    FTM_TRANSPONDER_CONFIG transponder_config;
    FTM_TUNER_STATE *p_tuner_state;
    ULONG i;
    UBYTE tuner_address = FTM_TUNER_ADDRESS_UNASSIGNED;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_TransponderCommand():",
        " --> (%08x)", p_command_sent));

    if (NULL != p_command_sent)
    {
        *p_command_sent = FALSE;

        /* Wait for access to shared data with FTM task */
        ftm_status = ftm_WaitOnMutex(FTM_MUTEX_TUNER_DATA, OS_NO_TIMEOUT);

        if (FTM_STATUS_OK == ftm_status)
        {
            for (i = 0UL; i < FTM_NUM_TUNERS; i++)
            {
                p_tuner_state = &f_ftm_tuner_states[i];
                if (FTM_TUNER_STATE_REGISTERED == p_tuner_state->state)
                {
                    p_current_request = &p_tuner_state->shared.current_cache;
                    p_reserve_request = &p_tuner_state->shared.reserve_cache;

                    /* Check current state for new request, and integrity */
                    switch (p_current_request->state)
                    {
                    case FTM_CMD_NEW:
                        FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,  "ftm_TransponderCommand(): ",
                            "New tune request, %08x", p_tuner_state->ftm_tuner_address));
                        break;

                    case FTM_CMD_PENDING:
                        FTM_LOG((CORE_SEVERITY_WARNING, INS_FILE_LINE,  "ftm_TransponderCommand():",
                            " In pending response state, %08x", p_tuner_state->ftm_tuner_address));
                        p_current_request->state = FTM_CMD_NEW;
                        break;

                    case FTM_CMD_UNINITIALISED:
                        if (FTM_CMD_NEW == p_reserve_request->state)
                        {
                            FTM_LOG((CORE_SEVERITY_WARNING, INS_FILE_LINE,  "ftm_TransponderCommand():",
                                " Unexpected reserve request, %08x", p_tuner_state->ftm_tuner_address));
                        }
                        break;

                    case FTM_CMD_COMPLETE:
                        break;

                    default:
                        FTM_LOG((CORE_SEVERITY_WARNING, INS_FILE_LINE,  "ftm_TransponderCommand():",
                            " Unknown current state, %08x", p_tuner_state->ftm_tuner_address));
                        p_current_request->state = FTM_CMD_UNINITIALISED;
                        break;
                    }

                    /* Check reserver state for newer request, and integrity */
                    switch (p_reserve_request->state)
                    {
                    case FTM_CMD_NEW:
                        FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,  "ftm_TransponderCommand(): ",
                            "Replaced current with reserve, %08x", p_tuner_state->ftm_tuner_address));
                        *p_current_request = *p_reserve_request;
                        p_reserve_request->state = FTM_CMD_COMPLETE;
                        p_current_request->state = FTM_CMD_NEW;
                        break;

                    case FTM_CMD_PENDING:
                        FTM_LOG((CORE_SEVERITY_WARNING, INS_FILE_LINE,  "ftm_TransponderCommand():",
                            " Reserve cache in pending state, %08x", p_tuner_state->ftm_tuner_address));
                        p_reserve_request->state = FTM_CMD_UNINITIALISED;
                        break;

                    case FTM_CMD_UNINITIALISED:
                    case FTM_CMD_COMPLETE:
                        break;

                    default:
                        FTM_LOG((CORE_SEVERITY_WARNING, INS_FILE_LINE,  "ftm_TransponderCommand():",
                            " Unknown reserve state, %08x", p_tuner_state->ftm_tuner_address));
                        p_current_request->state = FTM_CMD_UNINITIALISED;
                        break;
                    }

                    if (FTM_CMD_NEW == p_current_request->state)
                    {
                        p_current_request->state = FTM_CMD_PENDING;
                        transponder_config = p_current_request->transponder_config;
                        tuner_address = p_tuner_state->ftm_tuner_address;
                        *p_command_sent = TRUE;
                        break;
                    }
                }
            }

            /* Release access to shared data with FTM task */
            ftm_status = ftm_ReleaseMutex(FTM_MUTEX_TUNER_DATA);

            if ((FTM_STATUS_OK == ftm_status) && (TRUE == *p_command_sent))
            {
                ftm_status = ftm_ntwk_ExTuning(tuner_address,
                                               &transponder_config);
            }

        }
    }
    else
    {
        FTM_LOG((CORE_SEVERITY_FATAL, INS_FILE_LINE,  "ftm_TransponderCommand():",
            " p_command_sent was NULL"));
    }

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_TransponderCommand():",
        " <-- %08x(%08x)", ftm_status, p_command_sent ? *p_command_sent : 0));

    return ftm_status;
}

/******************************************************************************
 *  Function Name : ftm_ExTransponderRequestResponse
 *  Description   : Process response message from FTM network for result of
 *                  "transponder request" command.
 *
 *  Arguments In  : p_packet    Pointer to the received FTM Communication
 *                                 Protocol message.
 *
 *  Returns       : FTM_STATUS_OK
 *                  FTM_STATUS_BAD_PARAMETER
 *                  FTM_STATUS_NOT_OK
 *                  FTM_STATUS_TIMEOUT
 *****************************************************************************/

FTM_STATUS ftm_TransponderCommandResponse(UBYTE *p_packet)
{
    FTM_STATUS ftm_status;
    FTM_TUNER_STATE *p_tuner_state = NULL;
    FTM_TRANSPONDER_REQUEST *p_current_request = NULL;
    FTM_CMD_STATE tuner_cache_state;
    UBYTE tuner_address;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_TransponderCommandResponse():",
        " --> (%08x)", p_packet));

    ftm_status = ftm_ntwk_ExTuningResponse(p_packet, &tuner_address);

    if (FTM_STATUS_OK == ftm_status)
    {
        ftm_status = ftm_GetTunerStateFromTunerAddress(tuner_address,
                                                       &p_tuner_state);
    }
    if ((FTM_STATUS_OK == ftm_status) && (NULL != p_tuner_state))
    {
        /* Wait for access to shared data with FTM task */
        ftm_status = ftm_WaitOnMutex(FTM_MUTEX_TUNER_DATA, OS_NO_TIMEOUT);

        if ((FTM_STATUS_OK == ftm_status))
        {
            p_current_request = &p_tuner_state->shared.current_cache;

            FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,  "ftm_TransponderCommandResponse(): ",
                "Tune req response received, %08x", p_tuner_state->ftm_tuner_address));
            tuner_cache_state = p_current_request->state;
            p_current_request->state = FTM_CMD_COMPLETE;
            ftm_status = ftm_ReleaseMutex(FTM_MUTEX_TUNER_DATA);

            /* The cache should be marked as pending, otherwise we have */
            /* received a response to a cmd we have never sent          */
            if (FTM_CMD_PENDING != tuner_cache_state)
            {
                FTM_LOG((CORE_SEVERITY_WARNING, INS_FILE_LINE,  "ftm_TransponderCommandResponse():",
                    " Response for non-pending tuner %08x", p_tuner_state->ftm_tuner_address));
                ftm_status = FTM_STATUS_NOT_OK;
            }
        }
    }
    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_TransponderCommandResponse():",
        " <-- %08x", ftm_status));

    return ftm_status;
}

/******************************************************************************
 *  Function Name : ftm_TransponderCommandFailed
 *  Description   : Transponder command failed, mark tune as complete to stop
 *                  further processing.
 *
 *  Arguments In  : None
 *
 *  Returns       : FTM_STATUS_OK
 *                  FTM_STATUS_BAD_PARAMETER
 *                  FTM_STATUS_NOT_OK
 *                  FTM_STATUS_TIMEOUT
 *****************************************************************************/
FTM_STATUS ftm_TransponderCommandFailed(void)
{
    FTM_STATUS ftm_status;
    FTM_TRANSPONDER_REQUEST *p_current_request;
    FTM_TUNER_STATE *p_tuner_state;
    ULONG i;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  "ftm_TransponderCommandFailed():", " -->"));

    /* Wait for access to shared data with FTM task */
    ftm_status = ftm_WaitOnMutex(FTM_MUTEX_TUNER_DATA, OS_NO_TIMEOUT);

    if (FTM_STATUS_OK == ftm_status)
    {
        for (i = 0UL; i < FTM_NUM_TUNERS; i++)
        {
            p_tuner_state = &f_ftm_tuner_states[i];
            if (FTM_TUNER_STATE_REGISTERED == p_tuner_state->state)
            {
                p_current_request = &p_tuner_state->shared.current_cache;
                /* Check if request pending a response */
                if (FTM_CMD_PENDING == p_current_request->state)
                {
                    p_current_request->state = FTM_CMD_COMPLETE;
                }
            }
        }
        /* Release access to shared data with FTM task */
        ftm_status = ftm_ReleaseMutex(FTM_MUTEX_TUNER_DATA);
    }

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_TransponderCommandFailed():",
        " <-- %08x", ftm_status));
    return ftm_status;
}

/******************************************************************************
 *  Function Name : ftm_RestartAtLastService
 *  Description   : If the FTM disappears for whatever reason, when it
 *                  reappears tell it to retune to the previous requested
 *                  service
 *
 *  Arguments In  : None
 *
 *  Returns       : FTM_STATUS_OK       Successful.
 *****************************************************************************/
FTM_STATUS ftm_RestartAtLastService(void)
{
    FTM_STATUS status = FTM_STATUS_OK;
    USHORT  i = 0U;
    SVM_PL_RESTORE_LNB_CONFIG restore_conf = {0U};

    FTM_LOG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ftm_RestartAtLastService()", " "));

    for (i=0U; i<FTM_NUM_TUNERS; i++)
    {
        if (f_ftm_tuner_states[i].state != FTM_TUNER_STATE_NOT_USED)
        {
            /* first check we are looking at an active tuner */

            FTM_LOG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ftm_RestartAtLastService()" ,
                " - Retuning for device %i", i));

            restore_conf.frontend = (DEVICE_NO) f_ftm_tuner_states[i].shared.core_tuner_id;

            (void)ActionRestoreLnbConfig((void*)&restore_conf);
        }
    }

    /* we have done re-registration so we should update the re-registering var to reflect this*/
    ftm_SetFTMReRegistering(FALSE);
    return status;
}

/***************************************************************************
 Function Name  : ftm_update_ui_no_ftm()
 Description    : This function is used to inform the UI there is no FTM
                  available

 Parameters:    : N/A

 Returns:       : N/A
 ***************************************************************************/
void ftm_update_ui_no_ftm(void)
{
    USHORT          i = 0U;

    for (i=0U;i<FTM_NUM_TUNERS;i++)
    {
        if (f_ftm_tuner_states[i].state != FTM_TUNER_STATE_NOT_USED)
        {
            f_ftm_tuner_states[i].state= FTM_TUNER_STATE_FAILED;
        }
    }
    ftm_sendUIEvent(FTM_NUM_TUNERS);

    ftm_SetFTMDetected(FALSE);

}

/******************************************************************************
 *  Function Name : ftm_setSTBToken
 *  Description   : Sets the STB Token (Receiver ID).
 *
 *  Arguments In  : ULONG       token
 *
 *  Returns       : N/A
 *****************************************************************************/
void ftm_setSTBToken(ULONG token)
{
    f_ftm_STB_token = token;
}

/******************************************************************************
 *  Function Name : ftm_getSTBToken
 *  Description   : Gets the STB Token (Receiver ID).
 *
 *  Arguments In  : ULONG       token
 *
 *  Returns       : N/A
 *****************************************************************************/
void ftm_getSTBToken(ULONG *token)
{
    if (token != NULL)
    {
         *token = f_ftm_STB_token;
    }
}

/******************************************************************************
 *  Function Name : ftm_sendUIEvent
 *  Description   : Sends the status event to the UI.
 *
 *  Arguments In  : USHORT       tuner
 *
 *  Returns       : N/A
 *****************************************************************************/
void ftm_sendUIEvent(USHORT tuner)
{
    USHORT i = 0;
    USHORT lowestTuner = 0u;
    USHORT highestTuner = FTM_NUM_TUNERS;
    PL_FTM_TUNER_STATUS    pl_ftm_status;

    if (ftm_GetUIRegistered())
    {
        if (tuner != FTM_NUM_TUNERS)
        {
            /* just send the events for one tuner */
            lowestTuner = tuner;
            highestTuner = tuner+1u;
        }

        for (i=lowestTuner;i<highestTuner;i++)
        {
            if (((f_ftm_tuner_states[i].state == FTM_TUNER_STATE_REGISTERED) ||
                 (f_ftm_tuner_states[i].state == FTM_TUNER_STATE_NO_MORE_ADDRESS) ||
                 (f_ftm_tuner_states[i].state == FTM_TUNER_STATE_FAILED))
              && (i != FTM_TUNER_STATES_NET_TUNER_IDX)
               )
            {
                pl_ftm_status.tuner_status = f_ftm_tuner_states[i].state;

                /* only report to UI if tuner state has changed */
                if (f_last_tuner_state_reported[i] != f_ftm_tuner_states[i].state)
                {
                    f_last_tuner_state_reported[i] = f_ftm_tuner_states[i].state;

                    pl_ftm_status.tuner_id = f_ftm_tuner_states[i].shared.core_tuner_id;
                    pl_ftm_status.channel_frequency = f_ftm_tuner_states[i].shared.signal_frequency;

                    (void)OSQEasyPost(&pl_ftm_status, (UBYTE) sizeof(pl_ftm_status),
                          APP_EV_QUEUE, FTM_TASK, APP_TASK, EV_FTM_TUNER_STATUS);
                    FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,
                        "ftm_sendUIEvent", "(UI event sent)"));
                }

                FTM_LOG((CORE_SEVERITY_MILESTONE, INS_FILE_LINE,  "ftm_sendUIEvent(tuner no %i),",
                    " state = %d", i, pl_ftm_status.tuner_status));
            }
        }
    }
}

/******************************************************************************
 *  Function Name : ftm_GetTunerRegistered
 *  Description   : Checks to see if a tuner has registered with the FTM
 *
 *  Arguments In  : DEVICE_NO       the core tuner id to check
 *                  UBYTE           optional return of the FTM address for the
 *                                  tuner if the FTM is registered, i.e. this
 *                                  will only be valid if the function returns
 *                                  true.
 *
 *  Returns       : BOOLEAN - true if the tuner was registered, false otherwise
 *
 *****************************************************************************/
BOOLEAN ftm_GetTunerRegistered(DEVICE_NO tuner_id, UBYTE* ftm_addr)
{
    BOOLEAN ret_val = FALSE;
    USHORT i = 0U;

    for(i = 0U; i < FTM_NUM_TUNERS; i++)
    {
        if(((DEVICE_NO) f_ftm_tuner_states[i].shared.core_tuner_id) == tuner_id)
        {
            if(f_ftm_tuner_states[i].state == FTM_TUNER_STATE_REGISTERED)
            {
                if(ftm_addr != NULL)
                {
                    *ftm_addr = f_ftm_tuner_states[i].ftm_tuner_address;
                }
                ret_val = TRUE;
            }
            break;
        }
    }

    return ret_val;
}

/******************************************************************************
                                Local Function Prototypes
******************************************************************************/

/******************************************************************************
 *  Function Name : ftm_GetTunerStateFromCoreTunerId
 *  Description   : Returns the tuner state indicated by the tuner_id.
 *                  NOTE: Semaphore should be locked before calling.
 *
 *  Arguments In  : core_tuner_id   Tuner id from core to find
 *                  pp_tuner_state  Pointer to return tuner state
 *
 *  Modifies      : pp_tuner_state Pointer to return a pointer to the tuner
 *                  state struct
 *
 *  Returns       : FTM_STATUS_OK
 *                  FTM_STATUS_BAD_PARAMETER    tuner id not found
 *****************************************************************************/
static FTM_STATUS ftm_GetTunerStateFromCoreTunerId(UBYTE core_tuner_id,
                                                   FTM_TUNER_STATE **pp_tuner_state)
{
    FTM_STATUS ftm_status = FTM_STATUS_BAD_PARAMETER;
    UBYTE i = 0;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "ftm_GetTunerStateFromCoreTunerId():", " --> (%08x, %08x)", core_tuner_id, pp_tuner_state));

    if (NULL != pp_tuner_state)
    {
        *pp_tuner_state = NULL;
        for (i = 0uL; i < FTM_NUM_TUNERS; i++)
        {
            if (core_tuner_id == f_ftm_tuner_states[i].shared.core_tuner_id)
            {
                *pp_tuner_state = &f_ftm_tuner_states[i];
                ftm_status = FTM_STATUS_OK;
                break;
            }
        }
        if (FTM_STATUS_OK != ftm_status)
        {
            FTM_LOG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                "ftm_GetTunerStateFromCoreTunerId():", " Tuner id not found %08x", core_tuner_id));
        }
    }
    else
    {
        FTM_LOG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
            "ftm_GetTunerStateFromCoreTunerId():", " pp_tuner_state was NULL"));
    }

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "ftm_GetTunerStateFromCoreTunerId():", " <-- %08x(%08x)",
            ftm_status, (NULL != pp_tuner_state) ? *pp_tuner_state : 0));

    return ftm_status;
}

/******************************************************************************
 *  Function Name : ftm_GetTunerStateFromTunerAddress
 *  Description   : Returns the tuner state indicated by the ftm_tuner_address
 *
 *  Arguments In  : ftm_tuner_address   FTM assigned tuner address
 *                  pp_tuner_state      Pointer to return tuner state
 *
 *  Modifies      : pp_tuner_state Pointer to return a pointer to the tuner
 *                  state struct
 *
 *
 *  Returns       : FTM_STATUS_OK
 *                  FTM_STATUS_BAD_PARAMETER    tuner address not found
 *****************************************************************************/
static FTM_STATUS ftm_GetTunerStateFromTunerAddress(UBYTE ftm_tuner_address,
                                                    FTM_TUNER_STATE **pp_tuner_state)
{
    FTM_STATUS ftm_status = FTM_STATUS_BAD_PARAMETER;
    UBYTE i = 0;

    FTM_LOG_VERBOSE((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "ftm_GetTunerStateFromTunerAddress():", " --> (%08x, %08x)", ftm_tuner_address, pp_tuner_state));

    if (NULL != pp_tuner_state)
    {
        *pp_tuner_state = NULL;
        for (i = 0uL; i < FTM_NUM_TUNERS; i++)
        {
            if (ftm_tuner_address == f_ftm_tuner_states[i].ftm_tuner_address)
            {
                *pp_tuner_state = &f_ftm_tuner_states[i];
                ftm_status = FTM_STATUS_OK;
                break;
            }
        }
        if (FTM_STATUS_OK != ftm_status)
        {
            FTM_LOG((CORE_SEVERITY_WARNING, INS_FILE_LINE,  "ftm_GetTunerStateFromTunerAddress():",
                " Tuner address not found %08x", ftm_tuner_address));
        }
    }
    else
    {
        FTM_LOG((CORE_SEVERITY_FATAL, INS_FILE_LINE,  "ftm_GetTunerStateFromTunerAddress():",
            " pp_tuner_state was NULL"));
    }

    FTM_LOG_VERBOSE((CORE_SEVERITY_EXIT, INS_FILE_LINE,  "ftm_GetTunerStateFromTunerAddress():",
        " <-- %08x(%08x)", ftm_status, (NULL != pp_tuner_state) ? *pp_tuner_state : 0));

    return ftm_status;
}

