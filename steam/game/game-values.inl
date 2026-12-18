extern "C" {
// The game uses the original seeded sequence for scripts and animation.
extern unsigned randomState;
#pragma optimize("s", on)
int drawRandom()
{
    randomState = randomState * 214013u + 2531011u;
    return (randomState >> 16) & 0x7fff;
}

#pragma optimize("", on)

void formatUnsigned(unsigned value, char* output, unsigned radix, int negative)
{
    if (negative) {
        *output++ = '-';
        value = 0u - value;
    }
    char* end = output;
    do {
        const unsigned digit = value % radix;
        *end++ = static_cast<char>(digit < 10 ? '0' + digit : 'a' + digit - 10);
        value /= radix;
    } while (value);
    *end = 0;
    while (output < --end) {
        char tmp = *output;
        *output++ = *end;
        *end = tmp;
    }
}
#pragma optimize("s", on)
char* integerText(int value, char* result, unsigned radix)
{
    formatUnsigned(value, result, radix, radix == 10 && value < 0);
    return result;
}
}
#pragma optimize("", on)

extern "C" {
const unsigned char* findByte(const unsigned char*, int, unsigned);
int comparePrefix(const unsigned char*, const unsigned char*, unsigned);
int compareFoldedPrefix(const unsigned char*, const unsigned char*, unsigned);
int compareFolded(const unsigned char*, const unsigned char*);
int switchDirectory(const char*);
int registerExit(void*);
}
