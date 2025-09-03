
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
*  File Name                   : rfb_common.h
*  Author                      : Karthik S & Sivakumar A
*  Originated                  : 16/09/2011
*
*  Description                 : Macros, structures and function declaration for common usage
*                             of RFB Server
******************************************************************************/

#ifndef __RFB_COMMON_H__
#define __RFB_COMMON_H__



/* Nb of clock ticks per second */
/* Note to revisit and modify as per chip-set capability. */
#define RFB_CLOCK_TICKS_PER_SEC     (100UL)
#define RFB_CLOCK_TICK_IN_NS        (1000000000UL / RFB_CLOCK_TICKS_PER_SEC)
#define RFB_CLOCK_NUM_OF_MILLISEC_IN_SEC (1000UL) /* number of milli seconds in a second */


/* Definitions of TRUE and FALSE if its not defined earlier */
#ifndef TRUE
#define TRUE (1==1)
#endif

#ifndef FALSE
#define FALSE (1==0)
#endif

/* Mutex used by RFB Server for protecting the RFB Server's state variable */
extern SYSTEMUTIL_THR_Mutex_t g_rfb_mutex;

/* Lock the state variable for access */
#define RFB_ACQUIRE_LOCK()  do\
                            {\
                                RFB_DBG_LOW_MSG("Waiting for acquiring the Lock\n"); \
                                if (SYSTEMUTIL_THR_MutexLock(&g_rfb_mutex) != SYSTEMUTIL_STATUS_OK)\
                                {\
                                    RFB_FATAL_MSG("Unable to acquire the vnc mutex\n");\
                                }\
                                RFB_DBG_LOW_MSG("acquired the Lock\n");\
                            }while(0)

/* Unlock the state variable for access */
#define RFB_RELEASE_LOCK()  do\
                            { \
                                RFB_DBG_LOW_MSG("Releasing the Lock\n"); \
                                if (SYSTEMUTIL_THR_MutexUnlock(&g_rfb_mutex) != SYSTEMUTIL_STATUS_OK) \
                                { \
                                    RFB_FATAL_MSG("Unable to release the vnc mutex"); \
                                } \
                                RFB_DBG_LOW_MSG("Released the Lock\n"); \
                            }while (0)
                            
/* Wake up the RFB Server task, notifying the availability of a message */
#define RFB_Wakeuptask()    do{ \
                                if (write(g_rfb_server_data.rfb_fifo_wr, "a", 1) <0 ) \
                                {\
                                    RFB_ERROR_MSG("RFB_Wakeuptask failed\r\n");\
                                }\
                            }while (0)

/* Clear the pending notifications once the message is read */
#define RFB_ClearWakeup()    do{ \
                                char ch;\
                                if (read(g_rfb_server_data.rfb_fifo_rd, &ch, 1) <0 ) \
                                {\
                                    RFB_ERROR_MSG("RFB_ClearWakeup failed\r\n");\
                                }\
                            }while (0)

/* 
RFB_TextMessage
The text message that can be shared between client and server shall use this definition
*/
typedef struct RFB_TextMessage_t
{
    uint16_t msg_len; /* length of the text */
    int8_t   *msg;    /* text message */
}RFB_TextMessage;

/*
RFB_Protocol
The RFB protocol shall be stored in the below format 
*/
typedef struct RFB_Protocol_t
{
    uint32_t major_nb;  /* major number of the protocol */
    uint32_t minor_nb;  /* Minor of the protocol */
}RFB_Protocol;

/*
RFB_KEY_EVENT_HANDLING
The key events passed by the callback function RFB_KeyEventCallback() shall use the below structure
*/
typedef enum
{
    RFB_KEY_EVENT_UNDEF = 0,
    RFB_PASSTHRU_KEY_EVENTS,  /* Keys received would be posted as is - Default behaviour */
    RFB_PROCESS_KEY_EVENTS    /* Ascii values of key events will be posted */
}RFB_KEY_EVENT_HANDLING;


/* Identify the endianess of the system */
bool rfb_identify_endian(void);

/* Create a fifo , which shall be used to wakeup the RFB server task */
int32_t rfb_create_fifo(const char *fifo_name,int32_t *read_fd, int32_t *write_fd);

/* Convert 32 bit integer from host to network byte order or vice versa */
inline uint32_t rfb_host_nwbyteorder_conv32(unsigned int x);

/* Convert 16 bit integer from host to network byte order or vice versa */
inline uint16_t rfb_host_nwbyteorder_conv16(unsigned short x);

/* return the endianness of the system, TRUE if big endian, FALSE if little endian */
bool rfb_is_big_endian(void);

/* Return the time in ticks () */
uint32_t rfb_get_time_in_ticks(void);

/* Return the time in seconds */
uint32_t rfb_gettime_in_sec(void);

#endif /* __RFB_COMMON_H__ */
