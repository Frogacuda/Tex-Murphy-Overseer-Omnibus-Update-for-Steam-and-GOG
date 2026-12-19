// Compile separately for IA32 to exercise the same x87 library calls as
// the fixed-layout game methods. The other translation unit calls the CRT through pointers.
#include <cmath>

void checkGameMath(double x, double* values) {
    values[0] = std::sin(x);
    values[1] = std::cos(x);
    values[2] = std::tan(x);
    values[3] = std::atan(x);
    values[4] = std::sqrt(std::abs(x));
}

// Cross a real C++ frame with an external callback. /EHs permits the
// exception to propagate back through the caller's cleanup handlers.
void checkGameFrame(void (*callback)(), int& cleanups) {
    struct Cleanup {
        int& count;
        ~Cleanup() { ++count; }
    } guard{cleanups};
    callback();
}
