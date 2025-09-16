#ifndef _INCLUDE_TUPLE_HPP_
#define _INCLUDE_TUPLE_HPP_

#include <OutStream.hpp>
#include <InStream.hpp>

namespace NDS_NS {


    class Tuple_0 {
    public:
        Tuple_0() {}
    };


    template <class T1, class T2>
    class Tuple_2 {
    public:
        Tuple_2() {}

        Tuple_2(T1 t1, T2 t2)
            : _1_(t1), _2_(t2) {}

        T1& _1() { return _1_; }
        const T1& _1() const { return _1_; }
        T2& _2() { return _2_; }
        const T2& _2() const { return _2_; }

    protected:
        T1 _1_;
        T2 _2_;
    };

    template <class T1, class T2, class T3>
    class Tuple_3 : public Tuple_2<T1, Tuple_2<T2, T3> > {
    public:
        Tuple_3() {}
        Tuple_3(T1 t1, T2 t2, T3 t3)
            : Tuple_2<T1, Tuple_2<T2, T3> >(t1, Tuple_2<T2, T3>(t2, t3)) {}
        T2& _2() { return Tuple_2<T1, Tuple_2<T2, T3> >::_2()._1(); }
        const T2& _2() const  { return Tuple_2<T1, Tuple_2<T2, T3> >::_2()._1(); }
        T3& _3() { return Tuple_2<T1, Tuple_2<T2, T3> >::_2()._2(); }
        const T3& _3() const { return Tuple_2<T1, Tuple_2<T2, T3> >::_2()._2(); }
    };

    template <class T1, class T2, class T3, class T4>
    class Tuple_4 : public Tuple_3<T1, T2, Tuple_2<T3, T4> > {
    public:
        Tuple_4() {}
        Tuple_4(T1 t1, T2 t2, T3 t3, T4 t4)
            : Tuple_3<T1, T2, Tuple_2<T3, T4> >(t1, t2, Tuple_2<T3, T4>(t3, t4)) {}
        T3& _3() { return Tuple_3<T1, T2, Tuple_2<T3, T4> >::_3()._1(); }
        const T3& _3() const  { return Tuple_3<T1, T2, Tuple_2<T3, T4> >::_3()._1(); }
        T4& _4() { return Tuple_3<T1, T2, Tuple_2<T3, T4> >::_3()._2(); }
        const T4& _4() const { return Tuple_3<T1, T2, Tuple_2<T3, T4> >::_3()._2(); }
    };

	template <class T1, class T2, class T3, class T4, class T5>
	class Tuple_5 : public Tuple_4<T1, T2, T3, Tuple_2<T4, T5> > {
	public:
		Tuple_5() {}
		Tuple_5(T1 t1, T2 t2, T3 t3, T4 t4, T5 t5)
			: Tuple_4<T1, T2, T3, Tuple_2<T4, T5> >(t1, t2, t3, Tuple_2<T4, T5>(t4, t5)) {}
		T4& _4() { return Tuple_4<T1, T2, T3, Tuple_2<T4, T5> >::_4()._1(); }
		const T4& _4() const  { return Tuple_4<T1, T2, T3, Tuple_2<T4, T5> >::_4()._1(); }
		T5& _5() { return Tuple_4<T1, T2, T3, Tuple_2<T4, T5> >::_4()._2(); }
		const T5& _5() const { return Tuple_4<T1, T2, T3, Tuple_2<T4, T5> >::_4()._2(); }
	};

	template <class T1, class T2, class T3, class T4, class T5, class T6>
	class Tuple_6 : public Tuple_4<T1, T2, T3, Tuple_3<T4, T5, T6> > {
	public:
		Tuple_6() {}
		Tuple_6(T1 t1, T2 t2, T3 t3, T4 t4, T5 t5, T6 t6)
			: Tuple_4<T1, T2, T3, Tuple_3<T4, T5, T6> >(t1, t2, t3, Tuple_3<T4, T5, T6>(t4, t5, t6)) {}
		T4& _4() { return Tuple_4<T1, T2, T3, Tuple_3<T4, T5, T6> >::_4()._1(); }
		const T4& _4() const  { return Tuple_4<T1, T2, T3, Tuple_3<T4, T5, T6> >::_4()._1(); }
		T5& _5() { return Tuple_4<T1, T2, T3, Tuple_3<T4, T5, T6> >::_4()._2(); }
		const T5& _5() const { return Tuple_4<T1, T2, T3, Tuple_3<T4, T5, T6> >::_4()._2(); }
		T5& _6() { return Tuple_4<T1, T2, T3, Tuple_3<T4, T5, T6> >::_4()._3(); }
		const T5& _6() const { return Tuple_4<T1, T2, T3, Tuple_3<T4, T5, T6> >::_4()._3(); }
	};

	template <class T1, class T2, class T3, class T4, class T5, class T6, class T7>
	class Tuple_7 : public Tuple_5<T1, T2, T3, T4, Tuple_3<T5, T6, T7> > {
	public:
		Tuple_7() {}
		Tuple_7(T1 t1, T2 t2, T3 t3, T4 t4, T5 t5, T6 t6, T7 t7)
			: Tuple_5<T1, T2, T3, T4, Tuple_3<T5, T6, T7> >(t1, t2, t3, t4, Tuple_3<T5, T6, T7>(t5, t6, t7)) {}
		T4& _4() { return Tuple_5<T1, T2, T3, T4, Tuple_3<T5, T6, T7> >::_4(); }
		const T4& _4() const  { return Tuple_5<T1, T2, T3, T4, Tuple_3<T5, T6, T7> >::_4(); }
		T5& _5() { return Tuple_5<T1, T2, T3, T4, Tuple_3<T5, T6, T7> >::_5()._1(); }
		const T5& _5() const { return Tuple_5<T1, T2, T3, T4, Tuple_3<T5, T6, T7> >::_5()._1(); }
		T6& _6() { return Tuple_5<T1, T2, T3, T4, Tuple_3<T5, T6, T7> >::_5()._2(); }
		const T6& _6() const { return Tuple_5<T1, T2, T3, T4, Tuple_3<T5, T6, T7> >::_5()._2(); }
		T7& _7() { return Tuple_5<T1, T2, T3, T4, Tuple_3<T5, T6, T7> >::_5()._3(); }
		const T7& _7() const { return Tuple_5<T1, T2, T3, T4, Tuple_3<T5, T6, T7> >::_5()._3(); }
	};

	inline Tuple_0 makeTuple() {
        return Tuple_0();
    }

    template <class T1, class T2>
    Tuple_2<T1, T2> makeTuple(T1 t1, T2 t2) {
        return Tuple_2<T1, T2>(t1, t2);
    }

    template <class T1, class T2, class T3>
    Tuple_3<T1, T2, T3> makeTuple(T1 t1, T2 t2, T3 t3) {
        return Tuple_3<T1, T2, T3>(t1, t2, t3);
    }

	template <class T1, class T2, class T3, class T4>
	Tuple_4<T1, T2, T3, T4> makeTuple(T1 t1, T2 t2, T3 t3, T4 t4) {
		return Tuple_4<T1, T2, T3, T4>(t1, t2, t3, t4);
	}

	template <class T1, class T2, class T3, class T4, class T5>
	Tuple_5<T1, T2, T3, T4, T5> makeTuple(T1 t1, T2 t2, T3 t3, T4 t4, T5 t5) {
		return Tuple_5<T1, T2, T3, T4, T5>(t1, t2, t3, t4, t5);
	}

	template <class T1, class T2, class T3, class T4, class T5, class T6>
	Tuple_6<T1, T2, T3, T4, T5, T6> makeTuple(T1 t1, T2 t2, T3 t3, T4 t4, T5 t5, T6 t6) {
		return Tuple_6<T1, T2, T3, T4, T5, T6>(t1, t2, t3, t4, t5, t6);
	}

	template <class T1, class T2, class T3, class T4, class T5, class T6, class T7>
	Tuple_7<T1, T2, T3, T4, T5, T6, T7> makeTuple(T1 t1, T2 t2, T3 t3, T4 t4, T5 t5, T6 t6, T7 t7) {
		return Tuple_7<T1, T2, T3, T4, T5, T6, T7>(t1, t2, t3, t4, t5, t6, t7);
	}

	inline InStream& operator>>(InStream& is, Tuple_0& dummy) {
        return is;
    }

    inline OutStream& operator<<(OutStream& os, const Tuple_0& dummy) {
        return os;
    }


    template <class T1, class T2>
    inline InStream& operator>>(InStream& is, Tuple_2<T1, T2>& tuple) {
        return is >> tuple._1() >> tuple._2();
    }

    template <class T1, class T2>
    inline OutStream& operator<<(OutStream& os, const Tuple_2<T1, T2>& tuple) {
        return os << tuple._1() << tuple._2();
    }



}

#endif /* _INCLUDE_TUPLE_HPP_ */
