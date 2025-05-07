/*****************************************************************************
*  Copyright (c) 1996-1999  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE 4.0
*  Task/Module Name    :  SVM
*  File Name           :  null_cons_desc.h
*  Author              :  Thangarasu K
*  Originated          :  06/11/2014
*
*  Description         :  Null consumer descriptor interrfaces
*
*
******************************************************************************/

#ifndef NULL_CONS_DESC_H_INCLUDED
#define NULL_CONS_DESC_H_INCLUDED

UBYTE GetNULLConsumerDescriptorTag(void);
UBYTE GetNULLConsDesTagInAPIDesTagFormat(void);
void UpdateNULLConsumerDescriptor(DELIVERY_DESC *delivery_desc);
void ResetNULLConsumerDescriptorTag(void);
UBYTE GetNULLConsumerDescriptorTagForTunerMon(void);
void GetNULLConsumerDescriptor(DELIVERY_DESC *delivery_desc);

#endif /* NULL_CONS_DESC_H_INCLUDED */
