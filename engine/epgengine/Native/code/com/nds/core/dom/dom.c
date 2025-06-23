#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#include "mchai.h"
#endif
#include "type.h"
#include "apitype.h"
#include "natdata.h"
#include "com_nds.h"
#include "nds_comm.h"
#include "api_cmm.h"

#include "api_ieng.h"
#include "nat.h"
#include "applog.h"


#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)  EPGE_BDOM_DBG(params)
#else
    #define  EPGE_DBG(params)
#endif


#ifdef ENABLE_LP64_SUPPORT
    /*The null check here is to avoid adding the malloc buffer base to the varName when
      it is actually being passed as NULL.*/
    #define DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(typeCast, domObject, varName) \
        (typeCast *)((NAT_GET_INT(env, domObject,varName) != 0) ? \
        ((uintptr_t)NAT_GET_INT(env, domObject,varName) + (uintptr_t)APIGetMallocBufferBase()) : (uintptr_t)NULL);

    /*The null check here is to avoid ptr value getting corrupted when it is actully a NULL value.*/
    #define DOM_JNI_CONVERT_JINT_POINTER_TO_VAL(typeCast, ptr) \
        (typeCast *)((ptr != NULL) ? ((uintptr_t)ptr -  (uintptr_t)APIGetMallocBufferBase()) : (uintptr_t)NULL);
#else
    #define DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(typeCast, domObject, varName) (typeCast *)NAT_GET_INT(env, domObject, varName);
#endif


typedef struct tagDOCUMENT_INTERNALS
{
    jobject     listener;
    jint nativeReference;
} DOCUMENT_INTERNALS;
#ifndef FEATURE_STANDARD_JNI
typedef DOCUMENT_INTERNALS* DOC_INTERNALS_OBJ;

typedef struct tagBOOL_CLS
{
    jboolean value;
}BOOL_CLS;
typedef BOOL_CLS*       NAT_BOOL_OBJREF;

#else
typedef jobject DOC_INTERNALS_OBJ;
typedef jobject NAT_BOOL_OBJREF;
#endif

typedef struct tagDOCUMENT_INTERNALS_LOCAL
{
    jobject     listener;
    DOM_CONTEXT *nativeReference;
    jobject domObjectType;
    struct tagDOCUMENT_INTERNALS_LOCAL    *next;
} DOCUMENT_INTERNALS_LOCAL;

static

NatEnv  *domSessionGlobals          =   NULL;



static DOCUMENT_INTERNALS_LOCAL *domListHead       = NULL;

void com_nds_core_dom_shutdown(void)
{
    EPGE_ENTRY_DBG((" com_nds_core_dom_shutdown "));

    /*domDocumentObjectType = 0;*/
    domSessionGlobals     = NULL;

    EPGE_EXIT_DBG((" com_nds_core_dom_shutdown "));
}

#if 0
static
jobject findLiveJavaObjectForDOMContext( Globals *gp, DOM_CONTEXT *context )
{
    /* The code to perform a walk through the object heap is taken from compact() */
    /* The heap must be garbage collected BEFORE running this routine */

    u32 *data;
    u32 len;
    u32 offset;
    ObjRef obj_header;
    u16 obj_size;
    jobject rc  =   0;

    EPGE_ENTRY_DBG((" findLiveJavaObjectForDOMContext "));

    data = gp->java_heap->data;                     /* The object heap */
    offset = 0;                                     /* Current offset in walk through */
    len = gp->java_heap->next_free;                 /* End of used space (past last object) */

    while (offset < len)                            /* Walk defined heap objects */
    {
        obj_header = (ObjRef)*(data + offset);      /* Get header for current object */
        obj_size = get_obj_size(gp, obj_header);    /* Object size (offset to next object) */
        obj_size++;                                 /* ...plus the header itself */

        if ( GET_OBJTYPE( obj_header ) == domDocumentObjectType )
        {
            /*DOCUMENT_INTERNALS *ref = (DOCUMENT_INTERNALS*)GET_OBJPTR( gp, obj_header );*/
            DOC_INTERNALS_OBJ ref =   (DOC_INTERNALS_OBJ)NAT_GET_OBJREF( gp, obj_header ) ;
            DOM_CONTEXT *nat_ref = (DOM_CONTEXT *)NAT_GET_INT((NatEnv *)gp, ref, nativeReference);
            /*if ( ref->nativeReference == context ) */
            if ( nat_ref == context )
            {
                rc = obj_header;
                break;
            }
        }

        offset += obj_size;                         /* and skip on to next */
    }

    EPGE_EXIT_DBG((" findLiveJavaObjectForDOMContext "));

    return rc;
}
#endif

static
jobject findLiveJavaObjectForDOMContextusingLinkList( DOM_CONTEXT *context )
{
    jobject ret =0;
    DOCUMENT_INTERNALS_LOCAL *dl = domListHead;
       EPGE_ENTRY_DBG((" findLiveJavaObjectForDOMContextusingLinkList "));
    /* Find the linked list entry that relates to this dom */
    while (dl != NULL)
        {
             if (dl->nativeReference == context)
             {
               EPGE_DBG(("This DOM object was requested"));
               ret = dl->domObjectType;
               break;
             }
            dl = dl->next;
        }

    EPGE_EXIT_DBG((" findLiveJavaObjectForDOMContextusingLinkList "));

        return ret;



}




STATUS DomEvent(ULONG event, void *payload)
{
    DOM_CONTEXT *owner  =   NULL;
    jobject     target  =   0;
    jint        jevent  =   0;

    i16 firstMethodIndx = 0;

    EPGE_ENTRY_DBG((" DomEvent "));

    switch( event )
    {
    case EV_DOM_DATA_READY:
        owner = ((PL_DOM_DATA_READY*)payload)->context;
        jevent = 2;         /* Match in Document.java */
        break;
    case EV_DOM_OUT_OF_MEMORY:
        owner = ((PL_DOM_OUT_OF_MEMORY*)payload)->context;
        jevent = 1;         /* Match in Document.java */
        break;
    case EV_DOM_DATA_NOT_FOUND:
        owner = ((PL_DOM_DATA_NOT_FOUND*)payload)->context;
        jevent = 3;         /* Match in Document.java */
        break;
    case EV_DOM_CONTENT_CHANGED:
        owner = ((PL_DOM_CONTENT_CHANGED*)payload)->context;
        jevent = 5;         /* Match in Document.java */
        break;
    case EV_DOM_DOCUMENT_CHANGED:
        owner = ((PL_DOM_DOCUMENT_CHANGED*)payload)->context;
        jevent = 4;         /* Match in Document.java */
        break;
    }

    if ( owner != NULL && domSessionGlobals != NULL)
    {
        target = findLiveJavaObjectForDOMContextusingLinkList(owner);
        if ( target != 0 )
        {
            NAT_CLASSREF clsp =  NAT_GET_OBJCLASSREF((NatEnv *)domSessionGlobals, target);
            if(clsp != NULLVAL)
            {
                NAT_METHOD method;
#ifndef FEATURE_STANDARD_JNI
                firstMethodIndx = clsp->first_method_index;
#endif
                method  =   NAT_GET_METHOD((NatEnv *)domSessionGlobals, clsp, firstMethodIndx, "eventDispatch", "(I)V");
                CALL_VOID_METHOD_NPARAMS((NatEnv *)domSessionGlobals, method, target, 0, 1, jevent);
            }
            else
            {
                EPGE_DBG(("DomEvent: Failed to make Call-back as the Class pointer is NULL"));
            }
        }
    }

    EPGE_EXIT_DBG((" DomEvent "));

    return OK;
}

static
void documentFinalizer( void *env, jobject jthis )
{
    DOCUMENT_INTERNALS_LOCAL *dl = domListHead;
    DOCUMENT_INTERNALS_LOCAL *dl_prev = NULL;
    STATUS      rc              =   ERROR;
    DOC_INTERNALS_OBJ doc   =   (DOC_INTERNALS_OBJ)NAT_GET_OBJREF(env, jthis) ;

       EPGE_ENTRY_DBG((" documentFinalizer "));

    if(doc != NULLVAL)
    {
            DOM_CONTEXT *nat_ref = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_CONTEXT,doc, nativeReference);
            /*rc = APIDomUnload( node->nativeReference );*/
            rc = APIDomUnload(nat_ref);
            if( rc == OK )
            {
                /*doc->nativeReference = NULL;*/
                NAT_SET_INT(env, doc, nativeReference, NULL) ;
            }
    }
    else
    {
        EPGE_DBG(("Invalid obj ref"));
    }

    while(dl != NULL)
    {
        if(dl->domObjectType == jthis)
        {
            if(dl_prev == NULL) /*first node*/
            {
                domListHead = dl->next;
            }
            else
            {
                dl_prev->next = dl->next;
            }
            PDfree(dl);
            break;
        }

        dl_prev = dl;
        dl = dl->next;
    }
    EPGE_EXIT_DBG((" documentFinalizer "));
}

NATEXPORT jshort NATCALL Java_com_nds_core_dom_Document_constructor( NatEnv *env , jobject jthis )
{
    STATUS rc = ERROR;
    /*DOCUMENT_INTERNALS    *doc    =   (DOCUMENT_INTERNALS *)GET_OBJPTR( env, jthis );*/

    DOC_INTERNALS_OBJ doc   = NULLVAL;
    DOCUMENT_INTERNALS_LOCAL    *doc_node = NULL;
    DOM_CONTEXT *nat_ref = NULL;

    EPGE_ENTRY_DBG((" dom_Document_constructor "));


    doc =   (DOC_INTERNALS_OBJ)NAT_GET_OBJREF(env, jthis) ;
    doc_node = PDalloc(sizeof (DOCUMENT_INTERNALS_LOCAL));

    if((doc != NULLVAL) && (doc_node != NULL))
    {
        nat_ref = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_CONTEXT, doc, nativeReference);
        /*domDocumentObjectType =   GET_OBJTYPE( jthis );*/
        domSessionGlobals       =   (NatEnv*)env;

        rc = APIDomNew( &(nat_ref) );
#ifdef ENABLE_LP64_SUPPORT
        nat_ref = DOM_JNI_CONVERT_JINT_POINTER_TO_VAL(DOM_CONTEXT, nat_ref);
#endif
        NAT_SET_INT(env, doc, nativeReference, nat_ref);
        doc_node->listener = NAT_GET_OBJECT(env, doc, listener, "Lcom/nds/core/dom/DocumentEventListener");
        doc_node->nativeReference =DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_CONTEXT,doc, nativeReference);
        doc_node->domObjectType = jthis;

#ifndef FEATURE_STANDARD_JNI
        uChaiSetFinalizeCallback( env, jthis, documentFinalizer );
#endif
        if (domListHead == NULL)
        {
            /* 1st element in list */
            doc_node->next = NULL;
        }
        else
        {
             /* link into existing list */
             doc_node->next = domListHead;
        }
        domListHead = doc_node;
    }

    EPGE_EXIT_DBG((" dom_Document_constructor "));

    return (jshort)rc;
}

NATEXPORT void NATCALL Java_com_nds_core_dom_Document_dispose( NatEnv *env , jobject jthis )
{
    EPGE_ENTRY_DBG((" dom_Document_dispose "));

    documentFinalizer( env, jthis );

    EPGE_EXIT_DBG((" dom_Document_dispose "));
}

NATEXPORT jshort NATCALL Java_com_nds_core_dom_Document_doFlush( NatEnv *env , jobject jthis )
{
    STATUS rc = ERROR;
    /* DOCUMENT_INTERNALS   *doc    =   (DOCUMENT_INTERNALS *)GET_OBJPTR( env, jthis );*/
    DOC_INTERNALS_OBJ doc   =   (DOC_INTERNALS_OBJ)NAT_GET_OBJREF(env, jthis) ;
    if(doc != NULLVAL)
    {
        DOM_CONTEXT *nat_ref = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_CONTEXT, doc, nativeReference);
        EPGE_ENTRY_DBG((" dom_Document_doFlush "));

        rc = APIDomFlush( nat_ref);

    }

    EPGE_EXIT_DBG((" dom_Document_doFlush "));

    return (jshort)rc;
}

NATEXPORT jshort NATCALL Java_com_nds_core_dom_Document_doLoad( NatEnv *env , jobject jthis, jstring jname )
{
    STATUS rc = ERROR;
    /* DOCUMENT_INTERNALS   *doc    =   (DOCUMENT_INTERNALS *)GET_OBJPTR( env, jthis );*/
    DOC_INTERNALS_OBJ doc   =   (DOC_INTERNALS_OBJ)NAT_GET_OBJREF(env, jthis) ;
    if(doc != NULLVAL)
    {
        DOM_CONTEXT *nat_ref = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_CONTEXT, doc, nativeReference);
        EPGE_ENTRY_DBG((" dom_Document_doLoad "));

        CollapseJavaStringToANSI( env, jname );
        rc = APIDomLoad( nat_ref, tempStringBuffer );
    }
    EPGE_EXIT_DBG((" dom_Document_doLoad "));

    return rc;
}

NATEXPORT jshort NATCALL Java_com_nds_core_dom_Document_doLock( NatEnv *env , jobject jthis )
{
    STATUS rc = ERROR;
    /*DOCUMENT_INTERNALS    *doc    =   (DOCUMENT_INTERNALS *)GET_OBJPTR( env, jthis );*/
    DOC_INTERNALS_OBJ doc   =   (DOC_INTERNALS_OBJ)NAT_GET_OBJREF(env, jthis) ;
    if(doc != NULLVAL)
    {
        DOM_CONTEXT *nat_ref = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_CONTEXT, doc, nativeReference);
        EPGE_ENTRY_DBG((" dom_Document_doLock "));

        rc = APIDomLock( nat_ref );
    }

    EPGE_EXIT_DBG((" dom_Document_doLock "));

    return (jshort)rc;
}

NATEXPORT jshort NATCALL Java_com_nds_core_dom_Document_doUnlock( NatEnv *env , jobject jthis )
{
    STATUS rc = ERROR;
    /*DOCUMENT_INTERNALS    *doc    =   (DOCUMENT_INTERNALS *)GET_OBJPTR( env, jthis );*/
    DOC_INTERNALS_OBJ doc   =   (DOC_INTERNALS_OBJ)NAT_GET_OBJREF(env, jthis) ;
    if(doc != NULLVAL)
    {
        DOM_CONTEXT *nat_ref = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_CONTEXT, doc, nativeReference);
        EPGE_ENTRY_DBG((" dom_Document_doUnlock "));

        rc = APIDomUnlock( nat_ref );
    }
    EPGE_EXIT_DBG((" dom_Document_doUnlock "));

    return (jshort)rc;
}

NATEXPORT jshort NATCALL Java_com_nds_core_dom_Document_isLoading( NatEnv *env , jobject jthis, jobject jthat )
{
    STATUS rc = ERROR;
    DOM_LOAD_STATUS ls  =   DOM_LOAD_STATUS_UNDEFINED;
    NAT_BOOL_OBJREF result = (NAT_BOOL_OBJREF)NAT_GET_OBJREF( env, jthat );
    /*DOCUMENT_INTERNALS    *doc    =   (DOCUMENT_INTERNALS *)GET_OBJPTR( env, jthis );*/
    DOC_INTERNALS_OBJ doc   =   (DOC_INTERNALS_OBJ)NAT_GET_OBJREF(env, jthis) ;

    if((result != NULLVAL) && (doc != NULLVAL))
    {
        DOM_CONTEXT *nat_ref = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_CONTEXT,doc, nativeReference);

        /*jboolean  *result         =   (jboolean *)GET_OBJPTR( env, jthat );*/
        EPGE_ENTRY_DBG((" dom_Document_isLoading "));

        rc = APIDomGetLoadStatus( nat_ref, &ls );
        if ( rc == OK )
        {
            if ( ls == DOM_LOAD_STATUS_LOADING )
            {
                /**result = (jboolean)1;*/
                NAT_SET_BOOLEAN(env, result, value, (jboolean)NAT_TRUE);

            } else {
                    /**result = (jboolean)0;*/
                NAT_SET_BOOLEAN(env, result, value, (jboolean)NAT_FALSE);
            }
        }
    }
    EPGE_EXIT_DBG((" dom_Document_isLoading "));

    return (jshort)rc;
}

NATEXPORT jshort NATCALL Java_com_nds_core_dom_Document_getDocumentElement( NatEnv *env , jobject jthis, jobject jthat )
{
    STATUS      rc              =   ERROR;
    DOM_NODE    *ptr            =   NULL;
    /*DOCUMENT_INTERNALS    *doc    =   (DOCUMENT_INTERNALS *)GET_OBJPTR( env, jthis );*/
    DOC_INTERNALS_OBJ doc   =   (DOC_INTERNALS_OBJ)NAT_GET_OBJREF(env, jthis) ;
    NAT_INT_OBJREF result = (NAT_INT_OBJREF)NAT_GET_OBJREF( env, jthat );
    if((result != NULLVAL) && (doc != NULLVAL))
    {
        DOM_CONTEXT *nat_ref = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_CONTEXT, doc, nativeReference);
        /*jint      *result         =   (jint *)GET_OBJPTR( env, jthat );*/


        EPGE_ENTRY_DBG((" dom_Document_getDocumentElement "));

        rc  =   APIDomDocumentElement( nat_ref, &ptr );

        if ( rc == OK )
        {
#ifdef ENABLE_LP64_SUPPORT
            ptr = DOM_JNI_CONVERT_JINT_POINTER_TO_VAL(DOM_NODE, ptr);
#endif
            /**result = (jint)ptr;*/
            NAT_SET_INT(env, result, value, (jint)ptr) ;
        }
    }
    EPGE_EXIT_DBG((" dom_Document_getDocumentElement "));

    return (jshort)rc;
}

NATEXPORT jshort NATCALL Java_com_nds_core_dom_Document_getElementById( NatEnv *env , jobject jthis, jstring jname, jobject jthat )
{
    STATUS rc = ERROR;
    DOM_NODE    *ptr            =   NULL;
    /*DOCUMENT_INTERNALS    *doc    =   (DOCUMENT_INTERNALS *)GET_OBJPTR( env, jthis );*/
    DOC_INTERNALS_OBJ doc   =   (DOC_INTERNALS_OBJ)NAT_GET_OBJREF(env, jthis) ;
    NAT_INT_OBJREF result = (NAT_INT_OBJREF)NAT_GET_OBJREF( env, jthat );
    if((result != NULLVAL) && (doc != NULLVAL))
    {
        DOM_CONTEXT *nat_ref = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_CONTEXT, doc, nativeReference);
        /*jint      *result         =   (jint *)GET_OBJPTR( env, jthat );*/

        EPGE_ENTRY_DBG((" dom_Document_getElementById "));
        CollapseJavaStringToANSI( env, jname );
        rc = APIDomGetElementByID( nat_ref, tempStringBuffer, &ptr );
        if ( rc == OK )
        {
#ifdef ENABLE_LP64_SUPPORT
            ptr = DOM_JNI_CONVERT_JINT_POINTER_TO_VAL(DOM_NODE, ptr);
#endif
            /**result = (jint)ptr;*/
            NAT_SET_INT(env, result, value, (jint)ptr) ;
        }
    }
    EPGE_EXIT_DBG((" dom_Document_getElementById "));

    return (jshort)rc;
}

NATEXPORT jshort NATCALL Java_com_nds_core_dom_Document_getElementsByTagName( NatEnv *env , jobject jthis, jstring jname, jobject jthat )
{
    STATUS rc = ERROR;
    DOM_NODELIST    *ptr        =   NULL;
    /*DOCUMENT_INTERNALS    *doc    =   (DOCUMENT_INTERNALS *)GET_OBJPTR( env, jthis );*/
    DOC_INTERNALS_OBJ doc   =   (DOC_INTERNALS_OBJ)NAT_GET_OBJREF(env, jthis) ;
    NAT_INT_OBJREF result = (NAT_INT_OBJREF)NAT_GET_OBJREF( env, jthat );
    if((result != NULLVAL) && (doc != NULLVAL))
    {
        DOM_CONTEXT *nat_ref = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_CONTEXT, doc, nativeReference);
        /*jint      *result         =   (jint *)GET_OBJPTR( env, jthat );*/

        EPGE_ENTRY_DBG((" dom_Document_getElementsByTagName "));

        CollapseJavaStringToANSI( env, jname );
        rc = APIDomGetElementsByTagName( nat_ref, tempStringBuffer, &ptr );
        if ( rc == OK )
        {
#ifdef ENABLE_LP64_SUPPORT
            ptr = DOM_JNI_CONVERT_JINT_POINTER_TO_VAL(DOM_NODELIST, ptr);
#endif
            /**result = (jint)ptr;*/
            NAT_SET_INT(env, result, value, (jint)ptr) ;
        }
    }
    EPGE_EXIT_DBG((" dom_Document_getElementsByTagName "));

    return (jshort)rc;
}

NATEXPORT jshort NATCALL Java_com_nds_core_dom_Document_getInternalMemoryUsage( NatEnv *env , jobject jthis, jobject jthat )
{
    ULONG   temp = 0;
    STATUS rc = ERROR;
    /*DOCUMENT_INTERNALS    *doc    =   (DOCUMENT_INTERNALS *)GET_OBJPTR( env, jthis );*/
    DOC_INTERNALS_OBJ doc   =   (DOC_INTERNALS_OBJ)NAT_GET_OBJREF(env, jthis) ;
    NAT_INT_OBJREF result = (NAT_INT_OBJREF)NAT_GET_OBJREF( env, jthat );
    if((result != NULLVAL) && (doc != NULLVAL))
    {
        DOM_CONTEXT *nat_ref = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_CONTEXT, doc, nativeReference);

        /*jint  *result         =   (jint *)GET_OBJPTR( env, jthat );*/


        EPGE_ENTRY_DBG((" dom_Document_getInternalMemoryUsage "));

        rc = APIDomMemoryUsage(nat_ref, &temp, NULL );
        if ( rc == OK )
        {
            /**result = (jint)temp;*/
            NAT_SET_INT(env, result, value, (jint)temp) ;
        }
    }
    EPGE_EXIT_DBG((" dom_Document_getInternalMemoryUsage "));

    return (jshort)rc;
}

NATEXPORT jshort NATCALL Java_com_nds_core_dom_Document_getModuleMemoryUsage( NatEnv *env , jobject jthis, jobject jthat )
{
    ULONG   temp = 0;
    STATUS rc = ERROR;
    /* DOCUMENT_INTERNALS   *doc    =   (DOCUMENT_INTERNALS *)GET_OBJPTR( env, jthis );*/
    DOC_INTERNALS_OBJ doc   =   (DOC_INTERNALS_OBJ)NAT_GET_OBJREF(env, jthis) ;
    NAT_INT_OBJREF result = (NAT_INT_OBJREF)NAT_GET_OBJREF( env, jthat );
    if((result != NULLVAL) && (doc != NULLVAL))
    {
        DOM_CONTEXT *nat_ref = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_CONTEXT, doc, nativeReference);
        /*jint  *result         =   (jint *)GET_OBJPTR( env, jthat );*/


        EPGE_ENTRY_DBG((" dom_Document_getModuleMemoryUsage "));

        rc = APIDomMemoryUsage( nat_ref, NULL, &temp);

        if ( rc == OK )
        {
            /**result = (jint)temp;*/
            NAT_SET_INT(env, result, value, (jint)temp) ;
        }
    }
    EPGE_EXIT_DBG((" dom_Document_getModuleMemoryUsage "));

    return (jshort)rc;
}


/* *********************** NODES *************************** */

/*typedef struct tagNODE_INTERNALS
{
    DOM_CONTEXT *context;
    DOM_NODE    *node;
} NODE_INTERNALS;*/
#ifndef FEATURE_STANDARD_JNI
typedef struct tagNODE_INTERNALS
{
    jint domContext;
    jint nativeReference;
} NODE_INTERNALS;

typedef NODE_INTERNALS* NODE_INT_OBJ;
#else
typedef jobject NODE_INT_OBJ;
#endif

static
void nodeFinalizer( void *env, jobject jthis )
{
    STATUS      rc                          =   ERROR;
    /*NODE_INTERNALS    *node   =   (NODE_INTERNALS *)GET_OBJPTR( env, jthis );*/
    NODE_INT_OBJ node = (NODE_INT_OBJ)NAT_GET_OBJREF( env, jthis );

    if(node != NULLVAL)
    {
        DOM_CONTEXT *dom_cntxt = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_CONTEXT, node, domContext);
        DOM_NODE *nat_ref = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_NODE, node, nativeReference);
        EPGE_ENTRY_DBG((" nodeFinalizer "));

        rc = APIDomReleaseNode( dom_cntxt, nat_ref );
        if( rc == OK )
        {
            /*node->context = NULL;
            node->node    = NULL;*/
            NAT_SET_INT(env, node, domContext, NULL) ;

            NAT_SET_INT(env, node, nativeReference, NULL) ;
        }
    }
    EPGE_EXIT_DBG((" nodeFinalizer "));
}

NATEXPORT void NATCALL Java_com_nds_core_dom_Node_setFinalizer( NatEnv *env , jobject jthis )
{
    EPGE_ENTRY_DBG((" dom_Node_setFinalizer "));
#ifndef FEATURE_STANDARD_JNI
    uChaiSetFinalizeCallback( env, jthis, nodeFinalizer );
#endif
    EPGE_EXIT_DBG((" dom_Node_setFinalizer "));

}

NATEXPORT void NATCALL Java_com_nds_core_dom_Node_dispose( NatEnv *env , jobject jthis )
{
    EPGE_ENTRY_DBG((" dom_Node_dispose "));

    nodeFinalizer( env, jthis );

    EPGE_EXIT_DBG((" dom_Node_dispose "));

}

/* CQ#122417. getNodeName: This native call is now redundant but left in for
 * the sake of backwards compatibility. It is unlikely anyone has used it yet so
 * a decision can be taken on whether to remove it
 * It's pretty small so isn't a space issue but there may be a problem in the future
 * with the number of available methods.
 * This function is not in use as the allocation of the string object in the java, using
 * byte array as a constructor parameter, will result into string object with
 * the size of the byte array, rather it should be the size of the string in it.
 */

NATEXPORT jshort NATCALL Java_com_nds_core_dom_Node_getNodeName( NatEnv *env , jobject jthis, jbyteArray returnArray )
{
    NODE_INT_OBJ node = NULLVAL;
    UBYTE           *buffer = NULL;
    ULONG           bufferMaxLen = 0;
    DOM_CONTEXT *dom_cntxt = NULL;
    DOM_NODE *nat_ref = NULL;

    STATUS  rc  = ERROR;

    EPGE_ENTRY_DBG((" dom_Node_getNodeName "));

    node = (NODE_INT_OBJ)NAT_GET_OBJREF( env, jthis );

    if(node != NULLVAL)
    {
        buffer     =   (UBYTE *)NAT_GET_BYTEARRAY_ELEMENTS( env, returnArray);
        if(buffer != NULL)
        {
            bufferMaxLen=   (ULONG)NAT_GET_ARRAY_LEN( env, returnArray );
            dom_cntxt = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_CONTEXT, node, domContext);
            nat_ref = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_NODE, node, nativeReference);

            rc = APIDomNodeName( dom_cntxt, nat_ref, buffer, &bufferMaxLen );

            NAT_RELEASE_BYTEARRAY_ELEMENTS(env, returnArray, buffer);
        }
        else
        {
            EPGE_DBG(("NAT_GET_BYTEARRAY_ELEMENTS returned NULL"));
        }
    }
    else
    {
        EPGE_DBG(("invalid obj ref"));
    }

    EPGE_EXIT_DBG((" dom_Node_getNodeName "));

    return (jshort)rc;
}

/* CQ#122417. getNodeNameString: This native call is returns the java String Object
 * of Node Name with exact legth of the string.
 */

NATEXPORT jstring NATCALL Java_com_nds_core_dom_Node_getNodeNameString(NatEnv *env , jobject jthis)
{
    jstring         jRet        = 0;
    /*NODE_INTERNALS    *node       = (NODE_INTERNALS *)GET_OBJPTR( env, jthis );*/

    ULONG arrayLen = MAX_STRING_BUFFER_SIZE;
    STATUS  rc = ERROR;
    NODE_INT_OBJ node = (NODE_INT_OBJ)NAT_GET_OBJREF( env, jthis );
    if(node != NULLVAL)
    {
        DOM_CONTEXT *dom_cntxt = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_CONTEXT, node, domContext);
        DOM_NODE *nat_ref = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_NODE, node, nativeReference);
        EPGE_ENTRY_DBG((" dom_Node_getNodeNameString "));

        /* The array "tempStringBuffer" is of 4KB,
            so we assume that we will not have the node size more than 4KB.
            The following function will update the arrayLen according
            to the string length of the node name.
        */
        /*rc = APIDomNodeName( node->context, node->node, tempStringBuffer, &arrayLen );*/
        rc = APIDomNodeName( dom_cntxt, nat_ref, tempStringBuffer, &arrayLen );

        if(OK == rc)
        {
            tempStringBuffer[arrayLen] = '\0';
            tempStringBuffer[arrayLen + 1] = '\0';
            /*Following function allocates the java object using byte array*/
            jRet = allocateJavaStringFromDVBString(env, tempStringBuffer);
        }
    }
    EPGE_EXIT_DBG((" dom_Node_getNodeNameString "));

    return jRet;
}

/* SK 180303 CQ17628. getNodeValue: This native call is now redundant but left in for
 * the sake of backwards compatibility. It is unlikely anyone has used it yet so
 * a decision can be taken on whether to remove it
 * It's pretty small so isn't a space issue but there may be a problem in the future
 * with the number of available methods.
 */
NATEXPORT jshort NATCALL Java_com_nds_core_dom_Node_getNodeValue( NatEnv *env , jobject jthis, jbyteArray returnArray )
{
    NODE_INT_OBJ node = NULLVAL;
    UBYTE           *buffer = NULL;
    ULONG           bufferMaxLen = 0;
    STATUS  rc = ERROR;
    DOM_CONTEXT *dom_cntxt = NULL;
    DOM_NODE *nat_ref = NULL;

    EPGE_ENTRY_DBG((" dom_Node_getNodeValue "));

    node = (NODE_INT_OBJ)NAT_GET_OBJREF( env, jthis );

    if(node != NULLVAL)
    {
        buffer      =   (UBYTE *)NAT_GET_BYTEARRAY_ELEMENTS( env, returnArray);

        if(buffer != NULL)
        {
            bufferMaxLen=   (ULONG)NAT_GET_ARRAY_LEN( env, returnArray );
            dom_cntxt = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_CONTEXT, node, domContext);
            nat_ref = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_NODE, node, nativeReference);
            rc = APIDomNodeValue( dom_cntxt, nat_ref, buffer, &bufferMaxLen );

            NAT_RELEASE_BYTEARRAY_ELEMENTS(env, returnArray, buffer);
        }
        else
        {
            EPGE_DBG(("NAT_GET_BYTEARRAY_ELEMENTS returned NULL"));
        }
    }
    else
    {
        EPGE_DBG(("invalid obj ref"));
    }

    EPGE_EXIT_DBG((" dom_Node_getNodeValue "));

    return (jshort)rc;
}

NATEXPORT jshort NATCALL Java_com_nds_core_dom_Node_getNodeValueAndLength( NatEnv *env , jobject jthis, jbyteArray returnArray , jobject len_obj )
{
    STATUS rc  = ERROR;
    NODE_INT_OBJ node = NULLVAL;
    UBYTE *buffer = NULL;
    NAT_INT_OBJREF arrayLen = NULLVAL;
    ULONG tempArrayLen = 0;
    DOM_CONTEXT *dom_cntxt = NULL;
    DOM_NODE *nat_ref = NULL;

    EPGE_ENTRY_DBG((" dom_Node_getNodeValueAndLength "));

    node = (NODE_INT_OBJ)NAT_GET_OBJREF(env, jthis);
    arrayLen = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, len_obj);

    if((node != NULLVAL)&&(arrayLen != NULLVAL))
    {
        buffer = (UBYTE *)NAT_GET_BYTEARRAY_ELEMENTS(env, returnArray);
        if(buffer != NULL)
        {
            dom_cntxt = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_CONTEXT, node, domContext);
            nat_ref = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_NODE, node, nativeReference);
            tempArrayLen = NAT_GET_INT(env, arrayLen, value);
            rc = APIDomNodeValue(dom_cntxt, nat_ref, buffer, &tempArrayLen);
            NAT_SET_INT(env, arrayLen, value , tempArrayLen);

            NAT_RELEASE_BYTEARRAY_ELEMENTS(env, returnArray, buffer);
        }
        else
        {
            EPGE_DBG(("NAT_GET_BYTEARRAY_ELEMENTS returned NULL"));
        }
    }
    else
    {
        EPGE_DBG(("invalid obj ref"));
    }

    EPGE_EXIT_DBG((" dom_Node_getNodeValueAndLength "));

    return (jshort)rc;
}

NATEXPORT jshort NATCALL Java_com_nds_core_dom_Node_getAttributeNode( NatEnv *env , jobject jthis, jstring jname, jobject jthat )
{
    /*NODE_INTERNALS    *node       =   (NODE_INTERNALS *)GET_OBJPTR( env, jthis );*/
    NODE_INT_OBJ node = (NODE_INT_OBJ)NAT_GET_OBJREF( env, jthis );

    /*jint  *result         =   (jint *)GET_OBJPTR( env, jthat );*/
    NAT_INT_OBJREF result = (NAT_INT_OBJREF)NAT_GET_OBJREF( env, jthat );

    STATUS      rc              =   ERROR;
    DOM_NODE    *ptr            =   NULL;

    if((result != NULLVAL) && (node != NULLVAL))
    {
        DOM_CONTEXT *dom_cntxt = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_CONTEXT, node, domContext);
        DOM_NODE *nat_ref = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_NODE, node, nativeReference);
        EPGE_ENTRY_DBG((" dom_Node_getAttributeNode "));

        CollapseJavaStringToANSI( env, jname);

        /*rc = APIDomElementAttributeNode( node->context, node->node, tempStringBuffer, &ptr);*/
        rc = APIDomElementAttributeNode( dom_cntxt, nat_ref, tempStringBuffer, &ptr);
        if ( rc == OK )
        {
#ifdef ENABLE_LP64_SUPPORT
            ptr = DOM_JNI_CONVERT_JINT_POINTER_TO_VAL(DOM_NODE, ptr);
#endif
            /**result = (jint)ptr;*/
            NAT_SET_INT(env, result, value, (jint)ptr) ;
        }
    }
    EPGE_EXIT_DBG((" dom_Node_getAttributeNode "));

    return (jshort)rc;
}

NATEXPORT jshort NATCALL Java_com_nds_core_dom_Node_getParent( NatEnv *env , jobject jthis, jobject jthat )
{
    /*NODE_INTERNALS    *node       =   (NODE_INTERNALS *)GET_OBJPTR( env, jthis );
    jint        *result         =   (jint *)GET_OBJPTR( env, jthat );*/
    NODE_INT_OBJ node = (NODE_INT_OBJ)NAT_GET_OBJREF( env, jthis );
    NAT_INT_OBJREF result = (NAT_INT_OBJREF)NAT_GET_OBJREF( env, jthat );

    STATUS      rc              =   ERROR;
    DOM_NODE    *ptr            =   NULL;
    if((result != NULLVAL) && (node != NULLVAL))
    {
        DOM_CONTEXT *dom_cntxt = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_CONTEXT, node, domContext);
        DOM_NODE *nat_ref = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_NODE, node, nativeReference);
        EPGE_ENTRY_DBG((" dom_Node_getParent "));

        /*rc = APIDomNodeParent( node->context, node->node, &ptr);*/
        rc = APIDomNodeParent( dom_cntxt, nat_ref, &ptr);
        if ( rc == OK )
        {
#ifdef ENABLE_LP64_SUPPORT
            ptr = DOM_JNI_CONVERT_JINT_POINTER_TO_VAL(DOM_NODE, ptr);
#endif
            /**result = (jint)ptr;*/
            NAT_SET_INT(env, result, value, (jint)ptr) ;
        }
    }
    EPGE_EXIT_DBG((" dom_Node_getParent "));

    return (jshort)rc;
}

NATEXPORT jshort NATCALL Java_com_nds_core_dom_Node_getFirstChild( NatEnv *env , jobject jthis, jobject jthat )
{
    /*NODE_INTERNALS    *node       =   (NODE_INTERNALS *)GET_OBJPTR( env, jthis );
    jint        *result         =   (jint *)GET_OBJPTR( env, jthat );*/
    NODE_INT_OBJ node = (NODE_INT_OBJ)NAT_GET_OBJREF( env, jthis );
    NAT_INT_OBJREF result = (NAT_INT_OBJREF)NAT_GET_OBJREF( env, jthat );
    STATUS      rc              =   ERROR;
    DOM_NODE    *ptr            =   NULL;
    if((result != NULLVAL) && (node != NULLVAL))
    {
        DOM_CONTEXT *dom_cntxt = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_CONTEXT, node,  domContext);
        DOM_NODE *nat_ref = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_NODE, node, nativeReference);
        EPGE_ENTRY_DBG((" dom_Node_getFirstChild "));

        /*rc = APIDomNodeFirstChild( node->context, node->node, &ptr);*/
        rc = APIDomNodeFirstChild( dom_cntxt, nat_ref, &ptr);
        if ( rc == OK )
        {
#ifdef ENABLE_LP64_SUPPORT
            ptr = DOM_JNI_CONVERT_JINT_POINTER_TO_VAL(DOM_NODE, ptr);
#endif
            /**result = (jint)ptr;*/
            NAT_SET_INT(env, result, value, (jint)ptr) ;
        }
    }
    EPGE_EXIT_DBG((" dom_Node_getFirstChild "));

    return (jshort)rc;
}

NATEXPORT jshort NATCALL Java_com_nds_core_dom_Node_getLastChild( NatEnv *env , jobject jthis, jobject jthat )
{
    /*NODE_INTERNALS    *node       =   (NODE_INTERNALS *)GET_OBJPTR( env, jthis );
    jint        *result         =   (jint *)GET_OBJPTR( env, jthat ); */
    NODE_INT_OBJ node = (NODE_INT_OBJ)NAT_GET_OBJREF( env, jthis );

    NAT_INT_OBJREF result = (NAT_INT_OBJREF)NAT_GET_OBJREF( env, jthat );
    STATUS      rc              =   ERROR;
    DOM_NODE    *ptr            =   NULL;
    if((result != NULLVAL) && (node != NULLVAL))
    {
        DOM_CONTEXT *dom_cntxt = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_CONTEXT, node, domContext);
        DOM_NODE *nat_ref = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_NODE, node, nativeReference);
        EPGE_ENTRY_DBG((" dom_Node_getLastChild "));

        /*rc = APIDomNodeFirstChild( node->context, node->node, &ptr);*/
        rc = APIDomNodeFirstChild( dom_cntxt, nat_ref, &ptr);
        if ( rc == OK )
        {
#ifdef ENABLE_LP64_SUPPORT
            ptr = DOM_JNI_CONVERT_JINT_POINTER_TO_VAL(DOM_NODE, ptr);
#endif
            /**result = (jint)ptr;*/
            NAT_SET_INT(env, result, value, (jint)ptr) ;
        }
    }

    EPGE_EXIT_DBG((" dom_Node_getLastChild "));


    return (jshort)rc;
}

NATEXPORT jshort NATCALL Java_com_nds_core_dom_Node_getPrevious( NatEnv *env , jobject jthis, jobject jthat )
{
    /*NODE_INTERNALS    *node       =   (NODE_INTERNALS *)GET_OBJPTR( env, jthis );
    jint        *result         =   (jint *)GET_OBJPTR( env, jthat );*/
    NODE_INT_OBJ node = (NODE_INT_OBJ)NAT_GET_OBJREF( env, jthis );
    NAT_INT_OBJREF result = (NAT_INT_OBJREF)NAT_GET_OBJREF( env, jthat );
    STATUS      rc              =   ERROR;
    DOM_NODE    *ptr            =   NULL;

    if((result != NULLVAL) && (node != NULLVAL))
    {
        DOM_CONTEXT *dom_cntxt = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_CONTEXT, node, domContext);
        DOM_NODE *nat_ref = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_NODE, node, nativeReference);
        EPGE_ENTRY_DBG((" dom_Node_getPrevious "));

        /*rc = APIDomNodePrevSibling( node->context, node->node, &ptr);*/
        rc = APIDomNodePrevSibling( dom_cntxt, nat_ref, &ptr);
        if ( rc == OK )
        {
#ifdef ENABLE_LP64_SUPPORT
            ptr = DOM_JNI_CONVERT_JINT_POINTER_TO_VAL(DOM_NODE, ptr);
#endif
            /**result = (jint)ptr;*/
            NAT_SET_INT(env, result, value, (jint)ptr) ;
        }
    }
    EPGE_EXIT_DBG((" dom_Node_getPrevious "));

    return (jshort)rc;
}

NATEXPORT jshort NATCALL Java_com_nds_core_dom_Node_getNext( NatEnv *env , jobject jthis, jobject jthat )
{
    /*NODE_INTERNALS    *node       =   (NODE_INTERNALS *)GET_OBJPTR( env, jthis );
    jint        *result         =   (jint *)GET_OBJPTR( env, jthat );*/
    NODE_INT_OBJ node = (NODE_INT_OBJ)NAT_GET_OBJREF( env, jthis );
    NAT_INT_OBJREF result = (NAT_INT_OBJREF)NAT_GET_OBJREF( env, jthat );
    STATUS      rc              =   ERROR;
    DOM_NODE    *ptr            =   NULL;
    if((result != NULLVAL) && (node != NULLVAL))
    {
        DOM_CONTEXT *dom_cntxt = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_CONTEXT, node, domContext);
        DOM_NODE *nat_ref = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_NODE, node, nativeReference);
        EPGE_ENTRY_DBG((" dom_Node_getNext "));

        /*rc = APIDomNodeNextSibling( node->context, node->node, &ptr);*/
        rc = APIDomNodeNextSibling( dom_cntxt, nat_ref, &ptr);
        if ( rc == OK )
        {
#ifdef ENABLE_LP64_SUPPORT
            ptr = DOM_JNI_CONVERT_JINT_POINTER_TO_VAL(DOM_NODE, ptr);
#endif
            /**result = (jint)ptr;*/
            NAT_SET_INT(env, result, value, (jint)ptr) ;
        }
    }
    EPGE_EXIT_DBG((" dom_Node_getNext "));
    return (jshort)rc;
}

NATEXPORT jshort NATCALL Java_com_nds_core_dom_Node_getTextLength( NatEnv *env , jobject jthis, jobject jthat )
{
    /*NODE_INTERNALS    *node       =   (NODE_INTERNALS *)GET_OBJPTR( env, jthis );
    jint        *result         =   (jint *)GET_OBJPTR( env, jthat ); */
    NODE_INT_OBJ node = (NODE_INT_OBJ)NAT_GET_OBJREF( env, jthis );

    NAT_INT_OBJREF result = (NAT_INT_OBJREF)NAT_GET_OBJREF( env, jthat );
    STATUS      rc              =   ERROR;
    ULONG       len             =   0;
    if((result != NULLVAL) && (node != NULLVAL))
    {
        DOM_CONTEXT *dom_cntxt = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_CONTEXT, node, domContext);
        DOM_NODE *nat_ref = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_NODE, node, nativeReference);
        EPGE_ENTRY_DBG((" dom_Node_getTextLength "));

        /*rc = APIDomTextLength( node->context, node->node, &len);*/
        rc = APIDomTextLength( dom_cntxt, nat_ref, &len);
        if ( rc == OK )
        {
            /**result = (jint)len;*/
            NAT_SET_INT(env, result, value, (jint)len) ;
        }
    }
    EPGE_EXIT_DBG((" dom_Node_getTextLength "));
    return (jshort)rc;
}

NATEXPORT jshort NATCALL Java_com_nds_core_dom_Node_getType( NatEnv *env , jobject jthis, jobject jthat )
{
    /*NODE_INTERNALS    *node       =   (NODE_INTERNALS *)GET_OBJPTR( env, jthis );
    jint        *result         =   (jint *)GET_OBJPTR( env, jthat );*/
    NODE_INT_OBJ node = (NODE_INT_OBJ)NAT_GET_OBJREF( env, jthis );
    NAT_INT_OBJREF result = (NAT_INT_OBJREF)NAT_GET_OBJREF( env, jthat );
    STATUS      rc              =   ERROR;
    DOM_NODE_TYPE   t;
    if((result != NULLVAL) && (node != NULLVAL))
    {
        DOM_CONTEXT *dom_cntxt = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_CONTEXT, node, domContext);
        DOM_NODE *nat_ref = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_NODE, node, nativeReference);
        EPGE_ENTRY_DBG((" dom_Node_getType "));

        /*rc = APIDomNodeType( node->context, node->node, &t);*/
        rc = APIDomNodeType( dom_cntxt, nat_ref, &t);
        if ( rc == OK )
        {
            /**result = (jint)t;*/
            NAT_SET_INT(env, result, value,(jint)t) ;
        }
    }
    EPGE_EXIT_DBG((" dom_Node_getType "));

    return (jshort)rc;
}

NATEXPORT jshort NATCALL Java_com_nds_core_dom_Node_hasChildren( NatEnv *env , jobject jthis, jobject jthat )
{
    /*NODE_INTERNALS    *node       =   (NODE_INTERNALS *)GET_OBJPTR( env, jthis );
    jboolean    *result         =   (jboolean *)GET_OBJPTR( env, jthat ); */
    NODE_INT_OBJ node = (NODE_INT_OBJ)NAT_GET_OBJREF( env, jthis );
    STATUS rc = ERROR;

    NAT_BOOL_OBJREF result = (NAT_BOOL_OBJREF)NAT_GET_OBJREF( env, jthat );
    BOOLEAN     r = FALSE;

    if((result != NULLVAL) && (node != NULLVAL))
    {
        DOM_CONTEXT *dom_cntxt = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_CONTEXT, node, domContext);
        DOM_NODE *nat_ref = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_NODE, node, nativeReference);
        EPGE_ENTRY_DBG((" dom_Node_hasChildren "));

        /*rc = APIDomNodeHasChildren( node->context, node->node, &r );*/
        rc = APIDomNodeHasChildren( dom_cntxt, nat_ref, &r );
        if ( rc == OK )
        {
            if ( r == TRUE )
            {
                /**result = (jboolean)1;*/
                NAT_SET_BOOLEAN(env, result, value, (jboolean)NAT_TRUE);
            } else {
            /**result = (jboolean)0;*/
                NAT_SET_BOOLEAN(env, result, value, (jboolean)NAT_FALSE);
            }
        }
    }
    EPGE_EXIT_DBG((" dom_Node_hasChildren "));

    return (jshort)rc;
}

NATEXPORT jshort NATCALL Java_com_nds_core_dom_Node_getChildren( NatEnv *env , jobject jthis, jobject jthat )
{
    STATUS rc = ERROR;
    DOM_NODELIST    *ptr        =   NULL;
    /*NODE_INTERNALS    *node       =   (NODE_INTERNALS *)GET_OBJPTR( env, jthis );
    jint        *result         =   (jint *)GET_OBJPTR( env, jthat ); */
    NODE_INT_OBJ node = (NODE_INT_OBJ)NAT_GET_OBJREF( env, jthis );

    NAT_INT_OBJREF result = (NAT_INT_OBJREF)NAT_GET_OBJREF( env, jthat );

    if((result != NULLVAL) && (node != NULLVAL))
    {
        DOM_CONTEXT *dom_cntxt = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_CONTEXT, node, domContext);
        DOM_NODE *nat_ref = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_NODE, node, nativeReference);
        EPGE_ENTRY_DBG((" dom_Node_getChildren "));

        /*rc = APIDomNodeChildren( node->context, node->node, &ptr );*/
        rc = APIDomNodeChildren( dom_cntxt, nat_ref, &ptr );
        if ( rc == OK )
        {
#ifdef ENABLE_LP64_SUPPORT
            ptr = DOM_JNI_CONVERT_JINT_POINTER_TO_VAL(DOM_NODELIST, ptr);
#endif
            /**result = (jint)ptr;*/
            NAT_SET_INT(env, result, value,(jint)ptr) ;
        }

    }
    EPGE_EXIT_DBG((" dom_Node_getChildren "));

    return (jshort)rc;
}

NATEXPORT jshort NATCALL Java_com_nds_core_dom_Node_getAttributes( NatEnv *env , jobject jthis, jobject jthat )
{
    STATUS rc = ERROR;
    DOM_NAMEDNODEMAP    *ptr    =   NULL;
    /*NODE_INTERNALS    *node       =   (NODE_INTERNALS *)GET_OBJPTR( env, jthis );
    jint        *result         =   (jint *)GET_OBJPTR( env, jthat ); */
    NODE_INT_OBJ node = (NODE_INT_OBJ)NAT_GET_OBJREF( env, jthis );

    NAT_INT_OBJREF result = (NAT_INT_OBJREF)NAT_GET_OBJREF( env, jthat );

    if((result != NULLVAL) && (node != NULLVAL))
    {
        DOM_CONTEXT *dom_cntxt = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_CONTEXT, node, domContext);
        DOM_NODE *nat_ref = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_NODE, node, nativeReference);
        EPGE_ENTRY_DBG((" dom_Node_getAttributes "));

        /*rc = APIDomNodeAttributes( node->context, node->node, &ptr );*/
        rc = APIDomNodeAttributes( dom_cntxt, nat_ref, &ptr );
        if ( rc == OK )
        {
#ifdef ENABLE_LP64_SUPPORT
            ptr = DOM_JNI_CONVERT_JINT_POINTER_TO_VAL(DOM_NAMEDNODEMAP, ptr);
#endif
            /**result = (jint)ptr;*/
            NAT_SET_INT(env, result, value,(jint)ptr) ;
        }
    }
    EPGE_EXIT_DBG((" dom_Node_getAttributes "));

    return (jshort)rc;
}

/* *********************** NODE LIST *************************** */

/*typedef struct tagNODELIST_INTERNALS
{
    DOM_CONTEXT     *context;
    DOM_NODELIST    *nodeList;
} NODELIST_INTERNALS;*/
#ifndef FEATURE_STANDARD_JNI
typedef struct tagNODELIST_INTERNALS
{
    jint domContext;
    jint nativeReference;
} NODELIST_INTERNALS;

typedef NODELIST_INTERNALS* NODELIST_INT_OBJ;
#else
typedef jobject NODELIST_INT_OBJ;
#endif


static
void nodeListFinalizer( void *env, jobject jthis )
{
    /*NODELIST_INTERNALS    *node   =   (NODELIST_INTERNALS *)GET_OBJPTR( env, jthis );*/
    NODELIST_INT_OBJ node = (NODELIST_INT_OBJ)NAT_GET_OBJREF( env, jthis );
    STATUS      rc                          =   ERROR;
    if(node != NULLVAL)
    {
        DOM_CONTEXT *dom_cntxt = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_CONTEXT, node, domContext);
        DOM_NODE *nat_ref = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_NODE, node, nativeReference);
        EPGE_ENTRY_DBG((" nodeListFinalizer "));

        /*rc = APIDomReleaseNodeList( node->context, node->nodeList );*/
        rc = APIDomReleaseNodeList( dom_cntxt, nat_ref );

        if( rc == OK )
        {
            /*node->context = NULL;
            node->nodeList  = NULL; */
            NAT_SET_INT(env, node, domContext, NULL) ;
            NAT_SET_INT(env, node, nativeReference, NULL) ;
        }
    }
    EPGE_EXIT_DBG((" nodeListFinalizer "));
}

NATEXPORT void NATCALL Java_com_nds_core_dom_NodeList_setFinalizer( NatEnv *env , jobject jthis )
{
    EPGE_ENTRY_DBG((" dom_NodeList_setFinalizer "));
#ifndef FEATURE_STANDARD_JNI
    uChaiSetFinalizeCallback( env, jthis, nodeListFinalizer );
#endif
    EPGE_EXIT_DBG((" dom_NodeList_setFinalizer "));
}

NATEXPORT void NATCALL Java_com_nds_core_dom_NodeList_dispose( NatEnv *env , jobject jthis )
{
    EPGE_ENTRY_DBG((" dom_NodeList_dispose "));

    nodeListFinalizer( env, jthis );

    EPGE_EXIT_DBG((" dom_NodeList_dispose "));
}

NATEXPORT jshort NATCALL Java_com_nds_core_dom_NodeList_getLength( NatEnv *env , jobject jthis, jobject jthat )
{
    /*NODELIST_INTERNALS    *nodeList   =   (NODELIST_INTERNALS *)GET_OBJPTR( env, jthis );
    jint        *result             =   (jint *)GET_OBJPTR( env, jthat ); */
    NODELIST_INT_OBJ nodelist = (NODELIST_INT_OBJ)NAT_GET_OBJREF( env, jthis );

    NAT_INT_OBJREF result = (NAT_INT_OBJREF)NAT_GET_OBJREF( env, jthat );
    STATUS      rc                  =   ERROR;
    ULONG       len;

    if((result != NULLVAL) && (nodelist != NULLVAL))
    {
        DOM_CONTEXT *dom_cntxt = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_CONTEXT, nodelist, domContext);
        DOM_NODE *nat_ref = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_NODE, nodelist, nativeReference);

        EPGE_ENTRY_DBG((" dom_NodeList_getLength "));

        /*rc = APIDomNodeListLength( node->context, node->nodeList, &len);*/
        rc = APIDomNodeListLength( dom_cntxt, nat_ref, &len);
        if ( rc == OK )
        {
            /**result = (jint)len;*/
            NAT_SET_INT(env, result, value,(jint)len) ;
        }
    }
    EPGE_EXIT_DBG((" dom_NodeList_getLength "));

    return (jshort)rc;
}

NATEXPORT jshort NATCALL Java_com_nds_core_dom_NodeList_getItem( NatEnv *env , jobject jthis, jint index, jobject jthat )
{
    /*NODELIST_INTERNALS    *nodeList   =   (NODELIST_INTERNALS *)GET_OBJPTR( env, jthis );
    jint        *result             =   (jint *)GET_OBJPTR( env, jthat ); */
    NODELIST_INT_OBJ nodelist = (NODELIST_INT_OBJ)NAT_GET_OBJREF( env, jthis );
    NAT_INT_OBJREF result = (NAT_INT_OBJREF)NAT_GET_OBJREF( env, jthat );
    STATUS      rc                  =   ERROR;
    DOM_NODE    *ptr;

    if((result != NULLVAL) && (nodelist != NULLVAL))
    {
        DOM_CONTEXT *dom_cntxt = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_CONTEXT, nodelist, domContext);
        DOM_NODE *nat_ref = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_NODE, nodelist, nativeReference);
        EPGE_ENTRY_DBG((" dom_NodeList_getItem "));

        /*rc = APIDomNodeListItem( nodeList->context, nodeList->nodeList, (ULONG)index, &ptr);*/
        rc = APIDomNodeListItem( dom_cntxt, nat_ref, (ULONG)index, &ptr);
        if ( rc == OK )
        {
#ifdef ENABLE_LP64_SUPPORT
            ptr = DOM_JNI_CONVERT_JINT_POINTER_TO_VAL(DOM_NODE, ptr);
#endif
            /**result = (jint)ptr;*/
            NAT_SET_INT(env, result, value,(jint)ptr) ;
        }
    }
    EPGE_EXIT_DBG((" dom_NodeList_getItem "));

    return (jshort)rc;
}


/* *********************** NAMEDNODEMAP *************************** */

/*typedef struct tagNAMEDNODEMAP_INTERNALS
{
    DOM_CONTEXT         *context;
    DOM_NAMEDNODEMAP    *namedNodeMap;
} NAMEDNODEMAP_INTERNALS;*/

#ifndef FEATURE_STANDARD_JNI
typedef struct tagNAMEDNODEMAP_INTERNALS
{
    jint domContext;
    jint nativeReference;
} NAMEDNODEMAP_INTERNALS;
typedef NAMEDNODEMAP_INTERNALS* NAMEDNODEMAP_INT_OBJ;
#else
typedef jobject NAMEDNODEMAP_INT_OBJ;
#endif

static
void namedNodeMapFinalizer( void *env, jobject jthis )
{
    /*NAMEDNODEMAP_INTERNALS    *node   =   (NAMEDNODEMAP_INTERNALS *)GET_OBJPTR( env, jthis );*/
    NAMEDNODEMAP_INT_OBJ node = (NAMEDNODEMAP_INT_OBJ)NAT_GET_OBJREF( env, jthis );
    STATUS      rc                          =   ERROR;

    if(node != NULLVAL)
    {
        DOM_CONTEXT *dom_cntxt = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_CONTEXT,node, domContext);
        DOM_NODE *nat_ref = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_NODE, node, nativeReference);

        EPGE_ENTRY_DBG((" namedNodeMapFinalizer "));

        /*rc = APIDomReleaseNamedNodeMap( node->context, node->namedNodeMap);*/
        rc = APIDomReleaseNamedNodeMap( dom_cntxt, nat_ref);
        if( rc == OK)
        {
            /*node->context     = NULL;
            node->namedNodeMap  = NULL;*/
            NAT_SET_INT(env, node, domContext, NULL) ;
            NAT_SET_INT(env, node, nativeReference, NULL) ;
        }

        EPGE_EXIT_DBG((" namedNodeMapFinalizer "));
    }

}

NATEXPORT void NATCALL Java_com_nds_core_dom_NamedNodeMap_setFinalizer( NatEnv *env , jobject jthis )
{
    EPGE_ENTRY_DBG((" dom_NamedNodeMap_setFinalizer "));
#ifndef FEATURE_STANDARD_JNI
    uChaiSetFinalizeCallback( env, jthis, namedNodeMapFinalizer );
#endif
    EPGE_EXIT_DBG((" dom_NamedNodeMap_setFinalizer "));
}

NATEXPORT void NATCALL Java_com_nds_core_dom_NamedNodeMap_dispose( NatEnv *env , jobject jthis )
{
    EPGE_ENTRY_DBG((" dom_NamedNodeMap_dispose "));

    namedNodeMapFinalizer( env, jthis );

    EPGE_EXIT_DBG((" dom_NamedNodeMap_dispose "));
}

NATEXPORT jshort NATCALL Java_com_nds_core_dom_NamedNodeMap_getLength( NatEnv *env , jobject jthis, jobject jthat )
{
    /*NAMEDNODEMAP_INTERNALS    *namedNodeMap   =   (NAMEDNODEMAP_INTERNALS *)GET_OBJPTR( env, jthis );
    jint        *result                     =   (jint *)GET_OBJPTR( env, jthat );*/
    NAMEDNODEMAP_INT_OBJ namedNodeMap = (NAMEDNODEMAP_INT_OBJ)NAT_GET_OBJREF( env, jthis );
    NAT_INT_OBJREF result = (NAT_INT_OBJREF)NAT_GET_OBJREF( env, jthat );
    STATUS      rc                          =   ERROR;
    ULONG       len;

        if((namedNodeMap != NULLVAL) && (result != NULLVAL))
    {
        DOM_CONTEXT *dom_cntxt = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_CONTEXT, namedNodeMap, domContext);
        DOM_NODE *nat_ref = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_NODE, namedNodeMap, nativeReference);
        EPGE_ENTRY_DBG((" dom_NamedNodeMap_getLength "));

        /*rc = APIDomNamedNodeMapLength( node->context, node->namedNodeMap, &len);*/
        rc = APIDomNamedNodeMapLength( dom_cntxt, nat_ref, &len);
        if ( rc == OK )
        {
            /**result = (jint)len;*/
            NAT_SET_INT(env, result, value,(jint)len) ;
        }

        EPGE_EXIT_DBG((" dom_NamedNodeMap_getLength "));
    }

    return (jshort)rc;
}

NATEXPORT jshort NATCALL Java_com_nds_core_dom_NamedNodeMap_getItem( NatEnv *env , jobject jthis, jint index, jobject jthat )
{
    /*NAMEDNODEMAP_INTERNALS    *namedNodeMap   =   (NAMEDNODEMAP_INTERNALS *)GET_OBJPTR( env, jthis );
    jint        *result             =   (jint *)GET_OBJPTR( env, jthat ); */
    NAMEDNODEMAP_INT_OBJ namedNodeMap = (NAMEDNODEMAP_INT_OBJ)NAT_GET_OBJREF( env, jthis );
    NAT_INT_OBJREF result = (NAT_INT_OBJREF)NAT_GET_OBJREF( env, jthat );
    STATUS      rc                  =   ERROR;
    DOM_NODE    *ptr;

        if((namedNodeMap != NULLVAL) && (result != NULLVAL))
    {
        DOM_CONTEXT *dom_cntxt = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_CONTEXT, namedNodeMap, domContext);
        DOM_NODE *nat_ref = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_NODE, namedNodeMap, nativeReference);
        EPGE_ENTRY_DBG((" dom_NamedNodeMap_getItem "));

        /*rc = APIDomNamedNodeMapItem( node->context, node->namedNodeMap, (ULONG)index, &ptr);*/
        rc = APIDomNamedNodeMapItem( dom_cntxt, nat_ref, (ULONG)index, &ptr);
        if ( rc == OK )
        {
#ifdef ENABLE_LP64_SUPPORT
            ptr = DOM_JNI_CONVERT_JINT_POINTER_TO_VAL(DOM_NODE, ptr);
#endif
            /**result = (jint)ptr;*/
            NAT_SET_INT(env, result, value,(jint)ptr) ;
        }
    }
    EPGE_EXIT_DBG((" dom_NamedNodeMap_getItem "));
    return (jshort)rc;
}

NATEXPORT jshort NATCALL Java_com_nds_core_dom_NamedNodeMap_getNamedItem( NatEnv *env , jobject jthis, jstring jname, jobject jthat )
{
    /*NAMEDNODEMAP_INTERNALS    *namedNodeMap   =   (NAMEDNODEMAP_INTERNALS *)GET_OBJPTR( env, jthis );
    jint        *result             =   (jint *)GET_OBJPTR( env, jthat ); */
    NAMEDNODEMAP_INT_OBJ namedNodeMap = (NAMEDNODEMAP_INT_OBJ)NAT_GET_OBJREF( env, jthis );

    NAT_INT_OBJREF result = (NAT_INT_OBJREF)NAT_GET_OBJREF( env, jthat );
    STATUS      rc                  =   ERROR;
    DOM_NODE    *ptr;
        if((namedNodeMap != NULLVAL) && (result != NULLVAL))
    {
        DOM_CONTEXT *dom_cntxt = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_CONTEXT, namedNodeMap, domContext);
        DOM_NODE *nat_ref = DOM_JNI_CONVERT_JINT_VAL_TO_POINTER(DOM_NODE, namedNodeMap, nativeReference);
        EPGE_ENTRY_DBG((" dom_NamedNodeMap_getNamedItem "));

        CollapseJavaStringToANSI( env, jname );

        /*rc = APIDomNamedNodeMapNamedItem( node->context, node->namedNodeMap, tempStringBuffer, &ptr);*/
        rc = APIDomNamedNodeMapNamedItem( dom_cntxt, nat_ref, tempStringBuffer, &ptr);
        if ( rc == OK )
        {
#ifdef ENABLE_LP64_SUPPORT
            ptr = DOM_JNI_CONVERT_JINT_POINTER_TO_VAL(DOM_NODE, ptr);
#endif
            /**result = (jint)ptr;*/
            NAT_SET_INT(env, result, value,(jint)ptr) ;
        }
    }
    EPGE_EXIT_DBG((" dom_NamedNodeMap_getNamedItem "));

    return (jshort)rc;
}



