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
*  File Name        : natdata_std.c
*  Author           : Sarathkumar S
*
*  Description      : Implementation of Native interfaces for standard VMs
*  				Based on JNI specification for Java 2 platform.
*
*
******************************************************************************/
#include <stdio.h>
#include "natdata.h"
#include "natdata_std.h"

#ifdef FEATURE_STANDARD_JNI

#ifndef JNI_DBG
	#define JNI_DBG(x)
#endif

#ifndef JNI_ENTRY_DBG
	#define JNI_ENTRY_DBG(x)
#endif

#ifndef JNI_EXIT_DBG

	#define JNI_EXIT_DBG(x)
#endif


/******************************************************************************
  *
  *  Function Name 	: 	NatSignalException
  *  Description   	: 	Throws an exception from the native code.
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------
     const char *		classname		Exceptoin class name
     const char *		message			Message sent as part of the exception
  *
  *  Returns       	: 	Zero on Sueccess and minus values on failure. (See JNI Spec for Java 2 platform)
  *
  ******************************************************************************/
jint NatSignalException(JNIEnv *env, const char *classname, const char *message)
{
	jclass newExcCls;
	jint ret = -1; /*as per the spec, Thrownew returns minus values on failure*/
	JNI_ENTRY_DBG(("NatSignalException: Exception  = %s\n",classname));

	newExcCls = (*env)->FindClass(env,classname);
	if (newExcCls != NULL)
	{
		ret = (*env)->ThrowNew(env, newExcCls, message);
		(*env)->DeleteLocalRef(env, newExcCls);
	}
	else
	{
		JNI_DBG(("NatSignalException: Couldnot find Exceptoin Class  = %s\n",classname));
	}

	JNI_EXIT_DBG(("NatSignalException:Ends ret = %d \n", ret));
	return ret;
}


/*******************************************************************************
  *
  *  Function Name 	: 	NatFindClass
  *  Description   	: 	Retuns the class type for a given class name.
  *                               The method may generate the following exceptions -
  *                                - ClassFormatError
  *                                - ClassCircularityError
  *                                - NoClassDefFoundError
  *                                - OutOfMemoryError
  *                                - ExceptionInInitializerError
  *  Parameters     :
     type				param			description
     -------------------------------------------------------------------------
     jobj				classname	       name of class whose type has to be returned

  *  Returns       	:	class type of the object
  *
  ******************************************************************************/
jclass NatFindClass(JNIEnv *env, const char *classname )
{
    jclass cls = 0;

    JNI_ENTRY_DBG(("NatFindClass: %s\n",classname));

    cls = (*env)->FindClass(env,classname);

    if (0 == cls)
    {
        JNI_DBG(("NatFindClass: Could not find Class  = %s\n",classname));
    }

    JNI_EXIT_DBG(("NatFindClass:Ends cls = %d \n", cls));
    return cls;


}

/*******************************************************************************
  *
  *  Function Name 	: 	NatNewObject
  *  Description   	: 	creates an obj of the given class
  *                               The method may generate the following exceptions -
  *                                - InstantiationException
  *                                - OutOfMemoryError
  *
  *  Parameters     :
  *  type				param			        description
  *  -------------------------------------------------------------------------
  *  jclass				cls	                             name of class whose type has to be returned
  *
  *  Returns       	:	object
  *
  ******************************************************************************/
jobject NatNewObject(JNIEnv *env, jclass cls)
{
    jobject newObj = 0;

    newObj = (*env)->AllocObject(env, cls);
    if(0 == newObj)
    {
        JNI_DBG(("NatFindClass: Could not create new object\n"));
    }

    if ((*env)->ExceptionCheck(env)) {
         JNI_DBG(("NatFindClass: exception occured\n"));
     }

    return newObj;
}

/*******************************************************************************
  *
  *  Function Name 	: 	NatGetObjClass
  *  Description   	: 	Retuns the class type of a given object.
  *
  *  Parameters     :
     type				param			description
     -------------------------------------------------------------------------
     jobj				obj			object whose class type has to be returned

  *  Returns       	:	class type of the object
  *
  ******************************************************************************/

jclass NatGetObjClass(JNIEnv *env, jobject obj)
{
        jclass obj_class = 0;

	JNI_ENTRY_DBG(("NatGetObjClass: Getting Object class \n"));

	if(obj != 0)
	{
	    obj_class = (*env)->GetObjectClass(env, obj);
	}
	else
	{
	    JNI_DBG(("NatGetObjClass: input obj is invalid"));
	}

	return obj_class;
}

/*******************************************************************************
  *
  *  Function Name 	: 	NatDeleteLocalRef
  *  Description   	: 	Delete a local reference created in Native
  *
  *  Parameters     :
     type				param			description
     -------------------------------------------------------------------------
     jobject			objref			object refernce to be deleted

  *  Returns       	:	void
  *
  ******************************************************************************/

void NatDeleteLocalRef(JNIEnv *env, jobject objref)
{
    JNI_ENTRY_DBG(("NatDeleteLocalRef : deleting the local reference to the object"));
    (*env)->DeleteLocalRef(env, objref);
}

/*******************************************************************************
  *
  *  Function Name 	: 	NatGetBoolean
  *  Description   	: 	This API returns boolean value stored in the object field
  						as specified by fieldName
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
     jobj				obj			object
     const char *		fieldName 	Name of the boolean field.

  *  Returns       	: 	boolean value stored in the object field as specified by
  						fieldName
  *
  ******************************************************************************/

jboolean NatGetBoolean(JNIEnv* env, jobject obj, const char *fieldName)
{
	jboolean value = 0;
	jclass cls = NULL;

	JNI_ENTRY_DBG(("NatGetBoolean: Boolean Field = %s\n", fieldName));
	cls = (*env)->GetObjectClass(env, obj);
	if(cls != NULL)
	{
		jfieldID fid = (*env)->GetFieldID(env, cls, fieldName, "Z");
		if(fid != NULL)
		{
			value = (*env)->GetBooleanField(env, obj, fid);
		}
		else
		{
			JNI_DBG(("NatGetBoolean: Could not get field ID."));
		}
		(*env)->DeleteLocalRef(env, cls);
	}
	else
	{
		JNI_DBG(("NatGetBoolean: Could not load Class for the field"));
	}

	JNI_EXIT_DBG(("NatGetBoolean: Ends value = %d\n", value));
	return value; /*TODO ---> How to indicate error values...?*/
}

/*******************************************************************************
  *
  *  Function Name 	: 	NatGetByte
  *  Description   	: 	This API returns byte value stored in the object field as
  						specified by fieldName
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
     jobj				obj				object
     const char *		fieldName 		Name of the byte field.

  *  Returns       	: 	byte value stored in the object field as specified by
  						fieldName
  *
  ******************************************************************************/

jbyte NatGetByte(JNIEnv* env, jobject obj, const char *fieldName)
{
	jclass cls = NULL;
	jfieldID fid = 0;
	jbyte value = 0;
	JNI_ENTRY_DBG(("NatGetByte: Byte Field  = %s\n",fieldName));

	cls = (*env)->GetObjectClass(env, obj);
	if(cls != NULL)
	{
		fid = (*env)->GetFieldID(env, cls, fieldName, "B");
		if(fid != NULL)
		{
			value = (*env)->GetByteField(env, obj, fid);
		}
		else
		{
			JNI_DBG(("NatGetByte: Could not find field ID\n"));
		}
		(*env)->DeleteLocalRef(env, cls);
	}
	else
	{
		JNI_DBG(("NatGetByte: Could not find class for the field->%s\n", fieldName));
	}

	JNI_EXIT_DBG(("NatGetByte: Ends value = %d\n", value));
	return value;
}

/*******************************************************************************
  *
  *  Function Name 	: 	NatGetChar
  *  Description   	: 	This API returns char value stored in the object field as
  						specified by fieldName
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
     jobj				obj			object
     const char *		fieldName 	Name of the char field.

  *  Returns       	: 	char value stored in the object field as specified by
  						fieldName
  *
  ******************************************************************************/

jchar NatGetChar(JNIEnv* env, jobject obj, const char *fieldName)
{

	jclass cls = NULL;
	jfieldID fid = NULL;
	jchar value = 0;
	JNI_ENTRY_DBG(("NatGetChare: Char Field  = %s\n",fieldName));

	cls = (*env)->GetObjectClass(env, obj);
	if(cls != NULL)
	{
		fid = (*env)->GetFieldID(env, cls, fieldName, "C");
		if(fid != NULL)
		{
			value = (*env)->GetCharField(env, obj, fid);
		}
		else
		{
			JNI_DBG(("NatGetChar: Could not get field ID\n"));
		}
		(*env)->DeleteLocalRef(env, cls);
	}
	else
	{
		JNI_DBG(("NatGetChar: Could not load class for field %s\n", fieldName));
	}

	JNI_EXIT_DBG(("NatGetChar: Ends value = %d\n", value));
	return value;
}

/*******************************************************************************
  *
  *  Function Name 	: 	NatGetShort
  *  Description   	: 	This API returns short value stored in the object field as
  						specified by fieldName
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
     jobj				obj			object
     const char *		fieldName 	Name of the short field.

  *  Returns       	: 	short value stored in the object field as specified by
  						fieldName
  *
  ******************************************************************************/

jshort NatGetShort(JNIEnv* env, jobject obj, const char *fieldName)
{
	jclass cls = NULL;
	jfieldID fid = NULL;
	jshort value = 0;
	JNI_ENTRY_DBG(("NatGetShor: Short Field  = %s\n",fieldName));

	cls = (*env)->GetObjectClass(env, obj);
	if(cls != NULL)
	{
		fid = (*env)->GetFieldID(env, cls, fieldName, "S");
		if(fid != NULL)
		{
			value = (*env)->GetShortField(env, obj, fid);
		}
		else
		{
			JNI_DBG(("NatGetShort :Could not get field ID\n"));
		}
		(*env)->DeleteLocalRef(env, cls);
	}
	else
	{
		JNI_DBG(("NatGetShort: Failed to load class for the field-> %s\n", fieldName));
	}

	JNI_EXIT_DBG(("NatGetShort: Ends value = %d\n", value));
	return value;
}


/*******************************************************************************
  *
  *  Function Name 	: 	NatGetInt
  *  Description   	: 	This API returns integer value stored in the object field
  						as specified by fieldName
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
     jobj				obj			object
     const char *		fieldName 	Name of the int field.

  *  Returns       	: 	integer value stored in the object field as specified by
  						fieldName
  *
  ******************************************************************************/


jint NatGetInt(JNIEnv* env, jobject obj, const char *fieldName)
{
	jint value = 0;
	jclass cls = NULL;
	jfieldID fid = NULL;
	JNI_ENTRY_DBG(("NatGetInt: Int field = %s\n", fieldName));

	cls = (*env)->GetObjectClass(env, obj);
	if(cls != NULL)
	{
		fid = (*env)->GetFieldID(env, cls, fieldName, "I");
		if(fid != NULL)
		{
			value = (*env)->GetIntField(env, obj, fid);
		}
		else
		{
			JNI_DBG(("NatGetInt: Getting field ID failed\n"));
		}
		(*env)->DeleteLocalRef(env, cls);
	}
	else
	{
		JNI_DBG(("NatGetInt: failed to load class for field->%s\n", fieldName));
	}

	JNI_EXIT_DBG(("NatGetInt: Ends value = %d\n", value));
	return value;
}

/*******************************************************************************
  *
  *  Function Name 	: 	NatGetLong
  *  Description   	: 	This API returns Long value stored in the object field as
  						specified by fieldName
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
     jobj				obj				object
     const char *		fieldName 		Name of the long field.

  *  Returns       	: 	returns Long value stored in the object field as specified
  						by fieldName
  *
  ******************************************************************************/


jlong NatGetLong(JNIEnv* env, jobject obj, const char *fieldName)
{
	jclass cls = NULL;
	jfieldID fid = NULL;
	jlong value = 0;
	JNI_ENTRY_DBG(("NatGetLong: Short Field  = %s\n",fieldName));

	cls = (*env)->GetObjectClass(env, obj);
	if(cls != NULL)
	{
		fid = (*env)->GetFieldID(env, cls, fieldName, "J");
		if(fid != NULL)
		{
			value = (*env)->GetLongField(env, obj, fid);
		}
		else
		{
			JNI_DBG(("NatGetLong: Could not get field ID\n"));
		}
		(*env)->DeleteLocalRef(env, cls);
	}
	else
	{
		JNI_DBG(("NatGetLong: Failed to load class for the field->%s\n", fieldName));
	}

	JNI_EXIT_DBG(("NatGetLong: Ends values = %d\n", value));
	return value;

}

/*******************************************************************************
  *
  *  Function Name 	:	NatGetObject
  *  Description   	: 	This API returns the object reference specified by the
  						fieldname in a particular object.
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
     jobj				obj				object
     const char *		fieldName 		Name of the object field.
     const char *		desc			descriptor of the field.

  *  Returns       	: 	the object reference specified by the fieldname in a
  						particular object.
  *
  ******************************************************************************/

jobject NatGetObject(JNIEnv* env, jobject obj, const char *fieldName, const char *desc)
{
	jobject objField = NULL;
	jclass cls = NULL;
	jfieldID fid = NULL;
	JNI_ENTRY_DBG(("NatGetObject: Object Field = %s Desc = %s\n",fieldName, desc));

	cls = (*env)->GetObjectClass(env, obj);
	if(cls != NULL)
	{
		fid = (*env)->GetFieldID(env, cls, fieldName, desc);
		if(fid != NULL)
		{
			objField = (*env)->GetObjectField(env, obj, fid);
		}
		else
		{
			JNI_DBG(("NatGetObject: Could get field ID\n"));
		}
		(*env)->DeleteLocalRef(env, cls);
	}
	else
	{
		JNI_DBG(("NatGetObject: Failed to load class for field->%s \n", fieldName));
	}
	JNI_EXIT_DBG(("NatGetObject: Ends ObjField = %u\n",objField));

	return objField;
}


/*******************************************************************************
  *
  *  Function Name 	: 	NatGetMethodID
  *  Description   	: 	This API returns the method id of a particular class as
  						specified by the method-Signature and name.
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
     jclass				cls				class which the method belongs to
     const char *		methodName		Name of the method
     const char * 		methodSig		signature of the method

  *  Returns       	: 	the method id of a particular class as specified by the
  						methodSignature and name.
  *
  ******************************************************************************/

jmethodID NatGetMethodID(JNIEnv *env, jclass cls, const char *methodName, const char *methodSig)
{
        jmethodID method_id = 0;

	JNI_ENTRY_DBG(("NatGetMethodID: Method name  = %s signature = %s\n", methodName, methodSig));

	if(cls != 0)
	{
	    method_id = ((*env)->GetMethodID(env, cls, methodName, methodSig));
	}
	else
	{
	    JNI_DBG(("NatGetMethodID: input cls invalid\n"));
	}

	return method_id;
}


/********************************************************************************
  *
  *  Function Name 	: 	NatSetBoolean
  *  Description   	: 	This API sets the value of a given boolean field to the
  						given value.
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
     jobj				obj				object
     const char *		fieldName 		Name of the boolean field.
     jboolean 			value			value to be set.

  *  Returns       	: 	None
  *
  ******************************************************************************/

void NatSetBoolean(JNIEnv* env, jobject obj, const char *fieldName, jboolean value)
{
	jclass cls = NULL;
	jfieldID fid = NULL;
	JNI_ENTRY_DBG(("NatSetBoolean: Boolean Field  = %s value = %s\n",fieldName, (value == JNI_TRUE) ? "JNI_TRUE" : "JNI_FALSE" ));

	cls = (*env)->GetObjectClass(env, obj);
	if(cls != NULL)
	{
		fid = (*env)->GetFieldID(env, cls, fieldName, "Z");
		if(fid != NULL)
		{
			(*env)->SetBooleanField(env, obj, fid, value);
		}
		else
		{
			JNI_DBG(("NatSetBoolean: Could not get field ID\n"));
		}
		(*env)->DeleteLocalRef(env, cls);
	}
	else
	{
		JNI_DBG(("NatSetBoolean : Failed to load class for the field->%s\n", fieldName));
	}

	JNI_EXIT_DBG(("NatSetBoolean: Ends\n"));
}

/********************************************************************************
  *
  *  Function Name 	: 	NatSetByte
  *  Description   	: 	This API sets the value of a given byte field to the given
  						value.
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
     jobj				obj				object
     const char *		fieldName 		Name of the byte field.
     jbyte	 			value			value to be set.

  *  Returns       	: 	None
  *
  ******************************************************************************/

void NatSetByte(JNIEnv* env, jobject obj, const char *fieldName, jbyte value)
{
	jclass cls = NULL;
	jfieldID fid = NULL;
	JNI_DBG(("NatSetByte: Byte Field  = %s value = %d\n",fieldName, value));

	cls = (*env)->GetObjectClass(env, obj);
	if(cls != NULL)
	{
		fid = (*env)->GetFieldID(env, cls, fieldName, "B");
		if(fid != NULL)
		{
			(*env)->SetByteField(env, obj, fid, value);
		}
		else
		{
			JNI_DBG(("NatSetByte : Could not get field ID\n"));
		}
		(*env)->DeleteLocalRef(env, cls);
	}
	else
	{
		JNI_DBG(("NatSetByte : Could not load class for field-> %s\n", fieldName));
	}

	JNI_DBG(("NatSetByte: Ends"));
}

/********************************************************************************
  *
  *  Function Name 	: 	NatSetChar
  *  Description   	: 	This API sets the value of a given char field to the given
  						value.
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
     jobj				obj				object
     const char *		fieldName 		Name of the char field.
     jchar	 			value			value to be set.

  *  Returns       	: 	None
  *
  ******************************************************************************/

void NatSetChar(JNIEnv* env, jobject obj, const char *fieldName, jchar value)
{
	jclass cls = NULL;
	jfieldID fid = NULL;
	JNI_ENTRY_DBG(("NatSetChar: Char field  = %s value = %d\n", fieldName, value));

	cls = (*env)->GetObjectClass(env, obj);
	if(cls != NULL)
	{
		fid = (*env)->GetFieldID(env, cls, fieldName, "C");
		if(fid != NULL)
		{

			(*env)->SetCharField(env, obj, fid, value);
		}
		else
		{
			JNI_DBG(("NatSetChar: could not get field ID\n"));
		}
		(*env)->DeleteLocalRef(env, cls);
	}
	else
	{
		JNI_DBG(("NatSetChar: failed to load class for field->%s", fieldName));
	}

	JNI_EXIT_DBG(("NatSetChar: Ends\n"));
}


/********************************************************************************
  *
  *  Function Name 	: 	NatSetShort
  *  Description   	: 	This API sets the value of a given short field to the given
  						value.
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
     jobj				obj				object
     const char *		fieldName 		Name of the short field.
     jshort 			value			value to be set.

  *  Returns       	: 	None
  *
  ******************************************************************************/

void NatSetShort(JNIEnv* env, jobject obj, const char *fieldName, jshort value)
{
	jclass cls = NULL;
	jfieldID fid = NULL;
	JNI_ENTRY_DBG(("NatSetShort: Short Field  = %s value = %d\n", fieldName, value));

	cls = (*env)->GetObjectClass(env, obj);
	if(cls != NULL)
	{
		fid = (*env)->GetFieldID(env, cls, fieldName, "S");
		if(fid != NULL)
		{
			(*env)->SetShortField(env, obj, fid, value);
		}
		else
		{
			JNI_DBG(("NatSetShort: could not get field ID\n"));
		}
		(*env)->DeleteLocalRef(env, cls);
	}
	else
	{
		JNI_DBG(("NatSetShort : Failed to load class for field ->%s\n", fieldName));
	}

	JNI_EXIT_DBG(("NatSetShort: Ends\n"));
}

/********************************************************************************
  *
  *  Function Name 	: 	NatSetInt
  *  Description   	: 	This API sets the value of a given int field to the given
  						value.
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
     jobj				obj				object
     const char *		fieldName 		Name of the int field.
     jint				value			value to be set.

  *  Returns       	: None
  *
  ******************************************************************************/


void NatSetInt(JNIEnv* env, jobject obj, const char *fieldName, jint value)
{
	jclass cls = NULL;
	jfieldID fid = NULL;

	JNI_ENTRY_DBG(("NatSetInt: Int Field  = %s value = %d\n",fieldName, value));
	cls = (*env)->GetObjectClass(env, obj);
	if(cls != NULL)
	{
		fid = (*env)->GetFieldID(env, cls, fieldName, "I");
		if(fid != NULL)
		{
			(*env)->SetIntField(env, obj, fid, value);
		}
		else
		{
			JNI_DBG(("NatSetInt: Unable to get the field ID\n"));
		}
		(*env)->DeleteLocalRef(env, cls);
	}
	else
	{
		JNI_DBG(("NatSetInt: Failed to load class for field->%s\n", fieldName));
	}
	JNI_EXIT_DBG(("NatSetInt: Ends\n"));
	return ;
}

/********************************************************************************
  *
  *  Function Name 	: 	NatSetLong
  *  Description   	: 	This API sets the value of a given long field to the given
  						value.
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
     jobj				obj				object
     const char *		fieldName 		Name of the Long field.
     jlong 				value			value to be set.

  *  Returns       	: 	None
  *
  ******************************************************************************/

void NatSetLong(JNIEnv* env, jobject obj, const char *fieldName, jlong value)
{
	jclass cls = NULL;
	jfieldID fid = NULL;
	JNI_ENTRY_DBG(("NatSetLong: Setting Long Field  = %s value = %ld \n", fieldName, value));

	cls = (*env)->GetObjectClass(env, obj);
	if(cls != NULL)
	{
		fid = (*env)->GetFieldID(env, cls, fieldName, "J");
		if(fid != NULL)
		{
			(*env)->SetLongField(env, obj, fid, value);
		}
		else
		{
			JNI_DBG(("NatSetLong: Unable to get field ID\n"));
		}
		(*env)->DeleteLocalRef(env, cls);
	}
	else
	{
		JNI_DBG(("NatSetLong : Failed to load class for the field ->%s\n", fieldName));
	}

	JNI_EXIT_DBG(("NatSetLong: Ends\n"));
}

/********************************************************************************
  *
  *  Function Name 	: 	NatSetObject
  *  Description   	: 	This API sets the value of a given object field to the
  						given value.
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
     jobj				obj				object
     const char *		fieldName 		Name of the object field.
     jobject 			value			value to be set.

  *  Returns       	: 	None
  *
  ******************************************************************************/

void NatSetObject(JNIEnv* env, jobject obj,const char *fieldName, const char *desc, jobject value)
{
	jclass cls = NULL;
	jfieldID fid = NULL;
	JNI_ENTRY_DBG(("NatSetObject: Object Field = %s value = %u\n", fieldName, value));

	cls = (*env)->GetObjectClass(env, obj);
	if(cls != NULL)
	{
		fid = (*env)->GetFieldID(env, cls, fieldName, desc);
		if(fid != NULL)
		{
			(*env)->SetObjectField(env, obj, fid, value);
		}
		else
		{
			JNI_DBG(("NatSetObject : Unable to get field ID\n"));
		}
		(*env)->DeleteLocalRef(env, cls);
	}
	else
	{
		JNI_DBG(("NatSetObject: Failed to load class for field ->%s\n", fieldName));
	}

	JNI_EXIT_DBG(("NatSetObject: Ends\n"));
}

/********************************************************************************
  *
  *  Function Name 	:	NatSetPersistObject
  *  Description   	: 	This API retunrs a global reference to the given object.
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
     jobj				obj2persist		Object

  *  Returns       	: 	global object reference
  *
  ******************************************************************************/

jobject NatSetPersistObject(JNIEnv *env, jobject obj2persist)
{
	JNI_ENTRY_DBG(("NatSetPersistObject: Object = %u\n", obj2persist));
	return (*env)->NewGlobalRef(env, obj2persist);
}

/********************************************************************************
  *
  *  Function Name 	: 	NatClearPersistObject
  *  Description   	: 	Delete the global reference associated with an object
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
     jobj				perisisted_obj		Object

  *  Returns       	: 	None
  *
********************************************************************************/

void NatClearPersistObject(JNIEnv *env, jobject persisted_obj)
{
     JNI_ENTRY_DBG(("NatClearPersistObject: Object = %u \n", persisted_obj));
    (*env)->DeleteGlobalRef(env, persisted_obj);
    return;
}

/********************************************************************************
  *
  *  Function Name 	: 	NatGetArrayLen
  *  Description   	: 	Returns the length of the given array
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
    jarray				field			field name of the array.

  *  Returns       	: 	Size of the array.
  *
********************************************************************************/


jsize NatGetArrayLen(JNIEnv *env, jarray field)
{
	JNI_ENTRY_DBG(("NatGetArrayLeng : array obj = %u\n", field));
	return (*env)->GetArrayLength(env, field);
}


/********************************************************************************
  *
  *  Function Name 	: 	NatAllocateByteArray
  *  Description   	: 	Allocates an array of given length
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
	jsize				length			length of the array

  *  Returns       	: 	Reference to the new array.
  *
********************************************************************************/

jbyteArray NatAllocateByteArray(JNIEnv *env, jsize length)
{
	JNI_ENTRY_DBG(("NatAllocateByteArray: length = %u\n", length));
	return (*env)->NewByteArray(env, length);
}


/********************************************************************************
  *
  *  Function Name 	: 	NatGetByteArrayElements
  *  Description   	: 	Gets byte array elements
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
    jbyteArray			array			Array reference

  *  Returns       	: 	Pointer to the array data.
  *
********************************************************************************/
jbyte* NatGetByteArrayElements(JNIEnv* env, jbyteArray array)
{
	JNI_ENTRY_DBG(("NatGetByteArrayElements: Array obj = %u\n", array));
	return  (*env)->GetByteArrayElements(env, array, NULL);
}

/********************************************************************************
  *
  *  Function Name 	: 	NatGetShortArrayElements
  *  Description   	: 	Gets short array elements
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
    jshortArray		       array			Array reference

  *  Returns       	: 	Pointer to the array data.
  *
********************************************************************************/

jshort* NatGetShortArrayElements(JNIEnv* env, jshortArray array)
{
        JNI_ENTRY_DBG(("NatGetByteArrayElements: arrayobj = %u\n", array));
        return (*env)->GetShortArrayElements(env, array, NULL);
}


/********************************************************************************
  *
  *  Function Name 	: 	NatGetCharArrayElements
  *  Description   	: 	Gets char array elements
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
    jcharArray		       array			Array reference

  *  Returns       	: 	Pointer to the array data.
  *
********************************************************************************/
jchar* NatGetCharArrayElements(JNIEnv* env, jcharArray array)
{
        JNI_ENTRY_DBG(("NatGetCharArrayElements: arrayobj = %u\n", array));
        return (*env)->GetCharArrayElements(env, array, NULL);
}

/********************************************************************************
  *
  *  Function Name 	: 	NatReleaseShortArrayElements
  *  Description   	: 	releases short array elements
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
    jshortArray			array			Array reference
    jshort	*			elems			Pointer to the short array data.

  *  Returns       	: 	None
  *
********************************************************************************/
void  NatReleaseShortArrayElements(JNIEnv *env, jshortArray array, jshort *elems)
{

	JNI_ENTRY_DBG(("NatReleaseByteArrayElements: array = %u elements = %u\n", array, elems));
	(*env)->ReleaseShortArrayElements(env, array, elems, 0);
}

/********************************************************************************
  *
  *  Function Name 	: 	NatReleaseCharArrayElements
  *  Description   	: 	releases char  array elements
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
    jcharArray			array			Array reference
    jchar	*			elems			Pointer to the short array data.

  *  Returns       	: 	None
  *
********************************************************************************/
void  NatReleaseCharArrayElements(JNIEnv *env, jcharArray array, jchar *elems)
{

        JNI_ENTRY_DBG(("NatReleaseCharArrayElements: array = %u elements = %u\n", array, elems));
        (*env)->ReleaseCharArrayElements(env, array, elems, 0);
}


/********************************************************************************
  *
  *  Function Name 	: 	NatReleaseByteArrayElements
  *  Description   	: 	releases byte array elements
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
    jbyteArray			array			Array reference
    jbyte	*			elems			Pointer to the byte array data.

  *  Returns       	: 	None
  *
********************************************************************************/

void NatReleaseByteArrayElements(JNIEnv* env, jbyteArray array, jbyte *elems)
{
	JNI_ENTRY_DBG(("NatReleaseByteArrayElements: array = %u elements = %u\n", array, elems));
	(*env)->ReleaseByteArrayElements(env, array, elems, 0 /*copy back and free the elems buffer*/);
	return;
}

/********************************************************************************
  *
  *  Function Name 	: 	NatAllocateIntArray
  *  Description   	:	Allocates and integer array
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
    jsize				length			Length of the array

  *  Returns       	: 	reference to the new array.
  *
********************************************************************************/
jintArray NatAllocateIntArray(JNIEnv *env, jsize length)
{
	JNI_ENTRY_DBG(("NatAllocateIntArray: Length = %d\n", length));
	return (*env)->NewIntArray(env, length);
}


/********************************************************************************
  *
  *  Function Name 	: 	NatAllocateShortArray
  *  Description   	:	Allocates and short array
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
    jsize				length			Length of the array

  *  Returns       	: 	reference to the new short array.
  *
********************************************************************************/

jshortArray NatAllocateShortArray(JNIEnv *env, jsize length)
{
	JNI_ENTRY_DBG(("NatAllocateShortArray: Length = %d\n", length));
	return (*env)->NewShortArray(env, length);
}



/********************************************************************************
  *
  *  Function Name 	: 	NatAllocateCharArray
  *  Description   	:	Allocates and Char array
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
    jsize				length			Length of the array

  *  Returns       	: 	reference to the new char array.
  *
********************************************************************************/

jcharArray NatAllocateCharArray(JNIEnv *env, jsize length)
{
        JNI_ENTRY_DBG(("NatAllocateCharArray: Length = %d\n", length));
        return (*env)->NewCharArray(env, length);
}

/********************************************************************************
  *
  *  Function Name 	: 	NatGetIntArrayElements
  *  Description   	:	Get integer array elements
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
    jintArray			array			the integer array.

  *  Returns       	: 	pointer to the array data.
  *
*********************************************************************************/

jint* NatGetIntArrayElements(JNIEnv* env, jintArray array)
{
	JNI_ENTRY_DBG(("NatGetIntArrayElements: arrayObj = %u\n", array));
	return (*env)->GetIntArrayElements(env, array, NULL);
}

/********************************************************************************
  *
  *  Function Name 	: 	NatReleaseIntArrayElements
  *  Description   	: 	Release integer array elements
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
    jintarray			array			the integer array.
    jint *				elems			pointer to the array data.

  *  Returns       	: 	None
  *
********************************************************************************/

void NatReleaseIntArrayElements(JNIEnv* env, jintArray array, jint *elems)
{
	JNI_ENTRY_DBG(("NatReleaseIntArrayElements: array = %u elems = %u\n", array, elems));
	(*env)->ReleaseIntArrayElements(env, array, elems, 0 /*copy back and free the elems buffer*/);
}

/********************************************************************************
  *
  *  Function Name 	: 	NatAllocateLongArray
  *  Description   	:	Allocates a long array
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
    jsize				length			length of the array.

  *  Returns       	: 	Reference to the new array
  *
********************************************************************************/

jlongArray NatAllocateLongArray(JNIEnv *env, jsize length)
{
	JNI_ENTRY_DBG(("NatAllocateLongArray: Length = %d\n", length));
	return (*env)->NewLongArray(env, length);
}

/********************************************************************************
  *
  *  Function Name 	: 	NatGetLongArrayElements
  *  Description   	:	Get the elements of a long array.
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
    jlongarray			array			the long array

  *  Returns       	: 	pointer to the long array data.
  *
********************************************************************************/

jlong* NatGetLongArrayElements(JNIEnv* env, jlongArray array)
{
	JNI_ENTRY_DBG(("NatGetLongArrayElements: array = %u\n", array));
	 return (*env)->GetLongArrayElements(env, array, NULL);
}

/********************************************************************************
  *
  *  Function Name 	: 	NatReleaseLongArrayElements
  *  Description   	:	Release a pointer to the long array elements
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
    jlongarray			array			the long array
    jlong *				elems			pointer to the array data.

  *  Returns       	: 	None
  *
********************************************************************************/

void NatReleaseLongArrayElements(JNIEnv* env, jlongArray array, jlong *elems)
{
	JNI_ENTRY_DBG(("NatReleaseLongArrayElements: array = %u elems = %u\n", array, elems));
	(*env)->ReleaseLongArrayElements(env, array, elems, 0 /*copy back and free the elems buffer*/);
}

/********************************************************************************
  *
  *  Function Name 	: 	NatAllocateObjectArray
  *  Description   	:	Allocates an object array.
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
    jsize				length 			length of the array
    jclass 				cls				class type

  *  Returns       	: 	New array reference
  *
********************************************************************************/

jobjectArray NatAllocateObjectArray(JNIEnv *env, jsize length, jclass cls)
{
        jobjectArray obj_array = 0;

	JNI_ENTRY_DBG(("NatAllocateObjectArray: Length = %d cls = %u n", length, cls));

	if(cls != 0)
	{
	    obj_array = (*env)->NewObjectArray(env,length, cls, NULL);
	}
	else
	{
	    JNI_DBG(("NatAllocateObjectArray : invalid input class\n"));
	}

	return obj_array;
}

/********************************************************************************
  *
  *  Function Name 	: 	NatGetObjectArrayElement
  *  Description   	:	Get object array.
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
    jarray				arr				Object array
	jsize 				index 			index upto which the array has to be
										accessed.

  *  Returns       	: 	None
  *
********************************************************************************/

jobject NatGetObjectArrayElement(JNIEnv *env, jarray arr, jsize index)
{
        jobject arr_element = 0;
	JNI_ENTRY_DBG(("NatGetObjectArrayElement: array = %u index = %d\n", arr, index));

	if(arr != 0)
	{
	    arr_element = (*env)->GetObjectArrayElement(env, arr, index);
	}
	else
	{
	    JNI_DBG(("NatGetObjectArrayElement : invalid input object array\n"));
	}

	return arr_element;

}

/********************************************************************************
  *
  *  Function Name 	: 	NatSetObjectArrayElement
  *  Description   	:	Sets the value for an object array
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
    jarray				array			object array
    jsize				index			index upto which the value has to be set
    jobject				obj				value.

  *  Returns       	: 	None
  *
********************************************************************************/

void NatSetObjectArrayElement(JNIEnv* env, jarray array, jsize index, jobject obj)
{
	JNI_ENTRY_DBG(("NatSetObjectArrayElement: array = %u index = %d objvalue = %u\n", array, index, obj));

	if(array != 0)
	{
	    (*env)->SetObjectArrayElement(env, array, index, obj);
	}
	else
	{
	    JNI_DBG(("NatSetObjectArrayElement : input array invalid \n"));
	}
}

/********************************************************************************
  *
  *  Function Name 	: NatAllocateString .
  *  Description   	:Creates a java string out of a C string.
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
    const char *		bytes			c string

  *  Returns       	: Reference to the new java string.
  *
********************************************************************************/

jstring NatAllocateString(JNIEnv *env, const char* bytes)
{
   JNI_ENTRY_DBG(("NatAllocateString: C string = %s\n", bytes));
   return (*env)->NewStringUTF(env, bytes);
}

/********************************************************************************
  *
  *  Function Name 	: NatAllocateStringUnicode .
  *  Description   	:Creates a java string out of uncode characters.
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
    const jchar *		uchars			pointer to the unicode chars. The chars should not be
                                                                NULL terminated
    jsize                         length                   number of unicode characters

  *  Returns       	: Reference to the new java string.
  *
********************************************************************************/
jstring NatAllocateStringUnicode(JNIEnv *env, const jchar* uchars, jsize length)
{
   JNI_ENTRY_DBG(("NatAllocateStringUnicode: uchars  = %u\n", uchars));
   return (*env)->NewString(env, uchars, length);
}

/********************************************************************************
  *
  *  Function Name 	: 	NatGetStringChars
  *  Description   	:	This API returns pointer to unicode characters for a string
  						stored in the object field as specified by fieldName
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
   jstring				string			java string

  *  Returns       	: 	pointer to unicode characters for a string stored in the
  						object field as specified by fieldName
  *
********************************************************************************/

jchar* NatGetStringChars(JNIEnv* env, jstring string)
{
	JNI_ENTRY_DBG(("NatGetStringChars: String Obj = %u\n", string));
	return (jchar *)(*env)->GetStringChars(env, string, NULL);
}


/********************************************************************************
  *
  *  Function Name 	: 	NatReleaseStringChars
  *  Description   	:	Deletes the local reference associated with a string of
  						chars
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
   jstring				string			java string
   jchar *				chars			local reference

  *  Returns       	: 	None
  *
********************************************************************************/


void NatReleaseStringChars(JNIEnv *env,  jstring string, jchar* chars)
{
	JNI_ENTRY_DBG(("NatReleaseStringChars: string obj = %u chars = %u\n", string, chars));
	(*env)->ReleaseStringChars(env, string, chars);
}

/********************************************************************************
  *
  *  Function Name 	: 	NatGetStringLen
  *  Description   	:	Gets the length of java string
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
   jobject				string			java string

  *  Returns       	: 	Size of the string
  *
********************************************************************************/

jsize NatGetStringLen(JNIEnv* env, jobject string)
{
    jsize str_len = 0;
    JNI_ENTRY_DBG(("NatGetStringLen: String obj = %u\n", string));

    if(string != 0)
    {
        str_len = (*env)->GetStringLength(env, string);
    }
    else
    {
        JNI_DBG(("NatGetStringLen: input string obj invalid\n"));
    }

    return str_len;
}

/********************************************************************************
  *
  *  Function Name 	: 	NatCheckNullString
  *  Description   	:	Check if the given string is null or not
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
   jobject				objref			object
   const char *			fieldName		string name

  *  Returns       	: 	returns true if NULL and false otherwise.
  *
********************************************************************************/

jboolean NatCheckNullString(JNIEnv* env, jstring objref, const char *fieldName)
{
	jclass cls = NULL;
	jfieldID fid = NULL;
	jobject obj = NULL;
	jboolean ret = JNI_FALSE;
	JNI_ENTRY_DBG(("NatCheckNullString: stringObj = %u fieldName  = %s\n", objref, fieldName));

	cls = (*env)->GetObjectClass(env, objref);
	if(cls != NULL)
	{
		fid = (*env)->GetFieldID(env, cls, fieldName, "Ljava/lang/String;");
		if(fid != NULL)
		{
			obj = (*env)->GetObjectField(env, obj, fid);
		}
		else
		{
			JNI_DBG(("NatCheckNullString: could not get field ID\n"));
		}
		(*env)->DeleteLocalRef(env, cls);
	}
	else
	{
		JNI_DBG(("NatCheckNullString: Failed to load class for obj = %u\n", obj));
	}

	JNI_EXIT_DBG(("NatCheckNullString: Ends ret = %s\n", (ret == JNI_TRUE) ? "JNI_TRUE" : "JNI_FALSE"));

	return ret;
}

/********************************************************************************
  *
  *  Function Name 	: 	NatGetStaticObject
  *  Description   	:	Gets static object field
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
   const char *				fieldName			field name
   const char *         signauter           signature of the field

  *  Returns       	: 	object field value
  *
********************************************************************************/

jobject NatGetStaticObject(JNIEnv *env, jclass cls, const char *fieldName, char *signature)
{
	jfieldID fid = NULL;
	jobject obj = NULL;

	JNI_ENTRY_DBG(("NatGetStaticObject: name = %s signature = %s\n", fieldName, signature));

	fid = (*env)->GetStaticFieldID(env, cls, fieldName, signature);
	if(fid != NULL )
	{
		obj = (*env)->GetStaticObjectField(env, cls, fid);
	}
	else
	{
		JNI_DBG(("NatGetStaticObject: Failed to get fieldID = %s signature = %s\n", fieldName, signature));
	}

	JNI_EXIT_DBG(("NatGetStaticObject :Ends ret = %u\n", obj));
	return obj;
}

/********************************************************************************
  *
  *  Function Name 	: 	NatGetStaticLong
  *  Description   	:	Gets static long field
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
   const char *				fieldName			field name

  *  Returns       	: 	long field value
  *
********************************************************************************/
jlong NatGetStaticLong(JNIEnv *env, jclass cls, const char *fieldName)
{
	jfieldID fid = NULL;
	jlong val = 0;

	JNI_ENTRY_DBG(("NatGetStaticLong: name = %s \n", fieldName));

	fid = (*env)->GetStaticFieldID(env, cls, fieldName, "J");
	if(fid != NULL )
	{
		val = (*env)->GetStaticLongField(env, cls, fid);
	}
	else
	{
		JNI_DBG(("NatGetStaticLong: Failed to get fieldID = %s\n", fieldName));
	}

	JNI_EXIT_DBG(("NatGetStaticLong :Ends ret = %d\n", val));
	return val;
}

/********************************************************************************
  *
  *  Function Name 	: 	NatGetStaticInt
  *  Description   	:	Gets static int field
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
   const char *				fieldName			field name

  *  Returns       	: 	int field value
  *
********************************************************************************/

jint NatGetStaticInt(JNIEnv *env, jclass cls, const char *fieldName)
{

	jfieldID fid = NULL;
	jint val = 0;

	JNI_ENTRY_DBG(("NatGetStaticInt: name = %s \n", fieldName));
	fid = (*env)->GetStaticFieldID(env, cls, fieldName, "I");
	if(fid != NULL )
	{
		val = (*env)->GetStaticIntField(env, cls, fid);
	}
	else
	{
		JNI_DBG(("NatGetStaticInt: Failed to get fieldID = %s\n", fieldName));
	}

	JNI_EXIT_DBG(("NatGetStaticInt :Ends ret = %d\n", val));
	return val;
}

/********************************************************************************
  *
  *  Function Name 	: 	NatGetStaticChar
  *  Description   	:	Gets static char field
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
   const char *				fieldName			field name

  *  Returns       	: 	char field value
  *
********************************************************************************/

jchar NatGetStaticChar(JNIEnv *env, jclass cls, const char *fieldName)
{
	jfieldID fid = NULL;
	jchar val = 0;


	JNI_ENTRY_DBG(("NatGetStaticChar: name = %s \n", fieldName));
	fid = (*env)->GetStaticFieldID(env, cls, fieldName, "C");
	if(fid != NULL )
	{
		val = (*env)->GetStaticCharField(env, cls, fid);
	}
	else
	{
		JNI_DBG(("NatGetStaticChar: Failed to get fieldID = %s\n", fieldName));
	}

	JNI_EXIT_DBG(("NatGetStaticChar :Ends ret = %d\n", val));
	return val;
}

/********************************************************************************
  *
  *  Function Name 	: 	NatGetStaticShort
  *  Description   	:	Gets static short field
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
   const char *				fieldName			field name

  *  Returns       	: 	short field value
  *
********************************************************************************/
jshort NatGetStaticShort(JNIEnv *env, jclass cls, const char *fieldName)
{

	jfieldID fid = NULL;
	jshort val = 0;

	JNI_ENTRY_DBG(("NatGetStaticShort: name = %s \n", fieldName));
	fid = (*env)->GetStaticFieldID(env, cls, fieldName, "S");
	if(fid != NULL )
	{
		val = (*env)->GetStaticShortField(env, cls, fid);
	}
	else
	{
		JNI_DBG(("NatGetStaticShort: Failed to get fieldID = %s\n", fieldName));
	}

	JNI_EXIT_DBG(("NatGetStaticShort :Ends ret = %d\n", val));
	return val;
}

/********************************************************************************
  *
  *  Function Name 	: 	NatGetStaticByte
  *  Description   	:	Gets static byte field
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
   const char *				fieldName			field name

  *  Returns       	: 	byte field value
  *
********************************************************************************/

jbyte NatGetStaticByte(JNIEnv *env, jclass cls, const char *fieldName)
{
	jfieldID fid = NULL;
	jbyte val = 0;

	JNI_ENTRY_DBG(("NatGetStaticByte: name = %s \n", fieldName));
	fid = (*env)->GetStaticFieldID(env, cls, fieldName, "B");
	if(fid != NULL )
	{
		val = (*env)->GetStaticByteField(env, cls, fid);
	}
	else
	{
		JNI_DBG(("NatGetStaticByte: Failed to get fieldID = %s\n", fieldName));
	}

	JNI_EXIT_DBG(("NatGetStaticByte :Ends ret = %d\n", val));
	return val;
}

/********************************************************************************
  *
  *  Function Name 	: 	NatGetStaticBoolean
  *  Description   	:	Gets static boolean field
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
   const char *				fieldName			field name

  *  Returns       	: 	boolean field value
  *
********************************************************************************/
jboolean NatGetStaticBoolean(JNIEnv *env, jclass cls, const char *fieldName)
{
	jfieldID fid = NULL;
	jbyte val = 0;

	JNI_ENTRY_DBG(("NatGetStaticBoolean: name = %s \n", fieldName));
	fid = (*env)->GetStaticFieldID(env, cls, fieldName, "Z");
	if(fid != NULL )
	{
		val = (*env)->GetStaticBooleanField(env, cls, fid);
	}
	else
	{
		JNI_DBG(("NatGetStaticBoolean: Failed to get fieldID = %s\n", fieldName));
	}

	JNI_EXIT_DBG(("NatGetStaticBoolean :Ends ret = %d\n", val));
	return val;
}

/********************************************************************************
  *
  *  Function Name 	: 	NatSetStaticObject
  *  Description   	:	Sets a static Object field
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
   const char *				fieldName			field name
   const char * 			desc                field descriptor
   jobject                  value               value to be set


  *  Returns       	: 	none
********************************************************************************/

void NatSetStaticObject(JNIEnv *env, jclass cls, const char *fieldName, const char *desc, jobject value)
{

	jfieldID fid = NULL;

	JNI_ENTRY_DBG(("NatSetStaticObject: name = %s des = %s value = %u\n", fieldName, desc, value));
	fid = (*env)->GetStaticFieldID(env, cls, fieldName, desc);
	if(fid != NULL)
	{
		(*env)->SetStaticObjectField(env, cls, fid, value);
	}
	else
	{
		JNI_DBG(("NatSetStaticObject: Failed to get fieldID = %s signature = %s\n", fieldName, desc));
	}

	JNI_EXIT_DBG(("NatSetStaticObject :Ends\n"));
	return;
}


/********************************************************************************
  *
  *  Function Name 	: 	NatSetStaticLong
  *  Description   	:	Sets a static long field
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
   const char *				fieldName			field name
   jlong                    value               value to be set

  *  Returns       	: 	none
********************************************************************************/
void NatSetStaticLong(JNIEnv *env, jclass cls, const char *fieldName, jlong value)
{
	jfieldID fid = NULL;

	JNI_ENTRY_DBG(("NatSetStaticObject: name = %s value = %d\n", fieldName, value));
	fid = (*env)->GetStaticFieldID(env, cls, fieldName, "J");
	if(fid != NULL)
	{
		(*env)->SetStaticLongField(env, cls, fid, value);
	}
	else
	{
		JNI_DBG(("NatSetStaticLong: Failed to get fieldID for = %s \n", fieldName));
	}

	JNI_EXIT_DBG(("NatSetStaticLong :Ends\n"));
	return;
}

/********************************************************************************
  *
  *  Function Name 	: 	NatSetStaticInt
  *  Description   	:	Sets a static int field
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
   const char *				fieldName			field name
   jint                    value               value to be set

  *  Returns       	: 	none
********************************************************************************/
void NatSetStaticInt(JNIEnv *env, jclass cls, const char *fieldName, jint value)
{
	jfieldID fid = NULL;

	JNI_ENTRY_DBG(("NatSetStaticInt: name = %s value = %d\n", fieldName, value));
	fid = (*env)->GetStaticFieldID(env, cls, fieldName, "I");
	if(fid != NULL)
	{
		(*env)->SetStaticIntField(env, cls, fid, value);
	}
	else
	{
		JNI_DBG(("NatSetStaticInt: Failed to get fieldID for = %s \n", fieldName));
	}

	JNI_EXIT_DBG(("NatSetStaticInt :Ends\n"));
	return;
}


/********************************************************************************
  *
  *  Function Name 	: 	NatSetStaticChar
  *  Description   	:	Sets a static char field
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
   const char *				fieldName			field name
   jchar                    value               value to be set

  *  Returns       	: 	none
********************************************************************************/
void NatSetStaticChar(JNIEnv *env, jclass cls, const char *fieldName, jchar value)
{
	jfieldID fid = NULL;
	JNI_ENTRY_DBG(("NatSetStaticChar: name = %s value = %d\n", fieldName, value));

	fid = (*env)->GetStaticFieldID(env, cls, fieldName, "C");
	if(fid != NULL)
	{
		(*env)->SetStaticCharField(env, cls, fid, value);
	}
	else
	{
		JNI_DBG(("NatSetStaticChar: Failed to get fieldID = %s \n", fieldName));
	}

	JNI_EXIT_DBG(("NatSetStaticInt :Ends\n"));
	return;
}

/********************************************************************************
  *
  *  Function Name 	: 	NatSetStaticShort
  *  Description   	:	Sets a static short field
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
   const char *				fieldName			field name
   jshort                    value               value to be set

  *  Returns       	: 	none
********************************************************************************/
void NatSetStaticShort(JNIEnv *env, jclass cls, const char *fieldName, jshort value)
{
	jfieldID fid = NULL;

	JNI_ENTRY_DBG(("NatSetStaticShort: name = %s value = %d\n", fieldName, value));
	fid = (*env)->GetStaticFieldID(env, cls, fieldName, "S");
	if(fid != NULL)
	{
		(*env)->SetStaticShortField(env, cls, fid, value);
	}
	else
	{
		JNI_DBG(("NatSetStaticShort: Failed to get fieldID = %s \n", fieldName));
	}

	JNI_EXIT_DBG(("NatSetStaticInt :Ends\n"));
	return;
}

/********************************************************************************
  *
  *  Function Name 	: 	NatSetStaticByte
  *  Description   	:	Sets a static byte field
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
   const char *				fieldName			field name
   jbyte                    value               value to be set

  *  Returns       	: 	none
********************************************************************************/
void NatSetStaticByte(JNIEnv *env, jclass cls, const char *fieldName, jbyte value)
{
	jfieldID fid = NULL;

	JNI_ENTRY_DBG(("NatSetStaticByte: name = %s value = %d\n", fieldName, value));
	fid = (*env)->GetStaticFieldID(env, cls, fieldName, "B");
	if(fid != NULL)
	{
		(*env)->SetStaticByteField(env, cls, fid, value);
	}
	else
	{
		JNI_DBG(("NatSetStaticByte: Failed to get fieldID = %s \n", fieldName));
	}

	JNI_EXIT_DBG(("NatSetStaticByte :Ends\n"));
	return;
}


/********************************************************************************
  *
  *  Function Name 	: 	NatSetStaticBoolean
  *  Description   	:	Sets a static boolean  field
  *
  *  Parameters     :
     type				param			description
     ------------------------------------------------------------------------
   const char *				fieldName			field name
   jboolean                    value               value to be set

  *  Returns       	: 	none
********************************************************************************/
void NatSetStaticBoolean(JNIEnv *env, jclass cls, const char *fieldName, jboolean value)
{
	jfieldID fid = NULL;

	JNI_ENTRY_DBG(("NatSetStaticBoolean: name = %s value = %d\n", fieldName, value));
	fid = (*env)->GetStaticFieldID(env, cls, fieldName, "Z");
	if(fid != NULL)
	{
		(*env)->SetStaticBooleanField(env, cls, fid, value);
	}
	else
	{
		JNI_DBG(("NatSetStaticBoolean: Failed to get fieldID = %s \n", fieldName));
	}

	JNI_EXIT_DBG(("NatSetStaticBoolean :Ends\n"));
	return;
}

/********************************************************************************
  *
  *  Function Name 	: 	NatGetVMVersion
  *  Description   	:	returns the VM version
  *
  *  Parameters     :   none
  *  Returns       	: 	VM version string
********************************************************************************/
char *NatGetVMVersion(void)
{
	return("1.1");
}




#endif /*FEATURE_STANDARD_JNI*/
