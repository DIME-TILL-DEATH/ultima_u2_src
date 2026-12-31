#pragma once

class AbstractMenu;
class UsbSession;

namespace Screens
{
AbstractMenu* editPreset();
AbstractMenu* savePreset();
AbstractMenu* system();
AbstractMenu* expression();
AbstractMenu* footswitch(unsigned selector);
AbstractMenu* tuner(bool fromFootswitch);
AbstractMenu* usb(UsbSession&);
AbstractMenu* usbDrive();
}
