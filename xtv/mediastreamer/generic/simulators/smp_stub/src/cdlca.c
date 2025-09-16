/* 
   Copyright (c) NDS Limited 2005 
   P R O P R I E T A R Y  & C O N F I D E N T I A L 
   The copyright of this code and related documentation together with 
   any other associated intellectual property rights are vested in 
   NDS Limited and may not be used except in accordance with the terms 
   of the licence that you have entered into with NDS Limited. 
   Use of this material without an express licence from NDS Limited 
   shall be an infringement of copyright and any other intellectual 
   property rights that may be incorporated with this material. 
*/

/**
 * 
 * @file   cdlca.c
 * @author Ariel Zentner
 * @date   Mon Feb  5 21:16:52 2007
 * 
 * @brief  implementation of cdlca.h
 * 
 * 
 */

#include <stdlib.h>
#include <stdio.h>
#include "ndstypes.h"
#include "n3t008.h"
#include "xcon.h"
#include "cdlca.h"

/* variables */
static CDLCA_STATUS_UPDATE callback_func;

/* private functions declarations */
static int SetVerifierComponents(uint32_t 	  xcon,
				 STREAM_OPERATION stream_op, 
				 STREAM_ACTION 	  action);


/* public function implementations */
int CDLCA_Init(CDLCA_STATUS_UPDATE p_callback)
{
    unsigned long verif_ver;
    int res;
    extern void InitN3t008(void);

    if (p_callback == NULL)
    {
	printf("CDLCA_Init: NULL callback function supplied\n");
	return -1;
    }
    
    /* initialize n3t008 stub */
    InitN3t008();

    /* initialize the Verifier library */
    res = X_InitVerifier (999, &verif_ver);   
    if (res != 0)
    {
	printf ("CDLCA_Init: failed to initialize verifier, res = %d\n", res);
	return -1;
    }
    printf ("CDLCA_Init: initialized verifier version %lu\n", verif_ver);
    
    CDI_Init(); /* call all the N3282 funcs */
    
    /* run verifier */
    res = X_RunVerifier();
    if (res != 0)
    {
	printf ("CDLCA_Init: failed to run verifier, res = %d\n", res);
	return -1;
    }
    printf("CDLCA_Init: Verifier running\n");

    printf("CDLCA_Init: registering function %p\n", p_callback);
    callback_func = p_callback;

    return 0;
}

int CDLCA_AddComponents(uint32_t xcon, STREAM_OPERATION stream_op)
{
    printf("CDLCA_AddComponents: xcon = %u\n",  xcon);
    return SetVerifierComponents(xcon, stream_op, NDS_ADD);
}

int CDLCA_UpdateComponents(uint32_t xcon, STREAM_OPERATION stream_op)
{
    printf("CDLCA_UpdateComponents: xcon = %u\n",  xcon);
    return SetVerifierComponents(xcon, stream_op, NDS_UPDATE);
}


int CDLCA_RemoveAllComponents(uint32_t xcon, STREAM_OPERATION stream_op)
{
    printf("CDLCA_RemoveAllComponents: xcon = %u\n",  xcon);
    return SetVerifierComponents(xcon, stream_op, NDS_REMOVE_ALL);
}


/* private function implementations */
static int SetVerifierComponents(uint32_t 	  xcon,
				 STREAM_OPERATION operation, 
				 STREAM_ACTION 	  action)
{
    const TEST_PMT_DATA *p_pmt = XCON_GetPmt(xcon);

    X_APP_ID		app;
    X_SERVICE_REF	serviceRef;
    X_ES_DESCRIPTOR	esDescriptor;
    NDS_STATUS          nds_stat;

#if 0 /* when CDLCA_GetType is implemented, should revert to this code,
	    and remove the stream_op param */
    STREAM_OPERATION    operation;

    switch(xcon_type)
    {
	case E_XCON_TYPE_LOCAL_PLAYBACK:
	    operation = OP_PLAY_BACK;
	    break;
	    
	case E_XCON_TYPE_LOCAL_LIVE:
	    operation = OP_PLAY_LIVE;
	    break;
	    
	case E_XCON_TYPE_LOCAL_RECORD:
	    operation = OP_RECORD;
	    break;
	    
	default:
	    printf("SetVerifierComponents: xcon %d of type %d does not"
		   " support scrambled content\n", xcon, xcon_type);
	    break;
    }
#endif
    /* app: arbitrary */
    app.application_id 	= 0;
    app.provider_id 	= 0;

    /* serviceRef */
    serviceRef.service_id = 0;
    serviceRef.xponder_id = 0;
    serviceRef.network_id = 0;

    /* esDescriptor */
    esDescriptor.es_pid	= p_pmt->v_tpid;
    esDescriptor.ecm_pid = p_pmt->c_tpid;
    esDescriptor.es_private_data_len = 0;
    esDescriptor.es_private_data = 0;

    nds_stat = X_ServiceComponentInfo(xcon, /* xcon */
				      0 /*dataDestHandle*/,
				      app,
				      serviceRef,
				      1 /* stream_number (num of es streams) */,
				      0xC0000080, /* stream type */
				      operation, /* according to xcon_type */
				      NDS_REMOVE_ALL,
				      &esDescriptor);
	
    if (nds_stat != STATUS_OK)
    {
	printf("SetVerifierComponents: X_ServiceComponentInfo failed\n");
	return -1;
    }

    nds_stat = X_ServiceComponentInfo(xcon, /* xcon */
			       0 /*dataDestHandle*/,
			       app,
			       serviceRef,
			       1 /* stream_number (num of es streams) */,
			       0xC0000080, /* stream type */
			       operation, /* according to xcon_type */
			       action,
			       &esDescriptor);
    
    if (nds_stat != STATUS_OK)
    {
	printf("SetVerifierComponents: X_ServiceComponentInfo failed\n");
	return -1;
    }
    
    return 0;
}


void CDLCA_CwStatusUpdated(uint32_t xcon, 
			   int view_cw_valid, 
			   int rec_cw_valid)
{
    printf("CDLCA_CwStatusUpdated: xcon = %u, is_valid = %u\n",
	   xcon, view_cw_valid);
    
    if (callback_func != NULL)
    {
	callback_func(xcon, view_cw_valid, rec_cw_valid);
    }
}
