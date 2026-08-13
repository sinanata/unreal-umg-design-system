// Copyright (c) 2026 Sinan Ata. MIT License.

#include "DsSettings.h"

#include "DsIconLibrary.h"
#include "DsTheme.h"

UDsSettings::UDsSettings()
{
}

#if WITH_EDITOR
void UDsSettings::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	const FName PropertyName = PropertyChangedEvent.GetPropertyName();
	if (PropertyName == GET_MEMBER_NAME_CHECKED(UDsSettings, AdditionalIconDirectories))
	{
		UDsIconLibrary::InvalidateCache();
	}

	// Default-theme swaps (or icon dir changes) should repaint open designers.
	FDsThemeEvents::OnThemeChanged.Broadcast();
}
#endif
