# Display data by selecting days

This is my part of our group project, the Lux Logger, on the PIC24F Starter Kit 1.
Group: Mehmet (logging of the light sensor), Lopez (saving to the USB stick) and me, Azibo Junior Balgah (display data by selecting days).

The Lux Logger measures the light once every minute and saves the values on a USB stick. My part shows these values on the small OLED screen of the board. You choose a day with the touch pads, and the board shows that day as a bar graph.

## What my part does

- The start screen shows the current light value, the date and the time.
- With the CENTER pad you open a list of all days that are saved on the USB stick.
- When you choose a day, you see a bar graph of that day with one bar for every hour.
- In the graph, LEFT and RIGHT show the day before or after.
- You can also set the date and the time with the touch pads.
- If nobody touches the board for 30 seconds, the screen goes dark. The first touch turns it on again.

## Screens and touch pads

| Screen | Touch pads |
|---|---|
| Start screen | CENTER: list of days · RIGHT: set the time |
| List of days | UP/DOWN: choose a day · CENTER: show the graph · LEFT: back |
| Graph | LEFT/RIGHT: day before/after · CENTER: back to the list |
| Set the time | LEFT/RIGHT: choose year, month, day, hour or minute · UP/DOWN: change it · CENTER: save |

## From 1440 values to 24 bars

A day has 1440 minutes, so the USB stick has 1440 values for one day. The screen is only 128 pixels wide, so I calculate the average of each hour and draw 24 bars. If an hour has no values at all, I draw a small dot instead of a bar.

## How I build it

- My folder is its own MPLAB X project, so I can test my part on the board without the code of the others.
- When everything works, I copy my files into the team project.

## Status

- [x] Own MPLAB project
- [ ] Start screen with light value, date and time
- [ ] List of days
- [ ] Bar graph of a day
- [ ] Screen goes dark after 30 s, LED shows the USB stick state
- [ ] Set date and time
- [ ] "Loading day ..." message
- [ ] Runs in the team project

## Files from others

- Board drivers: from the professor's [pic24fStarter](https://github.com/kristofvl/pic24fStarter), unchanged.
- TextDisplay and Font5x7: from our team project (Lopez).
