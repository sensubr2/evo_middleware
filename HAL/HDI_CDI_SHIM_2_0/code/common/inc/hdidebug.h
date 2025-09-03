/*****************************************************************************
*  Copyright (c) 2005  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  HR16
*  Task/Module Name    :  HDI to CDI Conversion Layer
*  File Name           :  hdidebug.h
*  Author              :  Nigel Parsons
*  Originated          :  20/01/2005
*
*  Description         :  Header file for hdi2cdi debug macros
*
******************************************************************************
*
*  Modification History  (Ref. CVS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   ravis  $$Date:   Jul 24 2006 14:13:54  $
*
******************************************************************************/
#ifndef HDIDEBUG_H_INCLUDED
#define HDIDEBUG_H_INCLUDED

#include <stdio.h> /* printf */

/* For some hardware platforms, a wait is needed to stop kernel level messages interrupting */
#include <errno.h>
#include <stdlib.h>
#include <fcntl.h>        /* open() */
#include <unistd.h>        /* close() */
#include <stropts.h>    /* ioctl() */
#include <poll.h>

#define WAIT()

#if defined(STBS) && !defined(__FUNCTION__)
#define __FUNCTION__ ""
#endif

/*Note : To enable any debugs correspoing module DEBUG_ENBALE is must */

/* Debug Defines for Decoder module (Audio and Video) */

#define HDI_SHIM_ASSERT(x)       { \
								printf x  ;\
								printf("Asserted In %s %d\n",__FILE__,__LINE__); \
								while(1)  ;\
							      }

#undef  HDI_DECODER_CALL_TRACE
#define HDI_DECODER_DBG_ERR_ON
#undef HDI_DECODER_DBG_MSG_ON
#undef   HDI_DECODER_DBG_ALL_ON


/* Debug Define for Demux module */
#undef   HDI_DEMUX_CALL_TRACE
#define HDI_DEMUX_DBG_ERR_ON
#undef HDI_DEMUX_DBG_MSG_ON
#undef   HDI_DEMUX_DBG_ALL_ON

/*Debug Defines for Tuner module */
#undef   HDI_TUNER_CALL_TRACE
#define HDI_TUNER_DBG_ERR_ON
#undef HDI_TUNER_DBG_MSG_ON
#undef   HDI_TUNER_DBG_ALL_ON

/*Debug Defines for MS module */
#undef   HDI_MS_CALL_TRACE
#define HDI_MS_DBG_ERR_ON
#undef HDI_MS_DBG_MSG_ON
#undef  HDI_MS_DBG_ALL_ON

/*Debug Defines for Record module */
#undef   HDI_RECORD_CALL_TRACE
#define HDI_RECORD_DBG_ERR_ON
#undef HDI_RECORD_DBG_MSG_ON
#undef   HDI_RECORD_DBG_ALL_ON

/*Debug Defines for Playback module */
#undef   HDI_PLAYBACK_CALL_TRACE
#define HDI_PLAYBACK_DBG_ERR_ON
#undef HDI_PLAYBACK_DBG_MSG_ON
#undef  HDI_PLAYBACK_DBG_ALL_ON


#ifdef RELEASE_BUILD_TO_CUSTOMER
#undef DBG_MSG_ON
#undef DBG_ERR_ON
#undef  HDI_DECODER_CALL_TRACE
#undef HDI_DECODER_DBG_ERR_ON
#undef HDI_DECODER_DBG_MSG_ON
#undef   HDI_DECODER_DBG_ALL_ON
#undef   HDI_DEMUX_CALL_TRACE
#undef HDI_DEMUX_DBG_ERR_ON
#undef HDI_DEMUX_DBG_MSG_ON
#undef   HDI_DEMUX_DBG_ALL_ON
#undef   HDI_TUNER_CALL_TRACE
#undef HDI_TUNER_DBG_ERR_ON
#undef HDI_TUNER_DBG_MSG_ON
#undef   HDI_TUNER_DBG_ALL_ON
#undef   HDI_MS_CALL_TRACE
#undef HDI_MS_DBG_ERR_ON
#undef HDI_MS_DBG_MSG_ON
#undef  HDI_MS_DBG_ALL_ON
#undef   HDI_RECORD_CALL_TRACE
#undef HDI_RECORD_DBG_ERR_ON
#undef HDI_RECORD_DBG_MSG_ON
#undef   HDI_RECORD_DBG_ALL_ON
#undef   HDI_PLAYBACK_CALL_TRACE
#undef HDI_PLAYBACK_DBG_ERR_ON
#undef HDI_PLAYBACK_DBG_MSG_ON
#undef  HDI_PLAYBACK_DBG_ALL_ON
#endif

/************************ Decoder Debugs *****************************/
#if defined( HDI_DECODER_CALL_TRACE ) || defined( HDI_DECODER_DBG_ALL_ON )
#define ENTER_DECODER_FUN(x)  printf("HDI_DECODER: Enter :%s  ",__FUNCTION__); printf x; printf("\n")
#define EXIT_DECODER_FUN(x) printf("HDI_DECODER: Exit  :%s ",__FUNCTION__); printf x; printf("\n")
#else
#define ENTER_DECODER_FUN(x) {}
#define EXIT_DECODER_FUN(x) {}
#endif
#if defined( HDI_DECODER_DBG_MSG_ON ) || defined( HDI_DECODER_DBG_ALL_ON )
#define HDI_DECODER_DBG_MSG(x)  printf("HDI_DECODER: %d : %s -> %s() - INF - ", __LINE__, __FILE__,__FUNCTION__); printf x; printf("\n")
#else
#define HDI_DECODER_DBG_MSG(x) {}
#endif
#if defined( HDI_DECODER_DBG_ERR_ON ) || defined( HDI_DECODER_DBG_ALL_ON )
#define HDI_DECODER_DBG_ERR(x)  printf("HDI_DECODER: %d : %s -> %s() - ERR - ", __LINE__, __FILE__,__FUNCTION__); printf x; printf("\n")
#else
#define HDI_DECODER_DBG_ERR(x) {}
#endif

/************************ DEMUX Debugs *****************************/
#if defined( HDI_DEMUX_CALL_TRACE ) || defined( HDI_DEMUX_DBG_ALL_ON )
#define ENTER_DEMUX_FUN(x)  printf("HDI_DEMUX: Enter :%s  ",__FUNCTION__); printf x; printf("\n")
#define EXIT_DEMUX_FUN(x) printf("HDI_DEMUX: Exit  :%s ",__FUNCTION__); printf x; printf("\n")
#else
#define ENTER_DEMUX_FUN(x)  {}
#define EXIT_DEMUX_FUN(x) {}
#endif
#if defined( HDI_DEMUX_DBG_MSG_ON ) || defined( HDI_DEMUX_DBG_ALL_ON )
#define HDI_DEMUX_DBG_MSG(x)  printf("HDI_DEMUX: %d : %s -> %s()  - INF -", __LINE__, __FILE__,__FUNCTION__); printf x; printf("\n")
#else
#define HDI_DEMUX_DBG_MSG(x) {}
#endif
#if defined( HDI_DEMUX_DBG_ERR_ON ) || defined( HDI_DEMUX_DBG_ALL_ON )
#define HDI_DEMUX_DBG_ERR(x)  printf("HDI_DEMUX: %d : %s -> %s() - ERR - ", __LINE__, __FILE__,__FUNCTION__); printf x; printf("\n")
#else
#define HDI_DEMUX_DBG_ERR(x) {}
#endif


/************************ Tuner Debugs *****************************/
#if defined( HDI_TUNER_CALL_TRACE ) || defined( HDI_TUNER_DBG_ALL_ON )
#define ENTER_TUNER_FUN(x)  printf("HDI_TUNER: Enter :%s  ",__FUNCTION__); printf x; printf("\n")
#define EXIT_TUNER_FUN(x) printf("HDI_TUNER: Exit  :%s ",__FUNCTION__); printf x; printf("\n")
#else
#define ENTER_TUNER_FUN(x) {}
#define EXIT_TUNER_FUN(x) {}
#endif

#if defined( HDI_TUNER_DBG_MSG_ON ) || defined (HDI_TUNER_DBG_ALL_ON )
#define HDI_TUNER_DBG_MSG(x)  printf("HDI_TUNER: %d : %s -> %s() - INF - ", __LINE__, __FILE__,__FUNCTION__); printf x; printf("\n")
#else
#define HDI_TUNER_DBG_MSG(x) {}
#endif

#if defined( HDI_TUNER_DBG_ERR_ON ) || defined( HDI_TUNER_DBG_ALL_ON )
#define HDI_TUNER_DBG_ERR(x)  printf("HDI_TUNER: %d : %s -> %s() - ERR - ", __LINE__, __FILE__,__FUNCTION__); printf x; printf("\n")
#else
#define HDI_TUNER_DBG_ERR(x) {}
#endif

/************************ MS wrapper Debugs *****************************/
#if defined( HDI_MS_DEBUG_CALL_TRACE ) || defined( HDI_MS_DBG_ALL_ON )
#define ENTER_MS_FUN(x)  printf("HDI_MS: Enter :%s  ",__FUNCTION__); printf x; printf("\n")
#define EXIT_MS_FUN(x) printf("HDI_MS: Exit  :%s ",__FUNCTION__); printf x; printf("\n")
#else
#define ENTER_MS_FUN(x) {}
#define EXIT_MS_FUN(x) {}
#endif
#if defined( HDI_MS_DBG_MSG_ON ) || defined( HDI_MS_DBG_ALL_ON )
#define HDI_MS_DBG_MSG(x)  printf("HDI_MS: %d : %s -> %s() - INF - ", __LINE__, __FILE__,__FUNCTION__); printf x; printf("\n")
#else
#define HDI_MS_DBG_MSG(x) {}
#endif
#if defined( HDI_MS_DBG_ERR_ON ) || defined( HDI_MS_DBG_ALL_ON )
#define HDI_MS_DBG_ERR(x)  printf("HDI_MS: %d : %s -> %s() - INF - ", __LINE__, __FILE__,__FUNCTION__); printf x; printf("\n")
#else
#define HDI_MS_DBG_ERR(x) {}
#endif


#define HDI_RECORD_CALL_TRACE
#define HDI_RECORD_DBG_ALL_ON
#define HDI_RECORD_DBG_MSG_ON
#define HDI_RECORD_DBG_ERR_ON

/************************ Record Debugs *****************************/
#if defined( HDI_RECORD_CALL_TRACE ) || defined (HDI_RECORD_DBG_ALL_ON)
#define ENTER_RECORD_FUN(x)  printf("HDI_RECORD: Enter :%s  ",__FUNCTION__); printf x; printf("\n")
#define EXIT_RECORD_FUN(x)  printf("HDI_RECORD: Exit :%s  ",__FUNCTION__); printf x; printf("\n")
#else
#define ENTER_RECORD_FUN(x) {}
#define EXIT_RECORD_FUN(x) {}
#endif
#if defined( HDI_RECORD_DBG_MSG_ON ) || defined (HDI_RECORD_DBG_ALL_ON)
#define HDI_RECORD_DBG_MSG(x)  printf("HDI_RECORD: %d : %s -> %s() - INF - ", __LINE__, __FILE__,__FUNCTION__); printf x; printf("\n")
#else
#define HDI_RECORD_DBG_MSG(x) {}
#endif
#if defined( HDI_RECORD_DBG_ERR_ON ) || defined (HDI_RECORD_DBG_ALL_ON)
#define HDI_RECORD_DBG_ERR(x)  printf("HDI_RECORD: %d : %s -> %s() - ERR - ", __LINE__, __FILE__,__FUNCTION__); printf x; printf("\n")
#else
#define HDI_RECORD_DBG_ERR(x) {}
#endif


/************************ Playback Debugs *****************************/
#if defined( HDI_PLAYBACK_CALL_TRACE ) || defined (HDI_PLAYBACK_DBG_ALL_ON)
#define ENTER_PLAYBACK_FUN(x)  printf("HDI_PLAYBACK: Enter :%s  ",__FUNCTION__); printf x; printf("\n")
#define EXIT_PLAYBACK_FUN(x) printf("HDI_PLAYBACK: Exit  :%s ",__FUNCTION__); printf x; printf("\n")
#else
#define ENTER_PLAYBACK_FUN(x) {}
#define EXIT_PLAYBACK_FUN(x) {}
#endif
#if defined( HDI_PLAYBACK_DBG_MSG_ON ) || defined (HDI_PLAYBACK_DBG_ALL_ON)
#define HDI_PLAYBACK_DBG_MSG(x)  printf("HDI_PLAYBACK: %d : %s -> %s() - INF - ", __LINE__, __FILE__,__FUNCTION__); printf x; printf("\n")
#else
#define HDI_PLAYBACK_DBG_MSG(x) {}
#endif
#if defined( HDI_PLAYBACK_DBG_ERR_ON ) || defined (HDI_PLAYBACK_DBG_ALL_ON)
#define HDI_PLAYBACK_DBG_ERR(x)  printf("HDI_PLAYBACK: %d : %s -> %s() - ERR - ", __LINE__, __FILE__,__FUNCTION__); printf x; printf("\n")
#else
#define HDI_PLAYBACK_DBG_ERR(x) {}
#endif



/* define/undef DBG_MSG/ERR/ASSERT_ON to switch on/off debug messages for this module */
#ifdef DBG_MSG_ON
#define DBG_MSG(x)      {printf x;} WAIT();
#else
#define DBG_MSG(x)
#endif


#ifdef DBG_ERR_ON
#define DBG_ERR(x)      {printf x;} WAIT();
#else
#define DBG_ERR(x)
#endif
#ifdef DBG_IP_ON
#define DBG_IP(x)      {printf x;} WAIT();
#else
#define DBG_IP(x)
#endif
#ifdef DBG_ASSERT_ON
#define DBG_ASSERT(x)   if(x == 0) \
                        { \
                            printf("ASSERTED on line %u of %s\n", \
                                __LINE__, __FILE__); WAIT(); \
                            for(;;) sleep(1000); \
                        }
#define DBG_ASSERT_ERRNO(x) if(x == 0) \
                            { \
                                printf("ASSERTED on line %u of %s, errno %u\n", \
                                    __LINE__, __FILE__, errno); WAIT(); \
                                for(;;) sleep(1000); \
                            }
#else
#define DBG_ASSERT(x)
#define DBG_ASSERT_ERRNO(x)
#endif
#ifdef DBG_IOCTL_ON
int DEBUG_open(const char *path, int oflag,...);
int DEBUG_close(int fildes);
int DEBUG_ioctl(int fildes, int request, ...);
int DEBUG_poll(struct pollfd pollfds[], nfds_t num_fd, int to);
int DEBUG_iCDIP_open(const char *path, int oflag,...);
int DEBUG_iCDIP_close(int fildes);
int DEBUG_iCDIP_ioctl_immediate(int fildes, int request, ...);
int DEBUG_iCDIP_ioctl_wait(int fildes, int request, ...);
#define OPEN DEBUG_open
#define CLOSE DEBUG_close
#define POLL DEBUG_poll
#define IOCTL DEBUG_ioctl
#define iCDIP_OPEN DEBUG_iCDIP_open
#define iCDIP_CLOSE DEBUG_iCDIP_close
#define iCDIP_IOCTL_WAIT DEBUG_iCDIP_ioctl_wait
#define iCDIP_IOCTL_IMMEDIATE DEBUG_iCDIP_ioctl_immediate
#else
#define OPEN open
#define CLOSE close
#define POLL poll
#define IOCTL ioctl
#define iCDIP_OPEN iCDIP_open
#define iCDIP_CLOSE iCDIP_close
#define iCDIP_IOCTL_WAIT iCDIP_ioctl_wait
#define iCDIP_IOCTL_IMMEDIATE iCDIP_ioctl_immediate
#endif

#ifdef DBG_MALLOC_ON
void *DEBUG_malloc(size_t size);
void DEBUG_free(void *p);
void *DEBUG_calloc(size_t nobj, size_t size);
void *DEBUG_realloc(size_t nobj, size_t size);
#define MALLOC DEBUG_malloc
#define FREE DEBUG_free
#define CALLOC DEBUG_calloc
#define REALLOC DEBUG_realloc
#else
#define MALLOC malloc
#define FREE free
#define CALLOC calloc
#define REALLOC realloc
#endif



#define IAMHERE printf("%s %d\n",__FILE__,__LINE__);
#endif /* HDIDEBUG_H_INCLUDED */
