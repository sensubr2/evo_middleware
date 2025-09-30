/*****************************************************************************
*  Copyright (c) 2013       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Data Provider USB Listing
*  Task/Module Name    : DP Peripherals USB Listing
*  File Name           : dpa_json_usb_content_listing.h
*  Author              : Supreet Kaur
*  Originated          : 08-Feb-2017
*
*  Description         : This file provides the interfaces to interact
*                        with USB File Listing module
*
******************************************************************************/

#ifndef DPA_JSON_USB_CONTENT_LISTING_H_
#define DPA_JSON_USB_CONTENT_LISTING_H_


/* JSON response Field names*/
#define JSON_USB_DATA                   "data"
#define JSON_USB_ID                     "id"
#define JSON_USB_SIZE                   "size"
#define JSON_USB_TYPE                   "type"
#define JSON_USB_FILE                   "file"
#define JSON_USB_FOLDER                 "folder"
#define JSON_USB_NAME                   "name"
#define JSON_USB_PATH                   "path"
#define JSON_USB_LINKS                  "_links"
#define JSON_USB_SELF                   "self"
#define JSON_USB_PARENT                 "parent"
#define JSON_USB_CHILDREN               "children"
#define JSON_USB_HREF                   "href"
#define JSON_USB_DIR                    "dir"


#define JSON_FIELD_OFFSET               "offset"
#define JSON_FIELD_LIMIT                "limit"
#define JSON_FIELD_DIR                  "dir"
#define JSON_FIELD_FILE                 "file"

#define JSON_FIELD_OFFSET_LENGTH        6
#define JSON_FIELD_LIMIT_LENGTH         5
#define JSON_FIELD_DIR_LENGTH           3
#define JSON_FIELD_FILE_LENGTH          4

#define EQUAL_DELIMITER                 '='

/* Default limit is defined as per REF API Spec */
#define USB_CONTENT_LIMIT_DEFAULT_VALUE    10

#define USB_CONTENT_MIN_LIMIT_VALUE    1
#define USB_CONTENT_MAX_LIMIT_VALUE       255

#define USB_MOUNT_PATH "/mnt/usb"
#define USB_NAME_ROOT  "root"

#define USB_NAME_ROOT_LENGTH  4

#define USB_IS_PARAM_PRESENT(src_param, src_param_len, in_param, in_param_len, indicator) \
    ((src_param_len == in_param_len) \
        && ERR_IS_OK(strncmp_s((const char *)in_param, in_param_len, (const char *)src_param, src_param_len, &indicator)) \
        && !indicator)

/******************************************************************************
 *  Function Name : DPA_JSON_GetUSBContentList
 *****************************************************************************/
 /*!
 *  \brief          An interface to list all USB contents in given path
 *
 *  \param[IN]      request_params_path - the path from request strucutre
 *                      DPA_JSON_REQUEST_PARAMS.It will be used to construct
 *                      _links in the JSON response.
 *
 *  \param[OUT]     json_resp as per the file.schema
 *
 *  \return         DP_API_STATUS_OK - Upon success
 *                  DP_API_STATUS_NOT_OK - Otherwise
 *
 *  \pre            DP should be initialized.
 *
 *  \post           The success/failure sent as a JSON response
 *
 *****************************************************************************/

SYSTEM_STATUS DPA_JSON_GetUSBContentList(DPA_JSON_REQUEST_PARAMS *request_params,
                                         VWS_JSON_Context_t *json_resp);
#endif /*DPA_JSON_USB_CONTENT_LISTING_H_*/

