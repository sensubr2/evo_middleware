/*****************************************************************************
*  Copyright (c) 2003  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  SPACE TV
*  Task/Module Name    :  Common Interface
*  File Name           :  CiNvram.c
*  Author              :  Didier Convenant
*  Originated          :  19 August 2004
*
*  Description         :  Manange the common interface nvram.
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*     - v1.0        Initial version.
*
*  $Revision:   1.1  $$Author:   bharathirajak  $$Date:   Jan 20 2007 21:13:46  $
*
******************************************************************************/


/*****************************************************************************/
/* include files                                                             */
/*****************************************************************************/
/* ANSI includes */
#include <time.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "_n3t008.h"
#ifdef    CI_SUPPORT

/* API includes */
#include "apicagen.h"

/* Intramodule includes */
#include "ca_core.h"
#include "cinvram.h"

#ifdef NVRAM_MANAGER_SUPPORTED
#include "apinvram.h"

#ifdef EXTENDED_NVRAM_SUPPORTED
#include "core_env.h"
#else
#include "core_nv.h"
#endif /* EXTENDED_NVRAM_SUPPORTED */

#endif /* NVRAM_MANAGER_SUPPORTED */



/*****************************************************************************/
/* #defines                                                                  */
/*****************************************************************************/
#define CA_IDENT_NUMBER_OFFSET  4
#define GET_ULONG(p_byte)   (ULONG)((ULONG)*(p_byte) << 24 | (ULONG)*(p_byte+1) << 16 |\
                                    (ULONG)*(p_byte+2) << 8 | *(p_byte+3))

/*****************************************************************************/
/* typedefs - emunerations                                                   */
/*****************************************************************************/
#ifndef NVRAM_MANAGER_SUPPORTED
/*****************************************************************************/
/* typedefs - structs / unions etc                                           */
/*****************************************************************************/

/* This structure must match the one defined in mem.c */
typedef struct
{
    USHORT start;
    USHORT size;
    USHORT no_of_slots;
    USHORT slot_size;
}NVM_FILE;
#endif 

/*****************************************************************************/
/* data definitions                                                          */
/*****************************************************************************/

UBYTE Phrase[] ="Didier est un sbuis";

#ifndef NVRAM_MANAGER_SUPPORTED
static NVM_FILE ci_nvm_file;
#endif /* !NVRAM_MANAGER_SUPPORTED */
/*****************************************************************************/
/* function prototypes                                                       */
/*****************************************************************************/
#ifndef NVRAM_MANAGER_SUPPORTED
/* this is implementerd in core_nv.c */
extern UBYTE UpdateNvramFile(NVM_FILE *nvm_file, USHORT slots, USHORT slot_size);
#endif /* !NVRAM_MANAGER_SUPPORTED */

/*****************************************************************************/
/* local macros                                                              */
/*****************************************************************************/

/*******************************************************************************
 *
 *  Function Name : InitCiNvram
 *  Description   : Initialise the CI NVRAM.
 *
 *  Parameters    : BOOLEAN cam_enabling: TRUE if CAM is enabled FALSE otherwise.
 *  Changes       :
 *  Returns       : NDS_STATUS.
 *
 ******************************************************************************/
NDS_STATUS InitCiNvram(void)
{
    NDS_STATUS status = NOT_OK;

#ifdef NVRAM_MANAGER_SUPPORTED

	if (CORE_RequestNvram( CI_CASM_AREA_NVRAM, MB5_DIGEST_LENGTH) == OK)
	{
		status = OK;
	}

#else /* !NVRAM_MANAGER_SUPPORTED */

    /* Let's allocate NVRAM to store CAM status */
    if ( UpdateNvramFile(&ci_nvm_file, 1, MB5_DIGEST_LENGTH) == 1)
    {
        status = OK;
    }
#endif /* NVRAM_MANAGER_SUPPORTED */

    return status;

}
/*******************************************************************************
 *
 *  Function Name : StoreCamEnablingStatus
 *  Description   : Used to store in NVRAM the cam status
 *
 *  Parameters    : BOOLEAN cam_enabling: TRUE if CAM is enabled FALSE otherwise.
 *  Changes       :
 *  Returns       : NDS_STATUS.
 *
 ******************************************************************************/
NDS_STATUS StoreCamEnablingStatus(BOOLEAN cam_enabling)
{
    NDS_STATUS status=NOT_OK;
    Md5Ctx context;
    UBYTE digest[MB5_DIGEST_LENGTH];
    UBYTE *ca_ident_no;
    ULONG ird_serial_number;
    /* CQ998839: BOOLEAN is an enumeration type that uses 4 bytes. For CORE_Md5Update function 
    * its address is typecasted to UBYTE* with length 1 byte to be stored which will 
    * result in actual loss of data in Big Endian Chipset. To resolve this issue actual value
    * is typecasted to UBYTE
    */
    UBYTE temp_cam_enabling = (UBYTE)cam_enabling; 

    /* First get the IRD serial number */
    ca_ident_no = CORE_GetWpFlashAddr(WP_STB_BCA_ADDR) + CA_IDENT_NUMBER_OFFSET;

    ird_serial_number = GET_ULONG(ca_ident_no);

    CORE_Md5Init((void*)&context);

    CORE_Md5Update((void*)&context, &temp_cam_enabling,1,0);
    CORE_Md5Update((void*)&context, (UBYTE*)&ird_serial_number,IRD_SERIAL_NUMBER_LENGTH,0);
    CORE_Md5Update((void*)&context, (UBYTE*)Phrase,IRD_SERIAL_NUMBER_LENGTH,0);

    CORE_Md5Final(digest, (void*)&context);

    /* Now let's store in NVRAM the digest */
#ifdef NVRAM_MANAGER_SUPPORTED
    if (CORE_WriteNvram( CI_CASM_AREA_NVRAM, 0, MB5_DIGEST_LENGTH, digest) == OK)
#else
    if(CORE_NVMWrite(NULL,
        (USHORT)(ci_nvm_file.start),
        (USHORT)MB5_DIGEST_LENGTH,
        digest) == OK)
#endif  /* NVRAM_MANAGER_SUPPORTED */
    {
        status=OK;
    }

    return status;
}
/*******************************************************************************
 *
 *  Function Name : CheckCamEnablingStatus
 *  Description   : Used to check in NVRAM the cam status
 *
 *  Parameters    : None.
 *  Changes       :
 *  Returns       : TRUE if cam is enabled FALSE otherwise.
 *
 ******************************************************************************/
BOOLEAN CheckCamEnablingStatus()
{
    BOOLEAN status=FALSE;

    Md5Ctx context;
    UBYTE digest[MB5_DIGEST_LENGTH];
    UBYTE nvram_digest[MB5_DIGEST_LENGTH];
    UBYTE *ca_ident_no;
    /* CQ998839: BOOLEAN is an enumeration type that uses 4 bytes. For CORE_Md5Update function 
    * its address is typecasted to UBYTE* which will result in actual loss of data in Big Endian Chipset.
    * So modify the datatype to UBYTE
    */
    UBYTE enabling = (UBYTE)FALSE;
    ULONG ird_serial_number;

    /* First read in NVRAM the digest */
#ifdef NVRAM_MANAGER_SUPPORTED
	if (CORE_ReadNvram(CI_CASM_AREA_NVRAM, 0, MB5_DIGEST_LENGTH, nvram_digest) == OK )
#else
    if (CORE_NVMRead(nvram_digest,
        NULL,
        (USHORT)(ci_nvm_file.start),
        (USHORT)MB5_DIGEST_LENGTH) == OK)
#endif /* NVRAM_MANAGER_SUPPORTED */
    {
        status = TRUE;
    }
    /* Now calculate the digest if the CAM was disabled */

    /* First get the IRD serial number */
    ca_ident_no = CORE_GetWpFlashAddr(WP_STB_BCA_ADDR) + CA_IDENT_NUMBER_OFFSET;

    ird_serial_number = GET_ULONG(ca_ident_no);


    CORE_Md5Init((void*)&context);

    CORE_Md5Update((void*)&context, &enabling,1,0);
    CORE_Md5Update((void*)&context, (unsigned char*)&ird_serial_number,IRD_SERIAL_NUMBER_LENGTH,0);
    CORE_Md5Update((void*)&context, (unsigned char*)Phrase,IRD_SERIAL_NUMBER_LENGTH,0);

    CORE_Md5Final(digest, (void*)&context);

    /* Now compare the calulated digest with the one read in NVRAM */
    if (memcmp(digest,nvram_digest,MB5_DIGEST_LENGTH) == 0)
    {
        /* Ok the digest is right the cam is disabled */
        status = FALSE;
    }
    else
    {
        /* Now check if the cam has been enabled */
        enabling = (UBYTE)TRUE;
        CORE_Md5Init((void*)&context);

        CORE_Md5Update((void*)&context, (unsigned char*)&enabling,1,0);
        CORE_Md5Update((void*)&context, (unsigned char*)&ird_serial_number,IRD_SERIAL_NUMBER_LENGTH,0);
        CORE_Md5Update((void*)&context, (unsigned char*)Phrase,IRD_SERIAL_NUMBER_LENGTH,0);

        CORE_Md5Final(digest, (void*)&context);

        /* Now compare the calculated digest with the one read in NVRAM */
            /* Now compare the calulated digest with the one read in NVRAM */
        if (memcmp(digest,nvram_digest,MB5_DIGEST_LENGTH) == 0)
        {
            /* Ok the digest is right the cam is enabled */
            status = TRUE;
        }
        else
        {
            #ifdef ENABLE_CI_SLOT_BY_DEFAULT_WITHOUT_EMM
            status = TRUE; /* Enabling CAM by default without any EMM. */
            #else
            /* Both digest calculation failed: Either the NVRAM has never been written or has been corrupted */
            /* Let's disable the CAM */
            status = FALSE;
            #endif
        }
    }


    return status;
}
#endif    /*CI_SUPPORT*/

