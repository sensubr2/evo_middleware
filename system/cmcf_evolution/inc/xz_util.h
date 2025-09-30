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
/** \defgroup XZ

 */

/** \addtogroup XZ
  * \{
  */

#ifndef XZ_UTIL_H_
#define XZ_UTIL_H_

#include <stdint.h>

#include <system_common.h>

#ifdef __cplusplus
extern  "C"
{
#endif

/*!< \brief xz Return status definition */
#define XZ_STATUS_OK          (SYSTEM_MAKE_COMPONENT_STATUS(XZ_COMP_ID, 1, SEVERITY_NONE, 0))/*!< Status to indicate, that the request was executed successfully. */
#define XZ_STATUS_NOT_OK      (SYSTEM_MAKE_COMPONENT_STATUS(XZ_COMP_ID, 1, SEVERITY_WARNING, 0))/*!< Status to indicate, that the request was not executed successfully. */
#define XZ_STATUS_ERROR       (SYSTEM_MAKE_COMPONENT_STATUS(XZ_COMP_ID, 1, SEVERITY_SEVERE, 0))/*!< An unexpected error occurred. */

/******************************************************************************
 *  Function Name : XZ_API_UncompressFile
 *****************************************************************************/
 /**
 *  @brief          This interface uncompresses the input file.
 *  @param[in]  input_file        - absolute path of the input file
 *  @param[in]  output_file       - absolute path of the output file
 *
 *  @return #XZ_STATUS_OK on successful de-compression.
 *          #XZ_STATUS_ERROR on failure.
 *  @note
 *
 *  !!!...WARNING...!!!
 *
 * 1. Currently for evolution stack, this function supports BFS calls ONLY.
 * 2. Before calling this function, the source & destination file must be closed.
 *
 * @code
 *
 * uint8_t   *infile = "/tmp/compressed_file.xz";
 * uint8_t   *outfile = "/tmp/un_compressed_file.txt";
 *
 * if(XZ_STATUS_OK != XZ_API_UncompressFile(infile, outfile))
 * {
 *    // handle error
 * }
 *
 * @endcode
 **/
SYSTEM_STATUS XZ_API_UncompressFile(uint8_t                *input_file,
                                      uint8_t                *output_file);


/** @} */

#ifdef __cplusplus
};
#endif
/**
  * \}
  */

/**
  * \}
  */

#endif         /* XZ_UTIL_H_ */
