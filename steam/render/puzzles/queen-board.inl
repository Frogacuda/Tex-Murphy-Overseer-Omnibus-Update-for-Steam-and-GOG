namespace queenBoard {
using views::invoke;

extern "C" int __fastcall CheckQueenBoard(P s, void *)
{
    BYTE rows[8]{}, cols[8]{}, ascending[15]{}, descending[15]{};
    for (int n = 0; n < at<int>(s, 0x119); ++n)
    {
        P piece = s + 0x548 + 58 * n;
        if (abs(at<int>(piece, 0x8) - at<int>(piece, 0x18)) > at<int>(s, 0x115) ||
            abs(at<int>(piece, 0xc) - at<int>(piece, 0x1c)) > at<int>(s, 0x115))
            return 0;
        int row = piece[32] / 8, col = piece[32] % 8;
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
