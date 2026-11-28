// DR. ROBOTNIK'S RING RACERS
//-----------------------------------------------------------------------------
// Copyright (C) 2025 by Kart Krew.
//
// This program is free software distributed under the
// terms of the GNU General Public License, version 2.
// See the 'LICENSE' file for more details.
//-----------------------------------------------------------------------------
/// \file  k_collide.cpp
/// \brief SRB2Kart item collision hooks

#include <algorithm>

#include "k_collide.h"
#include "doomtype.h"
#include "p_mobj.h"
#include "k_kart.h"
#include "p_local.h"
#include "radioracers/rr_hud.h"			//SCS - RADIO
#include "s_sound.h"
#include "r_main.h" // R_PointToAngle2, R_PointToDist2
#include "hu_stuff.h" // Sink snipe print
#include "doomdef.h" // Sink snipe print
#include "g_game.h" // Sink snipe print
#include "k_objects.h"
#include "k_roulette.h"
#include "k_podium.h"
#include "k_powerup.h"
#include "k_hitlag.h"
#include "m_random.h"
#include "k_hud.h" // K_AddMessage
#include "m_easing.h"
#include "r_skins.h"

#include "k_battle.h"	//SCS ADD

angle_t K_GetCollideAngle(mobj_t *t1, mobj_t *t2)
{
	fixed_t momux, momuy;
	angle_t test;

	if (!(t1->flags & MF_PAPERCOLLISION))
	{
		return R_PointToAngle2(t1->x, t1->y, t2->x, t2->y)+ANGLE_90;
	}

	test = R_PointToAngle2(0, 0, t2->momx, t2->momy) + ANGLE_90 - t1->angle;
	if (test > ANGLE_180)
		test = t1->angle + ANGLE_180;
	else
		test = t1->angle;

	// intentional way around - sine...
	momuy = P_AproxDistance(t2->momx, t2->momy);
	momux = t2->momx - P_ReturnThrustY(t2, test, 2*momuy);
	momuy = t2->momy - P_ReturnThrustX(t2, test, 2*momuy);

	return R_PointToAngle2(0, 0, momux, momuy);
}

extern "C" consvar_t cv_debugpickmeup;

dboolean K_BananaBallhogCollide(mobj_t *t1, mobj_t *t2)
{
	// Radio
	dboolean issnipe = false;			//SCS - RADIO
	dboolean damageitem = false;

	if (((t1->target == t2) || (!(t2->flags & (MF_ENEMY|MF_BOSS)) && (t1->target == t2->target))) && (t1->threshold > 0 || (t2->type != MT_PLAYER && t2->threshold > 0)))
		return true;

	if (t1->health <= 0 || t2->health <= 0)
		return true;

	if (((t1->type == MT_BANANA_SHIELD) && (t2->type == MT_BANANA_SHIELD))
		&& (t1->target == t2->target)) // Don't hit each other if you have the same target
		return true;

	if (t1->type == MT_BALLHOG && t2->type == MT_BALLHOG)
		return true; // Ballhogs don't collide with eachother

	if (t1->type == MT_BALLHOGBOOM && t2->type == MT_BALLHOGBOOM)
		return true; // Ballhogs don't collide with eachother

	if (t1->type == MT_BALLHOGBOOM && t2->type == MT_PLAYER && t1->target == t2 && !cv_debugpickmeup.value)
		return true; // Allied hog explosion, not snatchable but shouldn't damage

	if (K_TryPickMeUp(t1, t2, false))
		return true;

	if (t2->player)
	{
		if (t2->player->flashing > 0 && t2->hitlag == 0)
			return true;

		// Banana snipe!
		if (t1->type == MT_BANANA && t1->health > 1) {
			S_StartSound(t2, sfx_bsnipe);
			issnipe = true;						//SCS - RADIO
		}										//SCS - RADIO

		if (t1->type != MT_BALLHOGBOOM) // ballhog booms linger and expire after their anim is done
		{
			damageitem = true;
		}

		if (t2->player->flamedash && t2->player->itemtype == KITEM_FLAMESHIELD)
		{
			// Melt item
			S_StartSound(t2, sfx_s3k43);
		}
		else if (K_IsRidingFloatingTop(t2->player))
		{
			// Float over silly banana
			damageitem = false;
		}
		else
		{
			if (issnipe && t1->target) {											//SCS - RADIO START
				RR_PushPlayerInteractionToFeed(t1->target, t2, ATTACK_SNIPE, 0);
			}																		//SCS - RADIO END
			P_DamageMobj(t2, t1, t1->target, 1, DMG_NORMAL|DMG_WOMBO);
		}
	}
	else if (t2->type == MT_BANANA || t2->type == MT_BANANA_SHIELD
		|| t2->type == MT_ORBINAUT || t2->type == MT_ORBINAUT_SHIELD
		|| t2->type == MT_JAWZ || t2->type == MT_JAWZ_SHIELD
		|| t2->type == MT_BALLHOG || t2->type == MT_GACHABOM
		|| t2->type == MT_AFTERBURNER_JAWZ || t2->type == MT_SLICERCLAW || t2->type == MT_GHZBALLMINI || t2->type == MT_GHZBALLMINI_SHIELD)			//SCS ADD
	{
		// Other Item Damage
		angle_t bounceangle = K_GetCollideAngle(t1, t2);

		S_StartSound(t2, t2->info->deathsound);
		P_KillMobj(t2, t1, t1, DMG_NORMAL);

		P_SetObjectMomZ(t2, 24*FRACUNIT, false);
		P_InstaThrust(t2, bounceangle, 16*FRACUNIT);

		P_SpawnMobj(t2->x/2 + t1->x/2, t2->y/2 + t1->y/2, t2->z/2 + t1->z/2, MT_ITEMCLASH);

		damageitem = true;
	}
	else if (t2->type == MT_SSMINE_SHIELD || t2->type == MT_SSMINE || t2->type == MT_LANDMINE || t2->type == MT_PRESSUREMINE)		//SCS EDIT
	{
		damageitem = true;
		// Bomb death
		P_KillMobj(t2, t1, t1, DMG_NORMAL);
	}
	else if (t2->type == MT_SOLFIRE || t2->type == MT_SOLFIRE_SHIELD || t2->type == MT_ICEDUSCRYSTAL || t2->type == MT_ICEDUSCRYSTAL_SHIELD || t2->type == MT_ICEDUSCRYSTAL_TRAP)	//SCS ADD
	{
		damageitem = true;
		// Bomb death
		P_KillMobj(t2, t1, t1, DMG_NORMAL);
	}
	else if (t2->type == MT_SOLFIRE_TRAP)	//SCS ADD
	{
		//do nothing
	}
	else if (t2->flags & MF_SHOOTABLE && t2->type != MT_MINIHYUDORO && t2->type != MT_PPOCKETHYUDORO)
	{
		// Shootable damage
		P_DamageMobj(t2, t1, t1->target, 1, DMG_NORMAL);
		damageitem = true;
	}

	if (damageitem && P_MobjWasRemoved(t1) == false)
	{
		angle_t bounceangle;

		if (P_MobjWasRemoved(t2) == false)
		{
			bounceangle = K_GetCollideAngle(t2, t1);
		}
		else
		{
			bounceangle = K_MomentumAngle(t1) + ANGLE_90;
			t2 = NULL; // handles the arguments to P_KillMobj
		}

		// This Item Damage
		S_StartSound(t1, t1->info->deathsound);
		P_KillMobj(t1, t2, t2, DMG_NORMAL);

		P_SetObjectMomZ(t1, 24*FRACUNIT, false);

		P_InstaThrust(t1, bounceangle, 16*FRACUNIT);
	}

	return true;
}

dboolean K_EggItemCollide(mobj_t *t1, mobj_t *t2)
{
	// Push fakes out of other item boxes
	if (t2->type == MT_RANDOMITEM || t2->type == MT_EGGMANITEM)
	{
		P_InstaThrust(t1, R_PointToAngle2(t2->x, t2->y, t1->x, t1->y), t2->radius/4);
		return true;
	}

	if (t2->player)
	{
		if ((t1->target == t2 || t1->target == t2->target) && (t1->threshold > 0))
			return true;

		if (t1->health <= 0 || t2->health <= 0)
			return true;

		if (K_TryPickMeUp(t1, t2, false))
			return true;

		if (!P_CanPickupItem(t2->player, PICKUP_EGGBOX))
			return true;

		K_DropItems(t2->player);
		K_StartEggmanRoulette(t2->player);

		if (t2->player->flamedash && t2->player->itemtype == KITEM_FLAMESHIELD)
		{
			// Melt item
			S_StartSound(t2, sfx_s3k43);
			P_KillMobj(t1, t2, t2, DMG_NORMAL);
			return true;
		}
		else
		{
			Obj_SpawnItemDebrisEffects(t1, t2);

#if 1			//SCS EDIT - have some fun, huh?
			// Eggbox snipe!
			if (t1->type == MT_EGGMANITEM && t1->health > 1)
			{
				S_StartSound(t2, sfx_bsnipe);
				RR_PushPlayerInteractionToFeed(t1->target, t2, ATTACK_SNIPE, 0);	//SCS ADD
			}
#endif

			if (t1->target && t1->target->player)
			{
				t2->player->eggmanblame = t1->target->player - players;

				if (t1->target->hnext == t1)
				{
					P_SetTarget(&t1->target->hnext, NULL);
					t1->target->player->itemflags &= ~IF_EGGMANOUT;
				}
			}

			P_RemoveMobj(t1);
			return true;
		}
	}

	return true;
}

static mobj_t *grenade;
static fixed_t explodedist;
static dboolean explodespin;
static int32_t minehitlag;

static inline dboolean PIT_SSMineChecks(mobj_t *thing)
{
	if (thing == grenade) // Don't explode yourself! Endless loop!
		return true;

	if (thing->health <= 0)
		return true;

	if (!(thing->flags & MF_SHOOTABLE) || (thing->flags & MF_SCENERY))
		return true;

	if (thing->player && (thing->player->spectator || thing->player->hyudorotimer > 0))
		return true;

	if (P_AproxDistance(P_AproxDistance(thing->x - grenade->x, thing->y - grenade->y), thing->z - grenade->z) > explodedist)
		return true; // Too far away

	if (P_CheckSight(grenade, thing) == false)
		return true; // Not in sight

	return false;
}

extern "C" consvar_t cv_debugpickmeup;

static inline BlockItReturn_t PIT_SSMineSearch(mobj_t *thing)
{
	if (grenade == NULL || P_MobjWasRemoved(grenade))
		return BMIT_ABORT; // There's the possibility these can chain react onto themselves after they've already died if there are enough all in one spot

	if (grenade->flags2 & MF2_DEBRIS) // don't explode twice
		return BMIT_ABORT;

	switch (thing->type)
	{
	case MT_PLAYER: // Don't explode for anything but an actual player.
	case MT_SPECIAL_UFO: // Also UFO catcher
		break;

	default:
		return BMIT_CONTINUE;
	}

	if (!cv_debugpickmeup.value)
	{
		if (grenade->target && !P_MobjWasRemoved(grenade->target))
		{
			if (thing == grenade->target) // Don't blow up at your owner instantly.
				return BMIT_CONTINUE;

			if (grenade->target->player && thing->player && G_SameTeam(grenade->target->player, thing->player))
				return BMIT_CONTINUE;
		}
	}

	if (PIT_SSMineChecks(thing) == true)
		return BMIT_CONTINUE;

	// Explode!
	P_SetMobjState(grenade, grenade->info->deathstate);
	return BMIT_ABORT;
}

void K_DoMineSearch(mobj_t *actor, fixed_t size)
{
	int32_t bx, by, xl, xh, yl, yh;

	explodedist = FixedMul(size, actor->scale);
	grenade = actor;

	yh = (unsigned)(actor->y + (explodedist + MAXRADIUS) - bmaporgy)>>MAPBLOCKSHIFT;
	yl = (unsigned)(actor->y - (explodedist + MAXRADIUS) - bmaporgy)>>MAPBLOCKSHIFT;
	xh = (unsigned)(actor->x + (explodedist + MAXRADIUS) - bmaporgx)>>MAPBLOCKSHIFT;
	xl = (unsigned)(actor->x - (explodedist + MAXRADIUS) - bmaporgx)>>MAPBLOCKSHIFT;

	BMBOUNDFIX (xl, xh, yl, yh);

	for (by = yl; by <= yh; by++)
		for (bx = xl; bx <= xh; bx++)
			P_BlockThingsIterator(bx, by, PIT_SSMineSearch);
}

static inline BlockItReturn_t PIT_SSMineExplode(mobj_t *thing)
{
	const int32_t oldhitlag = thing->hitlag;
	int32_t lagadded;

	if (grenade == NULL || P_MobjWasRemoved(grenade))
		return BMIT_ABORT; // There's the possibility these can chain react onto themselves after they've already died if there are enough all in one spot

#if 0
	if (grenade->flags2 & MF2_DEBRIS) // don't explode twice
		return BMIT_ABORT;
#endif

	if (PIT_SSMineChecks(thing) == true)
		return BMIT_CONTINUE;

	// Don't do Big Boy Damage to the UFO Catcher with
	// lingering spinout damage
	if (thing->type == MT_SPECIAL_UFO && explodespin)
	{
		return BMIT_CONTINUE;
	}

	P_DamageMobj(thing, grenade, grenade->target, 1, (explodespin ? DMG_NORMAL : DMG_EXPLODE));

	lagadded = (thing->hitlag - oldhitlag);

	if (lagadded > minehitlag)
	{
		minehitlag = lagadded;
	}

	return BMIT_CONTINUE;
}

tic_t K_MineExplodeAttack(mobj_t *actor, fixed_t size, dboolean spin)
{
	int32_t bx, by, xl, xh, yl, yh;

	explodespin = spin;
	explodedist = FixedMul(size, actor->scale);
	grenade = actor;
	minehitlag = 0;

	// Use blockmap to check for nearby shootables
	yh = (unsigned)(actor->y + explodedist - bmaporgy)>>MAPBLOCKSHIFT;
	yl = (unsigned)(actor->y - explodedist - bmaporgy)>>MAPBLOCKSHIFT;
	xh = (unsigned)(actor->x + explodedist - bmaporgx)>>MAPBLOCKSHIFT;
	xl = (unsigned)(actor->x - explodedist - bmaporgx)>>MAPBLOCKSHIFT;

	BMBOUNDFIX (xl, xh, yl, yh);

	for (by = yl; by <= yh; by++)
		for (bx = xl; bx <= xh; bx++)
			P_BlockThingsIterator(bx, by, PIT_SSMineExplode);

	// Set this flag to ensure that the inital action won't be triggered twice.
	actor->flags2 |= MF2_DEBRIS;

	if (minehitlag == 0)
	{
		minehitlag = actor->hitlag;
	}

	// Set this flag to ensure the hitbox timer doesn't get extended with every player hit
	actor->flags |= MF_NOHITLAGFORME;
	actor->hitlag = 0; // same deal

	if (!spin)
	{
		return minehitlag;
	}

	return 0;
}

dboolean K_MineCollide(mobj_t *t1, mobj_t *t2)
{
	if (((t1->target == t2) || (!(t2->flags & (MF_ENEMY|MF_BOSS)) && (t1->target == t2->target))) && (t1->threshold > 0 || (t2->type != MT_PLAYER && t2->threshold > 0)))
		return true;

	if (t1->health <= 0 || t2->health <= 0)
		return true;

	if (t2->player)
	{
		if (t2->player->flashing > 0 && t2->hitlag == 0)
			return true;

		if (K_TryPickMeUp(t1, t2, false))
			return true;

		// Bomb punting
		if ((t1->state >= &states[S_SSMINE1] && t1->state <= &states[S_SSMINE4])
			|| (t1->state >= &states[S_SSMINE_DEPLOY8] && t1->state <= &states[S_SSMINE_EXPLODE2]))
		{
			P_KillMobj(t1, t2, t2, DMG_NORMAL);
		}
		else
		{
			K_PuntMine(t1, t2);
		}
	}
	else if (t2->type == MT_ORBINAUT || t2->type == MT_JAWZ
		|| t2->type == MT_ORBINAUT_SHIELD || t2->type == MT_JAWZ_SHIELD
		|| t2->type == MT_GACHABOM || t2->type == MT_AFTERBURNER_JAWZ										//SCS ADD
		|| t2->type == MT_SLICERCLAW || t2->type == MT_GHZBALLMINI || t2->type == MT_GHZBALLMINI_SHIELD)	//SCS ADD
	{
		// Bomb death
		angle_t bounceangle = K_GetCollideAngle(t1, t2);

		P_KillMobj(t1, t2, t2, DMG_NORMAL);

		// Other Item Damage
		S_StartSound(t2, t2->info->deathsound);
		P_KillMobj(t2, t1, t1, DMG_NORMAL);

		P_SetObjectMomZ(t2, 24*FRACUNIT, false);
		P_InstaThrust(t2, bounceangle, 16*FRACUNIT);
	}
	else if (t2->type == MT_SOLFIRE || t2->type == MT_SOLFIRE_SHIELD || t2->type == MT_SOLFIRE_TRAP || t2->type == MT_ICEDUSCRYSTAL || t2->type == MT_ICEDUSCRYSTAL_SHIELD || t2->type == MT_ICEDUSCRYSTAL_TRAP)	//SCS ADD
	{
		P_KillMobj(t1, t2, t2, DMG_NORMAL);
		// Bomb death
		P_DamageMobj(t2, t1, t1->target, 1, DMG_NORMAL);
	}
	else if (t2->flags & MF_SHOOTABLE && t2->type != MT_MINIHYUDORO && t2->type != MT_PPOCKETHYUDORO)
	{
		// Bomb death
		P_KillMobj(t1, t2, t2, DMG_NORMAL);
		// Shootable damage
		P_DamageMobj(t2, t1, t1->target, 1, DMG_NORMAL);
	}

	return true;
}

dboolean K_LandMineCollide(mobj_t *t1, mobj_t *t2)
{
	// Radio
	dboolean issnipe = false;			//SCS - RADIO

	if (((t1->target == t2) || (!(t2->flags & (MF_ENEMY|MF_BOSS)) && (t1->target == t2->target))) && (t1->threshold > 0 || (t2->type != MT_PLAYER && t2->threshold > 0)))
		return true;

	if (t1->health <= 0 || t2->health <= 0)
		return true;

	if (K_TryPickMeUp(t1, t2, false))
		return true;

	if (t2->player)
	{
		const int32_t oldhitlag = t2->hitlag;

		if (t2->player->flashing)
			return true;

		// Banana snipe!
		if (t1->health > 1)
		{
			if (t1->target
			&& t1->target->player
			&& t2->player != t1->target->player)
			{
				t1->target->player->roundconditions.landmine_dunk = true;
				t1->target->player->roundconditions.checkthisframe = true;
			}

			S_StartSound(t2, sfx_bsnipe);
			// Radio
			issnipe = true;			//SCS - RADIO
		}

		if (t2->player->flamedash && t2->player->itemtype == KITEM_FLAMESHIELD)
		{
			// Melt item
			S_StartSound(t2, sfx_s3k43);
			K_SetHitLagForObjects(t2, t1, t1->target, 3, false);
		}
		else
		{
			// Player Damage
			if (issnipe && t1->target) {													//SCS - RADIO START
				RR_PushPlayerInteractionToFeed(t1->target, t2, ATTACK_SNIPE, 0);
			}																				//SCS - RADIO END
			if (t1->type == MT_LANDMINE)							//SCS ADD
				P_DamageMobj(t2, t1, t1->target, 1, DMG_TUMBLE);
			else													//SCS ADD START
			{
				if (t1->reactiontime > 0 && (gametyperules & GTR_CIRCUIT))	//stumble nerf only applies in race, since it needs to do damage in battle
					P_DamageMobj(t2, t1, t1->target, 1, DMG_STUMBLE);
				else
					P_DamageMobj(t2, t1, t1->target, 1, DMG_EXPLODE);
			}														//SCS ADD END
			
		}

		t1->reactiontime = (t2->hitlag - oldhitlag);
		P_KillMobj(t1, t2, t2, DMG_NORMAL);
	}
	else if (t2->type == MT_BANANA || t2->type == MT_BANANA_SHIELD
		|| t2->type == MT_ORBINAUT || t2->type == MT_ORBINAUT_SHIELD
		|| t2->type == MT_JAWZ || t2->type == MT_JAWZ_SHIELD
		|| t2->type == MT_BALLHOG || t2->type == MT_GACHABOM
		|| t2->type == MT_AFTERBURNER_JAWZ || t2->type == MT_SLICERCLAW || t2->type == MT_GHZBALLMINI || t2->type == MT_GHZBALLMINI_SHIELD)			//SCS ADD
	{
		// Other Item Damage
		angle_t bounceangle = K_GetCollideAngle(t1, t2);

		if (t2->eflags & MFE_VERTICALFLIP)
			t2->z -= t2->height;
		else
			t2->z += t2->height;

		P_SpawnMobj(t2->x/2 + t1->x/2, t2->y/2 + t1->y/2, t2->z/2 + t1->z/2, MT_ITEMCLASH);

		S_StartSound(t2, t2->info->deathsound);
		P_KillMobj(t2, t1, t1, DMG_NORMAL);

		if (P_MobjWasRemoved(t2))
		{
			t2 = NULL; // handles the arguments to P_KillMobj
		}
		else
		{
			P_SetObjectMomZ(t2, 24*FRACUNIT, false);
			P_InstaThrust(t2, bounceangle, 16*FRACUNIT);

			t1->reactiontime = t2->hitlag;
		}
		P_KillMobj(t1, t2, t2, DMG_NORMAL);
	}
	else if (t2->type == MT_SSMINE_SHIELD || t2->type == MT_SSMINE || t2->type == MT_LANDMINE || t2->type == MT_PRESSUREMINE)		//SCS EDIT
	{
		P_KillMobj(t1, t2, t2, DMG_NORMAL);
		// Bomb death
		P_KillMobj(t2, t1, t1, DMG_NORMAL);
	}
	else if (t2->type == MT_SOLFIRE || t2->type == MT_SOLFIRE_SHIELD || t2->type == MT_SOLFIRE_TRAP || t2->type == MT_ICEDUSCRYSTAL || t2->type == MT_ICEDUSCRYSTAL_SHIELD || t2->type == MT_ICEDUSCRYSTAL_TRAP)	//SCS ADD
	{
		P_KillMobj(t1, t2, t2, DMG_NORMAL);
		// Bomb death
		P_KillMobj(t2, t1, t1, DMG_NORMAL);
	}
	else if (t2->flags & MF_SHOOTABLE && t2->type != MT_MINIHYUDORO && t2->type != MT_PPOCKETHYUDORO)
	{
		// Shootable damage
		P_DamageMobj(t2, t1, t1->target, 1, DMG_NORMAL);

		if (P_MobjWasRemoved(t2))
		{
			t2 = NULL; // handles the arguments to P_KillMobj
		}
		else
		{
			t1->reactiontime = t2->hitlag;
		}

		P_KillMobj(t1, t2, t2, DMG_NORMAL);
	}

	return true;
}

void K_GHZBall_BounceWithOther(mobj_t *t1, mobj_t *t2)			//SCS ADD
{
	int mass1 = FixedMul(100*FRACUNIT, t1->scale);
	int mass2 = FixedMul(60*FRACUNIT, t2->scale);
			
	int NewX = t1->x - t2->x;
	int NewY = t1->y - t2->y;
	int NewZ = FixedMul(NewX, NewX) + FixedMul(NewY, NewY);
			
	if (NewZ != 0)
	{
		int u1 = FixedDiv(FixedMul(t1->momx , NewX) + FixedMul(t1->momy , NewY) , NewZ);
		int u2 = FixedDiv(FixedMul(NewX , t1->momy) - FixedMul(NewY , t1->momx) , NewZ);  // Adjust self along tangent
		int u3 = FixedDiv(FixedMul(t2->momx , NewX) + FixedMul(t2->momy , NewY) , NewZ);
		int u4 = FixedDiv(FixedMul(NewX , t2->momy) - FixedMul(NewY , t2->momx) , NewZ); // Adjust inflictor along tangent
				
		int mm = mass1 + mass2;
		int vu3 = FixedMul(FixedDiv(mass1 - mass2, mm), u1) + FixedMul(FixedDiv(2*mass2, mm), u3);
		int vu1 = FixedMul(FixedDiv(mass2 - mass1, mm), u3) + FixedMul(FixedDiv(2*mass1, mm), u1);

		// set new velocities
		t2->momx = FixedMul(NewX , vu1) - FixedMul(NewY , u4);
		t2->momy = FixedMul(NewY , vu1) + FixedMul(NewX , u4);
		t1->momx = FixedMul(NewX , vu3) - FixedMul(NewY , u2);
		t1->momy = FixedMul(NewY , vu3) + FixedMul(NewX , u2);
				
		int notballvelocity = FixedHypot(t2->momx, t2->momy);
				
		if (notballvelocity < 10*mapobjectscale)
		{
			int momentumangle = R_PointToAngle2(0, 0, t2->momx, t2->momy);
			P_Thrust(t2, momentumangle,  10*mapobjectscale - notballvelocity);
		}
	}	
}

void K_GHZBall_BallBounce(mobj_t *t1, mobj_t *t2)			//SCS ADD
{
	t1->momx = FixedMul(t1->momx, 92*FRACUNIT/100);
	t1->momy = FixedMul(t1->momy, 92*FRACUNIT/100);
	t2->momx = FixedMul(t2->momx, 92*FRACUNIT/100);
	t2->momy = FixedMul(t2->momy, 92*FRACUNIT/100);
		
	int NewX = t1->x - t2->x;
	int NewY = t1->y - t2->y;
	int NewZ = FixedMul(NewX, NewX) + FixedMul(NewY, NewY);
			
	if (NewZ != 0)
	{
		int u1 = FixedDiv(FixedMul(t1->momx , NewX) + FixedMul(t1->momy , NewY) , NewZ);
		int u2 = FixedDiv(FixedMul(NewX , t1->momy) - FixedMul(NewY , t1->momx) , NewZ);  // Adjust self along tangent
		int u3 = FixedDiv(FixedMul(t2->momx , NewX) + FixedMul(t2->momy , NewY) , NewZ);
		int u4 = FixedDiv(FixedMul(NewX , t2->momy) - FixedMul(NewY , t2->momx) , NewZ); // Adjust inflictor along tangent

		// set new velocities
		t2->momx = FixedMul(NewX , u1) - FixedMul(NewY , u4);
		t2->momy = FixedMul(NewY , u1) + FixedMul(NewX , u4);
		t1->momx = FixedMul(NewX , u3) - FixedMul(NewY , u2);
		t1->momy = FixedMul(NewY , u3) + FixedMul(NewX , u2);
				
		int balltwovelocity = FixedHypot(t2->momx, t2->momy);
				
		if (balltwovelocity < 5*mapobjectscale)
		{
			int momentumangle = R_PointToAngle2(0, 0, t2->momx, t2->momy);
			P_Thrust(t2, momentumangle,  10*mapobjectscale - balltwovelocity);
		}
		
		int ballonevelocity = FixedHypot(t1->momx, t1->momy);
				
		if (ballonevelocity < 5*mapobjectscale)
		{
			int momentumangle2 = R_PointToAngle2(0, 0, t1->momx, t1->momy);
			P_Thrust(t1, momentumangle2,  10*mapobjectscale - ballonevelocity);
		}
	}	
}

void SpawnSolDeathEffect(mobj_t *hitobject, mobj_t *fireball)
{
	mobj_t *fireexplo;
			
	fireexplo = P_SpawnMobj(hitobject->x, hitobject->y, hitobject->z, MT_THOK);
	
	if (fireexplo)
	{
		fireexplo->color = fireball->color;
		//fireexplo->angle = an*i;
		//fireexplo->extravalue1 = ((180 + 30)*min(player->itemamount, 6));	// Used to know whether we should teleport by radius or something.
		fireexplo->scale = fireball->scale*2;
		//P_SetTarget(&mo->target, player->mo); //Don't follow the player
		P_SetMobjState(fireexplo, S_SOLFIRE_HIT);
	}
}

void SpawnIcedusTrapDeathEffect(mobj_t *crystaltrap, int scale)
{
	uint8_t i;
	angle_t flingangle;
	
	for (i = 0; i < 6; i++)
	{
		flingangle = crystaltrap->angle + ((P_RandomByte(PR_ITEM_RINGS) & 1) ? -ANGLE_90 : ANGLE_135) + ((P_RandomByte(PR_ITEM_RINGS) & 1) ? -ANGLE_45 : ANGLE_22h);
		P_FlingBurst(crystaltrap, flingangle, MT_ICEDUSSHARD, TICRATE/2, (3 * scale), 20, 4*FRACUNIT);
		S_StartSound(crystaltrap, sfx_gshae);
	}
}

dboolean IsVulnerableToIce(player_t *player)
{
	if (player->flashing 
	|| player->growshrinktimer > 0 
	|| player->invincibilitytimer 
	|| player->hyudorotimer)
		return false;
		
	return true;
}

dboolean K_IcedusSolfireCollide(mobj_t *t1, mobj_t *t2)			//SCS ADD
{
	if (t1->type == MT_ICEDUSCRYSTAL_TRAP && t1->target != NULL && t1->target == t2 && P_IsObjectOnGround(t1))
		goto PickUp;
	
	if (((t1->target == t2) || (!(t2->flags & (MF_ENEMY|MF_BOSS)) && (t1->target == t2->target))) && (t1->threshold > 0 || (t2->type != MT_PLAYER && t2->threshold > 0)))
		return true;

	if (t1->health <= 0 || t2->health <= 0)
		return true;

PickUp:
	if (K_TryPickMeUp(t1, t2, false))
		return true;


	if ((t1->type == MT_ICEDUSCRYSTAL || t1->type == MT_ICEDUSCRYSTAL_SHIELD || t1->type == MT_ICEDUSCRYSTAL_TRAP || t1->type == MT_ICEDUSCLOUD) && 					//ICEDUS
	(t2->player || t2->type == MT_MONITOR || t2->type == MT_BATTLEUFO || t2->type == MT_CDUFO))
	{
		if (t2->player)
		{
			if (t2->player->icecube.frozen)	// (we do a frozen check here to prevent frozen players from eating all the crystals at once from a shield)
				return false;
			else if (t1->type == MT_ICEDUSCLOUD)
			{
				if (t1->target == t2)
					return false;
				else if (t1->fuse < 199 && t2->player->curshield != KSHIELD_FLAME && IsVulnerableToIce(t2->player))	//only flame shield can block the cloud
					goto CloudFreeze;
				else
					return false;
				
			}			
			else if (t2->player->curshield != KSHIELD_NONE || !IsVulnerableToIce(t2->player)) 	//Yes, ALL shields block it, like in S3K
			{
				if (t1->type != MT_ICEDUSCLOUD)
				{
					P_KillMobj(t1, t2, t2, DMG_NORMAL);
					return true;
				}
			}
		}
		else// if (t2->type == MT_MONITOR)
		{
			P_DamageMobj(t2, t1, t1->target, 1, DMG_NORMAL);
			P_KillMobj(t1, t2, t2, DMG_NORMAL);
			P_SetMobjState(t1, S_NULL);		
		}
		
CloudFreeze:
			
		uint8_t IcedusAmps = K_PvPAmpReward(10, t1->target->player, t2->player);
		K_SpawnAmps(t1->target->player, IcedusAmps, t1);

		RR_PushPlayerInteractionToFeed(t1->target, t2, ATTACK_ICEDUS, IcedusAmps);
		
		K_TryHurtSoundExchange(t2, t1->target);
		
		mobj_t *wind = P_SpawnMobjFromMobj(t2, 0, 0, 0, MT_GGZICEDUST);
		
		if (wind != NULL)
		{
			wind->target = t1->target;
			wind->tracer = t2;
			P_TouchSpecialThing(wind, t2, false);
		}
		
		if (t1->type == MT_ICEDUSCRYSTAL_TRAP)
			SpawnIcedusTrapDeathEffect(t1, (FRACUNIT/2));

		S_StartSound(t2, sfx_s3k80);
		
		if (t1->type != MT_ICEDUSCLOUD)
			P_KillMobj(t1, t2, t2, DMG_NORMAL);
		
	}
	else if ((t1->type == MT_SOLFIRE || t1->type == MT_SOLFIRE_SHIELD || t1->type == MT_SOLFIRE_TRAP) && 																//SOL
	(t2->player || t2->type == MT_MONITOR || t2->type == MT_BATTLEUFO || t2->type == MT_CDUFO))
	{
		if (t2->player)
		{
			if (t2->player->curshield == KSHIELD_FLAME)	//This one, tho, you'll need a Flame Shield
			{
				P_KillMobj(t1, t2, t2, DMG_NORMAL);
				return false;
			}
		}
		
		if ((t1->target && t1->target != t2) || !t1->target)		//The way this is set up means it cannot be picked up by the player that threw it if PickMeUp is disabled. This is normal, not a bug!
		//if (!K_TryPickMeUp(t1, t2, false) && t1->type != MT_SOLFIRE_TRAP)
		{
			SpawnSolDeathEffect(t2, t1);		
				
			P_DamageMobj(t2, t1, t1->target, 1, DMG_EXPLODE);
			P_KillMobj(t1, t2, t2, DMG_NORMAL);
			P_SetMobjState(t1, S_NULL);
			S_StartSound(t2, sfx_s3k70);
			S_StartSound(t2, sfx_mbs57);
		}
	}
	else if (((t1->type == MT_ICEDUSCRYSTAL || t1->type == MT_ICEDUSCRYSTAL_SHIELD || t1->type == MT_ICEDUSCRYSTAL_TRAP) && (t2->type == MT_SOLFIRE || t2->type == MT_SOLFIRE_SHIELD || t2->type == MT_SOLFIRE_TRAP)) ||	//Gross...
	((t1->type == MT_SOLFIRE || t1->type == MT_SOLFIRE_SHIELD || t1->type == MT_SOLFIRE_TRAP) && (t2->type == MT_ICEDUSCRYSTAL || t2->type == MT_ICEDUSCRYSTAL_SHIELD || t2->type == MT_ICEDUSCRYSTAL_TRAP)))
	{
		if (t1->type == MT_SOLFIRE || t1->type == MT_SOLFIRE_SHIELD || t1->type == MT_SOLFIRE_TRAP)	//More grossness...
			SpawnSolDeathEffect(t2, t1);
		else
			SpawnSolDeathEffect(t1, t2);
		
		if (t1->type == MT_ICEDUSCRYSTAL_TRAP)	//Yuck...
			SpawnIcedusTrapDeathEffect(t1, (FRACUNIT/2));
		else
			SpawnIcedusTrapDeathEffect(t2, (FRACUNIT/2));
		
		P_KillMobj(t1, t2, t2, DMG_NORMAL);
		P_KillMobj(t2, t1, t1, DMG_NORMAL);
	}

	return true;
}

dboolean K_SlicerClawCollide(mobj_t *t1, mobj_t *t2)			//SCS ADD
{
	if (((t1->target == t2) || (!(t2->flags & (MF_ENEMY|MF_BOSS)) && (t1->target == t2->target))) && (t1->threshold > 0 || (t2->type != MT_PLAYER && t2->threshold > 0)))
		return true;

	if (t1->health <= 0 || t2->health <= 0)
		return true;
		
	//CONS_Printf("Collided!\n");

	if (K_TryPickMeUp(t1, t2, false))
		return true;
	
	if (t1->extravalue1 > 0)	//timer to prevent stunlocks
		return true;

	if (t2->player || t2->type == MT_MONITOR || t2->type == MT_BATTLEUFO || t2->type == MT_CDUFO)
	{
		P_DamageMobj(t2, t1, t1->target, 1, DMG_NORMAL);
		t1->extravalue1 = 10;	//reset damage timer
	}

	return true;
}

void DoPlayerPositionSwap(mobj_t *t1, mobj_t *t2, dboolean directhit)	//SCS ADD
{
	if (t2->player)
	{
		mobj_t mockplayer2;
								
		if ((t1->target || t1->player) && !t2->player->exiting && !t2->player->spectator && t2->player->mo->health > 0 && (t2->player->mo != t1->target || t2->player != t1->player))
		{
			fixed_t x_1, y_1, z_1, momx_1, momy_1, momz_1, x_2, y_2, z_2;
			angle_t angle_1;
			mobj_t *bullshit;
			uint8_t transfer, swapperhealth, emeraldnum, scorenum, spherenum, bumpernum = 0;
			
			if (!t1->player)	//hit with the throwable sticker or hologram
			{
				if (directhit)
				{
					mockplayer2 = *t1->target;
					swapperhealth = mockplayer2.health;
					emeraldnum = mockplayer2.player->emeralds;
					scorenum = mockplayer2.player->roundscore;
					spherenum = mockplayer2.player->spheres;
					bumpernum = K_Bumpers(mockplayer2.player);
				}
				bullshit = P_SpawnMobj(t1->target->x, t1->target->y, t1->target->z, MT_XEMBEAM);
			}
			else				//broke a swapified monitor
			{
				mockplayer2 = *t1;
				bullshit = P_SpawnMobj(t1->x, t1->y, t1->z, MT_XEMBEAM);
			}
			
			if (bullshit)
			{
				P_SpawnMobj(t2->x, t2->y, t2->z, MT_XEMBEAM);
										
				x_1 = t2->x;
				y_1 = t2->y;
				z_1 = t2->z;
				momx_1 = t2->momx;
				momy_1 = t2->momy;
				momz_1 = t2->momz;
				angle_1 = t2->angle;
				
				x_2 = bullshit->x;
				y_2 = bullshit->y;
				z_2 = bullshit->z;
			
				if (directhit)
				{
					if (t2->player->emeralds > mockplayer2.player->emeralds)				//gimme those emeralds first!
					{
						K_AddMessageForPlayer(mockplayer2.player, va("Swapped Chaos Emeralds!"), true, false);
						K_AddMessageForPlayer(t2->player, va("Swapped Chaos Emeralds!"), true, false);
						mockplayer2.player->emeralds = t2->player->emeralds;
						transfer = 1;
					}
					else if (t2->player->roundscore > mockplayer2.player->roundscore)		//if you've got more emeralds, then gimme that score
					{
						K_AddMessageForPlayer(mockplayer2.player, va("Swapped Score!"), true, false);
						K_AddMessageForPlayer(t2->player, va("Swapped Score!"), true, false);
						mockplayer2.player->roundscore = t2->player->roundscore;
						transfer = 2;
					}
					else if (K_Bumpers(t2->player) > K_Bumpers(mockplayer2.player))				//Winning in both score and emeralds? What about bumers?
					{
						K_AddMessageForPlayer(mockplayer2.player, va("Swapped Bumpers!"), true, false);
						K_AddMessageForPlayer(t2->player, va("Swapped Bumpers!"), true, false);
						K_TakeBumpersFromPlayer(mockplayer2.player, t2->player, (K_Bumpers(t2->player) - bumpernum));
						t2->health -= (K_Bumpers(t2->player) - bumpernum);
						transfer = 3;
					}
					else if (t2->player->spheres > mockplayer2.player->spheres)				//Alright, you're pretty well-off. What about the sphere meter...?
					{
						K_AddMessageForPlayer(mockplayer2.player, va("Swapped Sphere Meter!"), true, false);
						K_AddMessageForPlayer(t2->player, va("Swapped Sphere Meter!"), true, false);
						mockplayer2.player->spheres = t2->player->spheres;
						transfer = 4;
					}

					switch (transfer)
					{
						case 1:
							t2->player->emeralds = emeraldnum;
						break;
						
						case 2:
							t2->player->roundscore = scorenum;
						break;
						
						case 3:
							; //nothing, since the bumper transfer already happened
						break;
						
						case 4:
							t2->player->spheres = spherenum;
						break;
						
						default:
							;//do nothing
						break;
					}
				}

				t2->x = x_2;
				t2->y = y_2;
				t2->z = z_2;	
				t2->momx = mockplayer2.momx;
				t2->momy = mockplayer2.momy;
				t2->momz = mockplayer2.momz;
				P_ForceLocalAngle(t2->player, mockplayer2.angle);
				t2->angle = mockplayer2.angle;
				t2->player->hyudorotimer += 70;	
			}

			if (!t1->player)
			{	
				t1->target->x = x_1;
				t1->target->y = y_1;
				t1->target->z = z_1;
				t1->target->momx = momx_1;
				t1->target->momy = momy_1;
				t1->target->momz = momz_1;
				P_ForceLocalAngle(t1->target->player, angle_1);
				t1->target->angle = angle_1;
				t1->target->player->hyudorotimer += 70;
				S_StartSound(t1->target, sfx_s26c);
				
				if (t1->tracer && t1->tracer->type == MT_SWAPSTICKERFLOOR)
					P_RemoveMobj(t1->tracer);
				
				P_RemoveMobj(t1);				
			}
			else
			{
				t1->x = x_1;
				t1->y = y_1;
				t1->z = z_1;
				t1->momx = momx_1;
				t1->momy = momy_1;
				t1->momz = momz_1;
				P_ForceLocalAngle(t1->player, angle_1);
				t1->angle = angle_1;
				t1->player->hyudorotimer += 70;
				S_StartSound(t1, sfx_s26c);
			}
			
			S_StartSound(t2, sfx_s26c);
		}				
	}	
}

dboolean K_PlayerSwapCollide(mobj_t *t1, mobj_t *t2)			//SCS ADD
{
	if (P_MobjWasRemoved(t1) || P_MobjWasRemoved(t2))
		return false;
	
	if (!t2->player && t1->type == MT_SWAPHOLOGRAM)	//Holograms only collide with players
		return false;
	else if (!t2->player && t2->type != MT_MONITOR)	//Stickers only collide with players and battle monitors
		return false;
		
	if (((t1->target == t2) || (!(t2->flags & (MF_ENEMY|MF_BOSS)) && (t1->target == t2->target))) && (t1->threshold > 0 || (t2->type != MT_PLAYER && t2->threshold > 0)))
		return true;
	
	if (t1->health <= 0 || t2->health <= 0)
		return true;
	
	//CONS_Printf("Collided!\n");

	//if (K_TryPickMeUp(t1, t2, false))
		//return true;

	if (t2->type != MT_MONITOR)
		DoPlayerPositionSwap(t1, t2, t1->type == MT_SWAPSTICKER ? true : false);
	else
	{
		t2->tracer = t1->target;			//Assign the player to the monitor, which swapifies the graphics and allows it to do the teleport when broken.
		t1->fuse *= 2;						//Lengthen the lifetime of the monitor, so it has more chances to actually do something instead of just fading away a few seconds later...
		P_RemoveMobj(t1);
		S_StartSound(t2, sfx_kc44);
		S_StartSound(t2, sfx_swd8);
		//CONS_Printf("We swapified the monitor!\n");
	}

	return true;
}

dboolean K_PickpocketCollide(mobj_t *t1, mobj_t *t2)			//SCS ADD
{
	if (((t1->target == t2) || (!(t2->flags & (MF_ENEMY|MF_BOSS)) && (t1->target == t2->target))) && (t1->threshold > 0 || (t2->type != MT_PLAYER && t2->threshold > 0)))
		return true;

	if (t1->health <= 0 || t2->health <= 0)
		return true;
	
	if (t1->state == &states[S_PPOCKET_STUNNED] || t1->state == &states[S_PPOCKET_VANISH]) //If we're already stunned or disappearing, don't process any more hits
		return false;
		
	if (t1->extravalue1 != 0)		//If we're not patroling, we're rushing back to our owner - don't collide with anything
		return false;
		
	//CONS_Printf("Collided!\n");	


	if (t2->type == MT_BANANA || t2->type == MT_BANANA_SHIELD 
		|| t2->type == MT_ORBINAUT || t2->type == MT_ORBINAUT_SHIELD
		|| t2->type == MT_JAWZ || t2->type == MT_JAWZ_SHIELD
		|| t2->type == MT_BALLHOG || t2->type == MT_GACHABOM
		|| t2->type == MT_AFTERBURNER_JAWZ || t2->type == MT_GHZBALL
		|| t2->type == MT_GARDENTOP || t2->type == MT_SLICERCLAW
		|| t2->type == MT_GHZBALLMINI || t2->type == MT_GHZBALLMINI_SHIELD)
	{
		if (t2->eflags & MFE_VERTICALFLIP)
			t2->z -= t2->height;
		else
			t2->z += t2->height;
		
		//CONS_Printf("We should get stunned.\n");	

		P_SpawnMobj(t2->x/2 + t1->x/2, t2->y/2 + t1->y/2, t2->z/2 + t1->z/2, MT_ITEMCLASH);
		
		if (t1->state != &states[S_PPOCKET_STUNNED] && t1->state != &states[S_PPOCKET_VANISH])
		{
			t1->flags |= MF_NOCLIP;						//become intangible after getting hit
			P_SetMobjState(t1, S_PPOCKET_STUNNED);
				
			t1->cusval = 10;				//how long we stay stunned in place before fleeing/disappearing
			t1->momx = 0;
			t1->momy = 0;
			t1->momz = 0;
			
			if (t1->type == MT_PPOCKETHYUDORO)
				t1->cusval *= 8;
			else
			{
				if (t1->target != NULL)
				{
					t1->target->extravalue2--;
					
					if (t1->target->extravalue2 < 0)
						t1->target->extravalue2 = 0;
					
					t1->target = NULL;
				}
			}
			
			t1->destscale = t1->scale*3;
			
			//CONS_Printf("Setting stun state...\n");	
		}

		t1->reactiontime = t2->hitlag;
	}
	else if (t2->type == MT_SSMINE_SHIELD || t2->type == MT_SSMINE || t2->type == MT_LANDMINE || t2->type == MT_PRESSUREMINE)
	{
		//Do nothing lol
	}
	else if (t2->type == MT_SOLFIRE || t2->type == MT_SOLFIRE_SHIELD || t2->type == MT_ICEDUSCRYSTAL || t2->type == MT_ICEDUSCRYSTAL_SHIELD)
	{
		//Also do nothing lol
	}
	else if (t2->flags & MF_SHOOTABLE)
	{
		t1->reactiontime = t2->hitlag;
	}

	return true;
}

dboolean K_GHZBallCollide(mobj_t *t1, mobj_t *t2)			//SCS ADD
{
	if (((t1->target == t2) || (!(t2->flags & (MF_ENEMY|MF_BOSS)) && (t1->target == t2->target))) && (t1->threshold > 0 || (t2->type != MT_PLAYER && t2->threshold > 0)))
		return true;

	if (t1->health <= 0 || t2->health <= 0)
		return true;

	if (t2->player)
	{
		int ballvelocity = FixedHypot(t1->momx, t1->momy);
		//int frontanglerange = ANG1*82;
		int minsquishspeed = 5;
		bool balltooslow = (ballvelocity < minsquishspeed * mapobjectscale);
		//bool behindtheball = (abs(t1->angle - R_PointToAngle2(t1->x, t1->y, t2->x, t2->y)) > frontanglerange);
		const int32_t oldhitlag = t2->hitlag;
		
		//if (behindtheball || balltooslow)
		if (balltooslow)
			return false;
		
		K_GHZBall_BounceWithOther(t1, t2);

		if (t2->player->flashing)
			return true;

		if (t2->player->flamedash && t2->player->itemtype == KITEM_FLAMESHIELD)
		{
			// Melt item
			S_StartSound(t2, sfx_mbv92);
			K_SetHitLagForObjects(t2, t1, t1->target, 3, false);
		}
		else if (t2->player->invincibilitytimer || t2->player->overshield || (t2->player->growshrinktimer > 0 && K_IsBigger(t2, t1)))
		{
			P_DamageMobj(t1, t2, t2, 50, DMG_NORMAL);
		}
		else
		{
			// Player Damage
			if (FixedHypot(t1->momx, t1->momy) > 5*mapobjectscale)
			{
				if (R_PointToDist2(0, 0, t1->momx, t1->momy) > FRACUNIT*2)
				{
					if (!t2->player->squishedtimer && ((t2->player->growshrinktimer < 0 && K_IsBigger(t1, t2))) && t2->player->curshield != KSHIELD_TOP)// || (K_IsBigger(t1, t2) && t1->scale >= 2)))		//squish smaller/tiny players
					{
						t2->player->squishedtimer = 80;
						RR_PushPlayerInteractionToFeed(t1->target, t2, ATTACK_PANCAKE, 0);				//SCS ADD
					}
					
					if (P_DamageMobj(t2, t1, t1->target, 1, DMG_TUMBLE))
					{
						S_StartSound(t1, sfx_s3k49);
						mobj_t *bonk = P_SpawnMobj(t1->x/2 + t2->x/2, t1->y/2 + t2->y/2, t1->z/2 + t2->z/2, MT_BUMP);
						K_FlipFromObject(bonk, t1);
						bonk->scale = t1->scale;
						t2->momz += (5*abs(t2->player->rings))/t2->scale;
					}
				}
				else
				{
					if (P_DamageMobj(t1, t2, t2, 2, DMG_NORMAL))
					{
						mobj_t *bonk = P_SpawnMobj(t1->x/2 + t2->x/2, t1->y/2 + t2->y/2, t1->z/2 + t2->z/2, MT_BUMP);
						K_FlipFromObject(bonk, t1);
						bonk->scale = t1->scale;
						t2->momz += (5*abs(t2->player->rings))/t2->scale;
					}
					P_DamageMobj(t2, t1, t1->target, 1, DMG_STUMBLE);
				}
			}
		}

		t1->reactiontime = (t2->hitlag - oldhitlag);
		//P_DamageMobj(t2, t1, t1, 1, DMG_NORMAL);
	}
	else if (t2->type == MT_BANANA || t2->type == MT_BANANA_SHIELD 
		|| t2->type == MT_ORBINAUT || t2->type == MT_ORBINAUT_SHIELD
		|| t2->type == MT_JAWZ || t2->type == MT_JAWZ_SHIELD
		|| t2->type == MT_BALLHOG || t2->type == MT_GACHABOM
		|| t2->type == MT_AFTERBURNER_JAWZ || t2->type == MT_SLICERCLAW
		|| t2->type == MT_GHZBALLMINI || t2->type == MT_GHZBALLMINI_SHIELD)
	{
		if (t2->type == MT_BANANA || t2->type == MT_BANANA_SHIELD) //Speeds it up?
		{
			if (P_IsObjectOnGround(t2))
			{
				t1->momx *= 2;
				t1->momy *= 2;
				
				P_KillMobj(t2, t1, t1, DMG_NORMAL);
				if (P_MobjWasRemoved(t2))
				{
					t2 = NULL; // handles the arguments to P_KillMobj
				}
			}
			else
			{
				P_KillMobj(t2, t1, t1, DMG_NORMAL); //Bananas don't survive even touching this thing
			}
			return true;
		}
		// Other Item Damage
		//angle_t bounceangle = K_GetCollideAngle(t1, t2);

		if (t2->eflags & MFE_VERTICALFLIP)
			t2->z -= t2->height;
		else
			t2->z += t2->height;

		P_SpawnMobj(t2->x/2 + t1->x/2, t2->y/2 + t1->y/2, t2->z/2 + t1->z/2, MT_ITEMCLASH);

		S_StartSound(t2, t2->info->deathsound);
		P_KillMobj(t2, t1, t1, DMG_NORMAL);

		if (P_MobjWasRemoved(t2))
		{
			t2 = NULL; // handles the arguments to P_KillMobj
		}
		else
		{
			t1->reactiontime = t2->hitlag;
		}
	}
	else if (t2->type == MT_SOLFIRE || t2->type == MT_ICEDUSCRYSTAL || t2->type == MT_ICEDUSCRYSTAL_TRAP)
	{
		P_KillMobj(t2, t1, t1, DMG_NORMAL);	//Instantly destroyed lol
	}
	else if (t2->type == MT_SOLFIRE_SHIELD || t2->type == MT_ICEDUSCRYSTAL_SHIELD)
	{
		P_RemoveMobj(t2);
	}
	else if (t2->type == MT_GHZBALL)
	{
		K_GHZBall_BallBounce(t1, t2);
		
		S_StartSound(t1, sfx_s3k49);
		mobj_t *bonk = P_SpawnMobj(t1->x/2 + t2->x/2, t1->y/2 + t2->y/2, t1->z/2 + t2->z/2, MT_BUMP);
		K_FlipFromObject(bonk, t1);
		bonk->scale = t1->scale;

		//P_DamageMobj(t2, t1, t1->target, 1, DMG_NORMAL);
		//P_DamageMobj(t1, t2, t2->target, 1, DMG_NORMAL);
	}
	else if (t2->type == MT_GARDENTOP)
	{
		P_SpawnMobj(t2->x/2 + t1->x/2, t2->y/2 + t1->y/2, t2->z/2 + t1->z/2, MT_ITEMCLASH);
		
		//Obj_WreckingBallDeath(t1);
		P_DamageMobj(t1, t2, t2, 50, DMG_NORMAL);
		P_KillMobj(t2, t1, t1, DMG_NORMAL);
	}
	else if (t2->type == MT_SSMINE_SHIELD || t2->type == MT_SSMINE || t2->type == MT_LANDMINE || t2->type == MT_PRESSUREMINE)
	{
		//P_KillMobj(t1, t2, t2, DMG_NORMAL);
		P_DamageMobj(t1, t2, t2, 50, DMG_NORMAL);
		// Bomb death
		P_KillMobj(t2, t1, t1, DMG_NORMAL);
	}
	else if (t2->flags & MF_SHOOTABLE && t2->type != MT_MINIHYUDORO && t2->type != MT_PPOCKETHYUDORO)
	{
		// Shootable damage
		P_DamageMobj(t2, t1, t1->target, 1, DMG_NORMAL);

		if (P_MobjWasRemoved(t2))
			t2 = NULL; // handles the arguments to P_KillMobj
		else
			t1->reactiontime = t2->hitlag;
		
	}

	return true;
}

dboolean K_RingGunBlastMaxCollide(mobj_t *t1, mobj_t *t2)			//SCS ADD
{
	if (((t1->target == t2) || (!(t2->flags & (MF_ENEMY|MF_BOSS)) && (t1->target == t2->target))) && (t1->threshold > 0 || (t2->type != MT_PLAYER && t2->threshold > 0)))
		return true;

	if (t1->health <= 0 || t2->health <= 0)
		return true;

	if (t2->player && t2->player->mo != t1->target && t2->player->hyudorotimer <= 0)
	{
		P_DamageMobj(t2, t1, t1->target, 1, DMG_NORMAL);
		t2->player->hyudorotimer = hyudorotime/8;
		mobj_t *bullet = P_SpawnMobj(t1->x, t1->y, t1->z, MT_RINGGUNBLASTMAX);
												
		if (bullet)
		{
			P_SetTarget(&bullet->target, t1->target);
			bullet->color = SKINCOLOR_GOLD;
			bullet->destscale = t1->destscale;
			bullet->momx = t1->momx;
			bullet->momy = t1->momy;
			bullet->momz = t1->momz;
		}
		
		P_RemoveMobj(t1);
	}

	return true;
}

dboolean K_MegaChopperCollide(mobj_t *t1, mobj_t *t2)			//SCS ADD
{
	if (((t1->target == t2) || (!(t2->flags & (MF_ENEMY|MF_BOSS)) && (t1->target == t2->target))) && (t1->threshold > 0 || (t2->type != MT_PLAYER && t2->threshold > 0)))
		return true;

	if (t1->health <= 0 || t2->health <= 0)
		return true;

	if (t2->player && t2->player->mo != t1->target)
	{
		//S_StartSound(t1, sfx_s3k49);
		
		if (t2->player->invincibilitytimer || t2->player->growshrinktimer > 0)
		{
			K_DoInstashield(t2->player);
			return false;		
		}
		
		if (t2->player->flashing)
			return true;

		if (t2->player->flamedash && t2->player->itemtype == KITEM_FLAMESHIELD)
		{
			// Melt item
			S_StartSound(t2, sfx_mbv92);
			K_SetHitLagForObjects(t2, t1->target, t1->target, 3, false);
		}
		else if (!t2->player->overshield)
		{
			// Player Damage
			//if (FixedHypot(t1->momx, t1->momy) > 5*mapobjectscale)
			//{
				if (P_DamageMobj(t2, t1, t1->target, 1, DMG_NORMAL))
				{
					mobj_t *bonk = P_SpawnMobj(t1->x/2 + t2->x/2, t1->y/2 + t2->y/2, t1->z/2 + t2->z/2, MT_BUMP);
					K_FlipFromObject(bonk, t1);
					bonk->scale = t1->scale;
				}					
			//}
		}
		else if (t2->player->overshield)
		{
			K_DoInstashield(t2->player);
			return false;
		}

		//t1->reactiontime = (t2->hitlag - oldhitlag);
		//P_DamageMobj(t2, t1, t1, 1, DMG_NORMAL);
		
		t2->player->rings = (t2->player->rings - 10);
		
		if (t2->player->rings < -1*t2->player->ringlimit)
		{
			t2->player->invincibilitytimer = 0;
			t2->player->rings = -1*t2->player->ringlimit;
			t2->player->masteremeraldinvincibility = false;
			t2->player->usedmasteremeraldduringringboxaward = false;
			P_KillMobj(t2->player->mo, NULL, NULL, DMG_NORMAL);					
		}
		
		if (t1->target && t1->target->player)
		{
			K_AwardPlayerRings(t1->target->player, 10, true);
			
			if (t1->target->player->megachopper != NULL)
			{
				t1->target->player->megachoppertimer += 10;
				
				if (t1->target->player->megachoppertimer > (itemtime*2))
					t1->target->player->megachoppertimer = (itemtime*2);
			}
		}
	}
	else
	{
		return true;
	}

	return true;
}

dboolean K_DropTargetCollide(mobj_t *t1, mobj_t *t2)
{
	mobj_t *draggeddroptarget = (t1->type == MT_DROPTARGET_SHIELD) ? t1->target : NULL;
	uint8_t strength;

	if (((t1->target == t2) || (t1->target == t2->target)) && ((t1->threshold > 0 && t2->type == MT_PLAYER) || (t2->type != MT_PLAYER && t2->threshold > 0)))
		return true;

	if (t1->health <= 0 || t2->health <= 0)
		return true;

	if (t2->player && (t2->player->hyudorotimer || t2->player->justbumped))
		return true;

	if (K_TryPickMeUp(t1, t2, false))
		return true;

	if (draggeddroptarget && P_MobjWasRemoved(draggeddroptarget))
		draggeddroptarget = NULL; // Beware order-of-execution on crushers, I guess?!

	if (t1->health > 3) // forward thrown
	{
		strength = 0;
	}
	else if (t1->reactiontime == 0 || draggeddroptarget)
	{
		strength = 80;
	}
	else
	{
		strength = 140;
	}

	// Intensify bumps if already spinning...
	P_Thrust(t1, R_PointToAngle2(t1->x, t1->y, t2->x, t2->y), strength * t1->scale);

	if (draggeddroptarget)
	{
		// "Pass through" the shock of the impact, part 1.
		t1->momx = t1->target->momx;
		t1->momy = t1->target->momy;
		t1->momz = t1->target->momz;
	}

	fixed_t bumppower = FRACUNIT;
	if (t2->player)
	{
		fixed_t speeddampen = FixedDiv(t2->player->speed, 2*K_GetKartSpeed(t2->player, false, false));
		bumppower = Easing_InQuad(
			std::min(speeddampen, FRACUNIT),
			FRACUNIT,
			3*FRACUNIT/4
		);
		if (t2->player->tripwireLeniency || t2->player->tripwirePass != TRIPWIRE_NONE)
			bumppower = FRACUNIT/2;
	}

	if (t2->type == MT_INSTAWHIP)
		bumppower = 0;

	{
		angle_t t2angle = R_PointToAngle2(t2->momx, t2->momy, 0, 0);
		angle_t t2deflect;
		fixed_t t1speed, t2speed;

		if (t2->type == MT_INSTAWHIP && t2->target && !P_MobjWasRemoved(t2->target))
		{
			t2angle = R_PointToAngle2(t2->target->momx, t2->target->momy, 0, 0);
			t2speed = FixedHypot(t2->target->momx, t2->target->momy);
			P_InstaThrust(t1, ANGLE_180 + R_PointToAngle2(t1->x, t1->y, t2->x, t2->y), 100*t2->target->scale + t2speed);
		}
		else
		{
			K_KartBouncing(t1, t2);
			t2speed = FixedHypot(t2->momx, t2->momy);
		}

		t1speed = FixedHypot(t1->momx, t1->momy);

		t2deflect = t2angle - R_PointToAngle2(0, 0, t2->momx, t2->momy);
		if (t2deflect > ANGLE_180)
			t2deflect = InvAngle(t2deflect);
		if (t2deflect < ANG10)
			P_InstaThrust(t2, t2angle, FixedMul(t2speed, bumppower));

		t1->angle = t1->old_angle = R_PointToAngle2(0, 0, t1->momx, t1->momy);

		t1->reactiontime = (7 * (t1speed + t2speed)) / (4 * t1->scale);
		if (t1->reactiontime < 10)
			t1->reactiontime = 10;
		t1->threshold = 10;
	}

	t1->renderflags &= ~RF_FULLDARK; // brightest on the bump

	if (draggeddroptarget)
	{
		// "Pass through" the shock of the impact, part 2.
		draggeddroptarget->momx = t1->momx;
		draggeddroptarget->momy = t1->momy;
		draggeddroptarget->momz = t1->momz;

		// Have the drop target travel between them.
		t1->momx = (t1->momx + t2->momx)/2;
		t1->momy = (t1->momy + t2->momy)/2;
		t1->momz = (t1->momz + t2->momz)/2;

		K_AddHitLag(t1->target, 6, false);
	}

	K_AddHitLag(t1, 6, true);
	K_AddHitLag(t2, 6, false);

	if (t2->type == MT_INSTAWHIP && t2->target && !P_MobjWasRemoved(t2->target))
		K_AddHitLag(t2->target, 6, false);

	{
		mobj_t *ghost = P_SpawnGhostMobj(t1);
		uint8_t i;

		P_SetScale(ghost, 3*ghost->destscale/2);
		ghost->destscale = 15*ghost->destscale/2;
		ghost->fuse = 10;
		ghost->scalespeed = (ghost->destscale - ghost->scale)/ghost->fuse;

		for (i = 0; i < 2; i++)
		{
			mobj_t *blast = P_SpawnMobjFromMobj(t1, 0, 0, FixedDiv(t1->height, t1->scale), MT_BATTLEBUMPER_BLAST);
			P_SetScale(blast, 5*blast->scale/2);

			blast->angle = R_PointToAngle2(0, 0, t1->momx, t1->momy) + ANGLE_45;
			if (i & 1)
			{
				blast->angle += ANGLE_90;
			}

			blast->destscale *= 10;
		}
	}

	t1->flags |= MF_SHOOTABLE;

	// Radio:
	// The P_DamageMobj call below changes the owner of the droptarget
	// so keep track of the original one
	mobj_t* radio_originaltarget = (t1->target) ? t1->target : NULL;			//SCS - RADIO START
	playerattacks_t hudfeed_attacktype = ATTACK_DROPTARGET;

	// Set the attack type depending on the drop target's health
	// This will recolor the graphic in the feed to the appropriate colour
	switch (t1->health)
	{
		case 2:
			hudfeed_attacktype = ATTACK_DROPTARGET_MEDIUM_HEALTH;
			break;

		case 1:
			hudfeed_attacktype = ATTACK_DROPTARGET_LOW_HEALTH;
			break;
	}																			//SCS - RADIO END

	// The following sets t1->target to t2, so draggeddroptarget keeps it persisting...
	P_DamageMobj(t1, t2, (t2->target ? t2->target : t2), 1, DMG_NORMAL);

	switch (t1->health)
	{
		case 3:
			t1->color = SKINCOLOR_LIME;
			break;

		case 2:
			t1->color = SKINCOLOR_GOLD;
			break;

		case 1:
			t1->color = SKINCOLOR_CRIMSON;
			break;
	}
	
	// Radio: .. and THEN we add it to the feed															//SCS - RADIO
	// Just use the newtarget, keeping this here in case I want to revert
	// if (radio_originaltarget) {
		// RR_PushPlayerInteractionToFeed(radio_originaltarget, t2, hudfeed_attacktype);
	// }

	t1->flags &= ~MF_SHOOTABLE;

	t1->spritexscale = 3*FRACUNIT;
	t1->spriteyscale = 3*FRACUNIT/2;

	if (!t2->player)
	{
		t2->angle += ANGLE_180;
		if (t2->type == MT_JAWZ || t2->type == MT_AFTERBURNER_JAWZ)				//SCS EDIT
			P_SetTarget(&t2->tracer, t2->target); // Back to the source!
			
		// Reflected item becomes owned by the DT owner, so it becomes dangerous to the thrower
		if (t1->target && !P_MobjWasRemoved(t1->target))
			P_SetTarget(&t2->target, t1->target);
			
		t2->threshold = 10;
	}

	if (t1->reactiontime > 1000) {
		S_StartSound(t2, sfx_kdtrg3);
	} else if (t1->reactiontime > 500) {
		S_StartSound(t2, sfx_kdtrg2);
	} else {
		S_StartSound(t2, sfx_kdtrg1);
	}

	if (t1->tracer && t1->tracer->player && t2->player && t2->player != t1->tracer->player)
	{
		//K_SpawnAmps(t1->tracer->player, K_PvPAmpReward(20, t1->tracer->player, t2->player), t1);
		uint8_t dropTargetAmps = K_PvPAmpReward(20, t1->tracer->player, t2->player);					//SCS - RADIO START
		K_SpawnAmps(t1->tracer->player, dropTargetAmps, t1);

		// Radio
		RR_PushPlayerInteractionToFeed(t1->tracer, t2, hudfeed_attacktype, dropTargetAmps);			//SCS - RADIO END
	}

	if (draggeddroptarget && !P_MobjWasRemoved(draggeddroptarget) && draggeddroptarget->player)
	{
		// The following removes t1, be warned
		// (its newly assigned properties are moved across)
		K_DropHnextList(draggeddroptarget->player);
		// Do NOT modify or reference t1 after this line
		// I mean it! Do not even absentmindedly try it
	}

	return true;
}

static mobj_t *IceSource;												//SCS ADD START
static fixed_t IceDist;

static inline BlockItReturn_t PIT_IcedusBlastAttack(mobj_t *thing)
{
	if (IceSource == NULL || P_MobjWasRemoved(IceSource))
	{
		// Invalid?
		return BMIT_ABORT;
	}

	if (thing == NULL || P_MobjWasRemoved(thing))
	{
		// Invalid?
		return BMIT_ABORT;
	}

	if (thing == IceSource)
	{
		// Don't explode yourself!!
		return BMIT_CONTINUE;
	}

	if (thing->health <= 0)
	{
		// Dead
		return BMIT_CONTINUE;
	}

	if (thing->type != MT_SPB)
	{
		if (!(thing->flags & MF_SHOOTABLE) || (thing->flags & MF_SCENERY))
		{
			// Not shootable
			return BMIT_CONTINUE;
		}
	}

	if (thing->player && thing->player->spectator)
	{
		// Spectator
		return BMIT_CONTINUE;
	}

	if (P_AproxDistance(thing->x - IceSource->x, thing->y - IceSource->y) > IceDist + thing->radius)
	{
		// Too far away
		return BMIT_CONTINUE;
	}

	// see if it went over / under
	if (IceSource->z - IceDist > thing->z + thing->height)
		return BMIT_CONTINUE; // overhead
	if (IceSource->z + IceSource->height + IceDist < thing->z)
		return BMIT_CONTINUE; // underneath

#if 0
	if (P_CheckSight(IceSource, thing) == false)
	{
		// Not in sight
		return BMIT_CONTINUE;
	}
#endif
	if (thing->player)
	{
		if (thing->player->curshield == KSHIELD_FLAME
		|| thing->player->icecube.frozen 
		|| thing->player->flashing 
		|| thing->player->growshrinktimer > 0 
		|| thing->player->invincibilitytimer 
		|| thing->player->hyudorotimer)
			return BMIT_CONTINUE;
			
		//P_DamageMobj(thing, IceSource, IceSource, 1, DMG_EXPLODE|DMG_CANTHURTSELF|DMG_WOMBO);
		mobj_t *wind = P_SpawnMobjFromMobj(thing, 0, 0, 0, MT_GGZICEDUST);
			
		if (wind != NULL)
		{
			wind->target = IceSource;
			wind->tracer = thing;
		}
		
		if (IceSource->player)
		{
			uint8_t IcedusAmps = K_PvPAmpReward(10, IceSource->player, thing->player);
			K_SpawnAmps(IceSource->player, IcedusAmps, IceSource);
			
			RR_PushPlayerInteractionToFeed(IceSource, thing, ATTACK_ICEDUS, 5);
		}
	}

	return BMIT_CONTINUE;
}

void K_IcedusBlastAttack(mobj_t *actor, fixed_t size)
{
	int32_t bx, by, xl, xh, yl, yh;

	IceDist = FixedMul(size, actor->scale);
	IceSource = actor;

	// Use blockmap to check for nearby shootables
	yh = (unsigned)(actor->y + IceDist - bmaporgy)>>MAPBLOCKSHIFT;
	yl = (unsigned)(actor->y - IceDist - bmaporgy)>>MAPBLOCKSHIFT;
	xh = (unsigned)(actor->x + IceDist - bmaporgx)>>MAPBLOCKSHIFT;
	xl = (unsigned)(actor->x - IceDist - bmaporgx)>>MAPBLOCKSHIFT;

	BMBOUNDFIX (xl, xh, yl, yh);

	for (by = yl; by <= yh; by++)
		for (bx = xl; bx <= xh; bx++)
			P_BlockThingsIterator(bx, by, PIT_IcedusBlastAttack);
}

static mobj_t *BlastSource;
static fixed_t BlastDist;

static inline BlockItReturn_t PIT_ArmageddonShieldAttack(mobj_t *thing)
{
	if (BlastSource == NULL || P_MobjWasRemoved(BlastSource))
	{
		// Invalid?
		return BMIT_ABORT;
	}

	if (thing == NULL || P_MobjWasRemoved(thing))
	{
		// Invalid?
		return BMIT_ABORT;
	}

	if (thing == BlastSource)
	{
		// Don't explode yourself!!
		return BMIT_CONTINUE;
	}

	if (thing->health <= 0)
	{
		// Dead
		return BMIT_CONTINUE;
	}

	if (thing->type != MT_SPB)
	{
		if (!(thing->flags & MF_SHOOTABLE) || (thing->flags & MF_SCENERY))
		{
			// Not shootable
			return BMIT_CONTINUE;
		}
	}

	if (thing->player && thing->player->spectator)
	{
		// Spectator
		return BMIT_CONTINUE;
	}

	if (P_AproxDistance(thing->x - BlastSource->x, thing->y - BlastSource->y) > BlastDist + thing->radius)
	{
		// Too far away
		return BMIT_CONTINUE;
	}

	// see if it went over / under
	if (BlastSource->z - BlastDist > thing->z + thing->height)
		return BMIT_CONTINUE; // overhead
	if (BlastSource->z + BlastSource->height + BlastDist < thing->z)
		return BMIT_CONTINUE; // underneath

#if 0
	if (P_CheckSight(BlastSource, thing) == false)
	{
		// Not in sight
		return BMIT_CONTINUE;
	}
#endif

	P_DamageMobj(thing, BlastSource, BlastSource, 1, DMG_EXPLODE|DMG_CANTHURTSELF|DMG_WOMBO);
	
	RR_PushPlayerInteractionToFeed(BlastSource, thing, ATTACK_ARMA_SHIELD, 10);				//SCS ADD - I think it gives 10 Amps?
	return BMIT_CONTINUE;
}

void K_ArmageddonShieldAttack(mobj_t *actor, fixed_t size)
{
	int32_t bx, by, xl, xh, yl, yh;

	BlastDist = FixedMul(size, actor->scale);
	BlastSource = actor;

	// Use blockmap to check for nearby shootables
	yh = (unsigned)(actor->y + BlastDist - bmaporgy)>>MAPBLOCKSHIFT;
	yl = (unsigned)(actor->y - BlastDist - bmaporgy)>>MAPBLOCKSHIFT;
	xh = (unsigned)(actor->x + BlastDist - bmaporgx)>>MAPBLOCKSHIFT;
	xl = (unsigned)(actor->x - BlastDist - bmaporgx)>>MAPBLOCKSHIFT;

	BMBOUNDFIX (xl, xh, yl, yh);

	for (by = yl; by <= yh; by++)
		for (bx = xl; bx <= xh; bx++)
			P_BlockThingsIterator(bx, by, PIT_ArmageddonShieldAttack);
}																						//SCS ADD END

static mobj_t *lightningSource;
static fixed_t lightningDist;

static inline BlockItReturn_t PIT_LightningShieldAttack(mobj_t *thing)
{
	if (lightningSource == NULL || P_MobjWasRemoved(lightningSource))
	{
		// Invalid?
		return BMIT_ABORT;
	}

	if (thing == NULL || P_MobjWasRemoved(thing))
	{
		// Invalid?
		return BMIT_ABORT;
	}

	if (thing == lightningSource)
	{
		// Don't explode yourself!!
		return BMIT_CONTINUE;
	}

	if (thing->health <= 0)
	{
		// Dead
		return BMIT_CONTINUE;
	}

	if (thing->type != MT_SPB)
	{
		if (!(thing->flags & MF_SHOOTABLE) || (thing->flags & MF_SCENERY))
		{
			// Not shootable
			return BMIT_CONTINUE;
		}
	}

	if (thing->player && thing->player->spectator)
	{
		// Spectator
		return BMIT_CONTINUE;
	}

	if (P_AproxDistance(thing->x - lightningSource->x, thing->y - lightningSource->y) > lightningDist + thing->radius)
	{
		// Too far away
		return BMIT_CONTINUE;
	}

	// see if it went over / under
	if (lightningSource->z - lightningDist > thing->z + thing->height)
		return BMIT_CONTINUE; // overhead
	if (lightningSource->z + lightningSource->height + lightningDist < thing->z)
		return BMIT_CONTINUE; // underneath

#if 0
	if (P_CheckSight(lightningSource, thing) == false)
	{
		// Not in sight
		return BMIT_CONTINUE;
	}
#endif

	P_DamageMobj(thing, lightningSource, lightningSource, 1, DMG_VOLTAGE|DMG_CANTHURTSELF|DMG_WOMBO);
	
	// Radio: Lightning shield workaround (doesn't grant amps from the looks of it)
	RR_PushPlayerInteractionToFeed(lightningSource, thing, ATTACK_LIGHTNING_SHIELD, 0);				//SCS - RADIO
	return BMIT_CONTINUE;
}

void K_LightningShieldAttack(mobj_t *actor, fixed_t size)
{
	int32_t bx, by, xl, xh, yl, yh;

	lightningDist = FixedMul(size, actor->scale);
	lightningSource = actor;

	// Use blockmap to check for nearby shootables
	yh = (unsigned)(actor->y + lightningDist - bmaporgy)>>MAPBLOCKSHIFT;
	yl = (unsigned)(actor->y - lightningDist - bmaporgy)>>MAPBLOCKSHIFT;
	xh = (unsigned)(actor->x + lightningDist - bmaporgx)>>MAPBLOCKSHIFT;
	xl = (unsigned)(actor->x - lightningDist - bmaporgx)>>MAPBLOCKSHIFT;

	BMBOUNDFIX (xl, xh, yl, yh);

	for (by = yl; by <= yh; by++)
		for (bx = xl; bx <= xh; bx++)
			P_BlockThingsIterator(bx, by, PIT_LightningShieldAttack);
}

dboolean K_BubbleShieldCanReflect(mobj_t *t1, mobj_t *t2)
{
	return (t2->type == MT_ORBINAUT || t2->type == MT_JAWZ || t2->type == MT_GACHABOM
		|| t2->type == MT_BANANA || t2->type == MT_EGGMANITEM || t2->type == MT_BALLHOG
		|| t2->type == MT_SSMINE || t2->type == MT_LANDMINE || t2->type == MT_SINK
		|| t2->type == MT_GARDENTOP
		|| t2->type == MT_DROPTARGET
		|| t2->type == MT_GHZBALL				//SCS ADD START
		|| t2->type == MT_AFTERBURNER_JAWZ
		|| t2->type == MT_PRESSUREMINE
		|| t2->type == MT_XSNAPSHOT	
		|| t2->type == MT_XSNAPLASTSHOT
		|| t2->type == MT_RINGGUNBLASTSTRONG
		|| t2->type == MT_RINGGUNBLASTMAX
		|| t2->type == MT_RINGGUNLARGESHOT
		|| t2->type == MT_RINGGUNNORMALSHOT
		|| t2->type == MT_RINGGUNMINISHOT
		|| t2->type == MT_SOLFIRE
		|| t2->type == MT_ICEDUSCRYSTAL
		|| t2->type == MT_ICEDUSCRYSTAL_TRAP
		|| t2->type == MT_SLICERCLAW			//SCS ADD END
		|| t2->type == MT_KART_LEFTOVER
		|| (t2->type == MT_PLAYER && t1->target != t2));
}

dboolean K_BubbleShieldReflect(mobj_t *t1, mobj_t *t2)
{
	mobj_t *owner = t1->player ? t1 : t1->target;

	if (t2->target != owner || !t2->threshold || t2->type == MT_DROPTARGET)
	{
		if (t1->player && K_PlayerGuard(t1->player))
		{
			K_KartSolidBounce(t1, t2);
			K_DoPowerClash(t1, t2);
		}
		if (!t2->momx && !t2->momy)
		{
			t2->momz += (24*t2->scale) * P_MobjFlip(t2);
		}
		else
		{
			t2->momx = -6*t2->momx;
			t2->momy = -6*t2->momy;
			t2->momz = -6*t2->momz;
			t2->angle += ANGLE_180;
		}
		if (t2->type == MT_JAWZ || t2->type == MT_AFTERBURNER_JAWZ)			//SCS EDIT
			P_SetTarget(&t2->tracer, t2->target); // Back to the source!
		P_SetTarget(&t2->target, owner); // Let the source reflect it back again!
		t2->threshold = 10;
		S_StartSound(t1, sfx_s3k44);
	}

	return true;
}

dboolean K_BubbleShieldCollide(mobj_t *t1, mobj_t *t2)
{
	if (t2->type == MT_PLAYER)
	{
		// Counter desyncs
		/*mobj_t *oldthing = thing;
		mobj_t *oldg_tm.thing = g_tm.thing;

		P_Thrust(g_tm.thing, R_PointToAngle2(thing->x, thing->y, g_tm.thing->x, g_tm.thing->y), 4*thing->scale);

		thing = oldthing;
		P_SetTarget(&g_tm.thing, oldg_tm.thing);*/

		dboolean hit = false;

		if (K_KartBouncing(t2, t1->target) == true)
		{
			if (t2->player && t1->target && t1->target->player)
			{
				hit = K_PvPTouchDamage(t2, t1->target);
			}

			// Don't play from t1 else it gets cut out... for some reason.
			S_StartSound(t2, sfx_s3k44);
		}

		if (hit && (gametyperules & GTR_BUMPERS))
		{
			K_PopBubbleShield(t1->target->player);
			return false;
		}
		else
		{
			return true;
		}
	}

	if (K_BubbleShieldCanReflect(t1, t2))
	{
		return K_BubbleShieldReflect(t1, t2);
	}

	if (t2->flags & MF_SHOOTABLE && t2->type != MT_MINIHYUDORO && t2->type != MT_PPOCKETHYUDORO)
	{
		P_DamageMobj(t2, t1, t1->target, 1, DMG_NORMAL);
	}

	return true;
}

dboolean K_InstaWhipCollide(mobj_t *shield, mobj_t *victim)
{
	int victimHitlag = 10;
	int attackerHitlag = 4;

	// EV1 is used to indicate that we should no longer hit monitors.
	// EV2 indicates we should no longer hit anything.
	if (shield->extravalue2)
		return false;

	mobj_t *attacker = shield->target;

	if (!attacker || P_MobjWasRemoved(attacker) || !attacker->player)
		return false; // How did we even get here?

	player_t *attackerPlayer = attacker->player;

	if (victim->player)
	{
		player_t *victimPlayer = victim->player;

		if (victim == attacker)
			return false;

		// If both players have a whip, hits are order-of-execution dependent and that sucks.
		// Player expectation is a clash here.
		if (victimPlayer->whip && !P_MobjWasRemoved(victimPlayer->whip))
		{
			if (victim->hitlag != 0)
				return false;

			victimPlayer->whip->extravalue2 = 1;
			shield->extravalue2 = 1;

			K_DoPowerClash(victim, attacker);

			victim->renderflags &= ~RF_DONTDRAW;
			attacker->renderflags &= ~RF_DONTDRAW;

			angle_t thrangle = R_PointToAngle2(attacker->x, attacker->y, victim->x, victim->y);
			P_Thrust(victim, thrangle, mapobjectscale*28);
			P_Thrust(attacker, ANGLE_180 + thrangle, mapobjectscale*28);

			return false;
		}

		if (P_PlayerInPain(victimPlayer) ? victim->hitlag == 0 : victimPlayer->flashing == 0)
		{
			// Instawhip _always_ loses to guard.
			if (K_PlayerGuard(victimPlayer))
			//if (true)
			{
				victimHitlag = 3*victimHitlag;

				if (P_PlayerInPain(attackerPlayer))
					return false; // never punish shield more than once

				angle_t thrangle = R_PointToAngle2(victim->x, victim->y, shield->x, shield->y);
				attacker->momx = attacker->momy = 0;
				P_Thrust(attacker, thrangle, mapobjectscale*7);

				// target is inflictor: hack to let invincible players lose to guard
				P_DamageMobj(attacker, attacker, victim, 1, DMG_TUMBLE);

				// A little extra juice, so successful reads are usually positive or zero on spheres.
				victimPlayer->spheres = std::min(victimPlayer->spheres + 10, 40);

				shield->renderflags &= ~RF_DONTDRAW;
				shield->flags |= MF_NOCLIPTHING;

				// Attacker should be free to all reasonable followups.
				attacker->renderflags &= ~RF_DONTDRAW;
				attackerPlayer->spindashboost = 0;
				attackerPlayer->sneakertimer = 0;
				attackerPlayer->panelsneakertimer = 0;
				attackerPlayer->weaksneakertimer = 0;
				attackerPlayer->instaWhipCharge = 0;
				attackerPlayer->flashing = 0;

				K_AddMessageForPlayer(victimPlayer, "Whip Reflected!", false, false);
				K_AddMessageForPlayer(attackerPlayer, "COUNTERED!!", false, false);

				// Localized broly for a local event.
				if (mobj_t *broly = Obj_SpawnBrolyKi(victim, victimHitlag/2))
				{
					broly->extravalue2 = 16*mapobjectscale;
				}

				P_PlayVictorySound(victim);

				P_DamageMobj(attacker, attacker, victim, 1, DMG_TUMBLE);
				// Radio: TODO: leaving this note for later if feed gets used in Battle			//SCS - RADIO

				S_StartSound(victim, sfx_mbv92);
				K_AddHitLag(attacker, victimHitlag, true);
				K_AddHitLag(victim, attackerHitlag, false);

				K_DoPowerClash(shield, victim); // REJECTED

				shield->extravalue2 = 1;

				return true;
			}

			// if you're here, you're getting hit
			dboolean hit = P_DamageMobj(victim, shield, attacker, 1, DMG_WHUMBLE);

			if (!hit)
				return false;

			K_DropPowerUps(victimPlayer);

			angle_t thrangle = ANGLE_180 + R_PointToAngle2(victim->x, victim->y, shield->x, shield->y);
			P_Thrust(victim, thrangle, mapobjectscale*40);

			K_AddHitLag(victim, victimHitlag, true);
			K_AddHitLag(attacker, attackerHitlag, false);
			shield->hitlag = attacker->hitlag;

			if (attackerPlayer->roundconditions.whip_hyuu == false
				&& attackerPlayer->hyudorotimer > 0)
			{
				attackerPlayer->roundconditions.whip_hyuu = true;
				attackerPlayer->roundconditions.checkthisframe = true;
			}

			return true;
		}
		return false;
	}
	else if (victim->type == MT_SUPER_FLICKY)
	{
		if (Obj_IsSuperFlickyWhippable(victim, attacker))
		{
			K_AddHitLag(victim, victimHitlag, true);
			K_AddHitLag(attacker, attackerHitlag, false);
			shield->hitlag = attacker->hitlag;

			Obj_WhipSuperFlicky(victim);
			return true;
		}
		return false;
	}
	else if (victim->type == MT_DROPTARGET || victim->type == MT_DROPTARGET_SHIELD)
	{
		if (K_TryPickMeUp(attacker, victim, true))
		{
			shield->hitlag = attacker->hitlag; // players hitlag is handled in K_TryPickMeUp, and we need to set for the shield too
		}
		else
		{
			K_DropTargetCollide(victim, shield);
		}
		return true;
	}
	else
	{
		if (victim->type == MT_SOLFIRE_TRAP)															//SCS ADD START
		{
			P_RemoveMobj(victim);
			return false;
		}
		else if (victim->type == MT_SOLFIRE || victim->type == MT_ICEDUSCRYSTAL) //These two are special MISSILES that the MF_SHOOTABLE catch below won't get
			return K_TryPickMeUp(attacker, victim, true);												//SCS ADD END

		
		if (victim->flags & MF_SHOOTABLE)
		{
			// Monitor hack. We can hit monitors once per instawhip, no multihit shredding!
			// Damage values in Obj_MonitorGetDamage.
			// Apply to UFO also -- steelt 29062023
			if (victim->type == MT_MONITOR || victim->type == MT_BATTLEUFO || victim->type == MT_BALLSWITCH_BALL)
			{
				if (shield->extravalue1 == 1)
					return false;
				shield->extravalue1 = 1;
			}

			if (K_TryPickMeUp(attacker, victim, true))
			{
				shield->hitlag = attacker->hitlag; // players hitlag is handled in K_TryPickMeUp, and we need to set for the shield too
				return true;
			}
			else
			{
				if (victim->type != MT_PPOCKETHYUDORO && P_DamageMobj(victim, shield, attacker, 1, DMG_NORMAL))		//SCS EDIT - Don't damage pickpockets
				{
					K_AddHitLag(attacker, attackerHitlag, false);
					shield->hitlag = attacker->hitlag;
				}
				return true;
			}
		}
		return false;
	}
}

dboolean K_KitchenSinkCollide(mobj_t *t1, mobj_t *t2)
{
	if (((t1->target == t2) || (!(t2->flags & (MF_ENEMY|MF_BOSS)) && (t1->target == t2->target))) && (t1->threshold > 0 || (t2->type != MT_PLAYER && t2->threshold > 0)))
		return true;

	if (K_TryPickMeUp(t1, t2, false))
		return true;

	if (t2->player)
	{
		if (t2->player->flashing > 0 && t2->hitlag == 0)
			return true;

		S_StartSound(NULL, sfx_bsnipe); // let all players hear it.

		if (t1->target && !P_MobjWasRemoved(t1->target) && t1->target->player)
			K_SpawnAmps(t1->target->player, 50, t2);
		
		// Radio
		if (t1->target) {														//SCS - RADIO START
			RR_PushPlayerInteractionToFeed(t1->target, t2, ATTACK_SNIPE, 50);
		}																		//SCS - RADIO END

		HU_SetCEchoFlags(0);
		HU_SetCEchoDuration(5);
		HU_DoCEcho(va("%s\\was hit by a kitchen sink.\\\\\\\\", player_names[t2->player-players]));
		I_OutputMsg("%s was hit by a kitchen sink.\n", player_names[t2->player-players]);

		P_DamageMobj(t2, t1, t1->target, 1, DMG_INSTAKILL);
		P_KillMobj(t1, t2, t2, DMG_NORMAL);
	}
	else if (t2->flags & MF_SHOOTABLE)
	{
		// Shootable damage
		P_KillMobj(t2, t2, t1->target, DMG_NORMAL);
		if (P_MobjWasRemoved(t2))
		{
			t2 = NULL; // handles the arguments to P_KillMobj
		}
		// This item damage
		P_KillMobj(t1, t2, t2, DMG_NORMAL);
	}

	return true;
}

dboolean K_FallingRockCollide(mobj_t *t1, mobj_t *t2)
{
	if (t2->player || t2->type == MT_FALLINGROCK)
		K_KartBouncing(t2, t1);
	return true;
}

dboolean K_PvPTouchDamage(mobj_t *t1, mobj_t *t2)
{
	if (K_PodiumSequence() == true)
	{
		// Always regular bumps, no ring toss.
		return false;
	}
	
	if (t2->player->squishedtimer <= 0 && t1->player->squishedtimer <= 0 && (t1->player->itemtype == KITEM_PICKPOCKETHYU || t2->player->itemtype == KITEM_PICKPOCKETHYU))				//SCS ADD
	{
		uint8_t pickpocketamps; 

		if (t2->player->itemtype == KITEM_PICKPOCKETHYU && t1->player->itemtype == KITEM_PICKPOCKETHYU)
		{
			//K_PickpocketHyuChainDestroy(t1->player);
			//K_PickpocketHyuChainDestroy(t2->player);			
			t1->player->itemtype = KITEM_KITCHENSINK;
			t2->player->itemtype = KITEM_KITCHENSINK;
			S_StartSound(t1, sfx_s3k92);
			S_StartSound(t2, sfx_s3k92);
			t1->player->pickpockethyucombo = 0;
			t2->player->pickpockethyucombo = 0;
			
			
			pickpocketamps = K_PvPAmpReward(10, t1->player, t2->player);
			K_SpawnAmps(t1->player, pickpocketamps, t1);
			RR_PushPlayerInteractionToFeed(t1, t2, ATTACK_PICKPOCKETHYUCONTACT, pickpocketamps);
			pickpocketamps = K_PvPAmpReward(10, t2->player, t1->player);
			K_SpawnAmps(t2->player, pickpocketamps, t2);
			RR_PushPlayerInteractionToFeed(t2, t1, ATTACK_PICKPOCKETHYUCONTACT, pickpocketamps);
		}
		else if (t1->player->itemtype == KITEM_PICKPOCKETHYU)
		{
			if (t2->player->rings > 0) //Can grab ring awards too, but only once it's started being given to the victim if they have less than or equal to 0 rings. Bit of forgiveness, here.
			{
				t1->player->pickpockethyucombo++;								
							
				//CONS_Printf(" Pickpocket combo at: %u\n", t1->player->pickpockethyucombo);
				
				if (t1->player->pickpockethyucombo > 5)
					t1->player->pickpockethyucombo = 5;	//We cap out at 5.
				/*else																//OLD version
				{
					mobj_t *newhyudoro = P_SpawnMobj(t1->player->mo->x, t1->player->mo->y, t1->player->mo->z, MT_MINIHYUDORO);	//only spawn a new mini hyu if we aren't already capped
					
					if (newhyudoro)
					{
						newhyudoro->target = t1;
						if (t1->player->lastpickpockethyudoro != NULL)
						{
							newhyudoro->tracer = t1->player->lastpickpockethyudoro;
							newhyudoro->threshold = t1->player->pickpockethyucombo;
							t1->player->lastpickpockethyudoro = newhyudoro;
						}
						else
						{
							newhyudoro->tracer = t1;
							newhyudoro->threshold = t1->player->pickpockethyucombo;
							t1->player->lastpickpockethyudoro = newhyudoro;
						}
					}					
				}*/
				//void K_AddMessageForPlayer(player_t *player, const char *msg, dboolean interrupt, dboolean persist)
				//void K_AddMessage			(				   const char *msg, dboolean interrupt, dboolean persist)
				
				//K_AddMessage(va("Pickpocket Combo x%d!", t1->player->pickpockethyucombo), true, false);
				K_AddMessageForPlayer(t1->player, va("Pickpocket Combo x%d!", t1->player->pickpockethyucombo), true, false);
				
				if (t2->player->superring > 0 && t2->player->eggmanslot <= 0)
				{
					K_AwardPlayerRings(t1->player, ((t2->player->rings + t2->player->superring)*(t1->player->pickpockethyucombo*t1->player->itemamount)) / (t2->player->bot ? 2 : 1), true);
					t2->player->superring = 0;					
				}
				else
					K_AwardPlayerRings(t1->player, ((t2->player->rings)*(t1->player->pickpockethyucombo*t1->player->itemamount)) / (t2->player->bot ? 2 : 1), true);

				t2->player->rings = 0;
				S_StartSound(t2->player->mo, sfx_antiri);
			}
			
			if (t2->player->itemtype != KITEM_NONE && t1->player->position != 1) //You can't steal items when in 1st place
			{
				K_AwardPlayerRings(t1->player,  (((t2->player->bot ? 3 : 5) * t1->player->pickpockethyucombo)*t1->player->itemamount), true);
				t1->player->itemtype = t2->player->itemtype;
				t1->player->itemamount = t2->player->itemamount;
				t1->player->pickpockethyucombo = 0;
				K_StripItemsExceptBackup(t2->player);
				//K_PickpocketHyuChainDestroy(t1->player);
				t2->player->hyudorotimer = hyudorotime;
			}
			else
				t2->player->hyudorotimer = hyudorotime/3;
			
			S_StartSound(t1->player->mo, sfx_s3k92);
			t2->player->stealingtimer = hyudorotime;
			
			pickpocketamps = K_PvPAmpReward(10, t1->player, t2->player);
			K_SpawnAmps(t1->player, pickpocketamps, t1);
			
			RR_PushPlayerInteractionToFeed(t1, t2, ATTACK_PICKPOCKETHYUCONTACT, pickpocketamps);				//SCS ADD
		}
		else
		{
			if (t1->player->rings > 0) //Can grab ring awards too, but only once it's started being given to the victim if they have less than or equal to 0 rings. Bit of forgiveness, here.
			{
				t2->player->pickpockethyucombo++;	
							
				//CONS_Printf(" Pickpocket combo at: %u\n", t1->player->pickpockethyucombo);
				
				if (t2->player->pickpockethyucombo > 5)											
					t2->player->pickpockethyucombo = 5;	//We cap out at 5.
				/*else																//OLD version
				{
					mobj_t *newhyudoro = P_SpawnMobj(t2->player->mo->x, t2->player->mo->y, t2->player->mo->z, MT_MINIHYUDORO);	//only spawn a new mini hyu if we aren't already capped
					
					if (newhyudoro)
					{
						newhyudoro->target = t2;
						if (t2->player->lastpickpockethyudoro != NULL)
						{
							newhyudoro->tracer = t2->player->lastpickpockethyudoro;
							newhyudoro->threshold = t2->player->pickpockethyucombo;
							t2->player->lastpickpockethyudoro = newhyudoro;
						}
						else
						{
							newhyudoro->tracer = t2;
							newhyudoro->threshold = t2->player->pickpockethyucombo;
							t2->player->lastpickpockethyudoro = newhyudoro;
						}
					}					
				}*/
				
				//K_AddMessage(va("Pickpocket Combo x%d!", t2->player->pickpockethyucombo), true, false);
				K_AddMessageForPlayer(t2->player, va("Pickpocket Combo x%d!", t2->player->pickpockethyucombo), true, false);
				
				if (t1->player->superring > 0 && t1->player->eggmanslot <= 0)
				{
					K_AwardPlayerRings(t2->player, ((t1->player->rings + t1->player->superring)*(t2->player->pickpockethyucombo*t2->player->itemamount)) / (t1->player->bot ? 2 : 1), true);
					t1->player->superring = 0;					
				}
				else
					K_AwardPlayerRings(t2->player, ((t1->player->rings)*(t2->player->pickpockethyucombo*t2->player->itemamount)) / (t1->player->bot ? 2 : 1), true);
				
				t1->player->rings = 0;
				S_StartSound(t1->player->mo, sfx_antiri);
			}
			
			if (t1->player->itemtype != KITEM_NONE && t2->player->position != 1) //You can't steal items when in 1st place
			{
				K_AwardPlayerRings(t2->player, (((t1->player->bot ? 3 : 5) *t2->player->pickpockethyucombo)*t2->player->itemamount), true);
				t2->player->itemtype = t1->player->itemtype;
				t2->player->itemamount = t1->player->itemamount;
				t2->player->pickpockethyucombo = 0;
				K_StripItemsExceptBackup(t1->player);
				//K_PickpocketHyuChainDestroy(t2->player);
				t1->player->hyudorotimer = hyudorotime;
			}
			else
				t1->player->hyudorotimer = hyudorotime/3;
			
			S_StartSound(t2->player->mo, sfx_s3k92);
			t1->player->stealingtimer = hyudorotime;

			pickpocketamps = K_PvPAmpReward(10, t2->player, t1->player);
			K_SpawnAmps(t2->player, pickpocketamps, t2);
			
			RR_PushPlayerInteractionToFeed(t2, t1, ATTACK_PICKPOCKETHYUCONTACT, pickpocketamps);				//SCS ADD
		}
		
		K_AddHitLag(t1, TICRATE/7, false);
		K_AddHitLag(t2, TICRATE/7, false);
	}
	
	if (t1->player->growshrinktimer > 0 && t2->player->growshrinktimer < 0 && P_IsObjectOnGround(t2) && !t2->player->invincibilitytimer)
	{
		t2->player->squishedtimer = 80;
		RR_PushPlayerInteractionToFeed(t1, t2, ATTACK_PANCAKE, 0);				//SCS ADD
	}
	else if (t2->player->growshrinktimer > 0 && t1->player->growshrinktimer < 0 && P_IsObjectOnGround(t1) && !t1->player->invincibilitytimer)
	{
		t1->player->squishedtimer = 80;
		RR_PushPlayerInteractionToFeed(t2, t1, ATTACK_PANCAKE, 0);				//SCS ADD
	}

	// What the fuck is calling this with stale refs? Whatever, validation's cheap.
	if (P_MobjWasRemoved(t1) || P_MobjWasRemoved(t2) || !t1->player || !t2->player)
		return false;

	if (G_SameTeam(t1->player, t2->player))
	{
		return false;
	}

	dboolean guard1 = K_PlayerGuard(t1->player);
	dboolean guard2 = K_PlayerGuard(t2->player);

	// Bubble Shield physically extends past guard when inflated,
	// makes some sense to suppress this behavior
	if (t1->player->bubbleblowup)
		guard1 = false;
	if (t2->player->bubbleblowup)
		guard2 = false;

	if (guard1 && guard2)
		K_DoPowerClash(t1, t2);
	else if (guard1)
		K_DoGuardBreak(t1, t2);
	else if (guard2)
		K_DoGuardBreak(t2, t1);

	if (guard1 || guard2)
		return false;
	
	if (t1->type == MT_MEGACHOPPER && t2->type == MT_MEGACHOPPER)								//SCS ADD - If two choppers collide, remove them both to prevent players from getting stuck in place
	{
		P_RemoveMobj(t1);
		P_RemoveMobj(t2);
	}
	else if (t1->type == MT_MEGACHOPPER || t2->type == MT_MEGACHOPPER)								//SCS ADD - Otherwise, if only one of them is a chopper, don't damage them
		return false;

	// Clash instead of damage if both parties have any of these conditions
	auto canClash = [](mobj_t *t1, mobj_t *t2)
	{
		return (K_IsBigger(t1, t2) == true)
			|| (t1->player->invincibilitytimer > 0)
			|| (t1->player->flamedash > 0 && t1->player->itemtype == KITEM_FLAMESHIELD)
			|| (t1->player->curshield == KSHIELD_TOP && !K_IsHoldingDownTop(t1->player))
			|| (t1->player->bubbleblowup > 0);
	};

	if (canClash(t1, t2) && canClash(t2, t1))
	{
		K_DoPowerClash(t1, t2);
		return false;
	}

	auto forEither = [t1, t2](auto conditionCallable, auto damageCallable)
	{
		const bool t1Condition = conditionCallable(t1, t2);
		const bool t2Condition = conditionCallable(t2, t1);

		if (t1Condition == true && t2Condition == false)
		{
			damageCallable(t1, t2);
			return true;
		}
		else if (t1Condition == false && t2Condition == true)
		{
			damageCallable(t2, t1);
			return true;
		}

		return false;
	};

	auto doDamage = [](uint8_t damageType)
	{
		return [damageType](mobj_t *t1, mobj_t *t2)
		{
			P_DamageMobj(t2, t1, t1, 1, damageType);
		};
	};

	// Cause tumble on invincibility
	auto shouldTumble = [](mobj_t *t1, mobj_t *t2)
	{
		return (t1->player->invincibilitytimer > 0);
	};

	if (forEither(shouldTumble, doDamage(DMG_TUMBLE)))
	{
		return true;
	}

	// Flame Shield dash damage
	// Bubble Shield blowup damage
	auto shouldWipeout = [](mobj_t *t1, mobj_t *t2)
	{
		return (t1->player->flamedash > 0 && t1->player->itemtype == KITEM_FLAMESHIELD)
			|| (t1->player->bubbleblowup > 0);
	};

	if (forEither(shouldWipeout, doDamage(DMG_WIPEOUT | DMG_WOMBO)))
	{
		return true;
	}

	// Battle Mode Sneaker damage
	// (Pogo Spring damage is handled in head-stomping code)
	if (gametyperules & GTR_BUMPERS)
	{
		auto shouldSteal = [](mobj_t *t1, mobj_t *t2)
		{
			return ((t1->player->sneakertimer > 0 || t1->player->panelsneakertimer > 0 || t1->player->weaksneakertimer > 0)
				&& !P_PlayerInPain(t1->player)
				&& (t1->player->flashing == 0));
		};

		if (forEither(shouldSteal, doDamage(DMG_WIPEOUT | DMG_STEAL | DMG_WOMBO)))
		{
			return true;
		}
	}

	// Cause stumble on scale difference
	auto shouldStumble = [](mobj_t *t1, mobj_t *t2)
	{
		return K_IsBigger(t1, t2);
	};

	auto doStumble = [](mobj_t *t1, mobj_t *t2)
	{
		if (gametyperules & GTR_BUMPERS)
		{
			K_StumblePlayer(t2->player);
			//K_SpawnAmps(t1->player, K_PvPAmpReward(20, t1->player, t2->player), t2);
			uint8_t stumbleAmps = K_PvPAmpReward(20, t1->player, t2->player);					//SCS - RADIO START
			K_SpawnAmps(t1->player, stumbleAmps, t2);
			// Radio: Workaround for Grow
			RR_PushPlayerInteractionToFeed(t1, t2, ATTACK_GROW, stumbleAmps);				//SCS - RADIO END
		}
		else
		{
			P_DamageMobj(t2, t1, t1, 1, DMG_WHUMBLE);
		}
		
	};

	if (forEither(shouldStumble, doStumble))
	{
		return true;
	}

	// Ring sting, this is a bit more unique
	auto doSting = [](mobj_t *t1, mobj_t *t2)
	{
		if (t2->player->curshield != KSHIELD_NONE || t2->player->playerringgunpower >= 60 || t2->player->timestonefrozen)		//SCS EDIT
		{
			return false;
		}

		dboolean damagedpresting = (t2->player->flashing || P_PlayerInPain(t2->player));

		// CONS_Printf("T1=%s T2=%s\n", player_names[t1->player - players], player_names[t2->player - players]);
		// CONS_Printf("DPS=%d\n", damagedpresting);

		if (P_PlayerInPain(t1->player) || t1->player->flashing)
		{
			// CONS_Printf("T1 pain\n");
			if (!(t1->player->pflags2 & PF2_SAMEFRAMESTUNG))
				return false;
			// CONS_Printf("...but ignored\n");
		}

		bool stung = false;

		if (RINGTOTAL(t2->player) <= 0 && t2->player->ringboostinprogress == 0 && t2->health == 1 && !(t2->player->pflags2 & PF2_UNSTINGABLE))
		{
			stung = P_DamageMobj(t2, t1, t1, 1, DMG_STING|DMG_WOMBO);	//SCS EDIT - verify we actually got the sting
			// CONS_Printf("T2 stung\n");
			if (!damagedpresting)
			{
				t2->player->pflags2 |= PF2_SAMEFRAMESTUNG;
				// CONS_Printf("T2 SFS\n");
			}
			//stung = true;
			
			if (cv_hudfeed_toggle_ringsting.value && stung)										//SCS ADD
				RR_PushPlayerInteractionToFeed(t1, t2, ATTACK_RINGSTING, 0);
			
		}

		P_PlayerRingBurst(t2->player, 1);

		return stung;
	};

	// No damage hitlag for stinging.
	auto removeDamageHitlag = [](mobj_t *t1, mobj_t *t2)
	{
		t1->eflags &= ~MFE_DAMAGEHITLAG;
	};

	// Looks bad, but "forEither" actually runs if t1 XOR t2 were damaged.
	// I don't even think we use the touchdamage return value but I'm too
	// afraid to change it now. Fix this if you're the next guy and annoyed
	if (forEither(doSting, removeDamageHitlag))
	{
		t1->player->pflags2 &= ~PF2_SAMEFRAMESTUNG;
		t2->player->pflags2 &= ~PF2_SAMEFRAMESTUNG;
		return true;
	}

	t1->player->pflags2 &= ~PF2_SAMEFRAMESTUNG;
	t2->player->pflags2 &= ~PF2_SAMEFRAMESTUNG;

	return false;
}

void K_PuntHazard(mobj_t *t1, mobj_t *t2)
{
	// TODO: spawn a unique mobjtype other than MT_GHOST
	mobj_t *img = P_SpawnGhostMobj(t1);

	K_MakeObjectReappear(t1);

	img->flags &= ~MF_NOGRAVITY;
	img->renderflags = t1->renderflags & ~RF_DONTDRAW;
	img->extravalue1 = 1;
	img->extravalue2 = 2;
	img->fuse = 2*TICRATE;

	struct Vector
	{
		fixed_t x_, y_, z_;
		fixed_t h_ = FixedHypot(x_, y_);
		fixed_t speed_ = std::max(60 * mapobjectscale, FixedHypot(h_, z_) * 2);

		explicit Vector(fixed_t x, fixed_t y, fixed_t z) : x_(x), y_(y), z_(z) {}
		explicit Vector(const mobj_t* mo) :
			Vector(std::max(
				Vector(mo->x - mo->old_x, mo->y - mo->old_y, mo->z - mo->old_z),
				Vector(mo->momx, mo->momy, mo->momz)
			))
		{
		}
		explicit Vector(const Vector&) = default;

		bool operator<(const Vector& b) const { return speed_ < b.speed_; }

		void invert()
		{
			x_ = -x_;
			y_ = -y_;
			z_ = -z_;
		}

		void thrust(mobj_t* mo) const
		{
			angle_t yaw = R_PointToAngle2(0, 0, h_, z_);
			yaw = std::max(AbsAngle(yaw), static_cast<angle_t>(ANGLE_11hh)) + (yaw & ANGLE_180);

			P_InstaThrust(mo, R_PointToAngle2(0, 0, x_, y_), FixedMul(speed_, FCOS(yaw)));
			mo->momz = FixedMul(speed_, FSIN(yaw));
		}
	};

	Vector h_vector(t1);
	Vector p_vector(t2);

	h_vector.invert();

	std::max(h_vector, p_vector).thrust(img);

	K_DoPowerClash(img, t2); // applies hitlag
	P_SpawnMobj(t2->x/2 + t1->x/2, t2->y/2 + t1->y/2, t2->z/2 + t1->z/2, MT_ITEMCLASH);
}

dboolean K_PuntCollide(mobj_t *t1, mobj_t *t2)
{
	// MF_SHOOTABLE will get damaged directly, instead
	if (t1->flags & (MF_DONTPUNT | MF_SHOOTABLE))
	{
		return false;
	}
	
	if (t1->type == MT_MEGACHOPPER)	//SCS ADD - stop killing the fucking fish!
		return false;
	
	if (t2->type == MT_GHZBALL)	//SCS ADD
		K_PuntHazard(t1, t2);

	if (!t2->player)
	{
		return false;
	}

	if (!K_PlayerCanPunt(t2->player))
	{
		return false;
	}

	if (t1->flags & MF_ELEMENTAL)
	{
		K_MakeObjectReappear(t1);

		// copied from MT_ITEMCAPSULE
		uint8_t i;
		int16_t spacing = (t1->radius >> 1) / t1->scale;
		// dust effects
		for (i = 0; i < 10; i++)
		{
			fixed_t rand_x;
			fixed_t rand_y;
			fixed_t rand_z;

			// note: determinate random argument eval order
			rand_z = P_RandomRange(PR_ITEM_DEBRIS, 0, 4*spacing) * FRACUNIT;
			rand_y = P_RandomRange(PR_ITEM_DEBRIS, -spacing, spacing) * FRACUNIT;
			rand_x = P_RandomRange(PR_ITEM_DEBRIS, -spacing, spacing) * FRACUNIT;
			mobj_t *puff = P_SpawnMobjFromMobj(
				t1,
				rand_x,
				rand_y,
				rand_z,
				MT_SPINDASHDUST
			);

			puff->momz = puff->scale * P_MobjFlip(puff);

			P_Thrust(puff, R_PointToAngle2(t2->x, t2->y, puff->x, puff->y), 3*puff->scale);

			puff->momx += t2->momx / 2;
			puff->momy += t2->momy / 2;
			puff->momz += t2->momz / 2;
		}
	}
	else
	{
		K_PuntHazard(t1, t2);
	}

	return true;
}
