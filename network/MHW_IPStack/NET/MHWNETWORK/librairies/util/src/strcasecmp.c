/*
 * Copyright (c) 1987, 1993
 *	The Regents of the University of California.  All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. All advertising materials mentioning features or use of this software
 *    must display the following acknowledgement:
 *	This product includes software developed by the University of
 *	California, Berkeley and its contributors.
 * 4. Neither the name of the University nor the names of its contributors
 *    may be used to endorse or promote products derived from this software
 *    without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE REGENTS AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE REGENTS OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 */

#include <port/types.h>
#include <util/util.h>

#if defined(LIBC_SCCS) && !defined(lint)
static char sccsid[] = "@(#)strcasecmp.c	8.1 (Berkeley) 6/4/93";
#endif /* LIBC_SCCS and not lint */

/*
 * This array is designed for mapping upper and lower case letter
 * together for a case independent comparison.  The mappings are
 * based upon ascii character sequences.
 */
static const unsigned char charmap[] = {
  (unsigned char)'\000', (unsigned char)'\001', (unsigned char)'\002', (unsigned char)'\003', (unsigned char)'\004', (unsigned char)'\005',
  (unsigned char)'\006', (unsigned char)'\007',	(unsigned char)'\010', (unsigned char)'\011', (unsigned char)'\012', (unsigned char)'\013',
  (unsigned char)'\014', (unsigned char)'\015', (unsigned char)'\016', (unsigned char)'\017', (unsigned char)'\020', (unsigned char)'\021',
  (unsigned char)'\022', (unsigned char)'\023', (unsigned char)'\024', (unsigned char)'\025', (unsigned char)'\026', (unsigned char)'\027',
  (unsigned char)'\030', (unsigned char)'\031', (unsigned char)'\032', (unsigned char)'\033', (unsigned char)'\034', (unsigned char)'\035',
  (unsigned char)'\036', (unsigned char)'\037', (unsigned char)'\040', (unsigned char)'\041', (unsigned char)'\042', (unsigned char)'\043',
  (unsigned char)'\044', (unsigned char)'\045', (unsigned char)'\046', (unsigned char)'\047', (unsigned char)'\050', (unsigned char)'\051',
  (unsigned char)'\052', (unsigned char)'\053', (unsigned char)'\054', (unsigned char)'\055', (unsigned char)'\056', (unsigned char)'\057',
  (unsigned char)'\060', (unsigned char)'\061', (unsigned char)'\062', (unsigned char)'\063', (unsigned char)'\064', (unsigned char)'\065', 
  (unsigned char)'\066', (unsigned char)'\067', (unsigned char)'\070', (unsigned char)'\071', (unsigned char)'\072', (unsigned char)'\073',
  (unsigned char)'\074', (unsigned char)'\075', (unsigned char)'\076', (unsigned char)'\077', (unsigned char)'\100', (unsigned char)'\141',
  (unsigned char)'\142', (unsigned char)'\143', (unsigned char)'\144', (unsigned char)'\145', (unsigned char)'\146', (unsigned char)'\147',
  (unsigned char)'\150', (unsigned char)'\151', (unsigned char)'\152', (unsigned char)'\153', (unsigned char)'\154', (unsigned char)'\155',
  (unsigned char)'\156', (unsigned char)'\157', (unsigned char)'\160', (unsigned char)'\161', (unsigned char)'\162', (unsigned char)'\163',
  (unsigned char)'\164', (unsigned char)'\165', (unsigned char)'\166', (unsigned char)'\167', (unsigned char)'\170', (unsigned char)'\171',
  (unsigned char)'\172', (unsigned char)'\133', (unsigned char)'\134', (unsigned char)'\135', (unsigned char)'\136', (unsigned char)'\137',
  (unsigned char)'\140', (unsigned char)'\141', (unsigned char)'\142', (unsigned char)'\143', (unsigned char)'\144', (unsigned char)'\145',
  (unsigned char)'\146', (unsigned char)'\147', (unsigned char)'\150', (unsigned char)'\151', (unsigned char)'\152', (unsigned char)'\153',
  (unsigned char)'\154', (unsigned char)'\155', (unsigned char)'\156', (unsigned char)'\157', (unsigned char)'\160', (unsigned char)'\161',
  (unsigned char)'\162', (unsigned char)'\163', (unsigned char)'\164', (unsigned char)'\165', (unsigned char)'\166', (unsigned char)'\167',
  (unsigned char)'\170', (unsigned char)'\171', (unsigned char)'\172', (unsigned char)'\173', (unsigned char)'\174', (unsigned char)'\175',
  (unsigned char)'\176', (unsigned char)'\177', (unsigned char)'\200', (unsigned char)'\201', (unsigned char)'\202', (unsigned char)'\203',
  (unsigned char)'\204', (unsigned char)'\205', (unsigned char)'\206', (unsigned char)'\207', (unsigned char)'\210', (unsigned char)'\211',
  (unsigned char)'\212', (unsigned char)'\213', (unsigned char)'\214', (unsigned char)'\215', (unsigned char)'\216', (unsigned char)'\217',
  (unsigned char)'\220', (unsigned char)'\221', (unsigned char)'\222', (unsigned char)'\223', (unsigned char)'\224', (unsigned char)'\225',
  (unsigned char)'\226', (unsigned char)'\227', (unsigned char)'\230', (unsigned char)'\231', (unsigned char)'\232', (unsigned char)'\233',
  (unsigned char)'\234', (unsigned char)'\235', (unsigned char)'\236', (unsigned char)'\237', (unsigned char)'\240', (unsigned char)'\241',
  (unsigned char)'\242', (unsigned char)'\243', (unsigned char)'\244', (unsigned char)'\245', (unsigned char)'\246', (unsigned char)'\247',
  (unsigned char)'\250', (unsigned char)'\251', (unsigned char)'\252', (unsigned char)'\253', (unsigned char)'\254', (unsigned char)'\255',
  (unsigned char)'\256', (unsigned char)'\257', (unsigned char)'\260', (unsigned char)'\261', (unsigned char)'\262', (unsigned char)'\263',
  (unsigned char)'\264', (unsigned char)'\265', (unsigned char)'\266', (unsigned char)'\267', (unsigned char)'\270', (unsigned char)'\271',
  (unsigned char)'\272', (unsigned char)'\273', (unsigned char)'\274', (unsigned char)'\275', (unsigned char)'\276', (unsigned char)'\277',
  (unsigned char)'\300', (unsigned char)'\301', (unsigned char)'\302', (unsigned char)'\303', (unsigned char)'\304', (unsigned char)'\305',
  (unsigned char)'\306', (unsigned char)'\307', (unsigned char)'\310', (unsigned char)'\311', (unsigned char)'\312', (unsigned char)'\313',
  (unsigned char)'\314', (unsigned char)'\315', (unsigned char)'\316', (unsigned char)'\317', (unsigned char)'\320', (unsigned char)'\321',
  (unsigned char)'\322', (unsigned char)'\323', (unsigned char)'\324', (unsigned char)'\325', (unsigned char)'\326', (unsigned char)'\327',
  (unsigned char)'\330', (unsigned char)'\331', (unsigned char)'\332', (unsigned char)'\333', (unsigned char)'\334', (unsigned char)'\335',
  (unsigned char)'\336', (unsigned char)'\337', (unsigned char)'\340', (unsigned char)'\341', (unsigned char)'\342', (unsigned char)'\343',
  (unsigned char)'\344', (unsigned char)'\345', (unsigned char)'\346', (unsigned char)'\347', (unsigned char)'\350', (unsigned char)'\351',
  (unsigned char)'\352', (unsigned char)'\353', (unsigned char)'\354', (unsigned char)'\355', (unsigned char)'\356', (unsigned char)'\357',
  (unsigned char)'\360', (unsigned char)'\361', (unsigned char)'\362', (unsigned char)'\363', (unsigned char)'\364', (unsigned char)'\365', 
  (unsigned char)'\366', (unsigned char)'\367', (unsigned char)'\370', (unsigned char)'\371', (unsigned char)'\372', (unsigned char)'\373',
  (unsigned char)'\374', (unsigned char)'\375', (unsigned char)'\376', (unsigned char)'\377',
};

int net_strcasecmp(const char *s1, const char *s2) {
	register const unsigned char *cm = charmap,
			*us1 = (const unsigned char *)s1,
			*us2 = (const unsigned char *)s2;

	while (cm[*us1] == cm[*us2++])
		if (*us1++ == '\0')
			return (0);
	return (cm[*us1] - cm[*--us2]);
}

int net_strncasecmp(const char *s1, const char *s2, register net_size_t n) {
	if (n != 0) {
		register const unsigned char *cm = charmap,
				*us1 = (const unsigned char *)s1,
				*us2 = (const unsigned char *)s2;

		do {
			if (cm[*us1] != cm[*us2++])
				return (cm[*us1] - cm[*--us2]);
			if (*us1++ == '\0')
				break;
		} while (--n != 0);
	}
	return (0);
}
