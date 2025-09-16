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
*  Task/Module Name    :  BgBook - Background Booking
*  File Name           :  rembook_p.h
*  Author              :  Michal Kastner
*  Originated          :  22/06/04
*  Description         :  This is a rembook's internal header file to be used
                          by modules which implements the rembook interface
******************************************************************************/
#ifndef _REMBOOK_P_H_
#define _REMBOOK_P_H_
/******************************************************************************/

/* system include files */

/* project include files */
#include "mil_xtv_rembook_milestones.h"


#define EXIT_XERR_OK_GO(xstatus) \
        { if (xstatus != XSTATUS_OK) \
          { \
            XDEBUG_LOW_REPORT_2(0u, "(%d) return %d", __LINE__, xstatus); \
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


typedef enum _REMBOOK_MSG_TYPE
{
    REMBOOK_MSG_TYPE_NOTIFY = 1
}REMBOOK_MSG_TYPE;

/************************************************************************/
/* These definitions are according to XT-T516 issue A February 16, 2005 */
/************************************************************************/
typedef XUCHAR  REMBOOK_CMD_SYNTAX;
typedef XULONG  REMBOOK_COMMAND_ID;
typedef XUCHAR* REMBOOK_CMD_EXPIRY_DATE;
typedef XUCHAR* REMBOOK_EVENT;


enum _CMD_HEADER_BYTES
{
    CMD_SYNTAX_BYTE = 0,         
    CMD_ID_1ST_BYTE,         
    CMD_ID_2ND_BYTE,         
    CMD_ID_3RD_BYTE,         
    CMD_ID_4TH_BYTE,         
    CMD_EXPIRY_1ST_BYTE,     
    CMD_EXPIRY_2ST_BYTE,     
    CMD_PAYLOAD_1ST_BYTE,
    CMD_HEADER_LAST_BYTE
};

#define CMD_GET_SYNTAX(_x)              (_x)[CMD_SYNTAX_BYTE]
#define CMD_SYNTAX_XSI_LOCATOR          0x00
#define CMD_SYNTAX_CRID                 0x01
#define CMD_SYNTAX_MANUAL               0x02
#define CMD_GET_ID(_x)                  (((XUCHAR*)_x)[CMD_ID_1ST_BYTE]*256*256*256 + \
                                         ((XUCHAR*)_x)[CMD_ID_2ND_BYTE]*256*256 + \
                                         ((XUCHAR*)_x)[CMD_ID_3RD_BYTE]*256 + \
                                         ((XUCHAR*)_x)[CMD_ID_4TH_BYTE])
#define CMD_GET_EXPIRY_DATE(_x)         (_x + CMD_EXPIRY_1ST_BYTE)
#define EXPIRY_DATE_GET_YEAR(_x)        (2000 + ((_x[0] >> 1) & 0x7F))
#define EXPIRY_DATE_GET_MONTH(_x)       ((_x[0] << 3) & 0x08) + ((_x[1] >> 5) & 0x07)
#define EXPIRY_DATE_GET_DAY(_x)         (_x[1] & 0x1F)

#define CMD_GET_PAYLOAD(_x)                     (_x + CMD_PAYLOAD_1ST_BYTE)

enum _LOCATOR_PAYLOAD_BYTES
{
    LOCATOR_PAYLOAD_SERVICE_KEY_1ST_BYTE = 0,
    LOCATOR_PAYLOAD_SERVICE_KEY_2ND_BYTE,
    LOCATOR_PAYLOAD_EVENT_ID_1ST_BYTE,
    LOCATOR_PAYLOAD_EVENT_ID_2ND_BYTE,
    LOCATOR_PAYLOAD_START_DATE_MJD_1ST_BYTE,
    LOCATOR_PAYLOAD_START_DATE_MJD_2ND_BYTE,
    LOCATOR_PAYLOAD_START_TIME_1ST_BYTE,
    LOCATOR_PAYLOAD_START_TIME_2ND_BYTE,
    LOCATOR_PAYLOAD_OPTIONS_BITS_1ST_BYTE,
    LOCATOR_PAYLOAD_OPTIONS_BITS_2ND_BYTE,
    LOCATOR_PAYLOAD_OPTIONS_DATA_BYTE,
    LOCATOR_PAYLOAD_LAST_BYTE
};
					 

#define LOCATOR_PAYLOAD_GET_SERVICE_KEY(_x)     ((XUCHAR)_x[LOCATOR_PAYLOAD_SERVICE_KEY_1ST_BYTE]*256 + \
                                                 (XUCHAR)_x[LOCATOR_PAYLOAD_SERVICE_KEY_2ND_BYTE])
#define LOCATOR_PAYLOAD_GET_EVENT_ID(_x)        ((XUCHAR)_x[LOCATOR_PAYLOAD_EVENT_ID_1ST_BYTE]*256 + \
                                                 (XUCHAR)_x[LOCATOR_PAYLOAD_EVENT_ID_2ND_BYTE])
#define LOCATOR_PAYLOAD_GET_START_DATE_MJD(_x)  ((XUCHAR)_x[LOCATOR_PAYLOAD_START_DATE_MJD_1ST_BYTE]*256 + \
                                                 (XUCHAR)_x[LOCATOR_PAYLOAD_START_DATE_MJD_2ND_BYTE])
#define LOCATOR_PAYLOAD_GET_START_TIME_2(_x)    ((XUCHAR)_x[LOCATOR_PAYLOAD_START_TIME_1ST_BYTE]*256 + \
                                                 (XUCHAR)_x[LOCATOR_PAYLOAD_START_TIME_2ND_BYTE])
#define LOCATOR_PAYLOAD_IS_KEEP(_x)             ((XUCHAR)_x[LOCATOR_PAYLOAD_OPTIONS_BITS_1ST_BYTE] & 0x80) ? XTRUE : XFALSE
#define LOCATOR_PAYLOAD_IS_RECORDING(_x)        ((XUCHAR)_x[LOCATOR_PAYLOAD_OPTIONS_BITS_1ST_BYTE] & 0x40) ? XTRUE : XFALSE
#define LOCATOR_PAYLOAD_IS_BASIC_DATA(_x)       ((XUCHAR)_x[LOCATOR_PAYLOAD_OPTIONS_BITS_2ND_BYTE] & 0x80) ? XTRUE : XFALSE
#define LOCATOR_PAYLOAD_IS_SERIES_EVENT(_x)     ((XUCHAR)_x[LOCATOR_PAYLOAD_OPTIONS_BITS_2ND_BYTE] & 0x40) ? XTRUE : XFALSE
#define LOCATOR_PAYLOAD_IS_TRACKED_EVENT(_x)    ((XUCHAR)_x[LOCATOR_PAYLOAD_OPTIONS_BITS_2ND_BYTE] & 0x20) ? XTRUE : XFALSE
#define LOCATOR_PAYLOAD_IS_CHILD_EVENT(_x)      ((XUCHAR)_x[LOCATOR_PAYLOAD_OPTIONS_BITS_2ND_BYTE] & 0x10) ? XTRUE : XFALSE

enum _LOCATOR_PAYLOAD_BASIC_DATA_BYTES_OFFSET
{
    LOCATOR_PAYLOAD_BASIC_DATA_1ST_BYTE = LOCATOR_PAYLOAD_OPTIONS_DATA_BYTE,
    LOCATOR_PAYLOAD_BASIC_DATA_2ND_BYTE,
    LOCATOR_PAYLOAD_BASIC_DATA_3RD_BYTE,
    LOCATOR_PAYLOAD_BASIC_DATA_4TH_BYTE,
	LOCATOR_PAYLOAD_BASIC_DATA_5TH_BYTE
};

#define BASIC_DATA_LENGTH	 (LOCATOR_PAYLOAD_BASIC_DATA_5TH_BYTE - LOCATOR_PAYLOAD_OPTIONS_DATA_BYTE)
#define LOCATOR_PAYLOAD_GET_BASIC_DATA_LENGTH(_x)   ((LOCATOR_PAYLOAD_IS_BASIC_DATA(_x)) ? (BASIC_DATA_LENGTH + LOCATOR_PAYLOAD_GET_TITLE_LENGTH(_x)): 0)

#define LOCATOR_PAYLOAD_GET_PARENTAL_RATING(_x)     ((XUCHAR)_x[LOCATOR_PAYLOAD_BASIC_DATA_1ST_BYTE] & 0x3F)
#define LOCATOR_PAYLOAD_GET_DURATION(_x)            ((XUCHAR)_x[LOCATOR_PAYLOAD_BASIC_DATA_2ND_BYTE]*256 + \
                                                     (XUCHAR)_x[LOCATOR_PAYLOAD_BASIC_DATA_3RD_BYTE])
	
#define LOCATOR_PAYLOAD_GET_TITLE_LENGTH(_x)        ((XUCHAR)_x[LOCATOR_PAYLOAD_BASIC_DATA_4TH_BYTE])
#define LOCATOR_PAYLOAD_GET_TITLE(_x)               (_x + LOCATOR_PAYLOAD_BASIC_DATA_5TH_BYTE)


enum _LOCATOR_PAYLOAD_SERIES_ID_BYTES_OFFSET
{
	LOCATOR_PAYLOAD_SERIES_ID_1ST_BYTE = 0,
	LOCATOR_PAYLOAD_SERIES_ID_2ND_BYTE,
	LOCATOR_PAYLOAD_SERIES_ID_LAST_BYTE
};


#define LOCATOR_PAYLOAD_SERIES_ID_1ST_BYTE(_x)      (LOCATOR_PAYLOAD_OPTIONS_DATA_BYTE + \
                                                     LOCATOR_PAYLOAD_GET_BASIC_DATA_LENGTH(_x) + \
													 LOCATOR_PAYLOAD_SERIES_ID_1ST_BYTE)
#define LOCATOR_PAYLOAD_SERIES_ID_2ND_BYTE(_x)      (LOCATOR_PAYLOAD_SERIES_ID_1ST_BYTE(_x) + \
													 LOCATOR_PAYLOAD_SERIES_ID_2ND_BYTE)

#define LOCATOR_PAYLOAD_GET_SERIES_ID_LENGTH(_x)    ((LOCATOR_PAYLOAD_IS_SERIES_EVENT(_x)) ? LOCATOR_PAYLOAD_SERIES_ID_LAST_BYTE : 0)
#define LOCATOR_PAYLOAD_GET_SERIES_ID(_x)           ((XUCHAR)_x[LOCATOR_PAYLOAD_SERIES_ID_1ST_BYTE(_x)]*256 + \
                                                     (XUCHAR)_x[LOCATOR_PAYLOAD_SERIES_ID_2ND_BYTE(_x)])

enum _LOCATOR_PAYLOAD_TRACKING_ID_BYTES_OFFSET
{
	LOCATOR_PAYLOAD_TRACKING_ID_1ST_BYTE = 0,
	LOCATOR_PAYLOAD_TRACKING_ID_2ND_BYTE,
	LOCATOR_PAYLOAD_TRACKING_ID_LAST_BYTE
};


#define LOCATOR_PAYLOAD_TRACKING_ID_1ST_BYTE(_x)    (LOCATOR_PAYLOAD_OPTIONS_DATA_BYTE + \
                                                     LOCATOR_PAYLOAD_GET_BASIC_DATA_LENGTH(_x) + \
                                                     LOCATOR_PAYLOAD_GET_SERIES_ID_LENGTH(_x) + \
													 LOCATOR_PAYLOAD_TRACKING_ID_1ST_BYTE)
#define LOCATOR_PAYLOAD_TRACKING_ID_2ND_BYTE(_x)    (LOCATOR_PAYLOAD_TRACKING_ID_1ST_BYTE(_x) + \
													 LOCATOR_PAYLOAD_TRACKING_ID_2ND_BYTE)

#define LOCATOR_PAYLOAD_GET_TRACKING_ID_LENGTH(_x)  ((LOCATOR_PAYLOAD_IS_TRACKED_EVENT(_x)) ? LOCATOR_PAYLOAD_TRACKING_ID_LAST_BYTE : 0)
#define LOCATOR_PAYLOAD_GET_TRACKING_ID(_x)         ((XUCHAR)_x[LOCATOR_PAYLOAD_TRACKING_ID_1ST_BYTE(_x)]*256 + \
                                                     (XUCHAR)_x[LOCATOR_PAYLOAD_TRACKING_ID_2ND_BYTE(_x)])


enum _LOCATOR_PAYLOAD_PARENT_CHANNEL_KEY_BYTES_OFFSET
{
	LOCATOR_PAYLOAD_PARENT_CHANNEL_KEY_1ST_BYTE = 0,
	LOCATOR_PAYLOAD_PARENT_CHANNEL_KEY_2ND_BYTE,
	LOCATOR_PAYLOAD_PARENT_CHANNEL_KEY_LAST_BYTE
}; 


#define LOCATOR_PAYLOAD_PARENT_CHANNEL_KEY_1ST_BYTE(_x)    (LOCATOR_PAYLOAD_OPTIONS_DATA_BYTE + \
                                                            LOCATOR_PAYLOAD_GET_BASIC_DATA_LENGTH(_x) + \
                                                            LOCATOR_PAYLOAD_GET_SERIES_ID_LENGTH(_x) + \
                                                            LOCATOR_PAYLOAD_GET_TRACKING_ID_LENGTH(_x) + \
															LOCATOR_PAYLOAD_PARENT_CHANNEL_KEY_1ST_BYTE)
#define LOCATOR_PAYLOAD_PARENT_CHANNEL_KEY_2ND_BYTE(_x)    (LOCATOR_PAYLOAD_PARENT_CHANNEL_KEY_1ST_BYTE(_x) + \
															LOCATOR_PAYLOAD_PARENT_CHANNEL_KEY_2ND_BYTE)

#define LOCATOR_PAYLOAD_GET_PARENT_CHANNEL_KEY_LENGTH(_x)  ((LOCATOR_PAYLOAD_IS_CHILD_EVENT(_x)) ? LOCATOR_PAYLOAD_PARENT_CHANNEL_KEY_LAST_BYTE : 0)
#define LOCATOR_PAYLOAD_GET_PARENT_CHANNEL_KEY(_x)      ((XUCHAR)_x[LOCATOR_PAYLOAD_PARENT_CHANNEL_KEY_1ST_BYTE(_x)]*256 + \
                                                         (XUCHAR)_x[LOCATOR_PAYLOAD_PARENT_CHANNEL_KEY_2ND_BYTE(_x)])


#define BASIC_CMD_LENGTH		(CMD_HEADER_LAST_BYTE + LOCATOR_PAYLOAD_LAST_BYTE)
#define OPTIONAL_CMD_LENGTH		(BASIC_DATA_LENGTH + LOCATOR_PAYLOAD_SERIES_ID_LAST_BYTE + \
								LOCATOR_PAYLOAD_TRACKING_ID_LAST_BYTE + \
								LOCATOR_PAYLOAD_PARENT_CHANNEL_KEY_LAST_BYTE)

#define TOTAL_CMD_LENGTH	(BASIC_CMD_LENGTH + OPTIONAL_CMD_LENGTH)
#define MAX_TITLE_LENGTH	256 /* 256 is the maximum length of the title as the length is 1 byte*/

#define MAX_COMMAND_SIZE	(TOTAL_CMD_LENGTH + MAX_TITLE_LENGTH)
/******************************************************************************/
/* END OF XT-T744 definitions section */
/******************************************************************************/


typedef XUCHAR REMBOOK_COMMAND[MAX_COMMAND_SIZE];

#endif
