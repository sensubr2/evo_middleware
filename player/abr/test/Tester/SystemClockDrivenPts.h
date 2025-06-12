#ifndef SYSTEMCLOCKDRIVENPTS_H
#define SYSTEMCLOCKDRIVENPTS_H

#include "ABR.h"
#include "ClockProvider.h"
#include "SystemCounter.h"

#include <memory>

class SystemClockDrivenPts : public ClockProvider {
public:
    SystemClockDrivenPts() : m_ptsCounter(ABR_PTS_90_KHZ_UNDEFINED), m_initialValue(0), m_ldptsMultiplier(1.0) {
    }

    virtual ABR_PTS_90_KHZ lastDisplayedPts() {
        static abr::SystemCounter sc(0);
        AbsoluteTimeValue now = sc.get();
        if (m_lastTime.get()) {
            if (m_ptsCounter != ABR_PTS_90_KHZ_UNDEFINED) {
                m_ptsCounter += (now - *m_lastTime) * (m_ldptsMultiplier * 90);
            }
            *m_lastTime = now;
        } else {
            m_lastTime.reset(new AbsoluteTimeValue(now));
            m_ptsCounter = m_initialValue;
        }
        return m_ptsCounter;
    }

    virtual void setIdToUse(const int) {
        //Intentionally left blank
    }

    virtual void setInitialPtsValue(ABR_PTS_90_KHZ initVal){
        m_initialValue = initVal;
    }

//use if need to multiple LDPTS speed
    void setLdptsMultiplierToUse(double ldptsMultiplier) {
        m_ldptsMultiplier = ldptsMultiplier;
    }

    virtual ClockType::TypeId getType(){ return ClockType::SYSTEMCLOCKDRIVENPTS; }

private:
    ABR_PTS_90_KHZ m_ptsCounter;
    ABR_PTS_90_KHZ m_initialValue;
    double m_ldptsMultiplier;
    std::auto_ptr<AbsoluteTimeValue> m_lastTime;
};

#endif

