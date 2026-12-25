#include "menu/pages/pages.hpp"
#include "menu/menu.hpp"

namespace veyron::pages {

static constexpr std::string_view save_warning = "Saved with your story. Back up your save.";

PageView money_view(const Menu&) noexcept
{
    return {"Money", 5};
}

Row money_row(const Menu& menu, int index) noexcept
{
    switch (index) {
    case 0: {
        Row row{.label = "Account", .icon = Icon::cash, .kind = RowKind::choice, .setting = Setting::account,
                .note = menu.account == money::Account::wallet ? "The wallet holds up to $1,000,000."
                                                               : "Use Left or Right to switch accounts."};
        format(row, "%s", money::info(menu.account).name.data());
        return row;
    }
    case 1: {
        Row row{.label = "Balance", .icon = Icon::blank, .kind = RowKind::info, .note = save_warning};
        if (menu.balance == money::unknown)
            format(row, "Not available");
        else
            format(row, "%s", money::format(menu.balance).data());
        return row;
    }
    case 2: {
        Row row{.label = "Amount", .icon = Icon::sliders, .kind = RowKind::choice, .setting = Setting::amount,
                .note = "How much to add or remove at once."};
        format(row, "%s", money::format(money::amounts[menu.amount]).data());
        return row;
    }
    case 3:
        return {.label = "Add money", .icon = Icon::plus, .tool = Tool::add_money, .note = save_warning};
    default:
        return {.label = "Remove money", .icon = Icon::minus, .tool = Tool::remove_money, .note = save_warning};
    }
}

}
