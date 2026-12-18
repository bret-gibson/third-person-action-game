#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "HUD/AnimatedBar.h"
#include "HealthBar.generated.h"

/** Health bar widget used by UHealthBarComponent: a main bar and a ghost bar, animated by FAnimatedBar */
UCLASS()
class SLASH_API UHealthBar : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Points AnimatedHealthBar at the bound progress bars. Safe to call more than once. */
	void EnsureWired();

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> HealthProgressBar;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> HealthGhostBar;

	FAnimatedBar AnimatedHealthBar;

protected:
	//~ UUserWidget overrides
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
};
