/*****************************************************************************
*  Copyright (c) 2008  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MOR
*  Task/Module Name    :  HDI to CDI Conversion Layer
*  File Name           :  hdishim_bslcomm.h
*  Author               :  
*  Originated          :  04/05/2017
*
*  Description         :  BSLCOMM device access
*
******************************************************************************
*  Modification History  (Ref. CVS for Modification History)
*******************************************************************************/

#ifndef __HDISHIM_BSLCOMM_H__
#define __HDISHIM_BSLCOMM_H__

#define BSLCOMM_FDCA_TABLE_B_LENGTH                 (0x1000U) /* 4K bytes */
#define BSLCOMM_FDCA_TABLE_11_LENGTH                (0x2000U) /* 8K bytes */

typedef enum bslcomm_table_type
{
    BSLCOMM_TABLE_TYPE_UNDEF,
    BSLCOMM_TABLE_TYPE_TABLE_1, /* Installation Type Table */
    BSLCOMM_TABLE_TYPE_TABLE_2, /* Main Image Download Status Table */
    BSLCOMM_TABLE_TYPE_TABLE_3, /* Secondary Bootstrap Loader Download Status Table */
    BSLCOMM_TABLE_TYPE_TABLE_4, /* Main Image Version Table */
    BSLCOMM_TABLE_TYPE_TABLE_5, /* Secondary Bootloader Version Table */
    BSLCOMM_TABLE_TYPE_TABLE_6, /* FDCA Table - Not Applicable - This table is replaced by Table 0x0007 from v18 */
    BSLCOMM_TABLE_TYPE_TABLE_7, /* FDCA Table */
    BSLCOMM_TABLE_TYPE_TABLE_8, /* Download Hostname and Update Trigger Table */
    BSLCOMM_TABLE_TYPE_TABLE_9, /* Software Download Result Table */
    BSLCOMM_TABLE_TYPE_TABLE_A, /* Private Discriminator Table */
    BSLCOMM_TABLE_TYPE_TABLE_B, /* Enhanced FDCA Table */
    BSLCOMM_TABLE_TYPE_TABLE_C, /* Download Complete Notification Table */
    BSLCOMM_TABLE_TYPE_TABLE_D, /* BLECA Table */
    BSLCOMM_TABLE_TYPE_TABLE_E, /* BLMHA Installation Type Table */
    BSLCOMM_TABLE_TYPE_TABLE_F, /* BLMHA Usage Table */
    BSLCOMM_TABLE_TYPE_TABLE_10,/* BLMHA Satellite Download Tuning Table */
    BSLCOMM_TABLE_TYPE_TABLE_11,/* IVP-DTH Generic FDCA table */
    BSLCOMM_TABLE_TYPE_LAST
} BSLCOMM_TABLE_TYPE;

/*****************************  FUNCTION PROTOTYPES ******************************************/

/****************************************************************************
 *
 *  Function Name : CORESetBSLCOMTableInfo
 *  Description   : callback function to provide the details of the BSLCOMM table
 *
 *  Arguments In  : 
 *                  1. tableInfo              - table info array
 *                  2. numberOfTableInfo      - size of the buffer
 *  Modifies      : N/A
 *  Returns       : HDI_STATUS        OK if successful
 *
 ******************************************************************************/
HDI_STATUS CORESetBSLCOMTableInfo(BSLCOMMTableInfo *tableInfo, uint32_t numberOfTableInfo);


/****************************************************************************
 *
 *  Function Name : HDISHIM_BlscommTableRead
 *  Description   : Read of bslcomm device table
 *
 *  Arguments In  : 
 *                  1. table_type   - table to be read
 *                  2. *buffer      - buffer to read the data
 *                  3. size         - size of the buffer
 *  Modifies      : N/A
 *  Returns       : HDI_STATUS        OK if successful
 *
 ******************************************************************************/
HDI_STATUS HDISHIM_BslcommTableRead(BSLCOMM_TABLE_TYPE table_type, UBYTE *buffer, ULONG size);


/****************************************************************************
 *
 *  Function Name : HDISHIM_BslcommTableWrite
 *  Description   : Write of bslcomm device table
 *
 *  Arguments In  : 
 *                  1. table_type   - table to be written
 *                  2. *buffer      - buffer which has data to be written
 *                  3. size         - size of the buffer
 *  Modifies      : N/A
 *  Returns       : HDI_STATUS        OK if successful
 *
 ******************************************************************************/
HDI_STATUS HDISHIM_BslcommTableWrite(BSLCOMM_TABLE_TYPE table_type, UBYTE *buffer, ULONG size);

/****************************************************************************
 *
 *  Function Name : HDISHIM_BslcommReset
 *  Description   : Revert BSLCOMM device information to default values
 *
 *  Arguments In  : None
 *  Modifies      : N/A
 *  Returns       : HDI_STATUS        OK if successful
 *
 ******************************************************************************/
HDI_STATUS HDISHIM_BslcommReset(void);

#endif /*__HDISHIM_BSLCOMM_H__*/

