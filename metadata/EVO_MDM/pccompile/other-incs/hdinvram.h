/*****************************************************************************
*  Copyright (c) 2001  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    : HDI/CORE
*  File Name           : hdinvram.h
*  Author              : 
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   BERRYW  $$Date:   Apr 30 2001 10:57:40  $
*
******************************************************************************/

#ifndef _HDINVRAM_H
#define _HDINVRAM_H


#define NVRAM_WRITE_FAIL  16

/*This function is deprecated. Use CORESetNumNvramBytesXt instead.*/
extern HDI_STATUS CORESetNumNvramBytes (USHORT num_nvram_bytes);
extern HDI_STATUS CORESetNumNvramBytesXt (ULONG num_nvram_bytes);

/*This function is deprecated. Use HDIReadNvramXt instead.*/
extern HDI_STATUS HDIReadNvram (USHORT offset, USHORT length, UBYTE *nvram_data_p);
/*This function is deprecated. Use HDIWriteNvramXt instead.*/
extern HDI_STATUS HDIWriteNvram (USHORT offset, USHORT length, UBYTE *nvram_data_p);
extern HDI_STATUS HDIReadNvramXt (ULONG offset, ULONG length, UBYTE *nvram_data_p);
extern HDI_STATUS HDIWriteNvramXt (ULONG offset, ULONG length, UBYTE *nvram_data_p);


#endif /* #ifndef _HDINVRAM_H */
