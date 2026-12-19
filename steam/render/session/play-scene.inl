extern "C" P __fastcall CreatePlayScene(P self, void *, unsigned index)
{
    using namespace views;
    P info=game<P>(0x53c868)+92*(index<20 ? index : 0);
    invoke(gameEntry::initGameDialog,self,at<int>(info,0),0,0);
    for (int i=0;i<40;++i) invoke(0x42f0d0,self+0x25a+16*i);
    at<P>(self,0)=game<P>(0x52b998);
    invoke(gameEntry::closeMovie,gameAbi::slot(gameSlot::movies),0);
    *game<P>(0x5677f7)=0;
    self[0x4da]=1; // construction failed until required resources are ready
    std::memset(self+0x101,0,0x25a-0x101);
    if (index>=20) return self;
    at<unsigned>(self,0x105)=index;
    P resources=gameAbi::slot(gameSlot::resources);
    at<P>(self,0x196)=FindBitmapFont(resources,nullptr,30008);
    at<P>(self,0x19a)=*game<P *>(0x53e860);
    for (int i=0;i<3;++i) {
        self[0x1a0-i]=info[0x18+i];
        self[0x255-i]=info[0x55+i];
    }
    at<int>(self,0x1a1)=at<signed char>(info,0x1b);
    at<int>(self,0x1a5)=at<signed char>(info,0x1c);
    at<int>(self,12)=0;
    P art=at<P>(self,0x101)=game<P(__cdecl *)(P,P)>(gameEntry::loadPanelArt)(at<P>(info,4),at<P>(info,8));
    if (!art) return self;
    pieceBoard::key(art);
    pieceBoard::key(at<P>(puzzle::manager(),0x1c));
    invoke(gameEntry::customizeDialog,self,art,0,at<P>(self,0x19a),8,16,0,0,640,480);
    at<int>(self,0x189)=info[16];
    self[0x4da]=0;
    if (info[16] && (self[0x4da]=invoke<unsigned char>(0x4414d0,self)) != 0) return self;
    self[0x195]=info[18];
    at<int>(self,0x191)=info[19];
    at<int>(self,0x18d)=1;
    invoke(gameEntry::getString,resources,at<int>(info,0x1d),self+0x111,40);
    at<int>(self,0x10d)=at<int>(info,0x21);
    at<int>(self,0x1a9)=at<int>(info,0x58);
    P record=at<P>(self,0x1ad)=invoke<P>(0x446263,game<P>(gameSlot::profile),at<int>(info,20),0,0);
    if (!record) { self[0x4da]=1; return self; }
    at<P>(self,0x1b1)=record+17;
    at<P>(self,0x1b5)=record+21;
    bool timed=*game<P>(0x567691)==1;
    if (timed && at<int>(info,0x25)) {
        P readout=allocate(0xe4);
        if (!readout) { self[0x4da]=1; return self; }
        auto arg=[&](int i) { return at<int>(info,0x25+i*4); };
        at<P>(self,0x1b9)=invoke<P>(0x41b6c0,readout,self,arg(0),arg(1),arg(2),arg(3),arg(4),arg(5),arg(6),arg(7));
        invoke(0x41be10,readout,record);
    }
    at<int>(self,0x1c1)=at<int>(info,timed?0x49:0x45);
    at<int>(self,0x1c5)=at<int>(info,timed?0x51:0x4d);
    return self;
}
