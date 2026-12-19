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
