#include "StateTrees/Tasks/SlashPerformAttackTask.h"

#include "Enemy/Enemy.h"
#include "SlashLogCategories.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "StateTreeExecutionContext.h"

EStateTreeRunStatus FSlashPerformAttackTask::EnterState(FStateTreeExecutionContext& Context,
                                                        const FStateTreeTransitionResult& Transition) const
{
	FSlashPerformAttackTaskInstanceData& Data = Context.GetInstanceData(*this);
	Data.PlayingMontage = nullptr;

	if (!IsValid(Data.EnemyCharacter))
	{
		UE_LOG(LogSlashAI, Error, TEXT("FSlashPerformAttackTask: EnemyCharacter context is not valid"));
		return EStateTreeRunStatus::Failed;
	}

	// Give the player a window after landing a hit
	if (Data.EnemyCharacter->IsHitReactPlaying())
	{
		return EStateTreeRunStatus::Failed;
	}

	UAnimInstance* EnemyAnimInstance = Data.EnemyCharacter->GetMesh()->GetAnimInstance();
	if (!IsValid(EnemyAnimInstance))
	{
		UE_LOG(LogSlashAI, Error, TEXT("FSlashPerformAttackTask: EnemyCharacter AnimInstance is not valid"));
		return EStateTreeRunStatus::Failed;
	}

	// Task override if set, otherwise ask the character
	UAnimMontage* Montage = IsValid(Data.AttackMontageOverride)
		                        ? Data.AttackMontageOverride.Get()
		                        : Data.EnemyCharacter->GetAttackMontage();

	if (!IsValid(Montage))
	{
		UE_LOG(LogSlashAI, Error, TEXT("FSlashPerformAttackTask: No attack montage on task or character"));
		return EStateTreeRunStatus::Failed;
	}

	const int32 NumSections = Montage->CompositeSections.Num();
	if (NumSections == 0)
	{
		UE_LOG(LogSlashAI, Error,
		       TEXT("FSlashPerformAttackTask: No sections found in attack montage on task or character"));
		return EStateTreeRunStatus::Failed;
	}

	const int32 ChosenIndex = (Data.SelectionMode == ESlashMontageSectionSelectMode::Random)
		                          ? FMath::RandRange(0, NumSections - 1)
		                          : Data.EnemyCharacter->PickSequentialAttackSection(NumSections);

	const FName SectionName = Montage->CompositeSections[ChosenIndex].SectionName;

	if (!EnemyAnimInstance->Montage_Play(Montage))
	{
		UE_LOG(LogSlashAI, Error, TEXT("FSlashPerformAttackTask: Couldn't play %s"), *Montage->GetName());
		return EStateTreeRunStatus::Failed;
	}

	EnemyAnimInstance->Montage_JumpToSection(SectionName, Montage);

	// FinishTask only affects this entry into the state. An end callback arriving after ExitState is ignored.
	const FStateTreeWeakExecutionContext WeakContext = Context.MakeWeakExecutionContext();

	FOnMontageEnded EndDelegate;
	EndDelegate.BindLambda([WeakContext](UAnimMontage* /*Montage*/, bool bInterrupted)
	{
		WeakContext.FinishTask(bInterrupted
			                       ? EStateTreeFinishTaskType::Failed
			                       : EStateTreeFinishTaskType::Succeeded);
	});

	EnemyAnimInstance->Montage_SetEndDelegate(EndDelegate, Montage);

	Data.PlayingMontage = Montage;
	return EStateTreeRunStatus::Running;
}

void FSlashPerformAttackTask::ExitState(FStateTreeExecutionContext& Context,
                                        const FStateTreeTransitionResult& Transition) const
{
	FSlashPerformAttackTaskInstanceData& Data = Context.GetInstanceData(*this);

	if (IsValid(Data.EnemyCharacter) && IsValid(Data.PlayingMontage))
	{
		if (UAnimInstance* AnimInstance = Data.EnemyCharacter->GetMesh()->GetAnimInstance(); IsValid(AnimInstance))
		{
			if (AnimInstance->Montage_IsPlaying(Data.PlayingMontage))
			{
				// Fade out the same way the montage does when it ends on its own
				AnimInstance->Montage_Stop(Data.PlayingMontage->GetDefaultBlendOutTime(), Data.PlayingMontage);
			}
		}
	}

	Data.PlayingMontage = nullptr;
}

#if WITH_EDITOR
FText FSlashPerformAttackTask::GetDescription(
	const FGuid& ID,
	FStateTreeDataView InstanceDataView,
	const IStateTreeBindingLookup& BindingLookup,
	EStateTreeNodeFormatting Formatting) const
{
	const FSlashPerformAttackTaskInstanceData* Data = InstanceDataView.GetPtr<FSlashPerformAttackTaskInstanceData>();
	if (Data)
	{
		const FText SelectionMode = FText::FromString(
			Data->SelectionMode == ESlashMontageSectionSelectMode::Random ? TEXT("randomly") : TEXT("sequentially"));

		// No override - the character's montage is used at runtime
		if (!IsValid(Data->AttackMontageOverride))
		{
			return FText::Format(FText::FromString(TEXT("Perform character attack {0}")), SelectionMode);
		}

		// Override set, but it's unusable
		const int32 NumAttacks = Data->AttackMontageOverride->CompositeSections.Num();
		if (NumAttacks == 0)
		{
			return FText::FromString(TEXT("Override montage has no sections"));
		}

		// Override set and valid
		return FText::Format(FText::FromString(TEXT("Perform {0} attack(s) {1} from {2}")),
		                     FText::AsNumber(NumAttacks), SelectionMode,
		                     FText::FromString(Data->AttackMontageOverride->GetName()));
	}

	// Fallback if data isn't bound yet
	return FText::FromString(TEXT("Perform Attack (No instance data defined)"));
}
#endif
