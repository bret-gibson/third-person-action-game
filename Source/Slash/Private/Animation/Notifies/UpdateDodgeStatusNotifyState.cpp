#include "Animation/Notifies/UpdateDodgeStatusNotifyState.h"

#include "Characters/BaseCharacter.h"

#include "Components/SkeletalMeshComponent.h"
#include "GameplayTagContainer.h"

void UUpdateDodgeStatusNotifyState::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
                                                float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

	if (!IsValid(MeshComp))
	{
		return;
	}

	ABaseCharacter* BaseCharacter = Cast<ABaseCharacter>(MeshComp->GetOwner());
	if (!IsValid(BaseCharacter))
	{
		return;
	}

	BaseCharacter->AddGameplayTag(FGameplayTag::RequestGameplayTag(FName(TEXT("Combat.State.Dodging"))));
}

void UUpdateDodgeStatusNotifyState::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
                                              const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);

	if (!IsValid(MeshComp))
	{
		return;
	}

	ABaseCharacter* BaseCharacter = Cast<ABaseCharacter>(MeshComp->GetOwner());
	if (!IsValid(BaseCharacter))
	{
		return;
	}

	BaseCharacter->RemoveGameplayTag(FGameplayTag::RequestGameplayTag(FName(TEXT("Combat.State.Dodging"))));
}

FString UUpdateDodgeStatusNotifyState::GetNotifyName_Implementation() const
{
	return FString(TEXT("UpdateDodgeStatus"));
}
