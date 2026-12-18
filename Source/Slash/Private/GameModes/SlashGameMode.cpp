#include "GameModes/SlashGameMode.h"

#include "Characters/SlashCharacter.h"
#include "GameModes/SlashPlayerState.h"
#include "SlashLogCategories.h"

#include "GameFramework/PlayerController.h"
#include "TimerManager.h"

ASlashGameMode::ASlashGameMode()
{
	PlayerStateClass = ASlashPlayerState::StaticClass();
}

void ASlashGameMode::RegisterEnemy()
{
	++EnemiesRemaining;
}

void ASlashGameMode::NotifyEnemyDied()
{
	--EnemiesRemaining;

	UE_LOG(LogSlash, Verbose, TEXT("ASlashGameMode: Enemy died, %d left"), EnemiesRemaining);

	if (EnemiesRemaining <= 0)
	{
		EndGame(true);
	}
}

void ASlashGameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);

	// Unlimited lives keep the PlayerState's default
	if (bUnlimitedLives)
	{
		return;
	}

	if (ASlashPlayerState* SlashPlayerState = NewPlayer->GetPlayerState<ASlashPlayerState>(); IsValid(SlashPlayerState))
	{
		SlashPlayerState->SetLives(StartingLives);
	}
}

void ASlashGameMode::FinishRestartPlayer(AController* NewPlayer, const FRotator& StartRotation)
{
	Super::FinishRestartPlayer(NewPlayer, StartRotation);

	ASlashCharacter* Player = Cast<ASlashCharacter>(NewPlayer->GetPawn());
	if (!ensureMsgf(IsValid(Player), TEXT("ASlashGameMode: pawn %s is not an ASlashCharacter, so it won't respawn"),
	                *GetNameSafe(NewPlayer->GetPawn())))
	{
		return;
	}

	Player->OnDied.AddUniqueDynamic(this, &ASlashGameMode::HandlePlayerDied);
}

void ASlashGameMode::RespawnPlayer(AController* Controller)
{
	if (APawn* ControlledPawn = Controller->GetPawn(); IsValid(ControlledPawn))
	{
		Controller->UnPossess();
		ControlledPawn->Destroy();
	}

	RestartPlayer(Controller);

	UE_LOG(LogSlash, Log, TEXT("ASlashGameMode: Respawned as %s"), *GetNameSafe(Controller->GetPawn()));
}

void ASlashGameMode::HandlePlayerDied(ASlashCharacter* DeadCharacter)
{
	// Killed after winning - no life lost and no respawn
	if (bIsGameOver)
	{
		return;
	}

	ASlashPlayerState* SlashPlayerState = DeadCharacter->GetPlayerState<ASlashPlayerState>();
	if (!bUnlimitedLives && ensureMsgf(IsValid(SlashPlayerState),
	                                   TEXT("ASlashGameMode: %s has no ASlashPlayerState - lives aren't counted"),
	                                   *GetNameSafe(DeadCharacter)))
	{
		SlashPlayerState->LoseLife();
		if (SlashPlayerState->GetLives() <= 0)
		{
			EndGame(false);
			return;
		}
	}

	// The character is still possessed when it broadcasts. GetController() is valid here.
	StartRespawnTimer(DeadCharacter->GetController());
}

void ASlashGameMode::StartRespawnTimer(AController* Controller)
{
	if (!IsValid(Controller))
	{
		return;
	}

	UE_LOG(LogSlash, Log, TEXT("ASlashGameMode: Respawning %s in %.1f s"), *GetNameSafe(Controller->GetPawn()),
	       RespawnDelay);

	const TWeakObjectPtr<AController> WeakController = Controller;

	FTimerHandle RespawnTimerHandle;
	GetWorldTimerManager().SetTimer(
		RespawnTimerHandle,
		FTimerDelegate::CreateWeakLambda(this, [this, WeakController]()
		{
			// The player can win while waiting to respawn. Skip respawn in that case.
			if (WeakController.IsValid() && !bIsGameOver)
			{
				RespawnPlayer(WeakController.Get());
			}
		}),
		RespawnDelay,
		false);

	OnPlayerRespawnStarted.Broadcast(RespawnDelay);
}

void ASlashGameMode::EndGame(const bool bPlayerWon)
{
	if (bIsGameOver)
	{
		return;
	}

	bIsGameOver = true;

	UE_LOG(LogSlash, Log, TEXT("ASlashGameMode: Game over, the player %s"), bPlayerWon ? TEXT("won") : TEXT("lost"));

	if (const APlayerController* PlayerController = GetWorld()->GetFirstPlayerController(); IsValid(PlayerController))
	{
		if (ASlashCharacter* Player = Cast<ASlashCharacter>(PlayerController->GetPawn()); IsValid(Player))
		{
			Player->DisableOverlapEvents();
		}
	}

	OnGameOver.Broadcast(bPlayerWon);
}
