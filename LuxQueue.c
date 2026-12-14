/* LuxQueue.c - samples waiting in RAM, oldest first (part B), see LuxQueue.h */
#include <stddef.h>
#include "LuxQueue.h"

void LuxQueue_Init(LuxQueue *q, LuxSample *items, uint16_t capacity)
{
    q->items    = items;
    q->capacity = capacity;
    q->first    = 0;
    q->count    = 0;
}

bool LuxQueue_Add(LuxQueue *q, const LuxSample *s)
{
    if (q->capacity == 0) {
        return false;
    }
    bool lost = false;
    if (q->count == q->capacity) {
        LuxQueue_RemoveOldest(q);   // full: make room for the newest sample
        lost = true;
    }
    // Index of the new sample: first + count, wrapped around. Written without
    // a remainder operation; first + count < 2 * capacity, so one subtraction
    // is enough.
    uint16_t index = q->first + q->count;
    if (index >= q->capacity) {
        index -= q->capacity;
    }
    q->items[index] = *s;
    q->count++;
    return !lost;
}

const LuxSample *LuxQueue_Oldest(const LuxQueue *q)
{
    return (q->count > 0) ? &q->items[q->first] : NULL;
}

void LuxQueue_RemoveOldest(LuxQueue *q)
{
    if (q->count == 0) {
        return;
    }
    q->first++;
    if (q->first == q->capacity) {
        q->first = 0;
    }
    q->count--;
}

uint16_t LuxQueue_Count(const LuxQueue *q)
{
    return q->count;
}
