// SPDX-License-Identifier: GPL-2.0-only
#pragma once

namespace pad {
// This screen is local. Returning to HOME must work with no network, an
// unreachable saved PC, or a PC that is already running the game viewer.
class ViewerGuide {
    enum class Page { Closed, Address, Exit };
    Page page{Page::Closed};
public:
    bool active() const { return page!=Page::Closed; }
    void begin() { page=Page::Address; }
    void cancel() { page=Page::Closed; }
    void exitToHome() { if (page==Page::Address) page=Page::Exit; }
    bool ready() const { return page==Page::Exit; }
};
}
