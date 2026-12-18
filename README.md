# TPG (third-person game, name pending)

A third-person action game prototype in Unreal Engine 5.7, written in C++. The project and its classes still use the original working name, `Slash`.

You fight through a level of enemies with lock-on melee combat, pick up weapons, gold and souls, and win by defeating every enemy before you run out of lives.

*Gameplay video coming soon.*

## Background

This project started from Stephen Ulibarri's course *Unreal Engine 5 C++ The Ultimate Game Developer Course*. I've kept building on it since, reworking course code and adding new systems along the way. The two areas I'd point to first are the enemy AI and the targeting system, both described below.

## What's in this repo

This is a code-only repo: `Source/`, `Config/` and the `.uproject`. The art, audio and animation are third-party assets with their own licenses, and I've left `Content/` out rather than re-share them here. That also leaves out the Blueprints, the animation montages and the enemy StateTree asset. The C++ is complete, but the game isn't playable from this repo alone.

## Main systems

Links go to the headers in `Source/Slash/Public/`. Most have a `.cpp` at the matching path in `Source/Slash/Private/`.

### Enemy AI

Enemies patrol, chase and attack using a StateTree. They notice the player by sight or by being hit, and give up after losing track of them for a while.

- [`AEnemyAIController`](Source/Slash/Public/Controllers/EnemyAIController.h) owns the perception component and the enemy's current target
- [`USlashPerceptionEvaluator`](Source/Slash/Public/StateTrees/Evaluators/SlashPerceptionEvaluator.h) turns perception changes into gameplay tag events that the StateTree reacts to
- [Custom StateTree tasks](Source/Slash/Public/StateTrees/Tasks) handle attacks, patrol points, focus and movement speed
- [`USlashEnemyPerceptionProfile`](Source/Slash/Public/Enemy/Data/SlashEnemyPerceptionProfile.h) is a data asset for tuning sight and memory per enemy type

### Targeting

[`UTargetingComponent`](Source/Slash/Public/Components/TargetingComponent.h) picks the player's lock-on target automatically. It scores nearby enemies by how close they are to the center of the camera view and to the player, and checks line of sight. The current target gets a small bonus to keep the lock from flickering between enemies. Anything that implements [`ITargetableInterface`](Source/Slash/Public/Interfaces/TargetableInterface.h) can be targeted.

### Combat

- [`AWeapon`](Source/Slash/Public/Items/Weapons/Weapon.h) detects hits with a box overlap followed by a box trace, and hits each actor at most once per swing. Teammates and dodging characters are skipped
- [`ABaseCharacter`](Source/Slash/Public/Characters/BaseCharacter.h) holds what the player and enemies share: taking damage, directional hit reactions and death
- [Anim notify states](Source/Slash/Public/Animation/Notifies) turn attackers toward their target, update motion warping during attacks, and mark the dodge window

### Items

Weapons can be picked up, sheathed and dropped. Enemies drop souls, and [breakable props](Source/Slash/Public/Breakable/BreakableActor.h) drop treasure. Pickups talk to the player through [`IPickupInterface`](Source/Slash/Public/Interfaces/PickupInterface.h).

### Game rules and HUD

- [`ASlashGameMode`](Source/Slash/Public/GameModes/SlashGameMode.h) tracks living enemies, respawns the player, and decides when the game is won or lost
- [`ASlashPlayerState`](Source/Slash/Public/GameModes/SlashPlayerState.h) keeps gold, souls and lives across respawns
- [`ASlashHUD`](Source/Slash/Public/HUD/SlashHUD.h) updates from events instead of checking game state every frame

## Built with

- Unreal Engine 5.7, C++
- StateTree, AI Perception, Enhanced Input, Motion Warping, Gameplay Tags, Niagara, Chaos destruction, UMG
