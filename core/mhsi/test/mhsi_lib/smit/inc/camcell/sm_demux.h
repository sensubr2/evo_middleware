/*---------------------------------------------------------------------------
//
//	Copyright(C) SMIT Corporation, 2000-2010.
//
//  File	:	sm_demux.h
//	Purpose	:	demux driver
//	History	:
//				2005-11-22 created by pmy
//
---------------------------------------------------------------------------*/

#ifndef __SM_DEMUX_H
#define __SM_DEMUX_H

#include "sm_version.h"
#include "sm_tsp.h"

#ifdef  __cplusplus
extern "C" {
#endif

#define SM_SectionDataReceive   SM_DemuxNonEcmDataReceive
#define SM_DemuxReleaseSecBuf   SM_DemuxNonEcmBufRelease

unsigned long SM_DemuxEngineInit(engine_algorithm_t i_algorithm, engine_layer_t i_keyLadder);
unsigned long SM_DemuxEngineInitEx(engine_algorithm_t i_algorithm, engine_layer_t i_keyLadder,
                                   engine_rootkey_t i_rtk_src);
unsigned long SM_DemuxAuthKeySet(const unsigned char* i_pData,
								const unsigned long i_pDataLen,
								unsigned long i_isClear);
unsigned long SM_DemuxSessKeySet(const unsigned char* i_pData,
								const unsigned long i_pDataLen,
								unsigned long i_isClear);

unsigned long SM_DemuxDesScrambleKeySet(unsigned char* i_pKey, unsigned short i_ukeylength);
unsigned long SM_DemuxDesScrambleStart(void);
unsigned long SM_DemuxDesScrambleStop(void);

/*******************************************************************************
 * Description
 *    Set global options for demux
 *
 * Parameters                  	Description
 *   - i_optId					option id
 *   - i_value1			   	   	option value 1
 *   - i_value2			   	   	option value 2
 *
 * Returns:
 *   - DEMUX_ERROR_ARGUMENT   one or more argument are invalid
 *   - OK
 *
 * Notes
 *
 ******************************************************************************/
unsigned long SM_DemuxSetOptions(demuxOption_t		i_optId,
								unsigned long 		i_value1,
								unsigned long 		i_value2);


/*******************************************************************************
 * Description: Initializes module's internal structures
 *
 * Parameters:                    Description
 *
 * Returns:
 *   - DEMUX_ERROR_NO_RESOURCES	  not enough hardware resources to perform operation
 *   - OK
 *
 * Notes:
 *
 ******************************************************************************/
unsigned long SM_DemuxInit(void);


/*******************************************************************************
 * Description: Set a control word
 *
 * Parameters:              Description
 *   - i_controlWordId      ID of the control word.
 *   - i_isOdd              0=even control word, other=odd control word
 *   - i_controlWordMSB		The four more significant bytes of the control word.
 *   - i_controlWordLSB     The four least significant bytes of the control word.
 *
 * Returns:
 *   - DEMUX_ERROR_ARGUMENT   one or more argument are invalid
 *   - DEMUX_ERROR_INIT       demux has not inited
 *   - OK
 *
 * Notes:
 *
 ******************************************************************************/
unsigned long SM_DemuxControlWordSet(unsigned char i_controlWordId,
									 unsigned char i_isOdd,
									 unsigned long i_controlWordMSB,
									 unsigned long i_controlWordLSB);

unsigned long SM_DemuxControlWordSetEx(unsigned char i_controlWordId,
									   unsigned char i_isOdd,
									   unsigned long i_controlWordMSB,
									   unsigned long i_controlWordLSB,
									   CWAppProtectMode_t i_appCWMode);

//+++_s20121017,Jollen,add for support different ES use different descramble algorithm
unsigned long SM_DemuxControlWordSetEx2(unsigned char i_cw_slot,
                                        DescramblerAlg_t i_descramble_alg,
                                        unsigned char i_isOdd,
                                        unsigned char *i_pbControlWord,
                                        unsigned long i_nControlWordLen,
                                        CWAppProtectMode_t i_appCWMode);
//+++_e20121017

/*******************************************************************************
* Function:     SM_DemuxAesCbcIvSet
* Description:  Set IV data for AES_CBC descramble algorithm.
* Input:        i_isOdd - 0: EVEN IV, 1: ODD IV.
*               i_pIv   - pointer to the buffer that saving IV data.
* Output:       None
* Return:       OK  - if set IV data success.
*               !OK - if set IV data failed.
* Others:       None
*******************************************************************************/
unsigned long SM_DemuxAesCbcIvSet(unsigned char i_isOdd, const unsigned char *i_pIv);

/*******************************************************************************
* Function:     SM_DemuxTsOutDisable
* Description:  Disable CAM output TS stream.
* Input:        None.
* Output:       None.
* Return:       None.
* Others:       None
*******************************************************************************/
unsigned long SM_DemuxTsOutDisable(void);

/*******************************************************************************
* Function:     SM_DemuxTsOutEnable
* Description:  Enable CAM output TS stream.
* Input:        None.
* Output:       None.
* Return:       None.
* Others:       None
*******************************************************************************/
unsigned long SM_DemuxTsOutEnable(void);

/*******************************************************************************
 * Description: Set the matches and masks pattern of a filter
 *
 * Parameters:                Description
 *   - i_filterId          	  ID of the filter.
 *   - i_matchPattern         Section filter matches pattern.
 *   - i_maskPattern          Section filter masks pattern.
 *   - i_patternLength        Length of section filter matches and masks patterns.
 *
 * Returns:
 *   - DEMUX_ERROR_ARGUMENT   one or more argument are invalid
 *   - DEMUX_ERROR_INIT       demux has not inited
 *   - OK
 *
 * Notes:
 *
 ******************************************************************************/
unsigned long SM_DemuxFilterSet(unsigned char   	  i_filterId,
								const unsigned char*  i_matchPattern,
								const unsigned char*  i_maskPattern,
								unsigned char   	  i_patternLength);


/*******************************************************************************
 * Description: Associate a PID to a control word ID
 *
 * Parameters:             Description
 *   - i_pid               PID value of the stream to filter.
 *   - i_controlWordId     Control word ID to be associated to the streams to filter.
 *
 * Returns:
 *   - DEMUX_ERROR_ARGUMENT      one or more argument are invalid
 *   - DEMUX_ERROR_INIT          demux has not inited
 *   - DEMUX_ERROR_NO_RESOURCES  not enough hardware resources to perform operation
 *   - OK
 *
 * Notes:
 *
 ******************************************************************************/
unsigned long SM_DemuxPidControlWordSet(unsigned long i_pid,
										unsigned char i_controlWordId);


/*******************************************************************************
 * Description: Associate a PID to a set of filter ID's. It overwrites any
 *              previous association.
 *
 * Parameters:                Description
 *   - i_pid                  PID value of the stream to filter.
 *   - i_filterIdList         Filter ID's to be associated to the streams to filter.
 *   - i_filterIdLIstLength   Number of filter ID's to be associated to the streams to filter.
 *
 * Returns:
 *   - DEMUX_ERROR_ARGUMENT       one or more argument are invalid
 *   - DEMUX_ERROR_INIT           demux has not inited
 *   - DEMUX_ERROR_NO_RESOURCES   not enough hardware resources to perform operation
 *   - OK
 *
 * Notes:
 *
 ******************************************************************************/
unsigned long SM_DemuxPidFiltersSet(unsigned long  			i_pid,
									const unsigned char* 	i_filterIdList,
									unsigned char  			i_filterIdListLength);



/*******************************************************************************
 * Description: Add a set of filter ID's to the set of filter ID's currently
 *              associated to a PID. It does not overwrite previous association.
 *
 * Parameters:                Description
 *   - i_pid                  PID value of the stream to filter.
 *   - i_filterIdList         Filter ID's to be associated to the streams to filter.
 *   - i_filterIdLIstLength   Number of filter ID's to be associated to the streams to filter.
 *
 * Returns:
 *   - DEMUX_ERROR_ARGUMENT       one or more argument are invalid
 *   - DEMUX_ERROR_INIT           demux has not inited
 *   - DEMUX_ERROR_NO_RESOURCES   not enough hardware resources to perform operation
 *   - OK
 *
 * Notes:
 *
 ******************************************************************************/
unsigned long SM_DemuxPidFiltersAdd(unsigned long  			i_pid,
									const unsigned char* 	i_filterIdList,
									unsigned char  			i_filterIdListLength);


/*******************************************************************************
 * Description: Remove a set of filter ID's from the set of filter ID's
 *              currently associated to a PID.
 *
 * Parameters:                    Description
 *   - i_pid                      PID value of the stream to filter.
 *   - i_filterIdList             Filter ID'S to be removed from the set of
 *                                filter ID's associated to the stream to
 *                                filter.
 *   - i_filterIdLIstLength       Number of filter ID's to be removed from
 *                                the set of filter ID's associated to the
 *                                stream to filter.
 *
 * Returns:
 *   - DEMUX_ERROR_ARGUMENT       one or more argument are invalid
 *   - DEMUX_ERROR_INIT           demux has not inited
 *   - DEMUX_ERROR_PID_NOT_SET    PID value was not previously set
 *   - OK
 *
 * Notes:
 *
 ******************************************************************************/
unsigned long SM_DemuxPidFiltersRemove(unsigned long  		i_pid,
									   const unsigned char* i_filterIdList,
									   unsigned char  		i_filterIdListLength);


/*******************************************************************************
 * Description: Set filtering options for a stream.
 *
 * Parameters:                  Description
 *   - i_pid                    PID value of the stream to filter.
 *   - i_optId					option id
 *   - i_value1			   	   	option value 1
 *   - i_value2			   	   	option value 2
 *
 * As CSA version 2.0,April 2002
 * The conformance mechanism shall be activated or not depending on the value
 * of CA_scrambling_descriptor coding is summarised below:
	Tag value = 0x65
	Tag length = 0x01
	Scrambling mode = 0x01		conformance mechanism activated
	Scrambling mode = 0x02		conformance mechanism not activated
 * If this CA_scrambling_descriptor is not present in the PMT,the conformance mechanism
 * shall be activated.
 *
 * Returns:
 *   - DEMUX_ERROR_ARGUMENT   	 one or more argument are invalid
 *   - DEMUX_ERROR_INIT          demux has not inited
 *   - DEMUX_ERROR_PID_NOT_SET   PID value was not previously set
 *   - OK
 *
 * Notes:
 *
 ******************************************************************************/
unsigned long SM_DemuxPidOptionsSet(unsigned long 	i_pid,
									pidOption_t 	i_optId,
									unsigned long 	i_value1,
									unsigned long 	i_value2);


/*******************************************************************************
 * Description: Start filtering of one stream
 *
 * Parameters:                    Description
 *   - i_pid                      PID value of the stream to filter.
 *
 * Returns:
 *   - DEMUX_ERROR_ARGUMENT   		one or more argument are invalid
 *   - DEMUX_ERROR_INIT         	demux has not inited
 *   - DEMUX_ERROR_PID_NOT_SET  	PID value was not previously set
 *   - OK
 *
 * Notes:
 *
 ******************************************************************************/
unsigned long SM_DemuxPidStart(unsigned long i_pid);


/*******************************************************************************
 * Description: Stop filtering of one stream
 *
 * Parameters:                    Description
 *   - i_pid                      PID value of the stream to filter.
 *
 * Returns:
 *   - DEMUX_ERROR_ARGUMENT   		one or more argument are invalid
 *   - DEMUX_ERROR_INIT             demux has not inited
 *   - DEMUX_ERROR_PID_NOT_SET      PID value was not previously set
 *   - OK
 *
 * Notes:
 *
 ******************************************************************************/
unsigned long SM_DemuxPidStop(unsigned long i_pid);



/*******************************************************************************
 * Description: Remove a PID. After this call, if it is necessary to filter
 *              this stream again, they must be set again (using:
 *              SM_DemuxPidFiltersSet or SM_DemuxPidFiltersAdd)
 *
 * Parameters:                    Description
 *   - i_pid                      PID value of the stream to be removed.
 *
 * Returns:
 *   - DEMUX_ERROR_ARGUMENT   		one or more argument are invalid
 *   - DEMUX_ERROR_INIT             demux has not inited
 *   - DEMUX_ERROR_PID_NOT_SET      PID value was not previously set
 *   - OK
 *
 * Notes:
 *
 ******************************************************************************/
unsigned long SM_DemuxPidRemove(unsigned long i_pid);

//+++_s20121114,Jollen,add for merge primary PID & secondary PID
/*******************************************************************************
* Function:    SM_DemuxMergePid
* Description: Merge secondary PID value to primary PID value.
* CallS:       hal_tsp1_merge_pid
* Called by:   APP
* Input:       i_prim_pid      - primary PID value.
*              i_secondary_pid - secondary PID value.
*              i_cc_mode       - continue counter mode, can be one of the 
*                                following value:
*                                MERGED_CONTINUE_COUNTER_MODE,
*                                SEPARATE_CONTINUE_COUNTER_MODE,
* Output:      None
* Return:      HAL_TSP_ERROR_NO_RESOURCES - if no free PID merge register.
*              HAL_TSP_ERROR_ARGUMENT     - if i_cc_mode is invalid.
*              OK                         - if execute successfully.
* Notice:      None.
*******************************************************************************/
unsigned long SM_DemuxMergePid(unsigned long i_prim_pid,
                               unsigned long i_secondary_pid,
                               ContinueCounterMod_t i_cc_mode);

/*******************************************************************************
* Function:    SM_DemuxUnMergePid
* Description: Un-merge secondary PID & primary PID.
* CallS:       hal_tsp1_unmerge_pid
* Called by:   APP
* Input:       i_prim_pid      - primary PID value.
* Output:      None
* Return:      HAL_TSP_ERROR_ARGUMENT    - if i_prim_pid is NULL.
*              HAL_TSP_ERROR_PID_NOT_SET - if i_prim_pid is not set.
*              OK                        - if execute successfully.
* Notice:      None.
*******************************************************************************/
unsigned long SM_DemuxUnMergePid(unsigned long i_prim_pid);
//+++_e20121114

/*******************************************************************************
 * Description: Release common section data in the section buffer.
 * Parameters: None
 * Returns:      None
 * Notes:        This API should be called when user called SM_DemuxNonEcmDataReceive to get a section
 *                   data, and user do not use it anymore.
 ******************************************************************************/
void SM_DemuxNonEcmBufRelease(void);

/*******************************************************************************
 * Description: Release ECM data in the ECM buffer.
 * Parameters: None
 * Returns:      None
 * Notes:        This API should be called when user called SM_DemuxEcmDataReceive to get an ECM data,
                     and user do not use the ECM data anymore.
 ******************************************************************************/
void SM_DemuxEcmBufRelease(void);

/*******************************************************************************
 * Description: Get an ECM data from ECM buffer(get the ECM's start address in the 
 *                    ECM buffer).
 * Parameters: o_pid                      - PID value of the returned packet or section
 *                    io_Address              - As input parameter: a pointer to a char type pointer
 *                                                  - As output parameter: the start address of an ECM.
 *                    io_dataBufferLength - As input parameter: max size of buffer
 *                                                     As output parameter: received data length
 *                    i_timeout                 - wait timeout(unit: ms), 0 is no wait, -1 is infinite
 *
 * Returns:      DEMUX_ERROR_INIT
 *                   DEMUX_ERROR_ARGUMENT
 *                   OK
 *
 * Notes:        1. Call this API and get an ECM data, use 2 times cpoy operation, do
 *                      not need any exteral buffer.
 *                  2. If APP has finished process the ECM data, and do not use the data 
 *                      anymore, user must call the API:SM_DemuxEcmBufRelease to release the
 *                      ECM data in ECM buffer.
 ******************************************************************************/
unsigned long SM_DemuxEcmDataReceive(unsigned long *io_Pid,
     								 unsigned char **io_Address,
     								 unsigned long *io_Length,
     								 unsigned long i_timeout);

/*******************************************************************************
 * Description: Get a common section data from section buffer, get the section's address in the 
 *                    section buffer.
 * Parameters: o_pid                      - PID value of the returned packet or section
 *                    io_Address              - As input parameter: a pointer to a char type pointer
 *                                                  - As output parameter: the start address of a section.
 *                    io_dataBufferLength - As input parameter: max size of buffer
 *                                                     As output parameter: received data length
 *                    i_timeout                 - wait timeout(unit: ms), 0 is no wait, -1 is infinite
 *
 * Returns:      DEMUX_ERROR_INIT
 *                   DEMUX_ERROR_ARGUMENT
 *                   OK
 *
 * Notes:        1. Call this API and get a common section data, use 2 times cpoy operation, do
 *                      not need any exteral buffer.
 *                  2. If APP has finished process the section data, and do not use the section data 
 *                      anymore, user must call the API:SM_DemuxNonEcmBufRelease to release the
 *                      section data in section buffer.
 ******************************************************************************/
unsigned long SM_DemuxNonEcmDataReceive(unsigned long *io_Pid,
          							    unsigned char **io_Address,
          							    unsigned long *io_Length,
          							    unsigned long i_timeout);

/*******************************************************************************
 * Description: Get an ECM section from ECM buffer, if ICAM is used, call this function will get an 
 *                   ICAM ECM, if not use ICAM, then get a common ECM section.
 * Parameters: o_pid                      - PID value of the returned packet or section
 *                    o_dataBuffer           - Pointer to the buffer where received data will be stored
 *                    io_dataBufferLength - As input parameter: max size of buffer
 *                                                     As output parameter: received data length
 *                    i_timeout                 - wait timeout(unit: ms), 0 is no wait, -1 is infinite
 *
 * Returns:      DEMUX_ERROR_INIT
 *                   DEMUX_ERROR_ARGUMENT
 *                   OK
 *
 * Notes:         Call this API and get an ECM data, use 3 times cpoy operation.
 *
 ******************************************************************************/
unsigned long SM_DemuxEcmDataGet(unsigned long *o_pid, unsigned char *o_dataBuffer,
								 unsigned long *io_dataBufferLength, unsigned long i_timeout);

/*******************************************************************************
 * Description: Get a packet or a section from a PID
 *
 * Parameters:                    Description
 *   - o_pid                      PID value of the returned packet or section
 *   - o_dataBuffer               Pointer to the buffer where received data will
 *                                be stored
 *   - io_dataBufferLength        As input parameter: max size of buffer
 *                                As output parameter: received data length
 *	 - i_timeout				  wait timeout(unit: ms), 0 is no wait, -1 is infinite
 *
 * Returns:
 *   - DEMUX_ERROR_ARGUMENT   		one or more argument are invalid
 *   - DEMUX_ERROR_INIT             demux has not inited
 *   - DEMUX_ERROR_NO_RESOURCES     not enough hardware resources to perform operation
 *   - OK
 *
 * Notes:
 *
 ******************************************************************************/
unsigned long SM_DemuxDataGet(unsigned long *o_pid,
							  unsigned char *o_dataBuffer,
							  unsigned long *io_dataBufferLength,
							  unsigned long i_timeout);


/*******************************************************************************
 * Description: Trace demux statistics,register stat, etc.
 *
 * Parameters:                    Description
 *   - i_mask                     trace mask value
 *
 * Notes:
 *
 ******************************************************************************/
void SM_DemuxTrace(unsigned long i_mask);

unsigned long SM_DemuxKeyladderSet(unsigned char i_bKeyLadder, unsigned long i_dwAlgorithm,
						 unsigned long i_dwKeyLevel, const unsigned char* i_pbEk);


/************************************************************
* Parameters:
*    i_dwOpt		Reserve
************************************************************/
unsigned long SM_DemuxDeObfuscation(unsigned long i_dwOpt);

unsigned long SM_DemuxDeObfuscationEx(unsigned char i_bObfIk, unsigned char i_bObfSb,
								    unsigned char* i_pbEk0, unsigned long i_dwEk0Len,
								    unsigned char* i_pbSk0, unsigned long i_dwSk0Len,
								    unsigned long i_dwEdSel, unsigned char i_bBlkMode);

unsigned long SM_DemuxNonceCheck(unsigned long i_dwArith, unsigned long i_dwEdSel,
										unsigned char* i_pbEk, unsigned long i_dwEkLen,
										unsigned char* i_pbNce, unsigned long i_dwNceLen,
										unsigned char* o_pbDO, unsigned long *o_pdwDoLen);

/*******************************************************************************
* Function:     SM_Kl3SetEnLpk
* Description:  Set encrypted LPK data of KL3 function.
* Input:        i_enlpk - pointer to the buffer that saving encrypted LPK data.
* Output:       None.
* Return:       OK  - if set LPK data successed.
*               !OK - if set LPK data failed.
* Others:       None
*******************************************************************************/
unsigned long SM_Kl3SetEnLpk(unsigned char *i_enlpk);

/*******************************************************************************
* Function:     SM_Kl3Decrypt
* Description:  Start decrypt function of KL3.
* Input:        i_iv       - pointer to the buffer that saving IV data for TDES CBC mode.
*               i_eData    - pointer to the buffer that saving encrypted message.
*               i_eDataLen - length of the encrypted message.
* Output:       o_Data - pointer to the buffer that to save decrypted plain text.
* Return:       OK  - if decrypt process successed.
*               !OK - if decrypt process failed.
* Others:       None
*******************************************************************************/
unsigned long SM_Kl3Decrypt(unsigned char *i_iv, 
                            unsigned char *i_eData, 
                            unsigned long i_eDataLen, 
                            unsigned char *o_Data);

unsigned long SM_EmmSwMatchInit(void);
unsigned long SM_EmmSwMatchSet(unsigned char i_bInfoIndex,
								 unsigned char i_bAddrLen,
								 unsigned char *i_pbAddr);

//Private EMM Filter APIs
unsigned long SM_PrivateEmmFltCallbackFuncRegister(private_emm_callback_func_t i_func);

/*******************************************************************************
*Function:      SM_PrivateEmmFltInit
*Description:   Init EMM filter
*Input:         i_emmbuf_cnt  - Total EMM buffer count defined by user
*Output:        none
*Return:
*               OK
*               HAL_TSP_ERROR_NO_RESOURCES - if create emm buffer failed       
* Notice:      	1.For nds/comvenient emm filtering used. 
*******************************************************************************/								 
unsigned long SM_PrivateEmmFltInit(unsigned long i_emmbuf_cnt);

/*******************************************************************************
*Function:      SM_PrivateEmmFltSet
*Description:   Set EMM filter for NDS/Comvenient EMM filtering
*Input:         i_emmflt - the pointer to the EMM filters config structure
*Output:        none
*Return:
*			   HAL_TSP_ERROR_NULL_POINTER - if i_emmflt is null pointer
*              HAL_TSP_ERROR_ARGUMENT     - if error argument
*              HAL_TSP_ERROR_OVERFLOW     - if number of filters overflow
*              OK
* Notice:      1.For NDS/Comvenient emm filtering used.
*******************************************************************************/								 
unsigned long SM_PrivateEmmFltSet(private_emmflt_t *i_emmflt);

/*******************************************************************************
*Function:      SM_PrivateEmmFltStart
*Description:   Start private EMM filter
*Input:         none
*Output:        none
*Return:
*              OK                               - if start private emm filter ok
*			   HAL_TSP_ERROR_EMM_FILTER_NOT_INIT- if private emm filter not init.
* Notice:      1.For comvenient emm filtering used.
*******************************************************************************/
unsigned long SM_PrivateEmmFltStart(void);

/*******************************************************************************
*Function:      SM_PrivateEmmFltStop
*Description:   Stop EMM filtering
*Input:         none
*Output:        none
*Return:
*              OK                              
* Notice:      1.For NDS/Comvenient emm filtering used.
*              2.Driver delete all the EMMs that it already received but not 
*                notified to the verifier
*******************************************************************************/
unsigned long SM_PrivateEmmFltStop(void);

/*******************************************************************************
*Function:      SM_PrivateEmmRecv
*Description:   Get a private emm data from emm buffer
*Input:         none
*Output:        *io_buf - real emm data address
*Return:
*			   HAL_TSP_ERROR_NULL_POINTER - if io_buf is null pointer
*              HAL_TSP_ERROR_NO_RESOURCES - if emm buffer is empty
*              OK                       - if receive emm ok
* Notice:      1.For nds/comvenient emm filtering used.
*******************************************************************************/								 
unsigned long SM_PrivateEmmRecv(unsigned char **io_buf);

/*******************************************************************************
*Function:      SM_PrivateEmmBufRelease
*Description:   release target emm
*Input:         i_emmbuf - emm buf for release
*Output:        none
*Return:
*			   HAL_TSP_ERROR_NULL_POINTER - if i_emmbuf is null pointer
*              HAL_TSP_ERROR_OVERFLOW     - if emm buffer not find
*              OK                      
* Notice:      1.This API should be called after application get an emm data
*                from emm buffer and do not use it anymore
*              2.For nds/comvenient emm filtering use.
*******************************************************************************/
unsigned long SM_PrivateEmmBufRelease(unsigned char *i_emmbuf);

/*******************************************************************************
*Function:      SM_PrivateEmmBufCleanup
*Description:   clean up emmbuf list
*Input:         none
*Output:        none
*Return:
*              OK                       
* Notice:      none.
*******************************************************************************/
unsigned long SM_PrivateEmmBufCleanup(void);

#ifdef  __cplusplus
}
#endif

#endif // __SM_DEMUX_H
