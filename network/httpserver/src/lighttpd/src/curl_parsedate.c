/***************************************************************************
 *                                  _   _ ____  _
 *  Project                     ___| | | |  _ \| |
 *                             / __| | | | |_) | |
 *                            | (__| |_| |  _ <| |___
 *                             \___|\___/|_| \_\_____|
 *
 * Copyright (C) 1998 - 2010, Daniel Stenberg, <daniel@haxx.se>, et al.
 *
 * This software is licensed as described in the file COPYING, which
 * you should have received as part of this distribution. The terms
 * are also available at http://curl.haxx.se/docs/copyright.html.
 *
 * You may opt to use, copy, modify, merge, publish, distribute and/or sell
 * copies of the Software, and permit persons to whom the Software is
 * furnished to do so, under the terms of the COPYING file.
 *
 * This software is distributed on an "AS IS" basis, WITHOUT WARRANTY OF ANY
 * KIND, either express or implied.
 *
 ***************************************************************************/
/*
  A brief summary of the date string formats this parser groks:

  RFC 2616 3.3.1

  Sun, 06 Nov 1994 08:49:37 GMT  ; RFC 822, updated by RFC 1123
  Sunday, 06-Nov-94 08:49:37 GMT ; RFC 850, obsoleted by RFC 1036
  Sun Nov  6 08:49:37 1994       ; ANSI C's asctime() format

  we support dates without week day name:

  06 Nov 1994 08:49:37 GMT
  06-Nov-94 08:49:37 GMT
  Nov  6 08:49:37 1994

  without the time zone:

  06 Nov 1994 08:49:37
  06-Nov-94 08:49:37

  weird order:

  1994 Nov 6 08:49:37  (GNU date fails)
  GMT 08:49:37 06-Nov-94 Sunday
  94 6 Nov 08:49:37    (GNU date fails)

  time left out:

  1994 Nov 6
  06-Nov-94
  Sun Nov 6 94

  unusual separators:

  1994.Nov.6
  Sun/Nov/6/94/GMT

  commonly used time zone names:

  Sun, 06 Nov 1994 08:49:37 CET
  06 Nov 1994 08:49:37 EST

  time zones specified using RFC822 style:

  Sun, 12 Sep 2004 15:05:58 -0700
  Sat, 11 Sep 2004 21:32:11 +0200

  compact numerical date strings:

  20040912 15:05:58 -0700
  20040911 +0200

 */

/*
Copyright (c) NDS Limited 2010

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
 */

#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include <stdbool.h>
#include <stdlib.h>

#ifdef HAVE_STDLIB_H
#include <stdlib.h> /* for strtol() */
#endif

#include <systemtime.h>

#include "curl_parsedate.h"

const char * const Lighttpd_Curl_wkday[] =
{"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};
static const char * const weekday[] =
{ "Monday", "Tuesday", "Wednesday", "Thursday",
        "Friday", "Saturday", "Sunday" };
const char * const Lighttpd_Curl_month[]=
{ "Jan", "Feb", "Mar", "Apr", "May", "Jun",
        "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };

struct tzinfo {
        char name[5];
        int offset; /* +/- in minutes */
};

/* Here's a bunch of frequently used time zone names. These were supported
   by the old getdate parser. */
#define tDAYZONE -60       /* offset for daylight savings time */
static const struct tzinfo tz[]= {
        {"GMT", 0},              /* Greenwich Mean */
        {"UTC", 0},              /* Universal (Coordinated) */
        {"WET", 0},              /* Western European */
        {"BST", 0 tDAYZONE},     /* British Summer */
        {"WAT", 60},             /* West Africa */
        {"AST", 240},            /* Atlantic Standard */
        {"ADT", 240 tDAYZONE},   /* Atlantic Daylight */
        {"EST", 300},            /* Eastern Standard */
        {"EDT", 300 tDAYZONE},   /* Eastern Daylight */
        {"CST", 360},            /* Central Standard */
        {"CDT", 360 tDAYZONE},   /* Central Daylight */
        {"MST", 420},            /* Mountain Standard */
        {"MDT", 420 tDAYZONE},   /* Mountain Daylight */
        {"PST", 480},            /* Pacific Standard */
        {"PDT", 480 tDAYZONE},   /* Pacific Daylight */
        {"YST", 540},            /* Yukon Standard */
        {"YDT", 540 tDAYZONE},   /* Yukon Daylight */
        {"HST", 600},            /* Hawaii Standard */
        {"HDT", 600 tDAYZONE},   /* Hawaii Daylight */
        {"CAT", 600},            /* Central Alaska */
        {"AHST", 600},           /* Alaska-Hawaii Standard */
        {"NT",  660},            /* Nome */
        {"IDLW", 720},           /* International Date Line West */
        {"CET", -60},            /* Central European */
        {"MET", -60},            /* Middle European */
        {"MEWT", -60},           /* Middle European Winter */
        {"MEST", -60 tDAYZONE},  /* Middle European Summer */
        {"CEST", -60 tDAYZONE},  /* Central European Summer */
        {"MESZ", -60 tDAYZONE},  /* Middle European Summer */
        {"FWT", -60},            /* French Winter */
        {"FST", -60 tDAYZONE},   /* French Summer */
        {"EET", -120},           /* Eastern Europe, USSR Zone 1 */
        {"WAST", -420},          /* West Australian Standard */
        {"WADT", -420 tDAYZONE}, /* West Australian Daylight */
        {"CCT", -480},           /* China Coast, USSR Zone 7 */
        {"JST", -540},           /* Japan Standard, USSR Zone 8 */
        {"EAST", -600},          /* Eastern Australian Standard */
        {"EADT", -600 tDAYZONE}, /* Eastern Australian Daylight */
        {"GST", -600},           /* Guam Standard, USSR Zone 9 */
        {"NZT", -720},           /* New Zealand */
        {"NZST", -720},          /* New Zealand Standard */
        {"NZDT", -720 tDAYZONE}, /* New Zealand Daylight */
        {"IDLE", -720},          /* International Date Line East */
        /* Next up: Military timezone names. RFC822 allowed these, but (as noted in
     RFC 1123) had their signs wrong. Here we use the correct signs to match
     actual military usage.
         */
        {"A",  +1 * 60},         /* Alpha */
        {"B",  +2 * 60},         /* Bravo */
        {"C",  +3 * 60},         /* Charlie */
        {"D",  +4 * 60},         /* Delta */
        {"E",  +5 * 60},         /* Echo */
        {"F",  +6 * 60},         /* Foxtrot */
        {"G",  +7 * 60},         /* Golf */
        {"H",  +8 * 60},         /* Hotel */
        {"I",  +9 * 60},         /* India */
        /* "J", Juliet is not used as a timezone, to indicate the observer's local time */
        {"K", +10 * 60},         /* Kilo */
        {"L", +11 * 60},         /* Lima */
        {"M", +12 * 60},         /* Mike */
        {"N",  -1 * 60},         /* November */
        {"O",  -2 * 60},         /* Oscar */
        {"P",  -3 * 60},         /* Papa */
        {"Q",  -4 * 60},         /* Quebec */
        {"R",  -5 * 60},         /* Romeo */
        {"S",  -6 * 60},         /* Sierra */
        {"T",  -7 * 60},         /* Tango */
        {"U",  -8 * 60},         /* Uniform */
        {"V",  -9 * 60},         /* Victor */
        {"W", -10 * 60},         /* Whiskey */
        {"X", -11 * 60},         /* X-ray */
        {"Y", -12 * 60},         /* Yankee */
        {"Z", 0},                /* Zulu, zero meridian, a.k.a. UTC */
};


/*
 * Uppercase macro versions of ANSI/ISO is*() functions/macros which
 * avoid negative number inputs with argument byte codes > 127.
 */

#define ISDIGIT(x)  (isdigit((int)  ((unsigned char)x)))
#define ISALNUM(x)  (isalnum((int)  ((unsigned char)x)))
#define ISALPHA(x)  (isalpha((int)  ((unsigned char)x)))

static char Curl_raw_toupper(char in);
static int Curl_raw_equal(const char *first, const char *second);


/* returns:
   -1 no day
   0 monday - 6 sunday
 */

static int checkday(const char *check, size_t len)
{
    int i;
    const char * const *what;
    bool found= false;
    if(len > 3)
        what = &weekday[0];
    else
        what = &Lighttpd_Curl_wkday[0];
    for(i=0; i<7; i++) {
        if(Curl_raw_equal(check, what[0])) {
            found=true;
            break;
        }
        what++;
    }
    return found?i:-1;
}

static int checkmonth(const char *check)
{
    int i;
    const char * const *what;
    bool found= false;

    what = &Lighttpd_Curl_month[0];
    for(i=0; i<12; i++) {
        if(Curl_raw_equal(check, what[0])) {
            found=true;
            break;
        }
        what++;
    }
    return found?i:-1; /* return the offset or -1, no real offset is -1 */
}

/* return the time zone offset between GMT and the input one, in number
   of seconds or -1 if the timezone wasn't found/legal */

static int checktz(const char *check)
{
    unsigned int i;
    const struct tzinfo *what;
    bool found= false;

    what = tz;
    for(i=0; i< sizeof(tz)/sizeof(tz[0]); i++) {
        if(Curl_raw_equal(check, what->name)) {
            found=true;
            break;
        }
        what++;
    }
    return found?what->offset*60:-1;
}

static void skip(const char **date)
{
    /* skip everything that aren't letters or digits */
    while(**date && !ISALNUM(**date))
        (*date)++;
}

enum assume {
        DATE_MDAY,
        DATE_YEAR,
        DATE_TIME
};

/* this is a clone of 'struct tm' but with all fields we don't need or use
   cut out */
struct my_tm {
        int tm_sec;
        int tm_min;
        int tm_hour;
        int tm_mday;
        int tm_mon;
        int tm_year;
};

/*
 * Lighttpd_Curl_parsedate()
 *
 * Returns:
 *
 * PARSEDATE_OK     - a fine conversion
 * PARSEDATE_FAIL   - failed to convert
 * PARSEDATE_LATER  - time overflow at the far end of time_t
 * PARSEDATE_SOONER - time underflow at the low end of time_t
 */

int Lighttpd_Curl_parsedate(const char *date, time_t *output)
{
    int wdaynum=-1;  /* day of the week number, 0-6 (mon-sun) */
    int monnum=-1;   /* month of the year number, 0-11 */
    int mdaynum=-1; /* day of month, 1 - 31 */
    int hournum=-1;
    int minnum=-1;
    int secnum=-1;
    int yearnum=-1;
    int tzoff=-1;
    /*struct my_tm tm;*/
    SYSTEMTIME_TIMEDATE           l_systemtime;
    SYSTEMTIME_CLOCK_CALENDAR     l_calend;
    enum assume dignext = DATE_MDAY;
    const char *indate = date; /* save the original pointer */
    int part = 0; /* max 6 parts */

    while(*date && (part < 6)) {
        bool found=false;

        skip(&date);

        if(ISALPHA(*date)) {
            /* a name coming up */
            char buf[32]="";
            size_t len;
            sscanf(date, "%31[ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz]",
                   buf);
            len = strlen(buf);

            if(wdaynum == -1) {
                wdaynum = checkday(buf, len);
                if(wdaynum != -1)
                    found = true;
            }
            if(!found && (monnum == -1)) {
                monnum = checkmonth(buf);
                if(monnum != -1)
                    found = true;
            }

            if(!found && (tzoff == -1)) {
                /* this just must be a time zone string */
                tzoff = checktz(buf);
                if(tzoff != -1)
                    found = true;
            }

            if(!found)
                return PARSEDATE_FAIL; /* bad string */

            date += len;
        }
        else if(ISDIGIT(*date)) {
            /* a digit */
            int val;
            char *end;
            if((secnum == -1) &&
                    (3 == sscanf(date, "%02d:%02d:%02d", &hournum, &minnum, &secnum))) {
                /* time stamp! */
                date += 8;
            }
            else if((secnum == -1) &&
                    (2 == sscanf(date, "%02d:%02d", &hournum, &minnum))) {
                /* time stamp without seconds */
                date += 5;
                secnum = 0;
            }
            else {
                val = (int)strtol(date, &end, 10);

                if((tzoff == -1) &&
                        ((end - date) == 4) &&
                        (val <= 1400) &&
                        (indate< date) &&
                        ((date[-1] == '+' || date[-1] == '-'))) {
                    /* four digits and a value less than or equal to 1400 (to take into
             account all sorts of funny time zone diffs) and it is preceeded
             with a plus or minus. This is a time zone indication.  1400 is
             picked since +1300 is frequently used and +1400 is mentioned as
             an edge number in the document "ISO C 200X Proposal: Timezone
             Functions" at http://david.tribble.com/text/c0xtimezone.html If
             anyone has a more authoritative source for the exact maximum time
             zone offsets, please speak up! */
                    found = true;
                    tzoff = (val/100 * 60 + val%100)*60;

                    /* the + and - prefix indicates the local time compared to GMT,
             this we need ther reversed math to get what we want */
                    tzoff = date[-1]=='+'?-tzoff:tzoff;
                }

                if(((end - date) == 8) &&
                        (yearnum == -1) &&
                        (monnum == -1) &&
                        (mdaynum == -1)) {
                    /* 8 digits, no year, month or day yet. This is YYYYMMDD */
                    found = true;
                    yearnum = val/10000;
                    monnum = (val%10000)/100-1; /* month is 0 - 11 */
                    mdaynum = val%100;
                }

                if(!found && (dignext == DATE_MDAY) && (mdaynum == -1)) {
                    if((val > 0) && (val<32)) {
                        mdaynum = val;
                        found = true;
                    }
                    dignext = DATE_YEAR;
                }

                if(!found && (dignext == DATE_YEAR) && (yearnum == -1)) {
                    yearnum = val;
                    found = true;
                    if(yearnum < 1900) {
                        if(yearnum > 70)
                            yearnum += 1900;
                        else
                            yearnum += 2000;
                    }
                    if(mdaynum == -1)
                        dignext = DATE_MDAY;
                }

                if(!found)
                    return PARSEDATE_FAIL;

                date = end;
            }
        }

        part++;
    }

    if(-1 == secnum)
        secnum = minnum = hournum = 0; /* no time, make it zero */

    if((-1 == mdaynum) ||
            (-1 == monnum) ||
            (-1 == yearnum))
        /* lacks vital info, fail */
        return PARSEDATE_FAIL;

#if SIZEOF_TIME_T < 5
    /* 32 bit time_t can only hold dates to the beginning of 2038 */
    if(yearnum > 2037) {
        *output = 0x7fffffff;
        return PARSEDATE_LATER;
    }
#endif

    memset( &l_calend, 0, sizeof(l_calend) );
    l_calend.year = (uint16_t)yearnum;
    l_calend.month = (uint8_t)(monnum+1);
    l_calend.day = (uint8_t)mdaynum;
    l_calend.hour = (uint8_t)hournum;
    l_calend.minute = (uint8_t)minnum;
    l_calend.second = (uint8_t)secnum;
    SYSTEMTIME_ConvertClockCalendarToTimeDate( &l_calend, &l_systemtime);
    *output = (time_t)l_systemtime;

    return PARSEDATE_OK;
}

/* needed functions */

/* Portable, consistent toupper (remember EBCDIC). Do not use toupper() because
   its behavior is altered by the current locale. */
static char Curl_raw_toupper(char in)
{
    switch (in) {
        case 'a':
            return 'A';
        case 'b':
            return 'B';
        case 'c':
            return 'C';
        case 'd':
            return 'D';
        case 'e':
            return 'E';
        case 'f':
            return 'F';
        case 'g':
            return 'G';
        case 'h':
            return 'H';
        case 'i':
            return 'I';
        case 'j':
            return 'J';
        case 'k':
            return 'K';
        case 'l':
            return 'L';
        case 'm':
            return 'M';
        case 'n':
            return 'N';
        case 'o':
            return 'O';
        case 'p':
            return 'P';
        case 'q':
            return 'Q';
        case 'r':
            return 'R';
        case 's':
            return 'S';
        case 't':
            return 'T';
        case 'u':
            return 'U';
        case 'v':
            return 'V';
        case 'w':
            return 'W';
        case 'x':
            return 'X';
        case 'y':
            return 'Y';
        case 'z':
            return 'Z';
    }
    return in;
}

/*
 * Curl_raw_equal() is for doing "raw" case insensitive strings. This is meant
 * to be locale independent and only compare strings we know are safe for
 * this.  See http://daniel.haxx.se/blog/2008/10/15/strcasecmp-in-turkish/ for
 * some further explanation to why this function is necessary.
 *
 * The function is capable of comparing a-z case insensitively even for
 * non-ascii.
 */

static int Curl_raw_equal(const char *first, const char *second)
{
    while(*first && *second) {
        if(Curl_raw_toupper(*first) != Curl_raw_toupper(*second))
            /* get out of the loop as soon as they don't match */
            break;
        first++;
        second++;
    }
    /* we do the comparison here (possibly again), just to make sure that if the
     loop above is skipped because one of the strings reached zero, we must not
     return this as a successful match */
    return (Curl_raw_toupper(*first) == Curl_raw_toupper(*second));
}
