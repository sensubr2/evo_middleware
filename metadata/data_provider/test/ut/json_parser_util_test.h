/*****************************************************************************
*  Copyright (c) 2014  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      : Evolution PVR Metadata
*  Task/Module Name  : PVR
*  File Name         : json_parser_util_test.h
*  Author            : 
*  Originated        : 08/12/2014
*
*  Description       : this file contains structures and prototypes of CUnit test cases for parser
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#define JSON_MAX_CD_PARENTAL_RATINGS    2U
#define JSON_MAX_CD_DESCRIPTIONS        5U
#define JSON_MAX_CD_TYPE                5U

/*Structure to fill header object*/
typedef struct _JSON_HEADER_OBJECT_
{
    xint64_t  total;
} JSON_HEADER_OBJECT;

/*Structure to fill parental rating object*/
typedef struct _JSON_CD_PARENTAL_RATING_
{
    JSON_STRING_OBJECT  scheme;
    xint64_t            rating;
} JSON_CD_PARENTAL_RATING;

/*Structure to fill classification object*/
typedef struct _JSON_CLASSIFICATION_DETAILS_
{
    JSON_STRING_OBJECT  classification_id;
    JSON_STRING_OBJECT  id;
    JSON_STRING_OBJECT  soft_key_name;
    uint32_t            num_desc;
    JSON_STRING_OBJECT  description[JSON_MAX_CD_DESCRIPTIONS];
    JSON_STRING_OBJECT  name;
    JSON_STRING_OBJECT  short_name;

    uint32_t            num_parental_ratings;
    JSON_CD_PARENTAL_RATING parental_rating[JSON_MAX_CD_PARENTAL_RATINGS];

    xint64_t            number_of_contents;
    JPU_API_BOOLEAN                leaf;
    JPU_API_BOOLEAN                adult;
    xint64_t            int1;
    xint64_t            int2;
    xint64_t            int3;
    xint64_t            int4;
    xint64_t            int5;
    xint64_t            int6;
} JSON_CLASSIFICATION_DETAILS;


int     JSON_PARSER_TEST_InitSuite(void);
int     JSON_PARSER_TEST_CleanSuite(void);

