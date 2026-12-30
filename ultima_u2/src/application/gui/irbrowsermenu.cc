#include "preset_io.h"
#include "irbrowsermenu.h"

#include "fs_browser.h"
#include "gui.h"
#include "init.h"
#include "tasks/display_task.h"

namespace
{
// Keep the existing GUI/audio handshake while replacing cabinet coefficients.
class AudioUpdate
{
public:
	AudioUpdate() : m_previousRun(proc_run)
	{
		m_vol_fl = 1;
		while(m_vol_fl != 2);
		proc_run = 0;
	}

	~AudioUpdate()
	{
		proc_run = m_previousRun;
		m_vol_fl = 0;
	}

private:
	uint8_t m_previousRun;
};
}

IrBrowserMenu::IrBrowserMenu(AbstractMenu* parent)
{
	topLevelMenu = parent;
	m_menuType = MENU_IR_BROWSER;
}

void IrBrowserMenu::show(TShowMode showMode)
{
//	currentMenu = this;
	if(showMode == FirstShow)
	{
//		load_i = 0;
		PresetIO::selectPreview(false);
		readEntry();
		skipRootParent();
		previewEntry();
	}

	refresh();
}

void IrBrowserMenu::readEntry()
{
	fs_browser_task->browser_name(m_name);
	fs_browser_task->curr_path(m_directory);
	m_isDirectory = fs_browser_task->status_path() != 0;
	m_validFile = false;
}

bool IrBrowserMenu::isRootParent() const
{
	return !m_directory.compare("/Impulses") && !m_name.compare("..");
}

void IrBrowserMenu::skipRootParent()
{
	if(!isRootParent()) return;

	fs_browser_task->priority(1);
	fs_browser_task->next_notify();
//	fs_browser_task->priority(0);
	fs_browser_task->priority(0UL);
	readEntry();
}

void IrBrowserMenu::previewEntry()
{
	m_validFile = false;
	if(m_isDirectory || !m_name.length() || !m_directory.length()) return;

	emb_string path = m_directory;
	path.append("/");
	path.append(m_name.c_str());

	AudioUpdate audioUpdate;
//	m_validFile = wav_read((char*) path.c_str()) == 0;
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

	// Preserve the legacy folded-path presentation, using a local copy.
	emb_string path = m_directory;
	path.append("/");
	path.append(m_name.c_str());
	path_fold(path);
	path.erase(0, 2);
	display_task->line_5x7(0, 0, path.c_str(), 0);

	if(!m_isDirectory && !m_validFile)
		display_task->line_5x7(2, 7, "Not correct wav file", 0);
}

void IrBrowserMenu::move(bool forward)
{
	fs_browser_task->priority(1);
	if(forward)
		fs_browser_task->next_notify();
	else
		fs_browser_task->prev_notify();
//	fs_browser_task->priority(0);
	fs_browser_task->priority(0UL);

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
		fs_browser_task->priority(1);
		fs_browser_task->action_notify();
//		fs_browser_task->priority(0);
		fs_browser_task->priority(0UL);
		readEntry();
		skipRootParent();
		previewEntry();
		refresh();
		return;
	}

	// Only a successfully auditioned file can be selected for preset saving.
	if(!m_validFile) return;

//	load_i = 1;
	PresetIO::selectPreview(true);
	returnToParent();
}

void IrBrowserMenu::keyEditEsc()
{
	{
		AudioUpdate audioUpdate;
//		load_imp();
		PresetIO::restoreImpulse();
//		load_i = 0;
		PresetIO::selectPreview(false);
	}
	returnToParent();
}

void path_fold(emb_string &path)
{
	auto it = path.end();
	while(*(--it) != '/' && it != path.begin())
		;
	while(--it != path.begin())
	{
		if(*it != '/')
			path.erase(it);
	}
}
