// Name, game entry, exact x86 static library symbol.
// The original memcpy copies backward for overlapping ranges.
CRT_ENTRY(Probe,    0x518c20, __chkstk)
CRT_ENTRY(Move,     0x518c80, _memmove)
CRT_ENTRY(Truncate, 0x518e9c, __ftol2)
