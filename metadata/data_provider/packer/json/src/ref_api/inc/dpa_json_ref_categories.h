/*****************************************************************************
*  Copyright (c) 2013       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Data Provider
*  Task/Module Name    : DP
*  File Name           : dpa_json_ref_categories.h
*  Author              :
*  Originated          :
*
*  Description         : This file provides the interfaces required
*                        to the categories module
*
******************************************************************************/

#ifndef _DPA_JSON_REF_CATEGORIES_H
#define _DPA_JSON_REF_CATEGORIES_H

#define DPA_REF_CATEGORIES                              "categories"
#define DPA_REF_CATEGORIES_VOD                          "vod"
#define DPA_REF_CATEGORIES_VOD_GENRE_LIST               "vodGenreList"
#define DPA_REF_CATEGORIES_VOD_TOP_LEVEL_GENRE_LIST     "vodTopLevelGenreList"
#define DPA_REF_CATEGORIES_LINEAR_GENRELIST             "linearGenreList"
#define DPA_REF_CATEGORIES_CHANNEL_GENRE_LIST           "channelGenreList"


/******************************************************************************
###############################################################################
#                               Enumerations Section.                         #
###############################################################################
******************************************************************************/

/* Type of categories id request type */
typedef enum _REF_CATEGORIES_REQUEST_TYPE__
{
    REF_CATEGORIES_REQUEST_TYPE_INVALID,

    REF_CATEGORIES_REQUEST_TYPE_ALL,
    REF_CATEGORIES_REQUEST_TYPE_VOD,
    REF_CATEGORIES_REQUEST_TYPE_VOD_GENRE_LIST,
    REF_CATEGORIES_REQUEST_TYPE_VOD_TOP_LEVEL_GENRE_LIST,
    REF_CATEGORIES_REQUEST_TYPE_LINEAR_GENRE_LIST,
    REF_CATEGORIES_REQUEST_TYPE_CHANNEL_GENRE_LIST
}REF_CATEGORIES_REQUEST_TYPE;

/******************************************************************************
###############################################################################
#                               Structure Section.                            #
###############################################################################
******************************************************************************/

/*REF categories Request structure which hold info of query and path params */
/* NOTE: Please keep structure-padding in mind,
    while adding new members to the below structure */
typedef struct _REF_CATEGORIES_REQUEST_PARAMS_
{
    REF_CATEGORIES_REQUEST_TYPE req_type;
}REF_CATEGORIES_REQUEST_PARAMS;


/******************************************************************************
###############################################################################
#                               Function prototypes.                          #
###############################################################################
******************************************************************************/

SYSTEM_STATUS DPA_JSON_REF_GetCatgoriesList( DPA_JSON_REQUEST_PARAMS *request_params);


SYSTEM_STATUS DPA_JSON_REF_ExecuteCategoriesRequest(REF_CATEGORIES_REQUEST_PARAMS *categories_req_params,
                                                                        VWS_JSON_Context_t *json_resp);


#endif /* _DPA_JSON_REF_CATEGORIES_H */

