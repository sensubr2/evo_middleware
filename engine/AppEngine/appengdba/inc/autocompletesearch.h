/******************************************************************************
 *
 *  Copyright (c) 2012  : NDS
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Limited. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.

******************************************************************************
 *! \file autosearch.h
 *  \brief Auto Complete Search module.
 *
 *  This module is responsible to provide imlementation
 *  for Auto Complete Search
 *  \author VamsiU
  ******************************************************************************/

#ifndef _AUTO_SEARCH_H_
#define _AUTO_SEARCH_H_

#define MAX_AUTO_SEARCH_STRING_LEN          50
#define MAX_AUTO_COMPLETE_RESULT_STRING_LEN 50
#define SOURCE_TYPE_BROADCAST               0x00000001
#define SOURCE_TYPE_RECORDED                0x00000002
#define SOURCE_TYPE_ALL                     0xffffffff

typedef struct _AUTO_COMPLETE_SEARCH_FILTER
{
    ULONG max_results;
    ULONG search_field;
    ULONG source;
    ULONG time_limit;
    UBYTE search_language [EPGE_MAX_SEARCH_LANGUAGE_LEN + PREFIX_AND_TER_LEN];
} AUTO_COMPLETE_SEARCH_FILTER;

typedef struct _AUTO_COMPLETE_SEARCH_RESULT_ITEM
{
    ULONG source;
    UBYTE string[MAX_AUTO_COMPLETE_RESULT_STRING_LEN + PREFIX_AND_TER_LEN];
} AUTO_COMPLETE_SEARCH_RESULT_ITEM;

typedef struct _AUTO_COMPLETE_SEARCH_SESSION_INFO
{
    ULONG manager_id;
    ULONG session_id;
    UBYTE search_str[MAX_AUTO_SEARCH_STRING_LEN + PREFIX_AND_TER_LEN];
    USHORT no_of_results;
    AUTO_COMPLETE_SEARCH_FILTER *filter;
    AUTO_COMPLETE_SEARCH_RESULT_ITEM *result_items;
    struct _AUTO_COMPLETE_SEARCH_SESSION_INFO *next_reference;
} AUTO_COMPLETE_SEARCH_SESSION_INFO;

/*******************************************************************************
 *
 *  Function Name : AUTOCOMPLETESEARCH_StartSearch
 *  Description   : This method used to search the particular session
 *
 *  Parameters    : IN: Session information
 *  Changes       :
 *  Returns       : OK on success and ERROR on failure
 *
 ******************************************************************************/
STATUS AUTOCOMPLETESEARCH_StartSearch(_out_ AUTO_COMPLETE_SEARCH_SESSION_INFO *search_session_info);

#endif /* _AUTO_SEARCH_H_ */

