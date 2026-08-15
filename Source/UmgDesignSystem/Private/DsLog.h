// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Logging/LogMacros.h"

/**
 * The module's log categories, declared once.
 *
 * `DEFINE_LOG_CATEGORY_STATIC` in each .cpp looks tidy and breaks under unity
 * builds the moment two files that use the same category name land in the same
 * blob - which depends on how many other files the module has, so the same code
 * compiles in a large host project and fails in a small one.
 *
 * Declared here, defined once in UmgDesignSystemModule.cpp.
 */
DECLARE_LOG_CATEGORY_EXTERN(LogUmgDesignSystem, Log, All);
DECLARE_LOG_CATEGORY_EXTERN(LogDsTheme, Log, All);
DECLARE_LOG_CATEGORY_EXTERN(LogDsIcons, Log, All);
DECLARE_LOG_CATEGORY_EXTERN(LogDsTokens, Log, All);
