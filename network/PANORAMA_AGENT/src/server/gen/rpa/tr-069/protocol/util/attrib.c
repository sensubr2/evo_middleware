/* LICENSE_CODE JUNGO */
/* SYNC: rg/pkg/util/attrib.c <-> project/tools/util/attrib.c */

#define OS_INCLUDE_STD
#define OS_INCLUDE_STRING
#define OS_INCLUDE_TYPES
#include <os_includes.h>

#include <util/alloc.h>
#include <util/str.h>
#include <util/attrib.h>

attrib_t **attrib_addset_len(attrib_t **attrib, char *name, char *value,
	int value_len)
{
	attrib_t a;

	MZERO(a);
	a.attrib = name;
	a.value = value;
	a.value_len = value_len;
	return attrib_add(attrib, &a);
}

attrib_t **attrib_addset(attrib_t **attrib, char *name, char *value)
{
	return attrib_addset_len(attrib, name, value, -1);
}

attrib_t **attrib_add(attrib_t **attrib, attrib_t *add)
{
	attrib_t **a;
	int real_len = add->value_len==-1 ? str_len(add->value) : add->value_len;

	for (a = attrib; *a; a = &(*a)->next);
	*a = zalloc_e(sizeof(**a));
	(*a)->attrib = PANOS_StrDup(add->attrib);
	(*a)->value = malloc_e(real_len+1);
	memcpy((*a)->value, add->value, real_len);
	(*a)->value[real_len] = 0; /* allow reference as a string */
	(*a)->value_len = add->value_len;
	(*a)->filename = add->filename;
	(*a)->lineno = add->lineno;
	return attrib;
}

attrib_t **attrib_cat_byname(attrib_t **attrib,
	attrib_t *src, ... /* char *name */)
{
	char *an;
	va_list ap;

	for (; src; src = src->next)
	{
	va_start(ap, src);
	for (; (an = va_arg(ap, char *));)
	{
		if (!strcasecmp(src->attrib, an))
		attrib = attrib_add(attrib, src);
	}
	va_end(ap);
	}
	return attrib;
}

attrib_t **attrib_cpy(attrib_t **attrib, attrib_t *src)
{
	attrib_free(attrib);
	return attrib_cat(attrib, src);
}

attrib_t **attrib_merge(attrib_t **attrib, attrib_t **add)
{
	attrib_t **a;

	for (a = attrib; *a; a=&(*a)->next);
	*a = *add;
	*add = NULL;
	return attrib;
}

attrib_t **attrib_cat(attrib_t **attrib, attrib_t *add)
{
	attrib_t **a;

	for (a = attrib; *a; a = &(*a)->next);
	for (; add; add=add->next, a=&(*a)->next)
	attrib_add(a, add);
	return attrib;
}

static void attrib_free_single(attrib_t *attrib)
{
	if (!attrib)
	return;

	PANOS_VFree(attrib->attrib);
	PANOS_VFree(attrib->value);
	PANOS_VFree(attrib);
}

void attrib_free(attrib_t **attrib)
{
	while (*attrib)
	{
	attrib_t *temp = *attrib;

	*attrib = (*attrib)->next;
	attrib_free_single(temp);
	}
}

attrib_t **attrib_get_p(attrib_t **attrib, char *name)
{
	for (; *attrib && strcasecmp((*attrib)->attrib, name);
	attrib = &(*attrib)->next);
	return attrib;
}

char **attrib_get_val_p(attrib_t **attrib, char *name)
{
	attrib_t **a = attrib_get_p(attrib, name);

	if (!*a)
		attrib_addset(a, name, "");
	return &(*a)->value;
}

int attrib_exist(attrib_t **a, char *name)
{
	return *attrib_get_p(a, name) != NULL;
}

char *attrib_get(attrib_t **attrib, char *name)
{
	attrib = attrib_get_p(attrib, name);
	return *attrib ? (*attrib)->value : "";
}

char *attrib_get_default(attrib_t **attrib, char *name, char *def)
{
	attrib = attrib_get_p(attrib, name);
	return *attrib ? (*attrib)->value : def;
}

int attrib_get_int(attrib_t **attrib, char *name)
{
	return atoi(attrib_get(attrib, name));
}

char *attrib_get_null(attrib_t **attrib, char *name)
{
	attrib = attrib_get_p(attrib, name);
	return *attrib ? (*attrib)->value : NULL;
}

char *attrib_get_len_null(attrib_t **attrib, char *name, int *value_len)
{
	attrib = attrib_get_p(attrib, name);
	*value_len = *attrib ? (*attrib)->value_len : 0;
	return *attrib ? (*attrib)->value : NULL;
}

attrib_t **attrib_get_p_after(attrib_t **attrib, char *name)
{
	attrib_t **last = attrib;

	for (; *attrib; attrib = &(*attrib)->next)
	{
	if (!strcasecmp((*attrib)->attrib, name))
		last = &(*attrib)->next;
	}
	return last;
}

attrib_t **attrib_get_p_last(attrib_t **attrib, char *name)
{
	attrib_t **last = NULL;

	for (; *(attrib = attrib_get_p(attrib, name)); attrib = &(*attrib)->next)
	last = attrib;
	return last;
}

attrib_t **attrib_get_p_end(attrib_t **attrib)
{
	for (; *attrib; attrib = &(*attrib)->next);
	return attrib;
}

char *attrib_get_last(attrib_t **attrib, char *name)
{
	attrib = attrib_get_p_last(attrib, name);
	return attrib ? (*attrib)->value : "";
}

attrib_t **attrib_del(attrib_t **attrib, char *name)
{
	attrib_t **pa = attrib;

	while (*(pa = attrib_get_p(pa, name)))
	{
	attrib_t *tmp = (*pa)->next;
	attrib_free_single(*pa);
	*pa = tmp;
	}
	return attrib;
}

attrib_t **attrib_set(attrib_t **attrib, char *name, char *value)
{
	return attrib_set_len(attrib, name, value, -1);
}

attrib_t **attrib_set_int(attrib_t **attrib, char *name, int value)
{
	return attrib_set_len(attrib, name, str_itoa(value), -1);
}

attrib_t **attrib_set_len(attrib_t **attrib, char *name, char *value,
	int value_len)
{
	attrib_t **pa;

	if (!value)
	return attrib_del(attrib, name);

	pa = attrib_get_p(attrib, name);
	if (!*pa)
	attrib = attrib_addset_len(attrib, name, value, value_len);
	else
	{
	int real_len = value_len==-1 ? str_len(value) : value_len;
	char *tmp = malloc_e(real_len+1);

	memcpy(tmp, value, real_len);
	tmp[real_len] = 0; /* allow reference as a string */
	PANOS_VFree((*pa)->value);
	(*pa)->value = tmp;
	(*pa)->value_len = value_len;
	}
	return attrib;
}

attrib_t **attrib_set_vprintf(attrib_t **attrib, char *name, char *fmt,
	va_list ap)
{
	attrib_t **a;
	char *s = NULL;

	str_vprintf(&s, fmt, ap);
	a = attrib_set(attrib, name, s);
	str_free(&s);
	return a;
}

attrib_t **attrib_set_printf(attrib_t **attrib, char *name, char *fmt, ...)
{
	va_list ap;
	attrib_t **a;

	va_start(ap, fmt);
	a = attrib_set_vprintf(attrib, name, fmt, ap);
	va_end(ap);
	return a;
}

attrib_t **attrib_set_multi_ap(attrib_t **attrib, va_list ap)
{
	char *name = NULL;

	while ((name = va_arg(ap, char *)))
	ASF(name, va_arg(ap, char *));
	return attrib;
}

attrib_t **attrib_set_multi(attrib_t **attrib, ...)
{
	va_list ap;

	va_start(ap, attrib);
	attrib_set_multi_ap(attrib, ap);
	va_end(ap);

	return attrib;
}

attrib_t **attrib_setcpy_byname_ap(attrib_t **attrib, attrib_t *src,
	 char *name, va_list ap)
{
	for (; name; name = va_arg(ap, char *))
	{
	int value_len;
	char *val = attrib_get_len_null(&src, name, &value_len);

	if (val && value_len)
		ASFL(name, val, value_len);
	}
	return attrib;
}

attrib_t **attrib_del_byname_ap(attrib_t **attrib, char *name, va_list ap)
{
	for (; name; name = va_arg(ap, char *))
	attrib_del(attrib, name);
	return attrib;
}

attrib_t **attrib_setcpy_byname(attrib_t **attrib, attrib_t *src,
	char *name, ... /* char *name1, char *name2, NULL */)
{
	va_list ap;

	va_start(ap, name);
	attrib = attrib_setcpy_byname_ap(attrib, src, name, ap);
	va_end(ap);
	return attrib;
}

attrib_t **attrib_setcpy(attrib_t **attrib, attrib_t *src)
{
	for (; src; src = src->next)
	ASFL(src->attrib, src->value, src->value_len);
	return attrib;
}

attrib_t **attrib_del_byname(attrib_t **attrib, char *name,
	... /* char *name1, char *name2, NULL */)
{
	va_list ap;

	va_start(ap, name);
	attrib = attrib_del_byname_ap(attrib, name, ap);
	va_end(ap);
	return attrib;
}

