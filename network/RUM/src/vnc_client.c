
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
*  Project Name        		: Evolution
*  Task/Module Name    	    : VNC Server
*  File Name           		: vnc_client.c
*  Author              		: Karthik S & Sivakumar A
*  Originated          		: 16/09/2011
*
*  Description         		: Function definitions needed for VNC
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

#include "vnc_if.h"
#include "vnc_common.h"
#include "vnc_interface.h"
#include "vnc_fb.h"
#include "vnc_config.h"
#include "vnc_debug.h"
#include "vnc_client.h"
#include "vnc_server.h"

/* Global variable for storing the VNC server information */
extern VNC_ServerInfo g_vnc_server_data;

/* Display the session list for free or active sessions - used for debugging alone */
void display_session_list(VNC_SessionList *session_list,const char *caption_str)
{
    char t_str[100];
    uint32_t buf_len = 0;
    VNC_SessionList *session = session_list;
    uint32_t i=0;
    VNC_INT_ENTRY_MSG("Session : %p\n",session_list);
    
    VNC_DBG_LOW_MSG("******** %s **********\n",caption_str);
    
    while (session)
    {
        buf_len = 0;
        VNC_DBG_LOW_MSG("------------------------------------------\n");
        VNC_DBG_LOW_MSG("Session : %p\n",session);
        VNC_DBG_LOW_MSG("Next : %p\n",session->next_session);
        VNC_DBG_LOW_MSG("Prev : %p\n",session->prev_session);
        VNC_DBG_LOW_MSG("client_sock_fd : %d\n",session->session.client_sock_fd);
        VNC_DBG_LOW_MSG("session_id_info.session_id :%u\n",session->session.session_id_info.session_id);
        VNC_DBG_LOW_MSG("session_id_info.ip_family : %u\n",session->session.session_id_info.ip_family);
        for (i=0;i<16;i++)
        {
            buf_len += sprintf(t_str+buf_len,"%3u.",(uint32_t)session->session.session_id_info.ip_address.ipv6_address[i]);
        }
        
        VNC_DBG_LOW_MSG("IP Addr : %s\n",t_str);
        VNC_DBG_LOW_MSG("Protocol : %u.%u\n",session->session.protocol.major_nb,
                        session->session.protocol.minor_nb);
        VNC_DBG_LOW_MSG("nb_leftover_fb_updates : %u\n",session->session.nb_leftover_fb_updates);
        for (i=0;i<session->session.nb_leftover_fb_updates;i++)
        {
            VNC_DBG_LOW_MSG("Time : %u",session->session.leftover_fb_updates[i].time);
            VNC_DUMP_RECTANGLE(session->session.leftover_fb_updates[i].rect);
        }
        
        VNC_DBG_LOW_MSG("nb_dirty_rectangles : %u\n\r",session->session.nb_dirty_rectangles);
        for (i=0;i<session->session.nb_dirty_rectangles;i++)
        {
            VNC_DUMP_RECTANGLE(session->session.dirty_rect[i]);
        }
        VNC_DBG_LOW_MSG("nb_key_down_events : %u\n",session->session.nb_key_down_events);
        for (i=0;i<session->session.nb_key_down_events;i++)
        {
            VNC_DBG_LOW_MSG("Key status : %d  Key value :%#x\n",
                            session->session.key_down_buf[i].key_status,
                            session->session.key_down_buf[i].key_value);
        }
        VNC_DBG_LOW_MSG("client_cut_text length : %u\n",session->session.client_cut_text.msg_len);
        session = session->next_session;
        VNC_DBG_LOW_MSG("^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^\n");
    }
    
    VNC_INT_EXIT_MSG("Session : %p\n",session_list);
}

/* Reset all the active sessions and the lists*/
void vnc_setup_session(void)
{
    VNC_SessionList *free_session = g_vnc_server_data.base_address;
    VNC_SessionList *temp_session = NULL;
    uint32_t i=0;
    
    /* Reset All the sessions */
    memset (free_session, 0, sizeof (VNC_SessionList) * g_vnc_server_data.max_nb_session);
    free_session->prev_session =  NULL;
    
    for (i=0;i<g_vnc_server_data.max_nb_session-1;i++)
    {
        free_session->next_session = free_session + 1;
        temp_session = free_session;
        free_session = free_session->next_session;
        free_session->prev_session = temp_session;
    }
    free_session->next_session = NULL;
    g_vnc_server_data.active_session_list = NULL;
    g_vnc_server_data.free_session_list = g_vnc_server_data.base_address;

    VNC_DUMP_SESSION_LIST ("After Sessions Setup");
}

/* get the memory for a session */
VNC_SessionList *vnc_allocate_session (void)
{
    VNC_SessionList *free_session = g_vnc_server_data.free_session_list;
    VNC_SessionList *new_session = NULL;

    VNC_INT_ENTRY_MSG("\n");
    
    VNC_DUMP_SESSION_LIST ("Before Allocate");
    
    if (free_session == NULL)
    {
        VNC_FATAL_MSG("No free session available\n");
    }
    else
    {
        g_vnc_server_data.free_session_list = free_session->next_session;
        
        if (NULL != g_vnc_server_data.free_session_list)
        {
            g_vnc_server_data.free_session_list->prev_session = NULL;
        }
        
        free_session->next_session = g_vnc_server_data.active_session_list;
        if (g_vnc_server_data.active_session_list != NULL)
        {
            g_vnc_server_data.active_session_list->prev_session = free_session;
        }
        g_vnc_server_data.active_session_list = free_session;
        
        new_session = free_session;
    }

    VNC_DUMP_SESSION_LIST ("After Allocating");
    
    VNC_INT_EXIT_MSG("\n");
    
    return new_session;
}


/* Frees up the session and adds it to the Free list */
void vnc_free_session (VNC_SessionList *session)
{
    VNC_SessionList *temp_session = NULL;
    
    VNC_INT_ENTRY_MSG("Session : %p\n",session);

    VNC_DUMP_SESSION_LIST ("Before Freeing");
    
    if (session->prev_session != NULL)
    {
        session->prev_session->next_session = session->next_session;
    }
    
    if (session->next_session != NULL)
    {
        session->next_session->prev_session = session->prev_session;
    }
    
    temp_session  = session->next_session;
   
    session->next_session = g_vnc_server_data.free_session_list;
    session->prev_session = NULL;
    if (NULL != g_vnc_server_data.free_session_list)
    {
        g_vnc_server_data.free_session_list->prev_session = session;
    }
    g_vnc_server_data.free_session_list = session;

    
    memset (&session->session,0, sizeof (VNC_SessionInfo));
    


    if ( g_vnc_server_data.active_session_list == session )
    {
       g_vnc_server_data.active_session_list = temp_session;
    }
    
    VNC_DUMP_SESSION_LIST ("After Freeing");
    VNC_INT_EXIT_MSG("\n");
}

/* 1. Handle and accepts Incoming Client connections 
   2. Performs the RFB Handshaking and initialisation sequences
*/
SYSTEM_STATUS  handle_client_connection(void)
{       
    struct sockaddr_in client_addr = {0};
    uint32_t        client_addr_len= sizeof (struct sockaddr_in);
    int32_t         client_sock_fd = -1;
    VNC_SessionList *client_session = NULL;
    char            hs_buffer[VNC_HANDSHAKE_BUFFER_LENGTH] = {0}; /* handshaking buffer - shall be 12 bytes */
    char            error_string[VNC_ERROR_STRING_LENGTH];
    static uint32_t client_identifier = 0x00;
    int32_t         poll_val = 0;
    uint32_t        error_status = FALSE;
    uint8_t         vnc_protocol;
    uint32_t        vnc_security_type[2];
    uint8_t         vnc_security_type_u8[2];
    uint8_t          client_security_type = 0;
    uint32_t        error_str_len;
    uint32_t        init_status;
    VNC_IF_SessionID session_id;
    uint8_t          shared_flag;
    VNC_Init_Message vnc_init_msg = {0};
    SYSTEM_STATUS vnc_status = VNC_IF_STATUS_OK;
    struct pollfd client_pollfds;

    VNC_INT_ENTRY_MSG("\n");
    
    do
    {
        client_sock_fd = accept(g_vnc_server_data.server_soc_fd,&client_addr,&client_addr_len);
        if (client_sock_fd < 0)
        {
            VNC_FATAL_MSG("error on accept(), errno : %d, strerr : %s\n",errno,strerror(errno));
            vnc_status = VNC_IF_STATUS_NOT_OK;
            break;
        }
        
        VNC_DBG_HIGH_MSG("Client connection accepted , fd : %d\n",client_sock_fd);
        client_session = vnc_allocate_session ();
        
        if (NULL == client_session)
        {
            VNC_FATAL_MSG("error on accept(), errno : %d, strerr : %s\n",errno,strerror(errno));
            vnc_status = VNC_IF_RESOURCE_ERROR;
            break;
        }

        client_session->session.client_sock_fd = client_sock_fd; /* Socket fd returned by accept () for a each new session */
        client_session->session.session_id_info.session_id = client_identifier;
        
        if (AF_INET == client_addr.sin_family)
        {
            client_session->session.session_id_info.ip_family = VNC_IP_FAMILY_IPV4;
            memmove(client_session->session.session_id_info.ip_address.ipv4_address,&client_addr.sin_addr,sizeof (struct in_addr));
        }
        else
        {
            /* TBD - for IPV6 */
        }
    }while(0);
    
    if (VNC_IF_STATUS_OK != vnc_status)
    {
        if (client_sock_fd > 0)
        {
            VNC_DBG_HIGH_MSG("Closing client socket , fd : %d\n",client_sock_fd);
            if (VNC_CLOSE(client_sock_fd) < 0)
            {
                VNC_FATAL_MSG("Failed while closing client socket, errno : %d, strerr : %s\n",errno,strerror(errno));
            }
        }
        return vnc_status;
    }
    
    /* start handshaking with client */    
    sprintf(hs_buffer,"RFB %03u.%03u\n",g_vnc_server_data.server_protocol.major_nb,
                                        g_vnc_server_data.server_protocol.minor_nb);
    
    VNC_DBG_LOW_MSG("Writing 12 bytes to client: *%s*\n",hs_buffer);
    /* length of the protocol version message is 12 bytes */
    if (write(client_sock_fd,hs_buffer,VNC_RFB_VERSION_STRING_LENGTH) != VNC_RFB_VERSION_STRING_LENGTH)
    {
        VNC_ERROR_MSG("write failed while sending RFB version\n"); 
        error_status = TRUE;
    }
    do
    {
        client_pollfds.fd = client_sock_fd;
        client_pollfds.events = POLLIN | POLLERR | POLLHUP | POLLPRI;
        client_pollfds.revents = 0;
    
    
        poll_val = poll(&client_pollfds,1, VNC_RFB_PROTOCOL_TIMEOUT);
        
        if (poll_val > 0)
        {
            VNC_DBG_LOW_MSG("Client Event received : %#x (%x-POLLIN,%x-POLLERR,%x-POLLHUP,%x-POLLPRI)\n",
                            client_pollfds.revents,POLLIN ,POLLERR ,POLLHUP ,POLLPRI); 
                            
            client_pollfds.revents = 0;
            if (read (client_sock_fd,hs_buffer,VNC_RFB_VERSION_STRING_LENGTH) != VNC_RFB_VERSION_STRING_LENGTH)
            {
                /* read failed */
                VNC_ERROR_MSG("Read failed after sending RFB version\n");
                error_status = TRUE;
                break;
            }
            else
            {
                VNC_DBG_LOW_MSG("Read 12 bytes %s Now checking the pattern\n",hs_buffer);
                if (sscanf(hs_buffer,"RFB %03u.%03u\n",&client_session->session.protocol.major_nb,
                                                   &client_session->session.protocol.minor_nb) != 2)
                {
                    VNC_DBG_HIGH_MSG("RFB pattern mismatch\n");
                    error_status = TRUE;
                    break;
                }
                else
                {
                    VNC_DBG_HIGH_MSG("RFB pattern match found, Version %d.%d\n",
                                        client_session->session.protocol.major_nb,
                                        client_session->session.protocol.minor_nb);

                    if ((client_session->session.protocol.major_nb == 3) && 
                        (client_session->session.protocol.minor_nb <= 5))
                    {
                        vnc_protocol = VNC_PROTOCOL_3_3;
                        vnc_security_type[0] = host_nwbyteorder_conv32(VNC_IF_AUTHENTICATION_NONE); /* g_vnc_server_data.vnc_auth shall be used in future */
                        
                        VNC_DBG_LOW_MSG("Version 3.3, Sending the recomended authentication\n");
                        /* for RFB 3.3 , the security type shall be fixed by server */
                        write (client_sock_fd,vnc_security_type,sizeof (uint32_t));
                        
                    }
                    else if ((client_session->session.protocol.major_nb == 3) && 
                            (client_session->session.protocol.minor_nb > 5))
                    {
                        vnc_protocol = VNC_PROTOCOL_3_7;                        
                        if (client_session->session.protocol.minor_nb == 8)
                        {
                            VNC_DBG_LOW_MSG("Version = 3.8\n");
                            vnc_protocol = VNC_PROTOCOL_3_8;
                        }

                        VNC_DBG_LOW_MSG("Version >= 3.7, Sending the list of recomended authentication\n");
                        
                        vnc_security_type_u8[0] = (uint8_t)1;
                        vnc_security_type_u8[1] = (uint8_t)VNC_IF_AUTHENTICATION_NONE; /* g_vnc_server_data.vnc_auth shall be used in future */
                        /* for RFB 3.3 , the security type shall be fixed by server */
                        if (write (client_sock_fd,vnc_security_type_u8,2) != 2)
                        {
                            VNC_ERROR_MSG("Unable to write security type\n");
                            error_status = TRUE;
                            break;
                        }

                        if( poll(&client_pollfds,1, VNC_RFB_PROTOCOL_TIMEOUT) > 0)
                        {

                            VNC_DBG_LOW_MSG("Client Event : %#x (%x-POLLIN,%x-POLLERR,%x-POLLHUP,%x-POLLPRI)",
                                client_pollfds.revents,POLLIN ,POLLERR ,POLLHUP ,POLLPRI); 
                            client_pollfds.revents = 0;
                            
                            VNC_DBG_LOW_MSG("Version >=3.7 Reading the security type from client\n");
                            if (read(client_sock_fd,&client_security_type,1) == 1)
                            {
                                VNC_DBG_LOW_MSG("Client selected Authentication : %u \n",client_security_type);
                                if (client_security_type != vnc_security_type_u8[1])
                                {
                                    VNC_DBG_HIGH_MSG("mismatch in client-server Authentication\n");
                                    error_status = TRUE;
                                }
                                else
                                {
                                    /* Send the security result */
                                    init_status = host_nwbyteorder_conv32(error_status);
                                    
                                    VNC_DBG_LOW_MSG("Writting security result %u\n",init_status);
                                    if (write (client_sock_fd,&init_status,sizeof (init_status)) != sizeof (init_status))
                                    {
                                        VNC_DBG_HIGH_MSG("Writting security result %u failed\n",init_status);
                                        error_status = TRUE;
                                    }
                                    else
                                    {
                                        VNC_DBG_LOW_MSG("Wait for client init\n");
                                        /* read client init */
                                        if( (poll(&client_pollfds,1, VNC_RFB_PROTOCOL_TIMEOUT) <= 0) ||
                                            (read (client_sock_fd,&shared_flag,1) != 1))
                                        {
                                            VNC_DBG_LOW_MSG("Client Event : %#x (%x-POLLIN,%x-POLLERR,%x-POLLHUP,%x-POLLPRI)\n",
                                                client_pollfds.revents,POLLIN ,POLLERR ,POLLHUP ,POLLPRI); 
                                            client_pollfds.revents = 0;
                                            VNC_DBG_LOW_MSG("No response received for client-init\n");
                                            error_status = TRUE;
                                            break;
                                        }
                                        else
                                        {
                                            VNC_DBG_LOW_MSG("Client Event : %#x (%x-POLLIN,%x-POLLERR,%x-POLLHUP,%x-POLLPRI)\n",
                                                            client_pollfds.revents,POLLIN ,POLLERR ,POLLHUP ,POLLPRI); 
                                            client_pollfds.revents = 0;
                                            
                                            VNC_DBG_HIGH_MSG("shared_flag sent by client init is %d\n",shared_flag);

                                            /* server init */
                                            vnc_init_msg.framebuffer_width = host_nwbyteorder_conv16(g_vnc_server_data.screen.screen_rect.width);
                                            vnc_init_msg.framebuffer_height = host_nwbyteorder_conv16(g_vnc_server_data.screen.screen_rect.height);
                                            
                                            /* TBD - Check the strlen to be within bounds */
                                            vnc_init_msg.name_length = host_nwbyteorder_conv32(strlen(g_vnc_server_data.server_name));
                                            strcpy(vnc_init_msg.name_string,g_vnc_server_data.server_name);

                                            vnc_init_msg.server_pixel_format.bits_per_pixel = g_vnc_server_data.screen.pixel_fmt.bits_per_pixel;
                                            vnc_init_msg.server_pixel_format.depth = g_vnc_server_data.screen.pixel_fmt.depth;
                                            vnc_init_msg.server_pixel_format.big_endian_flag = g_vnc_server_data.screen.pixel_fmt.big_endian_flag; 
                                            vnc_init_msg.server_pixel_format.true_color_flag = g_vnc_server_data.screen.pixel_fmt.true_color_flag;
                                            vnc_init_msg.server_pixel_format.red_max = host_nwbyteorder_conv16(g_vnc_server_data.screen.pixel_fmt.red_max);
                                            vnc_init_msg.server_pixel_format.green_max = host_nwbyteorder_conv16(g_vnc_server_data.screen.pixel_fmt.green_max);
                                            vnc_init_msg.server_pixel_format.blue_max = host_nwbyteorder_conv16(g_vnc_server_data.screen.pixel_fmt.blue_max);
                                            vnc_init_msg.server_pixel_format.red_shift = g_vnc_server_data.screen.pixel_fmt.red_shift;
                                            vnc_init_msg.server_pixel_format.green_shift = g_vnc_server_data.screen.pixel_fmt.green_shift;
                                            vnc_init_msg.server_pixel_format.blue_shift = g_vnc_server_data.screen.pixel_fmt.blue_shift;
                                            
                                            VNC_DBG_LOW_MSG("Server Name : %s Len : %#x\n",vnc_init_msg.name_string,vnc_init_msg.name_length);
                                            VNC_DBG_LOW_MSG("Frame buffer : Height = %u Width = %u\n",
                                                            vnc_init_msg.framebuffer_height,vnc_init_msg.framebuffer_width);
                                            VNC_DUMP_PIXEL_FORMAT(vnc_init_msg.server_pixel_format);
                                            VNC_DBG_LOW_MSG("Sending server init\n");
                                            
                                            if (write(client_sock_fd,&vnc_init_msg,sizeof (vnc_init_msg)) != sizeof (vnc_init_msg))
                                            {
                                                VNC_DBG_HIGH_MSG("Server init failed\n");
                                                error_status = TRUE;
                                                break;
                                            }
                                        }
                                    }
                                }
                            }
                            else
                            {
                                VNC_ERROR_MSG("Unable to read vnc_security_type\n");
                                error_status = TRUE;
                            }
                            
                        }
                        else
                        {
                            VNC_ERROR_MSG("No response after writing security type\n");
                            error_status = TRUE;
                        }
                        
                        if (error_status == TRUE)
                        {
                            init_status = host_nwbyteorder_conv32(error_status);
                            VNC_ERROR_MSG("Sending the error status\n");
                            if (write (client_sock_fd,&init_status,sizeof (init_status)) != sizeof (init_status))
                            {
                                VNC_ERROR_MSG("Failed to write the error status\n");
                            }
                            
                            if (vnc_protocol == VNC_PROTOCOL_3_8)
                            {
                                VNC_ERROR_MSG("Sending the reason for closing the connection\n");
                                strcpy(error_string,"protocol mismatch\n");
                                error_str_len = strlen(error_string);
                                error_str_len = host_nwbyteorder_conv32(error_str_len);
                                if (write(client_sock_fd,&error_str_len,sizeof (error_str_len)) != sizeof (error_str_len))
                                {
                                    VNC_ERROR_MSG("Failed to write the error reason len\n");
                                }
                                else if (write(client_sock_fd,error_string,strlen(error_string)) != strlen(error_string))
                                {
                                    VNC_ERROR_MSG("Failed to write the error reason\n");
                                }
                            }
                            
                            
                        }
                        else
                        {
                                if (g_vnc_server_data.connection_timeout != -1U)
                                {
    
                                    client_session->session.wakeup_time = vnc_gettime_in_sec  ();
    
                                    client_session->session.wakeup_time += g_vnc_server_data.connection_timeout;
                                }
                                VNC_DBG_HIGH_MSG("Connection suceeded\n");
                        }
                    }
                    
                }
            }
        }
        else 
        {
            if (poll_val == 0) /* timeout happened */
            {
                VNC_ERROR_MSG("Timeout/Poll fai occured after sending RFB version, poll_val: %d\n",poll_val);
                error_status = TRUE;
                break;
            }
        }
    }while (0);
    if (error_status == TRUE)
    {
    
        VNC_DBG_HIGH_MSG("Closing the client socket\n");
        if (VNC_CLOSE (client_sock_fd) < 0)
        {
            VNC_FATAL_MSG("Closing client socket failed errno:%d\n",errno);
        }
        vnc_free_session (client_session);
    }
    else
    {
        VNC_DBG_HIGH_MSG("Moved to Connected state\n");
        
        g_vnc_server_data.server_state = VNC_IF_SERVER_CONNECTED;
        client_identifier++; /* What happens on a wrap around needs to be handled */
        
        /* Notify the client connectivity to the consumers */
        if (g_vnc_server_data.session_start_fn)
        {
            VNC_DBG_HIGH_MSG("Notifying the subscribers about client connection\n");
            session_id = client_session->session.session_id_info;
            g_vnc_server_data.session_start_fn(&session_id);
        }

    }
    VNC_INT_EXIT_MSG("vnc_status : %s\n",(TRUE == error_status)?"Failed":"Success");
    return error_status;
}


/* 1. Handle the various request from the clients
   2. Receiving an invalid command causes the discontinuation of the clients */
SYSTEM_STATUS handle_client_request(int32_t client_fd)
{
    
    VNC_SessionList *client_list = g_vnc_server_data.active_session_list;
    uint8_t message_type = 0;
    VNC_ClientCmds client_cmds = {.pixel_fmt_cmd={0}};
    uint32_t  communication_error = FALSE;
    VNC_IF_KeyEvents key_event = {0};
    int32_t rv = 0;
    uint32_t i=0;
    SYSTEM_STATUS vnc_status = VNC_IF_STATUS_OK;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_OK;

    VNC_INT_ENTRY_MSG("\n");
    
    /* Identify the session */
    while(client_list != NULL && client_list->session.client_sock_fd != client_fd)
    {
        client_list = client_list->next_session;
    }
    if (client_list == NULL)
    {
        VNC_ERROR_MSG("Unable to find the client socket ... Serious error\n");
        return VNC_IF_STATUS_NOT_OK;
    }
    
    do
    {
        if (g_vnc_server_data.connection_timeout != -1U)
        {
           client_list->session.wakeup_time = vnc_gettime_in_sec  ();
           client_list->session.wakeup_time += g_vnc_server_data.connection_timeout;
        }        
        if (read(client_list->session.client_sock_fd,&message_type,1) != 1)
        {
            VNC_FATAL_MSG("Read failed. May be server is closed by client\n");
            communication_error = TRUE;
            break;
        }
        else
        {
            VNC_DBG_HIGH_MSG("Event Received : %u\n",message_type);
            switch (message_type)
            {
                case VNC_CLIENTCUTTEXT_CMD: /* 6 */
                    VNC_DBG_HIGH_MSG("VNC_CLIENTCUTTEXT_CMD\n");
                    /*TBD - client_list->client_cut_text.msg*/
                    rv = read (client_list->session.client_sock_fd, 
                             &client_cmds.client_cut_text_cmd.padding[0], 
                             sizeof (client_cmds.client_cut_text_cmd) - 1);
                    if (rv > 0)
                    {
                        if (client_list->session.client_cut_text.msg != NULL)
                        {
                            sys_status = MEMMAN_API_FreeStaticP ( g_vnc_server_data.vnc_mem_pool, client_list->session.client_cut_text.msg );

                            if ( MEMMAN_API_STATUS_OK !=  sys_status )
                            {
                                VNC_FATAL_MSG("MEMMAN_API_FreeStaticP failed for client_list->client_cut_text.msg, ErrorCode : %#x\n",sys_status);        
                                vnc_status = VNC_IF_STATUS_NOT_OK;
                            }
                            client_list->session.client_cut_text.msg = NULL;
                            client_list->session.client_cut_text.msg_len =0;
                        }
                        client_list->session.client_cut_text.msg_len = host_nwbyteorder_conv32 (client_cmds.client_cut_text_cmd.length);
                        if (client_list->session.client_cut_text.msg_len > 0)
                        {
                            client_list->session.client_cut_text.msg = MEMMAN_API_AllocStaticP(g_vnc_server_data.vnc_mem_pool,
                                                                    client_list->session.client_cut_text.msg_len);

                            if ( NULL == client_list->session.client_cut_text.msg )
                            {
                               VNC_FATAL_MSG("Mem allocation failed for client_list->client_cut_text.msg for size %u bytes\n",client_list->session.client_cut_text.msg_len);
                               communication_error = TRUE;
                               break;
                            }
                        }

                        if (read (client_list->session.client_sock_fd, client_list->session.client_cut_text.msg , 
                             client_list->session.client_cut_text.msg_len) !=  client_list->session.client_cut_text.msg_len)
                        {
                            communication_error = TRUE;
                        }
                    }
                    else
                    {
                        communication_error = TRUE;
                    }
                    break;
                case VNC_POINTEREVENT_CMD:  /* 5 */
                    VNC_DBG_HIGH_MSG("VNC_POINTEREVENT_CMD\n");
                    rv = read (client_list->session.client_sock_fd, 
                             &client_cmds.pointer_event_cmd.button_mask, 
                             sizeof (client_cmds.pointer_event_cmd) - 1);
                    if (rv <= 0)
                    {
                        communication_error = TRUE;
                    }
                    break;
                case VNC_KEYEVENT_CMD: /* 4 */
                    VNC_DBG_HIGH_MSG("VNC_KEYEVENT_CMD\n");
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
                        if (g_vnc_server_data.key_notify_fn)
                        {
                            VNC_DBG_LOW_MSG("VNC_KEYEVENT_CMD : DownFlag : %d Key %#x\n",client_cmds.key_event_cmd.down_flag,
                                            host_nwbyteorder_conv32(client_cmds.key_event_cmd.key));
                            if (client_cmds.key_event_cmd.down_flag == 1 && 
                               client_list->session.nb_key_down_events < MAX_NB_KEYDOWN_EVENTS)
                            {
                               client_list->session.key_down_buf[client_list->session.nb_key_down_events].key_value= 
                                                   host_nwbyteorder_conv32(client_cmds.key_event_cmd.key);
                               client_list->session.nb_key_down_events++;
                            }
                            else
                            {
                                for (i=0;i<client_list->session.nb_key_down_events;i++)
                                {
                                    if (client_list->session.key_down_buf[i].key_value== host_nwbyteorder_conv32(client_cmds.key_event_cmd.key))
                                    {
                                        break;
                                    }
                                }
                                if (i < client_list->session.nb_key_down_events)
                                {
                                    client_list->session.nb_key_down_events--;
                                    client_list->session.key_down_buf[client_list->session.nb_key_down_events].key_value= 0x0;

                                    for (;i<client_list->session.nb_key_down_events;i++)
                                    {
                                        client_list->session.key_down_buf[i] = client_list->session.key_down_buf[i+1];
                                    }
                                }
                                else
                                {
                                    /* No matching down event, do not post the up event as well */
                                    break;
                                }

                            }
                            key_event.key_status = client_cmds.key_event_cmd.down_flag;
                            key_event.key_value = host_nwbyteorder_conv32(client_cmds.key_event_cmd.key);
                            
                            g_vnc_server_data.key_notify_fn(&client_list->session.session_id_info,&key_event);
                        }
                    }
                    break;
                case VNC_FRAMEBUFFERUPDATEREQUEST_CMD: /* 3 */
                    VNC_DBG_HIGH_MSG("VNC_FRAMEBUFFERUPDATEREQUEST_CMD\n");
                    rv = read (client_list->session.client_sock_fd, 
                             &client_cmds.fbupdate_req_cmd.incremental, 
                             sizeof (client_cmds.fbupdate_req_cmd)-1);
                    if (rv <= 0)
                    {
                        communication_error = TRUE;
                    }
                    break; 
                case VNC_SETENCODINGS_CMD: /* 2 */
                    VNC_DBG_HIGH_MSG("VNC_SETENCODINGS_CMD\n");
                    rv = read (client_list->session.client_sock_fd, 
                            &client_cmds.encoding_cmd.padding, 
                            sizeof (client_cmds.encoding_cmd)-1);
                    if (rv <= 0)
                    {
                        communication_error = TRUE;
                    }
                    break; 

                case VNC_SETPIXELFORMAT_CMD : /* 1 */
                    VNC_DBG_HIGH_MSG("VNC_SETPIXELFORMAT_CMD\n");
                    rv = read (client_list->session.client_sock_fd, 
                            &client_cmds.pixel_fmt_cmd.padding[0], 
                            sizeof (client_cmds.pixel_fmt_cmd)-1);
                    if (rv <=0 )
                    {
                        communication_error = TRUE;
                    }
                    break; 
                default:
                    VNC_FATAL_MSG("Unknown command read***\n");
                /*    communication_error = TRUE;  */
                    break;
            }
        }
    }while (0);
    
    if (communication_error == TRUE)
    {
        /* Close the connection */
        close_client_connection(client_list);
        VNC_INT_EXIT_MSG("\n");
        vnc_status =  VNC_IF_STATUS_NOT_OK;
    }
    VNC_INT_EXIT_MSG("vnc_status : %s\n",vnc_get_error_string(vnc_status));
    return vnc_status;
}

/* 1. Closes the client connection
   2. frees up the associated memory 
*/
SYSTEM_STATUS close_client_connection(VNC_SessionList *client_id)
{
    uint32_t i =0;
    VNC_IF_KeyEvents key_event = {0};
    SYSTEM_STATUS vnc_status = VNC_IF_STATUS_OK;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_OK;

    VNC_INT_ENTRY_MSG("client_id : %d   fd: %d\n",client_id->session.session_id_info.session_id,client_id->session.client_sock_fd);
    
    VNC_DBG_HIGH_MSG("Nb Pending keys :%u\n",client_id->session.nb_key_down_events);
    if (g_vnc_server_data.key_notify_fn)
    {
        for (i=0;i<client_id->session.nb_key_down_events;i++)
        {
            key_event.key_status = FALSE; /* Send the key up events */
            key_event.key_value = client_id->session.key_down_buf[i].key_value;
            
            g_vnc_server_data.key_notify_fn(&client_id->session.session_id_info,&key_event);
        }
    }
    else
    {
        VNC_DBG_HIGH_MSG("No registered calback for key events\n");
    }
    client_id->session.nb_key_down_events = 0;
    
    if (g_vnc_server_data.session_stop_fn)
    {
        g_vnc_server_data.session_stop_fn(&client_id->session.session_id_info);
    }
    else
    {
        VNC_DBG_HIGH_MSG("No registered calback for session events\n");
    }
    
    if (client_id->session.client_cut_text.msg != NULL)
    {
        sys_status = MEMMAN_API_FreeStaticP ( g_vnc_server_data.vnc_mem_pool, client_id->session.client_cut_text.msg );

        if ( MEMMAN_API_STATUS_OK !=  sys_status )
        {
            VNC_FATAL_MSG("MEMMAN_API_FreeStaticP failed for client_id->client_cut_text.msg, ErrorCode : %#x\n",sys_status);        
            vnc_status = VNC_IF_STATUS_NOT_OK;
        }
        client_id->session.client_cut_text.msg = NULL;
        client_id->session.client_cut_text.msg_len =0;
    }
    
    if (VNC_CLOSE(client_id->session.client_sock_fd) < 0)
    {
        VNC_FATAL_MSG("Closing client socket failed errno:%d\n",errno);
        vnc_status = VNC_IF_RESOURCE_ERROR;
    }
    
    vnc_free_session(client_id);
    
    if (g_vnc_server_data.active_session_list == NULL)
    {
        VNC_ACQUIRE_LOCK();
        
        g_vnc_server_data.server_state = VNC_IF_SERVER_RUNNING;

        VNC_RELEASE_LOCK();
    }

    VNC_INT_EXIT_MSG("Server state : %d, Error Status : %s\n",g_vnc_server_data.server_state,vnc_get_error_string(vnc_status));
    
    return vnc_status;
    
}

/* return the information pertaining to the list of active sessions */
SYSTEM_STATUS vnc_get_active_session_list( VNC_IF_SessionID *  SessionID, uint32_t *pNbSession )
{
    VNC_SessionList  *ptempSessionInfo = NULL;
    int count = -1;
    SYSTEM_STATUS vnc_status = VNC_IF_STATUS_OK;

    VNC_INT_ENTRY_MSG("NbSession : %d\n",*pNbSession );
    
    do
    {
        if (  NULL == g_vnc_server_data.active_session_list )
        {
            VNC_DBG_HIGH_MSG("No Client Session Info is available yet\n");                                                                        
            break;
        }
        else
        {
            ptempSessionInfo = g_vnc_server_data.active_session_list;
            while ( NULL != ptempSessionInfo )
            {
                ++count;  
                memcpy( &SessionID[ count ], &ptempSessionInfo ->session.session_id_info,sizeof(VNC_IF_SessionID));
                ptempSessionInfo = ptempSessionInfo ->next_session;
            }
        }
    }while (0);
    *pNbSession = count + 1;

    VNC_DBG_HIGH_MSG(" SessionInfo filled number of sessions:%d\n",*pNbSession);

    VNC_INT_EXIT_MSG("vnc_status : %s\n",vnc_get_error_string(vnc_status));
    return vnc_status;
}

