namespace noteLayout {
using views::invoke;
extern "C" void __fastcall WrapNoteRows(P self,void *,char *text) {
    P list=at<P>(self,0);
    if (!list || !text) return;
    int limit=invoke<int>(0x4e5b1b,list)-4;
    P font=at<P>(at<P>(puzzle::manager(),0x1c),0x68);
    auto add=[&](const char *line,int tag) {
        int row=invoke<int>(gameEntry::addListRow,list,line,0);
        invoke(0x4e5322,list,row,tag);
    };
    while (*text) {
        if (text[0]=='\\' && text[1]=='*') add(game<char *>(0x53d53c),-1);
        char line[1024]{};
        int used=0,tag=-1,split=0;
        char *resume=nullptr;
        while (*text && used<1019) {
            char ch=*text++;
            if (ch=='\n') break;
            if (ch=='^') {
                while (*text && *text!='^' && used<1022) line[used++]=*text++;
                line[used++]=' ';
                if (*text=='^') {
                    ++text;
                    char number[5]{};
                    for (int i=0;i<4 && *text && *text!='\n';++i) number[i]=*text++;
                    tag=atoi(number);
                }
                while (*text && *text!='\n') ++text;
                if (*text) ++text;
                break;
            }
            if (ch=='\t') {
                memset(line+used,' ',4);
                used+=4;
            } else line[used++]=ch;
            if (ch==' ' || ch=='\t') { split=used; resume=text; }
            if (invoke<int>(gameEntry::smoothTextWidth,font,line)>limit) {
                if (resume) {
                    text=resume;
                    if (split==used) while (*text==' ') ++text;
                    used=split;
                } else if (used>1) { --used; --text; }
                break;
            }
        }
        line[used]=0;
        add(line,tag);
    }
}

extern "C" void __fastcall MeasureInspectionCaption(P self,void *,int file) {
    P font=at<P>(self,0x101), records=nullptr;
    int count{},width{},rows{};
    using Load=int(__cdecl *)(int,P *,int *,int);
    if (!game<Load>(0x4437af)(file,&records,&count,0)) return;
    P record=records;
    for (int i=0;i<count;++i,record+=at<int>(record,0)) {
        char *text=reinterpret_cast<char *>(record+20), *out=text;
        for (char *p=text;*p;++p)
            if (*p!='\r') *out++=(*p=='\n'||*p=='\t')?' ':*p;
        *out=0;
        int lines=0;
        using Wrap=char *(__cdecl *)(char *,int,int,char *,int *,P,int);
        while (text && *text) {
            char line[1024]{};
            int pixels{};
            char *next=game<Wrap>(gameEntry::wrapMovieCaption)(text,580,1,line,&pixels,font,1);
            if (pixels>width) width=pixels;
            ++lines;
            if (next==text) break;
            text=next;
        }
        if (lines>rows) rows=lines;
    }
    if (records) game<void(__cdecl *)(P)>(gameEntry::freeGameObject)(records);
    int h=rows*at<P>(font,0)[9]+20;
    width+=20;
    auto &r=at<raster::Region>(self,0x27f);
    if (at<int>(at<P>(puzzle::manager(),0x1c),12)==600) {
        int left=(int(gameAbi::canvasWidth)-width)/2;
        r={left,480,left+width,480-h};
    } else {
        int offset=at<int>(self,0x272),left=offset+(640-width)/2;
        r={left,470-h,left+offset+width,470};
    }
}

extern "C" void __fastcall PositionTravelThumb(P self,void *) {
    int x=at<int>(self,0x14)+*game<int *>(0x564820);
    if (at<int>(self,0x90)==8) x+=*game<int *>(0x56481c)-at<int>(self,0xd8);
    int y=at<int>(self,0x18)+at<int>(self,0x11c)+*game<int *>(0x564818);
    auto &r=at<raster::Region>(self,0x134);
    r={x,y,x+*game<int *>(0x564824),y+*game<int *>(0x564828)};
    if (r.left>r.right) std::swap(r.left,r.right);
    if (r.top>r.bottom) std::swap(r.top,r.bottom);
}

extern "C" void __fastcall TrackTravelThumb(P self,void *,int x,int y) {
    if (*game<int *>(0x53c7b8)) game<void(__cdecl *)()>(gameEntry::finishInventoryDrag)();
    P view=*game<P *>(0x53b118);
    if (at<int>(self,0x144)) {
        int range=*game<int *>(0x564830), count=at<int>(self,0x114);
        if (range<=0 || count<=0) return;
        int pos=std::clamp(at<int>(self,0x124)+y-at<int>(self,0x120),0,range);
        if (pos==at<int>(self,0x11c)) return;
        controlPaint::Paint paint(self);
        int &index=at<int>(self,0x118),previous=index;
        index=pos==range ? count-1 : count*pos/range;
        *game<short *>(0x56872d)=short(index);
        invoke(0x43aca0,self,paint.canvas);
        at<int>(self,0x11c)=pos;
        PositionTravelThumb(self,nullptr);
        invoke(0x43abb4,self,paint.canvas);
        int mode=at<int>(self,0x90);
        if (index!=previous) invoke(gameEntry::refreshTravelView,view,at<int>(self,0x94)|int(mode==5||mode==6),-1);
    } else {
        int hit=invoke<int>(0x4253dc,view,x,y);
        if (hit!=at<int>(self,0x128)) {
            at<int>(self,0x128)=hit;
            invoke(0x43ae4a,self);
            if (hit!=-1) {
                invoke(0x4c80db,puzzle::manager(),100,21,self);
                at<int>(self,0x12c)=1;
            }
        }
        invoke(0x406452,self,x,y);
    }
}
}
