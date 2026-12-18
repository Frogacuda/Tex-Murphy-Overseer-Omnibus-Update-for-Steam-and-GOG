void Resource32::Delete_Font(Font* font)
{
    for (int i = 0; i < 8; ++i) {
        if (fonts[i] != font || fontUsers[i]) continue;
        if (font) {
            font->releaseBitmapFont();
            releaseStorage(font);
        }
        fonts[i] = nullptr;
    }
}

void Resource32::ReleaseFont(Font* font)
{
    for (int i = 0; i < 8; ++i) {
        if (fonts[i] != font || fontUsers[i]) continue;
        if (font) {
            font->releaseBitmapFont();
            releaseStorage(font);
        }
        fonts[i] = nullptr;
        return;
    }
}

void Window::SetText(char* label, int takeOwnership)
{
    if (text) releaseStorage(text);
    text = nullptr;
    if (label && !takeOwnership) {
        unsigned bytes = 1;
        while (label[bytes-1]) ++bytes;
        text = static_cast<char*>(reserveBuffer(bytes));
        __movsb(reinterpret_cast<unsigned char*>(text), reinterpret_cast<unsigned char*>(label), bytes);
    } else {
        text = label;
    }
    OnSetText();
}

extern "C" void buildFontIntensityTables()
{
    if (!fontIntensity.users) {
        for (unsigned level = 0; level < 8; ++level) {
            auto* table = static_cast<unsigned char*>(reserveBuffer(256));
            fontIntensity.tables[level] = table;
            for (unsigned i = 0; i < 256; ++i)
                table[i] = static_cast<unsigned char>(level * i / 8);
        }
    }
    ++fontIntensity.users;
}

void Resource32::DeleteAllFonts(int force)
{
    for (int i=0;i<8;++i) {
        if (aaFonts[i] && (force || !aaFontUsers[i])) {
            aaFonts[i]->releaseCachedFont();
            releaseStorage(aaFonts[i]);
            aaFonts[i]=nullptr;
            aaFontUsers[i]=0;
        }
        if (fonts[i] && (force || !fontUsers[i])) {
            fonts[i]->releaseBitmapFont();
            releaseStorage(fonts[i]);
            fonts[i]=nullptr;
            fontUsers[i]=0;
        }
    }
}
