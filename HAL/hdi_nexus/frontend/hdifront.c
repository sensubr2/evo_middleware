#include "type.h"
#include "hditype.h"
#include "hdifront.h"

#include "bstd.h"
#include "bkni.h"
#include "bdbg.h"
#include "bspcfg.h"

#include "hdifront_impl.h"
#include "diagout.h"
#include "nexus_cfg.h"

BDBG_MODULE(hdifront);

typedef struct
{
	ULONG ulNumSatTuners;
	ULONG ulNumTerrTuners;
	ULONG ulNumCableTuners;
} BCMFRONT_Context;

#ifdef _DEBUG
#define DBG_MSG_FRONTEND(X)			NEXUS_SHIM_MSG(X)
#define DBG_WRN_FRONTEND(X) 		NEXUS_SHIM_WRN(X)
#define DBG_ERR_FRONTEND(X) 		NEXUS_SHIM_ERR(X)
#else
#define DBG_MSG_FRONTEND(X)
#define DBG_WRN_FRONTEND(X)
#define DBG_ERR_FRONTEND(X)
#endif //_DEBUG

static BCMFRONT_Context gFrontContext;
/****************************************************************************
    Initialize all of the frontend devices
****************************************************************************/
HDI_STATUS FRONT_Init(void)
{
	HDI_STATUS  rc	            = OK;
	int         iNumSatTuners   = 0,
	            iNumCabTuners	= 0;

	BKNI_Memset(&gFrontContext, 0, sizeof(gFrontContext));

    if(BSPCFG_NUM_SATTUNERS)
    {
	    rc = BCMFRONT_Sat_Init(&iNumSatTuners);
    }

    if(BSPCFG_NUM_CABLETUNERS)
    {
        rc = BCMFRONT_Cable_Init(&iNumCabTuners);
    }

	if(rc != OK)
	{
		DBG_ERR_FRONTEND((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "rc %d", rc));
	    return rc;
	}

	gFrontContext.ulNumSatTuners    = iNumSatTuners;
    gFrontContext.ulNumCableTuners  = iNumCabTuners;

	/* Set numbers of supported front end devices to the NDS Core */
	CORESetRfFrontEndsXt((DEVICE_NO)gFrontContext.ulNumSatTuners,
    		             (DEVICE_NO)gFrontContext.ulNumCableTuners,
                         (DEVICE_NO)gFrontContext.ulNumTerrTuners,
                        0,
                        0 );	/* reserved_1 and reserved_2 */

	if(gFrontContext.ulNumSatTuners != 0)
	{
		if((rc = BCMFRONT_Sat_FrontEndReport()) != OK)
		{
			DBG_ERR_FRONTEND((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "BCMFRONT_Sat_FrontEndReport returned %d", rc));
		}
	}

	if(gFrontContext.ulNumCableTuners != 0)
	{
		if((rc = BCMFRONT_Qam_FrontEndReport()) != OK)
		{
			DBG_ERR_FRONTEND((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "BCMFRONT_Qam_FrontEndReport returned %d", rc));
		}
	}
	return rc;
}	/* end of HDIFrontEndInit() */

HDI_STATUS HDIGetRfSignalStrengthCapXt(RF_FRONT_ENDS front_end, DEVICE_NO device_no, RF_STRENGTH_CAPS *strength_caps_p)
{
	HDI_STATUS rc = OK;

	if (strength_caps_p == NULL)
	{
		return PARAMETER_ERROR;
	}

	switch (front_end)
	{
		case SATELLITE:
		{
			rc = BCMFRONT_Sat_GetRfSignalStrengthCapXt(device_no, strength_caps_p);
		}
			break;

		default:
			rc = PARAMETER_ERROR;
	}

	return rc;
}
/****************************************************************************
    Return the RF signal strength, normalized to 0-255
****************************************************************************/
HDI_STATUS HDIGetRfSignalStrengthXt(RF_FRONT_ENDS front_end, DEVICE_NO device_no, UBYTE *signal_strength_p)
{
		HDI_STATUS rc = OK;

	if (signal_strength_p == NULL)
	{
                DBG_ERR_FRONTEND((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR %d", PARAMETER_ERROR));
		return PARAMETER_ERROR;
	}

	switch (front_end)
	{
		case SATELLITE:
		{
			rc = BCMFRONT_Sat_GetRfSignalStrengthXt(device_no, signal_strength_p);
		}
			break;

		default:
			rc = PARAMETER_ERROR;
	}

	return rc;
}

/****************************************************************************
    Return the BERT signal strength
****************************************************************************/
HDI_STATUS SHIM_HDIGetSignalBERXt(RF_FRONT_ENDS front_end, DEVICE_NO device_no, ULONG *error_count_p, ULONG *count_window_p, FEC_RATES *locked_fec_rate)
{
	HDI_STATUS rc;

	if ((error_count_p == NULL) || (count_window_p == NULL) || (locked_fec_rate == NULL))
	{
                DBG_ERR_FRONTEND((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR %d", PARAMETER_ERROR));
		return PARAMETER_ERROR;
	}

	switch(front_end)
	{
		case SATELLITE:
		{
			rc = BCMFRONT_Sat_GetSignalBERXt(device_no, error_count_p, count_window_p);
		}
			break;

		default:
			rc = PARAMETER_ERROR;
	}

	return rc;
}

HDI_STATUS HDIGetSignalBERXt(RF_FRONT_ENDS front_end, DEVICE_NO device_no, ULONG *error_count_p, ULONG *count_window_p)
{
	HDI_STATUS rc;
	FEC_RATES locked_fec_rate = FEC_NONE;

	rc = SHIM_HDIGetSignalBERXt(front_end, device_no, error_count_p, count_window_p, &locked_fec_rate);
	return rc;
}

/****************************************************************************
    Activate an RF frontend
****************************************************************************/
HDI_STATUS HDIActivateRfFrontEndXt(XCONNECTION xconnection, RF_FRONT_ENDS front_end, DEVICE_NO device_no)
{
 	HDI_STATUS rc = OK;

	if ( xconnection == XCONNECTION_INVALID )
	{
		DBG_ERR_FRONTEND((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR %d", PARAMETER_ERROR));
		return ( PARAMETER_ERROR );
	}

	switch(front_end)
	{
    	case SATELLITE:
		{
			rc = BCMFRONT_Sat_ActivateRfFrontEndXt(xconnection, device_no);
    	}
        break;

    	case CABLE:
		{
			rc = BCMFRONT_Cable_ActivateRfFrontEndXt(xconnection, device_no);
    	}
        break;

		default:
        	rc = PARAMETER_ERROR;
	}

	return rc;
}

/****************************************************************************
    Deactivate an RF frontend
****************************************************************************/
HDI_STATUS HDIDeactivateRfFrontEndXt(XCONNECTION xconnection, RF_FRONT_ENDS front_end, DEVICE_NO device_no)
{
 	HDI_STATUS rc = OK;

	if (xconnection == XCONNECTION_INVALID)
	{
		DBG_ERR_FRONTEND((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR %d", PARAMETER_ERROR));
		return ( PARAMETER_ERROR );
	}

	switch ( front_end )
	{
    	case SATELLITE:
		{
			rc = BCMFRONT_Sat_DeactivateRfFrontEndXt(xconnection, device_no);
    	}
    		break;

		default:
        	rc = PARAMETER_ERROR;
	}

	return rc;
}

/****************************************************************************
    Select the method for controlling LNB polarization
****************************************************************************/
HDI_STATUS HDISelectLnbPolarisationControlXt( RF_FRONT_ENDS front_end, DEVICE_NO device_no, POLARISATION_MODES mode )
{
 	HDI_STATUS rc = OK;

	if( ( mode < VOLTAGE_MODE ) || ( mode > NO_POLARISATION_CONTROL ) )
	{
		DBG_ERR_FRONTEND((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "mode %d, should betwn(%d to %d)"
														, mode
														, VOLTAGE_MODE
														, NO_POLARISATION_CONTROL ));
		return (PARAMETER_ERROR);
	}

	switch ( front_end )
	{
    	case SATELLITE:
		{
			rc = BCMFRONT_Sat_SelectLnbPolarisationControlXt( device_no, mode );
 		}
    		break;

		default:
        	rc = PARAMETER_ERROR;
	}

	return rc;
}

/****************************************************************************
    Set the LNB polarization
****************************************************************************/
HDI_STATUS HDISetLnbPolarisationXt(RF_FRONT_ENDS front_end, DEVICE_NO device_no, POLARISATION signal_polarisation)
{
 	HDI_STATUS rc = OK;

	if( ( signal_polarisation < VERTICAL ) || ( signal_polarisation > RHCP ) )
	{
		DBG_ERR_FRONTEND((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "mode %d, should betwn(%d to %d)"
														, signal_polarisation
														, VERTICAL
														, RHCP ));
		return ( PARAMETER_ERROR );
	}

	switch ( front_end )
	{
    	case SATELLITE:
		{
			rc = BCMFRONT_Sat_SetLnbPolarisationXt(device_no, signal_polarisation);
 		}
		break;

		default:
        	rc = PARAMETER_ERROR;
	}

	return rc;
}

/****************************************************************************
    Activate the 22KHz tone
****************************************************************************/
HDI_STATUS HDIActivateLnb22KHzToneXt(RF_FRONT_ENDS front_end, DEVICE_NO device_no, BOOLEAN state)
{
 	HDI_STATUS rc = OK;

	if( ( state != TRUE ) && ( state != FALSE ) )
	{
		DBG_ERR_FRONTEND((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR %d", PARAMETER_ERROR));
		return ( PARAMETER_ERROR );
	}

	switch ( front_end )
	{
    	case SATELLITE:
		{
			rc = BCMFRONT_Sat_ActivateLnb22KHzToneXt( device_no, state );
    	}
    	break;

		default:
        	rc = PARAMETER_ERROR;
	}

	return rc;
}

/****************************************************************************
    Tune the frontend
****************************************************************************/
HDI_STATUS HDIRequestDigitalLockXt(DEVICE_NO device_no, DIGITAL_TUNE_REQUEST *request_p)
{
	HDI_STATUS rc;

	DBG_MSG_FRONTEND((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "device_no=%ld", device_no));

	/* Not supporting this right now */
	return (HARDWARE_RESTRICTION);

	if (request_p == NULL)
	{
		DBG_ERR_FRONTEND((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR %d", PARAMETER_ERROR));
		return (PARAMETER_ERROR);
	}

	switch (request_p->mode)
	{
		case DVB_TERRESTRIAL:
			break;
		case ATSC_TERRESTRIAL:
			break;
		default:
	        DBG_ERR_FRONTEND((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "unrecognized mode %d", request_p->mode));
	        rc = PARAMETER_ERROR;
		break;
	}
	return rc;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS HDIGetRfCNRXt(RF_FRONT_ENDS front_end, DEVICE_NO device_no, UBYTE* cnr_p)
{
	HDI_STATUS rc;
	USHORT tmp_cnr = 0;
	RF_CNR_CAPS cnr_caps;

	if (cnr_p == NULL)
	{
                DBG_ERR_FRONTEND((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR %d", PARAMETER_ERROR));
		return PARAMETER_ERROR;
	}

	BKNI_Memset(&cnr_caps, 0, sizeof(cnr_caps));

	switch(front_end)
	{
		case SATELLITE:
		{
			rc = BCMFRONT_Sat_GetRfCNRXtEx(device_no, &tmp_cnr);
			rc = BCMFRONT_Sat_GetRfCNRCapabilityXt(device_no, &cnr_caps);

            *cnr_p = (UBYTE) (((tmp_cnr - cnr_caps.cnr_min) * 255) / (cnr_caps.cnr_max - cnr_caps.cnr_min));
		}
			break;

		default:
			rc = PARAMETER_ERROR;
	}

	return rc;
}

HDI_STATUS HDIGetRfCNRCapabilityXt(RF_FRONT_ENDS front_end, DEVICE_NO device_no, RF_CNR_CAPS *cnr_caps_p)
{
	HDI_STATUS rc;

	if (cnr_caps_p == NULL)
	{
                DBG_ERR_FRONTEND((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR %d", PARAMETER_ERROR));
		return PARAMETER_ERROR;
	}

	switch(front_end)
	{
		case SATELLITE:
		{
			rc = BCMFRONT_Sat_GetRfCNRCapabilityXt(device_no, cnr_caps_p);
		}
			break;

		default:
			rc = PARAMETER_ERROR;
	}

	return rc;
}

HDI_STATUS HDIGetRfCNRXtEx(RF_FRONT_ENDS front_end, DEVICE_NO device_no, USHORT* cnr_p)
{
	HDI_STATUS rc;

	if (cnr_p == NULL)
	{
                DBG_ERR_FRONTEND((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR %d", PARAMETER_ERROR));
		return PARAMETER_ERROR;
	}

	switch(front_end)
	{
		case SATELLITE:
		{
			rc = BCMFRONT_Sat_GetRfCNRXtEx(device_no, cnr_p);
		}
			break;

		default:
			rc = PARAMETER_ERROR;
	}

	return rc;
}

void* GetFrontendHandleForAssociatedInputband(ULONG uInputBand)
{
    if(BSPCFG_NUM_SATTUNERS)
    {
        return GetSatFrontendHandleForAssociatedInputband(uInputBand);
    }
    else if(BSPCFG_NUM_CABLETUNERS)
    {
        return GetQamFrontendHandleForAssociatedInputband(uInputBand);
    }
}

