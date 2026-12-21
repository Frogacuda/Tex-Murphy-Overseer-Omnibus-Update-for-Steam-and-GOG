// Exercise the player's linked command table without starting the window,
// opening a device or touching a player profile.
#include "../game-abi.h"
#include "../game-addresses.h"
#include "../render/scripts/response-label.h"
#include "../render/puzzles/brain-travel.h"
#include "../render/puzzles/chess-turn.h"
#ifdef NDEBUG
#error Gameplay checks require assertions
#endif
#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>

using namespace gameAbi;
namespace {
unsigned char machine[0xa00], program[65536];
Record &pc = at<Record>(machine, 0x14);
auto commands = game<Method<void> *>(0x53d5c0);

void start(std::initializer_list<unsigned char> bytes)
{
    memset(machine, 0, sizeof machine);
    slot(gameSlot::script) = machine;
    at<Record>(machine, 0x10) = program;
    pc = program + 257; // deliberately unaligned
    memcpy(pc, bytes.begin(), bytes.size());
}

void step()
{
    unsigned opcode = *pc++;
    assert(opcode < 174);
    commands[opcode](machine);
}

void conversation()
{
    // High-byte addresses, adjacent strings and the unused third slot
    // follow the two-answer layout in the character scripts.
    constexpr char labels[] = "^1\0Ask about\0End conversation\0\0^2\0Offer from inventory";
    memcpy(program + 0x200, labels, sizeof labels);
    start({0,2, 13,2, 30,2, 0x38,1,0,3, 0x38,2,0,4});
    auto read = [] { return game<Method<Record>>(0x4143ef)(machine); };
    int count = 0;
    scriptChoice::readRows(3, read, [&](Record text, int action) {
        assert(count < 2 && action == (count ? 0 : 1));
        assert(!strcmp(reinterpret_cast<char *>(text), count ? "End conversation" : "Ask about"));
        ++count;
    });
    assert(count == 2 && pc == program + 263);
    at<Record>(machine, 0x1c) = pc;
    unsigned char panel[0x2b2]{};
    game<Method<void,int>>(0x42ecd8)(panel, 1);
    assert(at<unsigned>(machine,7) == 2 && machine[0x20]);
    at<unsigned>(machine,11) = 0x1234;
    pc = nullptr;
    auto accept = game<Method<int>>(0x41430f);
    assert(accept(machine) && !accept(machine));
    assert(machine[0] && pc == program + 263 && *game<unsigned short *>(0x567bf7) == 0x1234);
    step();
    assert(pc == program + 267);
    step();
    assert(pc == program + 1024);
    start({31,2, 0,2, 13,2});
    count = 0;
    scriptChoice::readRows(3, read, [&](Record text, int action) {
        if (!count) assert(!strcmp(reinterpret_cast<char *>(text), "Offer from inventory"));
        assert(action == 2-count);
        ++count;
    });
    assert(count == 3 && pc == program + 263);
}

void lists()
{
    start({});
    short words[] = {0, 1234, -2, -1, 42};
    auto read = game<Method<short*,short*>>(0x41447f);
    auto get = game<Method<int,int>>(0x41468a);
    assert(read(machine,words) == words+4);
    assert(get(machine,0)==0 && get(machine,1)==1234);
    assert(get(machine,2)==-1 && get(machine,3)==-1);
    unsigned char values[] = {0,128,254,255,42};
    struct Bank { unsigned read, get; };
    for (auto bank : {Bank{0x4144e1,0x414794}, Bank{0x41454b,0x4146da}, Bank{0x4145b5,0x414737}}) {
        auto load = game<Method<Record,Record>>(bank.read);
        auto value = game<Method<int,int>>(bank.get);
        assert(load(machine,values)==values+4);
        assert(value(machine,0)==0 && value(machine,1)==128 && value(machine,2)==254);
        assert(value(machine,3)==-1 && value(machine,-1)==-1);
    }
}

void variables()
{
    auto bytes = game<Record>(0x5677f7);
    for (int value : {0,1,127,128,255}) {
        for (int test : {0,1,127,128,255}) {
            for (unsigned char op : {0x0d,0x48,0x75,0x76}) {
                start({0x0c,3,1,(unsigned char)value, op,3,1,(unsigned char)test,0x34,0x12});
                step();
                assert(pc == program + 261 && bytes[259] == value);
                step();
                bool take = op == 0x0d ? value == test : op == 0x48 ? value != test :
                            op == 0x75 ? value > test : value < test;
                assert(pc == program + (take ? 0x1234 : 267));
            }
        }
    }
    bytes[259] = 255;
    start({0x66,3,1,1,0x41,0,5,0});
    step();
    assert(bytes[259] == 0);
    step();
    assert(pc == program + 1280);
    *pc = 0x39;
    step();
    assert(pc == program + 264);
    step();
    assert(machine[1] == 1);
}
}


namespace {
unsigned char board[0x1800];
auto &result = *game<Record>(0x5677f7);
Record piece(int i) { return board + 0x548 + 58*i; }

void grille()
{
    memset(board, 0, sizeof board);
    auto snap = game<Method<void,Record>>(0x49cc9a);
    auto tile = piece(0);
    const int *target = game<int *>(0x540f48);
    for (int i=0; i<10; ++i, target+=3) {
        int x=72+18*target[0], y=89+18*target[1];
        at<int>(tile,8)=x+7;
        at<int>(tile,12)=y-8;
        tile[32]=0xff;
        tile[33]=static_cast<unsigned char>(target[2]);
        tile[34]=2;
        tile[35]=7;
        snap(board,tile);
        assert(at<int>(tile,24)==x && at<int>(tile,28)==y);
        assert(!tile[32] && tile[33]==target[2] && tile[34]==2 && tile[35]==7);
    }
}

void sharedSnapTargets()
{
    memset(board,0,sizeof board);
    at<int>(board,0x53c)=2;
    at<short>(board,0x140)=40;
    at<short>(board,0x142)=60;
    auto tile=piece(0);
    at<int>(tile,8)=42;
    at<int>(tile,12)=59;
    for (auto id : {0x430f6a,0x490999}) {
        for (int angle=0;angle<8;++angle) {
            memset(tile+24,0xff,12);
            tile[33]=static_cast<unsigned char>(angle);
            tile[34]=2;
            tile[35]=7;
            game<Method<void,Record>>(id)(board,tile);
            assert(at<int>(tile,24)==40 && at<int>(tile,28)==60);
            assert(tile[32]==1 && tile[33]==angle && tile[34]==2 && tile[35]==7);
        }
    }
}

void pieceRecords()
{
    unsigned char profile[0x1ba5], expected[sizeof profile];
    for (int j=0;j<13;++j) {
        auto def=game<Record>(0x53b8f8)+118*j;
        int count=def[28], size=0;
        unsigned id=at<unsigned>(def,35);
        assert(id==unsigned(j+1) && count>0 && count<=50);
        memset(profile,0xa5,sizeof profile);
        auto record=game<Method<Record,unsigned,int,int*>>(0x446263)(profile,id,0,&size);
        assert(size>=23+6*count && record>=profile && record+size<=profile+sizeof profile);
        memset(record,0xa5,size);
        memcpy(expected,profile,sizeof profile);
        auto layout=expected+(record-profile)+17;
        at<short>(layout,0)=short(count);
        layout[2+6*count]=3;

        memset(board,0,sizeof board);
        at<int>(board,0x119)=count;
        at<Record>(board,0x10a0)=piece(count-1);
        at<Record>(board,0x10a8)=record;
        at<Record>(board,0x10ac)=record+17;
        at<Record>(board,0x10b0)=record+19+6*count;
        board[0x11fd]=3;
        // Reverse the drawing order so it cannot be confused with storage order.
        for (int i=0;i<count;++i) {
            auto tile=piece(i);
            at<Record>(tile,0x32)=i ? piece(i-1) : nullptr;
            at<int>(tile,8)=i-20;
            at<int>(tile,12)=400-i;
            tile[33]=i%8;
            tile[34]=def[34];
            auto dst=layout+2+6*i;
            at<short>(dst,0)=short(i-20);
            at<short>(dst,2)=short(400-i);
            dst[4]=i%8;
            dst[5]=static_cast<unsigned char>(count-1-i);
        }
        game<Method<void>>(0x43547d)(board);
        assert(!memcmp(profile,expected,sizeof profile));
        board[0x11fd]=0;
        game<Method<void>>(0x434eba)(board);
        assert(board[0x11fd]==3);
    }
}

void domino()
{
    memset(board, 0, sizeof board);
    Record cells = board + 0x120b;
    Record masks = cells + 40;
    auto place = game<Method<void,Record>>(0x417cb0);
    auto wide = game<Method<int,Record,int,int>>(0x416cec);
    auto vertical = game<Method<int,Record,int,int>>(0x417028);
    auto tile = piece(0);
    for (int row = 0; row < 5; ++row) {
        for (int col = 0; col < 7; ++col) {
            memset(cells, 255, 40);
            memset(masks, 0, 5);
            at<int>(tile,8) = at<int>(tile,24) = 110+60*col;
            at<int>(tile,12) = at<int>(tile,28) = 110+60*row;
            at<int>(tile,16) = at<int>(tile,8)+119;
            at<int>(tile,20) = at<int>(tile,12)+59;
            int index = 8*row+col;
            cells[index+1] = 3;
            place(board,tile);
            assert(cells[index] == 255 && cells[index+1] == 3 && masks[row] == 0);
            cells[index+1] = 255;
            place(board,tile);
            assert(!cells[index] && !cells[index+1] && masks[row] == (3 << col));
            memset(masks, 255, 5);
            assert(wide(board,tile,row,col) == (row == 4));
            if (row < 4) cells[index+8] = 99;
            assert(wide(board,tile,row,col));
        }
    }
    assert(!wide(board,tile,3,7));
    at<int>(tile,20) = at<int>(tile,12)+119;
    assert(vertical(board,tile,3,0) && !vertical(board,tile,4,0));
}

void solutions()
{
    memset(board,0,sizeof board);
    at<int>(board,0x115) = 3;
    auto &count = at<int>(board,0x119);
    auto check = game<Method<int>>(0x4348e2);
    count = 1;
    at<int>(piece(0),8) = -3;
    result = 0;
    assert(check(board) && result);
    at<int>(piece(0),8) = -4;
    result = 0;
    assert(!check(board) && !result);
    // Both card layouts have a second bank of targets for a half turn.
    for (int variant : {3,5}) {
        at<int>(board,0x121) = variant;
        count = game<Record>(0x53b8f8)[118*variant+28];
        at<int>(board,0x53c) = count;
        for (int i=0;i<count;++i) {
            auto target = board+0x13c+4*(count+i);
            at<int>(piece(i),8) = at<short>(target,0) = short(40+20*i);
            at<int>(piece(i),12) = at<short>(target,2) = short(200-10*i);
            piece(i)[33] = 4;
        }
        result = 0;
        assert(check(board) && result);
        for (int i=0;i<count;++i) {
            result = 0;
            piece(i)[33] = 2;
            assert(!check(board) && !result);
            piece(i)[33] = 4;
            at<int>(piece(i),8) += 6;
            assert(!check(board) && !result);
            at<int>(piece(i),8) -= 6;
        }
    }
    memset(board,0,sizeof board);
    count = 9;
    auto magic = game<Method<int>>(0x44c87c);
    int positions[] = {7,0,5,2,4,6,3,8,1};
    for (int i=0;i<9;++i) piece(i)[32] = positions[i];
    result = 0;
    assert(magic(board) && result);
    std::swap(piece(1)[32],piece(2)[32]);
    result = 0;
    assert(!magic(board) && !result);
    auto queens = game<Method<int>>(0x490cad);
    count = 8;
    int cols[] = {0,1,2,3,4,5,6,7};
    int wins = 0;
    do {
        for (int i=0;i<8;++i) piece(i)[32] = 8*i+cols[i];
        result = 0;
        bool solved = queens(board) != 0;
        assert(result == int(solved));
        wins += solved;
    } while (std::next_permutation(cols,cols+8));
    assert(wins == 92);
}

void maze()
{
    memset(board,0,sizeof board);
    auto direction = game<Method<void,int,int,int*,int*>>(0x4134ea);
    auto step = game<Method<int,int,int,int*,unsigned char*>>(0x413135);
    auto dirs = game<POINT*>(0x53a680);
    for (int i=0;i<8;++i) {
        int heading{}, side{};
        direction(board,dirs[i].x,dirs[i].y,&heading,&side);
        assert(heading == i && abs(side) == 1);
    }
    unsigned char pages[3][3] = {{5,0,0},{2,0,0},{3,0,0}};
    for (int i=0;i<3;++i) at<Record>(board,0x4df+4*i) = pages[i];
    int level = -1;
    unsigned char cell = 0;
    assert(step(board,0,0,&level,&cell) && level == 0 && cell == 5);
    pages[0][0] = 6;
    assert(step(board,0,0,&level,&cell) && level == 1 && cell == 2);
    assert(!step(board,1,0,&level,&cell) && level == 1 && cell == 2);
    pages[1][0] = 7;
    assert(step(board,0,0,&level,&cell) && level == 0 && cell == 6);
    int x=200,y=180, recorded=0, draws=0;
    auto walk = [&](int target,bool blocked) {
        return brain::travel(x,y,target,y,
            [&](int dx,int dy,int *h,int *s){ direction(board,dx,dy,h,s); },
            [&](int dir){ if (blocked) return false; x+=dirs[dir].x; y+=dirs[dir].y; return true; },
            [&](int,int){ ++recorded; }, [&](int,int){ ++draws; });
    };
    assert(!walk(700,false) && x==216 && recorded==16 && draws==1);
    x=600; y=300;
    assert(walk(700,true)==24 && x==600 && draws==1);
    assert(!walk(700,false) && x==624 && draws==2);
}

int launches;
void __cdecl countLaunch(int first, int second)
{
    assert(first == 0x8001 && second == 0xfffe);
    ++launches;
}

void puzzleDispatch()
{
    using Launch = void (__cdecl *)(int,int);
    auto entries = game<Record>(0x53a7d0);
    int unused = 0;
    for (int i=0;i<32;++i) {
        Record entry = entries + 5*i;
        auto original = at<Launch>(entry,0);
        assert(original);
        if (original == game<Launch>(0x41424c)) ++unused;
        // Exercise the real packed dispatch without opening a modal window.
        unsigned char flags = entry[4];
        at<Launch>(entry,0) = countLaunch;
        entry[4] = 2;
        start({0x2f,(unsigned char)i,1,128,254,255});
        step();
        assert(launches == i+1 && pc == program+263);
        at<Launch>(entry,0) = original;
        entry[4] = flags;
    }
    assert(unused == 4);
    start({0x2f,32,1,128,254,255});
    step();
    assert(launches == 32 && pc == program+263);
}

void tiles()
{
    memset(board,0,sizeof board);
    at<int>(board,0x119) = 6;
    unsigned char sequence[] = {40,47,4,9,23,57};
    for (int i=0;i<6;++i) {
        piece(i)[32] = sequence[i];
        at<int>(piece(i),16) = 59;
        at<int>(piece(i),24) = 30;
    }
    auto check = game<Method<int>>(0x48d52d);
    result = 0;
    assert(check(board) && result);
    for (int i=0;i<6;++i) {
        result = 0;
        ++piece(i)[32];
        assert(!check(board) && !result);
        --piece(i)[32];
    }
}

void letterGrid()
{
    memset(board,0,sizeof board);
    auto match = game<Method<int>>(0x498dfa);
    memset(board+0x4df,' ',105);
    memset(board+0x549,' ',105);
    board[0x4df]='a';
    board[0x549]='A';
    assert(match(board));
    board[0x549+104]='X';
    assert(!match(board));
}

void profileLists()
{
    auto player = game<Record>(gameSlot::profile);
    memset(player, 0, 0x1ba6);
    auto topics = game<Method<void,int,int>>(0x446641);
    auto destinations = game<Method<void,int,int>>(0x44692f);
    auto primary = game<Method<void,int,int>>(0x44672e);
    auto secondary = game<Method<void,int,int>>(0x446768);
    auto &count = at<short>(player,0xaf1);
    topics(player,7,1);
    assert(count==1 && at<short>(player,0xafb)==7);
    topics(player,0,1);
    topics(player,9,1);
    assert(count==3 && at<short>(player,0xafb)==0 && at<short>(player,0xafd)==9);
    topics(player,7,2);
    topics(player,7,1);
    assert(count==2);
    topics(player,7,8);
    topics(player,7,1);
    assert(count==3);
    primary(player,383,1);
    secondary(player,24,1);
    assert(at<short>(player,0x771)==383 && at<short>(player,0x13cf)==24);
    unsigned char before[0x1ba6];
    memcpy(before,player,sizeof before);
    primary(player,384,1);
    secondary(player,25,1);
    topics(player,-1,1);
    topics(player,128,1);
    destinations(player,128,1);
    assert(!memcmp(before,player,sizeof before));
    for (short invalid : {-1,128,129}) {
        count = invalid;
        topics(player,6,1);
        assert(count==invalid && !player[0xa71+6]);
    }
    count = 3;
    start({});
    assert((game<Method<int,unsigned>>(0x4149ac)(machine,0)==-1));
    // The stash opcode must not overwrite its backup on a second call.
    slot(0x53b118) = nullptr;
    destinations(player,1,1);
    destinations(player,59,1);
    destinations(player,3,1);
    destinations(player,64,1);
    auto travel = player + 0x107b;
    assert(at<short>(travel,128)==2 && at<short>(travel,138)==1 && at<short>(travel,140)==59);
    assert(travel[3]==1 && travel[64]==1);
    travel[1] = 2;
    at<short>(travel,130) = 1;
    unsigned char saved[394];
    memcpy(saved,travel,sizeof saved);
    start({0x9e,0x9e,0x9f});
    step();
    assert(player[0x1ba5] && !at<short>(travel,128) && travel[1]==2);
    assert(!travel[3] && !travel[59] && !travel[64]);
    step();
    assert(!memcmp(saved,travel+394,sizeof saved));
    step();
    assert(!player[0x1ba5] && !memcmp(saved,travel,sizeof saved));
    start({0x78,42,0,42,0,5,0});
    step();
    assert(pc==program+264 && *game<Record>(0x5677f7+5)==42);
}

void captionRevisions()
{
    // Two subtitle revisions. The older one exactly fills its sector.
    DWORD data[256]{};
    constexpr DWORD text = 0x726c7454, signature = 0x544f4f46;
    for (int start : {0,128}) {
        auto block = data + start;
        block[0] = 0x74706353;
        block[1] = start ? 11 : 10;
        block[2] = 21;
        block[8] = 472;
        block[118] = 24;
        block[123] = start ? 'B' : 'A';
        block[124] = 496;
        block[125] = 512;
        block[126] = text;
        block[127] = signature;
    }
    data[9] = 1;
    data[10] = 24;
    char path[MAX_PATH]{};
    assert(GetTempFileNameA(".", "cap", 0, path));
    auto check = [&](int version, char expected) {
        FILE *file{};
        assert(!fopen_s(&file,path,"wb"));
        assert(fwrite(data,1,sizeof data,file)==sizeof data);
        assert(!fclose(file));
        Record records{};
        int count = 0;
        auto read = game<int(__cdecl *)(const char*,Record*,int*,unsigned)>(0x4437af);
        assert(read(path,&records,&count,0)==version);
        if (version) {
            assert(count==1 && records && records[20]==expected);
            game<void(__cdecl *)(Record)>(gameEntry::freeGameObject)(records);
        } else assert(!count && !records);
    };
    check(10,'A');
    data[128+9] = 1;
    data[128+10] = 24;
    check(11,'B');
    data[128+124] = 495; // Last byte lies in padding, outside the declared data.
    check(0,0);
    assert(DeleteFileA(path));
}

void helpNavigation()
{
    unsigned char history[0x2fb]{}, list[0x180]{}, button[0x30]{};
    auto push = game<Method<void,int>>(0x421764);
    auto back = game<Method<int>>(0x421838);
    auto next = game<Method<int>>(0x421884);
    auto get = game<Method<int,int>>(0x4218d9);
    auto load = game<Method<Record,int>>(0x421496);
    auto label = game<Method<int,int,char*>>(0x42162f);
    int offsets[] = {-1,-1,-1};
    at<int*>(history,0x116) = offsets;
    at<int>(history,15) = 3;
    at<int>(history,0x2f3) = -1;
    char name[256]{};
    for (int id : {-1,3,500}) {
        push(history,id);
        assert(!label(history,id,name) && !load(history,id));
    }
    assert(get(history,-1)==-1 && next(history)==-1 && back(history)==-1);
    for (int i=0;i<60;++i) push(history,i%3);
    assert(get(history,0)==1 && get(history,49)==2 && get(history,50)==-1);
    assert(next(history)==-1 && back(history)==1 && next(history)==2);

    // An empty search or cleared history can still receive OK.
    memset(board,0,sizeof board);
    at<int>(button,0x24)=0x806;
    for (int row : {-1,0,1}) {
        at<int>(list,0x88)=row;
        at<Record>(board,0x105)=list;
        at<int>(board,0x10d)=924;
        game<Method<void,Record,int>>(0x41fa32)(board,button,100);
        assert(at<int>(board,0x10d)==-1);
        at<Record>(board,0x101)=list;
        at<int>(board,0x105)=-1;
        game<Method<void,Record,int>>(0x41feb7)(board,button,100);
    }
}

void jigsawClues()
{
    // A group ID in the open, completion or hint tables must name a
    // directory entry. A clue ID in that position can overwrite other banks.
    auto requirements=game<int**>(0x53a178);
    for (unsigned address : {0x53a360u,0x53a3c8u,0x53a410u}) {
        auto row=game<short*>(address);
        while (*row!=-1) {
            assert(unsigned(*row)<1024);
            for (++row; *row!=-1; ++row)
                assert(unsigned(*row)<81 && requirements[*row]);
            ++row;
        }
    }

    unsigned char saved[0x1ba6];
    auto profile=game<Record>(gameSlot::profile);
    memcpy(saved,profile,sizeof saved);
    memset(profile,0,sizeof saved);
    auto& changed=*game<Record>(0x569631);
    auto before=changed;
    auto discover=game<void(__cdecl *)(int)>(0x40e71f);
    auto groups=game<Record>(0x56862b);
    auto& score=*game<unsigned short*>(0x56773d);
    auto travel=game<Record>(0x5686ab);
    constexpr unsigned travelSize=394;
    game<Method<void>>(0x446b6a)(profile);
    discover(554); // Examine Gideon's jigsaw pieces.
    assert(groups[65]==1 && score==1);
    assert(!memcmp(travel,travel+travelSize,travelSize));
    game<Method<void>>(0x446a95)(profile);
    assert(!travel[43]);
    discover(554);
    assert(groups[65]==1 && score==1);
    discover(555);
    assert(groups[65]==2 && score==2);
    game<void(__cdecl *)(int)>(0x40e80d)(554);
    assert(groups[65]==2 && score==2);
    memcpy(profile,saved,sizeof saved);
    changed=before;
}

void hintBook()
{
    memset(board,0,sizeof board);
    auto push = game<Method<void,unsigned>>(0x40fe22);
    auto back = game<Method<unsigned>>(0x40fdc6);
    auto current = game<Method<unsigned>>(0x40fdf9);
    // Bricks with a completed first page. A repeated click on its former
    // directory row must not read clue -1, spend points or draw answer 25.
    unsigned char button[0x30]{};
    at<int>(button,0x24)=2207;
    auto select = game<Method<void,Record,int>>(0x40e163);
    int clues[18]{160};
    at<int*>(board,0x221)=clues;
    at<int>(board,0x21d)=18;
    auto& score=*game<short*>(0x56773d);
    const auto before=score;
    auto ignored = [&](int index,int row) {
        at<int>(board,0x20d)=index;
        at<int>(board,0x215)=row;
        select(board,button,100);
        assert(score==before && at<int>(board,0x215)==row);
    };
    ignored(-1,25);
    ignored(-1,6);
    ignored(18,6);
    ignored(0,-1);
    ignored(0,5);
    auto& flags=game<Record>(0x56822b)[160];
    const auto savedFlags=flags;
    for (int state : {1,2,3}) {
        flags=static_cast<unsigned char>(state);
        ignored(0,6);
    }
    flags=savedFlags;
    memset(board,0,sizeof board);
    at<int>(board,0x1dd) = 7;
    at<int>(board,0x20d) = -1;
    for (unsigned i=0;i<=37;++i) {
        push(board,i);
        assert(current(board)==i);
    }
    for (unsigned i=36;i>0;--i) {
        assert(back(board)==i-1);
        push(board,i);
        assert(current(board)==i);
    }
    assert(back(board)==0);
    for (unsigned i=1;i<=50;++i) push(board,i);
    assert(at<int>(board,0x209)==40 && current(board)==39);
    assert(at<int>(board,0x1dd)==7 && at<int>(board,0x20d)==-1);
}

void gridMovement()
{
    memset(board,0,sizeof board);
    auto &row = at<int>(board,0x5b7);
    auto &col = at<int>(board,0x5bb);
    auto up = game<Method<void>>(0x49794b);
    auto down = game<Method<void>>(0x4977ac);
    auto left = game<Method<void>>(0x497839);
    auto right = game<Method<void>>(0x4978c1);
    at<int>(board,0x5b3) = 4;
    for (int i=0;i<5;++i) at<int>(board,0x5c3+i*4) = 3;
    memset(board+0x4df,' ',105);
    memcpy(board+0x4df,"A B",3);
    board[0x4df+84] = 'C';
    up(board);
    assert(row==4);
    down(board);
    right(board);
    assert(row==0 && col==2);
    left(board);
    assert(col==0);
    row=1; col=1;
    down(board); up(board); left(board); right(board);
    assert(row==1 && col==1);
    at<int>(board,0x5c3+4)=0;
    left(board); right(board);
    assert(row==1 && col==1);
}

void puzzleRecords()
{
    unsigned char profile[0x1ba6]{};
    auto bind = [&](int id) {
        memset(board,0,sizeof board);
        int size = 0;
        auto record = game<Method<Record,unsigned,int,int*>>(0x446263)(profile,id,0,&size);
        assert(size >= (id==18 ? 25 : 155));
        at<Record>(board,0x1ad) = record;
        at<Record>(board,0x1b1) = record+17;
        at<Record>(board,0x1b5) = record+21;
    };
    for (int selected=-1;selected<5;++selected) {
        bind(15);
        at<int>(board,0x5f9) = selected;
        for (int i=0;i<5;++i) board[0x577+26*i] = 'A'+i;
        game<Method<void>>(0x45837a)(board);
        bind(15);
        game<Method<void>>(0x458328)(board);
        assert(at<int>(board,0x601)==selected);
        for (int i=0;i<5;++i) assert(board[0x577+26*i]=='A'+i);
    }
    auto reset = game<Method<void>>(0x41b4ef);
    auto save = game<Method<void>>(0x41b540);
    auto dials = [&](int a,int b,int c) {
        assert(at<int>(board,0x4f7)==a && at<int>(board,0x54f)==b && at<int>(board,0x5a7)==c);
    };
    bind(18);
    reset(board);
    dials(22,14,22);
    // One clockwise turn of the 32-tooth wheel.
    at<int>(board,0x54f) = 0;
    at<int>(board,0x5a7) = 20;
    save(board);
    bind(18);
    reset(board);
    dials(22,0,20);
    for (int invalid : {0,1,32,255}) {
        at<int>(board,0x4f7)=invalid;
        at<int>(board,0x54f)=at<int>(board,0x5a7)=0;
        save(board);
        bind(18);
        reset(board);
        dials(22,14,22);
    }
}

void narrowText()
{
    using Wrap = char* (__cdecl *)(char*,int,unsigned char,char*,int*,void*,unsigned char);
    auto wrap = game<Wrap>(gameEntry::wrapMovieCaption);
    unsigned char font[1024]{};
    memset(font+0x218,8,256);
    char text[] = "AB", line[8]{};
    int width = 0;
    for (int limit : {-1,0,7,8,15}) {
        assert(wrap(text,limit,0,line,&width,font,0)==text+1);
        assert(width==8 && !strcmp(line,"A"));
    }
    assert(wrap(text,16,0,line,&width,font,0)==text+2 && !strcmp(line,"AB"));
    assert(wrap(text,7,1,line,&width,font,0)==text+2 && !line[0] && !width);
    auto copy = game<Method<void,char*,int>>(0x4cf9c1);
    copy(board,text,0);
    copy(board,nullptr,1);
    assert(!strcmp(text,"AB"));
}

void animationFrames()
{
    unsigned char track[48]{}, model[180]{};
    auto set = game<Method<void,int>>(0x513dd2);
    set(track,0);
    at<Record>(track,4) = model;
    at<int>(track,20) = 1;
    set(track,3);
    assert(!at<int>(track,0) && !at<int>(model,0x90) && at<int>(track,20));
    at<int>(model,0xa8) = 4;
    set(track,-1);
    assert(at<int>(track,20));
    set(track,10);
    assert(at<int>(track,0)==3 && at<int>(model,0x90)==3 && !at<int>(track,20));
}

void scoreBranches()
{
    auto table = game<Record>(0x563cf4);
    auto &group = *game<Record>(0x563938);
    auto &request = *game<Record>(0x5639c8);
    auto &pending = *game<Record>(0x5639cc);
    auto &delayed = *game<Record>(0x56394c);
    auto &immediate = *game<Record>(0x56393c);
    memset(table,0,100);
    table[91] = table[99] = 1;
    group = 0;
    start({0x23,10, 0x60,9, 0x61,5, 0x62,8});
    step();
    assert(group==9 && request==91 && pending && delayed);
    step();
    assert(request==99);
    step();
    assert(request==91 && immediate);
    step();
    assert(group==0 && request==8);
    group=9;
    request=91;
    pending=delayed=immediate=0;
    start({0x23,0, 0x23,11, 0x60,10, 0x61,255, 0x62,10, 0x24,0,1, 0x24,11,0});
    for (int i=0;i<7;++i) {
        step();
        assert(group==9 && request==91 && !pending && !delayed && !immediate);
    }
    assert(pc==program+273);
}

void listRows()
{
    memset(board,0,sizeof board);
    int offsets[] = {0,120,240};
    unsigned char data[360]{};
    memset(data+8,'X',100);
    memcpy(data+128,"Selected",9);
    at<int>(board,0x84) = 3;
    at<int>(board,0x88) = 1;
    at<int*>(board,0xb0) = offsets;
    at<Record>(board,0xd8) = data;
    auto copy = game<Method<int,int,char*,int>>(0x4e5439);
    char label[112];
    for (int limit : {0,1,2,80,100,101,102}) {
        memset(label,'?',sizeof label);
        int length = copy(board,0,label,limit);
        assert(label[limit]=='?');
        if (!limit) { assert(!length); continue; }
        assert(length==std::min(100,limit-1) && !label[length]);
        assert(!memcmp(label,data+8,length));
    }
    assert(!copy(board,-1,label,80) && !label[0]);
    auto remove = game<Method<void,int>>(0x4e527f);
    remove(board,-1);
    remove(board,3);
    assert(at<int>(board,0x84)==3);
    at<int>(board,0x8c) = 1;
    at<int>(board,0x90) = 2;
    remove(board,0);
    assert(at<int>(board,0x8c)==0);
    assert(at<int>(board,0x88)==0 && copy(board,0,label,80)==8 && !strcmp(label,"Selected"));
    data[124] = 1;
    at<int>(board,0xac) = 1;
    remove(board,0);
    assert(!at<int>(board,0xac));
    assert(at<int>(board,0x88)==-1 && at<int>(board,0x84)==1);
}

void actionGrid()
{
    memset(board,0,sizeof board);
    auto add = game<Method<int,int>>(0x481cbd);
    auto find = game<Method<int,int,int>>(0x482782);
    auto press = game<Method<void,int,int>>(0x48227e);
    for (int i=0;i<4;++i) {
        assert(add(board,1<<i));
        Record r = board + 0x149 + 16*i;
        at<int>(r,0)=i*40;
        at<int>(r,8)=i*40+29;
        at<int>(r,12)=29;
        assert(find(board,i*40,0)==i && find(board,i*40+29,29)==i);
        assert(find(board,i*40+30,29)==-1);
    }
    assert(!add(board,16));
    press(board,10,10); // mode zero ignores clicks
    at<int>(board,0x1d1)=1;
    at<int>(board,0x1dd)=2;
    press(board,200,10); // ignore a miss while the panel is opening
    assert(!at<int>(board,0x111));
    at<int>(board,0x1e5)=5;
    assert(find(board,0,0)==-1);
}

void turns()
{
    unsigned char record[] = {0,0x31,1, 10,0, 20,0, 30,0};
    chess::Turn turn(record+1);
    assert(turn.move(0)==5 && turn.move(5)==0 && turn.move(7)==4);
    assert(turn.targets[0]==10 && turn.targets[4]==20 && turn.targets[5]==30);
    assert(!turn.active(1) && turn.label(4)==8);
}
}

int main()
{
    conversation();
    lists();
    variables();
    grille();
    sharedSnapTargets();
    pieceRecords();
    domino();
    solutions();
    maze();
    letterGrid();
    turns();
    tiles();
    puzzleDispatch();
    profileLists();
    captionRevisions();
    helpNavigation();
    jigsawClues();
    hintBook();
    gridMovement();
    puzzleRecords();
    narrowText();
    animationFrames();
    scoreBranches();
    listRows();
    actionGrid();
    puts("Verified profile lists, clue history, puzzle saves, text navigation and frame limits.");
    puts("Verified puzzle dispatch, board rules, scene lists, conversation responses and script branches.");
    return 0;
}
