#ifndef _UPSET_TIME_H
#define _UPSET_TIME_H


#if 0
struct NDS_tm {
                      int     tm_sec;         /* secondes           */
                      int     tm_min;         /* minutes            */
                      int     tm_hour;        /* hours              */
                      int     tm_mday;        
                      int     tm_mon;         /* month (0 à 11)     */
                      int     tm_year;        /* year               */
                      int     tm_wday;        /* day (of the week)  */
                      int     tm_yday;        /* day (of the year)  */
                      int     tm_isdst;       /* décalage horaire   */
              };

struct NDS_tm *NDS_gmtime (const time_t *timep);
struct NDS_tm *NDS_gmtime_r (const time_t *timep, struct NDS_tm *result);
time_t NDS_mktime (struct NDS_tm *tm);
#endif
time_t NDS_time(time_t *t);

#endif
