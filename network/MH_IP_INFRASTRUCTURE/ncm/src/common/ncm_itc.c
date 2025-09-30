/**
 ******************************************************************
 *
 * Copyright (c) NDS Limited 2010
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 ******************************************************************
 */


#include <systemitc_api.h>
#include <ncm.h>
#include <ncm_itc.h>
#include <ncm_common.h>

struct ncm_itc_st {
    SYSTEMITC_API_QUEUE     queue;
};

static uint32_t g_ncm_itc_use = 0U;

SYSTEM_STATUS ncm_itc_create(
    ncm_itc_t                   **itc,
    MEMMAN_API_MemoryPoolHandle *mem_pool_to_use )
{
    SYSTEM_STATUS   l_st = NCM_STATUS_FAILURE;

    NCM_LOG_FN_ENTRY("ncm_itc_create");
#ifdef NCM_DEBUG
    NCM_LOG_PARAMS((" - itc: %#x", itc));
#endif

    if (g_ncm_itc_use == 0U)
    {
        l_st = SYSTEMITC_API_Init();
        if (l_st == SYSTEMITC_OK)
        {
            g_ncm_itc_use++;
            l_st = NCM_STATUS_OK;
        }
        else
        {
            l_st = NCM_STATUS_FAILURE;
        }
    }
    else
    {
        /* If not NULL, greater than 0U (no negative value) */
        g_ncm_itc_use++;
        l_st = NCM_STATUS_OK;
    }
    NCM_LOG_INFO(("Create SYSTEMITC queue (%lu time%s).",
                g_ncm_itc_use, ((g_ncm_itc_use>1U)?"s":"") ));
    if (SYSTEM_STATUS_IS_OK(l_st))
    {
      *itc = (ncm_itc_t *)NCM_COMMON_ALLOC(sizeof(ncm_itc_t),mem_pool_to_use);
        if (!*itc)
        {
            NCM_LOG_FATAL(("ITC allocate pb"));
            l_st = NCM_STATUS_FAILURE;
        }
        else
        {
#ifdef NCM_DEBUG_MEMORY
            NCM_LOG_INFO(("Allocated ITC message (sizeof(ncm_itc_t)=%u) at address %#x.",
                    sizeof(ncm_itc_t),
                    *itc));
#endif
            l_st = SYSTEMITC_API_CreateEventQueue( &(*itc)->queue );
            if (l_st != SYSTEMITC_OK)
            {
                NCM_LOG_FATAL(("ITC event queue creation pb"));
#ifdef DEBUG
                memset(*itc, 0, sizeof(**itc));
#endif
                NCM_COMMON_FREE(*itc,mem_pool_to_use);
                *itc = NULL;
                l_st = NCM_STATUS_FAILURE;
            }
            else
            {
                NCM_LOG_INFO(("Returned NCM ITC handle: %#x", *itc));
                l_st = NCM_STATUS_OK;
            }
        }
        if (!SYSTEM_STATUS_IS_OK(l_st))
        {
            /* g_ncm_itc_use can not be 0U */
            if (g_ncm_itc_use == 1U)
            {
                l_st = SYSTEMITC_API_Term();
                if (l_st != SYSTEMITC_OK)
                {
                    l_st = NCM_STATUS_FAILURE;
                }
                else
                {
                    l_st = NCM_STATUS_FAILURE;
                }
                g_ncm_itc_use = 0U;
            }
            else
            {
                g_ncm_itc_use--;
            }
        }
    }
#if 0
    else
    {
        /* Do nothing */
    }
#endif
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS ncm_itc_send_size(
    const ncm_itc_t       * itc,
    const ncm_itc_msg_t   * msg,
    uint32_t                msgSize)
{
    SYSTEM_STATUS   l_st;
    NCM_LOG_FN_ENTRY("ncm_itc_send_size");
#ifdef NCM_DEBUG
    NCM_LOG_PARAMS((" - itc: %#x, msg: %#x, msgSize: %u", itc, msg, msgSize));
    if (sizeof(*msg)>500U)
    {
        NCM_LOG_FATAL(("######## SMA : PACKET TOO BIG : %u #############", sizeof(*msg)));
    }
#endif

    l_st = SYSTEMITC_API_PostEvent(
                &(itc->queue),
                1U,
                msg,
                msgSize);
    if (SYSTEM_STATUS_IS_OK(l_st))
    {
        l_st = NCM_STATUS_OK;
    }
    else
    {
        NCM_LOG_ERROR(("SYSTEMITC_API_PostEvent failed: %#lx.",
                    l_st));
        l_st = NCM_STATUS_FAILURE;
    }
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS ncm_itc_send(
    const ncm_itc_t       * itc,
    const ncm_itc_msg_t   * msg )
{
    SYSTEM_STATUS   l_st;
    NCM_LOG_FN_ENTRY("ncm_itc_send");

    l_st = ncm_itc_send_size(itc, msg, sizeof(*msg));

    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}

SYSTEM_STATUS ncm_itc_receive_less_than_size(
    ncm_itc_t     * itc,
    ncm_itc_msg_t * msg,
    uint32_t        msgSize,
    int32_t         timeout)
{
    SYSTEM_STATUS   l_st;
    uint32_t        l_evt;
    uint32_t        l_size;
    NCM_LOG_FN_ENTRY("ncm_itc_receive_less_than_size");
#ifdef NCM_DEBUG
    NCM_LOG_PARAMS((" - itc: %#x, msg: %#x, msgSize: %u, timeout:%li", itc, msg, msgSize, timeout));
#endif

    l_st = SYSTEMITC_API_PendEvent(
                &(itc->queue), timeout );

    if (l_st == SYSTEMITC_TIMEOUT)
    {
        msg->type = ITC_NO_MESSAGE;
        l_st = NCM_STATUS_OK;
    }
    else if (l_st != SYSTEMITC_OK)
    {
        l_st = NCM_STATUS_FAILURE;
    }
    else
    {
        l_size = msgSize;
        l_st = SYSTEMITC_API_ReadEvent(
                &(itc->queue),
                &l_evt,
                (void *)msg,
                &l_size );
        if ( l_st != SYSTEMITC_OK )
        {
            NCM_LOG_ERROR(("fail do receive  (%u bytes): %#x",
                    msgSize, l_st));
            l_st = NCM_STATUS_FAILURE;
        }
        else
        {

	     NCM_LOG_INFO(("Read %u bytes",l_size));
            l_st = NCM_STATUS_OK;
        }
    }
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS ncm_itc_receive_size(
    ncm_itc_t     * itc,
    ncm_itc_msg_t * msg,
    uint32_t        msgSize,
    int32_t         timeout)
{
    SYSTEM_STATUS   l_st;
    uint32_t        l_evt;
    uint32_t        l_size;
    NCM_LOG_FN_ENTRY("ncm_itc_receive_size");
#ifdef NCM_DEBUG
    NCM_LOG_PARAMS((" - itc: %#x, msg: %#x, msgSize: %u, timeout:%li", itc, msg, msgSize, timeout));
#endif

    l_st = SYSTEMITC_API_PendEvent(
                &(itc->queue), timeout );

    if (l_st == SYSTEMITC_TIMEOUT)
    {
        msg->type = ITC_NO_MESSAGE;
        l_st = NCM_STATUS_OK;
    }
    else if (l_st != SYSTEMITC_OK)
    {
        l_st = NCM_STATUS_FAILURE;
    }
    else
    {
        l_size = msgSize;
        l_st = SYSTEMITC_API_ReadEvent(
                &(itc->queue),
                &l_evt,
                (void *)msg,
                &l_size );
        if ( (l_st != SYSTEMITC_OK) || (l_size != msgSize) )
        {
            NCM_LOG_ERROR(("Not enough data received (%u bytes instead of %u bytes): %#x",
                    l_size, msgSize, l_st));
            l_st = NCM_STATUS_FAILURE;
        }
        else
        {
            l_st = NCM_STATUS_OK;
        }
    }
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS ncm_itc_receive(
    ncm_itc_t     * itc,
    ncm_itc_msg_t * msg,
    int32_t         timeout )
{
    SYSTEM_STATUS   l_st;
    NCM_LOG_FN_ENTRY("ncm_itc_receive");

    l_st = ncm_itc_receive_size(itc, msg, sizeof(*msg), timeout);

    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS ncm_itc_destroy(
			      ncm_itc_t       *itc,
                              MEMMAN_API_MemoryPoolHandle *mem_pool_to_use )
{
    SYSTEM_STATUS   l_st;

    NCM_LOG_FN_ENTRY("ncm_itc_destroy");
    NCM_LOG_PARAMS((" - itc: %#x", itc));

    l_st = SYSTEMITC_API_DeleteEventQueue( &(itc->queue) );
    if (l_st != SYSTEMITC_OK)
    {
        NCM_LOG_ERROR(("Failed to destroy the ITC event queue: %#lx.",
                    l_st));
        l_st = NCM_STATUS_FAILURE;
    }
    else
    {
#ifdef DEBUG
        memset(itc, 0, sizeof(*itc));
#endif
        NCM_COMMON_FREE(itc,mem_pool_to_use);
        if (g_ncm_itc_use == 1U)
        {
            l_st = SYSTEMITC_API_Term();
            if (l_st == SYSTEMITC_OK)
            {
                l_st = NCM_STATUS_OK;
                g_ncm_itc_use = 0U;
            }
            else
            {
                NCM_LOG_ERROR(("Failed to terminate the ITC API: %#lx.",
                        l_st));
                l_st = NCM_STATUS_FAILURE;
            }
        }
        else
        {
            g_ncm_itc_use--;
        }
        NCM_LOG_INFO(("Destroy SYSTEMITC queue (%lu left).",
                    g_ncm_itc_use));
    }
    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}

SYSTEM_STATUS ncm_itc_get_read_fd( const ncm_itc_t *itc, int *fd )
{
	SYSTEM_STATUS l_status = NCM_STATUS_OK;
    DIAG_DECLARE_FUNCTION("ncm_itc_get_read_fd");
#ifdef NCM_DEBUG
    NCM_LOG_PARAMS((" - itc: %#x, fd: %#x", itc, fd));
#endif

    NCM_COMMON_ASSERT(itc != NULL);
    NCM_COMMON_ASSERT(fd != NULL);

	l_status = SYSTEMITC_API_GetFileDescriptor(&(itc->queue), fd);
	if(l_status != SYSTEMITC_OK)
	{
        NCM_LOG_ERROR(("SYSTEMITC_API_GetFileDescriptor fails and returns: %#x",
                    l_status));
        *fd = -1;
		return NCM_STATUS_FAILURE;
	}
#ifdef NCM_DEBUG
    NCM_LOG_INFO(("Returned fd: %li.", *fd));
#endif
	return NCM_STATUS_OK;
}

#if 0
/* ADE : this function can be recycled for use with a scheduler */
void ncm_itc_process_msg_cb(ncm_scheduler_handle_t *sched_hdl, void *user_ctx, int32_t fd)
{

	ncm_itc_msg_t *l_msg;
	SYSTEM_STATUS l_status;


    NCM_LOG_FN_ENTRY("ncm_server_scheduler_process_itc_msg");

	l_status = SYSTEMITC_API_ReadEvent(
			&(itc->queue),
			&l_evt,
			(void *)msg,
			&l_size );
	if ( (l_status != SYSTEMITC_OK) || (l_size != sizeof(*msg)) )
	{
		NCM_LOG_ERROR(("not enough data received"));
		l_status = NCM_STATUS_FAILURE;
	}
	else
	{
		/* call the proper callbacks following type */

		switch(l_msg.type)
		{
			case ITC_FD_TO_MONITOR_ADD:
			{
				scheduler_add_fd_to_monitor_cb( sched_hdl, &l_msg.data.fd_to_monitor);
				break;
			}
			case ITC_FD_TO_MONITOR_DEL:
			{
				scheduler_del_fd_to_monitor_cb( sched_hdl, &l_msg.data.fd_to_monitor);

				break;
			}

			case ITC_TIMEOUT_ADD:
			{
				scheduler_add_timeout_cb(sched_hdl, &l_msg.data.timeout);

				break;
			}
			case ITC_TIMEOUT_DEL:
			{

				scheduler_del_timeout_cb(sched_hdl, &l_msg.data.timeout);
				break;
			}

			/* a voir avec Sylvain ... */
			case ITC_RUN_LEVEL_REQUEST:
			{
				NCM_LOG_INFO(("received msg ITC_RUN_LEVEL_REQUEST" ));
				l_continue = ncm_server_main_sysinit_run_level_request(l_msg.data.msg_rlr.req,
									l_msg.data.msg_rlr.hdl);
				break;
			}
			case ITC_IPC_MSG_RECEIVED:
			{
				NCM_LOG_INFO(("received msg ITC_IPC_MSG_RECEIVED"));
				if (S_NCM_SERVER->NCMIsActive)
				{
					l_timeout = ncm_server_main_treat_ipc(
									l_msg.data.msg_ipc,
									l_timeout);
				}
				else
				{
					NCM_LOG_WARN(("Receive IPC message whereas NCM is not active."));
				}
				break;
			}
			case ITC_NO_MESSAGE:
			{
				break;
			}
			case ITC_DYN_PROT_REGISTER:
			{
				NCM_LOG_INFO(("received ITC_DYN_PROT_REGISTER"));
				switch (l_msg.data.msg_dyn_prot.dyn_prot_reg->type)
				{
					case NCM_DYNAMIC_PROTOCOL_PPP:
					{
						(void)ncm_server_ppp_register(
							   (NCM_PPP_Registration_t *)(void *)
							   (l_msg.data.msg_dyn_prot.dyn_prot_reg));
						break;
					}
					case NCM_DYNAMIC_PROTOCOL_DHCP:
					{
						(void)ncm_server_dhcp_register(
							   (NCM_DHCP_Registration_t *)(void *)
							   (l_msg.data.msg_dyn_prot.dyn_prot_reg));
						break;
					}
					case NCM_DYNAMIC_PROTOCOL_UNDEF:
					case NCM_DYNAMIC_PROTOCOL_LASTVALUE:
					default:
					{
						NCM_LOG_ERROR(("UNKNOWN Dynamic Protocol during registration."));
						break;
					}
				}
				break;
			}
			case ITC_DHCP_CALLBACK:
			{
				NCM_LOG_INFO(("received ITC_DHCP_CALLBACK on \"%s\".",
							l_msg.data.dhcp_callback.interface));
				/*
				 * If apply in progress, forward this message to NCM_SERVER_APPLY
				 * to inform that DHCP has finished.
				 */
				if (S_NCM_SERVER->ApplyThr != NULL)
				{
					l_status = ncm_server_thread_send(
									S_NCM_SERVER->ApplyThr,
									&l_msg);
#ifndef DIAG_RELEASE
					if (!SYSTEM_STATUS_IS_OK(l_status))
					{
						NCM_LOG_ERROR(("Failed to send the ITC_DHCP_CALLBACK during apply: %#lx.",
									l_status));
					}
#endif /* !DIAG_RELEASE */
				}

				ncm_server_main_dhcp_callback(
						l_msg.data.dhcp_callback.interface,
						l_msg.data.dhcp_callback.rtn_status,
						l_msg.data.dhcp_callback.dhcp_flags,
						l_msg.data.dhcp_callback.dhcp_changes);
				break;
			}
			case ITC_PPPD_CALLBACK:
			{
				NCM_LOG_INFO(("received ITC_PPPD_CALLBACK on \"%s\".",
							l_msg.data.pppd_callback.interface));

				ncm_server_main_ppp_callback(
						l_msg.data.pppd_callback.interface,
						l_msg.data.pppd_callback.rtn_status);

				/* If apply in progress, forward this message to NCM_SERVER_APPLY */
				/* If PPPD succeeds, send the event LINK-LOCAL_SET */
				/*
				 * If PPPD succeeds and option DEFAULT_ROUTE and DNS are requested,
				 * send the event GLOBAL_SET.
				 */
				if (S_NCM_SERVER->ApplyThr != NULL)
				{
					l_status = ncm_server_thread_send(
									S_NCM_SERVER->ApplyThr,
									&l_msg);
#ifndef DIAG_RELEASE
					if (!SYSTEM_STATUS_IS_OK(l_status))
					{
						NCM_LOG_ERROR(("Failed to send the ITC_PPPD_CALLBACK during apply: %#lx.",
									l_status));
					}
#endif /* !DIAG_RELEASE */
				}

				break;
			}
			case ITC_APPLY_DONE:
			{
				NCM_LOG_INFO(("received ITC_APPLY_DONE of %s st:%#lx.",
							NCM_COMMON_TRANSLATE_CONF_TO_STRING(((ncm_server_network_conf*)l_msg.data.apply_done.conf_applied)->ConfName),
							l_msg.data.apply_done.rtn_status));
				ncm_server_main_apply_done(
						(ncm_server_network_conf*)l_msg.data.apply_done.conf_applied,
						l_msg.data.apply_done.rtn_status,
						&l_timeout);
				break;
			}
			case ITC_PRE_SHUTDOWN:
			{
				NCM_LOG_INFO(("received ITC_PRE_SHUTDOWN with sem_t: %#lx",
							l_msg.data.pre_shutdown.sem));
				ncm_server_main_pre_shutdown(l_msg.data.pre_shutdown.sem);
				break;
			}
			default:
			{
				NCM_LOG_INFO(("received unknown ITC msg type: %#lx",
							l_msg.type));
				/* break; */
			}
		}

	}

}
#endif
