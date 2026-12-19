template <class Impl, class Interface> struct Object : Interface
{
    const GUID iid;
    std::atomic<ULONG> refs{1};
    explicit Object(GUID id) : iid(id)
    {
    }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id, void **result) override
    {
        if (!result)
            return E_POINTER;
        *result = nullptr;
        if (id != IID_IUnknown && id != iid)
            return E_NOINTERFACE;
        *result = static_cast<Interface *>(this);
        AddRef();
        return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override
    {
        return ++refs;
    }
    ULONG STDMETHODCALLTYPE Release() override
    {
        ULONG n = --refs;
        if (!n)
            delete static_cast<Impl *>(this);
        return n;
    }
};
struct Engine final : Object<Engine, Environment>
{
    Output out;
    Engine() : Object(engineApi)
    {
        trace("Overseer audio session");
    }
    HRESULT STDMETHODCALLTYPE configure(const DWORD *data) override
    {
        if (!data || data[0] != 20)
            return E_INVALIDARG;
        // The game's environment packet requests default spatial settings.
        trace("environment options %lu", data[1]);
        return S_OK;
    }
};
struct Client
{
    Engine *engine = nullptr;
    bool attach(IUnknown *parent)
    {
        if (!parent || engine)
            return false;
        Environment *e = nullptr;
        if (FAILED(parent->QueryInterface(engineApi, reinterpret_cast<void **>(&e))))
            return false;
        engine = static_cast<Engine *>(e);
        return true;
    }
    ~Client()
    {
        if (engine)
            engine->Release();
    }
};
using Guard = std::lock_guard<std::mutex>;
struct Ear final : Object<Ear, Receiver>, Client
{
    Ear() : Object(listenerApi)
    {
    }
    HRESULT STDMETHODCALLTYPE open(const DWORD *spec, IUnknown *parent) override
    {
        if (!spec || *spec != 16 || !attach(parent))
            return E_INVALIDARG;
        return engine->out.start() ? S_OK : E_FAIL;
    }
    HRESULT STDMETHODCALLTYPE orient(const Vec *forward, const Vec *up) override
    {
        if (!engine || !forward || !up)
            return E_INVALIDARG;
        Guard g(engine->out.lock);
        auto &l = engine->out.mixer.listener;
        l.forward = *forward;
        l.up = *up;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE move(const Vec *p) override
    {
        if (!engine || !p)
            return E_INVALIDARG;
        Guard g(engine->out.lock);
        engine->out.mixer.listener.position = *p;
        return S_OK;
    }
    HRESULT setConnected(bool value)
    {
        if (!engine)
            return E_UNEXPECTED;
        Guard g(engine->out.lock);
        engine->out.mixer.connected = value;
        if (!value)
            engine->out.mixer.clearRoom();
        trace("listener connected %d", value);
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE connect() override
    {
        return setConnected(true);
    }
    HRESULT STDMETHODCALLTYPE disconnect() override
    {
        return setConnected(false);
    }
};
