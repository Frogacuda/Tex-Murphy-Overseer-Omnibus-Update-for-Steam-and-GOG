struct TrackedPointer { void move(int,int); };
static __forceinline int classifyInput(const QueuedMessage* msg,bool cancel)
{
    if (!msg) return 1002;
    unsigned id=msg->header.message;
    if (id==0x200) {
        reinterpret_cast<TrackedPointer*>(windowManager->pointer())->move(msg->data&65535,msg->data>>16);
        return 0x8001;
    }
    if (cancel && id==0x101 && (msg->parameter==27 || msg->parameter==32)) return 0x8002;
    if (id>=0x100 && id<=0x102) return 0x8001;
    // Cancelable playback passes right-button release to the window.
    if (id>=0x201 && id<=0x206 && (!cancel || id!=0x205)) return 0x8001;
    return 0x8000;
}
extern "C" {
    int trackedInput(QueuedMessage* msg) { return classifyInput(msg,false); }
    int cancelInput(QueuedMessage* msg) { return classifyInput(msg,true); }
    int pumpCancelable(int limit)
    {
        QueuedMessage msg;
        do {
            if (!peekInput(&msg,0,0,0,0) || !getQueued(&msg,0,0,0)) break;
            int action=cancelInput(&msg);
            if (action==0x8002) return -1;
            if (action==0x8000) {
                translateQueued(&msg);
                dispatchQueued(&msg);
            }
        } while (limit<0 || --limit>0);
        return 0;
    }
}
