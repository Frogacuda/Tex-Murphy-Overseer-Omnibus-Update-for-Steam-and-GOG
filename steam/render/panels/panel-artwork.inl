namespace pictureFiles {
static P loadArtwork(char *archive, char *name, int format)
{
    if (!name || !*name) return nullptr;
    Picture file{};
    P image = reinterpret_cast<P>(&file);
    openPicture(image, archive ? archive : name, archive ? name : nullptr, format);
    P screen = at<P>(puzzle::manager(), 0x1c);
    P source = views::invoke<P>(gameEntry::tgaCanvas, image, 1, at<int>(screen, 16));
    // These two loaders use the resource naming convention for row order.
    char suffix = name[std::strlen(name)-1];
    P result = raster::artwork(screen, source, suffix == 'A' || suffix == 'a');
    views::invoke(gameEntry::destroyTga, image);
    return result;
}
}

extern "C" P __fastcall ReadPanelArtwork(P, void *, char *archive, char *name)
{
    return pictureFiles::loadArtwork(archive, name, 0);
}

extern "C" P __cdecl LoadGifArtwork(char *archive, char *name)
{
    return pictureFiles::loadArtwork(archive, name, pictureFiles::Gif);
}
