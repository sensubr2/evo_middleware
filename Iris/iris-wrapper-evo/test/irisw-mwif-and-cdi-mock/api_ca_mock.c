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
*  Project Name        : dai-sdk
*  Task/Module Name    : dai-sdk-mpl-evolution/test
*  File Name           : api_ca_mock.c
*  Author              :
*  Originated          :
*  Description         : EVO MW  CA APIS interface.
*
******************************************************************************/

#include "type.h"
#include "apitype.h"

/*CA Includes*/
#include "apicagen.h"
#include "apicaprv.h"


/* ======================================================================== */
/*                            INCLUDES                                      */
/* ======================================================================== */

CA_EVENT_CALLBACK test_ca_callback=NULL;
/******************************************************************************
 *  Function Name : APICaRegisterCallback
 *****************************************************************************/
GCA_STATUS APICaRegisterCallback(CA_EVENT_CALLBACK callback)
{
    test_ca_callback = callback;
    return GCA_OK;
}

/******************************************************************************
 *  Function Name : APIGetCardViewingConfigInfo
 *****************************************************************************/
GCA_STATUS APIGetCardViewingConfigInfo(CA_EVENT_INFO_CARD_VIEWING_CONFIG *card_viewing_config)
{
    if ( card_viewing_config )
    {
        /* for component test assinged below smartcard id */
        card_viewing_config->unchecked_card_id = 75002010;

        /* for component test assinged below smartcard id with checksum digit */
        card_viewing_config->card_id = 750020108;
    }
    return GCA_OK;
}

/******************************************************************************
 *  Function Name : APICaUnRegisterCallback
 *****************************************************************************/
GCA_STATUS APICaUnRegisterCallback(CA_EVENT_CALLBACK callback)
{
    return GCA_OK;
}

GCA_STATUS APICAGetSTBIdentity(CA_STB_IDENTITY_INFO *ca_stb_identity_info)
{
    if ( ca_stb_identity_info )
    {
        /* STB serial number */
        ca_stb_identity_info->stb_id = 339723748;
    }
    return GCA_OK;
}

