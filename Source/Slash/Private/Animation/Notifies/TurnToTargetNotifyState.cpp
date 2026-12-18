#include "Animation/Notifies/TurnToTargetNotifyState.h"

#include "Characters/BaseCharacter.h"

#include "Components/SkeletalMeshComponent.h"
#include "Kismet/KismetMathLibrary.h"

void UTurnToTargetNotifyState::NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
                                          float FrameDeltaTime, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyTick(MeshComp, Animation, FrameDeltaTime, EventReference);

	if (!IsValid(MeshComp))
	{
		return;
	}

	ABaseCharacter* Character = Cast<ABaseCharacter>(MeshComp->GetOwner());
	if (!IsValid(Character))
	{
		return;
	}

	const AActor* Target = Character->GetCombatTarget();
	if (!IsValid(Target))
	{
		return;
	}

	const FVector MyLocation = Character->GetActorLocation();
	const FVector TargetLocation = Target->GetActorLocation();

	FRotator DesiredRotation = UKismetMathLibrary::FindLookAtRotation(MyLocation, TargetLocation);
	DesiredRotation.Pitch = 0.f;
	DesiredRotation.Roll = 0.f;

	const FRotator CurrentRotation = Character->GetActorRotation();

	const FRotator NewRotation = bConstantRate
		                             ? FMath::RInterpConstantTo(CurrentRotation, DesiredRotation, FrameDeltaTime,
		                                                        TurnRateDegsPerSec)
		                             : FMath::RInterpTo(CurrentRotation, DesiredRotation, FrameDeltaTime,
		                                                TurnInterpSpeed);

	Character->SetActorRotation(NewRotation);
}

FString UTurnToTargetNotifyState::GetNotifyName_Implementation() const
{
	return FString(TEXT("TurnToTarget"));
}
