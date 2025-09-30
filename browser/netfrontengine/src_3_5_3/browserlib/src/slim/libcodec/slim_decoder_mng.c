/*
	slim_decoder_mng.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcodec.h>

#ifdef SLIM_CONFIG_USE_MNG

#include <ext/zlib/zlib.h>

/* The implementation of CLUT-special MNG is OK */
/* The implementation of MNG-LC with JNG is under construction */

/*****************************************************************
 * If you want to modify or maintain the following code,
 * you have to read the specification for MNG-LC carefully.
 *
 * ToDo: Customize the libpng in order to deal with
 *		 the additional PNG filter method (method 64).
 *
 *		 Alpha channels for JNG.
 *
 *		 Alpha blending with each layer.
 */

/******************** macro ********************/

/** If the following macro is defined, JNG (JPEG Network Graphics) is supported. */
#define SLIM_JNG_SUPPORTED

#ifdef SLIM_JNG_SUPPORTED
#include <slim/codec/ijgjpeg.h>
#endif

#define IS_OUTPUTTING_CLUT_INDEX(decoder) \
 ((decoder)->fCLUTSpecialMNGMode == slim_true && (decoder)->fUserPaletteTColor == slim_nil)

/** Peek positive 32 bits according as big-endian */
#define SLIM_PEEK_P32_BE(addr)	\
  ((slim_int)(SLIM_PEEK_32_BE_UA(addr) & 0x7fffffff))  /* Ignore MSB */

/** Peek signed 32 bits according as big endian */
#define SLIM_PEEK_S32_BE(addr)	\
  ((slim_int)SLIM_PEEK_32_BE_UA(addr))

/** Peek unsigned 16 bits according as big endian */
#define SLIM_PEEK_U16_BE(addr)	\
  ((slim_half)SLIM_PEEK_16_BE_UA(addr))

/** Peek unsigned 32 bits according as big endian */
#define SLIM_PEEK_U32_BE(addr)	\
  ((slim_word)SLIM_PEEK_32_BE_UA(addr))

/** Peek a boolean value stored in 8 bits */
#define SLIM_PEEK_BOOL8(addr) \
  ((slim_bool)*((slim_byte*)(addr)))

#define CHUNK_TYPE_CREATE(c1,c2,c3,c4) \
  ( (c1)<<24 | (c2)<<16 | (c3)<<8 | (c4) )


/* for SLIM_COLOR_CLUTINDEX */

/********* constant ********************************/

#define CHUNK_TYPE_UNKNOWN	0
#define CHUNK_TYPE_MHDR	 CHUNK_TYPE_CREATE('M','H','D','R')
#define CHUNK_TYPE_MEND	 CHUNK_TYPE_CREATE('M','E','N','D')
#define CHUNK_TYPE_TERM	 CHUNK_TYPE_CREATE('T','E','R','M')
#define CHUNK_TYPE_FRAM	 CHUNK_TYPE_CREATE('F','R','A','M')
#define CHUNK_TYPE_DEFI	 CHUNK_TYPE_CREATE('D','E','F','I')
#define CHUNK_TYPE_IHDR	 CHUNK_TYPE_CREATE('I','H','D','R')
#define CHUNK_TYPE_IDAT	 CHUNK_TYPE_CREATE('I','D','A','T')
#define CHUNK_TYPE_IEND	 CHUNK_TYPE_CREATE('I','E','N','D')
#define CHUNK_TYPE_PLTE	 CHUNK_TYPE_CREATE('P','L','T','E')
#define CHUNK_TYPE_tRNS	 CHUNK_TYPE_CREATE('t','R','N','S')
#define CHUNK_TYPE_BACK	 CHUNK_TYPE_CREATE('B','A','C','K')

#define CHUNK_TYPE_JHDR	 CHUNK_TYPE_CREATE('J','H','D','R')
#define CHUNK_TYPE_JDAT	 CHUNK_TYPE_CREATE('J','D','A','T')
#define CHUNK_TYPE_JDAA	 CHUNK_TYPE_CREATE('J','D','A','A')
#define CHUNK_TYPE_JSEP	 CHUNK_TYPE_CREATE('J','S','E','P')


SLIM_ROM slim_byte cSlim_MNG_Signature[] = {
	138, 77, 78, 71, 13, 10, 26, 10
};

#define SLIM_MNG_SIGNATURE_LEN (sizeof(cSlim_MNG_Signature) / sizeof(slim_byte))

/* Location in a MNG file */
#define LOCATION_OF_WIDTH (SLIM_MNG_SIGNATURE_LEN + 4 + 4)
#define LOCATION_OF_HEIGHT (LOCATION_OF_WIDTH + 4)


struct TMNGDecoder_;
typedef struct TMNGDecoder_ TMNGDecoder;


/******************** function ********************/

/** Return the CRC of the bytes in_buf[0..in_len-1]. */
static slim_word
slim_crc32(slim_byte *in_buf, slim_int in_len)
{
	slim_word calc_crc;

	calc_crc = crc32(0L, Z_NULL, 0);
	calc_crc = crc32(calc_crc, in_buf, in_len);
	return calc_crc;
}

/******* Classes (Struct) ************************************/

/**
 * MHDR chunk
 */
struct TMHDR_ {
	/**	 */
	TMNGDecoder *fDecoder;

	/**	 */
	slim_word fFrameWidth;

	/**	 */
	slim_word fFrameHeight;

	/**	 */
	slim_word fTicksPerSecond;

	/* Ignore the remaining fields of MHDR */
};
typedef struct TMHDR_ TMHDR;


/**
 * DEFI chunk
 */
struct TDEFI_ {
	/**	 */
	TMNGDecoder *fDecoder;

	/**	 */
	slim_int fObjectId;

	/**	 */
	slim_bool fDoNotShowFlag;

	/**	 */
	slim_bool fConcreteFlag;

	/**	 */
	slim_int fXLocation;

	/**	 */
	slim_int fYLocation;

	/** Left Clipping boundary */
	slim_int fLeftCb;

	/** Right Clipping boundary */
	slim_int fRightCb;

	/** Top Clipping boundary */
	slim_int fTopCb;

	/** Bottom Clipping boundary */
	slim_int fBottomCb;
};
typedef struct TDEFI_ TDEFI;


#define TPLTE_MAX_ENTRIES 256
/**
 * PLTE chunk
 */
struct TPLTE_ {
	/**	 */
	TMNGDecoder *fDecoder;

	/**	 */
	slim_byte fRedEntry[TPLTE_MAX_ENTRIES];

	/**	 */
	slim_byte fGreenEntry[TPLTE_MAX_ENTRIES];

	/**	 */
	slim_byte fBlueEntry[TPLTE_MAX_ENTRIES];

	/**	 */
	slim_int fEntries;
};
typedef struct TPLTE_ TPLTE;


#define TtRNS_MAX_ENTRIES 256
/**
 * tRNS chunk
 */
struct TtRNS_ {
	/**	 */
	TMNGDecoder *fDecoder;

	/* The following members are used for normal transparency */
	/* used in color-type 3									  */

	/**	PNG native opacity */
	slim_byte fAlphaEntry[TtRNS_MAX_ENTRIES];

	/**	 */
	slim_int fEntries;


	/* The following members are used for single transparency */
	/* used in color-type 0 or 2							  */

	/** The gray-level to be treated as transparent in color-type 0 */
	slim_int fGray;

	/** The red-level to be treated as transparent in color-type 2 */
	slim_int fRed;

	/** The green-level to be treated as transparent in color-type 2 */
	slim_int fGreen;

	/** The blue-level to be treated as transparent in color-type 2 */
	slim_int fBlue;
};
typedef struct TtRNS_ TtRNS;


/**
 * TERM chunk
 */
struct TTERM_ {
	/**	 */
	TMNGDecoder *fDecoder;

	/**	 */
	slim_int fTerminationAction;

	/**	 */
	slim_int fActionAfterIterations;

	/** Delay (ticks) before repeating the sequence. */
	slim_word fDelay;

	/**	 */
	slim_word fIterationMax;
};
typedef struct TTERM_ TTERM;

enum TTERM_ACTION_ {
	TTERM_ACTION_SHOW_THE_LAST_FRAME = 0,
	TTERM_ACTION_CEASE_DISPLAYING_ANYTHING = 1,
	TTERM_ACTION_SHOW_THE_FIRST_FRAME = 2,
	TTERM_ACTION_REPEAT_THE_SEQUENCE = 3,
	TTERM_ACTIONS
};

#define TTERM_INFINITY 0x7fffffff


/**
 * BACK chunk
 */
struct TBACK_ {
	/**	 */
	TMNGDecoder *fDecoder;

	/**	 */
	slim_word fRedBackground;

	/**	 */
	slim_word fGreenBackground;

	/**	 */
	slim_word fBlueBackground;

	/** */
	slim_bool fMandatoryBackground;
};
typedef struct TBACK_ TBACK;


/**
 * FRAM chunk
 */
struct TFRAM_ {
	/**	 */
	TMNGDecoder *fDecoder;

	/**	 */
	slim_int fFramingMode;

	/* Subframe_name and Separator are ignored. */

	/**	 */
	slim_int fChangeInterframeDelay;

	/**	 */
	slim_int fChangeTimeoutAndTermination;

	/**	 */
	slim_int fChangeSubframeClippingBoundaries;

	/**	 */
	slim_int fChangeSyncIdList;

	/** Interframe delay (ticks) */
	slim_word fInterframeDelay;

	/**	 */
	slim_word fTimeout;

	/**	 */
	slim_int fLayerClippingBoundaryDeltaType;

	/** Left layer clipping boundary */
	slim_word fLeftLayerCb;

	/** Right layer clipping boundary */
	slim_word fRightLayerCb;

	/** Top layer clipping boundary */
	slim_word fTopLayerCb;

	/** Bottom layer clipping boundary */
	slim_word fBottomLayerCb;

	/**	 */
	slim_word fSyncId;
};
typedef struct TFRAM_ TFRAM;

enum TFRAM_MOME_ {
	TFRAM_MODE_DO_NOT_CHANGE = 0,
	TFRAM_MODE_NOBACKGROUND_DELAY = 1,
	TFRAM_MODE_NOBACKGROUND_NODELAY = 2,
	TFRAM_MODE_BACKGROUND_DELAY = 3,
	TFRAM_MODE_BACKGROUND_NODELAY = 4
};

enum TFRAM_3A_ {
	TFRAM_3A_NO = 0,
	TFRAM_3A_YES_SUBFRAME = 1,
	TFRAM_3A_YES_RESET = 2
};

enum TFRAM_9A_ {
	TFRAM_9A_NO = 0,
	TFRAM_9A_DETERMINISTIC_SUBFRAME = 1,
	TFRAM_9A_DETERMINISTIC_RESET = 2,
	TFRAM_9A_DECODER_SUBFRAME = 3,
	TFRAM_9A_DECODER_RESET = 4,
	TFRAM_9A_USER_SUBFRAME = 5,
	TFRAM_9A_USER_RESET = 6,
	TFRAM_9A_EXTERNAL_SUBFRAME = 7,
	TFRAM_9A_EXTERNAL_RESET = 8
};

enum TFRAM_LAYER_CB_ {
	TFRAM_LAYER_CB_DIRECT_VALUE = 0,
	TFRAM_LAYER_CB_USE_DELTA = 1
};

#define TFRAM_INFINITY 0x7fffffff


/**
 * Frame properties
 */
struct TFrameProp_ {
	/**	 */
	TMNGDecoder *fDecoder;

	/**	 */
	slim_int fFramingMode;

	/* Subframe_name and Separator are ignored. */

	/** Interframe delay (ticks) */
	slim_word fInterframeDelay;

	/**	 */
	slim_word fTimeout;

	/** */
	slim_int fTermination;

	/** Left layer clipping boundary */
	slim_word fLeftLayerCb;

	/** Right layer clipping boundary */
	slim_word fRightLayerCb;

	/** Top layer clipping boundary */
	slim_word fTopLayerCb;

	/** Bottom layer clipping boundary */
	slim_word fBottomLayerCb;

	/**	 */
	slim_word fSyncId;
};
typedef struct TFrameProp_ TFrameProp;

enum TFrameProp_TERMINATION_ {
	TFrameProp_TERMINATION_DETERMINISTIC = 0,
	TFrameProp_TERMINATION_DECODER_DISCRETION = 1,
	TFrameProp_TERMINATION_USER_DISCRETION = 2,
	TFrameProp_TERMINATION_EXTERNAL_SIGNAL = 3,
	TFrameProp_TERMINATIONS
};

#define FrameProp_ToTERMINATION(changeTimeoutAndTermination) \
 ( ((changeTimeoutAndTermination) - 1) / 2 )


#ifdef SLIM_JNG_SUPPORTED
/**
 * JHDR chunk
 */
struct TJHDR_ {
	/**	 */
	TMNGDecoder *fDecoder;

	/**	 */
	slim_word fWidth;

	/**	 */
	slim_word fHeight;

	/**	 */
	slim_int fColorType;

	/** */
	slim_int fImageSampleDepth;

	/** */
	slim_int fImageCompressionMethod;

	/** */
	slim_int fImageInterlaceMethod;

	/** */
	slim_int fAlphaSampleDepth;

	/** */
	slim_int fAlphaCompressionMethod;

	/** */
	slim_int fAlphaFilterMethod;

	/** */
	slim_int fAlphaInterlaceMethod;
};
typedef struct TJHDR_ TJHDR;

#endif /* SLIM_JNG_SUPPORTED */

/**
 * MNG decoder.
 *
 * This decoder supports
 * MNG-LC (Multiple-image Network Graphics -- Low Complexity) Format Version 1.0
 *
 * If you deal with a CLUT-Special MNG, use TMNGDecoder_SetCLUTSpecialMNGMode().
 * If you want an easy handling of a CLUT-Special MNG, use TMNGDecoder_SetUserPalette().
 *
 * Fetching all chunks, including PNG-related chunks, is responsible for TMNGDecoder.
 */
struct TMNGDecoder_ {
	/**	 */
	iTImageDecoder fBase;

	/** A given {@l TWWWImage} at TMNGDecoder_Progress() */
	TWWWImage fImage;

	/** A temporary {@l TWWWImage} that is used for receiving pixmap */
	/** from {@l TLIBPNGDecoder}.										 */
	TWWWImage fTmpImage;


	/*** For saving the current location of data buffer ***/

	/** 
	 * The start offset of the current chunk data.
	 *
	 * @ 0				  fChunkStart		  fChunkNext
	 * @ +================+===================+========================+
	 * @ |$$$ consumed $$$|%% current chunk %%|						   |
	 * @ |####### available MNG data #############| => =>			   |
	 * @ +========================================+====================+
	 * @ |<--------- in_cur_len ----------------->|					   |
	 * @ |<----------------------- in_whole_len ---------------------->|
	 */
	slim_int fChunkStart;

	/** The next offset of the current chunk data that this decoder will read */
	slim_int fChunkNext;

	/** The start offset of the current PNG data. */
	slim_int fEmbeddedPNGStart;


	/** The state of this decoder */
	slim_int fState;

	/** The polling state */
	slim_int fPoll;

	/** For using TLIBPNGDecoder */
	TImageDecoder fLIBPNGDecoder;

#ifdef SLIM_JNG_SUPPORTED
	/** For using TIJGJPEGDecoder */
	TImageDecoder fIJGJPEGDecoder;
#endif

	/** The MHDR chunk */
	TMHDR fMHDR;

	/** The current DEFI chunk */
	TDEFI fDEFI;

	/** The global PLTE chunk  */
	TPLTE fPLTE;

	/** The global tRNS chunk */
	TtRNS ftRNS;

	/** The TERM chunk */
	TTERM fTERM;

	/** The current BACK chunk */
	TBACK fBACK;

	/** The current FRAM chunk */
	TFRAM fFRAM;

	/** The current frame properties */
	TFrameProp fCurrentFrameProp;

	/** The default frame properties */
	TFrameProp fDefaultFrameProp;

#ifdef SLIM_JNG_SUPPORTED
	/** The current JNG JHDR chunk */
	TJHDR fJHDR;
#endif

	/**
	 * If #fCLUTSpecialMNGMode == slim_true and #fUserPalette != slim_nil,
	 * this user palette is to be used.
	 *
	 * This is usefull for easy handling of ARIB STD-B24 CLUT-Special MNG.
	 */
	TColor *fUserPaletteTColor;

	/** The number of {@l TColor}s in the #fUserPaletteTColor */
	slim_int fUserPaletteSize;

	/** Force the decoder to treat input data as CLUT-special MNG */
	slim_bool fCLUTSpecialMNGMode;


	/** The number of frames that compose {@c fImage}. */
	slim_int fFrames;

	/** The number of foreground layers in the current frame */
	slim_int fForegroundLayers;
};

/***** constant *********/

enum TMNGDecoder_STATE_ {
	/** The first state */
	TMNGDecoder_STATE_START,

	/** Processing a solo PNG */
	TMNGDecoder_STATE_SOLO_PNG,

	/** Processing global chunks */
	TMNGDecoder_STATE_GLOBAL,

	/** Processing PNG-related chunks */
	TMNGDecoder_STATE_EMBEDDED_PNG,

	/** Processing JNG-related chunks */
	TMNGDecoder_STATE_EMBEDDED_JNG,

	/** Processing JNG's JDAT chunks */
	TMNGDecoder_STATE_EMBEDDED_JNG_JDAT,

	/** Decoding is finished */
	TMNGDecoder_STATE_FINISHED,

	/** Something Wrong */
	TMNGDecoder_STATE_ERROR
};

/************** Classes (Method) **********************************/

/*** Wrapper methods ***/

static TImageDecoder
LIBPNGDecoder_New0(TMNGDecoder *in_MNGDecoder)
{
    TMNGDecoderClass *mngClass = (TMNGDecoderClass *)in_MNGDecoder->fBase.fClass;
    TLIBPNGDecoderClass *pngClass = (TLIBPNGDecoderClass *)mngClass->fLIBPNGDecoderClass;
	return (*pngClass->fBase.fNewProc)(pngClass);
}

static void
TLIBPNGDecoder_Delete0(TImageDecoder in_decoder, TMNGDecoder *in_MNGDecoder)
{
    TMNGDecoderClass *mngClass = (TMNGDecoderClass *)in_MNGDecoder->fBase.fClass;
    TLIBPNGDecoderClass *pngClass = (TLIBPNGDecoderClass *)mngClass->fLIBPNGDecoderClass;
	(*pngClass->fBase.fDeleteProc)(in_decoder);
}

static slim_int
TLIBPNGDecoder_Progress0(TImageDecoder in_decoder, TWWWImage in_image,
                      slim_byte *in_buf, slim_int in_cur_len, slim_int in_whole_len,
                      TMNGDecoder *in_MNGDecoder)
{
    TMNGDecoderClass *mngClass = (TMNGDecoderClass *)in_MNGDecoder->fBase.fClass;
    TLIBPNGDecoderClass *pngClass = (TLIBPNGDecoderClass *)mngClass->fLIBPNGDecoderClass;
	return (*pngClass->fBase.fProgressProc)(in_decoder, in_image,
                                            in_buf, in_cur_len, in_whole_len, -1, -1);
}

#ifdef SLIM_JNG_SUPPORTED

static TImageDecoder
IJGJPEGDecoder_New0(TMNGDecoder *in_MNGDecoder)
{
    TMNGDecoderClass *mngClass = (TMNGDecoderClass *)in_MNGDecoder->fBase.fClass;
    TIJGJPEGDecoderClass *ijgjpegClass = (TIJGJPEGDecoderClass *)mngClass->fIJGJPEGDecoderClass;
	return (*ijgjpegClass->fBase.fNewProc)(ijgjpegClass);
}

static void
TIJGJPEGDecoder_Delete0(TImageDecoder in_decoder, TMNGDecoder *in_MNGDecoder)
{
    TMNGDecoderClass *mngClass = (TMNGDecoderClass *)in_MNGDecoder->fBase.fClass;
    TIJGJPEGDecoderClass *ijgjpegClass = (TIJGJPEGDecoderClass *)mngClass->fIJGJPEGDecoderClass;
	(*ijgjpegClass->fBase.fDeleteProc)(in_decoder);
}

static slim_int
TIJGJPEGDecoder_Progress0(TImageDecoder in_decoder, TWWWImage in_image,
						  slim_byte *in_buf, slim_int in_cur_len, slim_int in_whole_len,
                          TMNGDecoder *in_MNGDecoder)
{
    TMNGDecoderClass *mngClass = (TMNGDecoderClass *)in_MNGDecoder->fBase.fClass;
    TIJGJPEGDecoderClass *ijgjpegClass = (TIJGJPEGDecoderClass *)mngClass->fIJGJPEGDecoderClass;
	return (*ijgjpegClass->fBase.fProgressProc)(in_decoder, in_image,
                                                in_buf, in_cur_len, in_whole_len, -1, -1);
}

#endif /* SLIM_JNG_SUPPORTED */


/*** TMHDR ***/

/**
 * @return	slim_true if success.
 *			slim_false if failure.
 */
static slim_bool
TMHDR_ScanData(TMHDR *self, slim_byte *in_data, slim_int in_data_len)
{
	if (in_data_len < 4 + 4 + 4)
		return slim_false;
	self->fFrameWidth = SLIM_PEEK_U32_BE(in_data);
	self->fFrameHeight = SLIM_PEEK_U32_BE(in_data + 4);
	self->fTicksPerSecond = SLIM_PEEK_U32_BE(in_data + 4 + 4);
	return slim_true;
}

static void
TMHDR_Initialize(TMHDR *self, TMNGDecoder *in_decoder)
{
	self->fDecoder = in_decoder;
	self->fFrameWidth = 0;
	self->fFrameHeight = 0;
	self->fTicksPerSecond = 0;
}
static void
TMHDR_Finalize(TMHDR *self)
{
	self->fDecoder = slim_nil;
}

/*** TDEFI ***/

/**
 * @return	slim_true if success.
 *			slim_false if failure.
 */
static slim_bool
TDEFI_ScanData(TDEFI *self, slim_byte *in_data, slim_int in_data_len)
{
	slim_int off = 0;

	if (off + 2 > in_data_len)
		return slim_false;
	self->fObjectId = SLIM_PEEK_U16_BE(in_data + off);	off += 2;

	if (off + 1 > in_data_len)
		return slim_true;
	self->fDoNotShowFlag = SLIM_PEEK_BOOL8(in_data + off);	off += 1;

	if (off + 1 > in_data_len)
		return slim_true;
	self->fConcreteFlag = SLIM_PEEK_BOOL8(in_data + off);  off += 1;

	if (off + 4 + 4 > in_data_len)
		return slim_true;
	self->fXLocation = SLIM_PEEK_S32_BE(in_data + off);	off += 4;
	self->fYLocation = SLIM_PEEK_S32_BE(in_data + off);	off += 4;

	if (off + 4 + 4 + 4 + 4 > in_data_len)
		return slim_true;
	self->fLeftCb = SLIM_PEEK_S32_BE(in_data + off);	 off += 4;
	self->fRightCb = SLIM_PEEK_S32_BE(in_data + off);  off += 4;
	self->fTopCb = SLIM_PEEK_S32_BE(in_data + off);	off += 4;
	self->fBottomCb = SLIM_PEEK_S32_BE(in_data + off);  off += 4;
	
	return slim_true;
}

static void
TDEFI_Initialize(TDEFI *self, TMNGDecoder *in_decoder)
{
	self->fDecoder = in_decoder;
	self->fObjectId = 0;
	self->fDoNotShowFlag = slim_false;
	self->fConcreteFlag = slim_false;
	self->fXLocation = 0;
	self->fYLocation = 0;
	self->fLeftCb = 0;
	self->fRightCb = in_decoder->fMHDR.fFrameWidth;
	self->fTopCb = 0;
	self->fBottomCb = in_decoder->fMHDR.fFrameHeight;
}
static void
TDEFI_Finalize(TDEFI *self)
{
	self->fDecoder = slim_nil;
}

/*** TPLTE ***/

/**
 * @return	slim_true if success.
 *			slim_false if failure.
 */
static slim_bool
TPLTE_ScanData(TPLTE *self, slim_byte *in_data, slim_int in_data_len)
{
	slim_int i = 0;

	self->fEntries = in_data_len / 3;
	if (self->fEntries > TPLTE_MAX_ENTRIES || self->fEntries < 0)
		return slim_false;
	while (i < self->fEntries) {
		self->fRedEntry[i]	 = *(in_data + 3*i+0);
		self->fGreenEntry[i] = *(in_data + 3*i+1);
		self->fBlueEntry[i]	 = *(in_data + 3*i+2);
		i += 1;
	}
	return slim_true;
}

static void
TPLTE_Initialize(TPLTE *self, TMNGDecoder *in_decoder)
{
	self->fDecoder = in_decoder;
	self->fEntries = 0;
}
static void
TPLTE_Finalize(TPLTE *self)
{
	self->fDecoder = slim_nil;
	self->fEntries = 0;
}

/*** TtRNS ***/

/**
 * Scan data for normal transparency.
 *
 * @return	slim_true if success.
 *			slim_false if failure.
 */
static slim_bool
TtRNS_ScanDataNormal(TtRNS *self, slim_byte *in_data, slim_int in_data_len)
{
	slim_int i;

	self->fEntries = in_data_len;
	for (i = 0; i < self->fEntries; i++)
		self->fAlphaEntry[i] = *(in_data + i);
	return slim_true;
}
/**
 * Scan data for single transparency.
 *
 * @return	slim_true if success.
 *			slim_false if failure.
 */
static slim_bool
TtRNS_ScanDataSingle(TtRNS *self, slim_byte *in_data, slim_int in_data_len)
{
	if (in_data_len < 2)
		return slim_false;
	self->fGray = SLIM_PEEK_U16_BE(in_data);

	if (in_data_len < 2 + 2 + 2)
		return slim_true;
	self->fRed	 = SLIM_PEEK_U16_BE(in_data + 0);
	self->fGreen = SLIM_PEEK_U16_BE(in_data + 2);
	self->fBlue	 = SLIM_PEEK_U16_BE(in_data + 4);

	return slim_true;
}
/**
 * @return	slim_true if success.
 *			slim_false if failure.
 */
static slim_bool
TtRNS_ScanData(TtRNS *self, slim_byte *in_data, slim_int in_data_len)
{
	slim_bool ret;
	ret = TtRNS_ScanDataNormal(self, in_data, in_data_len);
	ret = ret || TtRNS_ScanDataSingle(self, in_data, in_data_len);
	return ret;
}

static void
TtRNS_Initialize(TtRNS *self, TMNGDecoder *in_decoder)
{
	self->fDecoder = in_decoder;
	self->fEntries = 0;
	self->fGray = 0;
	self->fRed = 0;
	self->fGreen = 0;
	self->fBlue = 0;
}
static void
TtRNS_Finalize(TtRNS *self)
{
	self->fDecoder = slim_nil;
}

/*** TTERM ***/

/**
 * @return	slim_true if success.
 *			slim_false if failure.
 */
static slim_bool
TTERM_ScanData(TTERM *self, slim_byte *in_data, slim_int in_data_len)
{
	slim_int off = 0;

	if (off + 1 > in_data_len)
		return slim_false;
	self->fTerminationAction = *(in_data + off);  off += 1;
	if (self->fTerminationAction < 0 || 3 < self->fTerminationAction)
		return slim_false;

	if (self->fTerminationAction != 3) {
		return slim_true;
	} else {
		if (off + 1 + 4 + 4 > in_data_len)
			return slim_false;
	}
	self->fActionAfterIterations = *(in_data + off);	 off += 1;
	if (self->fActionAfterIterations < 0 || 2 < self->fActionAfterIterations)
		return slim_false;
	self->fDelay = SLIM_PEEK_U32_BE(in_data + off);	 off += 4;
	self->fIterationMax = SLIM_PEEK_U32_BE(in_data + off);	off += 4;
	
	return slim_true;
}

static void
TTERM_Initialize(TTERM *self, TMNGDecoder *in_decoder)
{
	self->fDecoder = in_decoder;
	self->fTerminationAction = TTERM_ACTION_SHOW_THE_LAST_FRAME;
	self->fActionAfterIterations = TTERM_ACTION_SHOW_THE_LAST_FRAME;
	self->fDelay = 0;
	self->fIterationMax = 1; /* Ugh! */
}
static void
TTERM_Finalize(TTERM *self)
{
	self->fDecoder = slim_nil;
}

/*** TBACK ***/

/**
 * @return	slim_true if success.
 *			slim_false if failure.
 */
static slim_bool
TBACK_ScanData(TBACK *self, slim_byte *in_data, slim_int in_data_len)
{
	slim_int off = 0;

	if (off + 2 + 2 + 2 > in_data_len)
		return slim_false;
	self->fRedBackground = SLIM_PEEK_U16_BE(in_data + off);	 off += 2;
	self->fGreenBackground = SLIM_PEEK_U16_BE(in_data + off);  off += 2;
	self->fBlueBackground = SLIM_PEEK_U16_BE(in_data + off);  off += 2;

	if (off + 1 > in_data_len)
		return slim_true;
	self->fMandatoryBackground = SLIM_PEEK_BOOL8(in_data + off);  off += 1;
	
	return slim_true;
}

static void
TBACK_Initialize(TBACK *self, TMNGDecoder *in_decoder)
{
	self->fDecoder = in_decoder;
	self->fRedBackground = 0;
	self->fGreenBackground = 0;
	self->fBlueBackground = 0;
	self->fMandatoryBackground = slim_false;
}
static void
TBACK_Finalize(TBACK *self)
{
	self->fDecoder = slim_nil;
}

/*** TFRAM ***/

/**
 * @return	slim_true if success.
 *			slim_false if failure.
 */
static slim_bool
TFRAM_ScanData(TFRAM *self, slim_byte *in_data, slim_int in_data_len)
{
	slim_int off = 0;
	
	if (off + 1 > in_data_len)
		return slim_false;
	self->fFramingMode = *(in_data + off);	off += 1;

	if (off + 1 > in_data_len)
		return slim_true;
	/* Subframe_name and Separator are ignored. */
	while (in_data[off++] != 0) {
		if (off + 1 > in_data_len)
			return slim_false;
	}

	if (off + 1 > in_data_len)
		return slim_true;
	self->fChangeInterframeDelay = *(in_data + off);  off += 1;

	if (off + 1 > in_data_len)
		return slim_true;
	self->fChangeTimeoutAndTermination = *(in_data + off);	off += 1;

	if (off + 1 > in_data_len)
		return slim_true;
	self->fChangeSubframeClippingBoundaries = *(in_data + off);	 off += 1;

	if (off + 1 > in_data_len)
		return slim_true;
	self->fChangeSyncIdList = *(in_data + off);	 off += 1;

	if (self->fChangeInterframeDelay == 0)
		return slim_true;
	if (off + 4 > in_data_len)
		return slim_false;
	self->fInterframeDelay = SLIM_PEEK_U32_BE(in_data + off);  off += 4;
	
	if (self->fChangeTimeoutAndTermination == 0)
		return slim_true;
	if (off + 4 > in_data_len)
		return slim_false;
	self->fTimeout = SLIM_PEEK_U32_BE(in_data + off);  off += 4;
	
	if (self->fChangeSubframeClippingBoundaries == 0)
		return slim_true;
	if (off + 1 + 4 + 4 + 4 + 4 > in_data_len)
		return slim_false;
	self->fLayerClippingBoundaryDeltaType = *(in_data + off);  off += 1;
	self->fLeftLayerCb	 = SLIM_PEEK_U32_BE(in_data + off);	 off += 4;
	self->fRightLayerCb	 = SLIM_PEEK_U32_BE(in_data + off);	 off += 4;
	self->fTopLayerCb	 = SLIM_PEEK_U32_BE(in_data + off);	 off += 4;
	self->fBottomLayerCb = SLIM_PEEK_U32_BE(in_data + off);	 off += 4;

	if (self->fChangeSyncIdList == 0)
		return slim_true;
	if (off + 4 > in_data_len)
		return slim_false;
	self->fSyncId = SLIM_PEEK_U32_BE(in_data + off);  off += 4;

	return slim_true;
}

static void
TFRAM_Initialize(TFRAM *self, TMNGDecoder *in_decoder)
{
	self->fDecoder = in_decoder;
	self->fFramingMode = TFRAM_MODE_DO_NOT_CHANGE;
	self->fChangeInterframeDelay = TFRAM_3A_NO;
	self->fChangeTimeoutAndTermination = TFRAM_9A_NO;
	self->fChangeSubframeClippingBoundaries = TFRAM_3A_NO;
	self->fChangeSyncIdList = TFRAM_3A_NO;
	self->fInterframeDelay = 1;
	self->fTimeout = TFRAM_INFINITY;
	self->fLayerClippingBoundaryDeltaType = TFRAM_LAYER_CB_DIRECT_VALUE;
	self->fLeftLayerCb = 0;
	self->fRightLayerCb = in_decoder->fMHDR.fFrameWidth;
	self->fTopLayerCb = 0;
	self->fBottomLayerCb = in_decoder->fMHDR.fFrameHeight;
	self->fSyncId = 0;
}
static void
TFRAM_Finalize(TFRAM *self)
{
	self->fDecoder = slim_nil;
}

static void
TFRAM_UpdateFrameProp(TFRAM *self, TFrameProp *defaultFrameProp, TFrameProp *currentFrameProp)
{
	if (self->fFramingMode > 0) {
		if (IS_OUTPUTTING_CLUT_INDEX(self->fDecoder)) {
			/* Note: Use FramingMode3 in order to conform to BSTC(NS106024) */
			defaultFrameProp->fFramingMode = currentFrameProp->fFramingMode = TFRAM_MODE_BACKGROUND_DELAY;
		} else {
			defaultFrameProp->fFramingMode = currentFrameProp->fFramingMode = self->fFramingMode;
		}
	}

	if (self->fChangeInterframeDelay > 0) {
		currentFrameProp->fInterframeDelay = self->fInterframeDelay;
		if (self->fChangeInterframeDelay == 2)
			defaultFrameProp->fInterframeDelay = currentFrameProp->fInterframeDelay;
	}
	if (self->fChangeTimeoutAndTermination > 0) {
		currentFrameProp->fTimeout = self->fTimeout;
		currentFrameProp->fTermination = FrameProp_ToTERMINATION(self->fChangeTimeoutAndTermination);
		if (self->fChangeTimeoutAndTermination % 2 == 0) {
			defaultFrameProp->fTimeout = currentFrameProp->fTimeout;
			defaultFrameProp->fTermination = currentFrameProp->fTermination;
		}
	}
	if (self->fChangeSubframeClippingBoundaries > 0) {
		if (self->fLayerClippingBoundaryDeltaType == TFRAM_LAYER_CB_DIRECT_VALUE) {
			currentFrameProp->fLeftLayerCb	 = self->fLeftLayerCb;
			currentFrameProp->fRightLayerCb	 = self->fRightLayerCb;
			currentFrameProp->fTopLayerCb	 = self->fTopLayerCb;
			currentFrameProp->fBottomLayerCb = self->fBottomLayerCb;
		} else /* USE DELATA */ {
			currentFrameProp->fLeftLayerCb	 += self->fLeftLayerCb;
			currentFrameProp->fRightLayerCb	 += self->fRightLayerCb;
			currentFrameProp->fTopLayerCb	 += self->fTopLayerCb;
			currentFrameProp->fBottomLayerCb += self->fBottomLayerCb;
		}
		if (self->fChangeSubframeClippingBoundaries == 2) {
			defaultFrameProp->fLeftLayerCb	 = currentFrameProp->fLeftLayerCb;
			defaultFrameProp->fRightLayerCb	 = currentFrameProp->fRightLayerCb;
			defaultFrameProp->fTopLayerCb	 = currentFrameProp->fTopLayerCb;
			defaultFrameProp->fBottomLayerCb = currentFrameProp->fBottomLayerCb;
		}
	}
	if (self->fChangeSyncIdList > 0) {
		currentFrameProp->fSyncId = self->fSyncId;
		if (self->fChangeSyncIdList == 2) 
			defaultFrameProp->fSyncId = self->fSyncId;
	}
}

/*** TFrameProp ***/

static void
TFrameProp_CopyFrom(TFrameProp *self, TFrameProp *in_prop)
{
	self->fFramingMode = in_prop->fFramingMode;
	self->fInterframeDelay = in_prop->fInterframeDelay;
	self->fTimeout = in_prop->fTimeout;
	self->fTermination = in_prop->fTermination;
	self->fLeftLayerCb = in_prop->fLeftLayerCb;
	self->fRightLayerCb = in_prop->fRightLayerCb;
	self->fTopLayerCb = in_prop->fTopLayerCb;
	self->fBottomLayerCb = in_prop->fBottomLayerCb;
	self->fSyncId = in_prop->fSyncId;
}

static void
TFrameProp_Initialize(TFrameProp *self, TMNGDecoder *in_decoder)
{
	self->fDecoder = in_decoder;
	if (IS_OUTPUTTING_CLUT_INDEX(self->fDecoder)) {
		/* Note: Use FramingMode3 in order to conform to BSTC(NS106024) */
		self->fFramingMode = TFRAM_MODE_BACKGROUND_DELAY;
	} else {
		self->fFramingMode = TFRAM_MODE_NOBACKGROUND_DELAY;
	}
	self->fInterframeDelay = 1;
	self->fTimeout = TFRAM_INFINITY;
	self->fTermination = TFrameProp_TERMINATION_DETERMINISTIC;
	self->fLeftLayerCb = 0;
	self->fRightLayerCb = in_decoder->fMHDR.fFrameWidth;
	self->fTopLayerCb = 0;
	self->fBottomLayerCb = in_decoder->fMHDR.fFrameHeight;
	self->fSyncId = 0;
}

static void
TFrameProp_Finalize(TFrameProp *self)
{
}

#ifdef SLIM_JNG_SUPPORTED

/*** TJHDR ***/

/**
 * @return	slim_true if success.
 *			slim_false if failure.
 */
static slim_bool
TJHDR_ScanData(TJHDR *self, slim_byte *in_data, slim_int in_data_len)
{
	slim_int off = 0;
	if (in_data_len < 4 + 4 + 1 * 8)
		return slim_false;
	self->fWidth   = SLIM_PEEK_U32_BE(in_data + off);  off += 4;
	self->fHeight  = SLIM_PEEK_U32_BE(in_data + off);  off += 4;
	self->fColorType			  = *(in_data + off);  off += 1;
	self->fImageSampleDepth		  = *(in_data + off);  off += 1;
	self->fImageCompressionMethod = *(in_data + off);  off += 1;
	self->fImageInterlaceMethod	  = *(in_data + off);  off += 1;
	self->fAlphaSampleDepth		  = *(in_data + off);  off += 1;
	self->fAlphaCompressionMethod = *(in_data + off);  off += 1;
	self->fAlphaFilterMethod	  = *(in_data + off);  off += 1;
	self->fAlphaInterlaceMethod	  = *(in_data + off);  off += 1;
	return slim_true;
}

static void
TJHDR_Initialize(TJHDR *self, TMNGDecoder *in_decoder)
{
	self->fDecoder = in_decoder;
	self->fWidth = 0;
	self->fHeight = 0;
	self->fColorType = 0;
	self->fImageSampleDepth = 0;
	self->fImageCompressionMethod = 0;
	self->fImageInterlaceMethod = 0;
	self->fAlphaSampleDepth = 0;
	self->fAlphaCompressionMethod = 0;
	self->fAlphaFilterMethod = 0;
	self->fAlphaInterlaceMethod = 0;
}
static void
TJHDR_Finalize(TJHDR *self)
{
	self->fDecoder = slim_nil;
}

#endif /* SLIM_JNG_SUPPORTED */


/*** TMNGDecoder ***/

/**
 * Delete the user palette.
 */
static void
TMNGDecoder_DeleteUserPalette(TMNGDecoder *self)
{
	if (self->fUserPaletteTColor)
		slim_memory_free(self->fUserPaletteTColor);
	self->fUserPaletteTColor = slim_nil;
	self->fUserPaletteSize = 0;
}

/**
 * Check the MNG signature.
 *
 * @param  in_buf  the buffer where the MNG data is stored.
 * @param  in_length  the length of the buffer.
 *
 * @return	true  if the signature of the MNG data is valid.
 */
slim_bool
MNGDecoder_IsValidSignature(slim_byte *in_buf, slim_int in_length)
{
	if (in_length < SLIM_MNG_SIGNATURE_LEN) {
		return slim_false;
	}
	if (slim_memcmp(in_buf, (void*)cSlim_MNG_Signature, SLIM_MNG_SIGNATURE_LEN) == 0) {
		return slim_true;
	} else {
		return slim_false;
	}
}

/**
 * Directly get the size of the image in a MNG data.
 *
 * @param in_buf   the buffer where a MNG data is stored.
 * @param in_cur_len   the current length of available MNG data.
 * @param in_whole_len	 the whole length of a MNG data.
 * @param *out_width   the width of an image.
 * @param *out_height	the height of an image.
 *
 * @return the polling state.
 */
static slim_int
MNGDecoder_GetSize(void *in_buf, slim_int in_cur_len, slim_int in_whole_len,
	slim_int in_output_width, slim_int in_output_height, slim_int *out_width, slim_int *out_height)
{
	slim_byte *p;
	slim_int w, h;
	
	if (in_cur_len < LOCATION_OF_HEIGHT + 4) {
		if (in_cur_len == in_whole_len)
			return SLIM_POLL_ERROR;
		return SLIM_POLL_CONTINUE;
	}
	p = in_buf;
	if (MNGDecoder_IsValidSignature(p, in_cur_len) == slim_false) {
		if (LIBPNGDecoder_IsValidSignature(p, in_cur_len) == slim_false)
			return SLIM_POLL_ERROR;
	}
	w = SLIM_PEEK_P32_BE(&p[LOCATION_OF_WIDTH]);
	h = SLIM_PEEK_P32_BE(&p[LOCATION_OF_HEIGHT]);
	if (w <= 0 || h <= 0)
		return SLIM_POLL_ERROR;
	*out_width = w;
	*out_height = h;
	return SLIM_POLL_DONE;
}

/**
 * Create a new MNG decoder.
 *
 * @return	slim_nil  if creating a new MNG decoder is failed.
 *			handle of TImageDecoder	 if success.
 */
static TImageDecoder
MNGDecoder_New(void *in_class)
{
	slim_handle h;
	TMNGDecoder *self;

	/*SLIM_DP(("MNGDecoder_New()"));*/
	SLIM_FROM_PUSH(SLIM_CODEC_FROM_MNG);
	h = slim_handle_alloc(sizeof(TMNGDecoder));
	SLIM_FROM_POP();
	if (h == slim_nil)
		return slim_nil;
	self = slim_handle_lock(h);

	self->fBase.fClass = in_class;

	self->fImage = slim_nil;

	self->fTmpImage = slim_nil;

	self->fChunkStart = 0;
	self->fChunkNext = 0;

	self->fState = TMNGDecoder_STATE_START;
	self->fPoll = SLIM_POLL_CONTINUE;
	self->fLIBPNGDecoder = slim_nil;
#ifdef SLIM_JNG_SUPPORTED
	self->fIJGJPEGDecoder = slim_nil;
#endif

	TMHDR_Initialize(&self->fMHDR, self);
	TDEFI_Initialize(&self->fDEFI, self);
	TPLTE_Initialize(&self->fPLTE, self);
	TtRNS_Initialize(&self->ftRNS, self);
	TTERM_Initialize(&self->fTERM, self);
	TBACK_Initialize(&self->fBACK, self);
	TFRAM_Initialize(&self->fFRAM, self);
	TFrameProp_Initialize(&self->fDefaultFrameProp, self);
	TFrameProp_Initialize(&self->fCurrentFrameProp, self);
#ifdef SLIM_JNG_SUPPORTED
	TJHDR_Initialize(&self->fJHDR, self);
#endif
	
	self->fUserPaletteTColor = slim_nil;
	self->fUserPaletteSize = 0;

	self->fCLUTSpecialMNGMode = slim_false;

	self->fFrames = 0;
	self->fForegroundLayers = 0;

	slim_handle_unlock(h);

	return (TImageDecoder)h;
}


/**
 * Delete the MNG decoder designated by {@c in_decoder}.
 */
static void
TMNGDecoder_Delete(TImageDecoder in_decoder)
{
	TMNGDecoder *self;

	self = slim_handle_lock((slim_handle)in_decoder);

	if (self->fTmpImage) {
		TWWWImage_Delete(self->fTmpImage);
		self->fTmpImage = slim_nil;
	}

	if (self->fLIBPNGDecoder) {
		TLIBPNGDecoder_Delete0(self->fLIBPNGDecoder, self);
		self->fLIBPNGDecoder = slim_nil;
	}
#ifdef SLIM_JNG_SUPPORTED
	if (self->fIJGJPEGDecoder) {
		TIJGJPEGDecoder_Delete0(self->fIJGJPEGDecoder, self);
		self->fIJGJPEGDecoder = slim_nil;
	}
#endif
	TMHDR_Finalize(&self->fMHDR);
	TDEFI_Finalize(&self->fDEFI);
	TPLTE_Finalize(&self->fPLTE);
	TtRNS_Finalize(&self->ftRNS);
	TTERM_Finalize(&self->fTERM);
	TBACK_Finalize(&self->fBACK);
	TFRAM_Finalize(&self->fFRAM);
	TFrameProp_Finalize(&self->fCurrentFrameProp);
	TFrameProp_Finalize(&self->fDefaultFrameProp);
#ifdef SLIM_JNG_SUPPORTED
	TJHDR_Finalize(&self->fJHDR);
#endif

	if (self->fUserPaletteTColor) {
		TMNGDecoder_DeleteUserPalette(self);
	}
	
	slim_handle_unlock((slim_handle)in_decoder);

	slim_handle_free((slim_handle)in_decoder);
}

/**
 * #fChunkNext is updated in this function as follows:
 *
 * @ in_buf
 * @ 0				  fChunkStart		  fChunkNext
 * @ +================+===================+========================+
 * @ |$$$ consumed $$$|%% current chunk %%|						   |
 * @ |####### available MNG data #############| => =>			   |
 * @ +========================================+====================+
 * @ |<--------- in_cur_len ----------------->|					   
 *
 * @return	slim_true if chunk is available.
 */
static slim_bool
TMNGDecoder_IsChunkAvailable(TMNGDecoder *self, slim_byte *in_buf, slim_int in_cur_len,
							 slim_int *out_chunkType)
{
	slim_int data_len, avail_len;
	slim_word read_crc, calc_crc;
	slim_byte *p;

	self->fPoll = SLIM_POLL_SLEEP;
	*out_chunkType = CHUNK_TYPE_UNKNOWN;
	self->fChunkNext = in_cur_len; /* #fChunkNext may be updated at the end of this function */
	avail_len = self->fChunkNext - self->fChunkStart;
	if (avail_len < 4)
		return slim_false;
	data_len = SLIM_PEEK_U32_BE(in_buf + self->fChunkStart);
	if (avail_len < 4 + 4)
		return slim_false;
	p = in_buf + self->fChunkStart + 4;
	*out_chunkType = CHUNK_TYPE_CREATE(p[0], p[1], p[2], p[3]);
	if (avail_len < 4 + 4 + data_len + 4)
		return slim_false;
	read_crc = SLIM_PEEK_U32_BE(in_buf + self->fChunkStart + 4 + 4 + data_len);
	calc_crc = slim_crc32(in_buf + self->fChunkStart + 4, 4 + data_len);
	if (read_crc != calc_crc) {
		self->fState = TMNGDecoder_STATE_ERROR;
		SLIM_DP(("TMNGDecoder: CRC Error !"));
		self->fPoll = SLIM_POLL_ERROR;
		return slim_false;
	}
	self->fChunkNext = self->fChunkStart + 4 + 4 + data_len + 4;
	self->fPoll = SLIM_POLL_BREAK;
	return slim_true;
}

static TWWWImageClass *
TWWWImageGetClass(TWWWImage self)
{
	iTWWWImage *iself;
	TWWWImageClass *clazz;
	
	iself = TWWWImage_Lock(self);
	clazz = iself->fClass;
	TWWWImage_Unlock(self);
	return clazz;
}

/**
 * #fEmbeddedPNGStart is updated in this function as follows:
 *
 * @ 0					 fEmbeddedPNGStart
 * @ +===================+=============================
 * @ |$$ consumed data $$|%% current PNG data %%%
 * @ +===================+=============================
 *
 * @return	slim_true if success.
 *			slim_false if failure.
 */
static slim_bool
TMNGDecoder_StartDecodingPNG(TMNGDecoder *self)
{
	/*SLIM_DP(("TMNGDecoder_StartDecodingPNG()"));*/
	self->fEmbeddedPNGStart = self->fChunkStart;
	SLIM_ASSERT(self->fLIBPNGDecoder == slim_nil);
	self->fLIBPNGDecoder = LIBPNGDecoder_New0(self);
	if (self->fLIBPNGDecoder == slim_nil) {
		SLIM_DP(("TMNGDecoder: Couldn't allocate the memory for LIBPNGDecoder"));
		return slim_false;
	}
	if (self->fCLUTSpecialMNGMode)
		TLIBPNGDecoder_SetCLUTSpecialPNGMode(self->fLIBPNGDecoder);
	
	/* Global PLTE setting */
	if (self->fUserPaletteTColor) {
		TLIBPNGDecoder_SetUserPalette(self->fLIBPNGDecoder, self->fUserPaletteTColor,
								   self->fUserPaletteSize);
	} else if (self->fPLTE.fEntries > 0) {
		TColor *paletteTColor;
		slim_int i, alpha;

		SLIM_FROM_PUSH(SLIM_CODEC_FROM_MNG);
		paletteTColor = slim_memory_alloc(sizeof(TColor) * self->fPLTE.fEntries);
		SLIM_FROM_POP();
		if (paletteTColor == slim_nil) {
			SLIM_DP(("TMNGDecoder: Couldn't allocate the memory for paletteTColor"));
			TLIBPNGDecoder_Delete0(self->fLIBPNGDecoder, self);
			self->fLIBPNGDecoder = slim_nil;
			return slim_false;
		}
		/* Ugh!: This implementation allows multiple global PLTE chunks */
		/* Ugh!: How do we handle the single transparency used in color-type 0 or 2 ? */
		for (i = 0; i < self->fPLTE.fEntries; i++) {
			alpha = (i < self->ftRNS.fEntries ? self->ftRNS.fAlphaEntry[i] : 0xff);
			paletteTColor[i] = SLIM_COLOR_ARGB(SLIM_COLOR_OPAQUE_TO_ALPHA(alpha),
											   self->fPLTE.fRedEntry[i],
											   self->fPLTE.fGreenEntry[i],
											   self->fPLTE.fBlueEntry[i]);
		}
		TLIBPNGDecoder_SetUserPalette(self->fLIBPNGDecoder, paletteTColor,
								   self->fPLTE.fEntries);
		slim_memory_free(paletteTColor);
	}
	return slim_true;
}

#ifdef SLIM_JNG_SUPPORTED
/**
 * @return	slim_true if success.
 *			slim_false if failure.
 */
static slim_bool
TMNGDecoder_StartDecodingJNG(TMNGDecoder *self)
{
	/*SLIM_DP(("TMNGDecoder_StartDecodingJNG()"));*/
	SLIM_ASSERT(self->fIJGJPEGDecoder == slim_nil);
	self->fIJGJPEGDecoder = IJGJPEGDecoder_New0(self);
	if (self->fIJGJPEGDecoder == slim_nil) {
		SLIM_DP(("TMNGDecoder: Couldn't allocate the memory for IJGJPEGDecoder"));
		return slim_false;
	}
	return slim_true;
}
#endif /* SLIM_JNG_SUPPORTED */


/**
 * Copy the pixels of tmpPixmap into pixmap.
 *
 * @return	slim_true if success.
 *			slim_false if failure.
 */
static slim_bool
TMNGDecoder_CopyPixels(TMNGDecoder *self, TWWWPixelMap *tmpPixmap, TWWWPixelMap *pixmap)
{
	/* Ugh!: This code only supports the pixelmap of TColor and CLUTINDEX. */
	/* Ugh!: This code does NOT support alpha-blending */
	slim_int tx0, ty0;
	TRect r, tr, ir, cb, layerCb, finalCb, bgRect, finalRect;
	TColor bgColor;

	TRect_SetXYWH(&r, 0, 0, self->fMHDR.fFrameWidth, self->fMHDR.fFrameHeight);
	TRect_SetXYWH(&tr, self->fDEFI.fXLocation, self->fDEFI.fYLocation,
				  tmpPixmap->fWidth, tmpPixmap->fHeight);
	TRect_IntersectRect(&r, &tr, &ir);

	TRect_SetXYXY(&cb, self->fDEFI.fLeftCb, self->fDEFI.fTopCb,
				  self->fDEFI.fRightCb, self->fDEFI.fBottomCb);
	TRect_SetXYXY(&layerCb,
				  self->fCurrentFrameProp.fLeftLayerCb, self->fCurrentFrameProp.fTopLayerCb,
				  self->fCurrentFrameProp.fRightLayerCb, self->fCurrentFrameProp.fBottomLayerCb);
	TRect_IntersectRect(&cb, &layerCb, &finalCb);

	TRect_IntersectRect(&r, &layerCb, &bgRect);
	TRect_IntersectRect(&ir, &finalCb, &finalRect);

	/* Fill background */
	if (self->fFrames == 1)
		goto firstFrame;
	switch (self->fCurrentFrameProp.fFramingMode) {
	case TFRAM_MODE_BACKGROUND_NODELAY:
		if (self->fForegroundLayers > 0)
			break;
		/* Through */
	firstFrame:
	case TFRAM_MODE_BACKGROUND_DELAY:
		if (self->fBACK.fMandatoryBackground) {
			bgColor = SLIM_COLOR_RGB(self->fBACK.fRedBackground >> 8,
									 self->fBACK.fGreenBackground >> 8,
									 self->fBACK.fBlueBackground >> 8);
			TWWWPixelMap_FillRect(pixmap, &bgRect, bgColor);
		} else {
			TWWWPixelMap_FillRectTransp(pixmap, &bgRect);
		}
		break;
	case TFRAM_MODE_NOBACKGROUND_NODELAY:
		if (self->fForegroundLayers > 0)
			break;
		/* Through */
	case TFRAM_MODE_NOBACKGROUND_DELAY:
		TWWWImage_CopyFrame(self->fImage, self->fFrames - 2, self->fFrames - 1);
		break;
	default:
		SLIM_DP(("TMNGDecoder: Unknown framing-mode"));
		return slim_false;
		break;
	}
	/* Copy pixels */
	ty0 = finalRect.fY - tr.fY;
	tx0 = finalRect.fX - tr.fX;
	SLIM_ASSERT(pixmap->fWidth == self->fMHDR.fFrameWidth &&
		pixmap->fHeight == self->fMHDR.fFrameHeight);
	TWWWPixelMap_BitBltToSameType(tmpPixmap, tx0, ty0, pixmap, &finalRect);
	return slim_true;
}

/**
 * @return	slim_true if success.
 *			slim_false if failure.
 */
static slim_bool
TMNGDecoder_FinishDecodingEmbeddedImage(TMNGDecoder *self)
{
	TWWWPixelMap *tmpPixmap, *pixmap;
	slim_int imageSrcType;

	if (IS_OUTPUTTING_CLUT_INDEX(self))
		imageSrcType = SLIM_WWWIMAGE_SRC_CLUTINDEX;
	else
		imageSrcType = SLIM_WWWIMAGE_SRC_ARGB32;

	/*SLIM_DP(("TMNGDecoder_FinishDecodingEmbeddedImage()"));*/
	if (self->fFrames > 0) {
		if (self->fForegroundLayers == 0 || self->fCurrentFrameProp.fFramingMode % 2 == 1) {
			if (! TWWWImage_AppendFrame(self->fImage, imageSrcType, self->fFrames)) {
				return slim_false;
			}
			self->fFrames++;
		}
	} else {
		if (! TWWWImage_AppendFirstFrame(self->fImage, imageSrcType,
										 self->fMHDR.fFrameWidth, self->fMHDR.fFrameHeight)) {
			return slim_false;
		}
		self->fFrames++;
	}
	tmpPixmap = TWWWImage_LockPixelMap(self->fTmpImage, 0);
	pixmap = TWWWImage_LockPixelMap(self->fImage, self->fFrames - 1);

	TMNGDecoder_CopyPixels(self, tmpPixmap, pixmap);
	self->fForegroundLayers++;

	pixmap->fPixelMapFlag |= SLIM_WWWPIXMAP_FLAG_DECODED;
	pixmap->fValidLines = pixmap->fHeight;
	pixmap->fDirtyLineStart = 0;
	pixmap->fDirtyLines = pixmap->fHeight;
	if (self->fMHDR.fTicksPerSecond != 0) {
		slim_word interframeDelay;
		interframeDelay = self->fCurrentFrameProp.fInterframeDelay;
		pixmap->fDelayTime = 1000 * interframeDelay / self->fMHDR.fTicksPerSecond;
		/* ToDo: Timeout */
	} else {
		pixmap->fDelayTime = 0; /* ignore the interframe delay */
	}

	TWWWImage_UnlockPixelMap(self->fImage, self->fFrames - 1);
	TWWWImage_UnlockPixelMap(self->fTmpImage, 0);
	self->fPoll = SLIM_DECODER_SIGFRAMEBITS;
	return slim_true;
}

#define TMNGDecoder_FinishDecodingEmbeddedPNG TMNGDecoder_FinishDecodingEmbeddedImage
#define TMNGDecoder_FinishDecodingEmbeddedJNG TMNGDecoder_FinishDecodingEmbeddedImage

/**
 * @return	slim_true if success.
 *			slim_false if failure.
 */
static slim_bool
TMNGDecoder_FinishDecodingMNG(TMNGDecoder *self)
{
	iTWWWImage *image;
	TWWWPixelMap *pixmap;

	/*SLIM_DP(("TMNGDecoder_FinishDecodingMNG()"));*/
	image = TWWWImage_Lock(self->fImage);

	if (self->fTERM.fTerminationAction == TTERM_ACTION_REPEAT_THE_SEQUENCE
		&& self->fTERM.fIterationMax > 0) {
		if (self->fTERM.fIterationMax == TTERM_INFINITY) {
			image->fLoops = 0; /* loop infinitely */
		} else {
			image->fLoops = self->fTERM.fIterationMax;

			image->fFlag &= ~SLIM_WWWIMAGE_FLAG_TERM_DATAMASK;
			switch (self->fTERM.fActionAfterIterations) {
			case TTERM_ACTION_SHOW_THE_LAST_FRAME:
				image->fFlag |= SLIM_WWWIMAGE_FLAG_TERM_SHOWLAST;
				break;
			case TTERM_ACTION_CEASE_DISPLAYING_ANYTHING:
				image->fFlag |= SLIM_WWWIMAGE_FLAG_TERM_CEASEDISPLAY;
				break;
			case TTERM_ACTION_SHOW_THE_FIRST_FRAME:
				image->fFlag |= SLIM_WWWIMAGE_FLAG_TERM_SHOWFIRST;
				break;
			default:
				SLIM_DP(("TMNGDecoder_FinishDecodingMNG: Unknown ActionAfterIterations."));
				break;
			}
		}
		if (image->fClass->fAnimationImageMaxLoops != -1) {
			if (image->fLoops == 0 || image->fLoops > image->fClass->fAnimationImageMaxLoops)
				image->fLoops = image->fClass->fAnimationImageMaxLoops;
		}
	} else {
		image->fLoops = 1; /* no loop */

		image->fFlag &= ~SLIM_WWWIMAGE_FLAG_TERM_DATAMASK;
		switch (self->fTERM.fTerminationAction) {
		case TTERM_ACTION_SHOW_THE_LAST_FRAME:
			image->fFlag |= SLIM_WWWIMAGE_FLAG_TERM_SHOWLAST;
			break;
		case TTERM_ACTION_CEASE_DISPLAYING_ANYTHING:
			image->fFlag |= SLIM_WWWIMAGE_FLAG_TERM_CEASEDISPLAY;
			break;
		case TTERM_ACTION_SHOW_THE_FIRST_FRAME:
			image->fFlag |= SLIM_WWWIMAGE_FLAG_TERM_SHOWFIRST;
			break;
		default:
			SLIM_DP(("TMNGDecoder_FinishDecodingMNG: Unknown TerminationAction."));
			break;
		}
	}
	
	if (self->fMHDR.fTicksPerSecond != 0 && self->fFrames > 0) {
		pixmap = TWWWImage_LockPixelMap(self->fImage, self->fFrames - 1); /* Last frame */
		pixmap->fDelayTime += 1000 * self->fTERM.fDelay / self->fMHDR.fTicksPerSecond;
		TWWWImage_UnlockPixelMap(self->fImage, self->fFrames - 1);
	}

	image->fWidth = self->fMHDR.fFrameWidth;   /* Ugh! */
	image->fHeight = self->fMHDR.fFrameHeight; /* Ugh! */
	
	TWWWImage_Unlock(self->fImage);
	return slim_true;
}

/**
 * #fChunkStart is equalized to #fChunkNext in this function.
 *
 * @return	slim_true if success.
 *			slim_false if failure.
 */
static slim_bool
TMNGDecoder_ProcessOneChunk(TMNGDecoder *self, slim_int chunkType,
							slim_byte *in_data, slim_int in_data_len)
{
	slim_bool ret = slim_true;

	switch (chunkType) {
	case CHUNK_TYPE_MHDR: /* once */
		ret = TMHDR_ScanData(&self->fMHDR, in_data, in_data_len);
		TDEFI_Finalize(&self->fDEFI);
		TDEFI_Initialize(&self->fDEFI, self);
		TFRAM_Finalize(&self->fFRAM);
		TFRAM_Initialize(&self->fFRAM, self);
		TFrameProp_Finalize(&self->fDefaultFrameProp);
		TFrameProp_Finalize(&self->fCurrentFrameProp);
		TFrameProp_Initialize(&self->fDefaultFrameProp, self);
		TFrameProp_Initialize(&self->fCurrentFrameProp, self);
		self->fChunkStart = self->fChunkNext;
		break;
	case CHUNK_TYPE_MEND: /* once */
		ret = TMNGDecoder_FinishDecodingMNG(self);
		self->fState = TMNGDecoder_STATE_FINISHED;
		self->fPoll = SLIM_POLL_DONE;
		self->fChunkStart = self->fChunkNext;
		break;
	case CHUNK_TYPE_TERM: /* once or zero */
		ret = TTERM_ScanData(&self->fTERM, in_data, in_data_len);
		self->fChunkStart = self->fChunkNext;
		break;
	case CHUNK_TYPE_FRAM: /* sometimes */
		self->fForegroundLayers = 0;
		TFRAM_Finalize(&self->fFRAM);
		TFRAM_Initialize(&self->fFRAM, self);
		ret = TFRAM_ScanData(&self->fFRAM, in_data, in_data_len);
		TFrameProp_CopyFrom(&self->fCurrentFrameProp, &self->fDefaultFrameProp);
		TFRAM_UpdateFrameProp(&self->fFRAM, &self->fDefaultFrameProp, &self->fCurrentFrameProp);
		self->fChunkStart = self->fChunkNext;
		break;
	case CHUNK_TYPE_DEFI: /* sometimes */
		TDEFI_Finalize(&self->fDEFI);
		TDEFI_Initialize(&self->fDEFI, self);
		ret = TDEFI_ScanData(&self->fDEFI, in_data, in_data_len);
		self->fChunkStart = self->fChunkNext;
		break;
	case CHUNK_TYPE_IHDR: /* sometimes */
		SLIM_ASSERT(self->fTmpImage == slim_nil);
		self->fTmpImage = WWWImage_New(TWWWImageGetClass(self->fImage));
		if (self->fTmpImage == slim_nil) {
			SLIM_DP(("TMNGDecoder: Couldn't create a new TWWWImage"));
			self->fState = TMNGDecoder_STATE_ERROR;
			self->fPoll = SLIM_POLL_ERROR;
			ret = slim_false;
			break;
		}
		if (TMNGDecoder_StartDecodingPNG(self) == slim_false) {
			SLIM_DP(("TMNGDecoder: Couldn't start decoding a PNG"));
			TWWWImage_Delete(self->fTmpImage);
			self->fTmpImage = slim_nil;
			self->fState = TMNGDecoder_STATE_ERROR;
			self->fPoll = SLIM_POLL_ERROR;
			ret = slim_false;
			break;
		}
		TLIBPNGDecoder_SetSkipSignature(self->fLIBPNGDecoder);
		self->fState = TMNGDecoder_STATE_EMBEDDED_PNG;
		self->fChunkNext = self->fChunkStart; /* Rewind fChunkNext to the head of IHDR */
		break;
	case CHUNK_TYPE_PLTE: /* once or zero */
		/* global PLTE */ 
		ret = TPLTE_ScanData(&self->fPLTE, in_data, in_data_len);
		self->fChunkStart = self->fChunkNext;
		break;
	case CHUNK_TYPE_tRNS: /* once or zero */
		/* global tRNS */ 
		ret = TtRNS_ScanData(&self->ftRNS, in_data, in_data_len);
		self->fChunkStart = self->fChunkNext;
		break;
	case CHUNK_TYPE_BACK: /* sometimes */
		TBACK_Finalize(&self->fBACK);
		TBACK_Initialize(&self->fBACK, self);
		ret = TBACK_ScanData(&self->fBACK, in_data, in_data_len);
		self->fChunkStart = self->fChunkNext;
		break;
#ifdef SLIM_JNG_SUPPORTED
	case CHUNK_TYPE_JHDR: /* sometimes */
		ret = TJHDR_ScanData(&self->fJHDR, in_data, in_data_len);
		self->fChunkStart = self->fChunkNext;
		SLIM_ASSERT(self->fTmpImage == slim_nil);
		self->fTmpImage = WWWImage_New(TWWWImageGetClass(self->fImage));
		if (self->fTmpImage == slim_nil) {
			SLIM_DP(("TMNGDecoder: Couldn't create a new TWWWImage"));
			self->fState = TMNGDecoder_STATE_ERROR;
			self->fPoll = SLIM_POLL_ERROR;
			ret = slim_false;
			break;
		}
		if (TMNGDecoder_StartDecodingJNG(self) == slim_false) {
			SLIM_DP(("TMNGDecoder: Couldn't start decoding a JNG"));
			TWWWImage_Delete(self->fTmpImage);
			self->fTmpImage = slim_nil;
			self->fState = TMNGDecoder_STATE_ERROR;
			self->fPoll = SLIM_POLL_ERROR;
			ret = slim_false;
			break;
		}
		self->fState = TMNGDecoder_STATE_EMBEDDED_JNG;
		break;
#endif /* SLIM_JNG_SUPPORTED */
	default:
		/* Ignore this chunk */
		self->fChunkStart = self->fChunkNext;
		break;
	}
	return ret;
}

/**
 * Decode MNG data progressively
 *
 * @param in_decoder  the handle of MNG-decoder
 * @param in_image	the handle of the target image
 *					in which the decoded data is to be stored.
 *					TWWWImage_AppendFirstFrame() or TWWWImage_AppendFrame() is
 *					automatically called in this function, so that caller must 
 *					not prepare frames.
 * @param in_buf  the pointer to the buffer of MNG data.
 * @param in_cur_len  the current length of available MNG data.
 * @param in_whole_len	the whole length of MNG data.
 *						-1 means that the length is unknown.
 *
 * @return	polling status
 *
 * in_buf
 * +========================================+====================+
 * |####### available MNG data #############| => =>				 |
 * +========================================+====================+
 * |<--------- in_cur_len ----------------->|					 |
 * |<----------------------- in_whole_len ---------------------->|
 */
static slim_int
TMNGDecoder_Progress(TImageDecoder in_decoder, TWWWImage in_image,
					 slim_byte *in_buf, slim_int in_cur_len, slim_int in_whole_len,
					 slim_int in_output_width, slim_int in_output_height)
{
	TMNGDecoder *self;
	slim_int poll, chunkType;

	self = slim_handle_lock((slim_handle)in_decoder);
	self->fPoll = SLIM_POLL_BREAK;
	self->fImage = in_image;

 again:
	switch (self->fState) {
	case TMNGDecoder_STATE_START:
		if (in_cur_len < SLIM_MNG_SIGNATURE_LEN) {
			self->fPoll = SLIM_POLL_SLEEP;
			break;
		}
		if (MNGDecoder_IsValidSignature(in_buf, in_cur_len)) {
			self->fState = TMNGDecoder_STATE_GLOBAL;
			self->fChunkStart = SLIM_MNG_SIGNATURE_LEN;
			self->fChunkNext = SLIM_MNG_SIGNATURE_LEN;
			goto again;
		} else if (LIBPNGDecoder_IsValidSignature(in_buf, in_cur_len)) {
			self->fState = TMNGDecoder_STATE_SOLO_PNG;
			if (TMNGDecoder_StartDecodingPNG(self))
				goto again;
			else {
				self->fState = TMNGDecoder_STATE_ERROR;
				self->fPoll = SLIM_POLL_ERROR;
			}
		} else {
			self->fState = TMNGDecoder_STATE_ERROR;
			SLIM_DP(("TMNGDecoder: Not a PNG or MNG data !"));
			self->fPoll = SLIM_POLL_ERROR;
		}
		break;
	case TMNGDecoder_STATE_SOLO_PNG:
		self->fPoll = TLIBPNGDecoder_Progress0(self->fLIBPNGDecoder, self->fImage,
											in_buf, in_cur_len, in_whole_len,
                                            self);
		break;
	case TMNGDecoder_STATE_GLOBAL:
		if (TMNGDecoder_IsChunkAvailable(self, in_buf, in_cur_len, &chunkType)) {
			TMNGDecoder_ProcessOneChunk(self, chunkType, in_buf + self->fChunkStart + 4 + 4,
										self->fChunkNext - self->fChunkStart - 4 - 4 - 4);
			goto again;
		}
		break;
	case TMNGDecoder_STATE_EMBEDDED_PNG:
		if (TMNGDecoder_IsChunkAvailable(self, in_buf, in_cur_len, &chunkType)) {
			poll = TLIBPNGDecoder_Progress0(self->fLIBPNGDecoder, self->fTmpImage,
										 in_buf + self->fEmbeddedPNGStart,
										 self->fChunkNext - self->fEmbeddedPNGStart, -1,
                                         self);
			if (poll == SLIM_POLL_CONTINUE) {
				self->fPoll = poll;
				break;
			}
			self->fChunkStart = self->fChunkNext;
			if (poll == SLIM_POLL_ERROR || chunkType == CHUNK_TYPE_IEND) {
				if (chunkType == CHUNK_TYPE_IEND) {
					if (! TMNGDecoder_FinishDecodingEmbeddedPNG(self)) {
						self->fPoll = SLIM_POLL_ERROR;
					}
				}
				TLIBPNGDecoder_Delete0(self->fLIBPNGDecoder, self);
				self->fLIBPNGDecoder = slim_nil;
				TWWWImage_Delete(self->fTmpImage);
				self->fTmpImage = slim_nil;
				self->fState = TMNGDecoder_STATE_GLOBAL;
			} else {
				goto again;
			}
		}
		break;
#ifdef SLIM_JNG_SUPPORTED
	case TMNGDecoder_STATE_EMBEDDED_JNG:
		if (TMNGDecoder_IsChunkAvailable(self, in_buf, in_cur_len, &chunkType)) {
			if (chunkType == CHUNK_TYPE_JDAT && self->fTmpImage != slim_nil) {
				/* Ugh!: Decode only the first JDAT chunk in a JNG data stream */
				self->fState = TMNGDecoder_STATE_EMBEDDED_JNG_JDAT;
				goto EMBEDDED_JNG_JDAT;
			} else if (chunkType == CHUNK_TYPE_IEND) {
				self->fState = TMNGDecoder_STATE_GLOBAL;
			} else {
				/* Ugh!: Ignore JDAA, IDAT, JSEP chunks */
			}
			self->fChunkStart = self->fChunkNext;
			goto again;
		}
		break;
	EMBEDDED_JNG_JDAT:
	case TMNGDecoder_STATE_EMBEDDED_JNG_JDAT:
		poll = TIJGJPEGDecoder_Progress0(self->fIJGJPEGDecoder, self->fTmpImage,
										 in_buf + self->fChunkStart +4+4,
										 self->fChunkNext - self->fChunkStart -4-4-4,
										 self->fChunkNext - self->fChunkStart -4-4-4,
                                         self);
		if ((poll & SLIM_POLL_DONEBIT) == 0)
			break;
		if ((poll & SLIM_POLL_BITMASK) != SLIM_POLL_ERROR) {
			if (! TMNGDecoder_FinishDecodingEmbeddedJNG(self)) {
				self->fPoll = SLIM_POLL_ERROR;
			}
		}
		TIJGJPEGDecoder_Delete0(self->fIJGJPEGDecoder, self);
		self->fIJGJPEGDecoder = slim_nil;
		TWWWImage_Delete(self->fTmpImage);
		self->fTmpImage = slim_nil;
		self->fState = TMNGDecoder_STATE_EMBEDDED_JNG;
		self->fChunkStart = self->fChunkNext;
		break;
#endif /* SLIM_JNG_SUPPORTED */
	case TMNGDecoder_STATE_FINISHED:
		self->fPoll = SLIM_POLL_DONE;
		break;
	case TMNGDecoder_STATE_ERROR:
		self->fPoll = SLIM_POLL_ERROR;
		break;
	default:
		SLIM_DP(("TMNGDecoder: Unknow STATE"));
		break;
	}
	poll = self->fPoll;
	slim_handle_unlock((slim_handle)in_decoder);
	return poll;
}

static slim_int
TMNGDecoder_SetClipRect(TImageDecoder in_decoder, TRect *in_clip_rect)
{
	return SLIM_E_GENERIC;
}

static void
TMNGDecoder_TidyFrame(TImageDecoder in_decoder, TWWWImage in_image, slim_int in_frame)
{
	TWWWImage_TidyFrame(in_image, in_frame);
}

/* API */

/**
 * Initialize the class-object of MNG-decoder.
 */
SLIM_API void
MNGDecoder_Initialize(TMNGDecoderClass *in_class, TLIBPNGDecoderClass *in_LIBPNGDecoderClass, 
                      TIJGJPEGDecoderClass *in_IJGJPEGDecoderClass)
{
	in_class->fBase.fGetSizeProc = MNGDecoder_GetSize;
	in_class->fBase.fNewProc = MNGDecoder_New;
	in_class->fBase.fDeleteProc = TMNGDecoder_Delete;
	in_class->fBase.fProgressProc = TMNGDecoder_Progress;
	in_class->fBase.fSetClipRectProc = TMNGDecoder_SetClipRect;
	in_class->fBase.fTidyFrameProc = TMNGDecoder_TidyFrame;

    in_class->fLIBPNGDecoderClass = (TLIBPNGDecoderClass *)in_LIBPNGDecoderClass;
    in_class->fIJGJPEGDecoderClass = (TIJGJPEGDecoderClass *)in_IJGJPEGDecoderClass;
}

/**
 * Finalize the class-object of MNG-decoder.
 */
SLIM_API void
MNGDecoder_Finalize(TMNGDecoderClass *in_class)
{
}

/**
 * Set the user palette.
 *
 * If #fCLUTSpecialMNGMode == slim_true and #fUserPalette != slim_nil,
 * this user palette is to be used.
 *
 * This is usefull for easy handling of ARIB STD-B24 CLUT-Special MNG.
 *
 * This function should be used before calling TMNGDecoder_Progress()
 *
 * @param in_decoder
 * @param in_palette  The array of {@l TColor}.
 *					  these data are copied to #fUserPaletteTColor
 * @param in_num_palette  The number of {@l TColor}s in {@c in_palette}.
 */
void
TMNGDecoder_SetUserPalette(TImageDecoder in_decoder, TColor *in_palette,
						   slim_int in_num_palette)
{
	TMNGDecoder *self;
	slim_int i;

	self = (TMNGDecoder*)slim_handle_lock((slim_handle)in_decoder);

	if (in_palette == slim_nil) {
		TMNGDecoder_DeleteUserPalette(self);
		goto escape;
	}
	if (self->fUserPaletteTColor) {
		TMNGDecoder_DeleteUserPalette(self);
	}

	SLIM_FROM_PUSH(SLIM_CODEC_FROM_MNG);
	self->fUserPaletteTColor = slim_memory_alloc(sizeof(TColor) * in_num_palette);
	SLIM_FROM_POP();
	if (self->fUserPaletteTColor == slim_nil) {
		SLIM_DP(("Couldn't allocate the memory for fUserPalette."));
		goto escape;
	}
	self->fUserPaletteSize = in_num_palette;

	for (i = 0; i < in_num_palette; i++) {
		self->fUserPaletteTColor[i] = in_palette[i];
	}
 escape:
	slim_handle_unlock((slim_handle)in_decoder);
}

/**
 * Set the decoder to treat input data as CLUT-special MNG.
 * In CLUT-special MNG mode, the decoder ignores a PLTE chunk and outputs a palette index.
 *
 * This function should be used before calling TMNGDecoder_Progress()
 */
void
TMNGDecoder_SetCLUTSpecialMNGMode(TImageDecoder in_decoder)
{
	TMNGDecoder *self;

	self = (TMNGDecoder*)slim_handle_lock((slim_handle)in_decoder);
	self->fCLUTSpecialMNGMode = slim_true;
	slim_handle_unlock((slim_handle)in_decoder);
}

#endif /* SLIM_CONFIG_USE_MNG */
