# Changelog

## 0.5.0

- Fixed colours per calendar: 1 red, 2 green, 3 blue, 4 yellow. The colour choice is gone.
- A name field per calendar (Name of calendar 1 to 4) instead of one comma-separated list. Only these names are
  shown; the calendar's name in Home Assistant is no longer used. Set your names again after the update.

## 0.4.0

- Each calendar has a colour of its own to choose: blue, green, amber, purple, red or grey.
- Own names for the calendars (Names, comma-separated, e.g. Anna, Max, Family); an empty place takes the name in Home
  Assistant.
- The name stands before each event by default (Anna: Dentist); it can also stand after it or be left out. This
  replaces "Show calendar name": set it again if you had turned it off.

## 0.3.1

- A picture of the plugin for the Plugins page, also at the top of the README.

## 0.3.0

- The tile works on the screen now: it asks Home Assistant for the events of its calendars itself and shows them in
  order of time, whole-day events first on their day.
- Choose up to four calendars from a list in the tile's settings (Calendar 1 to 4) instead of typing their ids. Each
  has a colour of the Tessera mark: blue, green, amber, purple. Choose your calendars again after the update.
- New: how many days ahead the tile looks (default 7). A tap on the tile loads the events again.
- The options for names and hex colours are gone: names come from Home Assistant, colours from the calendar's number.

## 0.2.0

- Support for several calendars, with display names and colours.
- Events of several calendars sorted by time.

## 0.1.0

- First version of the family planner with an agenda tile.
