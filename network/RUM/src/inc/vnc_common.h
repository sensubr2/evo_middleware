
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
*  File Name           		: vnc_common.h
*  Author              		: Karthik S & Sivakumar A
*  Originated          		: 16/09/2011
*
*  Description         		: Macros, structures and function declaration for common usage
*                             of VNC Server
******************************************************************************/

#ifndef __VNC_COMMON_H__
#define __VNC_COMMON_H__


/* Nb of clock ticks per second */
/* Note to revisit and modify as per chip-set capability. */
#define VNC_CLOCK_TICKS_PER_SEC     (100UL)
#define VNC_CLOCK_TICK_IN_NS        (1000000000UL / VNC_CLOCK_TICKS_PER_SEC)
#define VNC_CLOCK_NUM_OF_MILLISEC_IN_SEC (1000UL) /* number of milli seconds in a second */


/* Definitions of TRUE and FALSE if its not defined earlier */
#ifndef TRUE
#define TRUE (1==1)
#endif

#ifndef FALSE
#define FALSE (1==0)
#endif

/* Mutex used by VNC Server for protecting the VNC Server's state variable */
extern SYSTEMUTIL_THR_Mutex_t g_vnc_mutex;

/* Lock the state variable for access */
#define VNC_ACQUIRE_LOCK()  do\
                            {\
                                VNC_DBG_LOW_MSG("Waiting for acquiring the Lock\n"); \
                                if (SYSTEMUTIL_THR_MutexLock(&g_vnc_mutex) != SYSTEMUTIL_STATUS_OK)\
                                {\
                                    VNC_FATAL_MSG("Unable to acquire the vnc mutex\n");\
                                }\
                                VNC_DBG_LOW_MSG("acquired the Lock\n");\
                            }while(0)

/* Unlock the state variable for access */
#define VNC_RELEASE_LOCK()  do\
                            { \
                                VNC_DBG_LOW_MSG("Releasing the Lock\n"); \
                                if (SYSTEMUTIL_THR_MutexUnlock(&g_vnc_mutex) != SYSTEMUTIL_STATUS_OK) \
                                { \
                                    VNC_FATAL_MSG("Unable to release the vnc mutex"); \
                                } \
                                VNC_DBG_LOW_MSG("Released the Lock\n"); \
                            }while (0)
                            
/* Wake up the VNC Server task, notifying the availability of a message */
#define VNC_Wakeuptask()    do{ \
                                if (write(g_vnc_server_data.vnc_fifo_wr, "a", 1) != 1 ) \
                                {\
                                    VNC_ERROR_MSG("VNC_Wakeuptask failed\r\n");\
                                }\
                            }while (0)

/* Clear the pending notifications once the message is read */
#define VNC_ClearWakeup()    do{ \
                                char ch;\
                                if (read(g_vnc_server_data.vnc_fifo_rd, &ch, 1) != 1 ) \
                                {\
                                    VNC_ERROR_MSG("VNC_ClearWakeup failed\r\n");\
                                }\
                            }while (0)

/* 
VNC_TextMessage
The text message that can be shared between client and server shall use this definition
*/
typedef struct VNC_TextMessage_t
{
    uint16_t msg_len; /* length of the text */
    int8_t   *msg;    /* text message */
}VNC_TextMessage;

/*
VNC_Protocol
The VNC protocol shall be stored in the below format 
*/
typedef struct VNC_Protocol_t
{
    uint32_t major_nb;  /* major number of the protocol */
    uint32_t minor_nb;  /* Minor of the protocol */
}VNC_Protocol;

/*
VNC_KEY_EVENT_HANDLING
The key events passed by the callback function VNC_KeyEventCallback() shall use the below structure
*/
typedef enum
{
    VNC_KEY_EVENT_UNDEF = 0,
    VNC_PASSTHRU_KEY_EVENTS,  /* Keys received would be posted as is - Default behaviour */
    VNC_PROCESS_KEY_EVENTS    /* Ascii values of key events will be posted */
}VNC_KEY_EVENT_HANDLING;


/* Identify the endianess of the system */
bool vnc_identify_endian(void);

/* Create a fifo , which shall be used to wakeup the VNC server task */
int32_t vnc_create_fifo(const char *fifo_name,int32_t *read_fd, int32_t *write_fd);

/*Latest Arm compilers version >=6, inline specifier allowed on function declarations only.
  inline keywoord is included in definition of PARSER_GEN_ReadChar function, so it is giving linker errors
  For resolving these linker errors added extern keyword prefix to inline at function declaration.*/
#if (__GNUC__ >= 6)
/* Convert 32 bit integer from host to network byte order or vice versa */
extern inline uint32_t host_nwbyteorder_conv32(unsigned int x);

/* Convert 16 bit integer from host to network byte order or vice versa */
extern inline uint16_t host_nwbyteorder_conv16(unsigned short x);

#else
/* Convert 32 bit integer from host to network byte order or vice versa */
inline uint32_t host_nwbyteorder_conv32(unsigned int x);

/* Convert 16 bit integer from host to network byte order or vice versa */
inline uint16_t host_nwbyteorder_conv16(unsigned short x);

#endif

/* return the endianness of the system, TRUE if big endian, FALSE if little endian */
bool vnc_is_big_endian(void);

/* Return the time in ticks () */
uint32_t get_time_in_ticks(void);

/* Return the time in seconds */
uint32_t vnc_gettime_in_sec(void);

#endif /* __VNC_COMMON_H__ */
