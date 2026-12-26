extern "C" void __fastcall PaintCountPanel(P self, void *)
{
    using namespace views;
    auto item = [&](int id) { return gameUI::dialogItem(self,id); };
    P list = item(2501);
    bool selected = list && invoke<int>(gameEntry::currentSelection,list) >= 0;
    controlPaint::Paint paint(nullptr);
    P canvas = paint.canvas;
    if (!canvas) return;
    pieceBoard::key(canvas);
    Pixel packed{};
    auto ink = [&] { dispatch(canvas,0x2c,&packed,self[0x10d] ? 0xff0000 : 0); };
    ink();
    raster::state(canvas).filled=1;
    raster::state(canvas).font=at<P>(self,0x109);
    auto badge = [&](int id, int dx, int count) {
        P label = item(id);
        if (!label) return;
        int x=at<int>(label,0x14)+dx, y=at<int>(label,0x18)+10;
        if (count) actionIcons::rgb(canvas,0,0,0);
        DrawCanvasRectangle(canvas,nullptr,x,y,x+9,y+8);
        if (count) {
            ink();
            unsigned char digit[] = {static_cast<unsigned char>('0'+(std::min)(count,9)),0};
            CopyBitmapText(canvas,nullptr,x+2,y-2,digit);
        }
    };
    if (selected) badge(2202,34,0);
    if (at<int>(self,0x10e)) badge(2201,36,at<int>(self,0x112));
}

extern "C" void __cdecl ShowNotebookBackdrop()
{
    using namespace views;
    P image = nullptr;
    for (int i=0;i<8;++i) {
        P row=game<P>(0x53fd40+i*8);
        if (at<int>(row,0)!=*game<unsigned short *>(0x567733)) continue;
        image=game<P(__cdecl *)(P,P)>(gameEntry::loadPanelArt)(game<P>(0x53fdf4),at<P>(row,4));
        break;
    }
    if (!image) {
        if (P splash=gameAbi::slot(gameSlot::rootView)) invoke(gameEntry::showChapterArtwork,splash,0);
        return;
    }
    {
        controlPaint::Paint paint(nullptr);
        P dst=paint.canvas;
        if (dst) {
            // NotebookStill fits and grades the DVD frame using the movie path.
            // Keep the authored rectangles for lower-depth fallback canvases.
            int flags=(gameAbi::slot(gameSlot::settings))[0x1d5];
            if (at<int>(dst,12)==600) {
                if (flags&128) NotebookStill(dst,nullptr,50,110,749,459,image,10,60,709,409);
                else NotebookStill(dst,nullptr,0,0,800,600,image,0,0,719,479);
            } else if (!(flags&1) && (flags&128)) {
                NotebookStill(dst,nullptr,0,20,639,369,image,40,60,679,409);
            } else {
                int bottom=(flags&1)?432:(flags&16)?480:427;
                NotebookStill(dst,nullptr,0,0,640,bottom,image,0,0,719,479);
            }
        }
    }
    dispatch(image,0x20,1);
}
