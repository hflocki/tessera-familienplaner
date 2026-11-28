# Family planner for Tessera

The coming events of up to four calendars of Home Assistant on one tile, in order of time. Each calendar has a colour
of its own (blue, green, amber, purple), so everyone in the family finds their events at a glance.

## Set up

1. In the Tessera app, add the plugin with **Add with a link** and this repository's address.
2. Build the screen's firmware again, so it has the plugin.
3. Put the **Family planner** tile on a page, from 1 x 1 up to 3 x 3 cells.
4. In the tile's settings, choose up to four calendars (Calendar 1 to Calendar 4). The number says the colour.
5. Optionally set a heading, how many days ahead the tile looks (default 7), and whether each event shows the name of
   its calendar.

The tile asks Home Assistant for the events every 15 minutes; a tap on the tile asks at once. Whole-day events stand
first on their day. A small tile shows as many events as fit, a large one up to twelve.
