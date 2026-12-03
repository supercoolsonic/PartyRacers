// DR. ROBOTNIK'S RING RACERS
//-----------------------------------------------------------------------------
// Copyright (C) 2025 by Kart Krew.
//
// This program is free software distributed under the
// terms of the GNU General Public License, version 2.
// See the 'LICENSE' file for more details.
//-----------------------------------------------------------------------------
/// \file  menus/options-gameplay-1.c
/// \brief Gameplay Options -- see gopt_e

#include "../k_menu.h"
#include "../m_cond.h"

menuitem_t OPTIONS_Gameplay[] =
{
	{IT_HEADER, "Global...", NULL,
		NULL, {NULL}, 0, 0},

	{IT_STRING | IT_CVAR, "Teamplay", "Split the game between two teams!",
		NULL, {.cvar = &cv_teamplay}, 0, 0},

	{IT_STRING | IT_CVAR, "Frantic Items", "Stronger comebacks, even with low EXP. (Not recommended for even matches!)",
		NULL, {.cvar = &cv_kartfrantic}, 0, 0},

	{IT_HEADER, "Race...", NULL,
		NULL, {NULL}, 0, 0},

	{IT_STRING | IT_CVAR, "Game Speed", "Gear for the next map.",
		NULL, {.cvar = &cv_kartspeed}, 0, 0},

	{IT_STRING | IT_CVAR, "Encore Mode", "Play in Encore Mode next map.",
		NULL, {.cvar = &cv_kartencore}, 0, 0},

	{IT_STRING | IT_CVAR, "Exit Countdown", "How long players have to finish after 1st place finishes.",
		NULL, {.cvar = &cv_countdowntime}, 0, 0},

	{IT_STRING | IT_CVAR, "Last Place Explodes", "Once the standings are complete, give the race an explosive finish!",
		NULL, {.cvar = &cv_karteliminatelast}, 0, 0},


	{IT_HEADER, "Battle...", NULL,
		NULL, {NULL}, 0, 0},

	{IT_STRING | IT_CVAR, "Time Limit", "Time limit for Battle rounds.",
		NULL, {.cvar = &cv_timelimit}, 0, 0},

	{IT_STRING | IT_CVAR, "Point Limit", "How many strikes it takes to win a Battle.",
		NULL, {.cvar = &cv_pointlimit}, 0, 0},

	{IT_STRING | IT_CVAR, "Starting Bumpers", "How many bumpers players start with in Battle.",
		NULL, {.cvar = &cv_kartbumpers}, 0, 0},



	{IT_HEADER, "Duel...", NULL,
		NULL, {NULL}, 0, 0},

	{IT_STRING | IT_CVAR, "Duel", "When only two players are racing, use tug-of-war rules!",
		NULL, {.cvar = &cv_duel}, 0, 0},

	{IT_STRING | IT_CVAR, "Duel Time Limit", "How long it takes for Margin Boost to kick in (seconds).",
		NULL, {.cvar = &cv_dueltimelimit}, 0, 0},

	{IT_STRING | IT_CVAR, "Duel Score Limit", "How many points a player must be ahead to win a Duel.",
		NULL, {.cvar = &cv_duelscorelimit}, 0, 0},


	{IT_SPACE | IT_DYBIGSPACE, NULL,  NULL,
		NULL, {NULL}, 0, 0},
		
	{IT_STRING | IT_CVAR, "All Rivals Mode", "Should every CPU Player be at Rival-level, no matter the Gear Speed?",
		NULL, {.cvar = &cv_allrivalbots}, 0, 0},

	{IT_STRING | IT_SUBMENU, "Random Item Toggles...", "Which items appear in your games.",
		NULL, {.submenu = &OPTIONS_GameplayItemsDef}, 0, 0},
		
	{IT_STRING | IT_SUBMENU, "Party Racers Options...", "Capsule and Signpost Options. \x82(Netgames only!)",
		NULL, {.submenu = &OPTIONS_PartyGameplayDef}, 0, 0},

};

static void init_routine(void)
{
	OPTIONS_Gameplay[gopt_encore].status = M_SecretUnlocked(SECRET_ENCORE, true) ? IT_STRING | IT_CVAR : IT_DISABLED;
}

menu_t OPTIONS_GameplayDef = {
	sizeof (OPTIONS_Gameplay) / sizeof (menuitem_t),
	&OPTIONS_MainDef,
	0,
	OPTIONS_Gameplay,
	48, 80,
	SKINCOLOR_SCARLET, 0,
	MBF_DRAWBGWHILEPLAYING,
	NULL,
	2, 5,
	M_DrawGenericOptions,
	M_DrawOptionsCogs,
	M_OptionsTick,
	init_routine,
	NULL,
	NULL,
};

menuitem_t OPTIONS_PartyGameplay[] =								//SCS ADD START
{		
	{IT_STRING | IT_CVAR, "Checkpoint Items Number", "How many checkpoints are needed in a race to make item boxes appear?",
		NULL, {.cvar = &cv_toggle_checkpointitemnum_net}, 0, 0},
		
	{IT_HEADER, "Capsules...", NULL,
		NULL, {NULL}, 0, 0},
		
	{IT_STRING | IT_CVAR, "Random Item Capsules", "Randomize contents of item (not ring) capsules.",
		NULL, {.cvar = &cv_toggle_randomcapsules_net}, 0, 0},
		
	{IT_STRING | IT_CVAR, "Item Capsule Respawn", "How long it takes item (not ring) capsules to respawn.",
		NULL, {.cvar = &cv_itemcapsulerespawntime_net}, 0, 0},
		
	{IT_STRING | IT_CVAR, "Randomize Chance", "How often randomized Item Capsules will randomize.",
		NULL, {.cvar = &cv_randomitemcapsulechance_net}, 0, 0},

	{IT_HEADER, "Signposts...", NULL,
		NULL, {NULL}, 0, 0},
		
	{IT_STRING | IT_CVAR, "Multiple Signposts", "Last position from 1st place that will spawn a signpost when you cross the finish line.",
		NULL, {.cvar = &cv_toggle_multi_signposts_net}, 0, 0},  
		
	{IT_STRING | IT_CVAR, "Sign Coloration", "Should 1st, 2nd, and 3rd place signposts be colored gold, silver, and bronze?",
		NULL, {.cvar = &cv_toggle_colorized_signposts_net}, 0, 0},
		
	{IT_STRING | IT_CVAR, "Sign Sizes", "Should each sign after 1st place be smaller than the previous position's sign?",
		NULL, {.cvar = &cv_toggle_scaling_signposts_net}, 0, 0},   
		
	{IT_STRING | IT_CVAR, "Sign Ribbons", "Should a ribbon be tied to signposts for players that cross the finish line with 20 rings?",
		NULL, {.cvar = &cv_toggle_ribbon_signposts_net}, 0, 0}, 
		
	{IT_STRING | IT_CVAR, "Sign Sparkles", "Should 1st place's signpost sparkle if the player achieved perfect EXP during the race?",
		NULL, {.cvar = &cv_toggle_sparkling_signposts_net}, 0, 0},
		
	{IT_HEADER, "Extra Battle Options", NULL,
		NULL, {NULL}, 0, 0},
		
	{IT_STRING | IT_CVAR, "Toggle Combat UFO", "Should the Combat UFO spawn at all during Battle?",
		NULL, {.cvar = &cv_toggle_combatufo_net}, 0, 0},  
		
	{IT_STRING | IT_CVAR, "Toggle Emeralds", "Should the chaos emeralds appear during Battle?",
		NULL, {.cvar = &cv_toggle_battleemeralds_net}, 0, 0},  
		
	{IT_STRING | IT_CVAR, "Combat UFO Spawn Time", "How much time needs to pass before a new Combat UFO spawns once one is destroyed.",
		NULL, {.cvar = &cv_toggle_combatspawntime_net}, 0, 0},
		
	{IT_STRING | IT_CVAR, "Hide Monitor Items", "Should Battle Monitors show a '?' instead of whatever items it contains on its screens?",
		NULL, {.cvar = &cv_hidemonitoritems}, 0, 0},

	{IT_STRING | IT_SUBMENU, "Battle Powerup Toggles", "Change which powerups can appear from Combat UFOs.",
		NULL, {.submenu = &OPTIONS_GameplayPowerupsDef}, 0, 0},		
		
};

menu_t OPTIONS_PartyGameplayDef = {
	sizeof (OPTIONS_PartyGameplay) / sizeof (menuitem_t),
	&OPTIONS_GameplayDef,
	0,
	OPTIONS_PartyGameplay,
	48, 80,
	SKINCOLOR_SCARLET, 0,
	MBF_DRAWBGWHILEPLAYING,
	NULL,
	2, 5,
	M_DrawGenericOptions,
	M_DrawOptionsCogs,
	M_OptionsTick,
	NULL,
	NULL,
	NULL,
};																//SCS ADD END
