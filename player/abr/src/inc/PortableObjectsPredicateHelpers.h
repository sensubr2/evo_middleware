/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef PORTABLEOBJECTSPREDICATEHELPERS_H
#define PORTABLEOBJECTSPREDICATEHELPERS_H

namespace abr {

namespace porting {
    
/**
 * general base class for condition variable predicates
 * should return true when the condition is fulfilled 
 * or false if the condition variable should continue waiting
 */
struct ConditionPredicate {
    // interface class used for local class definitions to allow template expansion to operate on ConditionPredicate type
    struct Predicate {
        Predicate() {}
        virtual bool operator()() = 0;
    };

    explicit ConditionPredicate(Predicate& predicate) : m_predicate(predicate) {}
    ~ConditionPredicate() {}

    bool operator()() { return m_predicate(); }
private:
    Predicate& m_predicate;
};

/**
 * Helper for condition variable waiting for a boolean to be set to true
 */
struct TrueBooleanPredicate {
    const bool& m_pred;
    explicit TrueBooleanPredicate(const bool& pred) : m_pred(pred) {}
    bool operator()() const {
        return m_pred;
    }
};

/**
 * Helper for condition variable waiting for a boolean to be set to true
 */
inline TrueBooleanPredicate make_until_true(const bool& value) { return TrueBooleanPredicate(value); }

/**
 * Helper for condition variable waiting for a boolean to be set to false
 */
struct FalseBooleanPredicate {
    const bool& m_pred;
    explicit FalseBooleanPredicate(const bool& pred) : m_pred(pred) {}
    bool operator()() const{
        return !m_pred;
    }
};

/**
 * Helper for condition variable waiting for a boolean to be set to false
 */
inline FalseBooleanPredicate make_until_false(const bool& value) { return FalseBooleanPredicate(value); }

/**
 * Helper for condition variable waiting for a container to be empty
 */
template<typename T>
struct ContainerEmptyPredicate {
    const T& m_container;
    explicit ContainerEmptyPredicate(const T& container): m_container(container) {}
    bool operator()() const {
        return m_container.empty();
    }
};

/**
 * Helper for condition variable waiting for a container to be empty
 */
template<typename T>
ContainerEmptyPredicate<T> make_until_empty(const T& container) { return ContainerEmptyPredicate<T>(container); }

/**
 * Helper for condition variable waiting for a container to be not empty
 */
template<typename T>
struct ContainerNotEmptyPredicate {
    const T& m_container;
    explicit ContainerNotEmptyPredicate(const T& container ): m_container(container) {}
    bool operator()() const {
        return !m_container.empty();
    }
};

/**
 * Helper for condition variable waiting for a container to be not empty
 */
template<typename T>
ContainerNotEmptyPredicate<T> make_until_not_empty(const T& container) { return ContainerNotEmptyPredicate<T>(container); }

} // namespace porting
} // namespace abr

#endif // PORTABLEOBJECTSPREDICATEHELPERS_H
