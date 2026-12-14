#include "player_rating.h"

#include <algorithm>
#include <cmath>

namespace PlayerRating {
namespace {

// The tables below are the games' own rating data (defaultdata/skills in each game's gamedata.mempack), in the
// games' role order: 0 FullBack, 1 Winger, 2 Centre, 3 FiveEighth, 4 HalfBack, 5 Prop, 6 Hooker, 7 SecondRow,
// 8 Lock (Rugby 25: its 23 roles, as StringArrays.cs lists them).

// Rugby League 26 (gamedata.mempack defaultdata/skills): RatingWeights + RoleSkillModifiers, by role.
const char* const kRl26Items[27] = {"strength", "aggression", "injuryTolerance", "tackle", "driveTackle", "diveTackle", "impactTackle", "agility", "stamina", "acceleration", "sprintSpeed", "groundKick", "puntKick", "chipKick", "bombKick", "fieldgoalKick", "placeKick", "basicPass", "longPass", "offload", "contestedCollect", "diveCollect", "ballStrip", "dummyPass", "fend", "sideStep", "breakTackle"};
const int kRl26Category[27] = {0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4};
const float kRl26Weights[9][27] = {
    {1.1f, 1.1f, 1.0f, 0.6f, 1.0f, 0.9f, 0.9f, 0.9f, 0.9f, 1.0f, 1.0f, 0.9f, 0.9f, 0.9f, 0.9f, 0.5f, 0.5f, 0.8f, 0.8f, 0.65f, 0.7f, 0.75f, 0.15f, 1.05f, 1.15f, 0.9f, 1.05f},
    {0.95f, 0.9f, 0.9f, 0.7f, 0.8f, 0.8f, 0.8f, 0.85f, 1.3f, 0.9f, 0.85f, 0.95f, 0.95f, 0.9f, 0.95f, 0.65f, 0.6f, 1.0f, 0.8f, 0.7f, 0.9f, 1.0f, 0.05f, 0.8f, 1.0f, 1.0f, 1.0f},
    {0.6f, 0.7f, 0.7f, 0.7f, 0.7f, 0.8f, 0.75f, 1.0f, 1.0f, 0.8f, 0.8f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.8f, 0.8f, 0.8f, 0.15f, 0.9f, 1.0f, 1.0f, 1.0f},
    {0.6f, 1.0f, 1.7f, 0.6f, 0.6f, 0.3f, 0.5f, 0.4f, 0.5f, 0.5f, 1.4f, 1.1f, 1.1f, 1.15f, 1.15f, 1.0f, 1.0f, 1.2f, 1.15f, 0.6f, 0.7f, 0.7f, 0.15f, 1.2f, 0.9f, 0.9f, 0.9f},
    {0.9f, 1.0f, 1.1f, 1.0f, 0.9f, 0.9f, 0.9f, 0.9f, 0.9f, 0.75f, 1.1f, 1.4f, 1.45f, 0.7f, 1.45f, 0.5f, 0.5f, 1.0f, 0.95f, 0.4f, 0.4f, 0.4f, 0.1f, 0.85f, 0.85f, 0.85f, 0.85f},
    {0.8f, 1.0f, 0.8f, 0.9f, 0.85f, 1.05f, 0.9f, 0.9f, 1.15f, 0.9f, 0.85f, 0.8f, 0.8f, 0.8f, 0.8f, 1.0f, 1.0f, 0.85f, 0.85f, 0.85f, 0.8f, 0.65f, 0.15f, 0.85f, 0.85f, 0.9f, 0.95f},
    {0.9f, 1.0f, 1.0f, 0.7f, 0.7f, 0.8f, 1.0f, 0.9f, 1.2f, 0.7f, 0.9f, 0.9f, 0.9f, 0.85f, 1.0f, 0.8f, 0.8f, 1.25f, 1.25f, 0.7f, 0.75f, 0.75f, 0.1f, 1.2f, 0.6f, 0.7f, 0.65f},
    {1.05f, 1.0f, 0.8f, 1.0f, 1.2f, 1.2f, 0.85f, 0.8f, 1.05f, 0.85f, 0.8f, 0.9f, 0.8f, 0.8f, 0.9f, 0.5f, 0.5f, 0.9f, 0.7f, 1.0f, 0.8f, 0.7f, 0.1f, 0.8f, 1.0f, 1.0f, 1.0f},
    {1.2f, 1.1f, 1.1f, 1.1f, 1.05f, 1.15f, 1.15f, 0.75f, 1.0f, 0.75f, 0.8f, 0.85f, 0.75f, 0.75f, 0.85f, 0.5f, 0.5f, 0.9f, 0.7f, 0.8f, 0.8f, 0.7f, 0.15f, 0.8f, 1.1f, 0.8f, 0.9f},
};
const float kRl26CategoryWeights[9][5] = {
    {1.0f, 1.35f, 0.75f, 1.1f, 1.05f},
    {1.0f, 1.35f, 0.8f, 1.0f, 1.1f},
    {1.1f, 1.15f, 0.9f, 1.0f, 1.1f},
    {0.9f, 0.95f, 1.2f, 1.0f, 1.2f},
    {0.9f, 1.0f, 1.15f, 1.1f, 1.1f},
    {1.2f, 1.1f, 0.8f, 1.0f, 1.15f},
    {1.1f, 1.1f, 1.05f, 1.0f, 1.1f},
    {1.2f, 1.05f, 0.8f, 1.0f, 1.2f},
    {1.2f, 1.0f, 0.8f, 1.1f, 1.15f},
};
const int kRl26Modifiers[9][27] = {
    {0, 0, -2, -2, 0, 0, 0, 2, 3, 0, 1, -1, 0, -4, -3, -1, -5, 0, 0, 0, 4, 5, 0, 0, 0, 2, 1},
    {0, 0, 0, 0, 0, 0, 0, 2, 1, 4, 3, 0, -2, -2, -1, -3, -5, 0, 0, -1, 0, 2, 0, -4, 0, 5, 1},
    {5, 0, 0, 0, 0, -2, 2, 0, 1, 2, 1, -1, -2, -1, 0, -3, -5, 0, 0, 0, 0, 0, 0, -4, 0, 4, 3},
    {-2, 0, 0, 0, 0, -3, 0, -4, 0, -2, -1, 0, 5, 0, 2, 1, -5, 4, 3, 0, 0, 0, 0, 2, -1, 1, 0},
    {-4, 0, 0, 0, 0, -2, 0, -5, -3, 0, -1, 0, 3, 2, 5, 1, -2, 2, 4, 0, 0, 0, 0, 1, -1, 0, 0},
    {0, 0, 0, 4, 2, 2, 5, 0, 0, 0, -1, -1, -2, -3, -2, -4, -5, 0, 0, 3, 1, 1, 0, 0, 0, 0, 0},
    {-2, 0, 0, 1, 0, 2, 0, 1, 3, -4, 0, 0, 0, -1, 0, 0, -5, 5, 4, -1, 0, 2, 0, 0, -3, 0, -2},
    {2, 0, 0, 3, 2, 0, 4, -1, 0, 0, 0, -1, -2, -3, -2, -4, -5, 0, 0, 5, 1, 0, 0, 0, 0, 0, 1},
    {1, 0, 0, 5, 2, 2, 4, -1, 0, 0, 0, -1, -2, -3, -2, -4, -5, 0, 0, 3, 1, 0, 0, 0, 0, 0, 0},
};

// Rugby 25 (gamedata.mempack defaultdata/skills): RatingWeights + Caps, by role (StringArrays.cs Roles order).
const char* const kR25Items[24] = {"strength", "agility", "acceleration", "sprintSpeed", "balance", "stamina", "focus", "leadership", "determination", "discipline", "rucking", "scrummaging", "tackling", "breakTackle", "fending", "evasion", "kickingAccuracy", "kickingPower", "goalKicking", "passing", "aerialSkills", "offload", "jackal", "intercepting"};
const int kR25Weights[23][24] = {
    {1, 99, 99, 99, 1, 1, 99, 1, 1, 1, 1, 1, 99, 1, 1, 1, 1, 1, 1, 1, 99, 1, 1, 1},
    {5, 10, 99, 99, 10, 10, 10, 10, 99, 10, 5, 5, 5, 99, 10, 99, 10, 5, 5, 10, 10, 10, 5, 10},
    {5, 10, 99, 99, 10, 10, 10, 10, 99, 10, 5, 5, 5, 99, 10, 99, 10, 5, 5, 10, 10, 10, 5, 10},
    {5, 10, 99, 99, 10, 10, 10, 10, 99, 10, 5, 5, 10, 10, 10, 99, 10, 5, 5, 10, 10, 10, 5, 10},
    {1, 99, 5, 99, 5, 5, 99, 5, 99, 5, 1, 1, 5, 99, 5, 99, 5, 5, 1, 99, 5, 5, 1, 1},
    {1, 99, 5, 99, 5, 5, 99, 5, 99, 5, 1, 1, 5, 99, 5, 99, 5, 5, 1, 99, 5, 5, 1, 1},
    {1, 10, 10, 99, 10, 10, 99, 10, 99, 10, 1, 1, 10, 99, 10, 99, 10, 10, 1, 99, 10, 10, 1, 1},
    {1, 5, 5, 5, 5, 5, 99, 99, 5, 1, 1, 1, 5, 5, 5, 5, 5, 5, 1, 99, 1, 5, 1, 1},
    {1, 5, 5, 5, 5, 99, 99, 5, 5, 1, 1, 1, 5, 1, 1, 5, 5, 5, 1, 99, 1, 1, 1, 1},
    {1, 5, 5, 5, 5, 5, 99, 99, 5, 1, 1, 1, 5, 5, 5, 5, 5, 5, 1, 99, 1, 5, 1, 1},
    {1, 5, 5, 5, 5, 99, 99, 5, 5, 1, 1, 1, 5, 1, 1, 5, 5, 5, 1, 99, 1, 1, 1, 1},
    {99, 1, 1, 1, 1, 1, 99, 1, 5, 5, 99, 99, 5, 5, 5, 1, 1, 1, 1, 1, 1, 1, 1, 1},
    {99, 1, 1, 1, 1, 1, 99, 1, 5, 5, 99, 99, 5, 5, 5, 1, 1, 1, 1, 1, 1, 1, 1, 1},
    {99, 2, 2, 2, 2, 2, 99, 2, 10, 10, 99, 99, 10, 10, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2},
    {5, 1, 1, 1, 1, 1, 99, 5, 99, 5, 99, 5, 99, 5, 5, 1, 1, 1, 1, 1, 1, 1, 5, 1},
    {1, 1, 1, 1, 1, 1, 99, 1, 1, 1, 99, 1, 99, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
    {1, 1, 1, 1, 1, 1, 99, 1, 1, 1, 99, 1, 99, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
    {1, 1, 1, 1, 1, 1, 99, 1, 1, 1, 99, 1, 99, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
    {10, 1, 1, 10, 10, 1, 99, 10, 99, 1, 10, 10, 99, 10, 10, 1, 1, 1, 1, 1, 1, 1, 99, 1},
    {10, 1, 1, 10, 10, 1, 99, 10, 99, 1, 10, 10, 99, 10, 10, 1, 1, 1, 1, 1, 1, 1, 99, 1},
    {10, 1, 1, 10, 10, 1, 99, 10, 99, 1, 10, 10, 99, 10, 10, 1, 1, 1, 1, 1, 1, 1, 99, 1},
    {5, 1, 1, 5, 5, 1, 99, 5, 99, 1, 5, 5, 99, 99, 5, 1, 1, 1, 1, 1, 1, 1, 99, 1},
    {5, 1, 5, 5, 5, 1, 99, 5, 5, 1, 5, 5, 99, 99, 5, 1, 1, 1, 1, 5, 1, 5, 99, 1},
};
const int kR25Caps[23][24] = {
    {99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99},
    {99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99},
    {99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99},
    {99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99},
    {99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99},
    {99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99},
    {99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99},
    {99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99},
    {99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99},
    {99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99},
    {99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99},
    {99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99},
    {99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99},
    {99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99},
    {99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99},
    {99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99},
    {99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99},
    {99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99},
    {99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99},
    {99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99},
    {99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99},
    {99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99},
    {99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99},
};

// Rugby League Live 4 (gamedata.mempack defaultdata/skills): RatingWeights (0 = not counted) + Caps, by role.
const char* const kRll4Items[30] = {"agility", "fitness", "sprintSpeed", "strength", "acceleration", "aggression", "injuryTolerance", "grubberKick", "puntKick", "chipKick", "bombKick", "fieldgoalKick", "placeKick", "dropKick", "kickForTouch", "basicPass", "longPass", "offload", "dummyPass", "fend", "sideStep", "breakTackle", "tackle", "driveTackle", "ballStrip", "diveTackle", "impactTackle", "contestedCollect", "diveCollect", "toePoke"};
const int kRll4Weights[9][30] = {
    {99, 99, 99, 99, 99, 99, 99, 0, 0, 0, 0, 0, 0, 0, 0, 99, 99, 0, 0, 0, 99, 0, 0, 0, 0, 0, 0, 99, 0, 0},
    {99, 99, 99, 99, 99, 99, 99, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 99, 99, 99, 99, 99, 99, 99, 0, 99, 0, 99, 99, 0},
    {99, 99, 99, 99, 99, 99, 99, 0, 0, 0, 0, 0, 0, 0, 0, 99, 0, 99, 99, 0, 99, 0, 99, 0, 0, 0, 0, 99, 0, 0},
    {99, 99, 99, 99, 99, 99, 99, 99, 99, 0, 99, 99, 0, 0, 0, 99, 99, 0, 99, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {99, 99, 99, 99, 99, 99, 99, 99, 99, 0, 99, 99, 0, 0, 0, 99, 99, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {99, 99, 99, 99, 99, 99, 99, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 99, 0, 99, 0, 99, 99, 99, 0, 0, 99, 0, 0, 0},
    {99, 99, 99, 99, 99, 99, 99, 99, 99, 0, 0, 0, 0, 0, 0, 99, 99, 99, 99, 0, 99, 0, 99, 0, 0, 0, 0, 0, 0, 0},
    {99, 99, 99, 99, 99, 99, 99, 0, 0, 0, 0, 0, 0, 0, 0, 99, 0, 99, 0, 99, 99, 99, 99, 99, 0, 99, 0, 0, 0, 0},
    {99, 99, 99, 99, 99, 99, 99, 0, 0, 0, 0, 0, 0, 0, 0, 99, 0, 99, 0, 99, 0, 99, 99, 99, 0, 0, 0, 0, 0, 0},
};
const int kRll4Caps[9][30] = {
    {99, 99, 99, 90, 99, 90, 85, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99},
    {99, 99, 99, 90, 99, 90, 85, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99},
    {99, 99, 99, 90, 99, 90, 85, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99},
    {99, 99, 95, 95, 99, 90, 85, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99},
    {99, 99, 95, 95, 99, 90, 85, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99},
    {90, 85, 80, 99, 99, 90, 90, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99},
    {95, 99, 90, 90, 99, 95, 95, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99},
    {95, 85, 85, 99, 99, 90, 90, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99},
    {90, 95, 85, 99, 99, 90, 90, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99},
};

// Rugby League Live 3 (playerrating_config RoleAttributeWeightMap), stats speed, strength, technique, footwork
// (the config's "kick"), agility, fitness, strategy: backs (fullback, winger, centre), halves, forwards, hooker.
const char* const kRll3Items[7] = {"speed", "strength", "technique", "footwork", "agility", "fitness", "strategy"};
const float kRll3Back[7] = {30, 15, 10, 20, 5, 10, 10};
const float kRll3Half[7] = {10, 5, 15, 15, 10, 10, 35};
const float kRll3Forward[7] = {10, 45, 10, 10, 5, 20, 0};
const float kRll3Hooker[7] = {0, 5, 30, 15, 0, 5, 45};

int value(const Stat& stat, const char* name) {
    const int v = stat ? stat(name) : -1;
    return v < 0 ? 0 : v;
}

// rll3.exe 0x626290: sum(weight * stat) * 0.0099 + 0.5, truncated.
int rateRll3(int role, const Stat& stat) {
    if (role < 0 || role > 8)
        return 0;
    const float* w = role <= 2 ? kRll3Back : role <= 4 ? kRll3Half : role == 6 ? kRll3Hooker : kRll3Forward;
    float sum = 0;
    for (int i = 0; i < 7; ++i)
        sum += static_cast<float>(value(stat, kRll3Items[i])) * w[i];
    return static_cast<int>(std::floor(static_cast<double>(sum) * static_cast<double>(0.0099f) + 0.5));
}

// rll4.exe 0x140686ab0 / 0x1406863f0: the stats the role counts, sum(stat) / sum(cap) * 99, clamped, truncated.
int rateRll4(int role, const Stat& stat) {
    if (role < 0 || role > 8)
        return 0;
    int sum = 0, caps = 0;
    for (int i = 0; i < 30; ++i) {
        if (!kRll4Weights[role][i])
            continue;
        sum += value(stat, kRll4Items[i]);
        caps += kRll4Caps[role][i];
    }
    if (caps <= 0)
        return 0;
    const float r = static_cast<float>(sum) / static_cast<float>(caps) * 99.0f;
    return static_cast<int>(std::clamp(r, 0.0f, 99.0f));
}

// rugbyleague1.exe 0x140b10a30 (ratePlayer) / 0x140b11340 (a category).
int rateRl26(int role, const Stat& stat) {
    if (role < 0 || role > 8)
        return 0;
    float total = 0;
    for (int c = 0; c < 5; ++c) {
        float sum = 0, weights = 0;
        for (int i = 0; i < 27; ++i) {
            if (kRl26Category[i] != c)
                continue;
            const float w = kRl26Weights[role][i];
            weights += w;
            const int v = std::clamp(value(stat, kRl26Items[i]) + kRl26Modifiers[role][i], 0, 99);
            sum += static_cast<float>(v) * (1.0f / 99.0f) * w;
        }
        const float category = weights > 0 ? std::clamp(sum / weights * 100.0f, 0.0f, 99.0f) : 0.0f;
        total += kRl26CategoryWeights[role][c] * category;
    }
    return static_cast<int>(std::clamp(total * 0.2f, 0.0f, 99.0f));
}

// rugby24.exe 0x140a78e20 / 0x140a78ea0: the weighted stats and caps (weight / 99), each sum truncated,
// stats / caps * 99 + 0.5, clamped, truncated.
int rateR25(int role, const Stat& stat) {
    if (role < 0 || role > 22)
        return 0;
    float sum = 0, caps = 0;
    for (int i = 0; i < 24; ++i) {
        if (kR25Weights[role][i] <= 0)
            continue;
        const float w = static_cast<float>(kR25Weights[role][i]) * (1.0f / 99.0f);
        sum += static_cast<float>(value(stat, kR25Items[i])) * w;
        caps += static_cast<float>(kR25Caps[role][i]) * w;
    }
    const int s = static_cast<int>(sum), c = static_cast<int>(caps);
    if (c <= 0)
        return 0;
    const float r = static_cast<float>(s) / static_cast<float>(c) * 99.0f + 0.5f;
    return static_cast<int>(std::clamp(r, 0.0f, 99.0f));
}

} // namespace

int rate(Game game, int role, const Stat& stat) {
    switch (game) {
    case Game::Rll3: return rateRll3(role, stat);
    case Game::Rll4: return rateRll4(role, stat);
    case Game::Rl26: return rateRl26(role, stat);
    case Game::R25: return rateR25(role, stat);
    }
    return 0;
}

int team(const int* ratings, int count) {
    if (!ratings || count <= 0)
        return 0;
    long long sum = 0;
    for (int i = 0; i < count; ++i)
        sum += ratings[i];
    return static_cast<int>(static_cast<float>(sum) / static_cast<float>(count) + 0.5f);
}

} // namespace PlayerRating
