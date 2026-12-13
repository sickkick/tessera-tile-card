# Big on/off card

A big card for a light, a switch, a fan or anything else that turns on and off. It shows an icon in a tile of its own,
a switch, the name in large type and On or Off. While it is on, the whole card fills with the screen's blue. A tap
anywhere on the card turns it on or off.

This is a tile of its own. It does not change Tessera's own light and switch tiles.

## Set up

1. Add the plugin to a screen in Tessera. The screen builds once.
2. In Layout, place **On/off card** from the library's Plugins group.
3. In the inspector, choose the entity: a light, switch, input boolean, fan, automation, remote or humidifier.
4. Icon picks the picture in the tile at the top left. Automatic follows the entity.
5. Drag an edge to change the size, up to four columns wide and two rows high. A tall tile shows the full card, with the
   name at the bottom. Two rows high also shows "Tap to turn on". A short tile shows the same parts in one row.

## Good to know

- The colours are the screen's own: its blue while on, the tile's own card while off, in the light and the dark look.
- Every card of this plugin turns the same blue when on. The plugin has no colour choice, because a plugin draws in the
  screen's colours.
- String lights have no icon of their own in Tessera's set: **String lights** uses the light strip.
- While Home Assistant has not answered yet, the card says Unavailable and a tap does nothing.
