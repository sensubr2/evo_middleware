/*******************************************************************************
*  Copyright (c) 2010  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the license that you have entered into with NDS Limited.
*  Use of this material without an express license from NDS Limited
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
********************************************************************************
*
*  Project Name                : BinXML
*  Task/Module Name            : BinXML Interface
*  File Name                   : binxml_api.h
*  Author                      : LokeshB
*  Originated                  : 06/07/2010
*
*  Description                 : This file lists the interfaces that are
*                                required to perform BinXML decode operations.
*
*******************************************************************************/

#ifndef __INC_API_BINXML__
#define __INC_API_BINXML__


#ifdef __cplusplus
extern  "C"
{
#endif

#include <stdint.h>

/*! @file binxml_api.h
 *  @brief  API header file for BinXML component.
 *
 * This file provides all the exposed data structures and interfaces from
 * BinXML to perform decode operations.
 */

/*******************************************************************************
                                 Defines Section.
*******************************************************************************/

/*!
 *  @brief - BINXML Component ID
 */
#if !defined (BINXML_COMP_ID)
#define BINXML_COMP_ID                      (0x00000052U)
            /*!< Defines the component ID for BINXML */
#endif

#if defined (SYSTEM_MAKE_COMPONENT_STATUS)

/*! @brief Macro to generate error status. */
#define \
    BINXML_MAKE_COMPONENT_STATUS(COMP_COMP_ID, COMP_IF_ID, SEVERITY, STATUS) \
        SYSTEM_MAKE_COMPONENT_STATUS(COMP_COMP_ID, COMP_IF_ID, SEVERITY, STATUS)

#else

/*! @brief Macro to generate error status. */
#define \
    BINXML_MAKE_COMPONENT_STATUS(COMP_COMP_ID, COMP_IF_ID, SEVERITY, STATUS) \
            ((uint32_t)(((COMP_COMP_ID & (uint32_t)0x3FF) << 22) \
            | ((SEVERITY & (uint32_t)0x3) << 16) \
            | (((uint32_t)COMP_IF_ID & (uint32_t)0xF) << 12) \
            | (((uint32_t)STATUS & (uint32_t)0xFFF))))

#endif /* SYSTEM_MAKE_COMPONENT_STATUS */

/*!
 *  @brief  Various interface ID's of BINXML.
 *          General Interface ID.
 */
#define BINXML_IF_ID_GENERAL           (0x00000001U)
/*!
 *  @brief  Init Interface ID.
 */
#define BINXML_IF_ID_INIT              (0x00000002U)


/*! @brief  Various severity level of BINXML.
 *
 * Defines the severity to default values if not provided by middleware
 * header file.
 */
/*! @ingroup severity_levels */
/*! @{ */

#if defined(SYSTEM_MAKE_COMPONENT_STATUS)
/*!  @brief  Severity level NONE */
#define BINXML_SEVERITY_NONE           (SEVERITY_NONE)
/*! @brief  Severity level WARNING */
#define BINXML_SEVERITY_WARNING        (SEVERITY_WARNING)
/*! @brief  Severity level SEVERE */
#define BINXML_SEVERITY_SEVERE         (SEVERITY_SEVERE)
/*! @brief  Severity level FATAL */
#define BINXML_SEVERITY_FATAL          (SEVERITY_FATAL)
#else
/*!  @brief  Severity level NONE */
#define BINXML_SEVERITY_NONE           (0x00000000U)
/*! @brief  Severity level WARNING */
#define BINXML_SEVERITY_WARNING        (0x00000001U)
/*! @brief  Severity level SEVERE */
#define BINXML_SEVERITY_SEVERE         (0x00000002U)
/*! @brief  Severity level FATAL */
#define BINXML_SEVERITY_FATAL          (0x00000003U)
#endif

/*! @{ */

/*!
 *  @brief  Return status of the BINXML requests.to the Middleware.
 *          Also with respect to callback functions,
 *          Return status from the client callback to decoder. To instruct the
 *          decoder once the desired result element is decoded, please stop the
 *          further decode operation or skip the current element.
 */
typedef uint32_t BINXML_API_STATUS;

/*!
 *  @brief  Requested operation was successful.
 *          Except this value, all the other return values are warning
 *          or error.
 *          W.R.T Callback Functions informing decoder.
 *          Return #BINXML_API_STATUS_OK to inform decoder to
 *          continue decoding.
 */
#define BINXML_API_STATUS_OK \
         (BINXML_MAKE_COMPONENT_STATUS(BINXML_COMP_ID, BINXML_IF_ID_GENERAL, \
            BINXML_SEVERITY_NONE,  0x00000000))

/*!
 *  @brief  There was an unknown error occurred while executing the request.
 */
#define BINXML_API_STATUS_NOT_OK \
         (BINXML_MAKE_COMPONENT_STATUS(BINXML_COMP_ID, BINXML_IF_ID_GENERAL, \
            BINXML_SEVERITY_SEVERE, 0x00000001))

/*! @brief  Return #BINXML_API_STATUS_SKIP_ELEMENT to skip the current
 *          element that is of COMPLEX_TYPE inside XML schema.
 *          @note: As of now there is no functionality for this status - TBD.
 */
#define BINXML_API_STATUS_SKIP_ELEMENT \
        (BINXML_MAKE_COMPONENT_STATUS(BINXML_COMP_ID, BINXML_IF_ID_GENERAL, \
            BINXML_SEVERITY_SEVERE, 0x00000002))

/*! @brief  Return #BINXML_API_STATUS_STOP_DECODE status to inform decoder
 *          to stop the ongoing decoding.
 */
#define BINXML_API_STATUS_STOP_DECODE \
        (BINXML_MAKE_COMPONENT_STATUS(BINXML_COMP_ID, BINXML_IF_ID_GENERAL, \
            BINXML_SEVERITY_SEVERE, 0x00000003))

/*!
 *  @brief  Maximum element name length - Assumption.
 */
#define BINXML_MAX_NAME_LENGTH          (64)

/*!
 *  @brief  Maximum string length - from capability of BinXML callbacks()
 */
#define BINXML_MAX_STRING_LENGTH          (128)

/*******************************************************************************
                               Enumerations Section.
*******************************************************************************/
/*! @ingroup apibinxml_enumerations
 * @{
 */

/*!
 *  @brief  Enumeration defining various native types that are supported in
 *          the XML tags.
 */
typedef enum BINXML_API_NATIVE_TYPE
{
    BINXML_API_NATIVE_TYPE_UNDEF,
        /*!< Enumeration Start Field to validate input */
    BINXML_API_NATIVE_TYPE_INT32,
        /*!< signed integer(32 bits) */
    BINXML_API_NATIVE_TYPE_UINT32,
        /*!< unsigned integer(32 bits) */
    BINXML_API_NATIVE_TYPE_FLOAT,
        /*!< float(32 bits)*/
    BINXML_API_NATIVE_TYPE_DOUBLE,
        /*!< double(64 bits)*/
    BINXML_API_NATIVE_TYPE_STRING_UTF8,
        /*!< zero-terminated UTF-8 encoded string */
    BINXML_API_NATIVE_TYPE_BINARY_WITH_LENGTH,
        /*!< non-supported */
    BINXML_API_NATIVE_TYPE_BOOLEAN,
        /*!< boolean(0 or 1)(32 bits) */
    BINXML_API_NATIVE_TYPE_QNAME,
        /*!< qualified name, for example : "mpeg7:AudioLLDScalarType" */
    BINXML_API_NATIVE_TYPE_LASTVALUE
        /*!< Enumeration End Field to validate input */
}BINXML_API_NATIVE_TYPE;

/*!
 *  @brief  Enumeration defining various decoding output types.
 */
typedef enum BINXML_API_OUTPUT_TYPE_ELEMENT
{
    BINXML_API_OUTPUT_TYPE_ELEMENT_UNDEF,
            /*!< Enumeration Start Field to validate input */

    BINXML_API_OUTPUT_TYPE_ELEMENT_START_ELEMENT,
            /*!< Enumeration Field indicating an element decode started,
                 use output structure #BINXML_API_DECODER_ELEMENT */

    BINXML_API_OUTPUT_TYPE_ELEMENT_END_ELEMENT,
            /*!< Enumeration Field indicating an element decode ended,
                 use output structure #BINXML_API_DECODER_ELEMENT */

    BINXML_API_OUTPUT_TYPE_ELEMENT_DECODED_RESULT,
            /*!< Enumeration Field indicating an element decode value retrieved,
                 use output structure #BINXML_API_DECODER_RESULT_ELEMENT */

    BINXML_API_OUTPUT_TYPE_ELEMENT_LASTVALUE
            /*!< Enumeration End Field to validate input */
}BINXML_API_OUTPUT_TYPE_ELEMENT;

/*! @} */

/*******************************************************************************
                                 Typedefs Section.
*******************************************************************************/
/*!
 *  @brief  BinXML Handle
 *
 *  Decoder Handle to perform BinXML decoder operations.
 */
typedef uint32_t BINXML_API_DECODER_HANDLE;

/*! @} */

/*******************************************************************************
                              Data Structures Section.
*******************************************************************************/
/*! @ingroup apibinxml_structs
 * @{
 */

/*!
 *  @brief  Structure defining a result element from decoder.
 */
typedef struct BINXML_API_DECODER_RESULT_ELEMENT
{
    BINXML_API_NATIVE_TYPE native_type;
                    /*!< native type of the tag */
    uint8_t parent_element_name[BINXML_MAX_NAME_LENGTH];
                    /*!< name of the parent element an attribute belongs to. */
    uint8_t tag_name[BINXML_MAX_STRING_LENGTH];
                    /*!< name of the tag. (ex: attribute name, element name */
    int32_t tag_offset;
                    /*!< offset of the tag within the BinXML fragment, this can
                         be used to avoid strcmp everytime with tag_name */
    union
    {
        uint8_t *string_value;
                  /*!< value of the tag if native type is STRING,BINARY,QNAME */
        int32_t int_value;
                  /*!< value of the tag if native type is INT,UINT,BOOLEAN */
    }tag_value;
                    /*!< value of the tag. */
}BINXML_API_DECODER_RESULT_ELEMENT;

/*!
 *  @brief  Structure defining an element name that is decoded from decoder.
 */
typedef struct BINXML_API_DECODER_ELEMENT
{
    uint8_t element_name[BINXML_MAX_STRING_LENGTH];
                    /*! name of the element, null terminated */

    int32_t element_offset;
                    /*!< offset of the element within the BinXML fragment, this can
                         be used to avoid strcmp everytime with tag_name */
}BINXML_API_DECODER_ELEMENT;

/*!
 *  @brief  Output structure from the decoder that contains individual tags
 *          and its values.
 */
typedef struct BINXML_API_DECODER_OUTPUT
{
    BINXML_API_OUTPUT_TYPE_ELEMENT          output_type;
                    /*!< type of the output that is returned to client,
                         @see BINXML_API_OUTPUT_TYPE_ELEMENT */

    int32_t reserved;
                    /*!< reserved for future use */

    union
    {
        BINXML_API_DECODER_ELEMENT          *element_name;
                    /*!< name of any element, even those elements that doesn't
                         contain attributes or values, ex: complex type name,
                         to be used when output type is
                         #BINXML_API_OUTPUT_TYPE_ELEMENT_START_ELEMENT,
                         #BINXML_API_OUTPUT_TYPE_ELEMENT_END_ELEMENT */

        BINXML_API_DECODER_RESULT_ELEMENT   *decoded_element;
                    /*!< output of the decoder containing one element,
                         to be used when output type is
                         #BINXML_API_OUTPUT_TYPE_ELEMENT_DECODED_RESULT */
    }output_element;
                    /*!< output element from the decoder */
}BINXML_API_DECODER_OUTPUT;

/*! @} */

/*******************************************************************************
                              Function prototypes.
*******************************************************************************/
/*! @ingroup apibinxml_functions
 * @{
 */

/*******************************************************************************
 *  Function Name : BINXML_API_DECODE_CALLBACK
 ******************************************************************************/
/*!
 *  @brief         callback function to get the decoded contents
 *
 * @param[out]     decoder_handler    - Handler of the decoder.
 *
 * @param[out]     usr_cookie         - input argument given in the caller
 *                                      function is returned in the callback.
 *
 * @param[out]     result             - output of the decoder that contains
 *                                      individual tags & its values.
 */
typedef BINXML_API_STATUS (*BINXML_API_DECODE_CALLBACK) (
                                BINXML_API_DECODER_HANDLE   *decoder_handler,
                                void                        *usr_cookie,
                                BINXML_API_DECODER_OUTPUT   *result);

/*******************************************************************************
 *  Function Name : BINXML_API_InitDecoder
 ******************************************************************************/
/*!
 * @brief           This interface is used to initialise the BinXML decoder to
 *                  perform decode operations.
 *                  Different schemas can be initialised, it's the client's
 *                  responsibility to use the proper decoder_handler to perform
 *                  decode operations on respective schemas.
 *
 * @param[in]       precompiled_schema  - precompiled schema that is generated
 *                                        from the encoder.
 *
 * @param[in]       decoder_init        - decoder init file that is generated
 *                                        from the encoder.
 *
 * @param[out]      decoder_handler     - output handler of the decoder that
 *                                        should be used to perform decode
 *                                        operations on the encoded strings.
 *
 * @return          Returns the status of the request as #BINXML_API_STATUS.
 *                  Possible values are
 *                      #BINXML_API_STATUS_OK - Executed successfully.
 *                      #BINXML_API_STATUS_NOT_OK - Unknown error occured.
 *
 * @pre             precompiled_schema & decoder_init files should be present
 *                  before initialising decoder.
 *
 * @post            decoder_handler shall be NULL if an error occured while
 *                  initialising. #BINXML_API_InitDecoder shall be called only
 *                  once per schema.
 *
 ******************************************************************************/
BINXML_API_STATUS BINXML_API_InitDecoder(
                            char                        *precompiled_schema,
                            char                        *decoder_init,
                            BINXML_API_DECODER_HANDLE   **decoder_handler);

/*******************************************************************************
 *  Function Name : BINXML_API_DestroyDecoder
 ******************************************************************************/
/*!
 * @brief           This interface is used to release the BinXML decoder.
 *
 * @param[in]       decoder_handler    - Handler of the decoder that is obtained
 *                                       from #BINXML_API_InitDecoder.
 *
 * @return          Returns the status of the request as #BINXML_API_STATUS.
 *                  Possible values are
 *                      #BINXML_API_STATUS_OK - Executed successfully.
 *                      #BINXML_API_STATUS_NOT_OK - Unknown error occured.
 *
 * @pre             Decoder should be initialised & ready.
 *
 * @post            #BINXML_API_STATUS_OK shall be returned if decoder is
 *                  released successfully.
 *
 ******************************************************************************/
BINXML_API_STATUS BINXML_API_DestroyDecoder(
                            BINXML_API_DECODER_HANDLE   *decoder_handler);

/*******************************************************************************
 *  Function Name : BINXML_API_Decode
 ****************************************************************************/
/*!
 * @brief           This interface is used to decode the encoded BinXML string.
 *                  Destroy shall be done only if new version of schema
 *                  available.
 *
 * @param[in]       decoder_handler   - Handler of the decoder that is obtained
 *                                      from #BINXML_API_InitDecoder.
 *
 * @param[in]       encoded_string    - encoded string that needs to be passed
 *                                      to the decoder to decode the contents.
 *
 * @param[in]       usr_cookie        - input argument that will be returned in
 *                                      the callback, that can be later utilised
 *                                      inside the callback to fill the elements
 *                                      or keep track of result count, etc.
 *
 * @param[out]      decoder_callback  - Output function that will be called as
 *                                      and when the result is obtained.
 *
 * @return          Returns the status of the request as #BINXML_API_STATUS.
 *                  Possible values are
 *                      #BINXML_API_STATUS_OK - Executed successfully.
 *                      #BINXML_API_STATUS_NOT_OK - Unknown error occured.
 *
 *
 * @pre             Decoder should be initialised & ready.
 *
 * @post            Valid output shall be returned if encoded string is not
 *                  corrupted.
 *
 ******************************************************************************/
BINXML_API_STATUS BINXML_API_Decode(
                            BINXML_API_DECODER_HANDLE   *decoder_handler,
                            char                        *encoded_string,
                            void                        *usr_cookie,
                            BINXML_API_DECODE_CALLBACK  decoder_callback);

/*******************************************************************************
 *  Function Name : BINXML_API_Initialise
 ******************************************************************************/
/*!
 * @brief           This interface is used to initialise the resources for
 *                  BinXML.
 *
 * @return          Returns the status of the request as #BINXML_API_STATUS.
 *                  Possible values are
 *                      #BINXML_API_STATUS_OK - Executed successfully.
 *                      #BINXML_API_STATUS_NOT_OK - Unknown error occured.
 *
 * @pre             Decoder shall not be initialised before initialising BINXML.
 *
 * @post            This interface should be called only once for BinXML.
 *
 ******************************************************************************/
BINXML_API_STATUS BINXML_API_Initialise(void);


/*******************************************************************************
 *  Function Name : BINXML_API_Terminate
 ******************************************************************************/
/*!
 * @brief           This interface is used to terminate the resources that
 *                  are used by BinXML.
 *
 * @return          Returns the status of the request as #BINXML_API_STATUS.
 *                  Possible values are
 *                      #BINXML_API_STATUS_OK - Executed successfully.
 *                      #BINXML_API_STATUS_NOT_OK - Unknown error occured.
 *
 * @pre             Decoder shall be initialised before terminating BINXML.
 *
 * @post            This interface should be called only once for BinXML.
 *
 ******************************************************************************/
BINXML_API_STATUS BINXML_API_Terminate(void);

/*! @} */

#ifdef __cplusplus
};
#endif

#endif /* __INC_API_BINXML__ */

