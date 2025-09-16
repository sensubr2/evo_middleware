/*****************************************************************************
*  Copyright (c) 2004  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : DirecTV   
*  Task/Module Name    : DBMan   
*  File Name           : notifctl.h   
*  Author              : Neil H. Thomas   
*  Creation Date       : Jan 07 2004
*
*  Description         : Defines client interface to notification control   
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.12  $$Author:   cerqueia  $$Date:   Dec 04 2006 10:43:06  $
*
******************************************************************************/

#ifndef NOTIFCTL_H
#define NOTIFCTL_H

#include "ca_core.h"

#ifdef CLOSED_CAPTIONS_USED
/**
The structure  describes the service descriptor. 
@param language	ISO 639 language descriptors
@param service_ID	The CC service ID
@param service_type	The CC service type: 0x00 = line-21 (608) captions. 0x01 = ATSC (708) captions
@param easy_read	0 off , 1 = on
@param aspect_ratio	Describes the screen format.   When set to 0 defines 4:3 format or, optionally, centred within a 16:9 format
  When set to 1 defines 16:9 format
*/
typedef struct cc_service_desc_ev 
 {
    ISO639    language;
    UBYTE     service_ID;       
    UBYTE     service_type;
    UBYTE     easy_read;
    UBYTE     aspect_ratio;
 } CC_SERVICE_DESC_EV;
/** the maximum service descriptors */
#define CC_SERVS_MAX_EV     (16u)
#endif

#if 0
/* CORE_RequestNotification() returns this if the request was not serviced correctly */
#define INVALID_REQ_HANDLE  (0x00u)

/* the following is used with the return value of CORE_GetRequestStatus() 
 * the request status should be AND'd with the following to determine the status
 */
#define DATA_AVAILABLE      (0x01u)
#define DATA_NEW_VERSION    (0x02u)
#define DATA_ERROR          (0x04u)
#define DATA_NOT_OBTAINABLE (0x08u)

/* for now assume that a max. number of 16 components can be associated with a channel */
#define MAX_NUM_ES          (256u)

/* the following flags are set in the changed_flags member of EVENT_DEFN to indicate
  which fields have changed.
 */
#define ES_VALID      (0x01u)
#define EVENT_CHANGED (0x02u)
#define PR_CHANGED    (0x04u)
#define CGMS_CHANGED  (0x08u)
#define SCIDS_CHANGED (0x10u)

/* Define size of PIP */
#define PIP_BUFFER_SIZE (127)

/* APG ICD states that max service label length is 15 (+ 1 for null terminator) */
#define MAX_SERVICE_LABEL_LEN  (64) /* CQ44466 Increased from 16 to allow for truncation */

/* define types of data that can be requested.
 * for now it is assumed that there is a one to one mapping between requested data
 * and the provider.
 */

typedef enum {
    PIP=0,
    EVENT_DEFINITION,
#ifdef A3
    FECM,
#endif /* A3 */        
    LAST_APG_DATA_TYPE
} APG_DATA_TYPE;

/* define instance types */

typedef union {
    /* used by EVENT_DEFINITION */
    ULONG          service_id;

    /* used by PIP */
    struct 
    {    
        CHAN_EVENT_REF              event;
    }pip;   
    
#ifdef A3
    /* used by FECM (A3 only) */
    struct 
    {
        CHAN_EVENT_REF              event;
        UBYTE                       cam_gen_bits;
    } fecm;
#endif /* A3 */
} APG_DATA_INSTANCE;

/* the following define the details of the available components */
typedef struct es_info
{
    USHORT  es_scid; /* For A3 this can hold a PID as well as a SCID */
#ifdef A3_TUNING
    USHORT  ecm_pid; /* For A3 we can also have an ECM PID */
#endif
    UBYTE   stream_type;
    UBYTE   language[3];                           /* only applicable to audio streams */
    UBYTE   service_label[MAX_SERVICE_LABEL_LEN];  /* only applicable to audio streams */
} ES_INFO;

/* list of comonents (Elementart Streams) associated with a channel */
typedef struct
{
    USHORT   num_es;    /* number of ES_INFO elements */
    ES_INFO *es;        /* APIPseudoMalloc'd memory to be treated as an array of ES_INFO elements */
} ES_LIST;

/* copy protection information */
typedef struct
{
    BOOLEAN analogue_image_constrained; /* TRUE if component output resolition is to be constrained */
    BOOLEAN HDCP_required;              /* TRUE if HDCP is required to view event */
} COPY_PROTECTION;

/* contains all relevant information pertaining to the current event on a particular channel */
typedef struct
{
    ES_LIST              es_list;     /* SCIDs etc. of channel */
    CHAN_EVENT_REF       event_ref;
    CA_DIMENSION_RATINGS parental_ratings;
    UBYTE                cgms; 
    COPY_PROTECTION      copy_protection;
    UBYTE                changed_flags;
#ifdef CLOSED_CAPTIONS_USED
    CC_SERVICE_DESC_EV   ccdesc[CC_SERVS_MAX_EV];
#endif
} EVENT_DEFN;

/* PIP information */
typedef struct
{
    UBYTE pip_buffer[PIP_BUFFER_SIZE];
    ULONG pip_id;
} PIP_DATA;

/* types used when accessing requested data */

#ifdef A3
struct section;
#endif 

typedef union
{
    EVENT_DEFN event_defn;
    PIP_DATA   pip_data;
#ifdef A3
    struct section* fecm_data;
#endif
} APG_DATA_BUFF;

typedef struct
{
    APG_DATA_TYPE     apg_data_type;
    APG_DATA_INSTANCE apg_data_instance;
    APG_DATA_BUFF     apg_data;
} APG_DATA;

/* prototype of function provided by client that is called when data is available/ not available */
typedef void (* DATA_AVAIL_FUNC)(ULONG handle, UBYTE status);

/* clients use this to request notification of the availability of a certain type of data e.g. PF. */
ULONG CORE_RequestNotification(
            TAG xconnection,
            APG_DATA_TYPE apg_data_type,
            const APG_DATA_INSTANCE *instance,
            DATA_AVAIL_FUNC data_avail_func); 

/* clients use this to cancel notification. */
void CORE_CancelNotification(ULONG handle);

/* clients use this to access the data when they have been informed that
 * it is available.
 */
BOOLEAN CORE_GetApgData(ULONG handle, APG_DATA *apg_data);
#endif
#endif /* NOTIFCTL_H */


