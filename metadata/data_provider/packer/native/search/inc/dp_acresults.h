/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Global Search internal - gs interfaces              *
*  File Name           :  gssearch.h                                          *
*  Author              :  Abhoy Goyal                                         *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Headerfile for global search feature                *
*                      :                                                      *
******************************************************************************/
#ifndef _DP_ACRESULTS_H_
#define _DP_ACRESULTS_H_

/*****************************************************************************
* Function Name :   ACResults_GetAutocompleteResultsList
* Description   :   API to get array of autocomplete results.
*
* Parameters    :   session_info - Autocomplete session info.
*                   db_context - Sqlite db context associated with retrieval stmt
*                   retrieval_stmt - sqlite retrieval statement
*                   result_array - Array of DP Autocomplete results
*                   list_size - Size of the array list.
*
* Returns       :   GS_STATUS - GS_STATUS_OK successful else error.
*****************************************************************************/
extern GS_STATUS ACResults_GetAutocompleteResultsList(
                        _in_ GS_AUTOCOMPLETE_SESSION_INFO   *session_info,
                        _in_ sqlite3                        *db_context,
                        _in_ sqlite3_stmt                   *retrieval_stmt,
                        _in_out_ DP_AUTOCOMPLETE_RESULT     *result_array,
                        _in_ ULONG                          list_size
                       );

extern GS_STATUS ACResults_GetNextCharSet(
                            _in_ GS_AUTOCOMPLETE_SESSION_INFO   *session_info,
                            _in_ sqlite3                        *db_context,
                            _in_ sqlite3_stmt                   *nextchar_stmt,
                            _in_out_ SYSTEMSTRING_Handle        *sys_string
                           );

#endif /* _DP_ACRESULTS_H_ */

