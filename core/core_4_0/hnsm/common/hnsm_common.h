/*
    Copyright (c) NDS Limited 2013

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the license that you have entered into with NDS Limited.
    Use of this material without an express license from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef __INC_HNSM_COMMON__
#define __INC_HNSM_COMMON__

typedef enum hnsm_mgw_status
{
    HNSM_MGW_STATUS_UNDEF         = 0x00000000,
    HNSM_MGW_STATUS_SIGNAL_LOCKED        = 0x00000001,
    HNSM_MGW_STATUS_SIGNAL_NOT_LOCKED    = 0x00000002,
    HNSM_MGW_STATUS_END           = 0xFFFFFFFF
}HNSM_MGW_STATUS;

typedef enum  _CA_DRM_ACTION_STATUS
{
    CA_DRM_ACTION_STATUS_SUCCESS = 0,
    CA_DRM_ACTION_STATUS_PENDING
}CA_DRM_ACTION_STATUS;

typedef struct _HNSM_CADRM_STATUS
{
    ULONG ca_viewing_problem;
    ULONG drm_viewing_problem;
    ULONG ca_card_error;
    CA_DRM_ACTION_STATUS ca_drm_action_status;
}HNSM_CADRM_STATUS;

#define OFP_SOURCE_NONE    (0)
#define OFP_SOURCE_EMM     (1)
#define OFP_SOURCE_ECM     (2)

#define MAX_OFP_TEXT_LENGTH 9
#define OFP_REGION_DATA_LENGTH 11

typedef enum  _FINGER_PRINT_ACTION_STATUS
{
    FINGER_PRINT_ACTION_STATUS_INVALID = 0,
    FINGER_PRINT_ACTION_STATUS_PENDING, /*Finger print is cached to process after valid xconnection*/
}FINGER_PRINT_ACTION_STATUS;

/*This structure introduced for IPC, to hold finger print data*/
typedef struct _HNSM_CADRM_FINGER_PRINT
{
 UBYTE finger_print_status;

 UBYTE ofp_source;                           /* OFP From ECM/EMM, not to store in recording,
                                              * will be sent to IP Client to decide FP Display priority */
 UBYTE ofp_active;                           /* Finger Print 0 - Off, 1 - on */
 UBYTE region_data[OFP_REGION_DATA_LENGTH];  /* Finger Print Degion Data */
 UBYTE text_length;                          /* Finger Print Text Length */
 UBYTE text[MAX_OFP_TEXT_LENGTH];            /* Finger Print Text */

}HNSM_CADRM_FINGER_PRINT;

typedef enum _PARENTAL_RATING_ACTION_STATUS
{
    PARENTAL_RATING_ACTION_STATUS_SUCCESS = 0,
    PARENTAL_RATING_ACTION_STATUS_PENDING
}PARENTAL_RATING_ACTION_STATUS;

typedef struct _HNSM_PR_STATUS
{
    UBYTE par_rat;
    PARENTAL_RATING_ACTION_STATUS parental_rating_status;
}HNSM_PR_STATUS;

/* Enumerations for service list source types */
typedef enum _HNSM_SERVICE_LIST_SOURCE
{
    HNSM_SL_SOURCE_HOME_NETWORK = 0x01
}HNSM_SERVICE_LIST_SOURCE;

/* Enumerations for service list status types */
typedef enum _HNSM_SERVICE_LIST_STATUS
{
    HNSM_SL_STATUS_NOT_AVAILABLE = 0x00,
    HNSM_SL_STATUS_SUCCESS = 0x01,
    HNSM_SL_STATUS_TIME_OUT = 0x02,
    HNSM_SL_STATUS_TIME_OUT_SAC_FAILURE = 0x03,
    HNSM_SL_STATUS_UPDATE = 0x04,
    HNSM_SL_STATUS_UNDEF = 0x05
}HNSM_SERVICE_LIST_STATUS;

/* Enumerations for Table Id Mask */
typedef enum _HNSM_SI_TABLE_ID_MASK
{
    HNSM_SI_NO_TABLE_ID_MASK            = 0x0000,
    HNSM_SI_NIT_TABLE_ID_MASK           = 0x0001,
    HNSM_SI_BAT_TABLE_ID_MASK           = 0x0002,
}HNSM_SI_TABLE_ID_MASK;

/*! \brief This enum for xconn state notified from SVM*/
typedef enum _HNSM_XCONN_STATE
{
    HNSM_XCONN_NOT_AVAILABLE,
    HNSM_XCONN_AVAILABLE,
    HNSM_XCONN_ALLOCATED,
    HNSM_XCONN_PENDING,
    HNSM_XCONN_CONFIGURED,
    HNSM_XCONN_ESTABLISHED,
    HNSM_XCONN_WAITING_CA,
    HNSM_XCONN_RUNNING
}HNSM_XCONN_STATE;

/*! \brief This structure contains Service List Update Information */
typedef struct _HNSM_SERVICE_LIST_UPDATE_INFO
{
    HNSM_SERVICE_LIST_SOURCE     source;
    HNSM_SERVICE_LIST_STATUS     status;
    HNSM_SI_TABLE_ID_MASK     table_mask;
}HNSM_SERVICE_LIST_UPDATE_INFO;

/* @} */

/*This structure is meant to transfer any information that needs to be transmitted from SVM for a xconnection*/
/*Further additions could be made to this struct; As of now, only xconn ID suffices.*/
typedef struct
{
    ULONG xconn_id;
    HNSM_XCONN_STATE xconn_state;
}HNSM_XCONN_ID_PAYLOAD;

STATUS HNSM_SVMSetXCONNState(ULONG xconnection, HNSM_XCONN_STATE xconn_state);

LONG HNSM_GetBMSInstanceID( void );

#endif      /* __INC_HNSM_LOG__ */

