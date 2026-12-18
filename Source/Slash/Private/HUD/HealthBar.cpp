#include "HUD/HealthBar.h"

void UHealthBar::EnsureWired()
{
	if (AnimatedHealthBar.MainBar.IsValid() && AnimatedHealthBar.GhostBar.IsValid())
	{
		return;
	}

	AnimatedHealthBar.MainBar = HealthProgressBar;
	AnimatedHealthBar.GhostBar = HealthGhostBar;
}

void UHealthBar::NativeConstruct()
{
	Super::NativeConstruct();

	EnsureWired();
}

void UHealthBar::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (AnimatedHealthBar.bIsMainDirty || AnimatedHealthBar.bIsGhostDirty)
	{
		AnimatedHealthBar.Tick(InDeltaTime);
	}
}
