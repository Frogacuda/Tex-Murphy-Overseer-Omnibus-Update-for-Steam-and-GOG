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
    at<int>(board,0x121) = 3;
    piece(0)[33] = 4;
    assert(check(board) && result);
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
    domino();
    solutions();
    maze();
    letterGrid();
    turns();
    tiles();
    puzzleDispatch();
    puts("Verified puzzle dispatch, board rules, scene lists, conversation responses and script branches.");
    return 0;
}
