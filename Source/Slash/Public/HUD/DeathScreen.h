#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "DeathScreen.generated.h"

class UTextBlock;

/** Shown by ASlashHUD when the player dies, with a countdown to the respawn */
UCLASS()
class SLASH_API UDeathScreen : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Counts down from Duration seconds to zero */
	void StartCountdown(const float Duration);

protected:
	//~ UUserWidget overrides
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> RespawnCountdownText;

	/** {0} is replaced with the seconds left */
	UPROPERTY(EditAnywhere, Category = "Death Screen")
	FText CountdownFormat = NSLOCTEXT("DeathScreen", "RespawnCountdown", "Respawning in {0}");

private:
	void UpdateCountdown();

	double CountdownEndTime = 0.0;
	int32 LastShownSeconds = -1;
};
