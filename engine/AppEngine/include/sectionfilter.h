/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Section Filtering                                   *
*  File Name           :  sectionfilter.h                                     *
*  Author              :  Jason Cui                                           *
*  Description         :  Interface to deal with EPG section filter request   *
******************************************************************************/
#ifndef _SECTION_FILTER_H_
#define _SECTION_FILTER_H_

typedef TAG FILTER_HANDLE;

#define EPGE_MAX_SECTION_FILTER_LEN (12)

/* Typedef for search status notification handler. */
typedef STATUS (*NotifySectionFilterHandler)(FILTER_HANDLE handle, FILTER_STATUS status, USHORT slot_number, USHORT size);

#define ALL_SLOTS  (0xFFFF)
#define ILLEGAL_FILTER_HANDLE   (0x0)

#ifndef EPGE_MAX_NO_OF_SECTION
#define EPGE_MAX_NO_OF_SECTION  (20)
#endif

#ifndef EPGE_MAX_SECTION_SIZE
#define EPGE_MAX_SECTION_SIZE  (4096)
#endif

#define GET_NO_OF_SECTIONS(table_size) ((table_size%EPGE_MAX_SECTION_SIZE) ? ((table_size/EPGE_MAX_SECTION_SIZE) +1) \
               : (table_size/EPGE_MAX_SECTION_SIZE))

typedef struct _SECTION_FILTER_PARAMS
{
    UBYTE pos_filter_def [EPGE_MAX_SECTION_FILTER_LEN];
    UBYTE pos_filter_mask [EPGE_MAX_SECTION_FILTER_LEN];
    UBYTE neg_filter_def [EPGE_MAX_SECTION_FILTER_LEN];
    ULONG pid;
    ULONG time_out;
    ULONG filter_type;
    ULONG num_of_section;
}SECTION_FILTER_PARAMS;

typedef struct _AP_PL_SECTIONFILTER_EVENT
{
    FILTER_HANDLE handle;
    FILTER_STATUS filter_status;
    USHORT slot_number;
    ULONG size;
} AP_PL_SECTIONFILTER_EVENT;


typedef enum _SF_STATUS{
    SF_STATUS_ERROR                              =-1,
    SF_STATUS_OK                                 = 0,
    SF_STATUS_OPERATION_FAILED                   = 1,
    SF_STATUS_INVALID_PARAM                      = 2,
    SF_STATUS_OUT_OF_MEMORY                      = 3,
    SF_STATUS_OUT_OF_RESOURCE                    = 4,
    SF_STATUS_ILLEGAL_OPERATION                  = 5,
    SF_STATUS_MAX_NUMBER_OF_SESSIONS_REACHED     = 6,
    SF_STATUS_FILTERING_NOT_STARTED_PREVIOUSLY   = 7
}SF_STATUS;

/*****************************************************************************
* Function Name : ENGAPISectionFilterStart
* Description   : This function accepts the section filering request and gets
*                 the request tag from Core..
*                 This tag is to be returned to APP for fetching the response.
* Parameters    : _out_ FILTER_HANDLE* :  This provides the output value
*                 containing the tag with the filtering request.
*                 _in_ FILTER_TYPE : This provides the input as filtering type.
*                 _in_ FILTER_PARAMS : This provides the input as filtering 
*                 paramters.
* Returns       : SF_STATUS : return the SF_STATUS, if Core API been called,
*                 status returned by Core API will be mapped to SF_STATUS.
*****************************************************************************/
SF_STATUS ENGAPISectionFilterStart(_out_ FILTER_HANDLE *handle,_in_ FILTER_TYPE type,
    _in_ FILTER_PARAMS *filter_params);

/*****************************************************************************
* Function Name : ENGAPISectionFilterStop
* Description   : This function accepts the section filering tag and stops the  
*                 the request in Core..
* Parameters    : _in_ FILTER_HANDLE :  This provides the input value
*                 containing the tag of the filtering request.
* Returns       : SF_STATUS : return the SF_STATUS, if Core API been called,
*                 status returned by Core API will be mapped to SF_STATUS.
*****************************************************************************/
SF_STATUS ENGAPISectionFilterStop(_in_ FILTER_HANDLE handle);

/*****************************************************************************
* Function Name : ENGAPISectionFilterGetLength
* Description   : This function accepts the section filering tag and section
*                 number as input and gets the section length from Core .
* Parameters    : _in_ FILTER_HANDLE :  This provides the input value as 
*                 tag of the filtering request.
*                 _in_ USHORT : This provides the input as section number.
*                 _out_ USHORT* : This provides the output value containing the 
*                 section length. 
* Returns       : SF_STATUS : return the SF_STATUS, if Core API been called,
*                 status returned by Core API will be mapped to SF_STATUS.
*****************************************************************************/
SF_STATUS ENGAPISectionFilterGetLength(_in_ FILTER_HANDLE handle, _in_ USHORT section_number,
    _out_ USHORT *length);

/*****************************************************************************
* Function Name : ENGAPISectionFilterGetData
* Description   : This function accepts the section filering tag and slot
*                 number as input and gets the section data together with the 
*                 size returned from Core.
* Parameters    : _in_ FILTER_HANDLE :  This provides the input value as 
*                 tag of the filtering request.
*                 _in_ USHORT : This provides the input as slot number.
*                 _out_ UBYTE* : This provides the output point to the memory
*                 where holds the section data.
*                 _out_ USHORT* : This provides the output value containing the 
*                 data size returned from Core. 
* Returns       : SF_STATUS : return the SF_STATUS, if Core API been called,
*                 status returned by Core API will be mapped to SF_STATUS.
*****************************************************************************/
SF_STATUS ENGAPISectionFilterGetData(_in_ FILTER_HANDLE handle, _in_ USHORT slot_number,
    _out_ UBYTE *section, _out_ USHORT *size);

/*****************************************************************************
* Function Name : ENGAPISectionFilterFreeSection
* Description   : This function accepts the section filering tag and slot
*                 number as input and frees the section in Core.
* Parameters    : _in_ FILTER_HANDLE :  This provides the input value as 
*                 tag of the filtering request.
*                 _in_ USHORT : This provides the input as slot number.
* Returns       : SF_STATUS : return the SF_STATUS, if Core API been called,
*                 status returned by Core API will be mapped to SF_STATUS.
*****************************************************************************/
SF_STATUS ENGAPISectionFilterFreeSection(_in_ FILTER_HANDLE handle,_in_ USHORT slot_number);

/*****************************************************************************
* Function Name : ENGAPISectionFilterDisposeAll
* Description   : This function stops all running section filtering requests.
* Parameters    : NA
* Returns       : void 
*****************************************************************************/
void ENGAPISectionFilterDisposeAll(void);

/*****************************************************************************
* Function Name : ENGAPISectionFilterRegisterHandler
* Description   : This function accepts the notification handler as input and
*                 call it when AppEngine been notified with Core Events.
* Parameters    : _in_ NotifySectionFilterHandler : This provides the input 
*                 value as APP callback regarding section filter Events.
* Returns       : void 
*****************************************************************************/
void ENGAPISectionFilterRegisterHandler(_in_ NotifySectionFilterHandler handler);

/*****************************************************************************
* Function Name : ENGAPISectionFilterGetTableSize
* Description   : This function accepts the table type, tid extn , xconn and returns the table size 
*                  from Core.
*                 Used by HTRD Java app to retrieve PAT section data.
* Parameters    : _in_ TABLE_TYPE :  This provides the input value as which 
*                 table to get the sections.
*                   _in_ TID_EXTENSIONS  : This provides the table extension which helps 
*                           to do fine tuning for sction acquition 
*                    _in_  XCONNECTION  : This provides the xconn to be used  for sction acquition 
*                   _out_ ULONG : This provides the output value containing the 
*                       number of sections.
* Returns       : SF_STATUS : return the SF_STATUS, if Core API been called,
*                 status returned by Core API will be mapped to SF_STATUS.
*****************************************************************************/
SF_STATUS ENGAPISectionFilterGetTableSize(_in_ TABLE_TYPE table_type,_in_ TID_EXTENSIONS tid_extensions,
    _in_ XCONNECTION xconn ,_out_ ULONG *table_size);

/*****************************************************************************
* Function Name : ENGAPISectionFilterGetTableData
* Description   : This function accepts the table type ,tid extn , xconn and returns the table section data
*                  from Core .
*                 Used by HTRD Java app to retrieve PAT section data.
* Parameters    : _in_ TABLE_TYPE :  This provides the input value as which 
*                 table to get the sections.
*                   _in_ TID_EXTENSIONS  : This provides the table extension which helps 
*                           to do fine tuning for sction acquition 
*                    _in_  XCONNECTION  : This provides the xconn to be used  for sction acquition 
*                   _out_ ULONG : This provides the output value containing the 
*                       number of sections.
*                 _out_ UBYTE* : This provides the output point to the memory
*                 where holds the section data.
* Returns       : SF_STATUS : return the SF_STATUS, if Core API been called,
*                 status returned by Core API will be mapped to SF_STATUS.
*****************************************************************************/
    SF_STATUS ENGAPISectionFilterGetTableData(_in_ TABLE_TYPE table, 
    _in_ TID_EXTENSIONS tid_extensions, _in_ UBYTE* data,_in_  XCONNECTION xconn, _out_ ULONG* length);


/*****************************************************************************
* Function Name : SECTIONFILTER_InitGlobals
* Description   : This function initialize the data structure used by section 
*                 filter sessions in AppEngine, is called in AppTask Init.
* Parameters    : NA
* Returns       : void 
*****************************************************************************/
void SECTIONFILTER_InitGlobals(void);

/*****************************************************************************
* Function Name : SECTIONFILTER_Handler
* Description   : This function is used as callback function to handle the event 
*                 posted from Core regarding the section filter status. 
* Parameters    : _in_ ULONG : event identifier.
*                 _in_ void* : event payload.
* Returns       : void 
*****************************************************************************/
void SECTIONFILTER_Handler(_in_ ULONG event, _in_ void* payload);

#endif /* _SECTION_FILTER_H_ */
