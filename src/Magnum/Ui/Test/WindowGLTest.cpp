/*
    This file is part of Magnum.

    Copyright © 2010, 2011, 2012, 2013, 2014, 2015, 2016, 2017, 2018, 2019,
                2020, 2021, 2022, 2023, 2024, 2025, 2026
              Vladimír Vondruš <mosra@centrum.cz>

    Permission is hereby granted, free of charge, to any person obtaining a
    copy of this software and associated documentation files (the "Software"),
    to deal in the Software without restriction, including without limitation
    the rights to use, copy, modify, merge, publish, distribute, sublicense,
    and/or sell copies of the Software, and to permit persons to whom the
    Software is furnished to do so, subject to the following conditions:

    The above copyright notice and this permission notice shall be included
    in all copies or substantial portions of the Software.

    THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
    IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
    FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL
    THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
    LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
    FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
    DEALINGS IN THE SOFTWARE.
*/

#include <Corrade/Utility/Format.h>

#include "Magnum/Ui/Icon.h"
#include "Magnum/Ui/Theme.h"
#include "Magnum/Ui/Window.h"
#include "Magnum/Ui/Test/ThemeGLTester.hpp"

namespace Magnum { namespace Ui { namespace Test { namespace {

struct WindowGLTest: ThemeGLTester {
    explicit WindowGLTest();

    void test();
    void testIcon();
};

using namespace Math::Literals;

const Theme ThemeData[]{
    {"dark", "dark-", false, Containers::pointer<DarkTheme>()},
    {"dark SubdividedQuads", "dark-", false, []{
        Containers::Pointer<DarkTheme> style{InPlaceInit};
        style->setBaseLayerFlags(BaseLayerSharedFlag::SubdividedQuads, {});
        return style;
    }()},
    /** @todo BackgroundBlur, once ThemeGLTester can do that without creating a
        billion framebuffer instances */
    /* No animations as Window right now doesn't animate anything */
};

/* Style is:
    0 no button, hover/press title
        verifying title alignment with no buttons and expanded
        draggable title hover/press style
    1 collapse and close button, collapsed, hover/press title
        verifying title alignment with no buttons and collapsed
        draggable title hover/press style
    2 collapse and close button, collapse disabled, hover/press close
        verifying contrast of the hovered/pressed close button style
        and disabled collapse over draggable title
    3 close button, hover/press close
        verifying title alignment with no collapse button
    4 same as 2, just w/o WindowFlag::Draggable
    5 same as 3, just w/o WindowFlag::Draggable
    6 collapse and close button, close disabled, hover/press collapse
        verifying contrast of the hovered/pressed collapse button style
        and disabled close over draggable title
    7 collapse button, collapsed, hover/press collapse
        verifying title alignment with no close button and the flipped
        collapse button
    8 same as 6, just w/o WindowFlag::Draggable
    9 same as 7, just w/o WindowFlag::Draggable */
template<class F> auto create(F) -> NodeHandle(*)(UserInterface&, Int, Flags, Int) {
  return [](UserInterface& ui, Int style, Flags, Int counter) {
    WindowFlags flags;
    if(style == 0 || style == 1 || style == 2 || style == 3 || style == 6 || style == 7)
        flags |= WindowFlag::Draggable;
    if(style == 1 || style == 2 || style == 4 || style == 6 || style == 7 || style == 8 || style == 9)
        flags |= WindowFlag::Collapsible;
    if(style == 1 || style == 2 || style == 3 || style == 4 || style == 5 || style == 6 || style == 8)
        flags |= WindowFlag::Closeable;

    /* Create the instance. Same empty lambda pattern as in DataLayer. */
    static_assert(std::is_empty<F>::value,
        "expected F to be a non-capturing lambda");
    struct {} empty;
    Window window = reinterpret_cast<F&>(empty)(ui, counter, flags);

    if(style == 6 || style == 8)
        window.setCloseDisabled(true);
    if(style == 2 || style == 4)
        window.setCollapseDisabled(true);
    if(style == 1 || style == 7 || style == 9)
        window.setCollapsed(true);

    NodeHandle out;
    if(style == 0 || style == 1)
        out = ui.node(window.titleBackgroundData());
    else if(style == 2 || style == 3 || style == 4 || style == 5)
        out = window.closeButtonNode();
    else if(style == 6 || style == 7 || style == 8 || style == 9)
        out = ui.node(window.collapseButtonIconData());
    else CORRADE_INTERNAL_ASSERT_UNREACHABLE();
    return out;
  };
}

const struct {
    const char* name;
    NodeHandle(*create)(UserInterface&, Int, Flags, Int);
} TestData[]{
    {nullptr, create([](UserInterface& ui, Int counter, WindowFlags flags) {
        return Window{NonOwned, Anchor{ui, {}, {130.0f, 80.0f}}, counter % 2 ? "Win" : "Lose?!", flags};
    })},
    {"setters", create([](UserInterface& ui, Int counter, WindowFlags flags) {
        Window window{NonOwned, Anchor{ui, {}, {130.0f, 80.0f}}, "Window", flags};
        window.setLabel(counter % 2 ? "Win" : "Lose?!");
        /* If the window is collapsible, toggle to verify it looks the same as
           before */
        if(flags >= WindowFlag::Collapsible)
            window
                .setCollapsed(true)
                .setCollapsed(false);
        return window;
    })},
    {"setters on empty", create([](UserInterface& ui, Int counter, WindowFlags flags) {
        Window window{NonOwned, Anchor{ui, {}, {130.0f, 80.0f}}, {}, flags};
        window.setLabel(counter % 2 ? "Win" : "Lose?!");
        return window;
    })},
    {"setter removing an icon", create([](UserInterface& ui, Int counter, WindowFlags flags) {
        Window window{NonOwned, Anchor{ui, {}, {130.0f, 80.0f}}, Icon::Yes, counter % 2 ? "Win" : "Lose?!", flags};
        window.setIcon(Icon::None);
        return window;
    })},
};

const struct {
    const char* name;
    NodeHandle(*create)(UserInterface&, Int, Flags, Int);
} TestIconData[]{
    {nullptr, create([](UserInterface& ui, Int counter, WindowFlags flags) {
        return Window{NonOwned, Anchor{ui, {}, {150.0f, 80.0f}},
            counter % 2 ? Icon::Yes : Icon::No,
            counter % 2 ? "Win" : "Lose?!", flags};
    })},
    {"setters", create([](UserInterface& ui, Int counter, WindowFlags flags) {
        Window window{NonOwned, Anchor{ui, {}, {150.0f, 80.0f}}, Icon::RadioButton, "Window", flags};
        window.setIcon(counter % 2 ? Icon::Yes : Icon::No);
        window.setLabel(counter % 2 ? "Win" : "Lose?!");
        /* If the window is collapsible, toggle to verify it looks the same as
           before */
        if(flags >= WindowFlag::Collapsible)
            window
                .setCollapsed(true)
                .setCollapsed(false);
        return window;
    })},
    {"setters on empty", create([](UserInterface& ui, Int counter, WindowFlags flags) {
        Window window{NonOwned, Anchor{ui, {}, {150.0f, 80.0f}}, {}, flags};
        window.setIcon(counter % 2 ? Icon::Yes : Icon::No);
        window.setLabel(counter % 2 ? "Win" : "Lose?!");
        return window;
    })},
};

WindowGLTest::WindowGLTest(): ThemeGLTester{ThemeData} {
    addInstancedTests({&WindowGLTest::test},
        Containers::arraySize(TestData)*themeCount());

    addInstancedTests({&WindowGLTest::testIcon},
        Containers::arraySize(TestIconData)*themeCount());
}

void WindowGLTest::test() {
    auto&& data = TestData[testCaseInstanceId()/themeCount()];
    auto&& themeData = ThemeData[testCaseInstanceId()%themeCount()];
    if(!data.name)
        setTestCaseDescription(themeData.name);
    else
        setTestCaseDescription(Utility::format("{}, {}", data.name, themeData.name));

    CORRADE_VERIFY(true); /* Capture correct function name */

    ThemeGLTester::render(data.create, themeData, "window.png",
        Flag::HoveredPressed|Flag::Disabled|Flag::XfailLlvmpipe20,
        10, {}, 1.5f, 0.0049f);
}

void WindowGLTest::testIcon() {
    auto&& data = TestIconData[testCaseInstanceId()/themeCount()];
    auto&& themeData = ThemeData[testCaseInstanceId()%themeCount()];
    if(!data.name)
        setTestCaseDescription(themeData.name);
    else
        setTestCaseDescription(Utility::format("{}, {}", data.name, themeData.name));

    CORRADE_VERIFY(true); /* Capture correct function name */

    ThemeGLTester::render(data.create, themeData, "window-icon.png",
        Flag::HoveredPressed|Flag::Disabled|Flag::XfailLlvmpipe20,
        10, {}, 1.5f, 0.0049f);
}

}}}}

CORRADE_TEST_MAIN(Magnum::Ui::Test::WindowGLTest)
