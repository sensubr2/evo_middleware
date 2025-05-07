#ifdef __cplusplus

extern "C" {

#endif


#ifndef __MHC_MOCK_SECTION_H__
#define __MHC_MOCK_SECTION_H__

/*****************************************************************************
*                               Defines Area                             *
*****************************************************************************/
#define MHC_MOCK_SECTION_MAX_SECTION_DATA_SIZE           (2100)      /* Maximum buffer size */
#define MHC_MOCK_SECTION_MAX_SECTION_MIN_DATA_SIZE       (32)        /* Buffer size for minimum section data */


#define MHC_MOCK_SECTION_HEADER_LENGTH			( 12 )
#define MHC_MOCK_SECTION_CRC_LENGTH				( 4 )
#define MHC_MOCK_SECTION_APPLICATION_ID			( 0x01 )
#define MHC_MOCK_SECTION_TABLE_ID				( 0x9E )
#define MHC_MOCK_SECTION_BLOCK_SIZE_TO_READ		(4080)

/*****************************************************************************
*                               Enumaration Area                             *
*****************************************************************************/


/*****************************************************************************
*                               Structure Area                               *
*****************************************************************************/

typedef struct _MHC_MOCK_SECTION_INFO_
{
    uint16_t        section_length;
    uint16_t        module_id;
    uint16_t        application_id;
    uint8_t         version_number;
    uint32_t        section_number;
    uint32_t        last_section_number;
    uint8_t         section_data;
    uint8_t *       section_data_ptr;
} MHC_MOCK_SECTION_INFO;

/* MHC mock section type */
typedef enum mhc_mock_section_type
{
    MHC_MOCK_SECTION_TYPE_INITIAL,          /**< Initial value. */
    MHC_MOCK_SECTION_TYPE_ROOT,             /**< Root section buffer. */
    MHC_MOCK_SECTION_TYPE_AC,               /**< AC section buffer. */
    MHC_MOCK_SECTION_TYPE_AC_UPDATE,        /**< AC update section buffer. */
    MHC_MOCK_SECTION_TYPE_MODULE_SECTION,   /**< Module section buffer. */
    MHC_MOCK_SECTION_TYPE_MIN_SECTION,      /**< Module with minimum section data. */
    MHC_MOCK_SECTION_TYPE_LAST              /**< Last value. */
} MHC_MOCK_SECTION_TYPE;

/* Structure to store section data that will be sent through SFM user request callback */
typedef struct mhc_mock_section_data
{
    uint8_t     section_data[MHC_MOCK_SECTION_MAX_SECTION_DATA_SIZE];
    uint16_t    section_size;
} MHC_MOCK_SECTION_DATA;

/* Structure to store minimum section data for sending more than 256 sections */
typedef struct mhc_mock_min_section_data
{
    uint8_t     section_data[MHC_MOCK_SECTION_MAX_SECTION_MIN_DATA_SIZE];
    uint16_t    section_size;
} MHC_MOCK_MIN_SECTION_DATA;

/* Structure to store section lock status */
typedef struct
{
    MHC_MOCK_SECTION_DATA *p_section_data;
    bool                   locked;
} MHC_MOCK_SECTION_DATA_INFO;

/* Structure to store minimum section lock status */
typedef struct
{
    MHC_MOCK_MIN_SECTION_DATA   *p_section_data;
    bool                         locked;
} MHC_MOCK_MIN_SECTION_DATA_INFO;

/* Section to give the sfm */
typedef struct TEST_SECTION_NODE
{
 	struct TEST_SECTION_NODE *plink;
	uint8_t		*pui8SecBuffer;
	uint8_t 	unused_00;
	uint8_t		unused_01;
	uint8_t 	unused_02;
	uint8_t 	aquire_stat;
}t_TEST_SECTION_NODE;

typedef struct TEST_DB_FILE_INFO
{
	uint8_t		*pstFilePath;
    uint16_t    module_id;
    uint8_t     version_number;
    uint8_t     unused;
}TEST_DB_FILE_INFO;

/*****************************************************************************
*                               Extern variable                              *
*****************************************************************************/


/*****************************************************************************
*                               MACROS                                       *
*****************************************************************************/


/*****************************************************************************
*                               Function Prototypes                          *
*****************************************************************************/

/**
 * @brief Create section with given section information.
 *
 * @param[in]       mhc_info              Section information used for creating sections.
 * @param[out]      mhc_section           Output section buffer.
 * @param[in,out]   mhc_section_length    Input buffer - length & Output - section length.
 */
void MHC_MOCK_MHC_CreateSection(const MHC_MOCK_SECTION_INFO const *mhc_info,
                                uint8_t                           *mhc_section,
                                uint16_t                          *mhc_section_length );

/**
 * @brief Create section data containing NM sub-container.
 *
 * @param[in]   AC_Ver_Change_flag          Flag to indicate AC version change.
 * @param[in]   Mod_ID_Change_flag          Flag to indicate module ID version changes.
 * @param[in]   last_sec_num                Last section number.
 * @param[in]   p_app_block_size            Application block size.
 * @param[out]  p_section                   Section data buffer.
 * @param[in]   p_section_length            Length of section data.
 */
void MHC_MOCK_SECTION_CreateNMAppContainerSection(BOOLEAN   AC_Ver_Change_flag,
                                                  BOOLEAN   Mod_ID_Change_flag,
                                                  uint32_t  last_sec_num,
                                                  uint16_t  *p_app_block_size,
                                                  uint8_t   *p_section,
                                                  uint16_t  *p_section_length);

/**
 * @brief Create AC to specify modules with number of sections more than 256 sections.
 * @note  The function though it supports AC with customised last section number
 * it will always send AC with only one section. But in that section,
 * the last section number will be taken from this input.
 *
 * @param[out] p_ac_data    Create AC with module details.
 */
void MHC_MOCK_CreateAppContainerWithHugeModules(MHC_MOCK_SECTION_DATA *p_ac_data);

/**
 * @brief Create section data for given application, module information.
 *
 * @param[in]   application_id          Application id to be set for modules created.
 * @param[in]   module_id               Module id.
 * @param[in]   section_byte            Section data payload if @a p_section_data_ptr is NULL.
 * @param[in]   p_section_data_ptr      Section data payload if @a section_byte is invalid.
 * @param[in]   version_number          Version number with which module to be created.
 * @param[in]   last_section_number     Last section number.
 * @param[in]   section_block_size      Section payload size.
 * @param[in]   last_section_size       Last section size.
 * @param[in]   alternate_sections      Flag to generate sections alternated.
 * @param[in]   duplicate_sections      Flag to indicate duplicate sections to be inserted.
 * @param[in]   last_section_first      Flag to indicate last section should be at index 0.
 * @param[out]  p_mhc_section           Section data created.
 */
void MHC_MOCK_MODULE_CreateSectionData(uint16_t                 application_id,
                                       uint16_t                 module_id,
                                       uint8_t                  section_byte,
                                       uint8_t                 *p_section_data_ptr,
                                       uint8_t                  version_number,
                                       uint32_t                 last_section_number,
                                       uint16_t                 section_block_size,
                                       uint16_t                 last_section_size,
                                       bool                     alternate_sections,
                                       bool                     duplicate_sections,
                                       bool                     last_section_first,
                                       MHC_MOCK_SECTION_DATA    *p_mhc_section);

/**
 * @brief Create sections with module_id's in random for given application id.
 *
 * @param[in] application_id        Application id to be coded within module sections.
 * @param[in] section_byte          Section byte within each module section.
 * @param[in] version_number        Module version number.
 * @param[in] last_section_number   Last section number.
 * @param[in] section_block_size    Section payload size.
 * @param[in] last_section_size     Last section payload size.
 * @param[in] p_mhc_sections        Output section data.
 * @param[in] num_sections          Array size of @a p_mhc_sections.
 */
void MHC_MOCK_MODULE_CreateOpenFilterSections(uint16_t              application_id,
                                              uint8_t               section_byte,
                                              uint8_t               version_number,
                                              uint32_t              last_section_number,
                                              uint16_t              section_block_size,
                                              uint16_t              last_section_size,
                                              MHC_MOCK_SECTION_DATA *p_mhc_sections,
                                              uint16_t              num_sections);
/**
 * @brief Create sections with section count exceeding 256 sections.
 *
 * @param[in]   application_id        Application id for section created.
 * @param[in]   module_id             Module id for section created.
 * @param[in]   section_byte          User section byte.
 * @param[in]   p_section_data_ptr    Any section data.
 * @param[in]   version_number        Version number for sections created.
 * @param[in]   last_section_number   Last section number.
 * @param[in]   section_speed_in_ms   Section speed (not used).
 * @param[in]   section_block_size    Section block size.
 * @param[in]   last_section_size     Last section block size.
 * @param[in]   alternate_sections    Flag to indicate sections to be alternate.
 * @param[in]   duplicate_sections    Flag to indicate inclusion of duplicate sections.
 * @param[in]   last_section_first    Flag to indicate last section to be coded first.
 * @param[out]  p_mhc_section         Output section data.
 */
void MHC_MOCK_MODULE_CreateMaxSectionData(uint16_t                    application_id,
                                          uint16_t                    module_id,
                                          uint8_t                     section_byte,
                                          uint8_t                    *p_section_data_ptr,
                                          uint8_t                     version_number,
                                          uint32_t                    last_section_number,
                                          uint32_t                    section_speed_in_ms,
                                          uint16_t                    section_block_size,
                                          uint16_t                    last_section_size,
                                          bool                        alternate_sections,
                                          bool                        duplicate_sections,
                                          bool                        last_section_first,
                                          MHC_MOCK_MIN_SECTION_DATA   *p_mhc_section);

/**
 * @brief Get section buffer for given type. This will be used to store sections created
 *        for SFM mock.
 *
 * @param[in]  section_type      Section type requested.
 * @param[out] p_section_data    Section buffer.
 */
void MHC_MOCK_SECTION_GetSectionBuffer(MHC_MOCK_SECTION_TYPE     section_type,
                                       MHC_MOCK_SECTION_DATA    **p_section_data);

/**
 * @brief Get minimum section size buffer.
 *
 * @param[out] p_section_data   Out buffer pointer.
 */
void MHC_MOCK_SECTION_GetMinSectionBuffer(MHC_MOCK_MIN_SECTION_DATA    **p_section_data);

/**
 * @brief Release section buffer of given type.
 *
 * @param[in] section_type      Section type referred by @a p_section_data.
 * @param[in] p_section_data    Section data to be freed.
 */
void MHC_MOCK_SECTION_ReleaseBuffer(MHC_MOCK_SECTION_TYPE     section_type,
                                    MHC_MOCK_SECTION_DATA    *p_section_data);

/**
 * @brief Release minimum section buffer.
 *
 * @param[in] p_section_data    Section data to be released.
 */
void MHC_MOCK_SECTION_ReleaseMinBuffer(MHC_MOCK_MIN_SECTION_DATA    *p_section_data);


MHC_API_STATUS MHC_MOCK_SECTION_ConvertsDBToBlocks( uint8_t *pchFileName,
													uint8_t ***pacBlocks,
													uint16_t *ui16ParamLstBlkSze,
													uint16_t *ui16ParamNoOfBlck );

int_least32_t MHC_MOCK_SECTION_GetFileLength( FILE * ptrFile );


MHC_API_STATUS MHC_MOCK_SECTION_CreateSectionList(
									MHC_MOCK_NM_INFO *pstNMInfo,
									t_TEST_SECTION_NODE **pstParamSection_List,
									uint8_t ui8NoOfDBFiles);

MHC_API_STATUS MHC_MOCK_SECTION_InitializeSectionList ( void );

MHC_API_STATUS MHC_MOCK_SECTION_AddNewApplicationContainer ( uint8_t *pchFilePath );

uint8_t* MHC_MOCK_SECTION_GetSection ( uint16_t ui16ModuleID, uint8_t ui8VersNo );

#endif /* __MHC_MOCK_SECTION_H__ */

#ifdef __cplusplus

}

#endif

