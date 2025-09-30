/*
	dvb.h
	Copyright(c) 2005-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_DVB_CHANNEL_H
#define SLIM_DVB_CHANNEL_H

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_DVB_SCHEME

typedef struct iTDVBChannel_ iTDVBChannel;
struct iTDVBChannel_ {
	iTContentChannel fBase;	/* inherited: must be the first field */
	slim_int fStream;
};

typedef struct TDVBChannelClass_ TDVBChannelClass;

struct TDVBChannelClass_ {
	TContentChannelClass fBase;
	slim_int fObjectSize;
	slim_int fOpens;
	slim_int fReadChunk;
	slim_int (*fDVBContentOpenPeer)(slim_char *in_fname, slim_int in_flag);
	void (*fDVBContentClosePeer)(slim_int in_desc);
	slim_int (*fDVBContentReadPeer)(slim_int in_desc, void *out_buf, slim_int in_len);
	
	slim_bool (*fInit)(iTDVBChannel *iself, TDVBChannelClass *in_class, TContentSpec in_spec, slim_int in_flag);
	slim_int (*fDoOpen)(iTDVBChannel *iself, TContentSpec in_spec, TURLString in_url);
	slim_int (*fDoRead)(iTDVBChannel *iself, TContentSpec in_spec);
	void (*fDoClose)(iTDVBChannel *iself);
};

/* errors */
#define SLIM_DVB_E_GENERIC SLIM_E_GENERIC
enum {
	SLIM_DVB_E_OPEN = SLIM_DVB_ERROR_START,
		SLIM_DVB_E_READ,
		SLIM_DVB_ERROR_END
};


SLIM_END_C_LINKAGE

#endif /*SLIM_CONFIG_USE_DVB_SCHEME*/

#endif /*SLIM_DVB_CHANNEL_H*/
/*
	dvb.h
	Copyright(c) 2005-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_DVB_CHANNEL_H
#define SLIM_DVB_CHANNEL_H

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_DVB_SCHEME

typedef struct iTDVBChannel_ iTDVBChannel;
struct iTDVBChannel_ {
	iTContentChannel fBase;	/* inherited: must be the first field */
	slim_int fStream;
};

typedef struct TDVBChannelClass_ TDVBChannelClass;

struct TDVBChannelClass_ {
	TContentChannelClass fBase;
	slim_int fObjectSize;
	slim_int fOpens;
	slim_int fReadChunk;
	slim_int (*fDVBContentOpenPeer)(slim_char *in_fname, slim_int in_flag);
	void (*fDVBContentClosePeer)(slim_int in_desc);
	slim_int (*fDVBContentReadPeer)(slim_int in_desc, void *out_buf, slim_int in_len);
	
	slim_bool (*fInit)(iTDVBChannel *iself, TDVBChannelClass *in_class, TContentSpec in_spec, slim_int in_flag);
	slim_int (*fDoOpen)(iTDVBChannel *iself, TContentSpec in_spec, TURLString in_url);
	slim_int (*fDoRead)(iTDVBChannel *iself, TContentSpec in_spec);
	void (*fDoClose)(iTDVBChannel *iself);
};

/* errors */
#define SLIM_DVB_E_GENERIC SLIM_E_GENERIC
enum {
	SLIM_DVB_E_OPEN = SLIM_DVB_ERROR_START,
		SLIM_DVB_E_READ,
		SLIM_DVB_ERROR_END
};


SLIM_END_C_LINKAGE

#endif /*SLIM_CONFIG_USE_DVB_SCHEME*/

#endif /*SLIM_DVB_CHANNEL_H*/
