#pragma once

#include "abstractmenu.h"

// Runs on the display task before its message loop can accept drawing requests.
class StartupMenu final : public AbstractMenu
{
public:
	void show(TShowMode mode = FirstShow) override;
};
