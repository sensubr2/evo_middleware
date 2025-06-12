/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef COMPONENTTESTS_SCRAMBLEDCONTENT_H
#define COMPONENTTESTS_SCRAMBLEDCONTENT_H

#include "ComponentTests.h"
#include "ComponentTestProxies.h"

namespace abr {

class ComponentTestsScrambledContent : public ComponentTests {
public:
    ComponentTestsScrambledContent();

protected:
    void CheckPreProcessingCalled();
};

} // namespace abr

#endif

