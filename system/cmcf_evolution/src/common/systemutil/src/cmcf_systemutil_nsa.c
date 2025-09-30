/*
  Copyright (c) NDS Limited 2010
 
  P R O P R I E T A R Y & C O N F I D E N T I A L
 
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/


/******************************************************************************/
/*** I N C L U D E S **********************************************************/
/******************************************************************************/

#include <stdlib.h>
#include <stdio.h> 
#include <unistd.h>
#include <stdint.h> /*for uint*/
#include <string.h>
#include <stdbool.h>
#include <stdarg.h>
#include <systemutil_err_private.h>
#include "systemutil_crc32.h"
#include "systemutil_nsa.h"
#include "systemutil_err_private.h"

 /*#define NSA_DEBUG 1 */
/*#define SYSTEMUTIL_NSA_VERIFY_DATA_CHECKSUM 1*/

#ifdef NSA_DEBUG
#include "assert.h"
#else
#undef assert
#define assert( cmd )
#endif


#ifndef NSA_DEBUG
	#define NSA_MSG( msg )
	#define NSA_MSG_S(status, msg )
#else

#define NSA_MSG( msg )  \
	do{ \
		printf ("%s, line %d: ", __FILE__, __LINE__); \
		printf msg ; \
		printf("\n");\
	} while(0)

#define NSA_MSG_S(status, msg ) \
	do{\
        printf ("%s, line %d: ", __FILE__, __LINE__); \
        printf msg ;\
        printf("\n");\
		printf(" [Status=%s(%d)]\n", SYSTEM_STATUS_IS_OK(status)?"OK" : "FAIL", SYSTEM_STATUS_GET_STATUS(status)); \
	}while(0)
#endif /*NSA_DEBUG*/





#undef SYSTEMUTIL_FAIL_IF
#undef SYSTEMUTIL_FAIL_IF_NOT
#define SYSTEMUTIL_FAIL_IF(COND, STATUS) { if (COND) { status = STATUS; goto E_EXIT; } }
#define SYSTEMUTIL_FAIL_IF_NOT(COND, STATUS) { if (!(COND)) { status = STATUS; goto E_EXIT; } }
/*E_DEF_MODULE("systemutil_nsa.c");*/

#define NSA_SIGNATURE_LENGTH (12U) /* Including NULL terminator */
#define NSA_SIGNATURE "NDS-ARCHIVE"
#define NSA_v1 (1u)

/*Master Header*/
#define NSA_MASTER_HEADER_SIZE (32U ) /* Fixed size for Initial version */
#define NSA_MASTER_HEADER_CHECKSUM_OFFSET (1U)
#define NSA_MASTER_HEADER_SIGNATURE_OFFSET (5U)
#define NSA_MASTER_HEADER_NUM_FILES_OFFSET (25u)
#define NSA_MASTER_HEADER_FLAGS_OFFSET (29u)
#define NSA_BASE_HEX  (16u)
/*file header */
#define NSA_FILE_HEADER_CHECKSUM_OFFSET (4u)
#define NSA_FILE_HEADER_DATA_START_OFFSET (8u)
#define NSA_FILE_HEADER_DATA_LEN_OFFSET (12u)
#define NSA_FILE_HEADER_FLAGS_OFFSET (16u)
#define NSA_FILE_HEADER_FILENAME_LEN_OFFSET (24u)
#define NSA_FILE_HEADER_FILENAME_OFFSET (26u)
#define NSA_FILE_HEADER_METADATA_LEN_OFFSET(n) (n + 26u)
#define NSA_FILE_HEADER_METADATA_OFFSET(n) (n + 30u)

/**   @brief    function type used to define a search function for the file data block eg it may be a search by index or a search by filename
 *
 *    @param[out] file_header			start offset of the serached file header block as described in the NSA File Format Specification.
 *    @param[in]  source_archive_obj  	a buffer containing the nsa archive (at least the "f_index" first file header blocks). (note: this is not the filename)
 *    @param[in]  key					the key of the searched header file block. eg file index or filename
 *    @param[in]  num_of_files			number of files in the index, may be used by a search function.
 *
 *    @retval SYSTEMUTIL_STATUS_OK 		The archive is okay. the header structure should contain a valid header block data.
 *    @retval SYSTEMUTIL_STATUS_INVALID_OBJECT  	one of the header file blocks preceding the searched one is corrupted.	The header in this case is undefined.
 *
 *    @warning
 *    this function type may be dependent on the zlib (ADLER) crc32 implementation.
 *    this function type may dependent on the fact that NSA archive is encoded in Big Endian format.
 *    Don't free or alter source_archive_obj memory before using file_header since it is only a pointer inside  source_archive_obj.
 *
 */
typedef SYSTEM_STATUS (*ptSearchFunc) (const uint8_t* source_archive_obj, const void* key, const uint32_t num_of_files, uint8_t** file_header);

static uint16_t RetrieveUShortFromBuffer(const uint8_t *buf);
static uint32_t RetrieveULongFromBuffer(const uint8_t *buf);

#ifdef SYSTEMUTIL_NSA_VERIFY_DATA_CHECKSUM
static SYSTEM_STATUS SYSTEMUTIL_NSA_GetNumFiles(const uint8_t *source_archive_obj, uint32_t* num_files, bool* checksum_enabled);
static bool SYSTEMUTIL_NSA_VerifyDataCkecksum(const uint8_t* file_data_start, uint32_t obj_data_size);
#endif
static bool SYSTEMUTIL_NSA_VerifyHeaderCkecksum(const uint8_t* file_header_start);
static bool SYSTEMUTIL_NSA_VerifyMasterHeaderCkecksum(const uint8_t* source_archive_obj);
static uint8_t* SYSTEMUTIL_NSA_GetNextHeader(const uint8_t* file_header_start);
static SYSTEM_STATUS SYSTEMUTIL_NSA_GetInfo(const uint8_t* source_archive_obj, const uint8_t* file_header_start, SYSTEMUTIL_NSA_FILE_HEADER* header);
static SYSTEM_STATUS SYSTEMUTIL_NSA_ReadArchiveInfo_poly(const uint8_t* source_archive_obj,  SYSTEMUTIL_NSA_FILE_HEADER* header, ptSearchFunc GetHeaderOffset, const void* key);
static SYSTEM_STATUS SYSTEMUTIL_NSA_GetHeaderOffset_byIndex(const uint8_t* source_archive_obj, const void* index, const uint32_t num_of_files, uint8_t** file_header);
/*static SYSTEM_STATUS SYSTEMUTIL_NSA_GetHeaderOffset_byName(const uint8_t* source_archive_obj, const void* name, const uint32_t num_of_files, uint8_t** file_header);*/

#if defined(NSA_DEBUG)
uint32_t g_test_header_checksum;
#endif

SYSTEM_STATUS SYSTEMUTIL_NSA_Init(void)
{
    return SYSTEMUTIL_STATUS_OK;
}

SYSTEM_STATUS SYSTEMUTIL_NSA_Term(void)
{

    return SYSTEMUTIL_STATUS_OK;
}

/**   @brief verify file data checksum
 *
 *    @param[in] source_archive_obj non null
 *    @retval true  good checksum
 *    @retval false bad checksum
 *
 *    @warning this function is dependent on the zlib (ADLER) crc32 implementation.
 *    and assumes file_header_start is non null
 */
#ifdef SYSTEMUTIL_NSA_VERIFY_DATA_CHECKSUM
bool SYSTEMUTIL_NSA_VerifyDataCkecksum(const uint8_t* file_data_start, uint32_t obj_data_size)
{
	uint32_t crc_value = 0U;
	uint32_t checksum = 0U;
	bool ret=false;

	assert(NULL != file_data_start);

	checksum = RetrieveULongFromBuffer((uint8_t*)(file_data_start -  sizeof(uint32_t)));
	crc_value = crc32(crc_value, file_data_start , obj_data_size);
	if(crc_value == checksum)
	{
		NSA_MSG(("file Data block CRC = %08x OK",checksum));
		ret = true;
	}
	else
	{
		NSA_MSG(("Data block CRC failed. Corrupted Archive Data chk=%08x,crc=%08x!!",checksum,crc_value));
	}

	NSA_MSG(("returns %s",(ret == false)?"false":"true"));
	return ret;
}
#endif

/**   @brief verify file header checksum
 *
 *    @param[in] source_archive_obj non null
 *    @retval true  good checksum
 *    @retval false bad checksum
 *
 *    @warning this function is dependent on the zlib (ADLER) crc32 implementation.
 *    and assumes file_header_start is non null
 */
bool SYSTEMUTIL_NSA_VerifyHeaderCkecksum(const uint8_t* file_header_start)
{
	uint32_t crc_value = 0U, checksum=0U;
	uint32_t file_header_size = 0U;
	bool ret = false;

	assert(NULL != file_header_start);

	file_header_size = RetrieveULongFromBuffer((uint8_t*)file_header_start);
	assert(file_header_size > (2U* sizeof(uint32_t)) );

	crc_value = crc32(crc_value, file_header_start, sizeof(uint32_t) );
	crc_value = crc32(crc_value, file_header_start + NSA_FILE_HEADER_DATA_START_OFFSET, (uint32_t) (file_header_size - (2U* sizeof(uint32_t))));
	checksum = RetrieveULongFromBuffer((uint8_t*)(file_header_start + NSA_FILE_HEADER_CHECKSUM_OFFSET));
#if defined(NSA_DEBUG)
	g_test_header_checksum = 0U;
#endif
	if(crc_value == checksum)
	{
		NSA_MSG(("file header block CRC = %08x OK",checksum));
#if defined(NSA_DEBUG)
		g_test_header_checksum = checksum;
#endif
		ret = true;
	}
	else
	{
		NSA_MSG(("file header block CRC failed. Corrupted Archive!!"));
	}


	printf("returns %s\n",(ret == false)?"false":"true");
	return ret;
}

/**   @brief verify master header checksum
 *
 *    @param[in] source_archive_obj non null
 *    @retval true  good checksum
 *    @retval false bad checksum
 *
 *    @warning this function is dependent on the zlib (ADLER) crc32 implementation.
 *    and assumes source_archive_obj is non null
 */
bool SYSTEMUTIL_NSA_VerifyMasterHeaderCkecksum(const uint8_t* source_archive_obj)
{
	uint32_t  checksum=0U, crc_value=0U;
	bool ret = false;

	assert(NULL != source_archive_obj);

	/*Checksum for master header block*/
	checksum = RetrieveULongFromBuffer((uint8_t*) (source_archive_obj + NSA_MASTER_HEADER_CHECKSUM_OFFSET));

	/* Checksum to be calculated for Master file header block excluding [Version (1) + Checksum (4)] */
	crc_value = 0U;
	crc_value = crc32(crc_value, source_archive_obj , 1U);
	crc_value = crc32(crc_value,(uint8_t*) (source_archive_obj + NSA_MASTER_HEADER_SIGNATURE_OFFSET),
			(uint32_t)(NSA_MASTER_HEADER_SIZE - (sizeof(uint32_t) + sizeof(uint8_t))) );

	if(crc_value == checksum)
	{
		NSA_MSG(("Master File header CRC [%08x==%08x] OK", crc_value, checksum));
		ret = true;
	}
	else
	{
		NSA_MSG(("Master File header CRC [%08x] failed - Checksum [%08x]. Invalid/Corrupted Archive!!", crc_value, checksum));
	}

	NSA_MSG(("returns %s",(ret == false)?"false":"true"));
	return ret;
}

/**   @brief    retrieve the number of files in the NSA archive.
 *
 *    @param[out] num_files		number of files if success elsewhere the value is undefined
 *    @param[in]  source_archive_obj  a buffer containing at least the master header of a nsa archive. (i.e this is not the filename)
 *    @retval SYSTEMUTIL_STATUS_OK 				the master header is OK and num_files should return a non null number of files
 *    @retval SYSTEMUTIL_STATUS_EMPTY			the master header is OK but the archive is empty (no files in it). num_files remains unchanged.
 *    @retval SYSTEMUTIL_STATUS_NULL_POINTER	source_archive_obj or num_files are NULL.
 *    @retval SYSTEMUTIL_STATUS_INVALID_OBJECT  master header checksum is bad or signature is not "NDS-ARCHIVE"
 *
 *    @warning
 *    this function is dependent on the zlib (ADLER) crc32 implementation.
 *    this function is dependent on the fact that NSA archive is encoded in Big Endian format.
 *
 */
SYSTEM_STATUS SYSTEMUTIL_API_NSA_GetNumFiles(const uint8_t *source_archive_obj, uint32_t* num_files)
{
	SYSTEM_STATUS  status = SYSTEMUTIL_STATUS_FAILED;
	uint32_t  num_of_files = 0U;
	bool checksum_ok = false;
	int value = -1;

	E_ENTER("API_GetNumFiles");

	SYSTEMUTIL_FAIL_IF((source_archive_obj == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
	SYSTEMUTIL_FAIL_IF((num_files == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);

	checksum_ok = SYSTEMUTIL_NSA_VerifyMasterHeaderCkecksum(source_archive_obj);
	SYSTEMUTIL_FAIL_IF((true != checksum_ok), SYSTEMUTIL_STATUS_INVALID_OBJECT);

	/* Read NDS Simple Archive Signature */
	value = strncmp((int8_t*)(source_archive_obj + NSA_MASTER_HEADER_SIGNATURE_OFFSET), NSA_SIGNATURE,  NSA_SIGNATURE_LENGTH);
	SYSTEMUTIL_FAIL_IF(	( value != 0),	SYSTEMUTIL_STATUS_INVALID_OBJECT);

	num_of_files = RetrieveULongFromBuffer((uint8_t*)(source_archive_obj + NSA_MASTER_HEADER_NUM_FILES_OFFSET));
	SYSTEMUTIL_FAIL_IF((0U == num_of_files),SYSTEMUTIL_STATUS_EMPTY);

	*num_files = num_of_files;
	status = SYSTEMUTIL_STATUS_OK;

	E_EXIT:
	NSA_MSG_S(status,("num of files=%d ",num_of_files));
	return status;

}

/**   @brief get the number of files in the archive and returns if the file data checksum is enabled (see NSA spec).
 *
 */
#ifdef SYSTEMUTIL_NSA_VERIFY_DATA_CHECKSUM
SYSTEM_STATUS SYSTEMUTIL_NSA_GetNumFiles(const uint8_t *source_archive_obj, uint32_t* num_files, bool* checksum_enabled)
{
	SYSTEM_STATUS  status = SYSTEMUTIL_STATUS_FAILED;

	status = SYSTEMUTIL_API_NSA_GetNumFiles(source_archive_obj, num_files);
	if(SYSTEMUTIL_STATUS_OK == status)
	{
		*checksum_enabled = ((*(source_archive_obj+NSA_MASTER_HEADER_FLAGS_OFFSET)) & 0x01U ) ? true : false;
	}

	NSA_MSG_S(status,( "num_of_files=%d, checksum_enabled=%d", *num_files, *checksum_enabled));
	return status;
}
#endif

/**   @brief get next header = current file header offset + current file header size
 *
 */
uint8_t* SYSTEMUTIL_NSA_GetNextHeader(const uint8_t* file_header_start)
{
	uint32_t file_header_size = RetrieveULongFromBuffer((uint8_t*)file_header_start);
	return (uint8_t*)(file_header_start + file_header_size) ;

}

/**   @brief    retrieve the content of a file header block
 *
 *    @param[out] header		file header block as specified ine the NSA Specification, but for the file_data pointer which is equals to
 *    							source_archive_obj + offset_in_archive + sizeof checksum field.
 *    @param[in]  source_archive_obj  a buffer containing at least the master header of a nsa archive. (i.e this is not the filename)
 *    @retval SYSTEMUTIL_STATUS_OK 	  always returns OK! (If NSA_Debug is activated some assertions are added)
 *
 *    @warning
 *    1) this function is dependent on the fact that NSA archive is encoded in Big Endian format.
 *    2) If you don't trust the content of your archive, you must check the header checksum before calling this function and verify the content of the
 *    returned header after that.
 *    3) header->file_data = (uint8_t*)(source_archive_obj + current_file_data_offset + sizeof(uint32_t))
 *
 */
SYSTEM_STATUS SYSTEMUTIL_NSA_GetInfo(const uint8_t* source_archive_obj, const uint8_t* file_header_start, SYSTEMUTIL_NSA_FILE_HEADER* header)
{
	uint32_t current_file_data_offset = 0U;
	SYSTEM_STATUS  status = SYSTEMUTIL_STATUS_OK;

	assert( source_archive_obj != NULL );
	assert( file_header_start != NULL );
	assert( header != NULL );

	header->file_name = (uint8_t *)(file_header_start + NSA_FILE_HEADER_FILENAME_OFFSET);
	header->file_name_length = RetrieveUShortFromBuffer((uint8_t*)(file_header_start + NSA_FILE_HEADER_FILENAME_LEN_OFFSET));
	assert(header->file_name_length > 0U );
	header->file_data_length = RetrieveULongFromBuffer((uint8_t*)(file_header_start + NSA_FILE_HEADER_DATA_LEN_OFFSET));

	/*verify if we need to have data offset ( +/- sizeof(uint32))*/
	current_file_data_offset = RetrieveULongFromBuffer((uint8_t*)(file_header_start + NSA_FILE_HEADER_DATA_START_OFFSET));
	header->file_data = (uint8_t*)(source_archive_obj + current_file_data_offset + sizeof(uint32_t));
	header->flags = RetrieveUShortFromBuffer((uint8_t*)(file_header_start + NSA_FILE_HEADER_FLAGS_OFFSET));
	header->pvt_metadata__length =  RetrieveULongFromBuffer((uint8_t*)(file_header_start + NSA_FILE_HEADER_METADATA_LEN_OFFSET(header->file_name_length)));
	header->pvt_metadata_ = (uint8_t*) (file_header_start +  NSA_FILE_HEADER_METADATA_OFFSET(header->file_name_length));

	NSA_MSG_S(status,( "filename=%s", header->file_name));
	return status;
}


/**   @brief    retrieve the file header block located at position f_index from the NSA archive.
 *
 *    @param[out] header				file header block as described in the NSA File Format Specification.
 *    @param[in]  source_archive_obj  	a buffer containing the nsa archive (at least the "f_index" first file header blocks). (note: this is not the filename)
 *    @param[in]  f_index				the index of the searched header file block. The first index is 0 and last file is num_of_files -1 .
 *    @retval SYSTEMUTIL_STATUS_OK 					The archive is okay. the header structure should contain a valid header block data.
 *    @retval SYSTEMUTIL_STATUS_EMPTY				the master header is OK but indicates that the archive is empty.
 *    @retval SYSTEMUTIL_STATUS_NULL_POINTER		source_archive_obj or header are NULL.
 *    @retval SYSTEMUTIL_STATUS_INVALID_OBJECT  	master header checksum (or its signature) is bad or one of the header file blocks preceding the searched one is corrupted.
 *    												If the data checksum check is activated then it is possible that the searched file data is corrupted.
 *    												The header in this case is undefined.
 *    @retval SYSTEMUTIL_STATUS_INVALID_PARAMETER	if f_index > actual number of files
 *
 *    @warning
 *    this function is dependent on the zlib (ADLER) crc32 implementation.
 *    this function is dependent on the fact that NSA archive is encoded in Big Endian format.
 *    Don't free or alter source_archive_obj memory before using header structure since header is only a set of pointers inside  source_archive_obj.
 *
 */
SYSTEM_STATUS SYSTEMUTIL_API_NSA_ReadArchiveInfo (const uint8_t* source_archive_obj, uint32_t f_index,  SYSTEMUTIL_NSA_FILE_HEADER* header)
{
	SYSTEM_STATUS  status = SYSTEMUTIL_STATUS_FAILED;
	uint32_t key = f_index;

	status = SYSTEMUTIL_NSA_ReadArchiveInfo_poly(source_archive_obj, header, SYSTEMUTIL_NSA_GetHeaderOffset_byIndex , (void*)&key);

	if(status != SYSTEMUTIL_STATUS_OK)
	{
		NSA_MSG(("ERROR=%d", status));
	}
	else
	{
	    NSA_MSG_S(status, ("Obj found: %s[%d,%p,%lu]",
	    		header->file_name
	    		,header->file_name_length
	    		,header->file_data
	    		,header->file_data_length));
	}
	return status;

}

/**   @brief    retrieve the file header block located at position index from the NSA archive.
 *
 *    @retval SYSTEMUTIL_STATUS_OK 					The archive is okay. the header structure should contain a valid header block data.
 *    @retval SYSTEMUTIL_STATUS_INVALID_OBJECT  	one of the header file blocks preceding the searched one is corrupted.	The header in this case is undefined.
 *    @retval SYSTEMUTIL_STATUS_INVALID_PARAMETER	if f_index > actual number of files
 *
 *    @warning
 *    this function is dependent on the zlib (ADLER) crc32 implementation.
 *    this function is dependent on the fact that NSA archive is encoded in Big Endian format.
 *    Don't free or alter source_archive_obj memory before using header structure since header is only a set of pointers inside  source_archive_obj.
 *
 */
SYSTEM_STATUS SYSTEMUTIL_NSA_GetHeaderOffset_byIndex(const uint8_t* source_archive_obj, const void* index, const uint32_t num_of_files, uint8_t** file_header)
{
	SYSTEM_STATUS  status = SYSTEMUTIL_STATUS_FAILED;
	uint8_t* file_header_start = NULL;
	uint32_t count = 0U;
	const uint32_t* f_index = 0U;

	E_ENTER("GetHeaderOffset_byIndex");
	assert(source_archive_obj != NULL);
	assert(file_header != NULL);
	assert(index != NULL);

	f_index = (const uint32_t*) index;

	assert((num_of_files > 0U));
	SYSTEMUTIL_FAIL_IF((*f_index > (num_of_files-1U)), SYSTEMUTIL_STATUS_INVALID_PARAMETER );

	/* Start parsing the data */
	file_header_start = source_archive_obj + NSA_MASTER_HEADER_SIZE;
	count = 0U;
	while(count < (*f_index))
	{
		SYSTEMUTIL_FAIL_IF_NOT((true == SYSTEMUTIL_NSA_VerifyHeaderCkecksum(file_header_start)), SYSTEMUTIL_STATUS_INVALID_OBJECT );
		NSA_MSG_S(status,("%d. %s ",count,(const uint8_t *)(file_header_start + NSA_FILE_HEADER_FILENAME_OFFSET)));
		file_header_start = SYSTEMUTIL_NSA_GetNextHeader(file_header_start);
		count++;
	}

	SYSTEMUTIL_FAIL_IF_NOT((true == SYSTEMUTIL_NSA_VerifyHeaderCkecksum(file_header_start)), SYSTEMUTIL_STATUS_INVALID_OBJECT );
	NSA_MSG_S(status,("%d. %s ",count,(const uint8_t *)(file_header_start + NSA_FILE_HEADER_FILENAME_OFFSET)));
	*file_header = file_header_start;
	status = SYSTEMUTIL_STATUS_OK;

E_EXIT:

  	NSA_MSG_S(status,("%d. %s ",count,  SYSTEM_STATUS_IS_OK(status)? "FOUND" :"FAIL" ));
	return status;
}

SYSTEM_STATUS SYSTEMUTIL_NSA_ReadArchiveInfo_poly(const uint8_t* source_archive_obj,  SYSTEMUTIL_NSA_FILE_HEADER* header, ptSearchFunc GetHeaderOffset, const void* key)
{
    SYSTEM_STATUS  status = SYSTEMUTIL_STATUS_FAILED;
    uint8_t   *file_header_start=NULL;
    uint32_t  num_of_files =0U;
#ifdef SYSTEMUTIL_NSA_VERIFY_DATA_CHECKSUM
    bool checksum_enabled = false;
#endif

    E_ENTER("ReadArchiveInfo");

    SYSTEMUTIL_FAIL_IF((source_archive_obj == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF((header == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
#ifdef SYSTEMUTIL_NSA_VERIFY_DATA_CHECKSUM
    status = SYSTEMUTIL_NSA_GetNumFiles(source_archive_obj, &num_of_files, &checksum_enabled);
#else
    status = SYSTEMUTIL_API_NSA_GetNumFiles(source_archive_obj, &num_of_files);
#endif
    SYSTEMUTIL_FAIL_IF_NOT((status == SYSTEMUTIL_STATUS_OK), status);

    status = GetHeaderOffset(source_archive_obj,key,num_of_files, &file_header_start);
    SYSTEMUTIL_FAIL_IF_NOT((status == SYSTEMUTIL_STATUS_OK), status);

    (void)SYSTEMUTIL_NSA_GetInfo(source_archive_obj, file_header_start, header);

#ifdef SYSTEMUTIL_NSA_VERIFY_DATA_CHECKSUM
    if(true == checksum_enabled)
    {
    	SYSTEMUTIL_FAIL_IF( (header->file_data == NULL ),	SYSTEMUTIL_STATUS_INVALID_OBJECT );
    	SYSTEMUTIL_FAIL_IF_NOT(
    			(true == SYSTEMUTIL_NSA_VerifyDataCkecksum(header->file_data, header->file_data_length)),
    			SYSTEMUTIL_STATUS_INVALID_OBJECT);
    }
#endif

    status = SYSTEMUTIL_STATUS_OK;

E_EXIT:
	NSA_MSG_S(status,(""));
	return status;
}

/**   @brief retrieve unsigned long integer for the buffer (1st 4 bytes)
 *    @param[in] buf  ptr to UNSIGNED char.
 *    @retval  unsigned long integer (4 bytes)
 *
 *    @warning  assumes input is encoded in Big endian Format
 */
static uint32_t RetrieveULongFromBuffer(const uint8_t *buf)
{
	return (uint32_t) (((uint32_t)buf[0] << 24) |((uint32_t)buf[1] << 16) |
			((uint32_t)buf[2] << 8) |buf[3]);
}

/**   @brief retrieve unsigned short integer for the buffer (1st 2 bytes)
 *    @param[in] buf  ptr to UNSIGNED char.
 *    @retval  unsigned short integer (2 bytes)
 *
 *    @warning  assumes input is encoded in Big endian Format
 */
static uint16_t RetrieveUShortFromBuffer(const uint8_t *buf)
{
	return (uint16_t) ((uint32_t) (((uint32_t)buf[0] << 8) |buf[1] ));
}
