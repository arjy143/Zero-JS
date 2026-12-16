// =============================================================================
// content.hpp — the documentation content and the fragments rendered for it.
//
// Shared by two programs so there is a single source of truth:
//   * docs_site.cpp        generates the static site (index + page fragments)
//   * testing/server.cpp   answers the live /api/search and /api/feedback calls
//
// Everything is produced with the ZeroJS component API — the same code renders
// the static files and the dynamic responses.
// =============================================================================
#pragma once

#include "../../zero_js.hpp"

#include <string>
#include <sstream>
#include <vector>
#include <map>
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <utility>

namespace docs {

using namespace zero_js;

// -----------------------------------------------------------------------------
// Content model
// -----------------------------------------------------------------------------

struct Doc {
    std::string slug;
    std::string title;
    std::string section;
    std::string summary;
};

// Order here is the order shown in the sidebar.
inline const std::vector<Doc>& docs() {
    static const std::vector<Doc> kDocs = {
        {"intro",      "Introduction",   "Getting Started", "What ZeroJS is and why it exists."},
        {"install",    "Installation",   "Getting Started", "Add the header to your project and compile."},
        {"quickstart", "Quick Start",    "Getting Started", "Render your first page in a few lines."},
        {"components", "Components",      "Core Concepts",   "The building blocks: cards, grids, badges and more."},
        {"layout",     "Layout System",  "Core Concepts",   "Compose pages with App, Grid, Row and Column."},
        {"htmx",       "HTMX & Backend", "Guides",          "Add live interactivity with a C++ server."},
        {"theming",    "Theming",        "Guides",          "Dark, Light and Cream themes out of the box."},
    };
    return kDocs;
}

inline const Doc* find_doc(const std::string& slug) {
    for (const auto& d : docs()) if (d.slug == slug) return &d;
    return nullptr;
}

// In-memory feedback tallies: slug -> {helpful, not helpful}.
// (Lives in the server process; the static generator just renders zeros.)
inline std::map<std::string, std::pair<int,int>>& feedback_store() {
    static std::map<std::string, std::pair<int,int>> store;
    return store;
}

// -----------------------------------------------------------------------------
// Text helpers (also used by the server to parse requests)
// -----------------------------------------------------------------------------

inline std::string to_lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c){ return std::tolower(c); });
    return s;
}

inline std::string html_escape(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (char c : s) {
        switch (c) {
            case '&': out += "&amp;";  break;
            case '<': out += "&lt;";   break;
            case '>': out += "&gt;";   break;
            case '"': out += "&quot;"; break;
            default:  out += c;
        }
    }
    return out;
}

inline std::string url_decode(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '+') {
            out += ' ';
        } else if (s[i] == '%' && i + 2 < s.size()) {
            out += static_cast<char>(std::strtol(s.substr(i + 1, 2).c_str(), nullptr, 16));
            i += 2;
        } else {
            out += s[i];
        }
    }
    return out;
}

inline std::map<std::string, std::string> parse_query(const std::string& qs) {
    std::map<std::string, std::string> params;
    std::stringstream ss(qs);
    std::string pair;
    while (std::getline(ss, pair, '&')) {
        auto eq = pair.find('=');
        if (eq == std::string::npos) continue;
        params[url_decode(pair.substr(0, eq))] = url_decode(pair.substr(eq + 1));
    }
    return params;
}

// -----------------------------------------------------------------------------
// Rendering — all HTML below comes from the component API
// -----------------------------------------------------------------------------

inline std::string code_block(const std::string& lang, const std::string& code) {
    return Card().compact().classes("ew-code-block")
        .add(Row()
            .add(Text(lang).muted().classes("ew-flex-grow"))
            .add(Button("Copy").ghost().classes("ew-button-xs")))
        .add(Text(code).classes("ew-code"))
        .render();
}

inline std::string doc_body(const std::string& slug) {
    std::ostringstream o;

    if (slug == "intro") {
        o << Card().title("Overview").accent()
                .add(Text("ZeroJS is a header-only C++ library for generating elegant, "
                          "responsive websites. You describe the page as a tree of components "
                          "in C++; the library renders clean HTML and CSS. Interactivity comes "
                          "from HTMX, which is bundled into every page — so you never write "
                          "JavaScript by hand and never pull in a dependency."))
                .render();
        o << Spacer().render();
        o << Text("Why ZeroJS?").h2().render();
        o << List()
                .item("Header-only — include one file, compile with any C++17 compiler.")
                .item("Zero dependencies — HTMX is inlined, pages work offline.")
                .item("A chainable, readable component API that mirrors the page.")
                .item("Server-side rendering of fragments for HTMX, all in C++.")
                .render();
        o << Box().classes("ew-blockquote")
                .add(Text("This site is static HTML generated by C++ and served by the "
                          "little file server in testing/. The sidebar, search and feedback "
                          "are wired up with HTMX."))
                .render();
    } else if (slug == "install") {
        o << Text("ZeroJS is header-only. Copy zero_js.hpp and the src/ directory into your "
                  "project and include it.").secondary().render();
        o << Spacer().render();
        o << Text("Option 1 — direct include").h3().render();
        o << code_block("cpp", "#include \"zero_js.hpp\"\nusing namespace zero_js;");
        o << Spacer().render();
        o << Text("Option 2 — generate this site and serve it").h3().render();
        o << code_block("bash",
                        "g++ -std=c++17 -O2 examples/docs_site/docs_site.cpp -o docs_site\n"
                        "./docs_site                       # writes examples/docs_site/site/\n"
                        "g++ -std=c++20 -O2 testing/server.cpp -o testing/server\n"
                        "./testing/server 8080 examples/docs_site/site");
    } else if (slug == "quickstart") {
        o << Text("A complete program that writes an HTML file:").secondary().render();
        o << Spacer().render();
        o << code_block("cpp",
                        "#include \"zero_js.hpp\"\n"
                        "using namespace zero_js;\n\n"
                        "int main() {\n"
                        "    Page page(\"My Website\");\n"
                        "    page.light_mode();\n\n"
                        "    page.add(\n"
                        "        Card().title(\"Hello World\")\n"
                        "            .add(Text(\"Welcome to ZeroJS!\"))\n"
                        "            .add(Button(\"Get Started\"))\n"
                        "    );\n\n"
                        "    page.render_to_file(\"index.html\");\n"
                        "}");
        o << Spacer().render();
        o << Text("Open index.html in any browser — no server required for a static page.")
                .muted().render();
    } else if (slug == "components") {
        o << Text("ZeroJS ships with the components you need for most content sites.")
                .secondary().render();
        o << Spacer().render();
        o << Grid().columns(2)
                .add(Card().title("Display")
                    .add(List().item("Text — headings & paragraphs")
                               .item("Badge — status pills")
                               .item("Stat — metrics")
                               .item("Table — data tables")
                               .item("Progress — bars")))
                .add(Card().title("Layout")
                    .add(List().item("App — navbar + sidebar shell")
                               .item("Grid / Row / Column")
                               .item("Card — content cards")
                               .item("Divider / Spacer")))
                .add(Card().title("Interactive")
                    .add(List().item("Button — four variants")
                               .item("Input / Textarea")
                               .item("Checkbox")
                               .item("Form — HTMX submit")))
                .add(Card().title("Charts")
                    .add(List().item("LineChart")
                               .item("BarChart")
                               .item("PieChart")))
                .render();
        o << Spacer().render();
        o << Row().gap("sm").wrap()
                .add(Badge("C++17"))
                .add(Badge("Header-Only"))
                .add(Badge("No JavaScript").success())
                .add(Badge("HTMX Powered"))
                .render();
    } else if (slug == "layout") {
        o << Text("Layouts are just nested components. A grid of cards is a Grid that "
                  "contains Cards:").secondary().render();
        o << Spacer().render();
        o << code_block("cpp",
                        "app.add(\n"
                        "    Grid().columns(3)\n"
                        "        .add(Card().title(\"One\"))\n"
                        "        .add(Card().title(\"Two\"))\n"
                        "        .add(Card().title(\"Three\"))\n"
                        ");");
        o << Spacer().render();
        o << Text("The result, rendered live:").muted().render();
        o << Spacer().sm().render();
        o << Grid().columns(3)
                .add(Card().compact().add(Text("One").h3()))
                .add(Card().compact().add(Text("Two").h3()))
                .add(Card().compact().add(Text("Three").h3()))
                .render();
    } else if (slug == "htmx") {
        o << Card().title("This page is the demo").accent()
                .add(Text("The sidebar links, the search box and the feedback buttons below "
                          "all use HTMX. Navigation loads static fragment files; search and "
                          "feedback are answered by endpoints added to testing/server.cpp."))
                .render();
        o << Spacer().render();
        o << Text("Navigation loads a static fragment").h3().render();
        o << code_block("cpp",
                        "SidebarItem(\"Installation\")\n"
                        "    .get(\"/fragments/install.html\")  // served as a file\n"
                        "    .target(\"#doc-content\");          // swap into here");
        o << Spacer().render();
        o << Text("Search as you type (server endpoint)").h3().render();
        o << code_block("cpp",
                        "Input(\"q\")\n"
                        "    .get(\"/api/search\")\n"
                        "    .trigger(\"keyup changed delay:300ms\")\n"
                        "    .target(\"#search-results\");");
        o << Spacer().render();
        o << Text("The server reads the query and returns rendered components — the same "
                  "API used to build the page.").secondary().render();
    } else { // theming
        o << Text("Pick a theme on the Page object; every component adapts automatically.")
                .secondary().render();
        o << Spacer().render();
        o << code_block("cpp",
                        "page.dark_mode();   // terminal green on black\n"
                        "page.light_mode();  // clean and professional\n"
                        "page.cream_mode();  // warm, paper-like reading");
        o << Spacer().render();
        o << Grid().columns(3)
                .add(Card().compact().border("#22c55e")
                    .add(Text("Dark").h3()).add(Text("Developer tools.").muted()))
                .add(Card().compact().border("#18181b")
                    .add(Text("Light").h3()).add(Text("Documentation.").muted()))
                .add(Card().compact().border("#8b2500")
                    .add(Text("Cream").h3()).add(Text("Long-form reading.").muted()))
                .render();
    }

    return o.str();
}

// The 👍 / 👎 widget. Re-rendered after each vote so the counts update in place.
inline std::string feedback_widget(const std::string& slug, bool just_voted) {
    auto& tally = feedback_store()[slug];

    Box box;
    box.id("feedback");

    if (just_voted) {
        box.add(Text("Thanks for your feedback!").accent());
        box.add(Spacer().sm());
        box.add(Text(std::to_string(tally.first) + " found this helpful, "
                     + std::to_string(tally.second) + " did not.").muted());
        return box.render();
    }

    box.add(Text("Was this page helpful?").secondary());
    box.add(Spacer().sm());
    box.add(Row().gap("sm")
        .add(Button("\xF0\x9F\x91\x8D Helpful")
                .secondary()
                .post("/api/feedback?vote=up&slug=" + slug)
                .target("#feedback").swap("outerHTML"))
        .add(Button("\xF0\x9F\x91\x8E Not really")
                .ghost()
                .post("/api/feedback?vote=down&slug=" + slug)
                .target("#feedback").swap("outerHTML")));
    return box.render();
}

// The inner HTML of #doc-content for a page: used as the initial home content
// and written out as each /fragments/<slug>.html file.
inline std::string content_inner(const std::string& slug) {
    const Doc* d = find_doc(slug);
    if (!d) {
        return Text("Page not found").h1().render() +
               Text("No documentation page matches that address.").secondary().render();
    }
    std::ostringstream o;
    o << Text(d->title).h1().render();
    o << Text(d->summary).secondary().render();
    o << Spacer().render();
    o << doc_body(slug);
    o << Spacer().render();
    o << Divider().render();
    o << feedback_widget(slug, false);
    return o.str();
}

// Live search results fragment (rendered by the server).
inline std::string search_results(const std::string& query) {
    std::string q = to_lower(query);
    while (!q.empty() && std::isspace((unsigned char)q.front())) q.erase(q.begin());
    while (!q.empty() && std::isspace((unsigned char)q.back()))  q.pop_back();

    if (q.empty()) return ""; // clears the results area

    Card results;
    results.compact();
    int matches = 0;
    for (const auto& d : docs()) {
        std::string hay = to_lower(d.title + " " + d.summary + " " + d.section);
        if (hay.find(q) == std::string::npos) continue;
        ++matches;
        results.add(Box()
            .add(Link(d.title, "#")
                    .get("/fragments/" + d.slug + ".html")
                    .target("#doc-content"))
            .add(Text(d.summary).muted()));
        results.add(Divider());
    }

    if (matches == 0) {
        return Text("No results for \"" + html_escape(query) + "\".").muted().render();
    }
    return results.render();
}

} // namespace docs
