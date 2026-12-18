#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "SlashHUD.generated.h"

class ASlashPlayerState;
class UDefeatScreen;
class UVictoryScreen;
class UAttributeComponent;
class UDeathScreen;
class USlashOverlay;
class ASlashGameMode;

/** The player's HUD. Owns the on-screen widgets. */
UCLASS()
class SLASH_API ASlashHUD : public AHUD
{
	GENERATED_BODY()

protected:
	//~ AActor overrides
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void HandlePawnChanged(APawn* OldPawn, APawn* NewPawn);

	UFUNCTION()
	void HandlePlayerRespawnStarted(const float RespawnDelay);

	UFUNCTION()
	void HandleGameOver(const bool bPlayerWon);

	void BindAttributes(UAttributeComponent* Attributes);

	void UnbindAttributes();

	void BindGameMode(ASlashGameMode* GameMode);

	void UnbindGameMode();

	void BindPlayerState(ASlashPlayerState* SlashPlayerState);

	void UnbindPlayerState();

	void ShowVictoryScreen();

	void ShowDeathScreen(const float RespawnDelay);

	void ShowDefeatScreen();

	/** Adds a full-screen widget to the viewport at ScreenZOrder unless it's already there */
	void AddScreen(UUserWidget* Screen) const;

	void RemoveScreen(UUserWidget* Screen) const;

	void ShowCursorForUI() const;

	UPROPERTY(EditDefaultsOnly, Category = "Slash HUD")
	TSubclassOf<USlashOverlay> SlashOverlayClass;

	UPROPERTY()
	TObjectPtr<USlashOverlay> SlashOverlay;

	UPROPERTY(EditDefaultsOnly, Category = "Slash HUD")
	TSubclassOf<UVictoryScreen> VictoryScreenClass;

	UPROPERTY()
	TObjectPtr<UVictoryScreen> VictoryScreen;

	UPROPERTY(EditDefaultsOnly, Category = "Slash HUD")
	TSubclassOf<UDeathScreen> DeathScreenClass;

	UPROPERTY()
	TObjectPtr<UDeathScreen> DeathScreen;

	UPROPERTY(EditDefaultsOnly, Category = "Slash HUD")
	TSubclassOf<UDefeatScreen> DefeatScreenClass;

	UPROPERTY()
	TObjectPtr<UDefeatScreen> DefeatScreen;

	/** Full-screen widgets draw on top */
	UPROPERTY(EditDefaultsOnly, Category = "Slash HUD")
	int32 ScreenZOrder = 10;

	TWeakObjectPtr<UAttributeComponent> BoundAttributes;
	TWeakObjectPtr<ASlashGameMode> BoundGameMode;
	TWeakObjectPtr<ASlashPlayerState> BoundPlayerState;
};
