#include "fs_browser.h"

#include "controls.h"
#include "gui.h"

#include "tasks/display_task.h"

fs_browser_task_t *fs_browser_task;

void fs_browser_task_t::code()
{

	start();

	while(1)
	{

		// ожидания уведомления о запросе данных
		query_notify_t qn;
		notify_wait(0, 0, (uint32_t*) &qn, portMAX_DELAY);

		switch(qn.notify)
		{
		case qn_prev:
			prev();
			break;
		case qn_next:
			next();
			break;
		case qn_action:
			action(qn.action_param, qn.play_index, qn.play_next);
			break;
		default:
		{
		}
		}

		scheduler_t::yeld();
	}
}

void fs_browser_task_t::start()
{
	fscheck();
}

void fs_browser_task_t::stop()
{
	f_close(&file0);
	f_close(&file1);
	f_mount(0, "", 0);
}

void fs_browser_task_t::fscheck()
{
	controls.usb_vbus_irq_disable();
	if((fres = f_mount(&fs, "", 1)) != FR_OK)
	{
		// A mount error is not permission to format a user's preset bank.
		display_task->line_12x13(0, 0, "Mount failed", 0);
		display_task->line_12x13(0, 2, f_err2str(fres), 0);
		controls.usb_vbus_irq_enable();
		return;
	}

	if((fres = f_open(&file0, "/system.ult", FA_OPEN_ALWAYS)) != FR_OK)
	{
		display_task->line_12x13(0, 4, "f_open fail", 0);
		display_task->line_12x13(0, 6, f_err2str(fres), 0);
		std::__throw_memmgr_error("f_open fail");
	}

	f_close(&file0);

	display_task->clear();
	for(size_t i = 1;i <= FS_PRESETS_COUNT;i++)
	{
		emb_printf::sprintf(str, "/%2", i);

		fres = f_opendir(&dir, str.c_str());
		switch(fres)
		{
		case FR_OK:
			f_closedir(&dir);
			break;
		case FR_NO_PATH:
			display_task->line_12x13(0, 0, "Create presets", 0);
			if((fres = f_mkdir(str.c_str())) != FR_OK)
			{
				display_task->line_12x13(0, 2, "f_mkdir", 0);
				display_task->line_12x13(0, 4, str.c_str(), 0);
				display_task->line_12x13(0, 6, f_err2str(fres), 0);
				std::__throw_runtime_error(f_err2str(fres));
			}
			display_task->line_12x13(0, 6, str.c_str(), 1);
			display_task->line_12x13(0, 6, str.c_str(), 0);
			break;
		default:
		{
			display_task->line_12x13(0, 2, "f_opendir", 0);
			display_task->line_12x13(0, 4, str.c_str(), 0);
			display_task->line_12x13(0, 6, f_err2str(fres), 0);
			std::__throw_runtime_error(f_err2str(fres));
		}
		}

	}

	fres = f_opendir(&dir, "/Impulses");
	if(fres == FR_NO_PATH)
		f_mkdir("/Impulses");
	fres = f_opendir(&dir, "/Impulses");
	f_closedir(&dir);

	browser.play_list_folder = emb_string("/Impulses");
	enter_dir("/Impulses", "", true);

//	gui_task->resume();
	gui_task->storageReady();
	controls.usb_vbus_irq_enable();
}

size_t fs_browser_task_t::read(const char *path, const size_t offset, const size_t size, void *buf)
{
	if((fres = f_open(&file0, path, FA_READ)) != FR_OK)
	{
		return 0;
	}
	size_t bytes_readed;
	if((fres = f_lseek(&file0, offset)) != FR_OK)
	{
		f_close(&file0);
		return 0;
	}

	if((fres = f_read(&file0, buf, size, &bytes_readed)) != FR_OK)
	{
		f_close(&file0);
		return 0;
	}

	f_close(&file0);
	return bytes_readed;

}

size_t fs_browser_task_t::write(const char *path, const size_t offset, const size_t size, const void *buf)
{
	if((fres = f_open(&file0, path, FA_OPEN_ALWAYS | FA_WRITE)) != FR_OK)
	{
		return 0;
	}
	size_t bytes_write;
	if((fres = f_lseek(&file0, offset)) != FR_OK)
	{
		f_close(&file0);
		return 0;
	}

	if((fres = f_write(&file0, buf, size, &bytes_write)) != FR_OK)
	{
		f_close(&file0);
		return 0;
	}

	f_close(&file0);
	return bytes_write;
}

int fs_browser_task_t::readImage(const char *path, uint8_t *out, unsigned capacity)
{
	const auto result = f_open(&file0, path, FA_READ);
	if(result == FR_NO_FILE) return Absent;
	if(result != FR_OK) return Failed;
	const auto size = f_size(&file0);
	UINT count = 0;
	const bool ok = size <= capacity && f_read(&file0, out, size, &count) == FR_OK && count == size;
	if(f_close(&file0) != FR_OK) return Failed;
	if(size > capacity) return TooLarge;
	return ok ? int(count) : Failed;
}

bool fs_browser_task_t::replaceImage(const char *path, const uint8_t *data, unsigned length)
{
	if(f_open(&file0, path, FA_CREATE_ALWAYS | FA_WRITE) != FR_OK) return false;
	UINT written = 0;
	const bool ok = f_write(&file0, data, length, &written) == FR_OK && written == length
		&& f_sync(&file0) == FR_OK;
	return f_close(&file0) == FR_OK && ok;
}

int fs_browser_task_t::check_wave(char *path, size_t capacity)
{
	FILINFO entry{};
	if(f_findfirst(&dir, &entry, path, "*.wav") != FR_OK) return Failed;
	if(f_closedir(&dir) != FR_OK) return Failed;
	if(!entry.fname[0]) return 0;
	if(strlen(path) + 2 + strlen(entry.fname) > capacity) return TooLarge;
	strcat(path, "/");
	strcat(path, entry.fname);
	return 1;
}

void fs_browser_task_t::action(action_param_t val, uint8_t play_index, uint8_t play_next)
{
	if(browser.fno.fattrib & AM_DIR)
	{
		// entry to dir
		browser.tmp = emb_string(browser.fno.fname);
		if(browser.tmp == "..")
		{
			fr = f_getcwd(browser.buf, FF_MAX_LFN);
			browser.tmp = browser.buf;
			size_t slash_pos = browser.tmp.find_last_of('/');
			browser.tmp = browser.tmp.substr(slash_pos + 1, browser.tmp.length());
		}
		// entry to dir
		enter_dir((const char*) browser.fno.fname, browser.tmp.c_str(), false);
	}
	else
	{

	}
}

void fs_browser_task_t::next()
{
	DIR dir = browser.dir;
	FILINFO fno = browser.fno;
	if((fr = f_readdir(&browser.dir, &browser.fno)) == FR_OK)
	{
		if(!browser.fno.fname[0])
		{
			browser.dir = dir;
			browser.fno = fno;
		}
	}
}

void fs_browser_task_t::prev()
{

	browser.tmp = browser.fno.fname;
	size_t index = 0;
	// проход c вычисленем индекса текущего файла
	f_readdir(&browser.dir, NULL);

	while((fr = f_readdir(&browser.dir, &browser.fno)) == FR_OK && browser.fno.fname[0])
	{
		index++;
		if(browser.tmp == browser.fno.fname)
		{
			index--;
			if(index)
			{
				// второй проход по индексу -1 с получением имени передидущего файла
				f_readdir(&browser.dir, NULL);
				for(size_t i = 0;i < index;i++)
					f_readdir(&browser.dir, &browser.fno);
			}
			return;
		}
	}
}

void fs_browser_task_t::enter_dir(const char *name, const char *high_level_node, bool begin = false)
{
	if(!begin)
		if((fr = f_closedir(&browser.dir)) != FR_OK)
		{
			////rmsg( ConsoleTask->ReadLine(),"error :%s\n" , f_err2str(fr));
			enter_dir("/", "", true);
		}
	if((fr = f_opendir(&browser.dir, name)) != FR_OK)
	{
		//rmsg( ConsoleTask->ReadLine(),"error :%s\ngo to IMPULSE" , f_err2str(fr));
		enter_dir("/", "", true);
		return;
	}
	if((fr = f_chdir(name)) != FR_OK)
	{
		//rmsg( ConsoleTask->ReadLine(),"error :%s\n" , f_err2str(fr));
		enter_dir("/", "", true);
		return;
	}
	fr = f_getcwd(browser.buf, FF_MAX_LFN);
	if(name[0] == '.' && name[1] == '.' && name[2] == 0)
	{
		browser.tmp = high_level_node;
		while(((fr = f_readdir(&browser.dir, &browser.fno)) == FR_OK) && (browser.tmp != browser.fno.fname) && (browser.fno.fname[0]))
		{
		}
		if(fr != FR_OK)
		{
			//rmsg( ConsoleTask->ReadLine(),"error :%s\n" , f_err2str(fr));
			enter_dir("/", "", true);
		}
	}
	else
	{
		if((fr = f_readdir(&browser.dir, &browser.fno)) != FR_OK)
		{
			//rmsg( ConsoleTask->ReadLine(),"error :%s\n" , f_err2str(fr));
			enter_dir("/", "", true);
		}
	}
}
