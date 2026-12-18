#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "HUD/AnimatedBar.h"
#include "SlashOverlay.generated.h"

class UHorizontalBox;
class UTextBlock;

/**
 * The player's main on-screen widget, showing stats such as health and gold. ASlashHUD binds it to the
 * character and the PlayerState.
 */
UCLASS()
class SLASH_API USlashOverlay : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Sets both bars without animating */
	void InitAttributeBarPercents(const float InitialHealthPercent, const float InitialStaminaPercent);

	// Bound to the attribute component's change events by ASlashHUD
	UFUNCTION()
	void HandleHealthChanged(const float NewHealthPercent, const float HealthBarFillSpeed);

	UFUNCTION()
	void HandleStaminaChanged(const float NewStaminaPercent, const float StaminaBarFillSpeed);

	// Bound to the PlayerState's change events by ASlashHUD
	UFUNCTION()
	void HandleGoldChanged(const int32 NewGoldAmount);

	UFUNCTION()
	void HandleSoulsChanged(const int32 NewSoulsAmount);

	/** Hides the LivesBox when lives are unlimited (a negative value) */
	UFUNCTION()
	void HandleLivesChanged(const int32 NewLivesAmount);

protected:
	//~ UUserWidget overrides
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> HealthProgressBar;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> HealthGhostBar;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> StaminaProgressBar;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> StaminaGhostBar;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> GoldText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> SoulsText;

	/** Holds the lives label text and LivesText. Hidden as a whole when lives are unlimited. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UHorizontalBox> LivesBox;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> LivesText;

	FAnimatedBar HealthBar;

	FAnimatedBar StaminaBar;
};
