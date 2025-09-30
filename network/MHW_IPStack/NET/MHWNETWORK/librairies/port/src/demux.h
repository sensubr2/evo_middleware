/*
 * Copyright (c) 2005 Koninklijke Philips Electronics N.V. All rights reserved.
 * Reproduction in whole or in part is prohibited without the written consent
 * of the copyright owner.
 *
 * This source code and any compilation or derivative thereof is the proprietary
 * information of Koninklijke Philips Electronics N.V. and is confidential in
 * nature. Under no circumstances is this software to be combined with any open
 * source software or shared source licensing regime in any way without the
 * express written permission of Koninklijke Philips Electronics N.V.
 *
 *
 * This interface is a very low-level interface to inject MPEG2 TS in a demultiplexer.
 *
 * NB: demultiplexer in which data are injected is hard coded.
 *
 */

 
/*
 * Demux_Init
 *
 * This function init the demux injection driver and returns the address  of the
 * non cached partition and alignement constraints for the buffer used for TS
 * injection TS using Demux_WriteTS() function:
 * - pBuffer address must be aligned with *AddressAlignementInBytes
 * - SizeinBytes must be a multiple of *SizeAlignementInBytes (typicaly 188)
 *  
 * This function also returns the partition size in Bytes (*PartitionSizeinBytes)
 *
 */
char *  Demux_Init(
    unsigned int *PartitionSizeinBytes,
 	unsigned int *AddressAlignementInBytes,
 	unsigned int *SizeAlignementInBytes
 	);
 	
/*
 * Demux_Terminate
 *
 * This function close the demux injection driver
 *
 */

void  Demux_Terminate(char * Partition);

/*
 * Demux_WriteTS
 *
 * This function allows the caller to inject MPEG2 transport packets in the
 * MHW DEMUX device instance 0
 *
 * Input Parameters:
 * - pBuffer: address of the buffer to inject
 * - SizeinBytes: size in bytes of the buffer to inject
 * - TimeOutInMs: timeout in ms ( 0 means that this function will block until the
 *                                injection is completed )
 *
 * the caller MUST fulfill the following conditions:
 * - pBuffer address must be aligned with AddressAlignementInBytes returned
 *   by Demux_Init()
 * - SizeinBytes must be a multiple of SizeAlignementInBytes returned
 *   by Demux_Init()
 * - pbuffer must be in a non cached partition.
 *
 * with the MHW_DEMUX_DEBUG option, this pre-conditions will be checked (-2
 * returned if not fullfilled), but without the option no check is performed
 * by the library and in this case behaviour is undefined.
 *
 * Outputs:
 * - *SizeInBytes: indicates the number of effectively sent bytes (may be different
 *                 from the given one if the timeout expired)
 *
 * Returned Value:
 *  0 : the whole buffer has been injected in the demux
 * -1 : timeout reached (if blocking mode - refer to Demux_SetWriteMode) *SizeInBytes
 *      indicates the number of effectively sent bytes
 * -2 : bad parameter (only if the library has been compiled with MHW_DEMUX_DEBUG
 *      option)
 *
 */ 	 
int Demux_WriteTS(char *pbuffer, unsigned int *SizeinBytes, unsigned int TimeOutInMs);
