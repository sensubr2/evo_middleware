/*
 * Copyright (c) Synamedia. All rights reserved
 */

#ifndef ISSAME_H
#define ISSAME_H

namespace abr {

template<class T, class U>
struct is_same {
    enum { value = 0};
};

template <class T>
struct is_same<T, T> {
    enum { value = 1};
};

}

#endif
