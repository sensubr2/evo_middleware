/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#include <jos.h>

#define IS_NUM(x)       IS_VALID((x), '0', '9')
#define IS_HEX_UPPER(x) IS_VALID((x), 'A', 'F')
#define IS_HEX_LOWER(x) IS_VALID((x), 'a', 'f')
#define IS_WHITE(x)     ((x) == ' ' || (x) == '\t' || (x) == '\n')
#define IS_VALID(x, start, end) ((x) >= (start) && (x) <= (end))

#define IS_STR_OPEN(x)  ((x) == '[')
#define IS_STR_CLOSE(x) ((x) == ']')
#define IS_PARAM_SEP(x) ((x) == '=')
#define IS_END(x)       ((x) == '\0')

#define IS_SPECIAL(x)   (IS_STR_CLOSE(x) || IS_STR_OPEN(x) || \
    IS_PARAM_SEP(x) || IS_END(x))

#define IS_WORD_STR(x)  (!IS_SPECIAL(x) && !IS_WHITE(x))
#define IS_SENTENCE_STR(x)      \
    (!IS_END(x) && !IS_STR_OPEN(x) && !IS_STR_CLOSE(x))

/* Skip all white space */
int32_t skip_white(char *str, int32_t i)
{
    while (IS_WHITE(str[i]))
        i++;

    return i;
}

result_t match_composite_string(char *str, int32_t *i, int32_t *start, int32_t *end);

result_t match_sentence(char *str, int32_t *i, int32_t *start, int32_t *end)
{
    result_t rc;
    int32_t temp;

    DBG_X(DTEST_PARAM, ("Sentance %ld [%s]\n", *i, str));
    *start = *i;
   
    /* Find all chars that are not "special" */
    while (str[*i])
    {
        /* Normal char ? Just skip on */
        if (IS_SENTENCE_STR(str[*i]))
            (*i)++;

        /* Composite string ? Parse it */
        else if (IS_STR_OPEN(str[*i]))
        {
            rc = match_composite_string(str, i, &temp, &temp); 
            if (rc)
                return rc;
        }
        /* Something else ? Finish out */
        else
            break;
    }

    DBG_X(DTEST_PARAM, ("Sentance done [%ld:%ld]\n", *start, *i));

    *end = *i;
    return UWE_OK;
}

result_t match_composite_string(char *str, int32_t *i, int32_t *start, int32_t *end)
{
    result_t rc;
    int32_t temp;
    
    DBG_X(DTEST_PARAM, ("Composite %ld [%s]\n", *i, str));

    /* Match opening string braket */
    if (!IS_STR_OPEN(str[*i]))
    {
        DBG_W(DTEST_PARAM, ("Match error, expected opening string braket at %ld\n",
            *i));
        return UWE_INVAL;
    }

    /* Advance pointer and set start */
    (*i)++;
    *start = *i;

    /* Find embedded sentance */
    rc = match_sentence(str, i, &temp, &temp);
    if (rc)
        return rc;

    /* Match closing braket */
    if (!IS_STR_CLOSE(str[*i]))
    {
        DBG_W(DTEST_PARAM, ("Match error, expected closing string braket at %ld\n",
            *i));
        return UWE_INVAL;
    }

    /* Set end and advance pointer beyond the braket */
    *end = *i;
    (*i)++;

    DBG_X(DTEST_PARAM, ("Composite done [%ld:%ld]\n", *start, *end));
    return UWE_OK;
}

result_t match_word(char *str, int32_t *i, int32_t *start, int32_t *end)
{
    *start = *i;

    while (IS_WORD_STR(str[*i]))
        (*i)++;

    if (*start == *i)
    {
        DBG_W(DTEST_PARAM, ("Match error, expected to find string at %ld\n", *i));
        return UWE_INVAL;
    }

    *end = *i;
    return UWE_OK;
}

/* Find a single string */
result_t match_string(char *str, int32_t *i, int32_t *start, int32_t *end)
{
    result_t rc;
    
    *i = skip_white(str, *i);
   
    if (IS_STR_OPEN(str[*i]))
        rc = match_composite_string(str, i, start, end);
    else
        rc = match_word(str, i, start, end);

    if (rc)
        return rc;
 
    DBG_X(DTEST_PARAM, ("Found word [%s] size %ld [%ld:%ld]\n",
        str + *start, *end - *start, *start, *end));

    return UWE_OK;
}

result_t match_equal(char *str, int32_t *i)
{
    /* Skip till the '=' */
    *i = skip_white(str, *i);

    /* We expect a '=' mark now */
    if (str[*i] != '=')
    {
        DBG_W(DTEST_PARAM, ("Match error, expected to find separator at %ld\n", *i));
        return UWE_INVAL;
    }
    
    /* We got '=', all is good */
    (*i)++;
    return UWE_OK;
}

result_t param_get_val(char *params, char *name, char *ret, int32_t max_chars)
{
    result_t rc;
    int32_t start, end;
    int32_t i = 0;
    int32_t found = 0;
    
    DBG_V(DTEST_PARAM, ("Get val [%s] from [%s]\n", name, params));

    if (!params || !name || !ret)
        return UWE_INVAL;

    /* In case we get empty param list */
    i = skip_white(params, i);

    for (i = 0; params[i];)
    {
        /* Find the KEY */
        rc = match_string(params, &i, &start, &end);
        if (rc)
            return rc;

        /* Is it what we want ? */
        if (j_strncmp(params + start, name, end - start) == 0)
            found = 1;

        /* Find the '=' mark */
        rc = match_equal(params, &i);
        if (rc)
            return rc;

        /* Find the Value */
        rc = match_string(params, &i, &start, &end);
        if (rc)
            return rc;

        /* If the value is for a key we need, return it */
        if (found)
        {
            os_strncpy(ret, params + start, MIN(end - start, max_chars));
            ret[MIN(end - start, max_chars)] = 0;

            DBG_V(DTEST_PARAM, ("[%s] = [%s]\n", name, ret));
            return UWE_OK;
        }

        /* Advance the pointer so we catch the terminating NULL */
        i = skip_white(params, i);
    }
    return UWE_NOENT;
}

result_t param_get_uint(char *str, int32_t *val)
{
    int32_t i;
    *val = 0;
    
    for (i = 0; str[i]; i++)
    {
        if (IS_NUM(str[i]))
            *val = *val * 10 + str[i] - '0';
        else
            return UWE_INVAL;
    }
    return UWE_OK;
}

result_t param_get_hex(char *str, int32_t *val)
{
    int32_t i;
    *val = 0;
    
    for (i = 0; str[i]; i++)
    {
        if (IS_NUM(str[i]))
            *val = *val * 16 + str[i] - '0';
        else if (IS_HEX_UPPER(str[i]))
            *val = *val * 16 + (str[i] - 'A' + 10);
        else if (IS_HEX_LOWER(str[i]))
            *val = *val * 16 + (str[i] - 'a' + 10);
        else
            return UWE_INVAL;
    }
    return UWE_OK;
}

result_t param_get_int(char *str, int32_t *val)
{
    int32_t sign = 1;
    result_t rc;

    DBG_X(DTEST_PARAM, ("Get int [%s]\n", str));

    if (!str || !val) 
        return UWE_INVAL;

    /* Check if negative */
    if (str[0] == '-')
    {
        sign = -1;
        str++;
    }

    if (!str[0])
        return UWE_INVAL;

    if (str[0] == '0' && str[1] == 'x')
        rc = param_get_hex(str + 2, val);
    else
        rc = param_get_uint(str, val);

    *val *= sign;

    return rc;
}
            
