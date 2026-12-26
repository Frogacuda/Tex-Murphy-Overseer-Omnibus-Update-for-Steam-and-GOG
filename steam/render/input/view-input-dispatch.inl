extern "C" void __fastcall DispatchViewInput(P manager,void *,unsigned message,unsigned key,LPARAM data) {
    using views::invoke;
    using views::dispatch;
    if (message>=WM_MOUSEMOVE && message<=WM_MBUTTONDBLCLK) {
        int x=LOWORD(data), y=HIWORD(data);
        if (message==WM_MOUSEMOVE) pointerView::MoveGamePointer(gameView::windows(manager).cursor,nullptr,x,y);
        P target=invoke<P>(0x4c6e4f,manager,x,y);
        if (!target) return;
        if (message==WM_MOUSEMOVE) return dispatch(target,0x5c,x,y);
        // The three button groups have consecutive down, up and double-click slots.
        int event=message-WM_LBUTTONDOWN;
        if (event%3==0 && gameView::windows().focus!=target && !(target[0x2c]&8) &&
            !dispatch<int>(target,0xac) && !(target[0x2c]&8)) return;
        if (event%3==2 && !(target[0x2d]&8)) event-=2;
        return dispatch(target,0x38+4*event,x,y);
    }
    if (message==WM_SYSKEYUP && key!=VK_MENU && (data&(1u<<29))) {
        if (key==VK_F10) invoke(0x4c810d,manager);
        if (key==VK_F4) gameView::windows(manager).userExitKey=at<int>(manager,0)=1;
    }
    P focus=gameView::windows(manager).focus;
    if (!focus) return;
    switch (message) {
    case WM_KEYDOWN: dispatch(focus,0x28,key); break;
    case WM_KEYUP: dispatch(focus,0x2c,key); break;
    case WM_CHAR: dispatch(focus,0x30,key); break;
    case WM_SYSKEYDOWN: if (key!=VK_MENU) dispatch(focus,0x20,key); break;
    case WM_SYSKEYUP: if (key!=VK_MENU) dispatch(focus,0x24,key,data); break;
    }
}

extern "C" void __fastcall ShadeViewBorder(P,void *,P canvas,raster::Region r,int thickness,int raised) {
    int width=abs(r.right-r.left)+1, height=abs(r.bottom-r.top)+1;
    for (int side=0;side<4;++side) {
        P style=game<P>(0x55ea40)+8*side;
        P rgb=style+(raised?1:4);
        actionIcons::rgb(canvas,rgb[0],rgb[1],rgb[2]);
        if (!(side&1)) SelectCanvasRaster(canvas,nullptr,5,style[0]);
        for (int i=0;i<BYTE(thickness);++i) {
            int x=side==3?r.right-i:r.left+i, y=side==2?r.bottom-i:r.top+i;
            raster::state(canvas).penX=x;
            raster::state(canvas).penY=y;
            int trim=2*i+(side>=2);
            CanvasLineTo(canvas,nullptr,side&1?x:x+width-trim,side&1?y+height-trim:y);
        }
    }
}
