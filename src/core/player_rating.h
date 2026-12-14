#ifndef PLAYER_RATING_H
#define PLAYER_RATING_H

#include <functional>

#ifndef PLAYER_RATING_NO_QT
#include <QList>
#include <QString>
#include <QStringList>
#endif

/// The games' own player and team ratings (OVR), worked out from the game executables and their rating data:
///
///   Rugby League Live 3   rll3.exe CPlayerRating + flatluadata script-config.design.playerrating_config
///                         RoleAttributeWeightMap: round(0.0099 * sum(weight * stat)) over the 7 stats.
///   Rugby League Live 4   rll4.exe + gamedata.mempack defaultdata/skills: the stats a role counts (RatingWeights),
///                         sum(stat) / sum(cap) * 99, truncated.
///   Rugby League 26       rugbyleague1.exe CPlayerRating::ratePlayer + defaultdata/skills: per category, the weighted
///                         mean of clamp(stat + role modifier, 0, 99); 0.2 * the category weighted sum, truncated.
///   Rugby 25              rugby24.exe CPlayerRating::ratePlayerSkillsAndAttributes + defaultdata/skills: the
///                         RatingWeights weighted stats over the weighted caps * 99, rounded.
///   Team rating           NClubRating::RateClub: the mean of the lineup's player ratings (shown rounded).
namespace PlayerRating {

enum class Game { Rll3, Rll4, Rl26, R25 };

/// A player's stat by the game's own name ("strength", "injuryTolerance", "technique", ...), or -1 when the
/// player has no such stat.
using Stat = std::function<int(const char* name)>;

/// The OVR of a player in a role (the primary role, as the games show it). 0 for an unknown role.
int rate(Game game, int role, const Stat& stat);

/// The team rating: the rounded mean of the lineup players' ratings (0 for none).
int team(const int* ratings, int count);

#ifndef PLAYER_RATING_NO_QT
inline int team(const QList<int>& ratings) {
    return team(ratings.constData(), static_cast<int>(ratings.size()));
}

/// The names an editor's field for a game stat may have: the name itself, then the older / save names
/// (injuryTolerance = durability, aggression = discipline in the save editors, groundKick = grubberKick).
inline QStringList keyCandidates(const char* name) {
    const QString n = QString::fromLatin1(name);
    if (n == QLatin1StringView("injuryTolerance"))
        return {n, QStringLiteral("durability")};
    if (n == QLatin1StringView("aggression"))
        return {n, QStringLiteral("discipline")};
    if (n == QLatin1StringView("groundKick"))
        return {n, QStringLiteral("grubberKick")};
    if (n == QLatin1StringView("grubberKick"))
        return {n, QStringLiteral("groundKick")};
    if (n == QLatin1StringView("stamina"))
        return {n, QStringLiteral("fitness")};
    return {n};
}

/// The key in `keys` for a stat: equal to a candidate name, or ending in "." + it ("technicalAbility.strength").
inline QString findKey(const QStringList& keys, const char* name) {
    for (const auto cList = keyCandidates(name); const QString& c : cList) {
        const QString dotted = QLatin1Char('.') + c;
        for (const QString& k : keys)
            if (k == c || k.endsWith(dotted))
                return k;
    }
    return {};
}
#endif

} // namespace PlayerRating

#endif // PLAYER_RATING_H
