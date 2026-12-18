#pragma once

#include "CoreMinimal.h"
#include "Components/WidgetComponent.h"
#include "HealthBarComponent.generated.h"

class UHealthBar;

/** The health bar above an enemy. Updates from the owner's UAttributeComponent. */
UCLASS()
class SLASH_API UHealthBarComponent : public UWidgetComponent
{
	GENERATED_BODY()

public:
	/** Sets both bars without animating */
	void InitToPercent(const float InitialPercent);

protected:
	//~ UActorComponent overrides
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleHealthChanged(const float NewHealthPercent, const float HealthBarFillSpeed);

	/** Casts and caches the widget the first time, and wires its bars. Null until the widget exists. */
	UHealthBar* GetHealthBarWidget();

	UPROPERTY()
	TObjectPtr<UHealthBar> HealthBarWidget;
};
