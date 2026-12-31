#include "preset_io.h"
#include "irbrowsermenu.h"

#include "fs_browser.h"
#include "gui.h"
#include "tasks/display_task.h"

IrBrowserMenu::IrBrowserMenu(AbstractMenu* parent)
{
	topLevelMenu = parent;
	m_menuType = MENU_IR_BROWSER;
}

void IrBrowserMenu::show(TShowMode showMode)
{
	if(showMode == FirstShow)
	{
		PresetIO::selectPreview(false);
		readEntry();
		skipRootParent();
		previewEntry();
	}

	refresh();
}

void IrBrowserMenu::readEntry()
{
	files().browser_name(m_name);
	files().curr_path(m_directory);
	m_isDirectory = files().status_path() != 0;
	m_validFile = false;
}

bool IrBrowserMenu::isRootParent() const
{
	return !m_directory.compare("/Impulses") && !m_name.compare("..");
}

void IrBrowserMenu::skipRootParent()
{
	if(!isRootParent()) return;

	files().next();
	readEntry();
}

void IrBrowserMenu::previewEntry()
{
	m_validFile = false;
	if(m_isDirectory || !m_name.length() || !m_directory.length()) return;

	emb_string path = m_directory;
	path.append("/");
	path.append(m_name.c_str());

	m_validFile = PresetIO::previewImpulse((char*) path.c_str());
}

void IrBrowserMenu::refresh()
{
	display_task->clear();

	if(!m_name.length() || !m_directory.length() || isRootParent())
	{
		display_task->line_5x7(0, 0, "No impulse", 0);
		return;
	}

	// Keep one slash for each nested directory.
	emb_string path;
	for(size_t i = 1; i < m_directory.length(); ++i)
		if(m_directory[i] == '/') path.append("/");
	path.append(m_name.c_str());
	display_task->line_5x7(0, 0, path.c_str(), 0);

	if(!m_isDirectory && !m_validFile)
		display_task->line_5x7(2, 7, "Not correct wav file", 0);
}

void IrBrowserMenu::move(bool forward)
{
	if(forward)
		files().next();
	else
		files().prev();

	readEntry();
	skipRootParent();
	previewEntry();
	refresh();
}

void IrBrowserMenu::encoderClockwise()
{
	move(true);
}

void IrBrowserMenu::encoderCounterClockwise()
{
	move(false);
}

void IrBrowserMenu::encoderPressed()
{
	if(!m_name.length() || isRootParent()) return;

	if(m_isDirectory)
	{
		files().action();
		readEntry();
		skipRootParent();
		previewEntry();
		refresh();
		return;
	}

	// Only a successfully auditioned file can be selected for preset saving.
	if(!m_validFile) return;

	PresetIO::selectPreview(true);
	returnToParent();
}

void IrBrowserMenu::keyEditEsc()
{
	PresetIO::restoreImpulse();
	returnToParent();
}
