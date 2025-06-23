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
*  Task/Module Name    :  Global Search (internal)                            *
*  File Name           :  gsresultmap.h                                       *
*  Author              :  Shrinivas Kamath                                    *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Headerfile for result mapping functions from        *
*                         GSA type to Eng type                                *
*                                                                             *
******************************************************************************/
#ifndef _GS_RESULTMAP_H_
#define _GS_RESULTMAP_H_

#ifdef FEATURE_GLOBAL_SEARCH
/*****************************************************************************
*
* Function Name :   GSRESULTMAP_CopySearchResultElement
* Description   :   Method to map GSA result to Engine result element.
*
* Parameters    :   GSA_RESULT_ELEM *result_elem - pointer to result element
*                                                  from GSA module.
*                   SEARCH_RESULT_ELEM *result - pointer to result elemet of 
*                                                engine type (EARCH_RESULT_ELEM).
*
* Returns       :   GS_STATUS - GS_STATUS_OK if result list size retrieval is successful.
*                               Any other GS_STATUS type if an error occured or
*                                   fetching failed with GSA.
*
*****************************************************************************/
GS_STATUS GSRESULTMAP_CopySearchResultElement(_in_ GSA_RESULT_ELEM *result_elem,
    _out_ SEARCH_RESULT_ELEM *result);

#endif /* FEATURE_GLOBAL_SEARCH */

#endif /* _GS_RESULTMAP_H_ */

