/* SPDX-License-Identifier: GPL-3.0-only */
/* Host tests for the control popup: handoff, rate limit, lifetime, yield. */
#include <stdio.h>
#include "control_popup.h"

static int fails;
#define CHECK(x) do { if (!(x)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #x); fails++; } } while (0)

static void take_newest_only(void)
{
    fm1cp c;
    fm1cp_notice n;
    fm1cp_init(&c, 1200, 0);
    CHECK(!fm1cp_take(&c, 10, &n));
    fm1cp_post(&c, 40, 10, 0);
    fm1cp_post(&c, 42, 99, 1);
    CHECK(fm1cp_take(&c, 10, &n));
    CHECK(n.id == 42 && n.value == 99 && n.part == 1);
    CHECK(!fm1cp_take(&c, 11, &n));          /* taken once */
}

static void clamps(void)
{
    fm1cp c;
    fm1cp_notice n;
    fm1cp_init(&c, 1200, 0);
    fm1cp_post(&c, 5000, 300, 9);
    CHECK(fm1cp_take(&c, 1, &n));
    CHECK(n.id == FM1CP_ID_MAX && n.value == FM1CP_VALUE_MAX && n.part == FM1CP_PART_MAX);
}

static void rate_limit_keeps_newest(void)
{
    fm1cp c;
    fm1cp_notice n;
    fm1cp_init(&c, 1200, 30);
    fm1cp_post(&c, 40, 1, 0);
    CHECK(fm1cp_take(&c, 100, &n) && n.value == 1);
    fm1cp_post(&c, 40, 2, 0);
    fm1cp_post(&c, 40, 3, 0);
    CHECK(!fm1cp_take(&c, 110, &n));         /* inside min_ms: waits */
    CHECK(fm1cp_take(&c, 130, &n) && n.value == 3);
}

static void generation_wraps(void)
{
    fm1cp c;
    fm1cp_notice n;
    unsigned i;
    fm1cp_init(&c, 1200, 0);
    for (i = 0; i < 5000u; i++) {
        fm1cp_post(&c, i & 127u, i & 127u, 0);
        CHECK(fm1cp_take(&c, i + 1u, &n));
        CHECK(n.value == (i & 127u));
    }
}

static void lifetime(void)
{
    fm1cp c;
    fm1cp_init(&c, 1200, 0);
    CHECK(fm1cp_step(&c, 1000, 0) == FM1CP_IDLE);
    fm1cp_post(&c, 40, 64, 0);
    CHECK(fm1cp_step(&c, 1000, 0) == FM1CP_DRAW);
    CHECK(fm1cp_shown(&c)->id == 40);
    CHECK(fm1cp_step(&c, 1100, 0) == FM1CP_SHOWN);
    fm1cp_post(&c, 40, 64, 0);              /* same value: restamp, no redraw */
    CHECK(fm1cp_step(&c, 1150, 0) == FM1CP_SHOWN);
    CHECK(fm1cp_step(&c, 2349, 0) == FM1CP_SHOWN);
    CHECK(fm1cp_step(&c, 2350, 0) == FM1CP_RESTORE);
    CHECK(fm1cp_step(&c, 2351, 0) == FM1CP_IDLE);
    fm1cp_post(&c, 42, 1, 0);
    CHECK(fm1cp_step(&c, 3000, 0) == FM1CP_DRAW);
    fm1cp_post(&c, 42, 2, 0);
    CHECK(fm1cp_step(&c, 3010, 0) == FM1CP_DRAW);   /* changed value: redraw */
}

static void yields_to_menus(void)
{
    fm1cp c;
    fm1cp_init(&c, 1200, 0);
    fm1cp_post(&c, 40, 64, 0);
    CHECK(fm1cp_step(&c, 10, 0) == FM1CP_DRAW);
    CHECK(fm1cp_step(&c, 20, 1) == FM1CP_RESTORE);  /* a menu opened */
    fm1cp_post(&c, 41, 1, 0);
    CHECK(fm1cp_step(&c, 30, 1) == FM1CP_IDLE);     /* moved under the menu: dropped */
    CHECK(fm1cp_step(&c, 40, 0) == FM1CP_IDLE);     /* not shown after it closes */
}

static void clock_wraps(void)
{
    fm1cp c;
    fm1cp_init(&c, 1200, 0);
    fm1cp_post(&c, 40, 1, 0);
    CHECK(fm1cp_step(&c, 0xFFFFFF00u, 0) == FM1CP_DRAW);
    CHECK(fm1cp_step(&c, 0x00000100u, 0) == FM1CP_SHOWN);   /* 512 ms later, across the wrap */
    CHECK(fm1cp_step(&c, 0x00000400u, 0) == FM1CP_RESTORE);
}

int main(void)
{
    take_newest_only();
    clamps();
    rate_limit_keeps_newest();
    generation_wraps();
    lifetime();
    yields_to_menus();
    clock_wraps();
    if (fails) return 1;
    printf("PASS: control popup\n");
    return 0;
}
