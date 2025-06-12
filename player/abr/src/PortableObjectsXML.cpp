/*
 * Copyright (c) 2012: NDS Limited
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any
 * other associated intellectual property rights are vested in NDS Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with NDS Limited. Use of this material without an express
 * licence from NDS Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */

#include <ctype.h>

#include "PortableObjectsXML.h"

/// Some useful constants
static const unsigned int secondsInOneMinute = 60;
static const unsigned int secondsInOneHour = 3600;
static const unsigned int secondsInOneYear = (365 * 86400);
static const unsigned int secondsInOneDay = 86400;
static const unsigned int secondsInOneMonth = ( 30 * 86400);

namespace abr {

namespace porting {

uint64_t xsdDurationTouint64_t(const porting::string &duration, const uint64_t &timescale) {

    // The time interval is specified in the following form "PnYnMnDTnHnMnS"

    //Also we are now supporting PnYnD format. Month is not included into calculation
    // Initilise some bits and pieces
    double durationInSeconds = 0;
    int multiplier = 0;
    bool isTimeFlagSeen = false;

    // Walk backwards through the string
    bool quit = false;
    size_t pos = duration.length();
    int count = 0;
    for (porting::string::const_reverse_iterator riter = duration.rbegin(); riter != duration.rend(); ++riter) {
        const char c = *riter;
        if (isalpha(c)) {

            // Add the preceeding number to our duration, extract the characters since the last alpha character
            porting::string currString = duration.substr(pos, count);
            durationInSeconds += (porting::lexical_cast<double, porting::string>(currString) * multiplier);

            // Set the multiplier according to the current units
            switch (c) {
                case 'S' : multiplier = 1; break;
                case 'M' : (isTimeFlagSeen == false)?(multiplier = secondsInOneMinute):(multiplier=secondsInOneMonth) ; break;
                case 'H' : multiplier = secondsInOneHour; break;
                case 'Y' : multiplier = secondsInOneYear; break;
                case 'D' : multiplier = secondsInOneDay; break;
                case 'T' : (isTimeFlagSeen == false)?(isTimeFlagSeen = true):(quit = true);break;
                default : quit = true; break;
            }
            // reset count, will be 0 for next character in loop
            count = -1;
        }
        --pos;
        ++count;
        if (quit) {
            break;
        }
    }

    // Convert to the correct units
    return static_cast<uint64_t>(durationInSeconds * static_cast<double>(timescale) + 0.5);
}

porting::string uint64ToXsdDuration(uint64_t duration, const uint64_t &timescale) {

    // We will format the string as PThHmMsS where s can be fractional
    const uint64_t hours = duration / (timescale * secondsInOneHour);
    duration -= (hours * secondsInOneHour * timescale);

    const uint64_t mins = duration / (timescale * secondsInOneMinute);
    duration -= (mins * secondsInOneMinute * timescale);

    const double secs = static_cast<double>(duration) / static_cast<double>(timescale);

    // Initialise the return string
    porting::string result("PT");

    // Add the hours
    if (hours) {
        result += porting::lexical_cast<porting::string>(hours) + porting::string("H");
    }

    // Add the minutes
    if (mins) {
        result += porting::lexical_cast<porting::string>(mins) + porting::string("M");
    }

    // Add the seconds
    result += porting::lexical_cast<porting::string>(secs) + porting::string("S");
    return result;
}

}   // namespace porting

}   // namespace abr // LCOV_EXCL_LINE

