#include "network/CoopBattle.h"

#include <cstdlib>
#include <iostream>
#include <string>

namespace {

void check(bool condition, const char* message)
{
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(1);
    }
}

int findCard(const net::PlayerView& player, const std::string& id)
{
    for (std::size_t i = 0; i < player.hand.size(); ++i) {
        if (player.hand[i].id == id) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

}  // namespace

int main()
{
    // Exercise every pairing (same or different character) using real characters:
    // hero 0 = milk_dragon, hero 1 = sukuna.
    for (int host = 0; host <= 1; ++host) {
        for (int guest = 0; guest <= 1; ++guest) {
            net::RoomState pair;
            pair.players[0].hero = host;
            pair.players[1].hero = guest;
            pair.players[0].ready = pair.players[1].ready = true;
            net::CoopBattle match;
            check(match.start(pair, 7), "all co-op decks pass ownership checks");
            for (int round = 1; round <= 2; ++round) {
                for (int seat = 0; seat < 2; ++seat) {
                    const int hero = seat == 0 ? host : guest;
                    const auto& player = pair.players[seat];
                    check(player.maxHp == (hero == 0 ? 70 : 80), "real character max hp");
                    check(player.block == 0, "no co-op-only guard passive");
                    check(player.energy == 3, "no co-op-only energy passive");
                }
                if (round == 1) {
                    std::string reason;
                    check(match.endTurn(pair, 0, reason) && match.endTurn(pair, 1, reason),
                          "both players can finish the first round");
                }
            }
        }
    }

    net::RoomState state;
    state.players[0].hero = 0;
    state.players[1].hero = 1;
    state.players[0].ready = true;
    state.players[1].ready = false;

    net::CoopBattle battle;
    check(!battle.start(state, 7), "both players must be ready");
    state.players[1].ready = true;
    check(battle.start(state, 7), "ready players can start");
    check(state.phase == net::Phase::Fighting, "fight phase starts");
    check(state.active == 0 && state.round == 1, "host acts first");
    check(state.enemyHp == 124, "shared boss starts at full health");
    check(state.players[0].hp == 70 && state.players[1].hp == 80,
          "milk dragon and sukuna use their real health totals");
    check(state.players[0].block == 0, "milk dragon starts without extra block");
    check(state.players[1].energy == 3, "sukuna starts with normal energy");
    check(!state.players[0].hand.empty() &&
          !state.players[1].hand.empty(), "both players draw a hand");

    std::string error;
    const int firstStrike = findCard(state.players[0], "strike");
    const int secondStrike = findCard(state.players[1], "strike");
    check(firstStrike >= 0 && secondStrike >= 0,
          "both decks contain a strike");

    const int enemyHealth = state.enemyHp;
    const std::size_t firstHandSize = state.players[0].hand.size();
    check(!battle.play(state, 1, secondStrike, 0, error),
          "guest cannot act before the host");
    check(!error.empty() && state.enemyHp == enemyHealth,
          "rejected action reports an error and changes nothing");
    check(!battle.play(state, 0, firstStrike, 1, error),
          "only the shared boss target is accepted");
    check(!battle.play(state, 0, 999, 0, error),
          "invalid hand index is rejected");
    check(state.players[0].hand.size() == firstHandSize,
          "invalid action does not remove a card");

    check(battle.play(state, 0, firstStrike, 0, error),
          "host can damage the boss");
    check(state.enemyHp == enemyHealth - 6,
          "host damage updates the shared boss");
    check(state.active == 0, "playing a card does not skip the turn");
    check(!battle.endTurn(state, 1, error),
          "the guest cannot end the host turn");
    check(state.active == 0, "invalid turn end leaves the active player");
    check(battle.endTurn(state, 0, error), "host ends its turn");
    check(state.active == 1, "guest acts after host ends");
    check(state.players[1].hand.size() > 0,
          "guest keeps an independent hand");

    const int nextGuestStrike = findCard(state.players[1], "strike");
    check(nextGuestStrike >= 0, "guest still has a strike");
    check(battle.play(state, 1, nextGuestStrike, 0, error),
          "guest can damage the boss");
    check(state.enemyHp == enemyHealth - 12,
          "guest damage reaches the same shared boss");
    check(battle.endTurn(state, 1, error),
          "guest ends the round after acting");
    check(state.active == 0 && state.round == 2,
          "boss resolves once and the next round returns to host");
    check(state.players[0].hp == 62,
          "boss attack is applied to host");
    check(state.players[1].hp == 72,
          "same boss action is applied to guest");
    check(state.players[0].block == 0,
          "no guard passive at the next round");
    check(state.players[1].energy == 3,
          "no spark passive at the next round");
    check(state.log.size() <= 12, "battle log stays within its cap");
    check(!state.intent.empty() && !state.enemyStatus.empty(),
          "boss intent and status are present");

    int roundsWithoutAttacking = 0;
    while (state.phase == net::Phase::Fighting &&
           roundsWithoutAttacking < 20) {
        const int current = state.active;
        check(battle.endTurn(state, current, error),
              "an active player can pass its turn");
        if (current == 1) ++roundsWithoutAttacking;
    }
    check(state.phase == net::Phase::Lost,
          "the shared encounter ends when a teammate falls");
    check(state.log.size() == 12,
          "old log lines are evicted after the cap is reached");

    std::cout << "Co-op battle tests passed.\n";
    return 0;
}
