namespace puzzleRules {
using views::invoke;
using views::dispatch;
using raster::Region;

extern "C" void __fastcall LoadTurnLabels(P self, void *)
{
    P next = self + 0x1403;
    auto add = [&](int offset, int id, int size) {
        at<P>(self, offset) = next;
        invoke(gameEntry::getString, gameAbi::slot(gameSlot::resources), id, next, size);
        next += strlen(reinterpret_cast<char *>(next)) + 1;
    };
    add(0x1537, 400, 7);
    add(0x152f, 401, 40);
    add(0x1533, 402, 40);
    for (int i = 0; i < 17; ++i) add(0x153b + 4*i, 403+i, 10);
}

extern "C" void __fastcall ReplayBoardMove(P self, void *)
{
    int &index = at<int>(self, 0x13e7);
    if (index < 0) return;
    for (int offset : {0x13eb, 0x13f7}) {
        P &tile = at<P>(self, offset);
        if (!tile) continue;
        int &x = at<int>(self, offset+4), &y = at<int>(self, offset+8);
        dispatch(self, 0xf4, tile, at<int>(tile, 8)+at<int>(self, 0x14),
            at<int>(tile, 12)+at<int>(self, 0x18));
        dispatch(self, 0x5c, x, y);
        invoke(0x431810, self, x, y);
        tile = nullptr;
    }
    self[0x1357+index] = 1;
    invoke(0x40a5c0, self, index, 1);
    index = -1;
}

extern "C" void __fastcall DropDomino(P self, void *, int x, int y)
{
    P tile = at<P>(self, 0x544);
    invoke(0x433b55, self, x, y);
    if (tile) {
        invoke(0x41714e, self, 0);
        if (memchr(self+0x120b, at<int>(tile, 0), 40)) {
            auto &box = at<Region>(tile, 8);
            int row = (box.top-110)/60, col = (box.left-110)/60;
            bool horizontal = abs(box.bottom-box.top)+1 == 60;
            if (!invoke<int>(horizontal ? 0x416cec : 0x417028, self, tile, row, col))
                invoke(gameEntry::highlightDomino, self, tile, 0);
        }
    }
    P marker = self + 0x800;
    if (at<P>(self, 0x109c) != marker) {
        invoke(0x435dae, self, marker);
        invoke(0x432d6b, self, marker);
        RefreshBoardPiece(self, nullptr, marker);
    }
}

extern "C" int __fastcall CheckDominoRow(P self, void *)
{
    invoke(0x41714e, self, 0);
    if (memcmp(self+0x1233, game<P>(0x53aa58), 5)) {
        invoke(0x417a97, self);
        return 0;
    }
    unsigned seen = 0;
    for (int col = 0; col < 5; ++col) {
        int id = at<signed char>(self, 0x120b+col);
        if (id == 99 || id < 0) continue;
        unsigned bit = 1u << (id & 31);
        if (seen & bit) continue;
        P tile = self + 0x548 + 58*id;
        if (abs(at<int>(tile, 16)-at<int>(tile, 8))+1 > 60 &&
            !invoke<int>(0x416cec, self, tile, 0, col)) return 0;
        seen |= bit;
    }
    *game<P>(0x5677f7) = 1;
    return 1;
}

extern "C" void __fastcall EditWordPanel(P self, void *, int key)
{
    bool erase = key == VK_BACK || key == VK_DELETE;
    if (at<int>(self, 0x123b) >= 0 &&
        (erase || key == ' ' || game<int(__cdecl *)(int)>(0x519110)(key))) {
        int &pos = at<int>(self, 0x125d);
        int last = at<int>(self, 0x128c)-1;
        P word = self + 0x123f;
        if (erase) {
            if (pos > 0 && (pos != last || word[pos] == ' ')) --pos;
            word[pos] = ' ';
        } else {
            word[pos] = static_cast<unsigned char>(game<int(__cdecl *)(int)>(0x518f80)(key));
            if (pos < last) ++pos;
        }
        invoke(0x418773, self);
        invoke(0x418600, self);
    }
    invoke(0x433602, self, key);
}

extern "C" void __fastcall SnapMagneticPiece(P self, void *)
{
    P piece = at<P>(self, 0x544);
    if (!piece || piece[0x21] == 2 || piece[0x21] == 6) return;
    auto &box = at<Region>(piece, 8);
    int x = box.left + (abs(box.right-box.left)-abs(box.bottom-box.top))/2;
    int dy = at<short>(self, 0x13e)-box.top;
    int radius = at<int>(self, 0x115);
    if (abs(at<short>(self, 0x13c)-x) > radius || abs(dy) > radius) return;
    invoke(0x433693, self, VK_RIGHT);
    int dx = at<short>(self, 0x13c)-at<int>(at<P>(self, 0x544), 8);
    dispatch(self, 0x5c, at<int>(self, 0x10d)+dx, at<int>(self, 0x111)+dy);
}

extern "C" void __fastcall UpdateGreenPrompt(P self, void *, int event)
{
    invoke(gameEntry::sequenceDialogKey, self, event);
    if (at<int>(self, 0x4ec) || *game<P>(0x5677f7) != 3) return;
    at<int>(self, 0x98) = at<int>(self, 0x84) = 0;
    dispatch(at<P>(self, 0x518), 0xa8, 1);
    at<int>(self, 0x51c) = 78;
    self[0x520] = self[0x522] = 0;
    self[0x521] = 192;
    dispatch(at<P>(self, 0x518), 0xa4);
    dispatch(at<P>(self, 0x514), 0xa8, 1);
    char *source = at<char *>(self, 0x4f8);
    size_t count = std::min<size_t>(12, strlen(source));
    memcpy(self+0x4df, source, count);
    self[0x4df+count] = 0;
    at<int>(self, 0x4fc) = static_cast<int>(count);
    dispatch(at<P>(self, 0x514), 0xa4);
    at<int>(self, 0x527) = 59;
    self[0x52b] = self[0x52d] = 0;
    self[0x52c] = 192;
    dispatch(at<P>(self, 0x523), 0xb4);
}

extern "C" void __fastcall PressPieceBoard(P self, void *, int x, int y)
{
    if (self[0x10cc]) invoke(gameEntry::showBoardStatus, self, 0);
    P tile = invoke<P>(0x431a7b, self, x-at<int>(self, 0x14), y-at<int>(self, 0x18));
    if (tile && !(tile[0x25] & 64)) return dispatch(self, 0xf4, tile, x, y);
    invoke(gameEntry::setFocusCapture, puzzle::manager(), 0, 0);
    P child = invoke<P>(gameEntry::findWindowAtPoint, puzzle::manager(), self, x, y);
    if (child && child != self) dispatch(child, 0x38, x, y);
    invoke(gameEntry::setFocusCapture, puzzle::manager(), self, 1);
    dispatch(self, 0xac);
}

extern "C" int __fastcall SweepRailTargets(P self, void *, int from, int y, int to)
{
    bool reverse = to < from;
    if (reverse) std::swap(from, to);
    for (P p = at<P>(self, 0x7a5); p; p = at<P>(p, 0x69)) {
        if (reverse && at<int>(p, 0) == 1) continue;
        auto &box = at<Region>(p, 0x34);
        int row = y-at<int>(p, 8), origin = at<int>(p, 4);
        if (row < box.top || row > box.bottom) continue;
        int end = std::min(to-origin, box.right);
        for (int x = std::max(from-origin, box.left); x <= end; ++x) {
            if (dispatch<int>(at<P>(p, 0x20), 0x34, x, row)) continue;
            if (--at<int>(p, 0x18) == 0) invoke(0x494077, self, p);
            return 1;
        }
    }
    return 0;
}

extern "C" void __fastcall SpawnRailTarget(P self, void *)
{
    P state = at<P>(self, 0x333);
    int distance = at<int>(state, 4);
    at<int>(self, 0x1f5) = (1 + game<int(__cdecl *)()>(0x518c50)()%3) * (distance >= 320 ? 10 : 20);
    if (at<int>(self, 0x1e9) == 2) return;
    for (P p = at<P>(self, 0x7a5); p; p = at<P>(p, 0x69))
        if (at<int>(p, 0) == 1 && at<int>(p, 12) != 3 &&
            at<int>(p, 4)+abs(at<int>(p, 0x3c)-at<int>(p, 0x34)) >= 600) return;
    int special = !at<int>(state, 12) && distance/80 > at<int>(self, 0x1ed);
    if (P p = invoke<P>(0x494d16, self, 1, special)) {
        invoke(0x4948df, self, p);
        at<int>(p, 0x55) = special ? 2 : 0;
        at<int>(p, 0x59) = 10;
    }
}

extern "C" void __fastcall FireRailShot(P self, void *, P actor)
{
    int type = at<int>(actor, 12);
    if (at<int>(at<P>(self, 0x333), 12) == 3 || !at<int>(actor, 16) ||
        (type != 0 && type != 1)) return;
    bool right = !at<int>(actor, 0);
    int x = at<int>(actor, 4) + (right ? abs(at<int>(actor, 0x3c)-at<int>(actor, 0x34))+16 : -15);
    int y = at<int>(actor, 8) + (right ? 9 : type == 1 ? 22 : 20);
    if (invoke<int>(0x494c83, self, x, y, right ? 1 : -1)) --at<int>(actor, 16);
    invoke(0x495f79, self, int(right), 0);
}

extern "C" void __fastcall LetterGridKey(P self, void *, int key)
{
    invoke(0x4419e8, self, key);
    invoke(gameEntry::flashGridLetter, self, 0);
    int &row = at<int>(self, 0x5b7), &col = at<int>(self, 0x5bb);
    int last = at<int>(self, 0x5b3);
    if (unsigned(last) >= 5 || unsigned(row) > unsigned(last)) return;
    auto endColumn = [&] { return std::clamp(at<int>(self, 0x5c3+row*4), 1, 21)-1; };
    switch (key) {
    case VK_BACK: case VK_DELETE:
        at<int>(self, 0x5d7) = 0;
        dispatch(self, 0x30, 32);
        at<int>(self, 0x5d7) = 1;
        [[fallthrough]];
    case VK_LEFT: invoke(0x497839, self); break;
    case VK_RIGHT: invoke(0x4978c1, self); break;
    case VK_UP: invoke(0x49794b, self); break;
    case VK_DOWN: invoke(0x4977ac, self); break;
    case VK_HOME: col = 0; break;
    case VK_END: col = endColumn(); break;
    case VK_PRIOR: row = col = 0; break;
    case VK_NEXT: row = at<int>(self, 0x5b3); col = endColumn(); break;
    }
    invoke(gameEntry::flashGridLetter, self, 1);
}
}

extern "C" void __fastcall PressDomino(P self, void *, int x, int y)
{
    using views::invoke;
    if (self[0x10cc]) invoke(gameEntry::showBoardStatus, self, 0);
    P tile = invoke<P>(0x431a7b, self, x-at<int>(self, 0x14), y-at<int>(self, 0x18));
    if (tile && !(tile[0x25] & 0x40) && invoke<int>(0x416aae, self, tile)) {
        views::dispatch(self, 0xf4, tile, x, y);
        return;
    }
    invoke(gameEntry::setFocusCapture, puzzle::manager(), nullptr, 0);
    P target = invoke<P>(gameEntry::findWindowAtPoint, puzzle::manager(), self, x, y);
    if (target && target != self) views::dispatch(target, 0x38, x, y);
    invoke(gameEntry::setFocusCapture, puzzle::manager(), self, 1);
    views::dispatch(self, 0xac);
}
