extern "C" DWORD WINAPI AudioRefill(void *context)
try
{
    auto mixer = static_cast<Record>(context);
    auto &session = *static_cast<Session*>(context);
    auto &output = session.engine->out;
    HANDLE waits[] = {session.shutdown, output.refillWake};
    bool more = false;
    for (;;)
    {
        if (!more) {
            if (WaitForMultipleObjects(2, waits, FALSE, INFINITE) != WAIT_OBJECT_0 + 1) return 0;
        } else if (WaitForSingleObject(session.shutdown, 0) != WAIT_TIMEOUT) return 0;

        // Claim under the playback lock. Stop/restart cancels old tickets
        // under the same lock before a worker can see the new owner.
        PlaybackLock guard(mixer);
        int index, slot;
        cues::Slot *cue;
        bool pending;
        {
            Guard outputLock(output.lock);
            auto ticket = output.mixer.completed.take();
            more = !output.mixer.completed.empty();
            if (ticket >= Completions::capacity) continue;
            index = ticket / packetsPerCue;
            slot = ticket % packetsPerCue;
            cue = reinterpret_cast<cues::Slot*>(session.slots[index]);
            if (!cue || cue->state != cues::playing || !cue->active) continue;
            pending = channelFor(cue->active)->v->pending() != 0;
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
