// Copyright (c) 2026 Sinan Ata. MIT License.

#include "Modules/ModuleManager.h"

/**
 * The CommonUI bridge module.
 *
 * When the host project has CommonUI enabled, WITH_DS_COMMONUI is 1 and this
 * module contributes UDsCommonButtonBase and friends. When it does not, the
 * module still builds - it just contributes nothing - which is what keeps
 * "no dependencies beyond engine modules" true for projects that never touch
 * CommonUI.
 */
class FUmgDesignSystemCommonUIModule : public IModuleInterface
{
};

IMPLEMENT_MODULE(FUmgDesignSystemCommonUIModule, UmgDesignSystemCommonUI)
