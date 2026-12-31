#include "panel_contacts.h"
#include "controls.h"
#include <cassert>
#include <cstdio>

int main()
{
    using namespace Panel;
    constexpr uint8_t all = Edit | B1 | B2;
    PanelContacts keys;
    keys.sample({B1, all}, 0);
    assert(!keys.take(B1));
    keys.sample({0, all}, 1);
    keys.sample({all, all}, 71);
    assert(keys.take(Edit) && keys.take(B1));
    assert(!keys.take(B1) && keys.take(B2));
    keys.sample({0, all}, 75);
    keys.sample({all, all}, 80);
    assert(!keys.take(Edit) && !keys.take(B1) && !keys.take(B2));
    keys.sample({0, Edit}, 150);
    keys.sample({all, all}, 220);
    assert(keys.take(Edit) && !keys.take(B1) && !keys.take(B2));
    keys.sample({0, all}, 300);
    keys.sample({all, all}, 370);
    keys.disconnectB();
    keys.sample({all, all}, 500);
    assert(keys.take(Edit) && !keys.take(B1) && !keys.take(B2));
    PanelContacts wrap;
    wrap.sample({0, all}, UINT32_MAX-40);
    wrap.sample({B1, all}, UINT32_MAX-30);
    assert(wrap.take(B1));
    wrap.sample({0, all}, 38);
    wrap.sample({B1, all}, 39);
    assert(!wrap.take(B1));
    wrap.sample({0, all}, 40);
    wrap.sample({B1, all}, 110);
    assert(wrap.take(B1));
    controls_t state;
    state.pending.edit = true;
    assert(state.takeInput().edit && !state.takeInput().edit);
    puts("Panel contacts and input snapshot OK");
}
