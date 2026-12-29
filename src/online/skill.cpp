// skill.h.
#include "skill.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace pgr4::online {

namespace {

// One race's own luck, squared: half the newcomer's doubt (the paper's beta; the game's own match quality
// has the same 0.25, sub_828A9720).
constexpr double kLuck = 0.25;
// Two players of the same worth end together 10 times in 100, the paper's own share: the inverse of the
// normal law at 0.55.
constexpr double kDrawAt = 0.12566134685507402;
constexpr int kRoundsMost = 200;
constexpr double kSettled = 1e-12;

double Density(double x) { return std::exp(-x * x / 2) / std::sqrt(2 * std::numbers::pi); }
double Below(double x) { return std::erfc(-x / std::numbers::sqrt2) / 2; }

// The normal law by its precision and its precision times its mean.
struct Law {
  double precision = 0, weighted = 0;
  static Law Of(double mean, double variance) { return {1 / variance, mean / variance}; }
  double Mean() const { return weighted / precision; }
  double Variance() const { return 1 / precision; }
  Law operator*(const Law& other) const {
    return {precision + other.precision, weighted + other.weighted};
  }
};

struct Correction {
  double v, w;
};

// The first ended before the second, by more than `margin`.
Correction Won(double t, double margin) {
  const double below = Below(t - margin);
  if (below < 1e-300) return {margin - t, 1};
  const double v = Density(t - margin) / below;
  return {v, v * (v + t - margin)};
}

// They ended together. Worked out on the side where the law's tail keeps its digits.
Correction Drawn(double t, double margin) {
  const double far = std::abs(t);
  const double high = margin - far, low = -margin - far;
  const double between = Below(high) - Below(low);
  double v = high, w = 1;
  if (between > 1e-300) {
    v = (Density(low) - Density(high)) / between;
    w = v * v + (high * Density(high) - low * Density(low)) / between;
  }
  return {t < 0 ? -v : v, w};
}

}  // namespace

std::vector<std::vector<Skill>> Rated(const std::vector<SkillTeam>& teams, double weight) {
  std::vector<std::vector<Skill>> rated;
  for (const SkillTeam& team : teams) rated.push_back(team.players);

  std::vector<size_t> order;
  for (size_t i = 0; i < teams.size(); ++i)
    if (!teams[i].players.empty()) order.push_back(i);
  const size_t count = order.size();
  if (count < 2 || !(weight > 0)) return rated;
  std::stable_sort(order.begin(), order.end(),
                   [&](size_t a, size_t b) { return teams[a].score > teams[b].score; });

  // What each team is worth today: the sum of its players, their changes with time and their luck.
  std::vector<Law> own(count);
  for (size_t i = 0; i < count; ++i) {
    double mean = 0, variance = 0;
    for (const Skill& skill : teams[order[i]].players) {
      mean += skill.mu;
      variance += skill.sigma * skill.sigma + kSkillDrift + kLuck;
    }
    own[i] = Law::Of(mean, variance);
  }

  // Each compared with the next, back and forth until nothing moves any more. What a team learns from the
  // one before it, from the one after it, and what each comparison said last.
  std::vector<Law> before(count), after(count), said(count - 1);
  for (int round = 0; round < kRoundsMost; ++round) {
    double moved = 0;
    const auto compare = [&](size_t i) {
      const Law first = own[i] * before[i], second = own[i + 1] * after[i + 1];
      const double mean = first.Mean() - second.Mean();
      const double variance = first.Variance() + second.Variance();
      const double spread = std::sqrt(variance);
      const size_t players = teams[order[i]].players.size() + teams[order[i + 1]].players.size();
      const double margin = kDrawAt * std::sqrt(double(players) * kLuck) / spread;
      const auto [v, w] = teams[order[i]].score == teams[order[i + 1]].score
                              ? Drawn(mean / spread, margin)
                              : Won(mean / spread, margin);
      // A result foreseen beyond the last digit teaches nothing, one never foreseen leaves no doubt.
      const double left = variance * std::clamp(1 - w, 1e-12, 1.0);
      const Law now{1 / left - 1 / variance, (mean + spread * v) / left - mean / variance};
      moved = std::max({moved, std::abs(now.precision - said[i].precision),
                        std::abs(now.weighted - said[i].weighted)});
      said[i] = now;
      if (!(now.precision > 1e-12)) {
        after[i] = before[i + 1] = {};
        return;
      }
      after[i] = Law::Of(now.Mean() + second.Mean(), now.Variance() + second.Variance());
      before[i + 1] = Law::Of(first.Mean() - now.Mean(), now.Variance() + first.Variance());
    };
    for (size_t i = 0; i + 1 < count; ++i) compare(i);
    for (size_t i = count - 1; i-- > 0;) compare(i);
    if (moved < kSettled) break;
  }

  for (size_t i = 0; i < count; ++i) {
    const Law team = before[i] * after[i];
    const std::vector<Skill>& players = teams[order[i]].players;
    for (size_t j = 0; j < players.size(); ++j) {
      const Skill& old = players[j];
      Law whole = Law::Of(old.mu, old.sigma * old.sigma + kSkillDrift);
      if (team.precision > 0) {
        double others = 0, doubt = kLuck;
        for (size_t k = 0; k < players.size(); ++k) {
          if (k == j) continue;
          others += players[k].mu;
          doubt += players[k].sigma * players[k].sigma + kSkillDrift + kLuck;
        }
        whole = whole * Law::Of(team.Mean() - others, team.Variance() + doubt);
      }
      // Only a part of the result counts: Microsoft's own way (patent EP1872837, paragraph 47).
      const double was = old.sigma * old.sigma, is = whole.Variance();
      const double share = weight * was + (1 - weight) * is;
      rated[order[i]][j] = {(weight * whole.Mean() * was + (1 - weight) * old.mu * is) / share,
                            std::sqrt(was * is / share)};
    }
  }
  return rated;
}

int LevelOf(const Skill& skill) {
  // 6: the end of the scale, twice the newcomer's mean.
  const double level = std::floor((skill.mu - 3 * skill.sigma) * kLevelMost / 6);
  return int(std::clamp(level, 1.0, double(kLevelMost)));
}

}  // namespace pgr4::online
