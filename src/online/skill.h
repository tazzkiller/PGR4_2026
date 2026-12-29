// A player's level in the ranked matches (27/12/2026, docs/plan_en_ligne.md, step 7). Xbox LIVE worked it
// out for the game: a mean and a doubt, of which the game only shows a level from 1 to 50. The rating is
// the published one (Herbrich, Minka and Graepel, "TrueSkill: A Bayesian Skill Rating System", 2006:
// table 1 and figure 1) on the game's own scale, whose newcomer has 3 and 1 (what the game itself takes
// for a player without a record, sub_82673CD8 and sub_825DE130).
#pragma once

#include <cstdint>
#include <vector>

namespace pgr4::online {

struct Skill {
  double mu = 3, sigma = 1;
  bool operator==(const Skill&) const = default;
};

// Those who raced together: one player alone, or a team.
struct SkillTeam {
  int64_t score = 0;  // the greater the better, equal for a draw
  std::vector<Skill> players;
};

// What each becomes, in the same order. `weight`: how much of the result counts, 0 to 1 (the game asks
// for 25 in 100: its property 0x1000800D). Fewer than two teams: unchanged.
std::vector<std::vector<Skill>> Rated(const std::vector<SkillTeam>& teams, double weight);

// What the game shows of it, from the first result on: a whole number, rounded down (Tazz, 27/12/2026).
constexpr int kLevelMost = 50;
int LevelOf(const Skill& skill);

// The doubt may only grow by this between two results, squared: a player's own changes with time.
constexpr double kSkillDrift = (1.0 / 100) * (1.0 / 100);

}  // namespace pgr4::online
