/* 
   Copyright (c) NDS Limited 2005 
   P R O P R I E T A R Y  & C O N F I D E N T I A L 
   The copyright of this code and related documentation together with 
   any other associated intellectual property rights are vested in 
   NDS Limited and may not be used except in accordance with the terms 
   of the licence that you have entered into with NDS Limited. 
   Use of this material without an express licence from NDS Limited 
   shall be an infringement of copyright and any other intellectual 
   property rights that may be incorporated with this material. 
*/

#ifndef _PMT_H_
#define _PMT_H_

/**
 * 
 * @file   pmt.h
 * @author Ariel Zentner
 * @date   Tue Jan 16 16:28:49 2007
 * 
 * @brief  pmt manipulation
 * 
 * 
 */


#define MAX_PMT_SIZE    1024	/*!< @brief max serialized pmt size */
#define MAX_FILE_NAME   100 /*!< @brief max length of file name for config file (usually "TC.CFG")
			      and stream file, including full path */

/** @brief pmt structure */
typedef struct _TEST_PMT_DATA
{
    unsigned int    	v_tpid;      /*!< @brief video pid */
    unsigned int 	video_type;  /*!< @brief video encoding type */
    unsigned int    	a_tpid;      /*!< @brief audio pid */
    unsigned int 	audio_type;  /*!< @brief audio encoding type */
    unsigned int    	p_tpid;      /*!< @brief pcr pid */
    unsigned int    	c_tpid;      /*!< @brief CA (ecm) pid */
} TEST_PMT_DATA;


/** 
 * @brief convert PMT struct to string
 * 
 * @param[in] p_pmt
 * @param[out] pmt_string {SIZENULL SIZECONST(MAX_PMT_SIZE)}
 * 
 * @return pointer to the serialized string {HANDLE}
 */
char *PMT_Serialize(const TEST_PMT_DATA *p_pmt, char *pmt_string);

/** 
 * @brief convert PMT string to struct
 * 
 * @param[in] pmt_str {SIZENULL SIZECONST(MAX_PMT_SIZE)}
 * @param[out] p_pmt deserialized struct
 * 
 * @return pointer to the deserialized struct, NULL if failed. {HANDLE}
 */
TEST_PMT_DATA *PMT_Deserialize(const char *pmt_str, TEST_PMT_DATA *p_pmt);

/** 
 * @brief In cases that metadata files do not contain valid PMT data,
 * or when using a live stream and PMT can not be captured, we use a TC.CFG
 * file instead.
 * 
 * @param[in] config_file_name {SIZENULL SIZECONST(MAX_FILE_NAME)}
 * @param[out] stream_name {SIZENULL SIZECONST(MAX_FILE_NAME)}
 * @param[out] p_pmt will hold deserialized pmt struct
 * 
 * @return pointer to the deserialized struct, NULL if failed. {HANDLE}
*/
TEST_PMT_DATA * PMT_ReadFromFile(const char 	*config_file_name,
				 char 		*stream_name,
				 TEST_PMT_DATA 	*p_pmt);



/** 
 * @brief In cases that metadata files do not contain valid PMT data,
 * or when using a live stream and PMT can not be captured, we use a TC.CFG
 * file instead.
 * 
 * @param[in]  stream_name {SIZENULL SIZECONST(MAX_FILE_NAME)}
 * @param[in] p_pmt will hold deserialized pmt struct
 * 
*/
void PMT_WriteToFile(const char 	*stream_name,
				TEST_PMT_DATA 	*p_pmt);

#endif /* _PMT_H_ */
