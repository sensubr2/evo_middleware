/******************************************************************************
*			Copyright (c) 2008		 : NDS - News Digital Systems
*
*			 P R O P R I E T A R Y		 C O N F I D E N T I A L
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.
* without whose prior written permission its contents must not be published,
* adapted or reproduced in any form or disclosed or issued to any third party.
*******************************************************************************
*
*  Project Name 	   	:  VMEngine
*  Task/Module Name	    :  Native part of XML DOM Parser module
*  File Name		   	:  natxmldom.h
*  Author			   	:  Mazahir Andaleeb
*  Originated		   	:
*
*  Description		   	:  Native interface add on for XMLDom Parser
*
*
*******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
******************************************************************************/

#ifndef __NATXMLDOM_H__
#define __NATXMLDOM_H__

#include "ixml.h"
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#endif

/* *********************** Data Structures *************************** */

typedef struct _tagJNIDocument
{
    IXML_Document *docRef;
    int docRefCount;
}JNIDocument;

/*
typedef struct tagNODE_INTERNALS
{
    JNIDocument *doc;
    IXML_Node   *node;
} NODE_INTERNALS;*/

typedef struct tagNODE_INTERNALS
{
    JNIDocument *domContext;
    IXML_Node   *nativeReference;
} NODE_INTERNALS;

#ifndef FEATURE_STANDARD_JNI
typedef NODE_INTERNALS* NODE_INTERNALS_REF;
#else
typedef jobject NODE_INTERNALS_REF;
#endif

/*typedef struct tagNODELIST_INTERNALS
{
    JNIDocument *doc;
    IXML_NodeList   *nodeList;
} NODELIST_INTERNALS;*/

typedef struct tagNODELIST_INTERNALS
{
    JNIDocument *domContext;
    IXML_NodeList   *nativeReference;
} NODELIST_INTERNALS;

#ifndef FEATURE_STANDARD_JNI
typedef NODELIST_INTERNALS* NODELIST_INTERNALS_REF;
#else
typedef jobject NODELIST_INTERNALS_REF;
#endif

/*typedef struct tagNAMEDNODEMAP_INTERNALS
{
    JNIDocument *doc;
    IXML_NamedNodeMap*  namedNodeMap;
} NAMEDNODEMAP_INTERNALS;*/

typedef struct tagNAMEDNODEMAP_INTERNALS
{
    JNIDocument *domContext;
    IXML_NamedNodeMap*  nativeReference;
} NAMEDNODEMAP_INTERNALS;

#ifndef FEATURE_STANDARD_JNI
typedef NAMEDNODEMAP_INTERNALS* NAMEDNODEMAP_INTERNALS_REF;
#else
typedef jobject NAMEDNODEMAP_INTERNALS_REF;
#endif


/* GET_XMLDOM_DOCUMENT_REF - get pointer to the iXML Document*/
#define GET_XMLDOM_DOCUMENT_REF(jniDocRef) (((JNIDocument*)NAT_GET_INT(env, jniDocRef, nativeReference))->docRef)

/* IF_JNI_DOCUMENT_INVALID - avoid access to invalid documents, such as disposed documents */
#define IF_JNI_DOCUMENT_INVALID(jniDocRef) if ((0 == jniDocRef) || (NULL == (JNIDocument*)NAT_GET_INT(env, jniDocRef, nativeReference)))

/* IF_JNI_DOCCONTEXT_INVALID - avoid access to invalid documents, such as disposed documents */
#define IF_JNI_DOCCONTEXT_INVALID(jniDocRef) if (jniDocRef == NULL || (jniDocRef->docRef == NULL) )


#endif /* __NATXMLDOM_H__ */


