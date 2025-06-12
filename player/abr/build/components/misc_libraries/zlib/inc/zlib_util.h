/*
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#ifndef ZLIB_UTIL_H_
#define ZLIB_UTIL_H_

#include <stdint.h>

#include <system_common.h>

#ifdef __cplusplus
extern  "C"
{
#endif

#define ZLIB_STATUS_OK          (SYSTEM_MAKE_COMPONENT_STATUS(ZLIB_COMP_ID, 1, SEVERITY_NONE, 0))
#define ZLIB_STATUS_NOT_OK      (SYSTEM_MAKE_COMPONENT_STATUS(ZLIB_COMP_ID, 1, SEVERITY_WARNING, 0))
#define ZLIB_STATUS_ERROR       (SYSTEM_MAKE_COMPONENT_STATUS(ZLIB_COMP_ID, 1, SEVERITY_SEVERE, 0))

/**
 *  @brief  Enumeration specifying different modes of compression.
 */
typedef enum zlib_compress_mode
{
    ZLIB_COMPRESS_MODE_UNDEF                   = 0x00000000,  /**< Enum undef value to validate */
    ZLIB_COMPRESS_MODE_NO_COMPRESSION          = 0x00000001,  /**< No Compression */
    ZLIB_COMPRESS_MODE_BEST_SPEED              = 0x00000002,  /**< Do the Compression with best speed */
    ZLIB_COMPRESS_MODE_BEST_COMPRESSION        = 0x00000003,  /**< Do the Compression with best compression */
    ZLIB_COMPRESS_MODE_DEFAULT                 = 0x00000004,  /**< Do the default Compression */
    ZLIB_COMPRESS_MODE_LAST_VALUE              = 0xFFFFFFFF   /**< Enum last value to validate */
}ZLIB_COMPRESS_MODE;

/******************************************************************************
 *  Function Name : ZLIB_API_CompressFile
 *****************************************************************************/
 /**
 *  @brief          This interface compresses the input file.
 *
 *  @param[in]  input_file       - absolute path of the input file
 *  @param[in]  compress_mode    - input specifying mode of compression
 *  @param[in]  output_file      - absolute path of the output file
 *
 *  @return #ZLIB_STATUS_OK on successful compression.
 *          #ZLIB_STATUS_ERROR on failure.
 *
 *  @warning: This function takes HUGE MEMORY OF 16K on the stack.
 *
 * @code
 *
 * uint8_t   *infile = "/tmp/file_to_compress.txt";
 * uint8_t   *outfile = "/tmp/compressed_file.tar";
 *
 * if(ZLIB_STATUS_OK != ZLIB_API_CompressFile(infile, outfile,ZLIB_COMPRESS_MODE_BEST_COMPRESSION))
 * {
 *    // handle error
 * }
 *
 * @endcode
 **/
SYSTEM_STATUS ZLIB_API_CompressFile(uint8_t                *input_file,
                                    uint8_t                *output_file,
                                    ZLIB_COMPRESS_MODE     compress_mode);


/******************************************************************************
 *  Function Name : ZLIB_API_UncompressFile
 *****************************************************************************/
 /**
 *  @brief          This interface uncompresses the input file.
 *  @param[in]  input_file        - absolute path of the input file
 *  @param[in]  output_file       - absolute path of the output file
 *
 *  @return #ZLIB_STATUS_OK on successful de-compression.
 *          #ZLIB_STATUS_ERROR on failure.
 *
 * @code
 *
 * uint8_t   *infile = "/tmp/compressed_file.tar";
 * uint8_t   *outfile = "/tmp/un_compressed_file.txt";
 *
 * if(ZLIB_STATUS_OK != ZLIB_API_UncompressFile(infile, outfile))
 * {
 *    // handle error
 * }
 *
 * @endcode
 **/
SYSTEM_STATUS ZLIB_API_UncompressFile(uint8_t                *input_file,
                                      uint8_t                *output_file);


/** @} */

#ifdef __cplusplus
};
#endif

#endif         /* ZLIB_UTIL_H_ */


