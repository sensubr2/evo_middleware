#ifndef ZEROFILL_H
#define ZEROFILL_H

template<typename T>
void zeroFill(T &v) {
    char *zeroFill = reinterpret_cast<char*>(&v);
    std::fill(zeroFill, zeroFill + sizeof(T), 0);
}

#endif
