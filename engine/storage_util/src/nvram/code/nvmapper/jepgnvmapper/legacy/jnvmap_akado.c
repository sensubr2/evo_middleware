/********************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems               *
*                                                                               *
*            P R O P R I E T A R Y       C O N F I D E N T I A L                *
*********************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.         *
* without whose prior written permission its contents must not be published,    *
* adapted or reproduced in any form or disclosed or issued to any third party.  *
*********************************************************************************
*                                                                               *
*  Project Name        :  AppEngine                                             *
*  Task/Module Name    :  Application/NVRAMMAPPER                               *
*  File Name           :  jnvmap_akado.c                                        *
*  Author              :  Vivekanand B                                          *
*  Originated          :                                                        *
*                                                                               *
*  Description         :  Interface to deal with Application nvram mapping      *
*                         for Akado legacy java.                                *
*                                                                               *
*                                                                               *
*********************************************************************************/


#ifdef FEATURE_EPGE_LEGACY_JAVA_NVRAM_MAPPER

/* System includes */
#include <string.h>

/* Core includes */
#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "locator.h"

/*Nvram Includes*/
#include "nvcfg.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"

/***************************************************** Defines *************************************************************/
#define CLIENT_MAX_ENTRY_POINTS_AKADO_14    (16)
#define CLIENT_MAX_FAV_SERVICES_15          (100)

/*********************************************** Structures **********************************************************/




/*********************************************** Private Function Prototypes **********************************************************/

/* These functions are used to copy the data from Buffer to LJEPG structure */
static STATUS BufferToLegacyJGenStruct(_in_ UBYTE *data, _out_ NVRAM_GENERAL_SETTINGS_JNVMAP_AKADO *pst_general);
static STATUS BufferToLegacyJFavStruct(_in_ UBYTE *data, _out_ NVRAM_FAVORITE_CHANNEL_JNVMAP_AKADO *pst_favorite);

/* These functions are used to copy the data from JEPG6.0 structure to Buffer */
static STATUS JavaBlockedStructToBuffer(_in_ const NVRAM_BLOCKED_CHANNEL *pst_blocked,   _out_ UBYTE *data);
static STATUS JavaGenStructToBuffer(_in_ const NVRAM_GENERAL_SETTINGS *pst_general,      _out_ UBYTE *data);
static STATUS JavaFavStructToBuffer(_in_ const NVRAM_FAVORITE_LIST *pst_favorite_list,   _out_ UBYTE *data);


/* These functions are used to map the data from LJEPG to JEPG6.0 */
static STATUS MapLJavaToJEPGForChangeInArraySize(_in_out_ NVRAM_MAPPER_INFO *pst_mapinfo, _in_ NVRAM_ITEM_ID_AKADO_14 old_item_id, _in_ NVRAM_ITEM_ID new_item_id);
static STATUS MapLJavaToJEPGForNoChangeInStruct(_in_out_ NVRAM_MAPPER_INFO *pst_mapinfo , _in_ NVRAM_ITEM_ID_AKADO_14 old_item_id, _in_ NVRAM_ITEM_ID new_item_id);
static STATUS MapLJavaGeneralSettings(_in_out_ NVRAM_MAPPER_INFO *pst_mapinfo);
static STATUS MapLJavaFavorites(_in_out_ NVRAM_MAPPER_INFO *pst_mapinfo );


/* Reset the unfilled Structure to default */
static STATUS ResetExcessJEPGStructure(_in_out_ NVRAM_MAPPER_INFO *pst_mapinfo, _in_ NVRAM_ITEM_ID_AKADO_14 old_item_id, _in_ NVRAM_ITEM_ID new_item_id);

/****************************************************** Private Function Definitions ************************************************************/

/************************************************************************************
 *                                                                                  *
 *  Function Name   : JavaBlockedStructToBuffer         `                           *
 *                                                                                  *
 *  Description     : Copy the Blocked Settings Data from NVRAM_BLOCKED_CHANNEL     *
 *              structure to Buffer                                                 *
 *                                                                                  *
 *  Parameters      : NVRAM_BLOCKED_CHANNEL  - copy this Blocked channel into the buffer        *
 *                data - Byte buffer, where to copy the given Blocked channel       *
 *                                                                                  *
 *  Returns         : Status as OK or ERROR                                         *
 *                                                                                  *
 ************************************************************************************/
static STATUS
    JavaBlockedStructToBuffer(_in_ const NVRAM_BLOCKED_CHANNEL *pst_blocked, _out_ UBYTE *data)
{
    USHORT nvram_offset = 0;

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"JavaBlockedStructToBuffer()","Entry"));


    NVRAM_COPY (data+nvram_offset, &(pst_blocked->_inuse_and_checksum), nvram_offset, NVRAM_BYTE);
    NVRAM_COPY (data+nvram_offset, &(pst_blocked->pseudo_channel),      nvram_offset, NVRAM_SHORT);

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"JavaBlockedStructToBuffer()","Exit"));

    return OK;
}


/************************************************************************************
 *                                                                                  *
 *  Function Name   : ResetExcessJEPGStructure                                      *
 *                                                                                  *
 *  Description     : Reset the unfilled Structure to default                       *
 *                                                                                  *
 *  Parameters      : NVRAM_MAPPER_INFO  - mapper details                           *
 *                                                                                  *
 *  Returns         : Status as OK or ERROR                                         *
 *                                                                                  *
 ************************************************************************************/
static
    STATUS ResetExcessJEPGStructure(_in_out_ NVRAM_MAPPER_INFO *pst_mapinfo, _in_ NVRAM_ITEM_ID_AKADO_14 old_item_id, _in_ NVRAM_ITEM_ID new_item_id)
{
    STATUS                  status              = OK;
    USHORT                  loop_index          = 0;
    USHORT                  cur_desc_index      = 0;
    USHORT                  prev_desc_index     = 0;
    USHORT                  start_index         = 0;
    USHORT                  end_index           = 0;
    NVRAM_BLOCKED_CHANNEL   st_blocked_channel  = {0};


    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"ResetExcessJEPGStructure()"));

    /* Move the nvram buffer offset to the given Item ID, as we are going to map it now*/
    pst_mapinfo->new_offset = NVRAMMAPPER_GetMapOffsetForItemId(new_item_id, pst_mapinfo->cur_nvdesc, &cur_desc_index );
    pst_mapinfo->old_offset = NVRAMMAPPER_GetMapOffsetForItemId(old_item_id, pst_mapinfo->cur_nvdesc, &prev_desc_index );

    /* Move the nvram buffer offset up to the copied offset, as that data already mapped */
    pst_mapinfo->new_offset += ((ULONG)(pst_mapinfo->pre_nvdesc[prev_desc_index].size) * (pst_mapinfo->pre_nvdesc[prev_desc_index].num_elements));

    start_index = pst_mapinfo->pre_nvdesc[prev_desc_index].num_elements;
    end_index   = pst_mapinfo->cur_nvdesc[cur_desc_index].num_elements;

    switch (new_item_id)
    {
        case NV_BLOCKED_CHANNEL:
        {
            for (loop_index = start_index; loop_index < end_index; loop_index++)
            {
                st_blocked_channel._inuse_and_checksum = 0;
                st_blocked_channel.pseudo_channel       = ILLEGAL_CHANNEL_NUMBER;

                SET_INUSE(&st_blocked_channel._inuse_and_checksum, 1);
                SET_CHECKSUM(&st_blocked_channel._inuse_and_checksum, CheckSum(&st_blocked_channel,sizeof(NVRAM_BLOCKED_CHANNEL)));

                JavaBlockedStructToBuffer(&st_blocked_channel, (pst_mapinfo->new_nvram_start + pst_mapinfo->new_offset));
                pst_mapinfo->new_offset += pst_mapinfo->cur_nvdesc[cur_desc_index].size;
            }
        }
        break;

        case NV_BOOKED_PROGRAM:
        {
            for (loop_index = start_index; loop_index < end_index; loop_index++)
            {
                /* The default value of the booked program is zero. So no need to assign the default value, as the structure initilized with zero */
                // JavaBookedPrgStructToBuffer(&st_booked_program, (pst_mapinfo->new_nvram_start + pst_mapinfo->new_offset));
                pst_mapinfo->new_offset += pst_mapinfo->cur_nvdesc[cur_desc_index].size;
            }
        }
        break;

        default:
        {
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"ResetExcessJEPGStructure ","new_item_id[%d] not found. Case not handled", new_item_id));
            status = ERROR;
        }
        break;
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"ResetExcessJEPGStructure()","Exit"));

    return status;
}

/************************************************************************************
 *                                                                                  *
 *  Function Name   : MapLJavaToJEPGForChangeInArraySize                            *
 *                                                                                  *
 *  Description     : Map the NVRAM data from Legacy java to Java6.0,               *
 *                  which is having change in array size but no changes in structure*
 *                                                                                  *
 *  Parameters      : NVRAM_MAPPER_INFO  - mapper details                           *
 *                                                                                  *
 *  Returns         : Status as OK or ERROR                                         *
 *                                                                                  *
 ************************************************************************************/
static STATUS
    MapLJavaToJEPGForChangeInArraySize(_in_out_ NVRAM_MAPPER_INFO *pst_mapinfo,_in_ NVRAM_ITEM_ID_AKADO_14 old_item_id, _in_ NVRAM_ITEM_ID new_item_id )
{
    USHORT  cur_desc_index  = 0;
    USHORT  prev_desc_index = 0;
    USHORT  total_size      = 0;

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"MapLJavaToJEPGForChangeInArraySize()"));

    /* Move the nvram buffer offset to the given Item ID, as we are going to map it now*/
    pst_mapinfo->old_offset = NVRAMMAPPER_GetMapOffsetForItemId( old_item_id, pst_mapinfo->pre_nvdesc, &prev_desc_index );
    pst_mapinfo->new_offset = NVRAMMAPPER_GetMapOffsetForItemId( new_item_id, pst_mapinfo->cur_nvdesc, &cur_desc_index );

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapLJavaToJEPGForChangeInArraySize "," old_offset[%lu] new_offset[%lu]", pst_mapinfo->old_offset, pst_mapinfo->new_offset));

    if (pst_mapinfo->pre_nvdesc[prev_desc_index].num_elements < pst_mapinfo->cur_nvdesc[cur_desc_index].num_elements)
    {
        total_size = pst_mapinfo->pre_nvdesc[prev_desc_index].size * pst_mapinfo->pre_nvdesc[prev_desc_index].num_elements;
    }
    else
    {
        total_size = pst_mapinfo->cur_nvdesc[cur_desc_index].size * pst_mapinfo->cur_nvdesc[cur_desc_index].num_elements;
    }

    memcpy(
            (pst_mapinfo->new_nvram_start + pst_mapinfo->new_offset),
            (pst_mapinfo->old_nvram_start + pst_mapinfo->old_offset),
            total_size);


    if (pst_mapinfo->pre_nvdesc[prev_desc_index].num_elements < pst_mapinfo->cur_nvdesc[cur_desc_index].num_elements)
    {
        ResetExcessJEPGStructure( pst_mapinfo, old_item_id, new_item_id);
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"MapLJavaToJEPGForChangeInArraySize()","Exit"));

    return (OK);
}





/************************************************************************************
 *                                                                                  *
 *  Function Name   : MapLJavaToJEPGForNoChangeInStruct                             *
 *                                                                                  *
 *  Description     : Map the Structure from Legacy java to Java6.0, which is not having any changes    *
 *                                                                                  *
 *  Parameters      : NVRAM_MAPPER_INFO  - mapper details                           *
 *                                                                                  *
 *  Returns         : Status as OK or ERROR                                         *
 *                                                                                  *
 ************************************************************************************/
static STATUS
    MapLJavaToJEPGForNoChangeInStruct(_in_out_ NVRAM_MAPPER_INFO *pst_mapinfo , _in_ NVRAM_ITEM_ID_AKADO_14 old_item_id, _in_ NVRAM_ITEM_ID new_item_id)
{
    USHORT  desc_index  = 0;
    USHORT  size        = 0;

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"MapLJavaToJEPGForNoChangeInStruct()","Entry"));

    if ((pst_mapinfo != NULL))
    {
        /* Move the nvram buffer offset to the given Item ID, as we are going to map it now*/
        pst_mapinfo->new_offset = NVRAMMAPPER_GetMapOffsetForItemId( new_item_id, pst_mapinfo->cur_nvdesc, &desc_index);
        pst_mapinfo->old_offset = NVRAMMAPPER_GetMapOffsetForItemId( old_item_id, pst_mapinfo->pre_nvdesc, &desc_index);

        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapLJavaToJEPGForNoChangeInStruct ","old_item_id[%d] old_offset[%lu] new_item_id[%d] new_offset[%lu]",
                    old_item_id, pst_mapinfo->old_offset, new_item_id, pst_mapinfo->new_offset));

        size = pst_mapinfo->pre_nvdesc[desc_index].size * pst_mapinfo->pre_nvdesc[desc_index].num_elements;
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapLJavaToJEPGForNoChangeInStruct"," size[%u]", size));

        memcpy(
                (pst_mapinfo->new_nvram_start + pst_mapinfo->new_offset),
                (pst_mapinfo->old_nvram_start + pst_mapinfo->old_offset),
                size);
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"MapLJavaToJEPGForNoChangeInStruct()","Exit"));

    return (OK);
}

/************************************************************************************
 *                                                                                  *
 *  Function Name   : BufferToLegacyJGenStruct                                      *
 *                                                                                  *
 *  Description     : Copy the data from Buffer to NVRAM_GENERAL_SETTINGS_JNVMAP_AKADO      *
 *                 structure                                                        *
 *                                                                                  *
 *  Parameters      : data - Byte buffer, where to get the General settings         *
 *                NVRAM_GENERAL_SETTINGS_JNVMAP_AKADO - Copy the General settings in this   *
 *                  structure                                                       *
 *                                                                                  *
 *  Returns         : Status as OK or ERROR                                         *
 *                                                                                  *
 ************************************************************************************/
static STATUS
    BufferToLegacyJGenStruct(_in_ UBYTE *data, _out_ NVRAM_GENERAL_SETTINGS_JNVMAP_AKADO *pst_general)
{
    USHORT nvram_offset =   0;

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"BufferToLegacyJGenStruct()","Entry"));

    NVRAM_COPY( &(pst_general->_inuse_and_checksum),        data+nvram_offset, nvram_offset, NVRAM_BYTE);
    NVRAM_COPY( &(pst_general->startup_entry_point_index),  data+nvram_offset, nvram_offset, NVRAM_BYTE);
    NVRAM_COPY( &(pst_general->local_time_offset),          data+nvram_offset, nvram_offset, NVRAM_SHORT);
    NVRAM_COPY( &(pst_general->banner_timeout),             data+nvram_offset, nvram_offset, NVRAM_SHORT);
    NVRAM_COPY( &(pst_general->booked_program_alert_time),  data+nvram_offset, nvram_offset, NVRAM_SHORT);
    NVRAM_COPY( &(pst_general->box_language),               data+nvram_offset, nvram_offset, (3*NVRAM_BYTE));
    NVRAM_COPY( &(pst_general->auto_tune_option),           data+nvram_offset, nvram_offset, NVRAM_BYTE);
    NVRAM_COPY( &(pst_general->no_subtitles_on_same_audio), data+nvram_offset, nvram_offset, NVRAM_BYTE);
    NVRAM_COPY( &(pst_general->urgent_mail_on),             data+nvram_offset, nvram_offset, NVRAM_BYTE);
    NVRAM_COPY( &(pst_general->region_id),                  data+nvram_offset, nvram_offset, NVRAM_SHORT);
    NVRAM_COPY( &(pst_general->broadcaster_network_id),     data+nvram_offset, nvram_offset, NVRAM_SHORT);
    NVRAM_COPY( &(pst_general->PPV_password_on),            data+nvram_offset, nvram_offset, NVRAM_BYTE);
    NVRAM_COPY( &(pst_general->current_currency_format_num),data+nvram_offset, nvram_offset, NVRAM_BYTE);
    NVRAM_COPY( &(pst_general->display_type),               data+nvram_offset, nvram_offset, NVRAM_BYTE);

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"BufferToLegacyJGenStruct()","Exit"));

    return OK;
}

/************************************************************************************
 *                                                                                  *
 *  Function Name   : JavaGenStructToBuffer                                         *
 *                                                                                  *
 *  Description     : Copy the general Setting Data from NVRAM_GENERAL_SETTINGS     *
 *                  structure to Buffer                                             *
 *                                                                                  *
 *  Parameters      : NVRAM_GENERAL_SETTINGS     - copy this General settings into the buffer       *
 *                data - Byte buffer, where to copy the given general settings      *
 *                                                                                  *
 *  Returns         : Status as OK or ERROR                                         *
 *                                                                                  *
 ************************************************************************************/
static STATUS
    JavaGenStructToBuffer(_in_ const NVRAM_GENERAL_SETTINGS *pst_general, _out_ UBYTE *data)
{
    USHORT nvram_offset = 0;

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"JavaGenStructToBuffer()","Entry"));

    NVRAM_COPY (data+nvram_offset, &(pst_general->_inuse_and_checksum),         nvram_offset, NVRAM_BYTE);
    NVRAM_COPY (data+nvram_offset, &(pst_general->startup_entry_point_index),   nvram_offset, NVRAM_BYTE);
    NVRAM_COPY (data+nvram_offset, &(pst_general->local_time_offset),           nvram_offset, NVRAM_SHORT);
    NVRAM_COPY (data+nvram_offset, &(pst_general->banner_timeout),              nvram_offset, NVRAM_SHORT);
    NVRAM_COPY (data+nvram_offset, &(pst_general->booked_program_alert_time),   nvram_offset, NVRAM_SHORT);
    NVRAM_COPY (data+nvram_offset,  (pst_general->box_language.lang),           nvram_offset, (NVRAM_BYTE*3));
    NVRAM_COPY (data+nvram_offset, &(pst_general->auto_tune_option),            nvram_offset, NVRAM_BYTE);
    NVRAM_COPY (data+nvram_offset, &(pst_general->no_subtitles_on_same_audio),  nvram_offset, NVRAM_BYTE);
    NVRAM_COPY (data+nvram_offset, &(pst_general->urgent_mail_on),              nvram_offset, NVRAM_BYTE);
    NVRAM_COPY (data+nvram_offset, &(pst_general->region_id),                   nvram_offset, NVRAM_SHORT);
    NVRAM_COPY (data+nvram_offset, &(pst_general->broadcaster_network_id),      nvram_offset, NVRAM_SHORT);
    NVRAM_COPY (data+nvram_offset, &(pst_general->PPV_password_on),             nvram_offset, NVRAM_BYTE);
    NVRAM_COPY (data+nvram_offset, &(pst_general->current_currency_format_num), nvram_offset, NVRAM_BYTE);
    NVRAM_COPY (data+nvram_offset, &(pst_general->display_type),                nvram_offset, NVRAM_BYTE);
    NVRAM_COPY (data+nvram_offset, &(pst_general->bouquet_id),                  nvram_offset, NVRAM_SHORT);
    NVRAM_COPY (data+nvram_offset, &(pst_general->satcr_mode),                  nvram_offset, NVRAM_BYTE);
    NVRAM_COPY (data+nvram_offset, &(pst_general->num_of_lnb_config),           nvram_offset, NVRAM_BYTE);
    NVRAM_COPY (data+nvram_offset, &(pst_general->active_ir_unit),              nvram_offset, NVRAM_BYTE);
    NVRAM_COPY (data+nvram_offset, &(pst_general->remote_tv_enabled),           nvram_offset, NVRAM_BYTE);
    NVRAM_COPY (data+nvram_offset, &(pst_general->ffs_list_start_index),        nvram_offset, NVRAM_SHORT);
    NVRAM_COPY (data+nvram_offset,  (pst_general->spare_bytes),                 nvram_offset, (NVRAM_BYTE * NVRAM_NUM_SPARE_BYTES));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"JavaGenStructToBuffer()","Exit"));

    return OK;
}

/************************************************************************************
 *                                                                                  *
 *  Function Name   : MapLJavaGeneralSettings                                       *
 *                                                                                  *
 *  Description     : Map the general settings from Legacy java to Java6.0          *
 *                                                                                  *
 *  Parameters      : NVRAM_MAPPER_INFO  - mapper details                           *
 *                                                                                  *
 *  Returns         : Status as OK or ERROR                                         *
 *                                                                                  *
 ************************************************************************************/
static STATUS
     MapLJavaGeneralSettings(_in_out_ NVRAM_MAPPER_INFO *pst_mapinfo)
{
    STATUS                              status              = ERROR;
    USHORT                              desc_index          = 0;
    NVRAM_GENERAL_SETTINGS              st_general_jepg     = {0};
    NVRAM_GENERAL_SETTINGS_JNVMAP_AKADO st_general_ljepg    = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"MapLJavaGeneralSettings()","Entry"));

    /* Move the nvram buffer offset to General Settings, as we are going to map it now*/
    pst_mapinfo->new_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_GENERAL_SETTINGS, pst_mapinfo->cur_nvdesc, &desc_index );
    pst_mapinfo->old_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_GENERAL_SETTINGS_AKADO_14, pst_mapinfo->pre_nvdesc, &desc_index );

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapLJavaGeneralSettings ","old_offset[%lu] new_offset[%lu]", pst_mapinfo->old_offset, pst_mapinfo->new_offset));

    /* get the legacy java general strucute from the nvram buffer */
    BufferToLegacyJGenStruct((pst_mapinfo->old_nvram_start + pst_mapinfo->old_offset), &st_general_ljepg);

    if ((GET_INUSE(&st_general_ljepg) != 0) &&
                    (GET_CHECKSUM(&st_general_ljepg) == CheckSum((pst_mapinfo->old_nvram_start+pst_mapinfo->old_offset), pst_mapinfo->pre_nvdesc[desc_index].size)))
    {

            st_general_jepg.startup_entry_point_index = st_general_ljepg.startup_entry_point_index;

            st_general_jepg.banner_timeout = st_general_ljepg.banner_timeout;

            memcpy((void*)&st_general_jepg.box_language, (void*)&st_general_ljepg.box_language, sizeof(ISO639));


            st_general_jepg.urgent_mail_on = st_general_ljepg.urgent_mail_on;

            /* Copying all the data from old NVRAM Map to new nvram Map */
            st_general_jepg.local_time_offset           = st_general_ljepg.local_time_offset;
            st_general_jepg.booked_program_alert_time   = st_general_ljepg.booked_program_alert_time;
            st_general_jepg.auto_tune_option            = st_general_ljepg.auto_tune_option;
            st_general_jepg.region_id                   = st_general_ljepg.region_id;
            st_general_jepg.PPV_password_on             = st_general_ljepg.PPV_password_on;
            st_general_jepg.current_currency_format_num = st_general_ljepg.current_currency_format_num;
            st_general_jepg.display_type                = st_general_ljepg.display_type;

			st_general_jepg.broadcaster_network_id		= CLIENT_GetPrimaryBroadcasterNetworkId();

            SET_INUSE(&st_general_jepg._inuse_and_checksum, 1);
            SET_CHECKSUM(&st_general_jepg._inuse_and_checksum, CheckSum(&st_general_jepg,sizeof(NVRAM_GENERAL_SETTINGS)));
            /* The remaining st_general_jepg setting are filled with zero, since the st_general_jepg structure is initialized to zero */

            /* Put the mapped strucute into the new nvram buffer */
            status = JavaGenStructToBuffer(&st_general_jepg, (pst_mapinfo->new_nvram_start + pst_mapinfo->new_offset));
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"MapLJavaGeneralSettings()","Exit"));

    return status;
}

/************************************************************************************
 *                                                                                  *
 *  Function Name   : JavaFavStructToBuffer                                         *
 *                                                                                  *
 *  Description     : Copy the Favorite list Data from NVRAM_FAVORITE_LIST structure to Buffer  *
 *                                                                                  *
 *  Parameters      : NVRAM_FAVORITE_LIST    - copy this Favorite channel into the buffer       *
 *                data - Byte buffer, where to copy the given Favorite channel      *
 *                                                                                  *
 *  Returns         : Status as OK or ERROR                                         *
 *                                                                                  *
 ************************************************************************************/
static STATUS
    JavaFavStructToBuffer(_in_ const NVRAM_FAVORITE_LIST *pst_favorite_list, _out_ UBYTE *data)
{
    USHORT fav_loop     = 0;
    USHORT nvram_offset = 0;

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"JavaFavStructToBuffer()","Entry"));

    NVRAM_COPY (data+nvram_offset, &(pst_favorite_list->_inuse_and_checksum), nvram_offset, NVRAM_BYTE);
    for(fav_loop = 0; fav_loop < CLIENT_MAX_FAV_SERVICES_15; fav_loop++)
    {
        NVRAM_COPY (data+nvram_offset, &(pst_favorite_list->fav_channel[fav_loop].pseudo_ch),   nvram_offset, NVRAM_SHORT);
        NVRAM_COPY (data+nvram_offset, &(pst_favorite_list->fav_channel[fav_loop].user_id),     nvram_offset, NVRAM_BYTE);
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"JavaFavStructToBuffer()","Exit"));

    return OK;
}

/************************************************************************************
 *                                                                                  *
 *  Function Name   : BufferToLegacyJFavStruct                                              *
 *                                                                                  *
 *  Description     : Copy the data from Buffer to NVRAM_FAVORITE_CHANNEL_JNVMAP_AKADO      *
 *                 structure                                                            *
 *                                                                                  *
 *  Parameters      : data - Byte buffer, where to get the fav chan                             *
 *                NVRAM_FAVORITE_CHANNEL_JNVMAP_AKADO - Copy the fav chan in this structure*
 *                                                                                  *
 *  Returns         : Status as OK or ERROR                                             *
 *                                                                                  *
 ************************************************************************************/
static STATUS
    BufferToLegacyJFavStruct(_in_ UBYTE *data, _out_ NVRAM_FAVORITE_CHANNEL_JNVMAP_AKADO *pst_favorite)
{
    USHORT nvram_offset =   0;

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"BufferToLegacyJFavStruct()","Entry"));

    NVRAM_COPY( &(pst_favorite->_inuse_and_checksum),data+nvram_offset, nvram_offset,NVRAM_BYTE);
    NVRAM_COPY( &(pst_favorite->pseudo_ch),data+nvram_offset, nvram_offset,NVRAM_SHORT);

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"BufferToLegacyJFavStruct()","Exit"));

    return (OK);
}

/*Map the favorite list from Legacy java to Java6.0*/
/************************************************************************************
 *                                                                                  *
 *  Function Name   : MapLJavaFavorites                                             *
 *                                                                                  *
 *  Description     : Map the favorite list from Legacy java to Java6.0             *
 *                                                                                  *
 *  Parameters      : NVRAM_MAPPER_INFO  - mapper details                           *
 *                                                                                  *
 *  Returns         : Status as OK or ERROR                                         *
 *                                                                                  *
 ************************************************************************************/
static STATUS
    MapLJavaFavorites(_in_out_ NVRAM_MAPPER_INFO *pst_mapinfo )
{
    STATUS                              status                  = ERROR;
    USHORT                              fav_loop                = 0;
    USHORT                              cur_desc_index          = 0;
    USHORT                              prev_desc_index         = 0;
    USHORT                              num_of_favorites        = 0;
    NVRAM_FAVORITE_LIST                 st_fav_list_jepg        = {0};
    NVRAM_FAVORITE_CHANNEL_JNVMAP_AKADO st_fav_channel_ljepg    = {0};

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"MapLJavaFavorites()","Entry"));

    /* Move the nvram buffer offset to favourites, as we are going to map it now*/
    pst_mapinfo->old_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_FAVORITE_CHANNEL_AKADO_14, pst_mapinfo->pre_nvdesc, &prev_desc_index );
    pst_mapinfo->new_offset = NVRAMMAPPER_GetMapOffsetForItemId( NV_FAVORITE_CHANNEL, pst_mapinfo->cur_nvdesc, &cur_desc_index );

    NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"MapLJavaFavorites ","old_offset[%lu] new_offset[%lu]", pst_mapinfo->old_offset, pst_mapinfo->new_offset));

    if ( pst_mapinfo->pre_nvdesc[prev_desc_index].num_elements < CLIENT_MAX_FAV_SERVICES_15)
    {
        num_of_favorites = pst_mapinfo->pre_nvdesc[prev_desc_index].num_elements;
    }
    else
    {
        num_of_favorites = CLIENT_MAX_FAV_SERVICES_15;
    }


    for (fav_loop = 0; fav_loop < num_of_favorites; fav_loop++)
    {
        BufferToLegacyJFavStruct((pst_mapinfo->old_nvram_start + pst_mapinfo->old_offset), &st_fav_channel_ljepg);

        if ((GET_INUSE(&st_fav_channel_ljepg) != 0) &&
                (GET_CHECKSUM(&st_fav_channel_ljepg) == CheckSum((pst_mapinfo->old_nvram_start+pst_mapinfo->old_offset), pst_mapinfo->pre_nvdesc[prev_desc_index].size)))
        {
            st_fav_list_jepg.fav_channel[fav_loop].pseudo_ch = st_fav_channel_ljepg.pseudo_ch;

            if (st_fav_channel_ljepg.pseudo_ch != ILLEGAL_CHANNEL_NUMBER)
            {
                st_fav_list_jepg.fav_channel[fav_loop].user_id  = 0;
            }
            else
            {
                st_fav_list_jepg.fav_channel[fav_loop].user_id  = ILLEGAL_USER_ID;
            }

            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"JMapCEPGFavorites ","index[%d] pseudo_ch[%d] user_id[%d]",
                        fav_loop,
                        st_fav_list_jepg.fav_channel[fav_loop].pseudo_ch,
                        st_fav_list_jepg.fav_channel[fav_loop].user_id));
        }
        else
        {
            st_fav_list_jepg.fav_channel[fav_loop].pseudo_ch = ILLEGAL_CHANNEL_NUMBER;
            st_fav_list_jepg.fav_channel[fav_loop].user_id  = ILLEGAL_USER_ID;
        }

        pst_mapinfo->old_offset += pst_mapinfo->pre_nvdesc[prev_desc_index].size;
    }

    /* Reset the rest of the favorites service */
    for (fav_loop = num_of_favorites;fav_loop < CLIENT_MAX_FAV_SERVICES_15; fav_loop++)
    {
        st_fav_list_jepg.fav_channel[fav_loop].pseudo_ch = ILLEGAL_CHANNEL_NUMBER;
        st_fav_list_jepg.fav_channel[fav_loop].user_id  = ILLEGAL_USER_ID;
    }

    SET_INUSE(&st_fav_list_jepg._inuse_and_checksum, 1);
    SET_CHECKSUM(&st_fav_list_jepg._inuse_and_checksum, CheckSum(&st_fav_list_jepg,sizeof(NVRAM_FAVORITE_LIST)));

    status = JavaFavStructToBuffer(&st_fav_list_jepg, (pst_mapinfo->new_nvram_start + pst_mapinfo->new_offset));

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"MapLJavaFavorites()","Exit"));

    return status;
}

/************************************************************************************
 *                                                                                  *
 *  Function Name   : LEGACYJNVMAPPER_DoMapping                                     *
 *                                                                                  *
 *  Description     : Does the nvram mapping from Legacy JEPG to JEPG 6.0           *
 *                                                                                  *
 *  Parameters      : NVRAM_MAPPER_INFO  - mapper details                           *
 *                                                                                  *
 *  Returns         : Status as OK or ERROR                                         *
 *                                                                                  *
 ************************************************************************************/
STATUS
    LEGACYJNVMAPPER_DoMapping(_in_out_ NVRAM_MAPPER_INFO *pst_mapinfo )

{
    STATUS      status                  = ERROR;
    ULONG       new_nvram_size          = 0;

    NVRAM_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_FUN_LINE,"LEGACYJNVMAPPER_DoMapping()","Entry"));

    if ( (pst_mapinfo != NULL) && (pst_mapinfo->old_nvram_start != NULL) \
            && (pst_mapinfo->pre_nvdesc != NULL) && (pst_mapinfo->cur_nvdesc != NULL) )
    {
        /*Calculate the required buffer size for mapping */
        new_nvram_size = NVRAMMAPPER_GetNvramTotalSize(pst_mapinfo->cur_nvdesc);
        NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"LEGACYJNVMAPPER_DoMapping ","new_nvram_size[%lu]", new_nvram_size));

        if(new_nvram_size != 0)
        {
            /*Allocate the heap memory according to the required NVRAM size for mapping*/
            pst_mapinfo->new_nvram_start = (UBYTE *)APIMalloc((size_t)new_nvram_size);
            NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"LEGACYJNVMAPPER_DoMapping malloc address[0x%x]", pst_mapinfo->new_nvram_start));

            if (pst_mapinfo->new_nvram_start != NULL)
            {
                /*Map the NVRAM data from Legacy java to Java6.0, which is having change in structure element */
                status = MapLJavaGeneralSettings(pst_mapinfo);

                if (status == OK )
                {
                    status = MapLJavaFavorites(pst_mapinfo);

                    /* Map the NVRAM data from Legacy java to Java6.0, which is having change in array size but no changes in structure */
                    status |= MapLJavaToJEPGForChangeInArraySize(pst_mapinfo,NV_BLOCKED_CHANNEL_AKADO_14,NV_BLOCKED_CHANNEL);
                    status |= MapLJavaToJEPGForChangeInArraySize(pst_mapinfo,NV_BOOKED_PROGRAM_AKADO_14,NV_BOOKED_PROGRAM);

                    /* Map the Structure from Legacy java to Java6.0, which is not having any changes*/
                    status |= MapLJavaToJEPGForNoChangeInStruct(pst_mapinfo, NV_ACTIVE_USER_AKADO_14, NV_ACTIVE_USER);
                    status |= MapLJavaToJEPGForNoChangeInStruct(pst_mapinfo, NV_XTV_GENERAL_SETTINGS_AKADO_14, NV_XTV_GENERAL_SETTINGS);
                    status |= MapLJavaToJEPGForNoChangeInStruct(pst_mapinfo, NV_DOLBY_DIGITAL_SETTINGS_AKADO_14, NV_DOLBY_DIGITAL_SETTINGS);
                    status |= MapLJavaToJEPGForNoChangeInStruct(pst_mapinfo, NV_LAST_TUNED_CHANNEL_AKADO_14, NV_LAST_TUNED_CHANNEL);
                    status |= MapLJavaToJEPGForNoChangeInStruct(pst_mapinfo, NV_ENTRY_POINT_AKADO_14, NV_ENTRY_POINT);
                    status |= MapLJavaToJEPGForNoChangeInStruct(pst_mapinfo, NV_USER_AKADO_14, NV_USER);
                    status |= MapLJavaToJEPGForNoChangeInStruct(pst_mapinfo, NV_EPG_BUFFER_AKADO_14, NV_EPG_BUFFER);
                    status |= MapLJavaToJEPGForNoChangeInStruct(pst_mapinfo, NV_SCART_SETTINGS_AKADO_14, NV_SCART_SETTINGS);
                }
            }
            else
            {
                NVRAM_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,"DoNvramMappingForJavaEPG  malloc FAILED size[%lu] ", new_nvram_size));
                status = ERROR;
            }

            if ( pst_mapinfo->old_nvram_start != NULL )
            {
                NVRAM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_FUN_LINE,"LEGACYJNVMAPPER_DoMapping ","APIFree Address[%x]", pst_mapinfo->old_nvram_start));
                APIFree(pst_mapinfo->old_nvram_start);
                pst_mapinfo->old_nvram_start = NULL;
            }

            /* Make new nvram cache as old nvram cache for next mapping.
             * As the old_nvram_start pointer is freed and assigned with new_nvram_start here, after UpdateNvram()
             * we need to free old_nvram_start, as it contains the new_nvram_start now
             */
            pst_mapinfo->old_nvram_start = pst_mapinfo->new_nvram_start;
            pst_mapinfo->new_nvram_start = NULL;
        }
    }

    NVRAM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_FUN_LINE,"LEGACYJNVMAPPER_DoMapping()","Exit"));

    return status;
}

#endif /* FEATURE_EPGE_LEGACY_JAVA_NVRAM_MAPPER */

