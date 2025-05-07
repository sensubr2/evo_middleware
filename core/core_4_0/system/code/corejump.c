/*****************************************************************************
*  Copyright (c) 1996  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    : System
*  File Name           : corejump.c
*  Author              : David Cox
*  Originated          :
*
*  Description         : provide jump table address access routines
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   CERQUEIA  $$Date:   Sep 23 2003 11:13:24  $
*
******************************************************************************/
#include <stdlib.h>
#include <string.h>

#include "type.h"

#include "hdiboot.h"
#include "hditype.h"
#include "hdisys.h"

#include "apitype.h"
#include "apixdbg.h"

#include "ca_core.h"
#include "corejump.h"
#include "sysutils.h"
#include "enqutils.h"
#include "coredbg.h"

/*enum table_code {
  WRITABLE_ACTIVE_FLASH,
  WRITABLE_INACTIVE_FLASH,
  WRITABLE_FLASH_SIZE,
  WP_ERASE_SECTOR,
  WP_PROGRAM_FLASH,
  WP_ERASE_INACTIVE,
  WP_FLASH_AUTHORISE,
  WP_IRD_TYPE,
  WP_IRD_CA_NUMBER,
  WP_SECURE_ADDR,
  WP_STB_BCA_ADDR,
  WP_TABLE_VERSION,
  WP_FLASH_DESCP
};*/

#define MAX_STB_PROPERTY_DATA_LENGTH    (16)

#if (BCA_SIZE == 512)
#define MAX_BCA_BUFFER_SIZE            (512) /*512 bytes */
#else
#define MAX_BCA_BUFFER_SIZE            (256) /*256 bytes */
#endif

#ifdef ENHANCED_BOOTLOADER
#if (BCA_SIZE == 512)
#define MODEL_ID_BL2_INDEX             (411)
#define MODEL_ID_BL2CFG_INDEX          (412)
#define MODEL_ID_BL3_INDEX             (413)

#else
#define MODEL_ID_BL2_INDEX             (186)
#define MODEL_ID_BL2CFG_INDEX          (187)
#define MODEL_ID_BL3_INDEX             (188)
#endif
#endif
#ifdef ENABLE_FLASH_HEADER_DEVICE_UNSUPPORTED
#define MAX_VI_FH_BUFFER_SIZE                         (8) /*8 bytes */
static LONG f_vi_fh_info_buffer[MAX_VI_FH_BUFFER_SIZE/4]= {0};
static void GetFlashDescpFromVI(LONG *fh_vi_buffer_address);
#endif /* ENABLE_FLASH_HEADER_DEVICE_UNSUPPORTED */

static LONG f_vi_bca_info_buffer[MAX_BCA_BUFFER_SIZE/4]= {0};

static void GetBcaInfoFromVI(LONG * bca_vi_buffer_address);

static void GetSecureAdr(void);		/* NDC secure verifier function */
static void GetWpFlashAddr(LONG *addr, enum table_code code);

#ifdef CORE_FUTURE_USE
static void GetWpFlashSize(LONG *size);
#endif /* CORE_FUTURE_USE */



/*******************************************************************************
 *
 *  Function Name : GetWpFlashAddr
 *  Description   : Look up an absolute address stored in the jump table
 *  Parameters    : addr is the absolute address returned
 *                : code is the table code for the absolute address required
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
static void GetWpFlashAddr(LONG *addr, enum table_code code)
{
    HDI_STATUS   status = NOT_OK;
    FLASH_DESCP *flash_descp_p = NULL;
    void *bca_address = NULL;
    LONG bca_vi_buffer_address = 0;
#ifdef ENABLE_FLASH_HEADER_DEVICE_UNSUPPORTED
    LONG fh_vi_buffer_address = 0;
#endif

    HDIGetFlashDescp((void **)(&flash_descp_p));

    switch(code)
    {
        case WRITABLE_ACTIVE_FLASH:
            *addr = *(LONG *)(flash_descp_p->start_main_code);
            break;
        case WRITABLE_INACTIVE_FLASH:
            *addr = *(LONG *)(flash_descp_p->start_write_area);
            break;
        case WRITABLE_FLASH_SIZE:
            *addr = (LONG)flash_descp_p->size_write_area;
            break;
        case WP_SECURE_ADDR:
            *addr = (LONG)GetSecureAdr;
            break;
        case WP_STB_BCA_ADDR:
            /* If we are not getting the info from BCA we should try to get it
                        from VI DEVICE */
            status = HDIGetBCAAddress(&bca_address);
            if(OK == status)
            {
                *addr = (LONG)bca_address;
            }
            else
            {
                /* In future if more calls are required we can have a global flag and
                              can fill the buffer only once */
                GetBcaInfoFromVI(&bca_vi_buffer_address);
                *addr = bca_vi_buffer_address;
            }
            break;
        case WP_FLASH_DESCP:
            *addr = (LONG)flash_descp_p;
            break;
        case WP_BL2_FLASH_DESCP:
            if(HDIGetFlashDescp2((void **)(&flash_descp_p)) == OK)
            {
                *addr = (LONG)flash_descp_p;
            }
            else
            {
                *addr = (LONG)NULL;
            }
            break;
        case WP_IRD_TYPE:
            *addr = (LONG)NULL;
            /* This info is in BCA */
            break;
        case WP_IRD_CA_NUMBER:
            *addr = (LONG)NULL;
            /* This info is in BCA */
            break;
        /* There is no information for this because is foreground download */
        case WP_ERASE_SECTOR:
        case WP_PROGRAM_FLASH:
        case WP_ERASE_INACTIVE:
        case WP_FLASH_AUTHORISE:
        case WP_TABLE_VERSION:
            *addr = (LONG)NULL;
            break;
#ifdef ENABLE_FLASH_HEADER_DEVICE_UNSUPPORTED
        case WP_FLASH_DESC_FROM_VI:
            {
                GetFlashDescpFromVI(&fh_vi_buffer_address);
                *addr = fh_vi_buffer_address;
            }
        break;
#endif /* ENABLE_FLASH_HEADER_DEVICE_UNSUPPORTED */
    }
}

/*******************************************************************************
 *
 *  Function Name : GetWpActiveFlash
 *  Description   : Look up the start address of the Active Flash
 *  Parameters    : addr is the address of the Active Flash
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/

void GetWpActiveFlash(LONG *addr)
{
    GetWpFlashAddr(addr, WRITABLE_ACTIVE_FLASH);
}

/*******************************************************************************
 *
 *  Function Name : GetWpInactiveFlash
 *  Description   : Look up the start address of the Inactive Flash
 *  Parameters    : addr is the address of the Inactive Flash
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/

void GetWpInactiveFlash(LONG *addr)
{
    GetWpFlashAddr(addr, WRITABLE_INACTIVE_FLASH);
}

#ifdef CORE_FUTURE_USE
/*******************************************************************************
 *
 *  Function Name : GetWpFlashSize
 *  Description   : Look up the size of the writable flash
 *  Parameters    : size is the writable size of the flash chip
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/

static void GetWpFlashSize(LONG *size)
{
    GetWpFlashAddr(size, WRITABLE_FLASH_SIZE);
}
#endif /* CORE_FUTURE_USE */

/*******************************************************************************
 *
 *  Function Name : GetWpEraseSector
 *  Description   : Look up the address of the function EraseSector
 *  Parameters    : addr is the address of the function EraseSector
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/

void GetWpEraseSector(LONG *addr)
{
    GetWpFlashAddr(addr, WP_ERASE_SECTOR);
}

/*******************************************************************************
 *
 *  Function Name : GetWpProgramFlash
 *  Description   : Look up the address of the function ProgramFlash
 *  Parameters    : addr is the address of the function ProgramFlash
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/

void GetWpProgramFlash(LONG *addr)
{
    GetWpFlashAddr(addr, WP_PROGRAM_FLASH);
}

/*******************************************************************************
 *
 *  Function Name : GetWpEraseInactive
 *  Description   : Look up the address of the function EraseInactiveFlash
 *  Parameters    : addr is the address of the function EraseInactiveFlash
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/

void GetWpEraseInactive(LONG *addr)
{
    GetWpFlashAddr(addr, WP_ERASE_INACTIVE);
}

/*******************************************************************************
 *
 *  Function Name : GetWpFlashAuthorise
 *  Description   : Look up the address of the function FlashAuthorise
 *  Parameters    : addr is the address of the function FlashAuthorise
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/

void GetWpFlashAuthorise(LONG *addr)
{
    GetWpFlashAddr(addr, WP_FLASH_AUTHORISE);
}

/*******************************************************************************
 *
 *  Function Name : GetWpSecureAddr
 *  Description   : Look up the address of the function GetSecureAdr
 *  Parameters    : addr is the address of the function GetSecureAdr
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/

void GetWpSecureAddr(LONG *addr)
{
    GetWpFlashAddr(addr, WP_SECURE_ADDR);
}

/*******************************************************************************
 *
 *  Function Name : GetWpStbBca
 *  Description   : Look up the address of the STB BCA
 *  Parameters    : addr is the address of the STB BCA
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/

void GetWpStbBcaAddr(LONG *addr)
{
    GetWpFlashAddr(addr, WP_STB_BCA_ADDR);
}

/*******************************************************************************
 *
 *  Function Name : GetWpFlashDescAddr
 *  Description   : Look up the address of the flash description
 *  Parameters    : addr is the address of the flash description
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/

void GetWpFlashDescpAddr(LONG *addr)
{
    GetWpFlashAddr(addr, WP_FLASH_DESCP);
}

/*******************************************************************************
 *
 *  Function Name : GetWpBL2FlashDescAddr
 *  Description   : Look up the address of the flash description for BL2
 *  Parameters    : addr is the address of the flash description for BL2
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/

void GetWpBL2FlashDescpAddr(LONG *addr)
{
    GetWpFlashAddr(addr, WP_BL2_FLASH_DESCP);
}

/****************************************************************************
 *
 *  Function Name : CORE_GetWpFlashAddr
 *  Description   : This function is used by the CASM to retrieve the
 *                : address of write protected flash memory
 *
 *  Parameters    : TABLE_CODE flash_code       IN
 *
 *  Changes       : None
 *  Returns       : UBYTE *
 *
 ******************************************************************************/
UBYTE *CORE_GetWpFlashAddr(TABLE_CODE flash_code)
{
    LONG addr = 0;

    GetWpFlashAddr(&addr, flash_code);

    if(addr)
        return((UBYTE *)addr);

    return(NULL);
}


/*******************************************************************************
 *
 *  Function Name : GetSecureAdr
 *  Description   : This function is usedd in the jump table, it has no
 *                : function but must be included here for the cdownbase code
 *                : to link.
 *
 *  Parameters    : NONE
 *
 *  Changes       :
 *
 *  Returns       : void
 *
 ******************************************************************************/
void GetSecureAdr(void)
{
    return;
}

/*******************************************************************************
 *
 *  Function Name : GetBcaInfoFromVI
 *  Description   : This function is used to get the bca buffer details from
 *                  VI(Version Information) device.
 *  BCA() {
 *  Manufacturer_ID             8   Umsbf   Manufacturer Identification
 *  Model_ID                    8   Umsbf   Model Identification
 *  Hardware_ID                 8   Umsbf   Hardware Identification
 *  BCA_VersionNumber           8   Umsbf   BCA Version
 *  CA_Ident_Number             32  Bslbf   Conditional Access Identification Number
 *  Release_Number              32  Bslbf   Receiver Software Release???
 *  Broadcaster                 32  Bslbf   Broadcaster Reference???
 *  Signature                   152x8   Bslbf   ???
 *  Key_In_Box (KIB)            16x8    Bslbf   Conditional Access Secret Key
 *  Foreground_Download_Version 16  Bslbf   Foreground Download Version???
 *  Model_ID_BL2                8   Bslbf   Model Identification for BL2
 *  Model_ID_BL2CFG          8   Bslbf   Model Identification for BL2CFG
 *  Reserved                    68x8    Bslbf   Reserved
 *  }   = 2048 bits     = 256 bytes
 *
 *  Parameters    : NONE
 *
 *  Changes       :
 *
 *  Returns       : void
 *
 ******************************************************************************/
void GetBcaInfoFromVI(LONG * bca_vi_buffer_address)
{
    HDI_STATUS    status = NOT_OK;
    UBYTE      data[MAX_STB_PROPERTY_DATA_LENGTH] = {0};
#ifdef ENHANCED_BOOTLOADER
    ULONG      temp_buff = 0;
#endif
    ULONG      actual_length = 0;
    ULONG     serial_number =0;
    USHORT  buffer_index = 0;
    UBYTE * bca_info_ptr;

    bca_info_ptr = (UBYTE *)f_vi_bca_info_buffer;
    /* Clear the buffer before filling it up */
    memset(bca_info_ptr, 0, MAX_BCA_BUFFER_SIZE);

    /*CQ955935: should use property values exposed by HDI instead of
                core defined own property */

    status = HDIGetSTBProperty(STB_PROPERTY_MANUFACTURER_ID,
                               MAX_STB_PROPERTY_DATA_LENGTH,
                               data,&actual_length);

    if(OK == status)
    {
        BCA_INFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetBcaInfoFromVI", "PROPERTY_STBM_ID %s",data ));

        bca_info_ptr[buffer_index++] = (UBYTE)STRING_TO_ULONG((const char*)data,NULL,HEX_BASE);
        memset(data, 0, MAX_STB_PROPERTY_DATA_LENGTH);

        /* CQ955935 */

        status = HDIGetSTBProperty(STB_PROPERTY_MODEL_TYPE,
                                   MAX_STB_PROPERTY_DATA_LENGTH,
                                   data,&actual_length);

        if(OK == status)
        {
            BCA_INFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetBcaInfoFromVI", "PROPERTY_MODEL_TYPE %s",data ));

#ifdef ENHANCED_BOOTLOADER

            temp_buff = STRING_TO_ULONG((const char*)data,NULL,HEX_BASE);

#ifdef STB_PROPERTY_BL2_MODEL_TYPE_SUPPORTED

            bca_info_ptr[buffer_index++] = (UBYTE)(temp_buff & BYTE_MASK); /* MODEL_TYPE */

            status = HDIGetSTBProperty(STB_PROPERTY_BSL2_MODEL_TYPE,
                                       MAX_STB_PROPERTY_DATA_LENGTH,
                                       data,&actual_length);

            if (status == OK)
            {
                bca_info_ptr[MODEL_ID_BL2_INDEX] = (UBYTE)((STRING_TO_ULONG((const char*)data,NULL,HEX_BASE)) & BYTE_MASK);
            }
            else
            {
                BCA_INFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetBcaInfoFromVI", "STB_PROPERTY_BSL2_MODEL_TYPE status %d",status ));
            }

            status = HDIGetSTBProperty(STB_PROPERTY_BSL2_CONFIG_MODEL_TYPE,
                                       MAX_STB_PROPERTY_DATA_LENGTH,
                                       data,&actual_length);

            if (status == OK)
            {
                bca_info_ptr[MODEL_ID_BL2CFG_INDEX] = (UBYTE)((STRING_TO_ULONG((const char*)data,NULL,HEX_BASE)) & BYTE_MASK);
            }
            else
            {
                BCA_INFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetBcaInfoFromVI", "STB_PROPERTY_BSL2_CONFIG_MODEL_TYPE status %d",status ));
            }

            status = HDIGetSTBProperty(STB_PROPERTY_BSL3_MODEL_TYPE,
                                      MAX_STB_PROPERTY_DATA_LENGTH,
                                      data,&actual_length);

            if (status == OK)
            {
                bca_info_ptr[MODEL_ID_BL3_INDEX] = (UBYTE)((STRING_TO_ULONG((const char*)data,NULL,HEX_BASE)) & BYTE_MASK);
            }
            else
            {
                BCA_INFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetBcaInfoFromVI", "STB_PROPERTY_BSL3_MODEL_TYPE status %d",status ));
            }

#else
        /*  This temporary solution to have MODEL_ID_BL2 along with model type shall be maintained until all projects
                    move to CDI spec with new property STB_PROPERTY_BSL2_MODEL_TYPE.*/
            bca_info_ptr[MODEL_ID_BL2_INDEX] = (UBYTE)(temp_buff & BYTE_MASK); /* BSL2_MODEL_TYPE */
            bca_info_ptr[MODEL_ID_BL2CFG_INDEX] = (UBYTE)(temp_buff & BYTE_MASK); /* BSL2CFG_MODEL_TYPE */
            bca_info_ptr[MODEL_ID_BL3_INDEX] = (UBYTE)(temp_buff & BYTE_MASK); /* BSL3_MODEL_TYPE */
            bca_info_ptr[buffer_index++] = (UBYTE)(temp_buff >> BITS_IN_BYTE); /* MODEL_TYPE */
#endif

#else
            bca_info_ptr[buffer_index++] = (UBYTE)STRING_TO_ULONG((const char*)data,NULL,HEX_BASE);
#endif
        }
        else
        {
            BCA_INFO_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"GetBcaInfoFromVI", "PROPERTY_MODEL_TYPE Failed with status %d",status));
        }

        memset(data, 0, MAX_STB_PROPERTY_DATA_LENGTH);

        /* CQ955935 */
        status = HDIGetSTBProperty(STB_PROPERTY_HW_TYPE,
                                   MAX_STB_PROPERTY_DATA_LENGTH,
                                   data,&actual_length);

        if(OK == status)
        {
            BCA_INFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetBcaInfoFromVI", "PROPERTY_HW_TYPE %s",data ));
            bca_info_ptr[buffer_index++] = (UBYTE)STRING_TO_ULONG((const char*)data,NULL,HEX_BASE);
        }
        else
        {
            BCA_INFO_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"GetBcaInfoFromVI", "PROPERTY_HW_TYPE Failed with status %d",status));
        }
        buffer_index++; /* Skip Bca version */

        memset(data, 0, MAX_STB_PROPERTY_DATA_LENGTH);

        /* CQ955935 */
        status = HDIGetSTBProperty(STB_PROPERTY_STB_ID,
                                   MAX_STB_PROPERTY_DATA_LENGTH,
                                   data,&actual_length);

        if(OK == status)
        {
            BCA_INFO_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetBcaInfoFromVI", "PROPERTY_STB_ID %s",data ));
            serial_number = (ULONG)STRING_TO_ULONG((const char*)data,NULL,HEX_BASE);
            bca_info_ptr[buffer_index++] = (UBYTE)(serial_number >> BITS_IN_THREE_BYTES);
            bca_info_ptr[buffer_index++] = (UBYTE)(serial_number >> BITS_IN_SHORT);
            bca_info_ptr[buffer_index++] = (UBYTE)(serial_number >> BITS_IN_BYTE);
            bca_info_ptr[buffer_index++] = (UBYTE)(serial_number & BYTE_MASK);
        }
        else
        {
            BCA_INFO_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"[BCA_INFO]GetBcaInfoFromVI", "PROPERTY_STB_ID Failed with status %d",status));
        }

        memset(data, 0, MAX_STB_PROPERTY_DATA_LENGTH);
        *bca_vi_buffer_address =(LONG) f_vi_bca_info_buffer;
    }
    else
    {
        BCA_INFO_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"[BCA_INFO]GetBcaInfoFromVI", "PROPERTY_STBM_ID Failed with status %d",status));
    }

}

#ifdef ENABLE_FLASH_HEADER_DEVICE_UNSUPPORTED
/*******************************************************************************
 *
 *  Function Name : GetWpVersionInfoFlashHeader
 *  Description   : Look up the start address of the Active Flash
 *  Parameters    : addr is the address of the Active Flash
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/

void GetWpVersionInfoFlashHeader(LONG *addr)
{
    GetWpFlashAddr(addr, WP_FLASH_DESC_FROM_VI);
}

static void GetFlashDescpFromVI(LONG *fh_vi_buffer_address)
{
    HDI_STATUS      status = NOT_OK;
    UBYTE           data[MAX_STB_PROPERTY_DATA_LENGTH] = {0};
    ULONG           actual_length = 0;
    USHORT          buffer_index = 0;
    UBYTE           *fh_info_ptr = NULL;
    USHORT          software_version_id = 0;
    USHORT          software_version_id_bl2 = 0;
    USHORT          software_version_id_bl2cfg = 0;
    USHORT          software_version_id_bl3 = 0;

    fh_info_ptr = (UBYTE *)f_vi_fh_info_buffer;

    /* Clear the buffer before filling it up */
    memset(fh_info_ptr, 0, MAX_VI_FH_BUFFER_SIZE);

    /* Used to RTE software version */
    status = HDIGetSTBProperty(STB_PROPERTY_RTE_SW_VER,
                               MAX_STB_PROPERTY_DATA_LENGTH,
                               data,&actual_length);

    if(OK == status)
    {
        DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetFlashDescpFromVI", "PROPERTY_RTE_SW_VER %s",data ));

        software_version_id = (USHORT)STRING_TO_ULONG((const char*)data,NULL,HEX_BASE);
        fh_info_ptr[buffer_index++] = (UBYTE)(software_version_id >> BITS_IN_BYTE);
        fh_info_ptr[buffer_index++] = (UBYTE)(software_version_id & BYTE_MASK);

        memset(data, 0, MAX_STB_PROPERTY_DATA_LENGTH);

        /* Used to BSL2 version */
        status = HDIGetSTBProperty(STB_PROPERTY_BSL2_SW_VER,
                                   MAX_STB_PROPERTY_DATA_LENGTH,
                                   data,&actual_length);
        if(OK == status)
        {
            DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetFlashDescpFromVI", "PROPERTY_BSL2_SW_VER %s",data ));

            software_version_id_bl2= (USHORT)STRING_TO_ULONG((const char*)data,NULL,HEX_BASE);
            fh_info_ptr[buffer_index++] = (UBYTE)(software_version_id_bl2 >> BITS_IN_BYTE);
            fh_info_ptr[buffer_index++] = (UBYTE)(software_version_id_bl2 & BYTE_MASK);
        }
        else
        {
            DLD_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetFlashDescpFromVI", "PROPERTY_BSL2_SW_VER Failed with status %d",status));
        }

        memset(data, 0, MAX_STB_PROPERTY_DATA_LENGTH);

        /* Used to BSL2_CONFIG version */
        status = HDIGetSTBProperty(PROPERTY_BSL2_CONFIG_SW_VER,
                                   MAX_STB_PROPERTY_DATA_LENGTH,
                                   data,&actual_length);
        if(OK == status)
        {
            DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetFlashDescpFromVI", "PROPERTY_BSL2_CONFIG_SW_VER %s",data ));

            software_version_id_bl2cfg= (USHORT)STRING_TO_ULONG((const char*)data,NULL,HEX_BASE);
            fh_info_ptr[buffer_index++] = (UBYTE)(software_version_id_bl2cfg >> BITS_IN_BYTE);
            fh_info_ptr[buffer_index++] = (UBYTE)(software_version_id_bl2cfg & BYTE_MASK);
        }
        else
        {
            DLD_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetFlashDescpFromVI", "PROPERTY_BSL2_CONFIG_SW_VER Failed with status %d",status));
        }

        memset(data, 0, MAX_STB_PROPERTY_DATA_LENGTH);

        /* Used to BSL3_SW_VER version */
        status = HDIGetSTBProperty(STB_PROPERTY_BSL3_SW_VER,
                                   MAX_STB_PROPERTY_DATA_LENGTH,
                                   data,&actual_length);
        if(OK == status)
        {
            DLD_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"GetFlashDescpFromVI", "PROPERTY_BSL3_SW_VER %s",data ));
            software_version_id_bl3= (USHORT)STRING_TO_ULONG((const char*)data,NULL,HEX_BASE);
            fh_info_ptr[buffer_index++] = (UBYTE)(software_version_id_bl3 >> BITS_IN_BYTE);
            fh_info_ptr[buffer_index++] = (UBYTE)(software_version_id_bl3 & BYTE_MASK);
        }
        else
        {
            DLD_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetFlashDescpFromVI", "PROPERTY_BSL3_SW_VER Failed with status %d",status));
        }

        memset(data, 0, MAX_STB_PROPERTY_DATA_LENGTH);

        *fh_vi_buffer_address =(LONG) f_vi_fh_info_buffer;

    }
    else
    {
        DLD_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"GetFlashDescpFromVI", "PROPERTY_RTE_SW_VER Failed with status %d",status));
    }

}
#endif /* ENABLE_FLASH_HEADER_DEVICE_UNSUPPORTED */

