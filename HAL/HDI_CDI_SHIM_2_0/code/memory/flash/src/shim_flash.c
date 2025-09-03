/*****************************************************************************
*  Copyright (c) 2005  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         :   MOR
*  Task/Module Name     :   shim_peripherals
*  File Name            :   shim_flash.c
*  Author               :   
*  Creation Date        :   
*
*  Description          :   HDI apis to get the bca and fh data
*
******************************************************************************
*
*  Modification History
*  --------------------
*  $Revision:   1.1  $$Author:      $$Date:   Sep 01 2006 17:13:56  $
******************************************************************************/
/*CQ=>ULive00884629-Segregation of interface entry/exit logs from internal entry exit logs v1.87*/
/*CQ=>ULive00999156 - Support for Dual Boot Loader flash device v2.30,v2.34*/
/*CQ=>ULive01117128 - Support BCA device up to 512 bytes size v2.39 */
/*CQ=>ULive01274936 - Support in SHIM for getting the number of files and file list from flash v2.93*/

#include <unistd.h>
#include <stdbool.h>
#include <fcntl.h>
#include <errno.h>

#include "type.h"
#include "hditype.h"
#include "hdiboot.h"
#include "hdiflash.h"
#include "hdisys.h"
#include "shimflash.h"

#include "shim_debug.h"
#include "swconfig.h"
#include "ucos.h"

/******************/
/*  LOCAL MACROS  */
/******************/

#ifdef BCA_SIZE
#define MAX_BCA_BYTES       BCA_SIZE        /* 512 bytes */
#else
#define MAX_BCA_BYTES       0xFF        /* 256 bytes */
#endif/*BCA_SIZE*/

/*! \brief   Box identification Size */
#define BOX_IDENTIFICATION_SIZE       9
/*! \brief   HDCP partition Size */
#define HDCP_PARTITION_SIZE       0x1000
/*! \brief   STB Serial partition */
#define MAX_SERIAL_NUMBER_BYTES       0x1800
/*! \brief   STB Serial number size */
#define SERIAL_NUMBER_STRING_SIZE     (11)
/*Size of FH and FH2 are same*/
#define MAX_FH_SIZE         768
#define FLASH_HEADER_PATH   "/dev/fh"
#define FLASH2_HEADER_PATH   "/dev/fh2"

#define FLASH_DBG           SYSTEM_DBG

#define FLASH_NTRY          SHIM_LOG_INTERNAL_ENTRY
#define FLASH_XIT             SHIM_LOG_INTERNAL_EXIT
#define FLASH_MSG           SHIM_LOG_DEBUG_HIGH
#define FLASH_ERR            SHIM_LOG_ERROR

#define FLASH_OPEN          open
#define FLASH_CLOSE         close
#define FLASH_READ          read
/* 
#define HDI_BCA_FAKE_IDS        0
#define HDI_BCA_MANUFACTURER_ID 1
#define HDI_BCA_MODEL_ID        2
#define HDI_BCA_HARDWARE_ID     3
#define HDI_BCA_VERSION_NO      4
#define HDI_BCA_CA_IDENT_NO     5
#define HDI_BCA_RELEASE_NO      6
#define HDI_BCA_BROADCASTER     7
*/

/**********************/
/*  GLOBAL VARIABLES  */
/**********************/
OS_EVENT *fhRead_Sem;


static char         fh_data[MAX_FH_SIZE] = {0};
static FLASH_DESCP  fh_descp = {0};


static char         fh2_data[MAX_FH_SIZE] = {0};
static FLASH_DESCP  fh2_descp = {0};

/**********************/
/*  EXTERN VARIABLES  */
/**********************/

extern HDI_STATUS getCDI_BCA_Value(unsigned long HDI_BCA_Val,unsigned long *CDI_BCA_Val);
extern HDI_STATUS  findErrorValue(int error);

/**************************/
/*  FUNCTION DEFINITIONS  */
/**************************/

void CreateFHReadSemaphone()
{
	fhRead_Sem = OSSemCreate(1);
}

HDI_STATUS HDIGetFlashDescp( void **flash_descp_p)
{
    int f_fhFD = 0;
    int rv = 0;
    unsigned long fake_bca; /* Use define used for BCA to read FH */
    HDI_STATUS status;
    UBYTE error;


    FLASH_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY, "flash_descp_p = %p\n", flash_descp_p);
    
#ifndef FLASH_SUPPORTED
    FLASH_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "Returning FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#elif !defined FLASH_ACTIVE
    FLASH_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "Returning NOT_OK");
    return NOT_OK;
#endif /*real driver*/

    /* do parameter checking here */
    if(flash_descp_p == NULL){
        FLASH_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "Returning NOT_OK");
        return PARAMETER_ERROR;
    }

    status = getCDI_BCA_Value(HDI_BCA_FAKE_IDS,&fake_bca);
    if(status != OK)
    {
        FLASH_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "Unable to retrieve BCA Value for HDI_BCA_FAKE_IDS from UserIO.cfg");
    }
    if(!fake_bca){
        OSSemPend(fhRead_Sem, 0, &error);
        f_fhFD = FLASH_OPEN(FLASH_HEADER_PATH, O_RDONLY);
        if(f_fhFD == -1)
        {
            FLASH_DBG(ALL_FEATURES,FLASH_ERR, "Flash header device open FAILED, errno = %d\n", errno);
            FLASH_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "Returning NOT_OK");
            (void)OSSemPost(fhRead_Sem); /*Release sem in case of failure in fh read*/
            return NOT_OK;
        }

        rv = FLASH_READ(f_fhFD, fh_data, MAX_FH_SIZE);
        if(rv == -1)
        {
            FLASH_DBG(ALL_FEATURES,FLASH_ERR, "reading the FH device FAILED !!, errno = %d\n", errno);
            FLASH_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "Returning NOT_OK");
            FLASH_CLOSE(f_fhFD);
            (void)OSSemPost(fhRead_Sem);
            return NOT_OK;
        }

        /*Only this parameter is updated, others are needed for background downloading only*/
        fh_descp.start_write_area = fh_data;

        /*Update the return structure*/
        *flash_descp_p = &fh_descp;

        FLASH_CLOSE(f_fhFD);
        (void)OSSemPost(fhRead_Sem);
    }
    else{
        /*Only this parameter is updated, others are needed for background downloading only */
        fh_descp.start_write_area = fh_data;

        /* Update the return structure FAKE ONES */
        *flash_descp_p = &fh_descp;
    }

    FLASH_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "Returning Ok\n");    
    return OK;
}

/******************************************************************************
 * Function    :  HDIGetFlashDescp2
 * Description :  If the dual loader or background donwloader is supported,to get the address of 
 *                      flash sector layout of the second loader or second main flash area the foreground loader
 *                     will call the below api. This function should place the address of the flash descriptor table
 *                      at the location pointer by the flash_descp_p
 * Inputs      :  none
 *                
 * Ouputs      :  void **flash_descp_p
 * Returns     :  OK on Success
 *                    NOT_OK on Failure
 ******************************************************************************/

HDI_STATUS HDIGetFlashDescp2( void **flash_descp_p)
{
    int f_fhFD = 0;
    int rv = 0;
    unsigned long fake_bca; /* Use define used for BCA to read FH */
    HDI_STATUS status;

    FLASH_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY, "flash_descp_p = %p\n", flash_descp_p);
    
#ifndef FLASH_SUPPORTED
    FLASH_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "Returning FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#elif !defined FLASH_ACTIVE
    FLASH_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "Returning NOT_OK");
    return NOT_OK;
#endif /*real driver*/

    /* do parameter checking here */
    if(flash_descp_p == NULL){
        FLASH_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "Returning NOT_OK");
        return PARAMETER_ERROR;
    }

    status = getCDI_BCA_Value(HDI_BCA_FAKE_IDS,&fake_bca);
    if(status != OK)
    {
        FLASH_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "Unable to retrieve BCA Value for HDI_BCA_FAKE_IDS from UserIO.cfg");
    }
    if(!fake_bca){
        f_fhFD = FLASH_OPEN(FLASH2_HEADER_PATH, O_RDONLY);
        if(f_fhFD == -1)
        {
            FLASH_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "Flash header device open FAILED, errno = %d\n", errno);

            status = findErrorValue(errno);

            if ( HDI_FFS_ERR_FILE_NOT_FOUND == status )
            {
                FLASH_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "Flash header device open FAILED HDI_FFS_ERR_FILE_NOT_FOUND");
                status = FEATURE_NOT_SUPPORTED;
            }
            else
            {
                FLASH_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "Flash header device open FAILED %d",status);                
                status = NOT_OK;                
            }
            
            FLASH_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "Returning NOT_OK");
            return status;
        }

        rv = FLASH_READ(f_fhFD, fh2_data, MAX_FH_SIZE);
        if(rv == -1)
        {
            FLASH_DBG(ALL_FEATURES,SHIM_LOG_ERROR, "reading the FH device FAILED !!, errno = %d\n", errno);
            FLASH_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "Returning NOT_OK");
            FLASH_CLOSE(f_fhFD);
            return NOT_OK;
        }

        /*Only this parameter is updated, others are needed for background downloading only*/
        fh2_descp.start_write_area = fh2_data;

        /*Update the return structure*/
        *flash_descp_p = &fh2_descp;

        FLASH_CLOSE(f_fhFD);
    }
    else{
        /*Only this parameter is updated, others are needed for background downloading only */
        fh2_descp.start_write_area = fh2_data;

        /* Update the return structure FAKE ONES */
        *flash_descp_p = &fh2_descp;
    }

    FLASH_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "Returning Ok\n");    
    return OK;
}
#if defined(SERIAL_NUMBER_FROM_SERIAL_PARTITION)
HDI_STATUS HDIGetSerialNumber( UBYTE *serial_number)
{
    int fd = 0,arr_idx = 0;
    static UBYTE serialaddr[MAX_SERIAL_NUMBER_BYTES] = {0};

#ifndef FLASH_SUPPORTED
    FLASH_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "Returning FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#elif !defined FLASH_ACTIVE
    FLASH_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "Returning NOT_OK");
    return NOT_OK;
#else /*real driver */
    if(serial_number == NULL)
    {
        FLASH_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "Returning PARAMETER_ERROR");
        return PARAMETER_ERROR;
    }
    fd = FLASH_OPEN("/dev/nds/serial",O_RDONLY);
    if ( fd !=-1)
    {
        FLASH_READ(fd, serialaddr, MAX_SERIAL_NUMBER_BYTES);
        for(arr_idx = 0;arr_idx< SERIAL_NUMBER_STRING_SIZE;arr_idx++)
        {
            /*We have to read serial number from serial partition.
            First 0x1000 is HDCP key. then next 20 digits are for serial number.
            First 9 digits are common.
            only last 11 digits we have to display from this 20 digits in diagnostics.
            example:-B0HSTBPN601341310666. we have to display only 01341310666*/
            FLASH_DBG(ALL_FEATURES,FLASH_MSG, "Serial number[%d] = %X\n",arr_idx,serialaddr[HDCP_PARTITION_SIZE+BOX_IDENTIFICATION_SIZE+arr_idx]);
        }
    }
    else
    {
        FLASH_DBG(ALL_FEATURES,FLASH_ERR, "\n!!!!! no Serial device!!!!!\n");
        FLASH_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "Returning FEATURE_NOT_SUPPORTED");
        return FEATURE_NOT_SUPPORTED;
    }
    FLASH_CLOSE(fd);
    memcpy_s(serial_number,SERIAL_NUMBER_STRING_SIZE,(serialaddr+HDCP_PARTITION_SIZE+BOX_IDENTIFICATION_SIZE),SERIAL_NUMBER_STRING_SIZE);
    FLASH_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "Returning OK");
    return OK;
#endif /*real driver*/
}
#endif
HDI_STATUS HDIGetBCAAddress( void **bca_address_p)
{
    HDI_STATUS      status;
    unsigned long   value;
    int             fd = 0;
    unsigned long   fake_bca;

    static unsigned char bca[MAX_BCA_BYTES] = {0};

    FLASH_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY, "bca_address_p = %p\n", bca_address_p);

#ifndef FLASH_SUPPORTED
    FLASH_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "Returning FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#elif !defined FLASH_ACTIVE
    FLASH_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "Returning NOT_OK");
    return NOT_OK;
#else /*real driver */

    /* do parameter checking here */
    if(bca_address_p == NULL)
    {
        FLASH_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "Returning PARAMETER_ERROR");
        return PARAMETER_ERROR;
    }

    status = getCDI_BCA_Value(HDI_BCA_FAKE_IDS,&fake_bca);
    if(status != OK)
    {
        FLASH_DBG(ALL_FEATURES,FLASH_ERR, "Unable to retrieve BCA Value for HDI_BCA_FAKE_IDS from UserIO.cfg");
    }

    if(fake_bca){
        FLASH_DBG(ALL_FEATURES,FLASH_MSG, "Reading BCA values from the UserIO.cfg file");
        status = getCDI_BCA_Value(HDI_BCA_MANUFACTURER_ID, &value);
        if(status != OK)
        {
            FLASH_DBG(ALL_FEATURES,FLASH_ERR, "Unable to retrieve BCA Value\n");
        }
        else
        {
	     bca[0] = (unsigned char)value;
            FLASH_DBG(ALL_FEATURES,FLASH_MSG, "BCA Manufacturer ID = %X\n",bca[0]);
        }

        status = getCDI_BCA_Value(HDI_BCA_MODEL_ID, &value);
        if(status != OK)
        {
            FLASH_DBG(ALL_FEATURES,FLASH_ERR, "Unable to retrieve BCA Value HDI_BCA_MODEL_ID\n");
        }
        else
        {
	     bca[1] = (unsigned char)value;
            FLASH_DBG(ALL_FEATURES,FLASH_MSG, "BCA Model ID = %X\n",bca[1]);
        }

        status = getCDI_BCA_Value(HDI_BCA_HARDWARE_ID, &value);
        if(status != OK)
        {
            FLASH_DBG(ALL_FEATURES,FLASH_ERR, "Unable to retrieve BCA Value HDI_BCA_HARDWARE_ID\n");
        }
        else
        {
	     bca[2] = (unsigned char)value;
            FLASH_DBG(ALL_FEATURES,FLASH_MSG, "BCA Harware ID = %X\n",bca[2]);
        }

        status = getCDI_BCA_Value(HDI_BCA_VERSION_NO, &value);
        if(status != OK)
        {
            FLASH_DBG(ALL_FEATURES,FLASH_ERR, "Unable to retrieve BCA Value HDI_BCA_VERSION_NO\n");
        }
        else
        {
	     bca[3] = (unsigned char)value;
            FLASH_DBG(ALL_FEATURES,FLASH_MSG, "BCA version_no = %X\n",bca[3]);
        }

        status = getCDI_BCA_Value(HDI_BCA_CA_IDENT_NO, &value);
        if(status != OK)
        {
            FLASH_DBG(ALL_FEATURES,FLASH_ERR, "Unable to retrieve BCA Value HDI_BCA_CA_IDENT_NO\n");
        }
        else
        {
	     bca[7] = (unsigned char)(value & 0x000000FF);
 	     bca[6] = (unsigned char)((value & 0x0000FF00) >> 8);
	     bca[5] = (unsigned char)((value & 0x00FF0000) >> 16);
	     bca[4] = (unsigned char)((value & 0xFF000000) >> 24);
           FLASH_DBG(ALL_FEATURES,FLASH_MSG, "BCA Ca_ident_no = %X\n", ((bca[4] << 24) | (bca[5] << 16) | (bca[6] << 8) | bca[7]));
        }

        status = getCDI_BCA_Value(HDI_BCA_RELEASE_NO, &value);
        if(status != OK)
        {
            FLASH_DBG(ALL_FEATURES,FLASH_ERR, "Unable to retrieve BCA Value  HDI_BCA_RELEASE_NO\n");
        }
        else
        {
	     bca[11] = (unsigned char)(value & 0x000000FF);
 	     bca[10] = (unsigned char)((value & 0x0000FF00) >> 8);
	     bca[9] = (unsigned char)((value & 0x00FF0000) >> 16);
	     bca[8] = (unsigned char)((value & 0xFF000000) >> 24);
            FLASH_DBG(ALL_FEATURES,FLASH_MSG, "BCA ReleaseNo = %X\n", ((bca[8] << 24) | (bca[9] << 16) | (bca[10] << 8) | bca[11]));
        }

        status = getCDI_BCA_Value(HDI_BCA_BROADCASTER, &value);
        if(status != OK)
        {
            FLASH_DBG(ALL_FEATURES,FLASH_ERR, "Unable to retrieve BCA Value HDI_BCA_BROADCASTER\n");
        }
        else
        {
	     bca[15] = (unsigned char)(value & 0x000000FF);
 	     bca[14] = (unsigned char)((value & 0x0000FF00) >> 8);
	     bca[13] = (unsigned char)((value & 0x00FF0000) >> 16);
	     bca[12] = (unsigned char)((value & 0xFF000000) >> 24);
            FLASH_DBG(ALL_FEATURES,FLASH_MSG, "BCA Broadcaster ID = %X\n", ((bca[12] << 24) | (bca[13] << 16) | (bca[14] << 8) | bca[15]));
        }
        *bca_address_p = &bca;
    }
    else{
        fd = FLASH_OPEN("/dev/bca",O_RDONLY);
        if(fd !=-1)
        {
            FLASH_READ(fd, bca, MAX_BCA_BYTES);
        }
        else
        {
            FLASH_DBG(ALL_FEATURES,FLASH_ERR, "\n!!!!! no BCA device!!!!!\n");
            FLASH_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "Returning FEATURE_NOT_SUPPORTED");
            return FEATURE_NOT_SUPPORTED;
        }

        FLASH_DBG(ALL_FEATURES,FLASH_MSG, "Reading BCA values from the BCA device");
        FLASH_DBG(ALL_FEATURES,FLASH_MSG, "BCA Manufacturer ID = %X\n", bca[0]);
        FLASH_DBG(ALL_FEATURES,FLASH_MSG, "BCA Model ID = %X\n", bca[1]);
        FLASH_DBG(ALL_FEATURES,FLASH_MSG, "BCA Harware ID= %X\n", bca[2]);
        FLASH_DBG(ALL_FEATURES,FLASH_MSG, "BCA version_no = %X\n", bca[3]);
        FLASH_DBG(ALL_FEATURES,FLASH_MSG, "BCA Ca_ident_no = %X\n", 
                            ((bca[7] << 24) | (bca[6] << 16) | (bca[5] << 8) | bca[4]));
        FLASH_DBG(ALL_FEATURES,FLASH_MSG, "BCA ReleaseNo = %X\n", 
                            ((bca[11] << 24) | (bca[10] << 16) | (bca[9] << 8) | bca[8]));
        FLASH_DBG(ALL_FEATURES,FLASH_MSG, "BCA Broadcaster ID = %X\n", 
                            ((bca[15] << 24) | (bca[14] << 16) | (bca[13] << 8) | bca[12]));

        /*Close the FD*/
        FLASH_CLOSE(fd);
        *bca_address_p = bca;
    }
    
    FLASH_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "Returning OK");
    return OK;
#endif /*real driver*/
}

HDI_STATUS HDIEraseSector(UBYTE *flash_data_p, ULONG authorisation)
{
    FLASH_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY, "flash_data_p = %p, auth = %d\n", flash_data_p, authorisation);
    
#ifndef FLASH_SUPPORTED
    FLASH_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "Returning FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#elif !defined FLASH_ACTIVE
    FLASH_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "Returning NOT_OK");
    return NOT_OK;
#else /*real driver */

/* do parameter checking here */
    if(flash_data_p == NULL){
        FLASH_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "Returning PARAMETER_ERROR");
        return PARAMETER_ERROR;
    }
/* insert CDI stuff here */
    FLASH_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "Returning OK");
    return OK;
#endif /*real driver*/
}

HDI_STATUS HDIProgramFlash(UBYTE *flash_data_p, UBYTE *source_data_p, ULONG length, ULONG authorisation)
{
    FLASH_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY, "flash_data_p = %p, length = %d, auth = %d\n",
                    flash_data_p, length, authorisation);

#ifndef FLASH_SUPPORTED
    FLASH_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "Returning FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#elif !defined FLASH_ACTIVE
    FLASH_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "Returning NOT_OK");
    return NOT_OK;
#else /*real driver */

/* do parameter checking here */
    if(flash_data_p == NULL){
        FLASH_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "Returning PARAMETER_ERROR");
        return PARAMETER_ERROR;
    }
    if(source_data_p == NULL){
        FLASH_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "Returning PARAMETER_ERROR");
        return PARAMETER_ERROR;
    }

/* insert CDI stuff here */
    FLASH_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "Returning OK");
    return OK;
#endif /*real driver*/
}

HDI_STATUS HDIGetFlashAuthorisation(ULONG *authorisation_p)
{
    FLASH_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY, "authorisation_p = %p\n", authorisation_p);

#ifndef FLASH_SUPPORTED
    FLASH_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "Returning FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#elif !defined FLASH_ACTIVE
    FLASH_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "Returning NOT_OK");
    return NOT_OK;
#else /*real driver */

/* do parameter checking here */
    if(authorisation_p == NULL){
        FLASH_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "Returning PARAMETER_ERROR");
        return PARAMETER_ERROR;
    }

/* insert CDI stuff here */
    FLASH_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "Returning OK");
    return OK;
#endif /*real driver*/
}

HDI_STATUS HDIGetFlashFilingDescp( void **flash_descp_p)
{
    FLASH_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY, "flash_descp_p = %p\n", flash_descp_p);

#ifndef FLASH_SUPPORTED
    FLASH_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "Returning FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#elif !defined FLASH_ACTIVE
    FLASH_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "Returning NOT_OK");
    return NOT_OK;
#else /*real driver */

/* do parameter checking here */
    if(flash_descp_p == NULL){
        FLASH_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "Returning PARAMETER_ERROR");
        return PARAMETER_ERROR;
    }

/* insert CDI stuff here */
    FLASH_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "Returning OK");
    return OK;
#endif /*real driver*/
}
