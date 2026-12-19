extern "C" P __fastcall CopyGameOptions(P self, void *, P source)
{
    // Packed options through the 20-byte keyboard map.
    std::memmove(self, source, 0x22c);
    return self;
}

namespace gameOptions {
enum Format { Number, Text, YesNo, OnOff, Speed, Hex };
struct Field {
    const char *section, *key;
    int offset;
    Format format;
    int initial; // text capacity or numeric default
    const char *fallback = "";
};
static constexpr Field fields[] = {
    {"VERSIONINFO","Version",0xd,Text,8,"1.03"},
    {"VERSIONINFO","Build",0x15,Text,8,"318"},
    {"DIGI","Volume",0x1d,Number,100},
    {"DIGI","Mute",0x21,YesNo,0,"No"},
    {"DIGI","ReverseStereo",0x25,YesNo,0,"No"},
    {"DIGI","StreamVolume",0x29,Number,80},
    {"DIGI","MovieVolume",0x2d,Number,100},
    {"DIGI","RSXDeviceType",0x31,Text,80,"directsound"},
    {"MIDI","Volume",0x81,Number,75},
    {"MIDI","Mute",0x85,YesNo,0,"No"},
    {"MIDI","DriverName",0x89,Text,80,"MIDI Mapper"},
    {"SYSTEM","LastPlayer",0xd9,Text,32},
    {"SYSTEM","Pass",0xfd,Number,0},
    {"SYSTEM","VideoMode",0xf9,Number,0},
    {"SYSTEM","MasterVolume",0x101,Number,75},
    {"SYSTEM","Mute",0x105,YesNo,0,"No"},
    {"SYSTEM","VideoAPI",0x109,Number,0},
    {"SYSTEM","LockVideo",0x115,Number,-1},
    {"SYSTEM","VideoDevice",0x119,Text,80},
    {"PREF","Captioning",0x169,OnOff,1,"Off"},
    {"PREF","Hints",0x16d,OnOff,1,"On"},
    {"VWORLD","Size",0x171,Number,0},
    {"VWORLD","WalkingSpeed",0x175,Speed,1,"Med"},
    {"VWORLD","LoRes",0x179,YesNo,0,"No"},
    {"VWORLD","FPSDisplay",0x17d,Number,0},
    {"VWORLD","RasterMode",0x181,Number,-1},
    {"VWORLD","Bilinear",0x185,Number,1},
    {"VWORLD","Trilinear",0x189,Number,0},
    {"VWORLD","MipMap",0x18d,Number,0},
    {"VWORLD","3DSound",0x191,Number,3},
    {"VWORLD","EnvironSound",0x195,Number,1},
    {"VWORLD","Texture Detail",0x199,Number,70},
    {"VWORLD","RastSWMode",0x19d,Number,0},
    {"VWORLD","AnimTextures",0x1a1,Number,1},
    {"VIDEO","VIDTYPE",0x1cc,Number,0},
    {"VIDEO","SMKPLAY",0x1d0,Number,0},
    {"VIDEO","MCIDISPLAY",0x1d4,Hex,4096},
    {"VIDEO","MCIMPEG2",0x1d8,Text,32,"dvdvideo"},
    {"VIDEO","MCIDEFAULT",0x1f8,Number,-2},
    {"VIDEO","CaptionDelay",0x20c,Number,0},
    {"VIDEO","ZMultiThread",0x210,Number,-1},
    {"VIDEO","MCIConfig",0x214,Hex,0}
};

static void transfer(P self, bool write, int defaults)
{
    char file[MAX_PATH+16], text[80];
    std::snprintf(file,sizeof file,"%s\\\\%.13s",game<char *>(0x53e878),reinterpret_cast<char *>(self));
    for (auto &f : fields) {
        if (write && f.offset < 0x1d) continue;
        P p = self + f.offset;
        int &value = at<int>(p,0);
        switch (f.format) {
        case Text:
            if (write) ProfileWrite(f.section,f.key,reinterpret_cast<char *>(p),file);
            else ProfileString(f.section,f.key,f.fallback,reinterpret_cast<char *>(p),f.initial,file);
            break;
        case Number:
            if (write) WriteProfileNumber(f.section,f.key,value,file);
            else ReadProfileNumber(f.section,f.key,f.initial,&value,file);
            break;
        case Hex:
            if (write) WriteProfileHex(f.section,f.key,value,file);
            else ReadProfileOption(f.section,f.key,f.initial,&value,file);
            break;
        default: {
            P table = game<P>(f.format == Speed ? 0x53f758 : f.format == OnOff ? 0x53f740 : 0x53f728);
            if (write) {
                if (unsigned(value) < (f.format == Speed ? 3u : 2u))
                    ProfileWrite(f.section,f.key,at<char *>(table,value*8),file);
            } else {
                ProfileString(f.section,f.key,f.fallback,text,sizeof text,file);
                value = views::invoke<int>(0x46aff6,self,text,table,f.initial);
            }
        }
        }
    }
    auto mode = [&](const char *key,int offset,int address,int count) {
        int &index = at<int>(self,offset);
        auto name = [&](int i) { return game<char *>(address+10*i); };
        if (write) {
            if (index>0 && index<count) ProfileWrite("SYSTEM",key,name(index),file);
        } else {
            ProfileString("SYSTEM",key,"",text,sizeof text,file);
            index = 0;
            if (*text) {
                if (count == 2) index = 1;
                for (int i=0;i<count;++i) if (!std::strcmp(text,name(i))) { index=i; break; }
            }
        }
    };
    mode("DebugMode",0x10d,0x53f850,6);
    mode("Master",0x111,0x53f890,2);
    int &drives = at<int>(self,0x1c8);
    int last = 1;
    for (int i=0;i<8;++i) {
        char key[] = "Disk1";
        key[4] += char(i);
        if (write) {
            if (i >= drives) break;
            char drive[] = {char(self[0x1c0+i]),0};
            ProfileWrite("CD_MAP",key,drive,file);
        } else {
            ProfileString("CD_MAP",key,"",text,sizeof text,file);
            if ((self[0x1c0+i]=text[0]) != 0) last=i+1;
        }
    }
    auto &box = at<raster::Region>(self,0x1fc);
    if (write) {
        std::snprintf(text,sizeof text,"%d %d %u %u",box.left,box.top,
            unsigned(std::abs(static_cast<long long>(box.right)-box.left)),
            unsigned(std::abs(static_cast<long long>(box.bottom)-box.top)));
        ProfileWrite("VIDEO","MCIAREA",text,file);
        return;
    }
    if (!self[0x1a5]) { self[0x1a5]='.'; self[0x1a6]=0; }
    if (!drives) drives=last;
    if (!defaults) sceneFiles::ValidateDriveChoices(self,nullptr);
    ProfileString("VIDEO","MCIAREA","0 0 0 0",text,sizeof text,file);
    char *p = text;
    auto number = [&]() { return int(std::strtol(p,&p,10)); };
    box.left=number();
    box.top=number();
    box.right=int(unsigned(box.left)+number());
    box.bottom=int(unsigned(box.top)+number());
    bool software = at<int>(self,0x181)==3;
    int &video = at<int>(self,0xf9);
    video = (std::min)(video,software ? 6 : 8);
    if (!software && *game<int *>(0x53ea04)!=3) at<int>(self,0x19d)=0;
    if (defaults == 1) {
        std::memset(self+0x218,0,20);
        P entry = game<P>(0x53f7c8);
        for (int i=0;i<17;++i,entry+=8) {
            int key=0;
            ReadProfileNumber("KEYBOARD",at<char *>(entry,0),at<int>(entry,4),&key,file);
            self[0x218+i]=static_cast<unsigned char>(key);
        }
    }
}
extern "C" void __fastcall ReadGameOptions(P self, void *, int defaults)
try { transfer(self,false,defaults); } OV_FAILURE_VOID
extern "C" void __fastcall SaveGameOptions(P self, void *)
try { transfer(self,true,0); } OV_FAILURE_VOID
}
