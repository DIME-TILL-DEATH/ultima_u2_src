#include "abstractmenu.h"

volatile bool AbstractMenu::blinkFlag = false;

AbstractMenu::~AbstractMenu()
{
	closeChildren();
}

void AbstractMenu::closeChildren()
{
	delete shownChildMenu;
	shownChildMenu = nullptr;
	closing = false;
}

AbstractMenu& AbstractMenu::activeMenu()
{
	AbstractMenu* menu = this;
	while(menu->shownChildMenu) menu = menu->shownChildMenu;
	return *menu;
}

bool AbstractMenu::transitionPending() const
{
	if(shownChildMenu) return true;
	for(auto menu = topLevelMenu; menu; menu = menu->topLevelMenu)
		if(menu->closing) return true;
	return false;
}

void AbstractMenu::finishEvent()
{
	AbstractMenu* menu = this;
	while(menu->shownChildMenu)
	{
		if(menu->closing)
		{
			menu->closeChildren();
			menu->show(ReturnShow);
			return;
		}
		menu = menu->shownChildMenu;
	}
}

gui_menu_type AbstractMenu::menuType()
{
	return m_menuType;
}

void AbstractMenu::keyEditEsc()
{
	returnToParent();
}

void AbstractMenu::setTopLevelMenu(AbstractMenu* parent)
{
	topLevelMenu = parent;
}

void AbstractMenu::showChild(AbstractMenu* child)
{

	if(!child || child == shownChildMenu) return;
	for(auto ancestor = this; ancestor; ancestor = ancestor->topLevelMenu)
		if(child == ancestor) return;
	closeChildren();
	shownChildMenu = child;
	child->setTopLevelMenu(this);
	child->show();
}

void AbstractMenu::returnToParent()
{
	if(topLevelMenu) topLevelMenu->returnFromChildMenu();
}

void AbstractMenu::returnToRoot()
{
	AbstractMenu* root = this;
	while(root->topLevelMenu) root = root->topLevelMenu;
	root->returnFromChildMenu();
}

void AbstractMenu::returnFromChildMenu(TReturnMode mode)
{
	if(mode == ReturnToRoot) returnToRoot();
	else closing = shownChildMenu != nullptr;
}

void AbstractMenu::restartBlinking(uint8_t val)
{
	// TIM4 counts up to 0xffff. Give the selected row a full blink interval.
	tim4.counter = 0;
	tim4.update_interrupt_flag_clear();
	blinkFlag = val;
}
