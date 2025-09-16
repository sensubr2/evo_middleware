/*****************************************************************************
*  Copyright (c) 2012  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : PPM
*  Task/Module Name    : PPM request handling file.
*  File Name           : ppm_client.c
*  Author              : Dilip Kumar
*  Originated          :
*
*  Description         : PPM client handling file.
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

/* cmcf includes */
#include "diag_log.h"

/* Internal Includes */
#include "apippm.h"

#include "ppm_internal.h"
#include "ppm_mem.h"
#include "ppm_util.h"
#include "ppm_log.h"
#include "ppm_client.h"

/*lint +e19 +e612* +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

static PPM_CLIENT_INSTANCE f_ppm_client_info[PPM_MAX_CLIENTS];

static bool PPM_IsClientAlreadyRegistered(char *client_name);

/******************************************************************************
*  Function Name : PPM_ResetClients
******************************************************************************/
/*!
*  \brief         Reset all PPM client related internal structures.
*
*  \param[in]     None
*  \param[out]    None
*
*  \return        None
*
******************************************************************************/
void PPM_ResetClients(void)
{
    memset(f_ppm_client_info, 0x00U, PPM_MAX_CLIENTS * (sizeof(PPM_CLIENT_INSTANCE)));
}

/******************************************************************************
*  Function Name : PPM_CreateClientInstance
******************************************************************************/
/*!
*  \brief         Create client instance with PPM library. Before creating any
*                 PPM request, the module needs to register itself as a client
*                 with PPM. A max of "PPM_MAX_CLIENTS" are allowed to register
*                 with PPM at any given time.
*
*  \param[in]     client_name - Name of the client only used for debugging purposes
*
*  \return        client_handle - On successful creation of client instance
*                                 a valid and unique client handle is returned.
*
******************************************************************************/
PPM_API_CLIENT_HANDLE PPM_CreateClientInstance(char *client_name)
{
    PPM_CLIENT_INSTANCE *client_instance = NULL;
    PPM_API_CLIENT_HANDLE client_handle = PPM_API_INVALID_HANDLE;
    uint8_t l_indx = 0U;

    PPM_DECLARE_FUNCTION(("PPM_CreateClientInstance"));
    PPM_LOG_FN_ENTRY();

    PPM_LOG_INFO(("client_name = %s", client_name));

    if (!PPM_IsClientAlreadyRegistered(client_name))
    {
        PPM_UTIL_LockMutex();
        client_instance = (PPM_CLIENT_INSTANCE *)(&f_ppm_client_info[0U]);

        for (l_indx = 0U; l_indx < PPM_MAX_CLIENTS; l_indx++)
        {
            if (!(client_instance[l_indx].in_use))
            {
                break;
            }
        }

        if (PPM_MAX_CLIENTS > l_indx)
        {
            memset(&client_instance[l_indx], 0x00U, sizeof(PPM_CLIENT_INSTANCE));

/* For fixing Warning Type - [-Wpointer-sign] */
#ifdef ENABLE_LP64_SUPPORT
            PPM_UTIL_StringCopy((uint8_t *)client_name,
                                &(client_instance[l_indx].client_name));
#else			
            PPM_UTIL_StringCopy(client_name,
                                &(client_instance[l_indx].client_name));
#endif

            if (NULL != client_instance[l_indx].client_name)
            {
                PPM_LOG_INFO(("free l_indx = %d", l_indx));
                client_instance[l_indx].in_use = true;
                client_instance[l_indx].client_handle = PPM_UTIL_GenerateUniqueHandle();
                client_handle = client_instance[l_indx].client_handle;
            }
        }
        PPM_UTIL_UnlockMutex();
    }

    PPM_LOG_RETURN(("client_handle = %x",client_handle));
    return (client_handle);
}

/******************************************************************************
*  Function Name : PPM_DestroyClientInstance
******************************************************************************/
/*!
*  \brief         Detach / destroy existing Client with PPM library. Already
*                 registered client handle should be used to destroy client
*                 instance with PPM.
*
*  \param[in]     client_handle - Registered PPM Client handle
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_DestroyClientInstance(PPM_API_CLIENT_HANDLE client_handle)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_CLIENT_INSTANCE *client_instance = NULL;
    uint8_t l_indx = 0U;

    PPM_UTIL_LockMutex();
    client_instance = (PPM_CLIENT_INSTANCE *)(&f_ppm_client_info[0U]);

    for(l_indx = 0U;l_indx < PPM_MAX_CLIENTS;l_indx++)
    {
        if ((client_instance[l_indx].in_use) &&
            (client_instance[l_indx].client_handle == client_handle))
        {
            break;
        }
    }

    if (PPM_MAX_CLIENTS > l_indx)
    {
        if (NULL != client_instance[l_indx].client_name)
        {
            PPM_FREE(client_instance[l_indx].client_name);
        }
        memset(&client_instance[l_indx], 0x00U, sizeof(PPM_CLIENT_INSTANCE));
        client_instance[l_indx].in_use = false;

        int_status = PPM_INT_STATUS_OK;
    }
    PPM_UTIL_UnlockMutex();

    return(int_status);
}

/******************************************************************************
*  Function Name : PPM_ValidateClientHandle
******************************************************************************/
/*!
*  \brief         Is the cleint handle valid.
*
*  \param[in]     client_handle - Registered PPM Client handle, that is to
*                                 be validated.
*
*  \return        PPM_INT_STATUS_OK - successful (valid client handle)
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_ValidateClientHandle(PPM_API_CLIENT_HANDLE client_handle)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_INVALID_HANDLE;
    uint8_t l_indx = 0U;

    PPM_DECLARE_FUNCTION(("PPM_ValidateClientHandle"));
    PPM_LOG_FN_ENTRY();

    PPM_UTIL_LockMutex();

    for (l_indx = 0U; l_indx < PPM_MAX_CLIENTS; l_indx++)
    {
        if ((f_ppm_client_info[l_indx].in_use) &&
           (f_ppm_client_info[l_indx].client_handle == client_handle))
        {
            int_status = PPM_INT_STATUS_OK;
            break;
        }
    }

    PPM_UTIL_UnlockMutex();

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*  Function Name : PPM_RegisterNotificationListener
******************************************************************************/
/*!
*  \brief         Register a listener which will be called for notifying the
*                 record, reminder and update status change notifications.
*
*  \param[in]     client_handle - client handle
*  \param[in]     notification_listener - Listener function to be called for
*                                         notifying the record, reminder and update
                                          status changes.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_RegisterNotificationListener(
                            PPM_API_CLIENT_HANDLE               client_handle,
                            PPM_API_NOTIFICATION_LISTENER       notification_listener)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_INVALID_HANDLE;
    uint8_t l_indx = 0U;

    PPM_UTIL_LockMutex();

    for (l_indx = 0U;l_indx < PPM_MAX_CLIENTS;l_indx++)
    {
        if ((f_ppm_client_info[l_indx].in_use) &&
            (f_ppm_client_info[l_indx].client_handle == client_handle))
        {
            int_status = PPM_INT_STATUS_OK;
            f_ppm_client_info[l_indx].notification_listener = notification_listener;
            break;
        }
    }

    PPM_UTIL_UnlockMutex();

    return(int_status);
}

/******************************************************************************
*  Function Name : PPM_NotifyReminderEvent
******************************************************************************/
/*!
*  \brief         Notify PPM reminder event to Clients.
*
*  \param[in]     client_handle - Handle of the client.
*  \param[in]     update_listener - Update Listener function to be called for
*                                   notifying the updations.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
void PPM_NotifyReminderEvent(unsigned char                          *content_identifier,
                             PPM_API_REMINDER_NOTIFICATION_TYPE      rem_notification_type)
{
    uint8_t l_indx = 0U;
    PPM_API_NOTIFICATION_PAYLOAD notification_payload = {0};

    PPM_DECLARE_FUNCTION(("PPM_NotifyReminderEvent"));
    PPM_LOG_FN_ENTRY();

    for (l_indx = 0U;l_indx < PPM_MAX_CLIENTS;l_indx++)
    {
        if ((f_ppm_client_info[l_indx].in_use) &&
            (NULL != f_ppm_client_info[l_indx].notification_listener))
        {
            notification_payload.type = PPM_API_NOTIFICATION_TYPE_REMINDER;
            notification_payload.payload.rem_payload.content_identifier = content_identifier;
            notification_payload.payload.rem_payload.rem_notification_type = rem_notification_type;

            f_ppm_client_info[l_indx].notification_listener(&notification_payload);
        }
    }
    PPM_LOG_FN_EXIT(PPM_API_STATUS_OK);
}

/******************************************************************************
*  Function Name : PPM_NotifyRecordEvent
******************************************************************************/
/*!
*  \brief         Notify planner record event to PPM clients.
*
*  \param[in]     content_identifier    - content for which record event has to
*                                         be notified.
*  \param[in]     rec_notification_type - Record (STARTED / STOPPED / FAILED)
*  \param[in]     rec_reason            - Extra reason related to rec notification.
*
*  \return        NONE
*
******************************************************************************/
void PPM_NotifyRecordEvent(unsigned char                       *content_identifier,
                           PPM_API_RECORD_NOTIFICATION_TYPE     rec_notification_type,
                           PPM_API_RECORD_REASON                rec_reason)
{
    uint8_t l_indx = 0U;
    PPM_API_NOTIFICATION_PAYLOAD notification_payload = {0};

    PPM_DECLARE_FUNCTION(("PPM_NotifyRecordEvent"));
    PPM_LOG_FN_ENTRY();

    for (l_indx = 0U;l_indx < PPM_MAX_CLIENTS;l_indx++)
    {
        if ((f_ppm_client_info[l_indx].in_use) &&
            (NULL != f_ppm_client_info[l_indx].notification_listener))
        {
            notification_payload.type = PPM_API_NOTIFICATION_TYPE_RECORD;
            notification_payload.payload.rec_payload.content_identifier = content_identifier;
            notification_payload.payload.rec_payload.rec_notification_type = rec_notification_type;
            notification_payload.payload.rec_payload.rec_reason = rec_reason;

            f_ppm_client_info[l_indx].notification_listener(&notification_payload);
        }
    }
    PPM_LOG_FN_EXIT(PPM_API_STATUS_OK);
}

/******************************************************************************
*  Function Name : PPM_NotifyUpdateEvent
******************************************************************************/
/*!
*  \brief         Notify planner update event to PPM clients.
*
*  \param[in]     content_identifier      - content for which update has to be
*                                           notified.
*  \param[in]     event_notification_info - Update information
*
*  \return        NONE
*
******************************************************************************/
void PPM_NotifyUpdateEvent(
                        unsigned char                          *content_identifier,
                        PPM_API_UPDATE_NOTIFICATION_INFO       *event_notification_info)
{
    uint8_t l_indx = 0U;
    PPM_API_NOTIFICATION_PAYLOAD notification_payload = {0};

    PPM_DECLARE_FUNCTION(("PPM_NotifyUpdateEvent"));
    PPM_LOG_FN_ENTRY();

    for (l_indx = 0U;l_indx < PPM_MAX_CLIENTS;l_indx++)
    {
        if ((f_ppm_client_info[l_indx].in_use) &&
            (NULL != f_ppm_client_info[l_indx].notification_listener))
        {
            notification_payload.type = PPM_API_NOTIFICATION_TYPE_UPDATE;
            notification_payload.payload.update_payload.content_identifier = content_identifier;
            notification_payload.payload.update_payload.event_notification_info = event_notification_info;

            f_ppm_client_info[l_indx].notification_listener(&notification_payload);
        }
    }
    PPM_LOG_FN_EXIT(PPM_API_STATUS_OK);
}

/******************************************************************************
*  Function Name : PPM_NotifySessionEvent
******************************************************************************/
/*!
*  \brief         Notify session events to PPM clients.
*
*  \param[in]     session_payload - session event payload.
*
*  \return        NONE
*
******************************************************************************/
void PPM_NotifySessionEvent(
                        PPM_API_SESSION_STATUS_PAYLOAD         *session_payload)
{
    uint8_t l_indx = 0U;
    PPM_API_NOTIFICATION_PAYLOAD notification_payload = {0};

    PPM_DECLARE_FUNCTION(("PPM_NotifySessionEvent"));
    PPM_LOG_FN_ENTRY();

    for (l_indx = 0U;l_indx < PPM_MAX_CLIENTS;l_indx++)
    {
        if ((f_ppm_client_info[l_indx].in_use) &&
            (NULL != f_ppm_client_info[l_indx].notification_listener))
        {
            notification_payload.type = PPM_API_NOTIFICATION_TYPE_SESSION_STATUS;
            memcpy(&notification_payload.payload.session_payload, session_payload,
                   sizeof(PPM_API_SESSION_STATUS_PAYLOAD));

            f_ppm_client_info[l_indx].notification_listener(&notification_payload);
        }
    }
    PPM_LOG_FN_EXIT(PPM_API_STATUS_OK);
}

/******************************************************************************
*  Function Name : PPM_IsClientAlreadyRegistered
******************************************************************************/
/*!
*  \brief         Check if client with given name is already registered
*
*  \param[in]     client_name  - Name with which client
*
*  \return        bool - true  : If client with provided name has not registered
*                                yet
*                        false : If client with provided name is already
*                                registered
*
******************************************************************************/
static bool PPM_IsClientAlreadyRegistered(char *client_name)
{
    uint8_t l_indx = 0U;
    bool registered = false;

    PPM_DECLARE_FUNCTION(("PPM_IsClientAlreadyRegistered"));
    PPM_LOG_FN_ENTRY();

    for (l_indx = 0U; l_indx < PPM_MAX_CLIENTS; l_indx++)
    {
        if ((f_ppm_client_info[l_indx].in_use)
            && !strcmp(f_ppm_client_info[l_indx].client_name, client_name))
        {
            registered = true;
            break;
        }
    }

    PPM_LOG_RETURN(("registered == %d", registered));
    return registered;
}

