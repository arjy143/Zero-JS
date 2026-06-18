// =============================================================================
// docs_app — a fully working documentation website served by a C++ backend.
//
// Everything you see is rendered from C++ using the ZeroJS component API: the
// full page on first load, and small HTML fragments for each HTMX interaction.
// No JavaScript is written by hand — HTMX (loaded by the library) wires the
// front end to these endpoints.
//
// Backend functionality:
//   GET  /                 full page (Introduction)
//   GET  /page/<slug>      a doc page — full page on a normal request,
//                          just the content fragment on an HTMX request
//   GET  /search?q=...     live search results fragment (search-as-you-type)
//   POST /feedback?...     record a 👍/👎 vote, return the updated widget
//   GET  /health           plain-text health check
//
// Build:  g++ -std=c++17 -O2 examples/docs_app/docs_app.cpp -o examples/docs_app/docs_app
// Run:    ./examples/docs_app/docs_app 8080   then open http://localhost:8080
// =============================================================================

#include "../../zero_js.hpp"

#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <csignal>

#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>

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
static const std::vector<Doc> kDocs = {
    {"intro",      "Introduction",     "Getting Started", "What ZeroJS is and why it exists."},
    {"install",    "Installation",     "Getting Started", "Add the header to your project and compile."},
    {"quickstart", "Quick Start",      "Getting Started", "Render your first page in a few lines."},
    {"components", "Components",        "Core Concepts",   "The building blocks: cards, grids, badges and more."},
    {"layout",     "Layout System",    "Core Concepts",   "Compose pages with App, Grid, Row and Column."},
    {"htmx",       "HTMX & Backend",   "Guides",          "Add live interactivity with a C++ server."},
    {"theming",    "Theming",          "Guides",          "Dark, Light and Cream themes out of the box."},
};

// In-memory feedback tallies: slug -> {helpful, not helpful}.
static std::map<std::string, std::pair<int,int>> g_feedback;

static const Doc* find_doc(const std::string& slug) {
    for (const auto& d : kDocs) if (d.slug == slug) return &d;
    return nullptr;
}

// -----------------------------------------------------------------------------
// Small text helpers
// -----------------------------------------------------------------------------

static std::string to_lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c){ return std::tolower(c); });
    return s;
}

static std::string html_escape(const std::string& s) {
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

static std::string url_decode(const std::string& s) {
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

static std::map<std::string, std::string> parse_query(const std::string& qs) {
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
// Rendering — everything below produces HTML via the ZeroJS component API
// -----------------------------------------------------------------------------

static std::string code_block(const std::string& lang, const std::string& code) {
    return Card().compact().classes("ew-code-block")
        .add(Row()
            .add(Text(lang).muted().classes("ew-flex-grow"))
            .add(Button("Copy").ghost().classes("ew-button-xs")))
        .add(Text(code).classes("ew-code"))
        .render();
}

// The body of each doc page.
static std::string doc_body(const std::string& slug) {
    std::ostringstream o;

    if (slug == "intro") {
        o << Card().title("Overview").accent()
                .add(Text("ZeroJS is a header-only C++ library for generating elegant, "
                          "responsive websites. You describe the page as a tree of components "
                          "in C++; the library renders clean HTML and CSS. Interactivity comes "
                          "from HTMX, so you never write JavaScript by hand."))
                .render();
        o << Spacer().render();
        o << Text("Why ZeroJS?").h2().render();
        o << List()
                .item("Header-only — include one file, compile with any C++17 compiler.")
                .item("No build pipeline, no node_modules, no framework churn.")
                .item("A chainable, readable component API that mirrors the page.")
                .item("Server-side rendering of fragments for HTMX, all in C++.")
                .render();
        o << Box().classes("ew-blockquote")
                .add(Text("This very site is a single C++ program. The page you are reading "
                          "was rendered on the server and swapped in by HTMX."))
                .render();
    } else if (slug == "install") {
        o << Text("ZeroJS is header-only. Copy zero_js.hpp and the src/ directory into your "
                  "project and include it.").secondary().render();
        o << Spacer().render();
        o << Text("Option 1 — direct include").h3().render();
        o << code_block("cpp", "#include \"zero_js.hpp\"\nusing namespace zero_js;");
        o << Spacer().render();
        o << Text("Option 2 — compile an example").h3().render();
        o << code_block("bash",
                        "g++ -std=c++17 -O2 examples/docs_app/docs_app.cpp \\\n"
                        "    -o docs_app\n"
                        "./docs_app 8080");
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
                          "all talk to this C++ server. Each interaction returns a small HTML "
                          "fragment that HTMX swaps into the page."))
                .render();
        o << Spacer().render();
        o << Text("Navigation without a page reload").h3().render();
        o << code_block("cpp",
                        "SidebarItem(\"Installation\")\n"
                        "    .get(\"/page/install\")        // ask the server\n"
                        "    .target(\"#doc-content\")      // swap into here\n"
                        "    .push_url(\"/page/install\");  // update the URL");
        o << Spacer().render();
        o << Text("Search as you type").h3().render();
        o << code_block("cpp",
                        "Input(\"q\")\n"
                        "    .get(\"/search\")\n"
                        "    .trigger(\"keyup changed delay:300ms\")\n"
                        "    .target(\"#search-results\");");
        o << Spacer().render();
        o << Text("On the server you read the query and return rendered components — the "
                  "same API you used to build the page.").secondary().render();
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
static std::string feedback_widget(const std::string& slug, bool just_voted) {
    auto& tally = g_feedback[slug];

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
        .add(Button("\xF0\x9F\x91\x8D Helpful (" + std::to_string(tally.first) + ")")
                .secondary()
                .post("/feedback?vote=up&slug=" + slug)
                .target("#feedback").swap("outerHTML"))
        .add(Button("\xF0\x9F\x91\x8E Not really (" + std::to_string(tally.second) + ")")
                .ghost()
                .post("/feedback?vote=down&slug=" + slug)
                .target("#feedback").swap("outerHTML")));
    return box.render();
}

// The inner HTML of #doc-content for a given page. Used both as a full-page
// child and as the standalone HTMX fragment.
static std::string content_inner(const std::string& slug) {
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

static std::string search_results(const std::string& query) {
    std::string q = to_lower(query);
    // Trim whitespace.
    while (!q.empty() && std::isspace((unsigned char)q.front())) q.erase(q.begin());
    while (!q.empty() && std::isspace((unsigned char)q.back()))  q.pop_back();

    if (q.empty()) return ""; // clears the results area

    Card results;
    results.compact();
    int matches = 0;
    for (const auto& d : kDocs) {
        std::string hay = to_lower(d.title + " " + d.summary + " " + d.section);
        if (hay.find(q) == std::string::npos) continue;
        ++matches;
        results.add(Box()
            .add(Link(d.title, "#")
                    .get("/page/" + d.slug)
                    .target("#doc-content")
                    .push_url("/page/" + d.slug))
            .add(Text(d.summary).muted()));
        results.add(Divider());
    }

    if (matches == 0) {
        return Text("No results for \"" + html_escape(query) + "\".").muted().render();
    }
    return results.render();
}

static std::string render_full_page(const std::string& slug) {
    const Doc* current = find_doc(slug);
    std::string title = current ? current->title : "Not found";

    Page page("ZeroJS Docs — " + title);
    page.light_mode();

    App app;
    app.navbar(
        Navbar()
            .brand("ZeroJS Docs")
            .add(NavItem("Guide").href("/").active())
            .add(NavItem("GitHub").href("https://github.com"))
            .addAction(Button("v1.0.0").ghost().classes("ew-button-sm")));

    // Sidebar: grouped, HTMX-driven navigation.
    Sidebar sidebar;
    std::string last_section;
    SidebarSection section;
    bool have_section = false;
    auto flush = [&]() { if (have_section) sidebar.add(section); };
    for (const auto& d : kDocs) {
        if (d.section != last_section) {
            flush();
            section = SidebarSection(d.section);
            last_section = d.section;
            have_section = true;
        }
        SidebarItem item(d.title);
        item.get("/page/" + d.slug)
            .target("#doc-content")
            .swap("innerHTML")
            .push_url("/page/" + d.slug);
        if (d.slug == slug) item.active();
        section.add(item);
    }
    flush();
    app.sidebar(sidebar);

    // Search box + results area.
    app.add(Card().compact()
        .add(Input("q")
                .placeholder("Search the docs…")
                .get("/search")
                .trigger("keyup changed delay:300ms")
                .target("#search-results"))
        .add(Box().id("search-results")));

    app.add(Spacer());

    // Main content target.
    app.add(Box().id("doc-content").add(Raw(content_inner(slug))));

    page.add(app);
    return page.render();
}

// -----------------------------------------------------------------------------
// HTTP layer
// -----------------------------------------------------------------------------

static void send_response(int fd, const std::string& status,
                          const std::string& content_type,
                          const std::string& body) {
    std::ostringstream res;
    res << "HTTP/1.1 " << status << "\r\n"
        << "Content-Type: " << content_type << "\r\n"
        << "Content-Length: " << body.size() << "\r\n"
        << "Cache-Control: no-store\r\n"
        << "Connection: close\r\n\r\n"
        << body;
    std::string out = res.str();
    ssize_t off = 0;
    while (off < (ssize_t)out.size()) {
        ssize_t n = write(fd, out.data() + off, out.size() - off);
        if (n <= 0) break;
        off += n;
    }
}

static void handle(int fd) {
    char buf[8192];
    ssize_t n = read(fd, buf, sizeof(buf) - 1);
    if (n <= 0) { close(fd); return; }
    buf[n] = '\0';
    std::string req(buf, n);

    // Request line: METHOD SP TARGET SP HTTP/x.x
    std::istringstream rs(req);
    std::string method, target;
    rs >> method >> target;

    std::string path = target, query;
    if (auto qpos = target.find('?'); qpos != std::string::npos) {
        path = target.substr(0, qpos);
        query = target.substr(qpos + 1);
    }

    const bool is_htmx = to_lower(req).find("hx-request:") != std::string::npos;
    std::cout << method << " " << target << (is_htmx ? "  [htmx]" : "") << "\n";

    // ---- Routes ----------------------------------------------------------
    if (method == "GET" && path == "/") {
        send_response(fd, "200 OK", "text/html; charset=utf-8", render_full_page("intro"));

    } else if (method == "GET" && path.rfind("/page/", 0) == 0) {
        std::string slug = path.substr(6);
        const std::string status = find_doc(slug) ? "200 OK" : "404 Not Found";
        if (is_htmx) {
            // Just the fragment that swaps into #doc-content.
            send_response(fd, status, "text/html; charset=utf-8", content_inner(slug));
        } else {
            // Direct visit / refresh: serve the whole page so deep links work.
            send_response(fd, status, "text/html; charset=utf-8", render_full_page(slug));
        }

    } else if (method == "GET" && path == "/search") {
        auto params = parse_query(query);
        send_response(fd, "200 OK", "text/html; charset=utf-8", search_results(params["q"]));

    } else if (method == "POST" && path == "/feedback") {
        auto params = parse_query(query);
        std::string slug = params["slug"];
        std::string vote = params["vote"];
        if (find_doc(slug)) {
            if (vote == "up")   g_feedback[slug].first++;
            if (vote == "down") g_feedback[slug].second++;
        }
        send_response(fd, "200 OK", "text/html; charset=utf-8", feedback_widget(slug, true));

    } else if (method == "GET" && path == "/health") {
        send_response(fd, "200 OK", "text/plain", "ok");

    } else if (path == "/favicon.ico") {
        send_response(fd, "204 No Content", "text/plain", "");

    } else {
        send_response(fd, "404 Not Found", "text/html; charset=utf-8",
                      Text("404 — Not Found").h1().render());
    }

    close(fd);
}

int main(int argc, char* argv[]) {
    std::signal(SIGPIPE, SIG_IGN);
    int port = (argc > 1) ? std::atoi(argv[1]) : 8080;

    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) { std::cerr << "socket() failed\n"; return 1; }

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(port);

    if (bind(server_fd, (sockaddr*)&addr, sizeof(addr)) < 0) {
        std::cerr << "Failed to bind to port " << port << "\n";
        return 1;
    }
    if (listen(server_fd, 16) < 0) { std::cerr << "listen() failed\n"; return 1; }

    std::cout << "ZeroJS docs running at http://localhost:" << port << "\n";
    std::cout << "Press Ctrl+C to stop.\n\n";

    while (true) {
        int client = accept(server_fd, nullptr, nullptr);
        if (client >= 0) handle(client);
    }
}
