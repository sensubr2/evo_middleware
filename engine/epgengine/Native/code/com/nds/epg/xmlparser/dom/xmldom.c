/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Karakatoa
*  Task/Module Name    :  VM native methods
*  File Name           :  xmldom.c
*  Author              :  Mazahir Andaleeb
*  Originated          :
*
*  Description         :  Native method implementation for com.nds.core.epg.xmlparser.dom package
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:          $$Author:              $$Date:                         $
*
******************************************************************************/
#include "type.h"

#ifdef FEATURE_XMLDOM_PARSER

#include "apitype.h"
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#endif
#include "api_cmm.h"
#include "com_nds.h"
#include "nds_comm.h"
#include "nat.h"
#include "natdata.h"
#include "natxmldom.h"

#include "applog.h"
#include "ixml.h"
#include "api_xmldom.h"


#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)  EPGE_XMLDOM_DBG(params)
#else
    #define  EPGE_DBG(params)
#endif

#ifdef FEATURE_STANDARD_JNI
typedef jobject NAT_BOOL_OBJREF;
#else
typedef BOOLEAN_CLS*       NAT_BOOL_OBJREF;
#endif

#ifndef FEATURE_STANDARD_JNI
typedef struct __JNI_DOCUMENT_OBJECT
{

 	jint nativeReference;
	
}JNI_DOCUMENT_OBJECT;
typedef JNI_DOCUMENT_OBJECT*    DOCUMENT_OBJREF;
#else
typedef jobject DOCUMENT_OBJREF;
#endif

/* *********************** DOCUMENT *************************** */
static
void documentFinalizer( void *env, jobject jthis )
{
    IXML_Document *docReference = NULL;
    JNIDocument *jni_document_ref = NULL;

    DOCUMENT_OBJREF jniDocRef = NULLVAL;
    jniDocRef=(DOCUMENT_OBJREF)NAT_GET_OBJREF(env, jthis);

    EPGE_ENTRY_DBG((" xmlparser_dom_Document_documentFinalizer "));

    jni_document_ref = (JNIDocument*)NAT_GET_INT(env, jniDocRef, nativeReference);

    if(GET_XMLDOM_DOCUMENT_REF(jniDocRef) != NULL)
    {
        docReference = GET_XMLDOM_DOCUMENT_REF(jniDocRef);
        APIXMLDomUnLoadData( docReference );
        jni_document_ref->docRef = NULL;
    }
    jni_document_ref ->docRefCount--;
    if(jni_document_ref->docRefCount == 0)
    {
        APIFree(jni_document_ref);
        jni_document_ref = NULL;
        NAT_SET_INT(env, jniDocRef, nativeReference, (jint)NULL);
    }

    EPGE_EXIT_DBG((" xmlparser_dom_Document_documentFinalizer "));
}

NATEXPORT jshort NATCALL Java_com_nds_core_epg_xmlparser_dom_Document_natConstructor( NatEnv *env , jobject jthis )
{
    STATUS rc = IXML_SUCCESS;
    JNIDocument *jni_document_ref = NULL;

    DOCUMENT_OBJREF jniDocRef = NULLVAL;
    jniDocRef=(DOCUMENT_OBJREF)NAT_GET_OBJREF(env, jthis);

    EPGE_ENTRY_DBG((" xmlparser_dom_Document_natConstructor "));

     jni_document_ref = APIMalloc(sizeof (JNIDocument));
     NAT_SET_INT(env, jniDocRef, nativeReference, (jint)jni_document_ref);
     if(jni_document_ref != NULL)
     {
         memset(jni_document_ref, 0, sizeof (JNIDocument));
         jni_document_ref->docRefCount++;
#ifndef FEATURE_STANDARD_JNI
        uChaiSetFinalizeCallback( env, jthis, documentFinalizer );
#endif
     }
	 
    else
    {
        rc = IXML_INSUFFICIENT_MEMORY;
    }

    EPGE_EXIT_DBG((" xmlparser_dom_Document_natConstructor "));

    return (jshort)rc;
}

NATEXPORT void NATCALL Java_com_nds_core_epg_xmlparser_dom_Document_natDispose( NatEnv *env , jobject jthis )
{
    EPGE_ENTRY_DBG((" xmlparser_dom_Document_natDispose "));

    documentFinalizer( env, jthis );

    EPGE_EXIT_DBG((" xmlparser_dom_Document_natDispose "));
}

NATEXPORT jshort NATCALL Java_com_nds_core_epg_xmlparser_dom_Document_natDoLoadDataContent( NatEnv *env , jobject jthis, jbyteArray jxmldata )
{
    STATUS rc = ERROR;
    IXML_Document **docReference = NULL;

    UBYTE *xmldata = (UBYTE *)NAT_GET_BYTEARRAY_ELEMENTS( env, jxmldata );
    ULONG len = (ULONG)NAT_GET_ARRAY_LEN( env, jxmldata );
    UBYTE *xmldatatmp = NULL;

    DOCUMENT_OBJREF jniDocRef = NULLVAL;
    jniDocRef=(DOCUMENT_OBJREF)NAT_GET_OBJREF(env, jthis);

    EPGE_ENTRY_DBG((" xmlparser_dom_Document_natDoLoadDataContent "));

    if ( xmldata == NULL ) {
        EPGE_ERROR_DBG(("xmlparser_dom_Document_natDoLoadDataContent -> data is NULL "));
        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER, "xmlparser_dom_Document_natDoLoadDataContent -> data is NULL ", 0);
	} else if( len == 0 ) {
            NAT_RELEASE_BYTEARRAY_ELEMENTS(env, jxmldata, xmldata);
        EPGE_ERROR_DBG(("xmlparser_dom_Document_natDoLoadDataContent -> Array index is zero"));
        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_ARRAYINDEXOUTOFBOUND,"xmlparser_dom_Document_natDoLoadDataContent -> Array index is zero", 0);
	} else {
			docReference = &GET_XMLDOM_DOCUMENT_REF(jniDocRef);
			xmldatatmp = (UBYTE *)APIMalloc( len + 1 );
			if( xmldatatmp != NULL )
			{
				memcpy( xmldatatmp, xmldata, len );
				xmldatatmp[len] = '\0';
				rc = APIXMLDomLoadData( docReference, xmldatatmp );
				APIFree( xmldatatmp );
			}
			else
			{
				rc = IXML_INSUFFICIENT_MEMORY;
			}
                NAT_RELEASE_BYTEARRAY_ELEMENTS(env, jxmldata, xmldata);
	}

	EPGE_EXIT_DBG((" xmlparser_dom_Document_natDoLoadDataContent "));
	return rc;
}

NATEXPORT jshort NATCALL Java_com_nds_core_epg_xmlparser_dom_Document_natDoLoadDataFile(NatEnv *env , jobject jthis, jobject corefile)
{
    IXML_Document **docReference = NULL;
	
    UBYTE *xmldata = NULL;
    UBYTE *xmldatatmp = NULL;
    ULONG len = 0;
    STATUS rc = ERROR;

    DOCUMENT_OBJREF jniDocRef = NULLVAL;
    jniDocRef=(DOCUMENT_OBJREF)NAT_GET_OBJREF(env, jthis);

    EPGE_ENTRY_DBG((" xmlparser_dom_Document_natDoLoadDataFile "));

    coreFileGetData( corefile, &xmldata, &len );

    if ( xmldata == 0 ) {
        EPGE_ERROR_DBG(("xmlparser_dom_Document_natDoLoadDataFile -> data is NULL "));
        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER, "xmlparser_dom_Document_natDoLoadDataFile -> data is NULL ", 0);
    } else if ( len == 0 ) {
        EPGE_ERROR_DBG(("xmlparser_dom_Document_natDoLoadDataFile -> Array index is zero"));
        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_ARRAYINDEXOUTOFBOUND, "xmlparser_dom_Document_natDoLoadDataFile -> Array index is zero", 0);
    } else {

            memset((JNIDocument*)NAT_GET_INT(env, jniDocRef, nativeReference), 0, sizeof (JNIDocument));

			docReference = &GET_XMLDOM_DOCUMENT_REF(jniDocRef);
            xmldatatmp = (UBYTE *)APIMalloc( len+1 );
            if( xmldatatmp != NULL )
            {
                memcpy( xmldatatmp, xmldata, len );
                xmldatatmp[len] = '\0';
                rc = APIXMLDomLoadData( docReference, xmldatatmp );
                APIFree( xmldatatmp );
            }
            else
            {
                rc = IXML_INSUFFICIENT_MEMORY;
            }
    }

    EPGE_EXIT_DBG((" xmlparser_dom_Document_natDoLoadDataFile "));
    return rc;
}

NATEXPORT jshort NATCALL Java_com_nds_core_epg_xmlparser_dom_Document_natGetDocumentElement( NatEnv *env , jobject jthis, jobject jthat )
{
    STATUS rc = IXML_WRONG_DOCUMENT_ERR;
    IXML_Node *ptr = NULL;
    IXML_Document *docPtr = NULL;
	
    NAT_INT_OBJREF result = (NAT_INT_OBJREF)NAT_GET_OBJREF( env, jthat );

    DOCUMENT_OBJREF jniDocRef = NULLVAL;
    jniDocRef=(DOCUMENT_OBJREF)NAT_GET_OBJREF(env, jthis);

    EPGE_ENTRY_DBG((" xmlparser_dom_Document_natGetDocumentElement "));

    IF_JNI_DOCUMENT_INVALID(jniDocRef)
    {
        return rc; /* Error Result - Exception will be raised at Java Layer*/
    }

    docPtr = GET_XMLDOM_DOCUMENT_REF(jniDocRef);
    rc  =   APIXMLDomDocumentElement( docPtr, &ptr );

    if ( rc == IXML_SUCCESS )
    {
        /**result = (jint)ptr;*/
        NAT_SET_INT(env, result, value, (jint)ptr);
    }

    EPGE_EXIT_DBG((" xmlparser_dom_Document_natGetDocumentElement "));

    return (jshort)rc;
}

NATEXPORT jshort NATCALL Java_com_nds_core_epg_xmlparser_dom_Document_natGetElementsByTagName( NatEnv *env , jobject jthis, jstring jname, jobject jthat )
{
    STATUS rc = IXML_WRONG_DOCUMENT_ERR;
    IXML_NodeList *ptr = NULL;
    IXML_Document *docPtr = NULL;

    NAT_INT_OBJREF result = (NAT_INT_OBJREF)NAT_GET_OBJREF( env, jthat );

    DOCUMENT_OBJREF jniDocRef = NULLVAL;
    jniDocRef=(DOCUMENT_OBJREF)NAT_GET_OBJREF(env, jthis);

    EPGE_ENTRY_DBG((" xmlparser_dom_Document_natGetElementsByTagName "));

    IF_JNI_DOCUMENT_INVALID(jniDocRef)
    {
        return rc; /* Error Result - Exception will be raised at Java Layer*/
    }

    CollapseJavaStringToANSI( env, jname );
    docPtr = GET_XMLDOM_DOCUMENT_REF(jniDocRef);
    rc  =   APIXMLDomGetElementByTagName( docPtr, tempStringBuffer, &ptr );

    if ( rc == IXML_SUCCESS )
    {
        /**result = (jint)ptr;*/
        NAT_SET_INT(env, result, value, (jint)ptr);
    }

    EPGE_EXIT_DBG((" xmlparser_dom_Document_natGetElementsByTagName "));

    return (jshort)rc;
}

NATEXPORT jshort NATCALL Java_com_nds_core_epg_xmlparser_dom_Document_natGetInternalMemoryUsage( NatEnv *env , jobject jthis, jobject jthat )
{
    ULONG temp = 0;
    IXML_Document *docPtr = NULL;

    STATUS rc = IXML_WRONG_DOCUMENT_ERR;
    NAT_INT_OBJREF result = (NAT_INT_OBJREF)NAT_GET_OBJREF( env, jthat );

	DOCUMENT_OBJREF jniDocRef = NULLVAL;
    jniDocRef=(DOCUMENT_OBJREF)NAT_GET_OBJREF(env, jthis);
	
    EPGE_ENTRY_DBG((" xmlparser_dom_Document_natGetInternalMemoryUsage "));

    IF_JNI_DOCUMENT_INVALID(jniDocRef)
    {
        return rc; /* Error Result - Exception will be raised at Java Layer*/
    }

    docPtr = GET_XMLDOM_DOCUMENT_REF(jniDocRef);
    rc = APIXMLDomMemoryUsage( docPtr, &temp );
    if ( rc == IXML_SUCCESS )
    {
        /**result = (jint)temp;*/
        NAT_SET_INT(env, result, value, (jint)temp);
    }

    EPGE_EXIT_DBG((" xmlparser_dom_Document_natGetInternalMemoryUsage "));

    return (jshort)rc;
}


/* *********************** NODES *************************** */
static
void nodeFinalizer( void *env, jobject jthis ) // TODO: to confirm the changes
{
    NODE_INTERNALS_REF node_internals = (NODE_INTERNALS_REF)NAT_GET_OBJREF(env, jthis);
    
    /*JNIDocument *jniDocRef = node_internals->doc;*/
    JNIDocument *jniDocRef = ((JNIDocument*)NAT_GET_INT(env, node_internals, domContext));

    EPGE_ENTRY_DBG((" nodeFinalizer "));

    jniDocRef->docRefCount --;
    if(jniDocRef->docRefCount == 0)
    {
        APIFree(jniDocRef);
        jniDocRef = NULL;
        NAT_SET_INT(env, node_internals, domContext, (jint)NULL);
    }
    EPGE_EXIT_DBG((" nodeFinalizer "));
}

NATEXPORT void NATCALL Java_com_nds_core_epg_xmlparser_dom_Node_natDispose( NatEnv *env , jobject jthis )
{
    EPGE_ENTRY_DBG((" xmlparser_dom_Node_natDispose "));

    nodeFinalizer( env, jthis );

    EPGE_EXIT_DBG((" xmlparser_dom_Node_natDispose "));
}


NATEXPORT void NATCALL Java_com_nds_core_epg_xmlparser_dom_Node_natConstructor( NatEnv *env , jobject jthis )
{
    NODE_INTERNALS_REF node_internals = (NODE_INTERNALS_REF)NAT_GET_OBJREF(env, jthis);
    /*JNIDocument *jniDocRef = node_internals->doc;*/
    JNIDocument *jniDocRef = ((JNIDocument*)NAT_GET_INT(env, node_internals, domContext));
    EPGE_ENTRY_DBG((" xmlparser_dom_Node_natConstructor "));

    jniDocRef->docRefCount ++;
#ifndef FEATURE_STANDARD_JNI
    uChaiSetFinalizeCallback( env, jthis, nodeFinalizer );
#endif

    EPGE_EXIT_DBG((" xmlparser_dom_Node_natConstructor "));
}


NATEXPORT jstring NATCALL Java_com_nds_core_epg_xmlparser_dom_Node_natGetNodeNameString(NatEnv *env , jobject jthis)
{
    jstring jRet = 0;
    NODE_INTERNALS_REF node = (NODE_INTERNALS_REF)NAT_GET_OBJREF(env, jthis);
    /*JNIDocument *jniDocRef = node->doc;*/
    JNIDocument *jniDocRef = ((JNIDocument*)NAT_GET_INT(env, node, domContext));
    ULONG arrayLen = MAX_STRING_BUFFER_SIZE;
    STATUS  rc = IXML_WRONG_DOCUMENT_ERR;

    EPGE_ENTRY_DBG((" xmlparser_dom_Node_natGetNodeNameString "));

    IF_JNI_DOCCONTEXT_INVALID(jniDocRef)
    {
        return rc;
    }

    /* The array "tempStringBuffer" is of 4KB,
       so we assume that we will not have the node size more than 4KB.
       The following function will update the arrayLen according
       to the string length of the node name.
    */
    memset( tempStringBuffer, 0, MAX_STRING_BUFFER_SIZE );
    /*rc = APIXMLDomNodeName( node->node, tempStringBuffer, &arrayLen );*/
    rc = APIXMLDomNodeName( (IXML_Node*)NAT_GET_INT(env, node, nativeReference), tempStringBuffer, &arrayLen );

    if( rc == IXML_SUCCESS )
    {
        tempStringBuffer[arrayLen] = '\0';
        tempStringBuffer[arrayLen + 1] = '\0';
        /*Following function allocates the java object using byte array*/
        jRet = allocateJavaStringFromDVBString( env, tempStringBuffer );
    }

    EPGE_EXIT_DBG((" xmlparser_dom_Node_natGetNodeNameString "));
    return jRet;
}

NATEXPORT jstring NATCALL Java_com_nds_core_epg_xmlparser_dom_Node_natGetNodeValue( NatEnv *env , jobject jthis )
{
    NODE_INTERNALS_REF node = (NODE_INTERNALS_REF)NAT_GET_OBJREF(env, jthis);
    /*JNIDocument *jniDocRef = node->doc;*/
    JNIDocument *jniDocRef = ((JNIDocument*)NAT_GET_INT(env, node, domContext));
    STATUS rc = IXML_WRONG_DOCUMENT_ERR;
    ULONG arrayLen = MAX_STRING_BUFFER_SIZE;
    jstring jRet = 0;

    EPGE_ENTRY_DBG((" xmlparser_dom_Node_natGetNodeValue "));

    IF_JNI_DOCCONTEXT_INVALID(jniDocRef)
    {
        return rc;
    }

    memset( tempStringBuffer, 0 , MAX_STRING_BUFFER_SIZE );

    /*rc = APIXMLDomNodeValue( node->node, tempStringBuffer, &arrayLen );*/
    rc = APIXMLDomNodeValue( (IXML_Node*)NAT_GET_INT(env, node, nativeReference), tempStringBuffer, &arrayLen );

    if(rc == IXML_SUCCESS)
    {
        /*Following function allocates the java object using byte array*/
        jRet = allocateJavaStringFromDVBString( env, tempStringBuffer );
    }

    EPGE_EXIT_DBG((" xmlparser_dom_Node_natGetNodeValue "));
    return jRet;
}

NATEXPORT jshort NATCALL Java_com_nds_core_epg_xmlparser_dom_Node_natGetAttributeNode( NatEnv *env , jobject jthis, jstring jname, jobject jthat )
{
    NODE_INTERNALS_REF node = (NODE_INTERNALS_REF)NAT_GET_OBJREF(env, jthis);
    /*JNIDocument *jniDocRef = node->doc;*/
    JNIDocument *jniDocRef = ((JNIDocument*)NAT_GET_INT(env, node, domContext));
    
    NAT_INT_OBJREF result = (NAT_INT_OBJREF )NAT_GET_OBJREF( env, jthat );
    STATUS rc = IXML_WRONG_DOCUMENT_ERR;
    IXML_Node *ptr = NULL;

    EPGE_ENTRY_DBG((" xmlparser_dom_Node_natGetAttributeNode "));

    IF_JNI_DOCCONTEXT_INVALID(jniDocRef)
    {
        return rc;
    }

    CollapseJavaStringToANSI( env, jname );

    /*rc = APIXMLDomElementAttributeNode( node->node, (const UBYTE *)tempStringBuffer, &ptr );*/
    rc = APIXMLDomElementAttributeNode( (IXML_Node*)NAT_GET_INT(env, node, nativeReference), (const UBYTE *)tempStringBuffer, &ptr );

    if( (rc == IXML_SUCCESS) || (rc == ERR_XMLDOM_DATA_NOT_AVAILABLE) )
    {
        /**result = (jint)ptr;*/
        NAT_SET_INT(env, result, value, (jint)ptr);
    }

    EPGE_EXIT_DBG((" xmlparser_dom_Node_natGetAttributeNode "));
    return (jshort)rc;
}

NATEXPORT jshort NATCALL Java_com_nds_core_epg_xmlparser_dom_Node_natGetFirstChild( NatEnv *env , jobject jthis, jobject jthat )
{
    NODE_INTERNALS_REF node = (NODE_INTERNALS_REF)NAT_GET_OBJREF(env, jthis);
    /*JNIDocument *jniDocRef = node->doc;*/
    JNIDocument *jniDocRef = ((JNIDocument*)NAT_GET_INT(env, node, domContext));
    
    NAT_INT_OBJREF result = (NAT_INT_OBJREF)NAT_GET_OBJREF( env, jthat );
    STATUS rc = IXML_WRONG_DOCUMENT_ERR;
    IXML_Node *ptr = NULL;

    EPGE_ENTRY_DBG((" xmlparser_dom_Node_natGetFirstChild "));

    IF_JNI_DOCCONTEXT_INVALID(jniDocRef)
    {
        return rc;
    }

    /*rc = APIXMLDomNodeFirstChild( node->node, &ptr );*/
    rc = APIXMLDomNodeFirstChild( (IXML_Node*)NAT_GET_INT(env, node, nativeReference), &ptr );
    
    if ( rc == IXML_SUCCESS )
    {
        /**result = (jint)ptr;*/
        NAT_SET_INT(env, result, value, (jint)ptr);
    }

    EPGE_EXIT_DBG((" xmlparser_dom_Node_natGetFirstChild "));
    return (jshort)rc;
}

NATEXPORT jshort NATCALL Java_com_nds_core_epg_xmlparser_dom_Node_natGetLastChild( NatEnv *env , jobject jthis, jobject jthat )
{
    NODE_INTERNALS_REF node = (NODE_INTERNALS_REF)NAT_GET_OBJREF(env, jthis);
    /*JNIDocument *jniDocRef = node->doc;*/
    JNIDocument *jniDocRef = ((JNIDocument*)NAT_GET_INT(env, node, domContext));
    NAT_INT_OBJREF result = (NAT_INT_OBJREF)NAT_GET_OBJREF( env, jthat );
    STATUS rc = IXML_WRONG_DOCUMENT_ERR;
    IXML_Node *ptr = NULL;

    EPGE_ENTRY_DBG((" xmlparser_dom_Node_natGetLastChild "));

    IF_JNI_DOCCONTEXT_INVALID(jniDocRef)
    {
        return rc;
    }

    /*rc = APIXMLDomNodeLastChild( node->node, &ptr );*/
    rc = APIXMLDomNodeLastChild((IXML_Node*)NAT_GET_INT(env, node, nativeReference), &ptr );
    if ( rc == IXML_SUCCESS )
    {
        /**result = (jint)ptr;*/
        NAT_SET_INT(env, result, value, (jint)ptr);
    }

    EPGE_EXIT_DBG((" xmlparser_dom_Node_natGetLastChild "));
    return (jshort)rc;
}

NATEXPORT jshort NATCALL Java_com_nds_core_epg_xmlparser_dom_Node_natGetNext( NatEnv *env , jobject jthis, jobject jthat )
{
    NODE_INTERNALS_REF node = (NODE_INTERNALS_REF)NAT_GET_OBJREF(env, jthis);
    /*JNIDocument *jniDocRef = node->doc;*/
    JNIDocument *jniDocRef = ((JNIDocument*)NAT_GET_INT(env, node, domContext));
    NAT_INT_OBJREF result = (NAT_INT_OBJREF)NAT_GET_OBJREF( env, jthat );
    STATUS rc = IXML_WRONG_DOCUMENT_ERR;
    IXML_Node *ptr = NULL;

    EPGE_ENTRY_DBG((" xmlparser_dom_Node_natGetNext "));

    IF_JNI_DOCCONTEXT_INVALID(jniDocRef)
    {
        return rc;
    }

    /*rc = APIXMLDomNodeNextSibling( node->node, &ptr );*/
    rc = APIXMLDomNodeNextSibling( (IXML_Node*)NAT_GET_INT(env, node, nativeReference), &ptr );
    if ( rc == IXML_SUCCESS )
    {
        /**result = (jint)ptr;*/
        NAT_SET_INT(env, result, value, (jint)ptr);
    }

    EPGE_EXIT_DBG((" xmlparser_dom_Node_natGetNext "));
    return (jshort)rc;
}


NATEXPORT jshort NATCALL Java_com_nds_core_epg_xmlparser_dom_Node_natGetType( NatEnv *env , jobject jthis, jobject jthat )
{
    NODE_INTERNALS_REF node = (NODE_INTERNALS_REF)NAT_GET_OBJREF(env, jthis);
    /*JNIDocument *jniDocRef = node->doc;*/
    JNIDocument *jniDocRef = ((JNIDocument*)NAT_GET_INT(env, node, domContext));
    NAT_INT_OBJREF result = (NAT_INT_OBJREF)NAT_GET_OBJREF( env, jthat );
    STATUS rc = IXML_WRONG_DOCUMENT_ERR;
    IXML_NODE_TYPE t;

    EPGE_ENTRY_DBG((" xmlparser_dom_Node_natGetType "));

    IF_JNI_DOCCONTEXT_INVALID(jniDocRef)
    {
        return rc;
    }

    /*rc = APIXMLDomNodeType( node->node, &t );*/
    rc = APIXMLDomNodeType((IXML_Node*)NAT_GET_INT(env, node, nativeReference), &t );
    if ( rc == IXML_SUCCESS )
    {
        /**result = (jint)t;*/
        NAT_SET_INT(env, result, value, (jint)t);
    }

    EPGE_EXIT_DBG((" xmlparser_dom_Node_natGetType "));
    return (jshort)rc;
}

NATEXPORT jshort NATCALL Java_com_nds_core_epg_xmlparser_dom_Node_natGetParent( NatEnv *env , jobject jthis, jobject jthat )
{
    NODE_INTERNALS_REF node = (NODE_INTERNALS_REF)NAT_GET_OBJREF(env, jthis);
    /*JNIDocument *jniDocRef = node->doc;*/
    JNIDocument *jniDocRef = ((JNIDocument*)NAT_GET_INT(env, node, domContext));
    NAT_INT_OBJREF result = (NAT_INT_OBJREF)NAT_GET_OBJREF( env, jthat );
    STATUS rc = IXML_WRONG_DOCUMENT_ERR;
    IXML_Node *ptr = NULL;

    EPGE_ENTRY_DBG((" xmlparser_dom_Node_natGetParent "));

    IF_JNI_DOCCONTEXT_INVALID(jniDocRef)
    {
        return rc;
    }

    /*rc = APIXMLDomNodeParent( node->node, &ptr );*/
    rc = APIXMLDomNodeParent((IXML_Node*)NAT_GET_INT(env, node, nativeReference), &ptr );
    if ( rc == IXML_SUCCESS )
    {
        /**result = (jint)ptr;*/
        NAT_SET_INT(env, result, value, (jint)ptr);
    }

    EPGE_EXIT_DBG((" xmlparser_dom_Node_natGetParent "));
    return (jshort)rc;
}

NATEXPORT jshort NATCALL Java_com_nds_core_epg_xmlparser_dom_Node_natGetPrevious( NatEnv *env , jobject jthis, jobject jthat )
{
    NODE_INTERNALS_REF node = (NODE_INTERNALS_REF)NAT_GET_OBJREF(env, jthis);
    /*JNIDocument *jniDocRef = node->doc;*/
    JNIDocument *jniDocRef = ((JNIDocument*)NAT_GET_INT(env, node, domContext));
    NAT_INT_OBJREF result = (NAT_INT_OBJREF)NAT_GET_OBJREF( env, jthat );
    STATUS rc = IXML_WRONG_DOCUMENT_ERR;
    IXML_Node *ptr = NULL;

    EPGE_ENTRY_DBG((" xmlparser_dom_Node_natGetPrevious "));

    IF_JNI_DOCCONTEXT_INVALID(jniDocRef)
    {
        return rc;
    }

    /*rc = APIXMLDomNodePrevSibling( node->node, &ptr );*/
    rc = APIXMLDomNodePrevSibling((IXML_Node*)NAT_GET_INT(env, node, nativeReference), &ptr );
    if ( rc == IXML_SUCCESS )
    {
        /**result = (jint)ptr;*/
        NAT_SET_INT(env, result, value, (jint)ptr);
    }

    EPGE_EXIT_DBG((" xmlparser_dom_Node_natGetPrevious "));
    return (jshort)rc;
}

NATEXPORT jshort NATCALL Java_com_nds_core_epg_xmlparser_dom_Node_natHasChildren( NatEnv *env , jobject jthis, jobject jthat )
{
    NODE_INTERNALS_REF node = (NODE_INTERNALS_REF)NAT_GET_OBJREF(env, jthis);
    /*JNIDocument *jniDocRef = node->doc;*/
    JNIDocument *jniDocRef = ((JNIDocument*)NAT_GET_INT(env, node, domContext));
    STATUS rc = IXML_WRONG_DOCUMENT_ERR;

    NAT_BOOL_OBJREF result = (NAT_BOOL_OBJREF)NAT_GET_OBJREF( env, jthat );

    BOOLEAN r = FALSE;

    EPGE_ENTRY_DBG((" xmlparser_dom_Node_natHasChildren "));

    IF_JNI_DOCCONTEXT_INVALID(jniDocRef)
    {
        return rc;
    }

    /*rc = APIXMLDomNodeHasChildren( node->node, &r );*/
    rc = APIXMLDomNodeHasChildren((IXML_Node*)NAT_GET_INT(env, node, nativeReference), &r );
    if ( rc == IXML_SUCCESS )
    {
        if ( r == TRUE )
        {
            /**result = (jboolean)1;*/
            NAT_SET_BOOLEAN(env, result, value, (jboolean)1);
        } else {
            /**result = (jboolean)0;*/
            NAT_SET_BOOLEAN(env, result, value, (jboolean)0);
        }
    }

    EPGE_EXIT_DBG((" xmlparser_dom_Node_natHasChildren "));
    return (jshort)rc;
}

NATEXPORT jshort NATCALL Java_com_nds_core_epg_xmlparser_dom_Node_natGetChildren( NatEnv *env , jobject jthis, jobject jthat )
{
    STATUS rc = IXML_WRONG_DOCUMENT_ERR;
    IXML_NodeList *ptr = NULL;
    NODE_INTERNALS_REF node = (NODE_INTERNALS_REF)NAT_GET_OBJREF(env, jthis);
    /*JNIDocument *jniDocRef = node->doc;*/
    JNIDocument *jniDocRef = ((JNIDocument*)NAT_GET_INT(env, node, domContext));
    NAT_INT_OBJREF result = (NAT_INT_OBJREF)NAT_GET_OBJREF( env, jthat );

    EPGE_ENTRY_DBG((" xmlparser_dom_Node_natGetChildren "));

    IF_JNI_DOCCONTEXT_INVALID(jniDocRef)
    {
        return rc;
    }

    /*rc = APIXMLDomNodeChildren( node->node, &ptr );*/
    rc = APIXMLDomNodeChildren((IXML_Node*)NAT_GET_INT(env, node, nativeReference), &ptr );

    if ( rc == IXML_SUCCESS )
    {
        /**result = (jint)ptr;*/
         NAT_SET_INT(env, result, value, (jint)ptr);
    }

    EPGE_EXIT_DBG((" xmlparser_dom_Node_natGetChildren "));
    return (jshort)rc;
}

NATEXPORT jshort NATCALL Java_com_nds_core_epg_xmlparser_dom_Node_natGetAttributes( NatEnv *env , jobject jthis, jobject jthat )
{
    STATUS rc = IXML_WRONG_DOCUMENT_ERR;
    IXML_NamedNodeMap *ptr = NULL;
    NODE_INTERNALS_REF node = (NODE_INTERNALS_REF)NAT_GET_OBJREF(env, jthis);
    /*JNIDocument *jniDocRef = node->doc;*/
    JNIDocument *jniDocRef = ((JNIDocument*)NAT_GET_INT(env, node, domContext));
    NAT_INT_OBJREF result = (NAT_INT_OBJREF)NAT_GET_OBJREF( env, jthat );

    EPGE_ENTRY_DBG((" xmlparser_dom_Node_natGetAttributes "));

    IF_JNI_DOCCONTEXT_INVALID(jniDocRef)
    {
        return rc;
    }

    /*rc = APIXMLDomNodeAttributes( node->node, &ptr );*/
    rc = APIXMLDomNodeAttributes((IXML_Node*)NAT_GET_INT(env, node, nativeReference), &ptr );
    if ( rc == IXML_SUCCESS )
    {
        /**result = (jint)ptr;*/
        NAT_SET_INT(env, result, value, (jint)ptr);
    }

    EPGE_EXIT_DBG((" xmlparser_dom_Node_natGetAttributes "));
    return (jshort)rc;
}

/* *********************** NODE LIST *************************** */

static void nodeListFinalizer( void *env, jobject jthis )
{
    NODELIST_INTERNALS_REF nodelist = (NODELIST_INTERNALS_REF)NAT_GET_OBJREF( env, jthis );
    /*JNIDocument *jniDocRef = nodelist->doc;*/
    JNIDocument *jniDocRef = (JNIDocument*)NAT_GET_INT(env, nodelist, domContext);
    STATUS rc = ERROR;

    EPGE_ENTRY_DBG((" xmlparser_dom_NodeList_nodeListFinalizer "));

    /*rc = APIXMLDomReleaseNodeList( nodelist->nodeList );*/
    rc = APIXMLDomReleaseNodeList((IXML_NodeList*)NAT_GET_INT(env, nodelist, nativeReference));
    if( rc == IXML_SUCCESS )
    {
        jniDocRef->docRefCount --;
        if(jniDocRef->docRefCount == 0)
        {
            APIFree(jniDocRef);
            jniDocRef = NULL;
            NAT_SET_INT(env, nodelist, domContext, (jint)NULL);
        }
        /*nodelist->nodeList = NULL;*/
        NAT_SET_INT(env, nodelist, nativeReference, (jint)NULL);
    }

    EPGE_EXIT_DBG((" xmlparser_dom_NodeList_nodeListFinalizer "));
}

NATEXPORT void NATCALL Java_com_nds_core_epg_xmlparser_dom_NodeList_natConstructor( NatEnv *env , jobject jthis )
{
    NODELIST_INTERNALS_REF nodelist = (NODELIST_INTERNALS_REF)NAT_GET_OBJREF( env, jthis );
    /*JNIDocument *jniDocRef = nodelist->doc;*/
    JNIDocument *jniDocRef = (JNIDocument*)NAT_GET_INT(env, nodelist, domContext);
    EPGE_ENTRY_DBG((" xmlparser_dom_NodeList_natConstructor "));

    jniDocRef->docRefCount ++;

#ifndef FEATURE_STANDARD_JNI
    uChaiSetFinalizeCallback( env, jthis, nodeListFinalizer );
#endif

    EPGE_EXIT_DBG((" xmlparser_dom_NodeList_natConstructor "));
}

NATEXPORT void NATCALL Java_com_nds_core_epg_xmlparser_dom_NodeList_natDispose( NatEnv *env , jobject jthis )
{
    EPGE_ENTRY_DBG((" xmlparser_dom_NodeList_natDispose "));

    nodeListFinalizer( env, jthis );

    EPGE_EXIT_DBG((" xmlparser_dom_NodeList_natDispose "));
}

NATEXPORT jshort NATCALL Java_com_nds_core_epg_xmlparser_dom_NodeList_natGetLength( NatEnv *env , jobject jthis, jobject jthat )
{
    NODELIST_INTERNALS_REF nodelist = (NODELIST_INTERNALS_REF)NAT_GET_OBJREF( env, jthis );
    /*JNIDocument *jniDocRef = nodelist->doc;*/
    JNIDocument *jniDocRef = (JNIDocument*)NAT_GET_INT(env, nodelist, domContext);
    NAT_INT_OBJREF result = (NAT_INT_OBJREF)NAT_GET_OBJREF( env, jthat );
    STATUS rc = IXML_WRONG_DOCUMENT_ERR;
    ULONG len = 0;

    EPGE_ENTRY_DBG((" xmlparser_dom_NodeList_natGetLength "));
    /*iXML returns length as 1 if there are no nodes in a NodeList.
    If there are no nodes in the NodeList, length of NodeList is 0*/

    IF_JNI_DOCCONTEXT_INVALID(jniDocRef)
    {
        return rc;
    }
    if(((IXML_NodeList*)NAT_GET_INT(env, nodelist, nativeReference))->nodeItem != NULL)
    /*if( nodelist->nodeList->nodeItem != NULL )*/
    {
        /*rc = APIXMLDomNodeListLength( nodelist->nodeList, &len );*/
        rc = APIXMLDomNodeListLength( (IXML_NodeList*)NAT_GET_INT(env, nodelist, nativeReference), &len );

        if( rc == IXML_SUCCESS )
        {
            /**result = len;*/
            NAT_SET_INT(env, result, value, len);
        }
    }
    else
    {
        /**result = 0;*/
        NAT_SET_INT(env, result, value, 0);
        rc = IXML_SUCCESS;
    }

    EPGE_EXIT_DBG((" xmlparser_dom_NodeList_natGetLength "));
    return (jshort)rc;
}



NATEXPORT jshort NATCALL Java_com_nds_core_epg_xmlparser_dom_NodeList_natGetItem( NatEnv *env , jobject jthis, jint jItemIndex, jobject jthat )
{
    NODELIST_INTERNALS_REF nodelist = (NODELIST_INTERNALS_REF)NAT_GET_OBJREF( env, jthis );
    /*JNIDocument *jniDocRef = nodelist->doc;*/
    JNIDocument *jniDocRef = (JNIDocument*)NAT_GET_INT(env, nodelist, domContext);
    NAT_INT_OBJREF result = (NAT_INT_OBJREF)NAT_GET_OBJREF( env, jthat );
    
    STATUS rc = IXML_WRONG_DOCUMENT_ERR;
    IXML_Node *ptr = NULL;

    EPGE_ENTRY_DBG((" xmlparser_dom_NodeList_natGetItem "));

    IF_JNI_DOCCONTEXT_INVALID(jniDocRef)
    {
        return rc;
    }

    /*rc = APIXMLDomNodeListItem( nodelist->nodeList, jItemIndex, &ptr );*/
    rc = APIXMLDomNodeListItem((IXML_NodeList*)NAT_GET_INT(env, nodelist, nativeReference), jItemIndex, &ptr );

    if( rc == IXML_SUCCESS )
    {
        /**result = (jint)ptr;*/
        NAT_SET_INT(env, result, value, (jint)ptr);
    }

    EPGE_EXIT_DBG((" xmlparser_dom_NodeList_natGetItem "));
    return (jshort)rc;
}


/* *********************** NAMEDNODEMAP *************************** */


static
void namedNodeMapFinalizer( void *env, jobject jthis )
{
    NAMEDNODEMAP_INTERNALS_REF nnMap = (NAMEDNODEMAP_INTERNALS_REF)NAT_GET_OBJREF( env, jthis );
    /*JNIDocument *jniDocRef = nnMap->doc;*/
    JNIDocument *jniDocRef = (JNIDocument*)NAT_GET_INT(env, nnMap, domContext);
    STATUS rc = ERROR;

    EPGE_ENTRY_DBG((" xmlparser_dom_NamedNodeMap_namedNodeMapFinalizer "));

    /*rc = APIXMLDomReleaseNamedNodeMap( nnMap->namedNodeMap );*/
    rc = APIXMLDomReleaseNamedNodeMap((IXML_NamedNodeMap*)NAT_GET_INT(env, nnMap, nativeReference));
    if( rc == IXML_SUCCESS )
    {
        jniDocRef->docRefCount --;
        if(jniDocRef->docRefCount == 0)
        {
            APIFree(jniDocRef);
            jniDocRef = NULL;
            NAT_SET_INT(env, nnMap, domContext, (jint)NULL);
        }
        /*nnMap->namedNodeMap = NULL;*/
        NAT_SET_INT(env, nnMap, nativeReference, (jint)NULL);
    }

    EPGE_EXIT_DBG((" xmlparser_dom_NamedNodeMap_namedNodeMapFinalizer "));

}

NATEXPORT void NATCALL Java_com_nds_core_epg_xmlparser_dom_NamedNodeMap_natConstructor( NatEnv *env , jobject jthis )
{
    NAMEDNODEMAP_INTERNALS_REF nnMap = (NAMEDNODEMAP_INTERNALS_REF)NAT_GET_OBJREF( env, jthis );
    /*JNIDocument *jniDocRef = nnMap->doc;*/
    JNIDocument *jniDocRef = (JNIDocument*)NAT_GET_INT(env, nnMap, domContext);
    EPGE_ENTRY_DBG((" xmlparser_dom_NamedNodeMap_natConstructor "));

    jniDocRef->docRefCount ++;

#ifndef FEATURE_STANDARD_JNI
    uChaiSetFinalizeCallback( env, jthis, namedNodeMapFinalizer );
#endif

    EPGE_EXIT_DBG((" xmlparser_dom_NamedNodeMap_natConstructor "));
}

NATEXPORT void NATCALL Java_com_nds_core_epg_xmlparser_dom_NamedNodeMap_natDispose( NatEnv *env , jobject jthis )
{
    EPGE_ENTRY_DBG((" xmlparser_dom_NamedNodeMap_natDispose "));

    namedNodeMapFinalizer( env, jthis );

    EPGE_EXIT_DBG((" xmlparser_dom_NamedNodeMap_natDispose "));
}

NATEXPORT jshort NATCALL Java_com_nds_core_epg_xmlparser_dom_NamedNodeMap_natGetItem( NatEnv *env , jobject jthis, jint jItemIndex, jobject jthat )
{
    NAMEDNODEMAP_INTERNALS_REF namedNodeMap = (NAMEDNODEMAP_INTERNALS_REF)NAT_GET_OBJREF( env, jthis );
    /*JNIDocument *jniDocRef = namedNodeMap->doc;*/
    JNIDocument *jniDocRef = (JNIDocument*)NAT_GET_INT(env, namedNodeMap, domContext);
    NAT_INT_OBJREF result = (NAT_INT_OBJREF)NAT_GET_OBJREF( env, jthat );
    STATUS rc = IXML_WRONG_DOCUMENT_ERR;
    IXML_Node *ptr = NULL;

    EPGE_ENTRY_DBG((" xmlparser_dom_NamedNodeMap_natGetItem "));

    IF_JNI_DOCCONTEXT_INVALID(jniDocRef)
    {
        return rc;
    }

    /*rc = APIXMLDomNamedNodeMapItem( namedNodeMap->namedNodeMap, (ULONG)jItemIndex, &ptr );*/
    rc = APIXMLDomNamedNodeMapItem((IXML_NamedNodeMap*)NAT_GET_INT(env, namedNodeMap, nativeReference), (ULONG)jItemIndex, &ptr );
    if ( rc == IXML_SUCCESS )
    {
        /**result = (jint)ptr;*/
        NAT_SET_INT(env, result, value, (jint)ptr);
    }

    EPGE_EXIT_DBG((" xmlparser_dom_NamedNodeMap_natGetItem "));
    return (jshort)rc;
}

NATEXPORT jshort NATCALL Java_com_nds_core_epg_xmlparser_dom_NamedNodeMap_natGetNamedItem( NatEnv *env , jobject jthis, jstring jname, jobject jthat )
{
    NAMEDNODEMAP_INTERNALS_REF namedNodeMap = (NAMEDNODEMAP_INTERNALS_REF)NAT_GET_OBJREF( env, jthis );
    /*JNIDocument *jniDocRef = namedNodeMap->doc;*/
    JNIDocument *jniDocRef = (JNIDocument*)NAT_GET_INT(env, namedNodeMap, domContext);
    NAT_INT_OBJREF result = (NAT_INT_OBJREF)NAT_GET_OBJREF( env, jthat );
    STATUS rc = IXML_WRONG_DOCUMENT_ERR;
    IXML_Node *ptr = NULL;

    EPGE_ENTRY_DBG((" xmlparser_dom_NamedNodeMap_natGetNamedItem "));

    IF_JNI_DOCCONTEXT_INVALID(jniDocRef)
    {
        return rc;
    }

    CollapseJavaStringToANSI( env, jname );

    /*rc = APIXMLDomNamedNodeMapNamedItem( namedNodeMap->namedNodeMap, tempStringBuffer, &ptr );*/
    rc = APIXMLDomNamedNodeMapNamedItem((IXML_NamedNodeMap*)NAT_GET_INT(env, namedNodeMap, nativeReference), tempStringBuffer, &ptr );
    if ( rc == IXML_SUCCESS )
    {
        /**result = (jint)ptr;*/
        NAT_SET_INT(env, result, value, (jint)ptr);
    }

    EPGE_EXIT_DBG((" xmlparser_dom_NamedNodeMap_natGetNamedItem "));
    return (jshort)rc;
}

NATEXPORT jshort NATCALL Java_com_nds_core_epg_xmlparser_dom_NamedNodeMap_natGetLength( NatEnv *env , jobject jthis, jobject jthat )
{
    NAMEDNODEMAP_INTERNALS_REF namedNodeMap = (NAMEDNODEMAP_INTERNALS_REF)NAT_GET_OBJREF( env, jthis );
    /*JNIDocument *jniDocRef = namedNodeMap->doc;*/
    JNIDocument *jniDocRef = (JNIDocument*)NAT_GET_INT(env, namedNodeMap, domContext);
    NAT_INT_OBJREF result = (NAT_INT_OBJREF)NAT_GET_OBJREF( env, jthat );
    STATUS rc = IXML_WRONG_DOCUMENT_ERR;
    ULONG len = 0;

    EPGE_ENTRY_DBG((" xmlparser_dom_NamedNodeMap_natGetLength "));

    IF_JNI_DOCCONTEXT_INVALID(jniDocRef)
    {
        return rc;
    }

    /*rc = APIXMLDomNamedNodeMapLength( namedNodeMap->namedNodeMap, &len );*/
    rc = APIXMLDomNamedNodeMapLength((IXML_NamedNodeMap*)NAT_GET_INT(env, namedNodeMap, nativeReference), &len );
    if ( rc == IXML_SUCCESS )
    {
        /**result = (jint)len;*/
        NAT_SET_INT(env, result, value, (jint)len);
    }

    EPGE_EXIT_DBG((" xmlparser_dom_NamedNodeMap_natGetLength "));
    return (jshort)rc;
}


/* ****************************************************************************
**************************************************************************** */

#endif      /* FEATURE_XMLDOM_PARSER */

/* ****************************************************************************

  E N D   O F   S O U R C E

**************************************************************************** */

