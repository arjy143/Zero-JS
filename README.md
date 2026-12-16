# Zero-JS

This is a starter kit for when I need to make a website that looks decent without having to mess around with installing a whole framework and installing a billion dependencies. 

It consists of a stylesheet, some themes, and a bit of JS. There's nothing to install, the files only need to be linked. I also designed it to allow for accessibility options by default.

# How to use it

1. Copy the `kit/` folder into your site.
2. Copy [template.html](template.html), rename it, and write HTML inside `<main>`.
3. Open it in a browser.

```html
<link rel="stylesheet" href="kit/base.css">   <!-- required -->
<link rel="stylesheet" href="kit/themes.css"> <!-- optional: extra palettes -->
<script src="kit/kit.js"></script>             <!-- optional: in <head>, no defer -->
```

`kit.js` adds opt-in behaviours, each switched on by an attribute: remembered theme pickers, copy buttons, tables of contents, sortable and filterable tables, tables loaded from JSON, dialogs and accessible form errors. It goes in `<head>` without `defer` so a saved dark theme is applied before the page appears, with no white flash.

To restyle, override tokens such as `--accent`, `--font` and `--radius` in your own CSS after `base.css`. Pages that load JSON need a local server (`python3 -m http.server`). Shared headers across many pages are optional: `python3 tools/include.py src out` stitches them in.

# More info

- [examples/docs.html](examples/docs.html): the full guide, covering tokens, components, forms, tables, kit.js and accessibility
- [index.html](index.html): overview and live theme previews
- `examples/`: a dashboard, settings form, article and every-element test page