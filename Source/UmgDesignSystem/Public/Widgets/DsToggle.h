// Copyright (c) 2026 Sinan Ata. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "DsTypes.h"
#include "DsToggle.generated.h"

class SDsToggle;
enum class EDsToggleMode : uint8;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDsOnCheckStateChanged, bool, bIsChecked);

/**
 * Shared base for the design system's boolean controls. Not placeable itself;
 * use DsToggle (switch) or DsCheckBox.
 */
UCLASS(Abstract)
class UMGDESIGNSYSTEM_API UDsToggleBase : public UWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Design System")
	bool bIsChecked = false;

	UPROPERTY(BlueprintAssignable, Category = "Design System|Events")
	FDsOnCheckStateChanged OnCheckStateChanged;

	UFUNCTION(BlueprintPure, Category = "Design System")
	bool IsChecked() const { return bIsChecked; }

	UFUNCTION(BlueprintCallable, Category = "Design System")
	void SetIsChecked(bool bInIsChecked);

	// UWidget interface
	virtual void SynchronizeProperties() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;
#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif
	// End UWidget interface

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual EDsToggleMode GetToggleMode() const;

	/** Called after user input flips the state (before the event broadcast). */
	virtual void OnToggledByUser(bool bNewChecked) {}

	/** Set state without broadcasting - group bookkeeping. */
	void SetIsCheckedSilent(bool bInIsChecked);

private:
	void ApplyDsStyle();
	void HandleThemeChanged();
	void SlateHandleToggled(bool bNewChecked);

	TSharedPtr<SDsToggle> MyToggle;
	FDelegateHandle ThemeChangedHandle;
};

/**
 * The iOS-style sliding switch (ds-toggle): a 44x24 pill whose knob slides
 * and whose track cross-fades to the accent color.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsToggle : public UDsToggleBase
{
	GENERATED_BODY()

protected:
	virtual EDsToggleMode GetToggleMode() const override;
};

/**
 * The square checkbox (ds-check): a 20x20 rounded box that fills with the
 * accent color and fades in a vector tick.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsCheckBox : public UDsToggleBase
{
	GENERATED_BODY()

protected:
	virtual EDsToggleMode GetToggleMode() const override;
};

/**
 * The radio button (ds-radio): a 20px ring with an accent dot. Clicking only
 * switches it ON; use GroupName so siblings in the same parent uncheck each
 * other automatically, or wire OnCheckStateChanged yourself.
 */
UCLASS()
class UMGDESIGNSYSTEM_API UDsRadio : public UDsToggleBase
{
	GENERATED_BODY()

public:
	/** Radios sharing a GroupName under the same parent widget auto-uncheck each other. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Design System")
	FName GroupName;

protected:
	virtual EDsToggleMode GetToggleMode() const override;
	virtual void OnToggledByUser(bool bNewChecked) override;
};
