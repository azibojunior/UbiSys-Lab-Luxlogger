/* test_luxqueue.c - unit tests for LuxQueue.c, run in the MPLAB simulator
 *
 * Not part of the MPLAB X project. Build and run with tools/run_tests.ps1.
 * The queue is checked against a simple model (a plain array that is shifted
 * on every removal), for small capacities with many wrap-arounds and for the
 * capacity that Storage.c really uses.
 */
#include <xc.h>
#include <string.h>
#include "../LuxQueue.h"
#include "../Storage.h"         // STORAGE_BUFFER_SAMPLES: the capacity used on the board

volatile uint16_t testsRun = 0;
volatile uint16_t testsFailed = 0;
volatile uint16_t firstFailedLine = 0;
volatile uint16_t testDone = 0;

#define CHECK(condition) Check((condition), __LINE__)

static void Check(bool ok, uint16_t line)
{
    testsRun++;
    if (!ok) {
        if (testsFailed == 0) firstFailedLine = line;
        testsFailed++;
    }
}

// Sample number n: every field depends on n, so a sample that is copied only
// partly or taken from the wrong slot is noticed.
static LuxSample Sample(uint16_t n)
{
    LuxSample s;
    s.date.year  = (uint16_t)(2000u + n % 100u);
    s.date.month = (uint8_t)(1u + n % 12u);
    s.date.day   = (uint8_t)(1u + n % 28u);
    s.hour       = (uint8_t)(n % 24u);
    s.minute     = (uint8_t)(n % 60u);
    s.lux        = n;
    return s;
}

static bool IsSample(const LuxSample *s, uint16_t n)
{
    LuxSample expected = Sample(n);
    return s != NULL && memcmp(s, &expected, sizeof(LuxSample)) == 0;
}

// --- empty queue and capacity edge cases ----------------------------------------
static void TestEmpty(void)
{
    LuxSample items[4];
    LuxQueue q;
    LuxQueue_Init(&q, items, 4);
    CHECK(LuxQueue_Count(&q) == 0);
    CHECK(LuxQueue_Oldest(&q) == NULL);
    LuxQueue_RemoveOldest(&q);                  // removing from an empty queue: no effect
    CHECK(LuxQueue_Count(&q) == 0);
    LuxSample s = Sample(7);
    CHECK(LuxQueue_Add(&q, &s));
    CHECK(LuxQueue_Count(&q) == 1);
    CHECK(IsSample(LuxQueue_Oldest(&q), 7));
}

static void TestCapacityOne(void)
{
    LuxSample items[1];
    LuxQueue q;
    LuxQueue_Init(&q, items, 1);
    LuxSample a = Sample(1), b = Sample(2);
    CHECK(LuxQueue_Add(&q, &a));
    CHECK(!LuxQueue_Add(&q, &b));               // full: the older sample is dropped
    CHECK(LuxQueue_Count(&q) == 1);
    CHECK(IsSample(LuxQueue_Oldest(&q), 2));
    LuxQueue_RemoveOldest(&q);
    CHECK(LuxQueue_Count(&q) == 0);
    CHECK(LuxQueue_Oldest(&q) == NULL);
}

static void TestCapacityZero(void)
{
    LuxQueue q;
    LuxQueue_Init(&q, NULL, 0);
    LuxSample a = Sample(1);
    CHECK(!LuxQueue_Add(&q, &a));               // nothing can be kept
    CHECK(LuxQueue_Count(&q) == 0);
    CHECK(LuxQueue_Oldest(&q) == NULL);
}

// --- first in, first out, and dropping the oldest when full ---------------------
static void TestOrderAndOverflow(void)
{
    LuxSample items[4];
    LuxQueue q;
    LuxQueue_Init(&q, items, 4);
    bool allKept = true;
    for (uint16_t n = 1; n <= 4; n++) {
        LuxSample s = Sample(n);
        allKept &= LuxQueue_Add(&q, &s);
    }
    CHECK(allKept);
    CHECK(LuxQueue_Count(&q) == 4);

    LuxSample s5 = Sample(5), s6 = Sample(6);
    CHECK(!LuxQueue_Add(&q, &s5));              // drops 1
    CHECK(!LuxQueue_Add(&q, &s6));              // drops 2
    CHECK(LuxQueue_Count(&q) == 4);

    // The newest four remain, oldest first: 3, 4, 5, 6.
    bool order = true;
    for (uint16_t n = 3; n <= 6; n++) {
        order &= IsSample(LuxQueue_Oldest(&q), n);
        LuxQueue_RemoveOldest(&q);
    }
    CHECK(order);
    CHECK(LuxQueue_Count(&q) == 0);
    CHECK(LuxQueue_Oldest(&q) == NULL);
}

// --- many operations compared with a model ----------------------------------------
// Model: ids[0..modelCount-1], oldest first; removing shifts the array.
#define MODEL_MAX 8
static uint16_t ids[MODEL_MAX];
static uint8_t  modelCount;

static void ModelAdd(uint16_t id, uint8_t capacity)
{
    if (modelCount == capacity) {
        for (uint8_t i = 1; i < modelCount; i++) ids[i - 1] = ids[i];
        modelCount--;
    }
    ids[modelCount++] = id;
}

static void ModelRemove(void)
{
    if (modelCount == 0) return;
    for (uint8_t i = 1; i < modelCount; i++) ids[i - 1] = ids[i];
    modelCount--;
}

static bool SameAsModel(LuxQueue *q)
{
    if (LuxQueue_Count(q) != modelCount) return false;
    if (modelCount == 0) return LuxQueue_Oldest(q) == NULL;
    return IsSample(LuxQueue_Oldest(q), ids[0]);
}

// Pseudo-random but repeatable sequence of adds and removes (more adds than
// removes, so the queue runs full again and again and wraps around many times).
static void TestAgainstModel(uint8_t capacity)
{
    LuxSample items[MODEL_MAX];
    LuxQueue q;
    LuxQueue_Init(&q, items, capacity);
    modelCount = 0;

    uint16_t random = 12345;
    uint16_t nextId = 1;
    bool same = true, returnsOk = true;
    for (uint16_t step = 0; step < 2000; step++) {
        random = (uint16_t)(random * 25173u + 13849u);
        if ((random >> 8) % 5u < 3u) {          // 3 of 5 steps add a sample
            bool full = (modelCount == capacity);
            LuxSample s = Sample(nextId);
            returnsOk &= (LuxQueue_Add(&q, &s) == !full);
            ModelAdd(nextId, capacity);
            nextId++;
        } else {
            LuxQueue_RemoveOldest(&q);
            ModelRemove();
        }
        same &= SameAsModel(&q);
    }
    CHECK(same);
    CHECK(returnsOk);

    // Draining returns exactly the model's samples, oldest first.
    bool drained = true;
    while (modelCount > 0) {
        drained &= IsSample(LuxQueue_Oldest(&q), ids[0]);
        LuxQueue_RemoveOldest(&q);
        ModelRemove();
    }
    CHECK(drained);
    CHECK(LuxQueue_Count(&q) == 0);
}

// --- the capacity used by Storage.c -------------------------------------------------
static LuxSample boardItems[STORAGE_BUFFER_SAMPLES];

static void TestBoardCapacity(void)
{
    LuxQueue q;
    LuxQueue_Init(&q, boardItems, STORAGE_BUFFER_SAMPLES);
    bool allKept = true;
    for (uint16_t n = 0; n < STORAGE_BUFFER_SAMPLES; n++) {
        LuxSample s = Sample(n);
        allKept &= LuxQueue_Add(&q, &s);
    }
    CHECK(allKept);
    CHECK(LuxQueue_Count(&q) == STORAGE_BUFFER_SAMPLES);

    // 10 more: samples 0..9 are dropped.
    uint16_t lost = 0;
    for (uint16_t n = STORAGE_BUFFER_SAMPLES; n < STORAGE_BUFFER_SAMPLES + 10u; n++) {
        LuxSample s = Sample(n);
        if (!LuxQueue_Add(&q, &s)) lost++;
    }
    CHECK(lost == 10);
    CHECK(LuxQueue_Count(&q) == STORAGE_BUFFER_SAMPLES);

    bool order = true;
    for (uint16_t n = 10; n < STORAGE_BUFFER_SAMPLES + 10u; n++) {
        order &= IsSample(LuxQueue_Oldest(&q), n);
        LuxQueue_RemoveOldest(&q);
    }
    CHECK(order);
    CHECK(LuxQueue_Count(&q) == 0);
}

// The test runner sets a breakpoint here, so it does not have to wait longer
// than the tests really take.
void __attribute__((noinline)) TestsFinished(void)
{
    Nop();
}

int main(void)
{
    TestEmpty();
    TestCapacityOne();
    TestCapacityZero();
    TestOrderAndOverflow();
    TestAgainstModel(1);
    TestAgainstModel(3);
    TestAgainstModel(MODEL_MAX);
    TestBoardCapacity();
#ifdef FORCE_FAIL
    CHECK(false);   // self check of the test runner: this build must be reported as failed
#endif
    testDone = 0xA5A5;
    TestsFinished();
    while (1) {
        Nop();
    }
}
