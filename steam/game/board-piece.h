#pragma once
// The hit tester, solution rules and renderer use the same packed piece.
// Keep their public class names for linked methods. Each supplies its
// own four-int rectangle type and link pointer type.
#pragma pack(push,1)
template<class Box, class Link>
struct BoardPieceData {
    int id;
    unsigned char *image;
    Box bounds;
    int x, y; // snap target
    unsigned char index, orientation, rotationStep, order, scale, flags;
    unsigned char *frames[2];
    unsigned char frameCount, activeFrame, frameOrientation[2];
    Link *next, *previous;
};
#pragma pack(pop)
