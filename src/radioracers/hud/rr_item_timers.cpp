// RadioRacers
//-----------------------------------------------------------------------------
// Copyright (C) 2025 by $HOME
//
// This program is free software distributed under the
// terms of the GNU General Public License, version 2.
// See the 'LICENSE' file for more details.
//-----------------------------------------------------------------------------
/// \file radioracers/hud/rr_item_timers.cpp
/// \brief Backporting a debugging script I wrote back in 2020

#include <algorithm>
#include <functional>
#include <string>
#include <vector>

#include <fmt/format.h>

#include "../rr_hud.h"
#include "../rr_cvar.h"
#include "../../doomstat.h"
#include "../../p_local.h"
#include "../../g_game.h"
#include "../../d_netcmd.h"
#include "../../k_color.h"
#include "../../k_powerup.h"
#include "../../v_draw.hpp"
#include "../../core/static_vec.hpp"

using srb2::Draw;

constexpr const int HARD_Y = 180;
constexpr const int HARD_HIGHER_Y = 160; // For SPB Attacks/Sealed Stars
constexpr const int HARD_X = 160;
constexpr const int SHIFT_X = 17; // To the left, to the left

const std::vector start_boost_patches = {"DBOSA5", "DBOSB5", "DBOSC5"};
const std::vector drift_patches = {"DRIFC3C7", "DRIFD3D7", "DRIFA3A7"};
const std::vector stun_patches = {"STUNA3A7", "STUNB3B7", "STUNC3C7", "STUND3D7", "STUNE3E7"};
const std::vector voltage_patches = {"TRC3B0", "TRC3C0", "TRC3D0", "TRC3E0", "TRC3F0"};
const std::vector spindash_patches = {"SPNDSH1", "SPNDSH2", "SPNDSH3", "SPNDSH4"};					//SCS ADD START
const std::vector stackedboost_patches = {"DRSP1", "DRSP2"};
const std::vector wipeout_patches = {"DIZZA0", "DIZZB0", "DIZZC0", "DIZZD0"};
const std::vector solfirewheel_patches = {"SFWHEEL1", "SFWHEEL2"};									//SCS ADD END

// STRUCTS

struct ItemTimer
{
    int32_t time; // Timer.. time
    std::string patch; // Item graphic
    std::optional<float> patch_scale; // Item scale
    std::pair<int, int> offsets; // Patch offset (x, y)
    std::optional<uint16_t> colormap; // Colormap

    // Straight from Icon struct in powerup.cpp, thank you Jartha xoxoxo
    bool operator<(const ItemTimer& b) const { return time < b.time; }
    bool operator>(const ItemTimer& b) const { return time > b.time; }
};

// STRUCTS


static uint16_t getDriftSparkColor(void) {
    if (stplyr->driftboost > 125) { // Rainbow sparks
        return K_RainbowColor(leveltime);
    } else if (stplyr->driftboost > 85) { // Blue sparks
        return SKINCOLOR_BLUE;
    } else if (stplyr->driftboost > 50) { // Red sparks
        return SKINCOLOR_KETCHUP;
    } else if (stplyr-> driftboost > 20) { // Yellow sparks
        return SKINCOLOR_GOLD;
    }
    return SKINCOLOR_GREY; // Gray sparks
}

std::vector<ItemTimer> getTimers(void) {
    std::vector<ItemTimer> timers;

    // Invincibility
    if (!(gametyperules & GTR_POINTLIMIT)) {
        const std::string invincibility_patch = fmt::format("K_ISINV{0}", (((leveltime % (6*3)) / 3) + 1));
        timers.push_back({stplyr->invincibilitytimer, invincibility_patch});
    }

    // Grow
    if (stplyr->growshrinktimer > 0)
        timers.push_back({stplyr->growshrinktimer, "K_ISGROW"});

    // Shrink
    if (stplyr->growshrinktimer < 0) 
        timers.push_back({abs(stplyr->growshrinktimer), "K_ISSHRK"});

    // Ring boost
    timers.push_back({stplyr->ringboost, "K_ISRING"});
    
    // Boost
    timers.push_back({stplyr->sneakertimer, "K_ISSHOE"});

    // Hyuu
    timers.push_back({stplyr->hyudorotimer, "K_ISHYUD"});
	
    // Stone Shoe
    if(stplyr->stoneShoe && !P_MobjWasRemoved(stplyr->stoneShoe))
        timers.push_back({stplyr->stoneShoe->fuse, "K_ISSTON"});

    // Toxomister
    if (stplyr->toxomisterCloud && !P_MobjWasRemoved(stplyr->toxomisterCloud))
        timers.push_back({stplyr->toxomisterCloud->fuse, "K_ISTOX"});

    // Stun
    if (stplyr->stunned > 0 && !P_MobjWasRemoved(stplyr->flybot)) {
        timers.push_back({
            stplyr->stunned,
            stun_patches[(leveltime % stun_patches.size())],
            0.3,
            {14, 12} 
        });
    }
	
	// Octus Ink
    timers.push_back({stplyr->inkblotchtimer, "INKTAO"});										//SCS ADD
	
	// Sol Wheel Fire
    timers.push_back({											//SCS ADD
        stplyr->solfirewheelstimer, 
        solfirewheel_patches[leveltime % solfirewheel_patches.size()],
        0.4,
        {6, 7}
    });

    // Drift charge
    
    std::pair<int, int> drift_patches_offsets = {12, 17};
    
    int drift_index = (leveltime % drift_patches.size());
    float drift_patch_scale = 0.3;

    // If the player's drift charge is less than stage two, draw the first two patches only.
    // And draw at a slightly smaller scale.
    // Conveys less intensity.
    if (stplyr-> driftboost <= 20) {
        drift_index = ((leveltime % ((drift_patches.size()-1)*2)) / 2);
        drift_patch_scale = 0.2;
    }

    const std::string drift_patch = drift_patches[drift_index];

    timers.push_back({
        stplyr->driftboost, 
        drift_patch, 
        drift_patch_scale, 
        drift_patches_offsets,
        getDriftSparkColor()
    });

    // Start boost
    timers.push_back({
        stplyr->startboost, 
        start_boost_patches[leveltime % start_boost_patches.size()], 
        0.2, 
        {14, 17}, 
        K_RainbowColor(leveltime)
    });
	
    // Neo Start boost														//SCS ADD
    timers.push_back({
        stplyr->neostartboost, 
        start_boost_patches[leveltime % start_boost_patches.size()], 
        0.2, 
        {14, 17}
    });

    // Voltage timer (trick boost)
    timers.push_back({
        stplyr->trickcharge, 
        voltage_patches[leveltime % voltage_patches.size()],
        0.3,
        {14, 15}
    });

    // Wavedash
    timers.push_back({
        stplyr->wavedashboost,
        "SLPTHLHR",
        0.3,
        {14, 15}
    });
	
    // Spindash timer
    timers.push_back({											//SCS ADD
        stplyr->spindashboost, 
        spindash_patches[leveltime % spindash_patches.size()],
        0.4,
        {6, 9}
    });
	
    // Stacked Boosts
    timers.push_back({											//SCS ADD
        int32_t(stplyr->numboosts*TICRATE), 
        stackedboost_patches[leveltime % stackedboost_patches.size()],
        0.4,
        {6, 7}
    });
	
    // Wipeout
	if (stplyr->spinouttimer > stplyr->wipeoutslow)
	{
		timers.push_back({											//SCS ADD
			stplyr->spinouttimer, 
			wipeout_patches[leveltime % wipeout_patches.size()],
			0.5,
			{4, 6}
		});		
	}
	else
	{
		timers.push_back({											//SCS ADD
			stplyr->wipeoutslow, 
			wipeout_patches[leveltime % wipeout_patches.size()],
			0.5,
			{4, 6}
		});				
	}

    // FAULT!
    if ((stplyr->pflags & PF_VOID || stplyr->pflags & PF_FAULT)) {
        if (stplyr->mo)
            timers.push_back({stplyr->mo->hitlag, "K_NOBLNS", {}, {7, 6}});
    }

    // Battle powerups
    if (gametyperules & GTR_POINTLIMIT) {
        for (int k = FIRSTPOWERUP; k < ENDOFPOWERUPS; ++k)
        {
            const kartitems_t powerup = static_cast<kartitems_t>(k);
            const int letter = 'A' + (powerup - FIRSTPOWERUP); 

            timers.push_back({
                static_cast<int32_t>(K_PowerUpRemaining(stplyr, powerup)),
                fmt::format("PWRS{0:c}L{0:c}R", letter),
                {},
                {15, 18},
                stplyr->skincolor
            });
        }
    }

    // And, sort.
    std::stable_sort(timers.begin(), timers.end(), std::greater<ItemTimer>());

    return timers;
}

/**
 * Draw item timers for the stplyr (you) in the bottom-middle of the screen.
 */
void RR_DrawItemTimers(void)
{   
    /**
     * Not supporting splitscreen, never ever
     * Don't bother drawing these in a race.. space is occupied by the battle timers 
     */
    if (r_splitscreen > 0 || (P_MobjWasRemoved(stplyr->mo) || stplyr->mo == NULL || stplyr->exiting))
        return;

    std::vector<ItemTimer> timers = getTimers();

    int32_t start_x = HARD_X;
    int32_t x_offset = -SHIFT_X;
    for (const ItemTimer& t : timers) {
        if (t.time <= 0)
            continue;
        x_offset += SHIFT_X;
    }
    start_x -= (x_offset / 2);

    const int32_t draw_flags = V_SNAPTOBOTTOM;
    const dboolean usingProgressionBar = (gametype == GT_SPECIAL || (modeattacking & ATTACKING_SPB));
    int32_t start_y = ((HARD_Y * FRACUNIT) + (cv_gingeritemtimersoffset.value)) >> FRACBITS;
    
    // Enforcing a higher position for the timers during attacking modes
    // So players don't have to keep hotswapping their timer positions between modes
    if (usingProgressionBar)
        start_y = HARD_HIGHER_Y;
    
    Draw timer_row = Draw(start_x, start_y)
        .font(Draw::Font::kThin)
        .align(Draw::Align::kCenter).flags(draw_flags);
    
    for (const ItemTimer& t : timers) {
        if (t.time <= 0) continue;

        const int32_t centiseconds = G_TicsToCentiseconds(t.time);
        const int32_t seconds = G_TicsToSeconds(t.time);
        int32_t extra_flags = draw_flags;

        // Slow fade out
        if (seconds == 0 && centiseconds <= 9) {                
            extra_flags |= (static_cast<transnum_t>(abs(centiseconds - 10)) << V_ALPHASHIFT);
        }

        // First the graphic
        int graphic_x = -15;
        int graphic_y = -10;

        // If a patch doesn't have offsets, the pair will default to {0, 0}
        graphic_x += t.offsets.first;
        graphic_y += t.offsets.second;

        timer_row
            .xy(graphic_x, graphic_y)
            .scale(t.patch_scale.has_value() ? t.patch_scale.value() : 0.6)
            .colormap(t.colormap.has_value()? t.colormap.value(): SKINCOLOR_NONE)
            .flags(extra_flags)
            .patch(t.patch);

        // Then the time
        const int32_t timer_text_y = (cv_gingeritemtimersbiggertext.value) ? 5 : 10;
        const float timer_text_scale = (cv_gingeritemtimersbiggertext.value) ? 0.9 : 0.7;
        timer_row
            .y(timer_text_y)
            .scale(timer_text_scale)
            .flags(extra_flags)
            .text("{}.{}", seconds, centiseconds);

        // And shift
        timer_row = timer_row.x(SHIFT_X);
    }
    
}