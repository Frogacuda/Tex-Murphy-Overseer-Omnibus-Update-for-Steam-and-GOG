namespace sceneFiles {
// MAP contains a set of image descriptors and up to three source resolutions
// per group. Retain authored indices (including animation references). GPU
// filtering handles minification independently of source resolution.
static bool selectTextures(P groups, unsigned count, P images, unsigned variants, unsigned &scratch)
{
    scratch = 0;
    for (unsigned i = 0; i < count; ++i, groups += 20) {
        unsigned levels = at<unsigned>(groups,0);
        if (!levels || levels > 3) return false;
        unsigned best = 0;
        for (unsigned j = 0; j < levels; ++j) {
            unsigned id = at<unsigned>(groups,8+4*j);
            if (id >= variants) return false;
            P image = images+36*id;
            unsigned w = at<unsigned>(image,0), h = at<unsigned>(image,4);
            if (!w || !h || w > 4096 || h > 4096) return false;
            if (w*h > best) {
                best = w*h;
                at<unsigned>(groups,4) = j;
            }
        }
        scratch = std::max(scratch,best);
    }
    return true;
}

extern "C" void __fastcall LoadSceneTextureIndex(P scene, void *, const char *path, int, int)
{
    OFSTRUCT info{};
    HFILE stream = OpenFile(path,&info,OF_READ);
    if (stream == HFILE_ERROR) return;
    struct Header { unsigned length,groups,images,descriptors,index,order,offsets; } h{};
    auto read = [&](unsigned pos, void *dest, unsigned bytes) {
        return dest && pos <= h.length && bytes <= h.length-pos &&
               _llseek(stream,pos,0) != HFILE_ERROR && _lread(stream,dest,bytes) == bytes;
    };
    if (_lread(stream,&h,sizeof h) != sizeof h || h.length > INT_MAX ||
        !h.groups || h.groups > 256 || !h.images || h.images > 3*h.groups) {
        _lclose(stream);
        return;
    }
    P images = views::allocate(4+36*h.images);
    P groups = views::allocate(20*h.groups);
    P order = views::allocate(8*h.groups);
    P offsets = views::allocate(4*h.images);
    unsigned scratch = 0;
    bool valid = images && read(h.descriptors,images+4,36*h.images) &&
                 read(h.index,groups,20*h.groups) && read(h.order,order,8*h.groups) &&
                 read(h.offsets,offsets,4*h.images) &&
                 selectTextures(groups,h.groups,images+4,h.images,scratch);
    bool conversion = at<int>(scene,0x28) != 0;
    P buffer = valid && conversion ? views::allocate(scratch) : nullptr;
    if (!valid || (conversion && !buffer)) {
        for (P data : {images,groups,order,offsets})
            if (data) game<void(__cdecl *)(P)>(gameEntry::freeGameObject)(data);
        _lclose(stream);
        return;
    }
    at<unsigned>(images,0) = h.images;
    at<HFILE>(scene,0) = stream;
    at<P>(scene,4) = order;
    at<P>(scene,8) = offsets;
    at<P>(scene,0x1c) = buffer;
    at<unsigned>(scene,0x60) = h.groups;
    at<unsigned>(scene,0x64) = h.images;
    at<unsigned>(scene,0x70) = h.length;
    at<P>(scene,0x94) = images+4;
    at<P>(scene,0xa4) = groups;
}

extern "C" void __fastcall ReopenSceneTextures(P scene, void *, const char *path, int, int flags, int)
{
    at<int>(scene,0x28) = flags & 6;
    at<int>(scene,0x2c) = 0;
    char drive[_MAX_DRIVE], dir[_MAX_DIR], stem[_MAX_FNAME], file[_MAX_PATH];
    if (_splitpath_s(path,drive,sizeof drive,dir,sizeof dir,stem,sizeof stem,nullptr,0) ||
        _makepath_s(file,sizeof file,drive,dir,stem,".MAP")) return;
    OFSTRUCT info{};
    HFILE stream = OpenFile(file,&info,OF_READ);
    if (stream == HFILE_ERROR) return;
    if (flags & 6) {
        unsigned scratch;
        if (!selectTextures(at<P>(scene,0xa4),at<unsigned>(scene,0x60),at<P>(scene,0x94),
                            at<unsigned>(scene,0x64),scratch) ||
            !(at<P>(scene,0x1c) = views::allocate(std::max(0x80000u,scratch)))) {
            _lclose(stream);
            return;
        }
    }
    at<HFILE>(scene,0) = stream;
}
}

namespace sceneFiles {
// CLS stores floor descriptors, contour starts and two arrays of triples.
// The point and segment totals can differ on open contours.
static void loadCollision(P scene, const char *path)
{
    File file(path);
    if (file.size < 16) return;
    P h = file.bytes;
    unsigned floors = at<unsigned>(h,0), contours = at<unsigned>(h,4);
    unsigned points = at<unsigned>(h,8), segments = at<unsigned>(h,12);
    if (!floors || !contours || floors > INT_MAX/48 || contours > INT_MAX/12 ||
        16ull+16ull*floors+4ull*contours+12ull*points+12ull*segments > file.size) return;
    P records = h+16;
    P starts = records+16*floors;
    P vertices = starts+4*contours;
    P edges = vertices+12*points;
    unsigned nc = 0, np = 0, ns = 0;
    for (unsigned i=0; i<floors; ++i) {
        P row = records+16*i;
        if (at<unsigned>(row,4)>contours-nc || at<unsigned>(row,8)>points-np ||
            at<unsigned>(row,12)>segments-ns) return;
        nc += at<unsigned>(row,4);
        np += at<unsigned>(row,8);
        ns += at<unsigned>(row,12);
    }
    if (nc != contours || np != points || ns != segments || at<unsigned>(starts,0)) return;
    for (unsigned i=0; i<contours; ++i) {
        unsigned end = i+1 == contours ? points : at<unsigned>(starts,4*i+4);
        if (at<unsigned>(starts,4*i)>end) return;
    }
    P data = views::allocate(36);
    P levels = views::allocate(48*floors);
    P paths = views::allocate(12*contours);
    P work = views::allocate(12*segments);
    if (!data || !levels || !paths || !work) {
        for (P block : {data,levels,paths,work})
            if (block) game<void(__cdecl *)(P)>(gameEntry::freeGameObject)(block);
        return;
    }
    memcpy(data,h,16);
    at<P>(data,0x10) = levels;
    at<P>(data,0x14) = paths;
    at<P>(data,0x18) = vertices;
    at<P>(data,0x1c) = edges;
    at<P>(data,0x20) = work;
    memset(levels,0,48*floors);
    memset(work,0,12*segments);
    nc = np = ns = 0;
    for (unsigned i=0; i<floors; ++i) {
        P row = records+16*i, level = levels+48*i;
        at<int>(level,0) = at<int>(row,0);
        at<P>(level,0x28) = paths+12*nc;
        at<P>(level,0x20) = vertices+12*np;
        at<P>(level,8) = edges+12*ns;
        at<P>(level,12) = work+12*ns;
        nc += at<unsigned>(level,0x24) = at<unsigned>(row,4);
        np += at<unsigned>(level,0x1c) = at<unsigned>(row,8);
        ns += at<unsigned>(level,4) = at<unsigned>(row,12);
    }
    for (unsigned i=0; i<contours; ++i) {
        P contour = paths+12*i;
        unsigned first = at<unsigned>(starts,4*i);
        unsigned end = i+1 == contours ? points : at<unsigned>(starts,4*i+4);
        at<int>(contour,0) = 1;
        at<unsigned>(contour,4) = end-first;
        at<P>(contour,8) = vertices+12*first;
    }
    at<P>(scene,0xb0) = file.take();
    at<P>(scene,0xb4) = data;
    at<P>(scene,0xb8) = levels;
}

// GZA includes obsolete pointer values. Rebase every array into the file
// buffer and keep the mutable enable flags and output bits separately.
static void loadVisibility(P scene, const char *path)
{
    File file(path);
    if (file.size < 56) return;
    P masks = file.bytes;
    unsigned count = at<unsigned>(masks,0), bits = at<unsigned>(masks,16);
    unsigned words = at<unsigned>(masks,20);
    if (count > file.size/28 || bits > INT_MAX || words != (bits+31)/32 ||
        words < (at<unsigned>(scene,0x40)+31)/32 ||
        56ull+28ull*count+4ull*words*(count+2ull) > file.size) return;
    P enabled = views::allocate(4*(count+words));
    if (!enabled) return;
    P nodes = masks+56+16*count;
    P data = nodes+12*count;
    at<P>(masks,4) = enabled;
    at<int>(masks,8) = 0;
    at<P>(masks,12) = masks+56;
    at<P>(masks,0x18) = data;
    at<P>(masks,0x24) = data+4*words;
    at<unsigned>(masks,0x28) = bits;
    at<unsigned>(masks,0x2c) = words;
    at<P>(masks,0x30) = enabled+4*count;
    memset(enabled+4*count,0,4*words);
    at<P>(masks,0x34) = nodes;
    for (unsigned i=0; i<count; ++i) {
        at<int>(enabled,4*i) = 1;
        at<P>(nodes+12*i,8) = data+4*words*(i+2);
    }
    at<P>(scene,0x74) = file.take();
    at<int>(scene,0x38) = 1;
}

static void loadGeometry(P scene, const char *path)
{
    File file(path);
    if (file.size < 96) return;
    P bytes = file.bytes;
    auto header = [&](int index) { return at<unsigned>(bytes,4*index); };
    unsigned fixed = header(3), moving = header(4);
    if (!file.contains(96,fixed,68) || !file.contains(96+68*fixed,moving,284) ||
        !file.contains(header(5),moving,4) || !file.contains(header(7),header(6),12) ||
        header(9)>header(11) || !file.contains(header(11),header(10),12) ||
        !file.contains(header(13),header(12),2) || header(15)>file.size) return;
    auto keyOffset = [&](unsigned index) { return at<unsigned>(bytes+header(5),index*4); };
    // UVs occupy the space between the UV and face offsets. Header word
    // eight also includes coordinates outside this object array.
    unsigned uvCount = (header(11)-header(9))/8;
    auto objectAt = [&](unsigned i) {
        return bytes+96+68*std::min(i,fixed)+(i>fixed ? 284*(i-fixed) : 0);
    };
    for (unsigned i=0; i<fixed+moving; ++i) {
        P obj = objectAt(i);
        if (at<unsigned>(obj,4)>header(6) || at<unsigned>(obj,0)>header(6)-at<unsigned>(obj,4) ||
            at<unsigned>(obj,8)>uvCount || at<unsigned>(obj,12)>header(12) ||
            at<unsigned>(obj,20)>header(10) || at<unsigned>(obj,16)>header(10)-at<unsigned>(obj,20)) return;
        if (i>=fixed && (!at<unsigned>(obj,0xa8) ||
            !file.contains(keyOffset(i-fixed),at<unsigned>(obj,0xa8),32))) return;
    }
    P objects = views::allocate(4*(fixed+moving));
    P tracks = views::allocate(4+44*moving);
    if (!objects || !tracks) {
        if (objects) game<void(__cdecl *)(P)>(gameEntry::freeGameObject)(objects);
        if (tracks) game<void(__cdecl *)(P)>(gameEntry::freeGameObject)(tracks);
        return;
    }
    at<unsigned>(tracks,0) = moving;
    tracks += 4;
    memset(tracks,0,44*moving);
    at<P>(scene,0x90) = tracks;
    at<P>(scene,0x8c) = objects;
    at<P>(scene,0xc) = file.take();
    at<unsigned>(scene,0x40) = header(1);
    at<unsigned>(scene,0x44) = header(2);
    at<unsigned>(scene,0x48) = fixed;
    at<unsigned>(scene,0x4c) = moving;
    at<unsigned>(scene,0x50) = header(6);
    at<unsigned>(scene,0x54) = header(10);
    at<unsigned>(scene,0x58) = header(12);
    at<unsigned>(scene,0x5c) = header(14);
    at<unsigned>(scene,0x60) = header(16);
    P vertices = at<P>(scene,0x78) = bytes+header(7);
    P faces = at<P>(scene,0x7c) = bytes+header(11);
    P indices = at<P>(scene,0x80) = bytes+header(13);
    P uv = at<P>(scene,0x84) = bytes+header(9);
    at<P>(scene,0x88) = bytes+header(15);
    for (unsigned i=0; i<fixed+moving; ++i) {
        P obj = at<P>(objects,4*i) = objectAt(i);
        P points = at<P>(obj,4) = vertices+12*at<unsigned>(obj,4);
        at<P>(obj,8) = uv+8*at<unsigned>(obj,8);
        at<P>(obj,12) = indices+2*at<unsigned>(obj,12);
        at<P>(obj,20) = faces+12*at<unsigned>(obj,20);
        if (i<fixed) {
            for (int axis=0; axis<3; ++axis) {
                float low = 99999.f, high = -99999.f;
                for (int j=0; j<at<int>(obj,0); ++j) {
                    float value = at<float>(points,12*j+4*axis);
                    low = std::min(low,value);
                    high = std::max(high,value);
                }
                at<float>(obj,0x1c+4*axis) = (low+high)*0.5f;
            }
        } else {
            P track = tracks+44*(i-fixed);
            P keys = at<P>(obj,0xac) = bytes+keyOffset(i-fixed);
            int frames = at<int>(obj,0xa8);
            memset(obj+0x90,0,24);
            at<int>(obj,0x114) = 0;
            at<P>(track,4) = obj;
            at<int>(track,0x28) = frames;
            at<int>(track,0x10) = int(double(at<float>(keys,32*(frames-1)))*1000);
        }
    }
}

static P visibilityMask(unsigned count)
{
    P mask = views::allocate(12);
    if (!mask) return nullptr;
    unsigned words = (count+31)/32;
    at<unsigned>(mask,0) = count;
    at<unsigned>(mask,4) = words;
    P data = at<P>(mask,8) = views::allocate(words*4);
    if (data) memset(data,0,words*4);
    return mask;
}

extern "C" P __fastcall InitializeRoomResources(P scene, void *, const char *path, int budget, int flags, int mode)
{
    using views::invoke;
    memset(scene,0,0x24c);
    invoke(0x511a70,scene+0x174);
    invoke(0x511a70,scene+0x204);
    at<int>(scene,0x24) = 3;
    at<int>(scene,0x20) = *game<int *>(0x561b14);
    at<float>(scene,0xc8) = 300.f;
    at<int>(scene,0x98) = at<int>(scene,0x9c) = -1;
    at<int>(scene,0x28) = flags&6;
    at<int>(scene,0x30) = 512;

    char drive[_MAX_DRIVE], dir[_MAX_DIR], stem[_MAX_FNAME], file[_MAX_PATH];
    if (_splitpath_s(path,drive,sizeof drive,dir,sizeof dir,stem,sizeof stem,nullptr,0)) return scene;
    auto resource = [&](const char *extension) {
        return !_makepath_s(file,sizeof file,drive,dir,stem,extension);
    };
    if (resource(".XYZ")) loadGeometry(scene,file);
    if (resource(".GZA")) loadVisibility(scene,file);
    if (resource(".BSP")) invoke(0x50a835,scene,file);
    if (resource(".MAP")) LoadSceneTextureIndex(scene,nullptr,file,budget,mode);
    if (resource(".ATM")) LoadSceneImages(scene,nullptr,file);
    if (resource(".SND")) LoadSceneDirectory(scene,nullptr,file);
    if (resource(".CLS")) loadCollision(scene,file);
    if (resource(".STR")) LoadSceneMotion(scene,nullptr,file);
    if (at<P>(scene,0xa4)) LinkSceneSequences(scene,nullptr);
    unsigned count = at<unsigned>(scene,0x40);
    at<P>(scene,0x12c) = visibilityMask(count);
    at<P>(scene,0x128) = visibilityMask(count);
    if (P tree = at<P>(scene,0xcc)) at<P>(tree,0x88) = at<P>(scene,0x128);
    return scene;
}
}
