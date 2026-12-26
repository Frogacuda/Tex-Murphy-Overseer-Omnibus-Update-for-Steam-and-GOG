extern "C" P __fastcall InitActionGrid(P self, void *, P parent)
{
    views::invoke(gameEntry::initGameDialog, self, 1018, P{}, parent);
    std::memset(self + 0x101, 0, 16);
    for (int i = 0; i < 8; ++i) views::invoke(0x42f0d0, self + 0x149 + i * 16);
    at<P>(self, 0) = game<P>(0x52d678);
    std::memset(self + 0x119, 0, 48);
    at<P>(self, 0x1e1) = nullptr;
    at<int>(self, 0x1e5) = 0;
    return self;
}

extern "C" void __fastcall OpenActionGrid(P self, void *)
{
    using views::invoke;
    P canvas = invoke<P>(gameEntry::beginWindowPaint, puzzle::manager(), P{});
    actionIcons::keyed(canvas);
    at<gameAbi::Method<void, int, int>>(at<P>(self, 0), 0xbc)(
        self, at<int>(self, 0x101), at<int>(self, 0x105));
    at<gameAbi::Method<void, int, int, int>>(at<P>(self, 0), 0xc0)(
        self, at<int>(self, 0x109), at<int>(self, 0x10d), 1);
    for (int i = 0; i < at<int>(self, 0x1e5) && i < 4; ++i) {
        P storage = views::allocate(0xb3);
        P &icon = actionIcons::sprite(self, i);
        icon = storage ? invoke<P>(0x472930, storage) : nullptr;
        if (!icon) continue;
        int action = at<int>(self, 0x129 + i * 4);
        P name = game<P *>(0x5401d8)[5 * action];
        auto box = at<raster::Region>(self, 0x149 + 16 * i);
        invoke(gameEntry::loadPuzzleAnimation, icon, game<P>(0x540344), name, canvas, box.left, box.top, 256, 1);
    }
    at<gameAbi::Method<void>>(at<P>(self, 0), 0xa4)(self);
    at<int>(self, 0x111) = at<int>(self, 0x1cd) = at<int>(self, 0x1dd) = 0;
    at<P>(self, 0x1e1) = nullptr;
    at<int>(self, 0x1c9) = -1;
    invoke(gameEntry::finishWindowPaint, puzzle::manager());
    gameUI::startTimer(puzzle::manager(), self, 31, {55});
}

extern "C" int __cdecl SelectRoomAction(P parent, unsigned entry, int x, int y, int mode)
{
    using views::invoke;
    P &script = gameAbi::slot(gameSlot::script);
    P query = script;
    query[2] = 1;
    int found = invoke<int>(0x414967, query, entry);
    query[2] = 0;
    unsigned mask = found ? at<unsigned short>(query, 5) : 0;
    if (!mask) return 0;

    alignas(4) unsigned char grid[0x1ec]{};
    InitActionGrid(grid, nullptr, parent);
    // The script flags are displayed in the authored interaction order.
    for (int bit : {1, 2, 4, 8, 128, 16, 32, 256, 512})
        if (mask & bit) invoke<int>(0x481cbd, grid, bit);
    int result = 0;
    if (at<int>(grid, 0x1e5) > 0) {
        int action = invoke<int>(0x481c5b, grid, x, y, mode);
        if (action > 0) {
            StopCue(gameAbi::slot(gameSlot::mixer), nullptr, at<int>(script, 0x98d));
            at<int>(script, 0x98d) = -1;
            at<unsigned short>(script, 3) = static_cast<unsigned short>(action);
            result = invoke<int>(0x414967, script, entry);
            invoke<int>(gameEntry::closeMovie, gameAbi::slot(gameSlot::movies), 0);
        }
    }
    invoke(0x480705, grid);
    return result;
}

extern "C" void __fastcall ArrangeActionIcons(P self, void *)
{
    using raster::Region;
    int n=at<int>(self,0x1e5);
    if (n<1 || n>4) return;
    auto icon=[&](int i) { return game<P>(0x5401dc)+20*at<int>(self,0x129+4*i); };
    auto box=[&](int i)->Region& { return at<Region>(self,0x189+16*i); };
    int w=0,h=0;
    for (int i=0;i<n;++i) {
        w=(std::max)(w,at<int>(icon(i),0));
        h=(std::max)(h,at<int>(icon(i),4));
    }
    w+=40; h+=10;
    P screen=gameView::windows().screen;
    int sw=at<int>(screen,8), sh=at<int>(screen,12);
    int x=at<int>(self,0x1d5), y=at<int>(self,0x1d9);
    int across=n*w-15*(n-1);
    bool top=y<n*h, bottom=!top && y>sh-n*h;
    bool left=x<across, right=!left && x>sw-w;
    int ox=0,oy=0;
    auto place=[&](int i,int a,int b) { box(i)={a,b,a+w,b+h}; };
    if ((left || right) && (top || bottom)) {
        // Fan out along the authored arc, reflected about the near edges.
        static constexpr int points[4][4]={{3},{2,4},{0,2,4},{0,1,3,4}};
        for (int i=0;i<n;++i) {
            auto project=[&](int axis) {
                double factor=*game<double *>(0x540290+16*points[n-1][i]+axis*8);
                return int(std::sqrt(factor*w*w));
            };
            int dx=n==1?-h/2:n==2?0:n==3 || i<2?w/2:i==2?w/4:0;
            place(i,(right?sw-x:x)+project(0)+dx,(bottom?sh-y:y)+project(1)-(n<3?w/2:0));
        }
        int startX=n>=3?box(n-1).left-5:0, startY=n>=3?box(0).top-5:0;
        for (int i=0;i<n;++i) {
            int a=box(i).left-startX, b=box(i).top-startY;
            place(i,right?sw-a-w:a,bottom?sh-b-h:b);
        }
    } else if (left || right) {
        ox=left?x+25:x-w-25;
        oy=y-n*h/2;
        for (int i=0;i<n;++i) {
            bool outer=n>=3 && (!i || i==n-1);
            place(i,ox+(outer?(left?-15:15):0),oy+i*h+(outer?(i?-10:10):0));
        }
    } else {
        ox=x-across/2;
        oy=top?y+25:y-h-25;
        for (int i=0;i<n;++i) {
            bool outer=n>=3 && (!i || i==n-1);
            place(i,ox+i*(w-15)+(outer?(i?-10:10):0),oy+(outer?(top?-15:15):0));
        }
        int dx=box(0).left<0?-box(0).left:(std::min)(0,sw-box(n-1).right);
        int dy=box(0).top<0?-box(0).top:(std::min)(0,sh-box(n-1).bottom);
        for (int i=0;i<n;++i) place(i,box(i).left+dx,box(i).top+dy);
    }
    for (int i=0;i<n;++i) {
        int iw=at<int>(icon(i),0), ih=at<int>(icon(i),4);
        int a=box(i).left+(w-iw)/2, b=box(i).top+(h-ih)/2;
        at<Region>(self,0x149+16*i)={a,b,a+iw,b+ih};
    }
    at<Region>(self,0x101)={ox,oy,ox+across,oy+h};
}
