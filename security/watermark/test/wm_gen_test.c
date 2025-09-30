/******************************************************************************
*                    Copyright (c) Synamedia Limited 2019                     *
*                                                                             *
*             P R O P R I E T A R Y & C O N F I D E N T I A L                 *
*******************************************************************************
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    Synamedia Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with Synamedia Limited.
    Use of this material without an express license from Synamedia Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*******************************************************************************
*                                                                             *
*  Project Name        :  Watermark                                           *
*  Task/Module Name    :  Watermark test code                                 *
*  File Name           :  wm_test.c                                           *
*  Description         :  Watermark test code                                 *
*  Author              :  karkaliy and bpai                                   *
*                      :                                                      *
*                                                                             *
*******************************************************************************/

#include "type.h"
#include "ucos.h"

#include "stdint.h"

#include "apitype.h"

#include "rwm_extension.h"

#include "systemconfig.h"
#include "systemconfig_common.h"

#include "xtvtypes.h"
#include "wm_api.h"
#include "wm_task.h"

#include "wm_rwm.h"
#include "n3t008.h"
#include "wm_utils.h"

//Function to print image properties
static void RWM_print_image_properties(WM_RWM_IMAGE_PROP* image_prop)
{
    printf("\n[bpai] [RWM_print_image_properties] alpha - [0x%X]\n",image_prop->alpha);
    printf("\n[bpai] [RWM_print_image_properties] image_tag - [0x%X]\n",image_prop->image_index);
    printf("\n[bpai] [RWM_print_image_properties] height - [0x%X]\n",image_prop->height);
    printf("\n[bpai] [RWM_print_image_properties] width - [0x%X]\n",image_prop->width);
    printf("\n[bpai] [RWM_print_image_properties] format - [0x%X]\n",image_prop->format);
}

void wm_test_null()
{
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_INVALID_PARAMETER;
    WM_RWM_IMAGE_PROP test_img_prop = {0};

    sys_status = ProcessImagePropertiesBuffer(NULL,0, NULL);

    if(sys_status == SYSTEM_STATUS_INVALID_PARAMETER)
    {
        printf("\n[bpai] [wm_test_null] success sys_status - [0x%X]\n", sys_status);
    }
    else
    {
        printf("\n[bpai] [wm_test_null] failure sys_status - [0x%X]\n", sys_status);
    }
    RWM_print_image_properties(&test_img_prop);
}

void wm_test_1_OK()
{
    UBYTE test_image_prop_buff[24] = {0x01, 0x01, 0x19, 0x02, 0x04, 0x44, 0x33, 0x22, 0x11, 0x03, 0x04, 0xD0, 0x02, 0x00, 0x00, 0x04, 0x04, 0x00, 0x05, 0x00, 0x00, 0x05, 0x1, 0x1};
    uint32_t length = sizeof(test_image_prop_buff);
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_OK;
    WM_RWM_IMAGE_PROP test_img_prop = {0};

    sys_status = ProcessImagePropertiesBuffer(test_image_prop_buff, length, &test_img_prop);
    if(sys_status == SYSTEM_STATUS_OK)
    {
        printf("\n[bpai] [wm_test_1_OK] success sys_status - [0x%X]\n", sys_status);
    }
    else
    {
        printf("\n[bpai] [wm_test_1_OK] failure sys_status - [0x%X]\n", sys_status);
    }
    RWM_print_image_properties(&test_img_prop);
}

void wm_test_2_length0()
{
    UBYTE test_image_prop_buff[24] = {0x01, 0x01, 0x19, 0x02, 0x04, 0x44, 0x33, 0x22, 0x11, 0x03, 0x04, 0xD0, 0x02, 0x00, 0x00, 0x04, 0x04, 0x00, 0x05, 0x00, 0x00, 0x05, 0x1, 0x1};
    uint32_t length = 0;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_INVALID_PARAMETER;
    WM_RWM_IMAGE_PROP test_img_prop = {0};

    sys_status = ProcessImagePropertiesBuffer(test_image_prop_buff, length, &test_img_prop);
    if(sys_status == SYSTEM_STATUS_INVALID_PARAMETER)
    {
        printf("\n[bpai] [wm_test_2_length0] success sys_status - [0x%X]\n", sys_status);
    }
    else
    {
        printf("\n[bpai] [wm_test_2_length0] failure sys_status - [0x%X]\n", sys_status);
    }
    RWM_print_image_properties(&test_img_prop);

}

void wm_test_3_OK_TLV_Order()
{
    UBYTE test_image_prop_buff[24] = {0x02, 0x04, 0x44, 0x33, 0x22, 0x11, 0x01, 0x01, 0x19, 0x03, 0x04, 0xD0, 0x02, 0x00, 0x00, 0x04, 0x04, 0x00, 0x05, 0x00, 0x00, 0x05, 0x1, 0x1};
    uint32_t length = sizeof(test_image_prop_buff);
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_OK;
    WM_RWM_IMAGE_PROP test_img_prop = {0};

    sys_status = ProcessImagePropertiesBuffer(test_image_prop_buff, length, &test_img_prop);
    if(sys_status == SYSTEM_STATUS_OK)
    {
        printf("\n[bpai] [wm_test_3_OK_TLV_Order] success sys_status - [0x%X]\n", sys_status);
    }
    else
    {
        printf("\n[bpai] [wm_test_3_OK_TLV_Order] failure sys_status - [0x%X]\n", sys_status);
    }
    RWM_print_image_properties(&test_img_prop);
}

void wm_test_3_Invalid_Height()
{
    UBYTE test_image_prop_buff[24] = {0x02, 0x04, 0x44, 0x33, 0x22, 0x11, 0x01, 0x01, 0x19, 0x03, 0x04, 0x00, 0x02, 0x00, 0x00, 0x04, 0x04, 0x00, 0x05, 0x00, 0x00, 0x05, 0x1, 0x1};
    uint32_t length = sizeof(test_image_prop_buff);
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_OK;
    WM_RWM_IMAGE_PROP test_img_prop = {0};

    sys_status = ProcessImagePropertiesBuffer(test_image_prop_buff, length, &test_img_prop);
    if(sys_status == SYSTEM_STATUS_OK)
    {
        printf("\n[bpai] [wm_test_3_Invalid_Height] success sys_status - [0x%X]\n", sys_status);
    }
    else
    {
        printf("\n[bpai] [wm_test_3_Invalid_Height] failure sys_status - [0x%X]\n", sys_status);
    }
    RWM_print_image_properties(&test_img_prop);
}

void wm_test_3_Invalid_Width()
{
    UBYTE test_image_prop_buff[24] = {0x02, 0x04, 0x44, 0x33, 0x22, 0x11, 0x01, 0x01, 0x19, 0x03, 0x04, 0xD0, 0x02, 0x00, 0x00, 0x04, 0x04, 0x00, 0x05, 0x10, 0x00, 0x05, 0x1, 0x1};
    uint32_t length = sizeof(test_image_prop_buff);
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_OK;
    WM_RWM_IMAGE_PROP test_img_prop = {0};

    sys_status = ProcessImagePropertiesBuffer(test_image_prop_buff, length, &test_img_prop);
    if(sys_status == SYSTEM_STATUS_OK)
    {
        printf("\n[bpai] [wm_test_3_Invalid_Width] success sys_status - [0x%X]\n", sys_status);
    }
    else
    {
        printf("\n[bpai] [wm_test_3_Invalid_Width] failure sys_status - [0x%X]\n", sys_status);
    }
    RWM_print_image_properties(&test_img_prop);
}


void wm_test_3_Invalid_Tag()
{
    UBYTE test_image_prop_buff[24] = {0x02, 0x04, 0x44, 0x33, 0x22, 0x11, 0x01, 0x01, 0x19, 0x03, 0x04, 0xD0, 0x02, 0x00, 0x00, 0x04, 0x04, 0x00, 0x05, 0x00, 0x00, 0x55, 0x1, 0x1};
    uint32_t length = sizeof(test_image_prop_buff);
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    WM_RWM_IMAGE_PROP test_img_prop = {0};

    sys_status = ProcessImagePropertiesBuffer(test_image_prop_buff, length, &test_img_prop);
    if(sys_status == SYSTEM_STATUS_NOT_OK)
    {
        printf("\n[bpai] [wm_test_3_Invalid_Tag] success sys_status - [0x%X]\n", sys_status);
    }
    else
    {
        printf("\n[bpai] [wm_test_3_Invalid_Tag] failure sys_status - [0x%X]\n", sys_status);
    }
    RWM_print_image_properties(&test_img_prop);
}


void wm_test_3_Buffer_Corrupted()
{
    UBYTE test_image_prop_buff[24] = {0x00, 0x04, 0x44, 0x33, 0x22, 0x11, 0x01, 0x01, 0x19, 0x03, 0x04, 0xD0, 0x02, 0x00, 0x00, 0x04, 0x04, 0x00, 0x05, 0x00, 0x00, 0x05, 0x1, 0x1};
    uint32_t length = sizeof(test_image_prop_buff);
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    WM_RWM_IMAGE_PROP test_img_prop = {0};

    sys_status = ProcessImagePropertiesBuffer(test_image_prop_buff, length, &test_img_prop);
    if(sys_status == SYSTEM_STATUS_NOT_OK)
    {
        printf("\n[bpai] [wm_test_3_Buffer_Corrupted] success sys_status - [0x%X]\n", sys_status);
    }
    else
    {
        printf("\n[bpai] [wm_test_3_Buffer_Corrupted] failure sys_status - [0x%X]\n", sys_status);
    }
    RWM_print_image_properties(&test_img_prop);
}

void wm_test_3_Buffer_Corrupted_Matching()
{
    UBYTE test_image_prop_buff[24] = {0x00, 0x04, 0x44, 0x03, 0x22, 0x11, 0x01, 0x01, 0x19, 0x03, 0x04, 0xD0, 0x02, 0x00, 0x00, 0x04, 0x04, 0x00, 0x05, 0x00, 0x00, 0x05, 0x1, 0x1};
    uint32_t length = sizeof(test_image_prop_buff);
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    WM_RWM_IMAGE_PROP test_img_prop = {0};

    sys_status = ProcessImagePropertiesBuffer(test_image_prop_buff, length, &test_img_prop);
    if(sys_status == SYSTEM_STATUS_NOT_OK)
    {
        printf("\n[bpai] [wm_test_3_Buffer_Corrupted_Matching] success sys_status - [0x%X]\n", sys_status);
    }
    else
    {
        printf("\n[bpai] [wm_test_3_Buffer_Corrupted_Matching] failure sys_status - [0x%X]\n", sys_status);
    }
    RWM_print_image_properties(&test_img_prop);
}

void wm_test_4_Tag_Invalid_Alpha_Length()
{
	UBYTE test_image_prop_buff[24] = {0x01, 0x18, 0x19, 0x02, 0x04, 0x44, 0x33, 0x22, 0x11, 0x03, 0x04, 0xD0, 0x02, 0x00, 0x00, 0x04, 0x04, 0x00, 0x05, 0x00, 0x00, 0x05, 0x1, 0x1};
    uint32_t length = sizeof(test_image_prop_buff);
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    WM_RWM_IMAGE_PROP test_img_prop = {0};

    sys_status = ProcessImagePropertiesBuffer(test_image_prop_buff, length, &test_img_prop);
    if(sys_status == SYSTEM_STATUS_NOT_OK)
    {
        printf("\n[bpai] [wm_test_4_Tag_Invalid_Alpha_Length] success sys_status - [0x%X]\n", sys_status);
    }
    else
    {
        printf("\n[bpai] [wm_test_4_Tag_Invalid_Alpha_Length] failure sys_status - [0x%X]\n", sys_status);
    }
    RWM_print_image_properties(&test_img_prop);
}

void wm_test_4_Tag_Invalid_Index_Length()
{
	UBYTE test_image_prop_buff[24] = {0x01, 0x01, 0x19, 0x02, 0xFF, 0x44, 0x33, 0x22, 0x11, 0x03, 0x04, 0xD0, 0x02, 0x00, 0x00, 0x04, 0x04, 0x00, 0x05, 0x00, 0x00, 0x05, 0x1, 0x1};
    uint32_t length = sizeof(test_image_prop_buff);
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    WM_RWM_IMAGE_PROP test_img_prop = {0};

    sys_status = ProcessImagePropertiesBuffer(test_image_prop_buff, length, &test_img_prop);
    if(sys_status == SYSTEM_STATUS_NOT_OK)
    {
        printf("\n[bpai] [wm_test_4_Tag_Invalid_Index_Length] success sys_status - [0x%X]\n", sys_status);
    }
    else
    {
        printf("\n[bpai] [wm_test_4_Tag_Invalid_Index_Length] failure sys_status - [0x%X]\n", sys_status);
    }
    RWM_print_image_properties(&test_img_prop);
}

void wm_test_4_Tag_Invalid_Height_Length()
{
	UBYTE test_image_prop_buff[24] = {0x01, 0x01, 0x19, 0x02, 0x04, 0x44, 0x33, 0x22, 0x11, 0x03, 0x23, 0xD0, 0x02, 0x00, 0x00, 0x04, 0x04, 0x00, 0x05, 0x00, 0x00, 0x05, 0x1, 0x1};
    uint32_t length = sizeof(test_image_prop_buff);
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    WM_RWM_IMAGE_PROP test_img_prop = {0};

    sys_status = ProcessImagePropertiesBuffer(test_image_prop_buff, length, &test_img_prop);
    if(sys_status == SYSTEM_STATUS_NOT_OK)
    {
        printf("\n[bpai] [wm_test_4_Tag_Invalid_Height_Length] success sys_status - [0x%X]\n", sys_status);
    }
    else
    {
        printf("\n[bpai] [wm_test_4_Tag_Invalid_Height_Length] failure sys_status - [0x%X]\n", sys_status);
    }
    RWM_print_image_properties(&test_img_prop);
}

void wm_test_4_Tag_Invalid_Width_Length()
{
	UBYTE test_image_prop_buff[24] = {0x01, 0x01, 0x19, 0x02, 0x04, 0x44, 0x33, 0x22, 0x11, 0x03, 0x04, 0xD0, 0x02, 0x00, 0x00, 0x04, 0xF4, 0x00, 0x05, 0x00, 0x00, 0x05, 0x1, 0x1};
    uint32_t length = sizeof(test_image_prop_buff);
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    WM_RWM_IMAGE_PROP test_img_prop = {0};

    sys_status = ProcessImagePropertiesBuffer(test_image_prop_buff, length, &test_img_prop);
    if(sys_status == SYSTEM_STATUS_NOT_OK)
    {
        printf("\n[bpai] [wm_test_4_Tag_Invalid_Width_Length] success sys_status - [0x%X]\n", sys_status);
    }
    else
    {
        printf("\n[bpai] [wm_test_4_Tag_Invalid_Width_Length] failure sys_status - [0x%X]\n", sys_status);
    }
    RWM_print_image_properties(&test_img_prop);
}

void wm_test_4_Tag_Invalid_Format_Length()
{
	UBYTE test_image_prop_buff[24] = {0x01, 0x01, 0x19, 0x02, 0x04, 0x44, 0x33, 0x22, 0x11, 0x03, 0x04, 0xD0, 0x02, 0x00, 0x00, 0x04, 0x04, 0x00, 0x05, 0x00, 0x00, 0x05, 0x55, 0x1};
    uint32_t length = sizeof(test_image_prop_buff);
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    WM_RWM_IMAGE_PROP test_img_prop = {0};

    sys_status = ProcessImagePropertiesBuffer(test_image_prop_buff, length, &test_img_prop);
    if(sys_status == SYSTEM_STATUS_NOT_OK)
    {
        printf("\n[bpai] [wm_test_4_Tag_Invalid_Format_Length] success sys_status - [0x%X]\n", sys_status);
    }
    else
    {
        printf("\n[bpai] [wm_test_4_Tag_Invalid_Format_Length] failure sys_status - [0x%X]\n", sys_status);
    }
    RWM_print_image_properties(&test_img_prop);
}

void wm_test_image_properties()
{
	wm_test_null();
	wm_test_1_OK();
	wm_test_2_length0();
	wm_test_3_OK_TLV_Order();
	wm_test_3_Invalid_Height();
	wm_test_3_Invalid_Width();
	wm_test_3_Invalid_Tag();
	wm_test_3_Buffer_Corrupted();
	wm_test_3_Buffer_Corrupted_Matching();
	wm_test_4_Tag_Invalid_Alpha_Length();
	wm_test_4_Tag_Invalid_Index_Length();
	wm_test_4_Tag_Invalid_Height_Length();
	wm_test_4_Tag_Invalid_Width_Length();
	wm_test_4_Tag_Invalid_Format_Length();
}

void wm_test_GetPresentationID(void)
{
    uint32_t    x_connection = 0x00000002,
                bytes_Copied = 0;
    STATUS status = NOT_OK;
    unsigned char acBuffer[ 24 ] = { 0 };
    DATA_DESTINATION_008_DESCRIPTOR dest_desc = { 0 };
    DATA_SOURCE_008_DESCRIPTOR  src_desc = { 0 };

    /* Fill the Source descriptor struct with x_connection value */
    src_desc.descriptor_tag = DATA_SOURCE_008_DESCRIPTOR_TAG;
    src_desc.descriptor_length = 4;
    memcpy(&src_desc.x_connection, &x_connection, sizeof(src_desc.x_connection));

    /* Copy the source descriptor struct to buffer */
    memcpy(&acBuffer[0], &src_desc, sizeof(DATA_SOURCE_008_DESCRIPTOR));

/* Either call direct interface or through casm/verifier interface*/
#if 0
    status = WmRwm_IF_GetPresentationID( &acBuffer, 24, &bytes_Copied);
#else
    status = X_GetSTBProperties (PROP_VER_PRESENTATION_SESSION_ID/*22*/, &acBuffer, 24, &bytes_Copied);
#endif /* #if 0 */

    /* Copy the buffer output to dest desc struct to print*/
    memcpy(&dest_desc, &acBuffer[sizeof(DATA_SOURCE_008_DESCRIPTOR)], sizeof(DATA_DESTINATION_008_DESCRIPTOR));

    printf( "[Durai] wm_test_GetPresentationID status=%u, bytes_Copied=%u\n", status, bytes_Copied );
    printf( "[Durai] wm_test_GetPresentationID dest_desc.descriptor_tag=0x%X\n", dest_desc.descriptor_tag );
    printf( "[Durai] wm_test_GetPresentationID dest_desc.descriptor_length=%u\n", dest_desc.descriptor_length);
    printf( "[Durai] wm_test_GetPresentationID dest_desc.data=[0x%02X][0x%02X][0x%02X][0x%02X]\n", 
        dest_desc.data_destination_handle[0], dest_desc.data_destination_handle[1],
        dest_desc.data_destination_handle[2], dest_desc.data_destination_handle[3] );

}

#ifdef RWM_SELF_POSTING_TEST_WITHOUT_VERIFIER_CHANGE
static UBYTE*   gByteImage1 = NULL;
static UBYTE*   gByteImage2 = NULL;;
static uint32_t gImage1Filesize = 0;
static uint32_t gImage2Filesize = 0;
static UBYTE    g_pres_id[4] = {0};

#define DBG_DCM(X)      printf X ;printf("\n");
#define ERR_DCM(X)      printf X ;printf("\n");

void ReadImageData (UBYTE   *FileName, UBYTE **ppImageBuff, uint32_t *pui32ImageSize);

void ReadImageData (UBYTE   *FileName, UBYTE **ppImageBuff, uint32_t *pui32ImageSize)
{
    void    *file = NULL;
    UBYTE*  ByteArray = NULL;
    uint32_t    Filesize = 0;

    while(NULL == ByteArray)
    {
        file = fopen( FileName, "r" );

        if ( file == NULL )
        {
            ERR_DCM(("Fopen Failed [%s]",FileName));
            break;
        }
        DBG_DCM(("Fopen Success [%s]file[%x]",FileName, file));
        if ( 0 != fseek(file, 0L, SEEK_END) )
        {
            ERR_DCM(("fseek Failed SEEK_END [%s]",FileName));
            break;
        }
        if ( -1 == ( Filesize = ftell(file)))
        {
            ERR_DCM(("ftell Failed [%s]",FileName));
            break;
        }
        if ( 0 != fseek(file, 0L, SEEK_SET) )
        {
            ERR_DCM(("fseek Failed SEEK_SET [%s]",FileName));
            break;
        }

        DBG_DCM(("File[%s]Filesize[%lu]",FileName, Filesize));

        ByteArray = (UBYTE*)malloc ( Filesize );

        if ( NULL == ByteArray )
        {
            ERR_DCM(("Malloc Failed [%lu]",Filesize));
            break;
        }

        if ( 0 < fread ( ByteArray, Filesize,1, file ) )
        {
            //read success
            DBG_DCM(("Fread Success [%lu]",Filesize));
            *ppImageBuff = ByteArray;
            *pui32ImageSize = Filesize;
        }
        fclose (file);
    }
}

uint32_t RMWX_Startup(RWMX_STAGE_DEF stage,
                      uint8_t const *in_params, uint32_t in_params_len,
                      uint8_t *out_params, uint32_t *out_params_len)
{
    printf ( "[Durai] %s:%d>stage=0x%X\n", __FUNCTION__, __LINE__, stage );
    return 0;
}

uint32_t RMWX_SetNotifyFunction (uint32_t client_handle, NOTIFY_RWMX_FUNC_TYPE *callback)
{
    printf ( "[Durai] %s:%d>client_handle=0x%X\n", __FUNCTION__, __LINE__, client_handle );
    return 0;
}

uint32_t RMWX_GetImageProperties (uint32_t presentation_session_id,
                                  uint8_t *properties_out_buf, uint32_t *properties_out_buf_len)
{
    printf ( "[Durai] %s:%d>presentation_session_id=0x%X\n", __FUNCTION__, __LINE__, presentation_session_id );
    return 0;
}

uint32_t RMWX_GetImage (uint32_t presentation_session_id,
                        uint8_t *image, uint32_t *image_len,
                        uint8_t *properties_out_buf, uint32_t *properties_out_buf_len)
{
    static uint8_t ui8temp = 0;

    printf ( "[Durai] %s:%d>presentation_session_id=0x%X\n", __FUNCTION__, __LINE__, presentation_session_id );

    if ((ui8temp%2) == 0)
    {
        if (NULL == gByteImage1)
        {
            ReadImageData("/NDS/Untitled.png", &gByteImage1, &gImage1Filesize );
        }
        *image_len = gImage1Filesize;
        memcpy(image, gByteImage1, gImage1Filesize);
    }
    else
    {
        if (NULL == gByteImage2)
        {
            ReadImageData("/NDS/wm.png", &gByteImage2, &gImage2Filesize );
        }
        *image_len = gImage2Filesize;
        memcpy(image, gByteImage2, gImage2Filesize);
    }
    ui8temp++;

    return 0;
}

void wm_test_NewImageArrivedNotification(void)
{
    WmRwm_IF_NewImageArrivedNotification(RWMX_NOTIFY_NEW_IMAGE_STATUS, DEFAULT_CLIENT_HANDLE,
                        &g_pres_id, sizeof(g_pres_id), NULL, NULL);
}

#endif  /* RWM_SELF_POSTING_TEST_WITHOUT_VERIFIER_CHANGE */

