/*
	$Header: /home/archive/FontFusion/FontFusion/core/t2kstrm.c,v 1.21 2012/01/19 21:11:59 sflynn Exp $

 * t2kstrm.c
 * Font Fusion Copyright (c) 1989-2012 all rights reserved by Bitstream Inc.
 * http://www.bitstream.com/
 * http://www.typesolutions.com/
 * Author: Sampo Kaasila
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
#include FF_DTYPES_HEADER
#include FF_TSIMEM_HEADER
#include FF_T2KSTRM_HEADER

#ifdef COMPRESSED_INPUT_STREAM

#include FF_SCODECDEFS_HEADER
#include FF_SDECODER_HEADER

#endif


#ifdef USE_PRE_CACHING
void PreLoadT2KInputStream( InputStream *t, int32 requestedByteCount )
{
	if ( t->ReadToRamFunc != NULL ) {
		int32 byteCount;
		int ioCode;

		CLIENT_ASSERT( t->ReadToRamFunc != NULL );

		byteCount = PRE_CACHE_SIZE;
		if ( requestedByteCount < PRE_CACHE_SIZE ) {
			byteCount = requestedByteCount;
		}

		t->bytesLeftToPreLoad 	= requestedByteCount - byteCount;

		t->privateBase = t->cacheBase;
		ioCode = t->ReadToRamFunc( t->nonRamID, t->privateBase, t->pos, byteCount );
		tsi_Assert( t->mem, ioCode >= 0, T2K_EXT_IO_CALLBACK_ERR );
		t->cachePosition = t->pos;
		t->cacheCount = (uint32)byteCount;
	}
}

int PrimeT2KInputStream(InputStream *t )
{
	int32 n = (int32)(t->maxPos - t->pos);
	if ( n > 8 )
		n = 8;
	if ( t->bytesLeftToPreLoad > n )
		n = t->bytesLeftToPreLoad;
	if (n > (int32)(t->maxPos - t->pos))
		n = (int32)(t->maxPos - t->pos);
	PreLoadT2KInputStream( t, n );
	return 0; 
}
#endif 



int32 ReadInt32( InputStream *t )
{
	register uint8 *ptr = t->privateBase;
	uint32 pos = t->pos;
	register uint32 lword;

#ifdef ENABLE_NON_RAM_STREAM
	uint32 delta;
	uint8 base[4];
#endif

#ifdef COMPRESSED_INPUT_STREAM
	
	if(t->cache) {
		int32 bytes_available = 0;
		bytes_available = _bytes_available(t->cache);
		if(bytes_available < 4) {
		
			if( _getdecLen(t->cache) != _maxBlkSize(t->cache))
			{
				_setFlagOn(t->cache);
				sc_cstream_cache_reload(t->cache, (_saved_block(t->cache)*_maxBlkSize(t->cache) + 1), bytes_available);

				if(_end_pos(t->cache) - _d_current_pos(t->cache) < 4)
					sc_cstream_cache_reload(t->cache, -1, _end_pos(t->cache) - _d_current_pos(t->cache));
			}
			else
				sc_cstream_cache_reload(t->cache, -1, bytes_available);

		}
		
		ptr  = _d_current_ptr(t->cache);
		_d_current_pos(t->cache) += 4;
	} else {
#ifdef ENABLE_NON_RAM_STREAM
		if ( ptr != NULL ) {		
			delta = pos; 			
#ifdef USE_PRE_CACHING
			if ( t->ReadToRamFunc != NULL ) {
				EnsureWeHaveDataInT2KInputStream( t, 4 );
				
				delta -= t->cachePosition; 
			}
#endif 
			ptr += delta;
		} else {
			int ioCode;
			ptr = base;
			ioCode = t->ReadToRamFunc( t->nonRamID, ptr, pos, 4 );
			tsi_Assert( t->mem, ioCode >= 0, T2K_EXT_IO_CALLBACK_ERR );
		}
#else 
		ptr += pos;
#endif 
	}
#elif defined(ENABLE_NON_RAM_STREAM)
	if ( ptr != NULL ) {		
		delta = pos; 			
#ifdef USE_PRE_CACHING
		if ( t->ReadToRamFunc != NULL ) {
			EnsureWeHaveDataInT2KInputStream( t, 4 );
			
			delta -= t->cachePosition; 
		}
#endif 
		ptr += delta;
	} else {
		int ioCode;
		ptr = base;
		ioCode = t->ReadToRamFunc( t->nonRamID, ptr, pos, 4 );
		tsi_Assert( t->mem, ioCode >= 0, T2K_EXT_IO_CALLBACK_ERR );
	}
#else 
	ptr += pos;
#endif 


	pos = pos + 4;
	CLIENT_ASSERT( pos <= t->maxPos );
	t->pos = pos;

	lword = *ptr++;
	lword <<= 8;
	lword |= *ptr++;
	lword <<= 8;
	lword |= *ptr++;
	lword <<= 8;
	lword |= *ptr;

	return (int32)lword; 
}


int16 ReadInt16( InputStream *t )
{
	register uint8 *ptr = t->privateBase;
	uint32 pos = t->pos;
	register uint16 word;

#ifdef ENABLE_NON_RAM_STREAM
	uint32 delta;
	uint8 base[2];
#endif

#ifdef COMPRESSED_INPUT_STREAM
	
	if(t->cache) {
		int32 bytes_available=0;
		bytes_available = _bytes_available(t->cache);
		if(bytes_available < 2) {
		
			if(_getdecLen(t->cache) != _maxBlkSize(t->cache))
			{
				_setFlagOn(t->cache);
				sc_cstream_cache_reload(t->cache, (_saved_block(t->cache)*_maxBlkSize(t->cache) + 1), bytes_available);

				if(_end_pos(t->cache) - _d_current_pos(t->cache) < 2)
					sc_cstream_cache_reload(t->cache, -1, _end_pos(t->cache) - _d_current_pos(t->cache));
			}
			else
				sc_cstream_cache_reload(t->cache, -1, bytes_available);
		}
		
		ptr  = _d_current_ptr(t->cache);
		_d_current_pos(t->cache) += 2;
	} else {
#ifdef ENABLE_NON_RAM_STREAM
		if ( ptr != NULL ) {		
			delta = pos; 			
#ifdef USE_PRE_CACHING
			if ( t->ReadToRamFunc != NULL ) {
				EnsureWeHaveDataInT2KInputStream( t, 2 );
				
				delta -= t->cachePosition; 
			}
#endif 
			ptr += delta;
		} else {
			int ioCode;
			ptr = base;
			ioCode = t->ReadToRamFunc( t->nonRamID, ptr, pos, 2 );
			tsi_Assert( t->mem, ioCode >= 0, T2K_EXT_IO_CALLBACK_ERR );
		}
#else 
		ptr += pos;
#endif 
	}
#elif defined(ENABLE_NON_RAM_STREAM)
	if ( ptr != NULL ) {		
		delta = pos; 			
#ifdef USE_PRE_CACHING
			if ( t->ReadToRamFunc != NULL ) {
				EnsureWeHaveDataInT2KInputStream( t, 2 );
				
				delta -= t->cachePosition; 
			}
#endif 
		ptr += delta;
	} else {
		int ioCode;
		ptr = base;
		ioCode = t->ReadToRamFunc( t->nonRamID, ptr, pos, 2 );
		tsi_Assert( t->mem, ioCode >= 0, T2K_EXT_IO_CALLBACK_ERR );
	}
#else 
	ptr += pos;
#endif 

	pos = pos + 2;
	CLIENT_ASSERT( pos <= t->maxPos );
	t->pos = pos;

	word = *ptr++;
	word <<= 8;
	word |= *ptr;

	return (int16)word; 
}



int16 PeekInt16( InputStream *t );
int16 PeekInt16( InputStream *t )
{
	register uint8 *ptr = t->privateBase;
	uint32 pos = t->pos;
	register uint16 word;

#ifdef ENABLE_NON_RAM_STREAM
	uint32 delta;
	uint8 base[2];
#endif 

#ifdef COMPRESSED_INPUT_STREAM
	
	if(t->cache) {
		int32 bytes_available=0;
		bytes_available = _bytes_available(t->cache);
		if(bytes_available < 2) {
		
		if(_getdecLen(t->cache) != _maxBlkSize(t->cache))
			{
				_setFlagOn(t->cache);
				sc_cstream_cache_reload(t->cache, (_saved_block(t->cache)*_maxBlkSize(t->cache) + 1), bytes_available);

				if(_end_pos(t->cache) - _d_current_pos(t->cache) < 2)
					sc_cstream_cache_reload(t->cache, -1, _end_pos(t->cache) - _d_current_pos(t->cache));
			}
			else
				sc_cstream_cache_reload(t->cache, -1, bytes_available);
		}
		
		ptr  = _d_current_ptr(t->cache);
	} else {
#ifdef ENABLE_NON_RAM_STREAM
		if ( ptr != NULL ) {		
			delta = pos; 			
#ifdef USE_PRE_CACHING
			if ( t->ReadToRamFunc != NULL ) {
				EnsureWeHaveDataInT2KInputStream( t, 2 );
				
				delta -= t->cachePosition; 
			}
#endif 
			ptr += delta;
		} else {
			int ioCode;
			ptr = base;
			ioCode = t->ReadToRamFunc( t->nonRamID, ptr, pos, 2 );
			tsi_Assert( t->mem, ioCode >= 0, T2K_EXT_IO_CALLBACK_ERR );
		}
#else 
		ptr += pos;
#endif 
	}
#elif defined(ENABLE_NON_RAM_STREAM)
	if ( ptr != NULL ) {		
		delta = pos; 			
#ifdef USE_PRE_CACHING
			if ( t->ReadToRamFunc != NULL ) {
				EnsureWeHaveDataInT2KInputStream( t, 2 );
				
				delta -= t->cachePosition; 
			}
#endif 
		ptr += delta;
	} else {
		int ioCode;
		ptr = base;
		ioCode = t->ReadToRamFunc( t->nonRamID, ptr, pos, 2 );
		tsi_Assert( t->mem, ioCode >= 0, T2K_EXT_IO_CALLBACK_ERR );
	}
#else 
	ptr += pos;
#endif 

	pos = pos + 2;
	CLIENT_ASSERT( pos <= t->maxPos );

	word = *ptr++;
	word <<= 8;
	word |= *ptr;

	return (int16)word; 
}	


uint8 ReadUnsignedByteSlow(  InputStream *stream );
uint8 ReadUnsignedByteSlow2( InputStream *stream );

uint8 ReadUnsignedByteSlow( InputStream *t )
{
	uint32 pos = t->pos;
	uint8 byte;
	register uint8 *ptr;
#ifdef ENABLE_NON_RAM_STREAM
	uint8 base[1];
#endif 

#ifdef COMPRESSED_INPUT_STREAM
	
	if(t->cache) {
		if(_exhausted(t->cache) )
		{
			if(_getdecLen(t->cache) != _maxBlkSize(t->cache))
			{
				_setFlagOn(t->cache);
				sc_cstream_cache_reload(t->cache, (_saved_block(t->cache)*_maxBlkSize(t->cache) + 1), 0);
			}
			else
				sc_cstream_cache_reload(t->cache, -1, 0);
		}

		ptr = _d_current_ptr(t->cache);
		_d_current_pos(t->cache) += 1;
	} else
#endif 
#ifdef ENABLE_NON_RAM_STREAM
	if ( t->ReadToRamFunc != NULL ) {
		int ioCode;
		ptr = base;
		ioCode = t->ReadToRamFunc( t->nonRamID, ptr, pos, 1 );
		tsi_Assert( t->mem, ioCode >= 0, T2K_EXT_IO_CALLBACK_ERR );
	} else
#endif 
	{
		ptr = &t->privateBase[pos];
	}

	CLIENT_ASSERT( pos < t->maxPos );
	pos = pos + 1;
	byte = *ptr;
	t->pos = pos;
	return byte; 

}

#ifdef COMPRESSED_INPUT_STREAM
uint8 ReadUnsignedByteSlow2( InputStream *t )
{
	return ((uint8)(t->privateBase[(t->pos)++]));
}
#endif 


void ReadSegment( InputStream *t, uint8 *dest, int32 numBytes )
{

	if ( numBytes > 0 ) {
		uint32 pos = t->pos;
		uint8 *ptr = NULL;

#ifdef USE_SEAT_BELTS
		if ( pos + numBytes > t->maxPos ) {
			int32 numBytes2, i;
			numBytes2 = (int32)(t->maxPos - pos);

			tsi_Assert( t->mem, numBytes2 >= 0, T2K_BAD_FONT );
			for ( i = numBytes2; i < numBytes; i++ ) {
				dest[i] = 0; 
			}
			numBytes = numBytes2;
		}
#endif 

#ifdef COMPRESSED_INPUT_STREAM
		
		if(t->cache) {
			uint32	bytesToBeRead=numBytes;
			uint8*	write_progress=dest;
			
			while(bytesToBeRead>0 && !_end_of_file(t->cache)) {

				if(_exhausted(t->cache) )
				{
					if(_getdecLen(t->cache) != _maxBlkSize(t->cache))
					{
						_setFlagOn(t->cache);
						sc_cstream_cache_reload(t->cache, (_saved_block(t->cache)*_maxBlkSize(t->cache) + 1), 0);
					}
					else
						sc_cstream_cache_reload(t->cache, -1, 0);
				}

				CLIENT_ASSERT(_bytes_available(t->cache) > 0);
				ptr = _d_current_ptr(t->cache);
				if((uint32) _bytes_available(t->cache) >= bytesToBeRead) {
					CLIENT_MEMCPY( write_progress, ptr, bytesToBeRead);
					write_progress += bytesToBeRead;
					_d_current_pos(t->cache) += bytesToBeRead;
					bytesToBeRead = 0;
				}
				else {
					CLIENT_MEMCPY( write_progress, ptr, (uint32) _bytes_available(t->cache) );
					write_progress += _bytes_available(t->cache);
					bytesToBeRead -= _bytes_available(t->cache);
					_d_current_pos(t->cache) += _bytes_available(t->cache);
				}
			}
		} else
#ifdef ENABLE_NON_RAM_STREAM
			if ( t->ReadToRamFunc != NULL ) {   
				int ioCode = t->ReadToRamFunc( t->nonRamID, dest, pos, numBytes );
				tsi_Assert( t->mem, ioCode >= 0, T2K_EXT_IO_CALLBACK_ERR );
			} else
#endif 

#elif defined(ENABLE_NON_RAM_STREAM)
		if ( t->ReadToRamFunc != NULL ) {   
			int ioCode = t->ReadToRamFunc( t->nonRamID, dest, pos, numBytes );
			tsi_Assert( t->mem, ioCode >= 0, T2K_EXT_IO_CALLBACK_ERR );
		} else
#endif 
		{
			ptr = &t->privateBase[pos];
			CLIENT_MEMCPY( dest, ptr, (uint32)numBytes );
		}

		pos = pos + numBytes;
		tsi_Assert( t->mem, pos <= t->maxPos, T2K_BAD_FONT );
		t->pos = pos;
	}
}

int32 SizeInStream( InputStream *stream )
{
	return (int32)(stream->maxPos - stream->posZero); 
}

uint8 *GetEntireStreamIntoMemory( InputStream *stream  )
{
#ifdef COMPRESSED_INPUT_STREAM
	if(stream->cache) {
		CLIENT_ASSERT(0);
		return NULL;
	}
#endif 
#ifdef ENABLE_NON_RAM_STREAM
	if ( stream->privateBase != NULL && stream->ReadToRamFunc == NULL ) {
		; 
	} else {
		if ( stream->privateBase == NULL && stream->ReadToRamFunc != NULL ) {
			int ioCode;
			stream->constructorType		 = 1;
			stream->privateBase			 = (uint8*)tsi_AllocMem(stream->mem, stream->maxPos );
			ioCode = stream->ReadToRamFunc( stream->nonRamID, stream->privateBase, 0, (int32)stream->maxPos );
			tsi_Assert( stream->mem, ioCode >= 0, T2K_EXT_IO_CALLBACK_ERR );
		} else {
			CLIENT_ASSERT( false );
		}
	}
#else 
	CLIENT_ASSERT( stream->privateBase != NULL ); 
#endif 

	return &stream->privateBase[stream->posZero]; 
}


InputStream *New_InputStream( tsiMemObject *mem, uint8 *dataPtr, uint32 length, int *errCode )
{
	InputStream *t;

	if ( errCode == NULL || (*errCode = CLIENT_SETJMP( mem->env)) == 0 ) {
		
		t  = (InputStream*) tsi_AllocMem( mem, sizeof( InputStream ) );

		t->mem				= mem;
		t->privateBase		= dataPtr;
#ifdef ENABLE_NON_RAM_STREAM
		t->ReadToRamFunc	= NULL;
		t->nonRamID			= 0;
		t->cacheCount		= 0;
		t->cachePosition	= 0;
#endif
		t->pos				= 0;
		t->posZero			= 0;
		t->maxPos			= length;
		t->bitBufferIn		= 0;
		t->bitCountIn		= 0;
		t->constructorType	= 1;
		t->decrypted		= false;

#ifdef COMPRESSED_INPUT_STREAM
		t->cache =0;
		t->ReadUnsignedBytePtr = ReadUnsignedByteSlow2;
#endif
	} else {
		
		t = NULL;
		tsi_EmergencyShutDown( mem );
	}
	return t; 
}

#ifdef COMPRESSED_INPUT_STREAM
static InputStream * New_InputStream5( tsiMemObject *mem, uint8* c_data, uint32 length, int *errCode)
{
	InputStream *t;

	if ( errCode == NULL || (*errCode = CLIENT_SETJMP( mem->env)) == 0 ) {
		
		t  = (InputStream*) tsi_AllocMem( mem, sizeof( InputStream ) );

		
		
		t->cache = sc_load_cstream(mem, c_data + 4, length);
		CLIENT_ASSERT(t->cache);

		t->mem = mem;
		t->privateBase = _d_data(t->cache);
#ifdef ENABLE_NON_RAM_STREAM
		t->ReadToRamFunc	= NULL;
		t->nonRamID			= 0;
		t->cacheCount		= 0;
		t->cachePosition	= 0;
#endif
		t->pos = 0; 
		t->posZero = 0;
		t->maxPos = _data_length(t->cache); 
		t->bitBufferIn = 0;
		t->bitCountIn = 0;
		t->constructorType = 5; 
		t->decrypted = false;
#ifdef COMPRESSED_INPUT_STREAM
		t->ReadUnsignedBytePtr = ReadUnsignedByteSlow;
#endif
	} else {
		
		t = NULL;
		tsi_EmergencyShutDown( mem );
	}
	return t;
}
#endif

InputStream * New_InputStream3( tsiMemObject *mem, uint8* c_data, uint32 length, int *errCode)
{
#ifdef COMPRESSED_INPUT_STREAM
	if(CLIENT_STRNCMP((const char*)c_data, (const char*)"%btc", 4) == 0) {
		return New_InputStream5(mem, c_data, length, errCode);
	}
#endif
	return New_InputStream4(mem, c_data, length, errCode);
}


InputStream *New_InputStream2( tsiMemObject *mem, InputStream *in, uint32 offset, uint32 length, int fastIndex, int *errCode )
{
	InputStream *t;

	if ( errCode == NULL || (*errCode = CLIENT_SETJMP( mem->env)) == 0 ) {
		
		t = (InputStream*) (fastIndex ? tsi_FastAllocN( mem, sizeof( InputStream ), T2K_FB_IOSTREAM) : tsi_AllocMem( mem, sizeof( InputStream ) ) );

		t->mem				= mem;
		t->privateBase		= in->privateBase;
#ifdef ENABLE_NON_RAM_STREAM
		t->ReadToRamFunc	= in->ReadToRamFunc;
		t->nonRamID			= in->nonRamID;
		t->cacheCount		= 0;
		t->cachePosition	= 0;
#endif
		t->posZero			= in->posZero + offset;
		t->pos				= t->posZero;
		t->maxPos			= t->posZero + length;
#ifdef COMPRESSED_INPUT_STREAM
	if(in->cache)
		t->cache = sc_load_cstream1(in->cache, t->pos, length);
	else
		t->cache = 0;
#endif
		t->bitBufferIn		= 0;
		t->bitCountIn		= 0;
		t->constructorType	= 2;
		t->decrypted		= false;

#ifdef USE_PRE_CACHING
		PreLoadT2KInputStream( t, (int32)length );
#endif

#ifdef COMPRESSED_INPUT_STREAM
		if (t->cache )
			t->ReadUnsignedBytePtr = ReadUnsignedByteSlow;
		else
			t->ReadUnsignedBytePtr = ReadUnsignedByteSlow2;
#ifdef ENABLE_NON_RAM_STREAM
		
		if (t->nonRamID)
			t->ReadUnsignedBytePtr = ReadUnsignedByteSlow;
#endif	
#endif	

	} else {
		
		t = NULL;
		tsi_EmergencyShutDown( mem );
	}
	return t; 
}

InputStream *New_InputStream4( tsiMemObject *mem, uint8 *dataPtr, uint32 length, int *errCode )
{
	InputStream *t;

	if ( errCode == NULL || (*errCode = CLIENT_SETJMP( mem->env)) == 0 ) {
		
		t = (InputStream*) tsi_AllocMem( mem, sizeof( InputStream ) );

		t->mem				= mem;
		t->privateBase		= dataPtr;
#ifdef ENABLE_NON_RAM_STREAM
		t->ReadToRamFunc	= NULL;
		t->nonRamID			= 0;
		t->cacheCount		= 0;
		t->cachePosition	= 0;
#endif
		t->pos				= 0;
		t->posZero			= 0;
		t->maxPos			= length;
		t->bitBufferIn		= 0;
		t->bitCountIn		= 0;
		t->constructorType	= 4;
		t->decrypted		= false;
#ifdef COMPRESSED_INPUT_STREAM
		t->cache = 0;
		t->ReadUnsignedBytePtr = ReadUnsignedByteSlow2;
#endif

	} else {
		
		t = NULL;
		tsi_EmergencyShutDown( mem );
	}
	return t; 
}

#ifdef ENABLE_WOFF
InputStream *New_InputStream6( tsiMemObject *mem, uint8 *data, uint32 length, T2K_UnCompress userMethod, int *errCode )
{
	InputStream *t = NULL;

	if ( errCode == NULL || (*errCode = CLIENT_SETJMP( mem->env)) == 0 ) 
	{
		t = New_InputStream3(mem, data, length, errCode);
		t->userMethod = userMethod;
	}
	else
	{
		t = NULL;
		tsi_EmergencyShutDown( mem );
	}

	return t;
}
#endif 

#ifdef ENABLE_NON_RAM_STREAM
InputStream *New_NonRamInputStream( tsiMemObject *mem, void *nonRamID, PF_READ_TO_RAM readFunc, uint32 length, int *errCode )
{
	InputStream *t;

	if ( errCode == NULL || (*errCode = CLIENT_SETJMP( mem->env)) == 0 ) {
		
		t  = (InputStream*) tsi_AllocMem( mem, sizeof( InputStream ) );

		t->mem				= mem;
		t->privateBase		= NULL;
		t->ReadToRamFunc	= readFunc;
		t->nonRamID			= nonRamID;
		t->cacheCount		= 0;
		t->cachePosition	= 0;
		t->pos				= 0;
		t->posZero			= 0;
		t->maxPos			= length;
		t->bitBufferIn  	= 0;
		t->bitCountIn		= 0;
		t->constructorType	= 4;
		t->decrypted		= false;
#ifdef COMPRESSED_INPUT_STREAM
		t->cache			= NULL;
		t->ReadUnsignedBytePtr = ReadUnsignedByteSlow;
#endif
	} else {
		
		t = NULL;
		tsi_EmergencyShutDown( mem );
	}
	return t; 
}
#endif 



void Rewind_InputStream( InputStream *t )
{
	t->pos = t->posZero;

#ifdef COMPRESSED_INPUT_STREAM
	if(t->cache) {
		sc_cstream_cache_reload(t->cache, t->posZero, 0);
		return;
	}
#endif
#ifdef ENABLE_NON_RAM_STREAM
	if ( t->pos < t->cachePosition ) {
		t->cacheCount		= 0; 
		t->cachePosition	= 0;
	}
#endif

}


void Seek_InputStream( InputStream *t, uint32 offset )
{
	t->pos = t->posZero + offset;
#ifdef COMPRESSED_INPUT_STREAM
	if(t->cache) {
		sc_cstream_cache_reload(t->cache, t->pos, 0);
		return;
	}
#endif
#ifdef ENABLE_NON_RAM_STREAM
	if ( t->pos < t->cachePosition ) {
		t->cacheCount		= 0; 
		t->cachePosition	= 0;
	}
#endif
}


uint32 Tell_InputStream( InputStream *t )
{
	return t->pos - t->posZero; 
}

void Delete_InputStream( InputStream *t, int *errCode )
{
	if ( t != NULL ) {
		if ( errCode == NULL || (*errCode = CLIENT_SETJMP( t->mem->env)) == 0 ) {
			
			if ( t->constructorType == 1 ) {
				tsi_DeAllocMem( t->mem, t->privateBase );
				tsi_DeAllocMem( t->mem, t );
			}
#ifdef COMPRESSED_INPUT_STREAM
			else if (t->constructorType == 5) {
				sc_delete_cstream(t->cache);
				tsi_DeAllocMem(t->mem, t);
			}
#endif
			else {
#ifdef COMPRESSED_INPUT_STREAM
				if(t->cache)
					sc_delete_cstream1(t->cache);
#endif
				tsi_FastDeAllocN( t->mem, t, T2K_FB_IOSTREAM );
			}
		} else {
			
			tsi_EmergencyShutDown( t->mem );
		}
	}
}

#ifdef ENABLE_WRITE
void WriteInt32( OutputStream *stream, int32 value )
{
	register uint32 pos = stream->pos;
	register uint8 *ptr;
	register uint32 lword = (uint32)value;

	pos += 4;
	if ( pos > stream->maxLength ) {
		stream->maxLength = pos + (pos>>1);
		stream->base = (uint8 *)tsi_ReAllocMem( stream->mem, stream->base, stream->maxLength );
		CLIENT_ASSERT( stream->base != NULL );
	}
	ptr = &stream->base[stream->pos];
	stream->pos = pos;

	*ptr++ = (uint8)(lword >> 24);
	*ptr++ = (uint8)(lword >> 16);
	*ptr++ = (uint8)(lword >> 8);
	*ptr   = (uint8)(lword);
}


void WriteInt16( OutputStream *stream, int16 value )
{
	register uint32 pos = stream->pos;
	register uint8 *ptr;
	register uint16 word = (uint16)value;

	pos += 2;
	if ( pos > stream->maxLength ) {
		stream->maxLength = pos + (pos>>1);
		stream->base = (uint8*)tsi_ReAllocMem( stream->mem, stream->base, stream->maxLength );
		CLIENT_ASSERT( stream->base != NULL );
	}
	ptr = &stream->base[stream->pos];
	stream->pos = pos;

	*ptr++ = (uint8)(word >> 8);
	*ptr   = (uint8)word;
}


void WriteUnsignedByte( OutputStream *stream, uint8 value )
{
	register uint32 pos = stream->pos;
	register uint8 *ptr;

	pos++;
	if ( pos > stream->maxLength ) {
		stream->maxLength = pos + (pos>>1);
		stream->base = (uint8*)tsi_ReAllocMem( stream->mem, stream->base, stream->maxLength );
		CLIENT_ASSERT( stream->base != NULL );
	}
	ptr = &stream->base[stream->pos];
	stream->pos = pos;
	*ptr = value;
}

void Write( OutputStream *stream, uint8 *src, int32 numBytes )
{
	if ( numBytes > 0 ) {
		register uint32 pos = stream->pos;
		register uint8 *ptr;

		pos += numBytes;
		if ( pos > stream->maxLength ) {
			stream->maxLength = pos + (pos>>1);
			stream->base = (uint8 *)tsi_ReAllocMem( stream->mem, stream->base, stream->maxLength );
			CLIENT_ASSERT( stream->base != NULL );
		}
		ptr = &stream->base[stream->pos];
		stream->pos = pos;
		CLIENT_MEMCPY( ptr, src, (size_t)numBytes );
	}
}

int32 SizeOutStream( OutputStream *stream )
{
	if ( stream->pos > stream->maxPos ) {
		stream->maxPos = stream->pos;
	}
	return (int32)(stream->maxPos); 
}

int32 OutStreamPos( OutputStream *stream )
{
	if ( stream->pos > stream->maxPos ) {
		stream->maxPos = stream->pos;
	}
	return (int32)stream->pos; 
}


OutputStream *New_OutputStream( tsiMemObject *mem, int32 initialSize )
{
	OutputStream *t = (OutputStream*)tsi_AllocMem( mem, sizeof( OutputStream ) );

	t->mem			= mem;
	t->pos			= 0;
	t->maxPos		= 0;
	if ( initialSize <= 0 )
		initialSize = 1024;
	t->maxLength	= (uint32)initialSize;

	t->base 		= (uint8*)tsi_AllocMem( t->mem, t->maxLength );
	CLIENT_ASSERT( t->base != NULL );

	t->bitBufferOut  	= 0;
	t->bitCountOut		= 0;
	return t; 
}

void Rewind_OutputStream( OutputStream *t )
{
	CLIENT_ASSERT( t->pos <= t->maxLength );
	if ( t->pos > t->maxPos ) {
		t->maxPos = t->pos;
	}
	t->pos = 0;
}


void Delete_OutputStream( OutputStream *t )
{
	if ( t != NULL ) {
		CLIENT_ASSERT( t->pos <= t->maxLength );
		tsi_DeAllocMem( t->mem, t->base );
		tsi_DeAllocMem( t->mem, t );
	}
}

#endif 


#ifdef ENABLE_WRITE

void WriteBitsToStream( OutputStream *out, uint32 bits, uint32 count )
{
	
	
	bits <<= 32 - count - out->bitCountOut;
	out->bitCountOut += count;
	out->bitBufferOut |= bits;

	while ( out->bitCountOut >= 8 ) {
		WriteUnsignedByte( out, (uint8)(out->bitBufferOut >> 24) );
		out->bitBufferOut <<= 8;
		out->bitCountOut -= 8;
	}

}

void FlushOutStream( OutputStream *out )
{
	CLIENT_ASSERT( out->bitCountOut < 8 );
	if ( out->bitCountOut > 0 ) {
		WriteUnsignedByte( out, (uint8)(out->bitBufferOut >> 24) );
		out->bitCountOut = 0;
	}
	out->bitBufferOut = 0;
}


void WriteUnsignedNumber( OutputStream *out, uint32 n )
{
	uint8 value;

	do {
		value = (uint8)(n & 0x7f);
		if ( n > 0x7f ) {
			value |= 0x80;
			n >>= 7;
		}
		WriteUnsignedByte( out, value );
	} while (value & 0x80);
}
#endif 

uint32 ReadUnsignedNumber( InputStream *in )
{
	uint8 value;
	uint32 n = 0;
	uint32 shift = 0;

	do {
		value = ReadUnsignedByteMacro( in );
		n |= ((value & 0x7f) << shift );
		shift += 7;
	} while (value & 0x80);
	return n; 
}



