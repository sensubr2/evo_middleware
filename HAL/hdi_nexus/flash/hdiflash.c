/****************************************************************************
 *  Copyright (c) 2005-2011, Broadcom Corporation
 *  All Rights Reserved
 *  Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 *  $brcm_Workfile: hdiflash.c $
 *  $brcm_Revision: 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/ksk_97358_NDS_HDI4_M3.1/1 $
 *  $brcm_Date: 10/15/11 1:19a $
 *
 *  Module Description:
 *
 *  Revision History:
 *
 *  $brcm_Log: /HDI/Hdi_4/flash/hdiflash.c $
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/ksk_97358_NDS_HDI4_M3.1/1   10/15/11 1:19a ksk
 * CSP463699: Check flash optional feature.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/2   6/19/09 4:56p cnovak
 * CSP238003: Create a skeleton flash driver that will allow us to boot
 * the MW. We're still a long ways from having something generic and
 * configurable.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/1   4/29/09 3:55p cnovak
 * CSP226228: Move towards a standard naming convention for our functions.
 * 
 * cnovak_97454_NDS_HDI4/4   2/12/08 4:07p cnovak
 * CSP153779: Change HDIFlashInit to BCMFlashInit
 * 
 * cnovak_97454_NDS_HDI4/3   10/23/07 1:45p cnovak
 * CSP138679: NonCached access routines moved to hdisys.c
 * 
 * cnovak_97454_NDS_HDI4/2   9/27/07 2:43p cnovak
 * CSP115844: Stub remaining flash functions for now.
 * 
 * cnovak_97454_NDS_HDI4/1   9/26/07 2:16p cnovak
 * CSP115844:
 * 
 ***************************************************************************/

#include "type.h"
#include "hditype.h"
#include "hdiboot.h"
#include "hdisys.h"
#include "hdiflash.h"

#include "bstd.h" 
#include "bkni.h"

#include "bspcfg.h"
#include "hdiflash_impl.h"


BDBG_MODULE(hdiflash);

/****************************************************************************
    Defines and Constants
****************************************************************************/

/****************************************************************************
    Structures 
****************************************************************************/
SECTOR_DESCP flashFileSectorDescp[] = {
    {(void *)0xbfe00000, (2 * 1024 * 1024)},
};

/* Description of the FlashFileSystem */
FLASH_FILE_DESCP flashFileDescp = {
    (void *)NULL,       /* Reserved */
    (void *)0xbfe00000, /* Start of Flash File area */
    (2 * 1024 * 1024),  /* Size of Flash File area */
    1,                  /* Number of flash sectors */
    flashFileSectorDescp,   /* Pointer to Sector Description Table */
};

SECTOR_DESCP flashSectorDescp[] = {
    {(void *)0xbf800000, (4 * 1024 * 1024)},
};

/* Description of the Flash */
FLASH_DESCP flashDescp = {
    (void *)0xbf800360, /* MRS (Main Code) start */
    (void *)0xbf800000, /* Start address of writeable area */
    (4 * 1024 * 1024),  /* Size of writeable flash */
    1,                  /* Number of flash sectors */
    flashSectorDescp,   /* Pointer to Sector Description Table */
};

/****************************************************************************
    Component Context
****************************************************************************/
#if 0
typedef struct {
    
} HDIFLASH_Context;

static HDIFLASH_Context gFlashContext;
#endif

/****************************************************************************
    Initialize the flash driver
****************************************************************************/
HDI_STATUS 
BCMFLASH_Init(void)
{
    /* We don't have anything to put into a context structure. The MW calls us
       after HDIInit, so we haven't had a chance to initialize Nexus yet.
    */
    //BDBG_SetModuleLevel("hdiflash", BDBG_eMsg);
       
    return OK;
}

/****************************************************************************
    Return start address of the Build Configration Area (BCA)
****************************************************************************/
HDI_STATUS
HDIGetBCAAddress(void **bca_address_p)
{
    const BSPCFG_FlashConfig * pFlashConfig;

	BSPCFG_FEATURE_CHECK(Flash);

    BDBG_MSG(("HDIGetBCAAddress")); 
    
    if (bca_address_p == NULL) {
        return BERR_TRACE(PARAMETER_ERROR);
    }

    BSPCFG_GetFlashConfig(&pFlashConfig);
    BDBG_ASSERT(pFlashConfig);

    *bca_address_p = pFlashConfig->bcaBaseAddress;  

    return OK;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS
HDIGetFlashDescp(void **flash_descp_p)
{
	BSPCFG_FEATURE_CHECK(Flash);
	
    BDBG_MSG(("HDIGetFlashDescp")); 

    if (flash_descp_p == NULL) {
        return BERR_TRACE(PARAMETER_ERROR);
    } 

    *flash_descp_p = (void **)&flashDescp;

    return OK;
}

/****************************************************************************
    Return the flash authorization code to be used in subsequent accesses
****************************************************************************/
HDI_STATUS
HDIGetFlashAuthorisation(ULONG *authorisation_p)
{
    const BSPCFG_FlashConfig * pFlashConfig;

	BSPCFG_FEATURE_CHECK(Flash);

    BDBG_MSG(("HDIGetFlashAuthorisation")); 

    if (authorisation_p == NULL) {
        return BERR_TRACE(PARAMETER_ERROR);
    } 

    BSPCFG_GetFlashConfig(&pFlashConfig);
    BDBG_ASSERT(pFlashConfig);

    *authorisation_p = pFlashConfig->authorizationCode;

    return OK;
}

/****************************************************************************
    Return a pointer to the FlashFileSystem layout
****************************************************************************/
HDI_STATUS
HDIGetFlashFilingDescp(void **flash_descp_p)
{
	BSPCFG_FEATURE_CHECK(Flash);
	
    BDBG_MSG(("HDIGetFlashFilingDescp"));   

    if (flash_descp_p == NULL) {
        return BERR_TRACE(PARAMETER_ERROR);
    } 

    *flash_descp_p = (void **)&flashFileDescp;

    return OK;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS
HDIEraseSector(UBYTE *flash_data_p, ULONG authorisation)
{
    const BSPCFG_FlashConfig * pFlashConfig;

	BSPCFG_FEATURE_CHECK(Flash);
	return BERR_TRACE(FEATURE_NOT_IMPLEMENTED);

    BDBG_MSG(("HDIEraseSector"));   

    BSPCFG_GetFlashConfig(&pFlashConfig);
    BDBG_ASSERT(pFlashConfig);

    if (flash_data_p == NULL) {
        return BERR_TRACE(PARAMETER_ERROR);
    }
    
    if (pFlashConfig->authorizationCode != authorisation) {
        return BERR_TRACE(AUTHORISATION_ERROR);
    }

    /*
        ... Much more to do
    */

    return OK;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS
HDIProgramFlash(UBYTE *flash_data_p, UBYTE *source_data_p, ULONG length, ULONG authorisation)
{
    const BSPCFG_FlashConfig * pFlashConfig;

	BSPCFG_FEATURE_CHECK(Flash);
	return BERR_TRACE(FEATURE_NOT_IMPLEMENTED);

    BDBG_MSG(("HDIProgramFlash"));  

    BSPCFG_GetFlashConfig(&pFlashConfig);
    BDBG_ASSERT(pFlashConfig);

    if ((flash_data_p == NULL) || (source_data_p == NULL)) {
        return BERR_TRACE(PARAMETER_ERROR);
    }
    
    if (length == 0) {
        return BERR_TRACE(PARAMETER_ERROR);
    }

    if (pFlashConfig->authorizationCode != authorisation) {
        return BERR_TRACE(AUTHORISATION_ERROR);
    }

    /*
        ... Much more to do
    */


    return OK;
}

