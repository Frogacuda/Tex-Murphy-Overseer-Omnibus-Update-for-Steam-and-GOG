struct Channel final : Object<Channel, Emitter>, Client
{
    int id = -1;
    Voice *v = nullptr;
    unsigned submitted = 0;
    unsigned firstPacket = Completions::capacity;
    // The mixer borrows each packet until it signals the slot. R03.008
    // expands to 8228 bytes, beyond the old in-record buffers.
    int16_t packets[packetsPerCue][sqsh::pcmBytes / sizeof(int16_t)];
    Channel() : Object(emitterApi)
    {
    }
    ~Channel()
    {
        if (!v)
            return;
        Guard g(engine->out.lock);
        v->flush(nullptr);
        *v = Voice{};
        engine->out.allocated[id] = false;
    }
    HRESULT STDMETHODCALLTYPE open(const Stream *info, IUnknown *parent) override
    {
        if (!info || info->size != sizeof(Stream) || !info->format)
            return E_INVALIDARG;
        auto &f = *info->format;
        if (f.wf.wFormatTag != WAVE_FORMAT_PCM || f.wf.nChannels != 1 || f.wf.nSamplesPerSec != sourceRate ||
            f.wBitsPerSample != 16 || f.wf.nBlockAlign != 2)
            return E_INVALIDARG;
        if (!attach(parent))
            return E_INVALIDARG;
        auto &o = engine->out;
        Guard g(o.lock);
        for (int i = 0; i < voiceCount * profiles; ++i)
            if (!o.allocated[i])
            {
                o.allocated[i] = true;
                id = i;
                v = &o.mixer.voices[i];
                // The client selects flat, spatial or directional playback.
                v->source.spatial = info->flags != 15;
                v->source.directional = info->flags == 1;
                trace("emitter %d profile %lu", id, info->flags);
                return S_OK;
            }
        return E_OUTOFMEMORY;
    }
    HRESULT STDMETHODCALLTYPE getLevel(Level *x) override
    {
        if (!v || !x || x->size != sizeof(Level))
            return E_INVALIDARG;
        Guard g(engine->out.lock);
        x->model = v->source.model;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE setLevel(const Level *x) override
    {
        if (!v || !x || x->size != sizeof(Level))
            return E_INVALIDARG;
        Guard g(engine->out.lock);
        v->source.model = x->model;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE mute(BOOL b) override
    {
        if (!v)
            return E_UNEXPECTED;
        Guard g(engine->out.lock);
        v->muted = b != FALSE;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE move(const Vec *p) override
    {
        if (!v || !p)
            return E_INVALIDARG;
        Guard g(engine->out.lock);
        v->source.position = *p;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE face(const Vec *p) override
    {
        if (!v || !p)
            return E_INVALIDARG;
        Guard g(engine->out.lock);
        v->source.direction = *p;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE status(Position *x) override
    {
        if (!v || !x || x->size != sizeof(Position))
            return E_INVALIDARG;
        Guard g(engine->out.lock);
        *x = {sizeof(Position), v->pending() ? 1u : 0u, float(v->seconds()), 0, 0, v->muted ? 0 : v->source.model.gain};
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE flush() override
    {
        if (!v)
            return E_UNEXPECTED;
        Guard g(engine->out.lock);
        // Cancel both released and still-playing packets before slot reuse.
        for (unsigned i = 0; i < packetsPerCue; ++i)
            engine->out.mixer.completed.cancel(firstPacket+i);
        v->flush(nullptr);
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE submit(const Clip *b) override
    {
        if (!v || !b || b->size != sizeof(Clip) || !b->pcm || (b->bytes & 1) || b->bytes > sqsh::pcmBytes)
            return E_INVALIDARG;
        return enqueue(*b,Completions::capacity);
    }
    HRESULT enqueue(const Clip &clip, unsigned ticket)
    {
        const Clip *b = &clip;
        Guard g(engine->out.lock);
        auto &ready = engine->out.mixer.completed;
        ready.cancel(ticket);
        if (!b->bytes) {
            if (b->signal) notify(b->signal);
            bool idle = ready.empty();
            ready.publish(ticket);
            if (idle && !ready.empty()) SetEvent(engine->out.refillWake);
            return S_OK;
        }
        if (b->signal) ResetEvent(b->signal);
        if (!v->submit({b->pcm, b->bytes / 2, b->signal, ticket}))
        {
            trace("queue full %d", id);
            return E_FAIL;
        }
        if (++submitted <= 2)
        {
            auto &s = v->source;
            auto &m = s.model;
            auto &l = engine->out.mixer.listener;
            trace("emitter %d bytes=%lu level=%.3f inner(B,F)=%g,%g outer(B,F)=%g,%g pos=%g,%g,%g dir=%g,%g,%g "
                  "listener=%g,%g,%g forward=%g,%g,%g",
                  id, b->bytes, m.gain, m.nearBack, m.nearFront, m.farBack, m.farFront, s.position.x, s.position.y,
                  s.position.z, s.direction.x, s.direction.y, s.direction.z, l.position.x, l.position.y, l.position.z,
                  l.forward.x, l.forward.y, l.forward.z);
        }
        return S_OK;
    }
};

// Both profiles are created by OpenProfiles. The game holds their
// Emitter subobjects, while host code can use the concrete channel.
static Channel *channelFor(void *profile)
{
    return static_cast<Channel *>(static_cast<Emitter *>(profile));
}
