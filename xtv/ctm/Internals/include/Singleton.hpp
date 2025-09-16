#ifndef _INCLUDE_SINGELTON_HPP_
#define _INCLUDE_SINGELTON_HPP_

namespace NDS_NS {

    template <class T>
    class Singleton : public T {
    public:
        static Singleton* getInstance() {
            static Singleton inst;
            return &inst;
        }

    protected:
        Singleton() {}

    private:
        Singleton(const Singleton& other) {}
        Singleton& operator=(const Singleton& other) {
            return *this;
        }
    };

}

#endif /* _INCLUDE_SINGELTON_HPP_ */
