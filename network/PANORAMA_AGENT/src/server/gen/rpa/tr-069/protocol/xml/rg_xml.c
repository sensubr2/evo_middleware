/* LICENSE_CODE JUNGO */

#include "rg_xml.h"
#include "pan_common.h"
#include <util/attrib.h>
#include <misc_funcs.h>

struct xml_t_tag {
	char *name;
	char *value;
	attrib_t *attribs;
	struct xml_t_tag *next;
	struct xml_t_tag *son;
};

#define XML_DATETIME_FMT "%Y-%m-%dT%H:%M:%SZ"

static char ***lines_free(char ***l);
char ***lines_str_split(char ***l, char *str, const char *delim, int remove_empty);
static char *_strptime(const char *s, char  *format,  struct tm *tm1);
static time_t jmktime(struct tm *tm1, int local);
static char *change_tz(char *new_tz);
static int is_null_tm(const struct tm *tm1);
static time_t date_xml2time(const char *s);
static int str_buf_escape_xml(char *str_escaped, char *str);
static int str_buf_escape_conv(char *dest, char *str, lookup_t conv);

static num2str_t xml_conv[] = {
	{'"', "&quot;"},
	{'\'', "&apos;"},
	{'&', "&amp;"},
	{'<', "&lt;"},
	{'>', "&gt;"},
};
static lookup_t conv = {.table = xml_conv, .len = ARRAY_SIZE(xml_conv)};

/*--String Tokenizering---(from lines.c)--*/

static char ***lines_free(char ***l)
{
	char **line;

	if (!*l)
	return l;
	for (line = *l; *line; line++)
	PANOS_VFree(*line);
	PANOS_VFree(*l);
	*l = NULL;
	return l;
}

char ***lines_str_split(char ***l, char *str, const char *delim, int remove_empty)
{
	int n;
	char **line, *s;

	if (!str)
	{
		lines_free(l);
		*l = (char **)malloc_e(1 * sizeof(char *));
		*l[0] = NULL;
		return l;
	}

	/* count the number of lines */
	for (s = str, n=1; *s; s++)
	{
		if (strchr(delim, *s))
			n++;
	}

	/* allocate */
	lines_free(l);
	*l = (char **)malloc_e((n + 1) * sizeof(char *));

	/* and fill the lines in with data */
	for (line = *l, s = str; *s; line++)
	{
		char *end;
		for (end = s; *end && !strchr(delim, *end); end++);
		*line = NULL;
		str_ncpy(line, s, end-s);
		if (remove_empty && s==end)
		{
			str_free(line);
			line--;
		}
		s = end;
		/* skip delim */
		if (*s)
			s++;
	}
	*line = NULL;
	return l;
}

/*--Date parsing----(from date.c & date.h)---*/

static time_t date_xml2time(const char *s)
{
	struct tm tm1;

	MZERO(tm1);
	if (!_strptime(s, XML_DATETIME_FMT, &tm1))
	return -1;
	if (is_null_tm(&tm1))
		return -1;
	return jmktime(&tm1, 0);
}


static int is_null_tm(const struct tm *tm1)
{
	if (!tm1)
	return 1;
	return (!tm1->tm_year || tm1->tm_year == 100) &&
	(!tm1->tm_mon || tm1->tm_mon == -1) &&
	!tm1->tm_mday &&
	!tm1->tm_hour && !tm1->tm_min && !tm1->tm_sec;
}

/* strptime does not exist in old versions of Cygwin, so we implemented
 * our shorter version of it
 */
static char *_strptime(const char *s, char  *format,  struct tm *tm1)
{
	int mday = 0, year = 2071;
	int month = 0, hour = 0, minute = 0, second = 0;
	int is_long_year = 0;
	char *f, sf[256], *at_sf;
	void *args[10]={&year,&year,&year,&year,&year,&year,&year,&year,&year,&year}; /* NDS: default values in case char*s is in the wrong format */
	int argc = 0;

	MZERO(*tm1);
	/* convert %d-%b-%Y to %2u-%3s-%4u */
	for (f = format, at_sf = sf; *f; f++)
	{
	*at_sf++ = *f;
	if (*f!='%')
		continue;
	f++;
	switch (*f)
	{
	case 'd':
		*at_sf++ = '2';
		*at_sf++ = 'u';
		args[argc++] = &mday;
		break;
	case 'm':
		*at_sf++ = '2';
		*at_sf++ = 'u';
		args[argc++] = &month;
		break;
	case 'y':
		*at_sf++ = '2';
		*at_sf++ = 'u';
		args[argc++] = &year;
		break;
	case 'Y':
		*at_sf++ = '4';
		*at_sf++ = 'u';
		args[argc++] = &year;
		is_long_year = 1;
		break;
	case 'H':
		*at_sf++ = '2';
		*at_sf++ = 'u';
		args[argc++] = &hour;
		break;
	case 'M':
		*at_sf++ = '2';
		*at_sf++ = 'u';
		args[argc++] = &minute;
		break;
	case 'S':
		*at_sf++ = '2';
		*at_sf++ = 'u';
		args[argc++] = &second;
		break;
	default:
		rg_error(LEXIT, "Invalid date format %%%c", *f);
		goto Error;
		break;
	}
	}
	*at_sf = 0;
	if (3>sscanf(s, sf, args[0], args[1], args[2], args[3], args[4], args[5],
	args[6], args[7], args[8], args[9]))
	{
	goto Error;
	}
	tm1->tm_hour = hour;
	tm1->tm_min = minute;
	tm1->tm_sec = second;
	tm1->tm_mon = month-1;	
	tm1->tm_mday = mday;
	if (year < 70)
		year += 100;
	else
	{
	if (year>=1900)
		year -= 1900;
	if (year>=100+70)
		goto Error;
	}
	tm1->tm_year = year;

	/* Test for the special case of date zero */
	if (is_null_tm(tm1))
	MZERO(*tm1);
	return (char *) s;
Error:
	MZERO(*tm1);
	return NULL;
}

static time_t jmktime(struct tm *tm1, int local)
{
	time_t ret;
	char *tz = NULL;
	struct tm _tm = *tm1;

	if (!local)
		tz = change_tz("UTC");
	ret = mktime(&_tm);
	if (local && _tm.tm_isdst)
	{
	/* mktime not only calculates the time_t, but it also updates
	 * tm_isdst according to whether its summer or winter.
	 * if tm_isdst is changed, it also updates tm_hour.
	 * We do not want this, therefore we need to recalculate the date,
	 * while giving it the correct tm_isdst, according to that date
	 * in the year.
	 * tricky!!!
	 */
	memcpy(&_tm, tm1, sizeof(_tm));
	_tm.tm_isdst = 1;
	ret = mktime(&_tm);
	}
	if (!local)
		change_tz(tz);

	/* In case of an invalid date, mktime() normalizes the date (40-Oct-05 will
	 * be 9-Nov-05), so we copy back 'tm' */
	memcpy(tm1, &_tm, sizeof(_tm));
	return ret;
}
/* NULL is the default TZ, "" is UTC */
static char *change_tz(char *new_tz)
{
	char *old;
	static char tz[64];

	old = getenv("TZ");
	if (new_tz)
	{
	snprintf(tz, sizeof(tz), "TZ=%s", new_tz);
	putenv(tz);
	}
	else
	unsetenv("TZ");
	tzset();
#ifdef __SUNOS__
	/* SunOS hack: for some reason it want $TZ to be set
	 * AFTER calling tzset().
	 */
	if (new_tz)
		setenv("TZ", new_tz, 1);
	else
	unsetenv("TZ");
#endif
	return old;
}


/*--End of taken from date.c-------*/
/*--from str_escape.c--*/
static int str_buf_escape_xml(char *str_escaped, char *str)
{
	return str_buf_escape_conv(str_escaped, str, conv);
}
static int str_buf_escape_conv(char *dest, char *str, lookup_t convTable)
{
	char *s;
	int tlen = 0;

	for (s = str; *s; s++)
	{
		const char *tran = PAN_LOOKUP_Get(convTable, *s);
		int len = tran[0] ? strlen(tran) : 1;

		tlen += len;
		if (dest)
		{
			if (tran[0])
			{
				strcpy(dest, tran);
				dest += len;
			}
			else
			*dest++ = *s;
		}
	}
	return tlen;
}

/*--End of taken from str_escape.c-------*/




xml_t *xml_alloc(char *name)
{
	xml_t *t = zalloc_e(sizeof(xml_t));

	t->name = strdup_null(name);
	return t;
}

xml_t **xml_get_son(xml_t **xml)
{
	return (xml && *xml && (*xml)->son) ? &(*xml)->son : NULL;
}

xml_t **xml_get_next(xml_t **xml)
{
	return (xml && *xml && (*xml)->next) ? &(*xml)->next : NULL;
}

xml_t **xml_set_next(xml_t **xml, char *name)
{
	if (!xml || !*xml)
	return NULL;
	if (!(*xml)->next)
	(*xml)->next = xml_alloc(name);
	
	return &(*xml)->next;
}

void xml_attach(xml_t **xml, xml_t *new_son)
{
	if (!xml || !*xml)
	return;
	/* free previous son */
	while ((*xml)->son)
	xml_free(&(*xml)->son);

	(*xml)->son = new_son;
}

xml_t *xml_detach(xml_t **xml)
{
	xml_t *son = (*xml)->son;

	(*xml)->son = NULL;
	return son;
}

void xml_set_attrib(xml_t **xml, char *path, char *name, char *value)
{
	if (!name || !value)
	return;
	xml = xml_set(xml, path);
	if (!xml)
	return;
	attrib_set(&(*xml)->attribs, name, value);
}

static void xml_set_internal(xml_t **xml, char *path, const char *value)
{
	xml = xml_set(xml, path);
	if (!xml)
	return;
	str_cpy(&(*xml)->value, value);
}

void xml_set_str(xml_t **xml, char *path, const char *str)
{
	xml_set_internal(xml, path, str);
}

void xml_append_str(xml_t **xml, char *str)
{
	if (!xml || !*xml || !str)
	return;
	str_cat(&(*xml)->value, str);
}

void xml_set_int(xml_t **xml, char *path, int i)
{
	xml_set_internal(xml, path, str_itoa(i));
}

void xml_set_u32(xml_t **xml, char *path, u32 u)
{
	xml_set_internal(xml, path, str_u32toa(u));
}

void xml_set_bool(xml_t **xml, char *path, int b)
{
	xml_set_internal(xml, path, b ? "true" : "false");
}

void xml_set_datetime(xml_t **xml, char *path, time_t t)
{
	char buf[40];
	strftime(buf, sizeof(buf), XML_DATETIME_FMT, gmtime(&t));
	
	xml_set_internal(xml, path, buf);
}

void xml_set_base64(xml_t **xml, char *path, u8 *buf, int len)
{
	int strLen;
	char *str = NULL;
	
	strLen = base64_enc_sz(len)+1;
	str = zalloc_e(strLen);
	if (base64_enc((char *)buf, len, str, strLen)<0)
	rg_error(LERR, "Failed to encode len:%d strLen:%d", len, strLen);
	else
	xml_set_internal(xml, path, str);
	str_free(&str);
}

attrib_t **xml_get_attrib_p(xml_t **xml, char *path)
{
	xml = xml_get(xml, path);
	if (!xml)
	return NULL;
	return &(*xml)->attribs;
}

char *xml_get_attrib(xml_t **xml, char *path, char *name)
{
	return attrib_get(xml_get_attrib_p(xml, path), name);
}

/* Return xml node's value, NULL if does not exist */
static char *xml_get_value(xml_t **xml, char *path)
{
	xml = xml_get(xml, path);
	if (!xml)
	return NULL;
	return (*xml)->value;
}

char *xml_get_name(xml_t **xml)
{
	if (!xml || !*xml)
	return NULL;
	return (*xml)->name;
}

void xml_set_name(xml_t **xml, char *name)
{
	if (!xml || !*xml)
	return;
	str_cpy(&(*xml)->name, name);
}

char *xml_get_str(xml_t **xml, char *path)
{
	return xml_get_str_full(xml, path, NULL);
}

char *xml_get_str_full(xml_t **xml, char *path, int *err)
{
	char *val = xml_get_value(xml, path);

	if (!val)
	{
	if (err)
		*err = 1;
	return "";
	}

	return val;
}

int xml_get_int(xml_t **xml, char *path)
{
	return xml_get_int_full(xml, path, NULL);
}

int xml_get_int_full(xml_t **xml, char *path, int *err)
{
	char *val = xml_get_value(xml, path);
	char *endptr;
	int result;
	
	if (!val)
	{
	if (err)
		*err = 1;
	return 0;
	}
	result = strtol(val, &endptr, 10);

	/* Check that the whole string was parsed */
	if (err && *endptr != '\0')
	*err = 1;

	return result;
}

u32 xml_get_u32(xml_t **xml, char *path)
{
	return xml_get_u32_full(xml, path, NULL);
}

u32 xml_get_u32_full(xml_t **xml, char *path, int *err)
{
	char *val = xml_get_value(xml, path);
	char *endptr;
	u32 result;
	
	if (!val)
	{
	if (err)
		*err = 1;
	return 0;
	}
	result = strtoul(val, &endptr, 10);

	/* Check that the whole string was parsed */
	if (err && *endptr != '\0')
	*err = 1;

	return result;
}

int xml_get_bool(xml_t **xml, char *path)
{
	return xml_get_bool_full(xml, path, NULL);
}

int xml_get_bool_full(xml_t **xml, char *path, int *err)
{
	char *val = xml_get_value(xml, path);

	if (!val)	/* Field does not exit: treat as 'false' */
	return 0;

	if (!strcmp(val, "1") || !strcasecmp(val, "true"))
	return 1;
	if (!strcmp(val, "0") || !strcasecmp(val, "false"))
	return 0;

	if (err)
	*err = 1;
	return 0;
}

time_t xml_get_datetime(xml_t **xml, char *path)
{
	return xml_get_datetime_full(xml, path, NULL);
}

time_t xml_get_datetime_full(xml_t **xml, char *path, int *err)
{
	time_t curTime = date_xml2time(xml_get_value(xml, path));

	if (err && curTime < 0)
	*err = 1;

	return curTime;
}

u8 *xml_get_base64(xml_t **xml, char *path, int *len)
{
	return xml_get_base64_full(xml, path, len, NULL);
}

u8 *xml_get_base64_full(xml_t **xml, char *path, int *len, int *err)
{
	char *str = xml_get_value(xml, path);
	int slen = str_len(str);
	u8 *buf = NULL;

	if (!slen)
	goto Fail;
	buf = malloc_e(slen); /* actually should be len*6/8 +1 */

	*len = base64_dec(str, slen, (char *)buf, slen);
	if (*len < 0)
	goto Fail;
	return buf;
Fail:
	if (err)
	*err = 1;
	PANOS_VFree(buf);
	return NULL;
}

xml_t **xml_get(xml_t **xml, char *path)
{
	return xml_get_idx(xml, path, 0);
}

xml_t **xml_get_idx(xml_t **xml, char *path, int idx)
{
	char **el = NULL, **cur_el;

	if (str_isempty(path))
	return xml; /* XXX if idx != 0, need to go to nth brother */

	if (!xml || !*xml)
	return NULL;

	lines_str_split(&el, path, ".", 0);

	for (cur_el = el; *cur_el && *xml; cur_el++)
	{
	xml = &(*xml)->son;
	for (; *xml; xml = &(*xml)->next)
	{
		if (!strcmp((*xml)->name, *cur_el))
		{
		if (*(cur_el+1))
			break; /* not leaf */
		if (!idx--)
			break;
		}
	}
	}

	lines_free(&el);
	return (xml && *xml) ? xml : NULL;
}

/* XXX copied from set_set */
static xml_t **xml_set_or_add(xml_t **xml, char *path, int is_add)
{
	char **el = NULL, **cur_el;
	
	if (str_isempty(path))
	return xml;

	if (!xml || !*xml)
	return NULL;

	lines_str_split(&el, path, ".", 0);

	for (cur_el = el; *cur_el; cur_el++)
	{
	xml = &(*xml)->son;
	for (; *xml && strcmp((*xml)->name, *cur_el);
		xml = &(*xml)->next);

	if (!*xml)
		*xml = xml_alloc(*cur_el);
	else if (!*(cur_el+1) && is_add)
	{
		for (; *xml; xml = &(*xml)->next);
		*xml = xml_alloc(*cur_el);
	}
	}

	lines_free(&el);
	return xml;
}

xml_t **xml_set(xml_t **xml, char *path)
{
	return xml_set_or_add(xml, path, 0);
}

xml_t **xml_add(xml_t **xml, char *path)
{
	return xml_set_or_add(xml, path, 1);
}

static void xml_node_free(xml_t *p)
{
	PANOS_VFree(p->name);
	PANOS_VFree(p->value);
	attrib_free(&p->attribs);
	PANOS_VFree(p);
}

void xml_free(xml_t **xml)
{
	xml_t *tmp;
	
	if (!xml || !*xml)
	return;
	while ((*xml)->son)
	xml_free(&(*xml)->son);

	tmp = *xml;
	*xml = (*xml)->next;
	xml_node_free(tmp);
}

static void prefix_remove(char *buf, char *pfx)
{
	int pfx_len = strlen(pfx);
	
	if (!strncmp(buf, pfx, pfx_len))
	{
		int len = strlen(buf + pfx_len)+1;
		void * tmp = malloc_e(len+1);
		memcpy(tmp, buf + pfx_len, len);
		memcpy(buf+pfx_len, tmp, len);
		PANOS_VFree(tmp);
	}
}

void xml_remove_namespace(xml_t **xml, char *ns)
{
	xml_t *p;

	if (!xml)
	return;

	for (p = *xml; p; p = p->next)
	{
	prefix_remove(p->name, ns);
	xml_remove_namespace(&p->son, ns);
	}
}

/* Serialization code
 * Serialization is optimized to avoid multiple memory allocations. All
 * functions receive a char *str argument, which points to a caller-allocated
 * buffer to be written. It may be NULL, in which case no serialization is done.
 * In any case, the functions return the number of characters needed for
 * serialization (not including the terminating NULL). This allows the out-most
 * function to calculate the needed buffer length, allocate memory and then fill
 * the buffer. All this requires a single memory allocation.
 */
#define INC(f) do { \
	int tmp = (f); \
	len += tmp; \
	if (str) \
	str += tmp; \
} while (0)

static int xml_printf(char *str, char *format, ...)
{
	int len;
	char dummy;
	va_list ap;

	va_start(ap, format);
	if (str)
	len = vsprintf(str, format, ap);
	else
	len = vsnprintf(&dummy, 1, format, ap);
	va_end(ap);
	return len;
}

static int xml_p_spaces(char *str, int i)
{
	int len = 0;

	for (; i; i--)
	INC(xml_printf(str, "  " "  ")); /* 4 spaces (not in a row to prevent replacing with a tab) */
	return len;
}

static int xml_p_tag_open(char *str, xml_t *xml, int i, int is_empty)
{
	attrib_t *a;
	int len = 0;

	INC(xml_p_spaces(str, i));
	INC(xml_printf(str, "<%s", xml->name));
	for (a = xml->attribs; a; a = a->next)
	{
	INC(xml_printf(str, " %s=\"", a->attrib));
	INC(str_buf_escape_xml(str, a->value));
	INC(xml_printf(str, "\""));
	}

	INC(xml_printf(str, is_empty ? "/>\n" : ">"));

	return len;
}

static int xml_p_tag_close(char *str, xml_t *xml, int i)
{
	int len = 0;

	INC(xml_p_spaces(str, i));
	INC(xml_printf(str, "</%s>\n", xml->name));
	return len;
}

static int xml2str_recur(char *str, xml_t *xml, int i)
{
	int len = 0;

	for (; xml; xml = xml->next)
	{
	if (str_isempty(xml->value) && !xml->son)
	{
		INC(xml_p_tag_open(str, xml, i, 1));
		continue;
	}

	INC(xml_p_tag_open(str, xml, i, 0));
	if (xml->value)
		INC(str_buf_escape_xml(str, xml->value));
	if (xml->son)
		INC(xml_printf(str, "\n"));
	INC(xml2str_recur(str, xml->son, i + 1));
	INC(xml_p_tag_close(str, xml, xml->son ? i : 0));
	}
	return len;
}

char *xml_serialize_with_decl(xml_t **xml, const char *xml_decl, char* buf, size_t len)
{
	int xml_decl_len = 0;
	int xlen = xml2str_recur(NULL, *xml, 0);
	char *out = buf;
	if ( xml_decl )
	{
		xml_decl_len += strlen(xml_decl);
		xlen += xml_decl_len;
	}
	if(NULL == out)
	{
	    out = zalloc_e(xlen+1);
	    len = xlen+1;
	}
	if((NULL != out) && (len >= (xlen + 1)))
	{
	    if ( xml_decl )
	    {
		strncpy(out,xml_decl, xml_decl_len);		
	    }
	    
	    xml2str_recur(out+xml_decl_len, *xml, 0);	    
	}
	else
	{
	    out = NULL;
	}

	return out;
}

