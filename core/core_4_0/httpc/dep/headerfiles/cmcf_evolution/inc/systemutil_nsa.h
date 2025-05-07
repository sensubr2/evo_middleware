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


#ifndef NSA_PARSER_H
#define NSA_PARSER_H


#include "systemutil.h"
#include "systemutil_common.h"
#include "systemutil_libc.h"

/** \addtogroup SYSTEMUTIL
* \{
*/

/** \defgroup SYSTEMUTIL_NSA

*/

/** \addtogroup SYSTEMUTIL_NSA
* \{
*/

/*
 * @brief FILE HEADER BLOCK
 * file_name				pointer to the filename within the archive: it is a null-terminated string
 * file_name_length 		length of the file name, including  null termination
 * file_data_length			number of bytes  of file data
 * file_data				pointer to the file data within the archive
 * flags					flags for that file
 * pvt_metadata__length		number of bytes  of file metadata
 * pvt_metadata_			pointer to the file metadata within the archive
 */
typedef struct _nsa_file_header
{
	uint8_t*	file_name;
	uint16_t	file_name_length;
	uint32_t    file_data_length;
	uint8_t*    file_data;
	uint32_t    flags;
	uint32_t    pvt_metadata__length;
	uint8_t*    pvt_metadata_;
}SYSTEMUTIL_NSA_FILE_HEADER;


/*
typedef struct _nsa_file_header
{
	uint8_t*      file_name;

	uint8_t       file_name_length;

	uint8_t       file_data_length;
	uint8_t*      file_data;
	uint32_t      flags;
	uint8_t       pvt_metadata__length;
	uint8_t*      pvt_metadata_;
}SYSTEMUTIL_NSA_FILE_HEADER;
*/


/**   @brief Initialise SYSTEMUTIL_NSA library.
 *      @retval SYSTEMUTIL_STATUS_OK successful.
 */
    SYSTEM_STATUS SYSTEMUTIL_NSA_Init(void);

/**   @brief Terminate SYSTEMUTIL_NSA library.
 *     @retval SYSTEMUTIL_STATUS_OK successful.
 */
    SYSTEM_STATUS SYSTEMUTIL_NSA_Term(void);


/**   @brief    retrieve the number of files in the NSA archive.
 *
 *    @param[out] num_files		number of files if success elsewhere the value is undefined
 *    @param[in]  source_archive_obj  a buffer containing at least the master header of a nsa archive. (i.e this is not the filename)
 *    @retval SYSTEMUTIL_STATUS_OK 				the master header is OK and num_files should return a non null number of files
 *    @retval SYSTEMUTIL_STATUS_EMPTY			the master header is OK but the archive is empty (no files in it). num_files remains unchanged.
 *    @retval SYSTEMUTIL_STATUS_NULL_POINTER	source_archive_obj or num_files are NULL.
 *    @retval SYSTEMUTIL_STATUS_INVALID_OBJECT  master header checksum is bad or signature is not "NDS-ARCHIVE"
 *
 *    @par Code example:
 *    @code
 *
 *    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;
 *    uint32_t num_files =0U;
 *    uint8_t* file_memory = mmap_archive(archive_filename, &file_len);
 *    status = SYSTEMUTIL_API_NSA_GetNumFiles(file_memory, &num_files);
 *    if(SYSTEMUTIL_STATUS_OK == status){
 *    	//parse archive
 *    }else if(SYSTEMUTIL_STATUS_EMPTY == status){
 *    	//no need to parse
 *    }else{
 *    	//corrupted archive
 *    }
 *    munmap (file_memory, file_len);
 *
 *    @endcode
 *
 *    @warning
 *    this function is dependent on the zlib (ADLER) crc32 implementation.
 *    this function is dependent on the fact that NSA archive is encoded in Big Endian format.
 *
 */
SYSTEM_STATUS SYSTEMUTIL_API_NSA_GetNumFiles(const uint8_t *source_archive_obj, uint32_t* num_files);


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
 *    @par Code example:
 *    @code
 *
 *    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;
 *    SYSTEMUTIL_NSA_FILE_HEADER header;
 *    uint32_t  file_index = 0U;
 *    memset(&header, 0 , sizeof(header));
 *    uint8_t* file_memory = mmap_archive(archive_filename, &file_len);
 *
 *    do{
 *    	status = SYSTEMUTIL_API_NSA_ReadArchiveInfo (file_memory, file_index, &header);
 *
 *    	if(SYSTEMUTIL_STATUS_OK == status){
 *    		//print header data
 *    		file_index++;
 *    	}else if(SYSTEMUTIL_STATUS_EMPTY == status){
 *    		//break;
 *    	}else if(SYSTEMUTIL_STATUS_INVALID_OBJECT == status){
 *    		//corrupted archive
 *    		if(file_index == 0){
 *    			//master header or first file header is corrupted
 *    		}else{
 *    			//the file header at position file_index is corrupted
 *    		}
 *    	}
 *    }while(status != SYSTEMUTIL_STATUS_INVALID_PARAMETER);
 *    munmap (file_memory, file_len);
 *
 *    @endcode
 *
 *    @warning
 *    this function is dependent on the zlib (ADLER) crc32 implementation.
 *    this function is dependent on the fact that NSA archive is encoded in Big Endian format.
 *    Don't free or alter source_archive_obj memory before using header structure since header is only a set of pointers inside  source_archive_obj.
 *
 */
SYSTEM_STATUS SYSTEMUTIL_API_NSA_ReadArchiveInfo (const uint8_t* archive, uint32_t index,  SYSTEMUTIL_NSA_FILE_HEADER* file_data);


/** 
* \}
*/
/** 
  * \}
  */

#endif /* NSA_PARSER_H */
