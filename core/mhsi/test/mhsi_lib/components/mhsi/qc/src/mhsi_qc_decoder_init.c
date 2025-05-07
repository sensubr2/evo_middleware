/*****************************************************************************
*  Copyright (c) 2010  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name                : MHSI
*  Task/Module Name            : BinXML Decoder Init for content schema.
*  File Name                   : mhsi_qc_decoder_init.c
*  Author                      : Srinivasa Gopala.P.K.
*  Originated                  : 06/05/2010
*
*  Description                 :
*
******************************************************************************/

#ifdef MHSI_QC_NEW_SCHEMA
unsigned char mhsi_content_decoder_init[] = {
      0xF0U, 0x02U, 0x1FU, 0x01U, 0x1BU, 0x55U, 0x52U, 0x4EU, 0x3AU, 0x4EU, 0x4EU, 0x44U,
      0x53U, 0x3AU, 0x4DU, 0x48U, 0x53U, 0x49U, 0x3AU, 0x43U, 0x4FU, 0x4EU, 0x54U, 0x45U,
      0x4EU, 0x54U, 0x3AU, 0x30U, 0x32U, 0x3AU, 0x30U, 0x31U, 0x00U, 0x00U, 0x00U, 0x00U,
 };
#else
unsigned char mhsi_content_decoder_init[] = {
	0xF0U, 0x02U, 0x1FU, 0x01U, 0x22U, 0x55U, 0x52U, 0x4EU, 0x3AU, 0x4EU, 0x4EU, 0x44U,
	0x53U, 0x3AU, 0x4DU, 0x48U, 0x53U, 0x49U, 0x3AU, 0x43U, 0x4FU, 0x4EU, 0x54U, 0x45U,
	0x4EU, 0x54U, 0x3AU, 0x42U, 0x48U, 0x41U, 0x52U, 0x54U, 0x49U, 0x3AU, 0x30U, 0x31U,
	0x3AU, 0x30U, 0x31U, 0x00U, 0x00U, 0x00U, 0x00U
};
#endif

