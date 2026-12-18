struct DeviceCriterion { int type; const char *name; int weight; };

extern "C" int __fastcall ScoreDeviceCandidate(P, void *, P device, const DeviceCriterion *rules, int count)
{
    if (!device) return 0;
    auto matches = [&](const char *name) {
        return !game<int(__cdecl *)(P, const char *)>(0x519a10)(device+4, name);
    };
    int total = 0;
    for (int i = 0; i < count; ++i) {
        const auto &rule = rules[i];
        bool match;
        switch (rule.type) {
        case 1: match = !at<int>(device, 0); break;
        case 2: match = at<int>(device, 0) != 0; break;
        case 3:
            match = at<int>(device, 0x202) != 0;
            if (match && !(device[0x206] & 1)) continue;
            break;
        case 100:
            if (!rule.name) continue;
            match = matches(rule.name);
            break;
        case 101:
            match = matches(game<const char *>(0x55ec18)) ||
                    matches(game<const char *>(0x55ec20)) ||
                    matches(game<const char *>(0x55ec24));
            break;
        default: continue;
        }
        if (!match && rule.weight < 0) return 0;
        if (match && rule.weight > 0) total += rule.weight;
    }
    return total;
}
