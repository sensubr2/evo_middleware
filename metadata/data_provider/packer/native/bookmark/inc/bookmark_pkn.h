/*****************************************************************************
*  Copyright (c) 2013  : Cisco
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Video Technology Pvt Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core 4.5
*  Task/Module Name    : EMD
*  File Name           : bookmark_pkn.h
*  Author              : shishira
*  Creation Date       : 20-2-2014
*
*  Description         : 
*
******************************************************************************/
#ifndef _BOOKMARK_PKR_NATIVE_INCLUDED_
#define _BOOKMARK_PKR_NATIVE_INCLUDED_

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_ 
#endif


#ifdef __cplusplus
    extern "C" {
#endif

#define MAX_SQL_QUERY_SIZE      (512)


/*****************************************************************************
*
*  Function Name : PKNB_Init
*
******************************************************************************/
/*!
  @brief API used to initialize bookmark packer native component.

  @return #DP_API_STATUS_OK               on successful execution
  @return #DP_API_STATUS_NOT_OK           for any other error
*/
SYSTEM_STATUS PKNB_Init (void);


/*****************************************************************************
*
*  Function Name : PKNB_API_GetBookmarkInfo
*
******************************************************************************/
/*!
    @brief API used to get bookmark information of particular bookmark.
  
    @param[in] bookmark_id               -          bookmark identifier.
    @param[out]p_bookmark_info           -          pointer to bookmark info struct.
    
    @return #DP_API_STATUS_OK                       on successful execution
    @return #DP_API_STATUS_NOT_OK                   for any other error
*/
SYSTEM_STATUS PKNB_API_GetBookmarkInfo ( _in_ uint32_t bookmark_id , _out_ DBB_BOOKMARK_INFO *p_bookmark_info );


/*****************************************************************************
*
*  Function Name : PKNB_API_GetNumBookmarkIdsForProgram
*
******************************************************************************/
/*!
    @brief API used to get count of bookmarks for particular program.
  
    @param[in] program_id                -          program identifier.
    @param[in] bookmark_type             -          type of bookmark.
    @param[out]p_count                   -          pointer to count of bookmarks.
    
    @return #DP_API_STATUS_OK                       on successful execution
    @return #DP_API_STATUS_NOT_OK                   for any other error
*/
SYSTEM_STATUS PKNB_API_GetNumBookmarkIdsForProgram ( _in_ uint32_t program_id , _in_ DBB_BOOKMARK_TYPE bookmark_type , _out_ uint16_t *p_count );


/*****************************************************************************
*
*  Function Name : PKNB_API_GetLastBookmarkIdForProgram
*
******************************************************************************/
/*!
    @brief API used to get last added bookmark id for particular program.
  
    @param[in] program_id                -          program identifier.
    @param[in] bookmark_type             -          type of bookmark.
    @param[out]p_bookmark_id             -          pointer to last boookmark id of requested program.
    
    @return #DP_API_STATUS_OK                       on successful execution
    @return #DP_API_STATUS_NOT_OK                   for any other error
*/
SYSTEM_STATUS PKNB_API_GetLastBookmarkIdForProgram (    _in_ uint32_t program_id , _in_ DBB_BOOKMARK_TYPE bookmark_type, _out_ uint32_t *p_bookmark_id  );

#ifdef __cplusplus
    }
#endif

#endif
