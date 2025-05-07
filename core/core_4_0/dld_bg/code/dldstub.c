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
*  Task/Module Name    : Download Stub Functions
*  File Name           : dldstub.c
*  Author              : N. D. Holt
*  Originated          :
*
*  Description         : This file contains stubbed functions which are relevant
*                      : only to the Download Task Module Test Harness
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.3  $$Author:   COXD  $$Date:   May 29 1997 14:19:50  $
*
******************************************************************************/

#ifdef DLD_MTH

    #include "type.h"
    #include "apitype.h"
    #include "hditype.h"
    #include "corejump.h"
    #include "dldflash.h"
    #include "nvmcore.h"

    #include "dldtype.h"
    #include "dld_emm.h"
    #include "dldendn.h"
    #include "dldcrc.h"
    #include "dldstub.h"

    TTL_FLASH   active_flash_area;
    TTL_FLASH   inactive_flash_area;

    /* database access control class */

    typedef struct db_access_control
    {
        void *table;
        void *sub_table;
        void *section;
        UBYTE segment_day_offset;
        UBYTE current_segment;
    } DB_ACCESS_CONTROL;

    extern UBYTE pmt_area[1024];
    extern UBYTE cdt_area[4096];

    extern UBYTE pmt_set;
    extern UBYTE cdt_set;

    extern FILE *test_results_file_handle;

    /***************************************************************************
     Function Name  : R_EraseSector
     Description    : Erase a sector by calling an external function
     Pre            : External function to erase sector is available
                      address is non-null and is in the inactive flash chip
     Post           : Sector containing address is erased
     Parameters:    : addr is an address in the sector of the inactive flash to
                      be erased
     Global Effects : Sector in inactive flash chip is erased
     Returns:       : FLASH_ERASE_SUCCESS if the sector was erased
                      FLASH_ERASE_FAILURE otherwise
     ***************************************************************************/

    HDI_STATUS R_EraseSector(UBYTE *addr, ULONG authorisation)
    {
      STATUS status;

      status = HDIWP_FLASH_ERASE_SUCCESS;
  

      return status;
    }

    /***************************************************************************
     Function Name  : R_ProgramFlash
     Description    : Program flash chip at address given with a block of data
                      by calling an external function
     Pre            : External function to program flash is available
                      address, flash address are non-null, length is non-zero
                      flash address is in the inactive flash chip
     Post           : block of data programmed into flash
     Parameters:    : flash_addr is the address in the inactive flash chip to
                      start programming from
                      addr is the address of the first byte in the block of data
                      length is the number of bytes to be programmed
     Global Effects : block of data programmed into flash
     Returns:       : OK if programming was successful,
                      NOT_OK otherwise
     ***************************************************************************/

    HDI_STATUS R_ProgramFlash(UBYTE *flash_addr, 
                          UBYTE *addr, 
                          ULONG length, 
                          ULONG authorisation)
    {
      HDI_STATUS status;
      
      fprintf(test_results_file_handle,"!\n! R_ProgramFlash ... \n");
      
      fprintf(test_results_file_handle,
              "!      ... Programming %d bytes of data to %p\n",
              length, flash_addr);
              
      fprintf(test_results_file_handle,
              "!      ... Authorisation : %#lx\n!\n\n",
              authorisation);

      if ((ULONG)flash_addr < (ULONG)INACTIVE_HEADER_ADDR || (ULONG)flash_addr > (ULONG)INACTIVE_FLASH_TOP)
      {
        status = NOT_OK;
      }
      else
      {
        if (((ULONG)flash_addr + (length-1)) > (ULONG)INACTIVE_FLASH_TOP )
        {
          status = NOT_OK;
        }
        else
        {
          memcpy(flash_addr, addr, (size_t)length);
          status = OK;
        }
      }

      return status;
    }

    /***************************************************************************
     Function Name  : R_EraseInactiveFlash
     Description    : Erase all the unprotected sectors in the inactive flash chip
                      by calling an external function
     Pre            : Authorisation must be valid
                      External function is available
     Post           : All unprotected sectors in inactive flash chip erased
     Parameters:    : Authorisation
     Global Effects : All unprotected sectors in inactive flash chip erased
     Returns:       : FLASH_ERASE_SUCCESS if sectors have been erased,
                      FLASH_ERASE_FAILURE otherwise                  
     ***************************************************************************/

    HDI_STATUS R_EraseInactiveFlash(ULONG authorisation)
    {
      STATUS status;

      memset(INACTIVE_HEADER_ADDR, 0xffff ,sizeof(RW_FLASH));
      status = OK;

      return status;
    }

    /***************************************************************************
     Function Name  : R_FlashAuthorise
     Description    : Get flash programming/erasing key from external function
     Pre            : External function is available
     Post           : Authorisation key acquired
     Parameters:    : Authorisation
     Global Effects : None
     Returns:       : SUCCESS_STATUS
     ***************************************************************************/

    HDI_STATUS R_FlashAuthorise(ULONG *authorisation)
    {

      *authorisation = 0xaaaaaaaaL;

      return (SUCCESS_STATUS);
    }

    /***************************************************************************
     Function Name  : ReadFlashHeader
     Description    : Read header from flash chip
     Pre            : None
     Post           : Flash header read from flash chip
     Parameters:    : ptr_flash is the address of the flash header to be read
                      flash_hdr is the flash header read
     Global Effects : None
     Returns:       : FLASH_HEADER_VALID if flash header is valid
                      FLASH_HEADER_INVALID otherwise
     ***************************************************************************/

    STATUS ReadFlashHeader(UBYTE *ptr_flash, FLASH_HDR *flash_hdr)
    {
      UBYTE bytes = 0;
      BYTE *ptr_flash2;
      STATUS status;

      ptr_flash2 = (BYTE *)ptr_flash;

      GetUwordFromTwoUbytes(ptr_flash[bytes], ptr_flash[bytes+1], 
                          &flash_hdr->software_version_id);
      bytes += 2;

      flash_hdr->download_version_id = ptr_flash[bytes++];

      GetUlongFromFourUbytes(ptr_flash2[bytes], ptr_flash2[bytes+1], 
                             ptr_flash2[bytes+2], ptr_flash2[bytes+3], 
                             &flash_hdr->init_addr);
      bytes += 4;

      GetUlongFromFourUbytes(ptr_flash[bytes], ptr_flash[bytes+1], 
                           ptr_flash[bytes+2], ptr_flash[bytes+3], 
                           &flash_hdr->software_crc);
      bytes += 4;

      GetUlongFromFourUbytes(ptr_flash[bytes], ptr_flash[bytes+1], 
                           ptr_flash[bytes+2], ptr_flash[bytes+3], 
                           &flash_hdr->software_length);
      bytes += 4;

      flash_hdr->driver_version = ptr_flash[bytes++];

      bytes = (UBYTE)(FLASH_HEADER_LENGTH-4); /* position of flash crc */

      GetUlongFromFourUbytes(ptr_flash[bytes], ptr_flash[bytes+1], 
                           ptr_flash[bytes+2], ptr_flash[bytes+3], 
                           &flash_hdr->flash_header_crc);
      bytes += 4;

      if (ValidateCrc(ptr_flash, 
                      (ULONG)(FLASH_HEADER_LENGTH-4),
                      flash_hdr->flash_header_crc) == TRUE)
      {
        status = FLASH_HEADER_VALID;
      }
      else
      {
        status = FLASH_HEADER_INVALID;
        fprintf(test_results_file_handle, "ReadFlashHeader ...\n");
        fprintf(test_results_file_handle, "The Return Status from ValidateCrc was FLASH_HEADER_INVALID\n\n");
      }

      return (status);
    }

    /***************************************************************************
     Function Name  : WriteFlashHeader
     Description    : Write flash header to inactive flash chip
     Pre            : Flash must have been previously erased
                      Authorisation is valid
     Post           : Flash header written to inactive flash chip
     Parameters:    : flash_hdr is the flash header to be written
     Global Effects : Flash header written to inactive flash chip
     Returns:       : OK if write was sucessful
                      NOT_OK if write was unsuccessful
     ***************************************************************************/

    STATUS WriteFlashHeader(FLASH_HDR *flash_hdr, ULONG authorisation)
    {
      UBYTE flash_hdr_buffer[FLASH_HEADER_LENGTH];
      BYTE *flash_hdr_buffer2;
      UBYTE bytes;
      ULONG crc;
      STATUS status = NOT_OK;

      flash_hdr_buffer2 = (BYTE *)&flash_hdr_buffer[0];

      for (bytes = 0; bytes < FLASH_HEADER_LENGTH; bytes++) /* initialise buffer */
      {
        flash_hdr_buffer[bytes] = 0xff;
      }

      bytes = 0;

      PutUwordIntoTwoUbytes(flash_hdr->software_version_id, 
                          &flash_hdr_buffer[bytes], &flash_hdr_buffer[bytes+1]);
      bytes += 2;

      flash_hdr_buffer[bytes++] = flash_hdr->download_version_id;

      PutLongIntoFourBytes(flash_hdr->init_addr, 
                           &flash_hdr_buffer2[bytes], &flash_hdr_buffer2[bytes+1], 
                           &flash_hdr_buffer2[bytes+2], &flash_hdr_buffer2[bytes+3]);
      bytes += 4;

      PutUlongIntoFourUbytes(flash_hdr->software_crc, 
                           &flash_hdr_buffer[bytes], &flash_hdr_buffer[bytes+1], 
                           &flash_hdr_buffer[bytes+2], &flash_hdr_buffer[bytes+3]);
      bytes += 4;

      PutUlongIntoFourUbytes(flash_hdr->software_length, 
                           &flash_hdr_buffer[bytes], &flash_hdr_buffer[bytes+1], 
                           &flash_hdr_buffer[bytes+2], &flash_hdr_buffer[bytes+3]);
      bytes += 4;

      flash_hdr_buffer[bytes++] = flash_hdr->driver_version;

      CalculateCrc(flash_hdr_buffer, (ULONG)FLASH_HEADER_LENGTH-4, &crc);
      StoreCrc(flash_hdr_buffer, (ULONG)FLASH_HEADER_LENGTH-4, crc); /* new crc */

      status = R_ProgramFlash((UBYTE *)(INACTIVE_HEADER_ADDR), 
                               flash_hdr_buffer, 
                               FLASH_HEADER_LENGTH, 
                               authorisation);
 
      return (status);
    }

    /***************************************************************************
     Function Name  : ValidateFlash
     Description    : Validate flash
     Pre            : None
     Post           : Flash is validated
     Parameters:    : ptr_flash is the address of the flash header to be validated
     Global Effects : None
     Returns:       : FLASH_VALID if the flash is valid
                      FLASH_INVALID if the flash is invalid
                      FLASH_HEADER_VALID if the flash header is valid
                      FLASH_HEADER_INVALID if the flash header is invalid
     ***************************************************************************/

    STATUS ValidateFlash(UBYTE *ptr_flash)
    {
      FLASH_HDR flash_hdr;
      STATUS status;

      status = ReadFlashHeader(ptr_flash, &flash_hdr);

      if (status == FLASH_HEADER_VALID)
      {
        if (ValidateCrc(ptr_flash+FLASH_HEADER_LENGTH, 
                        flash_hdr.software_length, 
                        flash_hdr.software_crc) == TRUE)
        {
          status = FLASH_VALID;
        }
        else
        {
          status = FLASH_INVALID;
        }
      }

      return (status);
    }

    /***************************************************************************
     Function Name  : RebootIrd
     Description    : Resets the IRD processor, code from the flash chip
                      marked as active in the DCA (Download Configuration Area)
                      runs following the reset.
    
     Pre            : 
     Post           : The IRD has been rebooted.
     Parameters:    :
     Global Effects : Reboots IRD
     Returns:       : None
     ***************************************************************************/

    HDI_STATUS HDIResetSTB(void)
    { 
        fprintf(test_results_file_handle, "HDIResetSTB\n\n");

        return( OKAY );
    }

    /***************************************************************************
     Function Name  : LockDbmTable
     Description    : 
    
     Pre            : 
     Post           : 
     Parameters:    :
     Global Effects : 
     Returns:       : 
     ***************************************************************************/

     STATUS LockDbmTable(TABLE_TYPE table_type, USHORT table_id, 
                        UBYTE section_number, 
                        DB_ACCESS_CONTROL *access, UBYTE **data)
    {
        STATUS status;
 
        fprintf(test_results_file_handle, "-\n- LockDbmTable Stub Routine\n-\n");

        if ( table_type == (TABLE_TYPE)PMT )
        {
            if (pmt_set == NOT_SET)
            {
                FillPMT("dflt_pmt.dat");
            }
            
            *data = &pmt_area[0];

            status = DBM_TABLE_LOCKED;
        }
        else
        {
            if ( table_type = (TABLE_TYPE)CDT )
            {
                if (cdt_set == NOT_SET)
                {
                    FillCDT("dflt_cdt.dat");
                }
                
                *data = &cdt_area[0];

                status = DBM_TABLE_LOCKED;
            }
            else
            {
                status = DBM_TABLE_LOST;
            }
        }

        access = NULL;

        return (status);
    }

    /***************************************************************************
     Function Name  : UnlockDbmTable
     Description    : 
    
     Pre            : 
     Post           : 
     Parameters:    :
     Global Effects : 
     Returns:       : 
     ***************************************************************************/
 
     STATUS UnlockDbmTable(DB_ACCESS_CONTROL *access)
    {
        STATUS status;
 
        fprintf(test_results_file_handle,
                "-\n- UnlockDbmTable Stub Routine - Return Status Ignored\n-\n");

        status = NOT_OKAY;
 
        return (status);
    }

    /***************************************************************************
     Function Name  : Check Signature
     Description    : Dummy Routine to "perform" the Fiat Shamir Signature Check
    
     Pre            : 
     Post           : 
     Parameters:    :
     Global Effects : 
     Returns:       : 
     ***************************************************************************/
 
     STATUS CheckSignature(UBYTE *data, UBYTE modulus, USHORT length)
     { 
    
        return(SUCCESS_STATUS);
     }

    /***************************************************************************
     Function Name  : Get Ird Type
     Description    : Dummy Routine to return the Ird Type to Download
    
     Pre            : 
     Post           : 
     Parameters:    :
     Global Effects : 
     Returns:       : 
     ***************************************************************************/
     
     void GetIrdType(RX_TYPE *rx_type)
     { 
        
        rx_type->manufacturer_id    = ((TTL_FLASH *)ACTIVE_FLASH_BASE)->rx_type.manuf_id;
        rx_type->model_id           = ((TTL_FLASH *)ACTIVE_FLASH_BASE)->rx_type.mdl_type;
        rx_type->hardware_id        = ((TTL_FLASH *)ACTIVE_FLASH_BASE)->rx_type.hdw_type;
        
        return;
     }

    /***************************************************************************
     Function Name  : DldErrorReportStub
     Description    : Reports the Contents of the Download Diagnostics Area
    
     Pre            : None
     Post           : None.
     Parameters:    : 
     Global Effects : None
     Returns:       : None
     ***************************************************************************/

    void DldErrorReportStub(DLD_DIAGNOSTIC *dld_diagnostic, char *func)
    {
        char *calling_func[] = {"SetDiagnosticStatus",
                                "SetDiagnosticPercentage"};
        
        char *current_status[] =   {"DLD_IDLE",
                                    "DLD_RUNNING",
                                    "DLD_ABORTED",
                                    "DLD_WAIT_USER",
                                    "DLD_WAIT_SERVICE",
                                    "DLD_WAIT_SECTION",
                                    "DLD_FINISHED"};
                                
        char *error_level[] =  {"DLD_UNRECOVERABLE_ERROR",
                                "DLD_RECOVERABLE_ERROR",
                                "DLD_NO_ERROR_LEVEL"};
                                
        char *error_type[] =   {"DLD_GENERAL_ERROR",
                                "DLD_SECTION_ERROR",
                                "DLD_PMT_ERROR",
                                "DLD_CDS_ERROR",
                                "DLD_NO_ERROR_TYPE"};
                                
        char *error_desc[] =   {"DLD_NO_ERROR",
                                "DLD_CODE_VERIFICATION_FAILURE",
                                "DLD_PROGRAM_FLASH_FAILURE",
                                "DLD_UNEXPECTED_OS_MESSAGE",
                                "DLD_UNEXPECTED_RETURN",
                                "DLD_UNEXPECTED_EVENT",
                                "DLD_TIMER_NOT_AVAILABLE",
                                "DLD_TIMED_OUT",
                                "DLD_SWITCH_NO_VERSION",
                                "DLD_ALREADY_IN_FLASH",
                                "DLD_NO_INACTIVE_CODE",
                                "DLD_CANNOT_LOCK_SECTION",
                                "DLD_DESC_NOT_FOUND",
                                "DLD_INVALID_HEADER",
                                "DLD_SECTION_UNAVAILABLE",
                                "DLD_CODE_STREAM_NOT_FOUND",
                                "DLD_NOT_IN_SERVICE",
                                "DLD_CDS_INVALID_CDS",
                                "DLD_INCORRECT_DLD_RECEIVED",
                                "DLD_SOFTWARE_SIZE_INVALID",
                                "DLD_SW_DESC_INCONSISTENT",
                                "DLD_CDB_SECTION_NOT_FOUND",
                                "DLD_INVALID_SIGNATURE",
                                "DLD_NO_ERROR_NUMBER"};

        fprintf(test_results_file_handle, "\nDldErrorReportStub has been called by %s\n\n",func);

        if (strcmp(func, calling_func[0]) == 0)
        {
            fprintf(test_results_file_handle, "Current Status       = %s\n\n",
                    current_status[dld_diagnostic->current_status]);
        }

        else if (strcmp(func, calling_func[1]) == 0)
        {
        fprintf(test_results_file_handle, "Percentage Dld       = %d\n\n",
                dld_diagnostic->percentage_dld);
        }

        else
        {
            fprintf(test_results_file_handle, "Current Status       = %s\n",
                    current_status[dld_diagnostic->current_status]);

            fprintf(test_results_file_handle, "Error Level          = %s\n",
                    error_level[dld_diagnostic->last_dld_error.error_level]);        
    
            fprintf(test_results_file_handle, "Error Type           = %s\n",
                    error_type[dld_diagnostic->last_dld_error.error_type]);        
    
            fprintf(test_results_file_handle, "Error Description    = %s\n",
                    error_desc[dld_diagnostic->last_dld_error.error_number]);
                    
            fprintf(test_results_file_handle, "Error Comment        = %s\n",
                    dld_diagnostic->last_dld_error.error_comment);
                    
            fprintf(test_results_file_handle, "Error Count          = %d\n",
                    dld_diagnostic->last_dld_error.error_count);

            fprintf(test_results_file_handle, "Percentage Dld       = %d\n\n",
                    dld_diagnostic->percentage_dld);
        }

        

        return;
    }

    /***************************************************************************
     Function Name  : FlashHeaderDel
     Description    : Erases the Contents of the Flash Header
    
     Pre            : None
     Post           : The Contents of the Flash Header have been erased.
     Parameters:    : flash_hdr is the base address of the required flash header
     Global Effects : None
     Returns:       : None
     ***************************************************************************/

    void FlashHeaderDel(FLASH_HDR *flash_hdr)
    {

        if ((flash_hdr != ACTIVE_HEADER_ADDR) && (flash_hdr != INACTIVE_HEADER_ADDR))
        {
            return;
        }

        flash_hdr->software_version_id = 0xFFFF;

        flash_hdr->download_version_id = 0xFF;
        
        flash_hdr->init_addr = 0xFFFFFFFF;
        
        flash_hdr->software_crc = 0xFFFFFFFF; 
        
        flash_hdr->software_length = 0xFFFFFFFF;

        flash_hdr->driver_version = 0xFF;
        
        flash_hdr->flash_header_crc = 0xFFFFFFFF;

        return;
    }

    void GetFlashWriteAreaAddr(UBYTE **write_area_addr)
    {
        *write_area_addr = (UBYTE *)INACTIVE_HEADER_ADDR;
    
        return;
    }
    
    void GetFlashMainCodeAddr(UBYTE **main_code_addr)
    {
        *main_code_addr = (UBYTE *)ACTIVE_HEADER_ADDR;
        
        return;
    }
    
    void GetFlashWriteAreaSize(ULONG *write_area_size)
    {
        *write_area_size = (ULONG)sizeof(RW_FLASH);
        
        return;
    
    }

#endif
