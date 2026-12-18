// These nonvirtual declarations describe calls into the fixed game code.
// The linker uses the destructor address for the concrete class at each site.
struct ObjectLifetime {
    void destroy();
    void* dispose(unsigned flags);
};
extern "C" void releaseStorage(void* object);
