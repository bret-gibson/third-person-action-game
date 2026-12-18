#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "UpdateDodgeStatusNotifyState.generated.h"

/** Gives the character the Combat.State.Dodging tag during the notify window. Weapons don't hit dodging actors. */
UCLASS(meta = (DisplayName = "Update Dodge Status"))
class SLASH_API UUpdateDodgeStatusNotifyState : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	//~ UAnimNotifyState overrides
	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration,
	                         const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	                       const FAnimNotifyEventReference& EventReference) override;
	virtual FString GetNotifyName_Implementation() const override;
};
