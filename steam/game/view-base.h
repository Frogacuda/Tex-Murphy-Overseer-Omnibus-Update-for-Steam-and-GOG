#pragma once

struct ViewBase {
    unsigned char* table;
    void dialog(unsigned a0, unsigned a1, unsigned a2);
    void scene(unsigned a0);
    void strip(unsigned a0, unsigned a1, unsigned a2, unsigned a3, unsigned a4, unsigned a5, unsigned a6);
    void pattern(unsigned a0);
    void button(unsigned a0, unsigned a1, unsigned a2, unsigned a3, unsigned a4, unsigned a5, unsigned a6, unsigned a7, unsigned a8, unsigned a9, unsigned a10, unsigned a11, unsigned a12, unsigned a13, unsigned a14, unsigned a15);
    void window(unsigned a0, unsigned a1, unsigned a2, unsigned a3, unsigned a4, unsigned a5, unsigned a6, unsigned a7);
};
