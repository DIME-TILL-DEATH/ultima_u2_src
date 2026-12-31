/*
 * fs_browser.h
 *
 *  Created on: 9 мар. 2019 г.
 *      Author: klen
 */

#ifndef __FS_BROWSER_H__
#define __FS_BROWSER_H__

#include "sdk.h"
#include "ff.h"
#include <vector>

class fs_browser_task_t: public task_t
{
public:

	struct browser_t
	{
		size_t curr_dir_child_index;  // порядковый номер объекта текущей директории в списке объектов родительской директори
		size_t object_index;  // порядковый номер объекта файла в списке текущей директории

		DIR dir;
		FILINFO fno;
		char buf[FF_MAX_LFN + 4];
		emb_string tmp;
		emb_string play_list_folder;

	};

	enum action_param_t
	{
		ap_1_wav, ap_2_wav
	};
	enum notify_t
	{
		qn_next = 0, qn_prev, qn_action
	};
	struct query_notify_t
	{
		notify_t notify :8;
		union
		{
			struct
			{
				action_param_t action_param :16;
				uint32_t play_index :8;
				uint32_t play_next :8;
			} __attribute__((packed));
		} __attribute__((packed));
	} __attribute__((packed));

	inline void next_notify()
	{
		query_notify_t qn =
		{ .notify = qn_next };
		notify_for(qn);
	}
	inline void prev_notify()
	{
		query_notify_t qn =
		{ .notify = qn_prev };
		notify_for(qn);
	}
	inline void action_notify()
	{
		query_notify_t qn;
		qn.notify = qn_action;
		qn.action_param = ap_1_wav;
		qn.play_index = 0;
		qn.play_next = 0;
		notify_for(qn);
	}
	inline void curr_path(emb_string &dst)
	{
		f_getcwd(browser.buf, FF_MAX_LFN);
		dst = emb_string(browser.buf);
	}
	inline uint8_t status_path(void)
	{
		return (browser.fno.fattrib & AM_DIR);
	}
	inline fs_browser_task_t(const char *name, const int stack_size, const int priority, bool suspend) :
			task_t(name, stack_size, priority, suspend)
	{
	}
	;
	inline virtual ~fs_browser_task_t()
	{
	}
	;

	void start();
	void stop();

	size_t read(const char *path, const size_t offset, const size_t size, void *buf);
	size_t write(const char *path, const size_t offset, const size_t size, const void *buf);

	// провека на наличие wave файла и
	// Exact file reads distinguish absence from I/O failure and unexpected size.
	enum { Absent = -1, Failed = -2, TooLarge = -3 };
	int readImage(const char *path, uint8_t *out, unsigned capacity);
	bool replaceImage(const char *path, const uint8_t *data, unsigned length);
	int check_wave(char *path, size_t capacity);

	void action(action_param_t val, uint8_t play_index, uint8_t play_next);
	void curr();
	void next();
	void prev();

	void enter_dir(const char *name, const char *high_level_node, bool begin);
	//------------------------------------------------------------------------
	inline void notify_for(const query_notify_t &val)
	{
		if(cpu_exception_num())
		{
			// send comand from ISR
			BaseType_t xHigherPriorityTaskWoken;
			notify_from_isr(*((uint32_t*) &val), eSetValueWithOverwrite, &xHigherPriorityTaskWoken);
			portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
		}
		else
		{
			// thread mode
			notify(*((uint32_t*) &val), eSetValueWithOverwrite);
		}

	}

	inline void browser_name(emb_string &dst)
	{
		dst = browser.fno.fname;
	}

protected:
	void code();
	void fscheck();

private:
	FATFS fs;
	FRESULT fres;

	FIL file0;
	FIL file1;
	DIR dir;

	emb_string str;
	emb_string str1;

	browser_t browser;
	FRESULT fr; // результат файловой операции

};

extern fs_browser_task_t *fs_browser_task;

#endif /* __FS_BROWSER_H__ */
