/* LICENSE_CODE JUNGO */
/* SYNC: rg/pkg/util/base64.h <-> project/tools/util/base64.h */

#ifndef _BASE64_H_
#define _BASE64_H_

/* Encode 'str' into 'buf' given the maximum size for 'buf' in 'buf_len'.
 * returns -1 on error ('slen' is too small)
 */
int base64_enc(char *buf, int buf_len, char *str, int slen);

/* Decodes 'buf' into 'str'.
 * returns: length of 'buf' or -1 on error
 * ('buf_len' too small or bad format input)
 */
int base64_dec(char *str, int slen, char *buf, int buf_len);

/* get required sizes for enc/dec str. terminating NULLs are not counted. */
int base64_enc_sz(int dec_sz);
int base64_dec_sz(int enc_sz);

#endif

