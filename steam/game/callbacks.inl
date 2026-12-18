// These entries are called by the fixed dispatch tables and direct callbacks.
// An override that deliberately ignores an event must still pop its arguments.
// Share the default behavior by signature while retaining each entry address.
extern "C" void ignoreCallback() {}

class DefaultCallback {
public:
    void Ignore();
    void Ignore(int);
    void Ignore(int, int);
    void Ignore(int, int, int);
    void Ignore(int, int, int, int);
    int Unhandled();
    int Unhandled(int);
    int Unhandled(int, int);
    int Unhandled(int, int, int);
    int Unhandled(int, int, int, int);
};

void DefaultCallback::Ignore() {}
void DefaultCallback::Ignore(int) {}
void DefaultCallback::Ignore(int, int) {}
void DefaultCallback::Ignore(int, int, int) {}
void DefaultCallback::Ignore(int, int, int, int) {}
int DefaultCallback::Unhandled() { return 0; }
int DefaultCallback::Unhandled(int) { return 0; }
int DefaultCallback::Unhandled(int, int) { return 0; }
int DefaultCallback::Unhandled(int, int, int) { return 0; }
int DefaultCallback::Unhandled(int, int, int, int) { return 0; }
