#include "StateTrees/Evaluators/SlashPlayerEvaluator.h"

#include "Enemy/Enemy.h"

#include "Kismet/GameplayStatics.h"

void USlashPlayerEvaluator::SetDefaultValues(FStateTreeExecutionContext& Context)
{
	DistanceToPlayer = 0.f;
}

void USlashPlayerEvaluator::Tick(FStateTreeExecutionContext& Context, const float DeltaTime)
{
	if (!IsValid(EnemyCharacter))
	{
		SetDefaultValues(Context);
		return;
	}

	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(EnemyCharacter->GetWorld(), 0);
	if (!IsValid(PlayerPawn))
	{
		SetDefaultValues(Context);
		return;
	}

	DistanceToPlayer = FVector::Dist(EnemyCharacter->GetActorLocation(), PlayerPawn->GetActorLocation());
}

void USlashPlayerEvaluator::TreeStop(FStateTreeExecutionContext& Context)
{
	SetDefaultValues(Context);
}
