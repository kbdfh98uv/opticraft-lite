#include "platform/Input.h"
#include "pc/lwjgl/Display.h"
#include "pc/lwjgl/Mouse.h"
#include <cstdlib>
#include <iostream>

namespace { int cursorX=-1, cursorY=-1; }
int_t lwjgl::Display::getHeight() { return 240; }
void lwjgl::Mouse::setCursorPosition(int_t x, int_t y) { cursorX=x; cursorY=y; }

void check(bool ok) { if(!ok) std::abort(); }
int main() {
    // All ports are disconnected forever; no synthetic keys/axes.
    for(int i=-1;i<5;++i) for(int tick=0;tick<1000;++tick) {
        platformPollGamepad(tick%2==0);
        const auto text=platformTextInputSnapshot(i);
        check(!text.connected && !text.held && !text.pressed && !text.pointerValid);
        for (const auto pad : {platformGamepadSnapshot(i),platformRawGamepadSnapshot(i)})
            check(!pad.connected && pad.leftX==0 && pad.leftY==0 && pad.rightX==0 && pad.rightY==0);
    }
    check(platformMenuPad()==0 && platformMenuPointerActive() && !platformMenuCursorVisible());
    platformSetMenuCursor(17,19);
    check(cursorX==17 && cursorY==220);
    check(platformKeyboardHints().lineCount==0 && platformInputDebugLine()[0]=='\0');
    std::cout<<"Retro PC keyboard/mouse input: PASS (6000 disconnected ticks)\n";
}
