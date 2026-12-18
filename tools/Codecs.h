// Apply the DVD decoder adaptations only to freshly exported pinned sources.
void replaceAll(string& s,string from,string to){
    size_t p=0;
    while((p=s.find(from,p))!=string::npos){s.replace(p,from.size(),to);p+=to.size();}
}
string normalized(fs::path file){
    auto s=readText(file); replaceAll(s,"\r\n","\n");return s;
}
void generated(string file,string s,string expected){
    s+='\n';
    require(digest(s.data(),s.size())==expected,"Unexpected generated file: "+file);
    save(file,s);
}
void prepare(){
    fs::create_directories("obj");
    string list=normalized("ittiam/CMakeLists.txt"),files;
    regex pattern("\\$\\{MPEG2_ROOT\\}/((?:common|decoder)/\\w+\\.c)\"");
    for(sregex_iterator it(list.begin(),list.end(),pattern),end;it!=end;++it){
        string name=(*it)[1];
        if(name!="common/ithread.c")files+="ittiam/"+name+"\n";
    }
    CHECK(!files.empty());files.pop_back();
    generated("files.rsp",files,"45c4f6fa64ab2cee358db58a64179f4b3b3115ffda5353fa7c2e66af9e03c84c");
    auto head=[](string path,string marker){
        auto s=normalized(path);auto pos=s.find(marker);CHECK(pos!=string::npos);return s.substr(0,pos);
    };
    auto video=head("ittiam/decoder/x86/impeg2d_function_selector.c","    switch(")+
        "}\nvoid impeg2d_init_arch(void *p){((dec_state_t*)p)->e_processor_arch=ARCH_X86_GENERIC;}";
    generated("select_video.c",video,"dacc7ae05754662fa9003970f949d5306b74cfcd31fdb9dfbb39cab20e3dcea4");
    replaceAll(video,"impeg2d_init_function_ptr_generic(pv_codec);",
        "impeg2d_init_function_ptr_generic(pv_codec); impeg2d_init_function_ptr_sse42(pv_codec);");
    generated("select_sse.c",video+"\n","b02320c926e3f9fe730440652ea1c2c8be64e7dce7ba9d430cc61748fc90b08b");
    generated("select_fields.c",head("ittiam/common/x86/ideint_function_selector.c","    switch(")+
        "} ICV_ARCH_T ideint_default_arch(void){return ICV_X86_GENERIC;}",
        "38eea4150466070dc382db0877d42f034f073fdcf13c1e29e7f3037717103f08");
    auto api=head("ittiam/fuzzer/mpeg2_dec_fuzzer.cpp","void Codec::decodeHeader");
    replaceAll(api,"private:","public:");
    replaceAll(api,"3840","720");replaceAll(api,"2160","480");
    replaceAll(api,"mDeinterlace = 1","mDeinterlace = 0");
    replaceAll(api,"mKeepThreadsActive = 1","mKeepThreadsActive = 0");
    replaceAll(api,"free(ps_mem_rec->pv_base)","_aligned_free(ps_mem_rec->pv_base)");
    replaceAll(api,"free(mOutBufHandle.pu1_bufs[i])","_aligned_free(mOutBufHandle.pu1_bufs[i])");
    replaceAll(api,"#include <stddef.h>","#include <malloc.h>\nstatic int posix_memalign(void**p,size_t a,size_t n){*p=_aligned_malloc(n,a);return !*p;}\n#include <stddef.h>");
    generated("api.inc",api,"65bde01958b23e416fa110822f34a2c28d3eb58b534c8969eb3458acc4c898f5");
    auto hdr=normalized("ittiam/decoder/impeg2d_dec_hdr.c");
    string decl="IMPEG2D_ERROR_CODES_T impeg2d_dec_slice(dec_state_t *ps_dec)";
    replaceAll(hdr,decl,normalized("conceal.inc")+"\n"+decl);
    replaceAll(hdr,"ps_dec->u2_mb_y    = u4_slice_vertical_position;",
        "fill_gap(ps_dec,u4_slice_vertical_position); ps_dec->u2_mb_y    = u4_slice_vertical_position;");
    replaceAll(hdr,"e_error = impeg2d_dec_slice(ps_dec);",normalized("row.inc"));
    generated("recovered.c",hdr,"e012f7fed875d8f876861afd4eda9cb7e281a2f9a5bdb0375f6a22d73b705532");
    fs::copy("ac3/src","audio-v2",fs::copy_options::recursive|fs::copy_options::overwrite_existing);
    auto audio=normalized("ac3/src/decoder/AC3Imdct.h");
    replaceAll(audio,"float x = i * (256 - i)","// Study adaptation: the Bessel helper expects the square of the full argument.\n    float x = 4.0f * i * (256 - i)");
    generated("audio-v2/decoder/AC3Imdct.h",audio,"fb5c1b1d546ef774205c59737053a574b5f0e2f4ae02859be179126b65495071");
    cout<<"Verified seven decoder inputs.\n";
}
