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
*  Task/Module Name    :         NATIVE CLIENT API
*  File Name           :         n3t060.h
*  Authors             :         Julia Rabinovich
*  Creation Date       :         11/09/2008
*  Description         :         This modules provides native clients with
*                               ability to register for the notifications as well as query data
*
******************************************************************************/
#ifndef N3T060_H
#define N3T060_H


#ifdef __cplusplus
extern "C" {
#endif

/*********************************************************************************/
/********************************************************************************/
/*                        NATIVE CLIENTS STATUS                          */
/********************************************************************************/
/********************************************************************************/
#define NC_STATUS_OK            (STATUS_OK)
#define NC_STATUS_FAIL          (STATUS_FAIL)
#define NC_STATUS_NOT_SUPPORTED (STATUS_FAIL + 1)

/********************************************************************************/
/********************************************************************************/
/*                        NATIVE CLIENTS NOTIFICATIONS                          */
/********************************************************************************/
/********************************************************************************/
typedef unsigned short NC_NOTIFY (int           handle,
                                  int           state,
                                  unsigned char *desc,
                                  int           desc_length);

typedef struct
{
    NC_NOTIFY   *notify; /* callback function specific for the notification type*/
    void    *param1;
    int     param2;
}NC_NOTIFICATION;


#define X_NC_NP_NOTIFICATON_TYPE                1
#define X_NC_SSF_NOTIFICATON_TYPE               2
#define X_NC_CA_CALLBACK_NOTIFICATON_TYPE       3
#define X_NC_PROJECT_NOTIFICATON_TYPE           4
#define X_NC_OWM_TYPE                           5


int X_NativeClient_Register (int                notification_type,
                             NC_NOTIFICATION    *notification,
                             int                num_notification,
                             int                *handle);
/*   Returned handle will be passed as a parameter in each notification callback */
/*   The function returns STATUS_OK or STATUS_FAIL */

int X_NativeClient_Unregister (int handle);
/*   The function returns STATUS_OK or STATUS_FAIL */


/*--------------------------------------------------------------
      X_NC_CA_CALLBACK_NOTIFICATON_TYPE definitions block start
---------------------------------------------------------------*/
/* session state value */
#define NC_CA_CALLBACK_ATTEMPT_STARTED    0
#define NC_CA_CALLBACK_ATTEMPT_FINISHED    1

/* descriptors */
#define NC_CA_CALLBACK_ATTEMPT_RESULT_DESC_TAG   0x01
#define NC_CA_CALLBACK_SLOT_DESC_TAG		 0x02

/*  descriptor format */
/* NC_CA_CALLBACK_ATTEMPT_RESULT_DESCRIPTOR
byte 0:  tag (NC_CA_CALLBACK_ATTEMPT_RESULT_DESC_TAG)
byte 1:  len
byte 2   callback_result- can be set to one of the values defined below
*/
/* callback results */
#define NC_CA_CALLBACK_ATTEMPT_SUCCEEDED             0x00
#define NC_CA_CALLBACK_ATTEMPT_FAILED                0x01
#define NC_CA_CALLBACK_ATTEMPT_IN_PROGRESS           0x02
/* NC_CA_CALLBACK_SLOT_DESCRIPTOR
byte 0:  tag (NC_CA_CALLBACK_SLOT_DESC_TAG)
byte 1:  len
byte 2   slot_type - can be set to one of the values defined below
*/
/* callback slot type */
#define NC_CA_CALLBACK_MONTHLY_SLOT				0x03


/*--------------------------------------------------------------
 X_NC_CA_CALLBACK_NOTIFICATON_TYPE definitions block end
---------------------------------------------------------------*/

/*--------------------------------------------------------------
 X_NC_SSF_NOTIFICATON_TYPE definitions block start
---------------------------------------------------------------*/
/* session state value */
#define SSF_NC_OPEN_SESSION_STATE       0
#define SSF_NC_CLOSE_SESSION_STATE      1
#define SSF_NC_INIT_COMPLETE_STATE      2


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
    ---SSF_NC_IMMEDIATE_SESSION_TYPE
    ---SSF_NC_REGULAR_SESSION_TYPE
    ---SSF_NC_HEADEND_REQUESTED_SESSION_TYPE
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
	char		attempt_type[4];
	Possible values:
	---SSF_NC_REGULAR_ATTEMPT
	---SSF_NC_RETRY_ATTEMPT
		
   }*/
#define SSF_NC_REGULAR_ATTEMPT           0x01
#define SSF_NC_RETRY_ATTEMPT             0x02

/* SESSION_FORWARD_STATUS_descriptor {
	char		descriptor_tag;
	char		descriptor_length;
	char		forward_status[4];
   Possible values:
    ---SSF_NC_FORWARD_STATUS_OK
    ---SSF_NC_FORWARD_STATUS_FAILED

   }*/

#define SSF_NC_FORWARD_STATUS_OK                    0x00
#define SSF_NC_FORWARD_STATUS_FAILED                0x01
/*--------------------------------------------------------------
 X_NC_SSF_NOTIFICATON_TYPE definitions block end
---------------------------------------------------------------*/


/********************************************************************************/
/********************************************************************************/
/*                                                                              */
/*                        NATIVE CLIENTS QUERIES                                */
/********************************************************************************/
/********************************************************************************/
int X_NativeClient_CaDataExchange
                                (int            request_id,
                                 unsigned char  *in_desc,
                                 int            in_desc_len,
                                 unsigned char  *out_desc,
                                 int            *out_desc_len);
/*
	[in] request_id - ID of the request
	[in] in_desc - input descriptors array. Should be set to NULL if no input is supplied
	[in] in_desc_len - input descriptors length. Should be set to zero if no input is supplied
	[out] out_desc - output descriptors array. Should be set to NULL if no output is required
	[in, out] out_desc_len - output descriptors length.
				Should be set to the length of the supplied out_desc array as an input parameter.
				As an output parameter will be set to the actual size of the out_desc array

  The function returns STATUS_OK or STATUS_FAIL
*/

/* supported request IDs*/
#define NC_CA_REC_COMPATIBILITY_INFO_REQUEST_ID             1
#define NC_CA_REC_COMPATIBILITY_VALIDATION_REQUEST_ID       2
#define NC_CA_DATA_PURGE_CLIENT_ID_REQUEST_ID               3
#define NC_CA_DATA_GET_TMS_REQUEST_ID                       4

/* descriptors tag */
#define NC_CA_REC_COMPATIBILITY_INFO_DESC_TAG           0x10
#define NC_CA_REC_COMPATIBILITY_VALIDATION_DESC_TAG     0x11
#define NC_CA_DATA_CLIENT_ID_DESC_TAG                   0x12

/* The maximum buffer size required for storage of out_desc descriptors used for
the request NC_CA_REC_COMPATIBILITY_INFO_REQUEST_ID*/
#define   NC_CA_REC_COMPATIBILITY_INFO_MAX_LENGTH             16


/* descriptors used for request:
1) NC_CA_REC_COMPATIBILITY_INFO_REQUEST_ID :
    in:
       	    None.
    out:
            if out_desc is NULL, out_desc_len is set to the required buffer size  (length query)
            Otherwise, NC_CA_REC_COMPATIBILITY_INFO_DESC

2) NC_CA_REC_COMPATIBILITY_VALIDATION_REQUEST_ID
    in:
            NC_CA_REC_COMPATIBILITY_INFO_DESCRIPTOR
    out:
            if out_desc is NULL, out_desc_len is set to the required buffer size  (length query)
            Otherwise, NC_CA_REC_COMPATIBILITY_VALIDATION_DESC_TAG

3) NC_CA_DATA_PURGE_CLIENT_ID_REQUEST_ID
    in: 
            NC_CA_DATA_CLIENT_ID_DESC
    out: 
            None
*/

/*  descriptor format */
/* NC_CA_REC_COMPATIBILITY_INFO_DESCRIPTOR
byte 0:  tag (NC_CA_REC_COMPATIBILITY_INFO_DESC_TAG)
byte 1:  len
byte 2->:  data
*/
/* NC_CA_REC_COMPATIBILITY_VALIDATION_DESCRIPTOR
byte 0:  tag (NC_CA_REC_COMPATIBILITY_VALIDATION_DESC_TAG)
byte 1:  len
byte 2:  validation result - can be set to one of the values defined below
*/
/* validation result values */
#define NC_CA_IS_COMPATIBLE           0x01
#define NC_CA_IS_NOT_COMPATIBLE       0x00
#define NC_CA_UNKNOWN_COMPATIBILITY   0x02

/* NC_CA_DATA_CLIENT_ID_DESCRIPTOR
byte 0:  tag (NC_CA_DATA_CLIENT_ID_DESC_TAG)
byte 1:  len
byte 2-5:  client_id coded as MSBF
*/

/*--------------------------------------------------------------
X_NC_PROJECT_NOTIFICATON_TYPE definitions block start
---------------------------------------------------------------*/
/* descriptors */
#define NC_PROJECT_NOTIFICATION_DESC_TAG   0x01

/* OWM descriptors */
#define OWM_BLOB_DESC_TAG        0x01
#define OWM_ID_DESC_TAG          0x02
#define OWM_SESSION_INFO_TAG     0x03     

#ifdef __cplusplus
}
#endif

#endif
