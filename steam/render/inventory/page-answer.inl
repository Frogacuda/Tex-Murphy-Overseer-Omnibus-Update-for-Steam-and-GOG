namespace pageAnswer {
using views::invoke;
using views::dispatch;
struct Field {
    P self;
    int &index = at<int>(self,0xcb4);
    int &width = at<int>(self,0xcb8);
    char *answer = reinterpret_cast<char *>(self+0xcbc);
    char *text = reinterpret_cast<char *>(self+0xcd0);
    P font = at<P>(self,0x196);
    int left = at<int>(self,0x14);
    int top = at<int>(self,0x18);
    int start = left+at<int>(self,0xca8)+5;
    int measure(char *s) { return invoke<int>(gameEntry::bitmapTextWidth,font,s); }
    void hideCaret() { if (at<int>(self,0xcb0)) dispatch(self,0x84,0); }
    void keyed(P canvas, bool enabled) {
        auto &flags = at<unsigned short>(canvas,0x5e);
        flags = (flags & ~8) | (enabled ? 8 : 0);
        invoke(gameEntry::selectCanvasRaster,canvas,(flags>>4)&15,-1);
    }
    void erase(P canvas,int x,int end) {
        at<int>(canvas,0x58)=1;
        actionIcons::rgb(canvas,0,0,0);
        int y = top+at<int>(self,0xca4), bottom = top+at<int>(self,0xcac);
        if (end<x) std::swap(x,end);
        if (bottom<y) std::swap(y,bottom);
        invoke(gameEntry::drawCanvasRectangle,canvas,x,y,end,bottom);
    }
    void selectFont(P canvas) {
        keyed(canvas,true);
        at<P>(canvas,0x64)=font;
        actionIcons::rgb(canvas,208,208,208);
    }
    bool matches() const {
        unsigned mode=at<int>(self,0xc83);
        int id=mode<7 ? game<int *>(0x53d8a8)[mode*2] : -1;
        return translation::answer(id,answer,text);
    }
    void type(int key) {
        {
            controlPaint::Paint paint(nullptr);
            P canvas = paint.canvas;
            if (text[index]) erase(canvas,start+width-measure(text+index),start+width-1);
            text[index] = char(key);
            hideCaret();
            selectFont(canvas);
            width = measure(text);
            invoke(gameEntry::copyBitmapText,canvas,start+width-measure(text+index),top+at<int>(self,0xca4),text+index);
        }
        if (index<18) ++index;
        if (matches()) dispatch(self,0x28,VK_RETURN);
    }
    void backspace() {
        if (!index) return;
        hideCaret();
        int last = start+width-1;
        if (!text[index]) --index;
        text[index]=0;
        width=measure(text);
        controlPaint::Paint paint(nullptr);
        keyed(paint.canvas,false);
        erase(paint.canvas,start+width,last);
        keyed(paint.canvas,true);
    }
    void reject() {
        hideCaret();
        self[0xc9f]=1;
        char message[81]{};
        invoke(gameEntry::getString,gameAbi::slot(gameSlot::resources),71,message,80);
        {
            controlPaint::Paint paint(nullptr);
            unsigned color{};
            at<unsigned>(paint.canvas,0xd4)=*dispatch<unsigned *>(paint.canvas,0x28,&color,252,0,252);
            selectFont(paint.canvas);
            invoke(gameEntry::copyBitmapText,paint.canvas,left+at<int>(self,0xca0),top+at<int>(self,0xcac)+3,message);
            game<void(__cdecl *)(int,int)>(gameEntry::waitPuzzleInput)(2000,2);
            invoke(gameEntry::clearPageArea,self,paint.canvas);
        }
        memset(text,0,20);
        index=width=0;
        invoke(0x456a90,self);
    }
    void submit() {
        if (!matches()) return reject();
        *game<P>(0x5677f7)=1;
        self[0xc9f]=0;
        invoke(gameEntry::setFocusCapture,puzzle::manager(),P{},0);
        switch (at<int>(self,0xc83)) {
        case 0: case 2: case 3: case 6: invoke(gameEntry::paintAnswerPage,self,1); break;
        case 1: invoke(gameEntry::paintAnswerPage,self,1); at<int>(self,0xce9)=10; break;
        case 4:
            { controlPaint::Paint paint(nullptr); invoke(gameEntry::clearPageArea,self,paint.canvas); }
            invoke(0x454fe6,self);
            break;
        default: invoke(gameEntry::endDialog,self,0);
        }
    }
};
extern "C" void __fastcall TypePageAnswer(P self,void *,int key) {
    if ((self[0xc9f]&1) && game<int(__cdecl *)(int)>(0x519110)(key)) Field{self}.type(key);
    if (!(self[0xc9f]&1)) at<int>(self,0x109)=0;
    invoke(gameEntry::sequenceDialogKey,self,key);
    if ((self[0xc9f]&1) && *game<P>(0x5677f7)==3) {
        at<int>(self,0x98)=at<int>(self,0x84)=0;
        self[0xce4]=1;
        memcpy(self+0xcd0,self+0xcbc,20);
        dispatch(self,0x28,VK_RETURN);
    }
}
extern "C" void __fastcall EditPageAnswer(P self,void *,int key) {
    if (key==VK_F1 || key==VK_F4) invoke(0x4419e8,self,key);
    if (!(self[0xc9f]&1)) return;
    if (key==VK_BACK || key==VK_DELETE) Field{self}.backspace();
    if (key==VK_RETURN) Field{self}.submit();
}
}
