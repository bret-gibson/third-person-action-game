#pragma once

#include "Engine/EngineTypes.h"

/**
 * Names for the custom trace channels in Project Settings > Collision. Which GameTraceChannel each one is depends on
 * the order they were created in, so check DefaultEngine.ini if they change.
 */
namespace SlashCollisionChannel
{
	constexpr ECollisionChannel Targetable = ECC_GameTraceChannel1;
	constexpr ECollisionChannel LineOfSight = ECC_GameTraceChannel2;
	constexpr ECollisionChannel WeaponHit = ECC_GameTraceChannel3;
}
