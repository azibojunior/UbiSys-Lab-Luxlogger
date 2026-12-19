/* UI.h - screens, touch pads and status LED: display data by selecting days
 *
 * My part (Azibo). The interface was agreed in the team: Lopez wrote the first
 * version of this file together with a stub UI.c, so that his USB code could
 * be tested, and my UI.c replaces that stub. main.c calls:
 *   UI_Init()    once, after ResetDevice() (the OLED is ready)
 *   UI_Update()  in every pass of the main loop: reads the touch pads, sets
 *                the LED and draws only what has changed
 * The four screens LIVE, GRAPH, DAYS and DAY are described at the top of UI.c.
 */
#ifndef UI_H
#define UI_H

void UI_Init(void);     // call once after ResetDevice()
void UI_Update(void);   // call in every pass of the main loop; redraws only changes

#endif // UI_H
