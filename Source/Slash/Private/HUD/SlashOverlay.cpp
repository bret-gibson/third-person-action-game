#include "HUD/SlashOverlay.h"

#include "Components/HorizontalBox.h"
#include "Components/TextBlock.h"

void USlashOverlay::InitAttributeBarPercents(const float InitialHealthPercent, const float InitialStaminaPercent)
{
	HealthBar.InitToPercent(InitialHealthPercent);
	StaminaBar.InitToPercent(InitialStaminaPercent);
}

void USlashOverlay::HandleHealthChanged(const float NewHealthPercent, const float HealthBarFillSpeed)
{
	HealthBar.SetTarget(NewHealthPercent, HealthBarFillSpeed);
}

void USlashOverlay::HandleStaminaChanged(const float NewStaminaPercent, const float StaminaBarFillSpeed)
{
	StaminaBar.SetTarget(NewStaminaPercent, StaminaBarFillSpeed);
}

void USlashOverlay::HandleGoldChanged(const int32 NewGoldAmount)
{
	if (IsValid(GoldText))
	{
		GoldText->SetText(FText::AsNumber(NewGoldAmount));
	}
}

void USlashOverlay::HandleSoulsChanged(const int32 NewSoulsAmount)
{
	if (IsValid(SoulsText))
	{
		SoulsText->SetText(FText::AsNumber(NewSoulsAmount));
	}
}

void USlashOverlay::HandleLivesChanged(const int32 NewLivesAmount)
{
	if (!IsValid(LivesBox) || !IsValid(LivesText))
	{
		return;
	}

	if (NewLivesAmount < 0)
	{
		LivesBox->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	LivesBox->SetVisibility(ESlateVisibility::HitTestInvisible);
	LivesText->SetText(FText::AsNumber(NewLivesAmount));
}

void USlashOverlay::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	HealthBar.MainBar = HealthProgressBar;
	HealthBar.GhostBar = HealthGhostBar;
	StaminaBar.MainBar = StaminaProgressBar;
	StaminaBar.GhostBar = StaminaGhostBar;
}

void USlashOverlay::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (HealthBar.bIsMainDirty || HealthBar.bIsGhostDirty)
	{
		HealthBar.Tick(InDeltaTime);
	}

	if (StaminaBar.bIsMainDirty || StaminaBar.bIsGhostDirty)
	{
		StaminaBar.Tick(InDeltaTime);
	}
}
