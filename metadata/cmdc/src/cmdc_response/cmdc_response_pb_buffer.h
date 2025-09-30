
    /*
       Copyright (c) NDS Limited 2011

       P R O P R I E T A R Y & C O N F I D E N T I A L

       The copyright of this code and related documentation together with
       any other associated intellectual property rights are vested in
       NDS Limited and may not be used except in accordance with the terms
       of the licence that you have entered into with NDS Limited.
       Use of this material without an express licence from NDS Limited
       shall be an infringement of copyright and any other intellectual
       property rights that may be incorporated with this material.
     */

#ifndef _CMDC_RESPONSE_PB_BUFFER_H

#define _CMDC_RESPONSE_PB_BUFFER_H

    /* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
    extern "C" {
#endif


    /*!
     * @brief
     *  Initialize CMDC BUFFER RESPONSE Manager
     *  This will be called when the response module will be initailized to initialize the internal Data Structure
     *
     * @retval  CMDC_API_STATUS_OK   CMDC_Response_Buffer_Manager_Init() is successful
     * @retval  CMDC_API_STATUS_FAILED   CMDC_Response_Buffer_Manager_Init() failed
     */


    SYSTEM_STATUS CMDC_Response_Buffer_Manager_Init( void );

    /*!
     * @brief
     *  Terminate  CMDC BUFFER Manager
     *  This will be called when the response module will be terminated to Destroy  the internal Data Structure
     *
     * @retval  CMDC_API_STATUS_OK   CMDC_Response_Buffer_Manager_Term() is successful
     * @retval  CMDC_API_STATUS_FAILED   CMDC_Response_Buffer_Manager_Term() failed
     */

    SYSTEM_STATUS CMDC_Response_Buffer_Manager_Term( void );


    typedef enum
    {
        CMDC_STORAGE_TYPE_UNDEF,
        CMDC_STORAGE_TYPE_SYSTEM_STRING,
        CMDC_STORAGE_TYPE_SYSTEM_LOCATOR,
        CMDC_STORAGE_TYPE_OTHERS,
        CMDC_STORAGE_TYPE_LAST
    }CMDC_Response_Storage_Type_t;


    /*
     * structure for a buffer holding data. Typically for each response there would be (at least) one such
     * buffer for each "special" type and one for all others e.g. one buffer for SystemStrings, one for SystemLocators,
     * one for plain data types
     */

    typedef struct _CMDC_Response_Value
    {
        uint16_t        TotalElem;              /* @brief Total number of element of that type. NOT needed for CMDC_STORAGE_TYPE_OTHERS */
        uint16_t        TotalSize;              /*@brief Total size of the mem */
        uint16_t        pBuffRelativeIndex; /*@brief pBuffReleativeIndex - Relative index to the buffer.*/

        uint8_t         *pBuff;                 /*@brief Data buffer */
        struct _CMDC_Response_Value*  pNext;        /* @brief to make a linked list of these buffers */
    }CMDC_Response_Buffer_Manager_Value_t;

    /* list of buffers for a given type */

    typedef struct
    {
        CMDC_Response_Storage_Type_t        storageType;         /*@brief storage_type of the data - SYSTEMLOCATOR, SYSTEMSTRING ,DEFAULT(int, char*,double) */
        CMDC_Response_Buffer_Manager_Value_t    *pCurrentBuffer;    /*@brief  the buffer in which data is currently
                                          being filled. This would be the last node in
                                          the linked list. */
        CMDC_Response_Buffer_Manager_Value_t    *pBufferList;       /*@brief The value buffer for this type
                                more buffers may be needed - so a linked list; add a node
                                when needed. */
    }CMDC_Response_Buffer_Manager_Buffer_list_t;

    typedef struct _CMDC_Response_Buffer_Head
    {
        uint16_t            NumTypes;   /*@brief iNumTypeIndexInfo - number of buffer types. 3: System String, Sys Loc, Others */

        /*
         * Array of CMDC_Response_Buffer_Manager_Buffer_list_t elements.
         * Each element is the list of buffers for a given type (e.g. systemstring/systemlocator/others)
         */

        CMDC_Response_Buffer_Manager_Buffer_list_t  *pAllTypesBuffers;      /*@brief The list of value buffers */

        /*
         * Pointer referring to Next reference of _CMDC_Response_Buffer_Head.
         * ONLY for INTERNAL HANDLING.
         */

        struct _CMDC_Response_Buffer_Head *buffer_next;

    }CMDC_Response_Buffer_Manager_Head_t;



    typedef struct
    {
        CMDC_Response_Storage_Type_t eType;
        uint16_t                Size;
    }CMDC_Response_Buffer_Manager_Response_Size_t;

    /*!
     * @brief
    *   Create Response buffers . Each CMDC response will yield to one of this call.
 *
    * @param[in]
    *   iNumRespBufferSize - Total number of buff size.
 *  pRespBufferSize - Will give information for each type what is the size of buffer to allocate.
 * @param[out]
 * pRespBufMgrHead - response buffer head
     *
 * @retval CMDC_API_STATUS_OK                   if decoding of JSON object is success.
 * @retval CMDC_API_STATUS_MEMORY_UNAVAILABLE   if memory is unavailble in CMDC memory pool
     */
    SYSTEM_STATUS CMDC_Response_Buffer_Manager_Create_Response_Buffers(uint16_t iNumRespBufferSize,
                                                                       CMDC_Response_Buffer_Manager_Response_Size_t *pRespBufferSize,
                                                                       CMDC_Response_Buffer_Manager_Head_t **pRespBufMgrHead);

     /*!
      * @brief
     *   Destroy  Response buffers . Each CMDC response will yield to one of this call.
     * @param[in]
     *   pResponseBufferHead -The head handle of the response buffers.

     *
      *  This will be called when the response module will be terminated to Destroy  the internal Data Structure
      * @retval  CMDC_API_STATUS_OK   CMDC_Response_Buffer_Manager_Destroy_Response_Buffers() is successful
     * @retval  CMDC_API_STATUS_FAILED   CMDC_Response_Buffer_Manager_Destroy_Response_Buffers() failed
      */


     SYSTEM_STATUS CMDC_Response_Buffer_Manager_Destroy_Response_Buffers(CMDC_Response_Buffer_Manager_Head_t *pResponseBufferHead);


     /*!
       * @brief
      *  CMDC_Response_Buffer_Manager_Set_Property_In_Buffer . Is responsibe to store the value provided in the buffer and return the back the address..
      * @param[in]
      *   pBuffersHandle -The head handle of the response buffers.

      *       eType - The type of the buffer to be provided.
     *  pValueData   - The value of the dat to be stored in the buffer manager. This can be any data type value in the pointer
     *   iSize  - The size of the value to be copied in the buffer.
       *  This will be called when the response module will be terminated to Destroy  the internal Data Structure
       * @retval   Pointer to the buffer address contaning the value will be returned if CMDC_Response_Buffer_Manager_Set_Property_In_Buffer() is successful
      * @retval  NULL   CMDC_Response_Buffer_Manager_Set_Property_In_Buffer() failed
       */

     void * CMDC_Response_Buffer_Manager_Set_Property_In_Buffer(CMDC_Response_Buffer_Manager_Head_t *pBuffersHandle, CMDC_Response_Storage_Type_t Type, void * pValueData, uint16_t iSize );

#ifdef __cplusplus
    }
#endif


#endif /* _CMDC_RESP_BUFFER_H */



