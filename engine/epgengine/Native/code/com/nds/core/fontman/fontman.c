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
*  File Name           :  fontman.c
*  Author              :  Steve Coul
*  Originated          :
*
*  Description         :  Implementation of com.nds.core.FontManager package native methods
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   kings  $$Date:   Mar 17 2003 11:00:34  $
*
******************************************************************************/

#include <string.h>
#include "natdata.h"
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#include "mchai.h"
#endif
#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apitype.h"
#include "apigui.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"

#include "nds_comm.h"
#include "nat.h"
#include "applog.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_FONTMAN_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#ifndef FEATURE_STANDARD_JNI
typedef struct tagFONT_DETAIL   /* This structure MUST match com.nds.core.FontManager.FontManager$FontDescriptionInternal() */
{
    jstring     faceName;
    jint        pointSize;
    jint        charSet;
    jint        myIndex;
    jboolean    dataValid;
} FONT_DETAIL;

typedef FONT_DETAIL* FONT_DETAIL_OBJPTR;
typedef u16* string_type;
#else
typedef jobject FONT_DETAIL_OBJPTR;
#endif
NATEXPORT jint NATCALL Java_com_nds_core_FontManager_FontManager_numberRegisteredFonts( NatEnv *env, jclass thisClass )
{
    USHORT c = 0;
    EPGE_ENTRY_DBG(("FontManager_FontManager_numberRegisteredFonts"));

    if ( APPMGRGetNumberFonts(&c) != OK ) c = 0;
    EPGE_DBG(("FontManager_FontManager_numberRegisteredFonts -> Number of registered fonts = %u", c));

    EPGE_EXIT_DBG(("FontManager_FontManager_numberRegisteredFonts"));
    return (jint)c;
}

NATEXPORT void NATCALL Java_com_nds_core_FontManager_FontManager_gatherFontDetails( NatEnv *env , jclass thisClass, jobject jfd )
{
    UBYTE       rps;
    UBYTE       rcs;
    UBYTE       *rfn;
    FONT_DETAIL_OBJPTR fd;
    jint fnt_index = 0;
    jstring jtempfaceName = 0;

    EPGE_ENTRY_DBG(("FontManager_FontManager_gatherFontDetails"));

    if ( jfd != (jobject)0 )
    {
        fd = (FONT_DETAIL_OBJPTR)NAT_GET_OBJREF(env,jfd);

        fnt_index = NAT_GET_INT(env, fd, myIndex);
        if ( APPMGRGetFontDetails( (USHORT)(fnt_index) , &rps, &rcs, &rfn ) == OK )
        {
            u16 len = (u16)strlen( (char *)rfn );
           jtempfaceName = NAT_NEW_STRING(env, rfn, len);

            if (jtempfaceName != 0 )
            {
                fd = (FONT_DETAIL_OBJPTR)NAT_GET_OBJREF(env,jfd);

                NAT_SET_INT(env, fd, pointSize, (jint)rps);
                NAT_SET_INT(env, fd, charSet, (jint)rcs);

                NAT_SET_OBJECT(env, fd, faceName, "Ljava/lang/String;", jtempfaceName);

                NAT_SET_BOOLEAN(env, fd, dataValid, (jboolean)NAT_TRUE) ;

            }
            else
            {
	         EPGE_DBG(("new string alloc failed"));
            }

        }
    }

    EPGE_EXIT_DBG(("FontManager_FontManager_gatherFontDetails"));
}


/*****************************************************************************
*
* Function Name :   Java_com_nds_core_FontManager_FontManager_registerFFS
* Description   :   Register a new FFS (scalable) font.
*
*****************************************************************************/
NATEXPORT jint NATCALL Java_com_nds_core_FontManager_FontManager_registerFFS( NatEnv *env , jclass thisClass, jobject jFile, jstring faceName, jint jCharSet )
{
    STATUS status = ERROR;
    UBYTE   *data = NULL;
    ULONG   size = 0;

    EPGE_ENTRY_DBG(("FontManager_FontManager_registerFFS"));

    CollapseJavaStringToANSI( env, faceName );
    coreFileGetData( jFile, &data, &size );
    status = APPMGRRegisterFont(NULL, data, size, tempStringBuffer, TRUE, (UBYTE)jCharSet, (UBYTE)jCharSet, 0, TYPE_FFS_FONT );

    EPGE_DBG(("FontManager_FontManager_registerFFS -> APPMGRRegisterFont status = %d", status));
    EPGE_EXIT_DBG(("FontManager_FontManager_registerFFS"));

    return ( status == OK ) ? 0 : 1;
}


/*****************************************************************************
*
* Function Name :   Java_com_nds_core_FontManager_FontManager_registerNewFont
* Description   :   Register a new (scalable) font.
*
*****************************************************************************/
NATEXPORT jint NATCALL Java_com_nds_core_FontManager_FontManager_nativeRegisterFont(NatEnv *env , jclass thisClass, jobject jFile, jstring faceName, jint jCharSet, jint font_type )
{
    STATUS status = ERROR;
    UBYTE  *data = NULL;
    ULONG   size = 0;

    EPGE_ENTRY_DBG(("FontManager_FontManager_nativeRegisterFont"));

    CollapseJavaStringToANSI( env, faceName );
    coreFileGetData( jFile, &data, &size );
    status = APPMGRRegisterFont(NULL, data, size, tempStringBuffer, TRUE, (UBYTE)jCharSet, (UBYTE)jCharSet, 0, font_type );

    EPGE_DBG(("FontManager_FontManager_nativeRegisterFont -> APPMGRRegisterFont status = %d", status));
    EPGE_EXIT_DBG(("FontManager_FontManager_nativeRegisterFont"));

    return ( status == OK ) ? 0 : 1;
}


