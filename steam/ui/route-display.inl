#pragma pack(push,1)
struct RouteDisplay {
    struct Ops {
        void* prefix[0xf8/4];
        int (__thiscall* solve)(RouteDisplay*);
    } *ops;
    char reserved[0x14-4];
    int x,y;
    char gap[0x101-28];
    Canvas *background,*buffer;
    char pad[0x544-0x109];
    PuzzlePiece* selected;
    char beforeHead[0x10a0-0x548];
    PuzzlePiece* head;
    char rest[0x1a0f-0x10a4];
    int blocked,previous,solved;
    char tail[0x1a27-0x1a1b];
    struct Badge { char prefix[0x88]; unsigned char flags; } *badge;
    void redraw();
    void drop(int,int);
    void release(int,int);
};
#pragma pack(pop)
void RouteDisplay::redraw()
{
    reinterpret_cast<WallBoard*>(this)->refresh();
    ops->solve(this);
    if (!previous && !solved) return;
    Rect board;
    board.left=159; board.top=86;
    board.right=474; board.bottom=401;
    reinterpret_cast<PaintTarget*>(buffer)->copy(board.left,board.top,background,board);
    reinterpret_cast<RouteBoard*>(this)->paintPaths(int(buffer));
    previous=solved;
    for (auto* piece=head;piece;piece=piece->next)
        buffer->blit(piece->bounds.left,piece->bounds.top,reinterpret_cast<Canvas*>(piece->image));
    panelPainter()->start(nullptr)->copy(x+board.left,y+board.top,buffer,board);
    panelPainter()->finish();
}
void RouteDisplay::release(int x,int y)
{
    if (scriptBytes[0]==1) return;
    auto* tile=selected;
    blocked=1;
    drop(x,y);
    blocked=0;
    if (tile && !selected) {
        redraw();
        if (solved==2) {
            badge->flags|=2;
            reinterpret_cast<Dialog*>(this)->EndDialog(0);
        }
    }
}

struct PuzzleNotice {
    char prefix[0x18];
    int y;
    char gap[0x540-0x1c];
    Font* font;
    void blink(int,unsigned);
};
struct NoticeText { void draw(int,int,char*); };
void PuzzleNotice::blink(int id,unsigned color)
{
    auto* root=reinterpret_cast<ButtonPointer*>(windowManager->Root());
    Rect bounds=root->bounds;
    char text[40];
    gameResources->GetString(id,text,sizeof(text));
    auto* screen=panelScreen(nullptr);
    screen->bitmapFont=font;
    int left=(span(bounds.left,bounds.right)-font->TextWidth(text))/2;
    int top=y+447;
    for (int i=0;i<10;++i) {
        if (i) scheduleScriptEvent(500,0);
        unsigned ink;
        if (i&1) screen->operations->color(screen,&ink,0,0,0);
        else screen->operations->packedColor(screen,&ink,color&0xffffff);
        reinterpret_cast<NoticeText*>(screen)->draw(left,top,text);
    }
    panelPainter()->finish();
}

struct SlantedGlyph {
    void draw(Canvas*,char*,int);
    int measure(char*);
};
void SpacedLabel::draw(Canvas* screen,int x,int y,char* text)
{
    int spacing=tracking+int(font->firstGlyphHeight()/3);
    int advance=0;
    char glyph[2]={};
    do {
        glyph[0]=*text++;
        screen->penX=x+advance;
        screen->penY=y-18*advance/100;
        reinterpret_cast<SlantedGlyph*>(font)->draw(screen,glyph,0);
        advance+=reinterpret_cast<SlantedGlyph*>(font)->measure(glyph)-spacing;
    } while (*text);
}
