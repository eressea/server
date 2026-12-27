#include "combatspells.h"

#include <tests.h>

#include <battle.h>
#include <magic.h>

#include <kernel/ally.h>
#include <kernel/config.h>
#include <kernel/faction.h>
#include <kernel/region.h>
#include <kernel/spell.h>
#include <kernel/status.h>
#include <kernel/unit.h>

#include <util/message.h>
#include <util/rand.h>
#include <util/variant.h>

#include <CuTest.h>

#include <stddef.h>          // for NULL
#include <stdbool.h>

static void setup_messages(void) {
    mt_create_va(mt_new("flee_effect_1", NULL), "mage:unit", "spell:spell", "amount:int", MT_NEW_END);
}

static void test_immolation(CuTest *tc)
{
    castorder co;
    unit *du, *au;
    region *r;
    battle *b;
    side *ds, *as;
    fighter *df, *af;

    test_setup();
    random_source_inject_constants(0.0, 3);
    r = test_create_plain(0, 0);
    du = test_create_unit(test_create_faction(), r);
    unit_setstatus(du, ST_FIGHT);
    au = test_create_unit(test_create_faction(), r);
    unit_setstatus(au, ST_BEHIND);
    b = make_battle(r);
    ds = make_side(b, du->faction, 0, 0, 0);
    df = make_fighter(b, du, ds, false);
    as = make_side(b, au->faction, 0, 0, 0);
    af = make_fighter(b, au, as, true);
    set_enemy(as, ds, true);
    test_create_castorder(&co, au, 10, 10.0, 0, NULL);
    co.magician.fig = af;

    CuAssertIntEquals(tc, co.level, sp_immolation(&co));
    // up to 2d4 lost (we injected 4)
    CuAssertIntEquals(tc, du->hp - 8, df->person[0].hp);
    CuAssertIntEquals(tc, au->hp, af->person[0].hp);
    test_teardown();
}

static void test_healing(CuTest *tc)
{
    castorder co;
    unit *du, *au, *u;
    region *r;
    battle *b;
    side *ds, *as;
    fighter *df, *af, *uf;

    test_setup();
    r = test_create_plain(0, 0);
    u = test_create_unit(test_create_faction(), r);
    unit_setstatus(u, ST_FIGHT);
    du = test_create_unit(test_create_faction(), r);
    ally_set(&u->faction->allies, du->faction, HELP_FIGHT);
    unit_setstatus(du, ST_FIGHT);
    au = test_create_unit(test_create_faction(), r);
    unit_setstatus(au, ST_BEHIND);

    b = make_battle(r);
    ds = make_side(b, u->faction, 0, 0, 0);
    uf = make_fighter(b, u, ds, false);
    df = make_fighter(b, du, ds, false);
    as = make_side(b, au->faction, 0, 0, 0);
    af = make_fighter(b, au, as, true);
    set_enemy(as, ds, true);
    test_create_castorder(&co, u, 10, 10.0, 0, NULL);
    co.magician.fig = uf;

    uf->person[0].hp = 1;
    df->person[0].hp = 1;
    af->person[0].hp = 1;
    CuAssertIntEquals(tc, co.level, sp_healing(&co));
    CuAssertPtrNotNull(tc, test_find_messagetype(u->faction->battles->msgs, "healing_effect_0"));
    CuAssertPtrNotNull(tc, test_find_messagetype(au->faction->battles->msgs, "healing_effect_0"));
    CuAssertPtrNotNull(tc, test_find_messagetype(du->faction->battles->msgs, "healing_effect_0"));
    CuAssertIntEquals(tc, u->hp, uf->person[0].hp);
    CuAssertIntEquals(tc, du->hp, df->person[0].hp);
    CuAssertIntEquals(tc, 1, af->person[0].hp);
    test_teardown();
}

static void test_undeadhero(CuTest *tc)
{
    castorder co;
    unit *du, *au, * u;
    region *r;
    battle *b;
    side *ds, *as;
    struct race *rc;
    fighter *df, *af;

    test_setup();
    rc = test_create_race("undead");
    random_source_inject_constant(1.0);
    r = test_create_plain(0, 0);
    du = test_create_unit(test_create_faction(), r);
    unit_setstatus(du, ST_FIGHT);
    scale_number(du, 50);
    au = test_create_unit(test_create_faction(), r);
    unit_setstatus(au, ST_BEHIND);
    b = make_battle(r);
    ds = make_side(b, du->faction, 0, 0, 0);
    df = make_fighter(b, du, ds, false);
    as = make_side(b, au->faction, 0, 0, 0);
    af = make_fighter(b, au, as, true);
    set_enemy(as, ds, true);
    test_create_castorder(&co, au, 9, 10.0, 0, NULL); /* force 10 = 40 undead */
    co.magician.fig = af;

    df->alive = 5; // max 45 undead
    df->side->casualties = du->number - df->alive;
    CuAssertIntEquals(tc, co.level, sp_undeadhero(&co));
    CuAssertPtrNotNull(tc, u = au->next);
    CuAssertPtrNotNull(tc, test_find_messagetype(au->faction->battles->msgs, "summonundead_effect_1"));
    CuAssertPtrNotNull(tc, test_find_messagetype(du->faction->battles->msgs, "summonundead_effect_1"));
    CuAssertIntEquals(tc, 40, u->number);
    CuAssertIntEquals(tc, 5, df->side->casualties);
    CuAssertPtrEquals(tc, rc, (struct race *)u_race(u));
    test_teardown();
}

static void test_confusion(CuTest *tc)
{
    castorder co;
    unit *du, *au;
    region *r;
    battle *b;
    side *ds, *as;
    fighter *df, *af;

    test_setup();
    random_source_inject_constants(.0, 1);
    r = test_create_plain(0, 0);
    du = test_create_unit(test_create_faction(), r);
    au = test_create_unit(test_create_faction(), r);
    b = make_battle(r);
    ds = make_side(b, du->faction, 0, 0, 0);
    df = make_fighter(b, du, ds, false);
    as = make_side(b, au->faction, 0, 0, 0);
    af = make_fighter(b, au, as, true);
    set_enemy(as, ds, true);
    test_create_castorder(&co, au, 9, 10.0, 0, NULL);
    co.magician.fig = af;

    CuAssertIntEquals(tc, co.level, sp_chaosrow(&co));
    CuAssertPtrNotNull(tc, test_find_messagetype(au->faction->battles->msgs, "confusion_effect_1"));
    CuAssertPtrNotNull(tc, test_find_messagetype(du->faction->battles->msgs, "confusion_effect_1"));
    CuAssertIntEquals(tc, ST_CHICKEN, df->status);
    test_teardown();
}

static void test_flee_spell(CuTest *tc)
{
    castorder co;
    unit *du, *au;
    region *r;
    battle *b;
    side *ds, *as;
    fighter *df, *af;
    int i, n;
    message *msg;
    spell *sp;

    test_setup();
    setup_messages();
    config_set("magic.resist.enable", "0");
    r = test_create_plain(0, 0);
    du = test_create_unit(test_create_faction(), r);
    scale_number(du, 50);
    au = test_create_unit(test_create_faction(), r);
    b = make_battle(r);
    ds = make_side(b, du->faction, 0, 0, 0);
    df = make_fighter(b, du, ds, false);
    as = make_side(b, au->faction, 0, 0, 0);
    af = make_fighter(b, au, as, true);
    set_enemy(as, ds, true);
    test_create_castorder(&co, au, 9, 10.0, 0, NULL);
    co.sp = sp = test_create_spell();
    co.magician.fig = af;

    for (i = 0, n = 0; i != df->alive; ++i) {
        df->person[i].attack = i;
    }
    /* affect 40 people in pre-combat with panic */
    CuAssertIntEquals(tc, co.level, flee_spell(&co, 0, true));
    CuAssertPtrNotNull(tc, msg = test_find_messagetype(au->faction->battles->msgs, "flee_effect_1"));
    CuAssertPtrEquals(tc, au, msg->parameters[0].v);
    CuAssertPtrEquals(tc, sp, msg->parameters[1].v);
    CuAssertIntEquals(tc, 40, msg->parameters[2].i);
    CuAssertPtrNotNull(tc, msg = test_find_messagetype(du->faction->battles->msgs, "flee_effect_1"));
    CuAssertPtrEquals(tc, au, msg->parameters[0].v);
    CuAssertPtrEquals(tc, sp, msg->parameters[1].v);
    CuAssertIntEquals(tc, 40, msg->parameters[2].i);
    for (i = 0, n = 0; i != df->alive; ++i) {
        if (df->person[i].flags & FL_PANICED) {
            ++n;
        }
        CuAssertIntEquals(tc, i, df->person[i].attack);
    }
    CuAssertIntEquals(tc, 40, n);

    /* units that were already panicked get -1 to attack */
    CuAssertIntEquals(tc, co.level, flee_spell(&co, 0, false));
    for (n =0, i = 0; i != df->alive; ++i) {
        if (df->person[i].flags & FL_PANICED) {
            ++n;
            if (df->person[i].attack != i) {
                ++n;
            }
            CuAssertTrue(tc, i >= df->person[i].attack);
            CuAssertTrue(tc, i - 1 <= df->person[i].attack);
        }
        else {
            CuAssertIntEquals(tc, i, df->person[i].attack);
        }
    }
    CuAssertIntEquals(tc, 80, n);
    free_castorder(&co);
    test_teardown();
}

CuSuite *get_combatspells_suite(void)
{
    CuSuite *suite = CuSuiteNew();

    SUITE_ADD_TEST(suite, test_immolation);
    SUITE_ADD_TEST(suite, test_healing);
    SUITE_ADD_TEST(suite, test_undeadhero);
    SUITE_ADD_TEST(suite, test_confusion);
    SUITE_ADD_TEST(suite, test_flee_spell);

    return suite;
}
