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
*  Task/Module Name            : BinXML Helper / Query Controller
*  File Name                   : mhsi_qc_binxml_hlpr.c
*  Author                      : Srinivasa Gopala.P.K.
*  Originated                  : 06/05/2010
*
*  Description                 : This source file implements the functionality
*                                to interact with BinXML component and responsible
*                                for providing BinXML decoding functions.
*
******************************************************************************/
/* ANSI Includes */
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

#include <string.h>
#include <stdint.h>
#include <stdbool.h>

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

/* CMCF Includes */
#include "system_common.h"
#include "systemutil_common.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemtime.h"
#include "diag_log.h"
#include "systemutil_nsa.h"
#include "systemstring.h"

/* API Includes  */
#include "binxml_api.h"
#include "apimhsi.h"
#include "dbengine_api.h"

/* MHSI Includes */
#include "mhsi_internal.h"
#include "mhsi_cc_iftoqc.h"
#include "mhsi_memman.h"
#include "mhsi_qc_internal.h"
#include "mhsi_qc_binxml_hlpr.h"
#include "mhsi_log.h"

#define MHSI_QC_PRESET_CONTENT_FIELDS(X)\
{\
    (X)->description_index = -1;\
    (X)->group_index = -1;\
    (X)->rating_index = -1;\
    (X)->related_material_index = -1;\
    (X)->media_list_index = -1;\
    (X)->event_handle_index = -1;\
}

#define MHSI_QC_PRESET_GROUP_FIELDS(X)\
{\
    (X)->description_index = -1;\
    (X)->child_group_index = -2;\
    (X)->season_num = 0U;\
}

#define MHSI_QC_PRESET_EVENT_FIELDS(X)\
{\
    (X)->price_index = -1;\
}

#define MHSI_QC_PRESET_SERVICE_FIELDS(X)\
{\
    (X)->offer_id_index = -1;\
    (X)->media_list_index = -1;\
}

#define MHSI_QC_PRESET_SERVICE_GROUP_FIELDS(X)\
{\
    (X)->description_indx = -1;\
    (X)->child_group_indx = -1;\
}


#define MHSI_QC_XML_FIELD_OFFSET_UNKNOWN (0xFFFFFFFFU)

#define IS_DECODER_SCHEMA_FILE(x)   (strstr((x),".pbd"))


extern unsigned char mhsi_content_schema[];
extern unsigned char mhsi_content_decoder_init[];
extern unsigned char mhsi_group_schema[];
extern unsigned char mhsi_group_decoder_init[];
extern unsigned char mhsi_event_schema[];
extern unsigned char mhsi_event_decoder_init[];

extern MHSI_QC_CONTEXT_MGMT g_mhsi_qc_resource_mgmt;

static MHSI_QC_BINXML_DECODER_CONFIG f_decoder_config[MHSI_QC_MAX_NUM_OF_SCHEMAS];

static MHSI_QC_CONTENT_SCHEMA_FIELD_OFFSETS f_mhsi_qc_content_offsets;

static MHSI_QC_GROUP_SCHEMA_FIELD_OFFSETS f_mhsi_qc_group_offsets;

static MHSI_QC_EVENT_SCHEMA_FIELD_OFFSETS f_mhsi_qc_event_offsets;

static MHSI_QC_SERVICE_SCHEMA_FIELD_OFFSETS f_mhsi_qc_service_offsets;

static MHSI_QC_SERVICE_GROUP_SCHEMA_FIELD_OFFSETS f_mhsi_qc_service_group_offsets;

static MHSI_INT_STATUS MHSI_QC_UnlockBinXMLMutex(void);

static MHSI_INT_STATUS MHSI_QC_LockBinXMLMutex(void);

static MHSI_INT_STATUS MHSI_QC_LockContentSchemaMutex(void);

static MHSI_INT_STATUS MHSI_QC_UnlockContentSchemaMutex(void);

static MHSI_INT_STATUS MHSI_QC_LockGrpSchemaMutex(void);

static MHSI_INT_STATUS MHSI_QC_UnlockGrpSchemaMutex(void);

static MHSI_INT_STATUS MHSI_QC_LockEventSchemaMutex(void);

static MHSI_INT_STATUS MHSI_QC_UnlockEventSchemaMutex(void);

static MHSI_INT_STATUS MHSI_QC_LockServiceSchemaMutex(void);

static MHSI_INT_STATUS MHSI_QC_UnlockServiceSchemaMutex(void);

static MHSI_INT_STATUS MHSI_QC_InitBinXMLDecoderWithDynamicSchema(MHSI_QC_XML_SCHEMA_TYPE schema_type);

static MHSI_INT_STATUS MHSI_QC_RigDecoder(
                            MHSI_QC_XML_SCHEMA_TYPE schema_type);

static MHSI_INT_STATUS MHSI_QC_RestoreDecoder(
                                MHSI_QC_XML_SCHEMA_TYPE schema_type);

static void MHSI_QC_ResetXMLFieldOffsets(
                            MHSI_QC_XML_SCHEMA_TYPE schema_type);

BINXML_API_STATUS MHSI_QC_DecodeByTagCallback(
                                            BINXML_API_DECODER_HANDLE *decoder_handle,
                                            void* arg,
                                            BINXML_API_DECODER_OUTPUT* result);

BINXML_API_STATUS MHSI_QC_EventSchemaCallback(
                                            BINXML_API_DECODER_HANDLE *decoder_handle,
                                            void* arg,
                                            BINXML_API_DECODER_OUTPUT* result);

BINXML_API_STATUS MHSI_QC_GroupSchemaCallback(
                                            BINXML_API_DECODER_HANDLE *decoder_handle,
                                            void* arg,
                                            BINXML_API_DECODER_OUTPUT* result);

BINXML_API_STATUS MHSI_QC_ContentSchemaCallback(
                                            BINXML_API_DECODER_HANDLE *decoder_handle,
                                            void* arg,
                                            BINXML_API_DECODER_OUTPUT* result);

BINXML_API_STATUS MHSI_QC_ServiceSchemaCallback(
                                            BINXML_API_DECODER_HANDLE *decoder_handle,
                                            void* arg,
                                            BINXML_API_DECODER_OUTPUT* result);

/*******************************************************************************
 *  Function Name : MHSI_QC_DecodeByTagCallback
 ******************************************************************************/
 /*!
 *  @brief          callback function to extract decoded elements by tag.
 *
 *  @param[in]      decoder_handle  - handle of the decoder.
 *  @param[in]      arg             - user cookie passed before decoding.
 *  @param[out]     result          - output from the binxml decoder.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
BINXML_API_STATUS MHSI_QC_DecodeByTagCallback(
                                            BINXML_API_DECODER_HANDLE *decoder_handle,
                                            void* arg,
                                            BINXML_API_DECODER_OUTPUT* result)
/******************************************************************************/
{
    BINXML_API_STATUS status = BINXML_API_STATUS_OK;
    MHSI_QC_BINXML_TAG* tag;
    char* tag_name = NULL;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_DecodeByTagCallback");
    MHSI_QC_LOG_FN_ENTRY();

    decoder_handle = decoder_handle;
    result = result;

    if(BINXML_API_OUTPUT_TYPE_ELEMENT_DECODED_RESULT == result->output_type)
    {
        switch(result->output_element.decoded_element->native_type)
        {
            case BINXML_API_NATIVE_TYPE_INT32:
            {
                MHSI_QC_LOG_INFO1(("tag: %s | value: %d ",
                    result->output_element.decoded_element->tag_name,
                    result->output_element.decoded_element->tag_value.int_value));
            }
            break;

            case BINXML_API_NATIVE_TYPE_STRING_UTF8:
            {
                MHSI_QC_LOG_INFO1(("tag: %s | value: %s ",
                    result->output_element.decoded_element->tag_name,
                    result->output_element.decoded_element->tag_value.string_value));
            }
            break;

            default:
            {
                MHSI_QC_LOG_INFO1(("Unknown native type : %u",
                                   result->output_element.decoded_element->native_type));
            }
            break;
        }

        tag = arg;

        tag_name = strchr((char*)result->output_element.decoded_element->tag_name,
                           ':');

        if(NULL == tag_name)
        {
            tag_name = (char*)result->output_element.decoded_element->tag_name;
        }

        else
        {
            tag_name += 1;
        }

        if(!strcmp(tag->tag_sought,
                   tag_name))
        {
            tag->tag_found = (bool)true;

            switch(result->output_element.decoded_element->native_type)
            {
                case BINXML_API_NATIVE_TYPE_INT32:
                {
                    *(tag->tag_value.int_value) =
                        result->output_element.decoded_element->tag_value.int_value;
                }
                break;

                case BINXML_API_NATIVE_TYPE_STRING_UTF8:
                {
                    strcpy(tag->tag_value.string_value,
                           (char*)result->output_element.decoded_element->tag_value.string_value);
                }
                break;

                default:
                {
                    MHSI_QC_LOG_ERROR(("Unknown Native Type."));
                }
                break;
            }

            status = BINXML_API_STATUS_STOP_DECODE;
        }

    }
    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_RecognizeEventElemStart
 ******************************************************************************/
 /*!
 *  @brief          callback function to extract decoded elements w.r.t group
 *                  schema.
 *
 *  @param[in]      tag  - XML tag.
 *  @param[in/out]  decoded_fields - structure of type
 *                                   MHSI_QC_EVENT_SCHEMA_FIELDS in which
 *                                   the index manipulation is to be done.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static BINXML_API_STATUS MHSI_QC_RecognizeEventElemStart(
                                                    char* parent_name,
                                                    const char* tag,
                                                    MHSI_QC_EVENT_SCHEMA_FIELDS* decoded_fields)
/******************************************************************************/
{
    BINXML_API_STATUS status = BINXML_API_STATUS_OK;

    parent_name = parent_name;

    if(!(strcmp(tag, "price")))
    {
        if(decoded_fields->price_index <
                        MHSI_QC_MAX_PRICE_OCCURRENCES)
        {
            decoded_fields->price_index += 1;
        }

        else
        {
            status = BINXML_API_STATUS_SKIP_ELEMENT;
        }

    }
    else  if(!(strcmp(tag, "audio")))
    {
        if(decoded_fields->audio_index<
                        MHSI_QC_MAX_AUDIO_OCCURRENCES)
        {
            decoded_fields->audio_index += 1;
        }

        else
        {
            status = BINXML_API_STATUS_SKIP_ELEMENT;
        }
    }
    else if(!(strcmp(tag, "subtitle")))
    {
        if(decoded_fields->subtitle_index <
                        MHSI_QC_MAX_SUBTITLE_OCCURRENCES)
        {
            decoded_fields->subtitle_index += 1;
        }

        else
        {
            status = BINXML_API_STATUS_SKIP_ELEMENT;
        }
    }
    else
    {
        /* nop */
    }

    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_FieldEventResult
 ******************************************************************************/
 /*!
 *  @brief          callback function to extract decoded elements w.r.t group
 *                  schema.
 *
 *  @param[in]      tag_name  - XML tag.
 *  @param[in]      decoded_fields - MHSI_QC_EVENT_SCHEMA_FIELDS structure
 *                                   into which results are to be filled.
 *  @param[out]     result          - output from the binxml decoder.
 *
 ******************************************************************************/
static void MHSI_QC_FieldEventResult(
                        const char* parent_name,
                        const char* tag_name,
                        MHSI_QC_EVENT_SCHEMA_FIELDS* decoded_fields,
                        const BINXML_API_DECODER_OUTPUT* result)
/******************************************************************************/
{
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_FieldEventResult");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {

        switch(result->output_element.decoded_element->native_type)
        {
            case BINXML_API_NATIVE_TYPE_INT32:
            {
                MHSI_QC_LOG_INFO1(("tag: %s | value: %d ",
                    result->output_element.decoded_element->tag_name,
                    result->output_element.decoded_element->tag_value.int_value));
            }
            break;

            case BINXML_API_NATIVE_TYPE_STRING_UTF8:
            {
                MHSI_QC_LOG_INFO1(("tag: %s | value: %s ",
                    result->output_element.decoded_element->tag_name,
                    result->output_element.decoded_element->tag_value.string_value));
            }
            break;

            default:
            {
                MHSI_QC_LOG_INFO1(("Unknown native type : %u",
                                   result->output_element.decoded_element->native_type));
            }
            break;
        }

        if((decoded_fields->required_fields) & MHSI_QC_EVT_SCHEMA_FIELD_OPPV)
        {
            if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_event_offsets.oppv_identifier)
            {
                if(!strcmp(tag_name, "oppvCode"))
                {
                    f_mhsi_qc_event_offsets.oppv_identifier =
                                    (uint32_t)result->output_element.decoded_element->tag_offset;
                }
            }

            if(f_mhsi_qc_event_offsets.oppv_identifier ==
                                (uint32_t)result->output_element.decoded_element->tag_offset)
            {
                if(result->output_element.decoded_element->tag_value.string_value)
                {
                    /* oppv_identifier is 5 characters long (not inclusive of NULL character), therefore
                       the decoded_fields->oppv_identifier will not be a null terminated string */
                    memcpy(decoded_fields->oppv_identifier,
                           (const char*)result->output_element.decoded_element->tag_value.string_value,
                           (size_t)((MHSI_QC_MAX_OPPV_CODE_SIZE >
                                        strlen((char*)result->output_element.decoded_element->tag_value.string_value))?
                                        strlen((char*)result->output_element.decoded_element->tag_value.string_value):
                                        MHSI_QC_MAX_OPPV_CODE_SIZE));

                }
                break;
            }
        }
        if((decoded_fields->required_fields) & MHSI_QC_EVT_SCHEMA_FIELD_PURCHASE)
        {
            if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_event_offsets.price)
            {
                if(!strcmp(tag_name, "price"))
                {
                    f_mhsi_qc_event_offsets.price =
                                    (uint32_t)result->output_element.decoded_element->tag_offset;
                }
            }

            if(f_mhsi_qc_event_offsets.price ==
                                (uint32_t)result->output_element.decoded_element->tag_offset)
            {
                if((decoded_fields->price_index) < MHSI_QC_MAX_PRICE_OCCURRENCES)
                {
                    decoded_fields->price[decoded_fields->price_index].price =
                                    (uint32_t)result->output_element.decoded_element->tag_value.int_value;
                }
                break;
            }

            if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_event_offsets.currency_id)
            {
                if(!strcmp(tag_name, "currencyId"))
                {
                    f_mhsi_qc_event_offsets.currency_id =
                                    (uint32_t)result->output_element.decoded_element->tag_offset;
                }
            }

            if(f_mhsi_qc_event_offsets.currency_id ==
                                (uint32_t)result->output_element.decoded_element->tag_offset)
            {
                if(decoded_fields->price_index < MHSI_QC_MAX_PRICE_OCCURRENCES)
                {
                    decoded_fields->price[decoded_fields->price_index].currency_id =
                                    (uint32_t)result->output_element.decoded_element->tag_value.int_value;
                }
                break;
            }

            if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_event_offsets.exp_delta)
            {
                if(!strcmp(tag_name, "exponentDelta"))
                {
                    f_mhsi_qc_event_offsets.exp_delta =
                                    (uint32_t)result->output_element.decoded_element->tag_offset;
                }
            }

            if(f_mhsi_qc_event_offsets.exp_delta ==
                                (uint32_t)result->output_element.decoded_element->tag_offset)
            {
                if(decoded_fields->price_index < MHSI_QC_MAX_PRICE_OCCURRENCES)
                {
                    decoded_fields->price[decoded_fields->price_index].exponent_delta =
                                    (uint32_t)result->output_element.decoded_element->tag_value.int_value;
                }
                break;
            }

            if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_event_offsets.currency_code)
            {
                if(!strcmp(tag_name, "currencyCode"))
                {
                    f_mhsi_qc_event_offsets.currency_code =
                                    (uint32_t)result->output_element.decoded_element->tag_offset;
                }
            }

            if(f_mhsi_qc_event_offsets.currency_code ==
                                (uint32_t)result->output_element.decoded_element->tag_offset)
            {
                if(decoded_fields->price_index < MHSI_QC_MAX_PRICE_OCCURRENCES)
                {
                    /* Copy the 3-byte country code*/
                    memcpy(
                        decoded_fields->price[decoded_fields->price_index].currency_code,
                        result->output_element.decoded_element->tag_value.string_value,
                        (size_t)MHSI_QC_ISO_CURRENCY_CODE_LENGTH);
                }
                break;
            }

        }

        if(!(strcmp(parent_name, "ippvProductId")))
        {
            if((decoded_fields->required_fields) & MHSI_QC_EVT_SCHEMA_FIELD_IPPV)
            {
                if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_event_offsets.ippv_code)
                {
                    if(!strcmp(tag_name, "id"))
                    {
                        f_mhsi_qc_event_offsets.ippv_code =
                                        (uint32_t)result->output_element.decoded_element->tag_offset;
                    }
                }

                if(f_mhsi_qc_event_offsets.ippv_code ==
                                    (uint32_t)result->output_element.decoded_element->tag_offset)
                {
                    if(result->output_element.decoded_element->tag_value.string_value)
                    {
                        strncpy(decoded_fields->ippv_code,
                                (char*)result->output_element.decoded_element->tag_value.string_value,
                                (size_t)(sizeof(decoded_fields->ippv_code) - 1U));
                        decoded_fields->ippv_code[(sizeof(decoded_fields->ippv_code) - 1U)] = 0U;
                    }
                    break;
                }

                if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_event_offsets.pre_buy_window)
                {
                    if(!strcmp(tag_name, "preBuyWin"))
                    {
                        f_mhsi_qc_event_offsets.pre_buy_window =
                                        (uint32_t)result->output_element.decoded_element->tag_offset;
                    }
                }

                if(f_mhsi_qc_event_offsets.pre_buy_window ==
                                    (uint32_t)result->output_element.decoded_element->tag_offset)
                {
                    decoded_fields->pre_buy_window =
                           result->output_element.decoded_element->tag_value.int_value;
                    break;
                }

                if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_event_offsets.post_buy_window)
                {
                    if(!strcmp(tag_name, "postBuyWin"))
                    {
                        f_mhsi_qc_event_offsets.post_buy_window =
                                        (uint32_t)result->output_element.decoded_element->tag_offset;
                    }
                }

                if(f_mhsi_qc_event_offsets.post_buy_window ==
                                    (uint32_t)result->output_element.decoded_element->tag_offset)
                {
                    decoded_fields->post_buy_window =
                           result->output_element.decoded_element->tag_value.int_value;
                    break;
                }

            }
        }

        if((decoded_fields->required_fields) & MHSI_QC_EVT_SCHEMA_FIELD_CA_INFO)
        {
            if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_event_offsets.nasp)
            {
                if(!strcmp(tag_name, "caDescriptor"))
                {
                    f_mhsi_qc_event_offsets.nasp =
                                    (uint32_t)result->output_element.decoded_element->tag_offset;
                }
            }

            if(f_mhsi_qc_event_offsets.nasp ==
                                (uint32_t)result->output_element.decoded_element->tag_offset)
            {
                if(result->output_element.decoded_element->tag_value.string_value)
                {
                    strncpy(decoded_fields->nasp,
                           (char*)result->output_element.decoded_element->tag_value.string_value,
                           (size_t)(sizeof(decoded_fields->nasp) - 1U));
                    decoded_fields->nasp[(sizeof(decoded_fields->nasp) - 1U)] = 0U;
                }
                break;
            }
        }

        if(!(strcmp(parent_name, "copyControlInfo")))
        {
            if((decoded_fields->required_fields) & MHSI_QC_EVT_SCHEMA_FIELD_COPY_CTRL)
            {
                if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_event_offsets.copy_ctrl)
                {
                    if(!strcmp(tag_name, "value"))
                    {
                        f_mhsi_qc_event_offsets.copy_ctrl =
                                        (uint32_t)result->output_element.decoded_element->tag_offset;
                    }
                }

                if(f_mhsi_qc_event_offsets.copy_ctrl ==
                                    (uint32_t)result->output_element.decoded_element->tag_offset)
                {
                    decoded_fields->copy_ctrl_info =
                                        (uint32_t)result->output_element.decoded_element->tag_value.int_value;
                    break;
                }
            }
        }

        if(!(strcmp(parent_name, "audio")))
        {
            if((decoded_fields->required_fields) & MHSI_QC_EVT_SCHEMA_FIELD_AUDIO)
            {
                if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_event_offsets.audio_type)
                {
                    if(!strcmp(tag_name, "value"))
                    {
                        f_mhsi_qc_event_offsets.audio_type =
                                        (uint32_t)result->output_element.decoded_element->tag_offset;
                    }
                }

                if(f_mhsi_qc_event_offsets.audio_type ==
                                    (uint32_t)result->output_element.decoded_element->tag_offset)
                {
                    if(decoded_fields->audio_index < MHSI_QC_MAX_AUDIO_OCCURRENCES)
                    {
                        decoded_fields->audio_info[decoded_fields->audio_index].audio_value=
                                            (uint8_t)result->output_element.decoded_element->tag_value.int_value;
                    }
                    break;
                }

                if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_event_offsets.audio_lang)
                {
                    if(!strcmp(tag_name, "lang"))
                    {
                        f_mhsi_qc_event_offsets.audio_lang =
                                        (uint32_t)result->output_element.decoded_element->tag_offset;
                    }
                }

                if(f_mhsi_qc_event_offsets.audio_lang ==
                                    (uint32_t)result->output_element.decoded_element->tag_offset)
                {

                    if(decoded_fields->audio_index < MHSI_QC_MAX_AUDIO_OCCURRENCES)
                    {
                        memcpy(decoded_fields->audio_info[decoded_fields->audio_index].lang,
                                (char*)result->output_element.decoded_element->tag_value.string_value,
                                sizeof(decoded_fields->audio_info[decoded_fields->audio_index].lang));
                    }
                    break;
                }
            }
        }

        if(!(strcmp(parent_name, "subtitle")))
        {
            if((decoded_fields->required_fields) & MHSI_QC_EVT_SCHEMA_FIELD_SUBTITLE)
            {
                if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_event_offsets.subtitle_type)
                {
                    if(!strcmp(tag_name, "value"))
                    {
                        f_mhsi_qc_event_offsets.subtitle_type =
                                        (uint32_t)result->output_element.decoded_element->tag_offset;
                    }
                }

                if(f_mhsi_qc_event_offsets.subtitle_type ==
                                    (uint32_t)result->output_element.decoded_element->tag_offset)
                {
                    if(decoded_fields->subtitle_index < MHSI_QC_MAX_SUBTITLE_OCCURRENCES)
                    {
                        decoded_fields->subtitle_info[decoded_fields->subtitle_index].subtitle_value =
                                            (uint8_t)result->output_element.decoded_element->tag_value.int_value;
                    }
                    break;
                }

                if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_event_offsets.subtitle_lang)
                {
                    if(!strcmp(tag_name, "lang"))
                    {
                        f_mhsi_qc_event_offsets.subtitle_lang =
                                        (uint32_t)result->output_element.decoded_element->tag_offset;
                    }
                }

                if(f_mhsi_qc_event_offsets.subtitle_lang ==
                                    (uint32_t)result->output_element.decoded_element->tag_offset)
                {

                    if(decoded_fields->subtitle_index < MHSI_QC_MAX_SUBTITLE_OCCURRENCES)
                    {
                        memcpy(decoded_fields->subtitle_info[decoded_fields->subtitle_index].lang,
                               (char*)result->output_element.decoded_element->tag_value.string_value,
                               sizeof(decoded_fields->subtitle_info[decoded_fields->subtitle_index].lang));
                    }
                    break;
                }
            }
        }


        if((decoded_fields->required_fields) & MHSI_QC_EVT_SCHEMA_FIELD_REC_REPLAY)
        {
            if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_event_offsets.record)
            {
                if(!strcmp(tag_name, "record"))
                {
                    f_mhsi_qc_event_offsets.record =
                                    (uint32_t)result->output_element.decoded_element->tag_offset;
                }
            }

            if(f_mhsi_qc_event_offsets.record ==
                                (uint32_t)result->output_element.decoded_element->tag_offset)
            {
                decoded_fields->xtv_record_replay.record =
                                    (uint32_t)result->output_element.decoded_element->tag_value.int_value;
                break;
            }

            if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_event_offsets.replay)
            {
                if(!strcmp(tag_name, "replay"))
                {
                    f_mhsi_qc_event_offsets.replay =
                                    (uint32_t)result->output_element.decoded_element->tag_offset;
                }
            }

            if(f_mhsi_qc_event_offsets.replay ==
                                (uint32_t)result->output_element.decoded_element->tag_offset)
            {
                decoded_fields->xtv_record_replay.replay =
                                    (uint32_t)result->output_element.decoded_element->tag_value.int_value;
                break;
            }
        }
    }while(flag);

    MHSI_QC_LOG_FN_EXIT(0U);
}

/*******************************************************************************
 *  Function Name : MHSI_QC_EventSchemaCallback
 ******************************************************************************/
 /*!
 *  @brief          callback function to extract decoded elements w.r.t group
 *                  schema.
 *
 *  @param[in]      decoder_handle  - handle of the decoder.
 *  @param[in]      arg             - user cookie passed before decoding.
 *  @param[out]     result          - output from the binxml decoder.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
BINXML_API_STATUS MHSI_QC_EventSchemaCallback(
                                            BINXML_API_DECODER_HANDLE *decoder_handle,
                                            void* arg,
                                            BINXML_API_DECODER_OUTPUT* result)
/******************************************************************************/
{
    BINXML_API_STATUS status = BINXML_API_STATUS_OK;
    MHSI_QC_EVENT_SCHEMA_FIELDS* decoded_fields;
    char* tag_name;
    char* parent_name = NULL;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_EventSchemaCallback");

    decoder_handle = decoder_handle;
    result = result;

    decoded_fields = (MHSI_QC_EVENT_SCHEMA_FIELDS*)arg;

    switch(result->output_type)
    {
        case BINXML_API_OUTPUT_TYPE_ELEMENT_START_ELEMENT:
        {
            MHSI_QC_LOG_INFO1(("Start of element %s.",
                               result->output_element.element_name->element_name));

            tag_name = (char*)result->output_element.element_name->element_name;

            tag_name = strchr((char*)result->output_element.element_name->element_name,
                                ':');

            if(NULL == tag_name)
            {
                tag_name = (char*)result->output_element.element_name->element_name;
            }

            else
            {
                tag_name += 1;
            }


            parent_name = (char*)result->output_element.decoded_element->parent_element_name;
            if ( strcmp(parent_name,"") != 0 )
            {
                parent_name = strchr((char*)result->output_element.decoded_element->parent_element_name,':');

                if(NULL == parent_name)
                {
                    parent_name = (char*)result->output_element.decoded_element->parent_element_name;
                }

                else
                {
                    parent_name += 1;
                }
            }

            status = MHSI_QC_RecognizeEventElemStart(
                                                parent_name,
                                                tag_name,
                                                decoded_fields);
        }
        break;

        case BINXML_API_OUTPUT_TYPE_ELEMENT_DECODED_RESULT:
        {
            tag_name = (char*)result->output_element.decoded_element->tag_name;

            tag_name = strchr((char*)result->output_element.decoded_element->tag_name,
                                ':');

            if(NULL == tag_name)
            {
                tag_name = (char*)result->output_element.decoded_element->tag_name;
            }

            else
            {
                tag_name += 1;
            }


            parent_name = (char*)result->output_element.decoded_element->parent_element_name;
            if ( strcmp(parent_name,"") != 0 )
            {
                parent_name = strchr((char*)result->output_element.decoded_element->parent_element_name,':');

                if(NULL == parent_name)
                {
                    parent_name = (char*)result->output_element.decoded_element->parent_element_name;
                }

                else
                {
                    parent_name += 1;
                }
            }


            MHSI_QC_FieldEventResult(
                                parent_name,
                                tag_name,
                                decoded_fields,
                                result);
        }
        break;

        case BINXML_API_OUTPUT_TYPE_ELEMENT_END_ELEMENT:
        {
            MHSI_QC_LOG_INFO1(("End of element %s.",
                               result->output_element.element_name->element_name));
        }
        break;

        default:
        {
            MHSI_QC_LOG_ERROR(("Unknown Output Type."));
        }
        break;
    }

    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_RecognizeContentElemStart
 ******************************************************************************/
 /*!
 *  @brief          callback function to extract decoded elements w.r.t group
 *                  schema.
 *
 *  @param[in]      tag  - XML tag.
 *  @param[in/out]  decoded_fields - structure of type
 *                                   MHSI_QC_GROUP_SCHEMA_FIELDS in which
 *                                   the index manipulation is to be done.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static BINXML_API_STATUS MHSI_QC_RecognizeGroupElemStart(
                                                    const char* tag,
                                                    MHSI_QC_GROUP_SCHEMA_FIELDS* decoded_fields)
/******************************************************************************/
{
    BINXML_API_STATUS status = BINXML_API_STATUS_OK;

    if(!strcmp(tag, "description"))
    {
        if(decoded_fields->description_index < MHSI_QC_MAX_NUM_OF_LANGUAGES)
        {
            decoded_fields->description_index += 1;
        }

        else
        {
            status = BINXML_API_STATUS_SKIP_ELEMENT;
        }
    }
    else if(!strcmp(tag, "group"))
    {
        if(decoded_fields->child_group_index < MHSI_QC_MAX_GROUP_ASSOCIATIONS_PERMISSIBLE)
        {
            decoded_fields->child_group_index += 1;
        }

        else
        {
            status = BINXML_API_STATUS_SKIP_ELEMENT;
        }
    }
    else if (!strcmp(tag, "member"))
    {
        if (decoded_fields->required_fields & MHSI_QC_GRP_SCHEMA_FIELD_MEMBER)
        {
            memset(&decoded_fields->member, 0, sizeof(decoded_fields->member));
        }
        else
        {
            status = BINXML_API_STATUS_SKIP_ELEMENT;
        }
    }
    else
    {
        /* MISRA */
    }

    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_FieldGroupResult
 ******************************************************************************/
 /*!
 *  @brief          callback function to extract decoded elements w.r.t group
 *                  schema.
 *
 *  @param[in]      tag_name  - XML tag.
 *  @param[in]      decoded_fields - MHSI_QC_GROUP_SCHEMA_FIELDS structure
 *                                   into which results are to be filled.
 *  @param[out]     result          - output from the binxml decoder.
 *
 ******************************************************************************/
static BINXML_API_STATUS MHSI_QC_FieldGroupResult(
                                        const char* tag_name,
                                        const char* parent_name,
                                        MHSI_QC_GROUP_SCHEMA_FIELDS* decoded_fields,
                                        const BINXML_API_DECODER_OUTPUT* result)
/******************************************************************************/
{
    BINXML_API_STATUS status = BINXML_API_STATUS_OK;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_FieldGroupResult");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {

        switch(result->output_element.decoded_element->native_type)
        {
            case BINXML_API_NATIVE_TYPE_INT32:
            {
                MHSI_QC_LOG_INFO1(("tag: %s | value: %d ",
                    result->output_element.decoded_element->tag_name,
                    result->output_element.decoded_element->tag_value.int_value));
            }
            break;

            case BINXML_API_NATIVE_TYPE_STRING_UTF8:
            {
                MHSI_QC_LOG_INFO1(("tag: %s | value: %s ",
                    result->output_element.decoded_element->tag_name,
                    result->output_element.decoded_element->tag_value.string_value));
            }
            break;

            default:
            {
                MHSI_QC_LOG_INFO1(("Unknown native type : %u",
                                   result->output_element.decoded_element->native_type));
            }
            break;
        }

        if(!strcmp(parent_name, "group"))
        {
            if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_group_offsets.season_num)
            {
                if(!strcmp(tag_name, "orderNum"))
                {
                    f_mhsi_qc_group_offsets.season_num =
                                    (uint32_t)result->output_element.decoded_element->tag_offset;
                }
            }

            if(f_mhsi_qc_group_offsets.season_num ==
                                (uint32_t)result->output_element.decoded_element->tag_offset)
            {
                decoded_fields->season_num =
                                (uint32_t)result->output_element.decoded_element->tag_value.int_value;
                break;
            }
        }

        if((decoded_fields->required_fields) & MHSI_QC_GRP_SCHEMA_FIELD_DESCR)
        {
            if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_group_offsets.lang)
            {
                if(!strcmp(tag_name, "lang"))
                {
                    f_mhsi_qc_group_offsets.lang =
                                    (uint32_t)result->output_element.decoded_element->tag_offset;
                }
            }

            if(f_mhsi_qc_group_offsets.lang ==
                                (uint32_t)result->output_element.decoded_element->tag_offset)
            {
                if(decoded_fields->description_index < MHSI_QC_MAX_NUM_OF_LANGUAGES)
                {
                    decoded_fields->description[decoded_fields->description_index].lang =
                                    (uint32_t)result->output_element.decoded_element->tag_value.int_value;
                }
                break;
            }

            if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_group_offsets.name)
            {
                if(!strcmp(tag_name, "name"))
                {
                    f_mhsi_qc_group_offsets.name =
                                    (uint32_t)result->output_element.decoded_element->tag_offset;
                }
            }

            if(f_mhsi_qc_group_offsets.name ==
                                (uint32_t)result->output_element.decoded_element->tag_offset)
            {
                if(decoded_fields->description_index < MHSI_QC_MAX_NUM_OF_LANGUAGES)
                {
                    decoded_fields->description[decoded_fields->description_index].name =
                                    (uint32_t)result->output_element.decoded_element->tag_value.int_value;
                }
                break;
            }

            if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_group_offsets.short_descr)
            {
                if(!strcmp(tag_name, "shortDescr"))
                {
                    f_mhsi_qc_group_offsets.short_descr =
                                    (uint32_t)result->output_element.decoded_element->tag_offset;
                }
            }

            if(f_mhsi_qc_group_offsets.short_descr ==
                                (uint32_t)result->output_element.decoded_element->tag_offset)
            {
                if(decoded_fields->description_index < MHSI_QC_MAX_NUM_OF_LANGUAGES)
                {
                    decoded_fields->description[decoded_fields->description_index].short_descr =
                                    (uint32_t)result->output_element.decoded_element->tag_value.int_value;
                }
                break;
            }

            if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_group_offsets.medium_descr)
            {
                if(!strcmp(tag_name, "mediumDescr"))
                {
                    f_mhsi_qc_group_offsets.medium_descr =
                                    (uint32_t)result->output_element.decoded_element->tag_offset;
                }
            }

            if(f_mhsi_qc_group_offsets.medium_descr ==
                                (uint32_t)result->output_element.decoded_element->tag_offset)
            {
                if(decoded_fields->description_index < MHSI_QC_MAX_NUM_OF_LANGUAGES)
                {
                    decoded_fields->description[decoded_fields->description_index].medium_descr =
                                    (uint32_t)result->output_element.decoded_element->tag_value.int_value;
                }
                break;
            }

            if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_group_offsets.marketing_msg)
            {
                if(!strcmp(tag_name, "marketingMsg"))
                {
                    f_mhsi_qc_group_offsets.marketing_msg =
                                    (uint32_t)result->output_element.decoded_element->tag_offset;
                }
            }

            if(f_mhsi_qc_group_offsets.marketing_msg ==
                                (uint32_t)result->output_element.decoded_element->tag_offset)
            {
                if(decoded_fields->description_index < MHSI_QC_MAX_NUM_OF_LANGUAGES)
                {
                    decoded_fields->description[decoded_fields->description_index].marketing_msg =
                                    (uint32_t)result->output_element.decoded_element->tag_value.int_value;
                }
                break;
            }

            if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_group_offsets.series_info)
            {
                if(!strcmp(tag_name, "seriesInfo"))
                {
                    f_mhsi_qc_group_offsets.series_info =
                                    (uint32_t)result->output_element.decoded_element->tag_offset;
                }
            }

            if(f_mhsi_qc_group_offsets.series_info ==
                                (uint32_t)result->output_element.decoded_element->tag_offset)
            {
                if(decoded_fields->description_index < MHSI_QC_MAX_NUM_OF_LANGUAGES)
                {
                    decoded_fields->description[decoded_fields->description_index].series_info =
                                    (uint32_t)result->output_element.decoded_element->tag_value.int_value;
                }
                break;
            }
        }

        if((decoded_fields->required_fields) & MHSI_QC_GRP_SCHEMA_FIELD_MEMBER)
        {
            if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_group_offsets.content_handle)
            {
                if(!strcmp(tag_name, "handleRef"))
                {
                    f_mhsi_qc_group_offsets.content_handle =
                                    (uint32_t)result->output_element.decoded_element->tag_offset;
                }
            }

            if(f_mhsi_qc_group_offsets.content_handle ==
                                (uint32_t)result->output_element.decoded_element->tag_offset)
            {
                decoded_fields->member.content_handle =
                                (uint32_t)result->output_element.decoded_element->tag_value.int_value;

                break;
            }

            if(!strcmp(parent_name, "member"))
            {
                if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_group_offsets.episode_num)
                {
                    if(!strcmp(tag_name, "orderNum"))
                    {
                        f_mhsi_qc_group_offsets.episode_num =
                                        (uint32_t)result->output_element.decoded_element->tag_offset;
                    }
                }

                if(f_mhsi_qc_group_offsets.episode_num ==
                                (uint32_t)result->output_element.decoded_element->tag_offset)
                {
                    decoded_fields->member.episode_num =
                                    (uint32_t)result->output_element.decoded_element->tag_value.int_value;

                    break;
                }
            }

            if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_group_offsets.program_id)
            {
                if(!strcmp(tag_name, "programId"))
                {
                    f_mhsi_qc_group_offsets.program_id =
                                    (uint32_t)result->output_element.decoded_element->tag_offset;
                }
            }

            if(f_mhsi_qc_group_offsets.program_id ==
                                (uint32_t)result->output_element.decoded_element->tag_offset)
            {
                decoded_fields->member.program_id =
                                (uint32_t)result->output_element.decoded_element->tag_value.int_value;

                break;
            }

            if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_group_offsets.expiry)
            {
                if(!strcmp(tag_name, "expiry"))
                {
                    f_mhsi_qc_group_offsets.expiry =
                                    (uint32_t)result->output_element.decoded_element->tag_offset;
                }
            }

            if(f_mhsi_qc_group_offsets.expiry ==
                                (uint32_t)result->output_element.decoded_element->tag_offset)
            {
                decoded_fields->member.expiry =
                                (uint32_t)result->output_element.decoded_element->tag_value.int_value;


                break;
            }
        }

        if((decoded_fields->required_fields) & MHSI_QC_GRP_SCHEMA_FIELD_CHILD_GROUPS)
        {

            if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_content_offsets.group_type)
            {
                if(!strcmp(tag_name, "groupType"))
                {
                    f_mhsi_qc_content_offsets.group_type =
                                    (uint32_t)result->output_element.decoded_element->tag_offset;
                }
            }

            if(f_mhsi_qc_content_offsets.group_type ==
                                (uint32_t)result->output_element.decoded_element->tag_offset)
            {
                if(decoded_fields->child_group_index < MHSI_QC_MAX_GROUP_ASSOCIATIONS_PERMISSIBLE)
                {
                    decoded_fields->child_group[decoded_fields->child_group_index].group_type =
                                    (uint32_t)result->output_element.decoded_element->tag_value.int_value;
                }
                break;
            }

            if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_content_offsets.handle_ref)
            {
                if(!strcmp(tag_name, "handleRef"))
                {
                    f_mhsi_qc_content_offsets.handle_ref =
                                    (uint32_t)result->output_element.decoded_element->tag_offset;
                }
            }

            if(f_mhsi_qc_content_offsets.handle_ref ==
                                (uint32_t)result->output_element.decoded_element->tag_offset)
            {
                if(decoded_fields->child_group_index < MHSI_QC_MAX_GROUP_ASSOCIATIONS_PERMISSIBLE)
                {
                    decoded_fields->child_group[decoded_fields->child_group_index].handle_ref =
                                    (uint32_t)result->output_element.decoded_element->tag_value.int_value;
                }
                break;
            }
        }

        if((decoded_fields->required_fields) & MHSI_QC_GRP_SCHEMA_FIELD_GROUP_IDENTIFIER)
        {
            if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_group_offsets.group_identifier)
            {
                if(!strcmp(tag_name, "groupIdentifier"))
                {
                    f_mhsi_qc_group_offsets.group_identifier =
                                    (uint32_t)result->output_element.decoded_element->tag_offset;
                }
            }

            if(f_mhsi_qc_group_offsets.group_identifier ==
                                (uint32_t)result->output_element.decoded_element->tag_offset)
            {
                strncpy((char*)decoded_fields->group_identifier,
                            (char*)result->output_element.decoded_element->tag_value.string_value,
                            sizeof(decoded_fields->group_identifier));
                break;
            }
        }
    }while(flag);

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_GroupSchemaCallback
 ******************************************************************************/
 /*!
 *  @brief          callback function to extract decoded elements w.r.t group
 *                  schema.
 *
 *  @param[in]      decoder_handle  - handle of the decoder.
 *  @param[in]      arg             - user cookie passed before decoding.
 *  @param[out]     result          - output from the binxml decoder.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
BINXML_API_STATUS MHSI_QC_GroupSchemaCallback(
                                            BINXML_API_DECODER_HANDLE *decoder_handle,
                                            void* arg,
                                            BINXML_API_DECODER_OUTPUT* result)
/******************************************************************************/
{
    BINXML_API_STATUS status = BINXML_API_STATUS_OK;
    MHSI_INT_STATUS int_status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_GROUP_SCHEMA_FIELDS* decoded_fields;
    char* tag_name;
    char *parent_name = NULL;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_GroupSchemaCallback");
    MHSI_QC_LOG_FN_ENTRY();

    decoder_handle = decoder_handle;
    result = result;

    decoded_fields = (MHSI_QC_GROUP_SCHEMA_FIELDS*)arg;

    switch(result->output_type)
    {
        case BINXML_API_OUTPUT_TYPE_ELEMENT_START_ELEMENT:
        {
            MHSI_QC_LOG_INFO1(("Start of element %s.",
                               result->output_element.element_name->element_name));

            tag_name = (char*)result->output_element.element_name->element_name;

            tag_name = strchr((char*)result->output_element.element_name->element_name,
                                ':');

            if(NULL == tag_name)
            {
                tag_name = (char*)result->output_element.element_name->element_name;
            }

            else
            {
                tag_name += 1;
            }

            status = MHSI_QC_RecognizeGroupElemStart(
                                                tag_name,
                                                decoded_fields);
        }
        break;

        case BINXML_API_OUTPUT_TYPE_ELEMENT_DECODED_RESULT:
        {
            parent_name = strchr((char*)result->output_element.decoded_element->parent_element_name, ':');

            if(parent_name == NULL)
            {
                parent_name = (char*)result->output_element.decoded_element->parent_element_name;
            }
            else
            {
                parent_name += 1;
            }

            tag_name = (char*)result->output_element.decoded_element->tag_name;

            tag_name = strchr((char*)result->output_element.decoded_element->tag_name,
                                ':');

            if(NULL == tag_name)
            {
                tag_name = (char*)result->output_element.decoded_element->tag_name;
            }

            else
            {
                tag_name += 1;
            }

            status = MHSI_QC_FieldGroupResult(
                                            tag_name,
                                            parent_name,
                                            decoded_fields,
                                            result);
        }
        break;

        case BINXML_API_OUTPUT_TYPE_ELEMENT_END_ELEMENT:
        {
            MHSI_QC_LOG_INFO1(("End of element %s.",
                               result->output_element.element_name->element_name));
            if (decoded_fields->required_fields & MHSI_QC_GRP_SCHEMA_FIELD_MEMBER)
            {
                if (!strcmp("member", (char*)result->output_element.element_name->element_name))
                {
                    if (NULL == decoded_fields->group_cb)
                    {
                        MHSI_QC_LOG_INFO1(("Group CB is NULL, required_fields: %0x08x", decoded_fields->required_fields));
                    }
                    else
                    {
                        int_status = (decoded_fields->group_cb)(
                                &(decoded_fields->member),
                                decoded_fields->user_param);
                    }

                    /*
                     * If the group_cb returns a status other than MHSI_INT_STATUS_OK,
                     * the decoding shall be stopped.
                     */

                    if(MHSI_INT_STATUS_OK != int_status)
                    {
                        status = BINXML_API_STATUS_STOP_DECODE;
                    }
                }

            }

            /* If only group identifier is requested and received stop the decoding */
            if (decoded_fields->required_fields == MHSI_QC_GRP_SCHEMA_FIELD_GROUP_IDENTIFIER)
            {
                if (!strcmp("groupIdentifier", (char*)result->output_element.element_name->element_name))
                {
                    status = BINXML_API_STATUS_STOP_DECODE;
                }
            }
        }
        break;

        default:
        {
            MHSI_QC_LOG_ERROR(("Unknown Output Type."));
        }
        break;
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_RecognizeContentElemStart
 ******************************************************************************/
 /*!
 *  @brief          callback function to extract decoded elements w.r.t content
 *                  schema.
 *
 *  @param[in]      tag  - XML tag.
 *  @param[in/out]  decoded_fields - structure of type
 *                                   MHSI_QC_CONTENT_SCHEMA_FIELDS in which
 *                                   the index manipulation is to be done.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static BINXML_API_STATUS MHSI_QC_RecognizeContentElemStart(
                                                    const char* tag,
                                                    MHSI_QC_CONTENT_SCHEMA_FIELDS* decoded_fields)
/******************************************************************************/
{
    BINXML_API_STATUS status = BINXML_API_STATUS_OK;


    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_RecognizeContentElemStart");
    MHSI_LOG_FN_ENTRY();

    if(!strcmp(tag, "group"))
    {
        if(decoded_fields->group_index < MHSI_QC_MAX_GROUP_ASSOCIATIONS_PERMISSIBLE)
        {
            decoded_fields->group_index += 1;
        }

        else
        {
            status = BINXML_API_STATUS_SKIP_ELEMENT;
        }
    }

    else
    if(!strcmp(tag, "description"))
    {
        if(decoded_fields->description_index < MHSI_QC_CONTENT_MAX_NUM_DESCRIPTIONS)
        {
            decoded_fields->description_index += 1;
        }

        else
        {
            status = BINXML_API_STATUS_SKIP_ELEMENT;
        }
    }

    else
    if(!strcmp(tag, "parRating"))
    {
        if(decoded_fields->rating_index < MHSI_QC_MAX_IMPRINTED_COUNTRIES)
        {
            decoded_fields->rating_index += 1;
        }

        else
        {
            status = BINXML_API_STATUS_SKIP_ELEMENT;
        }
    }
    else
    if(!strcmp(tag, "relatedMaterial"))
    {
        if(decoded_fields->related_material_index < MHSI_QC_MAX_RELATED_MATERIAL)
        {
            decoded_fields->related_material_index += 1;
        }

        else
        {
            status = BINXML_API_STATUS_SKIP_ELEMENT;
        }
    }
    else
    if(!strcmp(tag, "media"))
    {
        if(decoded_fields->media_list_index < (int32_t)MHSI_QC_MAX_MEDIA)
        {
            decoded_fields->media_list_index += 1;
        }

        else
        {
            status = BINXML_API_STATUS_SKIP_ELEMENT;
        }
    }
    else
    if(!strcmp(tag, "eventHandle"))
    {
        if(decoded_fields->event_handle_index < MHSI_QC_CONTENT_MAX_NUM_EVT_HDL)
        {
            decoded_fields->event_handle_index += 1;
        }

        else
        {
            status = BINXML_API_STATUS_SKIP_ELEMENT;
        }
    }
    else
    {
        status = status;        /* To deal with Klocwork */
    }

    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_FieldContentResult
 ******************************************************************************/
 /*!
 *  @brief          callback function to extract decoded elements w.r.t group
 *                  schema.
 *
 *  @param[in]      tag_name  - XML tag.
 *  @param[in]      decoded_fields - MHSI_QC_CONTENT_SCHEMA_FIELDS structure
 *                                   into which results are to be filled.
 *  @param[out]     result          - output from the binxml decoder.
 *
 ******************************************************************************/
static void MHSI_QC_FieldContentResult(
                        const char* parent_name,
                        const char* tag_name,
                        MHSI_QC_CONTENT_SCHEMA_FIELDS* decoded_fields,
                        const BINXML_API_DECODER_OUTPUT* result)
/******************************************************************************/
{
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_FieldContentResult");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        switch(result->output_element.decoded_element->native_type)
        {
            case BINXML_API_NATIVE_TYPE_INT32:
            {
                MHSI_QC_LOG_INFO1(("tag: %s | value: %d ",
                    result->output_element.decoded_element->tag_name,
                    result->output_element.decoded_element->tag_value.int_value));
            }
            break;

            case BINXML_API_NATIVE_TYPE_STRING_UTF8:
            {
                MHSI_QC_LOG_INFO1(("tag: %s | value: %s ",
                    result->output_element.decoded_element->tag_name,
                    result->output_element.decoded_element->tag_value.string_value));
            }
            break;

            default:
            {
                MHSI_QC_LOG_INFO1(("Unknown native type : %u",
                                   result->output_element.decoded_element->native_type));
            }
            break;
        }

        if((decoded_fields->required_fields) & MHSI_QC_CONT_SCHEMA_FIELD_DESCR)
        {
            if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_content_offsets.name)
            {
                if(!strcmp(tag_name, "name"))
                {
                    f_mhsi_qc_content_offsets.name =
                                    (uint32_t)result->output_element.decoded_element->tag_offset;
                }
            }

            if(f_mhsi_qc_content_offsets.name ==
                                (uint32_t)result->output_element.decoded_element->tag_offset)
            {
                if(decoded_fields->description_index < MHSI_QC_CONTENT_MAX_NUM_DESCRIPTIONS)
                {
                    decoded_fields->description[decoded_fields->description_index].name =
                                    (uint32_t)result->output_element.decoded_element->tag_value.int_value;
                }
                break;
            }

            if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_content_offsets.short_descr)
            {
                if(!strcmp(tag_name, "shortDescr"))
                {
                    f_mhsi_qc_content_offsets.short_descr =
                                    (uint32_t)result->output_element.decoded_element->tag_offset;
                }
            }

            if(f_mhsi_qc_content_offsets.short_descr ==
                                (uint32_t)result->output_element.decoded_element->tag_offset)
            {
                if(decoded_fields->description_index < MHSI_QC_CONTENT_MAX_NUM_DESCRIPTIONS)
                {
                    decoded_fields->description[decoded_fields->description_index].short_descr =
                                    (uint32_t)result->output_element.decoded_element->tag_value.int_value;
                }
                break;
            }

            if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_content_offsets.marketing_message)
            {
                if(!strcmp(tag_name, "marketingMsg"))
                {
                    f_mhsi_qc_content_offsets.marketing_message =
                                    (uint32_t)result->output_element.decoded_element->tag_offset;
                }
            }

            if(f_mhsi_qc_content_offsets.marketing_message ==
                                (uint32_t)result->output_element.decoded_element->tag_offset)
            {
                if(decoded_fields->description_index < MHSI_QC_CONTENT_MAX_NUM_DESCRIPTIONS)
                {
                    decoded_fields->description[decoded_fields->description_index].marketing_message =
                                    (uint32_t)result->output_element.decoded_element->tag_value.int_value;
                }
                break;
            }

            if(!strcmp(parent_name, "description"))
            {
                if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_content_offsets.lang)
                {
                    if(!strcmp(tag_name, "lang"))
                    {
                        f_mhsi_qc_content_offsets.lang =
                                        (uint32_t)result->output_element.decoded_element->tag_offset;
                    }
                }

                if(f_mhsi_qc_content_offsets.lang ==
                                (uint32_t)result->output_element.decoded_element->tag_offset)
                {
                    if(decoded_fields->description_index < MHSI_QC_CONTENT_MAX_NUM_DESCRIPTIONS)
                    {
                        memcpy(decoded_fields->description[decoded_fields->description_index].lang,
                               result->output_element.decoded_element->tag_value.string_value,
                               (size_t)MHSI_API_ISO_LANG_CODE_LENGTH);
                    }
                    break;
                }
            }
        }

        if((decoded_fields->required_fields) & MHSI_QC_CONT_SCHEMA_FIELD_GENRE_RATING)
        {
            if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_content_offsets.content_nibble1)
            {
                if(!strcmp(tag_name, "contentNibble1"))
                {
                    f_mhsi_qc_content_offsets.content_nibble1 =
                                    (uint32_t)result->output_element.decoded_element->tag_offset;
                }
            }

            if(f_mhsi_qc_content_offsets.content_nibble1 ==
                                (uint32_t)result->output_element.decoded_element->tag_offset)
            {
                decoded_fields->content_nibble1 =
                                    (uint8_t)result->output_element.decoded_element->tag_value.int_value;
                break;
            }

            if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_content_offsets.content_nibble2)
            {
                if(!strcmp(tag_name, "contentNibble2"))
                {
                    f_mhsi_qc_content_offsets.content_nibble2 =
                                    (uint32_t)result->output_element.decoded_element->tag_offset;
                }
            }

            if(f_mhsi_qc_content_offsets.content_nibble2 ==
                                (uint32_t)result->output_element.decoded_element->tag_offset)
            {
                decoded_fields->content_nibble2 =
                                    (uint8_t)result->output_element.decoded_element->tag_value.int_value;
                break;
            }

            if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_content_offsets.par_rating)
            {
                if(!strcmp(tag_name, "parRating"))
                {
                    f_mhsi_qc_content_offsets.par_rating =
                                    (uint32_t)result->output_element.decoded_element->tag_offset;
                }
            }

            if(f_mhsi_qc_content_offsets.par_rating ==
                                (uint32_t)result->output_element.decoded_element->tag_offset)
            {
                if(decoded_fields->rating_index < MHSI_QC_MAX_IMPRINTED_COUNTRIES)
                {
                    decoded_fields->par_rating[decoded_fields->rating_index].rating =
                                        (uint8_t)result->output_element.decoded_element->tag_value.int_value;
                }
                break;
            }

            if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_content_offsets.par_rating)
            {
                if(!strcmp(tag_name, "country"))
                {
                    f_mhsi_qc_content_offsets.country_code =
                                    (uint32_t)result->output_element.decoded_element->tag_offset;
                }
            }

            if(f_mhsi_qc_content_offsets.country_code ==
                                (uint32_t)result->output_element.decoded_element->tag_offset)
            {
                if(decoded_fields->rating_index < MHSI_QC_MAX_IMPRINTED_COUNTRIES)
                {
                    /* Copy the 3-byte country code*/
                    memcpy(
                        decoded_fields->par_rating[decoded_fields->rating_index].country,
                        result->output_element.decoded_element->tag_value.string_value,
                        (size_t)3);
                }
                break;
            }

            if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_content_offsets.adult_flag)
            {
                if(!strcmp(tag_name, "adult"))
                {
                    f_mhsi_qc_content_offsets.adult_flag =
                                    (uint32_t)result->output_element.decoded_element->tag_offset;
                }
            }

            if(f_mhsi_qc_content_offsets.adult_flag ==
                                (uint32_t)result->output_element.decoded_element->tag_offset)
            {
                if(decoded_fields->rating_index < MHSI_QC_MAX_IMPRINTED_COUNTRIES)
                {
                    decoded_fields->par_rating[decoded_fields->rating_index].adult =
                                        (uint8_t)result->output_element.decoded_element->tag_value.int_value;
                }
                break;
            }

        }

        if((decoded_fields->required_fields) & MHSI_QC_CONT_SCHEMA_FIELD_GROUP)
        {
            if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_content_offsets.program_id)
            {
                if(!strcmp(tag_name, "programId"))
                {
                    f_mhsi_qc_content_offsets.program_id =
                                    (uint32_t)result->output_element.decoded_element->tag_offset;
                }
            }

            if(f_mhsi_qc_content_offsets.program_id ==
                                (uint32_t)result->output_element.decoded_element->tag_offset)
            {
                decoded_fields->program_id.program_id =
                                    (uint32_t)result->output_element.decoded_element->tag_value.int_value;
                break;
            }

            if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_content_offsets.expiry)
            {
                if(!strcmp(tag_name, "expiry"))
                {
                    f_mhsi_qc_content_offsets.expiry =
                                    (uint32_t)result->output_element.decoded_element->tag_offset;
                }
            }

            if(f_mhsi_qc_content_offsets.expiry ==
                                (uint32_t)result->output_element.decoded_element->tag_offset)
            {
                decoded_fields->program_id.expiry =
                                    (uint32_t)result->output_element.decoded_element->tag_value.int_value;
                break;
            }

            if(!(strcmp(parent_name, "group")))
            {
                if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_content_offsets.group_type)
                {
                    if(!strcmp(tag_name, "groupType"))
                    {
                        f_mhsi_qc_content_offsets.group_type =
                                        (uint32_t)result->output_element.decoded_element->tag_offset;
                    }
                }

                if(f_mhsi_qc_content_offsets.group_type ==
                                    (uint32_t)result->output_element.decoded_element->tag_offset)
                {
                    if(decoded_fields->group_index < MHSI_QC_MAX_GROUP_ASSOCIATIONS_PERMISSIBLE)
                    {
                        decoded_fields->group[decoded_fields->group_index].group_type =
                                        (uint32_t)result->output_element.decoded_element->tag_value.int_value;
                    }
                    break;
                }

                if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_content_offsets.handle_ref)
                {
                    if(!strcmp(tag_name, "handleRef"))
                    {
                        f_mhsi_qc_content_offsets.handle_ref =
                                        (uint32_t)result->output_element.decoded_element->tag_offset;
                    }
                }

                if(f_mhsi_qc_content_offsets.handle_ref ==
                                    (uint32_t)result->output_element.decoded_element->tag_offset)
                {
                    if(decoded_fields->group_index < MHSI_QC_MAX_GROUP_ASSOCIATIONS_PERMISSIBLE)
                    {
                        decoded_fields->group[decoded_fields->group_index].handle_ref =
                                        (uint32_t)result->output_element.decoded_element->tag_value.int_value;
                    }
                    break;
                }
            }
        }

        if((decoded_fields->required_fields) & MHSI_QC_CONT_SCHEMA_FIELD_FLAGS)
        {
            if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_content_offsets.event_handle)
            {
                if(!strcmp(tag_name, "eventHandle"))
                {
                    f_mhsi_qc_content_offsets.event_handle =
                                    (uint32_t)result->output_element.decoded_element->tag_offset;
                }
            }

            if(f_mhsi_qc_content_offsets.event_handle ==
                                (uint32_t)result->output_element.decoded_element->tag_offset)
            {
                if(decoded_fields->event_handle_index < MHSI_QC_CONTENT_MAX_NUM_EVT_HDL)
                {
                    decoded_fields->event_handle[decoded_fields->event_handle_index]=
                                        (uint32_t)result->output_element.decoded_element->tag_value.int_value;
                }
                break;
            }

            if(!(strcmp(parent_name, "contentFlags")))
            {
                if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_content_offsets.content_flags)
                {
                        if(!strcmp(tag_name, "value"))
                    {
                        f_mhsi_qc_content_offsets.content_flags =
                                        (uint32_t)result->output_element.decoded_element->tag_offset;
                    }
                }

                if(f_mhsi_qc_content_offsets.content_flags ==
                                    (uint32_t)result->output_element.decoded_element->tag_offset)
                {
                        decoded_fields->content_flags =
                                        (uint32_t)result->output_element.decoded_element->tag_value.int_value;
                    break;
                }
            }
        }

        if((decoded_fields->required_fields) & MHSI_QC_CONT_SCHEMA_FIELD_MATERIAL_LIST)
        {
            if(!(strcmp(parent_name, "relatedMaterial")))
            {
                if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_content_offsets.related_handle_ref)
                {
                    if(!strcmp(tag_name, "handleRef"))
                    {
                        f_mhsi_qc_content_offsets.related_handle_ref =
                                        (uint32_t)result->output_element.decoded_element->tag_offset;
                    }
                }

                if(f_mhsi_qc_content_offsets.related_handle_ref ==
                                    (uint32_t)result->output_element.decoded_element->tag_offset)
                {
                    if(decoded_fields->related_material_index < MHSI_QC_MAX_RELATED_MATERIAL)
                    {
                        decoded_fields->related_material[decoded_fields->related_material_index].handle_ref =
                                            (uint32_t)result->output_element.decoded_element->tag_value.int_value;
                    }
                    break;
                }

                if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_content_offsets.how_related)
                {
                    if(!strcmp(tag_name, "howRelated"))
                    {
                        f_mhsi_qc_content_offsets.how_related =
                                        (uint32_t)result->output_element.decoded_element->tag_offset;
                    }
                }

                if(f_mhsi_qc_content_offsets.how_related ==
                                    (uint32_t)result->output_element.decoded_element->tag_offset)
                {
                    if(decoded_fields->related_material_index < MHSI_QC_MAX_RELATED_MATERIAL)
                    {
                        decoded_fields->related_material[decoded_fields->related_material_index].how_related =
                                            (uint8_t)result->output_element.decoded_element->tag_value.int_value;
                    }
                    break;
                }
            }
        }

        if((decoded_fields->required_fields) & MHSI_QC_CONT_SCHEMA_FIELD_MEDIA_LIST)
        {
            if(!strcmp(parent_name, "media"))
            {
                if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_content_offsets.uri)
                {
                    if(!strcmp(tag_name, "uri"))
                    {
                        f_mhsi_qc_content_offsets.uri = result->output_element.decoded_element->tag_offset;
                    }
                }

                if(f_mhsi_qc_content_offsets.uri == result->output_element.decoded_element->tag_offset)
                {
                    strncpy((char*)decoded_fields->media_list[decoded_fields->media_list_index].uri,
                            (char*)result->output_element.decoded_element->tag_value.string_value,
                            (size_t)(sizeof(decoded_fields->media_list[decoded_fields->media_list_index].uri) - 1U));
                    decoded_fields->media_list[decoded_fields->media_list_index].uri[(sizeof(decoded_fields->media_list[decoded_fields->media_list_index].uri) - 1U)] = 0U;

                    MHSI_QC_LOG_INFO1(("Media URI %s",decoded_fields->media_list[decoded_fields->media_list_index].uri));
                }

                if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_content_offsets.uri_lang)
                {
                    if(!strcmp(tag_name, "lang"))
                    {
                        f_mhsi_qc_content_offsets.uri_lang = result->output_element.decoded_element->tag_offset;
                    }
                }

                if(f_mhsi_qc_content_offsets.uri_lang == result->output_element.decoded_element->tag_offset)
                {
                    strncpy((char*)decoded_fields->media_list[decoded_fields->media_list_index].lang,
                            (char*)result->output_element.decoded_element->tag_value.string_value,
                            sizeof(decoded_fields->media_list[decoded_fields->media_list_index].lang));
                }

                if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_content_offsets.height)
                {
                    if(!strcmp(tag_name, "height"))
                    {
                        f_mhsi_qc_content_offsets.height = result->output_element.decoded_element->tag_offset;
                    }
                }

                if(f_mhsi_qc_content_offsets.height == result->output_element.decoded_element->tag_offset)
                {
                    decoded_fields->media_list[decoded_fields->media_list_index].height =
                            (uint32_t)result->output_element.decoded_element->tag_value.int_value;

                    MHSI_QC_LOG_INFO1(("Media URI height: %u",decoded_fields->media_list[decoded_fields->media_list_index].height));
                }

                if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_content_offsets.width)
                {
                    if(!strcmp(tag_name, "width"))
                    {
                        f_mhsi_qc_content_offsets.width = result->output_element.decoded_element->tag_offset;
                    }
                }

                if(f_mhsi_qc_content_offsets.width == result->output_element.decoded_element->tag_offset)
                {
                    decoded_fields->media_list[decoded_fields->media_list_index].width =
                            (uint32_t)result->output_element.decoded_element->tag_value.int_value;

                    MHSI_QC_LOG_INFO1(("Media URI width: %u",decoded_fields->media_list[decoded_fields->media_list_index].width));
                }
            }
        }
    }while(flag);


    MHSI_QC_LOG_FN_EXIT(0U);
}

/*******************************************************************************
 *  Function Name : MHSI_QC_ContentSchemaCallback
 ******************************************************************************/
 /*!
 *  @brief          callback function to extract decoded elements w.r.t content
 *                  schema.
 *
 *  @param[in]      decoder_handle  - handle of the decoder.
 *  @param[in]      arg             - user cookie passed before decoding.
 *  @param[out]     result          - output from the binxml decoder.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
BINXML_API_STATUS MHSI_QC_ContentSchemaCallback(
                                            BINXML_API_DECODER_HANDLE *decoder_handle,
                                            void* arg,
                                            BINXML_API_DECODER_OUTPUT* result)
/******************************************************************************/
{
    BINXML_API_STATUS status = BINXML_API_STATUS_OK;
    MHSI_QC_CONTENT_SCHEMA_FIELDS* decoded_fields;
    char* tag_name = NULL;
    char* parent_name = NULL;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ContentSchemaCallback");

    decoder_handle = decoder_handle;
    result = result;

    decoded_fields = (MHSI_QC_CONTENT_SCHEMA_FIELDS*)arg;

    switch(result->output_type)
    {
        case BINXML_API_OUTPUT_TYPE_ELEMENT_START_ELEMENT:
        {
            MHSI_QC_LOG_INFO1(("Start of element %s.",
                               result->output_element.element_name->element_name));

            tag_name = (char*)result->output_element.element_name->element_name;

            tag_name = strchr((char*)result->output_element.element_name->element_name,
                                ':');

            if(NULL == tag_name)
            {
                tag_name = (char*)result->output_element.element_name->element_name;
            }

            else
            {
                tag_name += 1;
            }

            status = MHSI_QC_RecognizeContentElemStart(
                                                   tag_name,
                                                   decoded_fields);
        }
        break;

        case BINXML_API_OUTPUT_TYPE_ELEMENT_DECODED_RESULT:
        {
            tag_name = (char*)result->output_element.decoded_element->tag_name;

            tag_name = strchr((char*)result->output_element.decoded_element->tag_name,
                                ':');

            if(NULL == tag_name)
            {
                tag_name = (char*)result->output_element.decoded_element->tag_name;
            }

            else
            {
                tag_name += 1;
            }

            parent_name = (char*)result->output_element.decoded_element->parent_element_name;
            if ( strcmp(parent_name,"") != 0 )
            {
                parent_name = strchr((char*)result->output_element.decoded_element->parent_element_name,':');

                if(NULL == parent_name)
                {
                    parent_name = (char*)result->output_element.decoded_element->parent_element_name;
                }

                else
                {
                    parent_name += 1;
                }
            }

            MHSI_QC_FieldContentResult(
                                    parent_name,
                                    tag_name,
                                    decoded_fields,
                                    result);
        }
        break;

        case BINXML_API_OUTPUT_TYPE_ELEMENT_END_ELEMENT:
        {
            MHSI_QC_LOG_INFO1(("End of element %s.",
                               result->output_element.element_name->element_name));
        }
        break;

        default:
        {
            MHSI_QC_LOG_ERROR(("Unknown Output Type."));
        }
        break;
    }

    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_FieldServiceSchemaResult
 ******************************************************************************/
 /*!
 *  @brief          callback function to extract decoded elements w.r.t service
 *                  schema.
 *
 *  @param[in]      parent_name  - XML parent tag.
 *  @param[in]      tag_name  - XML tag.
 *  @param[in]      decoded_fields - MHSI_QC_SERVICE_SCHEMA_FIELDS structure
 *                                   into which results are to be filled.
 *  @param[out]     result          - output from the binxml decoder.
 *
 ******************************************************************************/
static void MHSI_QC_FieldServiceSchemaResult(const char* parent_name,
                                      const char* tag_name,
                                      MHSI_QC_SERVICE_SCHEMA_FIELDS *decode_fields,
                                      const BINXML_API_DECODER_OUTPUT* result)
{
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_FieldServiceSchemaResult");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        if(!strcmp(parent_name, "media"))
        {
            if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_service_offsets.uri)
            {
                if(!strcmp(tag_name, "uri"))
                {
                    f_mhsi_qc_service_offsets.uri = result->output_element.decoded_element->tag_offset;
                }
            }

            if(f_mhsi_qc_service_offsets.uri == result->output_element.decoded_element->tag_offset)
            {
                strncpy((char*)decode_fields->media_list[decode_fields->media_list_index].uri,
                        (char*)result->output_element.decoded_element->tag_value.string_value,
                        (size_t)(sizeof(decode_fields->media_list[decode_fields->media_list_index].uri) - 1U));
                decode_fields->media_list[decode_fields->media_list_index].uri[(sizeof(decode_fields->media_list[decode_fields->media_list_index].uri) - 1U)] = 0U;

                MHSI_QC_LOG_INFO1(("Media URI %s",decode_fields->media_list[decode_fields->media_list_index].uri));
            }

            if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_service_offsets.type)
            {
                if(!strcmp(tag_name, "type"))
                {
                    f_mhsi_qc_service_offsets.type = result->output_element.decoded_element->tag_offset;
                }
            }

            if(f_mhsi_qc_service_offsets.type == result->output_element.decoded_element->tag_offset)
            {
                strncpy((char*)decode_fields->media_list[decode_fields->media_list_index].type,
                       (char*)result->output_element.decoded_element->tag_value.string_value,
                       (size_t)(sizeof(decode_fields->media_list[decode_fields->media_list_index].type) - 1U));
                decode_fields->media_list[decode_fields->media_list_index].type[(sizeof(decode_fields->media_list[decode_fields->media_list_index].type) - 1U)] = 0U;

                break;
            }

            if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_service_offsets.mimetype)
            {
                if(!strcmp(tag_name, "mimeType"))
                {
                    f_mhsi_qc_service_offsets.mimetype= result->output_element.decoded_element->tag_offset;
                }
            }

            if(f_mhsi_qc_service_offsets.mimetype == result->output_element.decoded_element->tag_offset)
            {
                decode_fields->media_list[decode_fields->media_list_index].mime_type =
                                                        result->output_element.decoded_element->tag_value.int_value;
                break;
            }

            if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_service_offsets.lang)
            {
                if(!strcmp(tag_name, "lang"))
                {
                    f_mhsi_qc_service_offsets.lang = result->output_element.decoded_element->tag_offset;
                }
            }

            if(f_mhsi_qc_service_offsets.lang == result->output_element.decoded_element->tag_offset)
            {
                strncpy((char*)decode_fields->media_list[decode_fields->media_list_index].lang,
                        (char*)result->output_element.decoded_element->tag_value.string_value,
                        sizeof(decode_fields->media_list[decode_fields->media_list_index].lang));
            }
        }

        if(!strcmp(parent_name, "offerId"))
        {
            if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_service_offsets.id)
            {
                if(!strcmp(tag_name, "id"))
                {
                    f_mhsi_qc_service_offsets.id = result->output_element.decoded_element->tag_offset;
                }
            }

            if(f_mhsi_qc_service_offsets.id == result->output_element.decoded_element->tag_offset)
            {
                decode_fields->offer_id[decode_fields->offer_id_index] = result->output_element.decoded_element->tag_value.int_value;

                break;
            }

        }
        if(!strcmp(parent_name, "streamingPolicy")) /* parent*/
        {
            if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_service_offsets.policy)
            {
                if(!strcmp(tag_name, "id")) /* tag */
                {
                    f_mhsi_qc_service_offsets.policy= result->output_element.decoded_element->tag_offset;
                }
            }

            if(f_mhsi_qc_service_offsets.policy == result->output_element.decoded_element->tag_offset)
            {
                decode_fields->streaming_policy = result->output_element.decoded_element->tag_value.int_value;

                break;
            }

        }
        if(!strcmp(parent_name, "flags"))
        {
            if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_service_offsets.value)
            {
                if(!strcmp(tag_name, "value"))
                {
                    f_mhsi_qc_service_offsets.value = result->output_element.decoded_element->tag_offset;
                }
            }

            if(f_mhsi_qc_service_offsets.value == result->output_element.decoded_element->tag_offset)
            {
                decode_fields->service_flags = result->output_element.decoded_element->tag_value.int_value;

                break;
            }
        }
    }while(flag);

}

/******************************************************************************/
/*!
*  @brief          callback function to extract decoded elements w.r.t service
*                  schema.
*
*  @param[in]      tag  - XML tag.
*  @param[in/out]  decoded_fields - structure of type
*                                   MHSI_QC_SERVICE_SCHEMA_FIELDS in which
*                                   the index manipulation is to be done.
*
*  @return         Returns the status of the request as MHSI_INT_STATUS.
*                  Possible values are
*                  MHSI_INT_STATUS_OK - Request executed successfully.
*                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
******************************************************************************/

static BINXML_API_STATUS MHSI_QC_RecognizeServiceElementStart(const char* tag_name,
                                                              MHSI_QC_SERVICE_SCHEMA_FIELDS *decode_fields)
{
    BINXML_API_STATUS status = BINXML_API_STATUS_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_RecognizeServiceElementStart");
    MHSI_QC_LOG_FN_ENTRY();

    if(!strcmp(tag_name, "offerId"))
    {
        if((int32_t)decode_fields->offer_id_index< (int32_t)MHSI_QC_MAX_OFFER_IDS)
        {
            decode_fields->offer_id_index += 1;
        }
        else
        {
            status = BINXML_API_STATUS_SKIP_ELEMENT;
        }
    }
    else if (!strcmp(tag_name, "media"))
    {
        if((int32_t)decode_fields->media_list_index < (int32_t)MHSI_QC_MAX_MEDIA)
        {
            decode_fields->media_list_index += 1;
        }
        else
        {
            status = BINXML_API_STATUS_SKIP_ELEMENT;
        }
    }
    else
    {
        /* KW */
    }

    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_ServiceSchemaCallback
 ******************************************************************************/
 /*!
 *  @brief          callback function to extract decoded elements w.r.t content
 *                  schema.
 *
 *  @param[in]      decoder_handle  - handle of the decoder.
 *  @param[in]      arg             - user cookie passed before decoding.
 *  @param[out]     result          - output from the binxml decoder.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
BINXML_API_STATUS MHSI_QC_ServiceSchemaCallback(
                                            BINXML_API_DECODER_HANDLE *decoder_handle,
                                            void* arg,
                                            BINXML_API_DECODER_OUTPUT* result)
/******************************************************************************/
{
    BINXML_API_STATUS status = BINXML_API_STATUS_OK;
    MHSI_QC_SERVICE_SCHEMA_FIELDS *decode_fields;
    char *tag_name = NULL;
    char *parent_name = NULL;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ServiceSchemaCallback");
    MHSI_QC_LOG_FN_ENTRY();

    decoder_handle = decoder_handle;
    result = result;

    decode_fields = (MHSI_QC_SERVICE_SCHEMA_FIELDS *)arg;

    switch(result->output_type)
    {
        case BINXML_API_OUTPUT_TYPE_ELEMENT_START_ELEMENT:
        {
            tag_name = strchr((char*)result->output_element.element_name->element_name, ':');

            if(tag_name == NULL)
            {
                tag_name = (char*)result->output_element.element_name->element_name;
            }
            else
            {
                tag_name += 1;
            }
            status = MHSI_QC_RecognizeServiceElementStart(tag_name, decode_fields);
        }
        break;

        case BINXML_API_OUTPUT_TYPE_ELEMENT_DECODED_RESULT:
        {
            parent_name = strchr((char*)result->output_element.decoded_element->parent_element_name, ':');

            if(parent_name == NULL)
            {
                parent_name = (char*)result->output_element.decoded_element->parent_element_name;
            }
            else
            {
                parent_name += 1;
            }

            tag_name = strchr((char*)result->output_element.decoded_element->tag_name, ':');

            if(tag_name == NULL)
            {
                tag_name = (char*)result->output_element.decoded_element->tag_name;
            }
            else
            {
                tag_name += 1;
            }

            MHSI_QC_FieldServiceSchemaResult(parent_name,
                                                                         tag_name,
                                                                         decode_fields,
                                                                         result);

        }
        break;

        case BINXML_API_OUTPUT_TYPE_ELEMENT_END_ELEMENT:
        {
            MHSI_QC_LOG_INFO1(("End of element %s.",
                               result->output_element.element_name->element_name));
        }
        break;

        default:
        {
            MHSI_QC_LOG_ERROR(("Unknown Output Type."));
        }
        break;
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}


/*******************************************************************************
 *  Function Name : MHSI_QC_FieldContentResult
 ******************************************************************************/
 /*!
 *  @brief          callback function to extract decoded elements w.r.t group
 *                  schema.
 *
 *  @param[in]      tag_name  - XML tag.
 *  @param[in]      decoded_fields - MHSI_QC_CONTENT_SCHEMA_FIELDS structure
 *                                   into which results are to be filled.
 *  @param[out]     result          - output from the binxml decoder.
 *
 ******************************************************************************/
static void MHSI_QC_FieldServiceGroupResult(
                        const char* tag_name,
                        MHSI_QC_SERVICE_GROUP_SCHEMA_FIELDS* decoded_fields,
                        const BINXML_API_DECODER_OUTPUT* result)
/******************************************************************************/
{
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_FieldServiceGroupResult");
    MHSI_QC_LOG_FN_ENTRY();

    do
    {
        switch(result->output_element.decoded_element->native_type)
        {
            case BINXML_API_NATIVE_TYPE_INT32:
            {
                MHSI_QC_LOG_INFO1(("tag: %s | value: %d ",
                    result->output_element.decoded_element->tag_name,
                    result->output_element.decoded_element->tag_value.int_value));
            }
            break;

            case BINXML_API_NATIVE_TYPE_STRING_UTF8:
            {
                MHSI_QC_LOG_INFO1(("tag: %s | value: %s ",
                    result->output_element.decoded_element->tag_name,
                    result->output_element.decoded_element->tag_value.string_value));
            }
            break;

            default:
            {
                MHSI_QC_LOG_INFO1(("Unknown native type : %u",
                                   result->output_element.decoded_element->native_type));
            }
            break;
        }


        if((decoded_fields->required_fields) & MHSI_QC_SERVICE_GROUP_SCHEMA_FIELD_GROUP_TYPE)
        {
            if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_service_group_offsets.type)
            {
                if(!strcmp(tag_name, "serviceGroupType"))
                {
                    f_mhsi_qc_service_group_offsets.type =
                                    (uint32_t)result->output_element.decoded_element->tag_offset;
                }
            }

            if(f_mhsi_qc_service_group_offsets.type ==
                                (uint32_t)result->output_element.decoded_element->tag_offset)
            {
                decoded_fields->type =
                                (uint32_t)result->output_element.decoded_element->tag_value.int_value;
                MHSI_QC_LOG_INFO1(("Group type = %d",
                                   decoded_fields->type));
                break;
            }
        }

        if((decoded_fields->required_fields) & MHSI_QC_SERVICE_GROUP_SCHEMA_FIELD_COUNTRY)
        {
            if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_service_group_offsets.country)
            {
                if(!strcmp(tag_name, "country"))
                {
                    f_mhsi_qc_service_group_offsets.country =
                                    (uint32_t)result->output_element.decoded_element->tag_offset;
                }
            }

            if(f_mhsi_qc_service_group_offsets.country ==
                                (uint32_t)result->output_element.decoded_element->tag_offset)
            {
                /* Copy the 3-byte country code*/
                memcpy(&decoded_fields->country,
                       result->output_element.decoded_element->tag_value.string_value,
                       (size_t)MHSI_API_ISO_COUNTRY_CODE_LENGTH);
                break;
            }
        }

        if((decoded_fields->required_fields) & MHSI_QC_SERVICE_GROUP_SCHEMA_FIELD_DESCRIPTION)
        {
            if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_service_group_offsets.name)
            {
                if(!strcmp(tag_name, "name"))
                {
                    f_mhsi_qc_service_group_offsets.name =
                                    (uint32_t)result->output_element.decoded_element->tag_offset;
                }
            }

            if(f_mhsi_qc_service_group_offsets.name ==
                                (uint32_t)result->output_element.decoded_element->tag_offset)
            {
                if(decoded_fields->description_indx < MHSI_QC_SERVICE_GROUP_MAX_NUM_DESCRIPTION)
                {
                    strncpy((char*)decoded_fields->description[decoded_fields->description_indx].name,
                            (char*)result->output_element.decoded_element->tag_value.string_value,
                            (MHSI_QC_SERVICE_GROUP_NAME_MAX_LENGTH - 1U));
                    decoded_fields->description[decoded_fields->description_indx].name[MHSI_QC_SERVICE_GROUP_NAME_MAX_LENGTH - 1U] = 0U;
                    MHSI_QC_LOG_INFO1(("Service Group Name %d = %s",
                                    decoded_fields->description_indx,
                                    decoded_fields->description[decoded_fields->description_indx].name));
                }
                break;
            }

            if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_service_group_offsets.short_desc)
            {
                if(!strcmp(tag_name, "shortDescr"))
                {
                    f_mhsi_qc_service_group_offsets.short_desc =
                                    (uint32_t)result->output_element.decoded_element->tag_offset;
                }
            }

            if(f_mhsi_qc_service_group_offsets.short_desc ==
                                (uint32_t)result->output_element.decoded_element->tag_offset)
            {
                if(decoded_fields->description_indx < MHSI_QC_SERVICE_GROUP_MAX_NUM_DESCRIPTION)
                {
                    strncpy((char*)decoded_fields->description[decoded_fields->description_indx].short_desc,
                            (char*)result->output_element.decoded_element->tag_value.string_value,
                            (MHSI_QC_SERVICE_GROUP_SHORT_DESC_MAX_LENGTH - 1U));
                    decoded_fields->description[decoded_fields->description_indx].short_desc[MHSI_QC_SERVICE_GROUP_SHORT_DESC_MAX_LENGTH - 1U] = 0U;

                    MHSI_QC_LOG_INFO1(("Service Group Desc %d = %s",
                                    decoded_fields->description_indx,
                                    decoded_fields->description[decoded_fields->description_indx].short_desc));
                }
                break;
            }

            if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_service_group_offsets.lang)
            {
                if(!strcmp(tag_name, "lang"))
                {
                    f_mhsi_qc_service_group_offsets.lang =
                                    (uint32_t)result->output_element.decoded_element->tag_offset;
                }
            }

            if(f_mhsi_qc_service_group_offsets.lang ==
                                (uint32_t)result->output_element.decoded_element->tag_offset)
            {
                if(decoded_fields->description_indx < MHSI_QC_SERVICE_GROUP_MAX_NUM_DESCRIPTION)
                {
                    memcpy(decoded_fields->description[decoded_fields->description_indx].lang,
                           result->output_element.decoded_element->tag_value.string_value,
                           (size_t)MHSI_API_ISO_LANG_CODE_LENGTH);
                }
                break;
            }
        }

        if((decoded_fields->required_fields) & MHSI_QC_SERVICE_GROUP_SCHEMA_FIELD_CHILD_GROUPS)
        {
            if(MHSI_QC_XML_FIELD_OFFSET_UNKNOWN == f_mhsi_qc_service_group_offsets.handle_ref)
            {
                if(!strcmp(tag_name, "handleRef"))
                {
                    f_mhsi_qc_service_group_offsets.handle_ref =
                                    (uint32_t)result->output_element.decoded_element->tag_offset;
                }
            }

            if(f_mhsi_qc_service_group_offsets.handle_ref ==
                                (uint32_t)result->output_element.decoded_element->tag_offset)
            {
                if(decoded_fields->child_group_indx < MHSI_QC_SERVICE_GROUP_MAX_CHILD_GROUPS)
                {
                    decoded_fields->child_groups[decoded_fields->child_group_indx].handle_ref =
                                    (uint32_t)result->output_element.decoded_element->tag_value.int_value;
                    MHSI_QC_LOG_INFO1(("Group handle %d = %d",
                                       decoded_fields->child_group_indx,
                                       decoded_fields->child_groups[decoded_fields->child_group_indx].handle_ref));
                }
                break;
            }
        }

    }while(flag);


    MHSI_QC_LOG_FN_EXIT(0U);
}

/*******************************************************************************
 *  Function Name : MHSI_QC_RecognizeServiceGroupElementStart
 ******************************************************************************/
 /*!
 *  @brief          callback function to extract decoded elements w.r.t service
 *                  schema.
 *
 *  @param[in]      tag  - XML tag.
 *  @param[in/out]  decoded_fields - structure of type
 *                                   MHSI_QC_SERVICE_SCHEMA_FIELDS in which
 *                                   the index manipulation is to be done.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/

static BINXML_API_STATUS MHSI_QC_RecognizeServiceGroupElementStart(
                                                             const char* tag_name,
                                                             MHSI_QC_SERVICE_GROUP_SCHEMA_FIELDS *decoded_fields)
{
    BINXML_API_STATUS status = BINXML_API_STATUS_OK;

    if(!strcmp(tag_name, "group"))
    {
        if(decoded_fields->child_group_indx < MHSI_QC_SERVICE_GROUP_MAX_CHILD_GROUPS)
        {
            decoded_fields->child_group_indx += 1;
        }
        else
        {
            status = BINXML_API_STATUS_SKIP_ELEMENT;
        }
    }

    else if(!strcmp(tag_name, "description"))
    {
        if(decoded_fields->description_indx < MHSI_QC_SERVICE_GROUP_MAX_NUM_DESCRIPTION)
        {
            decoded_fields->description_indx += 1;
        }
        else
        {
            status = BINXML_API_STATUS_SKIP_ELEMENT;
        }
    }
    else
    {
        status = status;        /* To deal with Klocwork */
    }

    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_ServiceSchemaCallback
 ******************************************************************************/
 /*!
 *  @brief          callback function to extract decoded elements w.r.t content
 *                  schema.
 *
 *  @param[in]      decoder_handle  - handle of the decoder.
 *  @param[in]      arg             - user cookie passed before decoding.
 *  @param[out]     result          - output from the binxml decoder.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static BINXML_API_STATUS MHSI_QC_ServiceGroupSchemaCallback(
                                            BINXML_API_DECODER_HANDLE *decoder_handle,
                                            void* arg,
                                            BINXML_API_DECODER_OUTPUT* result)
{
    BINXML_API_STATUS status = BINXML_API_STATUS_OK;
    MHSI_QC_SERVICE_GROUP_SCHEMA_FIELDS* decoded_fields;
    char* tag_name = NULL;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ServiceGroupSchemaCallback");
    MHSI_LOG_FN_ENTRY();

    decoder_handle = decoder_handle;
    result = result;

    decoded_fields = (MHSI_QC_SERVICE_GROUP_SCHEMA_FIELDS*)arg;

    switch(result->output_type)
    {
        case BINXML_API_OUTPUT_TYPE_ELEMENT_START_ELEMENT:
        {
            MHSI_QC_LOG_INFO1(("Start of element %s.",
                               result->output_element.element_name->element_name));

            tag_name = (char*)result->output_element.element_name->element_name;

            tag_name = strchr((char*)result->output_element.element_name->element_name,
                                ':');

            if(NULL == tag_name)
            {
                tag_name = (char*)result->output_element.element_name->element_name;
            }

            else
            {
                tag_name += 1;
            }

            status = MHSI_QC_RecognizeServiceGroupElementStart(
                                                   tag_name,
                                                   decoded_fields);
        }
        break;

        case BINXML_API_OUTPUT_TYPE_ELEMENT_DECODED_RESULT:
        {
            tag_name = (char*)result->output_element.decoded_element->tag_name;

            tag_name = strchr((char*)result->output_element.decoded_element->tag_name,
                                ':');

            if(NULL == tag_name)
            {
                tag_name = (char*)result->output_element.decoded_element->tag_name;
            }
            else
            {
                tag_name += 1;
            }

            MHSI_QC_FieldServiceGroupResult(
                                    tag_name,
                                    decoded_fields,
                                    result);
        }
        break;

        case BINXML_API_OUTPUT_TYPE_ELEMENT_END_ELEMENT:
        {
            MHSI_QC_LOG_INFO1(("End of element %s.",
                               result->output_element.element_name->element_name));
        }
        break;

        default:
        {
            MHSI_QC_LOG_ERROR(("Unknown Output Type."));
        }
        break;
    }

    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_StoreBinxmlSchemaArchiveInfo
 ******************************************************************************/
 /*!
 *  @brief          This function stores the binXML schema archive file name and
 *                  file pointer in the binxml decoder structure.
 *
 *  @param[in]      archive_filename - name of the binXML schema archive filename
 *  @param[in]      file_ptr         - pointer to file in RAM.
 *  @param[in]      schema_type      - type of binXML schema
 *
 ******************************************************************************/
void MHSI_QC_StoreBinxmlSchemaArchiveInfo(const char * archive_filename, uint8_t *file_ptr, MHSI_QC_XML_SCHEMA_TYPE schema_type)
{
    strncpy((char *)f_decoder_config[schema_type].archive_filename, archive_filename,
            (strlen(archive_filename) +1U));

    if (file_ptr != NULL)
    {
        f_decoder_config[schema_type].dynamic_schema_ptr = file_ptr;
    }
}

/*******************************************************************************
 *  Function Name : MHSI_QC_InitBinXMLDecoder
 ******************************************************************************/
 /*!
 *  @brief          When the precompiled schema and decoder init data are given,
 *                  this function will destroy the existing decoder and initialize
 *                  it with the new schema.
 *
 *  @param[in]      file_data        - pointer to precompiled schema or decoder
 *                                     init data.
 *  @param[in]      is_decoder_schema_file - indicates if data corresponds to
 *                                     decoder init or precompiled schema.
 *  @param[in]      schema_type      - type of binXML schema
 *
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_InitBinXMLDecoder(MHSI_QC_XML_SCHEMA_TYPE schema_type ,
                                            uint8_t* file_data ,
                                            bool is_decoder_schema_file)
{

    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    static bool schema_file_set = (bool)false;
    static bool decoder_file_set = (bool)false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_InitBinXMLDecoder");
    MHSI_QC_LOG_FN_ENTRY();

#ifndef ENABLE_IBSI_SUPPORT
    if ((bool)is_decoder_schema_file == (bool)true)
    {
        f_decoder_config[schema_type].precompiled_schema = (char*)(file_data);
        schema_file_set = true;
    }
    else
    {
        f_decoder_config[schema_type].decoder_init = (char*)(file_data);
        decoder_file_set = true;
    }

    if (((bool)true == (bool)schema_file_set) && ((bool)true == (bool)decoder_file_set))
    {
        /*Init decoder with new dynamic schemas*/

            status = MHSI_QC_InitBinXMLDecoderWithDynamicSchema(schema_type);
            /*reset flags*/
            schema_file_set = (bool)false;
            decoder_file_set = (bool)false;

            if (MHSI_INT_STATUS_OK == status)
            {
                MHSI_QC_LOG_INFO1(("MHSI_QC_InitBinXMLDynamicSchema : Init Decoder SCUCCESS "));
            }
            else
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_InitBinXMLDynamicSchema : Init Decoder FAILED!"));
            }
    }
#endif

    MHSI_QC_LOG_FN_EXIT(status);
    return (status);

}

/*******************************************************************************
 *  Function Name : MHSI_QC_InitBinXMLDecoderWithDynamicSchema(
 ******************************************************************************/
 /*!
 *  @brief          This function Initializes the binXML decoder of the given
 *                  schema type with the precompiled schema and decoder init
 *                  data.
 *
 *  @param[in]      file_data        - pointer to precompiled schema or decoder
 *                                     init data.
 *  @param[in]      is_decoder_schema_file - indicates if data corresponds to
 *                                     decoder init or precompiled schema.
 *  @param[in]      schema_type      - type of binXML schema
 *
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_InitBinXMLDecoderWithDynamicSchema(
                                            MHSI_QC_XML_SCHEMA_TYPE schema_type)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    BINXML_API_STATUS binxml_status = BINXML_API_STATUS_NOT_OK;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_InitBinXMLDecoderWithDynamicSchema");
    MHSI_QC_LOG_FN_ENTRY();

#ifndef ENABLE_IBSI_SUPPORT

    if (MHSI_INT_STATUS_OK == MHSI_QC_LockBinXMLMutex())
    {
        do
        {
            MHSI_QC_LOG_INFO1(("f_decoder_config[schema_type].precompiled_schema : %30s",
                                    f_decoder_config[schema_type].precompiled_schema));

            binxml_status = BINXML_API_InitDecoder(
                                f_decoder_config[schema_type].precompiled_schema,
                                f_decoder_config[schema_type].decoder_init,
                                &(f_decoder_config[schema_type].decoder_handler));

            if(BINXML_API_STATUS_OK != binxml_status)
            {
                MHSI_QC_LOG_ERROR(("BinXML decoder initialisation failed for "
                                   "schema type: %d. BinXML status: %u",
                                   schema_type,
                                   binxml_status));

                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }
            else
            {
                MHSI_QC_LOG_INFO1(("MHSI_QC_InitBinXMLDynamicSchema : INIT DECODER SUCCESS!!"));
                status = MHSI_INT_STATUS_OK;
            }

            /*change decoder state to initialized.*/
            MHSI_QC_SET_DECODER_STATE(
                        f_decoder_config[schema_type].state,
                        (uint8_t)MHSI_QC_DECODER_HANDLER_INITIALISED);

        }while(flag);

        if (MHSI_INT_STATUS_OK != MHSI_QC_UnlockBinXMLMutex())
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockBinXMLMutex failed."));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }

    else
    {
        MHSI_QC_LOG_ERROR(("MHSI_QC_LockBinXMLMutex failed."));
        status = MHSI_INT_STATUS_NOT_OK;
    }
#else
    status = MHSI_INT_STATUS_NOT_OK;
#endif

    MHSI_QC_LOG_FN_EXIT(status);
    return (status);

}

/*******************************************************************************
 *  Function Name : MHSI_QC_ProcessBinXMLSchemaNSAFile
 ******************************************************************************/
 /*!
 *  @brief          Given the BinXML schema file type, the function, gets the
 *                  corresponding archive file from Content controller,
 *                  extracts the file data and intializes the decoder with the
 *                  new schema.
 *
 *  @param[in]      file_type - type of binXML schema file
 *
 *  @return         status
 *
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_ProcessBinXMLSchemaNSAFile(MHSI_INT_FILE_TYPE file_type)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    SYSTEM_STATUS sys_status = SYSTEMUTIL_STATUS_OK;
    MHSI_CC_GET_FILE get_file_info = {0U};
    MHSI_CC_FILE_INFO file_information ;
    uint32_t num_files;
    uint32_t file_indx = 0U;
    SYSTEMUTIL_NSA_FILE_HEADER  header;
    MHSI_QC_XML_SCHEMA_TYPE schema_type;
    uint8_t *binxml_file_ptr;
    char filename[MHSI_MAX_FILE_NAME_LENGTH] = {0};

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ProcessBinXMLSchemaNSAFile");
    MHSI_QC_LOG_FN_ENTRY();

    /*Get RAM pointer of .nsa file from CC*/
    get_file_info.file_type = file_type;
    get_file_info.request_type = MHSI_INT_FILE_INFO_BASED_ON_END;
    binxml_file_ptr = NULL;

    file_information.decompressed_filename = filename;

    status = MHSI_CC_IFToQC_GetFile(
                         &get_file_info,
                         &file_information);

    if (MHSI_INT_STATUS_OK == status)
    {

        /*The binXML file exists in BFS. The NSA APIs cannot extract the constituent
          files from non-contiguous memory. So we need to copy the archive file from
          BFS to RAM and then parse it*/

          binxml_file_ptr = (unsigned char* )MHSI_QC_MALLOC(file_information.file_size);

          (void)MHSI_CC_IFToQC_CopyFileToBuffer(file_information.storage_file_system,
                                                file_information.decompressed_filename,
                                                file_information.file_size,binxml_file_ptr);
#if 0
          for(index = 0; index < file_information.file_size;)
          {
            if((index + 16) < file_information.file_size)
            printf("NSA %u: %c %c %c %c %c %c %c %c %c %c %c %c %c %c %c %c\n",index,
                binxml_file_ptr[index++], binxml_file_ptr[index++],binxml_file_ptr[index++],binxml_file_ptr[index++],
                binxml_file_ptr[index++], binxml_file_ptr[index++],binxml_file_ptr[index++],binxml_file_ptr[index++],
                binxml_file_ptr[index++], binxml_file_ptr[index++],binxml_file_ptr[index++],binxml_file_ptr[index++],
                binxml_file_ptr[index++], binxml_file_ptr[index++],binxml_file_ptr[index++],binxml_file_ptr[index++]);
            else
                for(;index < file_information.file_size;)
                    printf("NSA %u: %c\n", index, binxml_file_ptr[index++]);
          }
#endif

        /*Get num of files in the .nsa*/
        sys_status = SYSTEMUTIL_API_NSA_GetNumFiles(binxml_file_ptr,&num_files);

        if (SYSTEMUTIL_STATUS_OK == sys_status)
        {
            schema_type = MHSI_QC_SchemaTypeFromBinXMLFileType(file_type);

            while (file_indx != num_files)
            {
                /*Get the file data for each file and initialize the decoder with it */
                sys_status = SYSTEMUTIL_API_NSA_ReadArchiveInfo(binxml_file_ptr,file_indx, &header);

                if (SYSTEMUTIL_STATUS_OK == sys_status)
                {
                    /*Initialize the decoder with the new schemas*/
                    if (NULL != IS_DECODER_SCHEMA_FILE((const char*)header.file_name))
                    {
                        status = MHSI_QC_InitBinXMLDecoder(schema_type, header.file_data, (bool)true);

                    }
                    else
                    {
                        status = MHSI_QC_InitBinXMLDecoder(schema_type, header.file_data, (bool)false);
                    }
                }
                else
                {
                    MHSI_QC_LOG_ERROR(("MHSI_QC_ProcessBinXMLSchemaNSAFile : Reading NSA Archive file failed. "));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }

                file_indx++;
            }

            /*Maintain the .nsa filename and pointer in QC fdecoder struct*/
            MHSI_QC_StoreBinxmlSchemaArchiveInfo(file_information.decompressed_filename,binxml_file_ptr,schema_type);

        }
        else
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_ProcessBinXMLSchemaNSAFile : Num files in NSA Archive failed. "));
            status = MHSI_INT_STATUS_NOT_OK;

            MHSI_QC_FREE(binxml_file_ptr);
        }
    }
    else
    {
        MHSI_QC_LOG_ERROR(("MHSI_QC_ProcessBinXMLSchemaNSAFile : MHSI_CC_IFToQC_GetFile FAILED"));
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_RigDecoder
 ******************************************************************************/
 /*!
 *  @brief          Function to set/initalise the decoder with respective
 *                  schema type.
 *
 *  @param[in]      schema_type - type of binxml schema.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_RigDecoder(
                            MHSI_QC_XML_SCHEMA_TYPE schema_type)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    BINXML_API_STATUS binxml_status = BINXML_API_STATUS_NOT_OK;
    bool is_schema_dynamic = false;
    MHSI_INT_FILE_TYPE file_type;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_RigDecoder");
    MHSI_QC_LOG_FN_ENTRY();

    if (MHSI_INT_STATUS_OK == MHSI_QC_LockBinXMLMutex())
    {
        do
        {
            if((MHSI_QC_GET_DECODER_STATE(
                             f_decoder_config[schema_type].state,
                             (uint8_t)MHSI_QC_DECODER_HANDLER_INITIALISED))
                                                                  == (uint8_t)false)
            {
                /* If the schema is dynamic and the decoder handler is null, then get the binXML schema file again
                and try to initalize the decoder with it.*/

                file_type = MHSI_QC_FileTypeFromBinXMLSchemaType(schema_type);
                (void)MHSI_CC_IFToQC_IsBinXMLSchemaDynamic(file_type,&is_schema_dynamic);

                MHSI_QC_LOG_INFO1(("is_schema_dynamic? %d",is_schema_dynamic));

                if((bool)false == (bool)is_schema_dynamic)
                {
                    binxml_status = BINXML_API_InitDecoder(
                                        f_decoder_config[schema_type].default_precompiled_schema,
                                        f_decoder_config[schema_type].default_decoder_init,
                                        &(f_decoder_config[schema_type].decoder_handler));
                }
                else
                {

                    MHSI_QC_LOG_INFO1(("ITS dynamic schema"));

                    if ((f_decoder_config[schema_type].precompiled_schema != NULL) &&
                        (f_decoder_config[schema_type].decoder_init != NULL))
                    {
                        binxml_status = BINXML_API_InitDecoder(
                                        f_decoder_config[schema_type].precompiled_schema,
                                        f_decoder_config[schema_type].decoder_init,
                                        &(f_decoder_config[schema_type].decoder_handler));

                    }
                    else
                    {
                        /*We dont have the schemas anymore, try to get it from BFS and initalize*/
                        status = MHSI_QC_ProcessBinXMLSchemaNSAFile(file_type);
                        if (MHSI_INT_STATUS_OK != status)
                        {
                            MHSI_QC_LOG_ERROR(("Could not get schema file for type=%d",file_type));
                            break;
                        }
                        else
                        {
                            binxml_status = BINXML_API_STATUS_OK;
                        }
                    }
                }

                if(BINXML_API_STATUS_OK != binxml_status)
                {
                    MHSI_QC_LOG_ERROR(("BinXML decoder initialisation failed for "
                                       "schema type: %d. BinXML status: %u",
                                       schema_type,
                                       binxml_status));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }
                else
                {

                    MHSI_QC_SET_DECODER_STATE(
                            f_decoder_config[schema_type].state,
                            (uint8_t)MHSI_QC_DECODER_HANDLER_INITIALISED);

                    status = MHSI_INT_STATUS_OK;
                }

            }

            if((MHSI_QC_GET_DECODER_STATE(
                             f_decoder_config[schema_type].state,
                             (uint8_t)MHSI_QC_DECODE_IN_PROGRESS)) == (uint8_t)false)
            {
                MHSI_QC_SET_DECODER_STATE(
                                f_decoder_config[schema_type].state,
                                (uint8_t)MHSI_QC_DECODE_IN_PROGRESS);
            }

        }while(flag);

        if (MHSI_INT_STATUS_OK != MHSI_QC_UnlockBinXMLMutex())
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockBinXMLMutex failed."));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }

    else
    {
        MHSI_QC_LOG_ERROR(("MHSI_QC_LockBinXMLMutex failed."));
        status = MHSI_INT_STATUS_NOT_OK;
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_RestoreDecoder
 ******************************************************************************/
 /*!
 *  @brief          Function to destroy the decoder.
 *
 *  @param[in]      schema_type - type of binxml schema.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_RestoreDecoder(
                                MHSI_QC_XML_SCHEMA_TYPE schema_type)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    BINXML_API_STATUS binxml_status = BINXML_API_STATUS_NOT_OK;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_RestoreDecoder");
    MHSI_QC_LOG_FN_ENTRY();

    if (MHSI_INT_STATUS_OK == MHSI_QC_LockBinXMLMutex())
    {
        do
        {
            MHSI_QC_RESET_DECODER_STATE(
                            f_decoder_config[schema_type].state,
                            (uint8_t)MHSI_QC_DECODE_IN_PROGRESS);

            if((MHSI_QC_GET_DECODER_STATE(
                             f_decoder_config[schema_type].state,
                             (uint8_t)MHSI_QC_DESTROY_THE_DECODER))
                                            == (uint8_t)MHSI_QC_DESTROY_THE_DECODER)
            {
                binxml_status = BINXML_API_DestroyDecoder(
                    f_decoder_config[schema_type].decoder_handler);

                if(BINXML_API_STATUS_OK != binxml_status)
                {
                    MHSI_QC_LOG_ERROR(("BinXML decoder could not be destroyed for "
                                       "schema type: %d. BinXML status: %u",
                                       schema_type,
                                       binxml_status));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }
                else
                {
                    MHSI_QC_ResetXMLFieldOffsets(schema_type);
                    f_decoder_config[schema_type].decoder_handler = 0;
                    status = MHSI_INT_STATUS_OK;
                }

                /*Release RAM containing file.*/
                MHSI_QC_FREE(f_decoder_config[schema_type].dynamic_schema_ptr);
                f_decoder_config[schema_type].dynamic_schema_ptr = NULL;

                /*Delete file from BFS*/
                (void)MHSI_CC_IFToQC_ReleaseFile(f_decoder_config[schema_type].archive_filename);

                MHSI_QC_RESET_DECODER_STATE(
                            f_decoder_config[schema_type].state,
                            (uint8_t)MHSI_QC_DESTROY_THE_DECODER);

                MHSI_QC_RESET_DECODER_STATE(
                            f_decoder_config[schema_type].state,
                            (uint8_t)MHSI_QC_DECODER_HANDLER_INITIALISED);
            }

        }while(flag);

        if (MHSI_INT_STATUS_OK != MHSI_QC_UnlockBinXMLMutex())
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockBinXMLMutex failed."));
            status = MHSI_INT_STATUS_NOT_OK;
        }
    }

    else
    {
        MHSI_QC_LOG_ERROR(("MHSI_QC_LockBinXMLMutex failed."));
        status = MHSI_INT_STATUS_NOT_OK;
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}


/*******************************************************************************
 *  Function Name : MHSI_QC_DecodeBinXML
 ******************************************************************************/
 /*!
 *  @brief          Function to perform decode operation on given binxml fragment.
 *
 *  @param[in]      binxml_fragment - inputted encoded binxml fragment.
 *  @param[in,out]  binxml_param    - structure element for binxml information.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_DecodeBinXML(
                                    char* binxml_fragment,
                                    const MHSI_QC_BINXML_PARAM* binxml_param)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    BINXML_API_STATUS binxml_status = BINXML_API_STATUS_NOT_OK;
    void* cb_param = NULL;
    bool mutex_locked = (bool)false;
    bool flag = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_DecodeBinXML");
    MHSI_QC_LOG_FN_ENTRY();

#ifndef ENABLE_IBSI_SUPPORT
    do
    {
        status = f_decoder_config[binxml_param->schema_type].lock_schema();

        if(MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("Lock Schema failed."));
            break;
        }

        mutex_locked = (bool)true;

        status = MHSI_QC_RigDecoder(binxml_param->schema_type);

        if(MHSI_INT_STATUS_OK != status)
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_RigDecoder failed."));
            break;
        }

        if(NULL == binxml_param->tag)
        {
            switch(binxml_param->schema_type)
            {
                case MHSI_QC_XML_SCHEMA_TYPE_CONTENT:
                {
                    MHSI_QC_PRESET_CONTENT_FIELDS(
                            binxml_param->binxml_output.content_schema_output)

                    cb_param = (void*)binxml_param->binxml_output.content_schema_output;
                }
                break;

                case MHSI_QC_XML_SCHEMA_TYPE_GROUP:
                {
                    MHSI_QC_PRESET_GROUP_FIELDS(
                           binxml_param->binxml_output.grp_schema_output)

                    cb_param = (void*)binxml_param->binxml_output.grp_schema_output;
                }
                break;

                case MHSI_QC_XML_SCHEMA_TYPE_EVENT:
                {
                    MHSI_QC_PRESET_EVENT_FIELDS(
                           binxml_param->binxml_output.evt_schema_output)

                    cb_param = (void*)binxml_param->binxml_output.evt_schema_output;
                }
                break;

                case MHSI_QC_XML_SCHEMA_TYPE_SERVICE:
                {
                    MHSI_QC_PRESET_SERVICE_FIELDS(
                           binxml_param->binxml_output.svc_schema_output)

                    cb_param = (void*)binxml_param->binxml_output.svc_schema_output;
                }
                break;

                case MHSI_QC_XML_SCHEMA_TYPE_SERVICE_GROUP:
                {
                    MHSI_QC_PRESET_SERVICE_GROUP_FIELDS(
                           binxml_param->binxml_output.svc_group_schema_output)

                    cb_param = (void*)binxml_param->binxml_output.svc_group_schema_output;
                }
                break;

                default:
                {
                    MHSI_QC_LOG_ERROR(("Unknown Schema Type"));
                }
                break;
            }

            if (f_decoder_config[binxml_param->schema_type].decoder_handler != NULL)
            {
                binxml_status = BINXML_API_Decode(
                                f_decoder_config[binxml_param->schema_type].decoder_handler,
                                binxml_fragment,
                                (void*)cb_param,
                                f_decoder_config[binxml_param->schema_type].decode_callback);

            }
            else
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_DecodeBinXML : NO HANDLER TO DECODE"));
            }


            if(BINXML_API_STATUS_OK != binxml_status)
            {
                MHSI_QC_LOG_ERROR(("BinXML decode failed for "
                                   "schema type: %d. BinXML status: %u",
                                   binxml_param->schema_type,
                                   binxml_status));
            }
        }

        else
        {
            binxml_param->tag->tag_found = (bool)false;

            if (f_decoder_config[binxml_param->schema_type].decoder_handler != NULL)
            {

                binxml_status = BINXML_API_Decode(
                                f_decoder_config[binxml_param->schema_type].decoder_handler,
                                binxml_fragment,
                                (void*)(binxml_param->tag),
                                MHSI_QC_DecodeByTagCallback);
            }
            else
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_DecodeBinXML : NO HANDLER TO DECODE"));
            }

            if(BINXML_API_STATUS_OK != binxml_status)
            {
                MHSI_QC_LOG_ERROR(("BinXML decode failed for "
                                   "schema type: %d. BinXML status: %u",
                                   binxml_param->schema_type,
                                   binxml_status));
            }

        }

        status = MHSI_QC_RestoreDecoder(binxml_param->schema_type);

        if(MHSI_INT_STATUS_OK != status)
        {
            binxml_status = BINXML_API_STATUS_NOT_OK;
            MHSI_QC_LOG_ERROR(("MHSI_QC_RestoreDecoder failed."));
        }

    }while(flag);

    if(mutex_locked)
    {
        status = f_decoder_config[binxml_param->schema_type].unlock_schema();

        if(MHSI_INT_STATUS_OK != status)
        {
            binxml_status = BINXML_API_STATUS_NOT_OK;
            MHSI_QC_LOG_ERROR(("Unlock Schema failed."));
        }
    }

    if(BINXML_API_STATUS_NOT_OK == binxml_status)
    {
        status = MHSI_INT_STATUS_NOT_OK;
    }
#else
    status = MHSI_INT_STATUS_OK;
#endif

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_ReleaseBinXMLFile
 ******************************************************************************/
 /*!
 *  @brief          Function to release the BinXML files.
 *
 *  @param[in]      file_type - type of file, in this case BinXML file.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_ReleaseBinXMLFile(
                                    MHSI_INT_FILE_TYPE file_type)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    BINXML_API_STATUS binxml_status = BINXML_API_STATUS_NOT_OK;
    uint32_t index_value;
    bool mutex_locked = (bool)false;
    bool is_schema_dynamic = false;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ReleaseBinXMLFile");
    MHSI_QC_LOG_FN_ENTRY();

    (void)MHSI_CC_IFToQC_IsBinXMLSchemaDynamic(file_type,&is_schema_dynamic);

    if (is_schema_dynamic)
    {
    for(index_value = 0U; index_value < MHSI_QC_MAX_NUM_OF_SCHEMAS; index_value++)
    {
        if(file_type == f_decoder_config[index_value].file_type)
        {
            if (MHSI_INT_STATUS_OK != MHSI_QC_LockBinXMLMutex())
            {
                MHSI_QC_LOG_ERROR(("MHSI_QC_LockBinXMLMutex failed."));
                break;
            }

            mutex_locked = (bool)true;

            if((MHSI_QC_GET_DECODER_STATE(
                                    f_decoder_config[index_value].state,
                                    (uint8_t)MHSI_QC_DECODE_IN_PROGRESS)) ==
                                            (uint8_t)MHSI_QC_DECODE_IN_PROGRESS)
            {

                MHSI_QC_SET_DECODER_STATE(f_decoder_config[index_value].state,
                                          (uint8_t)MHSI_QC_DESTROY_THE_DECODER);



                status = MHSI_INT_STATUS_ASYNC;

            }

            else if((MHSI_QC_GET_DECODER_STATE(
                             f_decoder_config[index_value].state,
                             (uint8_t)MHSI_QC_DECODER_HANDLER_INITIALISED)) ==
                                    (uint8_t)MHSI_QC_DECODER_HANDLER_INITIALISED)
            {

                binxml_status = BINXML_API_DestroyDecoder(
                    f_decoder_config[index_value].decoder_handler);

                if(BINXML_API_STATUS_OK != binxml_status)
                {
                    MHSI_QC_LOG_ERROR(("BinXML decoder could not be destroyed for "
                                       "file type: %d. BinXML status: %u",
                                       file_type,
                                       binxml_status));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }

                else
                {
                    MHSI_QC_LOG_INFO1(("BinXML decoder for file type: %u destroyed.",
                                       file_type));

                    MHSI_QC_ResetXMLFieldOffsets((MHSI_QC_XML_SCHEMA_TYPE)index_value);

                    f_decoder_config[index_value].decoder_handler = 0;
                    /* Also clear the precompiled schema and decoder init since the new file may have different values.*/
                    f_decoder_config[index_value].precompiled_schema = NULL;
                    f_decoder_config[index_value].decoder_init = NULL;
                    status = MHSI_INT_STATUS_OK;
                }

                MHSI_QC_RESET_DECODER_STATE(
                            f_decoder_config[index_value].state,
                            (uint8_t)MHSI_QC_DECODER_HANDLER_INITIALISED);
            }

            else
            {
                if(0 == f_decoder_config[index_value].decoder_handler)
                {
                    MHSI_QC_LOG_INFO1(("BinXML decoder for file type: %u is not initialised.",
                                  file_type));
                    status = MHSI_INT_STATUS_OK;

                }
            }

            if (MHSI_INT_STATUS_ASYNC != status)
            {
                /*RELEASE RAM POINTER*/
                if(NULL != f_decoder_config[index_value].dynamic_schema_ptr)
                {
                    MHSI_QC_FREE(f_decoder_config[index_value].dynamic_schema_ptr);
                    f_decoder_config[index_value].dynamic_schema_ptr = NULL;
                }
                (void)MHSI_CC_IFToQC_ReleaseFile(f_decoder_config[index_value].archive_filename);
            }

            break;
        }
    }

    if(mutex_locked)
    {
        if (MHSI_INT_STATUS_OK != MHSI_QC_UnlockBinXMLMutex())
        {
            MHSI_QC_LOG_ERROR(("MHSI_QC_UnlockBinXMLMutex failed."));
        }
    }
    }
    else
    {
        status = MHSI_INT_STATUS_OK;
    }


    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : MHSI_QC_TermBinXMLHelper
 *****************************************************************************/
 /*!
 *  \brief
 *
 *
 *  \return         MHSI_INT_STATUS_OK - on successful addition.
 *                  MHSI_INT_STATUS_NOT_OK - on failure.
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_QC_TermBinXMLHelper(void)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_TermBinXMLHelper");
    MHSI_QC_LOG_FN_ENTRY();

    /* Decoder config pertaining to Content Schema. */
    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_CONTENT].decode_callback = NULL;

    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_CONTENT].lock_schema = NULL;

    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_CONTENT].unlock_schema = NULL;

    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_CONTENT].default_decoder_init = NULL;

    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_CONTENT].default_precompiled_schema = NULL;

    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_CONTENT].file_type = MHSI_INT_FILE_TYPE_INVALID;

    /* Decoder config pertaining to Group Schema. */
    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_GROUP].decode_callback = NULL;

    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_GROUP].lock_schema = NULL;

    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_GROUP].unlock_schema = NULL;

    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_GROUP].default_decoder_init = NULL;

    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_GROUP].default_precompiled_schema = NULL;

    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_GROUP].file_type = MHSI_INT_FILE_TYPE_INVALID;

    /* Decoder config pertaining to Event Schema. */
    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_EVENT].decode_callback = NULL;

    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_EVENT].lock_schema = NULL;

    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_EVENT].unlock_schema = NULL;

    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_EVENT].default_decoder_init = NULL;

    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_EVENT].default_precompiled_schema = NULL;

    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_EVENT].file_type = MHSI_INT_FILE_TYPE_INVALID;

    /* Decoder config pertaining to Service Schema. */
     f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_SERVICE].decode_callback = NULL;

    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_SERVICE].lock_schema = NULL;

    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_SERVICE].unlock_schema = NULL;

    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_SERVICE].default_decoder_init = NULL;

    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_SERVICE].default_precompiled_schema = NULL;

    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_SERVICE].file_type = MHSI_INT_FILE_TYPE_INVALID;

    /* Decoder config pertaining to Service Schema. */
    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_SERVICE_GROUP].decode_callback = NULL;

    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_SERVICE_GROUP].lock_schema = NULL;

    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_SERVICE_GROUP].unlock_schema = NULL;

    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_SERVICE_GROUP].default_decoder_init = NULL;

    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_SERVICE_GROUP].default_precompiled_schema = NULL;

    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_SERVICE_GROUP].file_type = MHSI_INT_FILE_TYPE_INVALID;

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_LockBinXMLMutex
 ******************************************************************************/
 /*!
 *  @brief          Function to lock the mutex at the BinXML initialisation
 *                  stage.
 *
 *  @param[in]      void
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_LockBinXMLMutex(void)
/******************************************************************************/
{
    SYSTEM_STATUS lock_status = SYSTEMUTIL_STATUS_FAILED;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_LockBinXMLMutex");

    if(SYSTEMUTIL_THR_GetTid() == g_mhsi_qc_resource_mgmt.binxml_mutex_task_id)
    {
        g_mhsi_qc_resource_mgmt.binxml_mutex_task_lock_cnt++;
        MHSI_QC_LOG_INFO3(("BinXMl Mutex Cnt is %u", g_mhsi_qc_resource_mgmt.binxml_mutex_task_lock_cnt));
        lock_status = SYSTEMUTIL_STATUS_OK;
    }
    else
    {
        lock_status = SYSTEMUTIL_THR_MutexLock(&(g_mhsi_qc_resource_mgmt.binxml_mutex));
        if(SYSTEMUTIL_STATUS_OK == lock_status)
        {
            g_mhsi_qc_resource_mgmt.binxml_mutex_task_id = SYSTEMUTIL_THR_GetTid();
            MHSI_QC_LOG_INFO3(("BinXMl Mutex is Locked"));
            g_mhsi_qc_resource_mgmt.binxml_mutex_task_lock_cnt = 1U;
        }
    }

    if(SYSTEMUTIL_STATUS_OK == lock_status)
    {
        status = MHSI_INT_STATUS_OK;
    }

    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_UnlockBinXMLMutex
 ******************************************************************************/
 /*!
 *  @brief          Function to unlock the mutex at the BinXML initialisation
 *                  stage.
 *
 *  @param[in]      void
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_UnlockBinXMLMutex(void)
/******************************************************************************/
{
    SYSTEM_STATUS unlock_status = SYSTEMUTIL_STATUS_FAILED;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_UnlockBinXMLMutex");
    MHSI_QC_LOG_FN_ENTRY();

    if(g_mhsi_qc_resource_mgmt.binxml_mutex_task_lock_cnt != 1U)
    {
        g_mhsi_qc_resource_mgmt.binxml_mutex_task_lock_cnt--;
        unlock_status = SYSTEMUTIL_STATUS_OK;
        MHSI_QC_LOG_INFO3(("BinXMl Mutex Cnt is %u", g_mhsi_qc_resource_mgmt.binxml_mutex_task_lock_cnt));
    }
    else
    {
        g_mhsi_qc_resource_mgmt.binxml_mutex_task_lock_cnt = 0U;
        g_mhsi_qc_resource_mgmt.binxml_mutex_task_id = 0U;
        unlock_status = SYSTEMUTIL_THR_MutexUnlock(&(g_mhsi_qc_resource_mgmt.binxml_mutex));
        MHSI_QC_LOG_INFO3(("BinXMl Mutex is released"));
    }

    if(SYSTEMUTIL_STATUS_OK == unlock_status)
    {
        status = MHSI_INT_STATUS_OK;
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_LockContentSchemaMutex
 ******************************************************************************/
 /*!
 *  @brief          Function to lock the content schema mutex.
 *
 *  @param[in]      void
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_LockContentSchemaMutex(void)
/******************************************************************************/
{
    SYSTEM_STATUS lock_status = SYSTEMUTIL_STATUS_FAILED;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_LockContentSchemaMutex");
    MHSI_QC_LOG_FN_ENTRY();

    lock_status = SYSTEMUTIL_THR_MutexLock(&(g_mhsi_qc_resource_mgmt.cont_schema_mutex));

    if(SYSTEMUTIL_STATUS_OK == lock_status)
    {
        status = MHSI_INT_STATUS_OK;
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_UnlockContentSchemaMutex
 ******************************************************************************/
 /*!
 *  @brief          Function to unlock the content schema mutex.
 *
 *  @param[in]      void
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_UnlockContentSchemaMutex(void)
/******************************************************************************/
{
    SYSTEM_STATUS unlock_status = SYSTEMUTIL_STATUS_FAILED;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_UnlockContentSchemaMutex");
    MHSI_QC_LOG_FN_ENTRY();

    unlock_status = SYSTEMUTIL_THR_MutexUnlock(&(g_mhsi_qc_resource_mgmt.cont_schema_mutex));

    if(SYSTEMUTIL_STATUS_OK == unlock_status)
    {
        status = MHSI_INT_STATUS_OK;
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_LockGrpSchemaMutex
 ******************************************************************************/
 /*!
 *  @brief          Function to lock the group schema mutex.
 *
 *  @param[in]      void
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_LockGrpSchemaMutex(void)
/******************************************************************************/
{
    SYSTEM_STATUS lock_status = SYSTEMUTIL_STATUS_FAILED;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_LockGrpSchemaMutex");
    MHSI_QC_LOG_FN_ENTRY();

    lock_status = SYSTEMUTIL_THR_MutexLock(&(g_mhsi_qc_resource_mgmt.grp_schema_mutex));

    if(SYSTEMUTIL_STATUS_OK == lock_status)
    {
        status = MHSI_INT_STATUS_OK;
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_UnlockGrpSchemaMutex
 ******************************************************************************/
 /*!
 *  @brief          Function to unlock the group schem mutex.
 *
 *  @param[in]      void
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_UnlockGrpSchemaMutex(void)
/******************************************************************************/
{
    SYSTEM_STATUS unlock_status = SYSTEMUTIL_STATUS_FAILED;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_UnlockGrpSchemaMutex");
    MHSI_QC_LOG_FN_ENTRY();

    unlock_status = SYSTEMUTIL_THR_MutexUnlock(&(g_mhsi_qc_resource_mgmt.grp_schema_mutex));

    if(SYSTEMUTIL_STATUS_OK == unlock_status)
    {
        status = MHSI_INT_STATUS_OK;
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_LockEventSchemaMutex
 ******************************************************************************/
 /*!
 *  @brief          Function to lock the event schema mutex.
 *
 *  @param[in]      void
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_LockEventSchemaMutex(void)
/******************************************************************************/
{
    SYSTEM_STATUS lock_status = SYSTEMUTIL_STATUS_FAILED;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_LockEventSchemaMutex");
    MHSI_QC_LOG_FN_ENTRY();

    lock_status = SYSTEMUTIL_THR_MutexLock(&(g_mhsi_qc_resource_mgmt.event_schema_mutex));

    if(SYSTEMUTIL_STATUS_OK == lock_status)
    {
        status = MHSI_INT_STATUS_OK;
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_UnlockEventSchemaMutex
 ******************************************************************************/
 /*!
 *  @brief          Function to unlock the event schema mutex.
 *
 *  @param[in]      void
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_UnlockEventSchemaMutex(void)
/******************************************************************************/
{
    SYSTEM_STATUS unlock_status = SYSTEMUTIL_STATUS_FAILED;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_UnlockEventSchemaMutex");
    MHSI_QC_LOG_FN_ENTRY();

    unlock_status = SYSTEMUTIL_THR_MutexUnlock(&(g_mhsi_qc_resource_mgmt.event_schema_mutex));

    if(SYSTEMUTIL_STATUS_OK == unlock_status)
    {
        status = MHSI_INT_STATUS_OK;
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_LockServiceSchemaMutex
 ******************************************************************************/
 /*!
 *  @brief          Function to lock the service schema mutex.
 *
 *  @param[in]      void
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_LockServiceSchemaMutex(void)
/******************************************************************************/
{
    SYSTEM_STATUS lock_status = SYSTEMUTIL_STATUS_FAILED;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_LockServiceSchemaMutex");
    MHSI_QC_LOG_FN_ENTRY();

    lock_status = SYSTEMUTIL_THR_MutexLock(&(g_mhsi_qc_resource_mgmt.svc_schema_mutex));

    if(SYSTEMUTIL_STATUS_OK == lock_status)
    {
        status = MHSI_INT_STATUS_OK;
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}


/*******************************************************************************
 *  Function Name : MHSI_QC_UnlockServiceSchemaMutex
 ******************************************************************************/
 /*!
 *  @brief          Function to unlock the service schema mutex.
 *
 *  @param[in]      void
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_UnlockServiceSchemaMutex(void)
/******************************************************************************/
{
    SYSTEM_STATUS unlock_status = SYSTEMUTIL_STATUS_FAILED;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_UnlockServiceSchemaMutex");
    MHSI_QC_LOG_FN_ENTRY();

    unlock_status = SYSTEMUTIL_THR_MutexUnlock(&(g_mhsi_qc_resource_mgmt.svc_schema_mutex));

    if(SYSTEMUTIL_STATUS_OK == unlock_status)
    {
        status = MHSI_INT_STATUS_OK;
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}


/*******************************************************************************
 *  Function Name : MHSI_QC_LockServiceGroupSchemaMutex
 ******************************************************************************/
 /*!
 *  @brief          Function to lock the service group schema mutex.
 *
 *  @param[in]      void
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_LockServiceGroupSchemaMutex(void)
/******************************************************************************/
{
    SYSTEM_STATUS lock_status = SYSTEMUTIL_STATUS_FAILED;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_LockServiceGroupSchemaMutex");
    MHSI_QC_LOG_FN_ENTRY();

    lock_status = SYSTEMUTIL_THR_MutexLock(&(g_mhsi_qc_resource_mgmt.svc_group_schema_mutex));

    if(SYSTEMUTIL_STATUS_OK == lock_status)
    {
        status = MHSI_INT_STATUS_OK;
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}


/*******************************************************************************
 *  Function Name : MHSI_QC_UnlockServiceSchemaMutex
 ******************************************************************************/
 /*!
 *  @brief          Function to unlock the service schema mutex.
 *
 *  @param[in]      void
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_QC_UnlockServiceGroupSchemaMutex(void)
/******************************************************************************/
{
    SYSTEM_STATUS unlock_status = SYSTEMUTIL_STATUS_FAILED;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_UnlockServiceGroupSchemaMutex");
    MHSI_QC_LOG_FN_ENTRY();

    unlock_status = SYSTEMUTIL_THR_MutexUnlock(&(g_mhsi_qc_resource_mgmt.svc_group_schema_mutex));

    if(SYSTEMUTIL_STATUS_OK == unlock_status)
    {
        status = MHSI_INT_STATUS_OK;
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_ResetXMLFieldOffsets
 ******************************************************************************/
 /*!
 *  @brief         Upon the destruction of the decoder, resets the offset
 *                 of each field to MHSI_QC_XML_FIELD_OFFSET_UNKNOWN.
 *
 *  @param[in]      schema_type - type of binxml schema.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
static void MHSI_QC_ResetXMLFieldOffsets(
                            MHSI_QC_XML_SCHEMA_TYPE schema_type)
/******************************************************************************/
{
    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_ResetXMLFieldOffsets");

    switch(schema_type)
    {
        case MHSI_QC_XML_SCHEMA_TYPE_CONTENT:
        {
            memset(
            &f_mhsi_qc_content_offsets,
            (int8_t)MHSI_QC_XML_FIELD_OFFSET_UNKNOWN,
            sizeof(MHSI_QC_CONTENT_SCHEMA_FIELD_OFFSETS));
        }
        break;

        case MHSI_QC_XML_SCHEMA_TYPE_GROUP:
        {
            memset(
            &f_mhsi_qc_group_offsets,
            (int8_t)MHSI_QC_XML_FIELD_OFFSET_UNKNOWN,
            sizeof(MHSI_QC_GROUP_SCHEMA_FIELD_OFFSETS));
        }
        break;

        case MHSI_QC_XML_SCHEMA_TYPE_EVENT:
        {
            memset(
            &f_mhsi_qc_event_offsets,
            (int8_t)MHSI_QC_XML_FIELD_OFFSET_UNKNOWN,
            sizeof(MHSI_QC_EVENT_SCHEMA_FIELD_OFFSETS));
        }
        break;

        case MHSI_QC_XML_SCHEMA_TYPE_SERVICE:
        {
            memset(
            &f_mhsi_qc_service_offsets,
            (int8_t)MHSI_QC_XML_FIELD_OFFSET_UNKNOWN,
            sizeof(MHSI_QC_SERVICE_SCHEMA_FIELD_OFFSETS));
        }
        break;


        case MHSI_QC_XML_SCHEMA_TYPE_SERVICE_GROUP:
        {
            memset(&f_mhsi_qc_service_group_offsets,
                   (int8_t)MHSI_QC_XML_FIELD_OFFSET_UNKNOWN,
                   sizeof(MHSI_QC_SERVICE_GROUP_SCHEMA_FIELD_OFFSETS));
        }
        break;

        default:
        {
            MHSI_QC_LOG_FATAL(("Unknown Schema Type."));
        }
        break;
    }
}

/*******************************************************************************
 *  Function Name : MHSI_QC_SchemaTypeFromBinXMLFileType
 ******************************************************************************/
 /*!
 *  @brief          Given the file type of the binXML schema, the function
 *                  returns the schema type
 *
 *  @param[in]      file_type - type of binXML schema file
 *
 *  @return         type of binXML schema
 *
 ******************************************************************************/
MHSI_QC_XML_SCHEMA_TYPE MHSI_QC_SchemaTypeFromBinXMLFileType(MHSI_INT_FILE_TYPE file_type)
{

    MHSI_QC_XML_SCHEMA_TYPE  schema_type;

    switch (file_type)
    {
        case MHSI_INT_FILE_TYPE_EVENT_BINXML:
        {
            schema_type = MHSI_QC_XML_SCHEMA_TYPE_EVENT;
        }
        break;

        case MHSI_INT_FILE_TYPE_GROUP_BINXML:
        {
            schema_type = MHSI_QC_XML_SCHEMA_TYPE_GROUP;
        }
        break;

        case MHSI_INT_FILE_TYPE_CONTENT_BINXML:
        {
            schema_type = MHSI_QC_XML_SCHEMA_TYPE_CONTENT;
        }
        break;

        case MHSI_INT_FILE_TYPE_SERVICE_BINXML:
        {
            schema_type = MHSI_QC_XML_SCHEMA_TYPE_SERVICE;
        }
        break;

        case MHSI_INT_FILE_TYPE_SERVICE_GROUP_BINXML:
        {
            schema_type = MHSI_QC_XML_SCHEMA_TYPE_SERVICE_GROUP;
        }
        break;

        default:
        {
            schema_type = MHSI_QC_XML_SCHEMA_TYPE_INVALID;
        }
        break;
    }

    return (schema_type);
}

/*******************************************************************************
 *  Function Name : MHSI_QC_FileTypeFromBinXMLSchemaType
 ******************************************************************************/
 /*!
 *  @brief          Given the schema type, the function returns the file type of
 *                  the binXML schema
 *
 *  @param[in]      schema_type - type of binXML schema
 *
 *  @return         type of binXML schema file
 *
 ******************************************************************************/
MHSI_INT_FILE_TYPE MHSI_QC_FileTypeFromBinXMLSchemaType(MHSI_QC_XML_SCHEMA_TYPE  schema_type)
{

    MHSI_INT_FILE_TYPE  file_type;

    switch (schema_type)
    {
        case MHSI_QC_XML_SCHEMA_TYPE_EVENT:
        {
            file_type = MHSI_INT_FILE_TYPE_EVENT_BINXML;
        }
        break;

        case MHSI_QC_XML_SCHEMA_TYPE_GROUP:
        {
            file_type = MHSI_INT_FILE_TYPE_GROUP_BINXML;
        }
        break;

        case MHSI_QC_XML_SCHEMA_TYPE_CONTENT:
        {
            file_type = MHSI_INT_FILE_TYPE_CONTENT_BINXML;
        }
        break;

        case MHSI_QC_XML_SCHEMA_TYPE_SERVICE:
        {
            file_type = MHSI_INT_FILE_TYPE_SERVICE_BINXML;
        }
        break;

        case MHSI_QC_XML_SCHEMA_TYPE_SERVICE_GROUP:
        {
            file_type = MHSI_INT_FILE_TYPE_SERVICE_GROUP_BINXML;
        }
        break;

        default:
        {
           file_type = MHSI_INT_FILE_TYPE_INVALID;
        }
        break;
    }

    return (file_type);
}

/*******************************************************************************
 *  Function Name : MHSI_QC_IsBinXMLSchemaInit
 ******************************************************************************/
 /*!
 *  @brief          Given the schema type, the function returns the if the schema
 *                  is initialized
 *
 *  @param[in]      schema_type - type of binXML schema
 *
 *  @return         type of binXML schema file
 *
 ******************************************************************************/
bool MHSI_QC_IsBinXMLSchemaInit(MHSI_QC_XML_SCHEMA_TYPE  schema_type)
{
    bool is_init = false;

    if(MHSI_QC_DECODER_HANDLER_INITIALISED == f_decoder_config[schema_type].state)
    {
        is_init = true;
    }

    return (is_init);
}

/*******************************************************************************
 *  Function Name : MHSI_QC_InitBinXMLHelper
 ******************************************************************************/
 /*!
 *  @brief          Function that initialises the BinXML helper functionality
 *                  of MHSI.
 *
 *  @param[in]      void
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_InitBinXMLHelper(void)
/******************************************************************************/
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_InitBinXMLHelper");
    MHSI_QC_LOG_FN_ENTRY();

    (void)memset(f_decoder_config, 0, sizeof(f_decoder_config));

    /* Decoder config pertaining to Content Schema. */
    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_CONTENT].decode_callback =
                                                                MHSI_QC_ContentSchemaCallback;

    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_CONTENT].lock_schema =
                                                                MHSI_QC_LockContentSchemaMutex;

    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_CONTENT].unlock_schema =
                                                                MHSI_QC_UnlockContentSchemaMutex;

    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_CONTENT].default_decoder_init =
                                                                (char*)mhsi_content_decoder_init;

    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_CONTENT].default_precompiled_schema =
                                                                (char*)mhsi_content_schema;

    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_CONTENT].file_type = MHSI_INT_FILE_TYPE_CONTENT_BINXML;

    MHSI_QC_ResetXMLFieldOffsets(MHSI_QC_XML_SCHEMA_TYPE_CONTENT);

    /* Decoder config pertaining to Group Schema. */
    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_GROUP].decode_callback =
                                                                MHSI_QC_GroupSchemaCallback;

    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_GROUP].lock_schema =
                                                                MHSI_QC_LockGrpSchemaMutex;

    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_GROUP].unlock_schema =
                                                                MHSI_QC_UnlockGrpSchemaMutex;

    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_GROUP].default_decoder_init =
                                                                (char*)mhsi_group_decoder_init;

    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_GROUP].default_precompiled_schema =
                                                                (char*)mhsi_group_schema;
    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_GROUP].file_type = MHSI_INT_FILE_TYPE_GROUP_BINXML;

    MHSI_QC_ResetXMLFieldOffsets(MHSI_QC_XML_SCHEMA_TYPE_GROUP);

    /* Decoder config pertaining to Event Schema. */
    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_EVENT].decode_callback =
                                                                MHSI_QC_EventSchemaCallback;

    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_EVENT].lock_schema =
                                                                MHSI_QC_LockEventSchemaMutex;

    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_EVENT].unlock_schema =
                                                                MHSI_QC_UnlockEventSchemaMutex;

    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_EVENT].default_decoder_init =
                                                                (char*)mhsi_event_decoder_init;

    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_EVENT].default_precompiled_schema =
                                                                (char*)mhsi_event_schema;
    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_EVENT].file_type = MHSI_INT_FILE_TYPE_EVENT_BINXML;

    MHSI_QC_ResetXMLFieldOffsets(MHSI_QC_XML_SCHEMA_TYPE_EVENT);

    /* Decoder config pertaining to Service Schema. */
    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_SERVICE].decode_callback =
                                                                MHSI_QC_ServiceSchemaCallback;

    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_SERVICE].lock_schema =
                                                                MHSI_QC_LockServiceSchemaMutex;

    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_SERVICE].unlock_schema =
                                                                MHSI_QC_UnlockServiceSchemaMutex;

    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_SERVICE].default_decoder_init = NULL;

    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_SERVICE].default_precompiled_schema = NULL;

    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_SERVICE].file_type = MHSI_INT_FILE_TYPE_SERVICE_BINXML;

    MHSI_QC_ResetXMLFieldOffsets(MHSI_QC_XML_SCHEMA_TYPE_SERVICE);


    /* Decoder config pertaining to Service Group Schema. */
    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_SERVICE_GROUP].decode_callback =
                                                                MHSI_QC_ServiceGroupSchemaCallback;

    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_SERVICE_GROUP].lock_schema =
                                                                MHSI_QC_LockServiceGroupSchemaMutex;

    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_SERVICE_GROUP].unlock_schema =
                                                                MHSI_QC_UnlockServiceGroupSchemaMutex;

    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_SERVICE_GROUP].default_decoder_init = NULL;

    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_SERVICE_GROUP].default_precompiled_schema = NULL;

    f_decoder_config[MHSI_QC_XML_SCHEMA_TYPE_SERVICE_GROUP].file_type = MHSI_INT_FILE_TYPE_SERVICE_GROUP_BINXML;

    MHSI_QC_ResetXMLFieldOffsets(MHSI_QC_XML_SCHEMA_TYPE_SERVICE_GROUP);

    MHSI_QC_LOG_FN_EXIT(status);
    return status;

}

/*******************************************************************************
 *  Function Name : MHSI_QC_BinXMLDecodeResourceManagement
 ******************************************************************************/
 /*!
 *  @brief          Allocate necessary resource before BinXML decode i.e.
 *                  decode fields etc.. and the same API is used to free them up
 *                  once done, it is decided based upon the flag allocate.
 *
 *  @param[in]      schema_type - type of the schema.
 *  @param[in]      schema_output - binxml schema output structure.
 *  @param[in]      allocate - boolean flag to decide whether allocate/free resources.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - failure in resource allocation.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_BinXMLDecodeResourceManagement(
                                    MHSI_QC_XML_SCHEMA_TYPE schema_type,
                                    const void *schema_output,
                                    bool allocate)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_QC_SERVICE_SCHEMA_FIELDS  *svc_schema_output = NULL;
    MHSI_QC_CONTENT_SCHEMA_FIELDS  *content_schema_output = NULL;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_BinXMLDecodeResourceManagement");
    MHSI_LOG_FN_ENTRY();


    switch(schema_type)
    {
        case MHSI_QC_XML_SCHEMA_TYPE_SERVICE:
            svc_schema_output = (MHSI_QC_SERVICE_SCHEMA_FIELDS  *)schema_output;

            if (true == allocate)
            {
                svc_schema_output->media_list = (MHSI_QC_MEDIA_LIST_FIELDS *)MHSI_QC_MALLOC(MHSI_QC_MAX_MEDIA * sizeof(MHSI_QC_MEDIA_LIST_FIELDS));
                if (NULL == svc_schema_output->media_list)
                {
                    status = MHSI_INT_STATUS_NOT_OK;
                    MHSI_QC_LOG_ERROR(("Memory allocation failed for media list"));

                }
                else
                {
                    memset(svc_schema_output->media_list, 0, (MHSI_QC_MAX_MEDIA * sizeof(MHSI_QC_MEDIA_LIST_FIELDS)));
                }
            }
            else
            {
                if (NULL != svc_schema_output->media_list)
                {
                    MHSI_QC_FREE(svc_schema_output->media_list);
                    svc_schema_output->media_list = NULL;
                }
            }
        break;

        case MHSI_QC_XML_SCHEMA_TYPE_CONTENT:
            content_schema_output = (MHSI_QC_CONTENT_SCHEMA_FIELDS  *)schema_output;

            if (MHSI_QC_CONT_SCHEMA_FIELD_MEDIA_LIST & content_schema_output->required_fields)
            {
                if (true == allocate)
                {
                    content_schema_output->media_list = (MHSI_QC_MEDIA_LIST_FIELDS *)MHSI_QC_MALLOC(MHSI_QC_MAX_MEDIA * sizeof(MHSI_QC_MEDIA_LIST_FIELDS));
                    if (NULL == content_schema_output->media_list)
                    {
                        status = MHSI_INT_STATUS_NOT_OK;
                        MHSI_QC_LOG_ERROR(("Memory allocation failed for media list"));

                    }
                    else
                    {
                        memset(content_schema_output->media_list, 0, (MHSI_QC_MAX_MEDIA * sizeof(MHSI_QC_MEDIA_LIST_FIELDS)));
                    }
                }
                else
                {
                    if (NULL != content_schema_output->media_list)
                    {
                        MHSI_QC_FREE(content_schema_output->media_list);
                        content_schema_output->media_list = NULL;
                    }
                }
            }
        break;

        default:
        break;
    }

    MHSI_QC_LOG_FN_EXIT(status);
    return status;
}

