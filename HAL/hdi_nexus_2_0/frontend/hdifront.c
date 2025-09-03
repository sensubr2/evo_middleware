/*******************************************************************************
*
* Copyright (c) Cisco Systems Inc. 2016
*
* P R O P R I E T A R Y  &  C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with any other
* associated intellectual property rights are vested in Cisco Systems and may
* not be used except in accordance with the terms of the license that you have
* entered into with Cisco Systems Inc.. Use of this material without an express
* license from Cisco Systems Inc. shall be an infringement of copyright and any
* other intellectual property rights that may be incorporated with this material.
*
********************************************************************************
*
* Project Name     : Android
* Task/Module Name :
* File Name        : hdidrive.c
* Author           : ayappanc (aychella@cisco.com)
* Description      : nexus driver init
*
********************************************************************************/
#include "type.h"
#include "hditype.h"
#include "hdifront.h"
#include "hdishim_demux.h"
#include "nexus_cfg_2.h"
#include "diagout.h"

BDBG_MODULE(hdifront);

#ifdef _DEBUG
#define DBG_MSG_FRONTEND(X)         //NEXUS_SHIM_MSG(X)
#define DBG_WRN_FRONTEND(X)         //NEXUS_SHIM_WRN(X)
#define DBG_ERR_FRONTEND(X)         NEXUS_SHIM_ERR(X)
#else
#define DBG_MSG_FRONTEND(X)
#define DBG_WRN_FRONTEND(X)
#define DBG_ERR_FRONTEND(X)
#endif //_DEBUG

HDI_STATUS FrontEnd_Sat_Init(int *num_sat_frontends);

HDI_STATUS FrontEnd_ReportCapabilitiesToCore(void)
{
    int                         loop,
                                max_no_of_fe;
    HDI_STATUS                  status = OK;
    FRONTEND_CAPABILITIES        *pstcapabilties_ex    = NULL;
    NEXUS_FRONTEND_CAPABILITIES *pst_nexus_fe       = NULL;

    do
    {
        if(0 >= (max_no_of_fe = get_caps_max_no_of_fe()))
        {
            DBG_ERR_FRONTEND((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "no front end available"));
            status = NOT_OK;
            break;
        }

        DBG_MSG_FRONTEND((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "max_no_of_fe %d", max_no_of_fe));

        if(NULL == (pstcapabilties_ex = shim_memory_alloc(max_no_of_fe * sizeof(FRONTEND_CAPABILITIES))))
        {
            DBG_ERR_FRONTEND((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "memory allocation failure"));
            status = NOT_OK;
            break;
        }
        memset(pstcapabilties_ex, 0, sizeof(FRONTEND_CAPABILITIES));

        for(loop= 0; loop < max_no_of_fe; ++loop)
        {
            pst_nexus_fe = get_caps_fe_capabilities_by_index(loop); //this cannot be NULL

            pstcapabilties_ex[loop].fe_types    = pst_nexus_fe->fe_types;
            pstcapabilties_ex[loop].device_no   = pst_nexus_fe->device_no;

            if(pst_nexus_fe->numOfCaps)
            {
                //pst_nexus_fe->numOfCaps shd be 1 always
                DBG_MSG_FRONTEND((COMP_ID, INS_LOCAL, SEVERITY_LOW_REPORT, "numOfCaps %d", pst_nexus_fe->numOfCaps));

                if(NULL == (pstcapabilties_ex[loop].pTunerCaps = shim_memory_alloc(pst_nexus_fe->numOfCaps * sizeof(RF_FE_CAPS))))
                {
                    DBG_ERR_FRONTEND((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "memory allocation failure"));
                    status = NOT_OK;
                    break;
                }
                memset(pstcapabilties_ex[loop].pTunerCaps, 0, (pst_nexus_fe->numOfCaps * sizeof(RF_FE_CAPS)));
                pstcapabilties_ex[loop].numOfCaps = pst_nexus_fe->numOfCaps;
                memcpy(pstcapabilties_ex[loop].pTunerCaps,
                            pst_nexus_fe->TunerCaps,
                            pst_nexus_fe->numOfCaps * sizeof(RF_FE_CAPS));
            }
            else
            {
                DBG_ERR_FRONTEND((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "No Fe capability, this shd not happen"));
                status = NOT_OK;
                break;
            }
        }

        if(OK != status)
        {
            DBG_ERR_FRONTEND((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "breaking loop, status %d", status));
            break;
        }

        DBG_ERR_FRONTEND((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "max_no_of_fe %d, pstcapabilties_ex 0x%X", max_no_of_fe, pstcapabilties_ex));

        if(OK != (status = CORESetRfFrontendCapabilities(max_no_of_fe, pstcapabilties_ex)))
        {
            DBG_ERR_FRONTEND((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "No Fe capability, this shd not happen"));
            break;
        }
    }while(0);

    //don't free this memory free, memory pointer is altered
    if(0 && pstcapabilties_ex)
    {
        for(loop= 0; loop < max_no_of_fe; ++loop)
        {
            if(pstcapabilties_ex[loop].pTunerCaps)
            {
                shim_memory_free(pstcapabilties_ex[loop].pTunerCaps);
            }
        }
        shim_memory_free(pstcapabilties_ex);
    }
    DBG_ERR_FRONTEND((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "exit, status %d", status));
    return status;
}

HDI_STATUS FrontEnd_Init(void)
{
    HDI_STATUS      status          = OK;
    unsigned int    iNumSatTuners   = 0,
                    iNumCabTuners    = 0;

    DBG_ERR_FRONTEND((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Enter"));

    if(OK != (status = FrontEnd_Sat_Init(&iNumSatTuners)))
    {
        DBG_ERR_FRONTEND((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "sat tuner init failed, status%d", status));
    }
    else if(OK != (status = FrontEnd_ReportCapabilitiesToCore()))
    {
        DBG_ERR_FRONTEND((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "sat tuner init failed, status%d", status));
    }
    DBG_ERR_FRONTEND((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "Exit - status %d", status));

    return status;
}

HDI_STATUS HDIGetRfSignalStrengthCapXt(RF_FRONT_ENDS front_end, DEVICE_NO device_no, RF_STRENGTH_CAPS *strength_caps_p)
{
    HDI_STATUS rc = OK;

    if(strength_caps_p == NULL)
    {
        DBG_ERR_FRONTEND((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "received NULL"));
        return PARAMETER_ERROR;
    }

    switch(front_end)
    {
        case SATELLITE:
        {
            rc = FE_Sat_GetRfSignalStrengthCapXt(device_no, strength_caps_p);
        }
        break;

        default:
            rc = PARAMETER_ERROR;
    }
    return rc;
}

HDI_STATUS HDIGetRfSignalStrengthXt(RF_FRONT_ENDS front_end, DEVICE_NO device_no, UBYTE *signal_strength_p)
{
    HDI_STATUS rc = OK;

    if(signal_strength_p == NULL)
    {
        DBG_ERR_FRONTEND((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR %d", PARAMETER_ERROR));
        return PARAMETER_ERROR;
    }

    switch (front_end)
    {
        case SATELLITE:
        {
            rc = FE_Sat_GetRfSignalStrengthXt(device_no, signal_strength_p);
        }
        break;

        default:
            rc = PARAMETER_ERROR;
    }
    return rc;
}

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
            rc = FE_Sat_GetSignalBERXt(device_no, error_count_p, count_window_p);
        }
        break;

        default:
            rc = PARAMETER_ERROR;
    }
    return rc;
}

HDI_STATUS HDIGetSignalBERXt(RF_FRONT_ENDS front_end, DEVICE_NO device_no, ULONG *error_count_p, ULONG *count_window_p)
{
    HDI_STATUS  rc;
    FEC_RATES   locked_fec_rate = FEC_NONE;

    rc = SHIM_HDIGetSignalBERXt(front_end, device_no, error_count_p, count_window_p, &locked_fec_rate);
    return rc;
}

HDI_STATUS HDIActivateRfFrontEndXt(XCONNECTION xconnection, RF_FRONT_ENDS front_end, DEVICE_NO device_no)
{
     HDI_STATUS rc = OK;

    if(xconnection == XCONNECTION_INVALID)
    {
        DBG_ERR_FRONTEND((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR %d", PARAMETER_ERROR));
        return PARAMETER_ERROR;
    }

    switch(front_end)
    {
        case SATELLITE:
        {
            rc = FE_Sat_ActivateRfFrontEndXt(xconnection, device_no);
        }
        break;

        default:
            rc = PARAMETER_ERROR;
    }
    return rc;
}

HDI_STATUS HDIDeactivateRfFrontEndXt(XCONNECTION xconnection, RF_FRONT_ENDS front_end, DEVICE_NO device_no)
{
     HDI_STATUS rc = OK;

    if (xconnection == XCONNECTION_INVALID)
    {
        DBG_ERR_FRONTEND((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR %d", PARAMETER_ERROR));
        return ( PARAMETER_ERROR );
    }

    switch(front_end)
    {
        case SATELLITE:
        {
            rc = FE_Sat_DeactivateRfFrontEndXt(xconnection, device_no);
        }
        break;

        default:
            rc = PARAMETER_ERROR;
    }
    return rc;
}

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
            rc = FE_Sat_SelectLnbPolarisationControlXt( device_no, mode );
         }
        break;

        default:
            rc = PARAMETER_ERROR;
    }
    return rc;
}

HDI_STATUS HDISetLnbPolarisationXt(RF_FRONT_ENDS front_end, DEVICE_NO device_no, POLARISATION signal_polarisation)
{
     HDI_STATUS rc = OK;

    if((signal_polarisation < VERTICAL) || (signal_polarisation > RHCP))
    {
        DBG_ERR_FRONTEND((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "mode %d, should betwn(%d to %d)"
                                                        , signal_polarisation
                                                        , VERTICAL
                                                        , RHCP));
        return PARAMETER_ERROR;
    }

    switch ( front_end )
    {
        case SATELLITE:
        {
            rc = FE_Sat_SetLnbPolarisationXt(device_no, signal_polarisation);
        }
        break;

        default:
            rc = PARAMETER_ERROR;
    }
    return rc;
}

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
            rc = FE_Sat_ActivateLnb22KHzToneXt( device_no, state );
        }
        break;

        default:
            rc = PARAMETER_ERROR;
    }

    return rc;
}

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

HDI_STATUS HDIGetRfCNRXt(RF_FRONT_ENDS front_end, DEVICE_NO device_no, UBYTE* cnr_p)
{
    HDI_STATUS  rc      = OK;
    USHORT      tmp_cnr = 0;
    RF_CNR_CAPS cnr_caps;

    if(cnr_p == NULL)
    {
        DBG_ERR_FRONTEND((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR %d", PARAMETER_ERROR));
        return PARAMETER_ERROR;
    }
    memset(&cnr_caps, 0, sizeof(RF_CNR_CAPS));

    switch(front_end)
    {
        case SATELLITE:
        {
            rc = FE_Sat_GetRfCNRXtEx(device_no, &tmp_cnr);
            rc = FE_Sat_GetRfCNRCapabilityXt(device_no, &cnr_caps);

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
            rc = FE_Sat_GetRfCNRCapabilityXt(device_no, cnr_caps_p);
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

    if(cnr_p == NULL)
    {
        DBG_ERR_FRONTEND((COMP_ID, INS_LOCAL, SEVERITY_FATAL, "PARAMETER_ERROR %d", PARAMETER_ERROR));
        return PARAMETER_ERROR;
    }

    switch(front_end)
    {
        case SATELLITE:
        {
            rc = FE_Sat_GetRfCNRXtEx(device_no, cnr_p);
        }
        break;

        default:
            rc = PARAMETER_ERROR;
    }
    return rc;
}

void* FE_SAT_Get_Inputband_Handle(ULONG uInputBand)
{
    return SAT_Get_Inputband_Handle(uInputBand);
}

