// =============================================================================
// docs_site — generates a static documentation website.
//
// Output (written to examples/docs_site/site/):
//   index.html              the full shell (navbar, sidebar, search, content)
//   fragments/<slug>.html   one content fragment per page, loaded by HTMX
//
// Serve it with the file server in testing/:
//   g++ -std=c++17 -O2 examples/docs_site/docs_site.cpp -o examples/docs_site/docs_site
//   ./examples/docs_site/docs_site
//   g++ -std=c++20 -O2 testing/server.cpp -o testing/server
//   ./testing/server 8080 examples/docs_site/site
//
// Then open http://localhost:8080
// =============================================================================

#include "content.hpp"

#include <filesystem>
#include <iostream>

using namespace zero_js;
namespace fs = std::filesystem;

// Build the full page shell with `slug` as the active/initial page.
static Page build_shell(const std::string& slug) {
    Page page("ZeroJS Docs");
    page.light_mode();

    App app;
    app.navbar(
        Navbar()
            .brand("ZeroJS Docs")
            .add(NavItem("Guide").href("/").active())
            .add(NavItem("GitHub").href("https://github.com"))
            .addAction(Button("v1.0.0").ghost().classes("ew-button-sm")));

    // Sidebar: grouped, HTMX-driven navigation that loads static fragments.
    Sidebar sidebar;
    std::string last_section;
    SidebarSection section;
    bool have_section = false;
    for (const auto& d : docs::docs()) {
        if (d.section != last_section) {
            if (have_section) sidebar.add(section);
            section = SidebarSection(d.section);
            last_section = d.section;
            have_section = true;
        }
        SidebarItem item(d.title);
        item.get("/fragments/" + d.slug + ".html")
            .target("#doc-content")
            .swap("innerHTML");
        if (d.slug == slug) item.active();
        section.add(item);
    }
    if (have_section) sidebar.add(section);
    app.sidebar(sidebar);

    // Search box + results area.
    app.add(Card().compact()
        .add(Input("q")
                .placeholder("Search the docs…")
                .get("/api/search")
                .trigger("keyup changed delay:300ms")
                .target("#search-results"))
        .add(Box().id("search-results")));

    app.add(Spacer());

    // Main content target, pre-filled with the active page.
    app.add(Box().id("doc-content").add(Raw(docs::content_inner(slug))));

    page.add(app);
    return page;
}

int main() {
    const fs::path out = "examples/docs_site/site";
    fs::create_directories(out / "fragments");

    // Home page = shell with the Introduction already in place.
    build_shell("intro").render_to_file((out / "index.html").string());
    std::cout << "Generated " << (out / "index.html").string() << "\n";

    // One fragment per page for HTMX navigation.
    for (const auto& d : docs::docs()) {
        std::string path = (out / "fragments" / (d.slug + ".html")).string();
        write_to_file(path, docs::content_inner(d.slug));
        std::cout << "Generated " << path << "\n";
    }

    std::cout << "\nServe it with:\n"
              << "  ./testing/server 8080 examples/docs_site/site\n";
    return 0;
}
