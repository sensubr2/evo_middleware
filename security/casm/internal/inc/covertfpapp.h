/**
 *  Copyright (c) Synamedia Limited 2020
 *
 *  P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 *  The copyright of this code and related documentation together with
 *  any other associated intellectual property rights are vested in
 *  Synamedia Limited and may not be used except in accordance with the terms
 *  of the licence that you have entered into with Synamedia Limited.
 *  Use of this material without an express license from Synamedia Limited
 *  shall be an infringement of copyright and any other intellectual
 *  property rights that may be incorporated with this material.
 */
#ifndef COVERT_FP_APP_H
#define COVERT_FP_APP_H

/*********************************************************************************************************************************
** Function Name : CovertfpGetOSDInputDimension **
** Description : To get current Graphics OSD Dimension.
** Input Parameters  : buf_size_in -- size of the input buffer
** Output Parameters : ** 1> buf_in - to be updated in TLD ( Tag , Length , Data) format.
*                         2) actual_data_len - length of the data updated **
** Returns : Returns success or respective error status **
*********************************************************************************************************************************/

NDS_STATUS  CovertfpGetOSDInputDimension (NDS_BYTE* buf_in,int buf_size_in, int *actual_data_len);

/*********************************************************************************************************************************
** Function Name : CovertfpRender **
** Description : To render fp .
** Input Parameters  : property_buf -- details/payload for fp render
** Output Parameters : ** 1> NONE.
*
** Returns : Returns success or respective error status **
*********************************************************************************************************************************/
NDS_STATUS CovertfpRender (int property_length,unsigned char * property_buf);

/*********************************************************************************************************************************
** Function Name : CovertfpGetPresentationDuration **
** Description : duration from which FP needs to shown .
** Input Parameters  : NONE
** Output Parameters : ** 1> NONE.
*
** Returns : Returns duration **
*********************************************************************************************************************************/
USHORT CovertfpGetPresentationDuration(void);

/*********************************************************************************************************************************
** Function Name : CovertfpClear **
** Description : To clear fp
** Input Parameters  : NONE
** Output Parameters : NONE
*
** Returns : Returns success or respective error status **
*********************************************************************************************************************************/
NDS_STATUS CovertfpClear();

/*******************************************************************************
 *
 *  Function Name : CovertfpInputResolutionUpdate
 *  Description   : To sync CFP resolution to App resolution
 *  Parameters    : IN :NONE
 *
 *                : OUT:Resolution updated or it is same
 *  Returns       : NDS_STATUS
 *
 ******************************************************************************/
NDS_STATUS CovertfpInputResolutionUpdate(BOOLEAN *res_change);

/*******************************************************************************
 *
 *  Function Name : CovertfpDestroy
 *  Description   : To destroy FP region
 *  Parameters    : IN :NONE
 *
 *                : OUT:NONE
 *  Returns       : NDS_STATUS
 *
 ******************************************************************************/
NDS_STATUS CovertfpDestroy();

#endif
