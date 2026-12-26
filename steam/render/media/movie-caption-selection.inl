namespace captionSelection {
using views::invoke;
static void draw(P canvas, P record, SubtitleLayer *strip)
{
    P old = raster::state(canvas).smoothFont;
    P font = raster::state(canvas).smoothFont = *game<P *>(0x53e860);
    Pixel color{};
    raster::state(canvas).ink = *invoke<Pixel *>(0x46b253,gameAbi::slot(gameSlot::chapter),&color,at<int>(record,12));
    char lines[4][512]{};
    char *text = reinterpret_cast<char *>(record+20);
    using Wrap = char *(__cdecl *)(char *,int,int,char *,int *,P,int);
    int count = 0;
    while (text && *text && count<4) {
        int width = 0;
        char *next = game<Wrap>(gameEntry::wrapMovieCaption)(text,580,3,lines[count++],&width,font,1);
        if (!next || next<=text) break;
        text = next;
    }
    for (int i=0;i<count;++i) {
        auto paint=[&](int x,int y) {
            raster::state(canvas).penX=x;
            raster::state(canvas).penY=y;
            invoke(gameEntry::drawText,canvas,lines[i],0);
        };
        if (strip) {
            strip->movieLine(raster::state(canvas).width,raster::state(canvas).height,count,i,
                [&](int y){ return canvasRow(canvas,y); },paint);
        } else {
            bool high=raster::state(canvas).height!=480;
            paint(game<int *>(0x5403a8)[high],game<int *>(0x5403b8)[16*high+4*(count-1)+i]);
        }
    }
    raster::state(canvas).smoothFont = old;
}

// Walk variable-size records in order. A transcript appends missed cues,
// whereas the movie surface only needs the latest matching language cue.
extern "C" int __fastcall SelectMovieCaption(P seq,void *,int tick)
{
    int &last = at<int>(seq,0x88), &index = at<int>(seq,0x9c);
    P &current = at<P>(seq,0x94);
    int count = at<int>(seq,0x98), language = at<int>(seq,0x8c);
    P base = at<P>(seq,0x90);
    if (!at<int>(seq,0) || !base || count<=0 || tick<last) return 0;
    last = tick;
    P selected = current;
    int target = index;
    P start = current ? current : base;
    int first = current ? index : 0;
    P entry = start;
    for (int i=first;i<count;++i) {
        if (at<int>(entry,16)==language) {
            if (at<int>(entry,4)>tick) break;
            selected = entry;
            target = i;
        }
        entry += at<int>(entry,0);
    }
    if (!selected || selected==current) return 0;
    P list = at<P>(seq,0xa0);
    alignas(4) unsigned char window[8]{};
    invoke(0x4e95c0,window,list);
    P canvas = invoke<P>(0x4c7a71,puzzle::manager(),P{});
    // Only the active movie owns the DVD overlay. Transcripts and other
    // script sequences may update while the movie dialog is still alive.
    auto strip = display && display->movieDialog && seq==display->movieDialog+0x105
        ? &display->subtitles : nullptr;
    if (!seq[0xa4]) {
        if (list) invoke(0x4e9a63,window);
        else if (strip) strip->clear();
        else {
            raster::state(canvas).filled = 1;
            at<int>(canvas,0x90) = *game<int *>(0x594058);
            int w=raster::state(canvas).width,h=raster::state(canvas).height;
            invoke(gameEntry::drawCanvasRectangle,canvas,0,h==480 ? 420 : 500,w-1,h-1);
        }
        start = selected;
        first = target;
    } else if (current) {
        start += at<int>(start,0);
        ++first;
    }
    for (int i=first;i<=target;++i,start+=at<int>(start,0)) {
        if (at<int>(start,16)!=language) continue;
        if (list) invoke(0x4e9768,window,start+20,at<int>(start,12));
        else draw(canvas,start,strip);
    }
    if (list) views::dispatch(list,0xb4);
    current = selected;
    index = target;
    invoke(0x4c7dd5,puzzle::manager());
    invoke(0x4e96f8,window);
    return 1;
}
}
