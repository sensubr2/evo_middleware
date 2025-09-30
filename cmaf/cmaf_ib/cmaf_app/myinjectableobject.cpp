/*
 * Copyright Synamedia, All rights reserved
 */

#include "myinjectableobject.h"

MyInjectableObject::MyInjectableObject()
    : AbstractInjectable("__cisco_MyTestObject__")
{
}

MyInjectableObject::~MyInjectableObject()
{
}

QString MyInjectableObject::getPortalList()
{
    return "http://myportal1.com http://otherportal http://thisisatestportalurl";
}
