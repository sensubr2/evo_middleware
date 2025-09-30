/*
    Copyright (c) NDS Limited 2010

    P R O P R I E T A R Y & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef COMMON_UTILS_H
#define COMMON_UTILS_H

#include "../test_init.h"

/*******************************************************************************************************************/
/* defines for the use case */
/*******************************************************************************************************************/
/* number of available services */
#define SERVICE_SERVCOUNT    2

/*Max value length*/
#define TV_MAX_VAL_LEN 5

/* id of the "control" and "picture" services in the service_table */
#define SERVICE_CONTROL      0
#define SERVICE_PICTURE      1

/* number of variables in the "Control" and "picture" services */
#define CONTROL_VARCOUNT	3
#define PICTURE_VARCOUNT	3

/* This should be the maximum VARCOUNT from above */
#define MAXVARS   PICTURE_VARCOUNT

/* Global flag to close structure */
extern int g_test_end;

/*searches for the first element named by the input string item */
char * SampleUtil_GetFirstDocumentItem( IN SYSTEMUTIL_XML_Document_t doc, IN const char *item );


int SampleUtil_FindAndParseService( IN SYSTEMUTIL_XML_Document_t DescDoc, IN char *location, IN const char *serviceType,
        OUT char **serviceId, OUT char **eventURL, OUT char **controlURL );

/* Given a DOM element, this routine searches for the first element named by the input string item */
char * SampleUtil_GetFirstElementItem( IN SYSTEMUTIL_XML_Element_t element, IN const char *item );

/* retrieves the service list of the root device */
SYSTEMUTIL_XML_NodeList_t SampleUtil_GetFirstServiceList( IN SYSTEMUTIL_XML_Document_t doc );
char * SampleUtil_GetElementValue( IN SYSTEMUTIL_XML_Element_t element );


#endif
