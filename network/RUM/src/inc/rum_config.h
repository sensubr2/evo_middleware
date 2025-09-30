/*****************************************************************************
*  Copyright (c) 2011  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             : Evolution
*  Task/Module Name         : Rmote UI Manager
*  File Name                : rum_private.h
*  Author                   : Sujit P
*  Originated               :
*
*  Description              :  Header file with data structures and calls internal to Remote Ui Manager
*
******************************************************************************/

#ifndef __INC_CONFIG_RUM__
#define __INC_CONFIG_RUM__

#include "rum.h"
#include "rum_common.h"
#include "rum_protocol.h"

typedef enum RUM_CONFIG_TYPE_TAG
{
    RUM_CONFIG_TYPE_UNDEF,
    RUM_CONFIG_TYPE_PORT,
    RUM_CONFIG_TYPE_UIID,
    RUM_CONFIG_TYPE_UINAME,
    RUM_CONFIG_TYPE_UIDESC,
    RUM_CONFIG_TYPE_UI_APP_ID,
    RUM_CONFIG_TYPE_UIPROTO,
    RUM_CONFIG_TYPE_UIPROTO_NAME,
    RUM_CONFIG_TYPE_KEY_SUPPORT,
    RUM_CONFIG_TYPE_FRAME_BUFFER_SUPPORT,
    RUM_CONFIG_TYPE_AUTH,
    RUM_CONFIG_TYPE_MAX_CONN,
    RUM_CONFIG_TYPE_TIMEOUT,
    RUM_CONFIG_TYPE_FIFO_FILE_NAME
}RUM_CONFIG_TYPE;

typedef struct RUM_CONFIG_TAG{
    uint32_t                  port_number;            /** Port number for VNC server */
    char                      uiID[MAX_LABEL_CONFIG_FIELD_LEN];                   /** STB Serial Number */
    char                      ui_name[MAX_LABEL_CONFIG_FIELD_LEN];
    char                      ui_description[MAX_LABEL_CONFIG_FIELD_LEN];
    char                      ui_app_id[MAX_LABEL_CONFIG_FIELD_LEN];
    char                      ui_protocol_name[MAX_LABEL_CONFIG_FIELD_LEN];
    RUM_Protocol              ui_protocol;
    bool                      key_input_support;
    bool                      framebuff_support;
    bool                      configReadComplete;
    bool                      authorization;
    uint32_t                  max_con;
    uint32_t                  conn_timeout;
    char                      fifo_file_name[MAX_LABEL_CONFIG_FIELD_LEN];
}RUM_CONFIG;


/*--------------------------------------------
             RUM_ConfigRead
--------------------------------------------*/
/*!
    \brief
         Read parameters for RUM config file

    \param[in] void
    \return RUM_CONFIG_STATUS_OK / RUM_CONFIG_STATUS_NOT_OK
*/
RUM_STATUS RUM_ConfigRead(void);

/******************************************************************************
 *  Function Name : RUM_ConfigGetValue
 *****************************************************************************/
 /*!
 *  \brief        : RUM_ConfigGetValue - get config value for type
 *  \param[in]    : config_type
 * \param[out]     : configVal
 *
 *  \return       : RUM_CONFIG_STATUS_OK/ RUM_CONFIG_STATUS_NOT_OK.
 *
 *****************************************************************************/

RUM_STATUS RUM_ConfigGetValue(RUM_CONFIG_TYPE config_type, void **configVal);

#endif
