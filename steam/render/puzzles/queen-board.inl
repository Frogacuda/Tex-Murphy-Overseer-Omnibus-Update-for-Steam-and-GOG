namespace queenBoard {
using views::invoke;

extern "C" int __fastcall CheckQueenBoard(P s, void *)
{
    BYTE rows[8]{}, cols[8]{}, ascending[15]{}, descending[15]{};
    for (int n = 0; n < pieces::count(s); ++n)
    {
        const auto &piece = pieces::info(pieces::item(s,n));
        if (abs(piece.bounds.left - piece.x) > pieces::tolerance(s) ||
            abs(piece.bounds.top - piece.y) > pieces::tolerance(s))
            return 0;
        int row = piece.index / 8, col = piece.index % 8;
        if (row >= 8)
            return 0;
        ++rows[row];
        ++cols[col];
        ++ascending[row + col];
        ++descending[col + 7 - row];
    }
    if (!invoke<int>(0x490b76, s, rows, 8) || !invoke<int>(0x490b76, s, cols, 8) ||
        !invoke<int>(0x490b76, s, ascending, 15) || !invoke<int>(0x490b76, s, descending, 15))
        return 0;
    *game<P>(0x5677f7) = 1;
    return 1;
}
} // namespace queenBoard
