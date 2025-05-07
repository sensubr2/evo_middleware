/*
 * time.h
 *
 * Struct and function declarations for dealing with time.
 */

#ifndef _MOCK_TEST_H_
#define _MOCK_TEST_H_

#define TEST_MALLOC(__size__)	malloc(__size__)
#define TEST_FREE(__ptr__)		free(__ptr__)
#if 0
#define MHC_LOG_FN_ENTRY(__X__)	printf("\n"__X__)
#define MHC_LOG_ERROR(__X__)	printf __X__
#define MHC_LOG_FN_EXITX(__X__) printf("\n Function Exit %s Stat[X%04X]",__FUNCTION__,__X__)
#define MHC_LOG_FN_EXITV()		printf("\n Function Exit %s",__FUNCTION__)
#define MHC_LOG_WARN(__X__)		printf __X__
#else
#define MHC_LOG_FN_ENTRY(__X__)
#define MHC_LOG_ERROR(__X__)
#define MHC_LOG_FN_EXITX(__X__)
#define MHC_LOG_FN_EXITV()
#define MHC_LOG_WARN(__X__)

#endif
#define SFM_API_MPEG_PRIVATE_SECTION_FILTER_LENGTH    (6U)           /*!< @brief The number of user defined filter bytes in a private section request. */

#define MOCK_MAX_NAMED_SUBCONTAINER			(20)

typedef uint32_t MHC_INT_STATUS;

typedef struct SFM_API_MPEG_PrivateSectionFilterTag
{
    uint32_t                tpid;                   /*!< @brief The transport packet id of the required sections. */
    SFM_API_MPEG_CONTROL    control;                /*!< @brief One or more of the SFM_API_MPEG_CONTROL or SFM_API_MPEG_COMMON_CONTROL flags. Note there must be one and only one priority flag, and one and only one acquisition flag. */
    uint32_t                timeout;                /*!< @brief The duration (in msec) the request should be on a filter. If a request has been on the filter for this amount of time, then the request is taken off the filter and a notification send to the client.*/
    uint32_t                usertag;                /*!< @brief An user defined identifier to be passed back in the listener. */
    uint8_t                 first_section_number;   /*!< @brief The first section number to be acquired if SFM_API_MPEG_AcquisitionType_SectionRange is set. */
    uint8_t                 last_section_number;    /*!< @brief The last section number to be acquired if SFM_API_MPEG_AcquisitionType_SectionRange is set. */
    uint8_t                 version_number;         /*!< @brief The version number. See SFM_API_MPEG_CONTROLVERSIONFILTER* for flags. */
    uint8_t                 table_id;               /*!< @brief The table id of the required sections - byte 0 of the section. */
    uint16_t                table_id_extension;     /*!< @brief The table id extension of the required section - bytes 3 & 4 of the section.*/
    uint8_t                 filter_bytes[SFM_API_MPEG_PRIVATE_SECTION_FILTER_LENGTH]; /*!< @brief An array of bytes that the section shall match when qualified with the mask flags. */
}SFM_API_MPEG_PrivateSectionFilter;

typedef struct _MHC_MOCK_NM_INFO_
{
    struct _MHC_MOCK_NM_INFO_ *     next;
    uint8_t *                       name;
    uint8_t *                       mime_type;
    uint16_t                        module_id;
    uint8_t                         version;
    uint32_t                        module_size;
    uint8_t                         compression;
    uint8_t                         module_mantissa;
    uint8_t                         module_exponent;
    uint8_t                         section_mantissa;
    uint8_t                         section_exponent;
    uint8_t                         fast_update_flag;
} MHC_MOCK_NM_INFO;

typedef void (*SFM_API_SESSION_STATE_LISTENER) (SFM_API_SESSION_HANDLE session_handle,
                                                SYSTEM_STATUS status);
#define MHC_INT_STATUS_OK ( SFM_API_STATUS_OK )
#define MHC_INT_STATUS_NOT_OK (2)
#endif /* _MOCK_TEST_H_ */

