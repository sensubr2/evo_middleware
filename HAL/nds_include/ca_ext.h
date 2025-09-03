/*
 * ---------------------------------------------------------------------------
 *             Copyright (c) 1997, Thomson Sun Interactive, LLC.
 * ---------------------------------------------------------------------------
 *
 *                 Palo Alto.  (Hugo)    January 20, 1998.
 * Taken over by Leonid Sandler @ NDS.
 *
 * ----------------------------------------------------------------------------
 * Date: 98/04/08
 * Time: 19:51:07
 * Revision: 1.3
 * File: ca_ext.c
 * ---------------------------------------------------------------------------
 */


#ifndef __CA_EXT_H__
#define __CA_EXT_H__

#include "opentvx.h"
#include "ca_api.h"

#define CARD_STATUS_T             CA_EV_CARD_STATUS
#define STATIC_CARD_CONFIG_T      CA_EV_STATIC_CARD_CONFIG
#define DYNAMIC_CARD_CONFIG_T     CA_EV_DYNAMIC_CARD_CONFIG
#define LIMIT_CONFIG_T            (CA_EV_DUMMY + 1)  /* Added Raquel (14.4.99) */
#define OSD_MSG_DESCRIPTOR_T      CA_EV_DISPLAY_MSG
#define CA_EVENT_STATUS_PL_T      CA_EV_CA_EVENT_STATUS
#define SERVICE_REF_T             (CA_EV_DUMMY + 2)
#define FECM_KEY_T                (CA_EV_DUMMY + 3)
#define APP_ID_T                  (CA_EV_DUMMY + 4)
#define IPPV_SLOT_DATA_T          (CA_EV_DUMMY + 5)
#define CA_IPPV_T                 (CA_EV_DUMMY + 6)
#define CA_EVENT_STATUS_T         (CA_EV_DUMMY + 7)
#define EMAIL_DATA_T              (CA_EV_DUMMY + 8)

/* size of CA verifier O_code structs  */

#define SIZE_OF_CARD_STATUS 8
#define SIZE_OF_STATIC_CARD_CONFIG 16
#define SIZE_OF_DYNAMIC_CARD_CONFIG 20
#define SIZE_OF_USER_PARAMETER_UPDATE 8
#define SIZE_OF_LIMIT_CONFIG	8     /* Added Raquel (14.4.99) */
#define SIZE_OF_OSD_MSG_DESCRIPTOR 8
#define SIZE_OF_CA_EVENT_STATUS_PL 16
#define SIZE_OF_SERVICE_REF 8
#define SIZE_OF_CA_RESPONSE_TO_PURCHASE_ACTION_PL 16
#define SIZE_OF_IPPV_RECORD 22	/* should be 32 -- wait for new OTV tree */
#define SIZE_OF_VIEWED_WARNING 12
#define SIZE_OF_READ_IPPV_RECORD 8
#define SIZE_OF_EMAIL_STATUS 6
#define SIZE_OF_CALLBACK_STATUS 8
#define SIZE_OF_FECM_KEY 8
#define SIZE_OF_APP_ID 8
#define SIZE_OF_IPPV_SLOT_DATA 22
#define SIZE_OF_CA_EVENT_STATUS 16
#define SIZE_OF_EMAIL_DATA      40
#define SIZE_OF_IPPV 34

extern int ca_data_cpy(void *o_str, void *nt_str, bool to_nt, NDS_ULONG tp);

#endif /* __CA_EXT_H__ */


