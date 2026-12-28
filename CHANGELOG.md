# Changelog

## 1.4 (not released yet)

Bug fixes only, see the commits for the details. Programs written for 1.3 compile without changes, but some may look or behave differently:

* Images without tiles are drawn at the scale you ask for, from their top left corner. It was applied twice.
* `ML_SetSpriteSize` and `ML_SetBackgroundSize` stretch the image.
* `ML_Rand(min, max)` never returns `max` or more.
* `ML_IsSpriteVisible` doesn't change `visible` anymore.
* Texts are brighter, because their edges were too dark, and have slightly different spacing, line height and centering.
* `_screenHeight` is smaller in PAL at 50 Hz: it's the height that GX draws.
* `RGB_888_565` puts red in the high bits, as GX expects. Red and blue were swapped.
* MP3 and MOD stop each other, because they can't play together.
