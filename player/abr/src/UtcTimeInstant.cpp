
#include "UtcTimeInstant.h"
#include "AbrCommon.h"
#include <stdlib.h>
#include <stdio.h>
#include <time.h>

#if _MSC_VER
#define snprintf _snprintf_s
#define GMTIME(TIME_T,TM) gmtime_s(TM,TIME_T)
#else
#define GMTIME(TIME_T,TM) gmtime_r(TIME_T,TM)
#endif

namespace abr{

    /**
     * Converts a tm structure to a time_t count of seconds since start of epoch
     * Assumes input tm is in UTC timezone, unlike mktime() which uses local timezone
     * If timegm() is unavailable, use something like (mktime(utcTm) - timezone)
     * @param[in] utcTm UTC data and time information in UTC timezone
     * @returns number of seconds since start of epoch
     */
    time_t timeFromUtcTm(struct tm* utcTm);

    // separate declaration and definition for older compilers that require both
    time_t timeFromUtcTm(struct tm* utcTm) {
#ifdef WINDOWS_SPECIFIC_BUILD
        // this is a Microsoft extension
        time_t t = _mkgmtime(utcTm);
#else
        // this is a BSD extension, but appears to be available everywhere we need it
        time_t t = timegm(utcTm);
#endif
        return t;
    }


const char* UtcTimeInstant::FORMAT = "%Y-%m-%dT%H:%M:%S";

class UtcStringParser {
public:
    UtcStringParser(const char *utc_time_str);
    porting::uint64_t getTimeValue() const { return result; }
    void parse();

    static uint64_t fromResponseTime(const porting::string& responseTime, bool& valid);
private:
    unsigned int parseFractionalSeconds() const;
    int parseTimezoneOfset() const;
    bool strDateTotm(const char * const str, tm& tm_result) const;

    static bool rangeCheck(int &store, const int value, const int min, const int max);
    static int monthStrToI(char* month);

    /**
     * @param[in] utc_time_str String like "yyyy-mm-ddThh:mm::ss.zzz+hh:mm"
     * @returns pointer to 'T' in utc_time_str, or NULL if no 'T'
     */
    const char * getTimeStart(const char *utc_time_str) const;
    /**
     * @param[in] utc_time_str String like "yyyy-mm-ddThh:mm::ss.zzz+hh:mm"
     * @returns pointer to one after '.' in utc_time_str, or NULL if no '.'
     */
    const char * getMillisecondStart(const char *utc_time_str) const;
    /**
     * @param[in] utc_time_str String like "yyyy-mm-ddThh:mm::ss+hh:mm" or "yyyy-mm-ddThh:mm::ss-hh:mm" or "yyyy-mm-ddThh:mm::ssZ"
     * @returns pointer to timezone information, "Z", or "+hh:mm" or "-hh:mm"
     */
    const char * getTimezoneStart(const char *utc_time_str) const;

    /// points to utc_time_str from constructor
    const char * const utc_string_start;
    /// points to char after '.' after seconds, or NULL
    const char * const utc_millisecond_start;
    /// points to timezone info after seconds, or NULL
    const char * const utc_timezone_start;

    /// result of parsing string
    abr::porting::uint64_t result;
};


UtcTimeInstant UtcTimeInstant::fromString(porting::string time_str){
    return UtcTimeInstant(time_str);
}

UtcTimeInstant UtcTimeInstant::fromResponseString(porting::string dateTime_str){
    bool valid = false;
    porting::uint64_t t = UtcStringParser::fromResponseTime(dateTime_str, valid);
    if (valid) {
        return UtcTimeInstant(t);
    }
    return UtcTimeInstant();
}

UtcTimeInstant::UtcTimeInstant():m_theInstant(indefinite){
}

UtcTimeInstant::UtcTimeInstant(abr::porting::uint64_t instant):m_theInstant(instant){
}

UtcTimeInstant::UtcTimeInstant(const UtcTimeInstant& otherUtcInstant):m_theInstant(otherUtcInstant.m_theInstant){
}

UtcTimeInstant::UtcTimeInstant(const porting::string& datetime){
    construct(datetime.c_str());
}

UtcTimeInstant::UtcTimeInstant(const char *datetime){
    construct(datetime);
}

UtcTimeInstant& UtcTimeInstant::operator = (const UtcTimeInstant& otherUtcInstant){
    m_theInstant = otherUtcInstant.m_theInstant;
    return *this;
}

bool UtcTimeInstant::isValid() const {
    return m_theInstant != indefinite;
}

bool UtcTimeInstant::operator>(const UtcTimeInstant& otherUtcInstant) const {
    return m_theInstant > otherUtcInstant.m_theInstant;
}
bool UtcTimeInstant::operator<(const UtcTimeInstant& otherUtcInstant) const {
    return m_theInstant < otherUtcInstant.m_theInstant;
}
bool UtcTimeInstant::operator>=(const UtcTimeInstant& otherUtcInstant) const {
    return m_theInstant >= otherUtcInstant.m_theInstant;
}
bool UtcTimeInstant::operator<=(const UtcTimeInstant& otherUtcInstant) const {
    return m_theInstant <= otherUtcInstant.m_theInstant;
}
bool UtcTimeInstant::operator==(const UtcTimeInstant& otherUtcInstant) const {
    return m_theInstant == otherUtcInstant.m_theInstant;
}
bool UtcTimeInstant::operator!=(const UtcTimeInstant& otherUtcInstant) const {
    return m_theInstant != otherUtcInstant.m_theInstant;
}


bool operator>(const UtcTimeInstant& utcInstant, const abr::porting::uint64_t instant){
    return utcInstant.m_theInstant > instant;
}
bool operator<(const UtcTimeInstant& utcInstant, const abr::porting::uint64_t instant){
    return utcInstant.m_theInstant < instant;
}
bool operator>=(const UtcTimeInstant& utcInstant, const abr::porting::uint64_t instant){
    return utcInstant.m_theInstant >= instant;
}
bool operator<=(const UtcTimeInstant& utcInstant, const abr::porting::uint64_t instant){
    return utcInstant.m_theInstant <= instant;
}
bool operator==(const UtcTimeInstant& utcInstant, const abr::porting::uint64_t instant){
    return utcInstant.m_theInstant == instant;
}
bool operator!=(const UtcTimeInstant& utcInstant, const abr::porting::uint64_t instant){
    return utcInstant.m_theInstant != instant;
}


bool operator> (const abr::porting::uint64_t instant,const UtcTimeInstant& utcInstant){
    return  instant > utcInstant.m_theInstant;
}

bool operator< (const abr::porting::uint64_t instant,const UtcTimeInstant& utcInstant){
    return   instant < utcInstant.m_theInstant;
}

bool operator>=(const abr::porting::uint64_t instant,const UtcTimeInstant& utcInstant){
    return  instant >= utcInstant.m_theInstant;
}

bool operator<=(const abr::porting::uint64_t instant,const UtcTimeInstant& utcInstant){
    return  instant <= utcInstant.m_theInstant;
}

bool operator==(const abr::porting::uint64_t instant,const UtcTimeInstant& utcInstant){
    return utcInstant.m_theInstant == instant;
}

bool operator!=(const abr::porting::uint64_t instant,const UtcTimeInstant& utcInstant){
    return utcInstant.m_theInstant != instant;
}


 UtcTimeInstant& UtcTimeInstant::operator+=(const UtcTimeInstant& otherUtcInstant){
    m_theInstant += otherUtcInstant.m_theInstant;
    return *this;
}
UtcTimeInstant UtcTimeInstant::operator+(const UtcTimeInstant& otherUtcInstant) const {
      return UtcTimeInstant (m_theInstant + otherUtcInstant.m_theInstant);
}

UtcTimeInstant UtcTimeInstant::operator- (const UtcTimeInstant& otherUtcInstant) const {
    return UtcTimeInstant(m_theInstant - otherUtcInstant.m_theInstant);
}

UtcTimeInstant& UtcTimeInstant::operator-=(const UtcTimeInstant& otherUtcInstant){
    m_theInstant -= otherUtcInstant.m_theInstant;
    return *this;
}

UtcTimeInstant& operator+=(UtcTimeInstant& utcInstant, const abr::porting::uint64_t instant){
    utcInstant.m_theInstant += instant;
    return utcInstant;
}
UtcTimeInstant operator+(const UtcTimeInstant& utcInstant, const abr::porting::uint64_t instant){
    return  UtcTimeInstant(utcInstant.m_theInstant + instant);
}

UtcTimeInstant operator-(const UtcTimeInstant& utcInstant, const abr::porting::uint64_t instant){
    return  UtcTimeInstant(utcInstant.m_theInstant - instant);
}

UtcTimeInstant& operator-=( UtcTimeInstant& utcInstant, const abr::porting::uint64_t instant){
    utcInstant.m_theInstant -= instant;
    return utcInstant;
}

abr::porting::uint64_t UtcTimeInstant::operator()() const {
    return m_theInstant;
}


porting::string UtcTimeInstant::toString()const{

    char buff[64];
    struct tm  tm;
    tm.tm_year = 0;
    // catch attempt to convert unset time
    if(m_theInstant == indefinite) {
        return "indefinite";
    }
    // get the sub-1000 fraction of the millisecond value (integer rounding)
    int millis = static_cast<int>(m_theInstant - 1000 * (m_theInstant / 1000));
    // get the value in seconds
    time_t epochTime = static_cast<time_t>(m_theInstant/1000);
    GMTIME(&epochTime,&tm);
    if(tm.tm_year <= 0) {
        return "undefined"; // conversion failed
    }
    strftime(buff, 64, UtcTimeInstant::FORMAT,&tm);
    porting::string ret(buff);
    if (millis > 0) {
        char m[7];
        porting::abr_sprintf(m, ".%dZ", millis);
        ret+=m;
    } else {
        ret+="Z";
    }
    return ret;
}

uint64_t UtcTimeInstant::getElapsedTimeToHereMs(const porting::string& responseTime, bool nonNegative) {
    uint64_t timeElapsed = 0;
    bool responseUnusable = true;
    if (!responseTime.empty()) {
        UtcTimeInstant response = UtcTimeInstant::fromResponseString(responseTime);
        if (response.m_theInstant >= m_theInstant) {
            timeElapsed = response.m_theInstant - m_theInstant;
            responseUnusable = false;
        }
    }
    if (responseUnusable) {
        // No timestamp was available from the most recent download response, so we are forced to use system time.
        time_t nowSec = time(0);
        uint64_t nowMs = (static_cast<uint64_t>(nowSec) * MILLISECONDS_IN_SECOND);
        if ((nowMs >= m_theInstant) || (!nonNegative)) {
            timeElapsed = nowMs - m_theInstant;
        }
    }
    return timeElapsed;
}

int UtcStringParser::monthStrToI(char* month) {
    static porting::map<porting::string, int> months = porting::map_list_of<porting::string, int>
        ("Jan", 0)("Feb", 1)("Mar", 2)("Apr", 3)("May", 4)("Jun", 5)
        ("Jul", 6)("Aug", 7)("Sep", 8)("Oct", 9)("Nov", 10)("Dec", 11);
    porting::map<porting::string, int>::const_iterator iter = months.find(month);
    return iter != months.end() ? iter->second : 12;
}

uint64_t UtcStringParser::fromResponseTime(const porting::string& responseTime, bool& valid) {
    struct tm tm_result = { 0 };
    // example Fri, 08 Jan 2016 11:05:21 GMT
    int years=0,days=0,hours=0,minutes=0,seconds=0;
    char month[4], day[4];
    valid = false;
    if (7 !=sscanf(responseTime.c_str(),"%3s, %2d %3s %4d %2d:%2d:%2d",day,&days,month,&years,&hours,&minutes,&seconds)){
        LOG_ERROR("cant parse format");
    }else{
        rangeCheck(tm_result.tm_sec,seconds,0,59);
        rangeCheck(tm_result.tm_min,minutes,0,59);
        rangeCheck(tm_result.tm_hour,hours,0,23);
        rangeCheck(tm_result.tm_mday,days,1,31);
        rangeCheck(tm_result.tm_mon,monthStrToI(month),0,11);
        rangeCheck(tm_result.tm_year,years-1900,0,2000);
        tm_result.tm_isdst	= 0;
        valid = true;
    }
    return (static_cast<uint64_t>(timeFromUtcTm(&tm_result)) * MILLISECONDS_IN_SECOND);
}

void UtcTimeInstant::construct(const char* datetime) {
    UtcStringParser parser(datetime);
    parser.parse();
    m_theInstant = parser.getTimeValue();
}


UtcStringParser::UtcStringParser(const char *utc_time_str)
    : utc_string_start(utc_time_str)
    , utc_millisecond_start(getMillisecondStart(utc_time_str))
    , utc_timezone_start(getTimezoneStart(utc_time_str))
    , result(UtcTimeInstant::indefinite)
{
    /* We need to isolate out the date/time portion from the timezone part
    * ... but we don't know if the timezone part is even in this string. The
    * following are valid options for the UTC time string:
    *     yyyy-mm-ddThh:mm:ss.mmm        (no timezone offered - assume GMT)
    *     yyyy-mm-ddThh:mm:ss.mmmZ       (Date/Time is GMT)
    *     yyyy-mm-ddThh:mm:ss.mmm+hh:mm  (timezone offset is + gmt)
    *     yyyy-mm-ddThh:mm:ss.mmm-hh:mm  (timezone offset is - gmt)
    *
    * the getMillisecondStart() and getTimezoneStart() helpers
    * point to the necessary parts of the string
    * eg.
    * utc_string_start = "yyyy-mm-ddThh:mm:ss.mmm"
    * utc_millisecond_start = "mmm"
    * utc_timezone_start = NULL
    *
    * Alternatively
    * utc_string_start = "yyyy-mm-ddThh:mm:ss+hh:mm"
    * utc_millisecond_start = NULL
    * utc_timezone_start = "+hh:mm"
    */
}

const char * UtcStringParser::getTimeStart(const char *utc_time_str) const {
    return (utc_time_str != NULL) ? strchr(utc_time_str, 'T') : NULL;
}
const char * UtcStringParser::getMillisecondStart(const char *utc_time_str) const {
    const char * timeStart = getTimeStart(utc_time_str);
    const char * millisecs = NULL;
    if (timeStart != NULL) {
        millisecs = strchr(timeStart, '.');
        if (millisecs != NULL) {
            ++millisecs;
        }
    }
    return millisecs;
}
const char * UtcStringParser::getTimezoneStart(const char *utc_time_str) const {
    const char * timezoneStart = NULL;
    if (utc_time_str != NULL) {
        timezoneStart  = strchr(utc_time_str, 'Z');
        if (timezoneStart == NULL) {
            const char * timeStart = getTimeStart(utc_time_str);
            if (timeStart != NULL) {
                timezoneStart = strchr(timeStart, '+');
                if (timezoneStart == NULL) {
                    timezoneStart = strchr(timeStart, '-');
                }
            }
        }
    }
    return timezoneStart;
}

void UtcStringParser::parse() {

    result = UtcTimeInstant::indefinite;

    if (utc_string_start != NULL) {
        struct tm tm = { 0 };
        if (utc_timezone_start == NULL) {
            if (!strDateTotm(utc_string_start, tm)) {
                return;
            }
        } else {
            porting::string str(utc_string_start, utc_timezone_start);
            if (!strDateTotm(str.c_str(), tm)) {
                return;
            }
        }

        const time_t t = timeFromUtcTm(&tm);

        const int offset = parseTimezoneOfset();
        const unsigned int millis = parseFractionalSeconds();
        if (t != -1) {
            result = (abr::porting::uint64_t(t - offset) * MILLISECONDS_IN_SECOND) + abr::porting::uint64_t(millis);
        }
    }
}

unsigned int UtcStringParser::parseFractionalSeconds() const {
    unsigned int millis = 0;
    if (utc_millisecond_start != NULL) {
        size_t len = strlen(utc_millisecond_start);
        if (utc_timezone_start != NULL) {
            len = utc_timezone_start - utc_millisecond_start;
        }
        // convert first 3 digits after decimal place to number of milliseconds
        for (size_t i = 0; i < 3; ++i) {
            millis *= 10;
            if (i < len) {
                if (utc_millisecond_start[i] >= '0' && utc_millisecond_start[i] <= '9') {
                    millis += static_cast<unsigned int>(utc_millisecond_start[i] - '0');
                } else {
                    millis = 0;
                    break;
                }
            }
        }
        // it might make sense to round the millisecond value based on
        // the 4th digit after the decimal point, instead we round down.
    }
    return millis;
}

int UtcStringParser::parseTimezoneOfset() const {
    int offset = 0;
    if (utc_timezone_start != NULL) {
        const char firstChar = *utc_timezone_start;
        if (firstChar != 'Z') {
            const char * str = utc_timezone_start + 1;
            bool parsed = true;
            int h = 0, m = 0;
            if (2 != sscanf(str, "%2d:%2d", &h, &m)) {
                if (2 != sscanf(str, "%2d%2d", &h, &m)) {
                    if (1 != sscanf(str, "%2d", &h)) {
                        parsed = false;
                    }
                }
            }
            if (parsed) {
                int sign = 1;
                if (firstChar == '-') {
                    sign = -1;
                }
                offset = sign*(h * 60 * 60 + m * 60);
            }
        }
    }
    return offset;
}

bool UtcStringParser::strDateTotm(const char * const str, tm& tm_result) const {
    bool isOk = false;
    int years=0, months=0, days=0, hours=0, minutes=0, seconds=0;
    if (6 == sscanf(str,"%4d-%2d-%2dT%2d:%2d:%2d", &years, &months, &days, &hours, &minutes, &seconds))
    {
        isOk = true;
        isOk &= rangeCheck(tm_result.tm_sec,seconds,0,59);
        isOk &= rangeCheck(tm_result.tm_min,minutes,0,59);
        isOk &= rangeCheck(tm_result.tm_hour,hours,0,23);
        isOk &= rangeCheck(tm_result.tm_mday,days,1,31);
        isOk &= rangeCheck(tm_result.tm_mon,months-1,0,11);
        isOk &= rangeCheck(tm_result.tm_year,years-1900,0,2000);
        tm_result.tm_isdst	= 0;
    }
    return isOk;
}

bool UtcStringParser::rangeCheck(int &store, const int value, const int min, const int max) {
    if((value < min) || (value > max)){
        return false;
    } else {
        store = value;
        return true;
    }
}

} // namespace abr // LCOV_EXCL_LINE
