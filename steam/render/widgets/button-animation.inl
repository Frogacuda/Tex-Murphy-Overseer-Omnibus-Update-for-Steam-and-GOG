namespace pressFrames {
using views::invoke;
using views::dispatch;

static void show(P self, int frame, const controlPaint::MovingArt *motion = nullptr)
{
    invoke(0x4cdecc, self, frame);
    controlPaint::Paint paint(self);
    P canvas = paint.canvas;
    if (motion && motion->show(canvas, at<int>(self, 0x14), at<int>(self, 0x18),
                               at<raster::Region>(self, 0xef))) return;
    CopyCanvasRegion(canvas, nullptr, at<int>(self, 0x14), at<int>(self, 0x18),
                     at<P>(self, 0x8c), at<raster::Region>(self, 0xef));
}

extern "C" void __fastcall AnimateButtonFrames(P self, void *, P action)
{
    if (self[0x2c] & 2) return;
    bool down = self[0xa0] != 0;
    const P frames = self + 0xdb;
    const P end = frames + 20;
    if ((*action & 1) || ((*action & 4) && down) || ((*action & 2) && !down) || *frames == 255) {
        bool pressed = (*action & 4) || (!(*action & 2) && down);
        show(self, pressed ? 0 : at<int>(self, 0xc7) - 1);
    } else {
        // The press sequence ends at frame zero. The release sequence follows it.
        P frame = frames;
        if (!(*action & 4)) {
            frame = std::find(frames, end, 0);
            if (frame != end) ++frame;
        }
        // Unlike keyed side panels, normal button frame copies are opaque.
        controlPaint::MovingArt motion(at<P>(self, 0x8c), frame < end && *frame != 255 && *frame != 0, false);
        for (; frame != end && *frame != 255; ++frame) {
            // Frame zero can notify a parent and start a nested paint.
            bool transient = *frame != 0 && frame + 1 < end && frame[1] != 255;
            motion.clear();
            show(self, *frame, transient ? &motion : nullptr);
            if (*frame == 0) {
                if (self[0x2d] & 16) dispatch(at<P>(self, 0x30), 0x18, self, 101);
                if (!self[0xc5]) break;
                *action = 2;
            }
            if (frame + 1 != end && frame[1] != 255)
                PanelWait(PanelClock() + at<DWORD>(self, 0xcb) + 1);
        }
    }
    if (*action & 2) dispatch(at<P>(self, 0x30), 0x18, self, 100);
}

extern "C" void __fastcall DrawPressButton(P self, void *, unsigned char action)
{
    if (self[0x2d] & 2) {
        action = controlPaint::drawButton(self, action);
    } else if (at<P>(self, 0x8c) && at<int>(self, 0xc7)) {
        AnimateButtonFrames(self, nullptr, &action);
    } else invoke(0x4cb2a0, self, action);
    if (action & 2) self[0xa0] = 0;
    if (action & 4) self[0xa0] = 1;
}
}
