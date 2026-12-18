#pragma pack(push,1)
struct MovieClip {
    char prefix[0x88];
    int state;
    short device;
    char reserved8e[0xba-0x8e];
    int status;
    char reservedBe[0xda-0xbe];
    int first,last;
    char reservedE2[0x126-0xe2];
    int pending;
    MovieClip(int,char*,void*,int,int,int,int,int,int);
    int open(int,char*,void*,int,int,int,int,int,int);
};
#pragma pack(pop)
MovieClip::MovieClip(int type,char* path,void* owner,int x,int y,int w,int h,int options,int flags)
    : state(0), device(0), status(0), first(0), last(0), pending(0)
{
    if (path) open(type,path,owner,x,y,w,h,options,flags);
}
