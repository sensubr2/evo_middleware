/*
 *					NOTICE
 *
 * This source code is protected by copyright laws,
 * international copyright, patents, trade secrets and other
 * intellectual property rights.
 *
 * Except otherwise specified in the relevant written license
 * agreement duly executed between you and EXPWAY S.A., EXPWAY
 * S.A. shall retain all right, title, interest, ownership and
 * intellectual property rights in and to this source code.
 *
 * Whatever the rights granted to you in the license agreement,
 * you shall not, in any case, modify or create derivative
 * works of this source code in whole or part.
 *
 * You shall be responsible to take any appropriate security
 * measures to avoid such unauthorized actions.
 *
 * The present notice shall not be removed from the present
 * file nor altered.
 *
 * (c) EXPWAY S.A. - 2005
 */



/** Codec Factory support.
 * @file   EwDecoderCodec.h
 *******************************************************************************/
#ifndef EWDECODERCODEC_H
#define EWDECODERCODEC_H
/*******************************************************************************
 * Includes
 *******************************************************************************/
#include "EwPrimitives.h"
#include "EwDecoderInterface.h"

/*******************************************************************************
 * Defines
 *******************************************************************************/

/* EwDecoderHandler is decoder's handler. 
 * For more information, see 'EwDecoderInterface.h'
 * typedef void* EwDecoderHandler;
 */
/** CodecHandler is a pointer to the structure that contains the implementation
 * internal data.
 * The client should define a structure that will contain all user data to be used
 * by each codec's method. For example, this structure could contains initializing 
 * parameters. This structure should be created by the codec's constructor, and the pointer 
 * to the structure shall be returned to the decoder.
 * Further, this 'CodecHandler' will be passed as an argument with each decoder's call to 
 * client's codec implmentation.
 */
typedef void* CodecHandler;

/** EwDecoderCodec.
 * To define the decoding part of the codec and register it to the decoder further, 
 * you should create an instance of structure EwDecoderCodec.
 * The structure EwDecoderCodec contains the full URI name of the codec and
 * a group of the methods that define the codec's behavior.
 * When you have implemented all codec's methods, you should fill your instance of
 * with the pointers to the methods that implement the decoding procedure.
 */
typedef struct _EwDecoderCodec{
	/** Is codec contextual.
	 *		The flag indicates is implemented codec is contextual or not.
	 * Decoder uses this flag to manage correctly contextual codecs. 
	 * Please, always define correct value for this field.
	 *		If codec is contextual, the events 'startSkippablePart' and 'endSkippablePart'
	 * are generated for the codec.
	 */
	EwBool		bContextual;

	/** URI name of the codec.
	 * The same name should be mentioned in the decoder init instance.
	 * URI name allows to map the codec implmentation to types described 
	 * in 'decoderinit' structure.
	 */
	char* szCodecURIName;

	/** Constructor.
	 * The decoder provides the parameters that initialize the codec instance.
	 * The parameters are received from the 'decoderinit' instance.
	 * @param pParameters - pointer to a byte buffer containing the parameters.
	 * @param ulParametersLength - size of the byte buffer containing the parameters.
	 */
	CodecHandler(*createCodecInstance)(EwChar* pParameters, unsigned long ulParametersLength);

	/** Decoding method.
	 * The decoder provides pointer to the memory block that contains the data to be decoded.
	 * As result of the decoding, the method should create a structure that contains the decoded data,
	 * and provides an integer value to identify the type of the decoded data.
	 * The decoded data should be provided to the decoder an output buffer which must be allocated 
	 * by the codec's implmentation.
	 * When the decoder does not need the output data buffer, it frees it with the call of the method freeOutputBuffer().
	 * @param handler		- pointer to the codec instance.
	 * @param pBitstream	- pointer to the bitstream structure.
	 * @param pOutputData	- pointer to the pointer to a memory block that contains the decoded data. 
	 *			The output buffer must be allocated by the implementation of the codec.
	 *			The decoder transfers the pointer to the output buffer to Payload Listener implementation.
	 * @param pNativeType   - pointer to an native type identificator. The decoder transfers this identificator to Payload Listener.
	 */
	int(*decode)(CodecHandler handler,		/*in*/
				EwDecoderHandler pDecoder,	/*in*/
				void** pOutputData,			/*out*/
				int* pNativeType			/*out*/
				);

	/** Free output buffer.
	 * The decoder calls this method when it does not use anymore the output buffer 
	 * allocated by the codec in the method decode().
	 * @param handler		- pointer to the codec instance.
	 * @param pOutputBuffer - pointer to output buffer.
	 */
	int(*freeOutputBuffer)(CodecHandler handler, void* pOutputBuffer);

	/**	
	 * This method will be called each time the decoder starts a new FU.
	 *	It can be used to init the codec for a new FU 
	 *	( e.g. perform a reset of the codec, or flush current buffers )	 
	 * If you need to reinitialize your codec, you should execute all initializing 
	 * actions here.
	 * @param handler - pointer to the codec instance.
	 */
	int(*newFU)(CodecHandler handler);

	/** Called on start of a skippable part.
	 * This method is called each time the decoder enters in a skippable part.
	 * This method shall be used to reinit decoding procedure if needed. 
	 * It shall be used for instance by contextual codecs whose decoding 
	 * procedure depends of the previous context.
	 * @param handler - pointer to the codec instance.
	 */
	int(*startSkippablePart)(CodecHandler handler);

	/**	Called on end of a skippable part.
	 * This method will be called each time the decoder ends a skippable part.
	 * @param handler - pointer to the codec instance.
	 */
	int(*endSkippablePart)(CodecHandler handler);
	
	/** Destructor.
	 * The method 'release' is called by the decoder when the decoder must be 
	 * free.
	 * @param handler - pointer to the codec instance.
	 */
	int(*release)(CodecHandler handler);
}EwDecoderCodec;


/** Codec registration method.
 * This method registers a defined decoding codec into the decoder.
 * The mapping between a type and the codec is defined in the 'decoder init' instance, that
 * is interpreted by the decoder.
 * @param handler - decoder instance handler.
 * @param decodingCodec - the defined decoding codec.
 * @return EwInt - EW_OK, if codec has been registered successfully,
 *				 - EW_INVALID_ARGUMENT, if one of argument is invalid,
 *				 - EW_NOT_ENOUGH_MEMORY, if decoder can't allocate new memory block.
 */
EwInt EwDecoderRegisterCodec(EwDecoderHandler handler, EwDecoderCodec* decodingCodec);

/** Remove all registered codecs.
 * All registered codecs are not used any more by the decoder, but not destroyed.
 */
void EwDecoderRemoveAllCodecs(EwDecoderHandler handler);

/** Remove one particular codec, with designed name.
 *  Removed codec is not any more used by the decoder but not destroyed.
 *  @return - 'true', if codec with designed name is found, else it returns 'false'.
 */
EwBool EwDecoderRemoveCodec(EwDecoderHandler handler, EwChar* szCodecURIName);

/** Read one byte.
 * Reads 'nbits' number of bits from the bitstream and changes the position in the bitstream 
 * for 'nbits' number. The number of bits does not exceed 8.
 * @param handler - the pointer to the bitstream structure provided in the 'decode' method.
 * @param nbits - the number of bits to read from the bitstream(1..8).
 * @return - an unsigned integer. 
 */
unsigned int read(EwDecoderHandler handler, int nbits);

/** Read one bit.
 * Reads one bit from the bitstream and changes the position in the bistream.
 * @param handler - the pointer to the bitstream structure provided in the 'decode' method.
 */
unsigned int readBit(EwDecoderHandler handler);

/**
 * Return the current decoding position in the bitstream. This method shall be
 * used in case of contextual codec. In certain cases, the method decode can
 * call several times for the same datas.
 */
unsigned int getBitstreamPosition(EwDecoderHandler handler);
#endif






