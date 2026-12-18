extern "C" char puzzleScratch[400];
struct BlockStore {
    char player[0x1ba5];
    char* Get(unsigned,int,int*);
};

char* BlockStore::Get(unsigned id,int reset,int* size)
{
    // These offsets and lengths are part of the saved player record.
    // Zero and unknown IDs share temporary storage outside the save.
    struct Block { char* base; int length; };
    Block blocks[]={
        {puzzleScratch,400},
        {player+0x141a,161},
        {player+0x14bb,95},
        {player+0x151a,75},
        {player+0x1565,83},
        {player+0x15b8,51},
        {player+0x15eb,101},
        {player+0x1650,89},
        {player+0x16a9,103},
        {player+0x1710,47},
        {player+0x173f,119},
        {player+0x17b6,59},
        {player+0x17f1,77},
        {player+0x183e,317},
        {player+0x197b,147},
        {player+0x1a0e,175},
        {player+0x1abd,57},
        {player+0x1af6,37},
        {player+0x1b1b,35},
        {player+0x1b3e,41},
        {player+0x1b67,31},
        {player+0x1b86,31},
    };
    Block block=blocks[id<22 ? id : 0];
    unsigned tag=0x20200000u+((id^0xffu)<<8)+id;
    auto* header=reinterpret_cast<unsigned*>(block.base);
    if (reset || (*header!=tag && *header!=0x202000ffu))
        for (int i=4;i<block.length;++i) block.base[i]=0;
    *header=tag;
    if (size) *size=block.length-4;
    return block.base+4;
}
