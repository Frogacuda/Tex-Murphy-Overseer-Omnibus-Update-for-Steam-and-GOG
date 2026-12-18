extern "C" {
// The fixed callers supply cdecl callbacks at their shared entry addresses.
extern char exitSequenceAddress, exitClipAddress, exitPlayerAddress;
int registerSequenceExit() { return registerExit(&exitSequenceAddress); }
int registerClipExit() { return registerExit(&exitClipAddress); }
int registerPlayerExit() { return registerExit(&exitPlayerAddress); }

extern unsigned char exitSequenceView[];
void shutdownSequence() { reinterpret_cast<MovieSequenceView*>(exitSequenceView)->MovieSequenceView::~MovieSequenceView(); }
#pragma optimize("", off)
void shutdownPlayer() { reinterpret_cast<StartupObject55B718*>(&playerStorage)->StartupObject55B718::~StartupObject55B718(); }

#pragma optimize("", on)

}
