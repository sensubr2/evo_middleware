/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV
*  Task/Module Name    :  xerror - error handling
*  File Name           :  xerror.h
*  Author              :  Michal Kastner
*  Originated          :  21/07/04
*  Description         :  This header file defines macros for a convinient error handling.
                          It should be part of xdebug.h
******************************************************************************/
#ifndef _XERROR_H_
#define _XERROR_H_

#include "xdebug.h"

#define EXIT_XERR_OK_GO(xstatus) \
        { if (xstatus != XSTATUS_OK) \
          { \
            XDEBUG_TRACE1_2("(%d) return %d", __LINE__, xstatus); \
          } \
        }

#define XPORTING_XERR_OK_GO(nds_status, xstatus) \
        { \
            if (nds_status != X_NDS_OS_STATUS_OK) \
            { \
                xstatus = XSTATUS_ERROR; \
            } \
            XERR_OK_GO( xstatus ); \
        }

#define XPORTING_EXIT_XERR_OK_GO(nds_status, xstatus) \
        { \
            if (nds_status != X_NDS_OS_STATUS_OK) \
            { \
                xstatus = XSTATUS_ERROR; \
            } \
            EXIT_XERR_OK_GO( xstatus ); \
        }

#endif
