/* LICENSE_CODE JUNGO */

#include "xml_parse.h"
#include "expat.h"
#include <misc_funcs.h>
#include "alloc.h"
#include "pan_common.h"

typedef struct xml_stack_t_tag{
	struct xml_stack_t_tag *parent;
	xml_t **xml;
} xml_stack_t;

struct xml_parse_t_tag {
	xml_t **xml;
	xml_parse_flags_t flags;
	xml_stack_t *stack;
	XML_Parser parser;
};

static void xml_stack_pop(xml_stack_t **stack)
{
	xml_stack_t *tmp = *stack;

	/* expat prevents undeflow, so we need not handle it here */
	*stack = tmp->parent;
	PANOS_VFree(tmp);
}

static xml_t **xml_stack_top(xml_stack_t **stack)
{
	return (*stack)->xml;
}

static void xml_stack_push(xml_stack_t **stack, xml_t **xml)
{
	xml_stack_t *new = zalloc_e(sizeof(xml_stack_t));

	new->parent = *stack;
	new->xml = xml;
	*stack = new;
}

static char *strip_tag(xml_parse_t *t, char *tag)
{
	char *stripped;

	if (t->flags & XML_PARSE_STRIP_NAME_SPACES &&
	(stripped = strrchr(tag, ':')))
	{
	return stripped+1;
	}
	return tag;
}

static void element_start_cb(void *o, const char *name, const char **attr)
{
	xml_parse_t *t = o;
	xml_t **tos = xml_stack_top(&t->stack);
	xml_t **item;
	char **p, *s = strip_tag(t, (char *)name);

	if (*tos)
	item = xml_add(tos, s);
	else
	{
	*tos = xml_alloc(s);
	item = tos;
	}

	for (p = (char **)attr; *p; p += 2)
	xml_set_attrib(item, "", strip_tag(t, p[0]), p[1]);

	xml_stack_push(&t->stack, item);
}

static void element_end_cb(void *o, const char *name)
{
	xml_parse_t *t = o;

	xml_stack_pop(&t->stack);
}

static int is_ws(char *p)
{
	for (; *p; p++)
	{
	if (*p != ' ' && *p != '\n')
		return 0;
	}
	return 1;
}

static void char_handler_cb(void *o, const char *buf, int len)
{
	xml_parse_t *t = o;
	xml_t **tos = xml_stack_top(&t->stack);
	char *p = zalloc_e(len+1);

	strncpyz(p, (char *)buf, len);
	/* XXX we strip leading ws (which were probably added in
	 * XML serialize for readability) */
	if (!xml_get_str(tos, "") && is_ws(p))
	{
	PANOS_VFree(p);
	return;
	}

	xml_append_str(tos, p);
	PANOS_VFree(p);
}

xml_parse_t *xml_parse_open(xml_t **xml, xml_parse_flags_t flags)
{
	xml_parse_t *t = zalloc_e(sizeof(xml_parse_t));
	static XML_Memory_Handling_Suite memFuncs = {
	.malloc_fcn = PANOS_AllocFuncPosix,
	.realloc_fcn = PANOS_ReallocFuncPosix,
	.free_fcn = PANOS_FreeFuncPosix
	};

	t->xml = xml;
	t->flags = flags;
	t->parser = XML_ParserCreate_MM(NULL /* encoding */, &memFuncs, NULL /* NS seperator */);
	XML_SetElementHandler(t->parser, element_start_cb, element_end_cb);
	XML_SetCharacterDataHandler(t->parser, char_handler_cb);
	XML_SetUserData(t->parser, t);
	xml_stack_push(&t->stack, t->xml);
	return t;
}

int xml_parse_buf(xml_parse_t *t, char *buf, int len)
{
	if (!XML_Parse(t->parser, buf, len, !len))
	{
	return rg_error(LERR, "XML parse failed line:%d %s",
		XML_GetCurrentLineNumber(t->parser),
		XML_ErrorString(XML_GetErrorCode(t->parser)));
	}
	return 0;
}

void xml_parse_close(xml_parse_t *t)
{
	while (t->stack)
	xml_stack_pop(&t->stack);

	XML_ParserFree(t->parser);
	PANOS_VFree(t);
}

xml_t *xml_parse_string(char *str, int len, xml_parse_flags_t flags)
{
	xml_parse_t *parser;
	xml_t *doc = NULL;

	if (!(parser = xml_parse_open(&doc, flags)))
	return NULL;

	if (xml_parse_buf(parser, str, len) || xml_parse_buf(parser, NULL, 0))
	xml_free(&doc);

	xml_parse_close(parser);

	return doc;
}
