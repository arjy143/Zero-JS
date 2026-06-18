#include "../../zero_js.hpp"
#include <iostream>

using namespace zero_js;

// One budget line: a label, "spent / limit" text and a progress bar that turns
// red once you go over.
Card budget_row(const std::string& name, int spent, int limit) {
    bool over = spent > limit;
    std::string amount = "$" + std::to_string(spent) + " / $" + std::to_string(limit);

    return Card().compact()
        .add(Row()
            .add(Text(name).classes("ew-flex-grow"))
            .add(Text(amount).classes(over ? "ew-text-error" : "ew-text-muted"))
        )
        .add(Spacer().sm())
        .add(Progress(spent, limit).color(over ? "var(--ew-error)" : ""));
}

App create_finance_content() {
    App app;

    app.navbar(
        Navbar()
            .brand("ledger")
            .add(NavItem("Overview").href("#").active())
            .add(NavItem("Transactions").href("#transactions"))
            .add(NavItem("Budgets").href("#budgets"))
            .add(NavItem("Reports").href("#reports"))
            .addAction(Button("+ Add transaction").classes("ew-button-sm"))
    );

    app.sidebar(
        Sidebar()
            .add(SidebarSection("Accounts")
                .add(SidebarItem("All accounts").active())
                .add(SidebarItem("Checking"))
                .add(SidebarItem("Savings"))
                .add(SidebarItem("Credit Card"))
            )
            .add(SidebarSection("Reports")
                .add(SidebarItem("Monthly summary"))
                .add(SidebarItem("By category"))
                .add(SidebarItem("Net worth trend"))
            )
            .add(SidebarSection("Manage")
                .add(SidebarItem("Categories"))
                .add(SidebarItem("Recurring"))
                .add(SidebarItem("Settings"))
            )
    );

    // Header
    app.add(
        Row()
            .add(Column().classes("ew-flex-grow")
                .add(Text("Overview").h1())
                .add(Text("June 2026 · all accounts").secondary())
            )
            .add(Row().gap("sm")
                .add(Button("Export CSV").secondary())
                .add(Button("This month").outline())
            )
    );

    app.add(Spacer());

    // Key metrics
    app.add(
        Grid().columns(4)
            .add(Card().compact().border("#4ec968")
                .add(Stat().label("Net Worth").value("$48,250").change("3.2%", true)))
            .add(Card().compact().border("#40a9ff")
                .add(Stat().label("Income (Jun)").value("$5,400").change("0%", true)))
            .add(Card().compact().border("#f0b400")
                .add(Stat().label("Expenses (Jun)").value("$3,180").change("8%", false)))
            .add(Card().compact().border("#a855f7")
                .add(Stat().label("Savings Rate").value("41%").change("5%", true)))
    );

    app.add(Spacer());

    // Charts: spending trend + category breakdown
    BarChart spending;
    spending.width(500).height(280);
    spending.title("Spending — last 6 months");
    spending.showLegend(false);
    spending.addSeries(ChartSeries("Spending ($)", {
        DataPoint(0, 2980, "Jan"),
        DataPoint(1, 3240, "Feb"),
        DataPoint(2, 2750, "Mar"),
        DataPoint(3, 3510, "Apr"),
        DataPoint(4, 3020, "May"),
        DataPoint(5, 3180, "Jun"),
    }, "#40a9ff"));

    PieChart categories;
    categories.width(440).height(280);
    categories.title("Where June went");
    categories.addSeries(ChartSeries("", {
        DataPoint(0, 920, "Housing", "#4ec968"),
        DataPoint(0, 540, "Groceries", "#40a9ff"),
        DataPoint(0, 480, "Transport", "#f0b400"),
        DataPoint(0, 360, "Dining", "#a855f7"),
        DataPoint(0, 880, "Other", "#f85149"),
    }));

    app.add(
        Grid().columns(2)
            .add(Card().title("Monthly Spending").add(spending))
            .add(Card().title("Category Breakdown").add(categories))
    );

    app.add(Spacer());

    // Budgets
    app.add(Text("Budgets").h2());
    app.add(Text("How this month tracks against your limits.").secondary());
    app.add(Spacer().sm());
    app.add(
        Grid().columns(2)
            .add(budget_row("Groceries", 540, 600))
            .add(budget_row("Dining out", 360, 300))
            .add(budget_row("Transport", 480, 500))
            .add(budget_row("Entertainment", 140, 200))
    );

    app.add(Spacer());

    // Recent transactions
    app.add(Text("Recent Transactions").h2());
    app.add(Spacer().sm());
    app.add(
        Card()
            .add(Table()
                .headers({"Date", "Description", "Category", "Amount"})
                .row({"Jun 17", "Whole Foods Market",
                      Badge("Groceries").render(),
                      "<span class=\"ew-text-error ew-right\">-$84.20</span>"})
                .row({"Jun 16", "Monthly salary",
                      Badge("Income").success().render(),
                      "<span class=\"ew-text-success ew-right\">+$5,400.00</span>"})
                .row({"Jun 15", "Shell petrol station",
                      Badge("Transport").render(),
                      "<span class=\"ew-text-error ew-right\">-$52.10</span>"})
                .row({"Jun 14", "Dinner — Trattoria",
                      Badge("Dining").warning().render(),
                      "<span class=\"ew-text-error ew-right\">-$63.50</span>"})
                .row({"Jun 13", "Transfer to savings",
                      Badge("Savings").render(),
                      "<span class=\"ew-text-muted ew-right\">-$800.00</span>"})
                .row({"Jun 12", "Spotify subscription",
                      Badge("Entertainment").render(),
                      "<span class=\"ew-text-error ew-right\">-$10.99</span>"})
            )
            .add(Spacer())
            .add(Row()
                .add(Text("Showing 6 of 142 transactions").muted().classes("ew-flex-grow"))
                .add(Button("Load more").ghost()
                        .get("/transactions?page=2")
                        .target("closest .ew-card")
                        .swap("beforeend"))
            )
    );

    app.add(Spacer().xl());
    app.add(Divider());
    app.add(
        Row()
            .add(Text("ledger — personal finance, built with ZeroJS.").muted().classes("ew-flex-grow"))
            .add(Text("Updated 2 min ago").muted())
    );

    return app;
}

int main() {
    {
        Page page("ledger — Overview (Light)");
        page.light_mode();
        page.add(create_finance_content());
        page.render_to_file("examples/finance_tracker/finance_tracker-light.html");
        std::cout << "Generated finance_tracker-light.html" << std::endl;
    }
    {
        Page page("ledger — Overview (Dark)");
        page.dark_mode();
        page.add(create_finance_content());
        page.render_to_file("examples/finance_tracker/finance_tracker-dark.html");
        std::cout << "Generated finance_tracker-dark.html" << std::endl;
    }
    {
        Page page("ledger — Overview (Cream)");
        page.cream_mode();
        page.add(create_finance_content());
        page.render_to_file("examples/finance_tracker/finance_tracker-cream.html");
        std::cout << "Generated finance_tracker-cream.html" << std::endl;
    }

    std::cout << "\nOpen any of the HTML files in your browser:" << std::endl;
    std::cout << "  - finance_tracker-light.html (clean, minimal)" << std::endl;
    std::cout << "  - finance_tracker-dark.html  (terminal style)" << std::endl;
    std::cout << "  - finance_tracker-cream.html (warm, paper-like)" << std::endl;
    return 0;
}
