#pragma once
// The Win32 message record contains seven 32-bit fields.
struct InputMessage { unsigned window, message; };
struct QueuedMessage { InputMessage header; unsigned parameter, data, time, x, y; };
static_assert(sizeof(QueuedMessage) == 28);
using ReadInput = int (__stdcall *)(QueuedMessage*, unsigned, unsigned, unsigned, unsigned);
extern "C" ReadInput peekInput;
