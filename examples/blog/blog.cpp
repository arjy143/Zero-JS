#include "../../zero_js.hpp"
#include <iostream>

using namespace zero_js;

// A small post-card used in the article index. Tags are rendered as badges and
// the whole title links through to the (hypothetical) article page.
Card post_card(const std::string& title,
               const std::string& date,
               const std::string& read_time,
               const std::string& excerpt,
               const std::vector<std::string>& tags) {
    Row meta;
    meta.gap("sm").wrap();
    meta.add(Text(date).muted());
    meta.add(Text("·").muted());
    meta.add(Text(read_time).muted());

    Row tag_row;
    tag_row.gap("sm").wrap();
    for (const auto& tag : tags) {
        tag_row.add(Badge(tag));
    }

    return Card()
        .add(meta)
        .add(Spacer().sm())
        .add(Link(title, "#article").classes("ew-heading-3"))
        .add(Spacer().sm())
        .add(Text(excerpt).secondary())
        .add(Spacer().sm())
        .add(Row()
            .add(tag_row.classes("ew-flex-grow"))
            .add(Link("Read →", "#article"))
        );
}

// A terminal-style code block, matching the look used in the docs example.
Card create_blog_code_block() {
    return Card().compact().classes("ew-code-block")
        .add(Row()
            .add(Text("cpp").muted().classes("ew-flex-grow"))
            .add(Button("Copy").ghost().classes("ew-button-xs"))
        )
        .add(Text(
            "page.add(\n"
            "    Card().title(\"Hello\")\n"
            "        .add(Text(\"No framework required.\"))\n"
            "        .add(Button(\"Read more\").get(\"/post/1\"))\n"
            ");"
        ).classes("ew-code"));
}

App create_blog_content() {
    App app;

    app.navbar(
        Navbar()
            .brand("monolog")
            .add(NavItem("Writing").href("#").active())
            .add(NavItem("Archive").href("#archive"))
            .add(NavItem("Tags").href("#tags"))
            .add(NavItem("About").href("#about"))
            .addAction(Button("Subscribe").outline().classes("ew-button-sm"))
    );

    // -- Index header ------------------------------------------------------
    app.add(
        Column()
            .add(Spacer())
            .add(Text("Writing").h1())
            .add(Text("Notes on systems programming, the web, and building tools that get out of the way.").secondary())
            .add(Spacer())
    );

    app.add(Divider());

    // -- Post index --------------------------------------------------------
    app.add(
        Column().gap("md")
            .add(post_card(
                "Why I render HTML from C++",
                "Jun 14, 2026", "6 min read",
                "Most frontend tooling assumes a Node pipeline. Here is how a header-only "
                "C++ library and a sprinkle of HTMX replaced 40 npm dependencies for my "
                "personal sites — and why the result is faster to ship.",
                {"C++", "HTMX", "Web"}
            ))
            .add(post_card(
                "Tabular numbers and the art of the dashboard",
                "Jun 2, 2026", "4 min read",
                "Monospaced digits make data feel trustworthy. A short tour of the "
                "typographic choices behind a dashboard that reads like a terminal.",
                {"Design", "Typography"}
            ))
            .add(post_card(
                "Server-sent events without a framework",
                "May 21, 2026", "8 min read",
                "Streaming updates to the browser usually means reaching for a heavy "
                "client library. SSE plus a few HTMX attributes gets you 90% of the way "
                "with none of the weight.",
                {"HTMX", "SSE", "Backend"}
            ))
    );

    app.add(Spacer().xl());
    app.add(Divider());
    app.add(Spacer());

    // -- Featured full article (shows off prose typography) ----------------
    app.add(
        Column().classes("ew-prose")
            .add(Text("Featured").muted())
            .add(Text("Why I render HTML from C++").h1())
            .add(Row().gap("sm").wrap()
                .add(Text("by Arjun Parmar").secondary())
                .add(Text("·").muted())
                .add(Text("Jun 14, 2026").muted())
                .add(Text("·").muted())
                .add(Badge("C++"))
                .add(Badge("HTMX"))
            )
            .add(Spacer())
            .add(Text("Every few years I rebuild my personal site, and every time the "
                      "JavaScript ecosystem has reinvented itself. The last rewrite pulled in "
                      "a bundler, a framework, a CSS-in-JS library and a few hundred transitive "
                      "dependencies — all to render what is, fundamentally, static text."))
            .add(Text("This time I tried something deliberately old-fashioned: generate the "
                      "HTML from a small C++ program at build time, and add interactivity with "
                      "HTMX attributes instead of a client-side runtime."))
            .add(Text("The component API reads like a tree").h2())
            .add(Text("Because everything is just a function call, the layout of the code "
                      "mirrors the layout of the page. There is no template language to learn "
                      "and no context-switch between markup and logic."))
            .add(create_blog_code_block())
            .add(Text("What you give up").h2())
            .add(Text("This approach is not for everyone. You lose the rich ecosystem of "
                      "ready-made widgets, and anything genuinely interactive still needs a "
                      "server endpoint. But for content-first sites the trade is worth it:"))
            .add(List()
                .item("No build step beyond a single g++ invocation.")
                .item("Pages are plain HTML — they work with JavaScript disabled.")
                .item("The whole site is one statically-linked binary you can copy anywhere.")
            )
            .add(Box().classes("ew-blockquote")
                .add(Text("The best dependency is the one you never add."))
            )
            .add(Text("Six months in, I have not missed the framework once. The site loads "
                      "instantly, the source is a few hundred readable lines, and rebuilding it "
                      "is a sub-second affair."))
            .add(Spacer())
            .add(Divider())
            .add(Row()
                .add(Text("Thanks for reading.").muted().classes("ew-flex-grow"))
                .add(Row().gap("sm")
                    .add(Link("Share", "#"))
                    .add(Link("Discuss", "#"))
                )
            )
    );

    app.add(Spacer().xl());
    app.add(Divider());

    // -- Footer ------------------------------------------------------------
    app.add(
        Row()
            .add(Text("© 2026 monolog. Built with ZeroJS.").muted().classes("ew-flex-grow"))
            .add(Row().gap("lg")
                .add(Link("RSS", "#"))
                .add(Link("GitHub", "#"))
                .add(Link("Email", "#"))
            )
    );

    return app;
}

int main() {
    {
        Page page("monolog — Writing (Cream)");
        page.cream_mode();
        page.add(create_blog_content());
        page.render_to_file("examples/blog/blog-cream.html");
        std::cout << "Generated blog-cream.html" << std::endl;
    }
    {
        Page page("monolog — Writing (Light)");
        page.light_mode();
        page.add(create_blog_content());
        page.render_to_file("examples/blog/blog-light.html");
        std::cout << "Generated blog-light.html" << std::endl;
    }
    {
        Page page("monolog — Writing (Dark)");
        page.dark_mode();
        page.add(create_blog_content());
        page.render_to_file("examples/blog/blog-dark.html");
        std::cout << "Generated blog-dark.html" << std::endl;
    }

    std::cout << "\nOpen any of the HTML files in your browser:" << std::endl;
    std::cout << "  - blog-cream.html (warm, paper-like reading)" << std::endl;
    std::cout << "  - blog-light.html (clean, minimal)" << std::endl;
    std::cout << "  - blog-dark.html  (terminal style)" << std::endl;
    return 0;
}
