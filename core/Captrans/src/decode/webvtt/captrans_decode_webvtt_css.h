#ifndef __CAPTRANS_DECODE_WEBVTT_CSS_H__
#define __CAPTRANS_DECODE_WEBVTT_CSS_H__


typedef enum
{
    CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_ERROR,
    CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_IDENT,
    CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_ATKEYWORD,
    CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_STRING,
    CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_HASH,
    CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_NUMBER,
    CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_PERCENTAGE,
    CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_DIMENSION,
    CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_URI,
    CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_UNICODE_RANGE,
    CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_CDO,
    CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_CDC,
    CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_S,
    CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_COMMENT,
    CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_FUNCTION,
    CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_INCLUDES,
    CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_DASHMATCH,
    CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_PREFIXMATCH,
    CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_SUFFIXMATCH,
    CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_SUBSTRINGMATCH,
    CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_CHAR,
    CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_TYPE_BOM
}CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_Type;

void CAPTRANS_DECODE_WEBVTT_ParseCSSColor(const uint8_t *color_str, CAPTRANS_OUTPUT_STYLE_Colour* colour);

/*    ident       '-'?{nmstart}{nmchar}*  */
PRIVATE bool CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_ident(const uint8_t* input, uint32_t input_length, uint32_t p, uint32_t *match_len);
/*    name        nmchar+  */
PRIVATE bool CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_name(const uint8_t* input, uint32_t input_length, uint32_t p, uint32_t *match_len);
/*    nmstart     [a-zA-Z]|'_'|{nonascii}|{escape}  */
PRIVATE bool CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_nmstart(const uint8_t* input, uint32_t input_length, uint32_t p, uint32_t *match_len);
/*    nonascii    [#x80-#xD7FF#xE000-#xFFFD#x10000-#x10FFFF] */
PRIVATE bool CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_nonascii(const uint8_t* input, uint32_t input_length, uint32_t p, uint32_t *match_len);
/*    unicode     '\' [0-9a-fA-F]{1,6} wc?   */
PRIVATE bool CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_unicode(const uint8_t* input, uint32_t input_length, uint32_t p, uint32_t *match_len);
/*    escape      unicode | '\' [#x20-#x7E#x80-#xD7FF#xE000-#xFFFD#x10000-#x10FFFF]  */
PRIVATE bool CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_escape(const uint8_t* input, uint32_t input_length, uint32_t p, uint32_t *match_len);
/*    nmchar      [a-zA-Z0-9] | '-' | '_' | nonascii | escape   */
PRIVATE bool CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_nmchar(const uint8_t* input, uint32_t input_length, uint32_t p, uint32_t *match_len);
/*    num     [0-9]+ | [0-9]* '.' [0-9]+  */
PRIVATE bool CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_num(const uint8_t* input, uint32_t input_length, uint32_t p, uint32_t *match_len);
/*    string      {string1}|{string2}  */
PRIVATE bool CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_string(const uint8_t* input, uint32_t input_length, uint32_t p, uint32_t *match_len);
/*    url     [#x9#x21#x23-#x26#x27-#x7E] | nonascii | escape   */
PRIVATE bool CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_urlchar(const uint8_t* input, uint32_t input_length, uint32_t p, uint32_t *match_len);
/*    nl      #xA | #xD #xA | #xD | #xC  */
PRIVATE bool CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_nl(const uint8_t* input, uint32_t input_length, uint32_t p, uint32_t *match_len);
/*    w       wc*  */
PRIVATE bool CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_w(const uint8_t* input, uint32_t input_length, uint32_t p, uint32_t *match_len);
/*    wc       #x9 | #xA | #xC | #xD | #x20  */
PRIVATE bool CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_wc(const uint8_t* input, uint32_t input_length, uint32_t p, uint32_t *match_len);
/* stylesheet  : [ CDO | CDC | S | statement ]*; */
PRIVATE bool CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_stylesheet(CAPTRANS_DECODE_WEBVTT_CSS_SELECTIONS* selections, const uint8_t* input, uint32_t input_length, uint32_t p, uint32_t *match_len);
/* statement   : ruleset | at-rule;  */
PRIVATE bool CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_statement(CAPTRANS_DECODE_WEBVTT_CSS_SELECTIONS* selections, const uint8_t* input, uint32_t input_length, uint32_t p, uint32_t *match_len);
/* at-rule     : ATKEYWORD S* any* [ block | ';' S* ];  */
PRIVATE bool CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_at_rule(const uint8_t* input, uint32_t input_length, uint32_t p, uint32_t *match_len);
/* block       : '{' S* [ any | block | ATKEYWORD S* | ';' S* ]* '}' S*;  */
PRIVATE bool CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_block(const uint8_t* input, uint32_t input_length, uint32_t p, uint32_t *match_len);
/* ruleset     : selector? '{' S* declaration? [ ';' S* declaration? ]* '}' S*;  */
PRIVATE bool CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_ruleset(CAPTRANS_DECODE_WEBVTT_CSS_SELECTION* selection, const uint8_t* input, uint32_t input_length, uint32_t p, uint32_t *match_len);
/* selector    : any+;  */
PRIVATE bool CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_selector(CAPTRANS_DECODE_WEBVTT_CSS_SELECTION* selection, const uint8_t* input, uint32_t input_length, uint32_t p, uint32_t *match_len);
/* declaration : property ':' S* value;  */
PRIVATE bool CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_declaration(CAPTRANS_DECODE_WEBVTT_CSS_DECLARATION *declaration, const uint8_t* input, uint32_t input_length, uint32_t p, uint32_t *match_len);
/* property    : IDENT S*;  */
PRIVATE bool CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_property(const uint8_t* input, uint32_t input_length, uint32_t p, uint32_t *match_len);
/* value       : [ any | block | ATKEYWORD S* ]+;  */
PRIVATE bool CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_value(const uint8_t* input, uint32_t input_length, uint32_t p, uint32_t *match_len);
/* any         : [ IDENT | NUMBER | PERCENTAGE | DIMENSION | STRING
                | DELIM | URI | HASH | UNICODE-RANGE | INCLUDES
                | FUNCTION S* any* ')' | DASHMATCH | '(' S* any* ')'
                | '[' S* any* ']' ] S*;  */
PRIVATE bool CAPTRANS_DECODE_WEBVTT_CSSTokenizer_Match_any(const uint8_t* input, uint32_t input_length, uint32_t p, uint32_t *match_len);


PRIVATE CAPTRANS_DECODE_WEBVTT_CSS_TOKENIZER_Type CAPTRANS_DECODE_WEBVTT_CSSTokenizer(const uint8_t* input, uint32_t input_length, uint32_t position, uint32_t *token_length);

#endif /* __CAPTRANS_DECODE_WEBVTT_CSS_H__ */
