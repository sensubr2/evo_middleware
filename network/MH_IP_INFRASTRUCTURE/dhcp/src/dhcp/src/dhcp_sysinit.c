/*
  Copyright (c) NDS Limited 2006-2009

  P R O P R I E T A R Y & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
 */

/* DHCP management of SYSINIT requests.
 */

#include <dhcp_api.h>
#include <dhcp.h>
#include <dhcp_common.h>
#include <dhcp_int.h>
#include <dhcp_init.h>
#include <stdbool.h>
#include <systemitc_api.h>
#include <diag_log.h>
#include <ncm.h>
#include <ncm_dhcp_protocol.h>


/*===========================================================================*/
/**
 * @brief Notify the sysinit component of a new state, this has to be done in
 * a seperate thread, as it is not allowed or recommended to make calls to an
 * interface whilest in the context of it.
 *
 * @params[in] aState     - The state achieved
 * @params[in] aHandle    - Handle to identify the component
 */
/*===========================================================================*/
static SYSTEM_STATUS DHCP_RunLevelRequestInitialise (void)
{
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION ("DHCP_RunLevelRequestInitialise");

    /* Initialize DIAG, MEMMAN, SYSTEMUTIL and DHCP */
    status = DHCP_Init();
    if (SYSTEM_STATUS_IS_OK (status))
    {
        status = SYSTEMITC_API_Init ();
        if (!SYSTEM_STATUS_IS_OK (status))
        {
            DHCP_DIAG_LOG_ERROR(("Failed to initialize, status = %#x ", status));

            (void) DHCP_Term();
        }
    }

    return status;
}


static SYSTEM_STATUS DHCP_RunLevelRequestPrepare (void)
{
    NCM_DHCP_Registration_t registration = {NCM_DYNAMIC_PROTOCOL_DHCP,
            DHCP_Init,
            DHCP_Term,
            DHCP_StartNegociation,
            DHCP_Release,
            DHCP_GetOptionValue,
            DHCP_GetAllOptionValues,
            DHCP_SetOptionFilter,
            DHCP_UnSetOptionFilter,
            DHCP_StatusToText
    };

    return NCM_DynamicProtocolRegister((const NCM_DynamicProtocolRegistration_t *)(&registration));
}



/*===========================================================================*/
static void DHCP_RunLevelRequestShutdown (void)
{
    void                  *thread_return;

    (void) SYSTEMITC_API_Term ();
    (void) DHCP_Term ();

    return;
}


/*===========================================================================*/
/**
 * @brief Initialise the DHCP component from SysInit
 *
 * @params[in] aNewState  - Desired new state
 * @params[in] aHandle    - Handle to identify the component
 */
/*===========================================================================*/
static SYSTEM_STATUS DHCP_RunLevelRequest (DhcpRunLevelRequest aNewState, uint32_t aHandle)
{
    SYSTEM_STATUS          status    = DHCP_STATUS_OK;
    static bool            isCreated = false;

    DIAG_DECLARE_FUNCTION ("DHCP_RunLevelRequest");

    if (isCreated == false)
    {
        status = DHCP_RunLevelRequestInitialise ();
        if (SYSTEM_STATUS_IS_OK (status))
        {
            isCreated = true;
        }
    }

    if (SYSTEM_STATUS_IS_OK (status))
    {
        status = DHCP_STATUS_ERR_INTERNAL;
        DHCP_DIAG_LOG_INFO(("DHCP requested to go to SYSINIT state %d", aNewState));

        switch (aNewState) {
            case DhcpRunLevelRequestInitialise :
                status    = DHCP_STATUS_OK;
                break;

            case DhcpRunLevelRequestPrepare :
                /* Setup your data structures, call XXX_IF_Init() for all the client libraries you are using, e.t.c.*/
                status = DHCP_RunLevelRequestPrepare ();
                if (!SYSTEM_STATUS_IS_OK(status))
                {
                    DHCP_DIAG_LOG_FATAL(("DHCP_RunLevelRequestPrepare returned an error : %#x", status));
                }
                else
                {
                }
                break;


            case DhcpRunLevelRequestShutdown :
                status    = DHCP_STATUS_OK;
                DHCP_RunLevelRequestShutdown ();
                isCreated = false;
                break;

            default : /* DhcpRunLevelRequestUndef and DhcpRunLevelRequestLastValue, for compilation reasons */
                break;
        }
    }

    if(SYSTEM_STATUS_IS_OK(status))
    {
        status = DHCP_STATUS_OK;
    }
    else
    {
        status = DHCP_STATUS_ERR_INTERNAL;
    }

    return status;
}

SYSTEM_STATUS DHCP_Evo_Init(void)
{
    SYSTEM_STATUS r_status;

    r_status = DHCP_RunLevelRequest(DhcpRunLevelRequestInitialise, 0u);

    if (r_status == DHCP_STATUS_OK)
    {
        r_status = DHCP_RunLevelRequest(DhcpRunLevelRequestPrepare, 0u);
    }

    return r_status;
}

SYSTEM_STATUS DHCP_Evo_Term()
{
    SYSTEM_STATUS r_status;

    r_status = DHCP_RunLevelRequest(DhcpRunLevelRequestShutdown , 0u);

    return r_status;
}

