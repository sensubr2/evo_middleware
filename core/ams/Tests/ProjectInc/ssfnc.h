/******************************************************************************/
/*			S E C U R E  S T O R E  A N D  F O R W A R D                      */
/******************************************************************************/
/*****************************************************************************
*  Copyright (c) 2005  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :         VERIFIER
*  Task/Module Name    :         SSF
*  File Name           :         ssfnc.h
*  Authors             :         Julia Rabinovich
*  Creation Date       :         11/09/2008
*  Description         :         SSF functionality extension for Native Clients
*
******************************************************************************/

typedef unsigned short SSF_NC_NOTIFY (int handle, int session_state,
                                  unsigned char *desc, int desc_length);

/* session state value */
#define SSF_NC_OPEN_SESSION_STATE       0
#define SSF_NC_CLOSE_SESSION_STATE      1


#define SSF_NC_GROUP_ID_DESC_TAG                    0x01
#define SSF_NC_DELAY_START_DESC_TAG                 0x02
#define SSF_NC_SESSION_TYPE_DESC_TAG                0x03
#define SSF_NC_SESSION_WINDOW_DESC_TAG              0x04
#define SSF_NC_SESSION_INFO_DESC_TAG                0x05
#define SSF_NC_SESSION_FORWARD_STATUS_DESC_TAG      0x06

/* descriptors */
/* GROUP_ID_descriptor {
	char		descriptor_tag;
	char		descriptor_length;
	char		group_id[4];
}
*/
#define SSF_NC_UNDEFINED_GROUP_ID       0xFFFF

/* DELAY_START_descriptor {
	char		descriptor_tag;
	char		descriptor_length;
	char		delay_before_session_start_in_seconds[4];
}
*/
/* SESSION_TYPE_descriptor {
	char		descriptor_tag;
	char		descriptor_length;
	char		type[4];
   Possible values:
    ---IMMEDIATE
    ---REGULAR
    ---HEADEND_REQUESTED
}*/

#define SSF_NC_IMMEDIATE_SESSION_TYPE           0x01
#define SSF_NC_REGULAR_SESSION_TYPE             0x02
#define SSF_NC_HEADEND_REQUESTED_SESSION_TYPE   0x03

/* SESSION_WINDOW_descriptor {
	char		descriptor_tag;
	char		descriptor_length;
	char		start_time_in_seconds[4];
   char		end_time_in_seconds[4];
   }*/

/* SESSION_INFO_descriptor {
	char		descriptor_tag;
	char		descriptor_length;
	char		max_num_of_retries[4];
	char		number_of_retries_left[4];
   }*/

/* SESSION_FORWARD_STATUS_descriptor {
	char		descriptor_tag;
	char		descriptor_length;
	char		forward_status;
   Possible values:
    ---DONE
    ---FAILED

   }*/

#define SSF_NC_FORWARD_STATUS_OK                    0x00
#define SSF_NC_FORWARD_STATUS_FAILED                0x01
