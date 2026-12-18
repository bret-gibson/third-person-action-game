#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "TurnToTargetNotifyState.generated.h"

/** Turns the character toward its combat target (yaw only) while the notify window is active */
UCLASS(meta = (DisplayName = "Turn To Target"))
class SLASH_API UTurnToTargetNotifyState : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	//~ UAnimNotifyState overrides
	virtual void NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	                        float FrameDeltaTime, const FAnimNotifyEventReference& EventReference) override;
	virtual FString GetNotifyName_Implementation() const override;

private:
	/** How fast the eased turn is when bConstantRate is off. Higher is faster. */
	UPROPERTY(EditAnywhere, Category = "Turn", meta = (ClampMin = "0"))
	float TurnInterpSpeed = 10.f;

	/** Turn speed when bConstantRate is on, in degrees per second */
	UPROPERTY(EditAnywhere, Category = "Turn", meta = (ClampMin = "0"))
	float TurnRateDegsPerSec = 360.f;

	/** Turn at a fixed rate instead of easing. Easing slows down as it gets close, so it can end short of facing. */
	UPROPERTY(EditAnywhere, Category = "Turn")
	bool bConstantRate = false;
};
