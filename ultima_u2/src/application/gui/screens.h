#pragma once

class AbstractMenu;

namespace Screens
{
AbstractMenu* editPreset();
AbstractMenu* savePreset();
AbstractMenu* system();
AbstractMenu* preamp();
AbstractMenu* cab();
AbstractMenu* equalizer();
AbstractMenu* filters();
AbstractMenu* effects();
AbstractMenu* presetLevel();
AbstractMenu* expression();
AbstractMenu* footswitch(unsigned selector);
AbstractMenu* tuner(bool fromFootswitch);
AbstractMenu* usb();
}
