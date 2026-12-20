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

#include <Corrade/Containers/Optional.h>
#include <Corrade/Containers/String.h>
#include <Corrade/Containers/StringIterable.h>
#include <Corrade/TestSuite/Compare/SortedContainer.h>
#include <Corrade/TestSuite/Compare/String.h>

#include "Magnum/Ui/Event.h"
#include "Magnum/Ui/EventLayer.h"
#include "Magnum/Ui/Icon.h"
#include "Magnum/Ui/NodeFlags.h"
#include "Magnum/Ui/TextProperties.h"
#include "Magnum/Ui/Window.h"
#include "Magnum/Ui/Test/WidgetTester.hpp"

namespace Magnum { namespace Ui { namespace Test { namespace {

struct WindowTest: WidgetTester {
    WindowTest();

    void debugFlag();
    void debugFlags();

    void construct();
    void constructNonOwned();
    void constructTextProperties();
    void constructTextPropertiesNonOwned();
    void constructIcon();
    void constructIconNonOwned();
    void constructIconTextProperties();
    void constructIconTextPropertiesNonOwned();
    void constructNoCreate();
    void constructInvalid();

    void setIcon();
    void setIconToNone();

    void setLabel();
    void setLabelTextProperties();

    void raise();
    /* These two test {set,is}CloseDisabled(), close(), and onClose() */
    void close();
    void closeInvalid();
    /* These two test {set,is}CollapseDisabled() and {set,is}Collapsed() */
    void collapse();
    void collapseInvalid();

    void dragByEvent();
    /* Tests also the onClose() and onCloseScoped() callback */
    void closeByEvent();
    void collapseByEvent();
    void destructOnCloseByEvent();
};

using Implementation::BaseStyle;

const struct {
    const char* name;
    WindowFlags flags;
} ConstructData[]{
    {"", {}},
    {"draggable", WindowFlag::Draggable},
    {"closeable", WindowFlag::Closeable},
    {"collapsible", WindowFlag::Collapsible},
    {"draggable, closeable, collapsible",
        WindowFlag::Draggable|WindowFlag::Closeable|WindowFlag::Collapsible},
};

const struct {
    const char* name;
    Icon icon;
} SetIconData[]{
    {"", Icon::Yes},
    {"no icon before", Icon::None},
};

const struct {
    const char* name;
    NodeFlags nodeFlags;
} RaiseData[]{
    {"", {}},
    {"window hidden", NodeFlag::Hidden}
};

const struct {
    const char* name;
    NodeFlags nodeFlags;
    bool onClose;
} CloseData[]{
    {"", {}, false},
    {"window hidden", NodeFlag::Hidden, false},
    {"with onClose callback", {}, true}
};

const struct {
    const char* name;
    NodeFlags nodeFlags;
    WindowFlags flags;
} CollapseData[]{
    {"", {}, {}},
    {"window hidden", NodeFlag::Hidden, {}},
    {"draggable", {}, WindowFlag::Draggable}
};

const struct {
    const char* name;
    WindowFlags flags;
    bool expected;
} DragByEventData[]{
    {"", WindowFlag::Draggable, true},
    {"not draggable", {}, false}
};

const struct {
    const char* name;
    bool onClose;
} CloseByEventData[]{
    {"", false},
    {"with onClose callback", true}
};

const struct {
    const char* name;
    WindowFlags flags;
} CollapseByEventData[]{
    {"", {}},
    {"draggable", WindowFlag::Draggable}
};

WindowTest::WindowTest() {
    addTests({&WindowTest::debugFlag,
              &WindowTest::debugFlags});

    addInstancedTests<WindowTest>({&WindowTest::construct},
        Containers::arraySize(ConstructData),
        &WidgetTester::setupRoot,
        &WidgetTester::teardownRoot);

    addTests<WindowTest>({&WindowTest::constructNonOwned},
        &WidgetTester::setupRoot,
        &WidgetTester::teardownRoot);

    addTests<WindowTest>({&WindowTest::constructTextProperties,
                          &WindowTest::constructTextPropertiesNonOwned},
        &WidgetTester::setupRoot,
        &WidgetTester::teardownRoot);

    addInstancedTests<WindowTest>({&WindowTest::constructIcon},
        Containers::arraySize(ConstructData),
        &WidgetTester::setupRoot,
        &WidgetTester::teardownRoot);

    addTests<WindowTest>({&WindowTest::constructIconNonOwned},
        &WidgetTester::setupRoot,
        &WidgetTester::teardownRoot);

    addTests<WindowTest>({&WindowTest::constructIconTextProperties,
                          &WindowTest::constructIconTextPropertiesNonOwned},
        &WidgetTester::setupRoot,
        &WidgetTester::teardownRoot);

    addTests<WindowTest>({&WindowTest::constructNoCreate},
       &WidgetTester::setupNoCreate,
       &WidgetTester::teardownNoCreate);

    addTests<WindowTest>({&WindowTest::constructInvalid},
        &WidgetTester::setup,
        &WidgetTester::teardown);

    addInstancedTests<WindowTest>({&WindowTest::setIcon,
                                   &WindowTest::setIconToNone},
        Containers::arraySize(SetIconData),
        &WidgetTester::setupRoot,
        &WidgetTester::teardownRoot);

    addTests<WindowTest>({&WindowTest::setLabel,
                          &WindowTest::setLabelTextProperties},
        &WidgetTester::setupRoot,
        &WidgetTester::teardownRoot);

    addInstancedTests<WindowTest>({&WindowTest::raise},
        Containers::arraySize(RaiseData),
        &WidgetTester::setupRoot,
        &WidgetTester::teardownRoot);

    addInstancedTests<WindowTest>({&WindowTest::close},
        Containers::arraySize(CloseData),
        &WidgetTester::setupRoot,
        &WidgetTester::teardownRoot);

    addTests<WindowTest>({&WindowTest::closeInvalid},
        &WidgetTester::setupRoot,
        &WidgetTester::teardownRoot);

    addInstancedTests<WindowTest>({&WindowTest::collapse},
        Containers::arraySize(CollapseData),
        &WidgetTester::setupRoot,
        &WidgetTester::teardownRoot);

    addTests<WindowTest>({&WindowTest::collapseInvalid},
        &WidgetTester::setupRoot,
        &WidgetTester::teardownRoot);

    addInstancedTests<WindowTest>({&WindowTest::dragByEvent},
        Containers::arraySize(DragByEventData),
        &WidgetTester::setupRoot,
        &WidgetTester::teardownRoot);

    addInstancedTests<WindowTest>({&WindowTest::closeByEvent},
        Containers::arraySize(CloseByEventData),
        &WidgetTester::setupRoot,
        &WidgetTester::teardownRoot);

    addInstancedTests<WindowTest>({&WindowTest::collapseByEvent},
        Containers::arraySize(CollapseByEventData),
        &WidgetTester::setupRoot,
        &WidgetTester::teardownRoot);

    addRepeatedTests<WindowTest>({&WindowTest::destructOnCloseByEvent}, 10,
        &WidgetTester::setupRoot,
        &WidgetTester::teardownRoot);
}

void WindowTest::debugFlag() {
    Containers::String out;
    Debug{&out} << WindowFlag::Collapsible << WindowFlag(0xef);
    CORRADE_COMPARE(out, "Ui::WindowFlag::Collapsible Ui::WindowFlag(0xef)\n");
}

void WindowTest::debugFlags() {
    Containers::String out;
    Debug{&out} << (WindowFlag::Closeable|WindowFlag::Collapsible|WindowFlag(0x80)) << WindowFlags{};
    CORRADE_COMPARE(out, "Ui::WindowFlag::Closeable|Ui::WindowFlag::Collapsible|Ui::WindowFlag(0x80) Ui::WindowFlags{}\n");
}

void WindowTest::construct() {
    auto&& data = ConstructData[testCaseInstanceId()];
    setTestCaseDescription(data.name);

    Window window1{Anchor{ui, {}, {32, 16}}, "Hello", data.flags};
    Window window2{Anchor{ui, {}, {32, 16}}, Icon::None, "Hello", data.flags};
    CORRADE_COMPARE(ui.nodeParent(window1), NodeHandle::Null);
    CORRADE_COMPARE(ui.nodeParent(window2), NodeHandle::Null);
    CORRADE_COMPARE(ui.nodeSize(window1), (Vector2{32, 16}));
    CORRADE_COMPARE(ui.nodeSize(window2), (Vector2{32, 16}));
    CORRADE_VERIFY(window1.isOwned());
    CORRADE_VERIFY(window2.isOwned());

    CORRADE_COMPARE(window1.flags(), data.flags);
    CORRADE_COMPARE(window2.flags(), data.flags);
    CORRADE_COMPARE(&window1.contents().ui(), &ui);
    CORRADE_COMPARE(&window2.contents().ui(), &ui);
    CORRADE_COMPARE(window1.contents().node(), window1.contentsNode());
    CORRADE_COMPARE(window2.contents().node(), window2.contentsNode());
    CORRADE_COMPARE(window1.icon(), Icon::None);
    CORRADE_COMPARE(window2.icon(), Icon::None);
    if(data.flags >= WindowFlag::Closeable) {
        CORRADE_VERIFY(!window1.isCloseDisabled());
        CORRADE_VERIFY(!window2.isCloseDisabled());
        CORRADE_VERIFY(!window1.isClosed());
        CORRADE_VERIFY(!window2.isClosed());
    }
    if(data.flags >= WindowFlag::Collapsible) {
        CORRADE_VERIFY(!window1.isCollapseDisabled());
        CORRADE_VERIFY(!window2.isCollapseDisabled());
        CORRADE_VERIFY(!window1.isCollapsed());
        CORRADE_VERIFY(!window2.isCollapsed());
    }

    if(data.flags >= WindowFlag::Closeable) {
        CORRADE_VERIFY(ui.isHandleValid(window1.closeButtonNode()));
        CORRADE_VERIFY(ui.isHandleValid(window2.closeButtonNode()));
    } else {
        CORRADE_COMPARE(window1.closeButtonNode(), NodeHandle::Null);
        CORRADE_COMPARE(window2.closeButtonNode(), NodeHandle::Null);
    }
    CORRADE_VERIFY(ui.isHandleValid(window1.contentsNode()));
    CORRADE_VERIFY(ui.isHandleValid(window2.contentsNode()));
    CORRADE_VERIFY(ui.isHandleValid(window1.titleBackgroundData()));
    CORRADE_VERIFY(ui.isHandleValid(window2.titleBackgroundData()));
    CORRADE_COMPARE(window1.iconData(), DataHandle::Null);
    CORRADE_COMPARE(window2.iconData(), DataHandle::Null);
    if(data.flags >= WindowFlag::Collapsible) {
        CORRADE_VERIFY(ui.isHandleValid(window1.collapseButtonIconData()));
        CORRADE_VERIFY(ui.isHandleValid(window2.collapseButtonIconData()));
    } else {
        CORRADE_COMPARE(window1.collapseButtonIconData(), DataHandle::Null);
        CORRADE_COMPARE(window2.collapseButtonIconData(), DataHandle::Null);
    }
    CORRADE_VERIFY(ui.isHandleValid(window1.labelData()));
    CORRADE_VERIFY(ui.isHandleValid(window2.labelData()));
    CORRADE_COMPARE(ui.textLayer().glyphCount(window1.labelData()), 5);
    CORRADE_COMPARE(ui.textLayer().glyphCount(window2.labelData()), 5);

    /* Can only verify that the other data & layouts were created, they're not
       saved */
    /* One for title, one for contents */
    CORRADE_COMPARE(ui.backgroundLayer().usedCount(), 2*2);
    /* One for each button */
    CORRADE_COMPARE(ui.baseLayer().usedCount(), 2*(
        !!(data.flags >= WindowFlag::Closeable) +
        !!(data.flags >= WindowFlag::Collapsible)));
    /* One for title, and each button icon */
    CORRADE_COMPARE(ui.textLayer().usedCount(), 2*(1 +
        !!(data.flags >= WindowFlag::Closeable) +
        !!(data.flags >= WindowFlag::Collapsible)));
    /* One for title, contents, label each, and each button */
    CORRADE_COMPARE(ui.layoutLayer().usedCount(), 2*(3 +
        !!(data.flags >= WindowFlag::Closeable) +
        !!(data.flags >= WindowFlag::Collapsible)));
    /* One for the close button, as it needs the internal event handler to be
       processed early */
    CORRADE_COMPARE(ui.earlyEventLayer().usedCount(), 2*(
        !!(data.flags >= WindowFlag::Closeable)));
    /* One for dragging, one for the collapse button */
    CORRADE_COMPARE(ui.eventLayer().usedCount(), 2*(
        !!(data.flags >= WindowFlag::Draggable) +
        !!(data.flags >= WindowFlag::Collapsible)));
    /* One for the window itself, title, contents, label each, one for each
       button */
    CORRADE_COMPARE(ui.snapLayouter().usedCount(), 2*(4 +
        !!(data.flags >= WindowFlag::Closeable) +
        !!(data.flags >= WindowFlag::Collapsible)));

    /* Verify also that we're not allocating anything by accident */
    /** @todo once MSVC 2017 support is dropped, construct all callbacks with
        NoAllocatedInit to catch these at compile time */
    {
        #ifdef CORRADE_MSVC2017_COMPATIBILITY
        /* Same case as in Corrade's Containers/Test/FunctionTest.cpp */
        CORRADE_EXPECT_FAIL_IF(data.flags >= WindowFlag::Closeable,
            "All lambdas are non-trivially-copyable on MSVC 2015 and 2017.");
        #endif
        CORRADE_COMPARE(ui.earlyEventLayer().usedAllocatedCount(), 0);
    } {
        #ifdef CORRADE_MSVC2017_COMPATIBILITY
        /* On 32-bit if only Collapsible is set, we have one allocated per
           window as expected */
        CORRADE_EXPECT_FAIL_IF((data.flags & (WindowFlag::Draggable|WindowFlag::Collapsible)) && (sizeof(void*) != 4 || !(data.flags >= WindowFlag::Collapsible)),
            "All lambdas are non-trivially-copyable on MSVC 2015 and 2017.");
        #endif
        #ifndef CORRADE_TARGET_32BIT
        CORRADE_COMPARE(ui.eventLayer().usedAllocatedCount(), 0);
        #else
        CORRADE_COMPARE(ui.eventLayer().usedAllocatedCount(), data.flags >= WindowFlag::Collapsible ? 2 : 0);
        #endif
    }
}

void WindowTest::constructNonOwned() {
    /* All the properties are verified in construct() above, check just that it
       propagates all arguments properly */

    Window window{NonOwned, Anchor{ui, {}, {32, 16}}, "Hello", WindowFlag::Draggable|WindowFlag::Closeable};
    CORRADE_COMPARE(ui.nodeParent(window), NodeHandle::Null);
    CORRADE_COMPARE(ui.nodeSize(window), (Vector2{32, 16}));
    CORRADE_VERIFY(!window.isOwned());

    CORRADE_COMPARE(window.flags(), WindowFlag::Draggable|WindowFlag::Closeable);
    CORRADE_COMPARE(window.icon(), Icon::None);
}

void WindowTest::constructTextProperties() {
    /* All other properties are verified in construct() above, check just that
       it propagates all arguments properly */

    Window window{Anchor{ui, {}, {32, 16}}, "Hello",
        TextProperties{}.setScript(Text::Script::Braille),
        WindowFlag::Closeable};
    CORRADE_COMPARE(ui.nodeParent(window), NodeHandle::Null);
    CORRADE_COMPARE(ui.nodeSize(window), (Vector2{32, 16}));
    CORRADE_VERIFY(window.isOwned());

    CORRADE_COMPARE(window.flags(), WindowFlag::Closeable);
    CORRADE_COMPARE(window.icon(), Icon::None);
    /* Multiplied by 6 because of the Braille script */
    CORRADE_COMPARE(ui.textLayer().glyphCount(window.labelData()), 5*6);
}

void WindowTest::constructTextPropertiesNonOwned() {
    /* All other properties are verified in construct() above, check just that
       it propagates all arguments properly */

    Window window{NonOwned, Anchor{ui, {}, {32, 16}}, "Hello",
        TextProperties{}.setScript(Text::Script::Braille),
        WindowFlag::Closeable};
    CORRADE_COMPARE(ui.nodeParent(window), NodeHandle::Null);
    CORRADE_COMPARE(ui.nodeSize(window), (Vector2{32, 16}));
    CORRADE_VERIFY(!window.isOwned());

    CORRADE_COMPARE(window.flags(), WindowFlag::Closeable);
    CORRADE_COMPARE(window.icon(), Icon::None);
    /* Multiplied by 6 because of the Braille script */
    CORRADE_COMPARE(ui.textLayer().glyphCount(window.labelData()), 5*6);
}

void WindowTest::constructIcon() {
    auto&& data = ConstructData[testCaseInstanceId()];
    setTestCaseDescription(data.name);

    Window window{Anchor{ui, {}, {32, 16}}, Icon::RadioButton, "Hello?!", data.flags};
    CORRADE_COMPARE(ui.nodeParent(window), NodeHandle::Null);
    CORRADE_COMPARE(ui.nodeSize(window), (Vector2{32, 16}));
    CORRADE_VERIFY(window.isOwned());

    CORRADE_COMPARE(window.flags(), data.flags);
    CORRADE_COMPARE(&window.contents().ui(), &ui);
    CORRADE_COMPARE(window.contents().node(), window.contentsNode());
    CORRADE_COMPARE(window.icon(), Icon::RadioButton);
    if(data.flags >= WindowFlag::Closeable) {
        CORRADE_VERIFY(!window.isCloseDisabled());
        CORRADE_VERIFY(!window.isClosed());
    }
    if(data.flags >= WindowFlag::Collapsible) {
        CORRADE_VERIFY(!window.isCollapseDisabled());
        CORRADE_VERIFY(!window.isCollapsed());
    }

    if(data.flags >= WindowFlag::Closeable)
        CORRADE_VERIFY(ui.isHandleValid(window.closeButtonNode()));
    else
        CORRADE_COMPARE(window.closeButtonNode(), NodeHandle::Null);
    CORRADE_VERIFY(ui.isHandleValid(window.contentsNode()));
    CORRADE_VERIFY(ui.isHandleValid(window.titleBackgroundData()));
    CORRADE_VERIFY(ui.isHandleValid(window.iconData()));
    if(data.flags >= WindowFlag::Collapsible)
        CORRADE_VERIFY(ui.isHandleValid(window.collapseButtonIconData()));
    else
        CORRADE_COMPARE(window.collapseButtonIconData(), DataHandle::Null);
    CORRADE_VERIFY(ui.isHandleValid(window.labelData()));
    CORRADE_COMPARE(ui.textLayer().glyphCount(window.labelData()), 7);

    /* Can only verify that the other data & layouts were created, they're not
       saved */
    /* One for title, one for contents */
    CORRADE_COMPARE(ui.backgroundLayer().usedCount(), 2);
    /* One for each button */
    CORRADE_COMPARE(ui.baseLayer().usedCount(),
        !!(data.flags >= WindowFlag::Closeable) +
        !!(data.flags >= WindowFlag::Collapsible));
    /* One for title, icon, and each button icon */
    CORRADE_COMPARE(ui.textLayer().usedCount(), 2 +
        !!(data.flags >= WindowFlag::Closeable) +
        !!(data.flags >= WindowFlag::Collapsible));
    /* One for title, contents, icon, label each, and each button */
    CORRADE_COMPARE(ui.layoutLayer().usedCount(), 4 +
        !!(data.flags >= WindowFlag::Closeable) +
        !!(data.flags >= WindowFlag::Collapsible));
    /* One for the close button, as it needs the internal event handler to be
       processed early */
    CORRADE_COMPARE(ui.earlyEventLayer().usedCount(),
        !!(data.flags >= WindowFlag::Closeable));
    /* One for dragging, one for the collapse button */
    CORRADE_COMPARE(ui.eventLayer().usedCount(),
        !!(data.flags >= WindowFlag::Draggable) +
        !!(data.flags >= WindowFlag::Collapsible));
    /* One for the window itself, title, icon, contents, label each, one for
       each button */
    CORRADE_COMPARE(ui.snapLayouter().usedCount(), 5 +
        !!(data.flags >= WindowFlag::Closeable) +
        !!(data.flags >= WindowFlag::Collapsible));

    /* Verify also that we're not allocating anything by accident */
    /** @todo once MSVC 2017 support is dropped, construct all callbacks with
        NoAllocatedInit to catch these at compile time */
    {
        #ifdef CORRADE_MSVC2017_COMPATIBILITY
        /* Same case as in Corrade's Containers/Test/FunctionTest.cpp */
        CORRADE_EXPECT_FAIL_IF(data.flags >= WindowFlag::Closeable,
            "All lambdas are non-trivially-copyable on MSVC 2015 and 2017.");
        #endif
        CORRADE_COMPARE(ui.earlyEventLayer().usedAllocatedCount(), 0);
    } {
        #ifdef CORRADE_MSVC2017_COMPATIBILITY
        /* On 32-bit if only Collapsible is set, we have one allocated per
           window as expected */
        CORRADE_EXPECT_FAIL_IF((data.flags & (WindowFlag::Draggable|WindowFlag::Collapsible)) && (sizeof(void*) != 4 || !(data.flags >= WindowFlag::Collapsible)),
            "All lambdas are non-trivially-copyable on MSVC 2015 and 2017.");
        #endif
        #ifndef CORRADE_TARGET_32BIT
        CORRADE_COMPARE(ui.eventLayer().usedAllocatedCount(), 0);
        #else
        CORRADE_COMPARE(ui.eventLayer().usedAllocatedCount(), data.flags >= WindowFlag::Collapsible ? 1 : 0);
        #endif
    }
}

void WindowTest::constructIconNonOwned() {
    /* All the properties are verified in constructIcon() above, check just
       that it propagates all arguments properly */

    Window window{NonOwned, Anchor{ui, {}, {32, 16}}, Icon::Down, "Hello?!", WindowFlag::Draggable};
    CORRADE_COMPARE(ui.nodeParent(window), NodeHandle::Null);
    CORRADE_COMPARE(ui.nodeSize(window), (Vector2{32, 16}));
    CORRADE_VERIFY(!window.isOwned());

    CORRADE_COMPARE(window.flags(), WindowFlag::Draggable);
    CORRADE_COMPARE(window.icon(), Icon::Down);
}

void WindowTest::constructIconTextProperties() {
    /* All other properties are verified in constructIcon() above, check just
       that it propagates all arguments properly */

    Window window{Anchor{ui, {}, {32, 16}}, Icon::Down, "Hello?!",
        TextProperties{}.setScript(Text::Script::Braille),
        WindowFlag::Draggable};
    CORRADE_COMPARE(ui.nodeParent(window), NodeHandle::Null);
    CORRADE_COMPARE(ui.nodeSize(window), (Vector2{32, 16}));
    CORRADE_VERIFY(window.isOwned());

    CORRADE_COMPARE(window.flags(), WindowFlag::Draggable);
    CORRADE_COMPARE(window.icon(), Icon::Down);

    /* Multiplied by 6 because of the Braille script */
    CORRADE_COMPARE(ui.textLayer().glyphCount(window.labelData()), 7*6);
}

void WindowTest::constructIconTextPropertiesNonOwned() {
    /* All the properties are verified in constructIconTextProperties() above,
       check just that it propagates all arguments properly */

    Window window{NonOwned, Anchor{ui, {}, {32, 16}}, Icon::Down, "Hello?!",
        TextProperties{}.setScript(Text::Script::Braille),
        WindowFlag::Draggable};
    CORRADE_COMPARE(ui.nodeParent(window), NodeHandle::Null);
    CORRADE_COMPARE(ui.nodeSize(window), (Vector2{32, 16}));
    CORRADE_VERIFY(!window.isOwned());

    CORRADE_COMPARE(window.flags(), WindowFlag::Draggable);
    CORRADE_COMPARE(window.icon(), Icon::Down);

    /* Multiplied by 6 because of the Braille script */
    CORRADE_COMPARE(ui.textLayer().glyphCount(window.labelData()), 7*6);
}

void WindowTest::constructNoCreate() {
    Window window{NoCreate};
    CORRADE_COMPARE(window.node(), NodeHandle::Null);
    CORRADE_COMPARE(window.icon(), Icon::None);
    CORRADE_COMPARE(window.closeButtonNode(), NodeHandle::Null);
    CORRADE_COMPARE(window.contentsNode(), NodeHandle::Null);
    CORRADE_COMPARE(window.titleBackgroundData(), DataHandle::Null);
    CORRADE_COMPARE(window.iconData(), DataHandle::Null);
    CORRADE_COMPARE(window.collapseButtonIconData(), DataHandle::Null);
    CORRADE_COMPARE(window.labelData(), DataHandle::Null);
}

void WindowTest::constructInvalid() {
    CORRADE_SKIP_IF_NO_ASSERT();

    Containers::String out;
    Error redirectError{&out};
    Window{Anchor{root, {}, {}}, ""};
    CORRADE_COMPARE(out, "Ui::Window: can only be a root widget\n");
}

void WindowTest::setIcon() {
    auto&& data = SetIconData[testCaseInstanceId()];
    setTestCaseDescription(data.name);

    Window window{Anchor{ui, {}, {32, 16}}, data.icon, "Hello?"};
    CORRADE_COMPARE(window.icon(), data.icon);
    if(data.icon != Icon::None) {
        CORRADE_COMPARE(ui.textLayer().glyphCount(window.iconData()), 1);
        /* Clear the icon data to be able to verify that it gets updated */
        ui.textLayer().setText(window.iconData(), "", {});
    } else {
        CORRADE_COMPARE(window.iconData(), DataHandle::Null);
    }
    UnsignedInt previousUsedNodeCount = ui.nodeUsedCount();

    window.setIcon(Icon::No);
    CORRADE_COMPARE(window.icon(), Icon::No);
    CORRADE_VERIFY(ui.isHandleValid(window.iconData()));
    CORRADE_COMPARE(ui.textLayer().glyphCount(window.iconData()), 1);
    /* An icon node (and associated data) should be added only if there's not
       one already */
    CORRADE_COMPARE(ui.nodeUsedCount(), previousUsedNodeCount + (data.icon == Icon::None ? 1 : 0));
}

void WindowTest::setIconToNone() {
    auto&& data = SetIconData[testCaseInstanceId()];
    setTestCaseDescription(data.name);

    Window window{Anchor{ui, {}, {32, 16}}, data.icon, "Hello?"};
    CORRADE_COMPARE(window.icon(), data.icon);
    if(data.icon != Icon::None) {
        CORRADE_COMPARE(ui.textLayer().glyphCount(window.iconData()), 1);
    } else {
        CORRADE_COMPARE(window.iconData(), DataHandle::Null);
    }
    UnsignedInt previousUsedNodeCount = ui.nodeUsedCount();

    window.setIcon(Icon::None);
    CORRADE_COMPARE(window.icon(), Icon::None);
    CORRADE_COMPARE(window.iconData(), DataHandle::Null);
    /* The original icon node, if any, should be removed (and with it
       eventually all data & layouts) */
    CORRADE_COMPARE(ui.nodeUsedCount(), previousUsedNodeCount - (data.icon == Icon::None ? 0 : 1));
}

void WindowTest::setLabel() {
    /* Unlike setIcon(), the label node & data is there always so no need to
       test any special cases */

    Window window{Anchor{ui, {}, {32, 16}}, "Hello?"};
    CORRADE_COMPARE(ui.textLayer().glyphCount(window.labelData()), 6);

    window.setLabel("Windows!!!");
    CORRADE_COMPARE(ui.textLayer().glyphCount(window.labelData()), 10);
}

void WindowTest::setLabelTextProperties() {
    Window window{Anchor{ui, {}, {32, 16}}, "Hello?"};
    CORRADE_COMPARE(ui.textLayer().glyphCount(window.labelData()), 6);

    window.setLabel("Windows!!!",
        TextProperties{}.setScript(Text::Script::Braille));
    /* Multiplied by 6 because of the Braille script */
    CORRADE_COMPARE(ui.textLayer().glyphCount(window.labelData()), 6*10);
}

void WindowTest::raise() {
    auto&& data = RaiseData[testCaseInstanceId()];
    setTestCaseDescription(data.name);

    /* Upon creation it's last in the draw order, thus on the top */
    Window window{Anchor{ui, {}, {}, data.nodeFlags}, ""};
    CORRADE_COMPARE(ui.nodeOrderLast(), window);

    /* Already at the top, no-op */
    window.raise();
    CORRADE_COMPARE(ui.nodeOrderLast(), window);

    /* Create another top-level node. Using the Widget base for convenient
       RAII. */
    Widget widget{Anchor{ui, {}, {}}};
    CORRADE_COMPARE(ui.nodeOrderLast(), widget);

    /* Moves back to the top */
    window.raise();
    CORRADE_COMPARE(ui.nodeOrderLast(), window);

    /* Remove from the top-level order. Not using close() as that requires
       WindowFlag::Closeable for behavioral consistency. */
    ui.clearNodeOrder(window);
    CORRADE_COMPARE(ui.nodeOrderLast(), widget);

    /* Puts it back to the top-level order */
    window.raise();
    CORRADE_COMPARE(ui.nodeOrderLast(), window);

    /* Remove both from the top-level order so there's nothing visible */
    ui.clearNodeOrder(window);
    ui.clearNodeOrder(widget);
    CORRADE_COMPARE(ui.nodeOrderLast(), NodeHandle::Null);

    /* Puts it back to the top-level order */
    window.raise();
    CORRADE_COMPARE(ui.nodeOrderLast(), window);

    /* The operation shouldn't affect whether the window is hidden or not */
    CORRADE_COMPARE(ui.nodeFlags(window.node()), data.nodeFlags);
}

void WindowTest::close() {
    auto&& data = CloseData[testCaseInstanceId()];
    setTestCaseDescription(data.name);

    /* By default the window isn't closed and the button isn't disabled, thus
       on the top of the top-level node order. The onClose() callback, if
       attached, shouldn't get called. */
    Window window{Anchor{ui, {}, {}, data.nodeFlags}, "", WindowFlag::Closeable};
    if(data.onClose) window.onClose([]{
        CORRADE_FAIL("This shouldn't be called.");
    });
    CORRADE_VERIFY(!window.isClosed());
    CORRADE_VERIFY(!window.isCloseDisabled());
    CORRADE_COMPARE(ui.nodeOrderLast(), window);
    CORRADE_COMPARE(ui.nodeFlags(window.closeButtonNode()), NodeFlags{});

    /* Closing it makes it .. closed, i.e. removed from the top-level order */
    window.close();
    CORRADE_VERIFY(window.isClosed());
    CORRADE_VERIFY(!window.isCloseDisabled());
    CORRADE_COMPARE(ui.nodeOrderLast(), NodeHandle::Null);

    /* Closing while closed is a no-op */
    window.close();
    CORRADE_VERIFY(window.isClosed());
    CORRADE_VERIFY(!window.isCloseDisabled());
    CORRADE_COMPARE(ui.nodeOrderLast(), NodeHandle::Null);

    /* Raise it again, and disable the close button */
    window
        .raise()
        .setCloseDisabled(true);
    CORRADE_VERIFY(!window.isClosed());
    CORRADE_VERIFY(window.isCloseDisabled());
    CORRADE_COMPARE(ui.nodeOrderLast(), window);
    CORRADE_COMPARE(ui.nodeFlags(window.closeButtonNode()), NodeFlag::Disabled);

    /* Closing it programmatically while the button is disabled should be
       possible */
    window.close();
    CORRADE_VERIFY(window.isClosed());
    CORRADE_VERIFY(window.isCloseDisabled());
    CORRADE_COMPARE(ui.nodeOrderLast(), NodeHandle::Null);

    /* Make the close button enabled again */
    window.setCloseDisabled(false);
    CORRADE_VERIFY(window.isClosed());
    CORRADE_VERIFY(!window.isCloseDisabled());
    CORRADE_COMPARE(ui.nodeFlags(window.closeButtonNode()), NodeFlags{});

    /* None of the operations should affect whether the window is hidden or
       not */
    CORRADE_COMPARE(ui.nodeFlags(window.node()), data.nodeFlags);
}

void WindowTest::closeInvalid() {
    CORRADE_SKIP_IF_NO_ASSERT();

    /* Setting a different flag to verify it doesn't check just a presence of
       any flag */
    Window window{Anchor{ui, {}, {}}, "", WindowFlag::Collapsible};
    Window windowCloseable{Anchor{ui, {}, {}}, "", WindowFlag::Closeable};

    Containers::String out;
    Error redirectError{&out};
    window.isCloseDisabled();
    window.setCloseDisabled(true);
    window.isClosed();
    window.close();
    window.onClose([]{});
    /* Variable to avoid the nodiscard warning. A plain static_cast or a
       constructor EventConnection{} cast still causes a warning on GCC because
       fuck me. */
    EventConnection connection1 = window.onCloseScoped([]{});
    windowCloseable.onClose(nullptr);
    EventConnection connection2 = windowCloseable.onCloseScoped(nullptr);
    CORRADE_COMPARE_AS(out,
        "Ui::Window::isCloseDisabled(): Ui::WindowFlag::Closeable not enabled\n"
        "Ui::Window::setCloseDisabled(): Ui::WindowFlag::Closeable not enabled\n"
        "Ui::Window::isClosed(): Ui::WindowFlag::Closeable not enabled\n"
        "Ui::Window::close(): Ui::WindowFlag::Closeable not enabled\n"
        "Ui::Window::onClose(): Ui::WindowFlag::Closeable not enabled\n"
        "Ui::Window::onCloseScoped(): Ui::WindowFlag::Closeable not enabled\n"
        "Ui::Window::onClose(): function is null\n"
        "Ui::Window::onCloseScoped(): function is null\n",
        TestSuite::Compare::String);
}

void WindowTest::collapse() {
    auto&& data = CollapseData[testCaseInstanceId()];
    setTestCaseDescription(data.name);

    /* By default the window isn't collapsed and the button isn't disabled,
       thus the contents node is visible */
    Window window{Anchor{ui, {}, {}, data.nodeFlags}, "", WindowFlag::Collapsible|data.flags};
    CORRADE_VERIFY(!window.isCollapsed());
    CORRADE_VERIFY(!window.isCollapseDisabled());
    CORRADE_COMPARE(ui.nodeFlags(window.contentsNode()), NodeFlags{});
    CORRADE_COMPARE(ui.nodeFlags(ui.node(window.collapseButtonIconData())), NodeFlags{});
    CORRADE_COMPARE(ui.backgroundLayer().style(window.titleBackgroundData()),
        UnsignedInt(data.flags >= WindowFlag::Draggable ? BaseStyle::WindowTitleDraggable : BaseStyle::WindowTitle));

    /* Expanding while expanded is a no-op */
    window.setCollapsed(false);
    CORRADE_VERIFY(!window.isCollapsed());
    CORRADE_VERIFY(!window.isCollapseDisabled());
    CORRADE_COMPARE(ui.nodeFlags(window.contentsNode()), NodeFlags{});
    CORRADE_COMPARE(ui.backgroundLayer().style(window.titleBackgroundData()),
        UnsignedInt(data.flags >= WindowFlag::Draggable ? BaseStyle::WindowTitleDraggable : BaseStyle::WindowTitle));

    /* Collapsing it makes it collapsed, i.e. with contents hidden and title
       style changed */
    window.setCollapsed(true);
    CORRADE_VERIFY(window.isCollapsed());
    CORRADE_VERIFY(!window.isCollapseDisabled());
    CORRADE_COMPARE(ui.nodeFlags(window.contentsNode()), NodeFlag::Hidden);
    CORRADE_COMPARE(ui.backgroundLayer().style(window.titleBackgroundData()),
        UnsignedInt(data.flags >= WindowFlag::Draggable ? BaseStyle::WindowTitleDraggableCollapsed : BaseStyle::WindowTitleCollapsed));

    /* Collapsing while collapsed is a no-op */
    window.setCollapsed(true);
    CORRADE_VERIFY(window.isCollapsed());
    CORRADE_VERIFY(!window.isCollapseDisabled());
    CORRADE_COMPARE(ui.nodeFlags(window.contentsNode()), NodeFlag::Hidden);
    CORRADE_COMPARE(ui.backgroundLayer().style(window.titleBackgroundData()),
        UnsignedInt(data.flags >= WindowFlag::Draggable ? BaseStyle::WindowTitleDraggableCollapsed : BaseStyle::WindowTitleCollapsed));

    /* Expand it again, and disable the collapse button */
    window
        .setCollapsed(false)
        .setCollapseDisabled(true);
    CORRADE_VERIFY(!window.isCollapsed());
    CORRADE_VERIFY(window.isCollapseDisabled());
    CORRADE_COMPARE(ui.nodeFlags(window.contentsNode()), NodeFlags{});
    CORRADE_COMPARE(ui.nodeFlags(ui.node(window.collapseButtonIconData())), NodeFlag::Disabled);
    CORRADE_COMPARE(ui.backgroundLayer().style(window.titleBackgroundData()),
        UnsignedInt(data.flags >= WindowFlag::Draggable ? BaseStyle::WindowTitleDraggable : BaseStyle::WindowTitle));

    /* Collapsing it programmatically while the button is disabled should be
       possible */
    window.setCollapsed(true);
    CORRADE_VERIFY(window.isCollapsed());
    CORRADE_VERIFY(window.isCollapseDisabled());
    CORRADE_COMPARE(ui.nodeFlags(window.contentsNode()), NodeFlag::Hidden);
    CORRADE_COMPARE(ui.backgroundLayer().style(window.titleBackgroundData()),
        UnsignedInt(data.flags >= WindowFlag::Draggable ? BaseStyle::WindowTitleDraggableCollapsed : BaseStyle::WindowTitleCollapsed));

    /* Make the collapse button enabled again */
    window.setCollapseDisabled(false);
    CORRADE_VERIFY(window.isCollapsed());
    CORRADE_VERIFY(!window.isCollapseDisabled());
    CORRADE_COMPARE(ui.nodeFlags(ui.node(window.collapseButtonIconData())), NodeFlags{});

    /* None of the operations should affect whether the window is hidden or
       not */
    CORRADE_COMPARE(ui.nodeFlags(window.node()), data.nodeFlags);
}

void WindowTest::collapseInvalid() {
    CORRADE_SKIP_IF_NO_ASSERT();

    /* Setting a different flag to verify it doesn't check just a presence of
       any flag */
    Window window{Anchor{ui, {}, {}}, "", WindowFlag::Closeable};

    Containers::String out;
    Error redirectError{&out};
    window.isCollapseDisabled();
    window.setCollapseDisabled(true);
    window.isCollapsed();
    window.setCollapsed(true);
    CORRADE_COMPARE_AS(out,
        "Ui::Window::isCollapseDisabled(): Ui::WindowFlag::Collapsible not enabled\n"
        "Ui::Window::setCollapseDisabled(): Ui::WindowFlag::Collapsible not enabled\n"
        "Ui::Window::isCollapsed(): Ui::WindowFlag::Collapsible not enabled\n"
        "Ui::Window::setCollapsed(): Ui::WindowFlag::Collapsible not enabled\n",
        TestSuite::Compare::String);
}

void WindowTest::dragByEvent() {
    auto&& data = DragByEventData[testCaseInstanceId()];
    setTestCaseDescription(data.name);

    /* Dragging should be possible even with an empty title */
    Window window{Anchor{ui, {25, 50}, {75, 100}}, "", data.flags};
    CORRADE_COMPARE(ui.nodeOffset(window), (Vector2{25, 50}));

    /* The titlebar accepts the event even if not Draggable but does nothing
       besides a potential visual style change */
    Vector2 titleCenter = nodeCenterAfterLayout(ui.node(window.titleBackgroundData()));
    PointerEvent press{{}, PointerEventSource::Mouse, Pointer::MouseLeft, true, 0, {}};
    CORRADE_VERIFY(ui.pointerPressEvent(titleCenter, press));
    CORRADE_COMPARE(ui.currentPressedNode(), ui.node(window.titleBackgroundData()));

    /* The drag is also accepted always for potential visual change, but the
       window gets moved only if actually enabled with a flag */
    PointerMoveEvent drag{{}, PointerEventSource::Mouse, {}, Pointer::MouseLeft, true, 0, {}};
    CORRADE_VERIFY(ui.pointerMoveEvent(titleCenter + Vector2{13, 17}, drag));
    CORRADE_COMPARE(ui.nodeOffset(window), (data.expected ? Vector2{38, 67} : Vector2{25, 50}));
}

void WindowTest::closeByEvent() {
    auto&& data = CloseByEventData[testCaseInstanceId()];
    setTestCaseDescription(data.name);

    Window window{Anchor{ui, {25, 50}, {75, 100}}, "", WindowFlag::Closeable};
    EventConnection second;
    if(data.onClose) {
        /* Closing the window should call all set functions. At this point
           the window should no longer be in the top-level order. */
        window.onClose([&]{
            CORRADE_COMPARE(ui.nodeOrderLast(), NodeHandle::Null);
            Debug{} << "Window closed!";
        });
        second = window.onCloseScoped([&]{
            CORRADE_COMPARE(ui.nodeOrderLast(), NodeHandle::Null);
            Debug{} << "Another close.";
        });
        window.onClose([&]{
            CORRADE_COMPARE(ui.nodeOrderLast(), NodeHandle::Null);
            Debug{} << "One more?";
        });
    }
    CORRADE_COMPARE(ui.nodeOrderLast(), window);

    /* The window should be closed on release, and the onClose functions all
       called */
    {
        Vector2 buttonCenter = nodeCenterAfterLayout(window.closeButtonNode());
        PointerEvent press{{}, PointerEventSource::Touch, Pointer::Finger, true, 0, {}};
        CORRADE_VERIFY(ui.pointerPressEvent(buttonCenter, press));
        CORRADE_COMPARE(ui.currentPressedNode(), window.closeButtonNode());
        CORRADE_COMPARE(ui.nodeOrderLast(), window);

        Containers::String out;
        Debug redirectOutput{&out};
        PointerEvent release{{}, PointerEventSource::Touch, Pointer::Finger, true, 0, {}};
        CORRADE_VERIFY(ui.pointerReleaseEvent(buttonCenter, release));
        CORRADE_COMPARE(ui.nodeOrderLast(), NodeHandle::Null);
        if(data.onClose) {
            /* There is no guarantee on the order in which the functions are
            called */
            CORRADE_COMPARE_AS(out.splitWithoutEmptyParts('\n'), (Containers::StringIterable{
                "Another close.",
                "Window closed!",
                "One more?"
            }), TestSuite::Compare::SortedContainer);
        }
    }

    /* Remove the second trigger, raise the window and close again, only the
       remaining two should be called */
    if(data.onClose) {
        second = {};
        window.raise();

        Vector2 buttonCenter = nodeCenterAfterLayout(window.closeButtonNode());
        PointerEvent press{{}, PointerEventSource::Touch, Pointer::Finger, true, 0, {}};
        CORRADE_VERIFY(ui.pointerPressEvent(buttonCenter, press));
        CORRADE_COMPARE(ui.currentPressedNode(), window.closeButtonNode());
        CORRADE_COMPARE(ui.nodeOrderLast(), window);

        Containers::String out;
        Debug redirectOutput{&out};
        PointerEvent release{{}, PointerEventSource::Touch, Pointer::Finger, true, 0, {}};
        CORRADE_VERIFY(ui.pointerReleaseEvent(buttonCenter, release));
        CORRADE_COMPARE(ui.nodeOrderLast(), NodeHandle::Null);
        CORRADE_COMPARE_AS(out.splitWithoutEmptyParts('\n'), (Containers::StringIterable{
            "Window closed!",
            "One more?"
        }), TestSuite::Compare::SortedContainer);
    }
}

void WindowTest::collapseByEvent() {
    auto&& data = CollapseByEventData[testCaseInstanceId()];
    setTestCaseDescription(data.name);

    Window window{Anchor{ui, {25, 50}, {75, 100}}, "", WindowFlag::Collapsible|data.flags};
    CORRADE_COMPARE(ui.nodeFlags(window.contentsNode()), NodeFlags{});
    CORRADE_COMPARE(ui.backgroundLayer().style(window.titleBackgroundData()),
        UnsignedInt(data.flags >= WindowFlag::Draggable ? BaseStyle::WindowTitleDraggable : BaseStyle::WindowTitle));

    /* Collapsing */
    {
        Vector2 buttonCenter = nodeCenterAfterLayout(ui.node(window.collapseButtonIconData()));
        PointerEvent press{{}, PointerEventSource::Pen, Pointer::Pen, true, 0, {}};
        CORRADE_VERIFY(ui.pointerPressEvent(buttonCenter, press));
        CORRADE_COMPARE(ui.currentPressedNode(), ui.node(window.collapseButtonIconData()));
        CORRADE_COMPARE(ui.nodeFlags(window.contentsNode()), NodeFlags{});

        /* The window should be collapsed and title style changed on release */
        PointerEvent release{{}, PointerEventSource::Pen, Pointer::Pen, true, 0, {}};
        CORRADE_VERIFY(ui.pointerReleaseEvent(buttonCenter, release));
        CORRADE_COMPARE(ui.nodeFlags(window.contentsNode()), NodeFlag::Hidden);
        CORRADE_COMPARE(ui.backgroundLayer().style(window.titleBackgroundData()),
            UnsignedInt(data.flags >= WindowFlag::Draggable ? BaseStyle::WindowTitleDraggableCollapsed : BaseStyle::WindowTitleCollapsed));

    /* Expanding again */
    } {
        Vector2 buttonCenter = nodeCenterAfterLayout(ui.node(window.collapseButtonIconData()));
        PointerEvent press{{}, PointerEventSource::Pen, Pointer::Pen, true, 0, {}};
        CORRADE_VERIFY(ui.pointerPressEvent(buttonCenter, press));
        CORRADE_COMPARE(ui.currentPressedNode(), ui.node(window.collapseButtonIconData()));
        CORRADE_COMPARE(ui.nodeFlags(window.contentsNode()), NodeFlag::Hidden);

        /* The window should be expanded and style changed back on release */
        PointerEvent release{{}, PointerEventSource::Pen, Pointer::Pen, true, 0, {}};
        CORRADE_VERIFY(ui.pointerReleaseEvent(buttonCenter, release));
        CORRADE_COMPARE(ui.nodeFlags(window.contentsNode()), NodeFlags{});
        CORRADE_COMPARE(ui.backgroundLayer().style(window.titleBackgroundData()),
            UnsignedInt(data.flags >= WindowFlag::Draggable ? BaseStyle::WindowTitleDraggable : BaseStyle::WindowTitle));
    }
}

void WindowTest::destructOnCloseByEvent() {
    /* Verifies that a common use case where the window gets destructed on
       close works as intended without running into some assert because the
       callback for clearing node order and user callbacks get called in wrong
       order */

    /* Create & immediately remove a bunch of EventLayer data in reverse order
       to make it more likely for the callback to be called in wrong order, in
       both the regular and early event layer. This test being repeated should
       further make this more likely. */
    for(EventLayer* layer: {&ui.eventLayer(), &ui.earlyEventLayer()}) {
        DataHandle event1 = layer->onPress(NodeHandle::Null, []{});
        DataHandle event2 = layer->onPress(NodeHandle::Null, []{});
        DataHandle event3 = layer->onPress(NodeHandle::Null, []{});
        layer->remove(event3);
        layer->remove(event2);
        layer->remove(event1);
    }

    /* The window should be the only top-level node at the point of creation */
    Containers::Optional<Window> window{InPlaceInit, Anchor{ui, {25, 50}, {75, 100}}, "", WindowFlag::Closeable};
    window->onClose([&]{
        /* The node should be cleared from the top-level at this point so if
           we destruct it the internals don't try to attempt nodeClearOrder()
           on it too late. */
        CORRADE_COMPARE(ui.nodeOrderLast(), NodeHandle::Null);
        window = Containers::NullOpt;
    });
    CORRADE_COMPARE(ui.nodeOrderFirst(), *window);
    CORRADE_COMPARE(ui.nodeOrderLast(), *window);

    /* The window should be closed on release, and the onClose function called
       with nothing else after attempting to access the now-invalid node */
    Vector2 buttonCenter = nodeCenterAfterLayout(window->closeButtonNode());
    PointerEvent press{{}, PointerEventSource::Mouse, Pointer::MouseLeft, true, 0, {}};
    PointerEvent release{{}, PointerEventSource::Mouse, Pointer::MouseLeft, true, 0, {}};
    CORRADE_VERIFY(ui.pointerPressEvent(buttonCenter, press));
    CORRADE_VERIFY(ui.pointerReleaseEvent(buttonCenter, release));
    CORRADE_VERIFY(!window);
}

}}}}

CORRADE_TEST_MAIN(Magnum::Ui::Test::WindowTest)
