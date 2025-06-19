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
*  File Name           :  services.c
*  Author              :  Steve Coul
*  Originated          :
*
*  Description         :  Implementation of com.nds.core.StillPlane native methods
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.7.1.1  $$Author:   ruchid  $$Date:   Mar 07 2007 16:54:26  $
*
******************************************************************************/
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
#include "device.h"
#include "api_cmm.h"
#include "apievent.h"
#include "com_nds.h"
#include "apiofs.h"
#include "apigui.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"

#include "nds_comm.h"
#include "apigfx.h"
#include "nat.h"

#include "applog.h"
#include "apigfxex.h"
#include "davinciapi.h"
#include "natrputil.h"
#include "memcfg.h"


#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_STILLPLN_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#ifdef DECODE_IFRAME_MACROBLOCK_ALIGNED_EVEN
   #ifndef EPGE_MACROBLOCK_ALIGNMENT_EVEN_VALUE
      #define EPGE_MACROBLOCK_ALIGNMENT_EVEN_VALUE  16
   #endif
   #define FOUR_BITS   4
   #define EIGHT_BITS  8
   #define LOWER_NIBBLE_MASK (0x0F)
   #define UPPER_NIBBLE_MASK (0xF0)
#endif
static
jobject		callbackObj			=	0;

static NAT_METHOD  callbackMeth = NULLVAL;

static
UBYTE		*iframeData			=	NULL;

static
ULONG		iframeDataLen		=	0;

static
UBYTE		spEvent				=	1;

static BOOLEAN installIFrameData(UBYTE *data, ULONG len);
static void dispatch(int n);

static NatEnv *gEnv = NULL;
static BOOLEAN installIFrameData( UBYTE *data, ULONG len )
{
    BOOLEAN  rc = FALSE;
    BOOLEAN  is_iframe_dimension_aligned = TRUE; 
#ifdef DECODE_IFRAME_MACROBLOCK_ALIGNED_EVEN
    ULONG horizontal = 0;
    ULONG vertical = 0;
    ULONG aligned_macroblock_bit = EPGE_MACROBLOCK_ALIGNMENT_EVEN_VALUE;
#endif

    EPGE_ENTRY_DBG(("installIFrameData"));

	if ( iframeData != NULL )
	{
		APIFree( iframeData );
		iframeData = NULL;
		iframeDataLen = 0;
	}

    if ( data == NULL || len <= 4)
    {
        return TRUE;
    }

#ifdef DECODE_IFRAME_MACROBLOCK_ALIGNED_EVEN
    /*
    Document referred:-http://dvd.sourceforge.net/dvdinfo/mpeghdrs.html (MPEG Headers Quick Reference)
    If horizontal or vertical dimension of iframe is not even byte alligned,
    It shouldn't be send to iframe deocder as Driver cannot handle it
    */
    if(data[3] == 0xB3)
    {
        EPGE_DBG(("installIFrameData:It is sequence header as fourth byte of data is 0xB3"));
        /*
        horizontal dimenson of iframe = fifth byte and first nibble of sixth byte
        vertical dimension of iframe = second nibble of sixth byte and seventh byte
        */
        horizontal = (data[4] << FOUR_BITS ) | ((data[5] & UPPER_NIBBLE_MASK) >> FOUR_BITS);
        vertical = ((data[5]& LOWER_NIBBLE_MASK)<< EIGHT_BITS ) | data[6] ;
        EPGE_DBG(("installIFrameData horizontal = %d vertical = %d and EPGE_MACROBLOCK_ALIGNMENT_EVEN_VALUE =%d",
            horizontal,vertical,EPGE_MACROBLOCK_ALIGNMENT_EVEN_VALUE));  
        /*If horizontal or vertical size is not specified byte alligned, dont call iframe decoder start*/
        if ((horizontal % aligned_macroblock_bit !=0) && (vertical % aligned_macroblock_bit != 0))
        {
            EPGE_DBG(("not calling iframe decoder start as horizontal or vertical size is not %d byte aligned",aligned_macroblock_bit));
            is_iframe_dimension_aligned = FALSE;
            rc = TRUE;
        }
    }
#endif

    if (is_iframe_dimension_aligned)
    {
        if((data[len-4] == 0x00) && (data[len-3] == 0x00)&& (data[len-2] == 0x01) && (data[len-1] == 0xB7))
        {
            iframeData = APIMalloc( (size_t)len );
            if (iframeData != NULL)
            {
                memcpy( iframeData, data, (int)len );
                iframeDataLen = len;
                rc = TRUE;
            }
        }
        else /* Add the missing mpeg end code "00 00 01 b7".Its assumed that last four bytes of data are valid (ULive00798386) */
        {
            UBYTE *pEndCode = 0;
            iframeData = APIMalloc( ( size_t)(len+4) );
            if ( iframeData != NULL )
            {
                iframeDataLen = len+4;
                memcpy( iframeData, data, (int)len );
                pEndCode = (iframeData +len);
                *pEndCode++ = 0x00;
                *pEndCode++ = 0x00;
                *pEndCode++ = 0x01;
                *pEndCode++ = 0xB7;
                rc = TRUE;
            }
        }
    }
    EPGE_EXIT_DBG(("installIFrameData"));

	return rc;
}

static void dispatch(int n)
{
    if ( callbackMeth != NULLVAL )
	{
        CALL_VOID_METHOD_NPARAMS(gEnv, callbackMeth, callbackObj, 0,1, n) ;
		installIFrameData( NULL, 0 );
	}
}


/* DrawPictStatusHandler: This function is called from APP TASK when it receives event EV_DRAW_STILL_PICT_STATUS */
STATUS DrawPictStatusHandler(ULONG event, void *payload)
{
    PL_DRAW_STILL_PICT_STATUS *pl = (PL_DRAW_STILL_PICT_STATUS*)payload;
    STATUS status = 0;

    EPGE_ENTRY_DBG(("DrawPictStatusHandler"));

    if( (NULL != pl) && (pl->event_qualifier == spEvent))
    {
        switch((int)pl->status)
        {
            case ERR_DAVINCI_OK:
                status = 0;
                break;
            case ERR_DAVINCI_BADPARAM:
                status = 1;
                break;
            case ERR_DAVINCI_NOT_SUPPORTED:
                 status = 2;
                break;
            case ERR_DAVINCI_FAILED:
                 status = 3;
                break;
            default:
                status = 3;
                break;
        }
        dispatch(status);
    }
    EPGE_EXIT_DBG(("DrawPictStatusHandler"));
    return OK;
}

NATEXPORT void NATCALL Java_com_nds_core_StillPlane_setCallback( NatEnv *env , jclass thisClass, jobject callbackObject )
{
    i16 firstMethodIndx = 0;
	NAT_CLASSREF clsp = NAT_GET_OBJCLASSREF(env, callbackObject);
	if(clsp != NULLVAL)
	{
		gEnv = env;
		callbackObj	  =	callbackObject;
#ifndef FEATURE_STANDARD_JNI
	    firstMethodIndx = clsp->first_method_index;
#endif
		callbackMeth = NAT_GET_METHOD(env, clsp, firstMethodIndx, "event", "(I)V");
	}
	else
	{
		EPGE_DBG(("Java_com_nds_core_StillPlane_setCallback: Failed to set the call back"));
	}
}

NATEXPORT void NATCALL Java_com_nds_core_StillPlane_background( NatEnv *env , jclass thisClass, jint jrgba )
{
	OSDRGBCOLOUR	rgb;
	OSDYUVCOLOUR	yuv;

	EPGE_ENTRY_DBG(("StillPlane_background"));

	rgb.r	=	(UBYTE)(((ULONG)jrgba)>>16) & 255;
	rgb.g	=	(UBYTE)(((ULONG)jrgba)>>8) & 255;
	rgb.b	=	(UBYTE)(((ULONG)jrgba)) & 255;
	APIRgb2Yuv(&rgb, &yuv);
	yuv.transp = (UBYTE)(((ULONG)jrgba)>>24);
	APISetBackground( &yuv );

	EPGE_EXIT_DBG(("StillPlane_background"));
}

NATEXPORT void NATCALL Java_com_nds_core_StillPlane_changeState( NatEnv *env , jclass thisClass, jboolean jenable )
{
	EPGE_ENTRY_DBG(("StillPlane_changeState"));
	EPGE_DBG(("StillPlane_changeState -> %s", (jenable == 0)? "Disable" : "Enable"));
	APIEnableStillPlane( ( jenable==0) ? FALSE :TRUE );
	EPGE_EXIT_DBG(("StillPlane_changeState"));
}

NATEXPORT void NATCALL Java_com_nds_core_StillPlane_clear( NatEnv *env , jclass thisClass, jint jrgba, jint jx, jint jy, jint jw, jint jh )
{
	OSDRGBCOLOUR	rgb;
	OSDYUVCOLOUR	yuv;

	EPGE_ENTRY_DBG(("StillPlane_clear"));

	rgb.r	=	(UBYTE)(((ULONG)jrgba)>>16) & 255;
	rgb.g	=	(UBYTE)(((ULONG)jrgba)>>8) & 255;
	rgb.b	=	(UBYTE)(((ULONG)jrgba)) & 255;
	APIRgb2Yuv(&rgb, &yuv);
	yuv.transp = (UBYTE)(((ULONG)jrgba)>>24);
	APIClearStillPlane((USHORT)jx, (USHORT)jy, (USHORT)jw, (USHORT)jh, &yuv );

	EPGE_EXIT_DBG(("StillPlane_clear"));
}


NATEXPORT jboolean NATCALL Java_com_nds_core_StillPlane_draw___3BII(NatEnv *env , jclass thisClass, jbyteArray jdata, jint jx, jint jy )
{
    STATUS status = ERROR;
    jboolean rc = (jboolean)0;
    UBYTE       *i_frame;
    ULONG       num_bytes;

    EPGE_ENTRY_DBG(("StillPlane_draw___3BII"));

    if ( jdata == (jbyteArray)0 )
    {
        EPGE_ERROR_DBG(("StillPlane_draw___3BII -> Input pointer NULL !"));
        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER, " Input pointer NULL ", 0);
    } 
    else 
    {
        i_frame         =   (UBYTE *)NAT_GET_BYTEARRAY_ELEMENTS( env, jdata );
	 if(i_frame != NULL)
    {
	        num_bytes       =   (ULONG)NAT_GET_ARRAY_LEN( env, jdata );
        if ( installIFrameData( i_frame, num_bytes ) == TRUE )
        {
            spEvent++;
            if ( spEvent == 100 )
            {
                spEvent = 1;
            }

            status = APIDrawDataToStillPlaneAndCache(iframeData, iframeDataLen, (USHORT)jx, (USHORT)jy, (UBYTE)spEvent, -1);

            if ( status == OK )
            {
                rc = (jboolean)1;
            }
	        } else {
	            EPGE_ERROR_DBG(("StillPlane_draw___3BII -> installIFrameData failed with No memory !"));
	            NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_OUTOFMEMORY, " nstallIFrameData failed with NO memory !", 0);

	        }
	        NAT_RELEASE_BYTEARRAY_ELEMENTS(env, jdata, i_frame);
        }
	 else
	 {
	 	EPGE_DBG(("NAT_GET_BYTEARRAY_ELEMENTS returned NULL"));
        }
    }

    EPGE_DBG(("StillPlane_draw___3BII -> status = %d", status));
    EPGE_EXIT_DBG(("StillPlane_draw___3BII"));

    return rc;
}

NATEXPORT jboolean NATCALL Java_com_nds_core_StillPlane_draw__IBIII(NatEnv *env , jclass thisClass,jint jResourcePoolID, jbyte jResourceSchemaID, jint jResourceID, jint jx,jint jy)
{
    STATUS status = ERROR;
    jboolean rc = (jboolean)0;
    ULONG resource_size       = 0;
    UBYTE *resource_data      = NULL;
    RESOURCE_PARAMS resourceParams = {0};
    IMAGE_RESOURCE_DATA imageData = {0};

    EPGE_ENTRY_DBG(("StillPlane_draw__BIII"));

    resourceParams.resourcePoolID = (ULONG)jResourcePoolID;
    resourceParams.resourceSchemaID = (UBYTE)jResourceSchemaID;
    resourceParams.resourceID = (ULONG)jResourceID;
    NATRPUTIL_natReadImageResourceData(&resourceParams , &imageData);
    resource_size = imageData.size;
    resource_data = imageData.data;

    if ( resource_data == (UBYTE *)NULL )
    {
        EPGE_ERROR_DBG(("StillPlane_draw__BIII -> Input resource NULL !"));
        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER, "Input resource NULL ", 0);
    }
    else
    {
        spEvent++;
        if ( spEvent == 100 )
        {
            spEvent = 1;
        }
        /* Check for valid mpeg end code "00 00 01 b7" and add it if not present. (ULive00798386) */
        if((resource_data[resource_size-4] == 0x00) && (resource_data[resource_size-3] == 0x00) && (resource_data[resource_size-2] == 0x01) && (resource_data[resource_size-1] == 0xB7) )
        {
            status = APIDrawDataToStillPlaneAndCache(resource_data, resource_size, (USHORT)jx, (USHORT)jy, (UBYTE)spEvent, (ULONG)jResourceID);
        }
        else
        {
            installIFrameData( resource_data, resource_size);
            status = APIDrawDataToStillPlaneAndCache(iframeData, iframeDataLen, (USHORT)jx, (USHORT)jy, (UBYTE)spEvent, (ULONG)jResourceID);
        }
        if ( status == OK )
        {
            rc = (jboolean)1;
        }
    }

    EPGE_DBG(("StillPlane_draw__BIII -> status = %d", status));

    EPGE_EXIT_DBG(("StillPlane_draw__BIII"));

    return rc;
}

NATEXPORT jboolean NATCALL Java_com_nds_core_StillPlane_draw__Lcom_nds_core_CoreFile_2II(NatEnv *env , jclass thisClass, jobject corefile, jint jx, jint jy)
{
    STATUS status = ERROR;
    jboolean rc = (jboolean)0;
    UBYTE       *i_frame;
    ULONG       num_bytes;

    EPGE_ENTRY_DBG(("StillPlane_draw__Lcom_nds_core_CoreFile_2II"));

    coreFileGetData(corefile, &i_frame, &num_bytes);

    if ( i_frame == 0 )
    {
        EPGE_ERROR_DBG(("StillPlane_draw__Lcom_nds_core_CoreFile_2II -> Input iframe NULL !"));
        NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_NULLPOINTER, "Input iframe is NULL", 0);
    } else if ( num_bytes == 0 ) {
             EPGE_ERROR_DBG(("StillPlane_draw__Lcom_nds_core_CoreFile_2II -> Input iframe contents are NULL !"));
	       NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_ARRAYINDEXOUTOFBOUND, "Input iframe contents are NULL !", 0);
    }
    else
    {
        if ( installIFrameData( i_frame, num_bytes ) == TRUE )
        {
            spEvent++;
            if ( spEvent == 100 )
            {
                spEvent = 1;
            }

            status = APIDrawDataToStillPlaneAndCache(iframeData, iframeDataLen, (USHORT)jx, (USHORT)jy, (UBYTE)spEvent, -1);

            if ( status == OK )
            {
                rc = (jboolean)1;
            }
        }
        else
        {
           EPGE_ERROR_DBG(("StillPlane_draw__Lcom_nds_core_CoreFile_2II -> installIFrameData failed with NO memory !"));
               NAT_SIGNAL_EXCEPTION(env, NAT_EXCEPTION_OUTOFMEMORY, " installIFrameData failed with NO memory !", 0);
        }
    }

    EPGE_DBG(("StillPlane_draw__Lcom_nds_core_CoreFile_2II -> status = %d", status));
    EPGE_EXIT_DBG(("StillPlane_draw__Lcom_nds_core_CoreFile_2II"));

    return rc;
}

void com_nds_core_stillplane_shutdown( void )
{
    installIFrameData( NULL, 0 );
    callbackMeth = NULL;
}

