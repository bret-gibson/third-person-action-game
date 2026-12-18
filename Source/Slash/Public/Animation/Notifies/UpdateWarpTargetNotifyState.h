#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "UpdateWarpTargetNotifyState.generated.h"

/** Keeps the motion warping targets on the combat target while the window is active, and removes them at the end */
UCLASS(meta = (DisplayName = "Update Warp Target"))
class SLASH_API UUpdateWarpTargetNotifyState : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	//~ UAnimNotifyState overrides
	virtual void NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float FrameDeltaTime,
	                        const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	                       const FAnimNotifyEventReference& EventReference) override;
	virtual FString GetNotifyName_Implementation() const override;

private:
	/** WarpTargetDistance short of the target, on the flat line from the target to SourceLocation */
	FVector GetTranslationWarpTargetLocation(const FVector& SourceLocation, const AActor* Target,
	                                         const float WarpTargetDistance) const;
	FVector GetRotationWarpTargetLocation(const AActor* Target) const;

	/** Must match the translation warp target name in the montage's Motion Warping notify */
	UPROPERTY(EditAnywhere, Category = "Warp Target Names")
	FName WarpTargetNameTranslation = TEXT("TranslationTarget");

	/** Must match the rotation warp target name in the montage's Motion Warping notify */
	UPROPERTY(EditAnywhere, Category = "Warp Target Names")
	FName WarpTargetNameRotation = TEXT("RotationTarget");
};
