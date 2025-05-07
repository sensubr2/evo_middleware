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
*  Task/Module Name    : Download
*  File Name           : dlddca.c
*  Author              : David Cox
*  Originated          : dca.c
*
*  Description         : DCA access routines
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.6  $$Author:   bharathirajak  $$Date:   May 31 2007 17:12:20  $
*
******************************************************************************/

/* General includes */
#include "type.h"

/* HDI includes */
#include "hditype.h"
#include "hdinvram.h"

/* API includes */
#include "apitype.h"

/* Intermodule includes */
#include "nvmcore.h"

/* Intramodule includes */
#include "dldcrc.h"
#include "dldendn.h"
#include "dlddca.h"

/* DCA byte/bit definitions */
#define ACTIVE_FLASH_BIT                (0x40)
#define FLASH0_CODE_VALID               (0x01)
#define FLASH1_CODE_VALID               (0x02)

#define NEITHER_FLASH_CODE_USERS        (0x00)
#define FLASH0_CODE_USERS               (0x04)
#define FLASH1_CODE_USERS               (0x08)
#define BOTH_FLASH_CODE_USERS           (FLASH0_CODE_USERS | FLASH1_CODE_USERS)

#define FLASH0_HEADER_VALID             (0x10)
#define FLASH1_HEADER_VALID             (0x20)

/* not currently used, see dbs_dca for usage
#define DEFAULT_BYTE_VALUE              (0xff)
#define DEFAULT_ACTIVE_FLASH_BYTE       (FLASH0_CODE_USERS | FLASH1_CODE_USERS)
*/

#define PERMISSION_NOT_GRANTED          (0x01)

typedef struct
{
        UBYTE           active_flash;
        UBYTE           boot_error;
        UBYTE           dld_status;
        SERVICE_REF     dld_service;
        UBYTE           rsrvd1;
        UBYTE           rsrvd2;
        UBYTE           rsrvd3;
        ULONG           dca_crc;
} DLD_DCA;

static void SysReadDca(DLD_DCA *dld_dca);
/*
not currently used
static void SysWriteDca(DLD_DCA *dld_dca);
*/
static void SysWriteNewDca(DLD_DCA *dld_dca);
static void GetServiceRef(UBYTE *ptr_sref, SERVICE_REF *serv_ref, USHORT *bytes_used);
static void GetDldDca(UBYTE *ptr_dca, DLD_DCA *dld_dca, USHORT *bytes_used);
static void PutServiceRef(SERVICE_REF *serv_ref, UBYTE *ptr_sref, USHORT *bytes_used);
static void PutDldDca(DLD_DCA *dld_dca, UBYTE *ptr_dca, USHORT *bytes_used);

/***************************************************************************
 Function Name	: GetServiceRef
 Description	: Obtain SERVICE_REF from local DCA, endian independent
 Pre         	: None
 Post           : SERVICE_REF obtained
 Parameters:    : ptr_sref is the first byte of the service ref
                  serv_ref is the obtained service ref
                  bytes_used is the number of bytes used from ptr_sref
 Global Effects : None
 Returns:       : None
 ***************************************************************************/

static void GetServiceRef(UBYTE *ptr_sref, SERVICE_REF *serv_ref, USHORT *bytes_used)
{
  USHORT bytes = 0;

  GetUshortFromTwoUbytes(ptr_sref[bytes], ptr_sref[bytes+1], &serv_ref->service_id);
  bytes += 2;

  GetUshortFromTwoUbytes(ptr_sref[bytes], ptr_sref[bytes+1], &serv_ref->transport_stream_id);
  bytes += 2;

  GetUshortFromTwoUbytes(ptr_sref[bytes], ptr_sref[bytes+1], &serv_ref->original_network_id);
  bytes += 2;

  *bytes_used = bytes;
}

/***************************************************************************
 Function Name	: GetDldDca
 Description	: Obtain DLD_DCA from local dca, endian independent
 Pre         	: None
 Post           : DLD_DCA obtained
 Parameters:    : ptr_dca is the first byte of the dca
                  dld_dca is the obtained download dca
                  bytes_used is the number of bytes used from ptr_dca
 Global Effects : None
 Returns:       : None
 ***************************************************************************/

static void GetDldDca(UBYTE *ptr_dca, DLD_DCA *dld_dca, USHORT *bytes_used)
{
  USHORT bytes = 0;

  dld_dca->active_flash = ptr_dca[bytes++];
  dld_dca->boot_error   = ptr_dca[bytes++];
  dld_dca->dld_status   = ptr_dca[bytes++];

  GetServiceRef(&ptr_dca[bytes], &dld_dca->dld_service, bytes_used);
  bytes += *bytes_used;

  dld_dca->rsrvd1 = ptr_dca[bytes++];
  dld_dca->rsrvd2 = ptr_dca[bytes++];
  dld_dca->rsrvd3 = ptr_dca[bytes++];

  GetUlongFromFourUbytes(ptr_dca[bytes], ptr_dca[bytes+1],
                         ptr_dca[bytes+2], ptr_dca[bytes+3],
                         &dld_dca->dca_crc);
  bytes += 4;

  *bytes_used = bytes;
}

/***************************************************************************
 Function Name	: PutServiceRef
 Description	: copy SERVICE_REF into local DCA, endian independent
 Pre         	: None
 Post           : SERVICE_REF copied
 Parameters:    : serv_ref is the service ref to be copied
                  ptr_sref is the first byte of the service ref
                  bytes_used is the number of bytes used in ptr_sref
 Global Effects : None
 Returns:       : None
 ***************************************************************************/

static void PutServiceRef(SERVICE_REF *serv_ref, UBYTE *ptr_sref, USHORT *bytes_used)
{
  USHORT bytes = 0;

  PutUshortIntoTwoUbytes(serv_ref->service_id,
                         &ptr_sref[bytes], &ptr_sref[bytes+1]);
  bytes += 2;

  PutUshortIntoTwoUbytes(serv_ref->transport_stream_id,
                         &ptr_sref[bytes], &ptr_sref[bytes+1]);
  bytes += 2;

  PutUshortIntoTwoUbytes(serv_ref->original_network_id,
                         &ptr_sref[bytes], &ptr_sref[bytes+1]);
  bytes += 2;

  *bytes_used = bytes;
}

/***************************************************************************
 Function Name	: PutDldDca
 Description	: Copy DLD_DCA into local dca, endian independent
 Pre         	: None
 Post           : DLD_DCA copied into local dca
 Parameters:    : dld_dca is the download dca to be copied
                  ptr_dca is the first byte of the dca
                  bytes_used is the number of bytes used in ptr_dca
 Global Effects : None
 Returns:       : None
 ***************************************************************************/

static void PutDldDca(DLD_DCA *dld_dca, UBYTE *ptr_dca, USHORT *bytes_used)
{
  USHORT bytes = 0;

  ptr_dca[bytes++] = dld_dca->active_flash;
  ptr_dca[bytes++] = dld_dca->boot_error;
  ptr_dca[bytes++] = dld_dca->dld_status;

  PutServiceRef(&dld_dca->dld_service, &ptr_dca[bytes], bytes_used);
  bytes += *bytes_used;

  ptr_dca[bytes++] = dld_dca->rsrvd1;
  ptr_dca[bytes++] = dld_dca->rsrvd2;
  ptr_dca[bytes++] = dld_dca->rsrvd3;

  PutUlongIntoFourUbytes(dld_dca->dca_crc,
                         &ptr_dca[bytes], &ptr_dca[bytes+1],
                         &ptr_dca[bytes+2], &ptr_dca[bytes+3]);
  bytes += 4;

  *bytes_used = bytes;
}

/***************************************************************************
 Function Name	: SysReadDca
 Description	: Reads the DCA from NVRAM using a 'system' routine
 Pre         	: NVRAM is accessible
 Post           : DCA from NVRAM is read into dca_contents
 Parameters:    : dca_contents is used to store the DCA read from NVRAM
 Global Effects : None
 Returns:       : None
 ***************************************************************************/

static void SysReadDca(DLD_DCA *dld_dca)
{
  UBYTE dca_contents[NVM_LEN_DCA];
  USHORT bytes_used;

 (void)NVM_ReadDataFromCoreArea(NVM_DCA_BASE, NVM_LEN_DCA, &dca_contents[0]);
  GetDldDca(dca_contents, dld_dca, &bytes_used);
}

/***************************************************************************
 Function Name	: SysWriteDca
 Description	: Write to both copies of the DCA the DCA stored in dca_contents
 Pre         	: NVRAM is accessible
 Post           : Both copies of the DCA are overwritten with dca_contents
 Parameters:    : dca_contents contains the DCA to be written to NVRAM
 Global Effects : DCA is overwritten
 Returns:       : None
 ***************************************************************************/
/*
not currently used
static void SysWriteDca(DLD_DCA *dld_dca)
{
  UBYTE dca_contents[NVM_LEN_DCA];
  USHORT bytes_used;

  PutDldDca(dld_dca, dca_contents, &bytes_used);

  NVM_WriteDataToCoreArea(NVM_DCA_BASE, NVM_LEN_DCA, &dca_contents[0]);
  NVM_WriteDataToCoreArea(NVM_DCA2_BASE, NVM_LEN_DCA, &dca_contents[0]);

}
*/
/***************************************************************************
 Function Name	: SysWriteNewDca
 Description	: A new DCA is written to NVRAM with its recalculated CRC
 Pre         	: DCA has been altered with valid data
 Post           : New DCA written to NVRAM
 Parameters:    : dca_contents contains the altered DCA
 Global Effects : DCA is overwritten
 Returns:       : None
 ***************************************************************************/

static void SysWriteNewDca(DLD_DCA *dld_dca)
{
  UBYTE dca_contents[NVM_LEN_DCA];
  ULONG crc;
  USHORT bytes_used;

  PutDldDca(dld_dca, dca_contents, &bytes_used);

  CalculateCrc(dca_contents, (ULONG)NVM_LEN_DCA-4, &crc);
  StoreCrc(dca_contents, (ULONG)NVM_LEN_DCA-4, crc);

  (void)NVM_WriteDataToCoreArea(NVM_DCA_BASE, NVM_LEN_DCA, &dca_contents[0]);
  (void)NVM_WriteDataToCoreArea(NVM_DCA2_BASE, NVM_LEN_DCA, &dca_contents[0]);
}

/***************************************************************************
 Function Name  : SetDcaValidInactiveFlash
 Description    : Set DCA Valid Inactive Flash bit to indicate whether there
                  is valid or invalid software present in the inactive flash
                  chip
 Pre            : There is new software in the inactive flash chip that has
                  checked to see whether it is valid or invalid
 Post           : DCA updated with the status of the software in the inactive
                  flash chip
 Parameters:    : valid_software is the result of checking the inactive flash
 Global Effects : DCA in NVRAM is updated
 Returns:       : None
 ***************************************************************************/

void SetDcaValidInactiveFlash(BOOLEAN inactive_flash_sw_valid)
{
  UBYTE active_flash;
  DLD_DCA dca;

  SysReadDca(&dca);
  active_flash = (UBYTE)(dca.active_flash & ACTIVE_FLASH_BIT);

  if (active_flash == 0)
  {
    if (inactive_flash_sw_valid == TRUE)
    {
      dca.active_flash |= FLASH1_CODE_VALID;
      dca.active_flash |= FLASH1_HEADER_VALID;
    }
    else
    {
      dca.active_flash &= (~(FLASH1_CODE_VALID) & 0xff);
      dca.active_flash &= (~(FLASH1_HEADER_VALID) & 0xff);
    }
  }
  else
  {
    if (inactive_flash_sw_valid == TRUE)
    {
      dca.active_flash |= FLASH0_CODE_VALID;
      dca.active_flash |= FLASH0_HEADER_VALID;
    }
    else
    {
      dca.active_flash &= (~(FLASH0_CODE_VALID) & 0xff);
      dca.active_flash &= (~(FLASH0_HEADER_VALID) & 0xff);
    }
  }

  SysWriteNewDca(&dca);
}

/***************************************************************************
 Function Name  : SwitchDcaActiveFlash
 Description    : Switch the active flash chip in the DCA
 Pre            : The Active Flash chip in the DCA should only be switched
                  immediately before resetting the IRD
 Post           : The DCA is updated to reflect the new active flash chip
 Parameters:    : None
 Global Effects : The active flash in the DCA in NVRAM is switched
 Returns:       : None
 ***************************************************************************/

void SwitchDcaActiveFlash(void)
{
  DLD_DCA dca;
  UBYTE active_flash;

  SysReadDca(&dca);
  active_flash = (UBYTE)(dca.active_flash & ACTIVE_FLASH_BIT);

  if (active_flash == 0) /* Switch from first to second flash chip */
  {
    dca.active_flash |= ACTIVE_FLASH_BIT;  /* Set bit */
  }
  else  /* Switch from second to first flash chip */
  {
    dca.active_flash &= (~ACTIVE_FLASH_BIT); /* Clear bit */
  }

  dca.active_flash |= (BOTH_FLASH_CODE_USERS); /* ensure user ownership */

  SysWriteNewDca(&dca);
}

/***************************************************************************
 Function Name  : SetDcaUserPermissionGranted
 Description    : Set DCA dld_status flag permission granted bit to indicate
                  whether the users permission for a download has been granted
 Pre            : User has granted permission or users permission has expired
                  (users permission is only valid for one successful download)
 Post           : DCA updated to indicate users permission
 Parameters:    : permission_granted is the users permission
 Global Effects : DCA in NVRAM is updated
 Returns:       : None
 ***************************************************************************/

void SetDcaUserPermissionGranted(BOOLEAN permission_granted)
{
  DLD_DCA dca;

  SysReadDca(&dca);

  if (permission_granted != TRUE)
  {
    dca.dld_status |= PERMISSION_NOT_GRANTED;
  }
  else
  {
    dca.dld_status &= (~(PERMISSION_NOT_GRANTED) & 0xff);
  }

  SysWriteNewDca(&dca);
}

/***************************************************************************
 Function Name  : GetDcaUserPermissionGranted
 Description    : Check DCA dld_status flag permission granted bit to see
                  whether the users permission for a download has been granted
 Pre            : None
 Post           : permission_granted = TRUE if users permission has been granted
                                     = FALSE otherwise
 Parameters:    : permission_granted is the users permission
 Global Effects : None
 Returns:       : None
 ***************************************************************************/

void GetDcaUserPermissionGranted(BOOLEAN *permission_granted)
{
  DLD_DCA dca;

  SysReadDca(&dca);

  if (dca.dld_status & PERMISSION_NOT_GRANTED)
  {
    *permission_granted = FALSE;
  }
  else
  {
    *permission_granted = TRUE;
  }
}

void GetDcaActiveFlashChip(UBYTE *active_flash)
{
  DLD_DCA dca;

  SysReadDca(&dca);

  *active_flash = (UBYTE)((dca.active_flash & ACTIVE_FLASH_BIT)
                           == ACTIVE_FLASH_BIT);
}
