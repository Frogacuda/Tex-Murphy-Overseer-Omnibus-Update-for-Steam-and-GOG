// Retain the game's picking and drop coordinates. A move no longer erases
// the previous item or causes a nested paint between position updates.
extern "C" void __cdecl DragMove(int x, int y)
try
{
    if (!*game<int *>(0x53c7b8))
        return;
    *game<int *>(0x53c784) = x;
    *game<int *>(0x53c788) = y;
    x = std::min(std::max(0, x - *game<int *>(0x53c794)), *game<int *>(0x53c79c));
    y = std::min(std::max(0, y - *game<int *>(0x53c798)), *game<int *>(0x53c7a0));
    *game<int *>(0x53c7a8) = *game<int *>(0x53c77c) = x;
    *game<int *>(0x53c7ac) = *game<int *>(0x53c780) = y;
    if (display)
    {
        display->drag.x = x;
        display->drag.y = y;
    }
}
OV_FAILURE_VOID
extern "C" void __cdecl DragShow()
try
{
    if (!*game<int *>(0x53c7b8))
        return;
    *game<int *>(0x53c778) = 1;
    if (display)
        display->drag = {*game<P *>(0x53c770), *game<int *>(0x53c7a8), *game<int *>(0x53c7ac)};
}
OV_FAILURE_VOID
extern "C" void __cdecl DragEnd()
try
{
    if (display)
        display->drag = {};
    *game<int *>(0x53c778) = 0;
}
OV_FAILURE_VOID
