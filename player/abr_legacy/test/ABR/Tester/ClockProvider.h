#ifndef CLOCKPROVIDER_H
#define CLOCKPROVIDER_H

class ClockProvider {
public:
    virtual ~ClockProvider() {}
    virtual ABR_PTS_90_KHZ lastDisplayedPts() = 0;
};

#endif

