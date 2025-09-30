/*
	slim_svg_util.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/
#include <slim/www/ml/svg/svg.h>
#include <slim/private/www/ml/svg/svgbase.h>
#include <slim/private/www/ml/svg/svgread.h>
#include <slim/private/www/ml/svg/svgel.h>
#include <slim/private/www/ml/svg/svgat.h>
#include <slim/libxml.h>

#ifdef SLIM_CONFIG_USE_SVG

enum {
	SLIM_SVG_DOCSIZE_STATE_READING,
	SLIM_SVG_DOCSIZE_STATE_DONE,
	SLIM_SVG_DOCSIZE_STATE_ERROR,
	SLIM_SVG_DOCSIZE_STATES
};

struct TSVGDocumentSizeState_ {
	slim_int fState;
	slim_int fWidth;
	slim_int fHeight;
	TFXPRect fViewBox;
	slim_bool fWidthGiven;
	slim_bool fHeightGiven;
	slim_bool fViewBoxGiven;
};
typedef struct TSVGDocumentSizeState_ TSVGDocumentSizeState;

static void
TSVGDocumentSizeState_Clear(TSVGDocumentSizeState* self)
{
	self->fState = SLIM_SVG_DOCSIZE_STATE_READING;
	self->fWidthGiven = self->fHeightGiven = slim_false;
	self->fViewBoxGiven = slim_false;
	self->fWidth = self->fHeight = -1; /* for safe */
	TFXPRect_SetNil(&(self->fViewBox)); /* for safe */
}

/**
 * read width and height and its availability
 * according to @width, @height and @viewBox attribute
 */
static void
TSVGDocumentSizeState_Result(TSVGDocumentSizeState* self, slim_int* out_width, slim_int* out_height, slim_bool* out_width_given, slim_bool* out_height_given)
{
	if (!self->fHeightGiven  && !self->fWidthGiven && self->fViewBoxGiven) {
		/* only this case viewBox rescues */
		*out_width  = SLIM_FXP_INT(self->fViewBox.fWidth);
		*out_height = SLIM_FXP_INT(self->fViewBox.fHeight);
		*out_width_given  = slim_true;
		*out_height_given = slim_true;
	} else {
		*out_width  = self->fWidth;
		*out_height = self->fHeight;
		*out_width_given  = self->fWidthGiven;
		*out_height_given = self->fHeightGiven;
	}
}



/*
 * SAX event handlers
 */
static slim_int
SVGDocumentSize_HandleStartDocument(TXMLContentHandler *self)
{
	return SLIM_SAXHNDL_E_OK;
}

static slim_int
SVGDocumentSize_HandleEndDocument(TXMLContentHandler *self)
{
	TSVGDocumentSizeState* state;

	state = (TSVGDocumentSizeState*)self->fUserData;
	if (SLIM_SVG_DOCSIZE_STATE_READING == state->fState) {
		/*
		 * READEING state indicates that no <svg> element is given,
		 * that is invalid svg document.
		 */
		state->fState = SLIM_SVG_DOCSIZE_STATE_ERROR;
	}

	return SLIM_SAXHNDL_E_OK;
}

static slim_int
TSVGDocumentSizeState_HandleSizeAttrs(TSVGDocumentSizeState* self, TXMLAttributes *in_attr)
{
	slim_int err;
	slim_int i;
	slim_int of;
	slim_char* s;
	slim_int len;
	TFXPQuantity val;
	slim_fxp fxp;
	TSVGAttributeInfo* info;

	SLIM_ASSERT(SLIM_SVG_DOCSIZE_STATE_READING == self->fState);

	/*
	 * although percentage specification can use "%",
	 * it should to be error, so we simply ignore it.
	 */

	of  = 0;
	err = SLIM_E_OK;

	TXMLAttributes_StartRead(in_attr);
	for (i=0; i < TXMLAttributes_GetLength(in_attr); i++) {
		TXMLAttributes_GetLocalName(in_attr, i, &s, &len);
		info = SVGAttributeInfo_CaseFindSS(s, len);
		if (!info) {
			continue;
		}

		switch (info->fBase.fID) {
		case SLIM_TKID_SVGAT_width:
			TXMLAttributes_GetValue(in_attr, i, &s, &len);
			err = slim_svg_read_quantity(s, len, &val, &of);
			if (SLIM_E_OK != err) {
				SLIM_SVG_TRACE();
				goto finish;
			}

			if (TFXPQuantity_IsPercent(&val)) {
				break;
			}

			TFXPQuantity_Resolve(&val, &fxp);
			self->fWidth = SLIM_FXP_INT(fxp);
			self->fWidthGiven = slim_true;
			break;
		case SLIM_TKID_SVGAT_height:
			TXMLAttributes_GetValue(in_attr, i, &s, &len);
			err = slim_svg_read_quantity(s, len, &val, &of);
			if (SLIM_E_OK != err) {
				SLIM_SVG_TRACE();
				goto finish;
			}

			if (TFXPQuantity_IsPercent(&val)) {
				break;
			}

			TFXPQuantity_Resolve(&val, &fxp);
			self->fHeight = SLIM_FXP_INT(fxp);
			self->fHeightGiven = slim_true;
			break;
		case SLIM_TKID_SVGAT_viewBox:
			TXMLAttributes_GetValue(in_attr, i, &s, &len);
			err = slim_svg_read_fxprect(s, len, &(self->fViewBox), &of);
			if (SLIM_E_OK != err) {
				SLIM_SVG_TRACE();
				goto finish;
			}

			self->fViewBoxGiven = slim_true;
			break;
		default:
			break;
		}
	}

 finish:
	TXMLAttributes_EndRead(in_attr);
	return err;
}

static slim_int
SVGDocumentSize_HandleStartElement(TXMLContentHandler *self, slim_split_ss *in_namespaceURI, slim_split_ss *in_localname, slim_split_ss *in_qname, TXMLAttributes *in_attr)
{
	slim_int err;
	TSVGDocumentSizeState* state;
	TSVGElementInfo* info;

	state = (TSVGDocumentSizeState*)self->fUserData;
	if (SLIM_SVG_DOCSIZE_STATE_READING != state->fState) {
		return SLIM_SAXHNDL_E_OK;
	}

	info = SVGElementInfo_CaseFindSS(in_localname->s, in_localname->len);
	if (info && info->fBase.fID == SLIM_TKID_SVGEL_svg) {
		err = TSVGDocumentSizeState_HandleSizeAttrs(state, in_attr);
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			state->fState = SLIM_SVG_DOCSIZE_STATE_ERROR;
			return SLIM_SAXHNDL_E_GENERIC;
		}

		state->fState = SLIM_SVG_DOCSIZE_STATE_DONE;
	}


	return SLIM_SAXHNDL_E_OK;
}

static slim_int
SVGDocumentSize_HandleEndElement(TXMLContentHandler *self, slim_split_ss *in_namespaceURI, slim_split_ss *in_localname, slim_split_ss *in_qname)
{
	return SLIM_SAXHNDL_E_OK;
}

static slim_int
SVGDocumentSize_HandleCharacters(TXMLContentHandler *self, slim_char *in_str, slim_int in_off, slim_int in_len)
{
	return SLIM_SAXHNDL_E_OK;
}

static slim_int
SVGDocumentSize_HandleIgnorableWhitespace(TXMLContentHandler *self, slim_char *in_str, slim_int in_off, slim_int in_len)
{
	return SLIM_SAXHNDL_E_OK;
}

static void
SVGDocumentSize_Initialize(TXMLContentHandlerClass *in_handler_class)
{
	XMLContentHandler_Initialize(in_handler_class);
	in_handler_class->fStartDocument = SVGDocumentSize_HandleStartDocument;
	in_handler_class->fEndDocument = SVGDocumentSize_HandleEndDocument;
	in_handler_class->fStartElement = SVGDocumentSize_HandleStartElement;
	in_handler_class->fEndElement = SVGDocumentSize_HandleEndElement;
	in_handler_class->fCharacters = SVGDocumentSize_HandleCharacters;
	in_handler_class->fIgnorableWhitespace = SVGDocumentSize_HandleIgnorableWhitespace;
}

static void
SVGDocumentSize_Finalize(TXMLContentHandlerClass *in_handler_class)
{
	XMLContentHandler_Finalize(in_handler_class);
}

static void
SVGDocumentSize_InitContentHandler(TXMLContentHandler *in_handler, TXMLContentHandlerClass *in_handler_class, TSVGDocumentSizeState* in_state)
{
	TXMLContentHandler_Init(in_handler, in_handler_class, (slim_opaque)in_state);
}

static void
SVGDocumentSize_TidyContentHandler(TXMLContentHandler *in_handler)
{
	TXMLContentHandler_Tidy(in_handler);
}


/**
 * parse XML string and read svg@width, svg@height attributes
 * as the "document size".
 * if neigher @width and @height is not appear and svg@viewBox is given,
 * viewBox width and height are returned.
 * note that out_width and out_height may not be given even when
 * SLIM_POLL_DONE is returned
 *
 * @param in_s pointer to input string 
 * @param in_cur_len length of input string
 * @param in_whole_len length that in_s possibly have.
 * @param out_width  document width (in pixel) if out_width_given is slim_true.
 * @param out_height document height (in pixel)
 *                   if out_height_given is slim_true
 * @param out_width_given true if valid width attribute is given
 * @param out_height_given true if valid height attribute is given
 *
 * @return SLIM_POLL_DONE parsing is successfuly finished.
 * @return SLIM_POLL_CONTINUE unparsed document remain.
 * @return SLIM_POLL_ERROR invalid XML or attribute value is given.
 */
SLIM_API slim_int
slim_svg_read_document_size(slim_char* in_s, slim_int in_cur_len, slim_int in_whole_len, slim_int* out_width, slim_int* out_height, slim_bool* out_width_given, slim_bool* out_height_given)
{
	slim_bool ok;
	slim_bool err;

	TXMLContentHandlerClass handler_class;
	TXMLContentHandler handler;
	TSVGDocumentSizeState state;
	TXMLTokenizerClass  tokenizer_class;
	TTextXMLReaderClass reader_class;
	TTextXMLReader      reader;
	TXMLReaderInput     input;

	TSVGDocumentSizeState_Clear(&state);
	XMLTokenizer_Initialize(&tokenizer_class);
	TextXMLReader_Initialize(&reader_class, &tokenizer_class);
	SVGDocumentSize_Initialize(&handler_class);
	SVGDocumentSize_InitContentHandler(&handler, &handler_class, &state);

	ok = TTextXMLReader_Init(&reader, &reader_class, slim_nil);
	if (!ok) {
		SLIM_SVG_TRACE();
		return SLIM_POLL_ERROR;
	}

	TXMLReader_SetContentHandler(&(reader.fBase), &handler);

	TXMLReaderInput_Initialize(&input, in_s, in_cur_len, slim_svg_guess_charset(in_s, in_cur_len), in_cur_len == in_whole_len);

	err = TXMLReader_Parse(&(reader.fBase), &input, -1); /*do it with block!*/

	TXMLReaderInput_Finalize(&input);
	TXMLReader_Tidy(&(reader.fBase));

	SVGDocumentSize_TidyContentHandler(&handler);
	SVGDocumentSize_Finalize(&handler_class);
	TextXMLReader_Finalize(&reader_class);
	XMLTokenizer_Initialize(&tokenizer_class);

	switch (err) {
	case SLIM_XMLREADER_E_EOF:
		/* finished. */
		switch (state.fState) {
		case SLIM_SVG_DOCSIZE_STATE_READING:
			/* dociment is finished but there is no size information */
			return SLIM_POLL_ERROR;
		case SLIM_SVG_DOCSIZE_STATE_DONE:
			TSVGDocumentSizeState_Result(&state, out_width, out_height, out_width_given, out_height_given);
			return SLIM_POLL_DONE;
		case SLIM_SVG_DOCSIZE_STATE_ERROR:
			SLIM_SVG_TRACE();
			return SLIM_POLL_ERROR;
		default:
			SLIM_ASSERT(slim_false);
			return SLIM_POLL_ERROR;
		}
		return SLIM_E_OK;
	case SLIM_XMLREADER_E_WOULDBLOCK:
		return SLIM_POLL_CONTINUE;
	default:
		SLIM_SVG_TRACE();
		return SLIM_POLL_ERROR;
	}

}

slim_int 
slim_svg_public_element_id(slim_int in_tkid)
{
	switch (in_tkid) {
	case SLIM_TKID_SVGEL_a:
		return SLIM_SVG_ELEMENT_a;
	case SLIM_TKID_SVGEL_animate:
		return SLIM_SVG_ELEMENT_animate;
	case SLIM_TKID_SVGEL_animateColor:
		return SLIM_SVG_ELEMENT_animateColor;
	case SLIM_TKID_SVGEL_animateMotion:
		return SLIM_SVG_ELEMENT_animateMotion;
	case SLIM_TKID_SVGEL_animateTransform:
		return SLIM_SVG_ELEMENT_animateTransform;
#if 0
	case SLIM_TKID_SVGEL_animation:
		return SLIM_SVG_ELEMENT_animation;
#endif /* SLIM_TKID_SVGEL_animation is not defined yet */
	case SLIM_TKID_SVGEL_audio:
		return SLIM_SVG_ELEMENT_audio;
	case SLIM_TKID_SVGEL_circle:
		return SLIM_SVG_ELEMENT_circle;
	case SLIM_TKID_SVGEL_ellipse:
		return SLIM_SVG_ELEMENT_ellipse;
#if 0
	case SLIM_TKID_SVGEL_discard:
		return SLIM_SVG_ELEMENT_discard;
#endif /* SLIM_TKID_SVGEL_discard is not defined yet */
	case SLIM_TKID_SVGEL_font_face_uri:
		return SLIM_SVG_ELEMENT_font_face_uri;
	case SLIM_TKID_SVGEL_foreignObject:
		return SLIM_SVG_ELEMENT_foreignObject;
	case SLIM_TKID_SVGEL_handler:
		return SLIM_SVG_ELEMENT_handler;
	case SLIM_TKID_SVGEL_image:
		return SLIM_SVG_ELEMENT_image;
	case SLIM_TKID_SVGEL_line:
		return SLIM_SVG_ELEMENT_line;
	case SLIM_TKID_SVGEL_mpath:
		return SLIM_SVG_ELEMENT_mpath;
	case SLIM_TKID_SVGEL_path:
		return SLIM_SVG_ELEMENT_path;
	case SLIM_TKID_SVGEL_polyline:
		return SLIM_SVG_ELEMENT_polyline;
	case SLIM_TKID_SVGEL_polygon:
		return SLIM_SVG_ELEMENT_polygon;
	case SLIM_TKID_SVGEL_prefetch:
		return SLIM_SVG_ELEMENT_prefetch;
	case SLIM_TKID_SVGEL_rect:
		return SLIM_SVG_ELEMENT_rect;
	case SLIM_TKID_SVGEL_script:
		return SLIM_SVG_ELEMENT_script;
	case SLIM_TKID_SVGEL_set:
		return SLIM_SVG_ELEMENT_set;
	case SLIM_TKID_SVGEL_star:
		return SLIM_SVG_ELEMENT_star;
	case SLIM_TKID_SVGEL_svg:
		return SLIM_SVG_ELEMENT_svg;
	case SLIM_TKID_SVGEL_use:
		return SLIM_SVG_ELEMENT_use;
	case SLIM_TKID_SVGEL_video:
		return SLIM_SVG_ELEMENT_video;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_SVG_ELEMENT_UNKNOWN;
	}
}

/*
 * "data:" scheme parser.
 * see 
 * - http://www.ietf.org/rfc/rfc2397.txt for 'The "data" URL scheme'
 * - 6.8 on http://www.ietf.org/rfc/rfc2045.txt for base64 encoding
 */

/**
 * read data: cheme and split it into mediatype and data.
 * note that we will skip all constant parts.
 *
 * @param inout_ss content-type array of size SLIM_SVG_SPLIT_DATA_SCHEMES.
 *                 (usual "split-ss" style parameter.)
 * @return slim_true if parse is successfully done.
 * @return slim_false if input string is invalid data: url 
 *                    or valid but not base64.
 */
slim_bool
slim_svg_split_data_scheme_ss(slim_split_ss* inout_ss)
{
	slim_bool ok;
	slim_split_ss ss[2];

	SLIM_SPLIT_SS_SET(ss[0], inout_ss[0].s, inout_ss[0].len);
	ok = slim_splboth_char(ss, SLIM_C(':'));
	if (!ok) {
		SLIM_SVG_TRACE();
		return slim_false;
	}

	if (!slim_ss_streq_ss(ss[1].s, ss[1].len, SLIM_T("data"), 4)) {
		SLIM_SVG_TRACE();
		return slim_false;
	}

	ok = slim_splboth_char(ss, SLIM_C(','));
	if (!ok) {
		SLIM_SVG_TRACE();
		return slim_false;
	}

	/* now we got data part */
	inout_ss[SLIM_SVG_SPLIT_DATA_SCHEME_DATA] = ss[0];

	/* reset ss and split mediatype out */
	ss[0] = ss[1];
	ok = slim_rsplboth_char(ss, SLIM_C(';'));
	if (!ok) {
		/* no parameter given, so this is not base64 */
		SLIM_SVG_TRACE();
		return slim_false;
	}

	if (!slim_ss_streq_ss(ss[1].s, ss[1].len, SLIM_T("base64"), 6)) {
		SLIM_SVG_TRACE();
		return slim_false;
	}

	/* finally we got mediatype */
	inout_ss[SLIM_SVG_SPLIT_DATA_SCHEME_MEDIATYPE] = ss[0];

	return slim_true;
}

/*
 * see slim_channel_datap.c:iTDatapChannel_DoWrite() for more detail.
 */
static slim_char*
slim_svg_guess_base64_eol_code(slim_char* in_s, slim_int in_len)
{
	slim_char* eol_code;
	slim_char* s;
	slim_int len;

	s = in_s;
	len = in_len;

	while (0 < len) {
		eol_code = SLIM_T(" ");
		if (slim_ss_iprefix_cs(s, len, eol_code)) {
			return eol_code;
		}

		eol_code = SLIM_T("\012");
		if (slim_ss_iprefix_cs(s, len, eol_code)) {
			return eol_code;
		}

		eol_code = SLIM_T("%20");
		if (slim_ss_iprefix_cs(s, len, eol_code)) {
			return eol_code;
		}

		eol_code = SLIM_T("0x20");
		if (slim_ss_iprefix_cs(s, len, eol_code)) {
			return eol_code;
		}

		SLIM_SS_INC(s, len);
	}

	return SLIM_T("");
}

/**
 * decode base64 string
 *
 * @param in_s data to read
 * @param in_len length of in_s buffer in bytes
 * @param in_buf buffer to write. you should feed enough buffer to decode.
 * @param in_buflen length of in_buf buffer in bytes
 * @return SLIM_E_OK if parse is successfully done.
 * @return SLIM_E_INVAL if input string is invalid base64
 */
slim_int
slim_svg_read_base64(slim_char* in_s, slim_int in_len, slim_char* in_buf, slim_int in_buflen, slim_int* out_read)
{
	slim_int ret;
	slim_int maxlen;
	slim_char* eol_code;

	maxlen = SLIM_SVG_SIZEOF_BASE64(in_len);
	SLIM_ASSERT(maxlen <= in_buflen);

	eol_code = slim_svg_guess_base64_eol_code(in_s, in_len);
	ret = slim_base64_decode(in_s, in_len, in_buf, in_buflen, eol_code, slim_nil);
	*out_read = ret;

	return SLIM_E_OK;
}

#else
typedef slim_opaque slim_this_is_just_a_trick;
#endif /* SLIM_CONFIG_USE_SVG */

