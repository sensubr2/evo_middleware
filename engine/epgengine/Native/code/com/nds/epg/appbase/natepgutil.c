/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  VMEngine                                            *
*  Task/Module Name    :  Native EPG Util Module                              *
*  File Name           :  natepgutil.c                                        *
*  Author              :  Senapathy T                                         *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EPG Util                     *
*                      :                                                      *
*                                                                             *
*******************************************************************************/

/* ANSI includes */
#include <string.h>

/*  System common headers  */
#include "type.h"
#include "device.h"

/* XTV includes */
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apimodem.h"

/* AppEngine specific headers */
#include "memcfg.h"
#include "appbase.h"

/* VMEngine specific headers */
#include "natdata.h"
#include "natepgutil.h"
#include "nat.h"

#ifdef FEATURE_IP_OIG_CLIENT
NATEXPORT jbyteArray NATCALL NATEPGUTIL_natGetFecmData( NatEnv* env, jclass thisClass, jobject jPurchaseInitStatus )
{
    JNI_PURCHASE_INIT_STATUS_OBJREF ptr_purchase_init_status = NULLVAL;
    JNI_FECM_DATA_OBJREF ptr_fecm_data = NULLVAL;
    jbyteArray jret_fecm = 0;
	jobject fecm_obj = (jobject)0;
	if (jPurchaseInitStatus != (jobject)0)
	{
		ptr_purchase_init_status = (JNI_PURCHASE_INIT_STATUS_OBJREF)NAT_GET_OBJREF(env, jPurchaseInitStatus);
		if (ptr_purchase_init_status != NULLVAL)
		{
			fecm_obj = NAT_GET_OBJECT(env, ptr_purchase_init_status, fecm, "Lcom/nds/core/oig/asset/FECM;");
			if(fecm_obj != (jobject)0)
			{
				ptr_fecm_data = (JNI_FECM_DATA_OBJREF)NAT_GET_OBJREF(env, fecm_obj);

				if (ptr_fecm_data != NULLVAL)
				{
					jret_fecm = NAT_GET_OBJECT(env, ptr_fecm_data, payLoad, "[B");

				}
			}
		}
    }
    return jret_fecm;

}
#endif /* FEATURE_IP_OIG_CLIENT */

NATEXPORT jint NATCALL NATEPGUTIL_natConvertMJDToUTC(NatEnv* env, jclass thisClass, jint mjdDate)
{
	return (jint)ENGAPIAppBaseConvertMJDToUTC((USHORT)mjdDate);
}


NATEXPORT jbyteArray NATCALL NATEPGUTIL_natGetShuffleIds( NatEnv* env, jclass thisClass, jint shuffle_id, jint length )
{
    jbyteArray jShuffIndxs = 0;
#ifdef FEATURE_QR_ENCODING
    USHORT itr = 0;
    USHORT sz = (USHORT)length;
    ULONG* indx_array = NULL;
    UBYTE* byte_indx_array = NULL;

    indx_array = (ULONG*)APIMalloc((sizeof(ULONG) * sz));
    byte_indx_array = (UBYTE*)APIMalloc((sizeof(UBYTE) * sz));

    if((indx_array != NULL) && (byte_indx_array != NULL))
    {
        if(OK == ENGAPIAppbaseGetShuffleIds((ULONG)shuffle_id, (ULONG)length, indx_array))
        {
            for(itr = 0; itr < sz; itr++)
            {
                byte_indx_array[itr] = indx_array[itr];
            }
            jShuffIndxs = JavaByteArrayFromCDataArray(env, byte_indx_array,sz);
        }
        APIFree(indx_array);
        APIFree(byte_indx_array);
    }
#endif /* FEATURE_QR_ENCODING */
    return jShuffIndxs;
}