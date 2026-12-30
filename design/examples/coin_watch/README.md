# Coin watch

What a coin costs now, and how its last 24 hours went: one large price, and the line of the day beside or under it.

## The idea

The most ordinary tile there is, a value over time, with everything taken off that nobody would miss: no axis, no grid, no
legend, no box around a coin. The price is the hero and the line proves it. Green says that the coin costs more than
yesterday and red that it costs less, and then nothing else on the tile has a colour ("One hue" in `design/SKILL.md`). The
dotted line is yesterday's price, the dot is now. With more room the first coin grows and the others become rows, instead
of equal boxes beside each other (`design/data.md`, "Several of the same"), and only a large tile writes the day's highest
and lowest price, at the points themselves.

## What to copy

- `CoinView::draw_day` in `coin_view.h`: values over time with `ui::graph`, a line to compare with, and room under the
  lowest point for a word (`GraphLook::low`).
- `CoinView::mark` and `write_hours`: words at a point of the line, and hours at their place, with `ui::graph_point`.
- `CoinView::agree` and `Common`: several things of one kind that settle on one size of number and one width of words first.
- `Face::build` in `coin_watch.cpp`: one plugin that is a cell, a row of coins, a list and a page, chosen by millimetres.
- `Face::list`: rows that share the height, the first at the top and the last on the foot.
- `coin.h`: a price with the digits that matter, large sums and a true minus, as the screen's language writes them.
- `CoinWatch::day`: a fetch the screen asks for, one question at a time, kept once for all tiles that show it.

## Data

Real prices, from [CoinGecko](https://www.coingecko.com)'s free API: no account and no key. `market` in
`tessera-plugin.yaml` asks for all coins of a tile in one question every two minutes, `day` for the line of one coin every
quarter of an hour. The free API allows a few questions a minute, so the lines of a new tile come in one after the other;
until then a dotted line keeps their place. Without an answer the tile keeps its last prices, in grey. The prices in
`preview.yaml` are made up.

## Set up

1. Add the plugin to a screen in Tessera. The screen builds once.
2. In Layout, place the **Coins** tile from the library's Plugins group.
3. In the inspector, type a name or a symbol under **Coins** and pick the coin from the list. Add up to eight and drag them
   into the order you want: the first one stands largest.
4. Choose the **Currency**. Tap a coin on the tile for its card.

## Privacy

Tessera (the app in Home Assistant, not the screen) asks `api.coingecko.com` for the coins and the currency you choose, and
for what you type while you look for a coin. CoinGecko sees the address of your Home Assistant and those names, nothing
else. No key, account or personal data is sent.
