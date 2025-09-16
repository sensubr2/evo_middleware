/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Porting layer header file

\*****************************************************************************/

#ifndef MS_PORT_CE_INFO_H
#define MS_PORT_CE_INFO_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* project include files */
#include "ms_types.h"
#include "chunk_stat.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define MS_PORT_CE_INFO_HANDLE_INVALID 0

typedef XULONG MS_PORT_CE_INFO_HANDLE;

typedef enum _MS_PORT_CE_INFO_CONTENT_STATUS
{
    MS_PORT_CE_INFO_CONTENT_STATUS_INVALID = 0,  /*!< @brief Invalid value (don't use it)*/  
    MS_PORT_CE_INFO_CONTENT_STATUS_STARTING,     /*!< @brief Got MS_PORT_CE_INFO_UPDATE_CE_ADD request */
    MS_PORT_CE_INFO_CONTENT_STATUS_STARTED,      /*!< @brief The CE starts to record (got first CNP) */
    MS_PORT_CE_INFO_CONTENT_STATUS_COMPLETED,    /*!< @brief The CE was completely recorded successfully */
    MS_PORT_CE_INFO_CONTENT_STATUS_STOPPING,     /*!< @brief Sent MS_PORT_CE_INFO_UPDATE_CE_REMOVE request, wait for callback */
    MS_PORT_CE_INFO_CONTENT_STATUS_STOPPED,      /*!< @brief The CE is no longer being recorded, as per client request */
    MS_PORT_CE_INFO_CONTENT_STATUS_FILES_CLOSED, /*!< @brief The CE recording files are now closed */
    MS_PORT_CE_INFO_CONTENT_STATUS_ERROR,        /*!< @brief an error has occurred that prevents recording the CE */
    MS_PORT_CE_INFO_CONTENT_STATUS_LAST          /*!< @brief Last value (don't use it) */

} MS_PORT_CE_INFO_CONTENT_STATUS;


typedef enum _MS_PORT_CE_INFO_UPDATE_CE   
{
    MS_PORT_CE_INFO_UPDATE_CE_INVALID = 0, /*!< @brief Invalid value (don't use it)*/  
    MS_PORT_CE_INFO_UPDATE_CE_ADD,         /*!< @brief Add the CE to the list of CEs to record */
    MS_PORT_CE_INFO_UPDATE_CE_REMOVE,      /*!< @brief Remove the CE from the list of CEs to record */
    MS_PORT_CE_INFO_UPDATE_CE_LAST         /*!< @brief Last value (don't use it)*/

} MS_PORT_CE_INFO_UPDATE_CE;

typedef enum _MS_PORT_CE_INFO_STATUS
{
    MS_PORT_CE_INFO_STATUS_OK = 0,
    MS_PORT_CE_INFO_STATUS_NOT_NEEDED, /*!< @brief no need to perform the requested action */
    MS_PORT_CE_INFO_STATUS_ERROR
} MS_PORT_CE_INFO_STATUS;

/* callback function to MS for notifying that the session was opened or closed */
typedef void (*MS_PORT_CE_INFO_SessionNfy)(MS_PORT_CE_INFO_HANDLE    handle,
				   XBOOL              is_opened,
				   void*              p_user_data,
				   MS_PORT_CE_INFO_STATUS    status);

/* callback function to MS for updating that a cid should be added/removed
   from the list of CIDs to be recorded */
/* NOTE: file_name and file_size are valid only in ADD operation,
   and should be NULL otherwise */
typedef void (*MS_PORT_CE_INFO_ContentEventUpdate)(MS_PORT_CE_INFO_HANDLE     handle,
					   XULONG              cid,
					   void*               p_user_data,
					   MS_PORT_CE_INFO_UPDATE_CE  update_operation,
					   XI64                *file_size,
					   XUCHAR                *file_name);


PUBFUNC MS_PORT_CE_INFO_STATUS MS_PORT_CE_INFO_OpenSession(
    _in_  XCONNECTION                xcon,
    _in_  MS_PORT_CE_INFO_SessionNfy         session_nfy_func,
    _in_  MS_PORT_CE_INFO_ContentEventUpdate ce_update_func,
    _in_  void*                      p_user_data,
    _in_  XBOOL                      is_during_reset);

PUBFUNC MS_PORT_CE_INFO_STATUS MS_PORT_CE_INFO_CloseSession(
    _in_ MS_PORT_CE_INFO_HANDLE handle,
    _in_ XBOOL                  is_during_reset);


PUBFUNC MS_PORT_CE_INFO_STATUS MS_PORT_CE_INFO_NotifyCeStatus(
    _in_ MS_PORT_CE_INFO_HANDLE    handle, 
    _in_ XULONG             cid,
    _in_ MS_PORT_CE_INFO_CONTENT_STATUS ce_status);

#endif /* MS_PORT_CE_INFO_H */


