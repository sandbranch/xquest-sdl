/* Rules from xquest.pas that the replay test never reaches.

   The reference recording plays on Average, keeps no power-up across a
   level end and never gets near level 50, so the rules below are pinned
   here directly against the engine. */
#include "game.h"
#include "assets.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures = 0;
#define CHECK(cond, ...) do {                                   \
    if (!(cond)) { printf("FAIL %s:%d: ", __FILE__, __LINE__);  \
                   printf(__VA_ARGS__); printf("\n");           \
                   failures++; }                                \
} while (0)

static Assets a;

static void new_game(GameState *g, int diff, uint32_t seed) {
    game_init(g, a.ship[0].w, a.ship[0].h, seed);
    g->diff_level = diff;
    level_init(g, a.gate_left.w, a.gate_right.w);
}

/* Fly the ship into the left wall at full speed; true if it died. */
static bool hits_left_wall(int diff) {
    GameState g;
    new_game(&g, diff, 1);
    g.num_objects = 0;
    Ship *s = &g.ship;
    s->x = SHIP_MIN_X + 2; s->sx = s->x * 64;
    s->delx = -MAX_SHIP_SPEED; s->dely = 0;
    game_tick(&g, &a, 0, 0, false);
    if (!g.ship_destroyed)
        CHECK(s->delx > 0, "diff %d: bounced ship should head right, delx %d", diff, s->delx);
    return g.ship_destroyed;
}

/* CheckWallCollisions: ShipDestroyed only when DiffLevel>1. */
static void test_wall_bounce(void) {
    CHECK(!hits_left_wall(0), "Wimp bounces off walls");
    CHECK(!hits_left_wall(1), "Timid bounces off walls");
    CHECK(hits_left_wall(2), "Average dies on walls");
    CHECK(hits_left_wall(4), "Inhuman dies on walls");
}

/* Power-ups run on into the next level (LevelOver never touches them);
   only a lost life clears them (NewLife). */
static void test_powerups_kept(void) {
    GameState g;
    new_game(&g, 2, 7);
    g.powerup_timer[PU_SHIELD] = 300;
    g.powerup_timer[PU_MULTI]  = 2000;
    level_advance(&g, &a);
    CHECK(g.level == 2, "level %d after advancing", g.level);
    CHECK(g.powerup_timer[PU_SHIELD] == 300, "shield %d kept into level 2", g.powerup_timer[PU_SHIELD]);
    CHECK(g.powerup_timer[PU_MULTI] == 2000, "multifire %d kept into level 2", g.powerup_timer[PU_MULTI]);
    life_restart(&g, &a);
    for (int i = 0; i < PU_COUNT; i++)
        CHECK(g.powerup_timer[i] == 0, "power-up %d cleared by a lost life", i);
}

/* LevelOver past level 50: round again from level 1, the rank, faster
   (GameClockedSpeedUp), the attractor, and level 50's extra-ship step. */
static void test_round_again(void) {
    GameState g;
    new_game(&g, 2, 11);
    g.level = MAX_LEVELS - 1;
    g.total_level = MAX_LEVELS - 1;
    CHECK(!level_advance(&g, &a), "49 -> 50 is no round");
    CHECK(g.level == 50 && g.total_level == 50 && g.game_clocked == 0,
          "level %d total %d clocked %d", g.level, g.total_level, g.game_clocked);
    CHECK(level_advance(&g, &a), "50 -> round two");
    CHECK(g.level == 1, "level %d after round", g.level);
    CHECK(g.total_level == 51, "total level %d", g.total_level);
    CHECK(g.game_clocked == 1, "clocked %d", g.game_clocked);
    CHECK(g.gamespeed == 77, "Average round two speed %d, expected round(64*1.2)=77", g.gamespeed);
    CHECK(g.new_man_score == g.last_new_man_score + g_levels[MAX_LEVELS - 1].newman,
          "extra-ship step is level 50's past the first 50 levels");
    CHECK(abs(g.attractor_x - SHIP_START_X) + abs(g.attractor_y - SHIP_START_Y) > 60,
          "attractor %d,%d too near the start", g.attractor_x, g.attractor_y);
    CHECK(g.attractor_x >= 60 && g.attractor_x < WORLD_W - 60 &&
          g.attractor_y >= 60 && g.attractor_y < WORLD_H - 60, "attractor out of range");
    for (int i = 0; i < g.num_objects; i++) {
        const Object *o = &g.objects[i];
        bool near = o->xbr + 8 >= g.attractor_x && o->ybr + 8 >= g.attractor_y &&
                    o->x <= g.attractor_x + 21 && o->y <= g.attractor_y + 21;
        CHECK(!near, "object %d sits on the attractor", i);
    }
    CHECK(strcmp(g_rank_names[g.game_clocked - 1], "XQUEST WARRIOR") == 0, "first rank");

    /* the pull: a ship to the right of the attractor is drawn left */
    Ship *s = &g.ship;
    s->x = g.attractor_x + 30; s->y = g.attractor_y; s->sx = s->x * 64; s->sy = s->y * 64;
    s->delx = s->dely = 0;
    game_tick(&g, &a, 0, 0, false);
    CHECK(s->delx < 0, "attractor pull delx %d", s->delx);

    /* a lost life keeps the round's speed */
    life_restart(&g, &a);
    CHECK(g.gamespeed == 77, "speed after a lost life %d", g.gamespeed);

    /* five ranks, then it stays at XQUEST GOD, ever faster up to 2 base speeds */
    int expect[6] = {64, 77, 96, 128, 160, 192};
    for (int round = 2; round <= 6; round++) {
        g.level = MAX_LEVELS;
        CHECK(level_advance(&g, &a), "round %d", round);
        int c = round > MAX_GAME_CLOCKED ? MAX_GAME_CLOCKED : round;
        CHECK(g.game_clocked == c, "round %d clocked %d", round, g.game_clocked);
        CHECK(g.gamespeed == expect[c], "round %d speed %d expected %d", round, g.gamespeed, expect[c]);
    }
    CHECK(strcmp(g_rank_names[g.game_clocked - 1], "XQUEST GOD") == 0, "last rank");

    /* Wimp: round(64 * (0.7 + 0.2)) = 58 */
    new_game(&g, 0, 3);
    g.level = MAX_LEVELS;
    level_advance(&g, &a);
    CHECK(g.gamespeed == 58, "Wimp round two speed %d", g.gamespeed);
}

int main(int argc, char **argv) {
    const char *asset_dir = (argc > 1) ? argv[1] : "assets";
    if (assets_load(&a, asset_dir) != 0) {
        printf("FAIL: assets_load(%s)\n", asset_dir);
        return 1;
    }
    test_wall_bounce();
    test_powerups_kept();
    test_round_again();
    printf("%s: %d failure(s)\n", failures ? "FAILED" : "ok", failures);
    return failures ? 1 : 0;
}
