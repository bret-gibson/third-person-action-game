#include "HUD/DeathScreen.h"

#include "Components/TextBlock.h"

void UDeathScreen::StartCountdown(const float Duration)
{
	CountdownEndTime = GetWorld()->GetTimeSeconds() + Duration;
	LastShownSeconds = -1;
	// Update now so the first frame already shows the right number
	UpdateCountdown();
}

void UDeathScreen::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	UpdateCountdown();
}

void UDeathScreen::UpdateCountdown()
{
	const double Remaining = CountdownEndTime - GetWorld()->GetTimeSeconds();
	const int32 Seconds = FMath::Max(0, FMath::CeilToInt(Remaining));

	if (Seconds != LastShownSeconds)
	{
		LastShownSeconds = Seconds;
		RespawnCountdownText->SetText(FText::Format(CountdownFormat, FText::AsNumber(Seconds)));
	}
}
