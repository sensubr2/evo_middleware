/*****************************************************************************
*  Copyright (c) 2018  : Cisco Systems.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :
*  File Name           :  logger_debug.h
*  Author              :
*
*  Description         :
*
******************************************************************************/
#ifndef __LOGGER_DEBUG_H__
#define __LOGGER_DEBUG_H__

// #define LOGGER_DEBUG

// #define LOGGER_RELEASE_DEBUG

/* TO SEE LOGS GENERATED ONLY FROM NotifyLoggingEvent(),
 * USE LOGGER_RELEASE_DEBUG */
#ifdef LOGGER_RELEASE_DEBUG
#include <stdio.h>

#define LOGGER_RELEASE_DBG(params)   do { printf("[LOGGER DBG:%s:%d] %s(): ", \
                                               __FILE__, __LINE__, __func__); \
                                          printf params; printf("\n"); \
                                          fflush(stdout); } while (0);
#endif // LOGGER_RELEASE_DBG

/* DEBUG LOG CONTROL */
#ifdef LOGGER_DEBUG
#include <stdio.h>

#define LOGGER_DBG(params)   do { printf("[LOGGER DBG:%s:%d] %s(): ", \
                                         __FILE__, __LINE__, __func__); \
                                  printf params; printf("\n"); \
                                  fflush(stdout); } while (0);

#define LOGGER_ERROR_DBG(params)  do { printf("[LOGGER ERROR:%s:%d] %s(): ", \
                                              __FILE__, __LINE__, __func__); \
                                       printf params; printf("\n"); \
                                       fflush(stdout); } while (0);

#define LOGGER_FATAL_DBG(params)  do { printf("[LOGGER FATAL:%s:%d] %s(): ", \
                                              __FILE__, __LINE__, __func__); \
                                       printf params; printf("\n"); \
                                       fflush(stdout); } while (0);

#define LOGGER_EXIT_DBG(params)   do { printf("[LOGGER EXIT :%s:%d] %s(): ", \
                                              __FILE__, __LINE__, __func__); \
                                       printf("\n"); \
                                       fflush(stdout); } while (0);

#define LOGGER_ENTRY_DBG(params)  do { printf("[LOGGER ENTRY:%s:%d] %s(): ", \
                                              __FILE__, __LINE__, __func__); \
                                       printf("\n"); \
                                       fflush(stdout); } while (0);

#define LOGGER_RELEASE_DBG(params)   do { printf("[LOGGER DBG:%s:%d] %s(): ", \
                                               __FILE__, __LINE__, __func__); \
                                          printf params; printf("\n"); \
                                          fflush(stdout); } while (0);

#else

#define LOGGER_DBG(params)
#define LOGGER_ERROR_DBG(params)
#define LOGGER_FATAL_DBG(params)
#define LOGGER_EXIT_DBG(params)
#define LOGGER_ENTRY_DBG(params)

#ifndef LOGGER_RELEASE_DBG
#define LOGGER_RELEASE_DBG(params)
#endif

#endif // LOGGER_DEBUG

#endif
