#ifndef RENDER_SCENEMODELSETUP_H
#define RENDER_SCENEMODELSETUP_H

#include <NiPoint3.h>

#include "game/GameTypes.h"
#include "render/SceneModel.h"

class NiTexture;

// Setting scene models up: the loads behind SceneModel::Load, the ship model's looks, the player's outfit, shadows and
// the sword trail. The members are declared with the class (render/SceneModel.h).

// Loads the animations of the model's .kfm with these event codes (count of them follow; with count 0 every one, and
// the .kfm is let go afterwards) that the model has not loaded yet.
void LoadAnimations(SceneModel* model, unsigned int count, ...);
// Dresses a character model as the player: the outfit of the rank in the nation's colours (PC_<outfit>_<nation
// letter>.dds and its gloss map, or the base map alone on a slow machine), the head of the age (g_player.aging), the
// hats and feathers of the rank (and the shadows of those not worn removed).
void DressPlayerModel(SceneModel* model, eRank rank, eNation nation, int aging);
// The player's head of the age on the character, the ragged one on the prison models ("Player_Character_01_rags:1",
// "jailed_pc.nif").
void DressPlayerInRags(SceneModel* model, int aging);
#ifdef PIRATES_VOICE
// The age code of the player's head ("yng" .. "eld", Player_head_<code>[_rags].dds) for g_player.aging: by his age,
// on hibachirat's brackets (render/SceneModelSetup.cpp).
const char* PlayerHeadAge(int aging, bool rags);
#endif
// A quad model's colour (ARGB, all four corners) and texture.
void SetQuadColour(SceneModel* model, unsigned int colour);
void SetQuadTexture(SceneModel* model, NiTexture* texture);
// Points the model's shadows along the direction, unitized; the sneak game turns its characters' shadows with its
// light.
void SetModelLightDirection(SceneModel* model, NiPoint3 direction);

#endif
