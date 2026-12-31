#pragma once

#include "abstractmenu.h"

class StartupMenu final : public AbstractMenu
{
public:
	void show(TShowMode mode = FirstShow) override;
};
