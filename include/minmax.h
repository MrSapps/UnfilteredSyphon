#ifndef MINMAX_H
#define MINMAX_H

/*
 * The game's MIN/MAX, as the matched code needs them spelled: both compare with `>`, MIN returns
 * the second operand in the true arm.  The spelling is visible in the code because gcc 2.7.2's
 * fold() (fold-const.c, COND_EXPR) does not turn MIN(x, C) into a MIN_EXPR: `x > C ? C : x` has
 * a constant true arm, so fold inverts it to `x <= C ? x : C`, but then reads the true arm from
 * the rebuilt tree's operand 2 (the old true arm, C) and so never sees the `A op B ? A : B`
 * shape.  The clamp stays a COND_EXPR: a comparison or shift applied to it is distributed into
 * both arms (MAX(MIN(sum, 0xFF), t) << 4 compares t against sum and 0xFF separately and gives
 * sum << 4 : 0xFF0), and narrowing it to a short narrows each arm on its own.
 * A refold of the clamp (e.g. convert() wrapping it in a NOP_EXPR because a comparison's common
 * type is a typedef copy such as s32 rather than int, see shorten_compare) does make it a
 * MIN_EXPR, so the other operand's type matters.
 * Used by SortGs (egssortgs.c) and ShadowInit and ShadowGetColor (shadow.c).
 */
#define MIN(a, b) ((a) > (b) ? (b) : (a))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

#endif
