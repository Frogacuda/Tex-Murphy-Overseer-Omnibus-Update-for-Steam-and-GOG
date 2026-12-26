#include "../render/gpu.h"
#include "../render/world/corridor.h"
#include <cstdio>
using namespace native;

// No game assets or window needed. Compare settled and animated artwork on
// the real render target, including a nonzero frame offset in the sprite sheet.
static int check(unsigned width, unsigned height, unsigned pitch, bool warp, bool reduced=false)
{
    Gpu gpu;
    gpu.init(nullptr,width,height,warp);
    if (reduced) { gpu.clientW=1920; gpu.clientH=1080; }
    std::vector<Pixel> canvas(pitch*600);
    int failed=0, tests=0;
    unsigned maxError=0;
    for (auto page : {Page::Board,Page::Inspection,Page::Interface}) {
        const auto space=content(page,pitch,600);
        const auto layout=gpu.project(space);
        // All six KP6 tile locations measured on the 640x480 board.
        for (Rect tile : {Rect{235,68,189,126}, {357,73,160,169}, {138,74,166,168},
                          {236,283,187,121}, {357,236,160,164}, {138,237,166,163}}) {
            tile.x+=space.x;
            tile.y+=space.y;
            unsigned w=unsigned(tile.w), h=unsigned(tile.h);
            auto paint=[&](bool moving) {
                std::fill(canvas.begin(),canvas.end(),0xff000000u);
                std::vector<Pixel> sheet(w*h*3,0xff000000u);
                UiOverlays layers;
                for (unsigned y=0;y<h;++y) {
                    Pixel *row=moving ? sheet.data()+3*w*y+w :
                        canvas.data()+(unsigned(tile.y)+y)*pitch+unsigned(tile.x);
                    std::fill_n(row,w,0xffffffffu);
                }
                if (moving) layers.panel={sheet.data(),w*3,h,{tile.w,0,tile.w,tile.h},tile.x,tile.y};
                gpu.compose(canvas.data(),pitch,600,false,nullptr,nullptr,false,nullptr,page,false,nullptr,{},nullptr,nullptr,layers);
                return gpu.readback();
            };
            auto still=paint(false), moving=paint(true);
            const Rect r=layout.project(tile);
            unsigned errors=0;
            for (unsigned y=0;y<height;++y) for (unsigned x=0;x<width;++x) {
                unsigned i=y*width+x;
                // A settled button is filtered against the black board.
                // A separate sprite is clamped to the selected frame.
                auto coverage=[](float p,float origin,float size,float count) {
                    float local=p+.5f-origin;
                    return std::clamp(.5f+std::min(local,size-local)*count/size,0.f,1.f);
                };
                float alpha=coverage(float(x),r.x,r.w,tile.w)*coverage(float(y),r.y,r.h,tile.h);
                int filtered=int(std::round(alpha*255));
                bool inside=x+.5f>=r.x && y+.5f>=r.y && x+.5f<r.x+r.w && y+.5f<r.y+r.h;
                const auto &area=layout.area;
                bool matte=x+.5f<area.x || y+.5f<area.y || x+.5f>=area.x+area.w || y+.5f>=area.y+area.h;
                unsigned background=matte && page==Page::Inspection ? 16u : 0u;
                if (matte) filtered=int(background);
                unsigned error=unsigned(std::abs(int(still[i]&255)-filtered));
                maxError=std::max(maxError,error);
                if (error>2 || (moving[i]&255)!=(inside?255u:background)) ++errors;
            }
            if (errors) {
                printf("Page %d tile %.0f,%.0f: %u misplaced pixels\n",int(page),tile.x,tile.y,errors);
                ++failed;
            }
            ++tests;
        }
    }
    printf("%ux%u %s: %d/%d passed, max filtering error %u/255\n",width,height,
           gpu.software?"WARP":"hardware",tests-failed,tests,maxError);
    return failed;
}
// The active view can change while a caption or the last board is held.
static int transitions(bool warp)
{
    Gpu gpu;
    gpu.init(nullptr,1280,720,warp);
    constexpr unsigned pitch=1067;
    std::vector<Pixel> ui(pitch*600), board(640*480,0xff224488), ink(40*16,0xffffffff);
    std::vector<Pixel> movie(720*480,0xff336699), captions(640*80,0xffaaccdd);
    VoicePlane speech{ink.data(),120,420,40,16,ViewSpace::original(),false};
    UiOverlays layers;
    int failures=0;
    auto expect=[&](const std::vector<Pixel> &image,int x,int y,Pixel rgb) {
        if ((image[y*1280+x]&0xffffff)!=(rgb&0xffffff)) {
            printf("Unexpected pixel at %d,%d: %08x instead of %08x\n",x,y,image[y*1280+x],rgb);
            ++failures;
        }
    };
    for (unsigned y=0;y<480;++y)
        std::copy_n(board.data()+640*y,640,ui.data()+pitch*y);
    gpu.compose(ui.data(),pitch,600,false,nullptr,nullptr,false,nullptr,Page::Board,false,nullptr,speech);
    auto live=gpu.readback();
    expect(live,350,640,0xffffff);
    expect(live,340,610,board[0]);
    std::fill(ui.begin(),ui.end(),0);
    gpu.compose(ui.data(),pitch,600,false,nullptr,nullptr,false,board.data(),Page::Interface,true,nullptr,speech);
    if (live!=gpu.readback()) { puts("Held board or narration moved"); ++failures; }

    // Title art stays centered while a full-width control touches the left edge.
    layers.panel={ink.data(),40,16,{0,0,40,16},0,100};
    gpu.compose(ui.data(),pitch,600,false,nullptr,nullptr,false,board.data(),Page::Interface,false,nullptr,{},nullptr,nullptr,layers);
    auto title=gpu.readback();
    expect(title,4,125,0xffffff);
    expect(title,4,20,0x07050b);
    expect(title,180,20,board[0]);

    // Switch back to a movie with a subtitle strip and a side panel.
    MovieFit film{true,false};
    gpu.compose(ui.data(),pitch,600,false,&film,movie.data(),false,nullptr,Page::Interface,false,captions.data(),{},nullptr,nullptr,layers);
    auto filmFrame=gpu.readback();
    expect(filmFrame,4,125,0xffffff);
    expect(filmFrame,4,20,movie[0]);
    expect(filmFrame,350,640,captions[0]);
    expect(filmFrame,80,640,movie[0]);

    // Neither the picture nor the subtitle strip depends on UI storage width.
    gpu.compose(ui.data(),640,480,false,&film,movie.data(),false,nullptr,Page::Interface,false,captions.data());
    auto compactFilm=gpu.readback();
    expect(compactFilm,4,20,movie[0]);
    expect(compactFilm,350,640,captions[0]);
    expect(compactFilm,80,640,movie[0]);

    // Different client shapes projected into the same 1280x720 target.
    for (unsigned client : {960u,1152u,1280u,1680u}) {
        gpu.clientW=client;
        gpu.clientH=720;
        gpu.compose(ui.data(),640,480,false,&film,movie.data(),false,nullptr,Page::Interface,false,captions.data());
        auto image=gpu.readback();
        const int left=client==1680 ? 274 : 160;
        const int top=client==960 ? 630 : client==1152 ? 612 : 600;
        expect(image,left+2,top+2,captions[0]);
        expect(image,1279-left-2,717,captions[0]);
        expect(image,640,top-3,movie[0]);
        expect(image,left-3,717,client<1280 ? 0 : movie[0]);
    }
    gpu.clientW=gpu.clientH=0;
    film.full=true;
    gpu.compose(ui.data(),640,480,false,&film,movie.data(),false,nullptr,Page::Interface,false,captions.data());
    auto fullFrame=gpu.readback();
    expect(fullFrame,165,605,captions[0]);
    expect(fullFrame,165,595,movie[0]);
    expect(fullFrame,155,605,0);
    film.full=false;

    // A room line must keep its original width when a puzzle opens.
    speech={ink.data(),800,100,40,16,ViewSpace::adaptive(pitch,600),false};
    gpu.compose(ui.data(),pitch,600,false,nullptr,nullptr,false,nullptr,Page::Board,false,nullptr,speech);
    auto room=gpu.readback();
    expect(room,970,125,0xffffff);
    expect(room,4,125,0);
    expect(room,350,640,0);
    printf("%s page transitions: %d failures\n",gpu.software?"WARP":"hardware",failures);
    return failures;
}

// A sample on the panorama join must include both panels, even when
// minified. Use the same palette index on each side with different colors.
static int corridorFilter(bool warp)
{
    Gpu gpu;
    gpu.allowMSAA=false;
    gpu.init(nullptr,640,480,warp);
    auto images=std::make_unique<std::array<Image,256>>();
    for (unsigned id : {corridor::left,corridor::right}) {
        auto &im=(*images)[id];
        im.w=im.h=256;
        im.indices.resize(256*256);
        im.palette[0]=id==corridor::left ? 0xff : 0xff0000;
        im.palette[1]=0xff00;
        for (int y=0;y<256;++y)
            std::fill_n(im.indices.data()+256*y+132,124,1);
    }
    corridor::upload(gpu,*images);
    int failures=0;
    for (float scale : {32.f,132.f,270.f}) for (float slope : {-0.35f,0.f,0.35f}) {
        gpu.submission.clear();
        for (unsigned id : {corridor::left,corridor::right}) {
            Vertex quad[4]{};
            for (int i=0;i<4;++i) {
                float u=(i==1 || i==2) ? 0.51166755f : 0.f, v=i>=2 ? 1.f : 0.f;
                corridor::mapPanel(id,u,v);
                float y=(i>=2 ? scale : -scale);
                quad[i]={320+(2*u-1)*scale+slope*y,240+y,0.5f,1,0xffffffff,0,u,v};
            }
            gpu.triangles(quad,4,Gpu::panorama,0);
        }
        gpu.draw({0,0,640,480});
        gpu.compose(nullptr,0,0,true);
        auto pixel=gpu.readback()[240*640+320];
        int red=pixel&255, blue=(pixel>>16)&255;
        if (red<120 || red>135 || blue<120 || blue>135 || (pixel&0xff00)) ++failures;
    }
    printf("%s corridor filtering: %d failures\n",gpu.software?"WARP":"hardware",failures);
    return failures;
}

int main(int argc,char **)
{
    int failures=0;
    for (bool warp : {true,false}) {
        if (!warp && argc==1) break;
        failures+=corridorFilter(warp);
        failures+=transitions(warp);
        failures+=check(800,600,800,warp);
        failures+=check(1280,720,1067,warp);
        failures+=check(1680,720,1400,warp);
        failures+=check(853,481,1067,warp,true);
        failures+=check(512,384,800,warp);
    }
    return failures ? 1 : 0;
}
