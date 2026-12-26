#include "../../game/board-piece.h"
namespace pieces {
using Data = BoardPieceData<raster::Region,unsigned char>;
static_assert(sizeof(Data)==58 && offsetof(Data,image)==4 && offsetof(Data,bounds)==8);
static_assert(offsetof(Data,x)==24 && offsetof(Data,index)==32 && offsetof(Data,orientation)==33);
static_assert(offsetof(Data,rotationStep)==34 && offsetof(Data,order)==35 && offsetof(Data,frames)==38);
static_assert(offsetof(Data,frameCount)==46 && offsetof(Data,frameOrientation)==48);
static_assert(offsetof(Data,next)==50 && offsetof(Data,previous)==54);

inline Data &info(P piece) { return at<Data>(piece,0); }
inline P &held(P board) { return at<P>(board,0x544); }
inline P &first(P board) { return at<P>(board,0x10a0); }
inline P &last(P board) { return at<P>(board,0x109c); }
inline int count(P board) { return at<int>(board,0x119); }
inline int &tolerance(P board) { return at<int>(board,0x115); }
inline P item(P board, int index) { return board+0x548+int(sizeof(Data))*index; }
}
