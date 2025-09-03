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
*  File Name           : shim_iris_data_remux.c
*  Author              : Karthikeyan
*  Originated          :
*
*  Description         : Implementation of SHIM IRIS DATA remux model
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

/** @brief tsfilter config params for HDISHIM_DEMUX_OpenConfigTsFilter API. */
typedef struct {
     USHORT tpid;           /* PID to configure in remux device for SCD */
     ULONG  buffer_size;    /* size of buffer to dmx output size */
} HDISHIM_DEMUX_TSFILTER_PARAMS;

/*============================================================================*/



HDI_STATUS HDISHIM_DEMUX_OpenConfigTsFilter(XCONNECTION xconnection,
                                            HDISHIM_DEMUX_TSFILTER_PARAMS *p_tsfilter_params,
                                            int *p_dmx_output_posix_fd,
                                            int *p_dmx_remux_posix_fd );
HDI_STATUS HDISHIM_DEMUX_StartTsFilter(XCONNECTION xconnection,
                                       int remux_posix_fd);
HDI_STATUS HDISHIM_DEMUX_StopTsFilter(XCONNECTION xconnection,
                                      int remux_posix_fd);
HDI_STATUS HDISHIM_DEMUX_CloseTsFilter(XCONNECTION xconnection,
                                       int dmx_output_posix_fd,
                                       int dmx_remux_posix_fd,
                                       int scd_pid);



