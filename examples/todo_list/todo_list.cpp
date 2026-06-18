#include "../../zero_js.hpp"
#include <iostream>

using namespace zero_js;

// A single task row: checkbox + label, an optional priority badge, and a
// delete button. The HTMX attributes show how this would talk to a backend;
// the page still reads correctly as static HTML.
Row task_item(int id,
              const std::string& label,
              bool done,
              const std::string& priority = "") {
    Row row;
    row.classes("ew-task");

    std::string toggle_url = "/tasks/" + std::to_string(id) + "/toggle";
    row.add(Checkbox(label).checked(done)
                .name("done")
                .post(toggle_url)
                .target("closest .ew-task")
                .swap("outerHTML")
                .classes("ew-flex-grow"));

    if (priority == "high") row.add(Badge("high").error());
    else if (priority == "med") row.add(Badge("med").warning());
    else if (priority == "low") row.add(Badge("low"));

    row.add(Button("×")
                .ghost()
                .classes("ew-button-xs")
                .post("/tasks/" + std::to_string(id) + "/delete")
                .target("closest .ew-task")
                .swap("outerHTML"));
    return row;
}

App create_todo_content() {
    App app;

    app.navbar(
        Navbar()
            .brand("done.")
            .add(NavItem("Tasks").href("#").active())
            .add(NavItem("Today").href("#today"))
            .add(NavItem("Upcoming").href("#upcoming"))
            .addAction(Button("+ New list").outline().classes("ew-button-sm"))
    );

    // Sidebar: task lists / contexts
    app.sidebar(
        Sidebar()
            .add(SidebarSection("Lists")
                .add(SidebarItem("Inbox").active())
                .add(SidebarItem("Today"))
                .add(SidebarItem("This Week"))
                .add(SidebarItem("Someday"))
            )
            .add(SidebarSection("Projects")
                .add(SidebarItem("Work"))
                .add(SidebarItem("Personal"))
                .add(SidebarItem("Side project"))
            )
            .add(SidebarSection("Filters")
                .add(SidebarItem("High priority"))
                .add(SidebarItem("Completed"))
            )
    );

    // Header
    app.add(
        Row()
            .add(Column().classes("ew-flex-grow")
                .add(Text("Inbox").h1())
                .add(Text("4 of 7 tasks completed today").secondary())
            )
            .add(Row().gap("sm")
                .add(Button("Clear done").ghost())
                .add(Button("Sort").secondary())
            )
    );

    app.add(Spacer());

    // Progress overview
    app.add(
        Card().compact()
            .add(Row()
                .add(Text("Today's progress").muted().classes("ew-flex-grow"))
                .add(Text("57%").accent())
            )
            .add(Spacer().sm())
            .add(Progress(4, 7))
    );

    app.add(Spacer());

    // Quick-add form (HTMX appends the new task to #task-list)
    app.add(
        Form()
            .post("/tasks")
            .target("#task-list")
            .swap("beforeend")
            .add(Row().gap("sm")
                .add(Input("title").placeholder("Add a task and press Enter…").classes("ew-flex-grow"))
                .add(Button("Add"))
            )
    );

    app.add(Spacer());

    // Active tasks
    app.add(Text("To do").h3());
    app.add(
        Card().id("task-list")
            .add(task_item(1, "Finish the Q3 planning doc", false, "high"))
            .add(Divider())
            .add(task_item(2, "Review pull request #482", false, "med"))
            .add(Divider())
            .add(task_item(3, "Reply to the design feedback", false, "med"))
            .add(Divider())
            .add(task_item(4, "Book flights for the conference", false, "low"))
            .add(Divider())
            .add(task_item(5, "Water the plants", false))
    );

    app.add(Spacer());

    // Completed tasks
    app.add(Text("Done").h3());
    app.add(
        Card()
            .add(task_item(6, "Send the weekly update", true))
            .add(Divider())
            .add(task_item(7, "Pay the electricity bill", true))
    );

    app.add(Spacer().xl());

    // Footer
    app.add(Divider());
    app.add(
        Row()
            .add(Text("done. — a tiny task list, built with ZeroJS.").muted().classes("ew-flex-grow"))
            .add(Text("7 tasks").muted())
    );

    return app;
}

int main() {
    {
        Page page("done. — Tasks (Dark)");
        page.dark_mode();
        page.add(create_todo_content());
        page.render_to_file("examples/todo_list/todo_list-dark.html");
        std::cout << "Generated todo_list-dark.html" << std::endl;
    }
    {
        Page page("done. — Tasks (Light)");
        page.light_mode();
        page.add(create_todo_content());
        page.render_to_file("examples/todo_list/todo_list-light.html");
        std::cout << "Generated todo_list-light.html" << std::endl;
    }
    {
        Page page("done. — Tasks (Cream)");
        page.cream_mode();
        page.add(create_todo_content());
        page.render_to_file("examples/todo_list/todo_list-cream.html");
        std::cout << "Generated todo_list-cream.html" << std::endl;
    }

    std::cout << "\nOpen any of the HTML files in your browser:" << std::endl;
    std::cout << "  - todo_list-dark.html  (terminal style)" << std::endl;
    std::cout << "  - todo_list-light.html (clean, minimal)" << std::endl;
    std::cout << "  - todo_list-cream.html (warm, paper-like)" << std::endl;
    return 0;
}
