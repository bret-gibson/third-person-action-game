#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "SlashPlayerState.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnGoldChangedSignature, const int32, NewGoldAmount);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSoulsChangedSignature, const int32, NewSoulsAmount);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnLivesChangedSignature, const int32, NewLivesAmount);

/** The player's gold, souls and lives count. Kept here rather than on the pawn so they survive respawns. */
UCLASS()
class SLASH_API ASlashPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	void AddGold(const int32 Amount);
	void AddSouls(const int32 Amount);
	void SetLives(const int32 NewLives);
	void LoseLife();

	UPROPERTY(BlueprintAssignable, Category = "Player|Events")
	FOnGoldChangedSignature OnGoldChanged;

	UPROPERTY(BlueprintAssignable, Category = "Player|Events")
	FOnSoulsChangedSignature OnSoulsChanged;

	UPROPERTY(BlueprintAssignable, Category = "Player|Events")
	FOnLivesChangedSignature OnLivesChanged;

private:
	UPROPERTY(VisibleInstanceOnly, Category = "Player")
	int32 Gold = 0;

	UPROPERTY(VisibleInstanceOnly, Category = "Player")
	int32 Souls = 0;

	/** Set to the game mode's StartingLives when the player joins. Stays at -1 when bUnlimitedLives is on. */
	UPROPERTY(VisibleInstanceOnly, Category = "Player")
	int32 Lives = -1;

public:
	FORCEINLINE int32 GetGold() const { return Gold; }
	FORCEINLINE int32 GetSouls() const { return Souls; }
	FORCEINLINE int32 GetLives() const { return Lives; }
};
