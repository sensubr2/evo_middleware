/*
	slim_rename_zlib.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* DO NOT EDIT! This file is generated automatically. */

#ifndef EXT_SLIM_RENAME_zlib_H
#define EXT_SLIM_RENAME_zlib_H

#define SLIM_zlib_PREFIX(origName)  ext_zlib_##origName

#define _dist_code SLIM_zlib_PREFIX(_dist_code)
#define _length_code SLIM_zlib_PREFIX(_length_code)
#define _tr_align SLIM_zlib_PREFIX(_tr_align)
#define _tr_flush_block SLIM_zlib_PREFIX(_tr_flush_block)
#define _tr_init SLIM_zlib_PREFIX(_tr_init)
#define _tr_stored_block SLIM_zlib_PREFIX(_tr_stored_block)
#define _tr_tally SLIM_zlib_PREFIX(_tr_tally)
#define adler32 SLIM_zlib_PREFIX(adler32)
#define adler32_combine SLIM_zlib_PREFIX(adler32_combine)
#define compress SLIM_zlib_PREFIX(compress)
#define compress2 SLIM_zlib_PREFIX(compress2)
#define compressBound SLIM_zlib_PREFIX(compressBound)
#define crc32 SLIM_zlib_PREFIX(crc32)
#define crc32_combine SLIM_zlib_PREFIX(crc32_combine)
#define deflate SLIM_zlib_PREFIX(deflate)
#define deflateBound SLIM_zlib_PREFIX(deflateBound)
#define deflateCopy SLIM_zlib_PREFIX(deflateCopy)
#define deflateEnd SLIM_zlib_PREFIX(deflateEnd)
#define deflateInit2_ SLIM_zlib_PREFIX(deflateInit2_)
#define deflateInit_ SLIM_zlib_PREFIX(deflateInit_)
#define deflateParams SLIM_zlib_PREFIX(deflateParams)
#define deflatePrime SLIM_zlib_PREFIX(deflatePrime)
#define deflateReset SLIM_zlib_PREFIX(deflateReset)
#define deflateSetDictionary SLIM_zlib_PREFIX(deflateSetDictionary)
#define deflate_copyright SLIM_zlib_PREFIX(deflate_copyright)
#define deflateSetHeader SLIM_zlib_PREFIX(deflateSetHeader)
#define deflateTune SLIM_zlib_PREFIX(deflateTune)
#define get_crc_table SLIM_zlib_PREFIX(get_crc_table)
#define inflate SLIM_zlib_PREFIX(inflate)
#define inflateCopy SLIM_zlib_PREFIX(inflateCopy)
#define inflateEnd SLIM_zlib_PREFIX(inflateEnd)
#define inflateGetHeader SLIM_zlib_PREFIX(inflateGetHeader)
#define inflateInit2_ SLIM_zlib_PREFIX(inflateInit2_)
#define inflateInit_ SLIM_zlib_PREFIX(inflateInit_)
#define inflatePrime SLIM_zlib_PREFIX(inflatePrime)
#define inflateReset SLIM_zlib_PREFIX(inflateReset)
#define inflateSetDictionary SLIM_zlib_PREFIX(inflateSetDictionary)
#define inflateSync SLIM_zlib_PREFIX(inflateSync)
#define inflateSyncPoint SLIM_zlib_PREFIX(inflateSyncPoint)
#define inflate_copyright SLIM_zlib_PREFIX(inflate_copyright)
#define inflate_fast SLIM_zlib_PREFIX(inflate_fast)
#define inflate_table SLIM_zlib_PREFIX(inflate_table)
#define uncompress SLIM_zlib_PREFIX(uncompress)
#define zError SLIM_zlib_PREFIX(zError)
#define z_errmsg SLIM_zlib_PREFIX(z_errmsg)
#define zcalloc SLIM_zlib_PREFIX(zcalloc)
#define zcfree SLIM_zlib_PREFIX(zcfree)
#define zlibCompileFlags SLIM_zlib_PREFIX(zlibCompileFlags)
#define zlibVersion SLIM_zlib_PREFIX(zlibVersion)

#endif
