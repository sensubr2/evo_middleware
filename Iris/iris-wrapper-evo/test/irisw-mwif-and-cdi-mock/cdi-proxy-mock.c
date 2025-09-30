/*****************************************************************************
*  Copyright (c) 2021  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Nam      : IRIS-IMPL
*  Task/Module Name : test
*  File Name        : safec-mock.c
*  Author           : Pravin Chenthilkumar
*  Originated       :
*  Description      : Provides MOCK/FAKE implementation for SafeC functions
*                     used inside IRIS-IMPL
*
******************************************************************************/

/* ========================================================================= */
/*                                INCLUDE FILES                              */
/* ========================================================================= */
#include "videodecoder.h"

#include "cdi_proxy.h"

#include "cdi-mock.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */


/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */
static IRIS_IMPL_PTS_t f_curr_display_pts;

/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */


/* ========================================================================= */
/*                      GLOBAL INTERFACE FUNCTIONS                           */
/* ========================================================================= */

/*============================================================================*/
int iCDIP_GetFDFromDevName (char *device_name, int *p_dev_fd)
{
    return 0;
}

/*============================================================================*/
int iCDIP_ioctl_wait (int h_device, int request, void *data)
{
    switch (request)
    {
        case VIDEO_DECODER_GET_PTS:
        {
            PTS* p_cdi_pts = (PTS*) data;
            p_cdi_pts->high = IRIS_IMPL_UTIL_PTS_HIGH(&f_curr_display_pts);
            p_cdi_pts->low = IRIS_IMPL_UTIL_PTS_LOW(&f_curr_display_pts);
            break;
        }

        default:
            break;
    }

    return 0;
}

/*============================================================================*/
int iCDIP_GetFD (int  h_device, int *device_fd)
{
    return 0;
}


/* ========================================================================= */
/*                 MOCK CONTROL/QUERY INTERFACE FUNCTIONS                    */
/* ========================================================================= */

/*===========================================================================*/
void CDI_MOCK_SetDisplayPTS(IRIS_IMPL_PTS_t display_pts)
{
    f_curr_display_pts = display_pts;
}


/* ========================================================================= */
/*                            LOCAL FUNCTIONS                                */
/* ========================================================================= */

