/* Rules from xquest.pas that the replay test never reaches.

   The reference recording plays on Average, keeps no power-up across a
   level end and never gets near level 50, so the rules below are pinned
   here directly against the engine. */
#include "game.h"
#include "assets.h"
#include <stdio.h>
#include <stdlib.h>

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

int main(int argc, char **argv) {
    const char *asset_dir = (argc > 1) ? argv[1] : "assets";
    if (assets_load(&a, asset_dir) != 0) {
        printf("FAIL: assets_load(%s)\n", asset_dir);
        return 1;
    }
    test_wall_bounce();
    test_powerups_kept();
    printf("%s: %d failure(s)\n", failures ? "FAILED" : "ok", failures);
    return failures ? 1 : 0;
}
