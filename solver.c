/*
 * solver.c - Cache Lab Bonus: reverse-engineer an unknown cache.
 *
 * The probe strategy is described in the lab report:
 *   1. b   : read block 0, then increase the offset until the first miss.
 *   2. E   : addresses 512 blocks apart all map to one set (the number of
 *            sets is at most 512), so the largest fully resident group is E.
 *   3. S*E : consecutive blocks spread over all sets; the largest group in
 *            which every block survives is S*E.  Dividing by E gives S.
 *   4. policy: fill a set, touch its first line, insert one more block and
 *            see which line was evicted.  Repeating separates RANDOM.
 *   5. write_allocate: store to an absent block, then load it.
 */
#include "solver.h"

static uint32_t block_addr(uint32_t block, int b)
{
    return (uint32_t)(block << b);
}

/*
 * all_cached - Load n blocks with the given block-index stride, then read
 * them again.  Returns 1 only if the second pass hits on every block.
 */
static int all_cached(int stride, int n, int b)
{
    int i;

    cache_flush();
    for (i = 0; i < n; i++)
        cache_load(block_addr((uint32_t)i * (uint32_t)stride, b));
    for (i = 0; i < n; i++) {
        if (!cache_load(block_addr((uint32_t)i * (uint32_t)stride, b)))
            return 0;
    }
    return 1;
}

/*
 * max_cached - Largest n in [1, upper] for which all_cached(stride, n)
 * holds.  The property is monotone, so binary search is enough.
 */
static int max_cached(int stride, int upper, int b)
{
    int lo = 1, hi = upper, best = 0;

    while (lo <= hi) {
        int mid = lo + (hi - lo) / 2;
        if (all_cached(stride, mid, b)) {
            best = mid;
            lo = mid + 1;
        } else {
            hi = mid - 1;
        }
    }
    return best;
}

void solve(void)
{
    int b, s, E, S, P, policy, wa, i, trial, hits, t;
    uint32_t base;

    /* ---- b: first power-of-two offset that lands in a new block ---- */
    cache_flush();
    cache_load(0);
    b = 0;
    while (b < 31 && cache_load(1u << b))
        b++;

    /* ---- E: 512 blocks apart all share one set, so their capacity is E ---- */
    E = max_cached(512, 16, b);
    if (E < 1)
        E = 1;

    /* ---- S*E: consecutive blocks spread evenly over all S sets ---- */
    P = max_cached(1, 8192, b);
    if (P < E)
        P = E;
    S = P / E;

    s = 0;
    t = 1;
    while (t < S) {
        t <<= 1;
        s++;
    }
    if (t != S) {
        /* Should not happen; fall back to a safe power of two. */
        S = 2;
        s = 1;
    }

    /* ---- policy: who gets evicted, the touched line or the oldest line? ---- */
    policy = POLICY_LRU;
    if (E > 1) {
        hits = 0;
        for (trial = 0; trial < 40; trial++) {
            cache_flush();
            for (i = 0; i < E; i++)
                cache_load(block_addr((uint32_t)i * (uint32_t)S, b));
            cache_load(block_addr(0, b));          /* refresh line 0  */
            cache_load(block_addr((uint32_t)E * (uint32_t)S, b));
            hits += cache_load(block_addr(0, b));  /* still present?  */
        }
        if (hits == 0)
            policy = POLICY_FIFO;
        else if (hits == 40)
            policy = POLICY_LRU;
        else
            policy = POLICY_RANDOM;
    }

    /* ---- write_allocate: did a store miss bring the block in? ---- */
    base = block_addr(0, b);
    cache_flush();
    cache_store(base);
    wa = cache_load(base);

    report(b, s, E, policy, wa);
}
