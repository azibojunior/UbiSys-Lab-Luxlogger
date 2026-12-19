/* StackCheck.h - how much stack the program really leaves free
 *
 * The stack is the scratch memory for function calls and local variables.
 * With "use largest possible stack" the linker gives it all RAM that is left
 * after the global variables and the heap. If the program needs more, the
 * PIC24 stops with a stack error and restarts (the screen starts over).
 *
 * Stack_Paint()      call ONCE, as the very first line of main(), before
 *                    anything switches on an interrupt (USB).
 * Stack_FreeBytes()  bytes of stack that were never used since Stack_Paint():
 *                    the safety margin. Show it on the screen.
 */
#ifndef STACKCHECK_H
#define STACKCHECK_H

#include <stdint.h>

void     Stack_Paint(void);
uint16_t Stack_FreeBytes(void);

#endif // STACKCHECK_H
