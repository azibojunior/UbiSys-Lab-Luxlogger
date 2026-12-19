/* StackCheck.c - how much stack the program really leaves free (see StackCheck.h)
 *
 * Idea ("stack painting"): at start-up the unused part of the stack is filled
 * with a pattern. Every function call later writes over some of it. Counting
 * from the top how many words still hold the pattern gives the part of the
 * stack that was never needed.
 *
 * On the PIC24 the stack grows upwards: from low addresses to high ones.
 * SPLIM is the highest address the stack may reach (the linker sets it).
 */
#include <xc.h>
#include "StackCheck.h"

#define STACK_PATTERN  0xA5A5u        // a value that rarely appears by chance

static uint16_t *paintStart;          // lowest painted word

void Stack_Paint(void)
{
    uint16_t here = 0;                // a local variable: it lives at the top of the stack
    uint16_t *p   = &here + 32;       // 32 words (64 bytes) higher: not in use yet
    uint16_t *end = (uint16_t *)SPLIM;

    paintStart = p;
    while (p < end) {
        *p = STACK_PATTERN;
        p++;
    }
}

uint16_t Stack_FreeBytes(void)
{
    uint16_t *p = (uint16_t *)SPLIM - 1;   // highest word below the limit
    uint16_t freeBytes = 0;

    while (p >= paintStart && *p == STACK_PATTERN) {
        freeBytes = freeBytes + 2;          // this word was never touched
        p--;
    }
    return freeBytes;
}
