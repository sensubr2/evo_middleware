/******************************************************************************
Copyright (c) Synamedia Limited 2019

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
Synamedia Limited and may not be used except in accordance with the terms
of the licence that you have entered into with Synamedia Limited. 
Use of this material without an express license from Synamedia Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  AppTask                                             *
*  File Name           :  systemreport.h                                      *
*  Author              :  Vasundhara Kamat                                    *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Engine interface for SYSTEM REPORT Module           *
*                      :                                                      *
*                                                                             *
*******************************************************************************
******************************************************************************/
#ifndef _SYSTEMREPORT_H_
#define _SYSTEMREPORT_H_

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

#define SYS_REPORT_INVALID_REQUEST_ID     (0)
#define SYS_REPORT_STB_INFO_BUF           (32)
#define SYS_REPORT_MAX_URL_SIZE           (1000) /* Max application string size */

/*URL info strings*/
#define SYS_REPORT_URL_PROTOCOL             "https://"
#define SYS_REPORT_URL_PATH                 "/customerservice/Pages/troubleshooting-qr.aspx?"

/* Generic STB info strings */
#define SYS_STB_INFO_CARD_ID_STR            "scid"
#define SYS_STB_INFO_STB_ID_STR             "stbid"
#define SYS_STB_INFO_STB_VERSION_STR        "swver"
#define SYS_STB_INFO_STB_HARDWARE_ID_STR    "stbhwid"

/* Request flag strings */
#define SYS_REQUEST_FLAG_IP_STATUS_STR      "ipstatus"

typedef enum _SYS_REPORT_STATUS
{
    SYS_REPORT_STATUS_OK                    = 0U,
    SYS_REPORT_STATUS_NOT_OK                = 1U
} SYS_REPORT_STATUS;
/* Information to be added in URL. Used as bit map mask */
typedef enum _SYS_REQUEST_FLAG
{
    SYS_REQUEST_FLAG_IP_STATUS = 1,
}SYS_REQUEST_FLAG;

/* STB information which will be added in system report URL string */
typedef enum _SYS_STB_INFO
{
    SYS_STB_INFO_CARD_ID        = 1,
    SYS_STB_INFO_STB_ID         = 2,
    SYS_STB_INFO_STB_VERSION    = 4,
    SYS_STB_INFO_STB_MODEL_ID   = 8
}SYS_STB_INFO;

typedef struct _SYSTEM_REPORT_REQUEST
{
    UBYTE *app_data;    /* application string */
    ULONG request_flag; /* refer SYS_REQUEST_FLAG */
}SYSTEM_REPORT_REQUEST;

/*******************************************************************************
 *  Function    : ENGAPISysReportCreateURLRequest
 *  Description : Interface to generate URL request
 *
 *  Parameters  : request, request_id, url
 *  Returns     : STATUS
 ******************************************************************************/
SYS_REPORT_STATUS ENGAPISysReportCreateURLRequest(_in_ SYSTEM_REPORT_REQUEST *request,
                                       _out_ ULONG *request_id,
                                       _out_ UBYTE **url);

#endif /* _SYSTEMREPORT_H_ */
