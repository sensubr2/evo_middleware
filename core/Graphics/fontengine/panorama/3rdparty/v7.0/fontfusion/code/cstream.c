/*
	$Header: /home/archive/FontFusion/FontFusion/core/cstream.c,v 1.16 2012/01/19 21:11:59 sflynn Exp $

 * cstream.c
 * Font Fusion Copyright (c) 1989-2012 all rights reserved by Bitstream Inc.
 * http://www.bitstream.com/
 * http://www.typesolutions.com/
 * Author: Anup Belambe/Tohin
 *
 * This software is the property of Bitstream Inc. and it is furnished
 * under a license and may be used and copied only in accordance with the
 * terms of such license and with the inclusion of the above copyright notice.
 * This software or any other copies thereof may not be provided or otherwise
 * made available to any other person or entity except as allowed under license.
 * No title to and no ownership of the software or intellectual property
 * contained herein is hereby transferred. This information in this software
 * is subject to change without notice
 */


#ifndef FF_FFCONFIG_HEADER
#include "config.h"
#else
#include FF_FFCONFIG_HEADER
#endif 

#include FF_SYSHEAD_HEADER
#include FF_DTYPES_HEADER
#include FF_TSIMEM_HEADER
#include FF_T2KSTRM_HEADER


#ifdef COMPRESSED_INPUT_STREAM

#include FF_SDECODER_HEADER
#include FF_SCODECDEFS_HEADER

#define INCREMENTLEN 128 
void lzrw1_decompress(uint8 *p_src_first, uint32 src_len, uint8 *p_dst_first, uint32 decLen, int32 *p_dst_len, int16 *p_src_index, int32 *p_dst_index, unsigned int *lastControl, unsigned int *lastControlBit);

#define GET_ENCODED_LENGTH(x) ((x) & 0x7fff)
#define BLOCK_COMPRESSED(x) ((x) & 0x8000)

static PCBLOCKTABLE
sc_loadModelTable(tsiMemObject *mem,
				  uint8 *model,
				  uint32 length,
				  uint16 *dataRead)
{
	PCBLOCKTABLE table;
	register int32 i;
	InputStream *i_stream;

	table = (PCBLOCKTABLE)tsi_AllocMem(mem, sizeof(CBLOCKTABLE));
	CLIENT_ASSERT(table);
	i_stream = New_InputStream4(mem, model, length, NULL);

	table->header.majorVer = ReadUnsignedByteMacro(i_stream);
	tsi_Assert(mem, table->header.majorVer == 1, T2K_UNKNOWN_BTC_VERSION);
	table->header.minorVer = ReadUnsignedByteMacro(i_stream);
	
	
	tsi_Assert(mem, table->header.minorVer == 1, T2K_UNKNOWN_BTC_VERSION);
	table->header.nblocks = ReadInt16(i_stream);
	table->header.blockSize = ReadInt16(i_stream);
	table->header.data_length = ReadInt32(i_stream);
	table->header.enc_data_length = ReadInt32(i_stream);
	table->header.last_block_length =
	table->header.data_length % table->header.blockSize;
	table->blocks.clength = (uint16*)tsi_AllocMem(mem, table->header.nblocks * sizeof(uint16));
	CLIENT_ASSERT(table->blocks.clength);
	table->blocks.offset = (uint32*)tsi_AllocMem(mem, table->header.nblocks * sizeof(uint32));
	CLIENT_ASSERT(table->blocks.offset);

	for(i = 0; i < table->header.nblocks; i++)
	{
		table->blocks.clength[i] = (uint16)ReadInt16(i_stream);
		if(i == 0)
		{
			table->blocks.offset[i] = 0;
		}
		else
		{
			table->blocks.offset[i] = table->blocks.offset[i-1] + (table->blocks.clength[i-1]);
		}
	}

	*dataRead = (uint16)Tell_InputStream(i_stream);
	Delete_InputStream(i_stream, NULL);
	return table;
}

PCBLOCKCACHE
sc_load_cstream(tsiMemObject* mem, uint8* enc_data, uint32 length)
{
	PCBLOCKCACHE	cache = 0;
	uint16	dataRead;

	cache = (PCBLOCKCACHE)tsi_AllocMem(mem, sizeof(CBLOCKCACHE));
	CLIENT_ASSERT(cache);
	
	_mem(cache) = mem;
	
	_table(cache) = sc_loadModelTable(mem, enc_data, length, &dataRead);

	
	_enc_stream(cache) = enc_data + dataRead;

	
	cache->d_data = (uint8*)tsi_AllocMem(mem, 3 + cache->table->header.blockSize * sizeof(uint8));
	CLIENT_ASSERT(cache->d_data);

	
	_saved_block(cache) 	= -1;

	cache->p_src_index = -1;
	cache->byteShortage = -1;

	
	sc_cstream_cache_reload(cache,0,0);

	return cache;
}

static void
sc_decodeBlock(PCBLOCKCACHE cache,
			   uint16 block_id,
			   uint32 decLen)
{
	uint16			e_length;
	uint8*			e_buffer;
	int32 offset;
	uint32 decodeLen;
	uint32 bytesDecoded;

	e_length = _e_length(cache, block_id);
	offset   = _offset(cache, block_id);
	e_buffer = (uint8*)(_enc_stream(cache) + offset);

	decodeLen = INCREMENTLEN; 

	if( block_id != cache->saved_block_id )
	{
		cache->saved_block_id = block_id;
		cache->p_src_index = -1;
		cache->lastControl = 0;
		cache->lastControlBit = 0;
		cache->decodedLenPresent = 0;
	}
	else
	{
		
		
		
		
		decodeLen = cache->decodedLenPresent + INCREMENTLEN;
	}

	if(cache->d_current_pos > decodeLen)
	{
		
		decodeLen = (cache->d_current_pos + (INCREMENTLEN - 1))&~(INCREMENTLEN - 1);
	}

	if( decodeLen > _maxBlkSize(cache))
		decodeLen = _maxBlkSize(cache);

	if( (block_id == (cache->table->header.nblocks - 1)) && (decodeLen > cache->table->header.last_block_length))
		decodeLen = cache->table->header.last_block_length;

	decLen = decodeLen;

	
	if( (( block_id != (cache->table->header.nblocks - 1) )
		&& (e_length != cache->table->header.blockSize) )
		||
		( ( block_id == (cache->table->header.nblocks - 1) )
		&& (e_length !=  cache->table->header.last_block_length ) ) )
	{
		lzrw1_decompress(e_buffer, e_length, _d_data(cache), decLen, (int32*)(void *)&bytesDecoded, &cache->p_src_index, &cache->decodedLenPresent, (unsigned int *)(void *)&cache->lastControl, (unsigned int *)((void *)&cache->lastControlBit ));
	}
	else
	{
		CLIENT_MEMCPY((_d_data(cache) + cache->decodedLenPresent),	(e_buffer + cache->decodedLenPresent), (decodeLen - cache->decodedLenPresent));
		cache->decodedLenPresent = (int32)decodeLen;
	}
}

void
sc_cstream_cache_reload1(PCBLOCKCACHE cache,
						 int32 abs_pos,
						 int32 savebytes,
						 int32 length)
{
	uint16		d_length = 0;
	int16		block_id = 0;
	int16		i = 0;
	uint16		decLen = 0;

	
	if(abs_pos < 0) {
		
		block_id = (int16)(_saved_block(cache) + 1);
		
		abs_pos = block_id * cache->table->header.blockSize;
	} else {
		
		block_id = (int16)(abs_pos / cache->table->header.blockSize);
	}

	CLIENT_ASSERT(block_id>=0 && block_id<_nblocks(cache));
	CLIENT_ASSERT(savebytes>=0 && savebytes<4);

	
	if( _checkFlag(cache) != 1)
	{
		if(block_id == _saved_block(cache)) {
		
			
			CLIENT_ASSERT(abs_pos>=0 && (uint32)abs_pos < _data_length(cache));

			if(abs_pos - _start_pos_abs(cache) < (int)_end_pos(cache))
			{
				_d_current_pos(cache)	= abs_pos - _start_pos_abs(cache);
				
				return;
			}
		}

		
		if(savebytes > 0)
		{
			uint8* 	p_last_n_bytes = 0;
			int32 	saved_block_length = 0;
			int32 	copy_save_bytes = savebytes;

			
			CLIENT_ASSERT(savebytes>0 && savebytes<4);
			CLIENT_ASSERT(_saved_block(cache) >= 0 && _saved_block(cache) < _nblocks(cache));
			
			i=0;

			saved_block_length =
				(_saved_block(cache) == (_nblocks(cache) - 1) ?
				_last_block_length(cache) : cache->table->header.blockSize);

			p_last_n_bytes = (uint8*) (_d_data(cache) + _end_pos(cache) - savebytes);
			while(copy_save_bytes)
			{
				_d_data_3(cache)[3 - copy_save_bytes] = p_last_n_bytes[i++];
				--copy_save_bytes;
			}
		}
	}

	if(length != -1)
	{
		length += (abs_pos % cache->table->header.blockSize);
		decLen = (uint16)length;
	}

	
	if(_checkFlag(cache) != 1)
	{
		_d_current_pos(cache)= abs_pos - (block_id * cache->table->header.blockSize);

		
		if(_d_current_pos(cache) != 0)
		{
			_d_current_pos(cache) = _d_current_pos(cache) - savebytes;
		}

	}

	d_length =
		(uint16)(block_id == _nblocks(cache) - 1 ?
		_last_block_length(cache) : cache->table->header.blockSize);
	if((length == -1) || (length > d_length))
		decLen = d_length;

	sc_decodeBlock(cache, block_id, decLen);

	_start_pos(cache) = 0;

	
	_end_pos(cache) = cache->decodedLenPresent;

	
	CLIENT_ASSERT(abs_pos>=0 && (uint32)abs_pos < _data_length(cache) );

	if( _checkFlag(cache) != 1)
	{
		CLIENT_ASSERT(savebytes>0 ? abs_pos == _start_pos_abs(cache) : 1 );
	}
	else
	{
		_setFlagOff(cache);
	}
}

PCBLOCKCACHE
sc_load_cstream1(PCBLOCKCACHE srcCache, uint32 offset, uint32 length)
{
	PCBLOCKCACHE cache = 0;

	cache = (PCBLOCKCACHE)tsi_AllocMem( _mem(srcCache), sizeof(CBLOCKCACHE));
	CLIENT_ASSERT(cache);

	cache->d_data = (uint8*)tsi_AllocMem
			(_mem(srcCache),
			3 + srcCache->table->header.blockSize * sizeof(uint8));
	CLIENT_ASSERT(cache->d_data);
	_enc_stream(cache) = _enc_stream(srcCache);
	_mem(cache) = _mem(srcCache);
	_table(cache) = _table(srcCache);

	
	_saved_block(cache) = -1;

	cache->p_src_index = -1;
	cache->byteShortage = -1;

	
	sc_cstream_cache_reload1(cache, offset, 0, length);

	return cache;
}


void
sc_delete_cstream(PCBLOCKCACHE cache)
{
	tsi_DeAllocMem(_mem(cache), cache->table->blocks.clength);
	tsi_DeAllocMem(_mem(cache), cache->table->blocks.offset);
	tsi_DeAllocMem(_mem(cache), _table(cache));
	tsi_DeAllocMem(_mem(cache), cache->d_data);
	tsi_DeAllocMem(_mem(cache), cache);
}


void
sc_delete_cstream1(PCBLOCKCACHE cache)
{
	tsi_DeAllocMem(_mem(cache), cache->d_data);
	tsi_DeAllocMem(_mem(cache), cache);
}


void
sc_cstream_cache_reload(PCBLOCKCACHE cache,
						int32 abs_pos,
						int32 savebytes)
{
	sc_cstream_cache_reload1(cache, abs_pos, savebytes, -1);
}

void
sc_cstream_cache_reload_if_needed(PCBLOCKCACHE cache,
								  int32 abs_pos,
								  int32 savebytes)
{
	if(_exhausted(cache))
		sc_cstream_cache_reload(cache, abs_pos, savebytes);
}


#ifdef SELF_TEST_CSTREAM
#define CBLOCK_SIZE	(1024*1)

static int32
fileLength(FILE* m_fp)
{
	int32 nsize = 0;

	long  cur_pos = ftell(m_fp);
	if (-1L == cur_pos )
		goto cleanup;
	if( 0 != fseek(m_fp, 0, SEEK_END) )
		goto cleanup;

	nsize = ftell(m_fp);
	if (-1L == nsize )
		goto cleanup;

	if ( 0 != fseek(m_fp, cur_pos, SEEK_SET)  )
		goto cleanup;

	return nsize ;

cleanup:
	nsize =0;
	return nsize ;
}

static int
loadFileintoRAM(tsiMemObject*	mem,
					const char*		szfilename,
					void**			ppbyte,
					int*			psize)
{
	int	retcode = 0;
	int32 nsize=0, nsize2=0;
	uint8*	p = 0;
	FILE* fp=0;

	*ppbyte = 0;
	*psize = 0;

	fp = fopen(szfilename, "rb");
	if(!fp)
		return 0;
	nsize = fileLength(fp);
	if(nsize > 0) {
		p = (uint8*) tsi_AllocMem(mem, nsize);
		if(p) {
			*psize = nsize;
			retcode = fread( (void*) p, 1, nsize, fp);
			*ppbyte = (void*) p;
		}
	}
	fclose(fp);
	return retcode;
}

void
test_compressed_stream(tsiMemObject* mem, const char* szin_edata, const char* szinput_file)
{
	PCBLOCKCACHE	cache=0;
	uint8*			table_data=0;
	uint8*		  c_stream_data=0;
	uint8*		  input_data=0;
	int				i=0, table_data_length=0, c_stream_data_length=0, error_code=0, input_data_length=0;
	OutputStream*	o_stream=0;
	InputStream*	c_stream=0;
	InputStream*	stream=0;
	uint8*			decoded_data=0;
	uint8*			entire_stream=0;
	int				cmp=0;
	int32			_int32_val=0;

	uint8			a=0;
	uint32			tell_pos=0;
	uint32			rand_loc=0;
	uint32			chunk_size=0;

	printf("Loading compressed stream data from \"%s\" ", szin_edata);
	loadFileintoRAM(mem, szin_edata, (void**) &c_stream_data, &c_stream_data_length);

	if(!c_stream_data || 0==c_stream_data_length) {
		printf("ERROR\n");
		goto cleanup;
	}
	printf("OK\n");

	printf("Loading input file that was encoded\"%s\"", szinput_file);
	loadFileintoRAM(mem, szinput_file, (void**) &input_data, &input_data_length);
	if(!input_data || 0==input_data_length) {
		printf("ERROR\n");
		goto cleanup;
	}
	printf("OK\n");
	stream = New_InputStream3( mem, input_data, input_data_length, &error_code);

	printf("Loading compressed input stream model .. \n");
	c_stream = New_InputStream3( mem, c_stream_data, c_stream_data_length, &error_code);
	CLIENT_ASSERT(c_stream);
	printf("compressed input stream loaded.\n");

	decoded_data = (uint8*) CLIENT_MALLOC(input_data_length);

	
	
	printf("\n\nVerifying Method: %s..", "ReadUnsignedByteMacro");
	Rewind_InputStream(c_stream);
	CLIENT_MEMSET(decoded_data, 0, input_data_length);
	
	for(i=0; i<CBLOCK_SIZE; i++ )
		decoded_data[i] = (uint8) ReadUnsignedByteMacro(c_stream);
	cmp = memcmp(decoded_data, input_data, CBLOCK_SIZE);
	printf("%s\n\n", cmp==0? "OK" : "FAILED");

	
	printf("Verifying Method: %s..", "ReadUnsignedByteMacro2");
	CLIENT_MEMSET(decoded_data, 0, input_data_length);
	Rewind_InputStream(c_stream);
	for(i=0; i<input_data_length; i++ )
		decoded_data[i] = (uint8) ReadUnsignedByteMacro2(c_stream);
	cmp = memcmp(decoded_data, input_data, input_data_length);
	printf("%s\n\n", cmp==0? "OK" : "FAILED");

	
	printf("Verifying %s..\n", "Rewind_InputStream(), Seek_InputStream() and Tell_InputStream()");
	CLIENT_MEMSET(decoded_data, 0, input_data_length);
	printf("Tell point now: %d\n", Tell_InputStream(c_stream) );
	
	Rewind_InputStream(c_stream);
	Rewind_InputStream(c_stream);
	Rewind_InputStream(c_stream);
	Rewind_InputStream(c_stream);

	tell_pos = Tell_InputStream(c_stream);
	a		 = (uint8)ReadUnsignedByteMacro(c_stream);
	printf("Rewinding: Tell Current Position: %d %s\n", tell_pos, (a == input_data[0] ? "OK" : "FALSE"));

	Rewind_InputStream(c_stream);
	printf("Current Position: %d\n", Tell_InputStream(c_stream) );
	printf("Seeking to the END of Stream. ");
	Seek_InputStream(c_stream, input_data_length-1);

	a = (uint8)ReadUnsignedByteMacro(c_stream);
	printf("%s\n", ( input_data[input_data_length-1] == a ? "OK" : "FAILED") );

	
	Rewind_InputStream(c_stream);
	Rewind_InputStream(stream);
	printf("\nVerifying  ReadInt32() on boundary read... (1-byte-boundary)...");
	Seek_InputStream(stream,   CBLOCK_SIZE*NCACHE_BLOCKS - 1);
	Seek_InputStream(c_stream, CBLOCK_SIZE*NCACHE_BLOCKS - 1);
	printf("%s\n",  ((ReadInt32(c_stream) == ReadInt32(stream)) ? "OK" : "FALSE") );

	printf("Verifying  ReadInt32() on boundary read... (2-byte-boundary)...");
	Rewind_InputStream(c_stream);
	Rewind_InputStream(stream);
	Seek_InputStream(stream,   CBLOCK_SIZE*NCACHE_BLOCKS - 2);
	Seek_InputStream(c_stream, CBLOCK_SIZE*NCACHE_BLOCKS - 2);
	printf("%s\n",  ((ReadInt32(c_stream) == ReadInt32(stream)) ? "OK" : "FALSE") );

	printf("Verifying  ReadInt32() on boundary read... (3-byte-boundary)...");
	Rewind_InputStream(c_stream);
	Rewind_InputStream(stream);
	Seek_InputStream(stream,   CBLOCK_SIZE*NCACHE_BLOCKS - 3);
	Seek_InputStream(c_stream, CBLOCK_SIZE*NCACHE_BLOCKS - 3);
	printf("%s\n",  ((ReadInt32(c_stream) == ReadInt32(stream)) ? "OK" : "FALSE") );

	
	Rewind_InputStream(c_stream);
	Rewind_InputStream(stream);
	printf("Verifying  ReadInt16() on boundary read... (1-byte-boundary)...");
	Seek_InputStream(stream,   CBLOCK_SIZE*NCACHE_BLOCKS - 1);
	Seek_InputStream(c_stream, CBLOCK_SIZE*NCACHE_BLOCKS - 1);
	printf("%s\n",  ((ReadInt16(c_stream) == ReadInt16(stream)) ? "OK" : "FALSE") );


	printf("\nVerifying  ReadSegment(). reading the entire stream(%d bytes)...", input_data_length);
	CLIENT_MEMSET(decoded_data, 0, input_data_length);
	Rewind_InputStream(c_stream);
	ReadSegment( c_stream, decoded_data, input_data_length);
	cmp = memcmp(decoded_data, input_data, input_data_length);
	printf("%s\n\n", cmp==0? "OK" : "FAILED");

	chunk_size = 2000;
	printf("Verifying ReadSegment(). reading %d byte(s) from a random location.. ", chunk_size);
	CLIENT_MEMSET(decoded_data, 0, input_data_length);
	CLIENT_ASSERT((input_data_length - chunk_size)>0); 
	rand_loc = (rand()*100) % (input_data_length - chunk_size);
	Seek_InputStream(c_stream, rand_loc);
	printf("chosen location: %d, ", rand_loc) ;
	ReadSegment( c_stream, decoded_data, chunk_size);
	cmp = memcmp(decoded_data, (uint8*) (input_data+rand_loc), chunk_size);
	printf("%s\n\n", cmp==0? "OK" : "FAILED");

	
	printf("Making some random calls ...\n" );
	Rewind_InputStream(c_stream);
	Rewind_InputStream(stream);
	printf("%s\n",  ((ReadInt32(c_stream) == ReadInt32(stream)) ? "OK" : "FALSE") );
	printf("%s\n",  ((ReadInt32(c_stream) == ReadInt32(stream)) ? "OK" : "FALSE") );
	printf("%s\n",  ((ReadInt32(c_stream) == ReadInt32(stream)) ? "OK" : "FALSE") );

	printf("%s\n",  ((ReadInt16(c_stream) == ReadInt16(stream)) ? "OK" : "FALSE") );
	printf("%s\n",  ((ReadInt16(c_stream) == ReadInt16(stream)) ? "OK" : "FALSE") );
	printf("%s\n",  ((ReadInt16(c_stream) == ReadInt16(stream)) ? "OK" : "FALSE") );


cleanup:
	Delete_InputStream4(c_stream, &error_code);
	Delete_InputStream(stream, &error_code);
	tsi_DeAllocMem(mem, table_data);
	tsi_DeAllocMem(mem, c_stream_data);
	tsi_DeAllocMem(mem, input_data);
}
#endif 
#endif 




