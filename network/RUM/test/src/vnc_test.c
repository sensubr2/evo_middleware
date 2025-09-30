

#include <vnc_if.h>
#include <stdio.h>    
#include <fcntl.h>

#define HDI_EV_IR_KEY_ZERO              0x80001060UL
void vnc_testcases (void);
void key_event_cb(VNC_IF_SessionID *session_id, VNC_IF_KeyEvents *vnc_keyevents);
void vnc_server_setup(void);
void vnc_test_cases(unsigned int ir_key_val);

static int fifo_fd = -1;

void key_event_cb(VNC_IF_SessionID *session_id, VNC_IF_KeyEvents *vnc_keyevents)
{
    unsigned int key_value = 0;
    printf ("Key id:%d ip:%d.%d.%d.%d => %d:%#x  \n",session_id->session_id,
                                    session_id->ip_address.ipv4_address[0],
                                   session_id->ip_address.ipv4_address[1],
                                   session_id->ip_address.ipv4_address[2],
                                   session_id->ip_address.ipv4_address[3],
                                   vnc_keyevents->key_status,vnc_keyevents->key_value);
    key_value = (vnc_keyevents->key_status == 1)?(0x00010000):0;
    
    switch (vnc_keyevents->key_value)
    {
        case 0xff51: /* Left  */
            key_value |= 0xE102U; /* USER_INPUT_KEY_LEFT */
            break;
        case 0xff52: /* Up  */
            key_value |= 0xE100U; /* USER_INPUT_KEY_UP */
            break;
        case 0xff53: /* Right */
            key_value |= 0xE103U; /* USER_INPUT_KEY_RIGHT */
            break;
        case 0xff54: /* Down */
            key_value |= 0xE101U;/* USER_INPUT_KEY_DOWN */
            break;
        case '0':
            key_value |= 0xE300U;/* USER_INPUT_KEY_NUMERIC_ZERO */
            break;
        case '1':
            key_value |= 0xE301U;/* USER_INPUT_KEY_NUMERIC_ONE */
            break;
        case '2':
            key_value |= 0xE302U;/* USER_INPUT_KEY_NUMERIC_TWO */
            break;
        case '3':
            key_value |= 0xE303U;/* USER_INPUT_KEY_NUMERIC_THREE */
            break;
        case '4':
            key_value |= 0xE304U;/* USER_INPUT_KEY_NUMERIC_FOUR */
            break;
        case '5':
            key_value |= 0xE305U;/* USER_INPUT_KEY_NUMERIC_FIVE */
            break;
        case '6':
            key_value |= 0xE306U;/* USER_INPUT_KEY_NUMERIC_SIX */
            break;
        case '7':
            key_value |= 0xE307U;/* USER_INPUT_KEY_NUMERIC_SEVEN */
            break;
        case '8':
            key_value |= 0xE308U;/* USER_INPUT_KEY_NUMERIC_EIGHT */
            break;
        case '9':
            key_value |= 0xE309U;/* USER_INPUT_KEY_NUMERIC_NINE */
            break;
        case 0xffe4: /* Control (right) */
            key_value |= 0xE006U;/* USER_INPUT_KEY_CHANNEL_UP */
            break;
        case 0xffe3: /* Control (left) */
            key_value |= 0xE007U;/* USER_INPUT_KEY_CHANNEL_DOWN */
            break;
            
        default:
            return;
    }
    
    


    printf("Writting to Fifo : %#x , FD: %d\n",key_value,fifo_fd);  
    
    if (write(fifo_fd,&key_value,sizeof(key_value)) < 0)
    {
        printf("Write failed :(\n");
    }
    else
    {
         printf("Write succeded\n");
    }
}

void vnc_server_setup()
{

    if (fifo_fd == -1)
    {
        fifo_fd = open ("/dev/nds/external_device",O_WRONLY);
    
        if (fifo_fd == -1)
        {
            printf ("Fifo Open failed, errno : %d\n",errno);
        }
    }
#if 1
    VNC_IF_SERVER_STATUS server_status;
   
    VNC_IF_InitParams init_params={
                                .screen={.screen_buffer = 0,.screen_rect={0,0,576,720},
                                        .pitch = 2880,.pixel_fmt = {.bits_per_pixel = 32,.depth = 0,.big_endian_flag=0,
                                        .true_color_flag=1,.red_max=0xFF,.green_max=0xFF,.blue_max=0xFF,
                                        .red_shift=16,.green_shift=8,.blue_shift=0}, 
                                        .palette={0}},
                                .port_nb=5900,
                                .max_session=2,
                                .connection_timeout = 1000,
                                .auth = VNC_IF_AUTHENTICATION_NONE};
    VNC_IF_Callback cb = {.key_notify_fn = &key_event_cb, .session_start_fn=NULL, .session_stop_fn=NULL, .fb_update_fn=NULL};

    VNC_IF_ServerInit(&init_params);
    
    VNC_IF_GetServerStatus(&server_status);
    
    printf ("server_status : %x\n",server_status);
    
    VNC_IF_RegisterCallback(VNC_IF_CALLBACK_KEY_EVENTS,&cb);
    
    // sleep (5);
    
    VNC_IF_ServerStart();
#endif
}



void vnc_test_cases(unsigned int ir_key_val)
{
    VNC_IF_SERVER_STATUS server_status;
    int i=0;
    VNC_IF_InitParams init_params={
                                .screen={.screen_buffer = 0,.screen_rect={0,0,0,0},
                                        .pitch = 2880,.pixel_fmt = {.bits_per_pixel = 32,.depth = 0,.big_endian_flag=0,
                                        .true_color_flag=1,.red_max=0xFF,.green_max=0xFF,.blue_max=0xFF,
                                        .red_shift=16,.green_shift=8,.blue_shift=0}, 
                                        .palette={0}},
                                .port_nb=5900,
                                .max_session=3,
                                .connection_timeout = 1000,
                                .auth = VNC_IF_AUTHENTICATION_NONE};
    VNC_IF_Callback cb = {.key_notify_fn = &key_event_cb, .session_start_fn=NULL, .session_stop_fn=NULL, .fb_update_fn=NULL};
    uint16_t nb_session = 2;
    VNC_IF_SessionID session_id[2];
   
    ir_key_val -= HDI_EV_IR_KEY_ZERO;
    
    switch(ir_key_val)
    {

        case 0:
            if (VNC_IF_ServerInit(&init_params) != VNC_IF_STATUS_OK)
            {
                printf("*************Error in initialisation\n");
            }
            break;
        case 1:
            if (VNC_IF_RegisterCallback(VNC_IF_CALLBACK_KEY_EVENTS,&cb) != VNC_IF_STATUS_OK)
            {
                printf("*************Error in Registration\n");
            }
            break;
        case 2:
            if (VNC_IF_GetServerStatus(&server_status) != VNC_IF_STATUS_OK)
            {
                printf("*************Error in get server status\n");
            }
            else
            {
                printf("Server status : %#x\n",server_status);
            }
            break;
        case 3:
            if (VNC_IF_GetSessionInfo(&nb_session,session_id) != VNC_IF_STATUS_OK)
            {
                printf("*************Error in VNC_IF_GetSessionInfo \n");
            }
            else
            {
                printf("nb_session : %#x\n",nb_session);
                for(i=0;i<nb_session;i++)
                {
                    printf("Session IP (%d) : %d.%d.%d.%d\n",i,
                        session_id[i].ip_address.ipv4_address[0],
                        session_id[i].ip_address.ipv4_address[1],
                        session_id[i].ip_address.ipv4_address[2],
                        session_id[i].ip_address.ipv4_address[3]);
                }
            }
            break;
        case 4:
            if(VNC_IF_ServerStart() != VNC_IF_STATUS_OK)
            {
                printf("*************Error in Server start \n");
            }
            break;
        case 5:
            if(VNC_IF_ServerStop() != VNC_IF_STATUS_OK)
            {
                printf("*************Error in Server stop \n");
            }
            break;
        case 6:
            if(VNC_IF_ServerTerm() != VNC_IF_STATUS_OK)
            {
                printf("*************Error in Server Term \n");
            }
            break;
        case 7:
            if(VNC_IF_ServerInit(NULL) != VNC_IF_STATUS_OK)
            {
                printf("*************Error in VNC_IF_ServerInit with NULL Param \n");
            }
            break;
        case 8:
            if(VNC_IF_RegisterCallback(VNC_IF_CALLBACK_KEY_EVENTS,NULL) != VNC_IF_STATUS_OK)
            {
                printf("*************Error in VNC_IF_ServerInit with NULL Param \n");
            }
            break; 
        case 9:
            vnc_testcases();
            break; 
        default:
            // system("netstat -a -t");
            break;
    }
}


void vnc_testcases (void)
{

    uint16_t nb_session = 2;
    VNC_IF_SessionID session_id[2];
    int i=0,j=0;
    VNC_IF_InitParams init_params={.screen={.screen_buffer = 0,.screen_rect={0,0,0,0},
                                        .pitch = 2880,.pixel_fmt = {.bits_per_pixel = 32,.depth = 0,.big_endian_flag=0,
                                        .true_color_flag=1,.red_max=0xFF,.green_max=0xFF,.blue_max=0xFF,
                                        .red_shift=16,.green_shift=8,.blue_shift=0}, 
                                        .palette={0}},
                                .port_nb=5900,
                                .max_session=3,
                                .connection_timeout = 1000,
                                .auth = VNC_IF_AUTHENTICATION_NONE};

    char version[300];

    for (j=0;j<100;j++)
    {
        if (VNC_IF_ServerInit(&init_params) != VNC_IF_STATUS_OK)
        {
            printf("*************Error in initialisation\n");
        }
        
        if (VNC_IF_GetSessionInfo(&nb_session,session_id) != VNC_IF_STATUS_OK)
        {
            printf("*************Error in VNC_IF_GetSessionInfo \n");
        }
        else
        {
            printf("nb_session : %#x\n",nb_session);
            for(i=0;i<nb_session;i++)
            {
                printf("Session IP (%d) : %d.%d.%d.%d\n",i,
                    session_id[i].ip_address.ipv4_address[0],
                    session_id[i].ip_address.ipv4_address[1],
                    session_id[i].ip_address.ipv4_address[2],
                    session_id[i].ip_address.ipv4_address[3]);
            }
        }
        if(VNC_IF_ServerTerm() != VNC_IF_STATUS_OK)
        {
            printf("*************Error in Server Term \n");
        }    
    }

    if (VNC_GetVersionString(version) == VNC_IF_STATUS_OK)
    {
        printf("Version : %s\n",version);
    }

    if (VNC_GetVersionString(NULL) != VNC_IF_STATUS_OK)
    {
        printf("Invalid params for version \n");
    }

    if (VNC_IF_GetSessionInfo(&nb_session, NULL) != VNC_IF_STATUS_OK)
    {
        printf("*************Error in VNC_IF_GetSessionInfo... Expected \n");
    }
    else
    {
        printf("Unexpected reply ... nb_session : %#x\n",nb_session);
        for(i=0;i<nb_session;i++)
        {
            printf("Session IP (%d) : %d.%d.%d.%d\n",i,
                session_id[i].ip_address.ipv4_address[0],
                session_id[i].ip_address.ipv4_address[1],
                session_id[i].ip_address.ipv4_address[2],
                session_id[i].ip_address.ipv4_address[3]);
        }
    }
    
    if (VNC_IF_GetSessionInfo((uint16_t *)NULL, session_id) != VNC_IF_STATUS_OK)
    {
        printf("*************Error in VNC_IF_GetSessionInfo... Expected \n");
    }
    else
    {
        printf("Unexpected reply ... nb_session : %#x\n",nb_session);
        for(i=0;i<nb_session;i++)
        {
            printf("Session IP (%d) : %d.%d.%d.%d\n",i,
                session_id[i].ip_address.ipv4_address[0],
                session_id[i].ip_address.ipv4_address[1],
                session_id[i].ip_address.ipv4_address[2],
                session_id[i].ip_address.ipv4_address[3]);
        }
    }

    if(VNC_IF_GetServerStatus(NULL) != VNC_IF_STATUS_OK )
    {
        printf("*************Error in VNC_IF_GetServerStatus... Expected \n");
    }

}

