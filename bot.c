#include "bot.h"
#include "strategy.h"

Move bot_choose_move(const Game *g)
{
    return strategy_choose_move(g);
}
