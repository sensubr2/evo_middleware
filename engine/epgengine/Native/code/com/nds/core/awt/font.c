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
*  File Name           :  font.c
*  Author              :  Steve Coul
*  Originated          :  
*
*  Description         :  Native code to help with binding between java.awt.Font and com.nds.core.awt.NativeFontWrapper
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   Couls  $$Date:   15 Apr 2002 10:34:12  $
*
******************************************************************************/
#include "natdata.h"
#include "nat.h"
#include "type.h"
#include "apitype.h"
#include "com_nds.h"

/* Note that this routine *knows* that the first field in a Java.Awt.Font class is the native
   wrapper pointer. */

#ifndef FEATURE_STANDARD_JNI
	typedef struct __JNI_NATIVE_FONT_WRAPPER
	{
		jobject davinciFont;
		jobject awtFont;
	}JNI_NATIVE_FONT_WRAPPER;
	typedef JNI_NATIVE_FONT_WRAPPER* JNI_NATIVE_FONT_WRAPPER_OBJREF;
#else
	typedef jobject JNI_NATIVE_FONT_WRAPPER_OBJREF;
#endif
NATEXPORT jobject NATCALL Java_com_nds_core_awt_NativeFontWrapper_getNativeFontWrapperFromAWTFont( NatEnv *env , jclass thisClass, jobject font )
{

	JNI_NATIVE_FONT_WRAPPER_OBJREF	p	=	(JNI_NATIVE_FONT_WRAPPER_OBJREF)NAT_GET_OBJREF( env, font );
	jobject  f = NAT_GET_OBJECT(env, p, davinciFont, "Lcom/nds/core/awt/NativeFontWrapper;");
	return f;
}

