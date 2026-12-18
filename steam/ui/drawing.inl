#include "drawing.h"

struct SHADE_STR { unsigned long color; };
extern "C" unsigned long shadeColors[8];
extern "C" unsigned listInset;
extern "C" void __movsd(unsigned long*, const unsigned long*, unsigned);
#pragma intrinsic(__movsd)

void Window::SetShadeRectColors(SHADE_STR* const colors) { __movsd(shadeColors, &colors->color, 8); }
void SetDefaultShadeRectColors(SHADE_STR* const colors) { __movsd(shadeColors, &colors->color, 8); }

void Window::Refresh() { Paint(); }
void Radio::SetValue(char value) { SetState(static_cast<unsigned char>(value)); }
int ListBox::GetUsableWidth() { return int(unsigned(span(leftEdge(), rightEdge())) - 2 * listInset - 2); }

void Window::SetColor(Canvas* canvas, unsigned long rgb)
{
    unsigned converted;
    canvas->operations->color(canvas, &converted, rgb & 255, (rgb >> 8) & 255, (rgb >> 16) & 255);
}

void Window::SetInk(Canvas* canvas, unsigned long ink, int mode) { canvas->rasterMode(int(ink), mode); }
void Window::LineTo(Canvas* canvas, int x, int y) { canvas->lineTo(x, y); }
void Window::DrawRect(Canvas* canvas, Rect r) { canvas->rectangle(r.left, r.top, r.right, r.bottom); }
void Window::DrawTextA(Canvas* canvas, char* text) { canvas->drawText(text, 0); }
void Window::Blit(Canvas* canvas, int x, int y, Canvas* source) { canvas->blit(x, y, source); }

void Window::StretchBlit(Canvas* canvas, Rect destination, Canvas* source, Rect region)
{
    canvas->stretch(destination.left, destination.top, destination.right, destination.bottom,
                    source, region.left, region.top, region.right, region.bottom);
}

Canvas* Window::CreateCanvas(int width, int height)
{
    Canvas* screen = windowManager->Screen();
    return screen->operations->create(screen, width, height);
}

void Window::DestroyCanvas(Canvas* canvas)
{
    if (canvas) canvas->operations->destroy(canvas, 1);
}

void Canvas::DrawText(char* text, int flags)
{
    if (font) font->draw(this, text, flags);
}

void Canvas::drawLabelAt(int x, int y, char* text)
{
    int oldX = penX, oldY = penY;
    penX = x;
    penY = y;
    operations->label(this, text, 1);
    penX = oldX;
    penY = oldY;
}

struct AlternateSurface : Canvas {
    char reserved6c[0x90 - 0x6c];
    void* current;
    char reserved94[0xd4 - 0x94];
    void* alternate;
    int dispatch(int, int);
};

int AlternateSurface::dispatch(int x, int y)
{
    auto saved = current;
    current = alternate;
    int result = operations->dispatch(this, x, y);
    current = saved;
    return result;
}

extern "C" Window* exchangeView;

extern "C" void ToggleExchangeView()
{
    if (!exchangeView) return;
    if (exchangeView->IsVisible()) exchangeView->Hide(1);
    else exchangeView->Show();
}

extern "C" int HideExchangeView()
{
    if (!exchangeView || !exchangeView->IsVisible()) return 0;
    exchangeView->Hide(1);
    return 1;
}

extern "C" int ShowExchangeView()
{
    if (!exchangeView || exchangeView->IsVisible()) return 0;
    exchangeView->Show();
    return 1;
}

static __forceinline void scrollFrame(Rect& frame,const Canvas* sheet,int count)
{
    // Positive counts stack frames vertically. Negative counts run across.
    int right=(count<0 ? sheet->width/-count : sheet->width)-1;
    int bottom=(count>0 ? sheet->height/count : sheet->height)-1;
    frame.left=right<0 ? right : 0;
    frame.right=right>0 ? right : 0;
    frame.top=bottom<0 ? bottom : 0;
    frame.bottom=bottom>0 ? bottom : 0;
}

void VScroll::SetGraphics(Canvas* a,int na,Canvas* b,int nb,
                          Canvas* c,int nc,Canvas* d,int nd)
{
    up=a;
    track=b;
    down=c;
    thumb=d;
    trackFrames=nb;
    thumbFrames=nd;
    customGraphics=1;
    scrollFrame(upFrame,up,na);
    scrollFrame(downFrame,down,nc);
}
