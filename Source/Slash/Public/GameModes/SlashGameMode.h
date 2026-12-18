#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "SlashGameMode.generated.h"

class ASlashCharacter;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPlayerRespawnStartedSignature, const float, RespawnDelay);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnGameOverSignature, const bool, bPlayerWon);

/**
 * Game rules for Slash: respawning the player after they die, and ending the game when every enemy is dead
 * or the player runs out of lives
 */
UCLASS()
class SLASH_API ASlashGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ASlashGameMode();

	/** Called by each enemy in BeginPlay. Enemies spawned later count too. */
	void RegisterEnemy();

	/** Called by an enemy when it dies. The player wins when the last registered enemy dies. */
	void NotifyEnemyDied();

	/** Fires when the player dies and will respawn. Does not fire on the death that ends the game. */
	UPROPERTY(BlueprintAssignable, Category = "Respawn")
	FOnPlayerRespawnStartedSignature OnPlayerRespawnStarted;

	/** Fires once - when the player wins or loses */
	UPROPERTY(BlueprintAssignable, Category = "Rules")
	FOnGameOverSignature OnGameOver;

protected:
	//~ AGameModeBase overrides
	virtual void PostLogin(APlayerController* NewPlayer) override;
	virtual void FinishRestartPlayer(AController* NewPlayer, const FRotator& StartRotation) override;

	/** Destroys the controller's current pawn, if it has one, and spawns a new one at a player start */
	UFUNCTION(BlueprintCallable, Category = "Respawn")
	void RespawnPlayer(AController* Controller);

	/** Seconds from the player dying to respawning. The death screen counts down from this. */
	UPROPERTY(EditDefaultsOnly, Category = "Respawn", meta = (ClampMin = "0.01"))
	float RespawnDelay = 3.f;

	/** The player never runs out of lives and the overlay hides the count */
	UPROPERTY(EditDefaultsOnly, Category = "Rules")
	bool bUnlimitedLives = false;

	/** Lives the player starts with. The player loses when they run out. */
	UPROPERTY(EditDefaultsOnly, Category = "Rules", meta = (ClampMin = "1"))
	int32 StartingLives = 3;

private:
	UFUNCTION()
	void HandlePlayerDied(ASlashCharacter* DeadCharacter);

	/** Starts the respawn timer for this controller */
	void StartRespawnTimer(AController* Controller);

	void EndGame(const bool bPlayerWon);

	int32 EnemiesRemaining = 0;
	bool bIsGameOver = false;
};
