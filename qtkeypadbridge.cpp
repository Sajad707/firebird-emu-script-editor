#include "qtkeypadbridge.h"

#include <cassert>
#include "keymap.h"
#include "core/keypad.h"
#include "qmlbridge.h"
#include <QHash>

QtKeypadBridge qt_keypad_bridge;

void setKeypad(unsigned int keymap_id, bool state)
{
    int col = keymap_id % KEYPAD_COLS, row = keymap_id / KEYPAD_COLS;
    //assert(col < KEYPAD_COLS); Not needed.

    ::keypad_set_key(row, col, state);
    the_qml_bridge->notifyButtonStateChanged(row, col, state);
}

static QHash<int, int> pressed_keys;

void keyToKeypad(QKeyEvent *event)
{
    static const int ALT   = 0x02000000;
    static const QHash<int, int> QtKeyMap {
            // Touchpad left buttons
        {Qt::Key_Escape, keymap::esc}
        ,{Qt::Key_End, keymap::pad}
        ,{Qt::Key_Tab, keymap::tab}

            // Touchpad right buttons
        ,{Qt::Key_Home, keymap::on}
        ,{Qt::Key_Escape | ALT, keymap::on}
        ,{Qt::Key_PageUp, keymap::doc}
        ,{Qt::Key_D | ALT, keymap::doc}
        ,{Qt::Key_PageDown, keymap::menu}
        ,{Qt::Key_M | ALT, keymap::menu}

            // Touchpad bottom buttons
        ,{Qt::Key_Control, keymap::ctrl}
        ,{Qt::Key_Shift, keymap::shift}
        ,{Qt::Key_Insert, keymap::var}
        ,{Qt::Key_V | ALT, keymap::var}
        ,{Qt::Key_Backspace, keymap::del}
        ,{Qt::Key_Delete, keymap::del}

            // Alpha buttons
        ,{Qt::Key_A, keymap::aa}
        ,{Qt::Key_B, keymap::ab}
        ,{Qt::Key_C, keymap::ac}
        ,{Qt::Key_D, keymap::ad}
        ,{Qt::Key_E, keymap::ae}
        ,{Qt::Key_F, keymap::af}
        ,{Qt::Key_G, keymap::ag}
        ,{Qt::Key_H, keymap::ah}
        ,{Qt::Key_I, keymap::ai}
        ,{Qt::Key_J, keymap::aj}
        ,{Qt::Key_K, keymap::ak}
        ,{Qt::Key_L, keymap::al}
        ,{Qt::Key_M, keymap::am}
        ,{Qt::Key_N, keymap::an}
        ,{Qt::Key_O, keymap::ao}
        ,{Qt::Key_P, keymap::ap}
        ,{Qt::Key_Q, keymap::aq}
        ,{Qt::Key_R, keymap::ar}
        ,{Qt::Key_S, keymap::as}
        ,{Qt::Key_T, keymap::at}
        ,{Qt::Key_U, keymap::au}
        ,{Qt::Key_V, keymap::av}
        ,{Qt::Key_W, keymap::aw}
        ,{Qt::Key_X, keymap::ax}
        ,{Qt::Key_Y, keymap::ay}
        ,{Qt::Key_Z, keymap::az}
        ,{Qt::Key_Less, keymap::ee}
        ,{Qt::Key_Less | ALT, keymap::ee}
        ,{Qt::Key_E | ALT, keymap::ee}
        ,{Qt::Key_Bar, keymap::pi}
        ,{Qt::Key_Bar | ALT, keymap::pi}
        ,{Qt::Key_Comma, keymap::comma}
        ,{Qt::Key_Comma | ALT, keymap::comma}
        ,{Qt::Key_Question, keymap::punct}
        ,{Qt::Key_Question | ALT, keymap::punct}
        ,{Qt::Key_W | ALT, keymap::punct}
        ,{Qt::Key_Greater, keymap::flag}
        ,{Qt::Key_Greater | ALT, keymap::flag}
        ,{Qt::Key_F | ALT, keymap::flag}
        ,{Qt::Key_Space, keymap::space}
        ,{Qt::Key_Enter | ALT, keymap::ret}
        ,{Qt::Key_Return | ALT, keymap::ret}

            // Numpad buttons
        ,{Qt::Key_0, keymap::n0}
        ,{Qt::Key_1, keymap::n1}
        ,{Qt::Key_2, keymap::n2}
        ,{Qt::Key_3, keymap::n3}
        ,{Qt::Key_4, keymap::n4}
        ,{Qt::Key_5, keymap::n5}
        ,{Qt::Key_6, keymap::n6}
        ,{Qt::Key_7, keymap::n7}
        ,{Qt::Key_8, keymap::n8}
        ,{Qt::Key_9, keymap::n9}
        ,{Qt::Key_Period, keymap::dot}
        ,{Qt::Key_Period | ALT, keymap::dot}
        ,{Qt::Key_Minus | ALT, keymap::neg}
        ,{Qt::Key_QuoteLeft, keymap::neg}
        ,{Qt::Key_QuoteLeft | ALT, keymap::neg}

            // Left buttons
        ,{Qt::Key_Equal, keymap::equ}
        ,{Qt::Key_Equal | ALT, keymap::equ}
        ,{Qt::Key_Q | ALT, keymap::equ}
        ,{Qt::Key_Backslash, keymap::trig}
        ,{Qt::Key_Backslash | ALT, keymap::trig}
        ,{Qt::Key_T | ALT, keymap::trig}
        ,{Qt::Key_AsciiCircum, keymap::pow}
        ,{Qt::Key_AsciiCircum | ALT, keymap::pow}
        ,{Qt::Key_P | ALT, keymap::pow}
        ,{Qt::Key_At, keymap::squ}
        ,{Qt::Key_At | ALT, keymap::squ}
        ,{Qt::Key_2 | ALT, keymap::squ}
        ,{Qt::Key_BracketLeft, keymap::exp}
        ,{Qt::Key_BracketLeft | ALT, keymap::exp}
        ,{Qt::Key_X | ALT, keymap::exp}
        ,{Qt::Key_BracketRight, keymap::pow10}
        ,{Qt::Key_BracketRight | ALT, keymap::pow10}
        ,{Qt::Key_1 | ALT, keymap::pow10}
        ,{Qt::Key_ParenLeft, keymap::pleft}
        ,{Qt::Key_ParenLeft | ALT, keymap::pleft}
        ,{Qt::Key_F1, keymap::pleft}
        ,{Qt::Key_ParenRight, keymap::pright}
        ,{Qt::Key_ParenRight | ALT, keymap::pright}
        ,{Qt::Key_F2, keymap::pright}

            // Right buttons
        ,{Qt::Key_Semicolon, keymap::metrix}
        ,{Qt::Key_Semicolon | ALT, keymap::metrix}
        ,{Qt::Key_O | ALT, keymap::metrix}
        ,{Qt::Key_Apostrophe, keymap::cat}
        ,{Qt::Key_Apostrophe | ALT, keymap::cat}
        ,{Qt::Key_C | ALT, keymap::cat}
        ,{Qt::Key_Asterisk, keymap::mult}
        ,{Qt::Key_Asterisk | ALT, keymap::mult}
        ,{Qt::Key_A | ALT, keymap::mult}
        ,{Qt::Key_Slash, keymap::div}
        ,{Qt::Key_Slash | ALT, keymap::div}
        ,{Qt::Key_F3, keymap::div}
        ,{Qt::Key_Plus, keymap::plus}
        ,{Qt::Key_Plus | ALT, keymap::plus}
        ,{Qt::Key_Equal | ALT, keymap::plus}
        ,{Qt::Key_Minus, keymap::minus}
        ,{Qt::Key_Minus | ALT, keymap::minus}
        ,{Qt::Key_Underscore, keymap::minus}
        ,{Qt::Key_Underscore | ALT, keymap::minus}
        ,{Qt::Key_Enter, keymap::enter}
        ,{Qt::Key_Return, keymap::enter}
    };

    // PC keys for the Clickpad: positions in its matrix
    static const QHash<int, int> ClickpadMap {
        {Qt::Key_Escape, 73}, {Qt::Key_Tab, 75}, {Qt::Key_Backtab, 75}, {Qt::Key_Home, 69},
        {Qt::Key_PageDown, 71}, {Qt::Key_PageUp, 69}, {Qt::Key_End, 67}, {Qt::Key_Clear, 67},
        {Qt::Key_Insert, 62}, {Qt::Key_Backspace, 85}, {Qt::Key_Delete, 85}, {Qt::Key_Return, 1},
        {Qt::Key_Enter, 1}, {Qt::Key_Space, 2}, {Qt::Key_Control, 86}, {Qt::Key_Shift, 64},
        {Qt::Key_F1, 51}, {Qt::Key_F2, 49}, {Qt::Key_F3, 47}, {Qt::Key_F4, 62},
        {Qt::Key_F5, 56}, {Qt::Key_F6, 71}, {Qt::Key_F7, 20}, {Qt::Key_F8, 31},
        {Qt::Key_F9, 42}, {Qt::Key_F10, 66}, {Qt::Key_F11, 21}, {Qt::Key_F12, 9},
        {Qt::Key_QuoteLeft, 3}, {Qt::Key_AsciiTilde, 3}, {Qt::Key_Period, 5}, {Qt::Key_Comma, 11},
        {Qt::Key_ParenLeft, 60}, {Qt::Key_ParenRight, 58}, {Qt::Key_AsciiCircum, 53}, {Qt::Key_Slash, 45},
        {Qt::Key_Asterisk, 34}, {Qt::Key_Minus, 23}, {Qt::Key_Underscore, 23}, {Qt::Key_Plus, 12},
        {Qt::Key_Equal, 87}, {Qt::Key_Less, 65}, {Qt::Key_Greater, 54}, {Qt::Key_Bar, 74},
        {Qt::Key_Apostrophe, 55}, {Qt::Key_QuoteDbl, 44}, {Qt::Key_Colon, 33}, {Qt::Key_Question, 22},
        {Qt::Key_At, 42}, {Qt::Key_0, 7}, {Qt::Key_1, 18}, {Qt::Key_2, 16},
        {Qt::Key_3, 14}, {Qt::Key_4, 29}, {Qt::Key_5, 27}, {Qt::Key_6, 25},
        {Qt::Key_7, 40}, {Qt::Key_8, 38}, {Qt::Key_9, 36}, {Qt::Key_A, 72},
        {Qt::Key_B, 70}, {Qt::Key_C, 68}, {Qt::Key_D, 63}, {Qt::Key_E, 61},
        {Qt::Key_F, 59}, {Qt::Key_G, 57}, {Qt::Key_H, 52}, {Qt::Key_I, 50},
        {Qt::Key_J, 48}, {Qt::Key_K, 46}, {Qt::Key_L, 41}, {Qt::Key_M, 39},
        {Qt::Key_N, 37}, {Qt::Key_O, 35}, {Qt::Key_P, 30}, {Qt::Key_Q, 28},
        {Qt::Key_R, 26}, {Qt::Key_S, 24}, {Qt::Key_T, 19}, {Qt::Key_U, 17},
        {Qt::Key_V, 15}, {Qt::Key_W, 13}, {Qt::Key_X, 8}, {Qt::Key_Y, 6},
        {Qt::Key_Z, 4}, {Qt::Key_Return | ALT, 0}, {Qt::Key_Enter | ALT, 0}, {Qt::Key_P | ALT, 21},
        {Qt::Key_T | ALT, 10}, {Qt::Key_E | ALT, 32}, {Qt::Key_I | ALT, 43}, {Qt::Key_M | ALT, 71},
        {Qt::Key_V | ALT, 62}, {Qt::Key_C | ALT, 56}, {Qt::Key_F | ALT, 66}, {Qt::Key_Minus | ALT, 3},
    };

    // Ignore autorepeat, calc os must handle it on it's own
    if (event->isAutoRepeat())
        return;

    // Determine virtual key that correspond to the key we got
    auto vkey = event->nativeVirtualKey();

    // nativeVirtualKey should be working everywhere, but just in case it's not
    if (vkey == 0 || vkey == 1)
        vkey = event->nativeScanCode();

    // If neither of them worked then simply use key code
    if (vkey == 0 || vkey == 1)
        vkey = event->key();

    auto pressed = pressed_keys.find(vkey);

    // If vkey is already pressed, then this must the the release event
    if (pressed != pressed_keys.end())
    {
        setKeypad(*pressed, false);
        pressed_keys.erase(pressed);
    }
    else if (event->type() == QEvent::KeyPress) // But press only on the press event
    {
        auto mkey = event->key();

        if (event->modifiers() & Qt::ShiftModifier && mkey == Qt::Key_Alt)
        {
            setKeypad(keymap::shift, false);
            return;
        }

        if (event->modifiers() & Qt::AltModifier)
        {
            if (mkey == Qt::Key_Shift)
                return; // Just ignore it
            else
                mkey |= ALT; // Compose alt into the unused bit of the keycode
        }

        int id = -1;
        if (keypad_clickpad && ClickpadMap.contains(mkey))
            id = KEYPAD_RAW_BASE + ClickpadMap.value(mkey);
        else if (QtKeyMap.contains(mkey))
            id = QtKeyMap.value(mkey);

        if (id >= 0)
        {
            pressed_keys.insert(vkey, id);
            setKeypad(id, true);
        }
    }
}

// Arrow keys as touchpad positions: (0/0) is top left
static int held_arrow = 0;

static bool arrowPosition(int key, float &x, float &y)
{
    x = y = .5f;
    switch(key)
    {
    case Qt::Key_Up: y = 0; return true;
    case Qt::Key_Down: y = 1; return true;
    case Qt::Key_Left: x = 0; return true;
    case Qt::Key_Right: x = 1; return true;
    default: return false;
    }
}

void QtKeypadBridge::keyPressEvent(QKeyEvent *event)
{
    float x, y;
    if(!arrowPosition(event->key(), x, y))
        return keyToKeypad(event);

    if(event->isAutoRepeat())
        return;

    held_arrow = event->key();
    ::touchpad_set_state(x, y, true, true);
    the_qml_bridge->touchpadStateChanged();
}

void QtKeypadBridge::keyReleaseEvent(QKeyEvent *event)
{
    float x, y;
    if(!arrowPosition(event->key(), x, y))
        return keyToKeypad(event);

    if(event->isAutoRepeat() || event->key() != held_arrow)
        return;

    held_arrow = 0;
    ::touchpad_set_state(.5f, .5f, false, false);
    the_qml_bridge->touchpadStateChanged();
}

bool QtKeypadBridge::eventFilter(QObject *obj, QEvent *event)
{
    Q_UNUSED(obj);

    if(event->type() == QEvent::KeyPress)
        keyPressEvent(static_cast<QKeyEvent*>(event));
    else if(event->type() == QEvent::KeyRelease)
        keyReleaseEvent(static_cast<QKeyEvent*>(event));
    else if(event->type() == QEvent::FocusOut)
    {
        // Release all keys on focus change
        for(auto calc_key : pressed_keys)
            setKeypad(calc_key, false);

        pressed_keys.clear();
        if(held_arrow)
        {
            held_arrow = 0;
            ::touchpad_set_state(.5f, .5f, false, false);
        }
        return false;
    }
    else
        return false;

    return true;
}
