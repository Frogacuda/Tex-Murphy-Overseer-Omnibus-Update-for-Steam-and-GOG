extern "C" DWORD WINAPI AudioRefill(void *context)
try
{
    auto mixer = static_cast<Record>(context);
    auto events = reinterpret_cast<HANDLE *>(mixer + 0x4c);
    for (;;)
    {
        DWORD event = WaitForMultipleObjects(34, events, FALSE, INFINITE);
        if (event >= 33)
            return 0;
        if (event >= 22)
            continue;
        PlaybackLock guard(mixer);
        int index = event / 2, slot = event & 1;
        Record cue = field<Record>(mixer, 0xc + index * 4);
        if (!cue || field<int>(cue, 0x40a4) != 1)
            continue;
        auto channel = static_cast<Channel *>(field<Emitter *>(cue, 0x40c8));
        bool pending;
        {
            Guard output(channel->engine->out.lock);
            // A stop and restart may have overtaken this wake-up.
            if (channel->v->owns(events[event]))
                continue;
            pending = channel->v->pending() != 0;
        }
        auto &offset = field<unsigned>(cue, 0x38);
        auto &remaining = field<int>(cue, 0x44);
        auto action = nextPacket(offset, field<unsigned>(cue, 0x34), index == 10,
                                 field<int>(cue, 0x40), remaining, pending);
        if (action == PacketAction::drain)
            continue;
        if (action == PacketAction::repeat)
        {
            offset = 0;
            trace("loop %d slot %d queued %d", index, slot, int(pending));
        }
        if (action != PacketAction::finish)
        {
            queuePacket(cue, slot, index == 10);
            continue;
        }
        client<Control>(0x4f258e)(mixer, index);
        if (index != 10)
        {
            int next = field<int>(cue, 0x48);
            if (next != -1)
                reinterpret_cast<cues::Bank *>(mixer)->start(next, CueOps{mixer});
            if (field<unsigned>(cue, 0x30) & 1)
                field<int>(cue, 0x40a4) = 3;
        }
    }
}
OV_FAILURE(0)
