#include "Characters/SlashAnimInstance.h"

#include "Characters/SlashCharacter.h"

#include "GameFramework/CharacterMovementComponent.h"

void USlashAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();

	SlashCharacter = Cast<ASlashCharacter>(TryGetPawnOwner());
	if (IsValid(SlashCharacter))
	{
		SlashCharacterMovement = SlashCharacter->GetCharacterMovement();
	}
}

void USlashAnimInstance::NativeUpdateAnimation(float DeltaTime)
{
	Super::NativeUpdateAnimation(DeltaTime);

	// The pawn may not be available yet when NativeInitializeAnimation runs, so keep trying here
	if (!IsValid(SlashCharacter))
	{
		SlashCharacter = Cast<ASlashCharacter>(TryGetPawnOwner());

		if (!IsValid(SlashCharacter))
		{
			return;
		}

		SlashCharacterMovement = SlashCharacter->GetCharacterMovement();
	}

	if (IsValid(SlashCharacterMovement))
	{
		GroundSpeed = SlashCharacterMovement->Velocity.Size2D();
		bIsFalling = SlashCharacterMovement->IsFalling();
	}

	CharacterState = SlashCharacter->GetCharacterState();
	ActionState = SlashCharacter->GetActionState();
	bIsOffHandIKActive = SlashCharacter->GetIsOffHandIKActive();
}
