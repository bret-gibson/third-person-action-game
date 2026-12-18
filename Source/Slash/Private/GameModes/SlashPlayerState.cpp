#include "GameModes/SlashPlayerState.h"

void ASlashPlayerState::AddGold(const int32 Amount)
{
	Gold += Amount;
	OnGoldChanged.Broadcast(Gold);
}

void ASlashPlayerState::AddSouls(const int32 Amount)
{
	Souls += Amount;
	OnSoulsChanged.Broadcast(Souls);
}

void ASlashPlayerState::SetLives(const int32 NewLives)
{
	Lives = NewLives;
	OnLivesChanged.Broadcast(Lives);
}

void ASlashPlayerState::LoseLife()
{
	--Lives;
	OnLivesChanged.Broadcast(Lives);
}
