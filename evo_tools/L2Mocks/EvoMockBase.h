#ifndef EVO_MOCK_BASE_HEADER
#define EVO_MOCK_BASE_HEADER

/*
* EvoMockBase is a simple, abstract base class and serves as a common ancestor for all mock classes.
* The key element is its virtual destructor, virtual ~EvoMockBase() {}.,crucial for proper cleanup of dynamically allocated resources within mock objects,
* even if the exact type of the mock is only known at runtime. Without virtual,
* destructors of derived classes wouldn't be called correctly, potentially leading to memory leaks.
*/
class EvoMockBase
{
    public:
        virtual ~EvoMockBase() {}
};

/*
* class EvoModuleMock inherits virtually from EvoMockBase.which allows storing mocks in the singleton
* and prevents the "diamond problem" in multiple inheritance scenarios.
* If another class inherits from multiple classes that themselves inherit from EvoMockBase, virtual inheritance ensures only one instance of EvoMockBase exists in the inheritance chain.
* This is essential for the singleton pattern employed by the fixture. This class likely serves as a more specific base class for module-related mocks.
* It's a structural element, not adding any functionality itself.
*/
class EvoModuleMock
    : public virtual EvoMockBase
{
};

/* _evo_moduleMocks is a static member variable of type std::unique_ptr<EvoMockBase>. It acts as a singleton, holding a single instance of a mock object at any given time during a test run.
* The use of std::unique_ptr guarantees automatic memory management and prevents leaks.*/

inline std::unique_ptr<EvoMockBase> _evo_moduleMocks;

/*
* EvoBaseFixture is a template class that inherits from ::testing::Test (Google Test's base test fixture class).
* Its template parameter T specifies the type of the mock object to be used.
* The constructor creates a new instance of T using _evo_moduleMocks.reset(new T);,
* and the destructor cleans up the mock object. This ensures that a fresh mock is available for each test.
*/
template<typename T>
class EvoBaseFixture : public ::testing::Test
{
    public:
    EvoBaseFixture()
    {
        _evo_moduleMocks.reset(new T);
    }
    virtual ~EvoBaseFixture()
    {
        _evo_moduleMocks.reset();
    }
};

/*
*GetInstance() is a template function that safely retrieves a reference to the currently active mock object.
*It uses dynamic_cast<T*>(_evo_moduleMocks.get()) to perform a runtime type check and cast to return instance of expected type.
*If the cast fails (meaning the object isn't of the expected type T), it throws a std::runtime_error, indicating a configuration problem in the test setup.
*/
template<typename T>
static T& GetInstance()
{
    auto ptr = dynamic_cast<T*>(_evo_moduleMocks.get());
    if (ptr == nullptr)
    {
        auto err = "The test fixture does not provide a mock object of type \"" + std::string(typeid(T).name()) + "\"";
        throw std::runtime_error(err.c_str());
    }
    return *ptr;
}

#endif // EVO_MOCK_BASE_HEADER

