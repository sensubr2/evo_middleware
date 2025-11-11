#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

#include "settings.h"
#include "dictionary.h"

#define MAX_JSON_KEY_STRING        256  /* key buffer size in string */
#define MAX_JSON_VALUE_STRING      8192 /* string value buffer size in string */
#define MAX_JSON_VALUE_NUMBER      32   /* number value buffer size in string */

#define NUMBER_CHUNK_SIZE          8
#define STRING_CHUNK_SIZE          64
#define OBJECT_CHUNK_SIZE          256
#define MAX_ESCAPE_CHARS           512

#define CAT_BUFSIZE_512            512
#define CAT_BUFSIZE_128            128


#define SKIP_WHITESPACE(p)      while (*(p) == ' ' || *(p) == '\t') (p)++

extern ccl_platform_t *gPlatformIf;

static const char *json_object(ccl_dictionary_t *dic, const char *parent, const char *str);

/**
 * Copies the string to the destination buffer from the start
 * poisition.  If the destination size is smaller than the input, the
 * destination buffer is truncated to the zero string.  It copies
 * until a double quote '"' or the specified delimiters are found in
 * the input string.  This is called when reading a JSON string.
 */
static const char *copy_or_clear_when_overflowed(char *dest, const char* from, int start, int size,
                                                 const char *delimiters, int num_delimiters)
{
    const char* p;
    int pos;
    int i;

    if (size == 0) {
        return from;
    }

    p = from;
    pos = start;
    size += pos;

    while (*p) {
        /* look for an escaped double quote not to stop */
        if (*p == '\\' && *(p+1) == '"') {
            if (pos < size) dest[pos++] = *p++;
            if (pos < size) dest[pos++] = *p;
        } else {
            /* stop on double quote */
            if (*p == '"') {
                goto end;
            }
            /* stop on the specified delimiters */
            if (num_delimiters > 0 && delimiters != NULL && *delimiters != 0) {
                for (i = 0; i < num_delimiters; i++) {
                    if (*p == delimiters[i]) {
                        goto end;
                    }
                }
            }
            if (pos < size) dest[pos++] = *p;
        }

        p++;
    }

 end:

    if (pos >= size) pos = 0;

    dest[pos] = 0;

    return p;
}

/**
 * Converts the given string into JSON.  This is called when
 * converting a dictionary's string value into JSON.
 *
 * JSON string: a sequence of zero or more Unicode characters, wrapped
 * in double quotes, using backslash escapes.
 *
 * Escape(Control) characters:
 *       '"',  quoted mark
 *       '\\', reverse solidus
 *       '/',  solidus
 *       'b',  backspace
 *       'f',  formfeed
 *       'n',  newline
 *       'r',  carriage return
 *       't',  horizontal tab
 *       'u',  unicode, 4 hexadecimal digits
 */
static char *convert_to_json(char *dst, size_t n, const char *src)
{
    /* control characters, which will be replaced with the preceding
       backslash and the corresponding character */
    static const char control_value[] = {
        '/',   /* solidus */
        '\b',  /* backspace */
        '\f',  /* formfeed */
        '\n',  /* newline */
        '\r',  /* carriage return */
        '\t',  /* horizontal tab */
    };
    static const int num_control_value = sizeof(control_value) / sizeof(char);

    /* characters tailing after backslash to become a control character */
    static const char control_character[] = {
        '/',  /* solidus */
        'b',  /* backspace */
        'f',  /* formfeed */
        'n',  /* newline */
        'r',  /* carriage return */
        't',  /* horizontal tab */

        '"',  /* quoted mark */
        '\\', /* reverse solidus */
        'u',  /* unicode, 4 hexadecimal digits */
    };
    static const int num_control_character = sizeof(control_character) / sizeof(char);

    int i;

    const char *p = src;

    size_t pos = 0;

    /* opening with '"' */
    if (pos < n) dst[pos++] = '"';

    while (*p) {
        if (*p == '\\') {
            for (i = 0; i < num_control_character; i++) {
                /* expected character found after backslash */
                if (*(p+1) == control_character[i]) {
                    if (pos < n) dst[pos++] = *p; /* \\ */
                    if (pos < n) dst[pos++] = *(p+1);   /* next char */
                    p++;
                    break;
                }
            }
            /* backslash alone is not allowed in JSON, so escape it */
            if (i == num_control_character) {
                if (pos < n) dst[pos++] = '\\';
                if (pos < n) dst[pos++] = *p;  /* \\ */
            }
        } else if (*p == '"') {
            /* double quote alone is not allowed in JSON, so escape it */
            if (pos < n) dst[pos++] = '\\';
            if (pos < n) dst[pos++] = *p;  /* '"' */
        } else {
            /* if the character is an actual control character, escape it */
            for (i = 0; i < num_control_value; i++) {
                if (*p == control_value[i]) {
                    if (pos < n) dst[pos++] = '\\';
                    if (pos < n) dst[pos++] = control_character[i];
                    break;
                }
            }
            /* normal character */
            if (i == num_control_value) {
                if (pos < n) dst[pos++] = *p;
            }
        }
        p++;
    }

    /* closing with '"' */
    if (pos < (n - 1)) {
        dst[pos++] = '"';
        dst[pos] = 0;
    } else {
        /* truncate string */
        dst[n-2] = '"';
        dst[n-1] = 0; /* last should be n-1 */
    }

    return dst;
}

/**
 * Formats a string and adds it to the specified position.  If the
 * buffer size is not enough to hold the string, the buffer is resized.
 */
static void strcpyatpos(char **buf, int *size, int *pos, const char *msg)
{
    size_t msg_len = strlen(msg);

    /* size grows by CCL_BUFSIZE */
    if ((size_t) (*size - *pos) <= msg_len) {
        char *tmp;
        *size += (int) ((msg_len > CCL_BUFSIZE) ? (msg_len+CCL_BUFSIZE+1) : CCL_BUFSIZE);
        tmp = (char *) gPlatformIf->mem_alloc(((size_t) *size) * 1);
        memset(tmp, 0, ((size_t) *size) * 1);
        memcpy(tmp, *buf, *pos);
        gPlatformIf->mem_free(*buf);
        *buf = tmp;
    }

    ccl_strncpy(&((*buf)[*pos]), (size_t) (*size - *pos), msg, msg_len);

    *pos += (int) strlen(&((*buf)[*pos]));
}

/**
 * Implementation of converting a dictionary to a json string.
 *
 * @param d ccl dictionary which contains json data
 * @param buf a string output buffer
 * @param bufsiz size of buf
 * @param pos current position of buf
 */
static void tojson_impl(ccl_dictionary_t *d, char **buf, int *bufsiz, int *pos)
{
    int num_list = 0;
    ccl_entry_t **list = NULL;
    int i;

    if (d) {
        list = ccl_dictionary_entries(d, &num_list);
    }

    strcpyatpos(buf, bufsiz, pos, "{");

    for (i = 0; i < num_list; i++) {
        ccl_entry_t *p = list[i];
        size_t key_length = strlen(p->key);
        if (key_length > MAX_JSON_KEY_STRING) continue;
        if (i != 0) strcpyatpos(buf, bufsiz, pos, ",");
        { /* copy block */
            char tmp[CCL_BUFSIZE] = {0};
            /* key also needs to be validated as a JSON string */
            convert_to_json(tmp, sizeof(tmp) - 2, p->key);
            key_length = strlen(tmp); /* new key length */
            tmp[key_length] = ':';
            tmp[key_length+1] = 0;
            strcpyatpos(buf, bufsiz, pos, tmp);
        }
        if (p->type & CCL_DICT_TYPE_ARRAY) {
            strcpyatpos(buf, bufsiz, pos, "[");
            if (p->type & CCL_DICT_TYPE_STRING) {
                char **str = (char **) p->value;
                int j;
                for (j = 0; str[j] != 0; j++) {
                    char tmp[CCL_BUFSIZE] = {0};
                    if (j != 0) {
                        strcpyatpos(buf, bufsiz, pos, ",");
                    }
                    convert_to_json(tmp, sizeof(tmp), str[j]);
                    strcpyatpos(buf, bufsiz, pos, tmp);
                }
            } else if (p->type & CCL_DICT_TYPE_NUMBER) {
                int32_t *number = (int32_t *) p->value;
                int j;
                for (j = 0; number[j] != NUMBER_ARRAY_TERMINATOR; j++) {
                    char tmp[CCL_BUFSIZE]={0};
                    if (j != 0) {
                        strcpyatpos(buf, bufsiz, pos, ",");
                    }
                    snprintf(tmp, sizeof(tmp), "%d", number[j]);
                    strcpyatpos(buf, bufsiz, pos, tmp);
                }
            } else if (p->type & CCL_DICT_TYPE_BOOL) {
                int32_t *number = (int32_t *) p->value;
                int j;
                for (j = 0; number[j] != NUMBER_ARRAY_TERMINATOR; j++) {
                    if (j != 0) {
                        strcpyatpos(buf, bufsiz, pos, ",");
                    }
                    strcpyatpos(buf, bufsiz, pos, (number[j] == 0) ? "false" : "true");
                }
            } else if (p->type & CCL_DICT_TYPE_REAL) {
                double *number = (double *) p->value;
                int j;
                for (j = 0; number[j] > (double) NUMBER_ARRAY_TERMINATOR; j++) {
                    char tmp[CCL_BUFSIZE] = {0};
                    if (j != 0) {
                        strcpyatpos(buf, bufsiz, pos, ",");
                    }

                    snprintf(tmp, sizeof(tmp),"%.3f", number[j]);
                    strcpyatpos(buf, bufsiz, pos, tmp);
                }
            } else if (p->type & CCL_DICT_TYPE_DICTIONARY) {
                ccl_dictionary_t ** dic = (ccl_dictionary_t **) p->value;
                int j;
                for (j = 0; dic[j] != 0; j++) {
                    if (j != 0) {
                        strcpyatpos(buf, bufsiz, pos, ",");
                    }
                    tojson_impl(dic[j], buf, bufsiz, pos);
                }
            }
            strcpyatpos(buf, bufsiz, pos, "]");
        } else {
            if (p->type == CCL_DICT_TYPE_NULL) {
                strcpyatpos(buf, bufsiz, pos, "null");
            } else if (p->type == CCL_DICT_TYPE_STRING) {
                char *s = (char *) p->value;
                if (s && *s) {
                    char tmp[CCL_BUFSIZE] = {0};
                    convert_to_json(tmp, sizeof(tmp), s);
                    strcpyatpos(buf, bufsiz, pos, tmp);
                } else {
                    strcpyatpos(buf, bufsiz, pos, "\"\"");
                }
            } else if (p->type == CCL_DICT_TYPE_NUMBER) {
                char tmp[CCL_BUFSIZE] = {0};
                snprintf(tmp, sizeof(tmp), "%d", (int) CCL_POINTER_TO_NUMBER(p->value));
                strcpyatpos(buf, bufsiz, pos, tmp);
            } else if (p->type == CCL_DICT_TYPE_BOOL) {
                int b = (int) CCL_POINTER_TO_NUMBER(p->value);
                strcpyatpos(buf, bufsiz, pos, b ? "true" : "false");
            } else if (p->type == CCL_DICT_TYPE_REAL) {
                double f = (double) (*(double*)(p->value));
                char tmp[CCL_BUFSIZE] = {0};
                snprintf(tmp, sizeof(tmp), "%.3f", f);
                strcpyatpos(buf, bufsiz, pos, tmp);
            } else if (p->type == CCL_DICT_TYPE_DICTIONARY) {
                tojson_impl((ccl_dictionary_t *) p->value, buf, bufsiz, pos);
            }
        }
    }

    strcpyatpos(buf, bufsiz, pos, "}");

    gPlatformIf->mem_free(list);
}

/**
 * Converts a dictionary to a json string.
 */
char *ccl_dictionary_to_json(ccl_dictionary_t *dic)
{
    int size = CCL_BUFSIZE;
    char *buf = (char *) gPlatformIf->mem_alloc((unsigned long)size);
    int pos = 0;
    memset(buf, 0, (unsigned long)size);
    tojson_impl(dic, &buf, &size, &pos);
    return buf;
}

static int json_value_number(const char *value, void **ret)
{
    const char *p = value;

    int len = (int) strlen(value);

    /* true value */
    if (len >= 4 && ccl_strncasecmp("true", p, 4) == 0) {
        *((int32_t *) *ret) = (int32_t) ((intptr_t) 1);
        return CCL_DICT_TYPE_BOOL;
    }
    /* false value */
    else if (len >= 5 && ccl_strncasecmp("false", p, 5) == 0) {
        *((int32_t *) *ret) = (int32_t) ((intptr_t) 0);
        return CCL_DICT_TYPE_BOOL;
    }
    /* null value */
    else if (len >=4 && ccl_strncasecmp("null", p, 4) == 0) {
        return CCL_DICT_TYPE_NULL;
    }
    /* none value */
    else if (len >=4 && ccl_strncasecmp("none", p, 4) == 0) {
        return CCL_DICT_TYPE_NULL;
    }
    /* number value */
    else {
        /* max number can be 2^53, 16 digit characters. 20 should
           be enough for tmp, otherwise sscanf can't convert */
        char str_number[MAX_JSON_VALUE_NUMBER];
        int pos = 0;
        int sign = 1;
        int double_format = 0; /* double format */
        /* negative sign, note that a positive sign is not supported */
        if (*p == '-') {
            sign = -1;
            p++;
        }
        /* number could be 0, 1-9, ., e, E, +, - */
        while ((*p >= '0' && *p <= '9') ||
               *p == '.' ||
               *p == 'e' ||
               *p == 'E' ||
               *p == '+' ||
               *p == '-') {
            if (*p == '.' || *p == 'e' || *p == 'E') double_format = 1;
            if (pos >= MAX_JSON_VALUE_NUMBER) {
              return -1;
            }
            str_number[pos++] = *p++;
        }
        /* expecting numbers but possible to be some garbage characters */
        if (pos == 0) {
            return -1;
        }
        str_number[pos] = 0;
        if (double_format) {
            char *tmp;
            double double_number = strtod(str_number, &tmp);
            /* can't convert, must be a garbage string */
            if (str_number == tmp) {
                return -1;
            }
            /* out of range */
            if (errno == ERANGE) {
                double_number = 0;
            }
            double_number *= sign;
            *((double *) *ret) = (double) double_number;
            return CCL_DICT_TYPE_REAL;
        } else {
            char *tmp;
            long long_number = strtol(str_number, &tmp, 0);

            /* can't convert, must be a garbage string */
            if (str_number == tmp) {
                return -1;
            }
            /* out of range */
            if (errno == ERANGE) {
                long_number = 0;
            }
            /* NOTE/BUG: JSON number is not a 32 bit integer, should
               be a double precision 64 bit binary format.  Here, the
               number is limited to be a 32 bit integer because it is
               widely assumed a 32 bit integer in this program.  The
               next major update should fix this.
             */
            if (long_number >= INT32_MAX || long_number <= INT32_MIN) {
                long_number = 0;
            }
            long_number *= sign;
            *((int32_t *) *ret) = (int32_t) ((intptr_t) long_number);
            return CCL_DICT_TYPE_NUMBER;
        }
    }
}


/**
 * A value can be a string in double quotes, or a number, or true or
 * false or null, or an object or an array. These structures can be
 * nested.
 */
static const char *json_value(ccl_dictionary_t *dic, const char *key, const char *value)
{
    const char *p = value;

    SKIP_WHITESPACE(p);

    /* string value */
    if (*p == '"') {
        char string_value[MAX_JSON_VALUE_STRING];
        p++;
        p = copy_or_clear_when_overflowed(string_value, p, 0, MAX_JSON_VALUE_STRING, NULL, 0);
        if (*p) p++;
        ccl_dictionary_tput(dic, key, string_value, CCL_DICT_TYPE_STRING);
    }
    /* object value */
    else if (*p == '{') {
        ccl_dictionary_t *dic2 = ccl_dictionary_create();
        p = json_object(dic2, NULL, p);
        ccl_dictionary_tput(dic, key, dic2, CCL_DICT_TYPE_DICTIONARY);
    }
    /* array value, An array is an ordered collection of values. An
       array begins with [ (left bracket) and ends with ] (right
       bracket). Values are separated by , (comma). */
    else if (*p == '[') {
        const char *q;
        int hasdquotes = 0;
        int num = 0;

        /* advance the pointer to next */
        p++;
        SKIP_WHITESPACE(p);

        /* empty array */
        if (*p == ']') {
            p++;
            return p;
        }

        /* get how many items in the array */
        q = p;
        while (*q != ']') {
            if (*q == '"') {
                hasdquotes = hasdquotes ? 0 : 1;
            }
            if (!hasdquotes && *q == ',') {
                num++;
            }
            q++;
        }

        /* array of json objects */
        if (*p == '{') {
            ccl_dictionary_t **darray = 0;
            int size = 0;
            int i = 0;
            while (*p == '{') {
                ccl_dictionary_t *dic2;
                if ((i % OBJECT_CHUNK_SIZE) == 0) {
                    int j;
                    ccl_dictionary_t **tmp;
                    size += OBJECT_CHUNK_SIZE;
                    tmp = (ccl_dictionary_t **) gPlatformIf->mem_alloc(
			sizeof(ccl_dictionary_t *) * (unsigned long) (size+1));
                    for (j = 0; j < i; j++) {
                        tmp[j] = darray[j];
                    }
                    gPlatformIf->mem_free(darray);
                    darray = tmp;
                }
                dic2 = ccl_dictionary_create();
                p = json_object(dic2, NULL, p);
                darray[i++] = dic2;
                SKIP_WHITESPACE(p);
                if (*p == ',') p++;
                SKIP_WHITESPACE(p);
            }
            darray[i] = 0;
            ccl_dictionary_tput(dic, key, darray, CCL_DICT_TYPE_ARRAY|CCL_DICT_TYPE_DICTIONARY);
            gPlatformIf->mem_free(darray);
        }
        /* array of string */
        else if (*p == '"') {
            char **sarray = 0;
            int size = 0;
            int i = 0;
            while (*p == '"') {
                char tmp[MAX_JSON_VALUE_STRING];

                if ((i % STRING_CHUNK_SIZE) == 0) {
                    int j;
                    char **tmp2;
                    size += STRING_CHUNK_SIZE;
                    tmp2 = (char **) gPlatformIf->mem_alloc(
			sizeof(char *) * ((unsigned long) (size+1)));
                    for (j = 0; j < i; j++) {
                        tmp2[j] = sarray[j];
                    }
                    gPlatformIf->mem_free(sarray);
                    sarray = tmp2;
                }

                p++;
                p = copy_or_clear_when_overflowed(tmp, p, 0, MAX_JSON_VALUE_STRING, NULL, 0);
                sarray[i++] = ccl_strdup(tmp);
                p++; /* skip the closing quote */
                SKIP_WHITESPACE(p);
                if (*p == ',') p++;
                SKIP_WHITESPACE(p);
            }
            sarray[i] = 0;
            ccl_dictionary_tput(dic, key, sarray, CCL_DICT_TYPE_ARRAY|CCL_DICT_TYPE_STRING);
            /* clean up the strings and array because they are copied */
            for (i = 0; sarray[i] != 0; i++) gPlatformIf->mem_free(sarray[i]);
            gPlatformIf->mem_free(sarray);
        }
        /* array of array - not supported but skip */
        else if (*p == '[') {
            while (*p == '[') {
                // skip the content
                while (*p != ']') p++;
                SKIP_WHITESPACE(p);
                if (*p == ',') p++;
                SKIP_WHITESPACE(p);
            }
        }
        /* array of number */
        else {
            double *darray = 0;
            int size = 0;
            int i = 0;
            int dtype = 0;
            uint64_t dholder;
            void *dvalue = &dholder;
            for (;;) {
                const char delimiters[] = {',', ']'};
                char tmp[MAX_JSON_VALUE_NUMBER];

                if ((i % NUMBER_CHUNK_SIZE) == 0) {
                    int j;
                    double *tmp2;
                    size += NUMBER_CHUNK_SIZE;
                    tmp2 = (double *) gPlatformIf->mem_alloc(
			sizeof(double) * ((unsigned long) (size+1)));
                    for (j = 0; j < i; j++) {
                        tmp2[j] = darray[j];
                    }
                    gPlatformIf->mem_free(darray);
                    darray = tmp2;
                }

                SKIP_WHITESPACE(p);

                p = copy_or_clear_when_overflowed(tmp, p, 0, MAX_JSON_VALUE_NUMBER, delimiters, 2);

                if (*tmp == 0) {
                    snprintf(tmp, MAX_JSON_VALUE_NUMBER, "0");
                }

                dtype = json_value_number(tmp, &dvalue);
                switch (dtype) {
                case CCL_DICT_TYPE_BOOL: {
                    int t = (int32_t) (*(int32_t *) dvalue);
                    darray[i++] = t;
                    break;
                }
                case CCL_DICT_TYPE_NULL:
                    darray[i++] = 0;
                    break;
                case CCL_DICT_TYPE_REAL: {
                    double t = (double) (*(double *) dvalue);
                    darray[i++] = t;
                    break;
                }
                case CCL_DICT_TYPE_NUMBER: {
                    int t = (int32_t) (*(int32_t *) dvalue);
                    darray[i++] = t;
                    break;
                }
                /* error */
                case -1: {
                    dtype = CCL_DICT_TYPE_NULL;
                    darray[i++] = 0;
                    break;
                }
                }
                SKIP_WHITESPACE(p);
                if (*p == ',') p++;
                else break;
            }
            darray[i++] = NUMBER_ARRAY_TERMINATOR;
            if (dtype == CCL_DICT_TYPE_REAL) {
                ccl_dictionary_tput(dic, key, darray, CCL_DICT_TYPE_ARRAY|dtype);
            } else if (dtype == CCL_DICT_TYPE_BOOL ||
                       dtype == CCL_DICT_TYPE_NULL ||
                       dtype == CCL_DICT_TYPE_NUMBER) {
                int *iarray;
                int j;
                iarray = (int *) gPlatformIf->mem_alloc(
			sizeof(int) * ((unsigned long) (i)));
                for (j = 0; j < i; j++) {
                  iarray[j] = (int) darray[j];
                }
                ccl_dictionary_tput(dic, key, iarray, CCL_DICT_TYPE_ARRAY|dtype);
                gPlatformIf->mem_free(iarray);
            } else {} // not supported

            gPlatformIf->mem_free(darray);
        }

        /* advance to the next */
        SKIP_WHITESPACE(p);

        /* skip the closing quote */
        if (*p == ']') p++;
    }
    /* number values */
    else {
        int dtype;
        uint64_t dholder;
        void *dvalue = &dholder;
        char tmp[MAX_JSON_VALUE_NUMBER];
        const char delimiters[] = {',', '}', ']'};
        const char *pp = p;

        pp = copy_or_clear_when_overflowed(tmp, p, 0, MAX_JSON_VALUE_NUMBER, delimiters, 3);

        /* empty */
        if (pp == p) {
            ccl_dictionary_tput(dic, key, NULL, CCL_DICT_TYPE_NULL);
            return p;
        }

        /* increment the pointer */
        p = pp;

        /* string is too long, so truncated */
        if (*tmp == 0) {
            int t = 0;
            ccl_dictionary_tput(dic, key, CCL_NUMBER_TO_POINTER(t), CCL_DICT_TYPE_NUMBER);
            return p;
        }

        dtype = json_value_number(tmp, &dvalue);
        switch (dtype) {
        case CCL_DICT_TYPE_BOOL: {
            int t = (int32_t) (*(int32_t *) dvalue);
            ccl_dictionary_tput(dic, key, CCL_NUMBER_TO_POINTER(t), CCL_DICT_TYPE_BOOL);
            break;
        }
        case CCL_DICT_TYPE_NULL:
            ccl_dictionary_tput(dic, key, NULL, CCL_DICT_TYPE_NULL);
            break;
        case CCL_DICT_TYPE_REAL: {
            double t = (double) (*(double *) dvalue);
            ccl_dictionary_tput(dic, key, &t, CCL_DICT_TYPE_REAL);
            break;
        }
        case CCL_DICT_TYPE_NUMBER: {
            int t = (int32_t) (*(int32_t *) dvalue);
            ccl_dictionary_tput(dic, key, CCL_NUMBER_TO_POINTER(t), CCL_DICT_TYPE_NUMBER);
            break;
        }
        /* error */
        case -1: {
          ccl_dictionary_tput(dic, key, NULL, CCL_DICT_TYPE_NULL);
          break;
        }
        }
    }

    return p;
}

/**
 * An object is an unordered set of name/value pairs. An object begins
 * with { (left brace) and ends with } (right brace). Each name is
 * followed by : (colon) and the name/value pairs are separated by ,
 * (comma).
 */
static const char *json_object(ccl_dictionary_t *dic, const char *parent, const char *str)
{
    const char *p = str;
    char string[MAX_JSON_KEY_STRING];

    // may not be needed
    (void) parent;

    string[0] = 0;

    while (*p) {
        /* skip white spaces */
        SKIP_WHITESPACE(p);

        /* json object starting bracket */
        if (*p == '{') {
            p++;
        }
        /* json object ending bracket */
        else if (*p == '}') {
            /* must be a closure of this json object */
            p++;
            break;
        }
        /* string of json object */
        else if (*p == '"') {
            p++;
            p = copy_or_clear_when_overflowed(string, p, 0, MAX_JSON_KEY_STRING, NULL, 0);
            if (*p) p++;
        }
        /* separator between string and value */
        else if (*p == ':') {
            p++;
            SKIP_WHITESPACE(p);
            p = json_value(dic, string, p);
        }
        /* delimiter */
        else if (*p == ',') {
            string[0] = 0;
            p++;
        }
        /* error */
        else {
            p++;
        }
    }

    return p;
}

ccl_dictionary_t *ccl_dictionary_from_json(const char *json)
{
    ccl_dictionary_t *dic;
    const char *p = json;

    /* null string */
    if (p == 0 || *p == 0) return NULL;

    SKIP_WHITESPACE(p);

    /* no brace to start */
    if (*p != '{') return NULL;

    dic = ccl_dictionary_create();

    json_object(dic, NULL, json);

    return dic;
}
