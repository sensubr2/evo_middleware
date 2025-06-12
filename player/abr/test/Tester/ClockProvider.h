#ifndef CLOCKPROVIDER_H
#define CLOCKPROVIDER_H

struct ClockType {

       enum TypeId{
             STREAMPCRDRIVENPTS,
             SYSTEMCLOCKDRIVENPTS
             };
};

class ClockProvider {
public:
    virtual ~ClockProvider() {}
    virtual ABR_PTS_90_KHZ lastDisplayedPts() = 0;
    /**
     * Allow a test to override the default ID (which is zero).
     */
    virtual void setIdToUse(const int id) = 0;

    virtual void setInitialPtsValue(ABR_PTS_90_KHZ initVal) = 0;

    virtual ClockType::TypeId getType() = 0;
};

#endif

