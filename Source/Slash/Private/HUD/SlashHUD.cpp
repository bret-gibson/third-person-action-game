#include "HUD/SlashHUD.h"

#include "Characters/SlashCharacter.h"
#include "Components/AttributeComponent.h"
#include "GameModes/SlashGameMode.h"
#include "GameModes/SlashPlayerState.h"
#include "HUD/DeathScreen.h"
#include "HUD/DefeatScreen.h"
#include "HUD/SlashOverlay.h"
#include "HUD/VictoryScreen.h"

#include "Blueprint/UserWidget.h"
#include "GameFramework/PlayerController.h"

void ASlashHUD::BeginPlay()
{
	Super::BeginPlay();

	APlayerController* Controller = GetOwningPlayerController();
	if (!IsValid(Controller))
	{
		return;
	}

	Controller->SetInputMode(FInputModeGameOnly());
	Controller->SetShowMouseCursor(false);

	if (ensureMsgf(IsValid(SlashOverlayClass), TEXT("ASlashHUD: SlashOverlayClass is not set")))
	{
		SlashOverlay = CreateWidget<USlashOverlay>(Controller, SlashOverlayClass);
		if (IsValid(SlashOverlay))
		{
			SlashOverlay->AddToViewport();
		}
	}

	if (ASlashGameMode* GameMode = GetWorld()->GetAuthGameMode<ASlashGameMode>(); IsValid(GameMode))
	{
		BindGameMode(GameMode);
	}

	ASlashPlayerState* SlashPlayerState = Controller->GetPlayerState<ASlashPlayerState>();
	if (IsValid(SlashPlayerState))
	{
		BindPlayerState(SlashPlayerState);
	}

	Controller->OnPossessedPawnChanged.AddUniqueDynamic(this, &ASlashHUD::HandlePawnChanged);

	// The pawn may already be possessed by now, and OnPossessedPawnChanged won't fire again for it
	HandlePawnChanged(nullptr, Controller->GetPawn());
}

void ASlashHUD::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (APlayerController* Controller = GetOwningPlayerController(); IsValid(Controller))
	{
		Controller->OnPossessedPawnChanged.RemoveDynamic(this, &ASlashHUD::HandlePawnChanged);
	}

	UnbindAttributes();
	UnbindGameMode();
	UnbindPlayerState();

	Super::EndPlay(EndPlayReason);
}

void ASlashHUD::HandlePawnChanged(APawn* OldPawn, APawn* NewPawn)
{
	UnbindAttributes();

	// This also fires on UnPossess with NewPawn == nullptr, so ignore that case
	if (ASlashCharacter* NewCharacter = Cast<ASlashCharacter>(NewPawn); IsValid(NewCharacter))
	{
		RemoveScreen(DeathScreen);
		BindAttributes(NewCharacter->GetAttributes());
	}
}

void ASlashHUD::HandlePlayerRespawnStarted(const float RespawnDelay)
{
	ShowDeathScreen(RespawnDelay);
}

void ASlashHUD::HandleGameOver(const bool bPlayerWon)
{
	// Possible to win while the Death Screen is up - remove it if so
	RemoveScreen(DeathScreen);

	if (bPlayerWon)
	{
		ShowVictoryScreen();
	}
	else
	{
		ShowDefeatScreen();
	}
}

void ASlashHUD::BindAttributes(UAttributeComponent* Attributes)
{
	BoundAttributes = Attributes;

	if (!BoundAttributes.IsValid() || !IsValid(SlashOverlay))
	{
		return;
	}

	BoundAttributes->OnHealthChanged.AddUniqueDynamic(SlashOverlay, &USlashOverlay::HandleHealthChanged);
	BoundAttributes->OnStaminaChanged.AddUniqueDynamic(SlashOverlay, &USlashOverlay::HandleStaminaChanged);

	SlashOverlay->InitAttributeBarPercents(BoundAttributes->GetHealthPercent(),
	                                       BoundAttributes->GetStaminaPercent());
}

void ASlashHUD::UnbindAttributes()
{
	if (BoundAttributes.IsValid() && IsValid(SlashOverlay))
	{
		BoundAttributes->OnHealthChanged.RemoveDynamic(SlashOverlay, &USlashOverlay::HandleHealthChanged);
		BoundAttributes->OnStaminaChanged.RemoveDynamic(SlashOverlay, &USlashOverlay::HandleStaminaChanged);
	}

	BoundAttributes = nullptr;
}

void ASlashHUD::BindGameMode(ASlashGameMode* GameMode)
{
	BoundGameMode = GameMode;
	GameMode->OnPlayerRespawnStarted.AddUniqueDynamic(this, &ASlashHUD::HandlePlayerRespawnStarted);
	GameMode->OnGameOver.AddUniqueDynamic(this, &ASlashHUD::HandleGameOver);
}

void ASlashHUD::UnbindGameMode()
{
	if (BoundGameMode.IsValid())
	{
		BoundGameMode->OnPlayerRespawnStarted.RemoveDynamic(this, &ASlashHUD::HandlePlayerRespawnStarted);
		BoundGameMode->OnGameOver.RemoveDynamic(this, &ASlashHUD::HandleGameOver);
	}

	BoundGameMode = nullptr;
}

void ASlashHUD::BindPlayerState(ASlashPlayerState* SlashPlayerState)
{
	BoundPlayerState = SlashPlayerState;

	if (!IsValid(SlashOverlay))
	{
		return;
	}

	SlashPlayerState->OnGoldChanged.AddUniqueDynamic(SlashOverlay, &USlashOverlay::HandleGoldChanged);
	SlashPlayerState->OnSoulsChanged.AddUniqueDynamic(SlashOverlay, &USlashOverlay::HandleSoulsChanged);
	SlashPlayerState->OnLivesChanged.AddUniqueDynamic(SlashOverlay, &USlashOverlay::HandleLivesChanged);

	SlashOverlay->HandleGoldChanged(SlashPlayerState->GetGold());
	SlashOverlay->HandleSoulsChanged(SlashPlayerState->GetSouls());
	SlashOverlay->HandleLivesChanged(SlashPlayerState->GetLives());
}

void ASlashHUD::UnbindPlayerState()
{
	if (BoundPlayerState.IsValid() && IsValid(SlashOverlay))
	{
		BoundPlayerState->OnGoldChanged.RemoveDynamic(SlashOverlay, &USlashOverlay::HandleGoldChanged);
		BoundPlayerState->OnSoulsChanged.RemoveDynamic(SlashOverlay, &USlashOverlay::HandleSoulsChanged);
		BoundPlayerState->OnLivesChanged.RemoveDynamic(SlashOverlay, &USlashOverlay::HandleLivesChanged);
	}

	BoundPlayerState = nullptr;
}

void ASlashHUD::ShowVictoryScreen()
{
	if (!ensureMsgf(IsValid(VictoryScreenClass), TEXT("ASlashHUD: VictoryScreenClass is not set")))
	{
		return;
	}

	if (!IsValid(VictoryScreen))
	{
		VictoryScreen = CreateWidget<UVictoryScreen>(GetOwningPlayerController(), VictoryScreenClass);
	}

	if (!IsValid(VictoryScreen))
	{
		return;
	}

	AddScreen(VictoryScreen);
	ShowCursorForUI();
}

void ASlashHUD::ShowDeathScreen(const float RespawnDelay)
{
	if (!ensureMsgf(IsValid(DeathScreenClass), TEXT("ASlashHUD: DeathScreenClass is not set")))
	{
		return;
	}

	if (!IsValid(DeathScreen))
	{
		DeathScreen = CreateWidget<UDeathScreen>(GetOwningPlayerController(), DeathScreenClass);
	}

	if (!IsValid(DeathScreen))
	{
		return;
	}

	DeathScreen->StartCountdown(RespawnDelay);

	AddScreen(DeathScreen);
}

void ASlashHUD::ShowDefeatScreen()
{
	if (!ensureMsgf(IsValid(DefeatScreenClass), TEXT("ASlashHUD: DefeatScreenClass is not set")))
	{
		return;
	}

	if (!IsValid(DefeatScreen))
	{
		DefeatScreen = CreateWidget<UDefeatScreen>(GetOwningPlayerController(), DefeatScreenClass);
	}

	if (!IsValid(DefeatScreen))
	{
		return;
	}

	AddScreen(DefeatScreen);
	ShowCursorForUI();
}

void ASlashHUD::AddScreen(UUserWidget* Screen) const
{
	if (IsValid(Screen) && !Screen->IsInViewport())
	{
		Screen->AddToViewport(ScreenZOrder);
	}
}

void ASlashHUD::RemoveScreen(UUserWidget* Screen) const
{
	if (IsValid(Screen) && Screen->IsInViewport())
	{
		Screen->RemoveFromParent();
	}
}

void ASlashHUD::ShowCursorForUI() const
{
	if (APlayerController* Controller = GetOwningPlayerController(); IsValid(Controller))
	{
		Controller->FlushPressedKeys();
		Controller->SetInputMode(FInputModeUIOnly());
		Controller->SetShowMouseCursor(true);
	}
}
