#ifndef _IRBROWSERMENU_H_
#define _IRBROWSERMENU_H_

#include "abstractmenu.h"

class IrBrowserMenu : public AbstractMenu
{
public:
	explicit IrBrowserMenu(AbstractMenu* parent);

	void show(TShowMode showMode = FirstShow) override;
	void refresh() override;
	void encoderPressed() override;
	void encoderClockwise() override;
	void encoderCounterClockwise() override;
	void keyEditEsc() override;

private:
	void readEntry();
	void skipRootParent();
	bool isRootParent() const;
	void previewEntry();
	void move(bool forward);

	emb_string m_directory;
	emb_string m_name;
	bool m_isDirectory = false;
	bool m_validFile = false;
};

#endif /* _IRBROWSERMENU_H_ */
