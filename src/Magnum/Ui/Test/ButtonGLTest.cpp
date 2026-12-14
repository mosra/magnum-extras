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

#include "Magnum/Ui/Button.h"
#include "Magnum/Ui/Icon.h"
#include "Magnum/Ui/Theme.h"
#include "Magnum/Ui/Test/ThemeGLTester.hpp"

namespace Magnum { namespace Ui { namespace Test { namespace {

struct ButtonGLTest: ThemeGLTester {
    explicit ButtonGLTest();

    void textIcon();
    void text();
    void icon();
};

using namespace Math::Literals;

const Theme ThemeData[]{
    {"dark", "dark-", false, Containers::pointer<DarkTheme>()},
    {"dark SubdividedQuads", "dark-", false, []{
        Containers::Pointer<DarkTheme> style{InPlaceInit};
        style->setBaseLayerFlags(BaseLayerSharedFlag::SubdividedQuads, {});
        return style;
    }()},
    /* No EssentialAnimations as those aren't affecting Button in any way */
    {"dark, Animations", "dark-", true, Containers::pointer<DarkTheme>(DarkTheme::Feature::Animations)},
};

const struct {
    const char* name;
    NodeHandle(*create)(UserInterface&, Int, Flags, Int);
} TextIconData[]{
    {"stateless",
        [](UserInterface& ui, Int style, Flags, Int counter) {
            /** @todo differently wide icons to test alignment */
            return button(Anchor{ui, {}, {96, 36}}, counter % 2 ? Icon::No : Icon::Yes, counter % 2 ? "Bye" : "Hello!", nullptr, ButtonStyle(style)).node();
        }},
    {nullptr,
        [](UserInterface& ui, Int style, Flags, Int counter) {
            return Button{NonOwned, Anchor{ui, {}, {96, 36}}, counter % 2 ? Icon::No : Icon::Yes, counter % 2 ? "Bye" : "Hello!", ButtonStyle(style)}.node();
        }},
    {"setters",
        [](UserInterface& ui, Int style, Flags, Int counter) {
            Button button{NonOwned, Anchor{ui, {}, {96, 36}}, Icon::No, "Hey", ButtonStyle(style)};
            button.setIcon(counter % 2 ? Icon::No : Icon::Yes);
            button.setText(counter % 2 ? "Bye" : "Hello!");
            return button.node();
        }},
    {"setters on empty",
        [](UserInterface& ui, Int style, Flags, Int counter) {
            Button button{NonOwned, Anchor{ui, {}, {96, 36}}, Icon::None, "", ButtonStyle(style)};
            button.setIcon(counter % 2 ? Icon::No : Icon::Yes);
            button.setText(counter % 2 ? "Bye" : "Hello!");
            return button.node();
        }},
    {"setters on empty, different order",
        [](UserInterface& ui, Int style, Flags, Int counter) {
            Button button{NonOwned, Anchor{ui, {}, {96, 36}}, Icon::None, "", ButtonStyle(style)};
            button.setText(counter % 2 ? "Bye" : "Hello!");
            button.setIcon(counter % 2 ? Icon::No : Icon::Yes);
            return button.node();
        }},
    {"setStyle()",
        [](UserInterface& ui, Int style, Flags, Int counter) {
            Button button{NonOwned, Anchor{ui, {}, {96, 36}}, counter % 2 ? Icon::No : Icon::Yes, counter % 2 ? "Bye" : "Hello!", ButtonStyle(style == 0 ? 1 : 0)};
            button.setStyle(ButtonStyle(style));
            return button.node();
        }},
    {"setStyle(), time overload",
        [](UserInterface& ui, Int style, Flags, Int counter) {
            Button button{NonOwned, Anchor{ui, {}, {96, 36}}, counter % 2 ? Icon::No : Icon::Yes, counter % 2 ? "Bye" : "Hello!", ButtonStyle(style == 0 ? 1 : 0)};
            /** @todo may need an explicit advanceAnimations() once the style
                actually has transition animations */
            button.setStyle(ButtonStyle(style), 123456_nsec);
            return button.node();
        }},
    {"setStyle() on empty, setters",
        [](UserInterface& ui, Int style, Flags, Int counter) {
            Button button{NonOwned, Anchor{ui, {}, {96, 36}}, Icon::None, "", ButtonStyle(style == 0 ? 1 : 0)};
            button.setStyle(ButtonStyle(style));
            button.setIcon(counter % 2 ? Icon::No : Icon::Yes);
            button.setText(counter % 2 ? "Bye" : "Hello!");
            return button.node();
        }},
};

const struct {
    const char* name;
    NodeHandle(*create)(UserInterface&, Int, Flags, Int);
} TextData[]{
    {"stateless",
        [](UserInterface& ui, Int style, Flags, Int counter) {
            return button(Anchor{ui, {}, {64, 36}}, counter % 2 ? "Bye" : "Hello!", nullptr, ButtonStyle(style)).node();
        }},
    {nullptr,
        [](UserInterface& ui, Int style, Flags, Int counter) {
            return Button{NonOwned, Anchor{ui, {}, {64, 36}}, counter % 2 ? "Bye" : "Hello!", ButtonStyle(style)}.node();
        }},
    {"setters",
        [](UserInterface& ui, Int style, Flags, Int counter) {
            Button button{NonOwned, Anchor{ui, {}, {64, 36}}, "Hey", ButtonStyle(style)};
            button.setText(counter % 2 ? "Bye" : "Hello!");
            return button.node();
        }},
    {"setters on empty",
        [](UserInterface& ui, Int style, Flags, Int counter) {
            Button button{NonOwned, Anchor{ui, {}, {64, 36}}, "", ButtonStyle(style)};
            button.setText(counter % 2 ? "Bye" : "Hello!");
            return button.node();
        }},
    {"setter removing an icon",
        [](UserInterface& ui, Int style, Flags, Int counter) {
            Button button{NonOwned, Anchor{ui, {}, {64, 36}}, Icon::Yes, counter % 2 ? "Bye" : "Hello!", ButtonStyle(style)};
            button.setIcon(Icon::None);
            return button.node();
        }},
    {"setStyle()",
        [](UserInterface& ui, Int style, Flags, Int counter) {
            Button button{NonOwned, Anchor{ui, {}, {64, 36}}, counter % 2 ? "Bye" : "Hello!", ButtonStyle(style == 0 ? 1 : 0)};
            button.setStyle(ButtonStyle(style));
            return button.node();
        }},
    {"setStyle(), time overload",
        [](UserInterface& ui, Int style, Flags, Int counter) {
            Button button{NonOwned, Anchor{ui, {}, {64, 36}}, counter % 2 ? "Bye" : "Hello!", ButtonStyle(style == 0 ? 1 : 0)};
            /** @todo may need an explicit advanceAnimations() once the style
                actually has transition animations */
            button.setStyle(ButtonStyle(style), 123456_nsec);
            return button.node();
        }},
    {"setStyle() on empty, setters",
        [](UserInterface& ui, Int style, Flags, Int counter) {
            Button button{NonOwned, Anchor{ui, {}, {64, 36}}, "", ButtonStyle(style == 0 ? 1 : 0)};
            button.setStyle(ButtonStyle(style));
            button.setText(counter % 2 ? "Bye" : "Hello!");
            return button.node();
        }},
};

const struct {
    const char* name;
    NodeHandle(*create)(UserInterface&, Int, Flags, Int);
} IconData[]{
    {"stateless",
        [](UserInterface& ui, Int style, Flags, Int counter) {
            /** @todo differently wide icons to test alignment */
            return button(Anchor{ui, {}, {48, 36}}, counter % 2 ? Icon::Yes : Icon::No, nullptr, ButtonStyle(style)).node();
        }},
    {nullptr,
        [](UserInterface& ui, Int style, Flags, Int counter) {
            return Button{NonOwned, Anchor{ui, {}, {48, 36}}, counter % 2 ? Icon::Yes : Icon::No, ButtonStyle(style)}.node();
        }},
    {"setters",
        [](UserInterface& ui, Int style, Flags, Int counter) {
            Button button{NonOwned, Anchor{ui, {}, {48, 36}}, Icon::Yes, ButtonStyle(style)};
            button.setIcon(counter % 2 ? Icon::Yes : Icon::No);
            return button.node();
        }},
    {"setters on empty",
        [](UserInterface& ui, Int style, Flags, Int counter) {
            Button button{NonOwned, Anchor{ui, {}, {48, 36}}, Icon::None, ButtonStyle(style)};
            button.setIcon(counter % 2 ? Icon::Yes : Icon::No);
            return button.node();
        }},
    {"setter removing a text",
        [](UserInterface& ui, Int style, Flags, Int counter) {
            Button button{NonOwned, Anchor{ui, {}, {48, 36}}, counter % 2 ? Icon::Yes : Icon::No, "Hello", ButtonStyle(style)};
            button.setText("");
            return button.node();
        }},
    {"setStyle()",
        [](UserInterface& ui, Int style, Flags, Int counter) {
            Button button{NonOwned, Anchor{ui, {}, {48, 36}}, counter % 2 ? Icon::Yes : Icon::No, ButtonStyle(style == 0 ? 1 : 0)};
            button.setStyle(ButtonStyle(style));
            return button.node();
        }},
    {"setStyle(), time overload",
        [](UserInterface& ui, Int style, Flags, Int counter) {
            Button button{NonOwned, Anchor{ui, {}, {48, 36}}, counter % 2 ? Icon::Yes : Icon::No, ButtonStyle(style == 0 ? 1 : 0)};
            /** @todo may need an explicit advanceAnimations() once the style
                actually has transition animations */
            button.setStyle(ButtonStyle(style), 123456_nsec);
            return button.node();
        }},
    {"setStyle() on empty, setters",
        [](UserInterface& ui, Int style, Flags, Int counter) {
            Button button{NonOwned, Anchor{ui, {}, {48, 36}}, Icon::None, ButtonStyle(style == 0 ? 1 : 0)};
            button.setStyle(ButtonStyle(style));
            button.setIcon(counter % 2 ? Icon::Yes : Icon::No);
            return button.node();
        }},
};

ButtonGLTest::ButtonGLTest(): ThemeGLTester{ThemeData} {
    addInstancedTests({&ButtonGLTest::textIcon},
        Containers::arraySize(TextIconData)*themeCount());

    addInstancedTests({&ButtonGLTest::text},
        Containers::arraySize(TextData)*themeCount());

    addInstancedTests({&ButtonGLTest::icon},
        Containers::arraySize(IconData)*themeCount());
}

void ButtonGLTest::textIcon() {
    auto&& data = TextIconData[testCaseInstanceId()/themeCount()];
    auto&& themeData = ThemeData[testCaseInstanceId()%themeCount()];
    if(!data.name)
        setTestCaseDescription(themeData.name);
    else
        setTestCaseDescription(Utility::format("{}, {}", data.name, themeData.name));

    CORRADE_VERIFY(true); /* Capture correct function name */

    ThemeGLTester::render(data.create, themeData, "button-text-icon.png",
        Flag::HoveredPressed|Flag::Disabled|Flag::XfailLlvmpipe20,
        /* Button fade out animations are all 0.5 sec */
        8, 0.5_sec, 2.5f, 0.0399f);
}

void ButtonGLTest::text() {
    auto&& data = TextData[testCaseInstanceId()/themeCount()];
    auto&& themeData = ThemeData[testCaseInstanceId()%themeCount()];
    if(!data.name)
        setTestCaseDescription(themeData.name);
    else
        setTestCaseDescription(Utility::format("{}, {}", data.name, themeData.name));

    CORRADE_VERIFY(true); /* Capture correct function name */

    ThemeGLTester::render(data.create, themeData, "button-text.png",
        Flag::HoveredPressed|Flag::Disabled|Flag::XfailLlvmpipe20,
        /* Button fade out animations are all 0.5 sec */
        8, 0.5_sec, 2.5f, 0.0386f);
}

void ButtonGLTest::icon() {
    auto&& data = IconData[testCaseInstanceId()/themeCount()];
    auto&& themeData = ThemeData[testCaseInstanceId()%themeCount()];
    if(!data.name)
        setTestCaseDescription(themeData.name);
    else
        setTestCaseDescription(Utility::format("{}, {}", data.name, themeData.name));

    CORRADE_VERIFY(true); /* Capture correct function name */

    ThemeGLTester::render(data.create, themeData, "button-icon.png",
        Flag::HoveredPressed|Flag::Disabled|Flag::XfailLlvmpipe20,
        /* Button fade out animations are all 0.5 sec */
        8, 0.5_sec, 1.25f, 0.0278f);
}

}}}}

CORRADE_TEST_MAIN(Magnum::Ui::Test::ButtonGLTest)
