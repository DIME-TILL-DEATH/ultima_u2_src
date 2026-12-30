#ifndef MODULEMENUFACTORY_H_
#define MODULEMENUFACTORY_H_

#include "modulemenu.h"
#include "processing/audio_process.h"

class ModuleMenuFactory
{
public:
	static AbstractMenu* createModuleMenu(AbstractMenu* parent, TModuleRuntime* module);

private:
	static AbstractMenu* createFilterMenu(AbstractMenu*, TModuleRuntime*);
	static AbstractMenu* createCabMenu(AbstractMenu*, TModuleRuntime*);
	static AbstractMenu* createLevelMenu(AbstractMenu*, TModuleRuntime*);
	static AbstractMenu* createEffectsMenu(AbstractMenu*, TModuleRuntime*);
	static AbstractMenu* createDelayMenu(AbstractMenu*, TModuleRuntime*);
	static AbstractMenu* createReverbMenu(AbstractMenu*, TModuleRuntime*);
	static AbstractMenu* createPreampMenu(AbstractMenu* parent, TModuleRuntime* module);
	static AbstractMenu* createEqMenu(AbstractMenu* parent, TModuleRuntime* module);
	static AbstractMenu* createGateMenu(AbstractMenu* parent, TModuleRuntime* module);
	static AbstractMenu* createCompressorMenu(AbstractMenu* parent, TModuleRuntime* module);
	static AbstractMenu* createAmpMenu(AbstractMenu* parent, TModuleRuntime* module);
	static AbstractMenu* createMetronomeMenu(AbstractMenu* parent, TModuleRuntime* module);
	static AbstractMenu* createPhaserMenu(AbstractMenu* parent, TModuleRuntime* module);
	static AbstractMenu* createFlangerMenu(AbstractMenu* parent, TModuleRuntime* module);
};

#endif /* MODULEMENUFACTORY_H_ */