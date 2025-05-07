
/* ANSI includes */
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>

/* system includes */
#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemtime.h"
#include "systemalarm.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemutil_ctx.h"
#include "systemutil_common.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "storage_LongLong.h"
#include "memman_api.h"
#include "memman.h"
#include "ucos.h"

/* MHC includes */
#include "apimhc.h"
#include "mhc_port.h"
#include "mhc_internal.h"
#include "mhc_utils.h"
#include "mcm_common.h"
#include "system_common.h"
#include "sfm_api.h"
#include "sfm_api_session.h"
#include "sfm_api_mpeg.h"
#include "mock_test.h"
#include "mhc_mock_section.h"
#include "test_main.h"

#define LIVE_DB_FILE

/********************************Macros*******************************************/

#define MOCK_SECTION_FILE_PATH_LENGTH	1024
#define MOCK_SECTION_FILE_ROOT_PATH		".//test//src//db_files//"

/********************************Global variables*******************************************/

extern MHC_MOCK_NM_INFO	gNamedSubConInfo[ MOCK_MAX_NAMED_SUBCONTAINER ];
static uint16_t	gui16NoOfSubContainer;

static t_TEST_SECTION_NODE	*pgstSection_List	= NULL;

static uint8_t *pcFileName = "mhc_mock_section.c";

static OS_EVENT	*pstSectionSem;

static uint8_t  is_avoid_section = false;

static uint8_t	acRootPath[ MOCK_SECTION_FILE_PATH_LENGTH ];

/********************************Function header*******************************************/

void * MHC_MOCK_MODULE_GetNMAppContainerEx( uint16_t *pui16SecLen,
											MHC_MOCK_NM_INFO *pNMInfo );

static void MHC_MOCK_MHC_CreateNMAppContainer (
							                    MHC_MOCK_NM_INFO *  nm_info,
							                    uint8_t *           app_container,
							                    uint16_t *          app_container_length );

static t_TEST_SECTION_NODE* MOCK_SECTION_ADD_Node( t_TEST_SECTION_NODE **pHead,
											t_TEST_SECTION_NODE *pNodeToAdd );


static void MHC_MOCK_SECTION_PrintSectionHeaderInfo( t_TEST_SECTION_NODE *pstSecNode );


static MHC_API_STATUS MHC_MOCK_SECTION_FreeBlocks( uint8_t ***pacBlocks,
											uint16_t ui16ParamNoOfBlck );

static MHC_API_STATUS MHC_MOCK_SECTION_FreeNamedSC( MHC_MOCK_NM_INFO	*pNamedSubConInfo,
													uint16_t ui16NoOfNamedSC );

static void MOCK_SECTION_Free_Node( t_TEST_SECTION_NODE **pHead );

static MHC_API_STATUS MHC_MOCK_SECTION_AddSection ( uint8_t *pacAppContinerPath );

void MHC_MOCK_SECTION_SetSectionFilterStat( uint8_t ui8FilterStat );

/*****************************************************************************
 *  Function Name : MHC_MOCK_MHC_CreateSection
 ****************************************************************************/
 /*!
 *  \brief			This API will create MHC section data.
 *
 *  \param[in]		mhc_info - MHC section data header details
 *					mhc_section - Data byte of the MHC section
 *  \return			None
 *
 *  \pre			None
 *
 *  \post			Return the section ptr and section length.
 *
 *****************************************************************************/

void MHC_MOCK_MHC_CreateSection (
			                    const MHC_MOCK_SECTION_INFO const * mhc_info,
			                    uint8_t *               mhc_section,
			                    uint16_t *              mhc_section_length )
{
    uint8_t *       mhc = mhc_section;
    uint16_t        i = 0;
    uint16_t temp_section_length = 0;
    uint32_t temp_section_number = 0;

    (*mhc_section_length) = 0;

    /* Set the table ID */
    *mhc = 0x9E;
    mhc++;

    /* SSI, Reserved & section length */
    temp_section_length = (mhc_info->section_length + 13) & 0xFFF;
    *mhc = (0x0F << 4) | (temp_section_length >> 8);
    mhc++;
    *mhc = temp_section_length & 0xFF;
    mhc++;

    /* Module id */
    *mhc = mhc_info->module_id >> 8;
    mhc++;
    *mhc = mhc_info->module_id & 0xFF;
    mhc++;
    (*mhc_section_length) += 2;

    /* version number & CNI */
    *mhc = (0x03 << 6) | ((mhc_info->version_number & 0x1F) << 1) | 0x01;
    mhc++;
    (*mhc_section_length)++;

    /* section number */
    temp_section_number = mhc_info->section_number & 0xFFFFFF;
    *mhc = temp_section_number & 0xFF;
    mhc++;
    (*mhc_section_length)++;

    /* last section number */
    if ( 0xFF < mhc_info->last_section_number)
    {
        *mhc = 0xFF;
    }
    else
    {
        *mhc = mhc_info->last_section_number;
    }

    mhc++;
    (*mhc_section_length)++;

    /* application ID */
    *mhc = mhc_info->application_id;
    mhc++;
    (*mhc_section_length)++;

    /* reserved */
    *mhc = 0xFF;
    mhc++;
    (*mhc_section_length)++;

    /* section extension */
    *mhc = ((mhc_info->section_number >> 16) & 0xFF);
    mhc++;
    *mhc = ((mhc_info->section_number >> 8) & 0xFF);
    mhc++;
    (*mhc_section_length) += 2;

    /* add section data */
    for (i = 0; i < temp_section_length - 13; i++)
    {
        if (mhc_info->section_data_ptr == NULL)
        {
            *mhc = mhc_info->section_data;
            mhc++;
            (*mhc_section_length)++;
        }
        else
        {
            *mhc = mhc_info->section_data_ptr[i];
            mhc++;
            (*mhc_section_length)++;
        }
    }

    /* Update CRC field, not worried about CRC as this is ignore by evolution.
     * Check done only in driver.
     */
    *mhc = 0xDE;
    mhc++;
    *mhc = 0xAD;
    mhc++;
    *mhc = 0xBE;
    mhc++;
    *mhc = 0xEF;
    mhc++;
    (*mhc_section_length) += 4;
}

/*****************************************************************************
 *  Function Name : MHC_MOCK_MODULE_GetNMAppContainerEx
 ****************************************************************************/
 /*!
 *  \brief			This API will create MHC Application container in MHC section format.
 *					Filling the application container modules information.
 *					Getting the section for application container.
 *
 *  \param[in]		None
 *  \return			Return the Application container in MHC section format.
 *
 *  \pre			None
 *
 *  \post			Return the Application container section ptr and section length.
 *
 *****************************************************************************/

void * MHC_MOCK_MODULE_GetNMAppContainerEx( uint16_t *pui16SecLen, MHC_MOCK_NM_INFO *pNMInfo )
{
    MHC_MOCK_SECTION_INFO   section_info = {0};
    uint8_t                 app_container[4096];
    uint16_t                app_container_length = 0;
    void *                  mhc_section;
    USHORT                  mhc_section_length;
	static	uint8_t			ui8SecVersion;
	*pui16SecLen = 0;

    MHC_MOCK_MHC_CreateNMAppContainer(	pNMInfo,
						        		&app_container[0],
						        		&app_container_length );

	ui8SecVersion++;

	if ( ui8SecVersion > 31 )
	{
		ui8SecVersion = 0;
	}

	section_info.application_id			= MHC_MOCK_SECTION_APPLICATION_ID;
	section_info.section_number 		= 0;
	section_info.last_section_number 	= 0;
	section_info.module_id 				= 0;
	section_info.section_length			= app_container_length;
	section_info.version_number 		= ui8SecVersion;
    section_info.section_data_ptr		= &app_container[0];

	mhc_section	= TEST_MALLOC( app_container_length + \
								MHC_MOCK_SECTION_HEADER_LENGTH + \
								MHC_MOCK_SECTION_CRC_LENGTH );

	TEST_ASSERT_NOT_EQUAL(mhc_section ,NULL );

	MHC_MOCK_MHC_CreateSection ( &section_info, mhc_section, &mhc_section_length );

	*pui16SecLen = mhc_section_length;

	return ( mhc_section );
}

/*****************************************************************************
 *  Function Name : MHC_MOCK_MODULE_GetNMAppContainerEx
 ****************************************************************************/
 /*!
 *  \brief			Create the application container by using MHC container syntax.
 *					1. Creating the named sub-container
 *					2. Creating the binary repository for that named sub-container.
 *
 *  \param[in]		nm_info - Named sub-container info.
 *  \return			None
 *
 *  \pre			None
 *
 *  \post			Create the application container.
 *
 *****************************************************************************/

void MHC_MOCK_MHC_CreateNMAppContainer (
                    MHC_MOCK_NM_INFO *  nm_info,
                    uint8_t *           app_container,
                    uint16_t *          app_container_length )
{
    uint8_t *           nmac = app_container;
    uint16_t            i = 0;
    MHC_MOCK_NM_INFO *  nmac_loop;
    uint8_t             mod_count = 0,
						noofsc;
    uint16_t            br_length = 0;
    uint32_t            mod_nm_offset[50] = {0U};
    uint32_t            mod_mt_offset[50] = {0U};
    uint32_t            total_nmsc_length = 0;

    (*app_container_length) = 0;

    /* Count the number of applications, lengths of app list and binary repository */
    nmac_loop = nm_info;
    while (nmac_loop)
    {
        mod_nm_offset[mod_count] = br_length;
        br_length += (strlen(nmac_loop->name) + 1);

        mod_mt_offset[mod_count] = br_length;
        br_length += (strlen(nmac_loop->mime_type) + 1);

        mod_count++;
        total_nmsc_length += 14;
        nmac_loop = nmac_loop->next;
    }
    total_nmsc_length += 3;

    /* Start container building, first is container_syntex */
    *nmac = 0x00;
    nmac++;
    (*app_container_length)++;

    /* number of sub containers */
	noofsc = 0x02;
    *nmac = noofsc;
    nmac++;
    (*app_container_length)++;

    /* Add NM list sc */
    *nmac = 0x04;
    nmac++;
    (*app_container_length)++;

    *nmac = 0x00;
    nmac++;
    *nmac = 0x01;
    nmac++;
    (*app_container_length) += 2;

    *nmac = ((2/*container syntax, no., sc*/ + (7/*sc bytes*/ * noofsc/*no., of sc*/)) >> 8);
    nmac++;
    *nmac = ((2/*container syntax, no., sc*/ + (7/*sc bytes*/ * noofsc/*no., of sc*/)) & 0xFF);
    nmac++;
    (*app_container_length) += 2;

    *nmac = (total_nmsc_length >> 8) & 0xFF;
    nmac++;
    *nmac = (total_nmsc_length & 0xFF);
    nmac++;
    (*app_container_length) += 2;

    /* Add binary repository sc */
    *nmac = 0x0B;
    nmac++;
    (*app_container_length)++;

    *nmac = 0x00;
    nmac++;
    *nmac = 0x02;
    nmac++;
    (*app_container_length) += 2;

    *nmac = ( ((2/*container syntax, no., sc*/ + (7/*sc bytes*/ * noofsc/*no., of sc*/)) + total_nmsc_length) >> 8);
    nmac++;
    *nmac = ( ((2/*container syntax, no., sc*/ + (7/*sc bytes*/ * noofsc/*no., of sc*/)) + total_nmsc_length) & 0xFF);
    nmac++;
    (*app_container_length) += 2;

    *nmac = (br_length >> 8);
    nmac++;
    *nmac = (br_length & 0xFF);
    nmac++;
    (*app_container_length) += 2;

#if 0
    /* ULive00877273 */
    /* Add uncompressed sc */
    *nmac = 0x0E;
    nmac++;
    (*app_container_length)++;

    *nmac = 0x00;
    nmac++;
    *nmac = 0x03;
    nmac++;
    (*app_container_length) += 2;

    *nmac = ( ((2/*container syntax, no., sc*/ + (7/*sc bytes*/ * noofsc/*no., of sc*/)) + total_nmsc_length + br_length) >> 8);
    nmac++;
    *nmac = ( ((2/*container syntax, no., sc*/ + (7/*sc bytes*/ * noofsc/*no., of sc*/)) + total_nmsc_length + br_length) & 0xFF);
    nmac++;
    (*app_container_length) += 2;

    *nmac = (9 >> 8);
    nmac++;
    *nmac = (9 & 0xFF);
    nmac++;
    (*app_container_length) += 2;
#endif

    /* Container body */

    /* Start container building, first is receiver_bitmask_length & reserved */
    *nmac = 0x00 | 0x3F;
    nmac++;
    (*app_container_length)++;

    /* num_records */
    *nmac = ((mod_count >> 8) & 0xFF);
    nmac++;
    *nmac = (mod_count & 0xFF);
    nmac++;
    (*app_container_length) += 2;

    mod_count = 0;
    nmac_loop = nm_info;
    while (nmac_loop)
    {
        *nmac = ((mod_nm_offset[mod_count] >> 8) & 0xFF);
        nmac++;
        *nmac = (mod_nm_offset[mod_count] & 0xFF);
        nmac++;
        (*app_container_length) += 2;

        *nmac = ((mod_mt_offset[mod_count] >> 8) & 0xFF);
        nmac++;
        *nmac = (mod_mt_offset[mod_count] & 0xFF);
        nmac++;
        (*app_container_length) += 2;

        *nmac = ((nmac_loop->module_id >> 8) & 0xFF);
        nmac++;
        *nmac = (nmac_loop->module_id & 0xFF);
        nmac++;
        (*app_container_length) += 2;

        *nmac = nmac_loop->version;
        nmac++;
        (*app_container_length)++;

        *nmac = ((nmac_loop->module_size >> 28) & 0x0F);
        nmac++;
        *nmac = ((nmac_loop->module_size >> 20) & 0xFF);
        nmac++;
        *nmac = ((nmac_loop->module_size >> 12) & 0xFF);
        nmac++;
        *nmac = ((nmac_loop->module_size >> 4) & 0xFF);
        nmac++;

        /*
         * LSB bit0 - module compressed flag
         * LSB bit1 - fast acquisition_flag
         * LSB bit2~3 - reserved wit value zero
         */
        *nmac = ((nmac_loop->module_size & 0x0F) << 4) | ((nmac_loop->fast_update_flag & 0x01) << 1) | (nmac_loop->compression & 0x01);
        nmac++;
        (*app_container_length) += 5;

        *nmac = ((nmac_loop->module_mantissa & 0x0F) << 4) | (nmac_loop->module_exponent & 0x0F);
        nmac++;
        (*app_container_length)++;

        *nmac = ((nmac_loop->section_mantissa & 0x0F) << 4) | (nmac_loop->section_exponent & 0x0F);
        nmac++;
        (*app_container_length)++;

        mod_count++;
        nmac_loop = nmac_loop->next;
    }

    /* Store br sc */
    nmac_loop = nm_info;
    while (nmac_loop)
    {
        for (i = 0; i < strlen(nmac_loop->name); i++)
        {
            *nmac = nmac_loop->name[i];
            nmac++;
            (*app_container_length)++;
        }
        *nmac = 0x00;
        nmac++;
        (*app_container_length)++;

        for (i = 0; i < strlen(nmac_loop->mime_type); i++)
        {
            *nmac = nmac_loop->mime_type[i];
            nmac++;
            (*app_container_length)++;
        }
        *nmac = 0x00;
        nmac++;
        (*app_container_length)++;

        nmac_loop = nmac_loop->next;
    }
#if 0
/* ULive00877273 */
/* Store uncompressed sc */
/*
compressed_modules_sc() {
    num_records                         -> 1            (16 bits)
    for (i=0; i<num_records; i++) {
        module_id                       -> 13           (16 bits)
        module_compression              -> 1            (4 bits)
        uncompressed_size               -> 0xC4F108AE8  (36 bits)
    }
}
*/
    *nmac = (0x1 >> 8) & 0xFF;
    nmac++;
    *nmac = 0x1 & 0xFF;
    nmac++;
    *nmac = (13 >> 8) & 0xFF;
    nmac++;
    *nmac = (13 & 0xFF) & 0xFF;
    nmac++;
    *nmac = (((0x1 << 4) & 0xF0) | (0xC & 0x0F));
    nmac++;
    *nmac = 0x4F;
    nmac++;
    *nmac = 0x10;
    nmac++;
    *nmac = 0x8A;
    nmac++;
    *nmac = 0xE8;
    nmac++;
    (*app_container_length) += 9;
#endif
}

/*****************************************************************************
 *  Function Name : MHC_MOCK_SECTION_CreateSectionList
 ****************************************************************************/
 /*!
 *  \brief			This API will create the queue to maintain the MHC section.
 *					1. Read the DB file from the path.
 *					2. Form the MHC section
 *					3. Add the section in queue.
 *
 *  \param[in]		pstDBFileInfo - Database files path.
 * 					ui8NoOfDBFiles - No of DB files.
 *  \return			None
 *
 *  \pre			None
 *
 *  \post			Create the section queue.
 *
 *****************************************************************************/

MHC_API_STATUS MHC_MOCK_SECTION_CreateSectionList(
						MHC_MOCK_NM_INFO *pstNMInfo,
						t_TEST_SECTION_NODE **pstParamSection_List,
						uint8_t ui8NoOfDBFiles)
{
	t_TEST_SECTION_NODE		*pstSecNode		= NULL;
    MHC_MOCK_SECTION_INFO	section_info	= {0};

	uint8_t		**pacBlocks	= NULL,
				*mock_section;

	uint16_t	ui16LastBlkSize,
				ui16NoOfBlck,
				mhc_section_length,
				ui16InLoopCnt,
				ui16OutLoopCnt;

	uint8_t		ui8FilePath[ MOCK_SECTION_FILE_PATH_LENGTH ];

	MHC_API_STATUS mhc_status = MHC_API_STATUS_OK;

	if ( NULL == pstNMInfo )
	{
		return ( pstSecNode );
	}

	for( ui16OutLoopCnt = 0; ui16OutLoopCnt <ui8NoOfDBFiles; ui16OutLoopCnt++ )
	{
		if( NULL != pstNMInfo[ui16OutLoopCnt].name )
		{
			memset( &ui8FilePath[0], '\0' , MOCK_SECTION_FILE_PATH_LENGTH );

			/* Added the Root path */
			strcpy(&ui8FilePath[0], &acRootPath[0] );

			strcat(&ui8FilePath[0],pstNMInfo[ui16OutLoopCnt].name );

			mhc_status = MHC_MOCK_SECTION_ConvertsDBToBlocks (
												&ui8FilePath[0],
												&pacBlocks,
												&ui16LastBlkSize,
												&ui16NoOfBlck );

			TEST_DEBUG_PRING(("\nNo Of Block[%d]", ui16NoOfBlck ));

			if ( mhc_status == MHC_API_STATUS_OK )
			{
				for( ui16InLoopCnt = 0; ui16InLoopCnt < ui16NoOfBlck; ui16InLoopCnt++ )
				{
					section_info .application_id		= MHC_MOCK_SECTION_APPLICATION_ID;
					section_info .section_number		= ui16InLoopCnt; /* Block No */
					section_info .last_section_number	= ui16NoOfBlck - 1; /* Total no of Block */
					section_info .section_data			= 0;
					section_info .section_data_ptr		= pacBlocks[ui16InLoopCnt];

					if ( ui16InLoopCnt == ( ui16NoOfBlck - 1 ) )
					{
						section_info .section_length	= ui16LastBlkSize;
					}
					else
					{
						section_info .section_length	= MHC_MOCK_SECTION_BLOCK_SIZE_TO_READ;
					}

					/* Below module id and version no are unique for one db file */
					section_info .module_id			= \
										pstNMInfo[ui16OutLoopCnt].module_id;
					section_info .version_number	= \
										pstNMInfo[ui16OutLoopCnt].version;

					mock_section = TEST_MALLOC( section_info .section_length + \
												MHC_MOCK_SECTION_HEADER_LENGTH + \
												MHC_MOCK_SECTION_CRC_LENGTH );

					if ( NULL == mock_section )
					{
						/* Free the all sections */
						TEST_DEBUG_PRING(("\n %s-%d>Malloc Failed",pcFileName,__LINE__ ));
						mhc_status = MHC_API_STATUS_NOT_OK;
						break;
					}

					pstSecNode = TEST_MALLOC( sizeof( t_TEST_SECTION_NODE ) );

					if ( NULL == pstSecNode )
					{
						/* Free the all sections */
						TEST_DEBUG_PRING(("\n %s-%d>Malloc Failed",pcFileName,__LINE__ ));
						mhc_status = MHC_API_STATUS_NOT_OK;

						break;
					}

					pstSecNode ->plink = NULL;

					MHC_MOCK_MHC_CreateSection ( &section_info, mock_section, &mhc_section_length );

					pstSecNode ->pui8SecBuffer	= mock_section;
					pstSecNode ->aquire_stat	= FALSE;
					pstSecNode ->unused_00		= FALSE;

					MOCK_SECTION_ADD_Node( pstParamSection_List, pstSecNode );
				}
			}

			/* Free the blocks */

			MHC_MOCK_SECTION_FreeBlocks( &pacBlocks, ui16NoOfBlck );
		}
	}

	return ( mhc_status );
}

/*****************************************************************************
 *  Function Name : MHC_MOCK_SECTION_ConvertsDBToBlocks
 ****************************************************************************/
 /*!
 *  \brief			Create the MHC blocks.
 *					1. Read the content from files.
 *					2. Find the file size.
 *					3. Find the no of MHC blocks from the file size
 *					4. Read the a block of content from file.
 *					Caller is responsiable to deaallocate the memory.
 *
 *  \param[in]		pchFileName - File path.
 *					pacBlocks - Block pointer.
 *
 *  \return			ui16ParamLstBlkSze - Last block size in bytes.
 *					ui16ParamNoOfBlck - No of blocks.
 *
 *  \pre			None.
 *
 *  \post			None.
 *
 *****************************************************************************/

MHC_API_STATUS MHC_MOCK_SECTION_ConvertsDBToBlocks( uint8_t *pchFileName,
													uint8_t ***pacBlocks,
													uint16_t *ui16ParamLstBlkSze,
													uint16_t *ui16ParamNoOfBlck )
{
	FILE *ptrFile;
	int32_t	noofBytesReads,NoOfBlk,module_length;
	uint8_t	**blkhandles, loopcnt = 0;
	MHC_API_STATUS mhc_status = MHC_API_STATUS_OK;

	TEST_ASSERT_NOT_EQUAL(pchFileName, NULL);
	TEST_ASSERT_NOT_EQUAL(pacBlocks, NULL);
	TEST_ASSERT_NOT_EQUAL(ui16ParamLstBlkSze, NULL);
	TEST_ASSERT_NOT_EQUAL(ui16ParamNoOfBlck, NULL);

	/* Create input file descriptor */
	ptrFile = fopen ( pchFileName, "r" );

	if ( NULL == ptrFile )
	{
		TEST_DEBUG_PRING(("\n %s-%d> File Open Fail[0x%x]",pcFileName,__LINE__,ptrFile ));
		return ( MHC_API_STATUS_NOT_OK );
	}

	(*pacBlocks)			= 0;
	(*ui16ParamLstBlkSze)	= 0;
	(*ui16ParamNoOfBlck)	= 0;

	module_length = MHC_MOCK_SECTION_GetFileLength( ptrFile );

	if (module_length % MHC_MOCK_SECTION_BLOCK_SIZE_TO_READ == 0)
	{
		NoOfBlk = (module_length / MHC_MOCK_SECTION_BLOCK_SIZE_TO_READ);
	}
	else
	{
		NoOfBlk = (module_length / MHC_MOCK_SECTION_BLOCK_SIZE_TO_READ) + 1;
	}

	TEST_DEBUG_PRING(("\n %s-%d> ModLen[%u] NoOfBlck[%u]",pcFileName,__LINE__,module_length, NoOfBlk ));

	do
	{
		noofBytesReads = 0;

		blkhandles	= (uint8_t**)TEST_MALLOC( sizeof( uint8_t** ) * NoOfBlk);

		if( NULL == blkhandles )
		{
			TEST_DEBUG_PRING(("\n %s-%d> MallocFail Size:[%u]",
										pcFileName,
										__LINE__,
										( sizeof( uint8_t** ) * NoOfBlk) ));
			mhc_status = MHC_API_STATUS_NOT_OK;
			break;
		}

		memset( blkhandles, 0x00, sizeof( uint8_t** ) * NoOfBlk );

		do
		{
			blkhandles[ loopcnt ] = (uint8_t*)TEST_MALLOC( MHC_MOCK_SECTION_BLOCK_SIZE_TO_READ );

			if( NULL == blkhandles[ loopcnt ] )
			{
				TEST_DEBUG_PRING(("\n %s-%d> MallocFail Size:[%u] ptr:[0X%0X]",
											pcFileName,
											__LINE__,
											MHC_MOCK_SECTION_BLOCK_SIZE_TO_READ,
											blkhandles[ loopcnt ] ));

				mhc_status = MHC_API_STATUS_NOT_OK;

				break;
			}

			noofBytesReads +=fread( blkhandles[ loopcnt ],
									sizeof(uint8_t),
									MHC_MOCK_SECTION_BLOCK_SIZE_TO_READ,
									ptrFile );
			loopcnt++;

		}while( (noofBytesReads < module_length) || ( loopcnt < NoOfBlk ) );

		TEST_DEBUG_PRING(("\n %s-%d>{FRead} NoOfByteRead:[%u] NoOfBlk:[%u]",
									pcFileName,
									__LINE__,
									noofBytesReads,
									loopcnt ));
	}while( 0 );

	if( MHC_API_STATUS_OK != mhc_status )
	{
		TEST_DEBUG_PRING(("\n %s-%d>Malloc Failed",pcFileName,__LINE__ ));
		/* Free Allocation */
		MHC_MOCK_SECTION_FreeBlocks ( &blkhandles, loopcnt );
	}
	else
	{
		(*pacBlocks)	= blkhandles;

		if (!(module_length % MHC_MOCK_SECTION_BLOCK_SIZE_TO_READ))
		{
			(*ui16ParamLstBlkSze)	= MHC_MOCK_SECTION_BLOCK_SIZE_TO_READ;
		}
		else
		{
			(*ui16ParamLstBlkSze)	= module_length % MHC_MOCK_SECTION_BLOCK_SIZE_TO_READ;
		}

		(*ui16ParamNoOfBlck)	= NoOfBlk;
	}

	/* Close file descriptors */
	fclose (ptrFile);

	return ( mhc_status );
}

/*****************************************************************************
 *  Function Name : MOCK_SECTION_ADD_Node
 ****************************************************************************/
 /*!
 *  \brief			Added the node in section stack list.
 *
 *  \param[in]		pHead - Head node
 *					pNodeToAdd - New node to be add in stack list.
 *
 *  \return			None.
 *
 *  \pre			None.
 *
 *  \post			None.
 *
 *****************************************************************************/

static t_TEST_SECTION_NODE* MOCK_SECTION_ADD_Node( t_TEST_SECTION_NODE **pHead, t_TEST_SECTION_NODE *pNodeToAdd )
{
	TEST_ASSERT_NOT_EQUAL(pHead, NULL);
	TEST_ASSERT_NOT_EQUAL(pNodeToAdd, NULL);

	if ( NULL == (*pHead) )
	{
		(*pHead) = pNodeToAdd;
	}
	else
	{
		pNodeToAdd ->plink = (*pHead);
		(*pHead) = pNodeToAdd;
	}

	return( pNodeToAdd );
}

/*****************************************************************************
 *  Function Name : MHC_MOCK_SECTION_GetFileLength
 ****************************************************************************/
 /*!
 *  \brief			Get the file size.
 *
 *  \param[in]		ptrFile - File handle.
 *
 *  \return			None.
 *
 *  \pre			None.
 *
 *  \post			None.
 *
 *****************************************************************************/

int_least32_t MHC_MOCK_SECTION_GetFileLength( FILE * ptrFile )
{
    int_least32_t save_pos,fsize = 0;

	if ( NULL == ptrFile )
	{
		TEST_DEBUG_PRING(("\nError File Handle" ));
		return( save_pos );
	}

    save_pos = fseek( ptrFile, 0L, SEEK_END );

    if ( save_pos != -1 )
	{
		fsize = ftell(ptrFile);
		fseek( ptrFile, save_pos, SEEK_SET );
	}
	else
	{
		TEST_DEBUG_PRING(("\nFile Seek Fail[%d]", save_pos ));
	}

	if( fsize < 0 )
	{
		fsize = 0;
	}

    return( fsize );
}

/*****************************************************************************
 *  Function Name : MHC_MOCK_SECTION_PrintSectionHeaderInfo
 ****************************************************************************/
 /*!
 *  \brief			Create the section list.
 *					1. Read the application container info from given path.
 *					2. Convert application container info to MHC section.
 *					3. Get the module name(db files) from the app container
 *					4. Open the module files.
 *					5. Convert the DB files to MHC blocks.
 *					6. Converts the MHC blocks to MHC section.
 *					7. Added the section to linked list.
 *
 *  \param[in]		pacAppContinerPath - Application container path.
 *
 *  \return			None.
 *
 *  \pre			None.
 *
 *  \post			None.
 *
 *****************************************************************************/

static MHC_API_STATUS MHC_MOCK_SECTION_AddSection ( uint8_t *pacAppContinerPath )
{
	t_TEST_SECTION_NODE	*pstSecNode = NULL;
	uint8_t	ui8NoOfNMContainer,err,*pcRootEnd;
	uint16_t ui16SecLen,ui16RootFileNameLen;
	MHC_API_STATUS mhc_status = MHC_API_STATUS_NOT_OK;

	/* Free the exisiting list */

	OSSemPend ( pstSectionSem, 0x00, &err );

	MOCK_SECTION_Free_Node( &pgstSection_List );

	MHC_MOCK_SECTION_FreeNamedSC( &gNamedSubConInfo[0], gui16NoOfSubContainer );

	ui8NoOfNMContainer = FPARSER_ExtractApplicationContainerInfo(
										pacAppContinerPath,
										&gNamedSubConInfo[0],
										sizeof(gNamedSubConInfo)/sizeof(gNamedSubConInfo[0]) );

	if ( ui8NoOfNMContainer )
	{
		do
		{
			/* Extract the root file path from app container path */

			pcRootEnd = strrchr( pacAppContinerPath, '/');

			if( NULL == pcRootEnd )
			{
				TEST_DEBUG_PRING(("\n %s-%d>Root path get failed",pcFileName,__LINE__ ));
				break;
			}

			if( pacAppContinerPath > pcRootEnd )
			{
				ui16RootFileNameLen = pacAppContinerPath - pcRootEnd;
			}
			else
			{
				ui16RootFileNameLen = pcRootEnd - pacAppContinerPath;
			}

			/* Copy the root path name */

			strncpy(acRootPath, pacAppContinerPath, ui16RootFileNameLen + 1 );

			acRootPath[ ui16RootFileNameLen + 1 ] = '\0';

			TEST_DEBUG_PRING(("\n %s-%d>Root path[%s]",pcFileName,__LINE__, acRootPath ));

			pstSecNode = TEST_MALLOC( sizeof( t_TEST_SECTION_NODE ) );

			if ( NULL == pstSecNode )
			{
				/* Free the all sections */
				TEST_DEBUG_PRING(("\n %s-%d>Malloc Failed",pcFileName,__LINE__ ));
				break;
			}

			pstSecNode ->plink = NULL;
			pstSecNode ->pui8SecBuffer	= MHC_MOCK_MODULE_GetNMAppContainerEx(
														&ui16SecLen,
														&gNamedSubConInfo[0] );

			pstSecNode ->aquire_stat = FALSE;
			pstSecNode ->unused_00	= FALSE;

			MOCK_SECTION_ADD_Node( &pgstSection_List, pstSecNode );

			mhc_status = MHC_MOCK_SECTION_CreateSectionList( &gNamedSubConInfo[0],
															&pgstSection_List,
															ui8NoOfNMContainer );
		}while( FALSE );

		if ( MHC_API_STATUS_OK != mhc_status )
		{
			TEST_DEBUG_PRING(("\n %s-%d>Failed To CreateSectionList",pcFileName,__LINE__ ));

			MOCK_SECTION_Free_Node( &pgstSection_List );

			MHC_MOCK_SECTION_FreeNamedSC( &gNamedSubConInfo[0], gui16NoOfSubContainer );

		}
		else
		{
			TEST_DEBUG_PRING(("\n %s-%d>Section List Creation Success",pcFileName,__LINE__ ));

			gui16NoOfSubContainer = ui8NoOfNMContainer;
		}
	}

    is_avoid_section = false;

	OSSemPost( pstSectionSem );

	return ( mhc_status );
}

/*****************************************************************************
 *  Function Name : MHC_MOCK_SECTION_PrintSectionHeaderInfo
 ****************************************************************************/
 /*!
 *  \brief			Print the section header info.
 *
 *  \param[in]		None.
 *
 *  \return			None.
 *
 *  \pre			None.
 *
 *  \post			None.
 *
 *****************************************************************************/

static void MHC_MOCK_SECTION_PrintSectionHeaderInfo( t_TEST_SECTION_NODE *pstSecNode )
{
    uint8_t *mhc = pstSecNode ->pui8SecBuffer;

/* Get the table ID */
	mhc[0];

/* Get the Module ID */
	((uint16_t)mhc[3]<<8)||(mhc[4]&&0xFF);

/* Get the Application ID */
	mhc[8];

/* Get the Version number */
	(mhc[5]&0x3E)>>1;

/* Get the Section number */
	mhc[6];

/* Get the Last section number */
	mhc[7];

	TEST_DEBUG_PRING(("\nSection Header : 0x%02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X Stat[%u]",
					 *mhc, *(mhc+1), *(mhc+2),
					 *(mhc+3), *(mhc+4),*(mhc+5),
					 *(mhc+6), *(mhc+7),*(mhc+8),
					 *(mhc+9), *(mhc+10),*(mhc+11),
					 pstSecNode ->aquire_stat));
}

/*****************************************************************************
 *  Function Name : MHC_MOCK_SECTION_GetSection
 ****************************************************************************/
 /*!
 *  \brief			Get the section buffer from the linked list.
 *
 *  \param[in]		ui16ModuleID - Get section for this module ID.
 *					ui8VersNo - Version no of the section.
 *
 *  \return			None.
 *
 *  \pre			None.
 *
 *  \post			None.
 *
 *****************************************************************************/

uint8_t* MHC_MOCK_SECTION_GetSection ( uint16_t ui16ModuleID, uint8_t ui8VersNo )
{
	t_TEST_SECTION_NODE	*pstSection = NULL, *pst1stFoundMod = NULL;
	uint8_t		isSectionFound	= FALSE, *ui8SecToReturn = NULL;
	uint16_t	module_id;
	uint8_t		*mhc, err;

	OSSemPend ( pstSectionSem, 0x00, &err );

	do
	{
		if ( NULL == pgstSection_List )
		{
			TEST_DEBUG_PRING(("\n %s-%d>Section List Not Initilize",
										pcFileName,
										__LINE__ ));

			break;
		}

		TEST_DEBUG_PRING(("\n %s-%d>ReqMod[0X%0X]",
									pcFileName,
									__LINE__,
									ui16ModuleID ));

		pstSection	= pgstSection_List;

        if( true == is_avoid_section )
        {
            break;
        }

		while( NULL != pstSection )
		{
			if ( NULL != pstSection ->pui8SecBuffer )
			{
				mhc = pstSection ->pui8SecBuffer;

				module_id = mhc[3];
				module_id = (module_id << 8) | mhc[4];

				if( ui16ModuleID == module_id )
				{
					if( NULL == pst1stFoundMod )
					{
						pst1stFoundMod = pstSection;
					}
					if ( FALSE == pstSection ->aquire_stat )
					{
						TEST_DEBUG_PRING(("\nMHC_MOCK_SECTION_GetSection(%u) : 0x%02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X",
										 pstSection ->unused_00,
										 *mhc, *(mhc+1), *(mhc+2),
										 *(mhc+3), *(mhc+4),*(mhc+5),
										 *(mhc+6), *(mhc+7),*(mhc+8),
										 *(mhc+9), *(mhc+10),*(mhc+11)));
						isSectionFound = TRUE;
						pstSection ->aquire_stat = TRUE;
						pstSection ->unused_00++;
						ui8SecToReturn = pstSection ->pui8SecBuffer;
						break;
					}
				}
			}
			pstSection = pstSection ->plink;
		}

		/* All node are quired, then reset the aquire state to false */
		if ( ( FALSE == isSectionFound ) && ( NULL != pst1stFoundMod ) )
		{
			pstSection = pst1stFoundMod ->plink;
			ui8SecToReturn = pst1stFoundMod ->pui8SecBuffer;

			while( NULL != pstSection )
			{
				if ( NULL != pstSection ->pui8SecBuffer )
				{
					mhc = pstSection ->pui8SecBuffer;

					module_id = mhc[3];
					module_id = (module_id << 8) | mhc[4];

					if( ui16ModuleID == module_id )
					{
						pstSection ->aquire_stat = FALSE;
					}
				}
				pstSection = pstSection ->plink;
			}
		}

	}while( FALSE );

	OSSemPost( pstSectionSem );

	return( ui8SecToReturn );
}

/*****************************************************************************
 *  Function Name : MHC_MOCK_SECTION_FreeBlocks
 ****************************************************************************/
 /*!
 *  \brief			Free the block of memory.
 *
 *  \param[in]		pacBlocks - Block base address.
 *					ui16ParamNoOfBlck - No of blocks.
 *
 *  \return			None.
 *
 *  \pre			None.
 *
 *  \post			None.
 *
 *****************************************************************************/

static MHC_API_STATUS MHC_MOCK_SECTION_FreeBlocks( uint8_t ***pacBlocks,
													uint16_t ui16ParamNoOfBlck )
{
	uint8_t **pacLocBlocks, ui8Count;

	if ( ( NULL != pacBlocks ) && ( NULL != *pacBlocks ) )
	{
		pacLocBlocks = *pacBlocks;

		/* Free the sub-array address */
		for( ui8Count = 0; ui8Count < ui16ParamNoOfBlck; ui8Count++ )
		{
			if( NULL != pacLocBlocks[ui8Count])
			{
				TEST_FREE( pacLocBlocks[ui8Count] );
				pacLocBlocks[ui8Count] = NULL;
			}
		}

		TEST_FREE( *pacBlocks ); /* Free the base */

		*pacBlocks = NULL;
	}

	return ( MHC_API_STATUS_OK );
}

/*****************************************************************************
 *  Function Name : MHC_MOCK_SECTION_PrintSectionHeaders
 ****************************************************************************/
 /*!
 *  \brief			Print the section header info.
 *
 *  \param[in]		None.
 *
 *  \return			None.
 *
 *  \pre			None.
 *
 *  \post			None.
 *
 *****************************************************************************/

void MHC_MOCK_SECTION_PrintSectionHeaders( void )
{
	t_TEST_SECTION_NODE *pstSection = NULL;

	if ( NULL == pgstSection_List )
	{
		TEST_DEBUG_PRING(("\n %s-%d>Section List Not Initilize",
									pcFileName,
									__LINE__ ));

		return NULL;
	}

	pstSection	= pgstSection_List;

	while( NULL != pstSection )
	{
		MHC_MOCK_SECTION_PrintSectionHeaderInfo( pstSection );
		pstSection = pstSection ->plink;
	}
}

/*****************************************************************************
 *  Function Name : MHC_MOCK_SECTION_FreeNamedSC
 ****************************************************************************/
 /*!
 *  \brief			Deallocate the named subcontainer lists.
 *
 *  \param[in]		pNamedSubConInfo - Root node of the list.
 *					ui16NoOfNamedSC - No of NamedSC.
 *
 *  \return			None.
 *
 *  \pre			None.
 *
 *  \post			None.
 *
 *****************************************************************************/

static MHC_API_STATUS MHC_MOCK_SECTION_FreeNamedSC( MHC_MOCK_NM_INFO *pNamedSubConInfo,
													uint16_t ui16NoOfNamedSC )
{
	uint16_t ui16Count;

	if ( ( NULL != pNamedSubConInfo ) && ( ui16NoOfNamedSC ) )
	{
		/* Free the sub-array address */
		for( ui16Count = 0; ui16Count < ui16NoOfNamedSC; ui16Count++ )
		{
			if( NULL != pNamedSubConInfo[ ui16Count ] .mime_type )
			{
				TEST_FREE( pNamedSubConInfo[ ui16Count ] .mime_type );
				pNamedSubConInfo[ ui16Count ] .mime_type = NULL;
			}

			if( NULL != pNamedSubConInfo[ ui16Count ] .name )
			{
				TEST_FREE( pNamedSubConInfo[ ui16Count ] .name );
				pNamedSubConInfo[ ui16Count ] .name = NULL;
			}

			pNamedSubConInfo[ ui16Count ] .next = NULL;
		}
	}
	else
	{
		TEST_DEBUG_PRING(("\n %s-%d>Failed MEMFree Addr[0x%0x]NoOfEle:%u",
									pcFileName,__LINE__,
									pNamedSubConInfo,
									ui16NoOfNamedSC ));
	}

	return ( MHC_API_STATUS_OK );
}

/*****************************************************************************
 *  Function Name : MOCK_SECTION_Free_Node
 ****************************************************************************/
 /*!
 *  \brief			Deallocate the section buffer and list.
 *
 *  \param[in]		pHead - Root node of the list.
 *
 *  \return			None.
 *
 *  \pre			None.
 *
 *  \post			None.
 *
 *****************************************************************************/

static void MOCK_SECTION_Free_Node( t_TEST_SECTION_NODE **pHead )
{
	t_TEST_SECTION_NODE *pNextNode, *pNodeToBeFree;

	TEST_ASSERT_NOT_EQUAL(pHead, NULL);

	pNextNode = *pHead;

	while ( NULL != pNextNode )
	{
		if ( NULL != pNextNode ->pui8SecBuffer )
		{
			TEST_FREE( pNextNode ->pui8SecBuffer );
			pNextNode ->pui8SecBuffer = NULL;
		}

		/* Free current node */
		pNodeToBeFree = pNextNode;
		pNextNode = pNextNode ->plink;

		TEST_FREE( pNodeToBeFree );
		pNodeToBeFree = NULL;
	}

	(*pHead) = NULL;
}

/*****************************************************************************
 *  Function Name : MHC_MOCK_SECTION_InitializeSectionList
 ****************************************************************************/
 /*!
 *  \brief			This API will create the default section list.
 *
 *  \param[in]		None.
 *
 *  \return			Return MHC_API_STATUS_OK if its success otherwise
 * 					MHC_API_STATUS_NOT_OK.
 *
 *  \pre			None.
 *
 *  \post			None.
 *
 *****************************************************************************/

MHC_API_STATUS MHC_MOCK_SECTION_InitializeSectionList ( void )
{
	MHC_API_STATUS mhc_status = MHC_API_STATUS_NOT_OK;

	pstSectionSem = OSSemCreate( 1 );

	do
	{
		if ( NULL == pstSectionSem )
		{
			TEST_DEBUG_PRING(("\n %s-%d>SemCreate Failed", pcFileName,__LINE__));
			break;
		}

#ifndef LIVE_DB_FILE
		mhc_status = MHC_MOCK_SECTION_AddSection( ".//test//src//db_files//appcontainer.txt" );
#else
		mhc_status = MHC_MOCK_SECTION_AddSection( ".//test//src//db_files//live_db//dbs//appcontainer.txt" );
#endif
		if ( MHC_API_STATUS_OK != mhc_status )
		{
			TEST_DEBUG_PRING(("\n %s-%d>Failed to create section[0x%0x]",
										pcFileName,__LINE__,mhc_status ));
		}
		else
		{
			TEST_DEBUG_PRING(("\n %s-%d>Success section creation[0x%0x]",
										pcFileName,__LINE__,mhc_status ));
		}
	}while ( FALSE );

	return ( mhc_status );
}

/*****************************************************************************
 *  Function Name : MHC_MOCK_SECTION_AddNewApplicationContainer
 ****************************************************************************/
 /*!
 *  \brief			This API will read the application container data from the specified file.
 *					Convert to section format.
 *
 *  \param[in]		None.
 *
 *  \return			None.
 *
 *  \pre			None.
 *
 *  \post			None.
 *
 *****************************************************************************/

MHC_API_STATUS MHC_MOCK_SECTION_AddNewApplicationContainer ( uint8_t *pchFilePath )
{
	MHC_API_STATUS mhc_status = MHC_API_STATUS_NOT_OK;

	do
	{
		mhc_status = MHC_MOCK_SECTION_AddSection( pchFilePath );

		if ( MHC_API_STATUS_OK != mhc_status )
		{
			TEST_DEBUG_PRING(("\n %s-%d>Failed to create section[0x%0x]",
										pcFileName,__LINE__,mhc_status ));
		}
		else
		{
			TEST_DEBUG_PRING(("\n %s-%d>Success section creation[0x%0x]",
										pcFileName,__LINE__,mhc_status ));
		}
	}while ( FALSE );

	return ( mhc_status );
}

void MHC_MOCK_SECTION_SetSectionFilterStat( uint8_t ui8FilterStat )
{
    is_avoid_section = ui8FilterStat;
}