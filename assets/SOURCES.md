# Asset provenance

Both packs are **CC0 1.0** (public domain dedication). Attribution is not
required; this file exists so the origin and licence stay verifiable.

## assets/fruits/*.png

- Pack: "Assets Free: Backgrounds of Fruit & Sprites" by Wenrexa
- Page: https://opengameart.org/content/assets-free-backgrounds-of-fruit-sprites
- Licence: CC0 1.0 <https://creativecommons.org/publicdomain/zero/1.0/>

Eight round fruits were taken from `Sprites Fruits/Items/` in the pack. The
archive is 94 MB, almost all of it wallpapers we do not need, so only the byte
range holding the sprites was fetched:

```console
$ curl -r 92070742-94262792 \
    https://opengameart.org/sites/default/files/sprites_fruits.zip -o items.part
```

Each sprite was then cropped to its alpha bounding box, padded to a square and
resized to 128x128:

| file | source | file | source |
|---|---|---|---|
| `apple.png` | `Items/18.png` | `orange.png` | `Items/19.png` |
| `bloodorange.png` | `Items/07.png` | `peach.png` | `Items/42.png` |
| `kiwi.png` | `Items/22.png` | `strawberry.png` | `Items/25.png` |
| `lemon.png` | `Items/05.png` | `watermelon.png` | `Items/10.png` |

The pack contains fruit only -- it has no vegetables.

## assets/bounce.ogg

- Pack: "Impact Sounds" by Kenney
- Page: https://kenney.nl/assets/impact-sounds
- Licence: CC0 1.0
- File: `Audio/impactSoft_medium_000.ogg`, copied verbatim (44.1 kHz stereo,
  0.118 s). Kept as Ogg rather than transcoded to WAV: raylib loads Ogg
  natively, so re-encoding would only lose quality.
