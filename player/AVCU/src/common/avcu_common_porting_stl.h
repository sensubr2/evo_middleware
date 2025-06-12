#ifndef AVCU_COMMON_PORTING_STL_H_
#define AVCU_COMMON_PORTING_STL_H_

#include <cstring>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <list>
#include <utility>


namespace avcu {
    namespace porting {
        using std::string;
        using std::stringstream;
        using std::strcmp;
        using std::vector;
        using std::map;
        using std::memcpy;
        using std::memset;
        using std::list;
        using std::pair;
        using std::make_pair;
        using std::min;
        using std::max;
    }
}

#endif

