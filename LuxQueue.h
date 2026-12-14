/* LuxQueue.h - samples waiting in RAM, oldest first (part B)
 *
 * A first-in first-out ring buffer of LuxSample. Storage.c keeps every sample
 * here until it is on the stick, so samples taken while no stick is attached
 * are written later, in the order they were taken.
 *
 * When the queue is full, adding a sample drops the OLDEST one: after a long
 * time without a stick the newest samples are kept.
 *
 * Pure data structure: no hardware access, tested in the simulator
 * (tests/test_luxqueue.c). Not safe for use from an interrupt.
 */
#ifndef LUXQUEUE_H
#define LUXQUEUE_H

#include <stdint.h>
#include <stdbool.h>
#include "LuxLogger.h"

typedef struct {
    LuxSample *items;       // storage for capacity samples, provided by the owner
    uint16_t   capacity;
    uint16_t   first;       // index of the oldest sample
    uint16_t   count;       // number of samples in the queue
} LuxQueue;

// Starts an empty queue that uses items[0..capacity-1].
void             LuxQueue_Init(LuxQueue *q, LuxSample *items, uint16_t capacity);

// Adds s as the newest sample. Returns false if a sample was lost: the queue
// was full and its oldest sample was dropped (or capacity is 0 and s itself
// could not be kept).
bool             LuxQueue_Add(LuxQueue *q, const LuxSample *s);

// The oldest sample, or NULL if the queue is empty. The pointer is valid
// until the queue is changed.
const LuxSample *LuxQueue_Oldest(const LuxQueue *q);

// Removes the oldest sample (nothing happens if the queue is empty).
void             LuxQueue_RemoveOldest(LuxQueue *q);

uint16_t         LuxQueue_Count(const LuxQueue *q);

#endif // LUXQUEUE_H
