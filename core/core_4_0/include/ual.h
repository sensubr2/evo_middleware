/*****************************************************************************
*  Copyright (c) 2011  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  UAL
*  File Name           :  ual.h
*  Author              :  Thangarasu K
*  Originated          :  01Aug2011
*
*  Description         :  usb abstraction file
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.51  $$Author:   thangarasuk  $$Date:   Dec 10 2011 10:56:56  $
*
******************************************************************************/

#ifndef _UAL_INCLUDED
#define _UAL_INCLUDED


/* from core to jungo */

/* ACM/ USB Modem Functions! */
typedef struct tag_packet_transfer_params
{
    UBYTE  *write_p;
    USHORT main_transfer_size;
    UBYTE  *buffer_start_p;
    USHORT additional_transfer_size;

} UAL_PACKET_TRANSFER_PARAMS;

typedef struct tag_ual_command_param
{
    UBYTE           command_id;
    UBYTE           *input_command;
    USHORT          in_data_length;
    UBYTE           *exp_response;
    USHORT          response_length;
    UBYTE           *act_response;
    USHORT          act_response_length;

} UAL_COMMAND_PARAM;

typedef USHORT (*GetRxBuffer)(USHORT length, UAL_PACKET_TRANSFER_PARAMS *buffer_params_p);
typedef USHORT (*RxComplete) (USHORT num_bytes_transferred);

typedef USHORT (*TxComplete)(TAG request_tag, UBYTE event_qualifier);

typedef USHORT (*CmdComplete)(USHORT status, UAL_COMMAND_PARAM *command_param);


/* ECM */

typedef struct tagGSMConnParam
{
    char *apn_name;
    char *user_name;
    char *password;
    char *dial_string;
}GSM_CONN_PARAM;



#endif /* !_UAL_INCLUDED */

