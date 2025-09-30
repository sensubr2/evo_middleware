/*****************************************************************************
*  Copyright (c) 2010  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV - API 4
*  Task/Module Name    :  API SECTION FILTER
*  File Name           :  apit_int.h
*  Author              :  Jason Cui
*  Originated          :  24-Jun-2013
*
*  Description         :
*                      :
*
******************************************************************************/
#ifndef _APIT_INT_INCLUDED_
#define _APIT_INT_INCLUDED_

STATUS GetFilteringType(TAG tag, FILTER_TYPE *type);
STATUS RegisterAPITSlot(TAG tag, FILTER_TYPE type, USHORT num_sections);
STATUS DeRegisterAPITSlot(TAG tag);
STATUS IsValidSectionInSlot(TAG tag, USHORT slot_number, BOOLEAN *is_valid_section_present);
STATUS APIT_GetSectionData(TAG tag, USHORT section_number, UBYTE *section, USHORT *size);
STATUS APIT_GetSectionLength(TAG tag, USHORT section_number, USHORT *size);

#endif
