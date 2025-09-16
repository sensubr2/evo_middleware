/*****************************************************************************
 *  Copyright (c) 2013  : CISCO
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        : PPM
 *  Task/Module Name    : PPM Test
 *  File Name           : ppm_mock_dupm.c
 *  Author              : Dilip Kumar
 *  Originated          :
 *
 *  Description         : PPM DUPM Mock API Interfaces implementation
 *
 ******************************************************************************/

#include <stdint.h>
#include <string.h>
#include "type.h"
#include "apitype.h"
#include "apiprov.h"
#include "netutils.h"
#include "memman.h"
#include "systemutil_dlist.h"
#include "systemutil_ctx.h"
#include "systemstring.h"
#include "systemlocator.h"

#include "dupm_api.h"

DUPM_API_STATUS DUPM_API_RegisterPropertyUpdateListener(uint32_t num_of_props,DUPM_API_PROPERTY *property_list,
                                                        DUPM_API_PropertyListenerCb Clbk)
{
    DUPM_API_PROPERTY_INFO prop_info;
    DUPM_API_PROVISION_INFO_LIST prov_list;
    DUPM_API_PROVISION_INFO prov_info;
    uint32_t str_len = 0;

    prop_info.type = DUPM_API_PROPERTY_PROVISIONING_INFO;
    prop_info.prop_status = DUPM_API_PROPERTY_STATUS_OK;

    prov_info.provision_info_type = DUPM_API_PROVISION_INFO_TYPE_HOUSEHOLD_ID;

    str_len = strlen("1234");
    memcpy(prov_info.info.household_id, "1234", str_len);
    prov_info.info.household_id[str_len] = 0;

    prov_list.num_of_prov_info = 1;
    prov_list.prov_info = &prov_info;
    prop_info.property_data.provisioning_info_list = &prov_list;

    Clbk(&prop_info);

    return(DUPM_API_STATUS_OK);
}

