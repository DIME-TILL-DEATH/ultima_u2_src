#include "presetnamemenu.h"
#include "tasks/display_task.h"

namespace {
constexpr int nameWidth = 14;
constexpr char keys[2][2][22] = {
    {" abcdefghijklmnopqrst", "uvwxyz0123456789!@#$%"},
    {"ABCDEFGHIJKLMNOPQRSTU", "VWXYZ{}()-+_=<>?*.,/&"}
};
constexpr int columns = sizeof keys[0][0] - 1;
constexpr int keyCount = 2 * columns;
}

PresetNameMenu::PresetNameMenu(AbstractMenu* parent, uint8_t* name, uint8_t* alt)
    : m_name(name), m_altName(alt)
{
    topLevelMenu = parent;
    m_menuType = MENU_PRESET_NAME;
}

void PresetNameMenu::show(TShowMode)
{
    restartBlinking(1);
    display_task->clear();
    for (int i = 0; i < nameWidth * 2; ++i) drawName(i, 0);
    drawKeyboard();
    task();
}

uint8_t& PresetNameMenu::letter(int i)
{
    return (i < nameWidth ? m_name : m_altName)[i % nameWidth];
}

void PresetNameMenu::drawName(int i, int style)
{
    display_task->sym_5x7(i % nameWidth * 6 + 2, i / nameWidth, letter(i), style);
}

char PresetNameMenu::symbol() const
{
    return keys[m_shift][m_symbolIndex / columns][m_symbolIndex % columns];
}

void PresetNameMenu::drawKey(int style)
{
    display_task->sym_5x7(m_symbolIndex % columns * 6, 2 + m_symbolIndex / columns, symbol(), style);
}

void PresetNameMenu::drawKeyboard()
{
    for (int i = 0; i < 2; ++i) display_task->line_5x7(0, 2 + i, keys[m_shift][i], 0);
}

void PresetNameMenu::task()
{
    using State = Font::TFontState;
    drawName(m_cursor, m_editMode ? State::fnsUnderscore : blinkFlag ? State::fnsHighlight : State::fnsNormal);
    if (m_editMode) drawKey(blinkFlag ? State::fnsUnderscore : State::fnsNormal);
}

void PresetNameMenu::encoderPressed()
{
    if (m_editMode) {
        letter(m_cursor) = symbol();
        drawKey(0);
    }
    m_editMode = !m_editMode;
    restartBlinking(1);
    task();
}

void PresetNameMenu::keyEditEsc()
{
    if (!m_editMode) return returnToParent();
    m_shift = !m_shift;
    drawKeyboard();
    restartBlinking(1);
    task();
}

void PresetNameMenu::move(int delta)
{
    if (m_editMode) {
        drawKey(0);
        m_symbolIndex = (m_symbolIndex + keyCount + delta) % keyCount;
    } else if (m_cursor + delta >= 0 && m_cursor + delta < nameWidth * 2) {
        drawName(m_cursor, 0);
        m_cursor += delta;
    }
    restartBlinking(1);
    task();
}

void PresetNameMenu::encoderClockwise() { move(1); }
void PresetNameMenu::encoderCounterClockwise() { move(-1); }
