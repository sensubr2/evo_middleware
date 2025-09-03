
/*****************************************************************************
*  Copyright (c) 2011       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name                : Evolution
*  Task/Module Name            : RFB Server
*  File Name                   : rfb_client.c
*  Author                      : Karthik S & Sivakumar A
*  Originated                  : 16/09/2011
*
*  Description                 : Function definitions needed for RFB
*                             Client-Server communication
*
******************************************************************************/
#include "system_common.h"
#include "systemitc_api.h"
#include "systemconfig_common.h"
#include "systemutil_thread.h"
#include "systemconfig.h"
#include "memman.h"
#include "memman_api.h"
#include "semaphore.h"

#include "rfb_if.h"
#include "rfb_common.h"
#include "rfb_interface.h"
#include "rfb_fb.h"
#include "rfb_config.h"
#include "rfb_debug.h"
#include "rfb_client.h"
#include "rfb_server.h"

/* Global variable for storing the RFB server information */
extern RFB_ServerInfo g_rfb_server_data;

/* Display the session list for free or active sessions - used for debugging alone */
void rfb_display_session_list(RFB_SessionList *session_list,const char *caption_str)
{
    char t_str[100];
    uint32_t buf_len = 0;
    RFB_SessionList *session = session_list;
    uint32_t i=0;
    RFB_INT_ENTRY_MSG("Session : %p\n",session_list);
    
    RFB_DBG_LOW_MSG("******** %s **********\n",caption_str);
    
    while (session)
    {
        buf_len = 0;
        RFB_DBG_LOW_MSG("------------------------------------------\n");
        RFB_DBG_LOW_MSG("Session : %p\n",session);
        RFB_DBG_LOW_MSG("Next : %p\n",session->next_session);
        RFB_DBG_LOW_MSG("Prev : %p\n",session->prev_session);
        RFB_DBG_LOW_MSG("client_sock_fd : %d\n",session->session.client_sock_fd);
        RFB_DBG_LOW_MSG("session_id_info.session_id :%u\n",session->session.session_id_info.session_id);
        RFB_DBG_LOW_MSG("session_id_info.ip_family : %u\n",session->session.session_id_info.ip_family);
        for (i=0;i<16;i++)
        {
            buf_len += sprintf(t_str+buf_len,"%3u.",(uint32_t)session->session.session_id_info.ip_address.ipv6_address[i]);
        }
        
        RFB_DBG_LOW_MSG("IP Addr : %s\n",t_str);
        RFB_DBG_LOW_MSG("Protocol : %u.%u\n",session->session.protocol.major_nb,
                        session->session.protocol.minor_nb);

        RFB_DBG_LOW_MSG("client_cut_text length : %u\n",session->session.client_cut_text.msg_len);
        session = session->next_session;
        RFB_DBG_LOW_MSG("^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^\n");
    }
    
    RFB_INT_EXIT_MSG("Session : %p\n",session_list);
}

/* Reset all the active sessions and the lists*/
void rfb_setup_session(void)
{
    RFB_SessionList *free_session = g_rfb_server_data.allocated_session_list;
    RFB_SessionList *temp_session = NULL;
    uint32_t i=0;
    
    /* Reset All the sessions */
    memset (free_session, 0, sizeof (RFB_SessionList) * g_rfb_server_data.max_nb_session);
    free_session->prev_session =  NULL;
    
    for (i=0;i<g_rfb_server_data.max_nb_session-1;i++)
    {
        free_session->next_session = free_session + 1;
        temp_session = free_session;
        free_session = free_session->next_session;
        free_session->prev_session = temp_session;
    }
    free_session->next_session = NULL;
    g_rfb_server_data.session_info = NULL;
    g_rfb_server_data.free_session_list = g_rfb_server_data.allocated_session_list;

    RFB_DUMP_SESSION_LIST ("After Sessions Setup");
}

/* get the memory for a session */
RFB_SessionList *rfb_allocate_session (void)
{
    RFB_SessionList *free_session = g_rfb_server_data.free_session_list;
    RFB_SessionList *new_session = NULL;

    RFB_INT_ENTRY_MSG("\n");
    
    RFB_DUMP_SESSION_LIST ("Before Allocate");
    
    if (free_session == NULL)
    {
        RFB_FATAL_MSG("No free session available\n");
    }
    else
    {
        g_rfb_server_data.free_session_list = free_session->next_session;
        
        if (NULL != g_rfb_server_data.free_session_list)
        {
            g_rfb_server_data.free_session_list->prev_session = NULL;
        }
        
        free_session->next_session = g_rfb_server_data.session_info;
        if (g_rfb_server_data.session_info != NULL)
        {
            g_rfb_server_data.session_info->prev_session = free_session;
        }
        g_rfb_server_data.session_info = free_session;
        
        new_session = free_session;
    }

    RFB_DUMP_SESSION_LIST ("After Allocating");
    
    RFB_INT_EXIT_MSG("\n");
    
    return new_session;
}


/* Frees up the session and adds it to the Free list */
void rfb_free_session (RFB_SessionList *session)
{
    RFB_SessionList *temp_session = NULL;
    
    RFB_INT_ENTRY_MSG("Session : %p\n",session);

    RFB_DUMP_SESSION_LIST ("Before Freeing");
    
    if (session->prev_session != NULL)
    {
        session->prev_session->next_session = session->next_session;
    }
    
    if (session->next_session != NULL)
    {
        session->next_session->prev_session = session->prev_session;
    }
    
    temp_session  = session->next_session;
   
    session->next_session = g_rfb_server_data.free_session_list;
    session->prev_session = NULL;
    if (NULL != g_rfb_server_data.free_session_list)
    {
        g_rfb_server_data.free_session_list->prev_session = session;
    }
    g_rfb_server_data.free_session_list = session;

    
    memset (&session->session,0, sizeof (RFB_SessionInfo));
    


    if ( g_rfb_server_data.session_info == session )
    {
       g_rfb_server_data.session_info = temp_session;
    }
    
    RFB_DUMP_SESSION_LIST ("After Freeing");
    RFB_INT_EXIT_MSG("\n");
}

/* 1. Handle and accepts Incoming Client connections 
   2. Performs the RFB Handshaking and initialisation sequences
*/
SYSTEM_STATUS  rfb_handle_client_connection(void)
{       
    struct sockaddr_in client_addr = {0};
    uint32_t        client_addr_len= sizeof (struct sockaddr);
    int32_t         client_sock_fd = -1;
    RFB_SessionList *client_session = NULL;
    char            hs_buffer[16] = {0}; /* handshaking buffer - shall be 12 bytes */
    char            error_string[30];
    static uint32_t client_identifier = 0x00;
    int32_t         poll_val = 0;
    uint32_t        error_status = FALSE;
    uint8_t         rfb_protocol;
    uint32_t        rfb_security_type[2];
    uint8_t         rfb_security_type_u8[2];
    uint8_t          client_security_type = 0;
    uint32_t        error_str_len;
    uint32_t        init_status;
    RFB_IF_SessionID session_id;
    uint8_t          shared_flag;
    RFB_Init_Message rfb_init_msg = {0};
    SYSTEM_STATUS rfb_status = RFB_IF_STATUS_OK;
    struct pollfd client_pollfds;

    RFB_INT_ENTRY_MSG("\n");
    
    do
    {
        client_sock_fd = accept(g_rfb_server_data.server_soc_fd,&client_addr,&client_addr_len);
        if (client_sock_fd < 0)
        {
            RFB_FATAL_MSG("error on accept(), errno : %d, strerr : %s\n",errno,strerror(errno));
            rfb_status = RFB_IF_STATUS_NOT_OK;
            break;
        }
        
        RFB_DBG_HIGH_MSG("Client connection accepted , fd : %d\n",client_sock_fd);
        client_session = rfb_allocate_session ();
        
        if (NULL == client_session)
        {
            RFB_FATAL_MSG("error on accept(), errno : %d, strerr : %s\n",errno,strerror(errno));
            rfb_status = RFB_IF_RESOURCE_ERROR;
            break;
        }

        client_session->session.client_sock_fd = client_sock_fd; /* Socket fd returned by accept () for a each new session */
        client_session->session.session_id_info.session_id = client_identifier;

        if (AF_INET == client_addr.sin_family)
        {
            client_session->session.session_id_info.ip_family = RFB_IP_FAMILY_IPV4;
            memmove(client_session->session.session_id_info.ip_address.ipv4_address,&client_addr.sin_addr,sizeof (struct in_addr));
        }
        else
        {
            /* TBD - for IPV6 */
        }
    }while(0);
    
    if (RFB_IF_STATUS_OK != rfb_status)
    {
        if (client_sock_fd > 0)
        {
            RFB_DBG_HIGH_MSG("Closing client socket , fd : %d\n",client_sock_fd);
            if (RFB_CLOSE(client_sock_fd) < 0)
            {
                RFB_FATAL_MSG("Failed while closing client socket, errno : %d, strerr : %s\n",errno,strerror(errno));
            }
        }
        return rfb_status;
    }
    
    /* start handshaking with client */    
    sprintf(hs_buffer,"RFB %03u.%03u\n",g_rfb_server_data.server_protocol.major_nb,
                                        g_rfb_server_data.server_protocol.minor_nb);
    
    RFB_DBG_LOW_MSG("Writing 12 bytes to client: *%s*\n",hs_buffer);
    /* length of the protocol version message is 12 bytes */
    if (write(client_sock_fd,hs_buffer,12) < 12)
    {
        RFB_ERROR_MSG("write failed while sending RFB version\n"); 
        error_status = TRUE;
    }
    do
    {
        client_pollfds.fd = client_sock_fd;
        client_pollfds.events = POLLIN | POLLERR | POLLHUP | POLLPRI;
        client_pollfds.revents = 0;
    
    
        poll_val = poll(&client_pollfds,1, RFB_RFB_PROTOCOL_TIMEOUT);
        
        if (poll_val > 0)
        {
            RFB_DBG_LOW_MSG("Client Event received : %#x (%x-POLLIN,%x-POLLERR,%x-POLLHUP,%x-POLLPRI)\n",
                            client_pollfds.revents,POLLIN ,POLLERR ,POLLHUP ,POLLPRI); 
                            
            client_pollfds.revents = 0;
            if (read (client_sock_fd,hs_buffer,12) < 12)
            {
                /* read failed */
                RFB_ERROR_MSG("Read failed after sending RFB version\n");
                error_status = TRUE;
                break;
            }
            else
            {
                RFB_DBG_LOW_MSG("Read 12 bytes %s Now checking the pattern\n",hs_buffer);
                if (sscanf(hs_buffer,"RFB %03u.%03u\n",&client_session->session.protocol.major_nb,
                                                   &client_session->session.protocol.minor_nb) != 2)
                {
                    RFB_DBG_HIGH_MSG("RFB pattern mismatch\n");
                    error_status = TRUE;
                    break;
                }
                else
                {
                    RFB_DBG_HIGH_MSG("RFB pattern match found, Version %d.%d\n",
                                        client_session->session.protocol.major_nb,
                                        client_session->session.protocol.minor_nb);

                    if ((client_session->session.protocol.major_nb == 3) && 
                        (client_session->session.protocol.minor_nb <= 5))
                    {
                        rfb_protocol = RFB_PROTOCOL_3_3;
                        rfb_security_type[0] = rfb_host_nwbyteorder_conv32(RFB_IF_AUTHENTICATION_NONE); /* g_rfb_server_data.rfb_auth shall be used in future */
                        
                        RFB_DBG_LOW_MSG("Version 3.3, Sending the recomended authentication\n");
                        /* for RFB 3.3 , the security type shall be fixed by server */
                        write (client_sock_fd,rfb_security_type,sizeof (uint32_t));
                        
                    }
                    else if ((client_session->session.protocol.major_nb == 3) && 
                            (client_session->session.protocol.minor_nb > 5))
                    {
                        rfb_protocol = RFB_PROTOCOL_3_7;                        
                        if (client_session->session.protocol.minor_nb == 8)
                        {
                            RFB_DBG_LOW_MSG("Version = 3.8\n");
                            rfb_protocol = RFB_PROTOCOL_3_8;
                        }

                        RFB_DBG_LOW_MSG("Version >= 3.7, Sending the list of recomended authentication\n");
                        
                        rfb_security_type_u8[0] = (uint8_t)1;
                        rfb_security_type_u8[1] = (uint8_t)RFB_IF_AUTHENTICATION_NONE; /* g_rfb_server_data.rfb_auth shall be used in future */
                        /* for RFB 3.3 , the security type shall be fixed by server */
                        if (write (client_sock_fd,rfb_security_type_u8,2) != 2)
                        {
                            RFB_ERROR_MSG("Unable to write security type\n");
                            error_status = TRUE;
                            break;
                        }

                        if( poll(&client_pollfds,1, RFB_RFB_PROTOCOL_TIMEOUT) > 0)
                        {

                            RFB_DBG_LOW_MSG("Client Event : %#x (%x-POLLIN,%x-POLLERR,%x-POLLHUP,%x-POLLPRI)",
                                client_pollfds.revents,POLLIN ,POLLERR ,POLLHUP ,POLLPRI); 
                            client_pollfds.revents = 0;
                            
                            RFB_DBG_LOW_MSG("Version >=3.7 Reading the security type from client\n");
                            if (read(client_sock_fd,&client_security_type,1) == 1)
                            {
                                RFB_DBG_LOW_MSG("Client selected Authentication : %u \n",client_security_type);
                                if (client_security_type != rfb_security_type_u8[1])
                                {
                                    RFB_DBG_HIGH_MSG("mismatch in client-server Authentication\n");
                                    error_status = TRUE;
                                }
                                else
                                {
                                    /* Send the security result */
                                    init_status = rfb_host_nwbyteorder_conv32(error_status);
                                    
                                    RFB_DBG_LOW_MSG("Writting security result %u\n",init_status);
                                    if (write (client_sock_fd,&init_status,sizeof (init_status)) != sizeof (init_status))
                                    {
                                        RFB_DBG_HIGH_MSG("Writting security result %u failed\n",init_status);
                                        error_status = TRUE;
                                    }
                                    else
                                    {
                                        RFB_DBG_LOW_MSG("Wait for client init\n");
                                        /* read client init */
                                        if( (poll(&client_pollfds,1, RFB_RFB_PROTOCOL_TIMEOUT) <= 0) ||
                                            (read (client_sock_fd,&shared_flag,1) != 1))
                                        {
                                            RFB_DBG_LOW_MSG("Client Event : %#x (%x-POLLIN,%x-POLLERR,%x-POLLHUP,%x-POLLPRI)\n",
                                                client_pollfds.revents,POLLIN ,POLLERR ,POLLHUP ,POLLPRI); 
                                            client_pollfds.revents = 0;
                                            RFB_DBG_LOW_MSG("No response received for client-init\n");
                                            error_status = TRUE;
                                            break;
                                        }
                                        else
                                        {
                                            RFB_DBG_LOW_MSG("Client Event : %#x (%x-POLLIN,%x-POLLERR,%x-POLLHUP,%x-POLLPRI)\n",
                                                            client_pollfds.revents,POLLIN ,POLLERR ,POLLHUP ,POLLPRI); 
                                            client_pollfds.revents = 0;
                                            
                                            RFB_DBG_HIGH_MSG("shared_flag sent by client init is %d\n",shared_flag);

                                            /* server init */
                                            rfb_init_msg.framebuffer_width = rfb_host_nwbyteorder_conv16(g_rfb_server_data.screen.screen_rect.width);
                                            rfb_init_msg.framebuffer_height = rfb_host_nwbyteorder_conv16(g_rfb_server_data.screen.screen_rect.height);
                                            
                                            /* TBD - Check the strlen to be within bounds */
                                            rfb_init_msg.name_length = rfb_host_nwbyteorder_conv32(strlen(g_rfb_server_data.server_name));
                                            strcpy(rfb_init_msg.name_string,g_rfb_server_data.server_name);

                                            rfb_init_msg.server_pixel_format.bits_per_pixel = g_rfb_server_data.screen.pixel_fmt.bits_per_pixel;
                                            rfb_init_msg.server_pixel_format.depth = g_rfb_server_data.screen.pixel_fmt.depth;
                                            rfb_init_msg.server_pixel_format.big_endian_flag = g_rfb_server_data.screen.pixel_fmt.big_endian_flag; 
                                            rfb_init_msg.server_pixel_format.true_color_flag = g_rfb_server_data.screen.pixel_fmt.true_color_flag;
                                            rfb_init_msg.server_pixel_format.red_max = rfb_host_nwbyteorder_conv16(g_rfb_server_data.screen.pixel_fmt.red_max);
                                            rfb_init_msg.server_pixel_format.green_max = rfb_host_nwbyteorder_conv16(g_rfb_server_data.screen.pixel_fmt.green_max);
                                            rfb_init_msg.server_pixel_format.blue_max = rfb_host_nwbyteorder_conv16(g_rfb_server_data.screen.pixel_fmt.blue_max);
                                            rfb_init_msg.server_pixel_format.red_shift = g_rfb_server_data.screen.pixel_fmt.red_shift;
                                            rfb_init_msg.server_pixel_format.green_shift = g_rfb_server_data.screen.pixel_fmt.green_shift;
                                            rfb_init_msg.server_pixel_format.blue_shift = g_rfb_server_data.screen.pixel_fmt.blue_shift;
                                            
                                            RFB_DBG_LOW_MSG("Server Name : %s Len : %#x (Endian aware)\n",rfb_init_msg.name_string,rfb_init_msg.name_length);
                                            RFB_DBG_LOW_MSG("Frame buffer (Endian aware) : Height = %#x Width = %#x\n",
                                                            rfb_init_msg.framebuffer_height,rfb_init_msg.framebuffer_width);
                                            RFB_DUMP_PIXEL_FORMAT(rfb_init_msg.server_pixel_format);
                                            RFB_DBG_LOW_MSG("Sending server init\n");
                                            
                                            if (write(client_sock_fd,&rfb_init_msg,sizeof (rfb_init_msg)- sizeof(g_rfb_server_data.server_name)+strlen(g_rfb_server_data.server_name)) != sizeof (rfb_init_msg)- sizeof(g_rfb_server_data.server_name)+strlen(g_rfb_server_data.server_name))
                                            {
                                                RFB_DBG_HIGH_MSG("Server init failed\n");
                                                error_status = TRUE;
                                                break;
                                            }
                                        }
                                    }
                                }
                            }
                            else
                            {
                                RFB_ERROR_MSG("Unable to read rfb_security_type\n");
                                error_status = TRUE;
                            }
                            
                        }
                        else
                        {
                            RFB_ERROR_MSG("No response after writing security type\n");
                            error_status = TRUE;
                        }
                        
                        if (error_status == TRUE)
                        {
                            init_status = rfb_host_nwbyteorder_conv32(error_status);
                            RFB_ERROR_MSG("Sending the error status\n");
                            if (write (client_sock_fd,&init_status,sizeof (init_status)) != sizeof (init_status))
                            {
                                RFB_ERROR_MSG("Failed to write the error status\n");
                                error_status = TRUE;
                            }
                            
                            if (rfb_protocol == RFB_PROTOCOL_3_8)
                            {
                                RFB_ERROR_MSG("Sending the reason for closing the connection\n");
                                strcpy(error_string,"protocol mismatch\n");
                                error_str_len = strlen(error_string);
                                error_str_len = rfb_host_nwbyteorder_conv32(error_str_len);
                                write(client_sock_fd,&error_str_len,sizeof (error_str_len));
                                write(client_sock_fd,error_string,strlen(error_string));
                            }
                            
                            
                        }
                        else
                        {
                                if (g_rfb_server_data.connection_timeout != -1U)
                                {
    
                                    client_session->session.wakeup_time = rfb_gettime_in_sec  ();
    
                                    client_session->session.wakeup_time += g_rfb_server_data.connection_timeout;

                                }
                                g_rfb_server_data.num_clients++;
                                    
                                if (g_rfb_server_data.num_clients==1)
                                {
                                    register_gfx_callback(1);
                                }
                                rfb_handle_fb_update_request( 0);

                                RFB_DBG_HIGH_MSG("Connection suceeded\n");
                        }
                    }
                    
                }
            }
        }
        else 
        {
            if (poll_val == 0) /* timeout happened */
            {
                RFB_ERROR_MSG("Timeout occured after sending RFB version\n");
                error_status = TRUE;
                break;
            }
            else 
            {
                RFB_ERROR_MSG("Poll failed after sending RFB version\n");
                error_status = TRUE;
                break;
            }
        }
    }while (0);
    if (error_status == TRUE)
    {
    
        RFB_DBG_HIGH_MSG("Closing the client socket\n");
        if (RFB_CLOSE (client_sock_fd) < 0)
        {
            RFB_FATAL_MSG("Closing client socket failed errno:%d\n",errno);
        }
        client_sock_fd = -1;
        rfb_free_session (client_session);
    }
    else
    {
        RFB_DBG_HIGH_MSG("Moved to Connected state\n");
        
        g_rfb_server_data.server_state = RFB_IF_SERVER_CONNECTED;
        client_identifier++; /* What happens on a wrap around needs to be handled */
        
        /* Notify the client connectivity to the consumers */
        if (g_rfb_server_data.session_start_fn)
        {
            RFB_DBG_HIGH_MSG("Notifying the subscribers about client connection\n");
            session_id = client_session->session.session_id_info;
            g_rfb_server_data.session_start_fn(&session_id);
        }

    }
    RFB_INT_EXIT_MSG("rfb_status : %s\n",(TRUE == error_status)?"Failed":"Success");
    return error_status;
}


/* 1. Handle the various request from the clients
   2. Receiving an invalid command causes the discontinuation of the clients */
SYSTEM_STATUS rfb_handle_client_request(int32_t client_fd)
{
    
    RFB_SessionList *client_list = g_rfb_server_data.session_info;
    uint8_t message_type = 0;
    RFB_ClientCmds client_cmds = {.pixel_fmt_cmd={0}};
    uint32_t  communication_error = FALSE;
    RFB_IF_KeyEvents key_event = {0};
    int32_t rv = 0;
    uint32_t i=0;
    char t_buf[100];
    SYSTEM_STATUS rfb_status = RFB_IF_STATUS_OK;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_OK;

   
    /* Identify the session */
    while(client_list != NULL && client_list->session.client_sock_fd != client_fd)
    {
        client_list = client_list->next_session;
    }
    if (client_list == NULL)
    {
        RFB_ERROR_MSG("Unable to find the client socket ... Serious error\n");
        return RFB_IF_STATUS_NOT_OK;
    }
    
    do
    {
        if (g_rfb_server_data.connection_timeout != -1U)
        {
           client_list->session.wakeup_time = rfb_gettime_in_sec  ();
           client_list->session.wakeup_time += g_rfb_server_data.connection_timeout;
        }        
        if (read(client_list->session.client_sock_fd,&message_type,1) != 1)
        {
            RFB_FATAL_MSG("Read failed. May be server is closed by client\n");
            communication_error = TRUE;
            break;
        }
        else
        {
            //RFB_DBG_HIGH_MSG("Event Received : %u\n",message_type);
            switch (message_type)
            {
                case RFB_CLIENTCUTTEXT_CMD: /* 6 */
                    RFB_DBG_HIGH_MSG("RFB_CLIENTCUTTEXT_CMD\n");
                    /*TBD - client_list->client_cut_text.msg*/
                    rv = read (client_list->session.client_sock_fd, 
                             &client_cmds.client_cut_text_cmd.padding[0], 
                             sizeof (client_cmds.client_cut_text_cmd) - 1);
                    if (rv > 0)
                    {
                        if (client_list->session.client_cut_text.msg != NULL)
                        {
                            sys_status = MEMMAN_API_FreeStaticP ( g_rfb_server_data.rfb_mem_pool, client_list->session.client_cut_text.msg );

                            if ( MEMMAN_API_STATUS_OK !=  sys_status )
                            {
                                RFB_FATAL_MSG("MEMMAN_API_FreeStaticP failed for client_list->client_cut_text.msg, ErrorCode : %#x\n",sys_status);        
                                rfb_status = RFB_IF_STATUS_NOT_OK;
                            }
                            client_list->session.client_cut_text.msg = NULL;
                            client_list->session.client_cut_text.msg_len =0;
                        }
                        client_list->session.client_cut_text.msg_len = rfb_host_nwbyteorder_conv32 (client_cmds.client_cut_text_cmd.length);
                        if (client_list->session.client_cut_text.msg_len > 0)
                        {
                            client_list->session.client_cut_text.msg = MEMMAN_API_AllocStaticP(g_rfb_server_data.rfb_mem_pool,
                                                                    client_list->session.client_cut_text.msg_len);

                            if ( NULL == client_list->session.client_cut_text.msg )
                            {
                               RFB_FATAL_MSG("Mem allocation failed for client_list->client_cut_text.msg for size %u bytes\n",client_list->session.client_cut_text.msg_len);
                               communication_error = TRUE;
                               break;
                            }
                        }

                        if (read (client_list->session.client_sock_fd, client_list->session.client_cut_text.msg , 
                             client_list->session.client_cut_text.msg_len) <  client_list->session.client_cut_text.msg_len)
                        {
                            communication_error = TRUE;
                        }
                    }
                    else
                    {
                        communication_error = TRUE;
                    }
                    break;
                case RFB_POINTEREVENT_CMD:  /* 5 */
              //      RFB_DBG_HIGH_MSG("RFB_POINTEREVENT_CMD\n");
                    rv = read (client_list->session.client_sock_fd, 
                             &client_cmds.pointer_event_cmd.button_mask, 
                             sizeof (client_cmds.pointer_event_cmd) - 1);
                    if (rv <= 0)
                    {
                        communication_error = TRUE;
                    }
                    break;
                case RFB_KEYEVENT_CMD: /* 4 */
                    RFB_DBG_HIGH_MSG("RFB_KEYEVENT_CMD\n");
                    rv = read (client_list->session.client_sock_fd, 
                             &client_cmds.key_event_cmd.down_flag, 
                             sizeof (client_cmds.key_event_cmd) - 1);
                    if (rv <= 0)
                    {
                        communication_error = TRUE;
                        break; 
                    }
                    else
                    {
                        if (g_rfb_server_data.key_notify_fn)
                        {
                            RFB_DBG_LOW_MSG("RFB_KEYEVENT_CMD : DownFlag : %d Key %#x\n",client_cmds.key_event_cmd.down_flag,
                                            rfb_host_nwbyteorder_conv32(client_cmds.key_event_cmd.key));
                            if (client_cmds.key_event_cmd.down_flag == 1)
                            {
                            
                                key_event.key_status = 1;
                                key_event.key_value = rfb_host_nwbyteorder_conv32(client_cmds.key_event_cmd.key);
                                
                                g_rfb_server_data.key_notify_fn(&client_list->session.session_id_info,&key_event);
                                
                                key_event.key_status = 0;
                                key_event.key_value = rfb_host_nwbyteorder_conv32(client_cmds.key_event_cmd.key);

                                g_rfb_server_data.key_notify_fn(&client_list->session.session_id_info,&key_event);
                            }

                        }
                    }
                    break;
                case RFB_FRAMEBUFFERUPDATEREQUEST_CMD: /* 3 */
//                    RFB_DBG_HIGH_MSG("RFB_FRAMEBUFFERUPDATEREQUEST_CMD\n");
                    rv = read (client_list->session.client_sock_fd, 
                             &client_cmds.fbupdate_req_cmd.incremental, 
                             sizeof (client_cmds.fbupdate_req_cmd)-1);
                    if (rv <= 0)
                    {
                        communication_error = TRUE;
                    }
                    else
                    {
                       
                    }
                    break; 
                case RFB_SETENCODINGS_CMD: /* 2 */
                    RFB_DBG_HIGH_MSG("RFB_SETENCODINGS_CMD\n");
                    rv = read (client_list->session.client_sock_fd, 
                            &client_cmds.encoding_cmd.padding, 
                            sizeof (client_cmds.encoding_cmd)-1);
                    if (rv <= 0)
                    {
                        communication_error = TRUE;
                    }
                    else if (client_cmds.encoding_cmd.nb_encodings)
                    {
                        char t_buff[400];
                        read (client_list->session.client_sock_fd, 
                            &t_buff, 
                            client_cmds.encoding_cmd.nb_encodings);
                    }
                    break; 

                case RFB_SETPIXELFORMAT_CMD : /* 1 */
                    RFB_DBG_HIGH_MSG("RFB_SETPIXELFORMAT_CMD\n");
                    rv = read (client_list->session.client_sock_fd, 
                            &client_cmds.pixel_fmt_cmd.padding[0], 
                            sizeof (client_cmds.pixel_fmt_cmd)-1);
                    if (rv <=0 )
                    {
                        communication_error = TRUE;
                    }
                    break; 
                default:
                    rv = read(client_list->session.client_sock_fd,t_buf,sizeof (t_buf));
                /*    communication_error = TRUE;  */
                    break;
            }
        }
    }while (0);
    
    if (communication_error == TRUE)
    {
        /* Close the connection */
        rfb_close_client_connection(client_list);
        RFB_INT_EXIT_MSG("\n");
        rfb_status =  RFB_IF_STATUS_NOT_OK;
    }
   //RFB_INT_EXIT_MSG("rfb_status : %s\n",rfb_get_error_string(rfb_status));
    return rfb_status;
}

/* 1. Closes the client connection
   2. frees up the associated memory 
*/
SYSTEM_STATUS rfb_close_client_connection(RFB_SessionList *client_id)
{
    uint32_t i =0;

    //,j=0;
    RFB_IF_KeyEvents key_event = {0};
    SYSTEM_STATUS rfb_status = RFB_IF_STATUS_OK;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_OK;

    RFB_INT_ENTRY_MSG("client_id : %d\n",client_id->session.session_id_info.session_id);


    
    if (g_rfb_server_data.session_stop_fn)
    {
        g_rfb_server_data.session_stop_fn(&client_id->session.session_id_info);
    }
    else
    {
        RFB_DBG_HIGH_MSG("No registered calback for key events\n");
    }
    
    if (client_id->session.client_cut_text.msg != NULL)
    {
        sys_status = MEMMAN_API_FreeStaticP ( g_rfb_server_data.rfb_mem_pool, client_id->session.client_cut_text.msg );

        if ( MEMMAN_API_STATUS_OK !=  sys_status )
        {
            RFB_FATAL_MSG("MEMMAN_API_FreeStaticP failed for client_id->client_cut_text.msg, ErrorCode : %#x\n",sys_status);        
            rfb_status = RFB_IF_STATUS_NOT_OK;
        }
        client_id->session.client_cut_text.msg = NULL;
        client_id->session.client_cut_text.msg_len =0;
    }
    
    if (RFB_CLOSE(client_id->session.client_sock_fd) < 0)
    {
        RFB_FATAL_MSG("Closing client socket failed errno:%d\n",errno);
        rfb_status = RFB_IF_RESOURCE_ERROR;
    }
    
    rfb_free_session(client_id);
    
    if (g_rfb_server_data.session_info == NULL)
    {
        RFB_ACQUIRE_LOCK();
        
        g_rfb_server_data.server_state = RFB_IF_SERVER_RUNNING;

        RFB_RELEASE_LOCK();
    }
    g_rfb_server_data.num_clients--;
    
    if (g_rfb_server_data.num_clients == 0)
    {
        register_gfx_callback(0);
    }
    

    RFB_INT_EXIT_MSG("Server state : %d, Error Status : %s\n",g_rfb_server_data.server_state,rfb_get_error_string(rfb_status));
    
    return rfb_status;
    
}

/* return the information pertaining to the list of active sessions */
SYSTEM_STATUS rfb_get_session_info( RFB_IF_SessionID *  SessionID, uint32_t *pNbSession )
{
    RFB_SessionList  *ptempSessionInfo = NULL;
    int count = -1;
    SYSTEM_STATUS rfb_status = RFB_IF_STATUS_OK;

    RFB_INT_ENTRY_MSG("NbSession : %d\n",*pNbSession );
    
    do
    {
        if (  NULL == g_rfb_server_data.session_info )
        {
            RFB_DBG_HIGH_MSG("No Client Session Info is available yet\n");                                                                        
            break;
        }
        else
        {
            ptempSessionInfo = g_rfb_server_data.session_info;
            while ( NULL != ptempSessionInfo )
            {
                ++count;  
                memcpy( &SessionID[ count ], &ptempSessionInfo ->session.session_id_info,sizeof(RFB_IF_SessionID));
                ptempSessionInfo = ptempSessionInfo ->next_session;
            }
        }
    }while (0);
    *pNbSession = count + 1;

    RFB_DBG_HIGH_MSG(" SessionInfo filled number of sessions:%d\n",*pNbSession);

    RFB_INT_EXIT_MSG("rfb_status : %s\n",rfb_get_error_string(rfb_status));
    return rfb_status;
}

