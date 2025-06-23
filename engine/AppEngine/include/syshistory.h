/************************************************************************************
 *  Copyright (c)  : CISCO  Video technologies India Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO  Video technologies India Ltd.
 *  without whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ************************************************************************************
 *
 *  Project Name        :  AppEngine
 *  Task/Module Name    :  Engine interface for system history Module
 *  File Name           :  syshistory.h
 *  Author              :  Vasundhara Kamat
 *  Originated          :
 *
 *************************************************************************************/
#ifndef _SYSHISTORY_H_
#define _SYSHISTORY_H_

/***************** Macros *****************************************************/

/***************** local structure and enumaration declaration ****************/

/*******************************************************************************
 *  Function Name : ENGAPISYSHISTORYLogText
 *  Description   : Interface to log the text records
 *  Parameters    : UBYTE *component_name
 *                : SYSHISTORY_TEXT_RECORD *text_record
 *
 *  Returns       : SYSHISTORY_API_STATUS -
 *                      SYSHISTORY_API_STATUS_SUCCESS if text is logged successfully.
 *                      SYSHISTORY_API_STATUS_INVALID_PARAMETER if invalid params passed.
 *                      SYSHISTORY_API_STATUS_FAILED or others if failure.
 ******************************************************************************/
SYSHISTORY_API_STATUS ENGAPISYSHISTORYLogText(
                                    _in_ UBYTE *component_name,
                                    _in_ SYSHISTORY_TEXT_RECORD *text_record);

/*******************************************************************************
 *  Function Name : ENGAPISYSHISTORYFetchStart
 *  Description   : Interface to initiate fetch of records
 *  Parameters    : UBYTE *component_name
 *                : SYSHISTORY_HANDLE *handle
 *
 *  Returns       : SYSHISTORY_API_STATUS -
 *                      SYSHISTORY_API_STATUS_SUCCESS if text is logged successfully.
 *                      SYSHISTORY_API_STATUS_INVALID_PARAMETER if invalid params passed.
 *                      SYSHISTORY_API_STATUS_FAILED or others if failure.
 ******************************************************************************/
SYSHISTORY_API_STATUS ENGAPISYSHISTORYFetchStart(
                                        _in_ UBYTE *component_name,
                                        _out_ SYSHISTORY_HANDLE *handle);

/*******************************************************************************
 *  Function Name : ENGAPISYSHISTORYFetch
 *  Description   : Interface to fetch records
 *                       Before calling this funciton  ENGAPISYSHISTORYGetRecordCount() should be
 *                          called to get readLinecount. Based on readline count, memory will be allocated
 *                            to response by it's caller funciton
 *  Parameters    : SYSHISTORY_HANDLE handle
 *                         SYSHISTORY_FETCH_RESPONSE *response
 *
 *  Returns       : SYSHISTORY_API_STATUS -
 *                      SYSHISTORY_API_STATUS_SUCCESS if text is logged successfully.
 *                      SYSHISTORY_API_STATUS_INVALID_PARAMETER if invalid params passed.
 *                      SYSHISTORY_API_STATUS_FAILED or others if failure.
 ******************************************************************************/
SYSHISTORY_API_STATUS ENGAPISYSHISTORYFetch(
                                    _in_ SYSHISTORY_HANDLE handle,
                                    _out_ SYSHISTORY_FETCH_RESPONSE *response);


/*******************************************************************************
 *  Function Name : ENGAPISYSHISTORYGetRecordCount
 *  Description   : Interface to fetch records
 *  Parameters    : SYSHISTORY_HANDLE handle
 *                : SYSHISTORY_FETCH_REQUEST *request
 *                  USHORT *readLineCount
 *
 *  Returns       : SYSHISTORY_API_STATUS -
 *                      SYSHISTORY_API_STATUS_SUCCESS if found valid Line Count.
 *                      SYSHISTORY_API_STATUS_FAILED or others if failure.
 ******************************************************************************/
SYSHISTORY_API_STATUS ENGAPISYSHISTORYGetRecordCount(_in_ SYSHISTORY_HANDLE handle,
                                    _in_ SYSHISTORY_FETCH_REQUEST *request,
                                    _out_ USHORT *readLineCount);

/*******************************************************************************
 *  Function Name : ENGAPISYSHISTORYFetchStop
 *  Description   : Interface to uninitiate fetch
 *  Parameters    : SYSHISTORY_HANDLE *handle
 *
 *  Returns       : SYSHISTORY_API_STATUS -
 *                      SYSHISTORY_API_STATUS_SUCCESS if text is logged successfully.
 *                      SYSHISTORY_API_STATUS_INVALID_PARAMETER if invalid params passed.
 *                      SYSHISTORY_API_STATUS_FAILED or others if failure.
 ******************************************************************************/
SYSHISTORY_API_STATUS ENGAPISYSHISTORYFetchStop(_in_ SYSHISTORY_HANDLE handle);


#endif /* _SYSHISTORY_H_ */

