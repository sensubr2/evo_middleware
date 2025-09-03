/*****************************************************************************
*  Copyright (c) 2023  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : IRIS SHIM DATA_IMPLEMENTATION
*  Task/Module Name    : SHIM_IRIS_WRAPPER
*  File Name           : shim_iris_data_pes.c
*  Author              : Karthikeyan
*  Originated          :
*
*  Description         : Implementation of SHIM IRIS DATA PES model
*
******************************************************************************/

/* ========================================================================= */
/*                                INCLUDE FILES                              */
/* ========================================================================= */

#include "type.h"
#include "hditype.h"
#include "xtvtypes.h"
/* ========================================================================= */
/*                         SHIM IRIS DATA API FUNCTIONS                        */
/* ========================================================================= */

/** @brief elementaryfiler config params for HDISHIM_DEMUX_OpenConfigEsFilter API. */
typedef struct {
     USHORT tpid;           /* PID to configure in tpidfilter to which esfilter is attached */
     ULONG  buffer_size;    /* size of buffer to configure esfilter with */
} HDISHIM_DEMUX_ESFILTER_PARAMS;


/*============================================================================*/

HDI_STATUS HDISHIM_DEMUX_OpenConfigEsFilter(XCONNECTION xconnection,
                                            HDISHIM_DEMUX_ESFILTER_PARAMS *p_esfilter_params,
                                            int *p_esfilter_posix_fd);
HDI_STATUS HDISHIM_DEMUX_StartEsFilter(XCONNECTION xconnection,
                                       int esfilter_posix_fd);
HDI_STATUS HDISHIM_DEMUX_StopEsFilter(XCONNECTION xconnection,
                                      int esfilter_posix_fd);
HDI_STATUS HDISHIM_DEMUX_CloseEsFilter(XCONNECTION xconnection,
                                       int esfilter_posix_fd);


