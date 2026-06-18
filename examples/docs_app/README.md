# docs_app — a working documentation website with a C++ backend

Unlike the other examples (which generate static `.html` files), this one is a
**self-contained HTTP server**. The page and every interactive fragment are
rendered from C++ using the ZeroJS component API. HTMX — loaded by the library —
wires the browser to the server, so there is **no hand-written JavaScript**.

## Build & run

```bash
g++ -std=c++17 -O2 examples/docs_app/docs_app.cpp -o examples/docs_app/docs_app
./examples/docs_app/docs_app 8080
```

Then open <http://localhost:8080>. (HTMX is loaded from a CDN, so the machine
viewing the page needs internet access.)

## What's dynamic

| Interaction | Front end (HTMX) | Backend route |
|-------------|------------------|---------------|
| Click a sidebar link | `hx-get` → swap `#doc-content`, `hx-push-url` | `GET /page/<slug>` |
| Search as you type | `hx-get` on `keyup changed delay:300ms` | `GET /search?q=...` |
| 👍 / 👎 feedback | `hx-post` → swap the widget | `POST /feedback?slug=&vote=` |
| Refresh / deep link | normal browser request | `GET /page/<slug>` (full page) |

### How the navigation trick works

`GET /page/<slug>` looks at the `HX-Request` header:

* **HTMX request** → returns only the content fragment, which is swapped into
  `#doc-content`. Fast, no full reload.
* **Normal request** (refresh, bookmarked deep link) → returns the entire page
  with that content already in place. So URLs like `/page/install` work on
  their own.

The same `content_inner(slug)` function produces both — once on its own, once
wrapped in the full `App` shell.

## Try it from the terminal

```bash
curl localhost:8080/health                                   # ok
curl -H "HX-Request: true" localhost:8080/page/install       # content fragment
curl "localhost:8080/search?q=theme"                         # search results
curl -X POST "localhost:8080/feedback?slug=intro&vote=up"    # vote, get widget
```

## Notes

* Single-threaded blocking server — perfect for a local demo, not for
  production. Feedback tallies live in memory and reset when the process exits.
* Because it runs forever, this example is intentionally left out of
  `build_examples.sh`.
