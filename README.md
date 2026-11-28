# Family planner for Tessera

![Family planner on three Tessera screens](store.png)

The coming events of up to four calendars of Home Assistant on one tile, in order of time. Each calendar has a colour
and a name of its own, so everyone in the family finds their events at a glance.

## Set up

1. In the Tessera app, add the plugin with **Add with a link** and this repository's address.
2. Build the screen's firmware again, so it has the plugin.
3. Put the **Family planner** tile on a page, from 1 x 1 up to 3 x 3 cells.
4. In the tile's settings, choose up to four calendars (Calendar 1 to Calendar 4), and a colour for each: blue, green,
   amber, purple, red or grey.
5. Under **Names**, give the calendars short names in the same order, separated by commas (`Anna, Max, Family`). An
   empty place takes the calendar's name in Home Assistant.
6. Under **Name on each event**, choose whether the name stands before the event (`Anna: Dentist`, the default), after
   it (`Dentist (Anna)`) or not at all.
7. Optionally set a heading and how many days ahead the tile looks (default 7).

The tile asks Home Assistant for the events every 15 minutes; a tap on the tile asks at once. Whole-day events stand
first on their day. A small tile shows as many events as fit, a large one up to twelve.

## Privacy

Nothing leaves your home: the tile asks Home Assistant for the events of the calendars you chose, through the Tessera
app, and draws them on the screen. The plugin talks to no service on the internet.

## A hobby project

This plugin is a private, non-commercial hobby project. I build and maintain it in my spare time and share it
free of charge as open source under the [MIT License](LICENSE). It is free and will stay free: there is no paid
version, no paid feature and no paid support.

Bug reports and ideas are welcome, but please keep in mind:

- There is no support and no guaranteed response time. I answer when I find the time, which can take days or weeks.
- Not every request gets built. I add what fits the plugin and what I can keep working over time.
- Pull requests are welcome; for a larger change, open an issue first so we can agree on the way.

### No warranty, no liability

The plugin is provided "as is", without any warranty and without guaranteed support, updates or fixes. You use it at
your own risk. To the extent permitted by law, I accept no liability for any damage or data loss resulting from its
use. The full terms are in the [MIT License](LICENSE).

### Buy me a coffee

If the plugin is useful to you and you would like to say thanks, you are welcome to buy me a coffee. A donation is
entirely voluntary: it is a thank-you, not a payment. It does not buy support, features, a response time or any other
service, and the plugin stays exactly the same for everyone, whether they donate or not.

[![Buy me a coffee](https://img.buymeacoffee.com/button-api/?text=Buy%20me%20a%20coffee&emoji=&slug=hflocki&button_colour=FFDD00&font_colour=000000&font_family=Cookie&outline_colour=000000&coffee_colour=ffffff)](https://www.buymeacoffee.com/hflocki)

☕ [buymeacoffee.com/hflocki](https://www.buymeacoffee.com/hflocki)
