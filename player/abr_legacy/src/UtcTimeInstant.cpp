
#include "UtcTimeInstant.h"
#include <stdlib.h>
#include <stdio.h>
#include <time.h>

#if _MSC_VER
#define snprintf _snprintf_s
#define GMTIME(TIME_T,TM) gmtime_s(TM,TIME_T)
#else
#define GMTIME(TIME_T,TM) gmtime_r(TIME_T,TM)
#endif

// helper for validating time entries
#define CHECK(store, value, min, max)        \
    do {                                    \
        if(((value) < (min)) || ((value) > (max))){    \
            result = UtcTimeInstant::indefinite;\
            return 0;                       \
        } else {                            \
            store = (value);                  \
        }                                   \
    } while(false);

namespace legacy_abr{


const char* UtcTimeInstant::FORMAT = "%Y-%m-%dT%H:%M:%S";


struct UtcStringParser {
    UtcStringParser(const char *utc_time_str);
    void parse() ;
    void parseBody();
    void parseFractionalSeconds();
    void parseTimezoneOfset(const porting::string& ofs);
    int  strDateTotm(struct tm& tm_result);

    porting::string s;
    unsigned millis;
    int offset;
    int sign;
    size_t found;
    size_t last;
    legacy_abr::porting::int64_t result;
};



UtcTimeInstant UtcTimeInstant::fromString(porting::string time_str){
    return UtcTimeInstant(time_str);
}

UtcTimeInstant::UtcTimeInstant():m_theInstant(indefinite){
}

UtcTimeInstant::UtcTimeInstant(legacy_abr::porting::uint64_t instant):m_theInstant(instant){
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


bool operator>(const UtcTimeInstant& utcInstant, const legacy_abr::porting::uint64_t instant){
    return utcInstant.m_theInstant > instant;
}
bool operator<(const UtcTimeInstant& utcInstant, const legacy_abr::porting::uint64_t instant){
    return utcInstant.m_theInstant < instant;
}
bool operator>=(const UtcTimeInstant& utcInstant, const legacy_abr::porting::uint64_t instant){
    return utcInstant.m_theInstant >= instant;
}
bool operator<=(const UtcTimeInstant& utcInstant, const legacy_abr::porting::uint64_t instant){
    return utcInstant.m_theInstant <= instant;
}
bool operator==(const UtcTimeInstant& utcInstant, const legacy_abr::porting::uint64_t instant){
    return utcInstant.m_theInstant == instant;
}
bool operator!=(const UtcTimeInstant& utcInstant, const legacy_abr::porting::uint64_t instant){
    return utcInstant.m_theInstant != instant;
}


bool operator> (const legacy_abr::porting::uint64_t instant,const UtcTimeInstant& utcInstant){
    return  instant > utcInstant.m_theInstant;
}

bool operator< (const legacy_abr::porting::uint64_t instant,const UtcTimeInstant& utcInstant){
    return   instant < utcInstant.m_theInstant;
}

bool operator>=(const legacy_abr::porting::uint64_t instant,const UtcTimeInstant& utcInstant){
    return  instant >= utcInstant.m_theInstant;
}

bool operator<=(const legacy_abr::porting::uint64_t instant,const UtcTimeInstant& utcInstant){
    return  instant <= utcInstant.m_theInstant;
}

bool operator==(const legacy_abr::porting::uint64_t instant,const UtcTimeInstant& utcInstant){
    return utcInstant.m_theInstant == instant;
}

bool operator!=(const legacy_abr::porting::uint64_t instant,const UtcTimeInstant& utcInstant){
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



UtcTimeInstant& operator+=(UtcTimeInstant& utcInstant, const legacy_abr::porting::uint64_t instant){
    utcInstant.m_theInstant += instant;
    return utcInstant;
}
UtcTimeInstant operator+(const UtcTimeInstant& utcInstant, const legacy_abr::porting::uint64_t instant){
    return  UtcTimeInstant(utcInstant.m_theInstant + instant);
}

UtcTimeInstant operator-(const UtcTimeInstant& utcInstant, const legacy_abr::porting::uint64_t instant){
    return  UtcTimeInstant(utcInstant.m_theInstant - instant);
}

UtcTimeInstant& operator-=( UtcTimeInstant& utcInstant, const legacy_abr::porting::uint64_t instant){
    utcInstant.m_theInstant -= instant;
    return utcInstant;
}

legacy_abr::porting::uint64_t UtcTimeInstant::operator()() const {
    return m_theInstant;
}


porting::string UtcTimeInstant::toString()const{

    char buff[64];
    struct tm  tm;
    int millis = int((((m_theInstant/1000.0)+0.0004)-(m_theInstant/1000))*1000);
    time_t epochTime = time_t(m_theInstant/1000);
    GMTIME(&epochTime,&tm);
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

void UtcTimeInstant::construct(const char* datetime) {
    UtcStringParser parser(datetime);
    parser.parse();
    m_theInstant = parser.result;
}

UtcStringParser::UtcStringParser(const char *utc_time_str)
    : s(utc_time_str)
    , millis(0)
    , offset(0)
    , sign(1)
    , found(porting::string::npos)
{
    last = s.find_last_of("Z+-");
    result = UtcTimeInstant::indefinite;
}

void UtcStringParser::parse() {
    parseFractionalSeconds();
    parseBody();
}

void UtcStringParser::parseBody() {
    struct tm tm = { 0 };
    found = s.find("Z");
    if ( found != porting::string::npos ) {
        if( !strDateTotm(tm) ){
            result = UtcTimeInstant::indefinite;
            return;
        }
    } else {
        if (last !=porting::string::npos){
            porting::string ofs = s.substr(last+1,s.size()-last);
            parseTimezoneOfset(ofs);
            s = s.erase(last,s.size()-last);
        }
        if( !strDateTotm(tm) ) {
            result = UtcTimeInstant::indefinite;
            return;
        }
    }

    time_t t = mktime(&tm) - timezone;

    if (t!=-1) {
        result =  ((t - offset) * legacy_abr::porting::uint64_t(1000)) + legacy_abr::porting::uint64_t(millis);
    } else {
        result = UtcTimeInstant::indefinite;
    }
}
void UtcStringParser::parseFractionalSeconds() {
    found = s.find(".");
    if (found!=porting::string::npos) {
        if (last!=porting::string::npos) {
            porting::string ms = s.substr(found+1,last-found-1);
            s = s.erase(found,last-found);
            last = s.find_last_of("Z+-");
            ms.insert(0,"0.");
            millis = int(atof(ms.c_str())*double(1000.0));
        }
    }
}
void UtcStringParser::parseTimezoneOfset(const porting::string& ofs) {
    int h = 0, m = 0;
    if ( 2 != sscanf(ofs.c_str(),"%2d:%2d",&h,&m)) {
        if( 2 != sscanf(ofs.c_str(),"%2d%2d",&h,&m)) {
            if( 1 != sscanf(ofs.c_str(),"%2d",&h)) {
                result = UtcTimeInstant::indefinite;
                return;
            }
        }
    }
    if ( s[last] == '-' ) {
        sign = -1;
    }
    offset = sign*(h*60*60+m*60);
}

int  UtcStringParser::strDateTotm(tm& tm_result){
    int years=0,months=0,days=0,hours=0,minutes=0,seconds=0;
    if (6 !=sscanf(s.c_str(),"%4d-%2d-%2dT%2d:%2d:%2d",&years,&months,&days,&hours,&minutes,&seconds)){
        result = UtcTimeInstant::indefinite;
        return 0;
   }else{
        CHECK(tm_result.tm_sec,seconds,0,59);
        CHECK(tm_result.tm_min,minutes,0,59);
        CHECK(tm_result.tm_hour,hours,0,23);
        CHECK(tm_result.tm_mday,days,1,31);
        CHECK(tm_result.tm_mon,months-1,0,11);
        CHECK(tm_result.tm_year,years-1900,0,2000);
        tm_result.tm_isdst	= 0;
        return 1;
    }


}
}




