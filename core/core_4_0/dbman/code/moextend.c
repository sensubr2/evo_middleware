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
*  Task/Module Name    :  DBMAN/ Multioffer extended information table.
*  File Name           :  moextend.c
*  Author              :  Goutham J
*  Originated          :  11/02/08
*
*  Description         : This file contains functions related to handling of
*                      : PPV Multioffer extended information.
*
******************************************************************************/
/* ANSI includes */
#include <ctype.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdisectn.h"
#ifdef CDI
#include "hdishim_demux.h"
#endif

/* API includes */
#include "apitype.h"
#include "apisienq.h"
#include "apidbm.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "cmi_cmm.h"
#include "database.h"
#include "crcommon.h"
#include "enqutils.h"
#include "xt_t048.h"
#include "sienq.h"
#include "dvb.h"
#include "apicagen.h"
#include "apicaprv.h" /* Only to get language code */
#include "coredbg.h"
#include "si_nq.h"

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "moextend.h"
#include "mocontrol.h"
#include "mooffer.h"

#ifdef PPV_MULTIOFFER_SUPPORT
static MO_EXTENDED_INFO f_mo_ext_info_header = { 0 };
extern TAG moffer_data_partition_tag;
static USHORT f_offer_id_req_ext_acq;
STATUS GetOSDLanguage(ISO639 *lang);

/**********************************************************************************
*
*  Function Name : ParseMoxSection
*  Description   : This function is used parse the multioffer extended information table.
*
*  Parameters    : UBYTE* mox_section
*  Changes       : f_mo_ext_info_header.
*  Returns       : None.
*
************************************************************************************/
void ParseMoxSection ( UBYTE* mox_section )
{
   USHORT bytes_proc, common_desc_length, common_desc_byteproc = 0;
   USHORT status;
   UBYTE  *extended_info_buffer;
   CA_ISO639 expected_lang_code;
   UBYTE PrevLangCode[3] = { 0 };
   BOOLEAN copy_data = TRUE;

   status = CMIMemoryLockInPartition( moffer_data_partition_tag,
                                      f_mo_ext_info_header.mtag_extended_info_buffer,
                                      (void **)&extended_info_buffer);
   if ( status == OK )
   {
      GetOSDLanguage((ISO639 *)&expected_lang_code);

      bytes_proc = MOX_SECTION_HEADER_SIZE;
      common_desc_length = (((mox_section [bytes_proc] & (ULONG)SI_LOWER_NIBBLE_MASK ) *
                                          (ULONG)BYTE_OFFSET) + mox_section [ bytes_proc+ 1]);
      bytes_proc += 2;

      /* Initialize offer header information */
      f_mo_ext_info_header.offer_id = ( ( mox_section[3] << 8 ) | mox_section[4] );
      f_mo_ext_info_header.mox_data_len = 0;

      MOX_PARSE_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"ParseMoxSection", "Offer ID [%d] common_desc_length[%d]",f_mo_ext_info_header.offer_id,
                                                                                common_desc_length));

      /*
       * 1. Store the first language extended data as default data without
       *    considering the expected language data
       * 2. Check the default one is matching with expected language, if so
       *    don't process any more descriptors which does not have expected language
       * 3. If not, process all the remaining descriptors till you find
       *    the expected one. if expected is not available, expose the default one.
       */
      memcpy( (UBYTE*)PrevLangCode,
              (UBYTE*)&mox_section[ bytes_proc + 3],
              sizeof(UBYTE) * LANGCODE_LENGHT_IN_BYTES);
      while ( common_desc_byteproc < common_desc_length )
      {
         /* NOTE: The extended information of a same language can span multiple descriptors.
            So we need to check consecutive descriptors of expected/default language. If descriptors
            of expected/default language are not consecutive, then only the information in the
            first set of consecutive descriptors are stored. */
         if ( mox_section [ bytes_proc + common_desc_byteproc ] == DT_MOX_OFFER_INFO )
         {
            UBYTE *extended_offer_desc_base = &mox_section [ bytes_proc + common_desc_byteproc];
            /* This if checks is there is a change in the language in descriptor */
            if ( memcmp( (UBYTE*)PrevLangCode,
                         (UBYTE*)&extended_offer_desc_base[3],
                         sizeof(UBYTE) * LANGCODE_LENGHT_IN_BYTES ) != 0 )
            {
               /* Check if the previous language is same as expected language.
                  If TRUE, then we have already stored the required extended info */
               if ( memcmp( (UBYTE*)PrevLangCode,
                           (UBYTE*)&expected_lang_code,
                           sizeof(UBYTE) * LANGCODE_LENGHT_IN_BYTES ) == 0 )
               {
                  break;
               }
               /* ELSE see if the current language is same as expected language. If TRUE, set the
                  start point for copying data as 0 in extended_info_buffer and then copy the data */
               else if (memcmp( (UBYTE*)&expected_lang_code,
                         (UBYTE*)&extended_offer_desc_base[3],
                         sizeof(UBYTE) * LANGCODE_LENGHT_IN_BYTES ) == 0 )
               {
                  copy_data = TRUE;
                  f_mo_ext_info_header.mox_data_len = 0;
               }
               /* Stop copying data if the language code in current descriptor is neither
                  default nor expected */
               else if (memcmp( (UBYTE*)&expected_lang_code,
                         (UBYTE*)&extended_offer_desc_base[3],
                         sizeof(UBYTE) * LANGCODE_LENGHT_IN_BYTES ) != 0 )
               {
                  copy_data = FALSE;
               }
            }

            if ( copy_data )
            {
               f_mo_ext_info_header.mox_data_len = CopyDvbStringToBuffer((UBYTE*)&extended_info_buffer[ f_mo_ext_info_header.mox_data_len ],
                                     (UBYTE*)&extended_offer_desc_base[7],
                                      sizeof(UBYTE) * extended_offer_desc_base[6],
                                     MO_ONE_KILOBYTE);
            }
            memcpy ( (UBYTE*)PrevLangCode, (UBYTE*)&extended_offer_desc_base[3], sizeof(UBYTE) * LANGCODE_LENGHT_IN_BYTES );
            common_desc_byteproc += extended_offer_desc_base[1] + 2; /* 1 byte for Tag and 1 byte Length */
         }
         else
         {
            /* This is just for safety. If there is any change in extended info descriptor TAG, the BOX will
               crash. In such cases we need to skip the descriptor */
               common_desc_byteproc += mox_section [ bytes_proc + common_desc_byteproc + 1] + 2; /* 1 byte for Tag and 1 byte Length */
         }
      }

      CMIMemoryUnlockInPartition( moffer_data_partition_tag, f_mo_ext_info_header.mtag_extended_info_buffer );
   }
}


/**********************************************************************************
*
*  Function Name : MOExtend_GetExtendedInfo
*  Description   : This function is used retrieve offer ID and extended info length
*                : which is cached.
*
*  Parameters    : USHORT *offer_id
*                : USHORT *offer_extended_info_length
*  Changes       : None.
*  Returns       : STATUS.
*
************************************************************************************/
STATUS MOExtend_GetExtendedInfo(USHORT *offer_id, USHORT *offer_extended_info_length)
{
   STATUS status = NOT_OK;
   if ( offer_id != NULL && offer_extended_info_length != NULL)
   {
      *offer_id = f_mo_ext_info_header.offer_id;
      *offer_extended_info_length = f_mo_ext_info_header.mox_data_len;
      status = OK;
   }
   return (status);
}


/**********************************************************************************
*
*  Function Name : MOExtend_AllocateExtendedInfoMemory
*  Description   : This function is used to allocate memory which will be used to
*                : cache extended information.
*
*  Parameters    : None.
*  Changes       : None.
*  Returns       : STATUS.
*
************************************************************************************/
STATUS MOExtend_AllocateExtendedInfoMemory ( void )
{
   STATUS status;
   f_mo_ext_info_header.mtag_extended_info_buffer = NULL;

   /* Allocate memory to cache the service locator records*/
   status = CMIMemoryRequestInPartition( moffer_data_partition_tag,
                                         &f_mo_ext_info_header.mtag_extended_info_buffer,
                                         NO_DISCARD,
                                         MO_ONE_KILOBYTE );
   return (status);
}


/**********************************************************************************
*
*  Function Name : MOExtend_GetOfferExtendedInfo
*  Description   : This function is used to get the extended information that is stored
*                : in memory.
*
*  Parameters    : MULTIOFFER_EXT_INFO_RES *multioffer_ext_info_res
*  Changes       : multioffer_ext_info_res.
*  Returns       : STATUS.
*
************************************************************************************/
STATUS MOExtend_GetOfferExtendedInfo( MULTIOFFER_EXT_INFO_RES *multioffer_ext_info_res )
{
   STATUS status = NOT_OK;
   UBYTE  *extended_info_buffer;
   if (  multioffer_ext_info_res != NULL )
   {
      if ( multioffer_ext_info_res->offer_id == f_mo_ext_info_header.offer_id )
      {
         if( multioffer_ext_info_res->ext_info_length > f_mo_ext_info_header.mox_data_len)
         {
            multioffer_ext_info_res->ext_info_length = f_mo_ext_info_header.mox_data_len;
         }

         if ( CMIMemoryLockInPartition(moffer_data_partition_tag,  f_mo_ext_info_header.mtag_extended_info_buffer,
                                    (void**)&extended_info_buffer) == OK)
         {
            memcpy( (UBYTE*)multioffer_ext_info_res->offer_ext_info, (UBYTE*)extended_info_buffer,
                                 sizeof(UBYTE)* multioffer_ext_info_res->ext_info_length );

            CMIMemoryUnlockInPartition( moffer_data_partition_tag,
                        f_mo_ext_info_header.mtag_extended_info_buffer );
            status = OK;
         }
      }
   }
   return (status);
}


/**********************************************************************************
*
*  Function Name : MOExtend_GetNewMoxAcqusitionTag
*  Description   : This function provides unique acquisition to acquire the mox for
*                : the given offer_id
*
*  Parameters    : const USHORT offer_id
*                  - offer_id for the offer information to be acquired
*                : TAG *tag
*                : - offer tag to be retrieved
*
*  Changes       : TAG *tag.
*  Returns       : STATUS.
*
************************************************************************************/
STATUS MOExtend_GetNewMoxAcqusitionTag( const USHORT offer_id, TAG *tag )
{
   /*
    * This function is added by considering future case. However
    * to fulfill the current requirement, the current code uses
    * a static tag considering that there will not be more than
    * one offer extended acquisition request at a time.
    */
    f_offer_id_req_ext_acq = offer_id;
   *tag = (TAG) &f_offer_id_req_ext_acq;

   return (OK);
}


/**********************************************************************************
*
*  Function Name : MOExtend_GetMoxAcqusitionOfferId
*  Description   : This function provides offer_id for the given tag
*                :
*  Parameters    : TAG *tag
*                :   - offer tag to be retrieved
*                : const USHORT offer_id
*                    - offer_id for the offer information to be acquired
*  Changes       : *offer_id.
*  Returns       : STATUS.
*
************************************************************************************/
STATUS MOExtend_GetMoxAcqusitionOfferId( TAG tag, USHORT *offer_id )
{
   if (offer_id != NULL)
   {
      *offer_id = MO_INVALID_INDEX;
      if( tag == &f_offer_id_req_ext_acq )
      {
         *offer_id = f_offer_id_req_ext_acq;
         return (OK);
      }
   }
   return (NOT_OK);
}


/**********************************************************************************
*
*  Function Name : MOExtend_GetMoxAcqusitionTag
*  Description   : This function retrieves the mox acquisition tag for the given
*                : offer_id
*                :
*  Parameters    : const USHORT offer_id
*                :   - offer_id for the offer information to be acquired
*                : TAG *tag
*                :   - offer tag to be retreived
*                :
*  Changes       : None.
*  Returns       : STATUS.
*
************************************************************************************/
STATUS MOExtend_GetMoxAcqusitionTag( const USHORT offer_id, TAG *tag )
{
   STATUS status = NOT_OK;
   *tag = NULL;
   if ( f_offer_id_req_ext_acq == offer_id )
   {
      *tag = (TAG) &f_offer_id_req_ext_acq;
      status = OK;
   }
   return (status);
}


#ifdef PPV_MULTIOFFER_TEST_DUMP
/**********************************************************************************
*
*  Function Name : MOExtend_DumpRecords
*  Description   : This function dumps the extended information that is cached in
*                : the memory.
*
*  Parameters    : None.
*  Changes       : None.
*  Returns       : None.
*
************************************************************************************/
/* Only for Debugging purpose */
void MOExtend_DumpRecords ( void )
{
   STATUS status;
   UBYTE  *extended_info_buffer;
   status = CMIMemoryLockInPartition( moffer_data_partition_tag, f_mo_ext_info_header.mtag_extended_info_buffer, (void **)&extended_info_buffer);
   MOX_DUMP_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOExtend_DumpRecords", "CMIMemoryLockInPartition status [%d]", status));
   if ( status == OK )
   {
      extended_info_buffer[ f_mo_ext_info_header.mox_data_len] = '\0';
      MOX_DUMP_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOExtend_DumpRecords", "Offer ID[%d]", f_mo_ext_info_header.offer_id));
      MOX_DUMP_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"MOExtend_DumpRecords", "Offer Extended Info[%s]", extended_info_buffer));
      CMIMemoryUnlockInPartition( moffer_data_partition_tag, f_mo_ext_info_header.mtag_extended_info_buffer );
   }
}

#endif /* PPV_MULTIOFFER_TEST_DUMP */

#endif /* PPV_MULTIOFFER_SUPPORT */

