/*
* Copyright (c) Synamedia Limited 2021
*
* P R O P R I E T A R Y & C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* Synamedia Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with Synamedia Limited.
* Use of this material without an express license from Synamedia Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*/

/**
  * ============================
  * systemui_util.c
  * ============================
  */
/* Std includes */
#include "type.h"

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

/* System common headers */
#include "device.h"
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"

#include "systemui_configurations.h"
#include "systemui_util.h"
#include "systemui_logger.h"

STATUS SYSTEMUIUTIL_GetImageData (uint8_t *image_path, uint8_t **file_data, uint32_t *file_size)
{
    uint8_t* ptr = NULL;
    STATUS status = ERROR;
    size_t read_size = 0;
    FILE* fp = NULL;

    if ((image_path != NULL) && (file_data != NULL) && (file_size != NULL))
    {
        fp = fopen(image_path, "rb");

        *file_data = NULL;
        if (fp != NULL)
        {
            fseek(fp, 0, SEEK_END);
            *file_size = ftell(fp);
            fseek(fp, 0, SEEK_SET);

            ptr = (UBYTE *) APIMalloc((*file_size)+1);
            if (ptr != NULL)
            {
                read_size = fread(ptr, 1, *file_size, fp);
                if (read_size == *file_size)
                {
                    *file_data = ptr;
                    status = OK;
                }
            }
            fclose(fp);
            fp = NULL;
        }
        EPGE_DBG(("SYSTEMUIUTIL_GetImageData:: URL:[%s] file_size[%d] file_data[%p] read_size[%d]",
                        image_path, *file_size, *file_data, read_size));
    }
    else
    {
        EPGE_ERROR_DBG(("SYSTEMUIUTIL_GetImageData:: NULL param"));
    }

    return status;
}

STATUS SYSTEMUIUTIL_PutImageData (uint8_t *image_path, uint8_t *image_data, uint32_t image_size)
{
    uint8_t* ptr = NULL;
    STATUS status = ERROR;
    size_t write_size = 0;
    FILE* fp = NULL;

    if ((image_path != NULL) && (image_data != NULL) && (image_size != NULL))
    {
        fp = fopen(image_path, "wb");

        if (fp != NULL)
        {
            fseek(fp, 0, SEEK_SET);
            write_size = fwrite(image_data, 1, image_size, fp);
            if (write_size == image_size)
            {
                status = OK;
            }
            fclose(fp);
            fp = NULL;
            EPGE_DBG(("SYSTEMUIUTIL_PutImageData :: URL:[%s] image_size[%d] file_data[%p] write_size[%d]",
                            image_path, image_size, image_data, write_size));
        }
        else
        {
            EPGE_ERROR_DBG(("SYSTEMUIUTIL_PutImageData:: NULL file open pointer....!"));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("SYSTEMUIUTIL_PutImageData:: NULL param"));
    }

    return status;
}

STATUS SYSTEMUIUTIL_AppendImageData(uint8_t *image_path, uint8_t *image_data, uint32_t image_size)
{
    uint8_t* ptr = NULL;
    STATUS status = ERROR;
    size_t write_size = 0;
    FILE* fp = NULL;

    if ((image_path != NULL) && (image_data != NULL) && (image_size != NULL))
    {
        fp = fopen(image_path, "ab");

        if (fp != NULL)
        {
            fseek(fp, 0, SEEK_END);
            write_size = fwrite(image_data, 1, image_size, fp);
            if (write_size == image_size)
            {
                status = OK;
            }
            fclose(fp);
            fp = NULL;
            EPGE_DBG(("SYSTEMUIUTIL_AppendImageData :: URL:[%s] image_size[%d] file_data[%p] write_size[%d]",
                            image_path, image_size, image_data, write_size));
        }
        else
        {
            EPGE_ERROR_DBG(("SYSTEMUIUTIL_AppendImageData:: NULL file open pointer....!"));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("SYSTEMUIUTIL_AppendImageData:: NULL param"));
    }

    return status;
}

