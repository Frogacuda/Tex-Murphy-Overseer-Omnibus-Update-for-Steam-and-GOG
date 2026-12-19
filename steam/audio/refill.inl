extern "C" DWORD WINAPI AudioRefill(void *context)
try
{
    auto mixer = static_cast<Record>(context);
    auto &session = *static_cast<Session*>(context);
    auto &events = session.events;
    for (;;)
    {
        DWORD event = WaitForMultipleObjects(shutdownEvent + 1, events, FALSE, INFINITE);
        if (event >= shutdownEvent)
            return 0;
        if (event >= packetEvents)
            continue;
        PlaybackLock guard(mixer);
        int index = event / packetsPerCue, slot = event % packetsPerCue;
        auto *cue = reinterpret_cast<cues::Slot*>(session.slots[index]);
        if (!cue || cue->state != cues::playing)
            continue;
        auto channel = static_cast<Channel *>(static_cast<Emitter *>(cue->active));
        bool pending;
        {
            Guard output(channel->engine->out.lock);
            // A stop and restart may have overtaken this wake-up.
            if (channel->v->owns(events[event]))
                continue;
            pending = channel->v->pending() != 0;
        }
        auto &offset = cue->cursor;
        auto &remaining = cue->remaining;
        auto action = nextPacket(offset, cue->length, index == cues::speech,
                                 cue->loops, remaining, pending);
        if (action == PacketAction::drain)
            continue;
        if (action == PacketAction::repeat)
        {
            offset = 0;
            trace("loop %d slot %d queued %d", index, slot, int(pending));
        }
        if (action != PacketAction::finish)
        {
            queuePacket(reinterpret_cast<Record>(cue), slot, index == cues::speech);
            continue;
        }
        game<Control>(audioEntry::stop)(mixer, index);
        if (index != cues::speech)
        {
            int next = cue->next;
            if (next != -1)
                reinterpret_cast<cues::Bank *>(mixer)->start(next, CueOps{mixer});
            if (cue->flags & 1)
                cue->state = cues::closed;
        }
    }
}
OV_FAILURE(0)
