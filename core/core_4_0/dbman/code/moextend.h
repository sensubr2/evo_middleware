/*****************************************************************************
*  Copyright (c) 2008       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core 4.0
*  Task/Module Name    :  DBMAN/ Multioffer extended information. 
*  File Name           :  moextend.h
*  Author              :  Goutham J
*  Originated          :  11/02/08
*
*  Description         :  Multioffer extended information header. 
*
******************************************************************************/
#ifndef MOEXTEND_INCLUDE
#define MOEXTEND_INCLUDE

#define MO_ONE_KILOBYTE   (1024)

#define DT_MOX_OFFER_INFO      (0xD4)

#define MOX_SECTION_HEADER_SIZE     (11)

void ParseMoxSection ( UBYTE* mox_section );

STATUS MOExtend_AllocateExtendedInfoMemory(void);
STATUS MOExtend_GetExtendedInfo(USHORT *offer_id, USHORT *offer_extended_info_length);
STATUS MOExtend_GetOfferExtendedInfo( MULTIOFFER_EXT_INFO_RES *multioffer_ext_info_req );
STATUS MOExtend_GetNewMoxAcqusitionTag( const USHORT offer_id, TAG *tag );
STATUS MOExtend_GetMoxAcqusitionOfferId( TAG tag, USHORT *offer_id );
STATUS MOExtend_GetMoxAcqusitionTag( const USHORT offer_id, TAG *tag );
void MOExtend_DumpRecords ( void );

typedef struct tagExtendInfo
{
   USHORT offer_id;
   USHORT mox_data_len;
   MEMORY_TAG mtag_extended_info_buffer;
}MO_EXTENDED_INFO;

#endif /* MOEXTEND_INCLUDE */
