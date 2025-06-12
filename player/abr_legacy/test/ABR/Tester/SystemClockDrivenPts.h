#ifndef SYSTEMCLOCKDRIVENPTS_H
#define SYSTEMCLOCKDRIVENPTS_H

#include "ABR.h"
#include "ClockProvider.h"

#include <memory>

class SystemClockDrivenPts : public ClockProvider {
public:
    SystemClockDrivenPts() : m_ptsCounter(ABR_PTS_90_KHZ_UNDEFINED) {
    }

    virtual ABR_PTS_90_KHZ lastDisplayedPts() {
        static abr::SystemCounter sc(0);
        unsigned long now = sc.get();
        if (m_lastTime.get()) {
            if (m_ptsCounter != ABR_PTS_90_KHZ_UNDEFINED) {
                m_ptsCounter += (now - *m_lastTime) * 90;
            }
            *m_lastTime = now;
        } else {
            m_lastTime.reset(new unsigned long(now));
            m_ptsCounter = 0;
        }
        return m_ptsCounter;
    }

private:
    ABR_PTS_90_KHZ m_ptsCounter;
    std::auto_ptr<unsigned long> m_lastTime;
};

class SystemClockDrivenPtsSSPK : public ClockProvider {
public:
    SystemClockDrivenPtsSSPK() : 
        sc(0),
        m_lastDisplayPts(0), 
        m_lastStartTime(0),
        m_clockIsRunning(false) {
    }

    virtual ABR_PTS_90_KHZ lastDisplayedPts() {
        
        ABR_PTS_90_KHZ result;
        
        // If the clock is stopped just return the last pts we processed
        if (!m_clockIsRunning) {
            result = m_lastDisplayPts;
        }
        
        // Otherwise fabricate a pts from the last start time & the system clock
        else {
            ABR_PTS_90_KHZ now = sc.get() * 90;
            result = m_lastDisplayPts + (now - m_lastStartTime);
        }
        
        return result;
    }
    
    void RenderDataPlay(ABR_PTS_90_KHZ firstDisplayPts) {
        m_lastStartTime = sc.get() * 90;
        m_lastDisplayPts = firstDisplayPts;
        m_clockIsRunning = true;
    }

    void RenderDataStop(ABR_PTS_90_KHZ lastDisplayPts) {
        m_lastDisplayPts = lastDisplayPts;
        m_clockIsRunning = false;
    }

private:
    
    abr::SystemCounter sc;
    ABR_PTS_90_KHZ m_lastDisplayPts;
    ABR_PTS_90_KHZ m_lastStartTime;
    bool m_clockIsRunning;
};

#endif

