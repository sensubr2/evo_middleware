/*****************************************************************************
*  Copyright (c) 2012  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : Content Utility
*  File Name         : content_util.h
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       : This containes the declarations of the interfaces exposed
*                      by content utility.
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#ifndef CONTENT_UTIL_H
#define CONTENT_UTIL_H

#define _in_   /*Identifier for input params*/
#define _out_  /*Identifier for output params*/

#define CONTENT_OTHER_ID_UPID_PREFIX "upid~"

/*Enum defines*/
/*! \brief     Defines the various types of the content*/
typedef enum
{
    CU_CONTENT_TYPE_INVALID,    /*0*/
    CU_CONTENT_TYPE_SERVICE,    /*1*/
    CU_CONTENT_TYPE_LINEAR,     /*2*/
    CU_CONTENT_TYPE_LINK,       /*3*/
    CU_CONTENT_TYPE_PVR,        /*4*/
    CU_CONTENT_TYPE_VOD,        /*5*/
    CU_CONTENT_TYPE_DLNA,       /*6*/
    CU_CONTENT_TYPE_GROUP,      /*7*/
    CU_CONTENT_TYPE_REMOTE,     /*8*/
    CU_CONTENT_TYPE_MAX         /*9*/
}CU_CONTENT_TYPE;

/*! \brief     Defines the various sources of the content*/
typedef enum
{
    CU_CONTENT_SOURCE_INVALID,  /*0*/
    CU_CONTENT_SOURCE_LOCAL,    /*1*/
    CU_CONTENT_SOURCE_CMDC,     /*2*/
    CU_CONTENT_SOURCE_MRDVR,    /*3*/
    CU_CONTENT_SOURCE_PPS,      /*4*/
    CU_CONTENT_SOURCE_HN,       /*5*/
    CU_CONTENT_SOURCE_HTTP,      /*6*/
    /* Currently for a recorded content we store program id in planner and same is used while forming the pvr id as
    PEL:PVR://prog_id to identify the content within the box. With hybrid planner this request going to cloud is not enough
    to identify the content as there are multiple households holding same program id. Hence in such case we needed device id
    to be appended to it, to uniquely identify the content in the request.
    So in hybrid planner connected mode, pvr prog id is sent with device id,in TLC mode, it was without device id.
    Now in order to maintain uniformity between TLC and connected mode,and to avoid issues while switching between modes while
    local playback is going on, we are appending prog id with device id which is done under PED as PED:PVR://prog_id~deviceid.
    PED is added when source type is passed as CU_CONTENT_SOURCE_DEVICE,defined below*/
    CU_CONTENT_SOURCE_DEVICE,    /*7*/
    CU_CONTENT_SOURCE_SERVER,    /*8*/
    CU_CONTENT_SOURCE_MAX       /*9*/
}CU_CONTENT_SOURCE;

/*! \brief     Defines the types of the content data that can be fetched from
               content identifier*/
typedef enum
{
    CU_GET_REF_TYPE_INVALID,
    CU_GET_REF_TYPE_EVENT_REF,         /*To fetch event ref*/
    CU_GET_REF_TYPE_SERVICE_REF,       /*To fetch service ref*/
    CU_GET_REF_TYPE_GROUP_ID,          /*To fetch group ID*/
    CU_GET_REF_TYPE_PROGRAM_ID,        /*To fetch program ID*/
    CU_GET_REF_TYPE_SERIES_ID,         /*To fetch series ID*/
    CU_GET_REF_TYPE_PVR_ITEM_ID,       /*To fetch pvr item ID*/
    CU_GET_REF_TYPE_CONTENT_ID,        /*To fetch content ID*/
    CU_GET_REF_TYPE_CONTENT_INST_ID,   /*To fetch content instance id*/
    CU_GET_REF_TYPE_UPID,              /*To fetch UPID*/
    CU_GET_REF_TYPE_UDN,               /*To fetch Unique Device Name(UDN)*/
    CU_GET_REF_TYPE_OBJECT_ID,         /*To fetch object ID*/
    CU_GET_REF_TYPE_SIGNUP_ID,         /*To fetch signup ID*/
    CU_GET_REF_TYPE_PVR_ITEM_URI,      /*To fetch pvr item URI*/
    CU_GET_REF_TYPE_CMDC_SERVICE_ID,   /*To fetch CMDC Service ID*/
    CU_GET_REF_TYPE_OTHER_IDENTIFIER , /*To fetch CMDC Other Identifier */
    CU_GET_REF_TYPE_URL,               /*To fetch URL - HTTP/HTTPS, ...*/
    CU_GET_REF_TYPE_SHOW_ID,           /*To fetch Show ID*/
    CU_GET_REF_TYPE_MAX
}CU_GET_CONTENT_REF_TYPE;

/*! \brief     Defines the types of the content data that is to be released from
               content identifier*/
typedef enum
{
    CU_RELEASE_REF_TYPE_INVALID,
    CU_RELEASE_REF_TYPE_URL,               /*To free URL - HTTP/HTTPS entry*/
    CU_RELEASE_REF_TYPE_MAX
}CU_RELEASE_CONTENT_REF_TYPE;

/*Structure and typedefs*/

/*! \brief     Following typedefs will be used to typecast the input and output
               void params passed by the caller. The typecasting will be based
               on the source and type of the content passed

  ***************************PLEASE NOTE*************************************
  To get the content reference from the content identifier string, only these
  typedefs should be used. The output void* in CU_GetContentReference will be
  typecasted to one of these typedefs and unsigned char*, unsigned long *based on data type which
  is desired. The data type should be an enum defined in CU_GET_CONTENT_REF_TYPE*/

/*! \brief     To typecast a pointer accessing event reference data*/
typedef DVB_EVENT_REF CU_DVB_EVENT_REF;

/*! \brief     To typecast a pointer accessing service reference data*/
typedef SERVICE_REF CU_SERVICE_REF;

/*! \brief     Following structures should be only used by the caller to create
               the content identifer string from the content data passed where
               few content_data should be combined together to form the content
               identifer string.

  ****************************Very Important******************************
  These structures should not be exposed/used for any other use. These should be
  used only for the sole purpose of creating content utility */

/*************************************************************************************
This structure should be used for creating content identifier for a CMDC Service
The order in which the fields will be considered for content identifier string creation is

               service_identifier_string, service_ref

In case some field is not used, it should be assigned as NULL
**************************************************************************************/
typedef struct
{
    unsigned char *service_identifier_string;
    CU_SERVICE_REF *service_ref;
}CU_CMDC_SERVICE_REF;



/*************************************************************************************
This structure should be used to define SI content data for liner CMDC SI event.
The order in which the fields will be considered for content identifier string creation is

               Content_id,content_instance_id,event_ref

In case some field is not used, it should be assigned as NULL
**************************************************************************************/
typedef struct
{
    unsigned char *content_id;
    unsigned char *content_instance_id;
    CU_DVB_EVENT_REF *event_ref;
}CU_SI_CONTENT_REF;



/*************************************************************************************
This structure should be used to define a linear CMDC PVR event.
The order in which the fields will be considered for content identifier string creation is

                                  Program_id,pvr_item_id

In case some field is not used, it should be assigned as NULL
**************************************************************************************/
typedef struct
{
    unsigned char *program_id;
    unsigned long *pvr_item_id;
}CU_PVR_CONTENT_REF;

/*************************************************************************************
This structure is used when hybrid planner feature is enabled and prog id needs device id
to be appended while forming content identifier
 device_id can be sent as "me" from caller in which case STB device id will be picked internally.
The order in which the fields will be considered for content identifier string creation is

                                  Program_id,device_id

In case some field is not used, it should be assigned as NULL
**************************************************************************************/
typedef struct
{
    unsigned long program_id;
    char *device_id;
}CU_DEVICE_CONTENT_REF;

/*************************************************************************************
This structure should be used to define a CMDC LINK event.
The order in which the fields will be considered for content identifier string creation is

                                  content_id,content_instance_id,upid

In case some field is not used, it should be assigned as NULL
**************************************************************************************/
typedef struct
{
    unsigned char *content_id;
    unsigned char *content_instance_id;
    unsigned long *upid;
}CU_LINK_CONTENT_REF;


/*************************************************************************************
This structure should be used to define PVR content data for liner CMDC VOD event and Link CMDC
content.
The order in which the fields will be considered for content identifier string creation is

                           content_id,content_instance_id

In case some field is not used, it should be assigned as NULL
**************************************************************************************/
typedef struct
{
    unsigned char *content_id;
    unsigned char *content_instance_id;
}CU_CONTENT_REF;

/*************************************************************************************
This structure should be used to define content data for linear CMDC VOD event, Link CMDC
content and CMDC SI event.
The order in which the fields will be considered for content identifier string creation is

                           content_id,content_instance_id,other_identifier

NOTE: other_identifier should hold the pointer to the proper other identifier(explained below)based
      on source and type. In case if some content doesn't have content identifier, it should be
      assigned as NULL.

      CMDC SI Content(Linear) => Other identifier should be of type CU_DVB_EVENT_REF.
      CMDC Link Content => Other identifier should be of type ULONG.

In case some field is not used, it should be assigned as NULL
**************************************************************************************/
typedef struct
{
    unsigned char *content_id;
    unsigned char *content_instance_id;
    void *other_identifier;
}CU_CONTENT_REFERENCE;

/*************************************************************************************
This structure should be used to define content data for Group Local content (DVR local).
The order in which the fields will be considered for content identifier string creation is

                           series_id,signup_id,program_id,group_id

In case some field is not used, it should be assigned as NULL
**************************************************************************************/
typedef struct
{
    unsigned long *series_id;
    unsigned long *signup_id;
    unsigned long *program_id;
    unsigned char *group_id;
}CU_GROUP_CONTENT_REF;

/*************************************************************************************
This structure should be used to define content data for any MRDVR content.
The order in which the fields will be considered for content identifier string creation is

                           udn,group_content_id,signup_id

NOTE: group_content_id should hold the pointer to the proper other identifier(explained below)based
      on source and type. In case if some content doesn't have group_content_id, it should be
      assigned as NULL.

      MRDVR Group Content => group_content_id should be of type ULONG.
      MRDVR PVR Content => group_content_id should be of type UBYTE string.

In case some field is not used, it should be assigned as NULL
**************************************************************************************/
typedef struct
{
    unsigned char *udn;
    void *group_content_id;
    unsigned long *signup_id;
}CU_MRDVR_CONTENT_REF;

/*************************************************************************************
This structure should be used to define content data for any Live Streaming content.
The order in which the fields will be considered for content identifier string creation is

                           udn,service reference

NOTE: group_content_id should hold the pointer to the proper other identifier(explained below)based
      on source and type. In case if some content doesn't have group_content_id, it should be
      assigned as NULL.

      MRDVR Group Content => group_content_id should be of type ULONG.
      MRDVR PVR Content => group_content_id should be of type UBYTE string.

In case some field is not used, it should be assigned as NULL
**************************************************************************************/
typedef struct
{
    unsigned char *udn;
    CU_SERVICE_REF *service_ref;
}CU_LS_CONTENT_REF;


/*************************************************************************************
This structure should be used to define content data for any Recorded Streaming content.
The order in which the fields will be considered for content identifier string creation is

                           udn,program_id

In case some field is not used, it should be assigned as NULL
**************************************************************************************/

typedef struct
{
    unsigned char *udn;
    unsigned long *program_id;
}CU_PS_CONTENT_REF;


/*************************************************************************************
This structure should be used to define content data for any PPS content.
The order in which the fields will be considered for content identifier string creation is

                           prog_id_ref, uri

prog_id_ref  should be of type unsigned long *, pointer to program id.
uri should be of type unsigned char, pointer to uri string.

In case some field is not used, it should be assigned as NULL
**************************************************************************************/
typedef struct
{
    unsigned long *prog_id_ref;
    unsigned char *uri;
} CU_PPS_CONTENT_REF;

/*Interface declarations*/
/****************************************************************************
 *
 *  Function Name : CU_CreateContentIdentifier
 *
 ******************************************************************************/
/*!
 *  \brief            Creates the content identifer string from the content data passed
 *                    in content_data.
 *
 *  NOTE: The utility will typecast content_data to utility defined structure
 *        defined above, based on source and type. It is up to the
 *        caller to use the proper utility structure and fill the content
 *        identifier data.
 *  ******************************VERY IMPORTANT*******************************
 *  The structures defined by content utility should be only used for the
 *  sole purpose of creating a content identifier string. This should be used
 *  only by clients using the content utility interface and should not be passed
 *  or used by the clients for any other purpose.
 *  ***************************************************************************
 *  \param[in]  source              - Source of the content.Has to be an enum
 *                                    defined under CU_SOURCE.
 *  \param[in]  type                - Type of the content. Has to be an enum
 *                                    defined under CU_TYPE.
 *  \param[in]  content_data        - Content Data from which the content
 *                                    identifier will be created.
 *  \param[out] content_identifier  - Buffer allocated by caller to store the
 *                                     content identifier string.
 *  \param[in]  buffer_length       - Length of the buffer passed
 *
 *  \return     OK                  - Content ID string created successfully.
 *              ILLEGAL_PARAMETER   - Content ID string creation error. This is
 *                                    to handle invalid parameters.
 *              ERROR               - Buffer passed is insufficient in length to create
 *                                    the content identifier string or any other
 *                                    error case.
 *
 *   Note: The min buffer length should be considered as the MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN
 *         defined as project configuration
 *
 ******************************************************************************/
STATUS CU_CreateContentIdentifier(_in_ CU_CONTENT_SOURCE source,_in_ CU_CONTENT_TYPE type,
                                  _in_ void *content_data,_out_ unsigned char *content_identifier,
                                  _in_ unsigned long buffer_length);

/*******************************************************************************
 *  Function Name : CU_ReleaseContentIdReference
 *  Description   : Used to release a reference of a content from the content identifier
 *
 *  Parameters    : [in] content_identifier => Content identifier string
 *                  [in] content_data_type => Type of reference to fetch
 *  Changes       :
 *  Returns       : OK => Content reference fetched successfully
 *                  ILLEGAL_PARAMETER => Illegal parameter passed
 *                  ERROR => Failed to get content reference
 ******************************************************************************/
#ifdef ENABLE_LP64_SUPPORT
STATUS CU_ReleaseContentIdReference(UBYTE *content_identifier,CU_RELEASE_CONTENT_REF_TYPE content_data_type);
#endif /* ENABLE_LP64_SUPPORT */


/****************************************************************************
 *
 *  Function Name : CU_GetContentType
 *
 ******************************************************************************/
/*!
 *  \brief                  Returns the type of the content based on the content
 *                          identifier string
 *  \param[in]   content_identifier - Content ID string obtained through
 *                                    CU_CreateContentIdentifier
 *  \param[out]  type               - Type of the content. This will be an enum
 *                                    defined under CU_TYPE.
 *  \return     OK                  - Content ID type returned successfully.
 *              ILLEGAL_PARAMETER   - This is to handle invalid parameters.
 *              ERROR               - Type of the content identifier is not
 *                                    recognized.
 *
 ******************************************************************************/
STATUS CU_GetContentType(_in_ unsigned char *content_identifier,_out_ CU_CONTENT_TYPE *type);

/****************************************************************************
 *
 *  Function Name : CU_GetContentSource
 *
 ******************************************************************************/
/*!
 *  \brief                  Returns the source of content based on the content
 *                          identifier string
 *  \param[in]   content_identifier - Content ID string obtained through
 *                                    CU_CreateContentIdentifier
 *  \param[out]  source             - SOURCE of the content. This will be an
 *                                    enum defined under CU_SOURCE.
 *  \return     OK                  - Content ID type returned successfully.
 *              ILLEGAL_PARAMETER   - This is to handle invalid parameters.
 *              ERROR               - SOURCE of the content identifier is not
 *                                    recognized.
 *
 ******************************************************************************/
STATUS CU_GetContentSource(_in_ unsigned char *content_identifier,_out_ CU_CONTENT_SOURCE *source);

/****************************************************************************
 *
 *  Function Name : CU_GetContentReference
 *
 ******************************************************************************/
/*!
 *  \brief           Returns the content data from the content identifier string
 *                   based on the source and type and content data required
 *
 *  NOTE: The utility will typecast content_data based on the following
 *  Following describes the mapping of the data structures to be used against the above enums to
 *  fetch data through CU_GetContentReference
 *
 *   Ref Type                            Data structure to be used to the fetch the content ref
 *    CU_GET_REF_TYPE_EVENT_REF          CU_DVB_EVENT_REF
 *    CU_GET_REF_TYPE_SERVICE_REF        CU_SERVICE_REF
 *    CU_GET_REF_TYPE_GROUP_ID           unsigned long
 *    CU_GET_REF_TYPE_PROGRAM_ID         unsigned long
 *    CU_GET_REF_TYPE_SERIES_ID          unsigend long
 *    CU_GET_REF_TYPE_PVR_ITEM_ID        unsigned long
 *    CU_GET_REF_TYPE_CONTENT_ID         unsigend char
 *    CU_GET_REF_TYPE_CONTENT_INST_ID    unsigned char
 *    CU_GET_REF_TYPE_UPID               unsigned long
 *    CU_GET_REF_TYPE_UDN                unsigned char
 *    CU_GET_REF_TYPE_OBJECT_ID          unsigned char
 *    CU_GET_REF_TYPE_SIGNUP_ID          unsigned long
 *    CU_GET_REF_TYPE_OTHER_IDENTIFIER     unsigned char
 *
 *   It is up to the caller to pass the proper data type allocating the required memory.
 *
 *  ******************************VERY IMPORTANT*******************************
 *  The caller has to fetch content data individually by passing the relevant
 *  type and content_data buffer/data structure. It is caller's responsibility
 *  to assign and free the memory for content_data field.
 *  ***************************************************************************
 *  \param[in] content_identifier  - Content identifier string obtained through
 *                                   CU_CreateContentIdentifier
 *  \param[in] content_data_type   - Data type of the content to be fetched from
 *                                   the content identifier string. It has to be
 *                                   an enum defined under CU_CONTENT_TYPE_GET
 *  \param[out]content_data        - The buffer/data structure to hold the
 *                                   content data.
 *  \param[in] buffer_length       - Length of the buffer passed. This will be used only in case of
 *                                   returning a string data, else ignored.
 *
 *  \return     OK                 - Content ID string created successfully.
 *              ILLEGAL_PARAMETER  - This is to handle invalid parameters.
 *              ERROR              - This will be returned in these cases
 *                                      Content identifier string is not recognized
 *                                      Invalid content data ref for the content id is requested.
 *                                      Buffer passed is insuficient to return the data
 ******************************************************************************/
STATUS CU_GetContentReference(_in_ unsigned char *content_identifier,
                              _in_ CU_GET_CONTENT_REF_TYPE content_data_type,
                              _out_ void *content_data,_in_ unsigned long buffer_length);

#endif
