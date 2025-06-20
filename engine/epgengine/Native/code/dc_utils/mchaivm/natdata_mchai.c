/*****************************************************************************
*  Copyright (c) 2003  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : EPG Engine
*  Task/Module Name :
*  File Name        : natdata_mchai.c
*  Author           : Sarathkumar S
*
*  Description      : Implementation of JNI for mchai.
*
*
******************************************************************************/

#include "natdata.h"
#include "platform.h"
#include "vm_defs.h"
#include "nat.h"


static Class* Mchai_getClassRefFromID(NatEnv *env, ClassID cid);
static ClassID Mchai_getClassIDFromRef(NatEnv *env, Class* clsp);
/********************************************************************************
  *
  *  Function Name 	: 	Mchai_GetObjArrayElement
  *  Description   	:	Read an element from object array
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
   jobjectArray	              array			array object
   jint                           index                     index
  *  Returns       	: 	object element at the given index
  *
********************************************************************************/

jobject Mchai_GetObjArrayElement(NatEnv *env, jobjectArray array, jint index)
{
	jobject *array_data = NULL;
	jobject elem = 0;

	if(JARRAY_LEN(env, array) > index  && index >= 0 )
	{
		array_data = JARRAY_OBJREF_DATA(env, array);
		if(array_data != NULL )
		{
			elem = array_data[index];
		}
	}
	return elem;
}

/********************************************************************************
  *
  *  Function Name 	: 	Mchai_SetObjArrayElement
  *  Description   	:	Sets value at a given index
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
   jobjectArray	              array			array object
   jint                           index                     index
   jobject                      value                     value to be set
  *  Returns       	: 	None
  *
********************************************************************************/

void Mchai_SetObjArrayElement(NatEnv *env, jobjectArray array, jint index, jobject value)
{
	jobject *array_data = NULL;

	if(JARRAY_LEN(env, array) > index && index >= 0)
	{
		array_data = JARRAY_OBJREF_DATA(env, array);
		if(array_data != NULL)
		{
			array_data[index] = value;
		}
	}
	return;
}

/********************************************************************************
  *
  *  Function Name 	: 	Mchai_New_String_Unicode
  *  Description   	:	creates a java string from array of jchars (The array should not be null terminated)
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
   jchar *                     uchars			array of unicode chars (jchars)
   jsize                        value                       len

  *  Returns       	:    New java string
  *
********************************************************************************/

jstring Mchai_New_String_Unicode(NatEnv *env, jchar *uchars, jsize len)
{
	u16 *java_chars = NULL;
    int obj_size = 0;
    ObjRef str_obj = 0;

    if(!len) {
        str_obj = allocate_object(env, CLSID_STRING, (u16)0);
        return str_obj;
    }

    obj_size = (int)(len + 1);
    obj_size = ROUNDUP2(obj_size);
    obj_size >>= 1;
    str_obj = allocate_object(env, CLSID_STRING, (u16)obj_size);
    if (!str_obj) {
        return str_obj;
    }
    java_chars = (u16 *)(GET_OBJPTR(env, str_obj) + sizeof(u16));
    java_chars[-1] = (u16)len;

	memcpy((char*)java_chars, (char*)uchars, (size_t)len * sizeof(u16));

    return str_obj;

}

/********************************************************************************
  *
  *  Function Name 	: 	Mchai_getClassStaticBuffer
  *  Description   	:	Returns the pointer to the static buffer of a class
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
   jclass                        cls                        id of the class whose static buffer has to be returned.
  *  Returns       	:      None
  *
********************************************************************************/

void* Mchai_getClassStaticBuffer(NatEnv *env, jclass cls)
{
	void *theClass = NULL;
	Class *clsp = NULL;
    FDHeader *header = NULL;

    clsp = GET_CLASS((Globals *)env, cls);
    header = (FDHeader *)GET_CLSP_FDBUF((Globals *)env, clsp);
    theClass = &header->static_buffer[clsp->static_flds_offset];

    return theClass;
}

/********************************************************************************
  *
  *  Function Name 	: 	Mchai_getClassRefFromID
  *  Description   	:	Returns the class ref for a given class id
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
     ClassID                     cid                        id of the class
  *  Returns       	:      class ref
  *
********************************************************************************/
static Class* Mchai_getClassRefFromID(NatEnv *env, ClassID cid)
{
    Class *clsp = NULL;
    clsp = GET_CLASS((Globals *)env, cid);
    return clsp;
}

/********************************************************************************
  *
  *  Function Name 	: 	Mchai_getClassIDFromRef
  *  Description   	:	returns classid for a given class ref
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
     Class*                        clsp                   class reference
  *  Returns       	:      class id
  *
********************************************************************************/
static ClassID Mchai_getClassIDFromRef(NatEnv *env, Class* clsp)
{
    Class **clstab = NULL;
    i16 i = 0;
    ClassID cid = 0;

    clstab = ((Globals *)env)->fdg.classes;

    for (i = 0; i < ((Globals *)env)->fdg.num_classes; i++)
    {
        if (clstab[i] != NULL && clstab[i]->hash_id == clsp->hash_id)
        {
            cid = i;
            break;
        }
    }

    return cid;
}

/********************************************************************************
  *
  *  Function Name 	: 	MChai_FindClass
  *  Description   	:	Returns class ref of a given class
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
      const char*            classname              id of the class whose static buffer has to be returned.
      u16                       len                         len of the classname
  *  Returns       	:      class ref
  *
********************************************************************************/
Class* MChai_FindClass(NatEnv *env, const char* classname, u16 len)
{
    ClassID cid = 0;
    Class* clsp = NULL;

    cid = find_class(env, (u8*)classname, len);

    clsp = Mchai_getClassRefFromID(env, cid);

    return clsp;
}

/********************************************************************************
  *
  *  Function Name 	: 	Mchai_AllocateObject
  *  Description   	:	creates a java object of the given class
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
     Class*                        clsp                    class ref of the class of which the object is to be created
  *  Returns       	:      object ref
  *
********************************************************************************/
ObjRef Mchai_AllocateObject(NatEnv *env, Class* clsp, u32 size)
{
    ClassID cid = 0;
    ObjRef obj = 0;
    cid = Mchai_getClassIDFromRef(env, clsp);
    obj = allocate_object(env, cid, size);
    return obj;
}

/*EOF*/


